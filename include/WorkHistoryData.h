#pragma once
#include <stdint.h>
#include <string>
#include <cmath>
#include <cstdio>
#include "FieldQuery.h"
#include "WorkProfile.h"

namespace worklog {
enum class Status:uint8_t {None, Pending, Sent, Ambiguous, NoName, NotConfigured, Offline, NoTime, QueueFull, Failed};
inline const char* statusName(Status status){
 switch(status){
 case Status::None:return "not eligible";
 case Status::Pending:return "queued";
 case Status::Sent:return "sent";
 case Status::Ambiguous:return "multiple fields";
 case Status::NoName:return "no field name";
 case Status::NotConfigured:return "configure org/token";
 case Status::Offline:return "LTE/NTRIP offline";
 case Status::NoTime:return "no GNSS time";
 case Status::QueueFull:return "queue full";
 case Status::Failed:return "send failed";
 }
 return "unknown";
}
inline Status eligibility(const fields::Result& r){
 if(r.status!=fields::Status::Found)return Status::None;
 if(r.matches!=1)return Status::Ambiguous;
 if(!r.lot[0])return Status::NoName;
 return Status::Pending;
}
inline bool safeText(const std::string& s){
 return !s.empty() && s.find_first_of("\r\n")==std::string::npos && s.find('\0')==std::string::npos;
}
inline std::string escape(const std::string& s,bool field){
 std::string out;
 for(char c:s){
   if(c=='\\'||(field?c=='"':(c==' '||c==','||c=='=')))out+='\\';
   out+=c;
 }
 return out;
}
inline std::string encode(const std::string& s){
 const char* hex="0123456789ABCDEF";
 std::string out;
 for(unsigned char c:s){
  if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='.'||c=='_'||c=='~')out+=char(c);
  else {out+='%';out+=hex[c>>4];out+=hex[c&15];}
 }
 return out;
}
inline std::string line(const std::string& measurement,const std::string& name,
 const std::string& operation,const std::string& lot,int64_t timeMs){
 if(!safeText(measurement)||!safeText(name)||!safeText(operation)||!safeText(lot)||timeMs<=0)return {};
 return escape(measurement,false)+",name="+escape(name,false)+" 作業=\""+escape(operation,true)+
   "\",圃場=\""+escape(lot,true)+"\" "+std::to_string(timeMs);
}
inline std::string selectedLine(const std::string& measurement,workprofile::Selection selected,const std::string& lot,int64_t timeMs){
 if(!workprofile::valid(selected))return {};
 return line(measurement,workprofile::machineName(selected.machine),workprofile::operationName(selected.operation),lot,timeMs);
}
// Separate event tag prevents overwriting the existing SHP selection points.
struct Summary {
 double fieldM2=0,workedM2=0,overlapM2=0,newM2=0;
 uint32_t elapsedSeconds=0;
};
inline std::string endLine(const std::string& measurement,workprofile::Selection selected,
 const std::string& lot,int64_t timeMs,const Summary& v){
 if(!workprofile::valid(selected)||!safeText(measurement)||!safeText(lot)||timeMs<=0||
    !std::isfinite(v.fieldM2)||!std::isfinite(v.workedM2)||!std::isfinite(v.overlapM2)||!std::isfinite(v.newM2)||
    v.fieldM2<=0||v.workedM2<0||v.workedM2>v.fieldM2||v.overlapM2<0||v.overlapM2>v.workedM2||v.newM2<0||v.newM2>v.workedM2)return {};
 char nums[250];
 snprintf(nums,sizeof(nums),",field_m2=%.3f,worked_m2=%.3f,overlap_m2=%.3f,new_m2=%.3f,coverage_pct=%.3f,elapsed_s=%lui",
  v.fieldM2,v.workedM2,v.overlapM2,v.newM2,100*v.workedM2/v.fieldM2,(unsigned long)v.elapsedSeconds);
 return escape(measurement,false)+",name="+escape(workprofile::machineName(selected.machine),false)+
 ",event=work_end 作業=\""+escape(workprofile::operationName(selected.operation),true)+"\",圃場=\""+escape(lot,true)+"\""+
 nums+" "+std::to_string(timeMs);
}
inline int64_t utcSeconds(int year,int month,int day,int hour,int minute,int second){
 if(year<2020||year>2099||month<1||month>12||hour<0||hour>23||minute<0||minute>59||second<0||second>59)return 0;
 const int md[]={31,28,31,30,31,30,31,31,30,31,30,31};
 const auto leap=[](int y){return y%4==0&&(y%100!=0||y%400==0);};
 if(day<1||day>md[month-1]+(month==2&&leap(year)))return 0;
 int days=0;
 for(int y=1970;y<year;y++)days+=365+leap(y);
 for(int m=1;m<month;m++)days+=md[m-1]+(m==2&&leap(year));
 return (int64_t(days+day-1)*24+hour)*3600+minute*60+second;
}
}

