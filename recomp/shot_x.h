#pragma once
// Select the unique projection in [-128,384), containing the entire
// widescreen view. The other nametable can be either left or right.
static inline int shot_x(int scroll,int current,int nt,int x){
 return (x-scroll+256*((nt^current)&1)+640)%512-128;
}
