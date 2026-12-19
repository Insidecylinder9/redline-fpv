// Simulated render/input cadence only. Excludes USB, driver and display latency.
// Sample the same hold at every phase of a render period. Count each solver tick.
#include "FlightCore.h"
#include <iostream>
#include <stdexcept>
using namespace rl;
int main(){
    const std::vector<Solid> empty;
    for(int fps:{30,60,120}) {
        const int step=480/fps;
        double worst=0.,smallest=999,largest=0;
        for(int phase=0;phase<step;++phase){
            Config cfg;cfg.usb=true;cfg.refined=cfg.planted=true;cfg.profile=4;cfg.god=false;
            Flight f; f.reset(cfg,{});f.pos={0,20,0};f.motors.fill(f.hoverSpeed);
            Sticks sticks{0,0,0,f.hover};
            int ticks=-1;
            const int edge=step+phase;
            for(int i=0;i<480;i++){
                if(i%step==0)sticks.roll=(i>=edge&&i<edge+120)?.5:0.;
                f.step(sticks,empty);
                if(ticks<0&&-f.omega[2]>=.90*plantedRate(.5))ticks=i+1-edge;
                if(f.crash||!std::isfinite(f.pos[0]))throw std::runtime_error("bad state");
            }
            const double ms=ticks*Tick*1000;
            if(ticks<0||ms>35.+1000./fps||std::abs(f.omega[2])>.01)throw std::runtime_error("slow/unstable");
            worst=std::max(worst,ms);
            largest=std::max(largest,ms);smallest=std::min(smallest,ms);
        }
        std::cout<<"PASS V5 Planted half-roll to 90 percent with "<<fps<<" Hz sampling: "<<smallest<<" to "<<largest<<" ms over "<<step<<" phases, simulator only.\n";
    }
}
