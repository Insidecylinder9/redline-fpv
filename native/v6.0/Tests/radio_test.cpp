// Portable radio input checks. Includes the same calibration validation and
// menu state machine used by the packaged game. No physical device or UE UI.
#include "RadioNav.h"
#include <cstdio>
#include <stdexcept>

namespace {
using namespace RedLineNav;
using Raw=RedLineRadio::Positions;
void need(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

void gestures(){
    Reader r;
    double now=0.;
    Page page=Page::Flight;
    auto feed=[&](rl::Sticks sample,int frames,Action expected=Action::Noop){
        int count=0;
        for(int i=0;i<frames;++i){
            const auto got=r.poll(page,sample,now+=.01);
            if(got!=Action::Noop){need(got==expected,"unexpected gesture"); ++count;}
        }
        need(count==(expected==Action::Noop?0:1),"missing or repeated gesture");
    };
    const rl::Sticks left{0,0,-1,0},right{0,0,1,0};
    feed(left,160); // Held before a neutral sample must not activate.
    feed({},20);feed({0,0,-1,.06},150);
    feed({},20);feed({.3,0,-1,0},150);
    feed({},20);feed(left,93);feed({},20);
    need(!r.active,"activation without idle hold");
    feed(left,120,Action::Enable);
    page=Page::Menu;
    feed(left,170);feed(right,180);feed({},20);
    feed({0,1,0,0},20,Action::Up);feed({},20);
    feed({0,-1,0,0},20,Action::Down);feed({},20);
    feed({1,0,0,0},20,Action::Right);feed({},20);
    feed({-1,0,0,0},20,Action::Left);feed({},20);
    feed(right,75);feed({0,0,.3,.09},1);feed({},20);
    feed(right,75);feed({0,.6,0,0},1);feed({},20);
    feed(right,75);now+=.5;feed({},20);
    feed(right,75);feed({},20,Action::Select);feed({},50);
    page=Page::Quit;
    feed(right,150);feed({},20);
    feed(right,90);feed({},20);
    feed(left,45);feed({},20,Action::Back);
    feed(right,135);feed({},20,Action::Select);
    for(Page p:{Page::Replay,Page::Tune,Page::Name}){
        page=p;feed({},20);
        feed(right,45);feed({},20,Action::Select);
        feed(left,41);feed({},20,Action::Back);
    }
    page=Page::Flight;feed({},20);need(!r.active,"radio edits in flight");
    page=Page::Menu;feed({},20);feed(left,120,Action::Enable);feed({},20);
    feed(right,82);r.clear();feed({},25);need(!r.active,"focus or device loss");
    std::puts("PASS idle gate, gesture duration, centering, repeat lock, menu directions, delayed quit, replay, tuning, name and focus loss");
}

void setup(){
    Setup s;
    Raw rest{.02,-.02,-1.,.01,-1.,1.};
    Raw outward=rest;outward[0]=.97;outward[3]=-.96;
    RedLineRadio::Axes axes{};
    double now=0.;
    auto feed=[&](int stage,const Raw& v,int count,bool ambiguous=false){
        for(int i=0;i<count;++i){
            const auto got=s.poll(stage,v,rest,axes,ambiguous,now+=.01);
            if(got!=Setup::Result::Wait)return got;
        }
        return Setup::Result::Wait;
    };
    need(feed(0,rest,200)==Setup::Result::Wait && !s.automatic,"unrequested calibration");
    need(feed(0,outward,130)==Setup::Result::Wait && s.automatic,"two-axis opt-in");
    need(feed(0,rest,96)==Setup::Result::Capture,"stationary rest capture");
    Raw high=rest;high[2]=1.;
    need(feed(1,high,120,true)==Setup::Result::Wait,"ambiguous device");
    const int index[]={2,0,1,3};
    for(int step=1;step<=9;++step){
        Raw v=rest;
        if(step<9)v[index[(step-1)/2]]=step%2?1.:-1.;
        need(feed(step,v,150)==Setup::Result::Capture,"stationary endpoint");
        need(RedLineRadio::Record(step,axes,rest,v)==RedLineRadio::CaptureResult::Ok,"calibration rejected");
    }
    need(RedLineRadio::Valid(axes),"invalid completed calibration");
    need(feed(3,outward,140)==Setup::Result::Cancel,"hands-free cancellation");
    std::puts("PASS hands-free opt-in, 10-step axis validation, ambiguous input rejection and cancel");
}
}

int main(){
    try{gestures();setup();}
    catch(const std::exception& e){std::printf("FAIL %s\n",e.what());return 1;}
    return 0;
}
