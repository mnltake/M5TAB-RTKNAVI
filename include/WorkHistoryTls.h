#pragma once
// Called ONLY by the existing LTE worker; no concurrent AT commands.
// TLS runs on ESP32 over a second ordinary modem socket, so the API token
// is not passed to SIM7080 and is never sent over unverified TLS.
#include <sdkconfig.h>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/net_sockets.h>
#include <esp_crt_bundle.h>
namespace worklog {
static TinyGsmClient historySocket(modem,1);
struct Tls {
 mbedtls_ssl_context ssl;
 mbedtls_ssl_config conf;
 mbedtls_entropy_context entropy;
 mbedtls_ctr_drbg_context rng;
 Tls(){mbedtls_ssl_init(&ssl);mbedtls_ssl_config_init(&conf);mbedtls_entropy_init(&entropy);mbedtls_ctr_drbg_init(&rng);}
 ~Tls(){mbedtls_ssl_free(&ssl);mbedtls_ssl_config_free(&conf);mbedtls_ctr_drbg_free(&rng);mbedtls_entropy_free(&entropy);}
};
struct Bio {TinyGsmClient* socket;void (*pump)();};
static int tx(void* ctx,const unsigned char* b,size_t n){
 auto& io=*static_cast<Bio*>(ctx);
 if(io.pump)io.pump();
 size_t count=n>1024?1024:n;
 size_t sent=io.socket->write(b,count);
 return sent?int(sent):MBEDTLS_ERR_NET_SEND_FAILED;
}
static int rx(void* ctx,unsigned char* b,size_t n){
 auto& io=*static_cast<Bio*>(ctx);
 if(io.pump)io.pump();
 int a=io.socket->available();
 if(a<=0)return io.socket->connected()?MBEDTLS_ERR_SSL_WANT_READ:0;
 size_t count=n<size_t(a)?n:size_t(a);
 int got=io.socket->read(b,count);
 return got>0?got:MBEDTLS_ERR_SSL_WANT_READ;
}
static bool waitable(int code){return code==MBEDTLS_ERR_SSL_WANT_READ||code==MBEDTLS_ERR_SSL_WANT_WRITE;}
static bool post(const Job& j,void (*pump)()){
#if defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE) && CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
 const std::string base=rtkcfg::data.influxdb_host;
 if(base.compare(0,8,"https://")!=0)return false;
 std::string host=base.substr(8);
 while(!host.empty()&&host.back()=='/')host.pop_back();
 if(host.empty()||host.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=std::string::npos)return false;
 const std::string body=j.ended?endLine(rtkcfg::data.influxdb_measurement,j.selected,j.lot,j.timeMs,j.summary):selectedLine(rtkcfg::data.influxdb_measurement,j.selected,j.lot,j.timeMs);
 if(body.empty()||!configured())return false;
 const std::string req="POST /api/v2/write?org="+encode(rtkcfg::data.influxdb_org)+"&bucket="+encode(rtkcfg::data.influxdb_database)+
  "&precision=ms HTTP/1.1\r\nHost: "+host+"\r\nAuthorization: Token "+rtkcfg::data.influxdb_token+
  "\r\nContent-Type: text/plain; charset=utf-8\r\nAccept: application/json\r\nConnection: close\r\nContent-Length: "+
  std::to_string(body.size())+"\r\n\r\n"+body;
 Tls t;
 const unsigned char seed[]="tab5-work-history";
 int rc=mbedtls_ctr_drbg_seed(&t.rng,mbedtls_entropy_func,&t.entropy,seed,sizeof(seed)-1);
 if(rc==0)rc=mbedtls_ssl_config_defaults(&t.conf,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT);
 if(rc==0){mbedtls_ssl_conf_rng(&t.conf,mbedtls_ctr_drbg_random,&t.rng);rc=esp_crt_bundle_attach(&t.conf);}
 if(rc==0){mbedtls_ssl_conf_authmode(&t.conf,MBEDTLS_SSL_VERIFY_REQUIRED);rc=mbedtls_ssl_setup(&t.ssl,&t.conf);}
 if(rc==0)rc=mbedtls_ssl_set_hostname(&t.ssl,host.c_str());
 if(rc!=0){Serial.printf("[WORK] TLS setup error %d\n",rc);return false;}
 if(!historySocket.connect(host.c_str(),443,10)){Serial.println("[WORK] HTTPS TCP connect failed");historySocket.stop();return false;}
 Bio io{&historySocket,pump};mbedtls_ssl_set_bio(&t.ssl,&io,tx,rx,nullptr);
 uint32_t started=millis();
 auto within=[&](){return millis()-started<25000;};
 do{rc=mbedtls_ssl_handshake(&t.ssl);if(waitable(rc))vTaskDelay(pdMS_TO_TICKS(10));}while(waitable(rc)&&within());
 bool ok=false;
 if(rc==0&&mbedtls_ssl_get_verify_result(&t.ssl)==0){
  size_t sent=0;
  while(sent<req.size()&&within()){
   rc=mbedtls_ssl_write(&t.ssl,reinterpret_cast<const unsigned char*>(req.data()+sent),req.size()-sent);
   if(rc>0)sent+=size_t(rc);
   else if(waitable(rc))vTaskDelay(pdMS_TO_TICKS(10));else break;
  }
  // Parse only the status line; never log server headers, token or request.
  if(sent==req.size()){
   std::string status;
   unsigned char buf[128];
   while(within()&&status.size()<256){
    rc=mbedtls_ssl_read(&t.ssl,buf,sizeof(buf));
    if(rc>0){status.append(reinterpret_cast<char*>(buf),size_t(rc));if(status.find('\n')!=std::string::npos)break;}
    else if(waitable(rc))vTaskDelay(pdMS_TO_TICKS(10));else break;
   }
   int code=0;
   if(status.find('\n')!=std::string::npos&&status.compare(0,5,"HTTP/")==0&&sscanf(status.c_str(),"HTTP/%*s %d",&code)==1){
    Serial.printf("[WORK] InfluxDB HTTP %d\n",code);ok=code==204;
   }
  }
 }else Serial.printf("[WORK] TLS handshake/verification failed (%d)\n",rc);
 historySocket.stop();
 return ok;
#else
 (void)j;(void)pump;Serial.println("[WORK] Certificate bundle unavailable; HTTPS refused");return false;
#endif
}
}

