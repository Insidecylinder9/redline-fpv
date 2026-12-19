// Standalone 48 kHz stereo check. Replay recorded USB commands through the
// 480 Hz flight solver; do not infer motor pitch from throttle or camera speed.
#include "FlightAudio.h"
#define main demoMain
#include "grignyflight.cpp"
#undef main
#include <sstream>
#include <string>
#include <algorithm>
using Sample=std::int16_t;
using Track=std::vector<Sample>;
using Synth=rl::audio::Synth;
namespace {
constexpr int hz=rl::audio::SampleHz;
double rms(const Track& v) {
    double sum=0;
    for(auto a:v)sum+=double(a)*a;
    return std::sqrt(sum/v.size())/32768.;
}
int peak(const Track& v) {
    int p=0;for(auto a:v)p=std::max(p,std::abs(int(a)));return p;
}
void write16(std::ofstream& out,int v) {
    out.put(char(v&255));out.put(char((v>>8)&255));
}
void write32(std::ofstream& out,int v) {
    write16(out,v);write16(out,v>>16);
}
void wave(const Track& v,const char* name) {
    std::ofstream out(name,std::ios::binary);
    const int bytes=int(v.size())*2;
    out.write("RIFF",4);write32(out,36+bytes);out.write("WAVEfmt ",8);
    write32(out,16);write16(out,1);write16(out,2);write32(out,hz);
    write32(out,hz*4);write16(out,4);write16(out,16);out.write("data",4);write32(out,bytes);
    out.write(reinterpret_cast<const char*>(v.data()),bytes);
    check(out.good(),"wav write");
}
void controls(){
    const int n=hz/2;
    auto f=launch(true);f.vel={0,0,0};f.pos={58,1,0};
    Synth a,b;
    Track one(n*2),two(n*2);
    a.render(one.data(),n,rl::audio::observe(f,false));
    check(peak(one)==0,"initial pause");
    const auto hover=rl::audio::observe(f);
    a.render(one.data(),n,hover);
    for(int i=0;i<n;i+=256)b.render(two.data()+i*2,std::min(256,n-i),hover);
    check(two==one,"synthesis changes with block size");
    const double level=rms(one);check(level>.018&&level<.15,"hover level");
    std::cout<<"PASS exact sample continuity over uneven callback sizes, hover RMS "<<level<<"\n";
    a.render(one.data(),n,rl::audio::observe(f,false));
    check(peak(one)>0&&peak(Track(one.end()-10000,one.end()))==0,"pause fade");
    a.render(one.data(),n,rl::audio::observe(f,true,0));
    check(peak(one)==0,"mute");
    std::cout<<"PASS silent paused startup, fade to zero, mute\n";
    auto burst=hover;burst.motor.fill(1.f);burst.gain=1;burst.room=1;burst.air=1;burst.wash=1;burst.slip=1;
    a.render(one.data(),n,burst);
    check(peak(one)<17601 && rms(one)>level,"burst limits");
    std::cout<<"PASS stress clip peak "<<20.*std::log10(peak(one)/32768.)<<" dBFS\n";
    auto inside=f;inside.pos={1,2,3};check(rl::audio::observe(inside).room==1&&hover.room==0,"room");
    inside.vel={15,0,0};check(rl::audio::observe(inside).air>.45,"wind");
    Synth c,d,e;
    c.render(one.data(),n,hover);
    auto roll=hover;roll.motor[0]+=.07f;
    d.render(two.data(),n,roll);check(one!=two,"independent rotor");
    auto room=hover;room.room=1;
    e.render(two.data(),n,room);check(one!=two,"room reflections");
    std::cout<<"PASS motor differential, wind and dome sends\n";
}
void replay(const char* file,const char* out) {
    std::ifstream csv(file);std::string line;
    check(bool(std::getline(csv,line))&&line.find("frame,t,roll,pitch,yaw,throttle,speed,height,x,y,z")==0,"expected metrics header");
    Flight f=launch(true);
    constexpr int chunk=hz/fps/substeps;
    static_assert(chunk*fps*substeps==hz);
    Track track(2*frames*chunk*substeps);Synth audio;
    int frame=0,cursor=0;
    double maxError=0,stereo=0;
    while(std::getline(csv,line)){
        if(line.empty())continue;
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);
        Sticks stick;
        int idx;double time,speed,height;Vec3 place;
        check(bool(row>>idx>>time>>stick.roll>>stick.pitch>>stick.yaw>>stick.throttle>>speed>>height>>place[0]>>place[1]>>place[2]),"bad metrics");
        check(idx==frame && frame<frames,"frame index");
        for(int j=0;j<substeps;++j){
            f.step(stick,none);
            const double left=double(frames*substeps-f.steps)*Tick;
            const auto state=rl::audio::observe(f,true,.65f*rl::audio::unit((left-.09)/.16));
            audio.render(track.data()+cursor,chunk,state);
            cursor+=2*chunk;
        }
        maxError=std::max(maxError,length(scan_detail::diff(f.pos,place)));
        ++frame;
    }
    check(frame==frames&&cursor==int(track.size())&&maxError<.002,"route mismatch");
    for(size_t i=0;i<track.size();i+=2)stereo+=std::abs(track[i]-track[i+1]);
    check(stereo>track.size()*20 && rms(track)>.018 && peak(track)<17601,"route audio");
    wave(track,out);
    std::cout<<"PASS "<<frame<<" route frames at "<<fps<<" fps, "<<track.size()/2<<" stereo samples, max path error "
             <<maxError<<" m, RMS "<<20*std::log10(rms(track))<<" dBFS, peak "<<20*std::log10(peak(track)/32768.)<<" dBFS\n";
}
}
int main(int argc,char** argv) {
    try{
        controls();
        if(argc==3)replay(argv[1],argv[2]);
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
