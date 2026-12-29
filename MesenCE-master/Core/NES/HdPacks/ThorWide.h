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
inline bool decode(const std::vector<uint8_t>& rom,int id,Room& room){
 if(rom.size()!=0x60000 || id<0 || id>=128)return false;
 auto word=[&](int offset){return rom[offset]+256*rom[offset+1];};
 if(word(0x559a)!=0x9fc2 || word(0x559c)!=0x8400 || word(0x559e)!=0x8000)return false;
 const auto* bank=rom.data()+0x20000;
 int pos=word(0x5fc2+2*id)-0x8000;
 if(pos<0x600||pos>=0x4000)return false;
 int base=bank[pos++];
 if(base>3)return false;
 room.tiles.fill(255);room.attr.fill(uint8_t(base*0x55));
 for(int object=0;object<128&&pos<0x4000;++object){
  int xy=bank[pos++];
  if(xy>=0xfd)return object!=0;
  if(pos+2>0x4000||xy>=0xf0)return false;
  int index=bank[pos++],color=bank[pos++];
  int ptr=word(0x20400+2*index)-0x8000;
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
struct Corridor {
 std::array<Room,4> rooms;
 bool ok=false;
 bool load(const std::vector<uint8_t>& rom){
  ok=false;
  if(rom.size()!=0x60000)return false;
  for(int i=0;i<4;i++){
   int id=rom[0x253e + 14*32+2+i];
   if(!decode(rom,id,rooms[i]))return false;
  }
  ok=true;return true;
 }
 // Coordinate is in original NES pixels relative to the first supported room.
 const Room* at(int pixel)const{
  return ok&&pixel>=0&&pixel<1024?&rooms[pixel/256]:nullptr;
 }
};
}
