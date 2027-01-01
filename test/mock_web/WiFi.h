#pragma once
#include <string>
constexpr int WIFI_AP=1,WIFI_OFF=0;
struct IPAddress {IPAddress(int,int,int,int){} std::string toString()const{return "192.168.4.1";}};
struct FakeWiFi {
 bool enabled=false;
 template<class... T>void setPins(T...){}
 bool mode(int m){enabled=m==WIFI_AP;return true;}
 bool softAPConfig(IPAddress,IPAddress,IPAddress){return enabled;}
 bool softAP(const char*,const char*,int,int,int){return enabled;}
 IPAddress softAPIP(){return {192,168,4,1};}
};
static FakeWiFi WiFi;
