#pragma once
// Included after Guidance.h, UI exclusively on loopTask. No web write API.
namespace gnsspopup {
static bool show=false,dirty=true,confirmSave=false;
static unsigned hz=5;
static char last[220]{};
static bool autoReadPending=false;
static uint8_t autoReadAttempts=0;
static uint32_t autoReadAfter=0;
static bool workBusy(){return coverpopup::armed||coverpopup::session||coverpopup::grid.recording||heightpopup::survey.recording||heightpopup::survey.saving;}
static void open(){
 if(workBusy())return;
 show=true;dirty=true;confirmSave=false;hz=5;last[0]=0;
 // Keep trying after the connection-time read if it is still pending or failed.
 autoReadPending=true;autoReadAttempts=0;autoReadAfter=millis();
}
static bool hit(int x,int y,int l,int t,int w,int h){return x>=l&&x<l+w&&y>=t&&y<t+h;}
static void close(){if(gnssConfig.busy())return;show=false;confirmSave=false;dash::initialized=false;gnav::initialized=false;gnav::meterDirty=true;}
static bool canSave(){return !workBusy()&&gnssConfig.verified&&!gnssConfig.saved&&gnssConfig.readValid&&gnav::live(millis()).fix;}
static void touch(){
 if(!M5.Touch.getCount())return;auto t=M5.Touch.getDetail();if(!t.wasPressed())return;
 if(hit(t.x,t.y,1050,15,200,54)){close();return;}
 if(gnssConfig.busy()||workBusy())return;
 if(hit(t.x,t.y,40,540,220,64)){autoReadPending=false;gnssConfig.read();confirmSave=false;}
 else if(hit(t.x,t.y,280,540,180,64)){hz=5;confirmSave=false;}
 else if(hit(t.x,t.y,475,540,180,64)){hz=10;confirmSave=false;}
 else if(hit(t.x,t.y,670,540,260,64)){if(gnssConfig.apply(hz))hpEpoch.reset();confirmSave=false;}
 else if(hit(t.x,t.y,945,540,295,64)&&canSave()){if(confirmSave){gnssConfig.save(true);confirmSave=false;}else confirmSave=true;}
 else confirmSave=false;
 dirty=true;
}
static void button(int x,int y,int w,const char* text,bool enabled){auto& d=M5.Display;d.fillRoundRect(x,y,w,64,8,enabled?dash::DASH_EDGE:dash::DASH_PANEL);d.drawRoundRect(x,y,w,64,8,dash::DASH_EDGE);dash::label(d,x+12,y+22,text,2,enabled?dash::DASH_TEXT:dash::DASH_MUTED);}
static void draw(){
 if(!show)return;
 uint32_t now=millis();
 if(gnssConfig.readValid)autoReadPending=false;
 else if(autoReadPending&&gnssConfig.pid&&!gnssConfig.busy()&&int32_t(now-autoReadAfter)>=0){
  autoReadPending=false;
  if(autoReadAttempts<3&&gnssConfig.read()){
   ++autoReadAttempts;autoReadPending=true;autoReadAfter=now+4000;
  }
 }
 auto& c=gnssConfig;bool fix=gnav::live(now).fix;char sig[220];
 snprintf(sig,sizeof(sig),"%s/%s/%u/%u/%u/%u/%u/%u/%u/%u/%u",c.status,c.firmware,unsigned(c.model),unsigned(c.busy()),unsigned(c.readValid),unsigned(c.verified),unsigned(c.saved),unsigned(fix),hz,unsigned(confirmSave),unsigned(workBusy()));
 if(!dirty&&!strcmp(last,sig))return;dirty=false;snprintf(last,sizeof(last),"%s",sig);
 auto& d=M5.Display;d.fillScreen(dash::DASH_BG);dash::label(d,40,22,"GNSS設定",4);
 d.fillRoundRect(1050,15,200,54,8,dash::DASH_EDGE);dash::label(d,1080,34,"閉じる",2,c.busy()?dash::DASH_MUTED:dash::DASH_TEXT);
 char b[130];snprintf(b,sizeof(b),"%s   USB PID %04X   FW %s",gnsscfg::modelName(c.model),unsigned(c.pid),c.firmware[0]?c.firmware:"--");dash::label(d,40,92,b,2);
 snprintf(b,sizeof(b),"STATUS: %s   |   %s",c.status,fix?"RTK FIX":"WAIT RTK FIX");dash::label(d,40,130,b,2,c.verified?dash::DASH_GREEN:dash::DASH_AMBER);
 // Two columns: existing USB/rate settings and UART NMEA output.
 dash::label(d,44,187,"USB / RATE",2,dash::DASH_MUTED);
 dash::label(d,660,187,"UART出力",2,dash::DASH_MUTED);
 for(int x=44;x<=660;x+=616){dash::label(d,x+305,187,"RAM",2,dash::DASH_MUTED);dash::label(d,x+425,187,"PRESET",2,dash::DASH_MUTED);}
 auto target=gnsscfg::preset(hz);
 for(size_t i=0;i<gnsscfg::Count;i++){
  int x=i<9?44:660;int y=220+int(i<9?i:i-9)*31;
  dash::label(d,x,y,gnsscfg::keys[i].label,2);
  if(c.readValid)snprintf(b,sizeof(b),"%u",unsigned(c.current.v[i]));else strcpy(b,"--");
  dash::label(d,x+305,y,b,2);
  snprintf(b,sizeof(b),"%u",unsigned(target.v[i]));dash::label(d,x+425,y,b,2,c.readValid&&c.current.v[i]==target.v[i]?dash::DASH_GREEN:dash::DASH_AMBER);
 }
 dash::label(d,660,432,"GGA / RMC：各NAV周期で出力",2,dash::DASH_MUTED);
 dash::label(d,660,464,"UART通信速度は変更なし",2,dash::DASH_MUTED);
 bool idle=!c.busy()&&!workBusy();button(40,540,220,"READ",idle&&c.pid);button(280,540,180,hz==5?"[5 Hz]":"5 Hz",idle);button(475,540,180,hz==10?"[10 Hz]":"10 Hz",idle);
 button(670,540,260,"APPLY RAM",idle&&c.identified()&&c.readValid);button(945,540,295,confirmSave?"CONFIRM SAVE":"SAVE BBR+FLASH",idle&&canSave());
 dash::label(d,40,626,"APPLYは一時設定。SAVEにはRAM確認と新しいRTK FIXが必要です。",2,dash::DASH_MUTED);
 dash::label(d,40,658,"先に作業・測量をSTOP / DISARMしてください。推奨5 Hz、10 Hzは非対応の場合あり。",2,dash::DASH_MUTED);
}
}
