#include "MesenCE-master/Core/NES/HdPacks/ThorWide.h"
#include <fstream>
#include <cassert>
#include <cstdio>
using namespace ThorWide;
int main(int argc,char** argv){
 if(argc!=2)return 1;
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)),{});
 Corridor c;assert(c.load(rom));assert(!c.at(-1)&&!c.at(1024));
 for(int i=0;i<=768;i++){
  for(int x=-43;x<299;x++)if(auto r=c.at(i+x))assert(r==&c.rooms[(i+x)/256]);
 }
 for(auto &r:c.rooms){fwrite(r.tiles.data(),1,960,stdout);fwrite(r.attr.data(),1,64,stdout);}
 rom[0x5fc2]=rom[0x5fc3]=255;Room dummy;assert(!decode(rom,0,dummy));
 rom.resize(0x50000);assert(!c.load(rom));
}
