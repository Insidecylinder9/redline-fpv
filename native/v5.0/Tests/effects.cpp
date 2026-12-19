// Deterministic numerical checks for V4.1. No USB equipment or game required.
#include "FlightCore.h"
#include <iostream>
#include <stdexcept>
#include <random>
using namespace rl;
const std::vector<rl::Solid> none;
void ensure(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
Flight released(int prof=0) {
    Config c;c.usb=c.refined=true;c.profile=prof;c.god=false;
    Flight f;f.reset(c,{});f.motors.fill(f.hoverSpeed);f.pos={0,75,0};
    return f;
}
void tick(Flight& f,Sticks s,int n){
    for(int t=0;t<n;++t){
        f.step(s,none);
        ensure(f.crash==0 && f.impacts==0,"impact");
        double sum=0;
        for(double v:f.q)sum+=v*v;
        ensure(std::abs(sum-1)<1.e-9,"attitude");
        for(double v:f.omega)ensure(std::isfinite(v)&&std::abs(v)<35,"runaway");
        for(double v:f.motors)ensure(v>=0&&v<=1,"motor");
    }
}
int main(){
 try{
    for(int profile:{0,1,2,3}){
        for(int i=0;i<3;++i)for(double sign:{-1.,1.}){
            auto f=released(profile);
            Sticks s{0.,0.,0.,f.hover};
            if(i==0)s.pitch=sign;
            if(i==1)s.yaw=sign;
            if(i==2)s.roll=sign;
            tick(f,s,570);
            const double target=profile==3?(i==1?800.:850.):profile==2?(i==1?460.:660.):freestyleRate(1)/DegreesToRadians*(profile==1?.53:1.);
            ensure(std::abs(-sign*f.omega[i]/DegreesToRadians-target)<2.,"rate hold");
            tick(f,{0,0,0,f.hover},516);
            ensure(std::abs(f.omega[i])<.05,"centering");
        }
    }
    std::cout<<"PASS 24 rate holds and centers on all profiles\n";
    auto cut=released();cut.vel[1]=-4.;cut.motors.fill(0);
    cut.q={-std::sin(39.5*DegreesToRadians),0,0,std::cos(39.5*DegreesToRadians)};
    cut.omega[1]=1e-8;
    tick(cut,{0,-.64,0,0},207);
    tick(cut,{},753);
    std::cout<<"Dive yaw rad/s "<<cut.omega[1]<<" x m "<<cut.pos[0]<<" motors "<<cut.motors[0]<<"\n";
    ensure(std::abs(cut.pos[0])<.02 && std::abs(cut.omega[1])<.005 && cut.motors[0]<.01,"off-axis idle");
    std::cout<<"PASS isolated pitch recovery at idle\n";
    auto f=released();auto g=f;g.cfg.sag=true;
    tick(f,{0,0,0,1},300);tick(g,{0,0,0,1},300);
    ensure(g.voltageFraction>.918 && g.voltageFraction<.96 && g.vel[1]<f.vel[1],"sag");
    tick(g,{},480);ensure(g.voltageFraction>.996,"sag return");
    std::cout<<"PASS transient pack droop and recovery\n";
    f=released();g=f;f.vel[1]=g.vel[1]=-5;g.vel[0]=12;
    tick(f,{0,0,0,f.hover},120);tick(g,{0,0,0,g.hover},120);
    ensure(f.wake>.3 && g.wake<.1,"wash envelope");
    auto replay=f;
    tick(f,{.3,0,.4,.46},90);tick(replay,{.3,0,.4,.46},90);
    ensure(f.q==replay.q && f.vel==replay.vel,"replay reproducibility");
    std::cout<<"PASS powered descent, clean-air escape and repeatable wake\n";
    std::mt19937 seq(12987);
    for(int i=0;i<100;i++){
        auto h=released(i%4); h.cfg.sag=i%2;
        for(int j=0;j<50;j++){
            auto deflect=[&](){return (int(seq()%2001)-1000)*.001;};
            tick(h,{deflect(),deflect(),deflect(),(j%3==0?0.:.5+.5*deflect())},22);
        }
    }
    std::cout<<"PASS 110000 randomized mixed-axis ticks\n";
    const float tri[]={-8,0,-8,8,0,-8,0,0,8};
    ensure(loadScan(tri,9),"test floor");
    f=released();f.pos[1]=.21;
    tick(f,{0,0,0,f.hover},10);ensure(f.cushion>0 && f.cushion<=.032 && f.vel[1]>0,"floor effect");
    f.pos[1]=2;tick(f,{},9);ensure(f.cushion==0,"floor reach");
    f=released(); f.pos[1]=.21;tick(f,{},5000);
    ensure(std::abs(f.pos[1]-f.radius)<.002 && !f.crash,"floor rest");
    std::cout<<"PASS deck effect, clearance and sustained idle landing\n";
 }catch(std::exception& err){std::cerr<<"FAIL "<<err.what()<<"\n";return 1;}
}
