#pragma once
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#include <cstring>
#include "WorkHistoryData.h"
namespace rain {
enum class Status:uint8_t {Pending,Ok,NoPosition,NoAppId,NoTime,Offline,Busy,TlsError,HttpError,BadData};
struct Point {char date[13]{};float rate=0;};
struct Job {uint32_t token=0;double lat=0,lon=0;};
struct Reply {uint32_t token=0;Status status=Status::BadData;int http=0;Point points[7]{};};
inline std::string requestPath(double lat,double lon,const std::string& appid){
 if(!std::isfinite(lat)||!std::isfinite(lon)||std::abs(lat)>90||std::abs(lon)>180||!worklog::safeText(appid))return {};
 char coordinates[80];snprintf(coordinates,sizeof(coordinates),"%.7f,%.7f",lon,lat);
 std::string path="/weather/V1/place?coordinates="+std::string(coordinates)+"&interval=10&past=0&output=xml&appid="+worklog::encode(appid);
 return path.size()<2000?path:std::string{};
}
inline std::string trim(std::string s){
 size_t a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos)return {};
 return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
inline bool element(const std::string& xml,const char* name,std::string& value){
 std::string a="<"+std::string(name)+">",b="</"+std::string(name)+">";
 size_t start=xml.find(a);if(start==std::string::npos)return false;start+=a.size();
 size_t end=xml.find(b,start);if(end==std::string::npos)return false;
 value=trim(xml.substr(start,end-start));return true;
}
inline int num(const std::string& s,size_t pos,size_t n){return atoi(s.substr(pos,n).c_str());}
inline int64_t dateTime(const std::string& s){
 if(s.size()!=12||s.find_first_not_of("0123456789")!=std::string::npos)return 0;
 return worklog::utcSeconds(num(s,0,4),num(s,4,2),num(s,6,2),num(s,8,2),num(s,10,2),0);
}
// Parse the documented single-location XML; require actual obs + six 10 min forecasts.
// Never substitute a zero reading for a missing/invalid value.
inline bool parse(const std::string& xml,Reply& reply){
 std::string list,state;
 if(!element(xml,"Status",state)||state!="200"||!element(xml,"WeatherList",list))return false;
 size_t pos=0;int64_t start=0;Point points[7]{};
 for(int i=0;i<7;i++){
  size_t a=list.find("<Weather>",pos);if(a==std::string::npos)return false;
  size_t b=list.find("</Weather>",a);if(b==std::string::npos)return false;
  std::string obj=list.substr(a+9,b-a-9),type,date,val;
  if(!element(obj,"Type",type)||type!=(i?"forecast":"observation")||!element(obj,"Date",date)||!element(obj,"Rainfall",val))return false;
  int64_t t=dateTime(date);if(!t)return false;if(!i)start=t;else if(t!=start+i*600)return false;
  char* end=nullptr;double rate=strtod(val.c_str(),&end);
  if(!end||end==val.c_str()||*end||!std::isfinite(rate)||rate<0||rate>10000)return false;
  memcpy(points[i].date,date.c_str(),13);points[i].rate=float(rate);pos=b+10;
 }
 if(list.find("<Weather>",pos)!=std::string::npos)return false;
 memcpy(reply.points,points,sizeof(points));return true;
}
// Bounded HTTP/1.x response decoding, including chunked transfer.
enum class Decode {More,Done,Invalid};
inline Decode decodeHttp(const std::string& raw,bool eof,int& code,std::string& body){
 body.clear();size_t p=raw.find("\r\n\r\n");
 if(p==std::string::npos)return raw.size()>8192||eof?Decode::Invalid:Decode::More;
 if(p>8192||raw.compare(0,5,"HTTP/")!=0||sscanf(raw.c_str(),"HTTP/%*s %d",&code)!=1)return Decode::Invalid;
 if(code!=200)return Decode::Done;
 std::string header=raw.substr(0,p);
 for(char& c:header)c=char(std::tolower(static_cast<unsigned char>(c)));
 size_t start=p+4;const size_t limit=16000;
 if(header.find("\r\ncontent-encoding:")!=std::string::npos&&header.find("\r\ncontent-encoding: identity")==std::string::npos)return Decode::Invalid;
 if(header.find("\r\ntransfer-encoding:")!=std::string::npos){
  if(header.find("\r\ntransfer-encoding: chunked")==std::string::npos)return Decode::Invalid;
  while(true){
   size_t end=raw.find("\r\n",start);if(end==std::string::npos)return eof?Decode::Invalid:Decode::More;
   std::string size=raw.substr(start,end-start);size=size.substr(0,size.find(';'));
   if(size.empty()||size.size()>8||size.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)return Decode::Invalid;
   unsigned long len=strtoul(size.c_str(),nullptr,16);start=end+2;
   if(len>limit-body.size())return Decode::Invalid;
   if(!len){if(raw.size()<start+2)return eof?Decode::Invalid:Decode::More;
     if(raw.compare(start,2,"\r\n")==0||raw.find("\r\n\r\n",start)!=std::string::npos)return Decode::Done;return eof?Decode::Invalid:Decode::More;}
   if(raw.size()<start+len+2)return eof?Decode::Invalid:Decode::More;
   if(raw.compare(start+len,2,"\r\n")!=0)return Decode::Invalid;
   body.append(raw,start,len);start+=len+2;
  }
 }
 size_t cl=header.find("\r\ncontent-length:");
 if(cl!=std::string::npos){
  cl+=17;size_t e=header.find("\r\n",cl);std::string s=trim(header.substr(cl,e-cl));
  if(s.empty()||s.size()>6||s.find_first_not_of("0123456789")!=std::string::npos)return Decode::Invalid;
  size_t len=strtoul(s.c_str(),nullptr,10);if(len>limit)return Decode::Invalid;
  if(raw.size()-start<len)return eof?Decode::Invalid:Decode::More;
  body=raw.substr(start,len);return Decode::Done;
 }
 if(raw.size()-start>limit)return Decode::Invalid;
 if(!eof)return Decode::More;body=raw.substr(start);return Decode::Done;
}
}
