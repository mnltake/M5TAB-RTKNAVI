#include "SdFields.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <filesystem>
uint32_t mockMillis=0;
int main(int argc,char**argv){
 using namespace fields;
 assert(sdfields::begin()&&mockTaskStack==24*1024);
 static Result response,scratch;
 response.status=Status::Found;response.map.count=5;response.matches=1;
 mount4=mount1=ESP_ERR_TIMEOUT;
 sdfields::readCardInto(35,136,response,scratch);
 assert(response.status==Status::NoSD&&calls4==1&&calls1==1&&!mounted);
 assert(response.map.count==0&&response.matches==0);
 mount4=ESP_FAIL;
 assert(sdfields::readCard(35,136).status==Status::BadFilesystem&&calls4==2&&calls1==1&&!mounted);
 // Export is unique on repeated timestamps and does not replace prior files.
 {
  char path[]="/tmp/tab5-height-XXXXXX";assert(mkdtemp(path));
  fields::Result f;f.status=Status::Found;f.matches=1;f.record=8;
  f.map.origin={35,136.9};f.map.parts=1;f.map.count=5;f.map.starts[1]=5;
  fields::MapVertex v[]={{0,0},{2,0},{2,2},{0,2},{0,0}};memcpy(f.map.vertices,v,sizeof(v));
  heightmap::Survey h;assert(h.select(f)&&h.start());
  assert(h.sample(true,heightmap::centerGeo(f.map.origin,.5,.5),10,.02,1,5));h.stop();
  char a[96]{},b[96]{};
  assert(sdfields::writeHeightFile(h,123,a,sizeof(a),path));
  assert(sdfields::writeHeightFile(h,123,b,sizeof(b),path)&&strcmp(a,b));
  auto dir=std::filesystem::path(path)/"HEIGHT";
  assert(std::filesystem::exists(dir/a)&&std::filesystem::exists(dir/b));
  std::ifstream in(dir/a);std::string line;getline(in,line);assert(line.find("relative_cm")!=std::string::npos);
  assert(!sdfields::writeHeightFile(h,123,a,sizeof(a),"/nonexistent-height-root"));
  std::filesystem::remove_all(path);
 }
 if(argc==4){
  const char* root=argv[1];double lat=atof(argv[2]),lon=atof(argv[3]);
  mount4=ESP_ERR_TIMEOUT;mount1=ESP_OK;
  sdfields::readCardInto(lat,lon,response,scratch,root);
  const auto& r=response;
  assert(r.status==Status::Found&&r.matches==1&&r.abValid&&r.outsideSign&&!mounted&&calls1==2);
  mount4=ESP_OK;auto r2=sdfields::readCard(lat,lon,root);
  assert(r2.record==r.record&&r2.alat==r.alat&&r2.outsideSign==r.outsideSign&&powerCalls==1);
  assert(sdfields::readCard(0,0,root).status==Status::Outside);
  auto ep=std::filesystem::path(root)/"SHP/fields_AB.epsg";assert(!std::filesystem::exists(ep));
  {std::ofstream f(ep);f<<"2449";}
  assert(sdfields::readCard(lat,lon,root).status==Status::BadEPSG&&!mounted);
  std::filesystem::remove(ep);
  assert(sdfields::readCard(lat,lon,"/nonexistent-sd-test").status==Status::FileMissing&&!mounted);
  unmountErr=ESP_ERR_INVALID_STATE;
  assert(sdfields::readCard(lat,lon,root).status==Status::IOError);
  assert(sdfields::readCard(lat,lon,root).status==Status::IOError);
 }
 puts("SDMMC: LDO4, 4-bit/1-bit fallback, FAT failure, VFS search, no format, remount/unmount failure: PASS");
}
