#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
// Native CDC receiver IDs and FTDI FT-X bridge. 01A9 is shared by other u-blox devices;
// MON-VER module identification is mandatory before allowing F9P configuration.
namespace gnsscfg {
inline bool supported(uint16_t vid,uint16_t pid){return (vid==0x1546&&(pid==0x01ab||pid==0x01a9))||(vid==0x0403&&pid==0x6015);}
enum class Model:uint8_t{Unknown,X20P,F9P,Other};
inline const char* modelName(Model m){switch(m){case Model::X20P:return "ZED-X20P";case Model::F9P:return "ZED-F9P";case Model::Other:return "UNSUPPORTED";default:return "UNKNOWN";}}
struct Key {uint32_t id;uint8_t size;const char* label;};
constexpr Key keys[]={
 {0x30210001,2,"Measurement ms"},{0x30210002,2,"NAV ratio"},
 {0x20910009,1,"NAV-PVT"},{0x20910036,1,"HPPOSLLH"},
 {0x209100bd,1,"GGA"},{0x209100c7,1,"GSV"},
 {0x10770004,1,"RTCM3 IN"},{0x10780001,1,"UBX OUT"},{0x10780002,1,"NMEA OUT"}
};
constexpr size_t Count=sizeof(keys)/sizeof(keys[0]);
// UART1/2 variants of the same configuration keys; baud itself is never changed.
inline uint32_t keyId(size_t i,uint8_t port){
 if(!port||i<2)return keys[i].id;
 if(i<6)return keys[i].id-(port==1?2:1);
 if(i==6)return port==1?0x10730004:0x10750004;
 return (port==1?0x10740000:0x10760000)+(i==7?1:2);
}
struct Values {uint16_t v[Count]{};bool operator==(const Values& b)const{for(size_t i=0;i<Count;i++)if(v[i]!=b.v[i])return false;return true;}};
inline Values preset(unsigned hz){Values x{};x.v[0]=hz==10?100:200;x.v[1]=1;x.v[2]=x.v[3]=x.v[4]=1;x.v[5]=hz==10?10:5;x.v[6]=x.v[7]=x.v[8]=1;return x;}
inline void put32(uint8_t* p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=uint8_t(v>>(i*8));}
inline uint32_t get32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
struct Frame {uint8_t bytes[96]{};size_t n=0;};
inline Frame frame(uint8_t cls,uint8_t id,const uint8_t* p,size_t n){
 Frame f;if(n>sizeof(f.bytes)-8)return f;f.bytes[0]=0xb5;f.bytes[1]=0x62;f.bytes[2]=cls;f.bytes[3]=id;f.bytes[4]=uint8_t(n);f.bytes[5]=uint8_t(n>>8);
 if(n)memcpy(f.bytes+6,p,n);uint8_t a=0,b=0;for(size_t i=2;i<n+6;i++){a+=f.bytes[i];b+=a;}f.bytes[n+6]=a;f.bytes[n+7]=b;f.n=n+8;return f;
}
inline Frame get(uint8_t layer,uint8_t port=0){uint8_t p[4+4*Count]{};p[1]=layer;for(size_t i=0;i<Count;i++)put32(p+4+i*4,keyId(i,port));return frame(6,0x8b,p,sizeof(p));}
inline Frame set(const Values& x,uint8_t layers,uint8_t port=0){
 uint8_t p[4+6*Count]{};p[1]=layers;size_t n=4;for(size_t i=0;i<Count;i++){put32(p+n,keyId(i,port));n+=4;p[n++]=uint8_t(x.v[i]);if(keys[i].size==2)p[n++]=uint8_t(x.v[i]>>8);}return frame(6,0x8a,p,n);
}
inline bool decode(const uint8_t* p,size_t n,uint8_t layer,Values& out,uint8_t port=0){
 if(n<4||p[0]!=1||p[1]!=layer||p[2]||p[3])return false;
 Values tmp{};unsigned seen=0;size_t pos=4;
 while(pos<n){if(n-pos<4)return false;uint32_t k=get32(p+pos);pos+=4;size_t i=0;while(i<Count&&keyId(i,port)!=k)++i;
  if(i==Count||(seen&(1u<<i))||n-pos<keys[i].size)return false;
  tmp.v[i]=p[pos++];if(keys[i].size==2)tmp.v[i]|=uint16_t(p[pos++])<<8;seen|=1u<<i;
 }
 if(seen!=((1u<<Count)-1))return false;out=tmp;return true;
}
inline void clean(char* dst,size_t cap,const uint8_t* p,size_t n){size_t i=0;for(;i<n&&i+1<cap&&p[i];i++)dst[i]=p[i]>=32&&p[i]<127?char(p[i]):'?';dst[i]=0;}
enum class Step:uint8_t{None,Probe,Read,WriteRam,VerifyRam,WriteSave,VerifyBbr,VerifyFlash};
struct Controller {
 uint16_t pid=0;uint8_t port=0;Model model=Model::Unknown;char firmware[40]{};
 Step queued=Step::None,waiting=Step::None;uint32_t sentAt=0;
 bool readValid=false,verified=false,saved=false;Values current{},target{};
 const char* status="Connect USB receiver";
 bool busy()const{return queued!=Step::None||waiting!=Step::None;}
 bool identified()const{return model==Model::X20P||model==Model::F9P;}
 bool navAllowed()const{return pid==0x01ab||model==Model::F9P;}
 void connect(uint16_t p,uint8_t uart=0){*this=Controller{};pid=p;port=uart;queued=Step::Probe;status="Identifying receiver";}
 void disconnect(){*this=Controller{};}
 void fail(const char* s){queued=waiting=Step::None;verified=saved=false;readValid=false;status=s;}
 void timeout(uint32_t now){if(waiting!=Step::None&&now-sentAt>=2200)fail("TIMEOUT - READ / retry");}
 bool read(){if(busy()||!pid)return false;verified=saved=readValid=false;queued=identified()?Step::Read:Step::Probe;status="Reading receiver";return true;}
 bool apply(unsigned hz){if(busy()||!identified()||!readValid||(hz!=5&&hz!=10))return false;target=preset(hz);verified=saved=false;queued=Step::WriteRam;status="Applying RAM only";return true;}
 bool save(bool fixed){if(busy()||!identified()||!readValid||!verified||saved||!fixed||!(current==target))return false;queued=Step::WriteSave;status="Saving BBR + Flash";return true;}
 Frame next()const{switch(queued){
 case Step::Probe:return frame(0x0a,0x04,nullptr,0);
 case Step::Read:case Step::VerifyRam:return get(0,port);
 case Step::VerifyBbr:return get(1,port);case Step::VerifyFlash:return get(2,port);
 case Step::WriteRam:return set(target,1,port);case Step::WriteSave:return set(target,6,port);
 default:return Frame{};
 }}
 void sent(uint32_t now){waiting=queued;queued=Step::None;sentAt=now;}
 void onMessage(uint8_t cls,uint8_t id,const uint8_t* p,size_t n){
  auto step=waiting;
  if(step==Step::Probe&&cls==0x0a&&id==0x04&&n>=40){
   clean(firmware,sizeof(firmware),p,30);model=Model::Other;
   for(size_t off=40;off+30<=n;off+=30){char ext[31];clean(ext,sizeof(ext),p+off,30);
    if(!strncmp(ext,"MOD=ZED-F9P",11)||!strncmp(ext,"MOD=F9P",7))model=Model::F9P;
    if(!strncmp(ext,"MOD=ZED-X20P",12)||!strncmp(ext,"MOD=X20P",8))model=Model::X20P;
   }
   if(((pid==0x01a9||pid==0x6015)&&model!=Model::F9P)||(pid==0x01ab&&model!=Model::X20P))model=Model::Other;
   waiting=Step::None;if(identified()){queued=Step::Read;status="Reading current settings";}else status="Unknown model - writes blocked";return;
  }
  if(cls==5&&n==2&&p[0]==6){
   if(id==0&&((p[1]==0x8a&&(step==Step::WriteRam||step==Step::WriteSave))||(p[1]==0x8b&&(step==Step::Read||step==Step::VerifyRam||step==Step::VerifyBbr||step==Step::VerifyFlash)))){fail("NAK - setting unsupported");return;}
   if(id==1&&p[1]==0x8a&&(step==Step::WriteRam||step==Step::WriteSave)){waiting=Step::None;queued=step==Step::WriteRam?Step::VerifyRam:Step::VerifyBbr;status="ACK - verifying";return;}
  }
  if(cls!=6||id!=0x8b||(step!=Step::Read&&step!=Step::VerifyRam&&step!=Step::VerifyBbr&&step!=Step::VerifyFlash))return;
  uint8_t layer=step==Step::VerifyBbr?1:step==Step::VerifyFlash?2:0;
  // Ignore responses from another layer or malformed payload; timeout instead.
  Values got{};if(!decode(p,n,layer,got,port))return;
  waiting=Step::None;
  if(step==Step::Read){current=got;readValid=true;status="Read OK - select rate and APPLY";return;}
  if(!(got==target)){fail("READBACK MISMATCH - not verified");return;}
  if(step==Step::VerifyRam){current=got;readValid=verified=true;status="RAM verified - check RTK FIX";}
  else if(step==Step::VerifyBbr){queued=Step::VerifyFlash;status="BBR verified - checking Flash";}
  else{saved=true;verified=true;status="BBR + Flash VERIFIED";}
 }
};
}
