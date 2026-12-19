// Standalone C++17 checks against the shipping 480 Hz Flight implementation.
// No Unreal runtime, recorded radio or geometric contacts in these benches.
#include "FlightCore.h"
#include "TuneBook.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace rl;
const char* powerNames[]={"Freestyle","Race","Light"};

void check(bool pass,const char* why) {
    if(!pass)throw std::runtime_error(why);
}
void near(double actual,double reference,double epsilon,const char* why) {
    check(std::isfinite(actual) && std::abs(actual-reference)<=epsilon,why);
}
void advance(Flight& f,Sticks command,int steps=1) {
    for(int i=0;i<steps;++i) {
        f.step(command,{});
        double norm=0;
        for(double q:f.q)norm+=q*q;
        near(norm,1.,1e-9,"quaternion drift");
        check(!f.crash && !f.impacts && std::isfinite(f.pos[1]) && f.pos[1]>0,"invalid position");
        for(double w:f.motors)check(w>=0. && w<=1.,"motor range");
    }
}
struct Bench {
    Flight f;
    double trim;
};
Bench hover(bool snap,int power,bool sag) {
    Config cfg;
    cfg.punch=cfg.refined=cfg.usb=cfg.planted=true;
    cfg.god=cfg.assist=false;
    cfg.sag=sag; cfg.profile=2; cfg.frame=1; cfg.rcSampleHz=120;
    auto slots=tune::defaultsBook().frames[1];
    slots.rate=slots.feel=snap?0:1;
    slots.power=power;
    cfg.tuning=tune::selected(slots);
    Flight f;
    f.reset(cfg,{0,20,0});
    check(f.activePower()==power && f.customFeel()==snap && f.customRates()==snap,"profile selection");
    near(f.mass,power==2?.650:.750,1e-12,"preset mass");
    f.pos[1]=20.;
    f.motors.fill(f.hoverSpeed);
    // Solve the pack's equilibrium voltage at loaded hover. Full-stick
    // trials step from this trim, never from a disarmed or falling state.
    if(sag)f.voltageFraction=1.-(power?.0882:.081)*std::pow(f.hoverSpeed,3.);
    const double trim=motorCommand(f.mass*Gravity/(4*f.voltageFraction*f.voltageFraction),f.thrustCurve());
    f.sticks.throttle=f.input.throttle=trim;
    advance(f,{0.,0.,0.,trim},480);
    near(f.pos[1],20.,1e-8,"trimmed hover drift");
    near(f.vel[1],0.,1e-8,"trimmed hover speed");
    return {f,trim};
}

void baseline() {
    struct Sample {double throttle,reference;};
    std::puts("V5.1 Classic + Freestyle with sag off. Historical 0.5 s USB table from punch.cpp.");
    std::puts("command_pct,reference_gain_m,measured_gain_m,error_m");
    for(auto s:{Sample{.30,-.172},Sample{.50,1.420},Sample{.70,3.499},Sample{.75,4.055},
                Sample{.80,4.606},Sample{.85,5.192},Sample{.90,5.772},Sample{.95,6.353},Sample{1.,6.928}}) {
        auto b=hover(false,0,false);
        advance(b.f,{0,0,0,s.throttle},240);
        const double dy=b.f.pos[1]-20.;
        std::printf("%.0f,%.3f,%.7f,%+.7f\n",s.throttle*100,s.reference,dy,dy-s.reference);
        near(dy,s.reference,.00051,"classic half-second table");
    }
    const auto base=hover(false,0,false).f;
    check(base.thrustCurve()==detail::PunchPulls,"classic curve selection");
    for(int power=0;power<3;++power) {
        const auto b=hover(true,power,false);
        double last=-1.;
        for(int i=0;i<=10000;++i) {
            // Division agrees with the 0.70 knot. 7000*0.0001 would round up
            // by one ULP into the interval where the new curve diverges.
            const double t=i/10000., force=motorThrust(t,b.f.thrustCurve());
            check(force>last,"non-monotonic thrust");
            near(motorCommand(force,b.f.thrustCurve()),t,1e-12,"thrust inverse");
            if(!power || i<=7000)
                near(force,motorThrust(t,detail::PunchPulls),0.,"V5.1 curve mismatch");
            last=force;
        }
    }
    std::puts("PASS V5.1 regression, monotonicity and inverse. 10,001 commands per build. Common curve through 70%.");
}

void powerTable() {
    std::puts("Nominal static ceiling uses the 22.2 V table before optional pack sag, without aerodynamic drag.");
    std::puts("Motor t90 is first tick reaching 90% of speed change from hover to full nominal rotor speed.");
    std::puts("profile,power,sag,mass_g,nominal_max_N,nominal_TWR,max_vs_Freestyle_pct,hover_pct,"
              "height_gain_500ms_m,climb_500ms_m_per_s,thrust_500ms_N,voltage_500ms_pct,motor_t90_ms");
    const double ref=detail::PunchPulls.back();
    for(bool snap:{false,true})for(bool sag:{false,true}) {
        double t90[3]{}, gain[3]{}, voltage[3]{};
        for(int p=0;p<3;++p) {
            auto [f,trim]=hover(snap,p,sag);
            const double peak=f.thrustCurve().back(), ratio=peak/ref;
            if(p)check(ratio>=1.15 && ratio<=1.20,"Race thrust target");
            for(int i=1;i<=240;++i) {
                advance(f,{0,0,0,1});
                if(!t90[p] && f.motors[0]>=f.hoverSpeed+.9*(1.-f.hoverSpeed))t90[p]=1000.*i*Tick;
            }
            gain[p]=f.pos[1]-20.;
            voltage[p]=f.voltageFraction;
            double dynamic=0.;
            for(double m:f.motors)dynamic+=peak*m*m;
            std::printf("%s,%s,%s,%.0f,%.6f,%.6f,%.3f,%.5f,%.6f,%.6f,%.6f,%.6f,%.4f\n",
                snap?"Snap":"Classic",powerNames[p],sag?"on":"off",1000*f.mass,4*peak,
                4*peak/(f.mass*Gravity),100*(ratio-1),100*trim,gain[p],f.vel[1],dynamic,
                100*voltage[p],t90[p]);
            if(!sag)near(voltage[p],1.,0.,"sag leaked into nominal run");
        }
        check(gain[2]>gain[1] && gain[1]>gain[0],"power ordering at 0.5 s");
        if(!sag)check(t90[1]>0. && t90[1]<t90[0],"Race spool speed");
        if(sag)check(voltage[1]<voltage[0] && voltage[0]<1.,"Race sag ordering");
    }
}

void response() {
    std::puts("Steps from normalized USB centre to 100% on one axis, other controls held at trim for 500 ms.");
    std::puts("Times are first solver tick at 90% of final commanded rate. Actual uses body omega. Setpoint is filtered.");
    std::puts("Overshoot is max(0, peak/command - 1). Idle, collision, aerodynamic damping and filters use normal solver code.");
    std::puts("profile,power,sag,axis,command_dps,target90_dps,setpoint_t90_ms,body_t90_ms,"
              "body_at_t90_pct,body_at_50ms_pct,body_peak_dps,overshoot_pct,body_500ms_dps,auto_hz,ff,"
              "body_to_594dps_ms,body_at_50ms_dps");
    for(bool snap:{false,true})for(int p=0;p<3;++p)for(bool sag:{false,true})for(int a:{0,1}) {
        auto [f,trim]=hover(snap,p,sag);
        const int axis=a?0:2; // body x = pitch, z = roll. Positive stick requests negative omega.
        const double target=snap?tune::dps(f.cfg.tuning.rates,a,1.):stickRate(1.)/DegreesToRadians;
        near(target,snap?860.:660.,1e-8,"rate endpoint");
        const Sticks input{a?0.:1.,a?1.:0.,0.,trim};
        double peak=0.,actual=0.,hit=0.,at50=0.;
        int command90=0,body90=0,common=0;
        for(int i=1;i<=240;++i) {
            advance(f,input);
            actual=-f.omega[axis]/DegreesToRadians;
            const double filtered=-f.setpoint[axis]/DegreesToRadians;
            check(std::isfinite(actual) && std::isfinite(filtered),"invalid angular rate");
            if(!command90 && filtered>=.9*target)command90=i;
            if(!body90 && actual>=.9*target){body90=i;hit=actual;}
            if(!common && actual>=594.)common=i;
            if(i==24)at50=actual;
            peak=std::max(peak,actual);
        }
        const double overshoot=100.*std::max(0.,peak/target-1.);
        std::printf("%s,%s,%s,%s,%.2f,%.2f,%.5f,%.5f,%.5f,%.5f,%.7f,%.7f,%.7f,%d,%d,%.5f,%.5f\n",
            snap?"Snap":"Classic",powerNames[p],sag?"on":"off",a?"pitch":"roll",target,
            target*.9,1000*Tick*command90,1000*Tick*body90,100*hit/target,100*at50/target,
            peak,overshoot,actual,f.smoothingHz(),f.cfg.tuning.feel.ff,1000*Tick*common,at50);
        check(command90 && body90 && common,"step did not reach 90 percent");
        near(-f.setpoint[axis]/DegreesToRadians,target,1e-5,"setpoint did not reach command");
    }
}

void edgeStep() {
    std::puts("End travel check. Start at hover, hold 70% for 500 ms and then 100% for 500 ms.");
    std::puts("Measure 90% of the remaining body rate change. Common comparison uses +200 deg/s above each starting rate.");
    std::puts("profile,power,sag,axis,body_start_dps,target_dps,add_200dps_ms,step90_ms,"
              "gain_at_25ms_dps,gain_at_50ms_dps,peak_dps,overshoot_pct_of_step");
    for(bool snap:{false,true})for(bool sag:{false,true})for(int a:{0,1}) {
        const int p=snap?1:0;
        auto [f,trim]=hover(snap,p,sag);
        const int axis=a?0:2;
        const auto move=[&](double amount){return Sticks{a?0.:amount,a?amount:0.,0.,trim};};
        const auto speed=[&](){return -f.omega[axis]/DegreesToRadians;};
        const double target=snap?tune::dps(f.cfg.tuning.rates,a,1.):stickRate(1.)/DegreesToRadians;
        advance(f,move(.70),240);
        const double initial=speed(), span=target-initial;
        double peak=initial,dy25=0.,dy50=0.;
        int common=0,t90=0;
        for(int i=1;i<=240;++i) {
            advance(f,move(1.));
            const double increase=speed()-initial;
            if(increase>=200. && !common)common=i;
            if(increase>=.90*span && !t90)t90=i;
            if(i==12)dy25=increase;
            if(i==24)dy50=increase;
            peak=std::max(peak,speed());
        }
        check(common && t90 && span>200.,"failed 70 to 100 percent stick step");
        std::printf("%s,%s,%s,%s,%.5f,%.2f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
            snap?"Snap":"Classic",powerNames[p],sag?"on":"off",a?"pitch":"roll",
            initial,target,common*1000*Tick,t90*1000*Tick,dy25,dy50,peak,
            100.*std::max(0.,peak-target)/span);
    }
}

void controls() {
    auto [f,trim]=hover(true,1,false);
    check(f.smoothingHz()==45,"automatic cutoff");
    f.cfg.tuning.feel.hz=100;
    check(f.smoothingHz()==100,"manual cutoff");
    f.cfg.tuning.feel.idle=450;
    advance(f,{},120);
    for(double rpm:f.motors)near(rpm,.045,1.e-4,"4.5 percent idle floor");
    tune::Feel feel;
    feel.limit=70;
    near(tune::throttle(feel,.6),.42,1.e-12,"throttle limit scale");
    feel.clip=true;
    near(tune::throttle(feel,.6),.6,1.e-12,"throttle clip low");
    near(tune::throttle(feel,1.),.7,1.e-12,"throttle clip high");
    for(int frame:{0,2}) {
        Config cfg=f.cfg;
        cfg.frame=frame;
        Flight other;
        other.reset(cfg,{0,20,0});
        check(other.activePower()==0,"5-inch Race leaked into other frame");
    }
    std::puts("PASS manual and Auto smoothing, idle, throttle limit modes and other frame isolation");
}
} // namespace

int main() {
    try {
        std::puts("RedLine FPV 02a. Scripted stick bench, 480 Hz, no live USB. Height gains start from 20 m level hover.");
        baseline();powerTable();response();edgeStep();controls();
    } catch(const std::exception& e) {std::printf("FAIL %s\n",e.what());return 1;}
    std::puts("PASS power and response bench");
    return 0;
}
