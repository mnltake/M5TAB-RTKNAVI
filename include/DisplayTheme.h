#pragma once
#include <stdint.h>
namespace theme {
constexpr uint16_t rgb(unsigned r,unsigned g,unsigned b){
  return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));
}
struct Palette {
  uint16_t bg,panel,edge,text,muted,green,amber,red,cyan,disabled;
  uint16_t face,rim,hub,blueDial,redDial,greenDial,greyDial,boxDial,floatDial;
  uint8_t brightness;
};
constexpr Palette day{
  rgb(223,232,239),rgb(249,251,253),rgb(202,218,229),rgb(23,42,56),rgb(63,83,99),
  rgb(17,117,56),rgb(153,88,0),rgb(195,34,35),rgb(0,100,156),rgb(229,235,240),
  rgb(248,250,252),rgb(184,199,210),rgb(22,38,51),rgb(0,103,185),rgb(208,32,36),
  rgb(22,132,65),rgb(93,111,127),rgb(227,235,241),rgb(181,107,0),255};
constexpr Palette night{
  rgb(4,8,14),rgb(12,20,30),rgb(28,43,58),rgb(173,188,201),rgb(115,134,151),
  rgb(72,183,110),rgb(225,166,46),rgb(225,82,82),rgb(52,160,207),rgb(19,26,35),
  rgb(16,24,33),rgb(44,60,75),rgb(75,91,103),rgb(61,155,225),rgb(236,92,82),
  rgb(72,183,110),rgb(131,148,161),rgb(25,37,48),rgb(225,166,46),45};
inline const Palette& palette(bool isNight){return isNight?night:day;}
}
