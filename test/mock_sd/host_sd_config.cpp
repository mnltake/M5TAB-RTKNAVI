#include "SdFields.h"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <cstdlib>
uint32_t mockMillis=0;
int main(){
 using C=rtkcfg::Status;
 char dir[]="/tmp/rtk-config-test-XXXXXX";assert(mkdtemp(dir));
 std::string file=std::string(dir)+"/config.ini";
 mount4=mount1=ESP_ERR_TIMEOUT;
 assert(sdfields::loadConfig(dir).status==C::NoSD&&!rtkcfg::ntripReady()&&!mounted);
 mount4=ESP_FAIL;
 assert(sdfields::loadConfig(dir).status==C::BadFilesystem&&!mounted);
 mount4=ESP_ERR_TIMEOUT;mount1=ESP_OK;
 assert(sdfields::loadConfig(dir).status==C::Missing&&!mounted);
 {std::ofstream f(file);f<<"NTRIP_USER=fake\nNTRIP_PASSWORD=fake\ninfluxdb_token=fake\ninfluxdb_org=fake\nyahoo_api_appid=fake\n";}
 assert(sdfields::loadConfig(dir).status==C::Ready&&!mounted&&rtkcfg::ntripReady()&&rtkcfg::historyReady()&&rtkcfg::rainReady());
 assert(powerCalls==1);
 assert(sdfields::readCard(35,136,dir).status==fields::Status::FileMissing&&!mounted&&rtkcfg::ntripReady());
 {std::ofstream f(file);f<<"NTRIP_PORT=invalid\n";}
 assert(sdfields::loadConfig(dir).status==C::Invalid&&!mounted&&!rtkcfg::ntripReady()&&!rtkcfg::data.NTRIP_PASSWORD[0]);
 {std::ofstream f(file);f<<"NTRIP_REQUIRE_AUTH=false\n";}
 unmountErr=ESP_ERR_INVALID_STATE;
 assert(sdfields::loadConfig(dir).status==C::IOError&&!rtkcfg::ntripReady());
 assert(sdfields::readCard(35,136,dir).status==fields::Status::IOError);
 std::filesystem::remove_all(dir);
 puts("SD config + SHP shared mount: no card, FAT, missing, fallback, valid, malformed, unmount failure PASS");
}
