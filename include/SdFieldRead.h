#pragma once
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include "FieldQuery.h"
namespace sdfields {
// VFS file adapter, read-only. Files close before SDMMC unmount.
class FileReader : public fields::Reader {
 FILE* f=nullptr;uint32_t length=0;bool& io;
 public:
 FileReader(const char* path,bool& error):io(error){
  struct stat st{};
  if(stat(path,&st)!=0){if(errno!=ENOENT&&errno!=ENOTDIR)io=true;return;}
  if(!S_ISREG(st.st_mode))return;
  if(st.st_size<0||uint64_t(st.st_size)>UINT32_MAX){io=true;return;}
  f=fopen(path,"rb");
  if(!f){io=true;return;}
  length=uint32_t(st.st_size);
 }
 ~FileReader(){if(f)fclose(f);}
 FileReader(const FileReader&)=delete;
 FileReader& operator=(const FileReader&)=delete;
 bool opened()const{return f!=nullptr;}
 uint32_t size()const override{return length;}
 bool read(uint32_t off,void* dst,size_t n)override{
  if(!f||off>length||n>length-off)return false;
  if(!n)return true;
  if(fseeko(f,off,SEEK_SET)!=0||fread(dst,1,n,f)!=n){io=true;return false;}
  return true;
 }
};
inline void searchInto(const char* root,double lat,double lon,fields::Result& r,fields::Result& scratch){
 using namespace fields;
 r.reset();Point p;
 if(!geoPoint(lat,lon,p)){r.status=Status::Outside;return;}
 char shp[256],dbf[256],epsg[256];
 if(snprintf(shp,sizeof(shp),"%s/SHP/fields_AB.shp",root)>=int(sizeof(shp))||
    snprintf(dbf,sizeof(dbf),"%s/SHP/fields_AB.dbf",root)>=int(sizeof(dbf))||
    snprintf(epsg,sizeof(epsg),"%s/SHP/fields_AB.epsg",root)>=int(sizeof(epsg))){r.status=Status::IOError;return;}
 bool io=false;
 FileReader a(shp,io),b(dbf,io);
 if(io){r.status=Status::IOError;return;}
 if(!a.opened()||!b.opened()){r.status=Status::FileMissing;return;}
 // Optional CRS metadata must be geographic. SHX not required.
 struct stat st{};
 if(stat(epsg,&st)==0){
  FileReader e(epsg,io);char buf[32]{};
  if(!e.opened()||!e.size()||e.size()>=sizeof(buf)||!e.read(0,buf,e.size())){r.status=io?Status::IOError:Status::BadEPSG;return;}
  char* end=nullptr;long code=strtol(buf,&end,10);
  while(*end==' '||*end=='\r'||*end=='\n'||*end=='\t')++end;
  if((code!=4326&&code!=4612&&code!=6668)||*end){r.status=Status::BadEPSG;return;}
 }else if(errno!=ENOENT&&errno!=ENOTDIR){r.status=Status::IOError;return;}
 queryInto(a,b,p,r,scratch);
 if(io)r.status=Status::IOError;
 return;
}
inline fields::Result search(const char* root,double lat,double lon){
 fields::Result r,scratch;searchInto(root,lat,lon,r,scratch);return r;
}
}
