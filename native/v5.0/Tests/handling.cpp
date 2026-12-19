// RedLine FPV: deterministic, in-air 5-inch USB benchmark.
// From the native project in a Developer PowerShell:
// cl /nologo /O2 /std:c++17 /EHsc /fp:precise /I Source/RedLineFPV Tests/handling.cpp "/Fo:$env:TEMP\handling.obj" "/Fe:$env:TEMP\handling.exe"
// & "$env:TEMP\handling.exe"
// Normalized stick commands bypass hardware sampling and radio calibration.
// No scan, ground or wall contacts should affect any measured segment.
// Define REDLINE_LEGACY to run against 1.0, 2.0 or 2.1 headers (no blended setting).
#include <algorithm>
#include "FlightCore.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace {
using namespace rl;
const std::vector<Solid> empty;
void check(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}
void near(double x, double target, double tolerance, const char* what) {
    check(std::isfinite(x) && std::abs(x - target) <= tolerance, what);
}
constexpr int hz = 480;
constexpr double startHeight = 9.;
Flight aircraft(Config cfg) {
    Flight f;
    cfg.usb=true;
    cfg.frame=1;
    cfg.god=false;
    f.reset(cfg,{0,startHeight,0});
    f.pos[1]=startHeight;
    f.motors.fill(f.hoverSpeed); // initialize at a stationary level hover
    return f;
}
void go(Flight& f, Sticks s, int n=1) {
    for (int i=0; i<n; ++i) {
        f.step(s,empty);
        check(!f.crash && !f.impacts && f.pos[1] > .2 && f.pos[1] < 18.9 &&
              std::hypot(f.pos[0],f.pos[2]) < 32,"benchmark left free space");
        double norm=0;
        for (auto v : f.q) norm+=v*v;
        near(norm,1,1e-10,"orientation drift");
        for (auto v : f.motors) check(v>=0 && v<=1,"motor range");
        for (auto v : f.vel) check(std::isfinite(v),"invalid velocity");
    }
}
struct Stats {
    double idleMetres=0, cruiseMetres=0, stopMetres=0, drop=0, punch=0;
};
Stats run(Config cfg,const char* name) {
    Stats a;
    auto f=aircraft(cfg);
    near(f.mass,.75,1e-9,"default mass");
    near(f.hover,.327,.001,"hover throttle");
    std::cout << "\n[" << name << "] hover percent " << 100*f.hover << '\n';
    go(f,{0,0,0,f.hover},hz*5);
    near(f.pos[1],startHeight,1e-7,"hover drift");
    near(f.vel[1],0,1e-7,"hover vertical speed");
    // First tick from fully stopped motors. Compare with gravitational acceleration.
    f.motors.fill(0);
    go(f,{});
    near(f.vel[1]/Tick,-9.80665,1e-9,"free fall gravity");
    go(f,{},hz-1);
    const double stopped=startHeight-f.pos[1];
    check(stopped>4.35 && stopped<4.6,"one second stopped-motor fall");
    f=aircraft(cfg);
    go(f,{},hz);
    a.drop=startHeight-f.pos[1];
    check(a.drop>4.1 && a.drop<stopped,"hover cut drop");
    int t=0;
    while (t<hz && f.vel[1]<0) {go(f,{0,0,0,1}); ++t;}
    check(f.vel[1]>=0 && t<hz/2,"powered recovery");
    std::cout << "drop 1s from zero / hover (m) " << stopped << " / " << a.drop
              << "   full catch (ms) " << 1000*t*Tick << "   extra drop (m) " << startHeight-a.drop-f.pos[1] << '\n';
    f=aircraft(cfg);
    go(f,{0,0,0,1},hz/4);
    a.punch=f.vel[1];
    check(a.punch>9 && a.punch<15,"250ms punch");
    std::cout << "punch 250ms height (m) " << f.pos[1]-startHeight << "   climb (m/s) " << a.punch << '\n';
    // The same entry speed and orientation, with and without a throttle cut.
    for (int j=0;j<2;++j) {
        f=aircraft(cfg);
        f.vel[2]=-12;
        go(f,{0,0,0,j?f.hover:0.},hz);
        (j?a.cruiseMetres:a.idleMetres)=-f.pos[2];
        check(f.vel[2]<0 && f.vel[2]>-12,"forward coast");
        std::cout << (j?"level hover":"zero throttle") << " 1s from 12 m/s   travel (m) "
                  << -f.pos[2] << "   exit (m/s) " << -f.vel[2] << '\n';
    }
    // Start already pitched 35 degrees back. Set the vertical component of
    // thrust to weight to isolate horizontal braking as far as practical.
    f=aircraft(cfg);
    const double angle=35*DegreesToRadians;
    f.q={std::sin(angle/2),0,0,std::cos(angle/2)};
    f.vel[2]=-12;
    f.motors.fill(f.hoverSpeed/std::sqrt(std::cos(angle)));
    const double brake=motorCommand(f.mass*Gravity/(4*std::cos(angle)));
    t=0;
    while(t<2*hz && f.vel[2]<0) {go(f,{0,0,0,brake}); ++t;}
    a.stopMetres=-f.pos[2];
    check(t<2*hz && a.stopMetres>3 && a.stopMetres<12,"pitched braking");
    std::cout << "35 deg brake from 12 m/s   stop (s) " << t*Tick << "   travel (m) " << a.stopMetres << '\n';
    return a;
}
void angular(Config cfg) {
    // A positive step held for 750 ms, then centered for 650 ms.
    const char* label[]={"pitch","yaw","roll"};
    for (int axis: {2,0,1}) for (double amplitude: {.2,.5,1.}) {
        auto f=aircraft(cfg);
        Sticks s{0,0,0,f.hover};
        if (axis==0) s.pitch=amplitude;
        if (axis==1) s.yaw=amplitude;
        if (axis==2) s.roll=amplitude;
        const double target=freestyleRate(amplitude)/DegreesToRadians;
        double peak=0;
        int t90=0;
        for (int i=1;i<=360;++i) {
            go(f,s);
            const double rate=-f.omega[axis]/DegreesToRadians;
            if (!t90 && rate>=.90*target) t90=i;
            peak=std::max(peak,rate);
        }
        const double end=-f.omega[axis]/DegreesToRadians;
        check(t90>0 && t90<=(axis==1?190:36),"rate step too slow");
        near(end,target,1.5,"rate tracking");
        check(peak < 1.08*target,"rate overshoot");
        go(f,{0,0,0,f.hover},312);
        const double rest=-f.omega[axis]/DegreesToRadians;
        near(rest,0,2.0,"failed to settle");
        std::cout << label[axis] << ' ' << amplitude << "   rate (deg/s) " << end
                  << "   90% (ms) " << 1000*Tick*t90 << "   overshoot (%) " << 100*std::max(0.,peak/target-1)
                  << "   centered (deg/s) " << rest << '\n';
    }
}
}
int main() {
    try {
        static_assert(rl::Tick==1./hz,"recheck sample durations");
        std::cout << std::fixed << std::setprecision(4);
        rl::Config early,load;
        early.classic=true;
        load.classic=false;
#ifndef REDLINE_LEGACY
        early.blended=false;
        load.blended=false;
#endif
        const auto a=run(early,"fixed drag");
        const auto b=run(load,"rotor drag");
        near(a.drop,b.drop,1e-7,"drag setting changed vertical drop");
        near(a.punch,b.punch,1e-7,"drag setting changed vertical punch");
        check(a.idleMetres<b.idleMetres && a.cruiseMetres<b.cruiseMetres && a.stopMetres<b.stopMetres,"fixed vs rotor ordering");
#ifndef REDLINE_LEGACY
        auto middle=load;
        middle.blended=true;
        const auto m=run(middle,"blended drag");
        near(m.drop,b.drop,1e-7,"blend changed vertical drop");
        near(m.punch,b.punch,1e-7,"blend changed vertical punch");
        check(a.idleMetres<m.idleMetres && m.idleMetres<b.idleMetres,"blended idle coast");
        check(a.cruiseMetres<m.cruiseMetres && m.cruiseMetres<b.cruiseMetres,"blended hover coast");
        check(a.stopMetres<m.stopMetres && m.stopMetres<b.stopMetres,"blended braking");
#endif
        std::cout << "\n[default precision rates]\n";
        angular(rl::Config{});
        std::cout << "PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
