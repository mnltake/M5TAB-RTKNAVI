#include "MemoryDiagnostic.h"
#include <cassert>
#include <cstring>
int main(){
#if RTK_MEMORY_DIAG
 memdiag::Monitor m;
 assert(m.sample(0)&&heapCalls==2&&m.logDue(0));
 assert(m.internal.free==204800&&m.psram.largest==1024000);
 assert(!m.sample(999)&&!m.logDue(4999));
 assert(m.sample(1000)&&heapCalls==4&&m.logDue(5000));
 assert(!m.logDue(5001));
 char b[170];memdiag::format(b,sizeof(b),"INT HEAP",m.internal);
 assert(!strcmp(b,"INT HEAP: used 100  free 200  min 10  largest 50 KiB"));
 memdiag::format(b,sizeof(b),"PSRAM HEAP",{});assert(strstr(b,"unavailable"));
 memdiag::Monitor wrap;assert(wrap.sample(0xfffffff0u)&&wrap.logDue(0xfffffff0u));
 assert(!wrap.sample(0x10u)&&!wrap.logDue(0x10u));
 assert(wrap.sample(0x1000u)&&wrap.logDue(0x2000u));
 puts("Memory monitor: capability masks, throttle, format and millis rollover PASS");
#endif
}
