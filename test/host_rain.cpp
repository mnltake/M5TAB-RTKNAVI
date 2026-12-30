#include "RainData.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace rain;
 auto path=requestPath(35.1,136.9,"a+b&c");
 assert(path=="/weather/V1/place?coordinates=136.9000000,35.1000000&interval=10&past=0&output=xml&appid=a%2Bb%26c");
 assert(requestPath(NAN,136,"x").empty()&&requestPath(35,136,"").empty());
 std::string xml="<YDF><ResultInfo><Status>200</Status></ResultInfo><Feature><Property><WeatherList>";
 const char* times[]={"202612292340","202612292350","202612300000","202612300010","202612300020","202612300030","202612300040"};
 for(int i=0;i<7;i++)xml+="<Weather><Type>"+std::string(i?"forecast":"observation")+"</Type><Date>"+times[i]+"</Date><Rainfall>"+std::to_string(i*0.25)+"</Rainfall></Weather>";
 xml+="</WeatherList></Property></Feature></YDF>";
 Reply r;assert(parse(xml,r));assert(r.points[0].rate==0&&r.points[6].rate==1.5f&&!strcmp(r.points[2].date,times[2]));
 auto bad=xml;bad.replace(bad.find("202612300010"),12,"202612300011");assert(!parse(bad,r));
 bad=xml;bad.replace(bad.find("0.250000"),8,"NaN");assert(!parse(bad,r));
 assert(!parse(xml.substr(0,xml.size()/2),r));
 int code=0;std::string body;
 auto raw="HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(xml.size())+"\r\n\r\n"+xml;
 assert(decodeHttp(raw.substr(0,raw.size()-10),false,code,body)==Decode::More);
 assert(decodeHttp(raw,false,code,body)==Decode::Done&&body==xml);
 char length[20];snprintf(length,sizeof(length),"%zx",xml.size());
 raw=std::string("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n")+length+"\r\n"+xml+"\r\n0\r\n\r\n";
 assert(decodeHttp(raw.substr(0,raw.size()-1),false,code,body)==Decode::More);
 assert(decodeHttp(raw,false,code,body)==Decode::Done&&body==xml);
 assert(decodeHttp("HTTP/1.1 403 Forbidden\r\n\r\n",false,code,body)==Decode::Done&&code==403);
 assert(decodeHttp("HTTP/1.1 200 OK\r\n\r\n"+xml,true,code,body)==Decode::Done&&body==xml);
 std::cout<<"Rain: coordinates, appid encoding, XML, date rollover, missing data, HTTP content length/chunks/errors: PASS\n";
}
