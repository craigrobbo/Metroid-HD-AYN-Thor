#include "MesenCE-master/Core/NES/HdPacks/ThorWide.h"
#include <fstream>
#include <cassert>
#include <cstdio>
using namespace ThorWide;
int main(int argc,char** argv){
 if(argc!=3)return 1;
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)),{});
 World c;assert(c.load(rom));
 int counts[]={0,88,46,21,37,42};
 Room r;
 for(int b=1;b<=5;b++){
  for(int i=0;i<counts[b];i++)assert(decode(rom,i,r,b));
  assert(!decode(rom,counts[b],r,b));
 }
 for(int a=0;a<5;a++)for(int y=0;y<32;y++){
  assert(c.select(a,y));assert(!c.at(-1)&&!c.at(8192));
  for(int x=0;x<8192;x+=127)if(auto cell=c.at(x))assert(cell==&c.rooms[x/256]);
 }
 assert(c.select(std::stoi(argv[2]),14));
 for(int x=2;x<=5;x++){
  auto cell=c.at(x*256);assert(cell);
  fwrite(cell->tiles.data(),1,960,stdout);fwrite(cell->attr.data(),1,64,stdout);
 }
 rom[0x5fc2]=rom[0x5fc3]=255;assert(!decode(rom,0,r));
 rom.resize(0x50000);assert(!c.load(rom));
}
