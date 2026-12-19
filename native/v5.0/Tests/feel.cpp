// Response and crossover checks, 5-inch at 750g, acro, raw normalized pilot commands.
#include "FlightCore.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>
using namespace rl;
const std::vector<Solid> none;
void expect(bool ok,const char* msg) {if(!ok)throw std::runtime_error(msg);}
Flight spawn(bool pilot,double speed=0){
 Config c;c.usb=true;c.assist=false;c.god=false;c.refined=true;c.planted=pilot;c.profile=pilot?4:0;
 Flight f;f.reset(c,{});f.pos={0,40,0};f.vel={0,0,-speed};f.motors.fill(f.hoverSpeed);
 return f;
}
int main(){
 try {
    std::cout<<std::fixed<<std::setprecision(3);
    auto stable=spawn(true);
    double h=stable.hover;
    double oldT=-1,oldR=-1;
    for(int i=0;i<=10000;++i){
        double u=i/10000., current=plantedThrottle(u,h),rate=plantedRate(u);
        expect(current>oldT&&rate>oldR&&std::abs(plantedRate(-u)+rate)<1.e-9,"curve monotonicity");
        oldT=current;oldR=rate;
    }
    expect(plantedThrottle(0,h)==0&&plantedThrottle(1,h)==1&&plantedThrottle(h,h)==h,"throttle anchors");
    for(int i=0;i<2400;++i)stable.step({0,0,0,h},none);
    expect(std::abs(stable.pos[1]-40)<1.e-6,"hover drift");
    std::cout<<"PASS 5s hover "<<100*h<<"% throttle. Pinned zero / hover / full, continuous response.\n";
    for(bool pilot:{false,true})for(double stick:{.2,.5,1.}){
        auto f=spawn(pilot,9.);
        double target=(pilot?plantedRate(stick):freestyleRate(stick))/DegreesToRadians;
        double peak=0;int t90=0;
        for(int i=1;i<=120;++i){
          f.step({stick,0,0,h},none);
          double rate=-f.omega[2]/DegreesToRadians;
          if(!t90&&rate>=.90*target)t90=i;
          peak=std::max(peak,rate);
        }
        double held=-f.omega[2]/DegreesToRadians;
        expect(std::abs(held-target)<.7&&peak<1.06*target&&t90&&t90<32,"step test");
        for(int i=0;i<180;++i)f.step({0,0,0,h},none);
        auto q=f.q;
        double bank=2*std::atan2(-q[2],q[3])/DegreesToRadians;
        expect(std::abs(f.omega[2])<.003&&std::abs(bank)>.9*target*.25,"bank should remain in acro");
        std::cout<<(pilot?"V5   ":"V4.1 ")<<"roll "<<stick*100<<"% target "<<target<<" measured "<<held<<" deg/s, 90% "<<t90*Tick*1000<<" ms, bank after centering "<<bank<<" deg\n";
    }
    for(double entry:{0.,.1,h,.8}){
        Flight f=spawn(true,11.);
        for(int i=0;i<96;++i)f.step({-.6,0,0,entry},none);
        double rate=f.omega[2];int reverse=0;
        for(int i=1;i<=192;++i){
            f.step({.6,0,0,entry},none);
            if(!reverse&&f.omega[2]<0)reverse=i;
        }
        expect(rate>1.&&reverse&&reverse<72&&f.omega[2]<-1.&&-f.vel[2]>5.,"reversal and carry");
        std::cout<<"PASS reversal "<<entry*100<<"% throttle, rotation crosses zero after "<<reverse*Tick*1000<<" ms. Forward "<<-f.vel[2]<<" m/s\n";
    }
    std::cout<<"PASS\n";
 }catch(std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
