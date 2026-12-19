// Standalone 480 Hz regression checks. Input is normalized USB stick travel.
#include "FlightCore.h"
#include "FlightAudio.h"
#include <cstdio>
#include <stdexcept>

namespace {
using namespace rl;
void require(bool ok, const char* msg) {
    if (!ok) throw std::runtime_error(msg);
}
void near(double a, double b, double eps, const char* msg) {
    require(std::isfinite(a) && std::abs(a-b) <= eps, msg);
}
Flight hover(bool punch, int frame=1, bool sag=false) {
    Config cfg;
    cfg.usb=cfg.planted=cfg.refined=true;
    cfg.god=false;
    cfg.frame=frame;
    cfg.profile=2;
    cfg.punch=punch;
    cfg.sag=sag;
    Flight f;
    f.reset(cfg,{0,20,0});
    f.pos[1]=20;
    f.motors.fill(f.hoverSpeed);
    f.sticks.throttle=f.input.throttle=f.hover;
    return f;
}
void run(Flight& f, Sticks s, int ticks) {
    for (int i=0;i<ticks;++i) {
        f.step(s,{});
        require(!f.crash && !f.impacts && std::isfinite(f.pos[1]),"unexpected contact or invalid state");
        double norm=0;
        for(double a:f.q) norm+=a*a;
        near(norm,1,1e-10,"attitude drift");
        for(double m:f.motors) require(m>=0 && m<=1,"invalid motor speed");
    }
}
double pull(const Flight& f, int motor=0) {
    return f.motors[motor]*f.motors[motor]*f.thrustCurve().back();
}
void checkCurve() {
    for(bool punch:{false,true}) {
        auto f=hover(punch);
        const auto& curve=f.thrustCurve();
        double last=-1;
        for(int i=0;i<=10000;++i) {
            double x=i/10000.;
            double force=motorThrust(x,curve);
            require(force>last,"non-monotonic thrust");
            last=force;
            near(motorCommand(force,curve),x,1e-12,"inverse mismatch");
            if(i<=7000)near(force,motorThrust(x),1e-12,"low end changed");
        }
        run(f,{0,0,0,f.hover},2400);
        near(f.pos[1],20,1e-8,"hover drift");
        near(driveLevel(f.motors,curve),f.hover,1e-10,"hover drag input");
    }
    puts("PASS both curves, inverse, hover and low throttle");
    struct Sample {double command,loaded,punch;};
    for(auto s:{Sample{.3,-.172,-.172},Sample{.5,1.420,1.420},Sample{.7,3.499,3.499},
                Sample{.75,3.926,4.055},Sample{.8,4.349,4.606},Sample{.85,4.786,5.192},
                Sample{.9,5.219,5.772},Sample{.95,5.686,6.353},Sample{1.,6.148,6.928}}) {
        auto a=hover(false), b=hover(true);
        run(a,{0,0,0,s.command},240);
        run(b,{0,0,0,s.command},240);
        near(a.pos[1]-20,s.loaded,.00051,"V5 Loaded mismatch");
        near(b.pos[1]-20,s.punch,.00051,"V5.1 trial mismatch");
        if(s.command<=.70)near(b.pos[1],a.pos[1],1e-10,"low-stick climb changed");
        printf("%.0f%% stick, gain at 0.5 s (m)  V5 %.3f  V5.1 %.3f\n",100*s.command,a.pos[1]-20,b.pos[1]-20);
    }
}
void checkSwitch() {
    auto f=hover(false);
    const auto original=audio::observe(f);
    for(int i=0;i<20;++i) {
        const double force=pull(f);
        f.cfg.punch=!f.cfg.punch;
        f.refreshThrust();
        near(pull(f),force,1e-11,"switch thrust spike");
        const auto sample=audio::observe(f);
        near(sample.motor[0]*sample.shaftHz,original.motor[0]*original.shaftHz,.001,"hover sound jump");
        run(f,{0,0,0,f.hover},48);
        near(f.pos[1],20,1e-10,"switch hover");
    }
    f.cfg.punch=true;
    f.refreshThrust();
    run(f,{0,0,0,1},240);
    near(f.pos[1]-20,6.928,.00051,"hot switch to Punch");
    f.cfg.punch=false;
    f.refreshThrust();
    for(double speed:f.motors) near(speed,1.,1e-10,"new motor ceiling");
    for(int frame:{0,2}) {
        auto a=hover(false,frame), b=hover(true,frame);
        require(!b.punchActive(),"punch on alternate frame");
        run(a,{.1,-.2,.3,1},240);
        run(b,{.1,-.2,.3,1},240);
        require(a.pos==b.pos && a.motors==b.motors && a.q==b.q,"alternate frame changed");
    }
    puts("PASS switch continuity, motor ceiling, audio pitch, 3.5 and 7.5 inch isolation");
}
void checkCatch() {
    for(bool sag:{false,true}) {
        int oldTicks=0;
        for(bool punch:{false,true}) {
            auto f=hover(punch,1,sag);
            run(f,{},480);
            int ticks=0;
            while(f.vel[1]<0 && ticks<240) {run(f,{0,0,0,1},1); ++ticks;}
            require(ticks<240 && (!punch||ticks<oldTicks),"recovery time");
            oldTicks=ticks;
            printf("PASS 1 s cut, sag %s, %s recovery %.1f ms\n",sag?"on":"off",punch?"Punch":"Loaded",1000*Tick*ticks);
            run(f,{1,-1,1,1},96);
            run(f,{-1,1,-1,1},96);
            require(sag ? f.voltageFraction<1 : f.voltageFraction==1,"sag toggle");
        }
    }
}
}
int main() {
    try {checkCurve(); checkSwitch(); checkCatch();}
    catch(const std::exception& e) {printf("FAIL %s\n",e.what()); return 1;}
    puts("PASS Punch regression checks");
}
