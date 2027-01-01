#pragma once
#include "HeightMap.h"
namespace heightpopup {
static heightmap::Survey survey;
static int maxVAccCm=5,range=10;
static uint32_t token=0,clearAt=0;
static bool confirmClear=false;
static heightmap::SaveStatus status=heightmap::SaveStatus::Idle;
static double vacc=NAN;
// A confirmed new field waits here while the old survey is saved by the SD task.
static fields::Result pendingField;
static bool pending=false;
static void applyPending(){
 if(!pending||survey.saving)return;
 if(survey.unsaved&&!survey.same(pendingField))return;
 if(survey.select(pendingField)&&!survey.measured)status=heightmap::SaveStatus::Idle;
 pending=false;
}
static void beginFieldSearch(){
 survey.stop();survey.needsField=true;pending=false;confirmClear=false;
}
static bool save(){
 survey.stop();
 if(survey.saving||!survey.unsaved||!survey.measured)return false;
 survey.saving=true;
 int64_t stamp=worklog::nowMs();if(!stamp)stamp=millis();
 if(!sdfields::requestHeight(++token,stamp,&survey)){
  survey.saving=false;status=heightmap::SaveStatus::Busy;return false;
 }
 status=heightmap::SaveStatus::Queued;return true;
}
static bool poll(){
 heightmap::SaveReply r;
 if(!sdfields::pollHeight(r)||r.token!=token)return false;
 survey.saving=false;status=r.status;
 if(status==heightmap::SaveStatus::Saved)survey.unsaved=false;
 applyPending();
 return true;
}
static void select(const fields::Result& f){
 survey.stop();survey.needsField=true;pending=false;
 if(f.status!=fields::Status::Found||f.matches!=1)return;
 if(survey.saving||(survey.unsaved&&!survey.same(f))){
  pendingField=f;pending=true;
  if(!survey.saving)save();
  return;
 }
 if(survey.select(f)&&!survey.measured)status=heightmap::SaveStatus::Idle;
}
// Visibility is independent of acquisition; only STOP, CLEAR or field change stops it.
static void leave(){confirmClear=false;}
static void touch(int x,int y,uint32_t now){
 if(x<900||x>=1260)return;
 if(y>=350&&y<406){range=range==5?10:range==10?20:range==20?50:5;confirmClear=false;}
 else if(y>=420&&y<476){
  if(survey.recording)save();
  else if(survey.start())status=heightmap::SaveStatus::Idle;
  confirmClear=false;
 }else if(y>=490&&y<546&&!survey.recording){save();confirmClear=false;}
 else if(y>=558&&y<614&&!survey.saving){
  if(confirmClear&&now-clearAt<=4000){survey.clear();status=heightmap::SaveStatus::Idle;confirmClear=false;applyPending();}
  else{confirmClear=true;clearAt=now;}
 }
}
template<class Surface>
static void plot(Surface& d,int ox,int oy,bool fixed,abnav::Geo pos){
 using namespace dash;
 d.fillRect(ox,oy,840,600,DASH_PANEL);
 auto& g=survey;
 if(!g.ready){label(d,ox+20,oy+270,"USE SHP TO LOAD FIELD",3,DASH_MUTED);return;}
 double scale=(std::min)(780.0/g.nx,540.0/g.ny);
 double left=ox+(840-g.nx*scale)/2,bottom=oy+(600+g.ny*scale)/2;
 auto xx=[&](double e){return int(lround(left+(e-g.x0)*scale));};
 auto yy=[&](double n){return int(lround(bottom-(n-g.y0)*scale));};
 for(int y=0;y<g.ny;y++){
  int py=yy(g.y0+y+1),h=yy(g.y0+y)-py;if(h<=0)continue;
  for(int x=0;x<g.nx;){
   if(!g.at(x,y).inside){++x;continue;}
   auto c=heightmap::color(g.at(x,y),range);int end=x+1;
   while(end<g.nx&&g.at(end,y).inside&&heightmap::color(g.at(end,y),range)==c)++end;
   int px=xx(g.x0+x),w=xx(g.x0+end)-px;if(w>0)d.fillRect(px,py,w,h,c);x=end;
  }
 }
 for(unsigned j=0;j<g.shape.parts;j++){
  unsigned a=g.shape.starts[j],end=g.shape.starts[j+1];
  for(unsigned i=a;i<end;i++){auto p=g.shape.vertices[i],q=g.shape.vertices[i+1<end?i+1:a];d.drawLine(xx(p.e),yy(p.n),xx(q.e),yy(q.n),DASH_TEXT);}
 }
 if(fixed&&abnav::coordOk(pos)){
  auto v=abnav::local(g.shape.origin,pos);
  if(v.e>=g.x0&&v.e<=g.x0+g.nx&&v.n>=g.y0&&v.n<=g.y0+g.ny){d.fillCircle(xx(v.e),yy(v.n),6,DASH_CYAN);d.drawCircle(xx(v.e),yy(v.n),7,DASH_TEXT);}
 }
 label(d,ox+800,oy+12,"N",2,DASH_TEXT);
 d.drawLine(ox+806,oy+64,ox+806,oy+32,DASH_TEXT);
 d.fillTriangle(ox+806,oy+30,ox+799,oy+40,ox+813,oy+40,DASH_TEXT);
}
static void button(int y,const char* s,bool active=true){
 auto& d=M5.Display;d.fillRoundRect(900,y,350,56,8,active?dash::DASH_EDGE:dash::DASH_PANEL);
 dash::label(d,915,y+18,s,3,active?dash::DASH_TEXT:dash::DASH_MUTED);
}
static void draw(M5Canvas& canvas,bool sprite,bool fixed,abnav::Geo pos,uint32_t now){
 using namespace dash;
 auto& d=M5.Display;auto& g=survey;
 if(confirmClear&&now-clearAt>4000)confirmClear=false;
 if(sprite){plot(canvas,0,0,fixed,pos);canvas.pushSprite(20,70);}else plot(d,20,70,fixed,pos);
 d.fillRect(880,70,380,610,DASH_BG);
 d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);d.setTextColor(DASH_TEXT);d.setCursor(900,78);
 char lot[128]{};unsigned n=0,glyph=0;while(g.lot[n]&&glyph<13){unsigned char c=g.lot[n];n+=c<128?1:c<224?2:c<240?3:4;++glyph;}memcpy(lot,g.lot,n);
 d.print(g.ready?lot:"圃場未選択");d.setFont(&fonts::Font0);
 char b[64];auto s=g.stats();
 if(g.haveRef)snprintf(b,sizeof(b),"REF %.3f m MSL",g.reference);else snprintf(b,sizeof(b),"REF --");
 label(d,900,113,b,2,DASH_MUTED);
 if(s.measured)snprintf(b,sizeof(b),"HIGH %+5.1f cm",s.high);else snprintf(b,sizeof(b),"HIGH --");
 label(d,900,143,b,3,DASH_TEXT);
 if(s.measured)snprintf(b,sizeof(b),"LOW  %+5.1f cm",s.low);else snprintf(b,sizeof(b),"LOW --");
 label(d,900,180,b,3,DASH_TEXT);
 if(s.measured)snprintf(b,sizeof(b),"DIFF %.1f cm",s.high-s.low);else snprintf(b,sizeof(b),"DIFF --");
 label(d,900,217,b,3,DASH_CYAN);
 snprintf(b,sizeof(b),"CELLS %u/%u  %.1f%%",s.measured,s.total,s.total?100.0*s.measured/s.total:0);label(d,900,255,b,2,DASH_TEXT);
 if(std::isfinite(vacc))snprintf(b,sizeof(b),"vAcc %.1f / %d cm",vacc*100,maxVAccCm);else snprintf(b,sizeof(b),"vAcc -- / %d cm",maxVAccCm);
 label(d,900,280,b,2,DASH_MUTED);
 const char* st=g.saving?"SAVING CSV":g.recording?(!fixed?"WAIT RTK FIX":!std::isfinite(vacc)||vacc<=0||vacc*100>maxVAccCm?"WAIT VERTICAL ACC":"SURVEYING"):status==heightmap::SaveStatus::Failed?"SAVE FAILED - RETRY":status==heightmap::SaveStatus::Busy?"SD BUSY - RETRY":pending?"SAVE OLD FIELD FIRST":g.needsField?"RESELECT SHP":g.unsaved?"UNSAVED":status==heightmap::SaveStatus::Saved?"CSV SAVED":g.ready?"READY":"NO FIELD";
 label(d,900,308,st,2,g.recording?DASH_CYAN:status==heightmap::SaveStatus::Saved?DASH_GREEN:DASH_AMBER);
 snprintf(b,sizeof(b),"[8] SCALE +/-%dcm",range);button(350,b);
 button(420,g.recording?"[5] STOP + SAVE":"[5] START SURVEY",g.recording||(g.ready&&!g.needsField&&!g.saving));
 button(490,"[6] SAVE CSV",g.unsaved&&!g.saving&&!g.recording);
 button(558,confirmClear?"[9] CONFIRM CLEAR":"[9] CLEAR HEIGHT",g.ready&&!g.saving);
 button(622,"[.] RETURN");
 d.fillRect(20,680,840,28,DASH_BG);
 for(int i=0;i<9;i++){heightmap::Cell c{};c.count=1;c.cm=(i-4)*range/4.0f;d.fillRect(190+i*36,680,36,15,heightmap::color(c,range));}
 snprintf(b,sizeof(b),"-%d cm",range);label(d,20,681,b,2,DASH_TEXT);
 snprintf(b,sizeof(b),"+%d cm",range);label(d,530,681,b,2,DASH_TEXT);
 label(d,660,681,"GRAY: NO DATA",2,DASH_MUTED);
}
}
