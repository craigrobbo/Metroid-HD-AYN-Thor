#include "pch.h"
#include "AtlasHD.h"
#include <algorithm>
#include <unordered_map>
#include "NES/HdPacks/HdNesPack.h"
#include "NES/HdPacks/HdPackLoader.h"
#include "NES/NesConsole.h"
#include "NES/BaseMapper.h"
#include "NES/NesDefaultVideoFilter.h"
#include "Shared/MessageManager.h"
#include "Shared/EmuSettings.h"
#include "Utilities/FolderUtilities.h"
#include "Utilities/PNGHelper.h"

#ifdef LIBRETRO
#include "ThorWide.h"
#include "NES/NesMemoryManager.h"
#include "NES/BaseNesPpu.h"
namespace ThorWide {
// Both the libretro video filter and its consumer run on the emulation thread.
// The caller owns the 684x480 side buffer, which is valid only within retro_run.
struct Session {
 World map;
 uint8_t solid[342*240]{};
 bool checked=false;
 uint32_t* output=nullptr;
 int* status=nullptr;
 int camera=0,pattern=0;
 Room live[2];
 int first=0,scroll=0;
 bool loaded[2]{};
 const Room* sample(int x,int& wx)const{
  int local=scroll+x;
  if(local>=0&&local<512&&loaded[local/256]){
   wx=local;
   return &live[local/256];
  }
  wx=camera+x;
  return map.at(wx);
 }
 bool locate(NesConsole* nes,HdScreenInfo* frame){
  auto* mem=nes->GetMemoryManager();
  auto* mapper=nes->GetMapper();
  if(!output||!status||!mem||!mapper||!nes->GetPpu())return false;
  *status=1;
  if(!checked){
   checked=true;
   if(mapper->GetChrRomSize()==0x20000)map.load(mapper->GetPrgChrCopy());
  }
  if(!map.ok)return false;
  *status=2;
  int mx=mem->DebugRead(0x50),my=mem->DebugRead(0x4f);
  int area=mem->DebugRead(0x74),dir=mem->DebugRead(0x49);
  int mode=mem->DebugRead(0x1e);
  if(mem->DebugRead(0x1d)!=0||(mode!=3&&mode!=5)||
     (area&0xf0)>16||mx>=32||dir>3||!map.select(area&15,my))return false;
  *status=5;camera=-10000;
  loaded[0]=loaded[1]=false;
  int door=mem->DebugRead(0x56)&127;
  bool crossing=door==1||door==2;
  if((dir<2||mode==5)&&!crossing)return true;
  // Match the displayed frame, not next frame's CPU scroll. Check both
  // pattern tables and the two possible room origins when changing direction.
  const auto& line=frame->ScreenTiles[120*256];
  int sx=(line.TmpVideoRamAddr&31)*8+line.XScroll;
  scroll=sx;
  first=(line.TmpVideoRamAddr>>10)&1;
  int preferred=mx*256+sx-((sx&&dir==3)?256:0);
  int best=0;
  for(int table:{0,0x1000}){
   int ids[256];
   for(int k=0;k<256;k++)ids[k]=mapper->GetPpuAbsoluteAddress(table+k*16).Address/16;
   for(int origin:{preferred,mx*256+sx,(mx-1)*256+sx}){
    if(origin<0||origin>7936||!map.at(origin)||!map.at(origin+255))continue;
    int score=0,tested=0;
    for(int y=8;y<240;y+=8)for(int x=12;x<248;x+=16){
     int wx=origin+x;
     auto& t=frame->ScreenTiles[y*256+x].Tile;
     int expected=map.at(wx)->tiles[(y/8)*32+(wx%256)/8];
     if(t.TileIndex<0||expected==255)continue;
     tested++;
     if(t.TileIndex==ids[expected]&&t.OffsetX==(wx&7)&&t.OffsetY==0)score++;
    }
    if(tested>=24&&score*4>=tested*3&&score>best){
     camera=origin;pattern=table;best=score;
    }
   }
  }
  if(best)*status=4;
  // The 2.0 engine stages its nametables in cartridge RAM. Only take
  // margins from pages that agree with the displayed centre. During a
  // horizontal door scroll the map coordinates may already refer to the
  // destination, so use the actual PPU pages for both halves of the slide.
  if(!sx&&!crossing)return true;
  for(int page=0;page<2;page++){
   int nt=first^page;
   int begin=std::max(0,page*256-sx),end=std::min(256,(page+1)*256-sx);
   if(end-begin<8&&!crossing)continue;
   auto get=[&](int off)->uint8_t{
    if(crossing)return mapper->DebugReadVram(0x2000+nt*0xc00+off);
    return mem->DebugRead(0x6000+nt*1024+off);
   };
   int bestLive=0;
   for(int table:{0,4096}){
    if((best||loaded[0])&&table!=pattern)continue;
    int agree=0,total=0;
    for(int y=16;y<232;y+=16)for(int x=begin+3;x<end;x+=16){
     auto& t=frame->ScreenTiles[256*y+x].Tile;
     if(t.TileIndex<0)continue;
     int id=get((y/8)*32+((sx+x)&255)/8);
     total++;
     if(t.TileIndex==mapper->GetPpuAbsoluteAddress(table+16*id).Address/16&&t.OffsetX==((sx+x)&7)&&t.OffsetY==0)agree++;
    }
    if(total>=8&&agree*4>=total*3&&agree>bestLive){
     bestLive=agree;pattern=table;
    }
   }
   if(!bestLive)continue;
   auto& r=live[page];
   for(int n=0;n<960;n++)r.tiles[n]=get(n);
   for(int n=0;n<64;n++)r.attr[n]=get(960+n);
   loaded[page]=true;
   *status=crossing?6:4;
  }
  return true;
 }
};
static thread_local Session session;
// Observe the two returns from the HD 2.0 visibility check. The CPU has
// already resolved the current animation, tile placement and object flags.
// Keep a separate display list and latch it at sprite DMA like normal OAM.
struct Piece { int x,y,tile,flags,pattern; bool hidden; };
struct List { int n=0; Piece pieces[128]; };
static thread_local List pending{},shown{};
void latch(){
 if(session.output&&pending.n)shown=pending;
 else shown.n=0;
 pending.n=0;
}
void observe(NesMemoryManager* mem,bool hidden,bool early){
 if(!session.output||!session.map.ok||!mem)return;
 auto read=[&](int a){return int(mem->DebugRead(a));};
 int door=read(0x56)&127;
 if((read(0x49)<2&&door!=1&&door!=2)||read(0x49)>3||read(0x1d)||read(0x1e)!=3)return;
 int ctrl=read(0xff);
 if(ctrl&32)return; // 8x8 sprites only
 int x=read(11)-read(0xfd)+(((read(6)^ctrl)&1)*256);
 if(x>383)x-=512;
 int y=read(10)-read(0xfc);
 if(x< -90||x>345||(x>=40&&x<216)||y<0||y>239)return;
 int f=read(0)+256*read(1),p=read(2)+256*read(3);
 int flip=read(4),flags=read(5),overrideBits=read(0x6b),k=0;
 if(early){
  // This visibility test precedes animation setup. Resolve the active
  // enemy's own frame and placement pointers while its bank is mapped.
  int slot=read(0x4b);
  if(slot>0x50||(slot&15))return;
  int state=read(0x6af4+slot),index=read(0x6af7+slot);
  if((state!=1&&state!=2)||index==0xf7)return;
  auto word=[&](int a){return read(a)+256*read(a+1);};
  int frames=word(index<128?0x41:0x43),places=word(0x45);
  if(frames<0x8000||frames>0xff00||places<0x8000||places>0xffe0)return;
  f=word(frames+2*(index&127));
  if(f<0x8000||f>0xff00)return;
  flip=read(f);flags=32|(flip&192)|((flip>>4)&3);
  p=word(places+2*(flip&15));overrideBits=0;
 }else if(read(0x11)!=3)return;
 if(f<0x8000||p<0x8000||f>0xff00||p>0xff00)return;
 int start=pending.n;
 for(int j=3;j<96&&k<96&&pending.n<128;){
  int t=read(f+j++);
  if(t==255)return;
  if(t==254){k+=2;continue;}
  if(t==253){
   flags=read(f+j++);
   if(overrideBits&128)flags=(flags&192)|(overrideBits&63);
   continue;
  }
  if(t==252){y+=int8_t(read(f+j++));x+=int8_t(read(f+j++));continue;}
  int dy=int8_t(read(p+k++)),dx=int8_t(read(p+k++));
  if(dx< -112||dy< -112)continue; // special explosion offsets
  int px=x+((flip&64)?-dx-8:dx),py=y+((flip&128)?-dy-8:dy);
  if(px>=299||px<=-51||py>=240||py<=-8||(!hidden&&px>=0&&px<=248))continue;
  pending.pieces[pending.n++]={px,py,t,flags^((overrideBits&16)<<2),(ctrl&8)?4096:0,hidden};
 }
 if(pending.n<128)pending.n=start; // unterminated frame
}

}
extern "C" __attribute__((visibility("default"))) void retro_thor_wide(uint32_t* buffer,int* status,bool reset){
 auto& w=ThorWide::session;
 if(reset){w.checked=w.map.ok=false;ThorWide::pending.n=ThorWide::shown.n=0;}

 w.output=buffer;w.status=status;
}
#endif

namespace {
// Keep rule order. Filter only tests whose values Mesen already caches for
// the entire frame. Position, nearby-tile and sprite tests still run per pixel.
using AtlasRules = vector<HdPackTileInfo*>;
thread_local unordered_map<const AtlasRules*, AtlasRules> frameRules;
const AtlasRules& activeRules(const AtlasRules& rules) {
 if(rules.size()<32) return rules;
 auto entry=frameRules.try_emplace(&rules);
 auto& out=entry.first->second;
 if(entry.second){
  bool forced=false;
  for(auto* rule:rules){
   bool active=true;
   for(auto* c:rule->Conditions){
    auto k=c->GetConditionType();
    if((k==HdPackConditionType::MemoryCheck || k==HdPackConditionType::MemoryCheckConstant ||
        k==HdPackConditionType::FrameRange) && !c->CheckCondition(0,0,nullptr)){
     active=false;
     break;
    }
   }
   // Keep the first cache barrier even if its rule was filtered.
   if(!forced && rule->ForceDisableCache){ forced=true; if(!active)out.push_back(nullptr); }
   if(active)out.push_back(rule);
  }
 }
 return out;
}
}

template<uint32_t scale>
HdNesPack<scale>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData)
{
	_console = console;
	_settings = settings;
	_hdData = hdData;

	InitializeFallbackTiles();
	CleanupInvalidRules();
}

template<uint32_t scale>
HdNesPack<scale>::~HdNesPack()
{
}

template<uint32_t scale>
void HdNesPack<scale>::CleanupInvalidRules()
{
	//Cleanup invalid <addition> tags
	bool isChrRam = _console->GetMapper()->HasChrRam();
	if(_hdData->AdditionalSprites.size()) {
		vector<HdPackAdditionalSpriteInfo>& elems = _hdData->AdditionalSprites;
		elems.erase(std::remove_if(elems.begin(), elems.end(), [isChrRam](const HdPackAdditionalSpriteInfo& o) { return o.AdditionalTile.IsChrRamTile != isChrRam; }), elems.end());
	}
}

template<uint32_t scale>
void HdNesPack<scale>::InitializeFallbackTiles()
{
	BaseMapper* mapper = _console->GetMapper();
	uint8_t blankTile[16] = {};
	if(mapper->HasChrRom()) {
		if(_hdData->OptionFlags & (int)HdPackOptions::AutomaticFallbackTiles) {
			int32_t chrRomSize = (int32_t)mapper->GetChrRomSize();
			int32_t tileCount = chrRomSize / 16;

			HdTileKey tileKey = {};
			tileKey.IsChrRamTile = true;
			unordered_set<HdTileKey> usedTiles;
			for(auto& tile : _hdData->Tiles) {
				tileKey.TileIndex = tile->TileIndex;
				mapper->CopyChrTile(tile->TileIndex * 16, tileKey.TileData);

				usedTiles.emplace(tileKey);
			}

			for(int32_t i = 0; i < tileCount; i++) {
				mapper->CopyChrTile(i * 16, tileKey.TileData);
				if(memcmp(tileKey.TileData, blankTile, sizeof(blankTile)) == 0) {
					//Skip processing for blank/transparent tiles
					continue;
				}

				auto result = usedTiles.find(tileKey);
				if(result != usedTiles.end() && result->TileIndex != i) {
					_fallbackTiles[i] = result->TileIndex;
				}
			}
		}

		for(auto def : _hdData->FallbackTiles) {
			_fallbackTiles[def.TileIndex] = def.FallbackTileIndex;
		}
	}
}

template<uint32_t scale>
template<HdPackBlendMode blendMode>
void HdNesPack<scale>::BlendColors(uint8_t output[4], uint8_t input[4])
{
	if constexpr(blendMode == HdPackBlendMode::Alpha) {
		uint8_t invertedAlpha = 256 - input[3];
		output[0] = input[0] + (uint8_t)((invertedAlpha * output[0]) >> 8);
		output[1] = input[1] + (uint8_t)((invertedAlpha * output[1]) >> 8);
		output[2] = input[2] + (uint8_t)((invertedAlpha * output[2]) >> 8);
		output[3] = 0xFF;
	} else if constexpr(blendMode == HdPackBlendMode::Add) {
		output[0] = (uint8_t)std::min(255, (int)input[0] + (int)output[0]);
		output[1] = (uint8_t)std::min(255, (int)input[1] + (int)output[1]);
		output[2] = (uint8_t)std::min(255, (int)input[2] + (int)output[2]);
		output[3] = 0xFF;
	} else if constexpr(blendMode == HdPackBlendMode::Subtract) {
		output[0] = (uint8_t)std::max(0, (int)output[0] - (int)input[0]);
		output[1] = (uint8_t)std::max(0, (int)output[1] - (int)input[1]);
		output[2] = (uint8_t)std::max(0, (int)output[2] - (int)input[2]);
		output[3] = 0xFF;
	}
}

template<uint32_t scale>
uint32_t HdNesPack<scale>::AdjustBrightness(uint8_t input[4], int brightness)
{
	return (
		std::min(255, (brightness * ((int)input[0] + 1)) >> 8) |
		(std::min(255, (brightness * ((int)input[1] + 1)) >> 8) << 8) |
		(std::min(255, (brightness * ((int)input[2] + 1)) >> 8) << 16) |
		(input[3] << 24));
}

template<uint32_t scale>
void HdNesPack<scale>::DrawColor(uint32_t color, uint32_t* outputBuffer, uint32_t screenWidth)
{
	if constexpr(scale == 1) {
		*outputBuffer = color;
	} else if constexpr(scale == 2) {
		outputBuffer[0] = color;
		outputBuffer[1] = color;
		outputBuffer[screenWidth] = color;
		outputBuffer[screenWidth + 1] = color;
	} else {
		for(uint32_t i = 0; i < scale; i++) {
			std::fill(outputBuffer, outputBuffer + scale, color);
			outputBuffer += screenWidth;
		}
	}
}

template<uint32_t scale>
template<HdPackBlendMode blendMode>
void HdNesPack<scale>::DrawCustomBackground(HdBackgroundInfo& bgInfo, uint32_t* outputBuffer, int32_t x, uint32_t y, uint32_t screenWidth)
{
	if(!bgInfo.Data || bgInfo.Data->PixelData.empty()) return;
	uint32_t width = bgInfo.Data->Width;
	uint64_t row = (uint64_t(bgInfo.Top) + y) * scale;
	if(int64_t(bgInfo.Left) + x < 0)return;
 uint64_t col = uint64_t(int64_t(bgInfo.Left) + x) * scale;
	if(col + scale > width || row + scale > bgInfo.Data->Height ||
	   (row + scale - 1) * width + col + scale > bgInfo.Data->PixelData.size()) return;
	AtlasHD::hit();
	uint32_t* pngData = bgInfo.data() + row * width + col;

	if(bgInfo.Brightness == 255) {
		for(uint32_t i = 0; i < scale; i++) {
			for(uint32_t j = 0; j < scale; j++) {
				uint32_t pixelColor = pngData[j];
				if constexpr(blendMode == HdPackBlendMode::Alpha) {
					if(pixelColor >= 0xFF000000) {
						outputBuffer[j] = pixelColor;
					} else if(pixelColor >= 0x01000000) {
						BlendColors<blendMode>((uint8_t*)(outputBuffer + j), (uint8_t*)(&pixelColor));
					}
				} else {
					BlendColors<blendMode>((uint8_t*)(outputBuffer + j), (uint8_t*)(&pixelColor));
				}
			}
			outputBuffer += screenWidth;
			pngData += width;
		}
	} else {
		for(uint32_t i = 0; i < scale; i++) {
			for(uint32_t j = 0; j < scale; j++) {
				uint32_t pixelColor = AdjustBrightness((uint8_t*)(pngData + j), bgInfo.Brightness);
				if constexpr(blendMode == HdPackBlendMode::Alpha) {
					if(pixelColor >= 0xFF000000) {
						outputBuffer[j] = pixelColor;
					} else if(pixelColor >= 0x01000000) {
						BlendColors<blendMode>((uint8_t*)(outputBuffer + j), (uint8_t*)(&pixelColor));
					}
				} else {
					BlendColors<blendMode>((uint8_t*)(outputBuffer + j), (uint8_t*)(&pixelColor));
				}
			}
			outputBuffer += screenWidth;
			pngData += width;
		}
	}
}

template<uint32_t scale>
void HdNesPack<scale>::DrawTile(HdPpuTileInfo& tileInfo, HdPackTileInfo& hdPackTileInfo, uint32_t* outputBuffer, uint32_t screenWidth)
{
	// Ignore empty or incomplete replacement data instead of reading an invalid block.
	if(hdPackTileInfo.HdTileData.size() < 64u * scale * scale ||
	   tileInfo.OffsetX >= 8 || tileInfo.OffsetY >= 8 || hdPackTileInfo.IsFullyTransparent) {
		return;
	}
	AtlasHD::hit();

	uint32_t* bitmapData = hdPackTileInfo.HdTileData.data();
	uint32_t tileWidth = 8 * scale;
	uint8_t tileOffsetX = tileInfo.HorizontalMirroring ? 7 - tileInfo.OffsetX : tileInfo.OffsetX;
	uint32_t bitmapOffset = (tileInfo.OffsetY * scale) * tileWidth + tileOffsetX * scale;
	int32_t bitmapSmallInc = 1;
	int32_t bitmapLargeInc = tileWidth - scale;
	if(tileInfo.HorizontalMirroring) {
		bitmapOffset += scale - 1;
		bitmapSmallInc = -1;
		bitmapLargeInc = tileWidth + scale;
	}
	if(tileInfo.VerticalMirroring) {
		bitmapOffset += tileWidth * (scale - 1);
		bitmapLargeInc = (tileInfo.HorizontalMirroring ? (int32_t)scale : -(int32_t)scale) - (int32_t)tileWidth;
	}

	uint32_t rgbValue;
	if(hdPackTileInfo.HasTransparentPixels || hdPackTileInfo.Brightness != 255) {
		for(uint32_t y = 0; y < scale; y++) {
			for(uint32_t x = 0; x < scale; x++) {
				if(hdPackTileInfo.Brightness == 255) {
					rgbValue = *(bitmapData + bitmapOffset);
				} else {
					rgbValue = AdjustBrightness((uint8_t*)(bitmapData + bitmapOffset), hdPackTileInfo.Brightness);
				}

				if(!hdPackTileInfo.HasTransparentPixels || (bitmapData[bitmapOffset] & 0xFF000000) == 0xFF000000) {
					*outputBuffer = rgbValue;
				} else {
					if(bitmapData[bitmapOffset] & 0xFF000000) {
						BlendColors<HdPackBlendMode::Alpha>((uint8_t*)outputBuffer, (uint8_t*)&rgbValue);
					}
				}
				outputBuffer++;
				bitmapOffset += bitmapSmallInc;
			}
			bitmapOffset += bitmapLargeInc;
			outputBuffer += screenWidth - scale;
		}
	} else {
		for(uint32_t y = 0; y < scale; y++) {
			for(uint32_t x = 0; x < scale; x++) {
				*outputBuffer = *(bitmapData + bitmapOffset);
				outputBuffer++;
				bitmapOffset += bitmapSmallInc;
			}
			bitmapOffset += bitmapLargeInc;
			outputBuffer += screenWidth - scale;
		}
	}
}

template<uint32_t scale>
void HdNesPack<scale>::OnLineStart(HdPpuPixelInfo& lineFirstPixel, uint8_t y)
{
	_scrollX = ((lineFirstPixel.TmpVideoRamAddr & 0x1F) << 3) | lineFirstPixel.XScroll | ((lineFirstPixel.TmpVideoRamAddr & 0x400) ? 0x100 : 0);
	_useCachedTile = false;

	int32_t scrollY = (((lineFirstPixel.TmpVideoRamAddr & 0x3E0) >> 2) | ((lineFirstPixel.TmpVideoRamAddr & 0x7000) >> 12)) + ((lineFirstPixel.TmpVideoRamAddr & 0x800) ? 240 : 0);

	for(int layer = 0; layer < 4; layer++) {
		for(int i = 0; i < _activeBgCount[layer]; i++) {
			HdBgConfig& cfg = _bgConfig[layer * HdNesPack::PriorityLevelsPerLayer + i];
			if(cfg.BackgroundIndex < 0) {
				continue;
			}

			HdBackgroundInfo& bgInfo = _hdData->BackgroundsByPriority[cfg.BgPriority][cfg.BackgroundIndex];
			bgInfo.Data->Init();

			cfg.BgScrollX = (int32_t)(_scrollX * bgInfo.HorizontalScrollRatio);
			cfg.BgScrollY = (int32_t)(scrollY * bgInfo.VerticalScrollRatio);
			if(y >= -cfg.BgScrollY && (y + bgInfo.Top + cfg.BgScrollY + 1) * scale <= bgInfo.Data->Height) {
				cfg.BgMinX = -cfg.BgScrollX;
				cfg.BgMaxX = bgInfo.Data->Width / scale - bgInfo.Left - cfg.BgScrollX - 1;
			} else {
				cfg.BgMinX = -1;
				cfg.BgMaxX = -1;
			}
		}
	}
}

template<uint32_t scale>
int32_t HdNesPack<scale>::GetLayerIndex(uint8_t priority)
{
	for(size_t i = 0; i < _hdData->BackgroundsByPriority[priority].size(); i++) {
		bool isMatch = true;
		for(HdPackCondition* condition : _hdData->BackgroundsByPriority[priority][i].Conditions) {
			if(!condition->CheckCondition(0, 0, nullptr)) {
				isMatch = false;
				break;
			}
		}

		if(isMatch) {
			return (int32_t)i;
		}
	}
	return -1;
}

template<uint32_t scale>
void HdNesPack<scale>::OnBeforeApplyFilter()
{
	frameRules.clear();
	for(unique_ptr<HdPackCondition>& condition : _hdData->Conditions) {
		condition->Initialize(_hdScreenInfo, this);
	}

	if(_hdData->Palette.size() == 0x40) {
		memcpy(_palette, _hdData->Palette.data(), 0x40 * sizeof(uint32_t));
	} else {
		NesDefaultVideoFilter::GetFullPalette(_palette, _settings->GetNesConfig(), PpuModel::Ppu2C02);
	}
	_cacheEnabled = (_hdData->OptionFlags & (int)HdPackOptions::DisableCache) == 0;

	for(int layer = 0; layer < 4; layer++) {
		uint32_t activeCount = 0;
		for(int i = 0; i < HdNesPack::PriorityLevelsPerLayer; i++) {
			int32_t index = GetLayerIndex(layer * HdNesPack::PriorityLevelsPerLayer + i);
			if(index >= 0) {
				_bgConfig[layer * 10 + activeCount].BgPriority = layer * HdNesPack::PriorityLevelsPerLayer + i;
				_bgConfig[layer * 10 + activeCount].BackgroundIndex = index;
				activeCount++;
			}
		}
		_activeBgCount[layer] = activeCount;
	}

	ProcessAdditionalSprites();
}

template<uint32_t scale>
void HdNesPack<scale>::ProcessAdditionalSprites()
{
	if(_hdData->AdditionalSprites.empty()) {
		return;
	}

	bool checkFallbackTiles = _console->GetMapper()->HasChrRom() && _fallbackTiles.size() > 0;
	HdPpuPixelInfo& lineFirstPixel = _hdScreenInfo->ScreenTiles[0];
	uint32_t yScroll = (((lineFirstPixel.TmpVideoRamAddr & 0x3E0) >> 2) | ((lineFirstPixel.TmpVideoRamAddr & 0x7000) >> 12)) + ((lineFirstPixel.TmpVideoRamAddr & 0x800) ? 240 : 0);
	uint16_t tmpVramAddr = lineFirstPixel.TmpVideoRamAddr;
	bool processBgNextRow = true;

	for(int32_t y = 0; y < NesConstants::ScreenHeight; y++) {
		lineFirstPixel = _hdScreenInfo->ScreenTiles[y << 8];

		//Only process the first scanline for each row of tiles (if no additions are found)
		if(((yScroll + y) & 0x07) == 0 || tmpVramAddr != lineFirstPixel.TmpVideoRamAddr) {
			yScroll = (((lineFirstPixel.TmpVideoRamAddr & 0x3E0) >> 2) | ((lineFirstPixel.TmpVideoRamAddr & 0x7000) >> 12)) + ((lineFirstPixel.TmpVideoRamAddr & 0x800) ? 240 : 0);
			tmpVramAddr = lineFirstPixel.TmpVideoRamAddr;
			processBgNextRow = true;
		}

		if(processBgNextRow) {
			processBgNextRow = false;
			for(int32_t x = 0; x < NesConstants::ScreenWidth; x++) {
				HdPpuPixelInfo& pixelInfo = _hdScreenInfo->ScreenTiles[(y << 8) | x];
				for(uint8_t i = 0; i < pixelInfo.SpriteCount; i++) {
					DrawAdditionalTiles(x, y, pixelInfo.Sprite[i], checkFallbackTiles);
				}

				processBgNextRow |= DrawAdditionalTiles(x, y, pixelInfo.Tile, checkFallbackTiles);
			}
		} else {
			for(int32_t x = 0; x < NesConstants::ScreenWidth; x++) {
				HdPpuPixelInfo& pixelInfo = _hdScreenInfo->ScreenTiles[(y << 8) | x];
				for(uint8_t i = 0; i < pixelInfo.SpriteCount; i++) {
					DrawAdditionalTiles(x, y, pixelInfo.Sprite[i], checkFallbackTiles);
				}
			}
		}
	}
}

template<uint32_t scale>
bool HdNesPack<scale>::DrawAdditionalTiles(int32_t x, int32_t y, HdPpuTileInfo& tile, bool checkFallbackTiles)
{
	auto result = _additionalTilesByKey.find(tile);
	if(result == _additionalTilesByKey.end()) {
		BuildAdditionalTileCache(x, y, tile, checkFallbackTiles);
		result = _additionalTilesByKey.find(tile);
	}

	for(auto& additionalSprite : result->second) {
		InsertAdditionalSprite(x, y, tile, additionalSprite);
	}
	return result->second.size() > 0;
}

template<uint32_t scale>
void HdNesPack<scale>::BuildAdditionalTileCache(int32_t x, int32_t y, HdPpuTileInfo& tile, bool checkFallbackTiles)
{
	vector<HdPackAdditionalSpriteInfo> additions;
	for(HdPackAdditionalSpriteInfo& additionalSprite : _hdData->AdditionalSprites) {
		if(!additionalSprite.IgnorePalette && tile == additionalSprite.OriginalTile) {
			additions.push_back(additionalSprite);
		} else if(additionalSprite.IgnorePalette && tile.GetKey(true) == additionalSprite.OriginalTile.GetKey(true)) {
			additions.push_back(additionalSprite);
		} else if(checkFallbackTiles) {
			if(additionalSprite.IgnorePalette || tile.PaletteColors == additionalSprite.OriginalTile.PaletteColors) {
				if(GetFallbackTile(tile.TileIndex) == additionalSprite.OriginalTile.TileIndex) {
					additions.push_back(additionalSprite);
				}
			}
		}
	}

	//Cache list of additional tiles linked to this sprite
	_additionalTilesByKey.emplace(tile, additions);
}

template<uint32_t scale>
void HdNesPack<scale>::InsertAdditionalSprite(int32_t sourceX, int32_t sourceY, HdPpuTileInfo& sprite, HdPackAdditionalSpriteInfo& additionalSprite)
{
	int32_t targetX = sourceX + (sprite.HorizontalMirroring ? -additionalSprite.OffsetX : additionalSprite.OffsetX);
	int32_t targetY = sourceY + (sprite.VerticalMirroring ? -additionalSprite.OffsetY : additionalSprite.OffsetY);

	if(targetX >= 0 && targetX < NesConstants::ScreenWidth && targetY >= 0 && targetY < NesConstants::ScreenHeight) {
		HdPpuPixelInfo& pixelInfo = _hdScreenInfo->ScreenTiles[(targetY << 8) | targetX];
		if(pixelInfo.SpriteCount < 4) {
			HdPpuTileInfo& newSprite = pixelInfo.Sprite[pixelInfo.SpriteCount];
			memcpy(&newSprite, &sprite, sizeof(HdPpuTileInfo));
			newSprite.SpriteColorIndex = 0;
			newSprite.TileIndex = additionalSprite.AdditionalTile.TileIndex;
			newSprite.PaletteColors = additionalSprite.AdditionalTile.PaletteColors;
			memcpy(newSprite.TileData, additionalSprite.AdditionalTile.TileData, sizeof(newSprite.TileData));
			pixelInfo.SpriteCount++;
		}
	}
}

template<uint32_t scale>
HdPackTileInfo* HdNesPack<scale>::GetCachedMatchingTile(uint32_t x, uint32_t y, HdPpuTileInfo* tile)
{
	if(((_scrollX + x) & 0x07) == 0) {
		_useCachedTile = false;
	}

	bool disableCache = false;
	HdPackTileInfo* hdPackTileInfo;
	if(_useCachedTile) {
		hdPackTileInfo = _cachedTile;
	} else {
		hdPackTileInfo = GetMatchingTile(x, y, tile, &disableCache);

		if(!disableCache && _cacheEnabled) {
			//Use this tile for the next 8 horizontal pixels
			//Disable cache if a sprite condition is used, because sprites are not on a 8x8 grid
			_cachedTile = hdPackTileInfo;
			_useCachedTile = true;
		}
	}
	return hdPackTileInfo;
}

template<uint32_t scale>
HdPackTileInfo* HdNesPack<scale>::GetMatchingTile(uint32_t x, uint32_t y, HdPpuTileInfo* tile, bool* disableCache)
{
	auto hdTile = _hdData->TileByKey.find(*tile);
	if(hdTile == _hdData->TileByKey.end()) {
		int32_t fallbackTileIndex = GetFallbackTile(tile->TileIndex);
		if(fallbackTileIndex >= 0) {
			int32_t orgIndex = tile->TileIndex;
			tile->TileIndex = fallbackTileIndex;
			hdTile = _hdData->TileByKey.find(*tile);
			if(hdTile == _hdData->TileByKey.end()) {
				hdTile = _hdData->TileByKey.find(tile->GetKey(true));
				if(hdTile == _hdData->TileByKey.end()) {
					tile->TileIndex = orgIndex;
				}
			}
		}

		if(hdTile == _hdData->TileByKey.end()) {
			hdTile = _hdData->TileByKey.find(tile->GetKey(true));
		}
	}

	if(hdTile != _hdData->TileByKey.end()) {
		for(HdPackTileInfo* hdPackTile : activeRules(hdTile->second)) {
            if(!hdPackTile){ if(disableCache)*disableCache=true; continue; }
			if(disableCache != nullptr && hdPackTile->ForceDisableCache) {
				*disableCache = true;
			}

			if(hdPackTile->MatchesCondition(x, y, tile)) {
				if(hdPackTile->NeedInit()) {
					hdPackTile->Init();
				}
				return hdPackTile;
			}
		}
	}

	return nullptr;
}

template<uint32_t scale>
void HdNesPack<scale>::DrawBackgroundLayer(uint8_t priority, uint32_t x, uint32_t y, uint32_t* outputBuffer, uint32_t screenWidth)
{
	HdBgConfig bgConfig = _bgConfig[(int)priority];
	if((int32_t)x >= bgConfig.BgMinX && (int32_t)x <= bgConfig.BgMaxX) {
		HdBackgroundInfo& bgInfo = _hdData->BackgroundsByPriority[bgConfig.BgPriority][bgConfig.BackgroundIndex];
		switch(bgInfo.BlendMode) {
			case HdPackBlendMode::Alpha: DrawCustomBackground<HdPackBlendMode::Alpha>(bgInfo, outputBuffer, x + bgConfig.BgScrollX, y + bgConfig.BgScrollY, screenWidth); break;
			case HdPackBlendMode::Add: DrawCustomBackground<HdPackBlendMode::Add>(bgInfo, outputBuffer, x + bgConfig.BgScrollX, y + bgConfig.BgScrollY, screenWidth); break;
			case HdPackBlendMode::Subtract: DrawCustomBackground<HdPackBlendMode::Subtract>(bgInfo, outputBuffer, x + bgConfig.BgScrollX, y + bgConfig.BgScrollY, screenWidth); break;
		}
	}
}

template<uint32_t scale>
void HdNesPack<scale>::GetPixels(uint32_t x, uint32_t y, HdPpuPixelInfo& pixelInfo, uint32_t* outputBuffer, uint32_t screenWidth)
{
	HdPackTileInfo* hdPackTileInfo = nullptr;
	HdPackTileInfo* hdPackSpriteInfo = nullptr;

	bool hasSprite = pixelInfo.SpriteCount > 0;
	bool renderOriginalTiles = ((_hdData->OptionFlags & (int)HdPackOptions::DontRenderOriginalTiles) == 0);
	if(pixelInfo.Tile.TileIndex != HdPpuTileInfo::NoTile) {
		hdPackTileInfo = GetCachedMatchingTile(x, y, &pixelInfo.Tile);
	}

	int lowestBgSprite = 999;

	DrawColor(_palette[pixelInfo.Tile.PpuBackgroundColor], outputBuffer, screenWidth);

	for(int i = 0; i < _activeBgCount[0]; i++) {
		DrawBackgroundLayer(HdNesPack::BehindBgSpritesPriority + i, x, y, outputBuffer, screenWidth);
	}

	if(hasSprite) {
		for(int k = pixelInfo.SpriteCount - 1; k >= 0; k--) {
			if(pixelInfo.Sprite[k].BackgroundPriority) {
				if(pixelInfo.Sprite[k].SpriteColorIndex != 0) {
					lowestBgSprite = k;
				}

				hdPackSpriteInfo = GetMatchingTile(x, y, &pixelInfo.Sprite[k]);
				if(hdPackSpriteInfo) {
					DrawTile(pixelInfo.Sprite[k], *hdPackSpriteInfo, outputBuffer, screenWidth);
				} else if(pixelInfo.Sprite[k].SpriteColorIndex != 0) {
					DrawColor(_palette[pixelInfo.Sprite[k].SpriteColor], outputBuffer, screenWidth);
				}
			}
		}
	}

	for(int i = 0; i < _activeBgCount[1]; i++) {
		DrawBackgroundLayer(HdNesPack::BehindBgPriority + i, x, y, outputBuffer, screenWidth);
	}

	if(hdPackTileInfo) {
		DrawTile(pixelInfo.Tile, *hdPackTileInfo, outputBuffer, screenWidth);
	} else if(renderOriginalTiles) {
		//Draw regular SD background tile
		if(pixelInfo.Tile.BgColorIndex != 0) {
			DrawColor(_palette[pixelInfo.Tile.BgColor], outputBuffer, screenWidth);
		}
	}

	for(int i = 0; i < _activeBgCount[2]; i++) {
		DrawBackgroundLayer(HdNesPack::BehindFgSpritesPriority + i, x, y, outputBuffer, screenWidth);
	}

	if(hasSprite) {
		for(int k = pixelInfo.SpriteCount - 1; k >= 0; k--) {
			if(!pixelInfo.Sprite[k].BackgroundPriority && lowestBgSprite > k) {
				hdPackSpriteInfo = GetMatchingTile(x, y, &pixelInfo.Sprite[k]);
				if(hdPackSpriteInfo) {
					DrawTile(pixelInfo.Sprite[k], *hdPackSpriteInfo, outputBuffer, screenWidth);
				} else if(pixelInfo.Sprite[k].SpriteColorIndex != 0) {
					DrawColor(_palette[pixelInfo.Sprite[k].SpriteColor], outputBuffer, screenWidth);
				}
			}
		}
	}

	for(int i = 0; i < _activeBgCount[3]; i++) {
		DrawBackgroundLayer(HdNesPack::ForegroundPriority + i, x, y, outputBuffer, screenWidth);
	}
}

template<uint32_t scale>
void HdNesPack<scale>::Process(HdScreenInfo* hdScreenInfo, uint32_t* outputBuffer, OverscanDimensions& overscan)
{
	_hdScreenInfo = hdScreenInfo;
	uint32_t hdScale = GetScale();
	uint32_t screenWidth = (NesConstants::ScreenWidth - overscan.Left - overscan.Right) * hdScale;

	OnBeforeApplyFilter();
	for(uint32_t i = overscan.Top, iMax = 240 - overscan.Bottom; i < iMax; i++) {
		OnLineStart(hdScreenInfo->ScreenTiles[i << 8], i);
		uint32_t bufferIndex = (i - overscan.Top) * screenWidth * hdScale;
		uint32_t lineStartIndex = bufferIndex;
		for(uint32_t j = overscan.Left, jMax = 256 - overscan.Right; j < jMax; j++) {
			GetPixels(j, i, hdScreenInfo->ScreenTiles[i * 256 + j], outputBuffer + bufferIndex, screenWidth);
			bufferIndex += hdScale;
		}

		ProcessGrayscaleAndEmphasis(hdScreenInfo->ScreenTiles[i * 256], outputBuffer + lineStartIndex, screenWidth);
	}
#ifdef LIBRETRO
  if constexpr(scale==2){
   auto& w=ThorWide::session;
   if(w.output&&!overscan.Left&&!overscan.Right&&!overscan.Top&&!overscan.Bottom&&w.locate(_console,hdScreenInfo)){
    // Only the two new margins are rendered. No synthetic objects, side
    // effects on the cartridge, or writes into Mesen's native screen array.
    auto* mapper=_console->GetMapper();
    auto* ppu=_console->GetPpu();
    // World-sized overlays use signed coordinates relative to the
    // active crop. Screen-sized HUD art stays in the original playfield.
    auto layer=[&](int level,int x,int y,uint32_t* dst){
     for(int i=0;i<_activeBgCount[level];i++){
      auto& cfg=_bgConfig[level*PriorityLevelsPerLayer+i];
      if(cfg.BackgroundIndex<0||cfg.BgMaxX<0)continue;
      auto& bg=_hdData->BackgroundsByPriority[cfg.BgPriority][cfg.BackgroundIndex];
      if(!bg.Data||bg.Data->Width<512)continue;
      int bx=x+cfg.BgScrollX,by=y+cfg.BgScrollY;
      if(by<0)continue;
      if(bg.Data->Width==512){
       if(bg.Data->PngName.find("DoorTransition")==string::npos)continue;
       bx=x<0?0:255;
      }else if(bg.Data->Width<=2048&&bg.Left==0){
       if(bx<0)bx+=256;
       if((bx+1)*2>int(bg.Data->Width))bx-=256;
      }
      if(bg.BlendMode==HdPackBlendMode::Alpha)DrawCustomBackground<HdPackBlendMode::Alpha>(bg,dst,bx,by,ThorWide::width);
      else if(bg.BlendMode==HdPackBlendMode::Add)DrawCustomBackground<HdPackBlendMode::Add>(bg,dst,bx,by,ThorWide::width);
      else DrawCustomBackground<HdPackBlendMode::Subtract>(bg,dst,bx,by,ThorWide::width);
     }
    };
    uint32_t palettes[4]={};
    for(int k=0;k<4;k++){
     palettes[k]=uint32_t(ppu->ReadPaletteRam(0))<<24;
     for(int i=1;i<=3;i++)palettes[k]|=uint32_t(ppu->ReadPaletteRam(k*4+i))<<(8*(3-i));
    }
    for(int y=0;y<240;y++){
     OnLineStart(hdScreenInfo->ScreenTiles[y<<8],y);
     for(int side=0;side<2;side++){
      int start=side?256:-ThorWide::side;
      HdPpuTileInfo tile{};
      HdPackTileInfo* replacement=nullptr;
      int low=0,high=0,pal=0;
      for(int x=start;x<start+ThorWide::side;x++){
       int wx;
       auto room=w.sample(x,wx);

       auto dst=w.output+y*2*ThorWide::width+(x+ThorWide::side)*2;
       if(!room){
        // A vertical shaft or unknown neighbour has no lateral playfield.
        // Continue the live outer wall tiles without copying any sprites.
        int edge=side?240+(x&15):(x&15);
        tile=hdScreenInfo->ScreenTiles[y*256+edge].Tile;
        replacement=tile.TileIndex>=0?GetMatchingTile(edge,y,&tile):nullptr;
       }else if(x==start||!(wx&7)){
        int col=(wx&255)/8,row=y/8;
        int addr=w.pattern+16*room->tiles[row*32+col];
        pal=room->palette(col,row);
        tile.TileIndex=mapper->GetPpuAbsoluteAddress(addr).Address/16;
        tile.PaletteColors=palettes[pal];
        tile.PpuBackgroundColor=palettes[pal]>>24;
        tile.OffsetY=y&7;tile.OffsetX=wx&7;
        low=mapper->DebugReadVram(addr+tile.OffsetY);
        high=mapper->DebugReadVram(addr+tile.OffsetY+8);
        // Keep condition lookups inside the native raster. The pack's
        // static terrain rules use the same palette and frame conditions.
        replacement=GetMatchingTile(side?248:8,y,&tile);
       }
       if(room)tile.OffsetX=wx&7;
       DrawColor(_palette[tile.PpuBackgroundColor],dst,ThorWide::width);
       layer(0,x,y,dst);
       layer(1,x,y,dst);
       int shift=7-tile.OffsetX;
       int value=room?(((low>>shift)&1)|(((high>>shift)&1)<<1)):tile.BgColorIndex;
       w.solid[y*342+x+43]=value;
       if(replacement)DrawTile(tile,*replacement,dst,ThorWide::width);
       else if(value)DrawColor(_palette[room?((palettes[pal]>>(8*(3-value)))&63):tile.BgColor],dst,ThorWide::width);
       layer(2,x,y,dst);
      }
     }
    }
    // Draw captured pieces at their signed positions. Visible objects only
    // extend past the edges. Rejected objects may straddle the centre seam.
    bool edgeDrawn=false;
    int count=(((*w.status==6)||_console->GetMemoryManager()->DebugRead(0x49)>=2)&&_console->GetMemoryManager()->DebugRead(0x1e)==3)?ThorWide::shown.n:0;
    for(int j=count-1;j>=0;j--){
     const auto& s=ThorWide::shown.pieces[j];
     HdPpuTileInfo tile{};
     int addr=s.pattern+s.tile*16,pal=16+(s.flags&3)*4;
     tile.TileIndex=mapper->GetPpuAbsoluteAddress(addr).Address/16;
     tile.PaletteColors=0xff000000u;
     for(int c=1;c<=3;c++)tile.PaletteColors|=uint32_t(ppu->ReadPaletteRam(pal+c))<<(8*(3-c));
     tile.HorizontalMirroring=s.flags&64;tile.VerticalMirroring=s.flags&128;
     tile.BackgroundPriority=s.flags&32;tile.PaletteOffset=pal;
     tile.PpuBackgroundColor=ppu->ReadPaletteRam(0);
     for(int y=std::max(s.y,0);y<std::min(s.y+8,240);y++){
      tile.OffsetY=tile.VerticalMirroring?7-(y-s.y):y-s.y;
      int lo=mapper->DebugReadVram(addr+tile.OffsetY),hi=mapper->DebugReadVram(addr+tile.OffsetY+8);
      for(int x=std::max(s.x,-43);x<std::min(s.x+8,299);x++){
       bool inside=x>=0&&x<256;
       if(inside&&(!s.hidden||hdScreenInfo->ScreenTiles[y*256+x].SpriteCount))continue;
       if(tile.BackgroundPriority&&(inside?hdScreenInfo->ScreenTiles[y*256+x].Tile.BgColorIndex:w.solid[y*342+x+43]))continue;
       auto dst=inside?outputBuffer+2*(y*screenWidth+x):w.output+2*(y*ThorWide::width+x+43);
       int stride=inside?screenWidth:ThorWide::width;
       tile.OffsetX=x-s.x;
       int shift=tile.HorizontalMirroring?tile.OffsetX:7-tile.OffsetX;
       int value=((lo>>shift)&1)|(((hi>>shift)&1)<<1);
       tile.SpriteColorIndex=value;
       tile.SpriteColor=ppu->ReadPaletteRam(value?pal+value:0);
       if(auto hd=GetMatchingTile(std::clamp(x,0,255),y,&tile)){
        DrawTile(tile,*hd,dst,stride);
        if(!inside&&!hd->IsFullyTransparent)edgeDrawn=true;
       }else if(value){
        DrawColor(_palette[tile.SpriteColor],dst,stride);
        if(!inside)edgeDrawn=true;
       }
      }
     }
    }
    if(_activeBgCount[3]){
     for(int y=0;y<240;y++){
      OnLineStart(hdScreenInfo->ScreenTiles[y<<8],y);
      for(int x=-43;x<0;x++)for(int dx:{x,x+299}){
       layer(3,dx,y,w.output+2*(y*ThorWide::width+dx+43));
      }
     }
    }
    if(edgeDrawn)*w.status|=256;
   }
  }
#endif

}

template<uint32_t scale>
void HdNesPack<scale>::ProcessGrayscaleAndEmphasis(HdPpuPixelInfo& pixelInfo, uint32_t* outputBuffer, uint32_t hdScreenWidth)
{
	//Apply grayscale/emphasis bits on a scanline level (less accurate, but shouldn't cause issues and simpler to implement)
	if(pixelInfo.Grayscale) {
		uint32_t* out = outputBuffer;
		for(uint32_t y = 0; y < scale; y++) {
			for(uint32_t x = 0; x < hdScreenWidth; x++) {
				uint32_t& rgbValue = out[x];
				uint8_t average = (((rgbValue >> 16) & 0xFF) + ((rgbValue >> 8) & 0xFF) + (rgbValue & 0xFF)) / 3;
				rgbValue = (rgbValue & 0xFF000000) | (average << 16) | (average << 8) | average;
			}
			out += hdScreenWidth;
		}
	}

	if(pixelInfo.EmphasisBits) {
		uint8_t emphasisBits = pixelInfo.EmphasisBits;
		double red = 1.0, green = 1.0, blue = 1.0;
		if(emphasisBits & 0x01) {
			//Intensify red
			red *= 1.1;
			green *= 0.9;
			blue *= 0.9;
		}
		if(emphasisBits & 0x02) {
			//Intensify green
			green *= 1.1;
			red *= 0.9;
			blue *= 0.9;
		}
		if(emphasisBits & 0x04) {
			//Intensify blue
			blue *= 1.1;
			red *= 0.9;
			green *= 0.9;
		}

		uint32_t* out = outputBuffer;
		for(uint32_t y = 0; y < scale; y++) {
			for(uint32_t x = 0; x < hdScreenWidth; x++) {
				uint32_t& rgbValue = out[x];

				rgbValue = 0xFF000000 |
					(std::min<uint16_t>((uint16_t)(((rgbValue >> 16) & 0xFF) * red), 255) << 16) |
					(std::min<uint16_t>((uint16_t)(((rgbValue >> 8) & 0xFF) * green), 255) << 8) |
					std::min<uint16_t>((uint16_t)((rgbValue & 0xFF) * blue), 255);
			}
			out += hdScreenWidth;
		}
	}
}

template HdNesPack<1>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<2>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<3>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<4>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<5>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<6>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<7>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<8>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<9>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
template HdNesPack<10>::HdNesPack(NesConsole* console, EmuSettings* settings, HdPackData* hdData);
