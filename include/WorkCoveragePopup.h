#pragma once
#include "WorkCoverage.h"
#include "WorkSwitch.h"
#include "WorkHistoryData.h"
#include "HeightPopup.h"
#include "BleKeyInput.h"
#include "WorkEta.h"
// Main/UI task only. Separate full-screen view; existing Tab cycle unchanged.
namespace coverpopup {
static coverage::Grid grid;
static bool show=false,dirty=true,confirmClear=false,heightMode=false;
static uint32_t lastDraw=0,clearAt=0;
static M5Canvas canvas(&M5.Display);
static bool sprite=false;
static bool gpioMode=false,armed=false;
static uint32_t debounceMs=100;
static worksw::Debounce workInput;
static workprofile::Selection armProfile{};
static bool session=false;
static worketa::Tracker eta;
static uint32_t sessionAt=0,sessionSegments=0;
static double sessionArea=0;
static workprofile::Selection sessionProfile{};
struct EndItem{uint32_t token=0;int64_t stamp=0;workprofile::Selection profile{};char lot[128]{};worklog::Summary summary{};};
static EndItem pendingEnd[4];
static unsigned endHead=0,endCount=0,endDropped=0;
static uint32_t endToken=0,endAttempt=0;
static int64_t lastEndStamp=0;
static bool endInFlight=false,endWait=false;
static worklog::Status endStatus=worklog::Status::None;
static void beginSession(workprofile::Selection s){
 session=true;sessionAt=millis();sessionSegments=grid.workSegments;sessionArea=grid.area();sessionProfile=s;eta.begin(sessionArea);
}
static void finishSession(){
 if(!session)return;
 session=false;
 if(grid.workSegments==sessionSegments||!grid.ready)return;
 if(endCount==4){++endDropped;endStatus=worklog::Status::QueueFull;dirty=true;return;}
 int64_t stamp=worklog::nowMs();
 if(!stamp){++endDropped;endStatus=worklog::Status::NoTime;dirty=true;return;}
 if(stamp<=lastEndStamp)stamp=lastEndStamp+1;
 lastEndStamp=stamp;
 auto& item=pendingEnd[(endHead+endCount)%4];item=EndItem{};
 item.token=++endToken;item.stamp=stamp;item.profile=sessionProfile;
 snprintf(item.lot,sizeof(item.lot),"%s",grid.lot);
 item.summary={grid.fieldArea(),grid.area(),grid.overlapArea(),
  (std::max)(0.0,grid.area()-sessionArea),(millis()-sessionAt)/1000};
 if(endCount++==0)endWait=false;
 dirty=true;
}
static void serviceEnd(uint32_t now){
 if(session&&!gpioMode&&!grid.recording)finishSession();
 if(session&&grid.ready&&!grid.needsField)eta.observe(now,grid.area());
 worklog::Reply reply;
 while(worklog::pollEnd(reply)){
  if(!endCount||!endInFlight||reply.token!=pendingEnd[endHead].token)continue;
  endInFlight=false;endStatus=reply.status;dirty=true;
  if(reply.status==worklog::Status::Sent){
   endHead=(endHead+1)%4;--endCount;endWait=false;
  }else{endWait=true;endAttempt=now;}
 }
 if(!endCount||endInFlight||(endWait&&now-endAttempt<30000))return;
 auto& item=pendingEnd[endHead];
 endStatus=worklog::submitEnd(item.token,item.lot,item.stamp,item.profile,item.summary);
 dirty=true;
 if(endStatus==worklog::Status::Pending){endInFlight=true;return;}
 // Offline, queue-full and ambiguous HTTP responses retry with exactly
 // the same series/timestamp/value (InfluxDB point identity is unchanged).
 if(endStatus==worklog::Status::Offline||endStatus==worklog::Status::QueueFull||endStatus==worklog::Status::Failed){
  endWait=true;endAttempt=now;
 }else{++endDropped;endHead=(endHead+1)%4;--endCount;endWait=false;}
}
static bool profileOK(workprofile::Selection s){
 return workprofile::valid(s)&&(!grid.profileSet||(grid.profile.machine==s.machine&&grid.profile.operation==s.operation));
}
static void disarm(){finishSession();armed=false;grid.pause();dirty=true;}
static void configureSwitch(bool enabled,uint32_t debounce){
 disarm();gpioMode=enabled;debounceMs=debounce;workInput.reset();
}
// Polled in the main loop before the GNSS sample, irrespective of UI page.
static bool serviceSwitch(bool down,uint32_t now,workprofile::Selection s){
 if(!gpioMode)return false;
 bool oldArm=armed,oldRec=grid.recording;
 bool changed=workInput.update(down,now,debounceMs);
 if(armed&&(!grid.ready||grid.needsField||!profileOK(s)||s.machine!=armProfile.machine||s.operation!=armProfile.operation))disarm();
 if(armed&&workInput.active){
  if(!grid.recording&&!grid.start(s))disarm();
 }else if(grid.recording)grid.pause();
 changed|=oldArm!=armed||oldRec!=grid.recording;
 if(changed)dirty=true;
 return changed;
}
static void toggleRecord(workprofile::Selection s){
 if(!gpioMode){if(grid.recording){finishSession();grid.pause();}else if(grid.start(s))beginSession(s);return;}
 if(armed){disarm();return;}
 if(grid.ready&&!grid.needsField&&profileOK(s)){
  armed=true;armProfile=s;grid.pause();beginSession(s);
 }
}
static void open(){show=true;dirty=true;confirmClear=false;lastDraw=0;canvas.setColorDepth(16);canvas.setPsram(true);sprite=canvas.createSprite(840,600)!=nullptr;}
static void close(){if(heightMode)heightpopup::leave();show=false;confirmClear=false;if(sprite)canvas.deleteSprite();sprite=false;}
static void button(int x,int y,int w,const char* s,bool active=true){
 auto& d=M5.Display;
 d.fillRoundRect(x,y,w,56,8,active?dash::DASH_EDGE:dash::DASH_PANEL);
 dash::label(d,x+15,y+18,s,3,active?dash::DASH_TEXT:dash::DASH_MUTED);
}
static void touch(int x,int y,workprofile::Selection s,uint32_t now){
 if(x>=650&&x<880&&y>=8&&y<62){
  heightpopup::leave();confirmClear=false;
  heightMode=!heightMode;dirty=true;return;
 }
 if(heightMode){
  if(x>=900&&x<1260&&y>=622&&y<678)close();
  else heightpopup::touch(x,y,now);
  dirty=true;return;
 }
 if(x<900||x>=1260)return;
 if(y>=420&&y<476){toggleRecord(s);confirmClear=false;dirty=true;}
 else if(y>=490&&y<546){
  if(confirmClear&&now-clearAt<=4000){disarm();grid.clear();confirmClear=false;}
  else{confirmClear=true;clearAt=now;}
  dirty=true;
 }
 else if(y>=622&&y<678)close();
}
// Route physical keys through the same hit targets as touch, so there is
// exactly one set of recording guards, confirmation timers and save logic.
static void key(blekey::Key k,workprofile::Selection s,uint32_t now){
 using K=blekey::Key;
 switch(k){
  case K::N0:touch(750,30,s,now);break; // switch map
  case K::N5:touch(1000,450,s,now);break; // start/stop or arm/disarm
  case K::N6:if(heightMode)touch(1000,518,s,now);break; // retry CSV
  case K::N8:if(heightMode)touch(1000,378,s,now);break; // color range
  case K::N9:touch(1000,heightMode?586:518,s,now);break; // clear, twice
  case K::Enter:case K::Map:close();break;
  default:break; // never dispatch underlying AB actions
 }
}
template<class Surface>
static void plot(Surface& d,int ox,int oy,bool fixed,abnav::Geo pos,const abnav::Line& ab){
 using namespace dash;
 d.fillRect(ox,oy,840,600,DASH_PANEL);
 if(!grid.ready){label(d,ox+20,oy+270,"USE SHP TO LOAD FIELD",3,DASH_MUTED);return;}
 double scale=(std::min)(780.0/(grid.nx*grid.cell),540.0/(grid.ny*grid.cell));
 double left=ox+(840-grid.nx*grid.cell*scale)/2;
 double bottom=oy+(600+grid.ny*grid.cell*scale)/2;
 auto xx=[&](double e){return int(lround(left+(e-grid.x0)*scale));};
 auto yy=[&](double n){return int(lround(bottom-(n-grid.y0)*scale));};
 // Run-length rows reduce fill calls. Shared cell boundaries avoid pixel gaps.
 for(int y=0;y<grid.ny;y++){
  int py=yy(grid.y0+(y+1)*grid.cell),h=yy(grid.y0+y*grid.cell)-py;
  if(h<=0)continue;
  for(int x=0;x<grid.nx;){
   if(!grid.in(x,y)){++x;continue;}
   int paint=grid.paint(x,y);int end=x+1;
   while(end<grid.nx&&grid.in(end,y)&&grid.paint(end,y)==paint)++end;
   int px=xx(grid.x0+x*grid.cell),w=xx(grid.x0+end*grid.cell)-px;
   if(w>0)d.fillRect(px,py,w,h,paint==2?0xF800:paint==1?0x44E8:0x9CF3);
   x=end;
  }
 }
 // Plot guidance centerlines, not swath edges. Keep original AB and
 // position marker above these overlays; recorded cells remain unchanged.
 coverage::PassFrame pass;
 if(!grid.needsField&&pass.init(grid.shape,ab)){
  constexpr uint16_t passColor=0x0010,currentColor=0x07FF;
  int skip=pass.stride(scale);
  auto r=fixed?ab.solve(pos):abnav::Result{};
  auto drawPass=[&](int lane,bool current){
   pass.segments(grid.shape,lane,[&](abnav::Vec a,abnav::Vec b){
    int x1=xx(a.e),y1=yy(a.n),x2=xx(b.e),y2=yy(b.n);
    uint16_t color=current?currentColor:passColor;
    d.drawLine(x1,y1,x2,y2,color);
    if(current){
     int dx=abs(x2-x1)<abs(y2-y1)?1:0,dy=1-dx;
     d.drawLine(x1-dx,y1-dy,x2-dx,y2-dy,color);
     d.drawLine(x1+dx,y1+dy,x2+dx,y2+dy,color);
    }
   });
  };
  for(int k=pass.first;k<=pass.last;k++)
   if(k%skip==0&&(!r.valid||k!=r.lane))drawPass(k,false);
  if(r.valid)drawPass(r.lane,true);
  if(skip>1){
   char b[32];snprintf(b,sizeof(b),"LINES 1/%d",skip);label(d,ox+12,oy+8,b,2,DASH_MUTED);
  }
 }
 for(unsigned j=0;j<grid.shape.parts;j++){
  unsigned start=grid.shape.starts[j],end=grid.shape.starts[j+1];
  for(unsigned i=start;i<end;i++){
   auto a=grid.shape.vertices[i],b=grid.shape.vertices[i+1<end?i+1:start];
   d.drawLine(xx(a.e),yy(a.n),xx(b.e),yy(b.n),DASH_TEXT);
  }
 }
 auto visible=[&](abnav::Vec v){return v.e>=grid.x0&&v.e<=grid.x0+grid.nx*grid.cell&&v.n>=grid.y0&&v.n<=grid.y0+grid.ny*grid.cell;};
 if(ab.hasB){
  auto a=abnav::local(grid.shape.origin,ab.a),b=abnav::local(grid.shape.origin,ab.b);
  if(visible(a)&&visible(b)){d.drawLine(xx(a.e),yy(a.n),xx(b.e),yy(b.n),DASH_AMBER);label(d,xx(a.e),yy(a.n),"A",1,DASH_AMBER);label(d,xx(b.e),yy(b.n),"B",1,DASH_AMBER);}
 }
 if(fixed&&abnav::coordOk(pos)){
  auto v=abnav::local(grid.shape.origin,pos);
  if(visible(v)){d.fillCircle(xx(v.e),yy(v.n),6,DASH_CYAN);d.drawCircle(xx(v.e),yy(v.n),7,DASH_TEXT);}
 }
 label(d,ox+800,oy+12,"N",2,DASH_TEXT);
 d.drawLine(ox+806,oy+64,ox+806,oy+32,DASH_TEXT);
 d.fillTriangle(ox+806,oy+30,ox+799,oy+40,ox+813,oy+40,DASH_TEXT);
}
static void draw(bool fixed,abnav::Geo pos,const abnav::Line& ab,workprofile::Selection s,uint32_t now){
 using namespace dash;
 if(confirmClear&&now-clearAt>4000){confirmClear=false;dirty=true;}
 if(!dirty&&now-lastDraw<1000)return;
 auto& d=M5.Display;
 if(dirty){
  d.fillScreen(DASH_BG);
  label(d,20,18,heightMode?"HEIGHT MAP":"WORK COVERAGE",3,DASH_TEXT);

  d.fillRoundRect(650,8,230,54,8,DASH_EDGE);
  label(d,660,26,heightMode?"[0] WORK MAP":"[0] HEIGHT MAP",2,DASH_TEXT);
 }
 // Cross-recording indicator refreshes even when the other map is visible.
 d.fillRect(420,16,225,40,DASH_BG);
 const char* other=heightMode?(grid.recording?"WORK REC":armed?"WORK ARM":"WORK OFF"):
  (heightpopup::survey.recording?"HEIGHT REC":heightpopup::survey.saving?"HEIGHT SAVE":heightpopup::survey.unsaved?"HEIGHT UNSAVED":"RAM ONLY");
 bool active=heightMode?(grid.recording||armed):(heightpopup::survey.recording||heightpopup::survey.saving);
 label(d,420,24,other,2,active?DASH_GREEN:DASH_MUTED);
 if(heightMode){
  heightpopup::draw(canvas,sprite,fixed,pos,now);
  dash::cache[32].valid=false;clockBadge(1000,18,240,DASH_BG,DASH_TEXT);
  dirty=false;lastDraw=now;return;
 }
 if(sprite){plot(canvas,0,0,fixed,pos,ab);canvas.pushSprite(20,70);}
 else plot(d,20,70,fixed,pos,ab);
 d.fillRect(880,70,380,344,DASH_BG);
 d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);d.setTextColor(DASH_TEXT);d.setCursor(900,78);
 char shortLot[128]{};unsigned n=0,glyph=0;while(grid.lot[n]&&glyph<13){unsigned char c=grid.lot[n];n+=c<128?1:c<224?2:c<240?3:4;++glyph;}memcpy(shortLot,grid.lot,n);
 d.print(grid.ready?shortLot:"圃場未選択");d.setCursor(900,112);d.print(workprofile::operationName(grid.profileSet?grid.profile.operation:s.operation));d.setFont(&fonts::Font0);
 char b[64];
 coverage::PassFrame frame;
 auto reading=fixed?ab.solve(pos):abnav::Result{};
 if(grid.ready&&!grid.needsField&&frame.init(grid.shape,ab)){
  auto c=frame.count(grid.shape,reading.valid,reading.lane);
  if(c.number)snprintf(b,sizeof(b),"PASS %d/%d (AB%+d)",c.number,c.total,reading.lane);
  else snprintf(b,sizeof(b),"PASS --/%d",c.total);
 }else snprintf(b,sizeof(b),"PASS --/--");
 label(d,900,136,b,2,DASH_CYAN);
 snprintf(b,sizeof(b),"FIELD %.2f a",grid.fieldArea()/100.0);label(d,900,158,b,2,DASH_TEXT);
 snprintf(b,sizeof(b),"DONE  %.2f a",grid.area()/100.0);label(d,900,182,b,3,DASH_GREEN);
 snprintf(b,sizeof(b),"OVERLAP %.2f a",grid.overlapArea()/100.0);label(d,900,214,b,2,DASH_RED);
 snprintf(b,sizeof(b),"%.1f %%",grid.percent());label(d,900,238,b,4,DASH_CYAN);
 d.fillRect(900,278,350,14,DASH_EDGE);int w=int(350*grid.percent()/100);if(w>0)d.fillRect(900,278,w,14,DASH_GREEN);
 snprintf(b,sizeof(b),"WIDTH %.2f m / GRID %.2f",ab.widthCm/100.0,grid.cell);label(d,900,298,b,2,DASH_MUTED);
 auto estimate=eta.estimate(now,grid.ready&&!grid.needsField,session,fixed,grid.fieldArea(),grid.area());
 using ES=worketa::State;
 char duration[24],finish[24];worketa::duration(duration,sizeof(duration),estimate);
 if(estimate.state==ES::NoField)snprintf(b,sizeof(b),"LEFT -- / --");
 else snprintf(b,sizeof(b),"LEFT %.2f a / %s",estimate.remaining/100.0,duration);
 label(d,900,324,b,2,DASH_TEXT);
 if(estimate.state==ES::Ready){
  worketa::finish(finish,sizeof(finish),jstclock::synced,static_cast<int64_t>(time(nullptr)),estimate);
  snprintf(b,sizeof(b),"ETA %s / %.1fa/h",finish,estimate.rateAh);
 }else if(estimate.state==ES::TooLong)snprintf(b,sizeof(b),"ETA >24h / %.1fa/h",estimate.rateAh);
 else if(estimate.state==ES::Complete)snprintf(b,sizeof(b),"ETA COMPLETE");
 else if(estimate.state==ES::Learning)snprintf(b,sizeof(b),"ETA --:--  LEARNING");
 else if(estimate.state==ES::Stale)snprintf(b,sizeof(b),"ETA --:--  NO PROGRESS");
 else if(estimate.state==ES::NoFix)snprintf(b,sizeof(b),"ETA --:--  WAIT FIX");
 else snprintf(b,sizeof(b),"ETA --:--");
 label(d,900,348,b,2,estimate.state==ES::Ready?DASH_CYAN:estimate.state==ES::Complete?DASH_GREEN:DASH_MUTED);
 bool profileOk=profileOK(s);
 const char* status=grid.needsField?"RESELECT SHP":!grid.ready?"NO FIELD":!profileOk?"CLEAR TO CHANGE WORK":!grid.recording?(gpioMode?(armed?"WAIT IMPLEMENT DOWN":"DISARMED"):"STOPPED"):!fixed?"WAIT RTK FIX":grid.prevValid?"RECORDING":"WAIT MOVEMENT / INSIDE";
 label(d,900,380,status,2,grid.recording&&fixed&&grid.prevValid?DASH_GREEN:DASH_AMBER);
 button(900,420,350,gpioMode?(armed?"[5] DISARM":"[5] ARM"):(grid.recording?"[5] STOP":"[5] START"),armed||grid.recording||(grid.ready&&!grid.needsField&&profileOk));
 d.fillRect(900,550,350,66,DASH_BG);
 if(gpioMode)label(d,900,555,workInput.active?"SW DOWN / ON":"SW UP / OFF",2,workInput.active?DASH_GREEN:DASH_MUTED);
 if(endDropped){snprintf(b,sizeof(b),"END LOST %u / WAIT %u",endDropped,endCount);label(d,900,582,b,2,DASH_RED);}
 else if(endStatus!=worklog::Status::None||endCount){
  snprintf(b,sizeof(b),"END %s (%u)",worklog::statusName(endStatus),endCount);
  label(d,900,582,b,2,endStatus==worklog::Status::Sent?DASH_GREEN:DASH_AMBER);
 }
 button(900,490,350,confirmClear?"[9] CONFIRM CLEAR":"[9] CLEAR MAP");
 button(900,622,350,"[.] RETURN");
 d.fillRect(20,680,840,25,DASH_BG);
 label(d,20,683,"GRAY:FIELD GREEN:DONE RED:OVERLAP BLUE:PASS CYAN:NOW YELLOW:AB",2,DASH_MUTED);
 dash::cache[32].valid=false;clockBadge(1000,18,240,DASH_BG,DASH_TEXT);
 dirty=false;lastDraw=now;
}
}


