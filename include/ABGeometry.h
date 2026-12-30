#pragma once
#include <cmath>
#include <cstdint>
// Local WGS84 east/north tangent plane, suitable for field-scale work.
// Position is GNSS antenna, not vehicle center or implement.
namespace abnav {
constexpr double AB_PI=3.14159265358979323846;
constexpr double A=6378137.0;
constexpr double E2=6.6943799901413165e-3;
constexpr double MIN_AB=10.0, MAX_RANGE=5000.0;
constexpr int MIN_WIDTH_CM=50,MAX_WIDTH_CM=2000;
struct Geo { double lat=0,lon=0; };
struct Vec { double e=0,n=0; };
inline bool coordOk(Geo p){return std::isfinite(p.lat)&&std::isfinite(p.lon)&&std::abs(p.lat)<=89.9&&std::abs(p.lon)<=180.0;}
inline bool widthOk(int cm){return cm>=MIN_WIDTH_CM&&cm<=MAX_WIDTH_CM;}
struct Ecef { double x,y,z; };
inline Ecef ecef(Geo p){
  double lat=p.lat*AB_PI/180,lon=p.lon*AB_PI/180,s=std::sin(lat),c=std::cos(lat);
  double rn=A/std::sqrt(1-E2*s*s);
  return {rn*c*std::cos(lon),rn*c*std::sin(lon),rn*(1-E2)*s};
}
inline Vec local(Geo origin,Geo p){
  Ecef o=ecef(origin),q=ecef(p);
  double x=q.x-o.x,y=q.y-o.y,z=q.z-o.z;
  double lat=origin.lat*AB_PI/180,lon=origin.lon*AB_PI/180;
  return {-std::sin(lon)*x+std::cos(lon)*y,
    -std::sin(lat)*std::cos(lon)*x-std::sin(lat)*std::sin(lon)*y+std::cos(lat)*z};
}
struct Result {
  bool valid=false;
  int lane=0; // + is to the right of A->B, independent of direction switch
  double along=0,abOffset=0,errorAB=0,errorTravel=0;
};
struct Line {
  Geo a{},b{};
  bool hasA=false,hasB=false,locked=false,reverse=false;
  int widthCm=200,lockedLane=0; // configurable; 2.00 m initial
  double length=0,ue=0,un=0;
  double offsetM=0; // signed shift of all passes, A->B right positive
  int baseWidthCm=200;
  bool doubleWidth=false;
  void newAB(){hasA=hasB=locked=reverse=false;length=0;lockedLane=0;offsetM=0;}
  bool setA(Geo p){
    if(!coordOk(p))return false;
    newAB();a=p;hasA=true;return true;
  }
  bool setB(Geo p){
    if(!hasA||!coordOk(p))return false;
    Ecef o=ecef(a),q=ecef(p);
    if(std::hypot(std::hypot(q.x-o.x,q.y-o.y),q.z-o.z)>MAX_RANGE)return false;
    Vec v=local(a,p);double l=std::hypot(v.e,v.n);
    if(l<MIN_AB||l>MAX_RANGE)return false;
    b=p;length=l;ue=v.e/l;un=v.n/l;hasB=true;locked=false;return true;
  }
  void changeWidth(int delta){
    int v=baseWidthCm+delta;
    if(v<MIN_WIDTH_CM)v=MIN_WIDTH_CM;
    if(v>MAX_WIDTH_CM)v=MAX_WIDTH_CM;
    baseWidthCm=v;
    if(doubleWidth&&v*2>MAX_WIDTH_CM)doubleWidth=false;
    int active=doubleWidth?v*2:v;
    if(active!=widthCm){widthCm=active;locked=false;}
  }
  bool setDouble(bool enabled){
    int active=baseWidthCm*(enabled?2:1);
    if(!widthOk(active))return false;
    doubleWidth=enabled;
    if(active!=widthCm){widthCm=active;locked=false;}
    return true;
  }
  bool shiftHalf(int direction){
    if(!hasB||(direction!=1&&direction!=-1))return false;
    offsetM+=(reverse?-1:1)*direction*widthCm/200.0;
    return true;
  }
  bool zeroAt(Geo p){
    Result r=solve(p);if(!r.valid)return false;
    offsetM+=r.errorAB;return true;
  }
  double bearing()const{
    double deg=std::atan2(ue,un)*180/AB_PI;
    return deg<0?deg+360:deg;
  }
  Result solve(Geo p)const{
    Result r;
    if(!hasA||!hasB||!coordOk(p)||!widthOk(widthCm))return r;
    // Reject distant points even if tangent projection folds near antipodes.
    Ecef o=ecef(a),q=ecef(p);
    if(std::hypot(std::hypot(q.x-o.x,q.y-o.y),q.z-o.z)>MAX_RANGE)return r;
    Vec v=local(a,p);
    double w=widthCm/100.0;
    r.along=v.e*ue+v.n*un;r.abOffset=v.e*un-v.n*ue;
    r.lane=locked?lockedLane:int(std::lround((r.abOffset-offsetM)/w));
    r.errorAB=r.abOffset-offsetM-r.lane*w;r.errorTravel=reverse?-r.errorAB:r.errorAB;r.valid=true;return r;
  }
  bool lockAt(Geo p){
    Result r=solve(p);if(!r.valid)return false;
    lockedLane=r.lane;locked=true;return true;
  }
};
struct Stored { uint32_t magic=0x41424E31; int32_t widthCm=200; Geo a{},b{}; };
inline bool restore(Line&line,const Stored&s){
  if(s.magic!=0x41424E31||!widthOk(s.widthCm))return false;
  Line v;v.widthCm=v.baseWidthCm=s.widthCm;if(!v.setA(s.a)||!v.setB(s.b))return false;
  line=v;return true;
}
}
