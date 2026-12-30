#include "WorkProfile.h"
#include "WorkHistoryData.h"
#include "RuntimeConfig.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main(){
 using namespace workprofile;
 Selection s{};
 assert(valid(s)&&s.machine==YanmarWheel&&s.operation==Till1&&defaultWidth(s.operation)==193);
 const int widths[]={193,193,193,375,375,180,150};
 for(int i=0;i<OperationCount;i++)assert(defaultWidth(i)==widths[i]);
 for(int m=0;m<MachineCount;m++)for(int o=0;o<OperationCount;o++){
  Selection candidate{uint8_t(m),uint8_t(o)};
  bool compatible=m==Planter?o==Plant:m==Combine?o==Harvest:o<=FinishPuddle;
  assert(valid(candidate)==compatible);
  auto l=worklog::selectedLine(rtkcfg::data.influxdb_measurement,candidate,"東浦1",1798502400000LL);
  assert(l.empty()!=compatible);
  if(compatible){assert(l.find(std::string("gpslog,name=")+machineName(m))==0);assert(l.find(operationName(o))!=std::string::npos);}
 }
 assert(selectMachine(s,Planter)&&s.operation==Plant&&!selectOperation(s,Till1));
 assert(selectMachine(s,Combine)&&s.operation==Harvest);
 assert(selectMachine(s,IsekiSemi)&&s.operation==Till1&&selectOperation(s,RoughPuddle)&&defaultWidth(s.operation)==375);
 assert(selectMachine(s,YanmarDelta)&&s.operation==RoughPuddle);
 Stored st;st.selection=s;assert(validStored(st));st.magic=0;assert(!validStored(st));
 st.magic=0x57504C31;st.selection={99,0};assert(!validStored(st));
 assert(worklog::selectedLine("gpslog",{Planter,Plant},"田1",1)=="gpslog,name=田植機 作業=\"田植\",圃場=\"田1\" 1");
 std::cout<<"Machine / operation compatibility, default widths, flash validation, InfluxDB selected record: PASS\n";
}
