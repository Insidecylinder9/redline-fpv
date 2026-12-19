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
    level("Dome east departure",{37.,2.,0.},{108.,2.,0.},14.);
    level("Dome west departure",{-40.,2.,0.},{-125.,2.,0.},14.);
    level("East mill return corridor",{88.6,7.2,16},{88.6,7.2,-16},9.);
    level("Factory approach",{2,2,-68},{2,2,-90.5});
    level("Silo gap 2",{-36,7,102},{-36,7,121});
    level("Garage 1",{-72.000000,2.55,-37.400000},{-72.000000,2.55,-12.600000},10.);
    level("Garage 2",{-55.822032,2.55,-63.946602},{-34.177968,2.55,-76.053398},10.);
    level("Garage 3",{-32.243138,2.55,-122.457431},{-1.756862,2.55,-121.542569},10.);
    level("Garage 4",{-11.250000,2.55,-141.000000},{19.250000,2.55,-141.000000},10.);
    level("Garage 5",{27.053985,2.55,-82.029707},{56.946015,2.55,-75.970293},10.);
    level("Garage 6",{56.053985,2.55,-58.029707},{85.946015,2.55,-51.970293},10.);
    level("Garage 7",{62.969832,2.55,49.580031},{93.030168,2.55,44.419969},10.);
    level("Garage 8",{-39.568881,2.55,73.493317},{-10.431119,2.55,82.506683},10.);
    level("Garage 9",{-1.077380,2.55,90.095377},{35.077380,2.55,91.904623},10.);
    level("Garage 10",{-135.094344,2.55,53.547547},{-98.905656,2.55,54.452453},10.);
    level("Garage 11",{-119.000000,2.55,61.750000},{-119.000000,2.55,92.250000},10.);
    level("Garage 12",{-151.400000,2.55,17.000000},{-126.600000,2.55,17.000000},10.);
    level("Garage 13",{2.000000,2.55,111.750000},{2.000000,2.55,142.250000},10.);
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
