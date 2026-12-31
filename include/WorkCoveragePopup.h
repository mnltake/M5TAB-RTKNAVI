#pragma once
#include "WorkCoverage.h"
#include "WorkSwitch.h"
// Main/UI task only. Separate full-screen view; existing Tab cycle unchanged.
namespace coverpopup {
static coverage::Grid grid;
static bool show=false,dirty=true,confirmClear=false;
static uint32_t lastDraw=0,clearAt=0;
static M5Canvas canvas(&M5.Display);
static bool sprite=false;
static bool gpioMode=false,armed=false;
static uint32_t debounceMs=100;
static worksw::Debounce workInput;
static workprofile::Selection armProfile{};
static bool profileOK(workprofile::Selection s){
 return workprofile::valid(s)&&(!grid.profileSet||(grid.profile.machine==s.machine&&grid.profile.operation==s.operation));
}
static void disarm(){armed=false;grid.pause();dirty=true;}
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
 if(!gpioMode){if(grid.recording)grid.pause();else grid.start(s);return;}
 if(armed){disarm();return;}
 if(grid.ready&&!grid.needsField&&profileOK(s)){
  armed=true;armProfile=s;grid.pause();
 }
}
static void open(){show=true;dirty=true;confirmClear=false;lastDraw=0;canvas.setColorDepth(16);canvas.setPsram(true);sprite=canvas.createSprite(840,600)!=nullptr;}
static void close(){show=false;confirmClear=false;if(sprite)canvas.deleteSprite();sprite=false;}
static void button(int x,int y,int w,const char* s,bool active=true){
 auto& d=M5.Display;
 d.fillRoundRect(x,y,w,56,8,active?dash::DASH_EDGE:dash::DASH_PANEL);
 dash::label(d,x+15,y+18,s,3,active?dash::DASH_TEXT:dash::DASH_MUTED);
}
static void touch(int x,int y,workprofile::Selection s,uint32_t now){
 if(x<900||x>=1260)return;
 if(y>=420&&y<476){toggleRecord(s);confirmClear=false;dirty=true;}
 else if(y>=490&&y<546){
  if(confirmClear&&now-clearAt<=4000){disarm();grid.clear();confirmClear=false;}
  else{confirmClear=true;clearAt=now;}
  dirty=true;
 }
 else if(y>=622&&y<678)close();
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
   bool done=grid.done(x,y);int end=x+1;
   while(end<grid.nx&&grid.in(end,y)&&grid.done(end,y)==done)++end;
   int px=xx(grid.x0+x*grid.cell),w=xx(grid.x0+end*grid.cell)-px;
   if(w>0)d.fillRect(px,py,w,h,done?0x44E8:0x9CF3);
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
   char b[32];snprintf(b,sizeof(b),"PASS 1/%d",skip);label(d,ox+12,oy+8,b,2,DASH_MUTED);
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
 if(dirty){d.fillScreen(DASH_BG);label(d,20,18,"WORK COVERAGE",3,DASH_TEXT);}
 if(sprite){plot(canvas,0,0,fixed,pos,ab);canvas.pushSprite(20,70);}
 else plot(d,20,70,fixed,pos,ab);
 d.fillRect(880,70,380,344,DASH_BG);
 d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);d.setTextColor(DASH_TEXT);d.setCursor(900,78);
 char shortLot[128]{};unsigned n=0,glyph=0;while(grid.lot[n]&&glyph<13){unsigned char c=grid.lot[n];n+=c<128?1:c<224?2:c<240?3:4;++glyph;}memcpy(shortLot,grid.lot,n);
 d.print(grid.ready?shortLot:"圃場未選択");d.setCursor(900,112);d.print(workprofile::operationName(grid.profileSet?grid.profile.operation:s.operation));d.setFont(&fonts::Font0);
 char b[64];snprintf(b,sizeof(b),"FIELD %.2f a",grid.fieldArea()/100.0);label(d,900,160,b,3,DASH_TEXT);
 snprintf(b,sizeof(b),"DONE  %.2f a",grid.area()/100.0);label(d,900,208,b,3,DASH_GREEN);
 snprintf(b,sizeof(b),"%.1f %%",grid.percent());label(d,900,256,b,4,DASH_CYAN);
 d.fillRect(900,300,350,14,DASH_EDGE);int w=int(350*grid.percent()/100);if(w>0)d.fillRect(900,300,w,14,DASH_GREEN);
 snprintf(b,sizeof(b),"WIDTH %.2f m / GRID %.2f",ab.widthCm/100.0,grid.cell);label(d,900,332,b,2,DASH_MUTED);
 bool profileOk=profileOK(s);
 const char* status=grid.needsField?"RESELECT SHP":!grid.ready?"NO FIELD":!profileOk?"CLEAR TO CHANGE WORK":!grid.recording?(gpioMode?(armed?"WAIT IMPLEMENT DOWN":"DISARMED"):"STOPPED"):!fixed?"WAIT RTK FIX":grid.prevValid?"RECORDING":"WAIT MOVEMENT / INSIDE";
 label(d,900,370,status,2,grid.recording&&fixed&&grid.prevValid?DASH_GREEN:DASH_AMBER);
 button(900,420,350,gpioMode?(armed?"DISARM":"ARM"):(grid.recording?"STOP":"START"),armed||grid.recording||(grid.ready&&!grid.needsField&&profileOk));
 if(gpioMode){d.fillRect(900,558,350,40,DASH_BG);label(d,900,568,workInput.active?"SW DOWN / ON":"SW UP / OFF",2,workInput.active?DASH_GREEN:DASH_MUTED);}
 button(900,490,350,confirmClear?"CONFIRM CLEAR":"CLEAR MAP");
 button(900,622,350,"RETURN");
 d.fillRect(20,680,840,25,DASH_BG);
 label(d,20,683,"GRAY:FIELD GREEN:WORKED BLUE:PASS CYAN:CURRENT YELLOW:AB RAM ONLY",2,DASH_MUTED);
 dash::cache[32].valid=false;clockBadge(1000,18,240,DASH_BG,DASH_TEXT);
 dirty=false;lastDraw=now;
}
}

