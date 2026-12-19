// From the native project: c++ -std=c++17 -O2 -I Source/RedLineFPV Tests/yard.cpp -o yard
// ./yard Content/FlightData/grigny.tri
// Each pass starts from an initialized flying state. Only normalized USB stick
// commands are applied after the first tick. All positions are metres, Y up.
#include "PracticeZone.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
namespace {
using namespace rl;
const std::vector<Solid> none;
constexpr double halfPi=90*DegreesToRadians;
constexpr double margin=.05; // outside the hull, includes > 3 times the half-step distance at 14 m/s

int passed=0, failed=0;
bool agile=false;
double precisionStick(double requested){

    double lo=-1.,hi=1.;
    for(int i=0;i<32;i++){
        const double test=(hi+lo)*.5;
        if((agile?freestyleRate(test):plantedRate(test))<requested)lo=test;else hi=test;
    }
    return (hi+lo)*.5;
}
void load(const char* path){
    std::ifstream file(path,std::ios::ate|std::ios::binary);
    const std::streamoff bytes=file.tellg();
    if(bytes<=0 || bytes%36) throw std::runtime_error("Expected XYZ float32 triangles");
    std::vector<float> raw(static_cast<size_t>(bytes)/4);
    if(!file.seekg(0).read(reinterpret_cast<char*>(raw.data()),bytes) || !loadScan(raw.data(),raw.size()))
        throw std::runtime_error("Cannot build collision mesh");
    std::cout<<"Triangles "<<scan_detail::world.tris.size()<<" / "<<bytes/36
             <<"  V5 750 g five-inch USB acro, God OFF, 480 Hz, radius "<<StandardRadius<<" m\n";
}
struct Pass {
    Flight f;
    std::string name;
    Vec3 nearest{};
    double gap=1e9, speed=0, low=1e9, high=-1e9;
    unsigned triangle=0;
    bool clear=true;
    Pass(std::string label,Vec3 from,double yaw):name(label){
        Config cfg;
        cfg.frame=1; cfg.mass=750; cfg.usb=true; cfg.god=false; cfg.refined=cfg.planted=true;
        cfg.assist=false; cfg.profile=agile?0:4;
        f.reset(cfg,from,yaw);
        f.pos=from;
        if(f.mass!=.75 || f.radius!=StandardRadius || !f.cfg.usb || f.cfg.god) throw std::runtime_error("Unexpected aircraft");
        check();
    }
    void check(){
        const auto& p=f.pos;
        if(!std::isfinite(p[0]+p[1]+p[2]))throw std::runtime_error("Invalid position");
        scan_detail::Nearest hit{1e30,0xffffffffU};
        scan_detail::world.visit(0,p,hit);
        const double d=std::sqrt(hit.distance2)-f.radius;
        if(d<gap){gap=d; nearest=p; triangle=hit.source;}
        speed=std::max(speed,std::hypot(f.vel[0],f.vel[1],f.vel[2]));
        high=std::max(high,p[1]); low=std::min(low,p[1]);
        clear=clear && !f.crash && !f.impacts && d>margin &&
            p[1]>Ground+margin && p[1]<PracticeCeiling && std::hypot(p[0],p[2])<PracticeRadius;
    }
    void step(Sticks stick){
        // Invert the known throttle curve to request the calculated level trim.
        if(!agile){
            double a=0., b=1.;
            for(int i=0;i<36;++i){
                double m=(a+b)*.5;
                if(plantedThrottle(m,f.hover)<stick.throttle)a=m;else b=m;
            }
            stick.throttle=(a+b)*.5;
        }
        f.step(stick,none);
        check();
    }
    void finish(bool reached){
        const bool ok=clear && reached && f.steps && speed*Tick*.5<margin;
        if(ok)++passed;else ++failed;
        std::cout<<(ok?"PASS ":"FAIL ")<<name<<"   gap="<<gap<<" m at ("
                 <<nearest[0]<<","<<nearest[1]<<","<<nearest[2]<<") face="<<triangle
                 <<"  ticks="<<f.steps<<" peak="<<speed<<" m/s y="<<low<<".."<<high;
        if(!ok)std::cout<<" arrived="<<reached<<" crash="<<f.crash<<" impacts="<<f.impacts;
        std::cout<<'\n';
    }
};
// Solve the V5 straight-flight thrust balance at the requested speed.
// Neutral rotation sticks maintain this attitude and the chosen throttle.
void level(std::string label,Vec3 a,Vec3 b,double v=11){
    const double dx=b[0]-a[0],dz=b[2]-a[2],length=std::hypot(dx,dz);
    if(length<1 || a[1]!=b[1])throw std::runtime_error("Invalid horizontal gate pair");
    const double yaw=std::atan2(-dx,-dz);
    Pass pass(label,a,yaw);
    Flight& f=pass.f;
    const double axial=.15+.018*v,weight=f.mass*Gravity;
    double drag=flightDrag(v,f.hover),theta=0,force=weight;
    for(int i=0;i<24;++i){
        theta=std::atan2(drag*v,weight);
        force=std::hypot(drag*v,weight)-(drag-axial)*std::sin(theta)*v;
        drag=flightDrag(v,motorCommand(force/4));
    }
    const double s=std::sin(theta/2),c=std::cos(theta/2),sy=std::sin(yaw/2),cy=std::cos(yaw/2);
    f.q={-cy*s,sy*c,sy*s,cy*c};
    f.vel={dx*v/length,0,dz*v/length};
    f.motors.fill(std::sqrt(force/(4*detail::Pulls[5])));
    const Sticks hold{0,0,0,motorCommand(force/4)};
    const int ticks=static_cast<int>(std::ceil(length/(v*Tick)));
    for(int i=0;i<ticks && pass.clear;++i) pass.step(hold);
    const auto err=scan_detail::diff(f.pos,b);
    pass.finish(std::sqrt(scan_detail::norm2(err))<=v*Tick+.0001);
}
// Single continuous descent through all three shaft openings, powered catch,
// pitch forward and depart south. Closed-loop stick control, no teleport or
// velocity/position correction between gates. Also verify the doorway alone.
void shaft(){
    Pass p("North factory dive + south pullout",{2,21,-90.5},2*halfPi);
    Flight& f=p.f;
    f.vel={0,-4,0};
    f.motors.fill(f.hoverSpeed);
    bool exit=false;
    for(int i=0;i<480*9 && p.clear && f.pos[2]<-68;++i){
        const auto [x,y,z,w]=f.q;
        const double up=1-2*(x*x+z*z),forward=2*(y*z+w*x);
        const double vy=f.vel[1],vz=f.vel[2],v=std::hypot(vy,vz);
        const double drag=flightDrag(v,driveLevel(f.motors)),axial=.15+.018*v;
        if(f.pos[1]<2.45 && std::abs(vy)<2.4)exit=true;
        const double h=f.pos[1]-2;
        const double descent=std::min({10.,std::sqrt(2*10*std::max(0.,h)),std::max(0.,h*3.5)});
        const double vertical=exit?-h*3.5:-descent;
        const double ay=std::clamp(11*(vertical-vy),-Gravity,30.);
        const double az=exit?std::clamp(3.7*(9-vz)+drag*vz/f.mass,0.,10.):0;
        const double angle=std::atan2(forward,up);
        const double pitch=precisionStick(8*(std::atan2(az,Gravity)-angle));
        const double force=(f.mass*(Gravity+ay)+drag*vy)/std::max(.4,up)-(drag-axial)*(vy*up+vz*forward);
        p.step({0,pitch,0,motorCommand(force*.25)});
    }
    p.finish(exit && f.pos[2]>=-68 && std::abs(f.pos[0]-2)<.2 && std::abs(f.pos[1]-2)<.4);
}
void routes(){
    level("East transfer underpass to dome",{108,2,0},{37,2,0},14);
    level("Transfer bridge through both doors",{88.6,7.2,-16},{88.6,7.2,16},9);
    level("East mill north floor",{68,2,-17},{105,2,-17});
    level("East mill south floor",{68,2,17},{105,2,17});
    shaft();
    level("Factory south door",{2,2,-90.5},{2,2,-68});
    level("Factory middle floor",{2,6.8,-112},{2,6.8,-68});
    level("Factory upper floor",{2,11.6,-112},{2,11.6,-68});
    level("Factory cross aisle",{-12,2,-90.5},{25,2,-90.5});
    const auto aisle=[](double t,double y=2.5){return Vec3{t*std::cos(7*halfPi/12),y,t*std::sin(7*halfPi/12)};};
    level("Boiler stacks to aisle",aisle(115),aisle(83),12);
    level("Boiler stacks upper gap",aisle(115,5.8),aisle(83,5.8),12);
    level("West gantry to dome",{-125,2,0},{-40,2,0},14);
    level("Gantry overhead gap",{-122,5,0},{-82,5,0});
    level("West workshop",{-143,2.3,-28},{-89,2.3,-28});
    level("Southwest workshop",{-91,2.3,58},{-91,2.3,101});
    level("Crane between legs",{-92,6,-88},{-92,6,-62});
    level("Silo gap",{-50,8,102},{-50,8,121});
    level("West deck lower",{-143,2.3,26.5},{-87,2.3,26.5});
    level("West deck upper",{-143,12.6,35.5},{-87,12.6,35.5});
    level("North deck",{-72,7.5,-101.5},{-22,7.5,-101.5});
    for(double side:{-1.,1.}){
        const std::string prefix=side<0?"North freight ":"South freight ";
        level(prefix+"wagon slot",{114,2,7*side},{114,2,39*side});
        level(prefix+"siding",{15,2,116*side},{44,2,116*side});
        level(prefix+"east shed",{132,2.6,7*side},{132,2.6,55*side});
        level(prefix+"east wall gap",{123,2.1,31*side+3.5},{141,2.1,31*side+3.5});
        level(prefix+"east second gap",{123,2.1,31*side-10.5},{141,2.1,31*side-10.5});
        level(prefix+"outer second gap",{33.5,2.1,126*side},{33.5,2.1,144*side});
        level(prefix+"outer shed",{20,2.6,135*side},{68,2.6,135*side});
        level(prefix+"outer wall gap",{47.5,2.1,126*side},{47.5,2.1,144*side});
    }
}
}
int main(int argc,char** argv){
    try {
        if(argc!=2)throw std::runtime_error("Usage: yard grigny.tri");
        std::cout<<std::fixed<<std::setprecision(4);
        load(argv[1]);
        std::cout<<"Planted response\n";
        routes();
        std::cout<<"Precision response\n";
        agile=true;
        routes();
        std::cout<<passed<<" passed, "<<failed<<" blocked or below margin\n";
        return failed?1:0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
