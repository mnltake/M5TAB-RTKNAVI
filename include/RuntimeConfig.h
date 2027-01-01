#pragma once
// Runtime settings loaded once before network/BLE/SD worker tasks start.
// No secrets in firmware, serial logs, or Preferences.
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <cstring>
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <memory>
#include <new>
#include "FtdiUsb.h"

namespace rtkcfg {
struct Settings {
 char APN[96]="povo.jp";
 char NTRIP_HOST[128]="52.194.74.83";
 uint16_t NTRIP_PORT=2101;
 char NTRIP_MOUNT[128]="HIGASHIURA";
 bool NTRIP_REQUIRE_AUTH=true;
 char NTRIP_USER[128]="";
 char NTRIP_PASSWORD[256]="";
 int CATM_RX_PIN=54,CATM_TX_PIN=53,CATM_BAUD=115200;
 bool LOG_NMEA=false;
 char influxdb_host[160]="https://us-east-1-1.aws.cloud2.influxdata.com";
 char influxdb_database[128]="gpslog";
 char influxdb_token[512]="";
 char influxdb_org[128]="";
 char influxdb_measurement[128]="gpslog";
 char yahoo_api_appid[256]="";
 char line_messageAPI_access_token[512]="";
 char BLEKEY_NAME[96]="ELECOM BT 10Keypad";
 char BLEKEY_ADDRESS[18]="";
 bool WORK_SWITCH_GPIO=false;
 int WORK_SWITCH_PIN=49,WORK_SWITCH_DEBOUNCE_MS=100;
 bool WORK_SWITCH_ACTIVE_LOW=true;
 bool LED_BAR_ENABLE=false,LED_BAR_REVERSE=false,LED_BAR_HEX=false;
 int LED_BAR_PIN=49,LED_BAR_BRIGHTNESS=32;
 int HEIGHT_MAX_VACC_CM=5;
 bool WEB_AP_ENABLE=false;
 char WEB_AP_PASSWORD[64]="";
 int GNSS_FTDI_BAUD=0,GNSS_FTDI_UART=1;
};
enum class Status:uint8_t {NotRead,Ready,NoSD,BadFilesystem,Missing,Invalid,IOError};
struct Report {Status status=Status::NotRead;unsigned line=0;const char* reason="";};
static Settings data{};
static Report report{};
inline const char* statusName(Status s){
 switch(s){
  case Status::Ready:return "CONFIG: SD OK";
  case Status::NoSD:return "CONFIG: NO SD";
  case Status::BadFilesystem:return "CONFIG: FAT ERROR";
  case Status::Missing:return "CONFIG: NO config.ini";
  case Status::Invalid:return "CONFIG: INVALID";
  case Status::IOError:return "CONFIG: READ ERROR";
  default:return "CONFIG: NOT READ";
 }
}
inline bool loaded(){return report.status==Status::Ready;}
inline bool ntripReady(){return loaded()&&(!data.NTRIP_REQUIRE_AUTH||(data.NTRIP_USER[0]&&data.NTRIP_PASSWORD[0]));}
inline bool historyReady(){return loaded()&&data.influxdb_token[0]&&data.influxdb_org[0]&&data.influxdb_database[0]&&data.influxdb_measurement[0];}
inline bool webReady(){return loaded()&&data.WEB_AP_ENABLE&&strlen(data.WEB_AP_PASSWORD)>=8;}
inline bool rainReady(){return loaded()&&data.yahoo_api_appid[0];}
constexpr size_t MAX_FILE=8192,MAX_LINE=1024;
inline std::string trim(const std::string& s){
 size_t a=s.find_first_not_of(" \t"),b=s.find_last_not_of(" \t");
 return a==std::string::npos?"":s.substr(a,b-a+1);
}
inline bool text(const std::string& s){
 for(unsigned char c:s)if(c<32||c==127)return false;
 return true;
}
inline bool allowed(const std::string& s,const char* extras){
 if(s.empty())return false;
 for(unsigned char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||strchr(extras,c)))return false;
 return true;
}
inline bool address(const std::string& s){
 if(s.empty())return true;if(s.size()!=17)return false;
 for(size_t i=0;i<s.size();i++){
  char c=s[i];
  if(i%3==2){if(c!=':')return false;}
  else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
 }return true;
}
inline bool https(const std::string& s){
 if(s.compare(0,8,"https://")!=0)return false;
 std::string h=s.substr(8);while(!h.empty()&&h.back()=='/')h.pop_back();
 return allowed(h,".-");
}
template<size_t N> inline bool copy(char (&dst)[N],const std::string& s){
 if(s.size()>=N||!text(s))return false;memcpy(dst,s.c_str(),s.size()+1);return true;
}
inline bool boolean(const std::string& s,bool& v){
 if(s=="true"||s=="1"){v=true;return true;}
 if(s=="false"||s=="0"){v=false;return true;}return false;
}
inline bool number(const std::string& s,int lo,int hi,int& v){
 if(s.empty()||s.size()>9)return false;
 for(char c:s)if(c<'0'||c>'9')return false;
 unsigned long n=strtoul(s.c_str(),nullptr,10);
 if(n<(unsigned long)lo||n>(unsigned long)hi)return false;
 v=int(n);return true;
}
// Strict, flat KEY=value format. No sections, no inline comments, no quotes
// stripped. Values can contain '=' and '#' (first '=' is separator).
// All changes are transactional: invalid file never publishes partial data.
inline Report parse(const std::string& input,Settings& output){
 if(input.size()>MAX_FILE)return {Status::Invalid,0,"file too large"};
 std::unique_ptr<Settings> staging(new(std::nothrow) Settings{});
 if(!staging)return {Status::IOError,0,"memory"};
 Settings& s=*staging;uint64_t seen=0;unsigned ln=0;
 const char* keys[]={"APN","NTRIP_HOST","NTRIP_PORT","NTRIP_MOUNT","NTRIP_REQUIRE_AUTH",
 "NTRIP_USER","NTRIP_PASSWORD","CATM_RX_PIN","CATM_TX_PIN","CATM_BAUD","LOG_NMEA",
 "influxdb_host","influxdb_database","influxdb_token","influxdb_org","influxdb_measurement",
 "yahoo_api_appid","line_messageAPI_access_token","BLEKEY_NAME","BLEKEY_ADDRESS",
 "WORK_SWITCH_MODE","WORK_SWITCH_PIN","WORK_SWITCH_ACTIVE_LOW","WORK_SWITCH_DEBOUNCE_MS",
 "LED_BAR_ENABLE","LED_BAR_PIN","LED_BAR_BRIGHTNESS","LED_BAR_REVERSE","LED_BAR_TYPE","HEIGHT_MAX_VACC_CM","WEB_AP_ENABLE","WEB_AP_PASSWORD","GNSS_FTDI_BAUD","GNSS_FTDI_UART"};
 size_t p=0;
 if(input.compare(0,3,"\xef\xbb\xbf")==0)p=3;
 while(p<input.size()){
  ++ln;size_t e=input.find('\n',p);if(e==std::string::npos)e=input.size();
  if(e-p>MAX_LINE)return {Status::Invalid,ln,"line too long"};
  std::string raw=input.substr(p,e-p);p=e<input.size()?e+1:e;
  if(!raw.empty()&&raw.back()=='\r')raw.pop_back();
  for(unsigned char c:raw)if((c<32&&c!='\t')||c==127)return {Status::Invalid,ln,"invalid control character"};
  auto l=trim(raw);if(l.empty()||l[0]=='#'||l[0]==';')continue;
  size_t eq=l.find('=');if(eq==std::string::npos)return {Status::Invalid,ln,"expected key=value"};
  auto k=trim(l.substr(0,eq)),v=trim(l.substr(eq+1));
  constexpr int count=sizeof(keys)/sizeof(keys[0]);
  static_assert(count<=64,"Configuration seen mask capacity");
  int i=0;for(;i<count;i++)if(k==keys[i])break;
  if(i==count)return {Status::Invalid,ln,"unknown key"};
  uint64_t bit=uint64_t(1)<<i;if(seen&bit)return {Status::Invalid,ln,"duplicate key"};seen|=bit;
  int n=0;bool ok=false;
  switch(i){
   case 0:ok=allowed(v,".-_")&&copy(s.APN,v);break;
   case 1:ok=allowed(v,".-")&&copy(s.NTRIP_HOST,v);break;
   case 2:ok=number(v,1,65535,n);if(ok)s.NTRIP_PORT=uint16_t(n);break;
   case 3:ok=allowed(v,"._~-/")&&v[0]!='/'&&copy(s.NTRIP_MOUNT,v);break;
   case 4:ok=boolean(v,s.NTRIP_REQUIRE_AUTH);break;
   case 5:ok=v.find(':')==std::string::npos&&copy(s.NTRIP_USER,v);break;
   case 6:ok=copy(s.NTRIP_PASSWORD,v);break;
   case 7:ok=number(v,54,54,s.CATM_RX_PIN);break; // verified Tab5 Port A wiring
   case 8:ok=number(v,53,53,s.CATM_TX_PIN);break;
   case 9:ok=number(v,9600,921600,s.CATM_BAUD);break;
   case 10:ok=boolean(v,s.LOG_NMEA);break;
   case 11:ok=https(v)&&copy(s.influxdb_host,v);break;
   case 12:ok=!v.empty()&&copy(s.influxdb_database,v);break;
   case 13:ok=v.find(' ')==std::string::npos&&copy(s.influxdb_token,v);break;
   case 14:ok=copy(s.influxdb_org,v);break;
   case 15:ok=!v.empty()&&copy(s.influxdb_measurement,v);break;
   case 16:ok=copy(s.yahoo_api_appid,v);break;
   case 17:ok=copy(s.line_messageAPI_access_token,v);break;
   case 18:ok=!v.empty()&&copy(s.BLEKEY_NAME,v);break;
   case 19:ok=address(v)&&copy(s.BLEKEY_ADDRESS,v);break;
   case 20:ok=v=="MANUAL"||v=="GPIO";if(ok)s.WORK_SWITCH_GPIO=v=="GPIO";break;
   case 21:ok=number(v,49,50,s.WORK_SWITCH_PIN);break; // Ext.Port1 J9 pin 9 or 10
   case 22:ok=boolean(v,s.WORK_SWITCH_ACTIVE_LOW);break;
   case 23:ok=number(v,20,500,s.WORK_SWITCH_DEBOUNCE_MS);break;
   case 24:ok=boolean(v,s.LED_BAR_ENABLE);break;
   case 25:ok=number(v,49,50,s.LED_BAR_PIN);break;
   case 26:ok=number(v,1,48,s.LED_BAR_BRIGHTNESS);break;
   case 27:ok=boolean(v,s.LED_BAR_REVERSE);break;
   case 28:ok=v=="HEX"||v=="STRIP";if(ok)s.LED_BAR_HEX=v=="HEX";break;
   case 29:ok=number(v,1,30,s.HEIGHT_MAX_VACC_CM);break;
   case 30:ok=boolean(v,s.WEB_AP_ENABLE);break;
   case 31:
    ok=v.empty()||(v.size()>=8&&v.size()<=63);
    for(unsigned char c:v)if(c<32||c>126)ok=false;
    ok=ok&&copy(s.WEB_AP_PASSWORD,v);break;
   case 32:ok=number(v,0,921600,n)&&ftdi::validBaud(n);if(ok)s.GNSS_FTDI_BAUD=n;break;
   case 33:ok=number(v,1,2,s.GNSS_FTDI_UART);break;
  }
  if(!ok)return {Status::Invalid,ln,"invalid value"};
 }
 if(!seen)return {Status::Invalid,0,"no settings"};
 // Fixed polarity per physical input. If omitted, infer from the pin.
 // Explicit conflicting settings must not silently invert the work signal.
 bool expectedLow=s.WORK_SWITCH_PIN==49;
 if((seen&(uint32_t(1)<<22))&&s.WORK_SWITCH_ACTIVE_LOW!=expectedLow)
  return {Status::Invalid,0,"work switch pin/polarity mismatch"};
 s.WORK_SWITCH_ACTIVE_LOW=expectedLow;
 if(s.LED_BAR_ENABLE&&s.WORK_SWITCH_GPIO){
  if(!(seen&(uint32_t(1)<<25)))s.LED_BAR_PIN=s.WORK_SWITCH_PIN==49?50:49;
  if(s.LED_BAR_PIN==s.WORK_SWITCH_PIN)return {Status::Invalid,0,"LED bar/work switch pin conflict"};
 }
 output=s;return {Status::Ready,0,""};
}
inline Report readFile(const char* path,Settings& output){
 errno=0;FILE* f=fopen(path,"rb");
 if(!f)return {errno==ENOENT?Status::Missing:Status::IOError,0,"open"};
 std::string raw;char buf[256];bool oversized=false;
 for(;;){
  size_t n=fread(buf,1,sizeof(buf),f);
  if(raw.size()+n>MAX_FILE){oversized=true;break;}
  raw.append(buf,n);if(n<sizeof(buf))break;
 }
 bool io=ferror(f)!=0;if(fclose(f)!=0)io=true;
 if(io)return {Status::IOError,0,"read"};
 if(oversized)return {Status::Invalid,0,"file too large"};
 return parse(raw,output);
}
}

