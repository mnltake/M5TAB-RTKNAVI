#pragma once
#include <stdint.h>
namespace workprofile {
enum Machine:uint8_t { Planter, Combine, YanmarWheel, YanmarDelta, IsekiSemi, MachineCount };
enum Operation:uint8_t { Till1, Till2, Till3, RoughPuddle, FinishPuddle, Plant, Harvest, OperationCount };
struct Selection {uint8_t machine=YanmarWheel,operation=Till1;};
inline const char* machineName(uint8_t n){
 static const char* const names[]={"田植機","コンバイン","トラクタ（ヤンマーホイール）","トラクタ（ヤンマーデルタ）","トラクタ（イセキセミクロ）"};
 return n<MachineCount?names[n]:"";
}
inline const char* shortName(uint8_t n){
 static const char* const names[]={"田植機","コンバイン","ヤンマーホイール","ヤンマーデルタ","イセキセミクロ"};
 return n<MachineCount?names[n]:"";
}
inline const char* operationName(uint8_t n){
 static const char* const names[]={"田耕","2回耕","3回耕","荒代かき","仕上げ代かき","田植","収穫"};
 return n<OperationCount?names[n]:"";
}
inline int defaultWidth(uint8_t n){
 static const int widths[]={193,193,193,375,375,180,150};
 return n<OperationCount?widths[n]:0;
}
inline bool allowed(uint8_t machine,uint8_t operation){
 if(machine>=MachineCount||operation>=OperationCount)return false;
 if(machine==Planter)return operation==Plant;
 if(machine==Combine)return operation==Harvest;
 return operation<=FinishPuddle;
}
inline bool valid(Selection s){return allowed(s.machine,s.operation);}
inline bool selectMachine(Selection& s,uint8_t machine){
 if(machine>=MachineCount)return false;
 s.machine=machine;
 if(!allowed(s.machine,s.operation))s.operation=machine==Planter?Plant:machine==Combine?Harvest:Till1;
 return true;
}
inline bool selectOperation(Selection& s,uint8_t operation){
 if(!allowed(s.machine,operation))return false;
 s.operation=operation;return true;
}
struct Stored {uint32_t magic=0x57504C31;Selection selection{};};
inline bool validStored(const Stored& s){return s.magic==0x57504C31&&valid(s.selection);}
}
