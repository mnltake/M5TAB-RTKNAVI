#include "FieldQuery.h"
#include <cassert>
#include <vector>
#include <string>
#include <fstream>
#include <cstdio>
struct Bytes:fields::Reader {
 std::vector<uint8_t> b;
 uint32_t size()const override{return b.size();}
 bool read(uint32_t off,void* dst,size_t n)override{if(off>b.size()||n>b.size()-off)return false;memcpy(dst,b.data()+off,n);return true;}
};
static Bytes readAll(const char* path){Bytes r;std::ifstream in(path,std::ios::binary);assert(in);r.b.assign(std::istreambuf_iterator<char>(in),{});return r;}
static void put16(std::vector<uint8_t>&b,size_t p,uint16_t n){b[p]=n;b[p+1]=n>>8;}
static void put32(std::vector<uint8_t>&b,size_t p,uint32_t n){for(int i=0;i<4;i++)b[p+i]=n>>(8*i);}
static void big(std::vector<uint8_t>&b,size_t p,uint32_t n){for(int i=0;i<4;i++)b[p+3-i]=n>>(8*i);}
static void dbl(std::vector<uint8_t>&b,size_t p,double n){uint64_t u;memcpy(&u,&n,8);for(int i=0;i<8;i++)b[p+i]=u>>(8*i);}
static Bytes syntheticShp(){
 // One polygon with outer ring and hole, both closed. Deliberately same winding.
 Bytes s;s.b.resize(100+8+44+8+160);
 big(s.b,0,9994);big(s.b,24,s.size()/2);put32(s.b,28,1000);put32(s.b,32,5);
 big(s.b,100,1);big(s.b,104,(s.size()-108)/2);put32(s.b,108,5);
 dbl(s.b,112,0);dbl(s.b,120,0);dbl(s.b,128,10);dbl(s.b,136,10);
 put32(s.b,144,2);put32(s.b,148,10);put32(s.b,152,0);put32(s.b,156,5);
 const fields::Point vs[]={{0,0},{10,0},{10,10},{0,10},{0,0},{3,3},{7,3},{7,7},{3,7},{3,3}};
 for(int i=0;i<10;i++){dbl(s.b,160+i*16,vs[i].x);dbl(s.b,168+i*16,vs[i].y);}
 return s;
}
static Bytes syntheticDbf(){
 Bytes d;const char* names[]={"CHIBANN","CHISEKI","ALAT","ALON","BLAT","BLON"};
 const char* values[]={u8"田んぼ","123.4","35.12345678","136.12345678","35.12375678","136.12345678"};
 const int widths[]={20,10,19,19,19,19};const int h=225,r=107;
 d.b.resize(h+r);d.b[0]=3;put32(d.b,4,1);put16(d.b,8,h);put16(d.b,10,r);
 int off=h+1;memset(d.b.data()+h,' ',r);
 for(int i=0;i<6;i++){int j=32+i*32;memcpy(d.b.data()+j,names[i],strlen(names[i]));d.b[j+11]=i?'N':'C';d.b[j+16]=widths[i];memcpy(d.b.data()+off,values[i],strlen(values[i]));off+=widths[i];}
 d.b[h-1]=0x0d;return d;
}
// 30m-ish north-south boundary, rectangle to the east.
static Bytes rectangle(bool reverseWinding=false){
 Bytes s;s.b.resize(100+8+44+4+80);
 big(s.b,0,9994);big(s.b,24,s.size()/2);put32(s.b,28,1000);put32(s.b,32,5);
 big(s.b,100,1);big(s.b,104,(s.size()-108)/2);put32(s.b,108,5);
 dbl(s.b,112,136);dbl(s.b,120,35);dbl(s.b,128,136.0004);dbl(s.b,136,35.0003);
 put32(s.b,144,1);put32(s.b,148,5);put32(s.b,152,0);
 const fields::Point vs[]={{136,35},{136.0004,35},{136.0004,35.0003},{136,35.0003},{136,35}};
 for(int i=0;i<5;i++){auto v=vs[reverseWinding?4-i:i];dbl(s.b,156+i*16,v.x);dbl(s.b,164+i*16,v.y);}
 return s;
}
static void setNumber(Bytes& b,const fields::Dbf& d,fields::Field f,double x){
 char tmp[32];snprintf(tmp,sizeof(tmp),"%.8f",x);assert(strlen(tmp)<=f.width);
 auto p=b.b.data()+d.header+f.offset;memset(p,' ',f.width);memcpy(p,tmp,strlen(tmp));
}
#include "ABGeometry.h"
#include <algorithm>
int main(int argc,char**argv){
 using namespace fields;
 Point q;assert(geoPoint(35,136,q)&&q.x==136&&q.y==35);
 auto s=syntheticShp(),d=syntheticDbf();auto hit=query(s,d,{1,1});
 assert(hit.status==Status::Found&&hit.matches==1&&hit.record==1&&!strcmp(hit.area,"123.4")&&!strcmp(hit.lot,u8"田んぼ"));
 assert(hit.abValid&&hit.alat==35.12345678&&hit.blat==35.12375678&&hit.alon==136.12345678);
 assert(query(s,d,{5,5}).status==Status::Outside);
 assert(query(s,d,{3,5}).status==Status::Found);
 assert(query(s,d,{11,11}).status==Status::Outside);
 Dbf db;assert(dbfHeader(d,db));memset(d.b.data()+db.header+db.alat.offset,' ',db.alat.width);
 hit=query(s,d,{1,1});assert(hit.status==Status::Found&&!hit.abValid);
 d.b[db.header]='*';assert(query(s,d,{1,1}).status==Status::Outside);
 s.b.pop_back();assert(query(s,d,{1,1}).status==Status::BadData);
 puts("Synthetic polygon/hole/boundary, UTF-8, valid and blank AB: PASS");
 auto shape=rectangle();auto attrs=syntheticDbf();assert(dbfHeader(attrs,db));
 setNumber(attrs,db,db.alat,35);setNumber(attrs,db,db.alon,136);
 setNumber(attrs,db,db.blat,35.0003);setNumber(attrs,db,db.blon,136);
 auto r=query(shape,attrs,{136.0001,35.0001});assert(r.abValid&&r.outsideSign==-1);
 assert(r.map.count==5&&r.map.parts==1&&r.map.starts[1]==5&&r.map.origin.lat==35);
 assert(r.map.vertices[1].e>30&&r.map.vertices[2].n>30);
 // Reuse static buffers across hits, misses, and errors without stale state.
 static Result reused,scratch;
 queryInto(shape,attrs,{136.0001,35.0001},reused,scratch);
 assert(reused.status==Status::Found&&reused.map.count==5&&reused.abValid);
 queryInto(shape,attrs,{136.1,35.1},reused,scratch);
 assert(reused.status==Status::Outside&&reused.map.count==0&&reused.matches==0&&!reused.abValid&&!reused.lot[0]);
 queryInto(shape,attrs,{136.0001,35.0001},reused,scratch);
 assert(reused.status==Status::Found&&reused.map.count==5&&reused.record==1);
 auto badShape=shape;badShape.b.pop_back();
 queryInto(badShape,attrs,{136.0001,35.0001},reused,scratch);
 assert(reused.status==Status::BadData&&reused.map.count==0&&reused.matches==0);
 abnav::Line line;assert(line.setA({r.alat,r.alon})&&line.setB({r.blat,r.blon}));
 line.offsetM=r.outsideSign*SHP_OFFSET_M;
 // At original boundary guidance error must be +15 cm (line is west/outside).
 assert(fabs(line.solve(line.a).errorAB-.15)<1e-10);
 auto rev=rectangle(true);assert(query(rev,attrs,{136.0001,35.0001}).outsideSign==-1);
 setNumber(attrs,db,db.alat,35.0003);setNumber(attrs,db,db.blat,35);
 r=query(shape,attrs,{136.0001,35.0001});assert(r.outsideSign==1);
 assert(line.setA({r.alat,r.alon})&&line.setB({r.blat,r.blon}));line.offsetM=r.outsideSign*SHP_OFFSET_M;
 assert(fabs(line.solve(line.a).errorAB+.15)<1e-10);
 setNumber(attrs,db,db.alon,136.0002);setNumber(attrs,db,db.blon,136.0002);
 assert(query(shape,attrs,{136.0001,35.0001}).outsideSign==0);
 puts("Outward 15cm, reverse A/B, reverse winding, ambiguous center line: PASS");
 if(argc>=2){
   std::string dir=argv[1];auto a=readAll((dir+"/fields_AB.shp").c_str()),b=readAll((dir+"/fields_AB.dbf").c_str());
   assert(dbfHeader(b,db));unsigned own=0,amb=0,goodAB=0,invalidAB=0,found=0,shifted=0,uncertain=0;uint32_t off=100;
   for(uint32_t i=0;i<db.count;i++){
     auto p=a.b.data()+off+8;if(le32(p)==0){off+=8+2*be32(a.b.data()+off+4);continue;}assert(le32(p)==5);uint32_t parts=le32(p+36),pts=le32(p+40);
     // Horizontal scanline at the bounding box midpoint; choose widest interior interval.
     double y=(leDouble(p+12)+leDouble(p+28))/2;std::vector<double> xs;
     for(uint32_t j=0;j<parts;j++){uint32_t st=le32(p+44+4*j),en=j+1<parts?le32(p+48+4*j):pts;
       auto point=[&](uint32_t k){auto z=p+44+4*parts+16*k;return Point{leDouble(z),leDouble(z+8)};};
       for(uint32_t k=st;k<en;k++){auto u=point(k),v=point(k+1==en?st:k+1);if((u.y>y)!=(v.y>y))xs.push_back(u.x+(y-u.y)*(v.x-u.x)/(v.y-u.y));}
     }
     std::sort(xs.begin(),xs.end());assert(xs.size()>=2&&xs.size()%2==0);
     double w=0,x=0;for(size_t j=0;j<xs.size();j+=2)if(xs[j+1]-xs[j]>w){w=xs[j+1]-xs[j];x=(xs[j+1]+xs[j])/2;}assert(w>0);
     auto r=query(a,b,{x,y});assert(r.status==Status::Found);found++;
     if(r.matches>1)amb++;
     Result attr;bool deleted;assert(getAttr(b,db,i,attr,deleted)&&!deleted);
     abnav::Line l;if(attr.abValid&&l.setA({attr.alat,attr.alon})&&l.setB({attr.blat,attr.blon})){goodAB++;if(r.outsideSign)shifted++;else uncertain++;}else invalidAB++;
     if(r.record==i+1){own++;assert(!strcmp(r.lot,attr.lot)&&!strcmp(r.area,attr.area)&&r.abValid==attr.abValid);if(attr.abValid)assert(r.alat==attr.alat&&r.alon==attr.alon&&r.blat==attr.blat&&r.blon==attr.blon);}
     else assert(r.matches>1);
     off+=8+2*be32(a.b.data()+off+4);
   }
   printf("Real records %u, found %u, own %u, overlap %u, usable AB %u, rejected AB %u, outward %u, uncertain %u\n",db.count,found,own,amb,goodAB,invalidAB,shifted,uncertain);
 }
}
