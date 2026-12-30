#pragma once
// Tab5 logical display coordinates (landscape 1280 x 720).
namespace touchkeys {
struct Rect {
  int x,y,w,h;
  bool contains(int px,int py) const {
    return px>=x && px<x+w && py>=y && py<y+h;
  }
};
struct Layout { int x,y,w,h,gap; };
inline Layout layout(bool full) {
  return full?Layout{1018,344,74,90,6}:Layout{966,113,90,100,6};
}
inline Rect button(int i,bool full) {
  auto l=layout(full);
  return {l.x+(i%3)*(l.w+l.gap),l.y+(i/3)*(l.h+l.gap),l.w,l.h};
}
inline int keyForIndex(int i){
  // Logical key 2 = Rain; key 1 = left half-width shift (-H).
  constexpr int keys[]={7,8,9,4,5,6,2,1,3};
  return i>=0&&i<9?keys[i]:0;
}
inline int keyAt(int x,int y,bool full) {
  for(int i=0;i<9;i++)if(button(i,full).contains(x,y))return keyForIndex(i);
  return 0;
}
inline Rect debugToggle(){return {1134,72,118,28};}
inline Rect themeToggle(bool full){return full?Rect{16,8,258,42}:Rect{453,8,150,42};}
inline Rect fullReturn(){return {1006,650,258,54};}
inline Rect fullDial(){return {290,10,700,700};}
}
