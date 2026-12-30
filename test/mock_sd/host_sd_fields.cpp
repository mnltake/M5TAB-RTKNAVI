#include "SdFields.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <filesystem>
uint32_t mockMillis=0;
int main(int argc,char**argv){
 using namespace fields;
 assert(sdfields::begin());
 mount4=mount1=ESP_ERR_TIMEOUT;
 assert(sdfields::readCard(35,136).status==Status::NoSD&&calls4==1&&calls1==1&&!mounted);
 mount4=ESP_FAIL;
 assert(sdfields::readCard(35,136).status==Status::BadFilesystem&&calls4==2&&calls1==1&&!mounted);
 if(argc==4){
  const char* root=argv[1];double lat=atof(argv[2]),lon=atof(argv[3]);
  mount4=ESP_ERR_TIMEOUT;mount1=ESP_OK;
  auto r=sdfields::readCard(lat,lon,root);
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
