#pragma once
// Called only from the main/UI task, after the SD query API and Dashboard.
namespace fieldpopup {
static bool show=false,dirty=false;
static uint32_t token=0;
static bool isFixed=false,abLoaded=false;
static fields::Result result{};
static worklog::Status logStatus=worklog::Status::None;
static void start(bool valid,bool fixed,double lat,double lon,workprofile::Selection selected){
 show=true;dirty=true;isFixed=fixed;abLoaded=false;++token;result=fields::Result{};logStatus=worklog::Status::None;
 if(!valid){result.status=fields::Status::NoPosition;return;}
 result.status=sdfields::request(lat,lon,token,worklog::nowMs(),selected)?fields::Status::Searching:fields::Status::Busy;
}
static bool update(){
 sdfields::Response r;bool changed=false;
 while(sdfields::poll(r))if(r.token==token&&show){result=r.result;if(logStatus==worklog::Status::None||r.logStatus!=worklog::Status::Pending)logStatus=r.logStatus;dirty=true;changed=true;}
 worklog::Reply reply;while(worklog::poll(reply))if(reply.token==token&&show){logStatus=reply.status;dirty=true;}
 return changed;
}
static void close(){show=false;dirty=false;++token;}
static bool hitClose(int x,int y){return x>=350&&x<930&&y>=112&&y<507;}
static const char* message(fields::Status st){
 using S=fields::Status;
 switch(st){
 case S::Searching:return "SDカードを検索中...";
 case S::Outside:return "現在地は圃場の外です";
 case S::NoPosition:return "有効なRTK測位がありません";
 case S::NoSD:return "SDカード初期化失敗";
 case S::FileMissing:return "fields_AB.shp / dbf なし";
 case S::BadFilesystem:return "SD認識済み / FAT32確認";
 case S::BadEPSG:return "緯度経度のSHPが必要です";
 case S::BadData:return "SHP/DBFデータが不正です";
 case S::Busy:return "SD検索待ち / 再試行";
 case S::IOError:return "SD読取エラー・再挿入";
 default:return "検索結果なし";
 }
}
static const char* logMessage(worklog::Status s){
 using S=worklog::Status;
 switch(s){
 case S::Pending:return "履歴：送信中";
 case S::Sent:return "履歴：送信完了";
 case S::Ambiguous:return "履歴：複数圃場";
 case S::NoName:return "履歴：圃場名なし";
 case S::NotConfigured:return "履歴：SD設定未入力";
 case S::Offline:return "履歴：LTE未接続";
 case S::NoTime:return "履歴：時刻未取得";
 case S::QueueFull:return "履歴：送信待ち満杯";
 case S::Failed:return "履歴：送信失敗";
 default:return "";
 }
}
static void draw(){
 if(!show||!dirty)return;
 dirty=false;
 using namespace dash;
 auto& d=M5.Display;
 d.fillRoundRect(350,112,580,395,12,DASH_PANEL);d.drawRoundRect(350,112,580,395,12,DASH_EDGE);
 label(d,370,128,"SHP  /  SD FIELD SEARCH",2,DASH_CYAN);
 d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);
 auto jp=[&](int x,int y,const char* s,uint16_t color){d.setTextColor(color);d.setCursor(x,y);d.print(s);};
 if(result.status==fields::Status::Found){
   jp(374,185,"圃場名",DASH_MUTED);
   char displayLot[128]{};size_t end=0;int glyphs=0;
   while(result.lot[end]&&glyphs<20){unsigned char c=result.lot[end];end+=c<0x80?1:c<0xe0?2:c<0xf0?3:4;++glyphs;}
   memcpy(displayLot,result.lot,end);
   if(result.lot[end])strcat(displayLot,"...");
   jp(374,220,displayLot[0]?displayLot:"（空欄）",DASH_TEXT);
   jp(374,278,"面積",DASH_MUTED);
   char area[64];snprintf(area,sizeof(area),"%s ㎡",result.area);jp(374,314,area,DASH_CYAN);
   if(result.matches>1){char b[64];snprintf(b,sizeof(b),"%lu件該当・AB変更なし",(unsigned long)result.matches);jp(374,361,b,DASH_AMBER);}
   else if(abLoaded)jp(374,361,"AB登録・圃場外側へ15cm",DASH_GREEN);
   else if(result.abValid&&!result.outsideSign)jp(374,361,"AB外側判定不可・変更なし",DASH_AMBER);
   else jp(374,361,"AB未設定 / 不正・変更なし",DASH_AMBER);
 }else jp(374,235,message(result.status),result.status==fields::Status::Searching?DASH_CYAN:DASH_AMBER);
 if(result.status==fields::Status::Found)jp(620,405,logMessage(logStatus),logStatus==worklog::Status::Sent?DASH_GREEN:logStatus==worklog::Status::Pending?DASH_CYAN:DASH_AMBER);
 d.setFont(&fonts::Font0);
 label(d,374,405,isFixed?"RTK FIX / SHP":"RTK FLOAT / SHP",2,isFixed?DASH_GREEN:DASH_AMBER);
 if(result.status==fields::Status::NoPosition) {d.fillRect(374,405,532,24,DASH_PANEL);}
 d.fillRoundRect(370,444,540,43,7,DASH_EDGE);
 label(d,574,456,"CLOSE",2,DASH_TEXT);
}
}
