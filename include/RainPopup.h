#pragma once
// Full-screen modal, opened by Rain in either guidance layout.
namespace rainpopup {
static bool show=false,dirty=false;
static uint32_t token=0;
static rain::Reply result{};
static double lat=0,lon=0;
static void start(bool valid,double la,double lo){
 show=true;dirty=true;lat=la;lon=lo;result=rain::Reply{};result.token=++token;
 result.status=valid?rain::submit(rain::Job{token,la,lo}):rain::Status::NoPosition;
}
static void update(){
 rain::Reply r;while(rain::poll(r))if(show&&r.token==token){result=r;dirty=true;}
}
static void close(){show=false;dirty=false;++token;}
static bool closeHit(int x,int y){return x>=1030&&y>=14&&y<76;}
static bool refreshHit(int x,int y){return x>=790&&x<1010&&y>=14&&y<76;}
static const char* message(rain::Status s){
 using S=rain::Status;
 switch(s){
 case S::Pending:return "Yahoo! から降水強度を取得中...";
 case S::NoPosition:return "有効な現在位置がありません";
 case S::NoAppId:return "SD config.ini の yahoo_api_appid を設定してください";
 case S::NoTime:return "GNSS時刻を取得してください";
 case S::Offline:return "LTE / NTRIP 未接続";
 case S::Busy:return "通信中です。しばらくしてから更新してください";
 case S::TlsError:return "HTTPS接続・証明書検証エラー";
 case S::HttpError:return "Yahoo API 応答エラー";
 case S::BadData:return "予測データ取得失敗・欠損";
 default:return "";
 }
}
static void draw(){
 if(!show||!dirty)return;
 dirty=false;
 using namespace dash;auto& d=M5.Display;
 d.fillScreen(DASH_BG);
 d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);
 auto jp=[&](int x,int y,const char* s,uint16_t color){d.setTextColor(color);d.setCursor(x,y);d.print(s);};
 jp(30,25,"現在地の降水強度予測  /  60分先まで",DASH_TEXT);
 d.setFont(&fonts::Font0);
 d.fillRoundRect(790,14,220,62,8,DASH_EDGE);label(d,824,32,"REFRESH",3,DASH_TEXT);
 d.fillRoundRect(1030,14,220,62,8,DASH_EDGE);label(d,1082,32,"CLOSE",3,DASH_TEXT);
 char b[100];snprintf(b,sizeof(b),"LAT %.6f  LON %.6f",lat,lon);
 if(result.status!=rain::Status::NoPosition)label(d,30,90,b,2,DASH_MUTED);
 d.fillRoundRect(24,126,1232,494,12,DASH_PANEL);
 if(result.status==rain::Status::Ok){
  const auto& p=result.points;
  float maxRate=0;for(auto& v:p)if(v.rate>maxRate)maxRate=v.rate;
  float scale=5;if(maxRate>scale)scale=ceilf(maxRate/5)*5;
  const int top=220,base=500,left=112,step=162;
  for(int i=0;i<=4;i++){
   int y=base-i*(base-top)/4;
   d.drawLine(92,y,1230,y,DASH_EDGE);
   snprintf(b,sizeof(b),"%.2f",scale*i/4);label(d,30,y-8,b,1,DASH_MUTED);
  }
  label(d,34,146,"mm/h",2,DASH_MUTED);
  snprintf(b,sizeof(b),"OBS %c%c/%c%c %c%c:%c%c  JST",p[0].date[4],p[0].date[5],p[0].date[6],p[0].date[7],p[0].date[8],p[0].date[9],p[0].date[10],p[0].date[11]);label(d,125,146,b,3,DASH_TEXT);
  for(int i=0;i<7;i++){
   int x=left+i*step,h=int(p[i].rate/scale*(base-top));
   uint16_t color=i?DASH_CYAN:DASH_GREEN;
   if(h>0)d.fillRect(x+22,base-h,94,h,color);
   snprintf(b,sizeof(b),"%.2f",p[i].rate);label(d,x+20,base-h-25,b,2,color);
   snprintf(b,sizeof(b),"%c%c:%c%c",p[i].date[8],p[i].date[9],p[i].date[10],p[i].date[11]);label(d,x+18,518,b,3,DASH_TEXT);
   if(i)snprintf(b,sizeof(b),"+%d min",i*10);else strcpy(b,"NOW/OBS");
   label(d,x+15,557,b,2,DASH_MUTED);
  }
 }else{
  d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);jp(60,290,message(result.status),result.status==rain::Status::Pending?DASH_CYAN:DASH_AMBER);d.setFont(&fonts::Font0);
  if(result.http){snprintf(b,sizeof(b),"HTTP %d",result.http);label(d,60,340,b,3,DASH_MUTED);}
 }
 label(d,28,642,"Rain intensity (mm/h), not accumulated rainfall. Times relative to observation.",2,DASH_MUTED);
 label(d,28,676,"Web Services by Yahoo! JAPAN (https://developer.yahoo.co.jp/sitemap/)",2,DASH_TEXT);
}
}
