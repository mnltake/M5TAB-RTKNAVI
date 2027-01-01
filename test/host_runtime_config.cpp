#include "RuntimeConfig.h"
#include <cassert>
#include <cstdio>
using namespace rtkcfg;
int main(){
 Settings s{};
 assert(!ntripReady()&&!historyReady()&&!rainReady());
 assert(readFile("config.example.ini",s).status==Status::Ready);
 assert(!s.WORK_SWITCH_GPIO&&s.WORK_SWITCH_PIN==49&&s.WORK_SWITCH_DEBOUNCE_MS==100);
 assert(s.NTRIP_PORT==2101&&!strcmp(s.NTRIP_HOST,"52.194.74.83")&&!s.NTRIP_PASSWORD[0]);
 std::string example="\xef\xbb\xbf# comment\r\n APN = test.apn\r\nNTRIP_HOST=caster.test\r\nNTRIP_PORT=1234\r\nNTRIP_MOUNT=TEST\r\n"
 "NTRIP_REQUIRE_AUTH=1\r\nNTRIP_USER=test-user\r\nNTRIP_PASSWORD=fake=#secret\r\n"
 "influxdb_host=https://test.example/\r\ninfluxdb_token=fakeToken==\r\ninfluxdb_org=テスト org\r\n"
 "influxdb_database=test bucket\r\ninfluxdb_measurement=test metric\r\n"
 "yahoo_api_appid=fake-appid\r\nline_messageAPI_access_token=fake-line\r\n"
 "BLEKEY_ADDRESS=aa:bb:cc:dd:ee:ff\r\nBLEKEY_NAME=Test keypad\r\nLOG_NMEA=true";
 auto p=parse(example,s);assert(p.status==Status::Ready&&s.NTRIP_PORT==1234&&s.LOG_NMEA);
 assert(!strcmp(s.NTRIP_PASSWORD,"fake=#secret")&&!strcmp(s.influxdb_token,"fakeToken==")&&!strcmp(s.influxdb_org,"テスト org"));
 data=s;report=p;assert(ntripReady()&&historyReady()&&rainReady());
 // Malformed, control characters, invalid protocol, duplicate and unknown keys:
 const char* bad[]={"NTRIP_PORT=0","NTRIP_PORT=65536","NTRIP_PORT=-1","NTRIP_PORT=12x","NTRIP_REQUIRE_AUTH=maybe",
 "APN=a\"b","NTRIP_HOST=http://example","NTRIP_MOUNT=/mount","NTRIP_USER=a:b","CATM_RX_PIN=1","CATM_TX_PIN=1",
 "CATM_BAUD=0","influxdb_host=http://test","influxdb_host=https://host/a","BLEKEY_ADDRESS=foo","BLEKEY_NAME=",
 "WORK_SWITCH_MODE=BLE","WORK_SWITCH_PIN=53","WORK_SWITCH_ACTIVE_LOW=false","WORK_SWITCH_DEBOUNCE_MS=0","WORK_SWITCH_DEBOUNCE_MS=501","influxdb_token=two words","unknown=x","APN=a\nAPN=b","noequals","\n# only","NTRIP_PASSWORD=a\rb"};
 for(auto item:bad){auto err=parse(item,s);assert(err.status==Status::Invalid);assert(s.NTRIP_PORT==1234&&!strcmp(s.NTRIP_PASSWORD,"fake=#secret"));}
 assert(parse(std::string("NTRIP_PASSWORD=a\0b",18),s).status==Status::Invalid);
 assert(parse("NTRIP_PASSWORD="+std::string(512,'x'),s).status==Status::Invalid);
 assert(parse(std::string(MAX_FILE+1,'x'),s).status==Status::Invalid);
 assert(parse("#"+std::string(MAX_LINE+1,'x'),s).status==Status::Invalid);
 assert(parse("NTRIP_REQUIRE_AUTH=false\n",s).status==Status::Ready);
 data=s;report={Status::Ready,0,""};assert(ntripReady()&&!historyReady()&&!rainReady());
 assert(parse("WORK_SWITCH_MODE=GPIO\nWORK_SWITCH_PIN=49\nWORK_SWITCH_ACTIVE_LOW=true\nWORK_SWITCH_DEBOUNCE_MS=150\n",s).status==Status::Ready&&s.WORK_SWITCH_GPIO&&s.WORK_SWITCH_DEBOUNCE_MS==150);
 // GPIO50 reverses the contact sense; explicit polarity must match the pin.
 assert(parse("WORK_SWITCH_MODE=GPIO\nWORK_SWITCH_PIN=50\nWORK_SWITCH_ACTIVE_LOW=false\n",s).status==Status::Ready&&s.WORK_SWITCH_GPIO&&s.WORK_SWITCH_PIN==50&&!s.WORK_SWITCH_ACTIVE_LOW);
 assert(parse("WORK_SWITCH_PIN=50\n",s).status==Status::Ready&&!s.WORK_SWITCH_ACTIVE_LOW);
 assert(parse("WORK_SWITCH_PIN=49\n",s).status==Status::Ready&&s.WORK_SWITCH_ACTIVE_LOW);
 assert(parse("WORK_SWITCH_ACTIVE_LOW=false\nWORK_SWITCH_PIN=50\n",s).status==Status::Ready&&!s.WORK_SWITCH_ACTIVE_LOW);
 assert(parse("WORK_SWITCH_PIN=50\nWORK_SWITCH_ACTIVE_LOW=true\n",s).status==Status::Invalid&&s.WORK_SWITCH_PIN==50&&!s.WORK_SWITCH_ACTIVE_LOW);
 assert(parse("WORK_SWITCH_PIN=49\nWORK_SWITCH_ACTIVE_LOW=false\n",s).status==Status::Invalid);
 assert(parse("LED_BAR_ENABLE=true\nWORK_SWITCH_MODE=GPIO\nWORK_SWITCH_PIN=50\n",s).status==Status::Ready&&s.LED_BAR_PIN==49);
 assert(parse("LED_BAR_ENABLE=true\nWORK_SWITCH_MODE=GPIO\nWORK_SWITCH_PIN=49\n",s).status==Status::Ready&&s.LED_BAR_PIN==50);
 assert(parse("LED_BAR_ENABLE=true\nWORK_SWITCH_MODE=GPIO\nWORK_SWITCH_PIN=49\nLED_BAR_PIN=49\n",s).status==Status::Invalid);
 assert(parse("LED_BAR_BRIGHTNESS=49\n",s).status==Status::Invalid);
 assert(parse("LED_BAR_PIN=53\n",s).status==Status::Invalid);
 assert(parse("LED_BAR_TYPE=HEX\nLED_BAR_ENABLE=true\nWORK_SWITCH_MODE=GPIO\nWORK_SWITCH_PIN=50\n",s).status==Status::Ready&&s.LED_BAR_HEX&&s.LED_BAR_PIN==49);
 assert(parse("LED_BAR_TYPE=STRIP\n",s).status==Status::Ready&&!s.LED_BAR_HEX);
 assert(parse("LED_BAR_TYPE=OTHER\n",s).status==Status::Invalid);
 assert(parse("LED_BAR_ENABLE=true\n",s).status==Status::Ready&&!s.LED_BAR_HEX);
 assert(parse("HEIGHT_MAX_VACC_CM=8\n",s).status==Status::Ready&&s.HEIGHT_MAX_VACC_CM==8);
 assert(parse("HEIGHT_MAX_VACC_CM=0\n",s).status==Status::Invalid);
 assert(parse("HEIGHT_MAX_VACC_CM=31\n",s).status==Status::Invalid);
 assert(parse("GNSS_FTDI_BAUD=115200\nGNSS_FTDI_UART=2\n",s).status==Status::Ready&&s.GNSS_FTDI_BAUD==115200&&s.GNSS_FTDI_UART==2);
 assert(parse("GNSS_FTDI_BAUD=12345\n",s).status==Status::Invalid);
 assert(parse("GNSS_FTDI_UART=1\nGNSS_FTDI_UART=2\n",s).status==Status::Invalid);
 assert(parse("WEB_AP_ENABLE=true\nWEB_AP_PASSWORD=abcdefgh1234\n",s).status==Status::Ready&&s.WEB_AP_ENABLE);
 data=s;report={Status::Ready,0,""};assert(webReady());
 assert(parse("WEB_AP_ENABLE=1\nWEB_AP_PASSWORD=short\n",s).status==Status::Invalid);
 assert(parse("WEB_AP_PASSWORD=abcdefghi\nWEB_AP_PASSWORD=abcdefghi\n",s).status==Status::Invalid);
 assert(parse("WEB_AP_ENABLE=true\nWEB_AP_PASSWORD=\n",s).status==Status::Ready);
 data=s;assert(!webReady());
 report={Status::Missing,0,""};assert(!ntripReady());
 puts("Runtime config: template, BOM/CRLF, UTF-8, '=', defaults, bounds, invalid/duplicate, transaction and gating PASS");
}

