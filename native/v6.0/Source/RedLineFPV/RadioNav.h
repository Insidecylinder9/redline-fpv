#pragma once
#include "FlightCore.h"
#include "RadioCalibration.h"

// Pure interpretation of a calibrated sample. It never writes stick values,
// launches an aircraft, or injects platform keys. Used only on the game thread.
namespace RedLineNav {
enum class Page { Flight, Menu, Replay, Quit, Tune, Name };
enum class Action { Noop, Enable, Up, Down, Left, Right, Select, Back };

struct Reader {
    bool active=false, fast=false, idle=false, locked=true;
    double progress=0.;
    Page page=Page::Flight;
    Action held=Action::Noop, pending=Action::Noop;
    double began=0., next=0., last=-1., neutral=-1.;

    void clear(){*this=Reader{};}
    void stop(){
        locked=true; neutral=-1.; fast=false; progress=0.;
        held=pending=Action::Noop;
    }
    Action poll(Page screen,const rl::Sticks& s,double now){
        using A=Action;
        if(last<0. || now<=last || now-last>.25 || page!=screen){
            stop();
            if(screen==Page::Flight)active=false;
            page=screen;
        }
        last=now;
        idle=s.throttle>=0 && s.throttle<=.05;
        if(!idle || !std::isfinite(s.roll+s.pitch+s.yaw+now)){
            stop(); return A::Noop;
        }
        const double p=std::abs(s.pitch),r=std::abs(s.roll),y=std::abs(s.yaw);
        const bool centered=p<.15 && r<.15 && y<.15;
        if(centered){
            if(neutral<0.)neutral=now;
            if(now-neutral>=.11){
                const auto fire=pending;
                stop(); locked=false; neutral=now;
                return fire;
            }
            if(pending==A::Noop)held=A::Noop;
            return A::Noop;
        }
        neutral=-1.;
        if(locked)return A::Noop;
        if(pending!=A::Noop){
            // Only the settling motion of the same yaw throw is valid.
            if(r>.24 || p>.24 || (pending==A::Select?s.yaw<-.16:s.yaw>.16))stop();
            return A::Noop;
        }
        A dir=A::Noop;
        if(!active){
            if(s.yaw<-.93 && p<.13 && r<.13)dir=A::Enable;
        }else if(y>.80 && p<.2 && r<.2)dir=s.yaw>0?A::Select:A::Back;
        else if(p>.68 && r<.32 && y<.22)dir=s.pitch>0?A::Up:A::Down;
        else if(r>.68 && p<.32 && y<.22)dir=s.roll>0?A::Right:A::Left;
        if(dir==A::Noop){
            if(held!=A::Noop)stop();
            return A::Noop;
        }
        if(held!=dir){
            if(held!=A::Noop){stop();return A::Noop;}
            held=dir; began=now; next=now+.10;
        }
        const double dt=now-began;
        if(dir==A::Enable || dir==A::Select || dir==A::Back){
            const double wait=dir==A::Enable?1.:dir==A::Back?.32:
                screen==Page::Quit?1.25:screen==Page::Menu?.65:screen==Page::Name?.18:.38;
            progress=std::clamp(dt/wait,0.,1.);
            if(dt>=wait){
                if(dir==A::Enable){active=true;stop();return dir;}
                pending=dir;
            }
            return A::Noop;
        }
        if(now<next)return A::Noop;
        fast=dt>1.45;
        next=now+(dt<.35?.39:screen==Page::Tune?.105:.17);
        return dir;
    }
};

// Before the axes have a meaning, a deliberate two-axis hold and return
// starts hands-free capture. Validation and writes still go through the same
// ten FRotorRadio::Capture stages as manual setup.
struct Setup {
    enum class Result { Wait, Capture, Cancel };
    using Positions=RedLineRadio::Positions;
    Positions rest{}, anchor{};
    int step=-1;
    double last=-1., since=-1., dual=-1., progress=0.;
    bool automatic=false;
    void clear(){*this=Setup{};}
    static double travel(const Positions& a,const Positions& b){
        double peak=0.;
        for(int i=0;i<6;++i)peak=(std::max)(peak,std::abs(a[i]-b[i]));
        return peak;
    }
    Result poll(int stage,const Positions& raw,const Positions& base,
                const RedLineRadio::Axes& axes,bool ambiguous,double now){
        if(stage<0 || stage>9){clear(); return Result::Wait;}
        if(step!=stage || last<0 || now<=last || now-last>.25){
            step=stage; since=dual=-1.; progress=0.;
            if(!stage){rest=raw; automatic=false;}
        }
        last=now;
        int moving=0;
        const auto& baseline=stage?base:rest;
        for(int i=0;i<6;++i)if(std::abs(raw[i]-baseline[i])>.64)++moving;
        if(moving>=2){
            since=-1.;
            if(dual<0.)dual=now;
            progress=std::clamp((now-dual)/1.2,0.,1.);
            if(progress>=1.){
                if(stage){clear();return Result::Cancel;}
                automatic=true;
            }
            return Result::Wait;
        }
        dual=-1.; progress=0.;
        if(!automatic){
            // The radio may have been connected before throttle was lowered.
            // Learn the initial rest again while a single axis is adjusted.
            // Never accept a capture without the deliberate two-axis hold.
            if(!stage){
                if(since<0. || travel(raw,anchor)>.045){anchor=raw;since=now;}
                if(now-since>=.45){rest=raw;since=now;}
            }
            return Result::Wait;
        }
        bool ready=!ambiguous;
        if(!stage)ready=travel(raw,rest)<.12;
        else{
            auto scratch=axes;
            ready=ready && RedLineRadio::Record(stage,scratch,base,raw)==RedLineRadio::CaptureResult::Ok;
            if(ready && stage!=9 && stage!=2){
                const int id=scratch[(stage-1)/2].Index;
                ready=id>=0 && id<6 && std::abs(raw[id]-base[id])>=(stage==1?1.4:.68);
            }
        }
        if(!ready){since=-1.;return Result::Wait;}
        if(since<0. || travel(raw,anchor)>.045){anchor=raw; since=now;}
        progress=std::clamp((now-since)/(stage==9?1.20:.80),0.,1.);
        if(progress<1.)return Result::Wait;
        since=-1.; progress=0.;
        return Result::Capture;
    }
};
} // namespace RedLineNav
