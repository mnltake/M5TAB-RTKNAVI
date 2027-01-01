#pragma once
#include <string>
#include <cstring>
using esp_err_t=int;
constexpr int ESP_OK=0,HTTP_GET=1;
using httpd_handle_t=void*;
struct httpd_req_t{const char* uri;std::string payload,status="200 OK",type;};
struct httpd_config_t{unsigned stack_size=0,task_priority=0,max_open_sockets=0,recv_wait_timeout=0,send_wait_timeout=0;bool lru_purge_enable=false;};
#define HTTPD_DEFAULT_CONFIG() httpd_config_t{}
struct httpd_uri_t{const char* uri=nullptr;int method=0;esp_err_t(*handler)(httpd_req_t*)=nullptr;};
static httpd_uri_t handlers[4];static unsigned handlerCount=0;
inline esp_err_t httpd_start(httpd_handle_t* p,httpd_config_t*){*p=handlers;handlerCount=0;return ESP_OK;}
inline esp_err_t httpd_stop(httpd_handle_t){return ESP_OK;}
inline esp_err_t httpd_register_uri_handler(httpd_handle_t,const httpd_uri_t* u){handlers[handlerCount++]=*u;return ESP_OK;}
inline esp_err_t httpd_resp_set_status(httpd_req_t* r,const char*s){r->status=s;return ESP_OK;}
inline esp_err_t httpd_resp_set_hdr(httpd_req_t*,const char*,const char*){return ESP_OK;}
inline esp_err_t httpd_resp_set_type(httpd_req_t* r,const char*s){r->type=s;return ESP_OK;}
inline esp_err_t httpd_resp_send(httpd_req_t* r,const char*s,size_t n){r->payload.assign(s,n);return ESP_OK;}
inline esp_err_t httpd_resp_sendstr(httpd_req_t* r,const char*s){return httpd_resp_send(r,s,strlen(s));}
