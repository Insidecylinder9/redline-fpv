// Standalone open-air acro regression. 5-inch, USB, Planted, zero wind.
// Same normalized commands and initial state in all three solvers. These
// tests check control authority, orientation and recovery, not gap clearance.
#include "PracticeZone.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
using namespace rl;
namespace {
struct Leg {int ticks; double roll, pitch, throttle;};
struct Line {const char* name; double entry; std::vector<Leg> legs;};
const Line lines[]={
    {"Power loop",12,{{160,0,-180,.79},{160,0,-180,.53},{320,0,-180,.03},
                      {160,0,-180,.22},{160,0,-180,.53},{240,0,0,.41},{240,0,0,.327}}},
    {"Forward loop (Matty style)",-9,{{160,0,180,.73},{160,0,180,.48},{320,0,180,.03},
                      {160,0,180,.15},{160,0,180,.58},{240,0,0,.45},{240,0,0,.327}}},
    {"Split-S",11,{{240,360,0,.08},{96,0,0,.03},{180,0,-240,.07},
                      {180,0,-240,.53},{200,0,0,.64},{240,0,0,.327}}},
    {"Quick bank reversal",10,{{96,300,0,.36},{72,0,0,.43},{192,-300,0,.37},
                      {72,0,0,.43},{96,300,0,.36},{280,0,0,.327}}}
};
double channelFor(double dps){
    if(!dps)return 0;
    double lo=-1,hi=1;
    for(int i=0;i<45;++i){
        double mid=(lo+hi)/2;
        if(plantedRate(mid)<dps*DegreesToRadians)lo=mid;else hi=mid;
    }
    return (lo+hi)/2;
}
double mag(const Vec3& v){return std::hypot(v[0],v[1],v[2]);}
void test(int i,int m,const std::vector<Sticks>& tape){
    const auto& line=lines[i];
    Config cfg;cfg.frame=1;cfg.mass=750;cfg.usb=true;cfg.assist=false;cfg.god=false;
    cfg.classic=m==1;cfg.refined=m==2;cfg.blended=false;cfg.profile=4;cfg.planted=true;
    Flight f;
    f.reset(cfg,{0,50,0});f.pos={0,50,0};f.vel={0,0,-line.entry};f.motors.fill(f.hoverSpeed);
    double lo=50,hi=50,peak=0,lowUp=1,hiBank=0,loBank=0,turn=0,peakRate=0,stop=0;
    bool valid=true;const std::vector<Solid> empty;
    for(auto& s:tape){
        f.step(s,empty);
        const auto [x,y,z,w]=f.q;
        double speed=mag(f.vel), rate=mag(f.omega)/DegreesToRadians;
        valid=valid && !f.crash && !f.impacts && std::isfinite(mag(f.pos)+speed+rate)
            && std::abs(x*x+y*y+z*z+w*w-1)<1e-8 && !practiceZone(f.pos).outside;
        for(double motor:f.motors)valid=valid&&motor>=0&&motor<=1;
        lo=std::min(lo,f.pos[1]);hi=std::max(hi,f.pos[1]);
        peak=std::max(peak,speed);peakRate=std::max(peakRate,rate);
        lowUp=std::min(lowUp,1-2*(x*x+z*z));
        hiBank=std::max(hiBank,2*(x*y+w*z));loBank=std::min(loBank,2*(x*y+w*z));
        turn+=rate*Tick;
        if(f.steps>tape.size()-48)stop=std::max(stop,rate);
    }
    const auto [x,y,z,w]=f.q;
    // A Split-S ends upright facing the opposite direction. Other paths
    // finish with the original heading. Quaternion sign is immaterial.
    double error=2*std::acos(std::min(1.,std::abs(i==2?y:w)))/DegreesToRadians;
    double target=i==3?240:360;
    bool success=valid && f.steps==tape.size() && error<6. && std::abs(turn-target)<14.
        && (i==3 ? hiBank>.75&&loBank<-.75 : lowUp<-.96)
        && peakRate<425 && stop<2. && peak<60 && lo>5 && hi<110;
    const char* models[]={"V1 Rotor","V4 Classic","V5 Planted"};
    std::cout<<(success?"PASS ":"FAIL ")<<models[m]<<"  "<<line.name<<" | altitude "<<lo<<".."<<hi
             <<" m, peak "<<peak<<" m/s, exit "<<mag(f.vel)<<" m/s, arc "<<turn<<" deg, end error "
             <<error<<" deg, last 100ms peak "<<stop<<" deg/s, peak rate "<<peakRate<<" deg/s\n";
    if(!success)throw std::runtime_error("Maneuver outside envelope");
}
}
int main(){
    std::cout<<std::fixed<<std::setprecision(3);
    int fail=0;
    for(int i=0;i<4;++i){
        std::vector<Sticks> tape;
        for(const Leg& leg:lines[i].legs)
            tape.insert(tape.end(),leg.ticks,Sticks{channelFor(leg.roll),channelFor(leg.pitch),0,leg.throttle});
        for(int m=2;m<3;++m)try{test(i,m,tape);}catch(const std::exception&){++fail;}
    }
    std::cout<<4-fail<<"/4 airborne checks passed. Planted rates. No obstacles.\n";
    return fail?1:0;
}
