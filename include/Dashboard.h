// Included after GNSS/USB definitions in main.cpp. All drawing runs in loop,
// never in the modem or USB daemon tasks. Network/USB logic stays unchanged.
#pragma once
#include "DisplayTheme.h"
#include "RuntimeConfig.h"
#include "JstClock.h"
namespace dash {
using theme::rgb;
static bool nightMode=false;
static theme::Palette palette=theme::day;
static const uint16_t &DASH_BG=palette.bg,&DASH_PANEL=palette.panel,&DASH_EDGE=palette.edge,
  &DASH_TEXT=palette.text,&DASH_MUTED=palette.muted,&DASH_GREEN=palette.green,
  &DASH_AMBER=palette.amber,&DASH_RED=palette.red,&DASH_CYAN=palette.cyan;
static uint16_t colors[]={DASH_CYAN,rgb(160,100,190),DASH_GREEN,DASH_AMBER,rgb(138,144,150),rgb(190,76,135),rgb(208,109,39),rgb(108,113,194),DASH_MUTED};
static const char symbols[]="GSECMJRI?";
static const char* sysLabel[]={"GPS","SBAS","GAL","BDS","IMES","QZSS","GLO","NAVIC","OTHER"};
static M5Canvas plot(&M5.Display);
static bool initialized=false, diagnostic=false, canvasReady=false, canvasTried=false;
static uint32_t graphAt=0;
static bool graphFirst=true;
static Sat sats[SatelliteView::CAP];
static Sat ranked[SatelliteView::CAP];
struct CellCache{char text[160]{};uint16_t color=0;bool valid=false;};
static CellCache cache[33];
static void clearCache(){for(auto &c:cache)c.valid=false;}
template<class Surface>
static void label(Surface& d,int x,int y,const char*s,int size,uint16_t fg=DASH_TEXT){
  bool japanese=false;for(const unsigned char*p=(const unsigned char*)s;*p;p++)if(*p>=0x80){japanese=true;break;}
  d.setTextColor(fg);d.setCursor(x,y);
  if(japanese){d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);d.print(s);d.setFont(&fonts::Font0);}
  else{d.setTextSize(size);d.print(s);}
}
static void cell(int key,int x,int y,int w,int h,const char*s,int size,uint16_t color=DASH_TEXT,uint16_t bg=DASH_PANEL){
  auto &c=cache[key];if(c.valid&&c.color==color&&!strcmp(c.text,s))return;
  c.valid=true;c.color=color;snprintf(c.text,sizeof(c.text),"%s",s);
  M5.Display.fillRect(x,y,w,h,bg);label(M5.Display,x,y,s,size,color);
}
// Single dedicated cached cell; redraw when the displayed time changes.
// Screen transitions clear the cache, modal redraws invalidate this cell.
static void clockBadge(int x,int y,int w,uint16_t bg,uint16_t fg,int size=2,bool showSeconds=true){
  char b[24];jstclock::display(b,sizeof(b),showSeconds);
  cell(32,x,y,w,size*8+2,b,size,fg,bg);
}
// A dedicated cache cell, separate from dashboard/guidance values.
static void bleBadge(int x,int y,int w,uint16_t bg){
  auto v=blekey::snapshot();char b[24];uint16_t c=DASH_AMBER;
  if(v.pin>=0)snprintf(b,sizeof(b),"PIN %06ld",(long)v.pin);
  else switch(v.state){
    case blekey::State::Ready:strcpy(b,"BLE ON");c=DASH_GREEN;break;
    case blekey::State::Failed:strcpy(b,"BLE ERR");c=DASH_RED;break;
    case blekey::State::Connecting:strcpy(b,"BLE PAIR");break;
    case blekey::State::Off:strcpy(b,"BLE OFF");c=DASH_MUTED;break;
    default:strcpy(b,"BLE WAIT");break;
  }
  cell(31,x,y,w,22,b,2,c,bg);
}
static bool setTheme(bool night){
  if(nightMode==night)return false;
  nightMode=night;palette=theme::palette(nightMode);
  colors[0]=DASH_CYAN;colors[2]=DASH_GREEN;colors[3]=DASH_AMBER;colors[8]=DASH_MUTED;
  M5.Display.setBrightness(palette.brightness);
  initialized=false;clearCache();graphFirst=true;return true;
}
static void toggleTheme(){setTheme(!nightMode);}
static void themeButton(int x,int y,int w){
  M5.Display.fillRoundRect(x,y,w,42,8,DASH_EDGE);
  label(M5.Display,x+9,y+11,nightMode?"夜モード":"昼モード",2,DASH_TEXT);
}
static void panel(int x,int y,int w,int h,const char*name){
  M5.Display.fillRoundRect(x,y,w,h,10,DASH_PANEL);
  M5.Display.drawRoundRect(x,y,w,h,10,DASH_EDGE);
  label(M5.Display,x+12,y+10,name,2,DASH_MUTED);
}
static void button(bool diag){
  M5.Display.fillRoundRect(1088,8,176,42,8,DASH_EDGE);
  label(M5.Display,1100,19,diag?"ダッシュボード":"診断",2,DASH_TEXT);
}
static void navButton(){
  M5.Display.fillRoundRect(870,8,200,42,8,DASH_EDGE);
  label(M5.Display,892,19,"ガイダンス",2,DASH_TEXT);
}
static void configButton(){M5.Display.fillRoundRect(430,8,105,42,8,DASH_EDGE);label(M5.Display,436,20,"GNSS設定",2,DASH_TEXT);}
static void openScreen(){
  auto&d=M5.Display;clearCache();d.fillScreen(diagnostic?TFT_BLACK:DASH_BG);
  if(diagnostic){memset(shown,0,sizeof(shown));d.setTextSize(2);label(d,12,20,"GNSS  v0.8.20-dev  診断",2,TFT_WHITE);button(true);navButton();themeButton(680,8,176);configButton();return;}
  label(d,16,18,"GNSS  /  RTK 状況",3);button(false);navButton();themeButton(680,8,176);configButton();
  panel(16,65,404,465,"位置");
  panel(432,65,408,465,"衛星配置");
  panel(852,65,412,465,"信号強度");
  panel(16,542,1248,162,"補正情報  /  接続状態");
  label(d,30,194,"緯度 / 経度",2,DASH_MUTED);
  label(d,30,284,"標高 / 速度",2,DASH_MUTED);
  label(d,30,361,"水平 / 垂直精度 (NAV-PVT)",2,DASH_MUTED);
  label(d,30,441,"FIX率 / 最新位置の経過時間",2,DASH_MUTED);
  if(!canvasTried){canvasTried=true;plot.setColorDepth(16);plot.setPsram(true);canvasReady=plot.createSprite(384,402)!=nullptr;}
  graphFirst=true;
}
template<class Surface>
static void sky(Surface&d,int ox,int oy,size_t n,uint32_t now){
  d.fillRect(ox,oy,384,402,DASH_PANEL);
  int cx=ox+192,cy=oy+171,r=145;
  for(int q=1;q<=3;q++)d.drawCircle(cx,cy,r*q/3,DASH_EDGE);
  d.drawLine(cx-r,cy,cx+r,cy,DASH_EDGE);d.drawLine(cx,cy-r,cx,cy+r,DASH_EDGE);
  label(d,cx-5,cy-r-18,"N",1,DASH_MUTED);label(d,cx-5,cy+r+7,"S",1,DASH_MUTED);
  label(d,cx+r+10,cy-4,"E",1,DASH_MUTED);label(d,cx-r-16,cy-4,"W",1,DASH_MUTED);
  unsigned plotted=0;
  for(size_t i=0;i<n;i++){
    const Sat&s=sats[i];if(s.az<0||s.el<0)continue;
    float a=s.az*0.01745329252f,rad=r*(90-s.el)/90.f;
    int x=cx+int(lroundf(sinf(a)*rad)),y=cy-int(lroundf(cosf(a)*rad));
    int sys=s.system<=OTHER?int(s.system):int(OTHER);
    uint16_t c=colors[sys];if(s.cno>0)d.fillCircle(x,y,7,c);else d.drawCircle(x,y,7,c);
    if(s.used)d.drawCircle(x,y,9,DASH_TEXT);
    char b[12];snprintf(b,sizeof(b),"%c%u",symbols[sys],unsigned(s.id));
    label(d,x+8,y-4,b,1,DASH_TEXT);++plotted;
  }
  char b[80];snprintf(b,sizeof(b),"%u plotted / %u SV   %s",plotted,unsigned(n),satelliteView.preferUbx(now)?"NAV-SAT":"GSV");
  label(d,ox+8,oy+331,b,2,DASH_TEXT);
  if(!n)label(d,ox+48,oy+153,"WAIT GSV / NAV-SAT",2,DASH_AMBER);
  const uint8_t groups[]={GPS,GAL,BDS,QZSS,GLO,SBAS,NAVIC,OTHER};
  for(int i=0;i<8;i++){
    int x=ox+10+(i%4)*95,y=oy+357+(i/4)*20,sys=groups[i];
    d.fillCircle(x+4,y+5,4,colors[sys]);label(d,x+12,y,sysLabel[sys],1,DASH_MUTED);
  }
}
template<class Surface>
static void bars(Surface&d,int ox,int oy,size_t n){
  d.fillRect(ox,oy,384,402,DASH_PANEL);
  size_t count=0;
  for(size_t i=0;i<n;i++)if(sats[i].cno>0)ranked[count++]=sats[i];
  std::sort(ranked,ranked+count,[](const Sat&a,const Sat&b){
    if(a.cno!=b.cno)return a.cno>b.cno;
    if(a.system!=b.system)return a.system<b.system;
    return a.id<b.id;
  });
  char b[64];snprintf(b,sizeof(b),"Top %u / %u tracked   dB-Hz",unsigned(count<15?count:15),unsigned(count));
  label(d,ox+6,oy+4,b,2,DASH_MUTED);
  label(d,ox+67,oy+29,"0",1,DASH_MUTED);label(d,ox+193,oy+29,"30",1,DASH_MUTED);label(d,ox+321,oy+29,"60",1,DASH_MUTED);
  for(size_t i=0;i<count&&i<15;i++){
    const Sat&s=ranked[i];int y=oy+44+int(i)*23,sys=s.system<=OTHER?int(s.system):int(OTHER);
    snprintf(b,sizeof(b),"%c%u",symbols[sys],unsigned(s.id));label(d,ox+6,y,b,2,DASH_TEXT);
    d.fillRect(ox+68,y+2,256,14,DASH_EDGE);
    int bar=(s.cno>60?60:int(s.cno))*256/60;
    if(bar)d.fillRect(ox+68,y+2,bar,14,colors[sys]);
    snprintf(b,sizeof(b),"%d",int(s.cno));label(d,ox+335,y,b,2,DASH_TEXT);
  }
  if(!count)label(d,ox+50,oy+170,"WAIT SIGNAL DATA",2,DASH_AMBER);
  label(d,ox+6,oy+392,"Strongest per SV; not per-band",1,DASH_MUTED);
}
static void renderGraphs(uint32_t now,bool connectedNow){
  const size_t n=connectedNow?satelliteView.snapshot(sats,now):0;
  if(canvasReady){
    sky(plot,0,0,n,now);plot.pushSprite(444,112);
    bars(plot,0,0,n);plot.pushSprite(866,112);
  }else{
    sky(M5.Display,444,112,n,now);bars(M5.Display,866,112,n);
  }
}
} // namespace dash
static bool guidanceMode=false;
static void dashboardTouch(){
  if(M5.Display.width()<1280||M5.Display.height()<720)return;
  if(!M5.Touch.getCount())return;
  auto t=M5.Touch.getDetail();
  if(t.wasPressed()&&t.y>=8&&t.y<50&&t.x>=680&&t.x<856){dash::toggleTheme();return;}
  if(t.wasPressed()&&t.y<58&&t.x>=870&&t.x<=1070){guidanceMode=true;return;}
  if(t.wasPressed()&&t.y<58&&t.x>=1088){
    dash::diagnostic=!dash::diagnostic;dash::initialized=false;
  }
}
static void drawDashboard(){
  using namespace dash;
  uint32_t now=millis();
  bool fresh=connected&&haveBytes&&now-lastRx<3000;
  bool pu=fresh&&pvt.received&&now-pvt.stamp<3000;
  bool ga=fresh&&gga.received&&now-gga.stamp<3000;
  Fix v=pu?pvt:gga;bool current=pu||ga;
  if(M5.Display.width()<1280||M5.Display.height()<720){drawDiagnostic();return;}
  if(!initialized){openScreen();initialized=true;}
  if(diagnostic){drawDiagnostic();bleBadge(540,18,134,TFT_BLACK);clockBadge(1088,56,176,TFT_BLACK,TFT_WHITE);return;}
  bleBadge(540,18,134,DASH_BG);
  char b[160];bool valid=current&&v.valid;
  uint16_t status=valid&&v.quality==4?DASH_GREEN:valid&&v.quality==5?DASH_AMBER:valid?DASH_CYAN:DASH_RED;
  cell(0,30,111,378,50,current?fixName(valid?v.quality:0):"WAIT / STALE",5,status);
  snprintf(b,sizeof(b),"%s   Used SV: %d",pu?"NAV-PVT":ga?"NMEA GGA":"--",current?v.sats:0);
  cell(1,30,167,378,22,b,2);
  if(valid)snprintf(b,sizeof(b),"%.8f",v.lat);else strcpy(b,"--");
  cell(2,30,218,378,28,b,3);
  if(valid)snprintf(b,sizeof(b),"%.8f",v.lon);else strcpy(b,"--");
  cell(3,30,248,378,28,b,3);
  double sp=pu&&valid?v.speed:fresh&&rmcSeen&&now-rmcStamp<3000?rmcSpeed:NAN;
  if(valid&&std::isfinite(v.h))snprintf(b,sizeof(b),"%.3f m",v.h);else strcpy(b,"-- m");
  cell(4,30,308,378,24,b,2);
  if(std::isfinite(sp))snprintf(b,sizeof(b),"%.2f km/h",sp);else strcpy(b,"-- km/h");
  cell(5,30,332,378,24,b,2);
  if(pu&&valid)snprintf(b,sizeof(b),"H %.3f m   V %.3f m",v.acc,v.vacc);
  else if(ga&&valid&&std::isfinite(v.hdop))snprintf(b,sizeof(b),"HDOP %.2f  (no H/V)",v.hdop);
  else strcpy(b,"--");
  cell(6,30,388,378,46,b,2);
  if(fixTime.receivedMs)snprintf(b,sizeof(b),"%.1f%%",fixTime.rate());else strcpy(b,"-- %");
  cell(7,30,465,378,32,b,3,DASH_GREEN);
  snprintf(b,sizeof(b),"Observed %.0f s  /  FIX %.0f s",fixTime.receivedMs/1000.0,fixTime.fixedMs/1000.0);
  cell(8,30,500,378,22,b,2,DASH_MUTED);
  clockBadge(700,552,210,DASH_PANEL,DASH_TEXT);
  cell(30,930,552,320,24,rtkcfg::statusName(rtkcfg::report.status),2,rtkcfg::loaded()?DASH_GREEN:DASH_AMBER);
  int ns=netState.load(),signal=csq.load();
  if(signal>=0&&signal<=31)snprintf(b,sizeof(b),"LTE / NTRIP: %s   RSSI %d dBm",netStateName(ns),-113+2*signal);
  else snprintf(b,sizeof(b),"LTE / NTRIP: %s   RSSI --",netStateName(ns));
  cell(9,30,580,1220,26,b,2,ns==NET_STREAM?DASH_GREEN:DASH_AMBER);
  uint32_t sent=lastSentAt.load(),age=now-sent;
  if(connected&&sent&&age<60000)snprintf(b,sizeof(b),"RTCM valid %lu   last type %lu   USB OUT %lu frames / %lu bytes   last TX %.1f s",
    (unsigned long)rtcmFrames.load(),(unsigned long)lastRtcmType.load(),(unsigned long)rtcmSentFrames.load(),(unsigned long)rtcmSentBytes.load(),age/1000.0);
  else snprintf(b,sizeof(b),"RTCM valid %lu   last type %lu   USB OUT %lu frames / %lu bytes   last TX --",
    (unsigned long)rtcmFrames.load(),(unsigned long)lastRtcmType.load(),(unsigned long)rtcmSentFrames.load(),(unsigned long)rtcmSentBytes.load());
  cell(10,30,608,1220,24,b,2);
  snprintf(b,sizeof(b),"CRC errors %lu   dropped %lu   TX errors %lu   USB RX %lu bytes   NMEA %lu   UBX %lu",
    (unsigned long)rtcmBadCrc.load(),(unsigned long)rtcmDropped.load(),(unsigned long)txErrors.load(),(unsigned long)bytesRx,(unsigned long)nmeaCount,(unsigned long)ubxCount);
  cell(11,30,635,1220,24,b,2,DASH_MUTED);
  snprintf(b,sizeof(b),"%s",linkText);cell(12,30,662,1220,26,b,2,connected?DASH_GREEN:DASH_AMBER);
  if(graphFirst||now-graphAt>=1000){graphFirst=false;graphAt=now;renderGraphs(now,fresh);}
}

