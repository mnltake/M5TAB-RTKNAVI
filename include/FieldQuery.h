#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include "ABGeometry.h"
namespace fields {
inline uint16_t le16(const uint8_t*p){return uint16_t(p[0])|uint16_t(p[1])<<8;}
inline uint32_t le32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
inline uint32_t be32(const uint8_t*p){return uint32_t(p[3])|uint32_t(p[2])<<8|uint32_t(p[1])<<16|uint32_t(p[0])<<24;}
inline double leDouble(const uint8_t*p){uint64_t u=uint64_t(le32(p))|(uint64_t(le32(p+4))<<32);double v;memcpy(&v,&u,8);return v;}
struct Point{double x,y;}; // longitude, latitude in degrees
inline bool geoPoint(double lat,double lon,Point& p){
 if(!std::isfinite(lat)||!std::isfinite(lon)||fabs(lat)>90||fabs(lon)>180)return false;
 p={lon,lat};return true;
}
enum class Status:uint8_t { Idle,Searching,Found,Outside,NoPosition,NoSD,FileMissing,BadFilesystem,BadEPSG,BadData,IOError,Busy };
// Bounded geometry for coverage mapping. Oversized geometry does not
// prevent the established SHP/AB/history lookup from succeeding.
struct MapVertex {float e=0,n=0;};
struct MapGeometry {
 static constexpr unsigned MaxVertices=256,MaxParts=64;
 abnav::Geo origin{};
 uint16_t count=0,parts=0;
 uint16_t starts[MaxParts+1]{};
 MapVertex vertices[MaxVertices]{};
};
struct Result {
  Status status=Status::Idle;
  uint32_t record=0,matches=0;
  char lot[128]{}; // UTF-8
  char area[32]{}; // original DBF numeric attribute
  double alat=0,alon=0,blat=0,blon=0;
  MapGeometry map{};
  bool abValid=false;
  int8_t outsideSign=0; // + right, - left of A->B; 0 = ambiguous/unavailable
  // Reuse caller-owned buffers without a multi-kilobyte Result{} temporary.
  // Map slots beyond count/parts are intentionally not accessed.
  void reset(){
   status=Status::Idle;record=matches=0;lot[0]=area[0]=0;
   alat=alon=blat=blon=0;abValid=false;outsideSign=0;
   map.count=map.parts=0;map.origin={};
  }
};
struct Reader {virtual ~Reader(){};virtual uint32_t size()const=0;virtual bool read(uint32_t off,void*dst,size_t len)=0;};
struct Field{uint32_t offset=0;uint8_t width=0;char type=0;};
struct Dbf {
 uint32_t count=0;uint16_t header=0,stride=0;Field lot{},area{},alat{},alon{},blat{},blon{};
};
inline bool dbfHeader(Reader& r,Dbf& d){
  uint8_t b[32];if(!r.read(0,b,32))return false;
  d.count=le32(b+4);d.header=le16(b+8);d.stride=le16(b+10);
  if(d.header<33||d.stride<2||(d.header-33)%32||uint64_t(d.header)+uint64_t(d.count)*d.stride>r.size())return false;
  uint32_t off=1;
  for(uint32_t p=32;p+32<=d.header-1u;p+=32){
    if(!r.read(p,b,32))return false;
    Field f{off,b[16],char(b[11])};
    if(!f.width||off+f.width>d.stride)return false;
    char name[12]{};
    for(int j=0;j<11&&b[j];++j)name[j]=char(b[j]>='a'&&b[j]<='z'?b[j]-32:b[j]);
    if(!strcmp(name,"CHIBANN"))d.lot=f;
    if(!strcmp(name,"CHISEKI"))d.area=f;
    if(!strcmp(name,"ALAT"))d.alat=f;
    if(!strcmp(name,"ALON"))d.alon=f;
    if(!strcmp(name,"BLAT"))d.blat=f;
    if(!strcmp(name,"BLON"))d.blon=f;
    off+=f.width;
  }
  uint8_t term;if(!r.read(d.header-1,&term,1)||term!=0x0d)return false;
  auto numeric=[](Field f){return f.width&&(f.type=='N'||f.type=='F'||f.type=='C');};
  return off==d.stride&&d.lot.width&&d.lot.type=='C'&&numeric(d.area)&&numeric(d.alat)&&numeric(d.alon)&&numeric(d.blat)&&numeric(d.blon);
}
inline bool onSegment(Point p,Point a,Point b){
 double dx=b.x-a.x,dy=b.y-a.y,len=hypot(dx,dy);
 if(len<1e-10)return hypot(p.x-a.x,p.y-a.y)<1e-10;
 double t=((p.x-a.x)*dx+(p.y-a.y)*dy)/(len*len);
 return t>=0&&t<=1&&fabs((p.x-a.x)*dy-(p.y-a.y)*dx)/len<=1e-10;
}
inline bool crossing(Point p,Point a,Point b){
 return (a.y>p.y)!=(b.y>p.y) && p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x;
}
// Validate UTF-8 and truncate only at character boundaries.
inline void toUtf8(const uint8_t*src,size_t n,char*out,size_t cap){
 size_t w=0,i=0;while(n&&src[n-1]==' ')--n;while(i<n&&src[i]==' ')++i;
 while(i<n&&src[i]){
  unsigned c=src[i],len=c<0x80?1:c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;
  bool ok=len&&len<=n-i&&c>=0x20;
  for(unsigned j=1;ok&&j<len;j++)ok=(src[i+j]&0xc0)==0x80;
  if(ok&&len==3)ok=!(c==0xe0&&src[i+1]<0xa0)&&!(c==0xed&&src[i+1]>=0xa0);
  if(ok&&len==4)ok=!(c==0xf0&&src[i+1]<0x90)&&!(c==0xf4&&src[i+1]>=0x90);
  if(!ok){if(w+3>=cap)break;memcpy(out+w,"\xef\xbf\xbd",3);w+=3;++i;}
  else{if(w+len>=cap)break;memcpy(out+w,src+i,len);w+=len;i+=len;}
 }
 if(cap)out[w]=0;
}
inline bool readNumber(Reader& r,uint32_t base,Field f,double& v,bool& valid){
 char b[256]{};if(!r.read(base+f.offset,b,f.width))return false;
 char* end=nullptr;v=strtod(b,&end);bool has=end!=b;
 while(*end==' ')++end;
 valid=has&&!*end&&std::isfinite(v);
 return true;
}
inline bool getAttr(Reader& r,const Dbf& d,uint32_t row,Result& out,bool& deleted){
 uint32_t base=d.header+row*d.stride;uint8_t b[256],mark;
 if(!r.read(base,&mark,1)||!r.read(base+d.lot.offset,b,d.lot.width))return false;
 deleted=mark=='*';if(deleted)return true;if(mark!=' ')return false;
 toUtf8(b,d.lot.width,out.lot,sizeof(out.lot));
 if(!r.read(base+d.area.offset,b,d.area.width))return false;
 size_t s=0,e=d.area.width;while(s<e&&b[s]==' ')++s;while(e>s&&b[e-1]==' ')--e;
 if(e-s>=sizeof(out.area))return false;
 memcpy(out.area,b+s,e-s);out.area[e-s]=0;
 // Verify numeric format without changing the original decimal representation.
 char* end=nullptr;double a=strtod(out.area,&end);
 if(end==out.area||*end||!std::isfinite(a)||a<0){strcpy(out.area,"--");}
 bool aok,ao,bo,blo;
 if(!readNumber(r,base,d.alat,out.alat,aok)||!readNumber(r,base,d.alon,out.alon,ao)||
    !readNumber(r,base,d.blat,out.blat,bo)||!readNumber(r,base,d.blon,out.blon,blo))return false;
 Point aPoint,bPoint;
 out.abValid=aok&&ao&&bo&&blo&&geoPoint(out.alat,out.alon,aPoint)&&geoPoint(out.blat,out.blon,bPoint)
  &&!(out.alat==0&&out.alon==0)&&!(out.blat==0&&out.blon==0);
 return true;
}
constexpr double SHP_OFFSET_M=0.15;
// Area of the portions of each ring on the two sides of AB. The
// clipping edges lie on y=0 and contribute zero to the shoelace sum.
// Work in metres using exactly the same local frame as guidance.
inline void splitEdge(Point a,Point b,double& right,double& left){
 if((a.y>0&&b.y<0)||(a.y<0&&b.y>0)){
  Point c{a.x+(b.x-a.x)*(-a.y)/(b.y-a.y),0};
  double ar=a.x*c.y-a.y*c.x,br=c.x*b.y-c.y*b.x;
  if(a.y>0){right+=ar;left+=br;}else{left+=ar;right+=br;}
 }else{
  double cross=a.x*b.y-a.y*b.x;
  if(a.y>0||b.y>0)right+=cross;else left+=cross;
 }
}
// Every ring must agree which side is predominantly inside (>=80%).
// Ambiguous or distant geometry is not silently shifted to the wrong side.
// Independent of ring winding or A/B ordering. No vertex buffer required.
inline bool determineOutside(Reader& shp,uint32_t base,uint32_t parts,uint32_t pts,Result& hit){
 hit.outsideSign=0;
 abnav::Line line;
 if(!hit.abValid||!line.setA({hit.alat,hit.alon})||!line.setB({hit.blat,hit.blon}))return true;
 int sign=0;
 for(uint32_t j=0;j<parts;j++){
  uint8_t z[8];if(!shp.read(base+44+4*j,z,j+1<parts?8:4))return false;
  uint32_t start=le32(z),end=j+1<parts?le32(z+4):pts;
  if(end>pts||end<=start||end-start<4)return false;
  uint32_t xy=base+44+parts*4;Point first{},last{};double right=0,left=0;
  for(uint32_t i=start;i<end;i++){
   uint8_t b[16];if(!shp.read(xy+16*i,b,16))return false;
   abnav::Geo g{leDouble(b+8),leDouble(b)};
   if(!abnav::coordOk(g))return false;
   auto v=abnav::local(line.a,g);
   if(!std::isfinite(v.e)||!std::isfinite(v.n)||hypot(v.e,v.n)>abnav::MAX_RANGE)return true;
   Point t{v.e*line.ue+v.n*line.un,v.e*line.un-v.n*line.ue};
   if(i==start)first=t;else splitEdge(last,t,right,left);
   last=t;
  }
  splitEdge(last,first,right,left);
  right=fabs(right);left=fabs(left);double total=right+left;
  if(!std::isfinite(total)||total<1e-6)return true;
  // Right-majority means interior is right, so shift left, and vice versa.
  int side=right>=total*.8?-1:left>=total*.8?1:0;
  if(!side||(sign&&sign!=side))return true;
  sign=side;
 }
 hit.outsideSign=sign;return true;
}
inline bool readMapGeometry(Reader& shp,uint32_t base,uint32_t parts,uint32_t pts,MapGeometry& out){
 if(parts>MapGeometry::MaxParts||pts>MapGeometry::MaxVertices)return true;
 uint32_t xy=base+44+parts*4;
 uint8_t b[16];if(!shp.read(xy,b,16))return false;
 abnav::Geo origin{leDouble(b+8),leDouble(b)};
 if(!abnav::coordOk(origin))return true;
 out.origin=origin;
 for(uint32_t j=0;j<parts;j++){
  if(!shp.read(base+44+4*j,b,4))return false;
  out.starts[j]=uint16_t(le32(b));
 }
 out.starts[parts]=uint16_t(pts);
 for(uint32_t i=0;i<pts;i++){
  if(!shp.read(xy+16*i,b,16))return false;
  abnav::Geo p{leDouble(b+8),leDouble(b)};
  if(!abnav::coordOk(p))return true;
  auto v=abnav::local(origin,p);
  if(!std::isfinite(v.e)||!std::isfinite(v.n)||hypot(v.e,v.n)>abnav::MAX_RANGE)return true;
  out.vertices[i]={float(v.e),float(v.n)};
 }
 out.parts=uint16_t(parts);out.count=uint16_t(pts);return true;
}
// Even-odd rule handles multipart polygons and holes irrespective of winding.
// Read points only for records whose bounding rectangle contains the query.
// out and scratch must be distinct caller-owned objects. Worker owns both.
inline void queryInto(Reader& shp,Reader& dbf,Point p,Result& out,Result& scratch){
 out.reset();out.status=Status::BadData;Dbf d;if(!dbfHeader(dbf,d))return;
 uint8_t h[100];if(!shp.read(0,h,100)||be32(h)!=9994||le32(h+28)!=1000||le32(h+32)!=5)return;
 // Reject projected/non-geographic shapefiles instead of silently matching wrong coordinates.
 double xmin=leDouble(h+36),ymin=leDouble(h+44),xmax=leDouble(h+52),ymax=leDouble(h+60);
 if(!std::isfinite(xmin)||!std::isfinite(ymin)||!std::isfinite(xmax)||!std::isfinite(ymax)||
    xmin < -180||xmax>180||ymin < -90||ymax>90||xmin>xmax||ymin>ymax){out.status=Status::BadEPSG;return;}
 uint64_t length=uint64_t(be32(h+24))*2;if(length!=shp.size()||length<100)return;
 uint32_t off=100,row=0;
 while(off<length){
  uint8_t b[44],rec[8];if(length-off<8||!shp.read(off,rec,8))return;
  uint64_t bytes=uint64_t(be32(rec+4))*2;if(bytes<4||bytes>length-off-8||row>=d.count||be32(rec)!=row+1)return;
  uint32_t base=off+8;off=base+uint32_t(bytes);
  if(!shp.read(base,b,4))return;
  uint32_t typ=le32(b);
  if(typ==0){++row;continue;}
  if(typ!=5||bytes<44||!shp.read(base,b,44))return;
  double minx=leDouble(b+4),miny=leDouble(b+12),maxx=leDouble(b+20),maxy=leDouble(b+28);
  uint32_t parts=le32(b+36),pts=le32(b+40);
  if(!parts||parts>pts||44ull+4ull*parts+16ull*pts!=bytes||!std::isfinite(minx)||!std::isfinite(miny)||!std::isfinite(maxx)||!std::isfinite(maxy)||minx>maxx||miny>maxy)return;
  if(p.x>=minx-1e-10&&p.x<=maxx+1e-10&&p.y>=miny-1e-10&&p.y<=maxy+1e-10){
   bool inside=false,boundary=false;uint32_t prevEnd=0;
   for(uint32_t j=0;j<parts;j++){
    uint8_t z[8];if(!shp.read(base+44+4*j,z,j+1<parts?8:4))return;
    uint32_t start=le32(z),end=j+1<parts?le32(z+4):pts;
    if(start!=prevEnd||end>pts||end<=start||end-start<4)return;
    prevEnd=end;
    Point first{},last{};uint32_t xy=base+44+parts*4;
    for(uint32_t i=start;i<end;i++){
     uint8_t v[16];if(!shp.read(xy+16*i,v,16))return;
     Point a{leDouble(v),leDouble(v+8)};if(!std::isfinite(a.x)||!std::isfinite(a.y))return;
     if(i==start)first=a;else{boundary|=onSegment(p,last,a);inside^=crossing(p,last,a);}last=a;
    }
    boundary|=onSegment(p,last,first);inside^=crossing(p,last,first);
   }
   if(inside||boundary){
    Result& hit=scratch;hit.reset();bool deleted=false;if(!getAttr(dbf,d,row,hit,deleted))return;
    if(!deleted){if(!out.matches){if(!determineOutside(shp,base,parts,pts,hit)||!readMapGeometry(shp,base,parts,pts,hit.map))return;out=hit;out.record=row+1;out.status=Status::BadData;}++out.matches;}
   }
  }
  ++row;
 }
 if(row==d.count)out.status=out.matches?Status::Found:Status::Outside;
 return;
}
// Value-returning convenience wrapper for host tests; firmware uses queryInto.
inline Result query(Reader& shp,Reader& dbf,Point p){
 Result out,scratch;queryInto(shp,dbf,p,out,scratch);return out;
}
}
