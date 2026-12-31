#include "HeightMap.h"
#include <cassert>
int main(){
 fields::Result f;f.status=fields::Status::Found;f.matches=1;f.record=7;strcpy(f.lot,"A,\"B");
 auto& m=f.map;m.origin={35,136.9};m.parts=2;m.count=10;m.starts[1]=5;m.starts[2]=10;
 fields::MapVertex v[]={{0,0},{10,0},{10,10},{0,10},{0,0},{4,4},{6,4},{6,6},{4,6},{4,4}};
 memcpy(m.vertices,v,sizeof(v));
 heightmap::Survey s;assert(s.select(f)&&s.total==96&&s.start());
 auto a=heightmap::centerGeo(m.origin,.5,.5),b=heightmap::centerGeo(m.origin,2.5,.5);
 assert(!s.sample(false,a,10,.02,1,5));assert(!s.sample(true,a,10,.06,1,5));
 assert(s.sample(true,a,10,.02,1,5));assert(!s.sample(true,a,11,.02,1,5));
 assert(s.sample(true,a,10.04,.02,2,5));assert(s.sample(true,b,9.9,.02,3,5));
 assert(!s.sample(true,heightmap::centerGeo(m.origin,4.5,4.5),10,.02,4,5));
 auto st=s.stats();assert(st.measured==2&&fabs(st.high-2)<.001&&fabs(st.low+10)<.001);
 s.stop();assert(s.unsaved&&s.start());assert(!s.sample(true,a,10,.02,4,5));
 FILE* out=tmpfile();assert(out&&heightmap::writeCsv(out,s));rewind(out);
 char buf[1024]{};fread(buf,1,sizeof(buf)-1,out);fclose(out);
 assert(strstr(buf,"relative_cm")&&strstr(buf,"\"A,\"\"B\"")&&strstr(buf,"10.0200,2.00,2"));
 f.record=8;assert(!s.select(f)&&s.needsField&&s.measured==2);s.unsaved=false;
 assert(s.select(f)&&s.measured==0&&s.start());assert(s.sample(true,b,20,.01,5,5));
 s.saving=true;assert(!s.clear()&&!s.start());s.saving=false;assert(s.clear()&&s.measured==0);
 puts("Height survey: clipping, RTK/vAcc gate, averaging, dedup, CSV, field retention PASS");
}
