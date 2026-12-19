// Grigny offline showcase. The spline describes a target, never the camera.
// A feedback pilot commands only the four normalized USB inputs. Each input
// is held for one video frame while the shipped simulator advances 8 ticks.
#include "PracticeZone.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
using namespace rl;
using namespace scan_detail;
static const std::vector<Solid> none;
constexpr int fps=60, substeps=8, frames=14*fps;
static_assert(fps*substeps*Tick==1.);
void check(bool ok,const char* note){if(!ok)throw std::runtime_error(note);}
double length(const Vec3& v){return std::sqrt(dot(v,v));}
Vec3 add(const Vec3&a,const Vec3&b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
Vec3 inverse(const Vec4&q,const Vec3&a){
    const auto [x,y,z,w]=q;
    const Vec3 v{-x,-y,-z};
    const auto t=mul(cross(v,a),2);
    return add(add(a,mul(t,w)),cross(v,t));
}
const Vec3 path[]={
    {-109,2.15,.05},{-99,2.1,0},{-89,2.2,-.42},{-79,1.35,.18},
    {-69,1.14,.5},{-59,2.,0},{-49,2.43,-.6},{-40,2.06,.48},
    {-32,1.31,.6},{-24,1.68,.2},{-17,1.36,.25},{-10,1.1,.16},
    {-4,.79,0},{1,1.27,0},{6,2.85,.1},{10.4,4.16,-2.3},
    {11.75,4.25,-7.33},{8.4,3.45,-12.3},{2.1,2.54,-14.1},{-4.1,1.52,-13.7},
    {-10.3,1.62,-10.2},{-13.8,2.6,-4.75},{-14.25,3.2,1.4},{-11.9,3.52,7.9},
    {-6.4,3.5,13.1},{2.1,2.7,14.35}
};
struct Reference{Vec3 p{},v{},a{};};
Reference ref(double t){
    constexpr double dt=2./3;
    const int i=std::clamp(int(t/dt),0,int(std::size(path))-4);
    const double u=t/dt-i,v=1.-u;
    const double w[]={v*v*v/6,(4-6*u*u+3*u*u*u)/6,(4-6*v*v+3*v*v*v)/6,u*u*u/6};
    const double d[]={-.5*v*v,-2*u+1.5*u*u,2*v-1.5*v*v,.5*u*u};
    const double dd[]={v,3*u-2,3*v-2,u};
    Reference a;
    for(int j=0;j<4;++j){
        a.p=add(a.p,mul(path[i+j],w[j]));
        a.v=add(a.v,mul(path[i+j],d[j]/dt));
        a.a=add(a.a,mul(path[i+j],dd[j]/(dt*dt)));
    }
    return a;
}
double axis(double radians,bool yaw){
    double lo=-1,hi=1;
    for(int i=0;i<32;++i){
        const double x=(lo+hi)*.5;
#ifdef PREVIEW
        const double cmd=freestyleRate(x);
#else
        const double cmd=plantedRate(x,yaw);
#endif
        if(cmd<radians)lo=x;else hi=x;
    }
    return (lo+hi)*.5;
}
double throttle(double command,double hover){
#ifdef PREVIEW
    return command;
#else
    double lo=0,hi=1;
    for(int i=0;i<32;++i){
        const double x=(lo+hi)*.5;
        if(plantedThrottle(x,hover)<command)lo=x;else hi=x;
    }
    return (lo+hi)*.5;
#endif
}
Sticks steer(const Flight& f,double time){
    const auto guide=ref(time);
    const auto look=ref(time+.27);
    const auto& q=f.q;
    const auto [x,y,z,w]=q;
    const Vec3 up{2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)};
    const double speed=length(f.vel);
    const auto drag=flightDrag(speed,driveLevel(f.motors));
    const auto axial=.15+.018*speed;
    const Vec3 force=add(mul(f.vel,drag),mul(up,dot(f.vel,up)*(axial-drag)));
    // Track a moving sightline. Integrate only physical accelerations through f.step.
    auto a=add(mul(diff(guide.p,f.pos),9.),mul(diff(guide.v,f.vel),5.));
    a=add(a,ref(time+.09).a);
    a=add(a,mul(force,1./f.mass));
    a[1]+=Gravity;
    const Vec3 body=inverse(q,a);
    const Vec3 nose=inverse(q,{look.v[0],0,look.v[2]});
    const auto power=motorCommand(f.mass*length(a)*.25);
    return {axis(7.*std::atan2(body[0],body[1]),false),
            axis(-7.*std::atan2(body[2],body[1]),false),
            axis(4.5*std::atan2(nose[0],-nose[2]),true),throttle(power,f.hover)};
}
void pose(std::ostream& output,const Flight& f){
    const auto [x,y,z,w]=f.q;
    const auto [X,Y,Z]=f.pos;
    const double c=std::cos(-f.tilt()*DegreesToRadians/2),s=std::sin(-f.tilt()*DegreesToRadians/2);
    const Vec4 q{z*c+y*s,-x*c+w*s,-y*c+z*s,w*c+x*s};
    double norm=0.;for(double d:q)norm+=d*d;
    check(std::abs(norm-1)<1e-10,"nonunit camera quaternion");
    output<<"0,"<<-Z*100<<","<<X*100<<","<<Y*100;
    for(double d:q)output<<","<<d;
    output<<"\n";
}
Flight launch(bool latest){
    Config c;
    c.frame=1;c.usb=true;c.god=false;c.assist=false;c.refined=true;c.classic=false;
    c.tilt=-7;c.profile=0;
#ifndef PREVIEW
    c.planted=latest;c.profile=latest?4:0;
#endif
    const auto start=ref(0);
    const double yaw=std::atan2(-start.v[0],-start.v[2]);
    const double pitch=18.*DegreesToRadians;
    const double cy=cos(yaw/2),sy=sin(yaw/2),cp=cos(pitch/2),sp=sin(pitch/2);
    Flight f;f.reset(c,start.p);
    f.pos=start.p;f.vel=start.v;
    f.q={-cy*sp,sy*cp,sy*sp,cy*cp};
    f.motors.fill(f.hoverSpeed/std::sqrt(cp*cp-sp*sp));
    return f;
}
int main(int argc,char** argv){
try{
    check(argc==2,"pass the Grigny .tri");
    std::ifstream mesh(argv[1],std::ios::binary|std::ios::ate);
    auto bytes=mesh.tellg();
    check(bytes>0&&bytes%36==0,"invalid triangle data");
    std::vector<float> data(size_t(bytes)/4);
    check(mesh.seekg(0).read((char*)data.data(),bytes)&&loadScan(data.data(),data.size()),"mesh build failed");
    std::cout<<"Triangles "<<world.tris.size()<<". 5-inch USB roll pitch yaw throttle, God off. "<<fps<<" fps. 480 Hz.\n";
    Flight f=launch(true),old=launch(false);
    check(f.q==old.q&&f.pos==old.pos&&f.vel==old.vel&&f.motors==old.motors,"different starts");
    std::ofstream poses("poses.csv"),metrics("metrics.csv");
    poses<<std::setprecision(15);
    metrics<<std::setprecision(14)<<"frame,t,roll,pitch,yaw,throttle,speed,height,x,y,z,clearance\n";
    double minGap=999,peak=0,travel=0,low=99,high=-99,angle=0,maxCmd=0;
    int closest=-1; int shared=0; double divergence=0;
    for(int frame=0;frame<frames;++frame){
        const auto sticks=steer(f,double(frame)/fps);
        maxCmd=std::max({maxCmd,std::abs(sticks.roll),std::abs(sticks.pitch),std::abs(sticks.yaw)});
        const bool before=!old.crash;
        double frameGap=999;
        for(int i=0;i<substeps;i++){
            const auto prev=f.pos;
            f.step(sticks,none);
            if(!old.crash){
                old.step(sticks,none);
                if(!old.crash){++shared;divergence=length(diff(old.pos,f.pos));}
            }
            Nearest hit{1e30,0xffffffffU};world.visit(0,f.pos,hit);
            double gap=std::sqrt(hit.distance2)-f.radius;
            frameGap=std::min(frameGap,gap);
            if(gap<minGap){minGap=gap;closest=frame;}
            if(f.crash||f.impacts||gap<.09||practiceZone(f.pos,f.vel).warning){
                std::cerr<<"Issue at "<<frame<<": ("<<f.pos[0]<<","<<f.pos[1]<<","<<f.pos[2]<<") gap "<<gap<<" m, crash "<<f.crash<<"\n";
                return 1;
            }
            travel+=length(diff(f.pos,prev));peak=std::max(peak,length(f.vel));
            const auto [x,y,z,w]=f.q;
            angle=std::max(angle,std::abs(std::atan2(2*(x*y+w*z),1-2*(x*x+z*z)))/DegreesToRadians);
            low=std::min(low,f.pos[1]);high=std::max(high,f.pos[1]);
        }
        if(before&&old.crash)std::cout<<"Previous Precision reached an obstacle at "<<frame/60.<<" s with these new-profile inputs\n";
        pose(poses,f);
        metrics<<frame<<","<<f.steps*Tick<<","<<sticks.roll<<","<<sticks.pitch<<","<<sticks.yaw<<","<<sticks.throttle
            <<","<<length(f.vel)<<","<<f.pos[1]<<","<<f.pos[0]<<","<<f.pos[1]<<","<<f.pos[2]<<","<<frameGap<<"\n";
    }
    check(f.steps==frames*substeps && f.cfg.usb && !f.cfg.god && f.mass==.750,"flight settings");
    check(poses.good()&&metrics.good(),"file write");
    std::cout<<std::setprecision(4)<<"PASS "<<frames<<" frames, "<<f.steps<<" ticks, "<<travel<<" m, peak "<<peak
        <<" m/s, bank "<<angle<<" deg, height "<<low<<" to "<<high<<" m, max rotation stick "<<maxCmd<<"\n"
        <<"Minimum hull clearance "<<minGap<<" m at frame "<<closest<<"; no contacts or warnings. Camera tilt "<<f.tilt()<<" degrees.\n"
        <<"Same inputs versus Precision: "<<shared*Tick<<" s of common free flight, final separation "<<divergence<<" m.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
