// In an x64 Developer PowerShell, from the native project directory:
// cl /nologo /std:c++17 /EHsc /O2 /I Source/RedLineFPV Tests/zone.cpp /Fe:zone.exe
// .\zone.exe [fps poses.csv] ...    (Unreal proof CSVs)
#include "PracticeZone.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <limits>

namespace {
using rl::Vec3;
using rl::practiceZone;
void expect(bool ok,const char* label) {
    if(!ok) throw std::runtime_error(label);
}
bool close(double a,double b) {
    return std::abs(a-b)<1e-8;
}
void tests() {
    Vec3 p{42.,123.,13.},v{6.,12.,-7.};
    rl::limitAltitude(p,v);
    expect(close(p[1],121.92)&&v==Vec3{6.,0.,-7.},"400 ft limit");
    v[1]=-19.;rl::limitAltitude(p,v);expect(v[1]==-19.,"unrestricted descent");
    expect(!practiceZone({134,60,0}).warning,"exterior practice");
    for (const Vec3& pad : {Vec3{-8,1.62,0},Vec3{-29,1.45,0},Vec3{0,1.6,-23},Vec3{14,1.9,0}})
        expect(!practiceZone(pad).warning,"launch pad");
    for (int k=0; k<48; ++k) {
        const double theta=7.5*k*rl::DegreesToRadians;
        const double x=std::cos(theta), z=std::sin(theta);
        expect(!practiceZone({57*x,2,57*z}).warning,"quiet at gate");
        expect(!practiceZone({60*x,2,60*z},{-15*x,0,-15*z}).warning,"inbound approach");
        const auto fast=practiceZone({146*x,2,146*z},{20*x,0,20*z});
        expect(fast.warning&&!fast.outside&&close(fast.distance,12),"speed lookahead");
        expect(close(fast.inward[0],-x)&&close(fast.inward[2],-z),"side direction");
        const auto warn=practiceZone({156*x,2,156*z});
        expect(warn.warning&&!warn.outside&&!warn.hard,"advisory");
        const auto cross=practiceZone({160*x,2,160*z});
        expect(cross.warning&&cross.outside&&!cross.hard&&close(cross.distance,-2),"outside");
        expect(practiceZone({163.1*x,2,163.1*z}).hard,"runoff");
    }
    expect(!practiceZone({0,rl::Ground,0},{0,-14,0}).warning,"pit and landing");
    expect(!practiceZone({0,19.2,0},{12,0,0}).warning,"skim roof cap");
    expect(!practiceZone({0,115,0},{0,-15,0}).warning,"diving");
    expect(practiceZone({0,115,0},{0,115,0}).warning,"ascending");
    const auto overhead=practiceZone({0,122.92,0});
    expect(overhead.outside&&!overhead.hard&&overhead.inward[1]==-1,"overhead");
    expect(practiceZone({0,127.,0}).hard,"hard ceiling");
    const auto corner=practiceZone({161,125.92,0});
    expect(corner.outside&&!corner.hard&&close(corner.distance,-5)&&
           close(corner.inward[0],-.6)&&close(corner.inward[1],-.8),"diagonal");
    expect(!practiceZone({158,rl::PracticeCeiling,0}).outside,"on boundary");
    expect(practiceZone({163,0,0}).hard,"hard radius");
    expect(practiceZone({151,0,0},{0,0,60}).warning,"tangential prediction");
    expect(practiceZone({0,-5,0}).hard,"under map");
    expect(practiceZone({0,std::numeric_limits<double>::quiet_NaN(),0}).hard,"invalid pose");
    std::cout<<"Passed synthetic edge cases and all 48 bay directions\n";
}

void checkLine(double fps,const std::string& path) {
    std::ifstream csv(path);
    expect(csv.good() && fps>0,"expected frame rate and poses.csv");
    int frames=0,lastShot=-1;
    Vec3 previous{};
    std::string line;
    while (std::getline(csv,line)) {
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream in(line);
        int shot;
        double x,y,z;
        expect(bool(in>>shot>>x>>y>>z),"malformed pose row");
        const Vec3 p{y*.01,z*.01,-x*.01};
        Vec3 velocity{};
        if (frames&&shot==lastShot)
            for(int i=0;i<3;++i)velocity[i]=(p[i]-previous[i])*fps;
        const auto state=practiceZone(p,velocity);
        if (state.warning||state.outside||state.hard)
            throw std::runtime_error("unexpected zone cue, frame "+std::to_string(frames));
        previous=p;
        lastShot=shot;
        ++frames;
    }
    expect(frames>0 && !csv.bad(),"empty or unreadable path");
    std::cout<<frames<<" frames without warnings at "<<fps<<" fps\n";
}
}
int main(int argc,char** argv) {
    try {
        tests();
        expect(argc%2==1,"expected pairs of frame rate and path");
        for(int n=1;n<argc;n+=2) checkLine(std::stod(argv[n]),argv[n+1]);
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<'\n'; return 1;
    }
}
