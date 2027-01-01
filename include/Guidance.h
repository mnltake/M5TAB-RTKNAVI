// Included after Dashboard.h. All work occurs in the existing loop.
#pragma once
#include <Preferences.h>
#include "ABGeometry.h"
#include "AutoDirection.h"
#include "AnalogMeter.h"
#include "TouchKeypad.h"
#include "FieldPopup.h"
#include "RainPopup.h"
#include "WorkProfilePopup.h"
#include "WorkCoveragePopup.h"
namespace gnav {
using abnav::Geo;
using abnav::Result;
static abnav::Line lineAB;
static workprofile::Selection selected{};
static bool profileInitialized=false;
static abdir::Tracker direction;
static bool initialized=false,controlsDirty=true,oldUsable=false,oldFixed=false;
static uint32_t confirmAt=0;
static bool confirmNew=false,confirmLoad=false,confirmKeyA=false;
static uint32_t keyAAt=0;
static char notice[120]="Stop in a safe place. Register A, then B.";
static int oldMapKey=999999,oldMapLane=999999;
static bool oldMapReverse=false,oldMapLocked=false;
static M5Canvas meterCanvas(&M5.Display);
static bool showDebug=false;
static bool fullMeter=false,meterReady=false,meterDirty=true,meterPainted=false;
static int meterLayout=-1;
static char meterLastValue[40]="",meterLastReason[48]="";
static int meterLastAngle=999999;
static void say(const char*s){snprintf(notice,sizeof(notice),"%s",s);}
struct Live {
  bool fix=false,usable=false;
  hpepoch::Status status=hpepoch::Status::Stale;
  Geo pos{};
  double speed=NAN,hAcc=NAN,msl=NAN,vAcc=NAN,course=NAN,headAcc=NAN;
  uint32_t tow=0;
};
static Live live(uint32_t now){
  Live v;
  if(!connected||!haveBytes||now-lastRx>=hpepoch::GUIDANCE_MAX_AGE)return v;
  v.status=hpEpoch.status(now);
  if(v.status!=hpepoch::Status::Ready&&v.status!=hpepoch::Status::ReadyFloat)return v;
  const auto &pair=hpEpoch.pair;
  v.pos={pair.hp.lat,pair.hp.lon};v.speed=pair.pvt.speed;v.hAcc=pair.hp.hAcc;v.msl=pair.hp.h;v.vAcc=pair.hp.vAcc;v.course=pair.pvt.course;v.headAcc=pair.pvt.headAcc;
  v.tow=pair.hp.tow;v.usable=abnav::coordOk(v.pos);v.fix=v.usable&&pair.pvt.fix;
  if(!v.usable)v.status=hpepoch::Status::HpInvalid;
  return v;
}
static const char* reason(hpepoch::Status s){
  using S=hpepoch::Status;
  switch(s){
    case S::NoPvt:return "WAIT NAV-PVT";
    case S::NoHp:return "WAIT HPPOSLLH";
    case S::Stale:return "GNSS STALE";
    case S::NoFix:return "NOT RTK";
    case S::HpInvalid:return "HP POS INVALID";
    case S::WaitSync:return "WAIT iTOW MATCH";
    case S::Ready:return "HP RTK FIX";
    case S::ReadyFloat:return "HP RTK FLOAT";
  }
  return "WAIT GNSS";
}
static bool save(){
  if(!lineAB.hasB)return false;
  abnav::Stored s;s.widthCm=lineAB.baseWidthCm;s.a=lineAB.a;s.b=lineAB.b;
  Preferences p;if(!p.begin("abguide",false))return false;
  bool ok=p.putBytes("linehp", &s,sizeof(s))==sizeof(s);p.end();return ok;
}
static bool load(){
  abnav::Stored s{};
  Preferences p;if(!p.begin("abguide",true))return false;
  bool ok=p.getBytesLength("linehp")==sizeof(s)&&p.getBytes("linehp",&s,sizeof(s))==sizeof(s);
  p.end();if(!ok||!abnav::restore(lineAB,s))return false;direction.reset();return true;
}
static void invalidateMap(){oldMapKey=999999;oldMapLane=999999;meterDirty=true;}
static void markChanged(){controlsDirty=true;invalidateMap();}
static void updateDirection(const Live& v){
 if(direction.update(lineAB,v.usable,v.tow,v.speed,v.course,v.headAcc)){
  markChanged();say(lineAB.reverse?"AUTO: B -> A direction.":"AUTO: A -> B direction.");
 }
}
static void applyWidth(){
  lineAB.setDouble(false);
  lineAB.changeWidth(workprofile::defaultWidth(selected.operation)-lineAB.baseWidthCm);
  lineAB.locked=false;
  markChanged();
}
static void initProfile(){
  if(profileInitialized)return;
  profileInitialized=true;workprofile::Stored saved{};
  Preferences p;
  if(p.begin("workprofile",true)){
    bool ok=p.getBytesLength("selected")==sizeof(saved)&&p.getBytes("selected",&saved,sizeof(saved))==sizeof(saved);
    p.end();if(ok&&workprofile::validStored(saved))selected=saved.selection;
  }
  applyWidth();
}
static bool saveProfile(){
  workprofile::Stored v{};v.selection=selected;
  Preferences p;if(!p.begin("workprofile",false))return false;
  bool ok=p.putBytes("selected",&v,sizeof(v))==sizeof(v);p.end();return ok;
}
static touchkeys::Rect profileButton(){return fullMeter?touchkeys::Rect{1006,8,258,42}:touchkeys::Rect{16,8,420,42};}
static void drawProfileButton(){
  using namespace dash;auto r=profileButton();auto& d=M5.Display;
  d.fillRoundRect(r.x,r.y,r.w,r.h,8,DASH_EDGE);
  d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);d.setTextColor(DASH_TEXT);d.setCursor(r.x+9,r.y+7);
  d.print(workprofile::shortName(selected.machine));
  if(!fullMeter){d.print(" / ");d.print(workprofile::operationName(selected.operation));}
  d.setFont(&fonts::Font0);
}
static void action(int index,const Live &v,uint32_t now){
  confirmKeyA=false;
  if(index!=2)confirmNew=false;
  if(index!=4)confirmLoad=false;
  switch(index){
    case 0:
      if(lineAB.hasA){say("A is already set. Use NEW AB first.");break;}
      if(!v.fix){say("A rejected: fresh HP + PVT RTK FIX required.");break;}
      if(lineAB.setA(v.pos)){direction.reset();say("A registered. Move straight 20-50 m, then SET B.");}
      break;
    case 1:
      if(lineAB.hasB||!lineAB.hasA){say("Set A first; use NEW AB to replace a completed line.");break;}
      if(!v.fix){say("B rejected: fresh HP + PVT RTK FIX required.");break;}
      if(lineAB.setB(v.pos)){direction.reset();say("AB ready. Auto direction uses GNSS course.");}
      else say("B rejected: A-B distance must be 10 m to 5 km.");
      break;
    case 2:
      if(lineAB.hasA&&(!confirmNew||now-confirmAt>4000)){
        confirmNew=true;confirmAt=now;say("Tap NEW AB again to clear RAM line (saved line retained).");break;}
      lineAB.newAB();direction.reset();confirmNew=false;say("New field: stop and SET A.");break;
    case 3:
      say(save()?"AB and original width saved. Temporary shift / x2 not saved.":"SAVE failed: complete AB first / NVS error.");break;
    case 4:
      if(lineAB.hasA&&(!confirmLoad||now-confirmAt>4000)){
        confirmLoad=true;confirmAt=now;say("Tap LOAD again to replace current AB.");break;}
      confirmLoad=false;say(load()?"Saved HP AB loaded. Verify field & direction.":"No saved HP AB. Register A/B again.");break;
    case 5:
      if(lineAB.locked){lineAB.locked=false;say("AUTO: nearest parallel line.");}
      else if(v.usable&&lineAB.lockAt(v.pos))say("LOCK: selected pass held until AUTO or width change.");
      else say("LOCK requires a valid AB and fresh RTK.");
      break;
    case 6:lineAB.changeWidth(-10);say("Work width adjusted. AUTO line selection.");break;
    case 7:lineAB.changeWidth(-1);say("Work width adjusted.");break;
    case 8:lineAB.changeWidth(1);say("Work width adjusted.");break;
    case 9:lineAB.changeWidth(10);say("Work width adjusted. AUTO line selection.");break;
    case 10:direction.flip(lineAB);say("DIR: manual flip; auto resumes on next confirmed turn.");break;
    case 11: coverpopup::open();break;
  }
  markChanged();
}
// Rain uses the latest valid GNSS coordinates, not a saved AB line.
static void openRain(){
  uint32_t now=millis();auto v=live(now);
  if(v.usable){rainpopup::start(true,v.pos.lat,v.pos.lon);return;}
  bool fresh=connected&&haveBytes&&now-lastRx<3000;
  const Fix* f=nullptr;
  if(fresh&&pvt.received&&now-pvt.stamp<3000)f=&pvt;
  else if(fresh&&gga.received&&now-gga.stamp<3000)f=&gga;
  bool valid=f&&f->valid&&std::isfinite(f->lat)&&std::isfinite(f->lon)&&fabs(f->lat)<=90&&fabs(f->lon)<=180;
  rainpopup::start(valid,valid?f->lat:0,valid?f->lon:0);
}
static void keyAction(int key){
  if(key==2){confirmKeyA=confirmNew=confirmLoad=false;openRain();return;}
  if(key==3){
    if(fieldpopup::show){fieldpopup::close();meterDirty=true;}
    else {coverpopup::disarm();coverpopup::grid.needsField=true;heightpopup::beginFieldSearch();auto v=live(millis());confirmKeyA=confirmNew=confirmLoad=false;fieldpopup::start(v.usable,v.fix,v.pos.lat,v.pos.lon,selected);}
    return;
  }
  if(key!=7)confirmKeyA=false;
  uint32_t now=millis();
  Live v=live(now);
  confirmNew=confirmLoad=false;
  switch(key){
    case 7:
      if(!v.fix){confirmKeyA=false;say("Aset rejected: fresh RTK FIX required.");break;}
      if(lineAB.hasA&&(!confirmKeyA||now-keyAAt>4000)){
        confirmKeyA=true;keyAAt=now;say("Tap Aset again to replace A and clear B.");break;
      }
      confirmKeyA=false;
      if(lineAB.setA(v.pos)){direction.reset();say("Aset: A registered. Move straight, then tap Bset.");}
      break;
    case 8:action(1,v,now);return;
    case 9:
      if(v.fix&&lineAB.zeroAt(v.pos))say("Zero: current pass offset zeroed.");
      else say("Zero rejected: complete AB + fresh RTK FIX required.");
      break;
    case 4:lineAB.setDouble(false);say("S: original work width.");break;
    case 5:
      say(lineAB.setDouble(true)?"W: double work width.":"W rejected: double width exceeds 20 m.");
      break;
    case 6:direction.flip(lineAB);say("D: manual flip; auto resumes on next confirmed turn.");break;
    case 1:
      if(lineAB.shiftHalf(-1))say("-H: pass lines shifted LEFT by half width.");
      else say("-H rejected: register AB first.");
      break;
    default:return;
  }
  markChanged();
}
static void toggleFullMeter(){
  fullMeter=!fullMeter;
  initialized=false;meterDirty=true;confirmNew=confirmLoad=confirmKeyA=false;
}
// Physical input uses precisely the same keyAction guards as touchscreen.
// Modal dialogs consume keys; no underlying AB/work-history action leaks through.
static void physicalKey(blekey::Key k){
  using K=blekey::Key;
  if(!initialized&&!coverpopup::show)return;
  if(coverpopup::show){coverpopup::key(k,selected,millis());if(!coverpopup::show){initialized=false;dash::initialized=false;meterDirty=true;}return;}
  if(profilepopup::show){
    if(k==K::Enter){profilepopup::close();initialized=false;meterDirty=true;}
    return;
  }
  if(rainpopup::show){
    if(k==K::Enter){rainpopup::close();initialized=false;meterDirty=true;}
    else if(k==K::N1&&rainpopup::result.status!=rain::Status::Pending)openRain();
    return;
  }
  if(fieldpopup::show){
    if(k==K::Enter||k==K::N3){fieldpopup::close();meterDirty=true;}
    return;
  }
  if(k==K::N0||(k==K::Enter&&fullMeter)){toggleFullMeter();return;}
  int key=blekey::logical(k);
  if(key)keyAction(key);
}
static void touch(){
  if(!M5.Touch.getCount())return;
  auto t=M5.Touch.getDetail();if(!t.wasPressed())return;
  if(!initialized&&!coverpopup::show)return;
  if(coverpopup::show){coverpopup::touch(t.x,t.y,selected,millis());if(!coverpopup::show){initialized=false;dash::initialized=false;meterDirty=true;}return;}
  if(profilepopup::show){
    auto a=profilepopup::touch(t.x,t.y);
    if(a==profilepopup::Action::Apply){
      if(coverpopup::gpioMode&&(selected.machine!=profilepopup::pending.machine||selected.operation!=profilepopup::pending.operation))coverpopup::disarm();
      selected=profilepopup::pending;applyWidth();
      bool ok=saveProfile();say(ok?"Work profile saved. Default width applied.":"Work profile active, but flash save failed.");
      profilepopup::close();initialized=false;meterDirty=true;
    }else if(a==profilepopup::Action::Cancel){profilepopup::close();initialized=false;meterDirty=true;}
    return;
  }
  if(rainpopup::show){
    if(rainpopup::closeHit(t.x,t.y)){rainpopup::close();initialized=false;meterDirty=true;}
    else if(rainpopup::refreshHit(t.x,t.y)&&rainpopup::result.status!=rain::Status::Pending)openRain();
    return;
  }
  if(fieldpopup::show){
    if(fieldpopup::hitClose(t.x,t.y)||touchkeys::keyAt(t.x,t.y,fullMeter)==3){fieldpopup::close();meterDirty=true;}
    return;
  }
  if(profileButton().contains(t.x,t.y)){confirmNew=confirmLoad=confirmKeyA=false;profilepopup::start(selected);return;}
  if(touchkeys::themeToggle(fullMeter).contains(t.x,t.y)){
    dash::toggleTheme();initialized=false;meterDirty=true;
    confirmNew=confirmLoad=confirmKeyA=false;return;
  }
  // Keypad takes priority; gaps never change mode.
  if(fullMeter||!showDebug){
    int key=touchkeys::keyAt(t.x,t.y,fullMeter);
    if(key){keyAction(key);return;}
  }
  if(!fullMeter&&touchkeys::debugToggle().contains(t.x,t.y)){
    showDebug=!showDebug;
    initialized=false;confirmNew=confirmLoad=confirmKeyA=false;
    return;
  }
  if(fullMeter?(touchkeys::fullDial().contains(t.x,t.y)||
                touchkeys::fullReturn().contains(t.x,t.y)):
               abmeter::meterTap(t.x,t.y)){
    toggleFullMeter();
    return;
  }
  if(fullMeter)return;
  if(t.y<58&&t.x>=1088){
    guidanceMode=false;initialized=false;dash::initialized=false;confirmKeyA=false;
    if(meterReady)meterCanvas.deleteSprite();
    meterReady=false;meterLayout=-1;return;
  }
  for(int row=0;row<2;row++)for(int col=0;col<6;col++){
    int x=16+col*210,y=540+row*64;
    if(t.x>=x&&t.x<x+198&&t.y>=y&&t.y<y+54){
      action(row*6+col,live(millis()),millis());
      return;
    }
  }
}
static void drawButton(int col,int row,const char*s,bool available=true){
  int x=16+col*210,y=540+row*64;
  auto&d=M5.Display;d.fillRoundRect(x,y,198,54,8,available?dash::DASH_EDGE:dash::DASH_PANEL);
  dash::label(d,x+12,y+17,s,2,available?dash::DASH_TEXT:dash::DASH_MUTED);
}
static void controls(bool fixed,bool usable){
  drawButton(0,0,"SET A",!lineAB.hasA&&fixed);
  drawButton(1,0,"SET B",lineAB.hasA&&!lineAB.hasB&&fixed);
  drawButton(2,0,"NEW AB");
  drawButton(3,0,"SAVE",lineAB.hasB);
  drawButton(4,0,"LOAD");
  drawButton(5,0,lineAB.locked?"LOCK -> AUTO":"AUTO -> LOCK",lineAB.hasB&&(usable||lineAB.locked));
  drawButton(0,1,"WIDTH -10cm");
  drawButton(1,1,"WIDTH -1cm");
  drawButton(2,1,"WIDTH +1cm");
  drawButton(3,1,"WIDTH +10cm");
  char dir[24];snprintf(dir,sizeof(dir),"%s %s",direction.mode(),lineAB.reverse?"B -> A":"A -> B");drawButton(4,1,dir);
  drawButton(5,1,heightpopup::survey.recording?(coverpopup::grid.recording||coverpopup::armed?"MAP (BOTH)":"MAP (HGT)"):
    coverpopup::grid.recording?"MAP (REC)":coverpopup::armed?"MAP (ARM)":"WORK MAP");
}
static void drawKeypad(bool usable){
  using namespace dash;
  auto &d=M5.Display;
  static const char* labels[]={"Aset","Bset","Zero","S","W","D","Rain","-H","SHP"};
  for(int i=0;i<9;i++){
    int key=touchkeys::keyForIndex(i);
    auto r=touchkeys::button(i,fullMeter);
    bool available=true;
    if(key==7)available=usable;
    if(key==8)available=usable&&lineAB.hasA&&!lineAB.hasB;
    if(key==9)available=usable&&lineAB.hasB;
    if(key==1)available=lineAB.hasB;
    if(key==5)available=lineAB.baseWidthCm<=1000;
    bool selected=(key==4&&!lineAB.doubleWidth)||(key==5&&lineAB.doubleWidth);
    uint16_t fg=available?DASH_TEXT:DASH_MUTED;
    d.fillRoundRect(r.x,r.y,r.w,r.h,8,available?DASH_EDGE:palette.disabled);
    if(selected|| (key==7&&confirmKeyA))
      d.drawRoundRect(r.x,r.y,r.w,r.h,8,selected?DASH_CYAN:DASH_AMBER);
    const int len=int(strlen(labels[i])),size=len>=3?3:5;
    label(d,r.x+(r.w-len*6*size)/2,r.y+(r.h-8*size)/2,labels[i],size,selected?DASH_CYAN:fg);
  }
}
static void prepareMeter(){
  int mode=fullMeter?1:0;
  if(meterLayout==mode)return;
  if(meterReady)meterCanvas.deleteSprite();
  meterReady=false;meterLayout=mode;
  auto l=abmeter::layout(fullMeter);
  meterCanvas.setColorDepth(16);meterCanvas.setPsram(true);
  meterReady=meterCanvas.createSprite(l.w,l.h)!=nullptr;
}
static void open(){
  using namespace dash;
  initProfile();
  M5.Display.fillScreen(DASH_BG);clearCache();invalidateMap();meterPainted=false;
  prepareMeter();
  if(fieldpopup::show)fieldpopup::dirty=true;
  auto th=touchkeys::themeToggle(fullMeter);themeButton(th.x,th.y,th.w);
  drawProfileButton();
  if(fullMeter){
    panel(16,62,258,230,"");
    M5.Display.setFont(&fonts::lgfxJapanGothic_24);M5.Display.setTextSize(1);
    M5.Display.setTextColor(DASH_MUTED);M5.Display.setCursor(28,67);M5.Display.print(workprofile::operationName(selected.operation));M5.Display.setFont(&fonts::Font0);
    label(M5.Display,28,152,"SPEED",2,DASH_MUTED);
    label(M5.Display,28,226,"DIRECTION",2,DASH_MUTED);
    panel(1006,62,258,230,"PASS");
    label(M5.Display,1018,152,"GNSS",2,DASH_MUTED);
    label(M5.Display,1018,226,"H ACCURACY",2,DASH_MUTED);
    panel(16,310,258,394,"LINE SHIFT (A>B)");
    label(M5.Display,28,438,"LAST ACTION",2,DASH_MUTED);
    panel(1006,310,258,328,"KEYPAD");
    M5.Display.fillRoundRect(1006,650,258,54,8,DASH_EDGE);
    label(M5.Display,1026,668,"TAP TO RETURN",2,DASH_TEXT);
    initialized=true;controlsDirty=true;
    return;
  }

  M5.Display.fillRoundRect(1088,8,176,42,8,DASH_EDGE);
  label(M5.Display,1100,19,"DASHBOARD",2,DASH_TEXT);
  panel(16,65,310,465,"WORK  /  PASS");
  panel(338,65,604,465,"CROSS TRACK  /  TAP TO EXPAND");
  panel(954,65,310,465,showDebug?"POSITION":"KEYPAD");
  auto toggle=touchkeys::debugToggle();
  M5.Display.fillRoundRect(toggle.x,toggle.y,toggle.w,toggle.h,6,DASH_EDGE);
  label(M5.Display,toggle.x+9,toggle.y+6,showDebug?"KEYPAD":"DEBUG",2,DASH_TEXT);
  label(M5.Display,28,188,"SPEED",2,DASH_MUTED);
  label(M5.Display,28,260,"PARALLEL PASSES",2,DASH_MUTED);
  if(showDebug){
  label(M5.Display,966,102,"CURRENT P",2,DASH_MUTED);
  label(M5.Display,966,171,"POINT A",2,DASH_MUTED);
  label(M5.Display,966,240,"POINT B",2,DASH_MUTED);
  label(M5.Display,966,311,"AB OFFSET (A -> B)",2,DASH_MUTED);
  label(M5.Display,966,367,"PASS OFFSET (DIR)",2,DASH_MUTED);
  }
  controlsDirty=true;initialized=true;
}
template<class Surface>
static void centerText(Surface&d,int cx,int y,const char*s,int size,uint16_t fg){
  // Default 6x8 font, as used by the existing firmware.
  dash::label(d,cx-int(strlen(s))*3*size,y,s,size,fg);
}
template<class Surface>
static void dial(Surface&d,int ox,int oy,const abmeter::Reading&m,const char*message,bool full,bool floating){
  using namespace dash;
  const uint16_t FACE=palette.face,RIM=palette.rim,BLACK_DIAL=palette.hub,
    BLUE_DIAL=palette.blueDial,RED_DIAL=palette.redDial,GREEN_DIAL=palette.greenDial,
    GREY_DIAL=palette.greyDial,BOX_DIAL=palette.boxDial;
  const uint16_t needle=floating?palette.floatDial:GREEN_DIAL;
  auto l=abmeter::layout(full);
  auto S=[&](double v){return int(std::lround(v*l.scale));};
  d.fillRect(ox,oy,l.w,l.h,full?DASH_BG:DASH_PANEL);
  const int cx=ox+l.w/2,cy=oy+l.h/2;
  d.fillCircle(cx,cy,S(203),RIM);d.fillCircle(cx,cy,S(200),FACE);
  // Full scale -50..+50 cm. Zero up, positive to the right.
  // Separate blue/red arc segments, 1 degree resolution.
  for(int k=-135;k<135;k++){
    auto a=abmeter::polar(cx,cy,S(195),k),b=abmeter::polar(cx,cy,S(195),k+1);
    uint16_t c=k<0?BLUE_DIAL:RED_DIAL;
    d.drawLine(a.x,a.y,b.x,b.y,c);
    a=abmeter::polar(cx,cy,S(194),k);b=abmeter::polar(cx,cy,S(194),k+1);
    d.drawLine(a.x,a.y,b.x,b.y,c);
  }
  // 2 cm minor ticks, 10 cm numbered marks. Scale uses the exact same
  // angle conversion as the needle.
  for(int cm=-50;cm<=50;cm+=2){
    double a=cm*abmeter::SWEEP_DEG/abmeter::FULL_SCALE_CM;
    bool major=cm%10==0;
    uint16_t c=cm<0?BLUE_DIAL:cm>0?RED_DIAL:GREEN_DIAL;
    auto p=abmeter::polar(cx,cy,S(193),a),q=abmeter::polar(cx,cy,S(major?174:185),a);
    d.drawLine(p.x,p.y,q.x,q.y,c);
    if(major){
      char b[12];if(cm)snprintf(b,sizeof(b),"%+d",cm);else strcpy(b,"0");
      auto t=abmeter::polar(cx,cy,S(153),a);
      centerText(d,t.x,t.y-(full?12:8),b,full?3:2,c);
    }
  }
  if(m.valid){
    auto tip=abmeter::polar(cx,cy,S(169),m.angle);
    double a=m.angle*abmeter::METER_DEG_TO_RAD;
    int dx=int(std::lround(std::cos(a)*S(8))),dy=int(std::lround(std::sin(a)*S(8)));
    d.fillTriangle(cx-dx,cy-dy,cx+dx,cy+dy,tip.x,tip.y,needle);
    d.fillCircle(cx,cy,S(9),BLACK_DIAL);d.fillCircle(cx,cy,S(4),needle);
  }else{
    // No needle on invalid/missing RTK. Never draw a misleading zero.
    d.fillCircle(cx,cy,S(7),GREY_DIAL);
  }
  char b[40];abmeter::number(b,sizeof(b),m);
  // Reserve the lower portion of the dial for the unclamped signed reading.
  d.fillRoundRect(cx-S(120),cy+S(40),S(240),S(53),S(10),BOX_DIAL);
  uint16_t valueColor=!m.valid?GREY_DIAL:m.center?GREEN_DIAL:m.cm<0?BLUE_DIAL:RED_DIAL;
  int sz=full?(strlen(b)>9?5:6):(strlen(b)>9?3:4);
  centerText(d,cx,cy+S(40)+(S(53)-8*sz)/2,b,sz,valueColor);
  const char*status=!m.valid?message:m.over?"OVER RANGE":m.center?"ON LINE":m.cm<0?"LEFT OF LINE":"RIGHT OF LINE";
  centerText(d,cx,cy+S(105),status,full?3:2,valueColor);
  centerText(d,cx,cy+S(138),m.valid?(floating?"RTK FLOAT":"RTK FIX"):"GNSS ANTENNA",full?3:2,floating?palette.floatDial:GREY_DIAL);
}
// The full-screen clock lies INSIDE the dial sprite. Compose it before
// transferring the frame; never clear/repaint it as a second LCD operation.
template<class Surface>
static void paintFullClock(Surface& d,int originX,int originY,const char* text){
  constexpr int x=580,y=634,w=120,h=34;
  d.fillRect(x-originX,y-originY,w,h,dash::palette.face);
  d.setFont(&fonts::Font0);
  dash::label(d,x-originX,y-originY,text,4,dash::DASH_TEXT);
}
static void renderMeter(const Result&r,const char*msg,bool floating){
  auto v=abmeter::reading(r.valid,r.errorTravel);
  char value[40];abmeter::number(value,sizeof(value),v);
  int angle=v.valid?int(std::lround(v.angle*10)):999999;
  // Include CENTER/OVER state even when rounding gives the same value.
  char state[48];snprintf(state,sizeof(state),"%c%c%c:%s",v.center?'C':'-',v.over?'O':'-',floating?'F':'-',v.valid?"":msg);
  bool gaugeChanged=meterDirty||!meterPainted||angle!=meterLastAngle||strcmp(value,meterLastValue)||strcmp(state,meterLastReason);
  char clockText[24]{};
  auto& clock=dash::cache[32];
  bool clockChanged=false;
  if(fullMeter){
    jstclock::display(clockText,sizeof(clockText),false);
    clockChanged=!clock.valid||strcmp(clock.text,clockText)||clock.color!=dash::DASH_TEXT;
  }
  if(!gaugeChanged&&!clockChanged)return;
  if(gaugeChanged){
    meterDirty=false;meterLastAngle=angle;
    snprintf(meterLastValue,sizeof(meterLastValue),"%s",value);
    snprintf(meterLastReason,sizeof(meterLastReason),"%s",state);
  }
  auto l=abmeter::layout(fullMeter);
  if(meterReady){
    if(gaugeChanged)dial(meterCanvas,0,0,v,msg,fullMeter,floating);
    if(fullMeter)paintFullClock(meterCanvas,l.x,l.y,clockText);
    meterCanvas.pushSprite(l.x,l.y);
  }else{
    // Allocation failure fallback: still render both fields and cache minute.
    if(gaugeChanged)dial(M5.Display,l.x,l.y,v,msg,fullMeter,floating);
    if(fullMeter)paintFullClock(M5.Display,0,0,clockText);
  }
  meterPainted=true;
  if(fullMeter){
    clock.valid=true;clock.color=dash::DASH_TEXT;
    snprintf(clock.text,sizeof(clock.text),"%s",clockText);
  }
}
static void renderMap(const Result&r){
  using namespace dash;
  int pix=r.valid?int(std::lround(r.errorTravel/(lineAB.widthCm/100.0)*50.0)):0;
  if(pix>124)pix=124;
  if(pix< -124)pix=-124;
  int key=r.valid?pix:lineAB.hasB?1001:lineAB.hasA?1002:1003;
  if(key==oldMapKey&&r.lane==oldMapLane&&oldMapReverse==lineAB.reverse&&oldMapLocked==lineAB.locked)return;
  oldMapKey=key;oldMapLane=r.lane;oldMapReverse=lineAB.reverse;oldMapLocked=lineAB.locked;
  auto&d=M5.Display;d.fillRect(28,286,286,226,DASH_PANEL);
  const int cx=171;
  if(!lineAB.hasB){centerText(d,cx,375,lineAB.hasA?"SET B":"SET A",3,DASH_AMBER);return;}
  for(int i=-2;i<=2;i++){
    int x=cx+50*i,lane=r.lane+(lineAB.reverse?-i:i);
    d.drawLine(x,310,x,473,i==0?DASH_CYAN:DASH_EDGE);
    if(i==0)d.drawLine(x+1,310,x+1,473,DASH_CYAN);
    char b[12];if(r.valid)snprintf(b,sizeof(b),"%+d",lane);else strcpy(b,"--");
    centerText(d,x,292,b,1,i==0?DASH_CYAN:DASH_MUTED);
  }
  if(r.valid){
    d.drawLine(cx,391,cx+pix,391,DASH_AMBER);d.fillCircle(cx+pix,391,8,DASH_TEXT);
  }else centerText(d,cx,385,"PAUSED",2,DASH_RED);
  char dir[24];snprintf(dir,sizeof(dir),"%s %s",direction.mode(),lineAB.reverse?"B -> A":"A -> B");
  centerText(d,cx,490,dir,2,direction.manual?DASH_AMBER:DASH_MUTED);
}
static void coordRows(int key,int y,const Geo&g,bool valid){
  char b[40];if(valid)snprintf(b,sizeof(b),"LAT %.9f",g.lat);else strcpy(b,"LAT --");
  dash::cell(key,966,y,285,22,b,2);
  if(valid)snprintf(b,sizeof(b),"LON %.9f",g.lon);else strcpy(b,"LON --");
  dash::cell(key+1,966,y+22,285,22,b,2);
}
static void draw(){
  using namespace dash;
  uint32_t now=millis(); Live v=live(now); Result r;
  if(coverpopup::show){coverpopup::draw(v.fix,v.pos,lineAB,selected,now);return;}
  if(!initialized)open();
  if(confirmKeyA&&now-keyAAt>4000){confirmKeyA=false;controlsDirty=true;say("A replacement cancelled.");}
  if(fieldpopup::update()){
    const auto& f=fieldpopup::result;
    coverpopup::grid.load(f);
    heightpopup::select(f);
    controlsDirty=true;
    if(f.status==fields::Status::Found&&f.matches==1&&f.abValid){
      abnav::Line candidate=lineAB;
      if(candidate.setA({f.alat,f.alon})&&candidate.setB({f.blat,f.blon})){
        candidate.offsetM=fields::SHP_OFFSET_M*f.outsideSign; // ambiguous (0): original AB, no shift
        lineAB=candidate;direction.reset();fieldpopup::abLoaded=true;markChanged();
        say(f.outsideSign?"SHP: AB line shifted 15 cm outward.":"SHP: original AB loaded; exterior ambiguous, SHIFT 0 cm.");
      }
    }
  }
  updateDirection(v);
  if(profilepopup::show){
    bool repaint=profilepopup::dirty;profilepopup::draw();
    if(repaint)cache[32].valid=false;
    clockBadge(1000,20,240,DASH_BG,DASH_TEXT);return;
  }
  if(rainpopup::show){
    rainpopup::update();bool repaint=rainpopup::dirty;rainpopup::draw();
    if(repaint)cache[32].valid=false;
    clockBadge(990,90,240,DASH_BG,DASH_TEXT);return;
  }
  if(v.usable)r=lineAB.solve(v.pos);
  char b[160];
  const char*msg=!v.usable?reason(v.status):!lineAB.hasB?"REGISTER A / B":"OUT OF FIELD";
  if(fieldpopup::show)fieldpopup::draw();else renderMeter(r,msg,v.usable&&!v.fix);
  const uint16_t gnssColor=v.fix?DASH_GREEN:v.usable?DASH_AMBER:DASH_RED;
  if(fullMeter){
    // The normal clock is already in the dial frame. Only the SHP modal
    // can suppress that frame, so keep its independent clock update.
    if(fieldpopup::show)clockBadge(580,634,120,meterPainted?palette.face:DASH_BG,DASH_TEXT,4,false);
    bleBadge(28,680,234,DASH_PANEL);
    snprintf(b,sizeof(b),"%.2f m%s",lineAB.widthCm/100.0,lineAB.doubleWidth?" x2":"");
    cell(0,28,96,234,43,b,4,DASH_CYAN);
    if(std::isfinite(v.speed))snprintf(b,sizeof(b),"%.1f km/h",v.speed);else strcpy(b,"-- km/h");
    cell(1,28,178,234,30,b,3);
    snprintf(b,sizeof(b),"%s %s",direction.mode(),lineAB.reverse?"B -> A":"A -> B");
    cell(2,28,250,234,25,b,3,direction.manual?DASH_AMBER:DASH_TEXT);
    if(r.valid)snprintf(b,sizeof(b),"%+d %s",r.lane,lineAB.locked?"LOCK":"AUTO");else strcpy(b,"--");
    cell(3,1018,96,234,43,b,strlen(b)>9?3:4,DASH_CYAN);
    cell(4,1018,178,234,30,reason(v.status),2,gnssColor);
    if(v.usable)snprintf(b,sizeof(b),"%.3f m",v.hAcc);else strcpy(b,"-- m");
    cell(5,1018,250,234,25,b,3);
    snprintf(b,sizeof(b),"%+.1f cm",lineAB.offsetM*100);
    cell(6,28,345,234,37,b,3,DASH_CYAN);
    snprintf(b,sizeof(b),"A %s / B %s",lineAB.hasA?"SET":"--",lineAB.hasB?"SET":"--");
    cell(7,28,393,234,25,b,2,lineAB.hasB?DASH_GREEN:DASH_MUTED);
    // Wrap the latest action inside the left side panel, never over the dial.
    const char* p=notice;
    for(int i=0;i<9;i++){
      char row[20]={};
      while(*p==' ')++p;
      int n=int(strlen(p));if(n>19){n=19;int k=n;while(k>0&&p[k]!=' ')--k;if(k>0)n=k;}
      memcpy(row,p,n);p+=n;
      cell(17+i,28,465+24*i,234,22,row,2,DASH_TEXT);
    }
    if(controlsDirty||oldUsable!=v.usable||oldFixed!=v.fix){drawKeypad(v.fix);controlsDirty=false;oldUsable=v.usable;oldFixed=v.fix;}
    return;
  }
  if(v.usable)snprintf(b,sizeof(b),"%s | H %.3f m",reason(v.status),v.hAcc);else snprintf(b,sizeof(b),"%s",reason(v.status));
  clockBadge(760,75,164,DASH_PANEL,DASH_TEXT);
  cell(0,620,18,318,32,b,2,gnssColor,DASH_BG);
  bleBadge(940,18,138,DASH_BG);
  snprintf(b,sizeof(b),"%.2f m%s",lineAB.widthCm/100.0,lineAB.doubleWidth?" x2":"");
  cell(1,28,104,285,43,b,4,DASH_CYAN);
  if(r.valid)snprintf(b,sizeof(b),"PASS %+d  %s",r.lane,lineAB.locked?"LOCK":"AUTO");else strcpy(b,"PASS --");
  cell(2,28,151,285,29,b,strlen(b)>15?2:3);
  if(std::isfinite(v.speed))snprintf(b,sizeof(b),"%.1f km/h",v.speed);else strcpy(b,"-- km/h");
  cell(3,28,212,285,36,b,3,DASH_TEXT);
  if(showDebug){
  coordRows(4,124,v.pos,v.usable);
  coordRows(6,193,lineAB.a,lineAB.hasA);
  coordRows(8,262,lineAB.b,lineAB.hasB);
  if(r.valid)snprintf(b,sizeof(b),"%+.3f m",r.abOffset);else strcpy(b,"-- m");
  cell(10,966,333,285,28,b,3,DASH_CYAN);
  if(r.valid)snprintf(b,sizeof(b),"%+.3f m",r.errorTravel);else strcpy(b,"-- m");
  cell(11,966,389,285,28,b,3,DASH_CYAN);
  if(v.usable)snprintf(b,sizeof(b),"H %.3f m  dt %lu ms",v.hAcc,(unsigned long)hpEpoch.periodMs);
  else snprintf(b,sizeof(b),"PVT %lu  HP %lu",(unsigned long)hpEpoch.pvtCount,(unsigned long)hpEpoch.hpCount);
  cell(12,966,430,285,22,b,2,DASH_MUTED);
  if(v.usable)snprintf(b,sizeof(b),"iTOW %lu",(unsigned long)v.tow);
  else snprintf(b,sizeof(b),"RTK pairs %lu",(unsigned long)hpEpoch.pairCount);
  cell(13,966,454,285,22,b,2,DASH_MUTED);
  if(lineAB.hasB)snprintf(b,sizeof(b),"AB %.1f m",lineAB.length);else strcpy(b,"AB not set");
  cell(14,966,480,285,22,b,2,DASH_MUTED);
  snprintf(b,sizeof(b),"SHIFT %+.1f cm",lineAB.offsetM*100);
  cell(16,966,502,285,22,b,2,DASH_MUTED);
  }else{
    snprintf(b,sizeof(b),"A %s / B %s",lineAB.hasA?"SET":"--",lineAB.hasB?"SET":"--");
    cell(4,966,438,285,26,b,2,lineAB.hasB?DASH_GREEN:DASH_MUTED);
    snprintf(b,sizeof(b),"SHIFT %+.1f cm",lineAB.offsetM*100);
    cell(5,966,470,285,27,b,2,DASH_CYAN);
    cell(6,966,502,285,22,"Rain: WX / -H: SHIFT",2,DASH_MUTED);
  }
  renderMap(r);
  if(controlsDirty||oldUsable!=v.usable||oldFixed!=v.fix){controls(v.fix,v.usable);if(!showDebug)drawKeypad(v.fix);controlsDirty=false;oldUsable=v.usable;oldFixed=v.fix;}
  cell(15,16,675,1248,32,notice,2,DASH_TEXT,DASH_BG);
}
} // namespace gnav
// Tab cycles the four base screens. Modal dialogs stay open until their
// existing close/cancel actions; pending settings and SHP results are not lost.
static void nextScreen(){
  if(coverpopup::show||(guidanceMode&&(profilepopup::show||rainpopup::show||fieldpopup::show)))return;
  if(!guidanceMode){
    if(dash::diagnostic){dash::diagnostic=false;} // diagnostics -> dashboard
    else {guidanceMode=true;gnav::fullMeter=false;} // dashboard -> guidance
  }else if(!gnav::fullMeter){
    gnav::fullMeter=true; // guidance -> full screen
  }else{
    guidanceMode=false;dash::diagnostic=true;gnav::fullMeter=false;
    if(gnav::meterReady)gnav::meterCanvas.deleteSprite();
    gnav::meterReady=false;gnav::meterLayout=-1;
  }
  dash::initialized=false;gnav::initialized=false;gnav::meterDirty=true;
  gnav::confirmNew=gnav::confirmLoad=gnav::confirmKeyA=false;
}
static void physicalTheme(bool night){
  if(!dash::setTheme(night))return;
  gnav::initialized=false;gnav::meterDirty=true;
  gnav::confirmNew=gnav::confirmLoad=gnav::confirmKeyA=false;
  // Preserve modal contents, queries, and uncommitted profile choice.
  if(coverpopup::show)coverpopup::dirty=true;
  if(profilepopup::show)profilepopup::dirty=true;
  if(rainpopup::show)rainpopup::dirty=true;
  if(fieldpopup::show)fieldpopup::dirty=true;
}
static void physicalKey(blekey::Key key){
  if(M5.Display.width()<1280||M5.Display.height()<720)return;
  using K=blekey::Key;
  if(key==K::Tab){nextScreen();return;}
  if(key==K::Night||key==K::Day){physicalTheme(key==K::Night);return;}
  if(coverpopup::show){gnav::physicalKey(key);return;}
  if(key==K::Map){
    // A map overlay preserves the current base screen and recording state.
    // Do not cover an existing modal or abandon a pending SHP query.
    if(profilepopup::show||rainpopup::show||fieldpopup::show)return;
    gnav::initProfile();
    gnav::confirmNew=gnav::confirmLoad=gnav::confirmKeyA=false;
    coverpopup::open();return;
  }
  if(guidanceMode)gnav::physicalKey(key);
  // On dashboard/diagnostics, only 0 may enter guidance. No AB actions.
  else if(key==K::N0){guidanceMode=true;gnav::initialized=false;}
}
static void screenTouch(){
  if(coverpopup::show||guidanceMode)gnav::touch();else dashboardTouch();
}
static void draw(){
  // Preserve original FIX-rate observation across both screens.
  uint32_t now=millis();
  bool fresh=connected&&haveBytes&&now-lastRx<3000;
  bool pu=fresh&&pvt.received&&now-pvt.stamp<3000;
  bool ga=fresh&&gga.received&&now-gga.stamp<3000;
  Fix v=pu?pvt:gga;
  fixTime.sample(now,pu||ga,(pu||ga)&&v.valid&&v.quality==4);
  auto sample=gnav::live(now);
  gnav::updateDirection(sample);
  coverpopup::grid.sample(sample.fix,sample.pos,sample.tow,now,sample.speed,gnav::lineAB.baseWidthCm,gnav::selected);
  heightpopup::vacc=sample.vAcc;
  heightpopup::survey.sample(sample.fix,sample.pos,sample.msl,sample.vAcc,sample.tow,heightpopup::maxVAccCm);
  if(heightpopup::poll())coverpopup::dirty=true;
  coverpopup::serviceEnd(now);
#if RTK_GNSS_CONFIG
  if(configOverlayDraw())return;
#endif
  if(coverpopup::show)coverpopup::draw(sample.fix,sample.pos,gnav::lineAB,gnav::selected,now);
  else if(guidanceMode)gnav::draw();else drawDashboard();
}

