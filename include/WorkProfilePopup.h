#pragma once
#include "WorkProfile.h"
namespace profilepopup {
static bool show=false,dirty=false;
static workprofile::Selection pending{};
enum class Action{None,Cancel,Apply};
static void start(workprofile::Selection current){show=true;dirty=true;pending=current;}
static void close(){show=false;dirty=false;}
static Action touch(int x,int y){
 if(y>=632&&y<704){
  if(x>=24&&x<294)return Action::Cancel;
  if(x>=986&&x<1256&&workprofile::valid(pending))return Action::Apply;
 }
 if(x>=24&&x<616&&y>=112&&y<112+5*84){
  int i=(y-112)/84;if((y-112)%84<74&&workprofile::selectMachine(pending,i))dirty=true;
 }
 if(x>=640&&x<1256&&y>=112&&y<112+7*67){
  int i=(y-112)/67;if((y-112)%67<57&&workprofile::selectOperation(pending,i))dirty=true;
 }
 return Action::None;
}
static void draw(){
 if(!show||!dirty)return;
 dirty=false;using namespace dash;auto&d=M5.Display;
 d.fillScreen(DASH_BG);
 d.setFont(&fonts::lgfxJapanGothic_24);d.setTextSize(1);
 auto jp=[&](int x,int y,const char* s,uint16_t c){d.setTextColor(c);d.setCursor(x,y);d.print(s);};
 jp(30,20,"機械・作業設定",DASH_TEXT);
 jp(30,75,"機械名",DASH_MUTED);jp(646,75,"作業名 / 標準作業幅",DASH_MUTED);
 for(int i=0;i<workprofile::MachineCount;i++){
  const int y=112+i*84;bool selected=pending.machine==i;
  d.fillRoundRect(24,y,592,74,9,selected?DASH_EDGE:DASH_PANEL);
  if(selected)d.drawRoundRect(24,y,592,74,9,DASH_CYAN);
  jp(42,y+23,workprofile::machineName(i),selected?DASH_CYAN:DASH_TEXT);
 }
 for(int i=0;i<workprofile::OperationCount;i++){
  int y=112+i*67;bool enabled=workprofile::allowed(pending.machine,i),selected=enabled&&pending.operation==i;
  uint16_t fg=selected?DASH_CYAN:enabled?DASH_TEXT:DASH_MUTED;
  d.fillRoundRect(640,y,616,57,9,enabled?DASH_EDGE:DASH_PANEL);
  if(selected)d.drawRoundRect(640,y,616,57,9,DASH_CYAN);
  jp(660,y+15,workprofile::operationName(i),fg);
  char b[24];snprintf(b,sizeof(b),"%d cm",workprofile::defaultWidth(i));jp(1090,y+15,b,fg);
 }
 d.fillRoundRect(24,632,270,72,8,DASH_EDGE);jp(110,654,"取消",DASH_TEXT);
 d.fillRoundRect(986,632,270,72,8,DASH_EDGE);d.drawRoundRect(986,632,270,72,8,DASH_CYAN);jp(1072,654,"適用・保存",DASH_CYAN);
 char b[70];snprintf(b,sizeof(b),"標準作業幅：%d cm",workprofile::defaultWidth(pending.operation));jp(360,652,b,DASH_TEXT);
 d.setFont(&fonts::Font0);
}
}
