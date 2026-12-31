#include "WorkHistoryData.h"
#include "RuntimeConfig.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main(){
 using namespace worklog;
 fields::Result r;
 assert(eligibility(r)==Status::None);
 r.status=fields::Status::Outside;assert(eligibility(r)==Status::None);
 r.status=fields::Status::NoPosition;assert(eligibility(r)==Status::None);
 r.status=fields::Status::Found;r.matches=2;assert(eligibility(r)==Status::Ambiguous);
 r.matches=1;assert(eligibility(r)==Status::NoName);
 strcpy(r.lot,"東浦 1");
 assert(eligibility(r)==Status::Pending);
 // AB validity must not affect logging eligibility.
 assert(!r.abValid&&eligibility(r)==Status::Pending);
 assert(line(rtkcfg::data.influxdb_measurement,"トラクタ","耕起",r.lot,1798542000123LL)==
        "gpslog,name=トラクタ 作業=\"耕起\",圃場=\"東浦 1\" 1798542000123");
 assert(line("work history","A,B=C D","作業\\\"","田\\\"",1)==
        R"(work\ history,name=A\,B\=C\ D 作業="作業\\\"",圃場="田\\\"" 1)");
 assert(line("gpslog","A","耕起","田\n1",1).empty());
 assert(line("gpslog","A","耕起","田",0).empty());
 assert(encode("a+b /あ")=="a%2Bb%20%2F%E3%81%82");
 Summary v{100,50,10,20,45};
 auto summary=endLine("gpslog",{},r.lot,1234,v);
 assert(summary.find(",event=work_end ")!=std::string::npos);
 assert(summary.find("field_m2=100.000,worked_m2=50.000,overlap_m2=10.000,new_m2=20.000,coverage_pct=50.000,elapsed_s=45i 1234")!=std::string::npos);
 v.overlapM2=60;assert(endLine("gpslog",{},r.lot,1234,v).empty());
 assert(utcSeconds(2020,1,1,0,0,0)==1577836800LL);
 assert(utcSeconds(2024,2,29,0,0,0)==1709164800LL);
 assert(utcSeconds(2023,2,29,0,0,0)==0);
 assert(utcSeconds(2026,12,29,0,0,0)==1798502400LL);
 std::cout<<"Work history: eligibility, UTF-8 line protocol, escaping, URL encoding, UTC: PASS\n";
}

