#pragma once
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
struct Preferences {
 std::string ns;
 static std::unordered_map<std::string,std::vector<unsigned char>>& data(){
  static std::unordered_map<std::string,std::vector<unsigned char>> values;return values;
 }
 bool begin(const char* name,bool){ns=name;return true;}
 size_t putBytes(const char* key,const void* src,size_t n){
  const auto* p=static_cast<const unsigned char*>(src);data()[ns+"/"+key]=std::vector<unsigned char>(p,p+n);return n;
 }
 size_t getBytesLength(const char* key){auto it=data().find(ns+"/"+key);return it==data().end()?0:it->second.size();}
 size_t getBytes(const char* key,void* dst,size_t n){
  auto it=data().find(ns+"/"+key);if(it==data().end()||it->second.size()!=n)return 0;
  memcpy(dst,it->second.data(),n);return n;
 }
 void end(){}
};
