#pragma once
// Reuse the second LTE socket and TLS helpers; only the NTRIP worker calls this.
namespace rain {
static Reply fetch(const Job& j,void (*pump)()){
 Reply r{};r.token=j.token;r.status=Status::TlsError;
#if defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE) && CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
 const char* host="map.yahooapis.jp";
 const auto path=requestPath(j.lat,j.lon,rtkcfg::data.yahoo_api_appid);
 if(path.empty()){r.status=Status::NoAppId;return r;}
 const std::string req="GET "+path+" HTTP/1.1\r\nHost: "+host+"\r\nAccept: application/xml\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n";
 worklog::Tls t;const unsigned char seed[]="tab5-rain";
 int rc=mbedtls_ctr_drbg_seed(&t.rng,mbedtls_entropy_func,&t.entropy,seed,sizeof(seed)-1);
 if(!rc)rc=mbedtls_ssl_config_defaults(&t.conf,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT);
 if(!rc){mbedtls_ssl_conf_rng(&t.conf,mbedtls_ctr_drbg_random,&t.rng);rc=esp_crt_bundle_attach(&t.conf);}
 if(!rc){mbedtls_ssl_conf_authmode(&t.conf,MBEDTLS_SSL_VERIFY_REQUIRED);rc=mbedtls_ssl_setup(&t.ssl,&t.conf);}
 if(!rc)rc=mbedtls_ssl_set_hostname(&t.ssl,host);
 if(rc)return r;
 auto& sock=worklog::historySocket;
 if(!sock.connect(host,443,10)){sock.stop();return r;}
 worklog::Bio io{&sock,pump};mbedtls_ssl_set_bio(&t.ssl,&io,worklog::tx,worklog::rx,nullptr);
 uint32_t started=millis();auto within=[&](){return millis()-started<25000;};
 do{rc=mbedtls_ssl_handshake(&t.ssl);if(worklog::waitable(rc))vTaskDelay(pdMS_TO_TICKS(10));}while(worklog::waitable(rc)&&within());
 if(!rc&&mbedtls_ssl_get_verify_result(&t.ssl)==0){
  size_t sent=0;
  while(sent<req.size()&&within()){
   rc=mbedtls_ssl_write(&t.ssl,reinterpret_cast<const unsigned char*>(req.data()+sent),req.size()-sent);
   if(rc>0)sent+=size_t(rc);else if(worklog::waitable(rc))vTaskDelay(pdMS_TO_TICKS(10));else break;
  }
  if(sent==req.size()){
   std::string raw,body;raw.reserve(4096);r.status=Status::BadData;
   unsigned char buf[512];
   while(within()&&raw.size()<24576){
    rc=mbedtls_ssl_read(&t.ssl,buf,sizeof(buf));
    if(rc>0)raw.append(reinterpret_cast<char*>(buf),size_t(rc));
    else if(worklog::waitable(rc)){vTaskDelay(pdMS_TO_TICKS(10));continue;}
    bool eof=rc==0||rc==MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY;
    if(rc<0&&!eof)break;
    Decode d=decodeHttp(raw,eof,r.http,body);
    if(d==Decode::Done){r.status=r.http!=200?Status::HttpError:parse(body,r)?Status::Ok:Status::BadData;break;}
    if(d==Decode::Invalid||eof)break;
   }
  }
 }
 sock.stop();
#else
 (void)pump;
#endif
 return r;
}
}
