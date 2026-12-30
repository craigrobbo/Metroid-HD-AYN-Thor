#pragma once
#include <array>
#include <cstdint>
#include <vector>

// Optional Metroid HD 2.0 terrain extension. No game data is shipped here.
// All offsets refer to the already patched cartridge, excluding its iNES header.
namespace ThorWide {
constexpr int side=43, width=(256+2*side)*2, height=480;
struct Room {
 std::array<uint8_t,960> tiles{};
 std::array<uint8_t,64> attr{};
 int palette(int x,int y) const {
  return (attr[(y/4)*8+x/4] >> ((y&2)*2+(x&2)))&3;
 }
};
// The HD patch redirects the structure and metatile reads into a second
// bank. Do not switch the live mapper or reuse the stock game's data layout.
inline bool decode(const std::vector<uint8_t>& rom,int id,Room& room,int bankNum=1){
 constexpr int counts[]={0,88,46,21,37,42};
 constexpr int pointers[]={0,0x9fc2,0x9e07,0xa42c,0x9df7,0x9cf0};
 if(bankNum<1||bankNum>5||id>=counts[bankNum])return false;
 int area=bankNum*0x4000,baseOffset=area+7*0x4000;
 if(rom.size()!=0x60000 || id<0 || id>=128)return false;
 auto word=[&](int offset){return rom[offset]+256*rom[offset+1];};
 if(word(area+0x159a)!=pointers[bankNum] || word(area+0x159c)!=0x8400 || word(area+0x159e)!=0x8000)return false;
 const auto* bank=rom.data()+baseOffset;
 int pos=word(area+pointers[bankNum]-0x8000+2*id)-0x8000;
 if(pos<0x600||pos>=0x4000)return false;
 int base=bank[pos++];
 if(base>3)return false;
 room.tiles.fill(255);room.attr.fill(uint8_t(base*0x55));
 for(int object=0;object<128&&pos<0x4000;++object){
  int xy=bank[pos++];
  if(xy>=0xfd)return true;
  if(pos+2>0x4000||xy>=0xf0)return false;
  int index=bank[pos++],color=bank[pos++];
  int ptr=word(baseOffset+0x400+2*index)-0x8000;
  if(ptr<0x400||ptr>=0x4000||color>3)return false;
  for(int row=xy>>4;row<15;row++){
   if(ptr>=0x4000)return false;
   int code=bank[ptr++];
   if(code==255)break;
   int count=(code&15)?code&15:16;
   if(ptr+count>0x4000)return false;
   int col=(xy&15)+(code>>4);
   for(int t=0;t<count&&col+t<16;t++){
    int x=2*(col+t),y=2*row,offset=y*32+x,meta=bank[ptr+t]*4;
    if(offset>=0x3a0)break;
    for(int k=0;k<4;k++)room.tiles[offset+(k/2)*32+k%2]=bank[meta+k];
    if(color!=base){
     auto& a=room.attr[(y/4)*8+x/4];int shift=(y&2)*2+(x&2);
     a=uint8_t((a&~(3<<shift))|(color<<shift));
    }
   }
   ptr+=count;
  }
 }
 return false;
}
struct World {
 std::vector<uint8_t> rom;
 std::array<Room,32> rooms;
 std::array<bool,32> valid{};
 bool ok=false;
 int bank=0,row=-1;
 bool load(std::vector<uint8_t> bytes){
  bank=0;row=-1;valid.fill(false);rom=std::move(bytes);
  Room r;
  return ok=decode(rom,0,r);
 }
 bool select(int area,int y){
  if(!ok||area<0||area>=5||y<0||y>=32)return false;
  constexpr int banks[]={1,2,4,3,5};
  if(row==y&&bank==banks[area])return true;
  row=y;bank=banks[area];
  for(int x=0;x<32;x++){
   int id=rom[0x253e +row*32+x];
   valid[x]=decode(rom,id,rooms[x],bank);
  }
  return true;
 }
 const Room* at(int pixel)const{
  return pixel>=0&&pixel<8192&&valid[pixel/256]?&rooms[pixel/256]:nullptr;
 }
};
}
