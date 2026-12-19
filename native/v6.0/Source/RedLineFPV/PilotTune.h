#pragma once
#include "TuneRates.h"

namespace rl::tune {
// All control shaping lives outside the radio calibration. Unknown controllers
// still have to complete calibration, even if a frame profile already exists.
struct Feel {
    int ff=120, hz=0, mid=50, expo=0, limit=100, idle=0;
    bool clip=false, classic=false;
    int boost=5, boostHz=15;
};
struct Tune {
    Rates rates{};
    Feel feel{};
    bool legacy=true;
    int power=0; // 0 Freestyle, 1 Race
    static Tune snap(int frame=1) {
        Tune x;
        x.legacy=false;
        x.feel=Feel{};
        x.power=frame==1?1:0;
        return x;
    }
    static Tune myQuad() {
        Tune x=snap(1);
        x.power=0; // Closest loaded hover at 800 g. See the FL7 table.
        x.rates.kind=Kind::Betaflight;
        x.rates.axis={Axis{106,81,23,1998}, Axis{106,81,22,1998}, Axis{106,81,22,1998}};
        x.feel.expo=2;
        return x;
    }
    Tune(){feel.classic=true;feel.ff=100;}
};
inline bool valid(const Feel& f) {
    return f.ff>=0&&f.ff<=250&&f.hz>=0&&f.hz<=255&&f.mid>=0&&f.mid<=100&&
           f.expo>=0&&f.expo<=100&&f.limit>=1&&f.limit<=100&&f.idle>=0&&f.idle<=2000&&
           f.boost>=0&&f.boost<=100&&f.boostHz>=5&&f.boostHz<=50;
}
// Smooth, monotonic two-sided curve. The neutral setting is an exact identity.
// Idle is a minimum rotor speed, applied after mixing, not additional throttle.
inline double throttle(const Feel& f,double stick) {
    double v=std::clamp(stick,0.,1.);
    if(f.classic)return v;
    if(f.expo>0){
        const double m=f.mid*.01;
        const double range=v<m?m:1.-m;
        if(range>0){
            const double t=(v-m)/range;
            v=m+(v-m)*(1.-.01*f.expo*(1.-t*t));
        }
    }
    return f.clip ? std::min(v,f.limit*.01) : v*(f.limit*.01);
}
inline double gain(int cutoffHz,double dt) {
    // Three identical RC sections with the combined -3 dB frequency corrected.
    const double omega=12.32421*cutoffHz*dt;
    return omega/(1.+omega);
}
struct Filter {
    double a=0,b=0,c=0;
    double advance(double command,double k){
        a+=k*(command-a);b+=k*(a-b);c+=k*(b-c);return c;
    }
};
}
