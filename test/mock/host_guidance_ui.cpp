#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include "UbxHpEpoch.h"
#include "DisplayTheme.h"
#include "SatelliteView.h"
#include "FieldQuery.h"
#include "WorkHistoryData.h"
#include "HeightMap.h"
namespace worklog {struct Reply{uint32_t token;Status status;}; int64_t nowMs(){return 1700000000000LL;} bool poll(Reply&){return false;}
 static unsigned endCalls=0;static Summary lastSummary{};static bool endReady=false;static uint32_t endToken=0;
 Status submitEnd(uint32_t token,const char*,int64_t,workprofile::Selection,const Summary& s){++endCalls;lastSummary=s;endToken=token;endReady=true;return Status::Pending;}
 bool pollEnd(Reply& r){if(!endReady)return false;endReady=false;r={endToken,Status::Sent};return true;}
}
namespace fonts {static int lgfxJapanGothic_24,Font0;}
namespace sdfields {
 static uint32_t htoken=0,hsavedRecord=0;static bool hready=false,hbusy=false,hfail=false;
 bool requestHeight(uint32_t token,int64_t,const heightmap::Survey* h){assert(h->saving);if(hbusy)return false;htoken=token;hsavedRecord=h->record;hready=true;return true;}
 bool pollHeight(heightmap::SaveReply& r){if(!hready)return false;hready=false;r.token=htoken;r.status=hfail?heightmap::SaveStatus::Failed:heightmap::SaveStatus::Saved;return true;}
 struct Response {uint32_t token;fields::Result result;worklog::Status logStatus=worklog::Status::Pending;};
 static Response pending{};static bool available=false;static bool abValid=true;static unsigned matches=1;static int8_t outsideSign=-1;static double alat=35.00001;
 static workprofile::Selection selection{};
 bool request(double,double,uint32_t token,int64_t,workprofile::Selection current){selection=current;pending.token=token;pending.result=fields::Result{};pending.result.status=fields::Status::Found;pending.result.abValid=abValid;pending.result.outsideSign=outsideSign;pending.result.matches=matches;pending.result.alat=alat;pending.result.alon=136.900001;pending.result.blat=35.00031;pending.result.blon=136.900001;strcpy(pending.result.lot,"TEST");strcpy(pending.result.area,"100.0");available=true;return true;}
 bool poll(Response& r){if(!available)return false;r=pending;available=false;return true;}
}
#include <atomic>
struct Display {
 template<class... A> void fillRect(A...){}
 template<class... A> void fillRoundRect(A...){}
 template<class... A> void drawRoundRect(A...){}
 template<class... A> void fillScreen(A...){}
 template<class... A> void drawLine(A...){}
 template<class... A> void fillCircle(A...){}
 template<class... A> void fillTriangle(A...){}
 template<class... A> void drawCircle(A...){}
 template<class... A> void setTextSize(A...){}
 template<class... A> void setFont(A...){}
 template<class... A> void setTextColor(A...){}
 unsigned clockWrites=0;
 void setCursor(int x,int y){if((x==580&&y==634)||(x==290&&y==624))++clockWrites;}
 template<class... A> void print(A...){}
 int brightness=0;
 void setBrightness(int v){brightness=v;}
 int width(){return 1280;} int height(){return 720;}

};
struct M5Canvas:Display {
 M5Canvas(Display*){} void setColorDepth(int){} void setPsram(bool){}
 void* createSprite(int,int){return this;} void deleteSprite(){} unsigned pushes=0,clockAtPush=0;void pushSprite(int,int){++pushes;clockAtPush=clockWrites;}
};
struct TouchDetail { int x,y; bool wasPressed(){return true;} };
struct Touch { TouchDetail t; int getCount(){return 1;} TouchDetail getDetail(){return t;} };
struct {::Display Display; ::Touch Touch;} M5;
constexpr uint16_t TFT_BLACK=0,TFT_WHITE=65535;
bool connected=true,haveBytes=true;
uint32_t lastRx=100,now=100;
uint32_t millis(){return now;}
hpepoch::Epoch hpEpoch;
struct Fix {bool received=false,valid=false;int quality=0,sats=0;double lat=NAN,lon=NAN,h=NAN,hdop=NAN,acc=NAN,vacc=NAN,speed=NAN;uint32_t stamp=0;};
Fix pvt,gga;
FixTime fixTime;
SatelliteView satelliteView;
char shown[12][170]{},linkText[96]{};
uint32_t bytesRx=0,nmeaCount=0,ubxCount=0,rmcStamp=0;
double rmcSpeed=NAN;bool rmcSeen=false;
constexpr int NET_STREAM=1;
std::atomic<int> netState{0},csq{0};
std::atomic<uint32_t> lastSentAt{0},rtcmFrames{0},lastRtcmType{0},rtcmSentFrames{0},rtcmSentBytes{0},rtcmBadCrc{0},rtcmDropped{0},txErrors{0};
const char* fixName(int q){return q==4?"FIX":q==5?"FLOAT":"NO FIX";}
const char* netStateName(int){return "TEST";}
void drawDiagnostic(){}
#include "RainData.h"
namespace rain { static Job last{}; Status submit(Job j){last=j;return Status::NoAppId;} bool poll(Reply&){return false;} }
#include "BleKeyInput.h"
namespace blekey { Snapshot snapshot(){return {State::Ready,-1};} }
#include "Dashboard.h"
// Reproduce the Arduino.h macro while compiling the complete UI.
#define bit(b) (1UL << (b))
#include "GnssConfig.h"
static gnsscfg::Controller gnssConfig;
#define RTK_GNSS_CONFIG 1
static bool configOverlayDraw();
#include "Guidance.h"
#include "GnssConfigPopup.h"
static bool configOverlayDraw(){if(!gnsspopup::show)return false;gnsspopup::draw();return true;}
#ifdef WEB_HOST_TEST
static struct {template<class... A> void printf(const char*,A...){} void println(const char*){}} Serial;
#include "WebDisplay.h"
#endif
static void tap(int x,int y){M5.Touch.t={x,y};gnav::touch();gnav::draw();}
static void key(int k){int idx=(7-k)/3; // use actual layout mapping
 for(int i=0;i<9;i++)if(touchkeys::keyForIndex(i)==k){auto r=touchkeys::button(i,gnav::fullMeter);tap(r.x+r.w/2,r.y+r.h/2);return;}
 (void)idx;assert(false);
}
static void fix(double lat,double lon,bool floating=false,double speed=0,double course=0,double headAcc=5){
 hpEpoch.pvt={true,!floating,now,now,speed,course,floating,headAcc};
 hpEpoch.hp={true,true,now,now,lat,lon,0,.01,.02};
 hpEpoch.pair={true,hpEpoch.pvt,hpEpoch.hp};lastRx=now;
}
static void testPassLines(){
 fields::MapGeometry g;
 g.origin={35,136.9};g.parts=2;g.count=10;g.starts[1]=5;g.starts[2]=10;
 fields::MapVertex verts[]={{0,0},{10,0},{10,10},{0,10},{0,0},
                           {4,4},{6,4},{6,6},{4,6},{4,4}};
 memcpy(g.vertices,verts,sizeof(verts));
 abnav::Line ab;assert(ab.setA(g.origin)&&ab.setB({35.0003,136.9}));
 ab.offsetM=1;
 coverage::PassFrame p;assert(p.init(g,ab)&&p.first==0&&p.last==4);
 assert(p.stride(10)==1&&p.stride(.5)==3);
 auto pc=p.count(g,true,2);assert(pc.total==5&&pc.number==3);
 pc=p.count(g,true,10);assert(pc.total==5&&pc.number==0);
 int count=0;double length=0;
 p.segments(g,2,[&](abnav::Vec a,abnav::Vec b){
  assert(fabs(a.e-5)<1e-6&&fabs(b.e-5)<1e-6);
  assert((a.n<1e-6&&fabs(b.n-4)<1e-6)||(fabs(a.n-6)<1e-6&&fabs(b.n-10)<1e-6));
  length+=hypot(b.e-a.e,b.n-a.n);++count;
 });
 assert(count==2&&fabs(length-8)<1e-6);
 count=0;p.segments(g,1,[&](abnav::Vec a,abnav::Vec b){assert(fabs(a.e-3)<1e-6&&fabs(b.n-a.n-10)<1e-6);++count;});assert(count==1);
 assert(ab.setDouble(true));ab.reverse=true;
 assert(p.init(g,ab)&&p.first==0&&p.last==2);
 count=0;p.segments(g,1,[&](abnav::Vec a,abnav::Vec b){assert(fabs(a.e-5)<1e-6);++count;});assert(count==2);
 ab.offsetM=100;assert(p.init(g,ab)&&p.last<0);
 ab.newAB();assert(!p.init(g,ab));
}
int main(){
 testPassLines();
 char clockText[16];jstclock::format(true,1700000000,clockText,sizeof(clockText),false);
 assert(!strcmp(clockText,"07:13"));
 jstclock::format(true,1700000039,clockText,sizeof(clockText),false);assert(!strcmp(clockText,"07:13"));
 jstclock::format(true,1700000040,clockText,sizeof(clockText),false);assert(!strcmp(clockText,"07:14"));
 jstclock::format(true,1700000000,clockText,sizeof(clockText));assert(!strcmp(clockText,"07:13:20"));
 drawDashboard();assert(!strcmp(dash::cache[32].text,"--:--:--"));
 M5.Touch.t={700,25};dashboardTouch();drawDashboard();assert(dash::nightMode&&M5.Display.brightness==theme::night.brightness);
 dashboardTouch();drawDashboard();assert(!dash::nightMode&&M5.Display.brightness==theme::day.brightness);
 M5.Touch.t={900,25};dashboardTouch();assert(guidanceMode);
 fix(35,136.9);gnav::draw();assert(gnav::lineAB.widthCm==193);
 // Normal-sized work selector: cancel, switch to planter (forced Plant), then restore tractor.
 tap(200,25);assert(profilepopup::show);tap(100,150);assert(profilepopup::pending.operation==workprofile::Plant);
 tap(150,665);assert(!profilepopup::show&&gnav::selected.machine==workprofile::YanmarWheel);
 tap(200,25);tap(100,150);tap(1100,665);
 assert(!profilepopup::show&&gnav::selected.machine==workprofile::Planter&&gnav::lineAB.widthCm==180);
 tap(200,25);tap(100,318);tap(1100,665);
 assert(gnav::selected.machine==workprofile::YanmarWheel&&gnav::lineAB.widthCm==193);
 key(7);assert(gnav::lineAB.hasA);
 now+=200;fix(35.0003,136.9);key(8);assert(gnav::lineAB.hasB);
 tap(640,360);assert(gnav::fullMeter);
 key(5);assert(gnav::lineAB.widthCm==386&&gnav::fullMeter);
 key(5);assert(gnav::lineAB.widthCm==386);
 key(2);assert(rainpopup::show&&gnav::lineAB.offsetM==0&&rain::last.lat==35.0003);tap(1140,40);assert(!rainpopup::show&&gnav::fullMeter);
 key(1);assert(std::abs(gnav::lineAB.offsetM+1.93)<1e-9);
 key(6);assert(gnav::lineAB.reverse);
 key(9);assert(std::abs(gnav::lineAB.solve(gnav::live(now).pos).errorTravel)<.001);
 key(3);assert(gnav::fullMeter&&gnav::lineAB.widthCm==386&&fieldpopup::show);assert(sdfields::selection.machine==workprofile::YanmarWheel&&sdfields::selection.operation==workprofile::Till1);
 assert(fieldpopup::result.status==fields::Status::Found&&fieldpopup::abLoaded);
 assert(gnav::lineAB.a.lat==35.00001&&gnav::lineAB.b.lat==35.00031&&!gnav::lineAB.reverse&&!gnav::lineAB.locked&&gnav::lineAB.offsetM==-.15);
 key(4);assert(gnav::lineAB.widthCm==386&&fieldpopup::show);
 tap(640,465);assert(!fieldpopup::show&&gnav::fullMeter);
 key(3);assert(fieldpopup::abLoaded&&gnav::lineAB.offsetM==-.15);tap(640,465);
 sdfields::outsideSign=1;key(3);assert(fieldpopup::abLoaded&&gnav::lineAB.offsetM==.15);tap(640,465);
 sdfields::outsideSign=0;sdfields::alat=35.00002;key(3);
 assert(fieldpopup::abLoaded&&gnav::lineAB.offsetM==0&&gnav::lineAB.a.lat==35.00002&&gnav::lineAB.widthCm==386&&!gnav::lineAB.locked&&!gnav::lineAB.reverse);tap(640,465);
 sdfields::outsideSign=-1;
 tap(100,25);assert(dash::nightMode&&gnav::fullMeter&&M5.Display.brightness==theme::night.brightness);
 tap(1094,350);assert(gnav::fullMeter); // gap
 tap(1130,675);assert(!gnav::fullMeter);
 tap(1175,85);assert(gnav::showDebug);
 key(4);assert(gnav::lineAB.widthCm==386); // hidden keys
 tap(1175,85);assert(!gnav::showDebug);
 key(4);assert(gnav::lineAB.widthCm==193);
 tap(50,630);assert(gnav::lineAB.widthCm==183);
 tap(260,630);assert(gnav::lineAB.widthCm==182);
 tap(470,630);assert(gnav::lineAB.widthCm==183);
 tap(680,630);assert(gnav::lineAB.widthCm==193);
 tap(500,25);assert(!dash::nightMode&&!gnav::fullMeter);
 // FLOAT guidance remains live but can't overwrite A/B or zero.
 now+=200;fix(35.00015,136.900003,true);gnav::draw();
 assert(gnav::live(now).usable&&!gnav::live(now).fix&&gnav::lineAB.solve(gnav::live(now).pos).valid);
 double shift=gnav::lineAB.offsetM;key(9);assert(gnav::lineAB.offsetM==shift);
 key(7);assert(gnav::lineAB.hasB&&!gnav::confirmKeyA);
 tap(640,360);assert(gnav::fullMeter);key(2);assert(rainpopup::show&&gnav::lineAB.offsetM==shift);tap(1140,40);
 tap(1130,675);assert(!gnav::fullMeter);

 sdfields::abValid=false;double savedLat=gnav::lineAB.a.lat;key(3);
 assert(fieldpopup::show&&!fieldpopup::abLoaded&&gnav::lineAB.a.lat==savedLat);tap(640,465);
 sdfields::abValid=true;sdfields::matches=2;key(3);
 assert(!fieldpopup::abLoaded&&gnav::lineAB.a.lat==savedLat);tap(640,465);
 // Automatic direction in model/UI, including FLOAT, no change to AB/width/shift.
 sdfields::matches=1;
 auto original=gnav::lineAB;
 for(int i=0;i<3;i++){now+=200;fix(35.00015,136.900003,true,3,0);gnav::draw();}
 assert(gnav::direction.confirmed==1&&!gnav::lineAB.reverse);
 key(6);assert(gnav::lineAB.reverse&&gnav::direction.manual);
 for(int i=0;i<4;i++){now+=200;fix(35.00015,136.900003,true,3,0);gnav::draw();}
 assert(gnav::lineAB.reverse&&gnav::direction.manual);
 key(6);assert(!gnav::lineAB.reverse&&!gnav::direction.manual);
 for(int i=0;i<3;i++){now+=200;fix(35.00015,136.900003,true,3,180);gnav::draw();}
 assert(gnav::lineAB.reverse&&!gnav::direction.manual);
 assert(gnav::lineAB.offsetM==original.offsetM&&gnav::lineAB.widthCm==original.widthCm&&gnav::lineAB.a.lat==original.a.lat&&gnav::lineAB.b.lat==original.b.lat);
 now+=1000;key(3);assert(fieldpopup::show&&fieldpopup::result.status==fields::Status::NoPosition);tap(640,465);assert(!fieldpopup::show);key(7);assert(gnav::lineAB.hasB); // stale
 fix(35,136.9);key(7);assert(gnav::lineAB.hasB);key(7);assert(!gnav::lineAB.hasB);
 // Select from full meter without losing A/B; verify all settings still active, width default.
 tap(640,360);assert(gnav::fullMeter);
 tap(1140,25);assert(profilepopup::show);tap(120,400); // Yanmar Delta
 tap(800,112+4*67+20);tap(1100,663);
 assert(gnav::selected.machine==workprofile::YanmarDelta&&gnav::selected.operation==workprofile::FinishPuddle&&gnav::lineAB.widthCm==375&&!gnav::lineAB.doubleWidth);
 fix(35,136.9);key(3);assert(sdfields::selection.machine==workprofile::YanmarDelta&&sdfields::selection.operation==workprofile::FinishPuddle);tap(640,465);
 // Simulate a restart: work profile (not temporary width adjustments) is saved.
 gnav::selected={};gnav::lineAB=abnav::Line{};gnav::profileInitialized=false;gnav::initProfile();
 assert(gnav::selected.machine==workprofile::YanmarDelta&&gnav::selected.operation==workprofile::FinishPuddle&&gnav::lineAB.widthCm==375);
 // Physical BLE keys use the same state and guards, with explicit 1/2 remapping.
 using K=blekey::Key;
 auto press=[](K k){physicalKey(k);draw();};
 // Start with full-screen guidance and fresh RTK.
 fix(35,136.9);press(K::N7);assert(gnav::lineAB.hasA);
 now+=200;fix(35.0003,136.9);press(K::N8);assert(gnav::lineAB.hasB);
 press(K::N5);assert(gnav::lineAB.widthCm==750);
 press(K::N1);assert(rainpopup::show);
 auto offset=gnav::lineAB.offsetM;
 press(K::N2);assert(rainpopup::show&&gnav::lineAB.offsetM==offset);
 press(K::Enter);assert(!rainpopup::show);
 press(K::N2);assert(std::abs(gnav::lineAB.offsetM-offset+3.75)<1e-9);
 press(K::N3);assert(fieldpopup::show&&sdfields::selection.machine==workprofile::YanmarDelta);
 press(K::N4);assert(fieldpopup::show&&gnav::lineAB.widthCm==750);
 press(K::Enter);assert(!fieldpopup::show);
 press(K::N4);assert(gnav::lineAB.widthCm==375);
 press(K::N6);assert(gnav::lineAB.reverse);
 press(K::N9);assert(std::abs(gnav::lineAB.solve(gnav::live(now).pos).errorTravel)<.001);
 bool wasFull=gnav::fullMeter;press(K::N0);assert(gnav::fullMeter!=wasFull);
 if(!gnav::fullMeter)press(K::N0);
 press(K::Enter);assert(!gnav::fullMeter);
 tap(200,25);assert(profilepopup::show);
 press(K::N3);assert(profilepopup::show&&!fieldpopup::show);
 press(K::Enter);assert(!profilepopup::show);
 // Dashboard ignores work actions, 0 enters guidance.
 guidanceMode=false;dash::initialized=false;draw();press(K::N3);assert(!guidanceMode&&!fieldpopup::show);
 press(K::N0);assert(guidanceMode);
 // A/B safeguards still hold when no new GNSS input arrives.
 now+=1500;auto a=gnav::lineAB.a;press(K::N7);assert(gnav::lineAB.a.lat==a.lat&&gnav::lineAB.hasB);
 // v070: Tab cycle, explicit Night/Day, including repeated keys and modals.
 auto savedLine=gnav::lineAB;
 guidanceMode=false;dash::diagnostic=false;gnav::fullMeter=true;
 dash::initialized=false;draw();
 press(K::Tab);assert(guidanceMode&&!gnav::fullMeter&&dash::cache[32].valid&&!strcmp(dash::cache[32].text,"--:--:--"));
 press(K::Tab);assert(guidanceMode&&gnav::fullMeter&&dash::cache[32].valid&&!strcmp(dash::cache[32].text,"--:--"));
 // A new meter frame includes the clock before the single sprite transfer.
 auto rclock=gnav::lineAB.solve(gnav::live(now).pos);
 auto directClocks=M5.Display.clockWrites;
 auto spriteClocks=gnav::meterCanvas.clockWrites;
 auto pushes=gnav::meterCanvas.pushes;
 gnav::meterDirty=true;gnav::renderMeter(rclock,"TEST",false);
 assert(dash::cache[32].valid&&!strcmp(dash::cache[32].text,"--:--"));
 assert(gnav::meterCanvas.pushes==pushes+1&&gnav::meterCanvas.clockAtPush==spriteClocks+1);
 assert(M5.Display.clockWrites==directClocks); // no separate LCD overlay
 pushes=gnav::meterCanvas.pushes;spriteClocks=gnav::meterCanvas.clockWrites;
 gnav::renderMeter(rclock,"TEST",false);
 assert(gnav::meterCanvas.pushes==pushes&&gnav::meterCanvas.clockWrites==spriteClocks);
 // Simulate a stale minute cache; refresh the sprite even with a steady needle.
 strcpy(dash::cache[32].text,"12:34");
 gnav::renderMeter(rclock,"TEST",false);
 assert(gnav::meterCanvas.pushes==pushes+1&&gnav::meterCanvas.clockAtPush==spriteClocks+1);
 assert(!strcmp(dash::cache[32].text,"--:--")&&M5.Display.clockWrites==directClocks);
 gnav::draw();assert(M5.Display.clockWrites==directClocks&&dash::cache[32].valid);


 press(K::Tab);assert(!guidanceMode&&dash::diagnostic&&!gnav::meterReady&&dash::cache[32].valid&&!strcmp(dash::cache[32].text,"--:--:--"));
 press(K::Night);assert(dash::nightMode&&M5.Display.brightness==theme::night.brightness&&dash::diagnostic);
 press(K::Night);assert(dash::nightMode);
 press(K::Day);assert(!dash::nightMode&&M5.Display.brightness==theme::day.brightness);
 press(K::Day);assert(!dash::nightMode);
 press(K::Tab);assert(!guidanceMode&&!dash::diagnostic);
 press(K::Tab);assert(guidanceMode&&!gnav::fullMeter);
 press(K::Night);assert(dash::nightMode&&!gnav::fullMeter);
 press(K::Tab);assert(gnav::fullMeter&&dash::nightMode);
 press(K::Day);assert(!dash::nightMode&&gnav::fullMeter);
 tap(1140,25);assert(profilepopup::show);
 auto pending=profilepopup::pending;
 press(K::Tab);assert(profilepopup::show&&gnav::fullMeter);
 press(K::Night);assert(profilepopup::show&&dash::nightMode&&profilepopup::pending.machine==pending.machine&&profilepopup::pending.operation==pending.operation);
 press(K::Enter);assert(!profilepopup::show);
 press(K::N1);assert(rainpopup::show);
 auto token=rainpopup::token;
 press(K::Day);assert(rainpopup::show&&!dash::nightMode&&rainpopup::token==token);
 press(K::Tab);assert(rainpopup::show);
 press(K::Enter);assert(!rainpopup::show);
 press(K::N3);assert(fieldpopup::show);
 auto ft=fieldpopup::token;
 press(K::Night);assert(fieldpopup::show&&dash::nightMode&&fieldpopup::token==ft);
 press(K::Tab);assert(fieldpopup::show);
 press(K::Enter);assert(!fieldpopup::show);
 assert(gnav::lineAB.a.lat==savedLine.a.lat&&gnav::lineAB.b.lat==savedLine.b.lat&&gnav::lineAB.widthCm==savedLine.widthCm);
 press(K::Tab);assert(!guidanceMode&&dash::diagnostic);
 press(K::Tab);assert(!guidanceMode&&!dash::diagnostic);
 // Map shortcut opens/closes from all four screens without changing the base.
 press(K::Map);assert(coverpopup::show&&!guidanceMode&&!dash::diagnostic);
 press(K::Tab);assert(coverpopup::show&&!guidanceMode&&!dash::diagnostic);
 press(K::N0);assert(coverpopup::show&&!guidanceMode&&coverpopup::heightMode);
 press(K::N0);assert(coverpopup::show&&!guidanceMode&&!coverpopup::heightMode);
 press(K::Map);assert(!coverpopup::show&&!guidanceMode&&!dash::diagnostic);
 press(K::Tab);assert(guidanceMode&&!gnav::fullMeter);
 press(K::Map);assert(coverpopup::show&&guidanceMode&&!gnav::fullMeter);
 press(K::Map);assert(!coverpopup::show&&guidanceMode&&!gnav::fullMeter);
 press(K::Tab);assert(gnav::fullMeter);
 press(K::Map);assert(coverpopup::show&&gnav::fullMeter);
 press(K::Enter);assert(!coverpopup::show&&gnav::fullMeter);
 press(K::N1);assert(rainpopup::show);
 press(K::Map);assert(!coverpopup::show&&rainpopup::show);
 press(K::Enter);
 press(K::N3);assert(fieldpopup::show);
 press(K::Map);assert(!coverpopup::show&&fieldpopup::show);
 press(K::Enter);
 tap(1140,25);assert(profilepopup::show);
 press(K::Map);assert(!coverpopup::show&&profilepopup::show);
 press(K::Enter);
 press(K::Tab);assert(!guidanceMode&&dash::diagnostic);
 press(K::Map);assert(coverpopup::show&&!guidanceMode&&dash::diagnostic);
 M5.Touch.t={1000,650};screenTouch();draw();
 assert(!coverpopup::show&&!guidanceMode&&dash::diagnostic);
 press(K::Tab);assert(!guidanceMode&&!dash::diagnostic);
 // Coverage screen uses the spare bottom-right cell, preserves the Tab cycle.
 press(K::N0);assert(guidanceMode&&!gnav::fullMeter);
 fields::Result f;f.status=fields::Status::Found;f.matches=1;f.record=42;strcpy(f.lot,"TEST MAP");
 f.map.origin={35,136.9};f.map.parts=1;f.map.count=5;f.map.starts[1]=5;
 fields::MapVertex verts[]={{0,0},{20,0},{20,20},{0,20},{0,0}};
 memcpy(f.map.vertices,verts,sizeof(verts));assert(coverpopup::grid.load(f));
 tap(1160,630);assert(coverpopup::show);
 press(K::N5);assert(coverpopup::grid.recording);
 press(K::Tab);assert(coverpopup::show);
 press(K::Day);assert(coverpopup::show);
 press(K::Map);assert(!coverpopup::show&&coverpopup::grid.recording);
 now+=200;fix(35.00002,136.90002,false,3.6);draw();
 now+=200;fix(35.000022,136.90002,false,3.6);draw();
 assert(coverpopup::grid.worked>0);
 assert(coverpopup::eta.started&&coverpopup::eta.lastArea==coverpopup::grid.area());
 tap(1160,630);assert(coverpopup::show);
 press(K::N5);assert(!coverpopup::grid.recording);
 draw();assert(worklog::endCalls==1&&worklog::lastSummary.workedM2>0);
 draw();assert(coverpopup::endStatus==worklog::Status::Sent);
 press(K::N9);assert(coverpopup::grid.worked>0&&coverpopup::confirmClear);
 // Changing screen cancels a pending clear; a second isolated key never deletes it.
 press(K::N0);press(K::N0);assert(!coverpopup::confirmClear);
 press(K::N9);assert(coverpopup::grid.worked>0);
 now+=4001;press(K::N9);assert(coverpopup::grid.worked>0);
 press(K::N9);assert(!coverpopup::grid.worked);
 tap(1000,650);assert(!coverpopup::show);
 // Automatic switch arming must never start from contact alone.
 coverpopup::configureSwitch(true,100);
 now+=200;coverpopup::serviceSwitch(true,now,gnav::selected);
 now+=100;coverpopup::serviceSwitch(true,now,gnav::selected);
 assert(!coverpopup::armed&&!coverpopup::grid.recording);
 tap(1160,630);assert(coverpopup::show);
 press(K::N5);assert(coverpopup::armed&&!coverpopup::grid.recording);
 coverpopup::serviceSwitch(true,now,gnav::selected);assert(coverpopup::grid.recording);
 press(K::Map);assert(!coverpopup::show&&coverpopup::armed&&coverpopup::grid.recording);
 now+=200;fix(35.00002,136.90002,false,3.6);coverpopup::serviceSwitch(true,now,gnav::selected);draw();
 now+=200;fix(35.000022,136.90002,false,3.6);coverpopup::serviceSwitch(true,now,gnav::selected);draw();
 assert(coverpopup::grid.worked>0);
 assert(coverpopup::eta.started&&coverpopup::eta.lastArea==coverpopup::grid.area());
 auto worked=coverpopup::grid.worked;
 coverpopup::serviceSwitch(false,now+1,gnav::selected);assert(coverpopup::armed&&!coverpopup::grid.recording);
 assert(worklog::endCalls==1);
 now+=200;fix(35.000024,136.90002,false,3.6);draw();assert(coverpopup::grid.worked==worked);
 coverpopup::serviceSwitch(true,now,gnav::selected);assert(!coverpopup::grid.recording);
 coverpopup::serviceSwitch(true,now+100,gnav::selected);assert(coverpopup::grid.recording);
 tap(1160,630);press(K::N5);assert(!coverpopup::armed&&!coverpopup::grid.recording);
 draw();assert(worklog::endCalls==2);
 coverpopup::serviceSwitch(true,now+110,gnav::selected);assert(!coverpopup::grid.recording);
 tap(1000,650);
 // Work and survey run together, even in the background; switch UP stops only work.
 heightpopup::select(f);assert(heightpopup::survey.ready);
 coverpopup::grid.clear();
 tap(1160,630);tap(1000,450);assert(coverpopup::armed);
 coverpopup::serviceSwitch(true,now+120,gnav::selected);assert(coverpopup::grid.recording);
 press(K::N0);assert(coverpopup::heightMode);
 auto beforeAB=gnav::lineAB;auto beforeRange=heightpopup::range;
 press(K::N7);press(K::N3);press(K::N1);assert(coverpopup::show&&!fieldpopup::show&&!rainpopup::show);
 assert(gnav::lineAB.a.lat==beforeAB.a.lat&&gnav::lineAB.a.lon==beforeAB.a.lon&&gnav::lineAB.widthCm==beforeAB.widthCm);
 press(K::N8);assert(heightpopup::range!=beforeRange);
 press(K::N5);assert(heightpopup::survey.recording&&coverpopup::grid.recording);
 now+=200;fix(35.00002,136.90002,false,3.6);draw();assert(heightpopup::survey.measured==1);
 press(K::N0);assert(!coverpopup::heightMode&&heightpopup::survey.recording);
 now+=200;fix(35.000022,136.90002,false,3.6);draw();assert(coverpopup::grid.worked>0);
 press(K::Map);assert(!coverpopup::show&&heightpopup::survey.recording&&!heightpopup::survey.saving);
 auto hc=coverpopup::grid.worked;
 coverpopup::serviceSwitch(false,now+1,gnav::selected);assert(!coverpopup::grid.recording&&coverpopup::armed);
 now+=200;fix(35.00005,136.90002,true);draw();assert(heightpopup::survey.measured==1);
 now+=200;fix(35.00005,136.90002);hpEpoch.pair.hp.h=.08;draw();assert(heightpopup::survey.measured==2);
 assert(coverpopup::grid.worked==hc);
 // STOP survey with work active, without disarming work.
 coverpopup::serviceSwitch(true,now,gnav::selected);coverpopup::serviceSwitch(true,now+100,gnav::selected);
 assert(coverpopup::grid.recording);
 press(K::Map);tap(750,25);assert(coverpopup::heightMode);
 press(K::N6);assert(heightpopup::survey.recording&&!heightpopup::survey.saving);
 physicalKey(K::N5);assert(heightpopup::survey.saving&&!heightpopup::survey.recording&&coverpopup::grid.recording);
 draw();assert(!heightpopup::survey.unsaved&&!heightpopup::survey.saving&&coverpopup::grid.recording);
 // RETURN keeps survey running, and clearing work does not clear survey.
 press(K::N5);press(K::Enter);assert(!coverpopup::show&&heightpopup::survey.recording);
 now+=200;fix(35.00008,136.90002);draw();assert(heightpopup::survey.measured==3);
 press(K::Map);tap(750,25);assert(!coverpopup::heightMode);
 tap(1000,510);tap(1000,510);assert(!coverpopup::armed&&!coverpopup::grid.worked&&heightpopup::survey.measured==3&&heightpopup::survey.recording);
 // Different field must wait for successful old-field export, preserving it on queue/SD errors.
 auto next=f;next.record=43;strcpy(next.lot,"NEXT MAP");
 heightpopup::beginFieldSearch();assert(!heightpopup::survey.recording);
 sdfields::hbusy=true;heightpopup::select(next);
 assert(heightpopup::pending&&heightpopup::survey.record==42&&heightpopup::survey.unsaved&&!heightpopup::survey.saving);
 sdfields::hbusy=false;sdfields::hfail=true;
 press(K::N0);physicalKey(K::N6);
 assert(heightpopup::survey.saving&&sdfields::hsavedRecord==42);
 draw();assert(heightpopup::pending&&!heightpopup::survey.saving&&heightpopup::survey.record==42&&heightpopup::survey.measured==3);
 sdfields::hfail=false;press(K::N6);
 assert(!heightpopup::pending&&!heightpopup::survey.unsaved&&heightpopup::survey.record==43&&heightpopup::survey.measured==0&&!heightpopup::survey.needsField);
 // Same field selection retains measurements; never starts automatically.
 tap(1000,450);now+=200;fix(35.00002,136.90002);draw();
 assert(heightpopup::survey.measured==1);
 press(K::N9);assert(heightpopup::survey.measured==1&&heightpopup::confirmClear);
 press(K::N0);press(K::N0);assert(!heightpopup::confirmClear);
 press(K::N9);assert(heightpopup::survey.measured==1);
 press(K::N9);assert(!heightpopup::survey.measured&&!heightpopup::survey.recording);
 press(K::N5);now+=200;fix(35.00002,136.90002);draw();assert(heightpopup::survey.measured==1);
 heightpopup::beginFieldSearch();heightpopup::select(next);
 assert(!heightpopup::survey.recording&&heightpopup::survey.measured==1&&!heightpopup::survey.needsField);
 tap(1000,450);tap(750,25);tap(1000,650);
 assert(!coverpopup::show&&heightpopup::survey.recording);
 // New SHP request always disarms, even if the switch is closed.
 coverpopup::toggleRecord(gnav::selected);assert(coverpopup::armed);
 key(3);assert(!coverpopup::armed&&!coverpopup::grid.recording&&!heightpopup::survey.recording);
 tap(640,465);
 #ifdef WEB_HOST_TEST
 // Optional AP: disabled by default; only registered GET endpoints serve copies.
 rtkcfg::data.WEB_AP_ENABLE=false;assert(!webdisplay::begin());
 rtkcfg::data.WEB_AP_ENABLE=true;strcpy(rtkcfg::data.WEB_AP_PASSWORD,"abcdefgh1234");
 rtkcfg::report={rtkcfg::Status::Ready,0,""};assert(webdisplay::begin()&&handlerCount==4);
 httpd_req_t q{"/api/state"};webdisplay::data(&q);assert(q.status=="503 Service Unavailable");
 webdisplay::publish(now);
 q={"/api/state"};webdisplay::data(&q);
 assert(q.status=="200 OK"&&q.type.find("application/json")==0&&q.payload.find("\"fix\"")!=std::string::npos);
 assert(q.payload.find("abcdefgh1234")==std::string::npos);
 q={"/api/work"};webdisplay::data(&q);assert(q.status=="200 OK"&&q.payload.size()>=4);
 q={"/"};webdisplay::root(&q);assert(q.payload.find("WORK MAP")!=std::string::npos);
 now+=2501;q={"/api/state"};webdisplay::data(&q);assert(q.status=="503 Service Unavailable");
 webdisplay::cleanup();WiFi.mode(WIFI_OFF);
 #endif
 coverpopup::armed=true;gnsspopup::open();assert(!gnsspopup::show);coverpopup::armed=false;coverpopup::session=false;coverpopup::grid.recording=false;heightpopup::survey.recording=false;heightpopup::survey.saving=false;
 gnsspopup::open();assert(gnsspopup::show);gnssConfig.connect(0x01a9);gnsspopup::close();assert(gnsspopup::show);gnssConfig.disconnect();gnsspopup::draw();gnsspopup::close();assert(!gnsspopup::show);
 draw();puts("Mock dashboard/guidance: Tab cycle, direct Day/Night, modal preservation, existing controls / concurrent maps / field export retry / map keypad PASS");
}


