// Corvid Point 02a proof pilot, isolated from the 01c reference corvid.cpp.
// Build in a scratch directory. The .cpp's own directory provides the new
// FlightCore.h, PilotTune.h and TuneRates.h. The /I directory provides the
// matching ScanCollision.inl and RadioCalibration.h.
// cl /std:c++17 /EHsc /O2 /fp:precise /utf-8 /I Source/RedLineFPV next/tune_flights.cpp
// tune_flights.exe corvid.tri classic classic.csv reference-01c.csv
// tune_flights.exe corvid.tri snap snap.csv
// Each CSV preserves the 01c schema. Generate the reference against this exact
// mesh with the same compiler and flags. CSV comparison includes every tick.
// Each line begins on its real USB launch point, motors stopped. The proof
// controller generates simulated sticks, never directly changing flight state.
#include "FlightCore.h"
#include "TuneRates.h"
#include <filesystem>
#include "RadioCalibration.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <limits>
#include <random>
using namespace rl;
using namespace rl::scan_detail;

namespace {
double len(const Vec3& p){return std::sqrt(dot(p,p));}
Vec3 add(Vec3 p,const Vec3& q){for(int i=0;i<3;++i)p[i]+=q[i];return p;}
Vec3 local(const Vec4& q,const Vec3& p){
    Vec3 axis{-q[0],-q[1],-q[2]};
    auto v=mul(cross(axis,p),2.);
    return add(p,add(mul(v,q[3]),cross(axis,v)));
}
struct Target {Vec3 p{},v{},a{};};
struct Key {Vec3 p; double time,width;};
struct Route {
    std::vector<Key> keys;
    double split=-1.;
    size_t pickup=0;
    void point(Vec3 p,double speed=1.,double width=0.) {
        double t=keys.empty()?0.:keys.back().time+len(diff(p,keys.back().p))/speed;
        keys.push_back({p,t,width});
    }
    Target aim(double t)const {
        // Integrate smoothed changes of velocity. The target is used for
        // stick calculations only. No target pose is sent to the solver.
        // The expert briefly flies an open-loop acro sequence. Its return
        // has a separate reference, without a reset of any solver state.
        const size_t begin=pickup&&t>=keys[pickup].time?pickup:0;
        Target r; r.p=keys[begin].p;
        Vec3 prev{};
        for(size_t i=begin;i<keys.size();++i){
            const auto& k=keys[i];
            const Vec3 next=i+1<keys.size()?mul(diff(keys[i+1].p,k.p),1./(keys[i+1].time-k.time)):Vec3{};
            const auto dv=diff(next,prev);prev=next;
            double x=t-k.time, h=k.width;
            if(x < -h)continue;
            double p=x,v=1,a=0;
            if(x<h){
                double u=.5*(1+x/h);
                p=h*u*u*u*(2.-u);
                v=u*u*(3.-2*u);
                a=3.*u*(1.-u)/h;
            }
            r.p=add(r.p,mul(dv,p));r.v=add(r.v,mul(dv,v));r.a=add(r.a,mul(dv,a));
        }
        return r;
    }
};
enum class Line {Signature, Easy, Expert};
Route makeRoute(Line line){
    Route p;
    if(line!=Line::Easy){
        const bool expert=line==Line::Expert;
        p.point({-40,StandardRadius+.015,0},1,.4);
        p.point({-40,3,0},2.4,.42);
        p.keys.push_back({{-40,3,0},p.keys.back().time+1.,1.});
        p.point({-6,4.-6*29./90,0},expert?19.04:13.32,.42);
        p.point({expert?70.:79.,4.+(expert?70.:79.)*29./90,0},expert?20:14,1.05);
        if(expert){
            p.point({103,4.+103*29./90,0},10.,.75);
            p.point({121,42,0},10.,.83);
            p.point({121,72,0},10.,1.4);
            p.point({153,72,0},12.,.50);
            p.split=p.keys.back().time-11./12.;
            p.pickup=p.keys.size();
            p.keys.push_back({{151.43,66.72,.58},p.split+1.2,0.});
            p.point({149.7,61.5,1.08},4.52,.93);
            p.point({142,57,-18},13.,1.28);
            p.point({104,49,-34},16.,1.2);
            p.point({-25,7,-30},19.,1.2);
            p.point({-47,4,-13},14.,1.2);
            p.point({-40,3,0},11.,.88);
            p.point({-6,4.-6*29./90,0},13.32,.42);
            p.point({14,4.+14*29./90,0},14.,1.0);
            return p;
        }
        p.point({94,4.+94*29./90,0},6.25,.90);
        p.point({115,21,0},6.9,.82);
        p.point({130,21,0},6,0.6);
    }else{
        p.point({-30,StandardRadius+.015,10},1,.55);
        p.point({-30,6,10},3.7,.55);
        p.keys.push_back({{-30,6,10},p.keys.back().time+1.,1.});
        p.point({5,7.4,10},10,.72);
        p.point({70,10,8},10,.80);
        p.point({84,10,30},10,.89);
        p.point({105,6,30},10,.9);
        p.point({105,6,20},10,.75);
        p.point({120,20,0},10,.83);
        p.point({130,21,0},8,.55);
    }
    p.point({136,21,0},6.3,.83);
    p.point({161,1.15,0},8.5,1.);
    p.point({165,.5,0},2.8,.80);
    return p;
}
enum class Profile { Classic, Snap };
Flight initialize(const Route& route,Profile profile){
    Config c; c.frame=1;c.profile=2;c.usb=c.refined=c.planted=c.punch=true;
    c.god=c.assist=c.sag=false;c.tilt=10;c.mass=750;
    if(profile==Profile::Snap){
        c.tuning=tune::Tune::snap(1);
        c.sag=true;
    }
    Flight f; f.reset(c,route.keys.front().p,-90.*DegreesToRadians,0.);
    const bool snap=profile==Profile::Snap;
    if(f.activePower()!=int(snap)||f.customRates()!=snap||f.customFeel()!=snap||f.cfg.sag!=snap)
        throw std::runtime_error("Unexpected active profile after reset");
    return f;
}
// Same angular objectives as 01c. The reference path keeps the original
// rateStick inversion and throttle arithmetic. Snap's extra power is mapped
// back to the requested force using the current battery voltage estimate.
double commandRate(const Flight& f,int axis,double radians){
    if(f.cfg.tuning.legacy)return rateStick(radians,axis==2);
    return tune::inverse(f.cfg.tuning.rates,axis,radians/DegreesToRadians);
}
double commandForce(const Flight& f,double perMotor){
    if(f.cfg.tuning.legacy)return motorCommand(perMotor,f.thrustCurve());
    return motorCommand(perMotor/(f.voltageFraction*f.voltageFraction),f.thrustCurve());
}
double splitThrottle(const Flight& f,double original){
    if(f.cfg.tuning.legacy)return original;
    return commandForce(f,motorThrust(original,detail::PunchPulls));
}
Sticks fly(const Route& route,const Flight& f,double t){
    if(t<.05)return {};
    if(route.split>0&&t>=route.split&&t<route.split+1.2){
        double dt=t-route.split;
        const double halfturn=180.*DegreesToRadians/.5;
        if(dt<.5)return {commandRate(f,0,halfturn),0,0,splitThrottle(f,.16)};
        if(dt<.60)return {0,0,0,splitThrottle(f,.06)};
        if(dt<1.1)return {0,commandRate(f,1,-halfturn),0,splitThrottle(f,dt<.74?.10:dt<1.01?.77:.35)};
        return {0,0,0,splitThrottle(f,.35)};
    }
    auto target=route.aim(t);
    const auto [x,y,z,w]=f.q;
    const Vec3 up{2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)};
    const double speed=len(f.vel),drag=flightDrag(speed,driveLevel(f.motors,f.thrustCurve()));
    Vec3 trim=add(mul(f.vel,drag),mul(up,dot(f.vel,up)*(.15+.018*speed-drag)));
    auto a=add(mul(diff(target.p,f.pos),19.),mul(diff(target.v,f.vel),7.2));
    a=add(a,mul(trim,1./f.mass));a[1]+=Gravity;
    const Vec3 b=local(f.q,add(a,route.aim(t+.09).a));
    const auto sight=route.aim(t+.18).v;
    const Vec3 nose=local(f.q,{sight[0],0,sight[2]});
    double az=std::hypot(sight[0],sight[2])>.3?std::atan2(nose[0],-nose[2]):0.;
    const double thrust=f.mass*(a[1]+route.aim(t+.025).a[1])/std::max(.42,up[1]);
    return {commandRate(f,0,12*std::atan2(b[0],b[1])),commandRate(f,1,-12*std::atan2(b[2],b[1])),
            commandRate(f,2,4.5*az),commandForce(f,thrust*.25)};
}
struct Meter {
    double gap=1.e9;
    Vec3 at{};
    int count=0;
    void addSample(double margin,Vec3 p){
        ++count;
        if(margin<gap){gap=margin;at=p;}
    }
};
// Minimum distance to the finite centre segment. Its closest feature can be
// one of the endpoints, any triangle edge, or an interior face intersection.
double segmentGap(const Triangle& tri,Vec3 a,Vec3 b){
    Vec3 d=diff(b,a);
    const double length=len(d);
    d=mul(d,1./length);
    Vec3 face=cross(diff(tri.b,tri.a),diff(tri.c,tri.a));
    double gap=std::min(len(separation(tri,a,face)),len(separation(tri,b,face)));
    const double den=dot(face,d);
    if(den!=0.){
        const double s=dot(diff(tri.a,a),face)/den;
        if(s>=0.&&s<=length)gap=std::min(gap,len(separation(tri,add(a,mul(d,s)),face)));
    }
    auto edge=[&](Vec3 v,Vec3 w){
        Vec3 r=diff(v,a),e=diff(w,v);
        auto across=[&](Vec3 p){return diff(p,mul(d,dot(p,d)));};
        Vec3 t=across(e);
        const double u=norm2(t)>1.e-24?std::clamp(-dot(across(r),t)/norm2(t),0.,1.):0.;
        Vec3 p=add(r,mul(e,u));
        if(dot(p,d)>=0.&&dot(p,d)<=length)gap=std::min(gap,len(across(p)));
    };
    edge(tri.a,tri.b);edge(tri.b,tri.c);edge(tri.c,tri.a);
    return gap;
}
// Clip a triangle against two pairs of planes. For a width test, for example,
// retain only its area inside the aperture depth and required height. The
// nearest remaining point on either side is the actual constraining geometry.
struct Reveal {
    double neg=1.e9,pos=1.e9;
    void measure(Vec3 a,Vec3 b,Vec3 c,int depth,int axis,int other,Vec3 half){
        Vec3 src[8]{a,b,c},dst[8];
        int n=3;
        for(int k:{depth,other}){
            // Exclude coplanar faces of the adjacent reveals, to 0.01 mm.
            double limit=half[k]-(k==other?.00001:0.);
            if(std::min({a[k],b[k],c[k]})>limit||std::max({a[k],b[k],c[k]})< -limit)return;
            for(int s:{-1,1}){
                int count=0;
                for(int i=0;i<n;++i){
                    Vec3 v=src[(i+n-1)%n],w=src[i];
                    double p=s*v[k]-limit,q=s*w[k]-limit;
                    if((p<=0.)!=(q<=0.))dst[count++]=add(v,mul(diff(w,v),p/(p-q)));
                    if(q<=0.)dst[count++]=w;
                }
                if(!count)return;
                n=count;
                std::copy_n(dst,n,src);
            }
        }
        double lo=src[0][axis],hi=lo;
        for(int i=1;i<n;++i){lo=std::min(lo,src[i][axis]);hi=std::max(hi,src[i][axis]);}
        if(lo<=0.)neg=std::min(neg,std::max(0.,-hi));
        if(hi>=0.)pos=std::min(pos,std::max(0.,lo));
    }
};
// Cover every point of a rectangular passage, through the whole depth, including
// the four edges and corners. A projected interval gap on a unit axis is a
// lower bound on Euclidean distance. For the incline use the unit normal to the
// grade as the vertical axis. Each triangle can use its own separating axis.
// A negative bound is inconclusive and fails the check, never a false pass.
bool sweep(const char* name,Vec3 center,Vec3 half,int depth,bool inclined=false){
    const double slope=inclined?29./90.:0.;
    const Vec3 scales{1.,std::hypot(1.,slope),1.};
    const Vec3 design=half;
    const bool checkSize=inclined||(depth==1&&center[0]<90.);
    const int u=inclined?2:0,v=inclined?1:2;
    Reveal spanU,spanV;
    Vec3 along{};along[depth]=half[depth];along[1]+=slope*along[0];
    const Vec3 start=diff(center,along),end=add(center,along);
    constexpr double inset=.050;
    auto localPoint=[&](Vec3 p){
        p=diff(p,center);
        p[1]=(p[1]-p[0]*slope)/scales[1];
        return p;
    };
    for(int k=0;k<3;k++){
        // Input height is already normal to the incline.
        if(k!=depth)half[k]-=StandardRadius+inset;
        if(half[k]<=0.) throw std::runtime_error("Invalid aperture");
    }
    double clear=1e9,mid=1e9,actual=1e9;
    Index face=0;
    for(const auto& tri:world.tris){
        Vec3 a=localPoint(tri.a),b=localPoint(tri.b),c=localPoint(tri.c);
        if(checkSize){
            spanU.measure(a,b,c,depth,u,v,design);
            spanV.measure(a,b,c,depth,v,u,design);
        }
        double prism=0.,axis=0.;
        for(int k=0;k<3;k++){
            const double side=std::max(std::min({a[k],b[k],c[k]}),-std::max({a[k],b[k],c[k]}));
            prism=std::max(prism,side-half[k]);
            axis=std::max(axis,side-(k==depth?half[k]:0.));
        }
        // Long oblique faces such as the apron and sloping roof can span the
        // aperture on all three local axes. Also project along their normal.
        if(prism<StandardRadius+inset||axis<mid+StandardRadius){
            auto project=[&](const Vec3& normal){
                if(norm2(normal)<1.e-20)return;
                const Vec3 unit=mul(normal,1./len(normal));
                const double x=dot(diff(tri.a,center),unit),y=dot(diff(tri.b,center),unit),z=dot(diff(tri.c,center),unit);
                const double distance=std::max(std::min({x,y,z}),-std::max({x,y,z}));
                const Vec3 width{std::abs(unit[0]+unit[1]*slope)*half[0],
                                 std::abs(unit[1])*scales[1]*half[1],
                                 std::abs(unit[2])*half[2]};
                prism=std::max(prism,distance-width[0]-width[1]-width[2]);
                axis=std::max(axis,distance-width[depth]);
            };
            project(cross(diff(tri.b,tri.a),diff(tri.c,tri.a)));
            if(prism<StandardRadius+inset)
                for(auto d:{diff(tri.b,tri.a),diff(tri.c,tri.a),diff(tri.b,tri.c)})
                    for(auto e:{Vec3{1,slope,0},Vec3{0,1,0},Vec3{0,0,1}})project(cross(d,e));
        }
        mid=std::min(mid,axis-StandardRadius);
        if(axis<actual)actual=std::min(actual,segmentGap(tri,start,end));
        if(prism-StandardRadius<clear){clear=prism-StandardRadius;face=tri.source;}
    }
    auto wide=[](Reveal r,double h){return std::min(r.neg,r.pos)>=h-.0001&&std::max(r.neg,r.pos)<1.e9;};
    const bool fit=!checkSize||(wide(spanU,design[u])&&wide(spanV,design[v]));
    const bool pass=fit&&clear>=inset-1e-4;
    std::cout<<(pass?"PASS ":"FAIL ")<<name<<": measured centre hull gap "<<actual-StandardRadius
             <<" m. Projection bound "<<mid<<" m. Whole prism hull lower bound "<<clear
             <<" m (triangle "<<face<<").\n";
    if(checkSize)std::cout<<"  Measured "<<(inclined?"Z x normal":"X x Z")<<" clear spans "
        <<spanU.neg+spanU.pos<<" x "<<spanV.neg+spanV.pos<<" m, sides -/+ "<<spanU.neg<<"/"<<spanU.pos
        <<" and "<<spanV.neg<<"/"<<spanV.pos<<" m. Required "<<2*design[u]<<" x "<<2*design[v]<<" m.\n";
    return pass;
}
bool openings(){
    std::cout<<"Continuous aperture sweeps. Hull radius "<<StandardRadius
             <<" m. Test centres stay one hull radius + 50 mm inside each nominal edge. Tolerance 0.1 mm.\n";
    bool ok=sweep("Transfer west",{-12,2.5,0},{.65,2.5,2},0);
    ok&=sweep("East junction",{-1,4-29./90,0},{1.40,1.30,1.50},0,true);
    ok&=sweep("Gallery mouth through gallery", {45,18.5,0},{45,1.3,1.5},0,true);
    ok&=sweep("Boiler ingress",{90.2,33.+.2*29./90,0},{.72,1.3,1.5},0,true);
    for(double h:{17.,38.,62.}){
        std::string title="Gallery hatch "+std::to_string(int(h));
        ok&=sweep(title.c_str(),{h,4.+h*29./90+1.65,0},{1.5,1.05,1.2},1);
    }
    ok&=sweep("Rail door",{105,6,19.5},{5,6,1.25},2);
    ok&=sweep("East gable",{129.6,21,0},{1.2,3,4},0);
    ok&=sweep("Clerestory",{129.6,44.5,0},{1.2,2.5,3},0);
    ok&=sweep("Roof",{121,48,0},{3,1.5,3},1);
    return ok;
}
void xyz(std::ostream& out,const Vec3& p){out<<p[0]<<','<<p[1]<<','<<p[2];}
// The controller asks for calibrated inputs. Invert the deadband first,
// then disturb the raw channels. Match FRotorRadio::Read's calibration and
// channel order. Keep each raw event in the CSV for independent game replay.
struct VirtualRadio {
    RedLineRadio::Axes map{{{0,-1,1,-1},{1,0,1,-1},{2,0,1,-1},{3,0,1,-1}}};
    RedLineRadio::Positions raw{};
    std::mt19937 random;
    int next=0,events=0,deltaMin=5,deltaMax=0;
    double excursion=0;
    unsigned seed;
    explicit VirtualRadio(unsigned s):random(s),seed(s){
        if(!RedLineRadio::Valid(map))throw std::runtime_error("Invalid radio calibration");
    }
    static double rawSigned(double x){
        return x==0.?0.:std::copysign(.012+.988*std::abs(x),x);
    }
    Sticks send(int tick,Sticks request){
        raw={request.throttle*2.-1.,rawSigned(request.roll),rawSigned(request.pitch),rawSigned(request.yaw)};
        if(seed&&tick>0)for(int ch=0;ch<4;++ch){
            const double ideal=raw[ch];
            raw[ch]=std::clamp(ideal+.03*(2.*random()/random.max()-1.),-1.,1.);
            excursion=std::max(excursion,std::abs(raw[ch]-ideal));
        }
        const int period=seed?3+int(random()%3):4;
        next=tick+period; ++events;
        deltaMin=std::min(deltaMin,period);deltaMax=std::max(deltaMax,period);
        auto channel=[&](int i){return RedLineRadio::Signed(map[i],raw[map[i].Index]);};
        return {channel(1),channel(2),channel(3),RedLineRadio::Throttle(map[0],raw[map[0].Index])};
    }
};
// Angular velocities are measured from the rigid body's state, independently
// of setpoint filtering. Axis order is solver pitch, yaw, roll. Use absolute
// magnitudes and report the tick where each separate maximum occurred.
struct RatePeaks {
    Vec3 dps{};
    std::array<int,3> tick{};
    double minVoltage=1.;
    void update(const Flight& f,int step){
        constexpr int body[3]={2,0,1};
        for(int j=0;j<3;++j){
            const double speed=std::abs(f.omega[body[j]])/DegreesToRadians;
            if(!std::isfinite(speed))throw std::runtime_error("Nonfinite angular rate");
            if(speed>dps[j]){dps[j]=speed;tick[j]=step;}
        }
        minVoltage=std::min(minVoltage,f.voltageFraction);
    }
    void report(const std::string& name)const{
        std::cout<<"  "<<name<<" peak actual body rates (deg/s, absolute) roll "<<dps[0]
                 <<" at tick "<<tick[0]<<", pitch "<<dps[1]<<" at tick "<<tick[1]
                 <<", yaw "<<dps[2]<<" at tick "<<tick[2]<<". Minimum voltage fraction "
                 <<minVoltage<<".\n";
    }
};
bool test(Line line,int repeat,std::ofstream& csv,Profile profile){
    bool easy=line==Line::Easy,expert=line==Line::Expert;
    auto route=makeRoute(line);
    auto f=initialize(route,profile);
    RatePeaks rates;
    std::string name=easy?"easy":expert?"expert":"signature";
    if(repeat)name+=std::to_string(repeat);
    VirtualRadio radio(repeat?6100+int(line)*10+repeat:0);
    std::cout<<name<<" initialized (";xyz(std::cout,f.pos);
    std::cout<<"), power "<<f.activePower()<<", smoothing "<<f.smoothingHz()<<" Hz, sag "<<f.cfg.sag<<".\n";
    const double stop=route.keys.back().time+1.3;
    const auto ticks=int((stop+(expert?0.:1.))/Tick);
    std::vector<Solid> none;
    std::vector<Meter> m(12);
    Sticks control{};
    const std::vector<Vec3> waypoints=easy?
        std::vector<Vec3>{{-30,6,10},{5,7.4,10},{70,10,8},{84,10,30},{105,6,30},{105,6,20},{120,20,0},{130,21,0}}:
        expert?std::vector<Vec3>{{-40,3,0},{0,4,0},{90,33,0},{100,4+100*29./90,0},{121,48,0},{142,72,0},{-47,4,-13}}:
        std::vector<Vec3>{{-40,3,0},{0,4,0},{90,33,0},{92,33,0},{115,21,0},{130,21,0}};
    std::vector<double> miss(waypoints.size(),1e9);
    double gateSpeed=0.;
    double entry=-1,under=-1,roof=-1,back=-1,inverted=-1,noseDown=-1,level=-1;
    double peak=0,axisError=0,travel=0,minToLanding=1e9;
    bool cleared=false,touched=false,inside=true;
    const char* labels[]={"approach","transfer","gallery","boiler","gable","outbound","rail","transfer bypass","roof","split-S","return","re-entry"};
    for(int i=0;i<=ticks;++i){
        const auto [x,y,z]=f.pos;
        rates.update(f,i);
        if(!std::isfinite(x+y+z+len(f.vel)))throw std::runtime_error("nonfinite flight");
        Nearest n{1e30,0xffffffffu};world.visit(0,f.pos,n);
        double gap=std::sqrt(n.distance2)-f.radius;
        double t=i*Tick;
        const auto v=len(f.vel);
        peak=std::max(peak,v);
        const bool pad=std::abs(x-165)<=5&&std::abs(z)<=5;
        int seg=0;
        if(expert&&inverted>0&&back<0&&x>=0&&x<1&&std::abs(z)<1&&f.vel[0]>0)back=t;
        if(expert&&inverted>0&&x>=-12&&x<20&&std::abs(z)<1&&f.vel[0]>0)seg=11;
        else if(expert&&t>route.split+1.3)seg=10;
        else if(expert&&y>52)seg=9;
        else if(expert&&y>43)seg=8;
        else if(x>131)seg=5;
        else if(x>=129)seg=4;
        else if(easy)seg=(x>=95&&z<24)?(z>16?6:3):(x>=-16&&x<5?7:0);
        else seg=x>=90?3:x>=0?2:x>=-12.5?1:0;
        if(seg==2)axisError=std::max(axisError,std::hypot(y-(4+x*29/90.),z));
        const bool launch=t<1.&&std::abs(x-route.keys[0].p[0])<1&&y<.5;
        if(!(pad&&y<1.)&&!launch)m[seg].addSample(gap,f.pos);
        if(pad&&y<1.) minToLanding=std::min(minToLanding,gap);
        if(gap<=.0002&&!launch&&!(pad&&y<1.))touched=true;
        // Same finite-position outside test as 01c PracticeZone.h. Including
        // that header from the old game would also pull in its old FlightCore.h.
        if(y<Ground-.01||y>400.*.3048||std::hypot(x-72.5,z)>142.5)inside=false;
        if(x>130.5&&std::abs(z)<4&&std::abs(y-21)<3)cleared=true;
        for(size_t k=0;k<miss.size();++k)miss[k]=std::min(miss[k],len(diff(f.pos,waypoints[k])));
        if(entry<0&&x>=0){entry=t;gateSpeed=v;}
        if(expert){
            if(under<0&&x>=100&&y<39.38)under=t;
            if(roof<0&&y>=48&&x>118&&x<124&&std::abs(z)<3)roof=t;
            const auto [qx,qy,qz,qw]=f.q;
            double upY=1-2*(qx*qx+qz*qz),foreY=2*(qw*qx-qy*qz);
            if(t>=route.split&&inverted<0&&upY<-.9)inverted=t;
            if(inverted>0&&noseDown<0&&foreY<-.9)noseDown=t;
            if(noseDown>0&&level<0&&upY>.9&&-2*(qx*qz+qw*qy)<-.85)level=t;
        }
        const bool event=i==radio.next&&i<ticks&&!f.crash&&!f.impacts;
        if(event)control=radio.send(i,t<stop?fly(route,f,t):Sticks{});
        if(csv.is_open()){
            csv<<name<<','<<i<<','<<t<<',';xyz(csv,f.pos);csv<<',';xyz(csv,f.vel);
            for(double q:f.q)csv<<','<<q;
            csv<<','<<control.roll<<','<<control.pitch<<','<<control.yaw<<','<<control.throttle
               <<','<<gap<<','<<n.source<<','<<f.crash<<','<<f.impacts;
            for(int ch=0;ch<4;++ch)csv<<','<<radio.raw[ch];
            csv<<','<<int(event)<<'\n';
        }
        if(i==ticks||f.crash||f.impacts)break;
        auto prev=f.pos;
        f.step(control,none);
        travel+=len(diff(f.pos,prev));
    }
    bool pass=inside&&entry>=0&&entry<10&&!touched&&!f.crash&&!f.impacts&&f.steps==std::uint64_t(ticks);
    if(expert){
        std::cout<<"  Under crane "<<under<<" s, through roof "<<roof<<" s. Roll starts "<<route.split
                 <<" s, inverted "<<inverted<<" s, nose down "<<noseDown<<" s, upright reversed "<<level
                 <<" s, back through mouth "<<back<<" s. Negative timestamp means not achieved.\n";
        pass=pass&&under>entry&&roof>under&&inverted>roof&&noseDown>inverted&&level>noseDown&&back>level&&f.pos[0]>0&&f.pos[0]<20;
    }else pass=pass&&cleared
        && m[4].count&&m[4].gap>=2. && (easy?m[6].count>0:(m[2].count&&m[2].gap>=1.))
        && (!easy||(m[7].count&&m[7].gap>=3.))
        && minToLanding<.002 && std::abs(f.pos[0]-165)<5&&std::abs(f.pos[2])<5&&f.pos[1]<.35&&len(f.vel)<.2;
    for(size_t j=0;j<m.size();++j)if(m[j].count){
        std::cout<<"  "<<labels[j]<<" gap "<<m[j].gap<<" m at ";xyz(std::cout,m[j].at);std::cout<<'\n';
        pass=pass&&m[j].gap>.03;
    }
    std::cout<<"  From stationary USB launch to x=0 "<<entry<<" s, speed "<<gateSpeed<<" m/s. Within boundary "<<inside<<".\n";
    std::cout<<"  Virtual radio events "<<radio.events<<", interval "<<radio.deltaMin<<".."<<radio.deltaMax
             <<" ticks, seed "<<radio.seed<<", peak raw perturbation "<<radio.excursion<<".\n";
    if(!expert)std::cout<<"  Pad B final metre min gap "<<minToLanding<<" m (intentional touchdown).\n";
    for(size_t k=0;k<miss.size();++k){
        std::cout<<"  waypoint ";xyz(std::cout,waypoints[k]);std::cout<<" miss "<<miss[k]<<" m\n";
    }
    rates.report(name);
    std::cout<<(pass?"PASS ":"FAIL ")<<name<<" steps "<<f.steps<<" peak "<<peak<<" m/s travel "<<travel
             <<" m axis error "<<axisError<<" m contacts outside launch/landing "<<touched<<" impacts "<<f.impacts
             <<" crash "<<f.crash<<" final ";xyz(std::cout,f.pos);std::cout<<" speed "<<len(f.vel)<<"\n";
    return pass;
}
bool sameTrace(const char* candidate,const char* reference){
    std::ifstream current(candidate,std::ios::binary),previous(reference,std::ios::binary);
    if(!current||!previous)throw std::runtime_error("Cannot open reference or output");
    std::string actual,expected;
    std::size_t rows=0;
    for(;;){
        const bool have=bool(std::getline(current,actual)),had=bool(std::getline(previous,expected));
        if(current.bad()||previous.bad())throw std::runtime_error("Trace comparison read error");
        if(have!=had||actual!=expected||current.eof()!=previous.eof()){
            std::cout<<"FAIL first Classic trace difference, CSV line "<<rows+1<<".\n";
            return false;
        }
        if(!have)break;
        ++rows;
    }
    std::cout<<"PASS Classic CSV byte-for-byte comparison including header and all "<<rows-1<<" ticks.\n";
    return true;
}
}
int main(int argc,char** argv){
    try{
        if(argc<3||argc>5)throw std::runtime_error("Usage: tune_flights.exe corvid.tri classic|snap [output.csv [reference-01c.csv]]");
        const std::string mode=argv[2];
        if(mode!="classic"&&mode!="snap")throw std::runtime_error("Choose classic or snap");
        const Profile profile=mode=="snap"?Profile::Snap:Profile::Classic;
        if(argc==5&&(profile!=Profile::Classic||!std::filesystem::is_regular_file(argv[4])))
            throw std::runtime_error("Reference comparison needs Classic and an existing file");
        if(argc>=4&&std::filesystem::exists(argv[3])&&
           (std::filesystem::equivalent(argv[1],argv[3])||(argc==5&&std::filesystem::equivalent(argv[3],argv[4]))))
            throw std::runtime_error("Output must differ from source files");
        std::ifstream mesh(argv[1],std::ios::binary|std::ios::ate);
        const std::streamoff bytes=mesh.tellg();
        if(bytes<=0||bytes%36)throw std::runtime_error("Invalid mesh");
        std::vector<float> data(static_cast<size_t>(bytes)/4);
        if(!mesh.seekg(0).read(reinterpret_cast<char*>(data.data()),bytes)||!loadScan(data.data(),data.size()))
            throw std::runtime_error("Cannot load mesh");
        std::ofstream csv;
        if(argc>=4){
            csv.open(argv[3]);if(!csv)throw std::runtime_error("Cannot open CSV");
            csv<<std::setprecision(17)<<"line,tick,s,x,y,z,vx,vy,vz,qx,qy,qz,qw,roll,pitch,yaw,throttle,hull_gap,triangle,crash,impacts,raw0,raw1,raw2,raw3,event\n";
        }
        std::cout<<std::fixed<<std::setprecision(5)<<world.tris.size()<<" triangles. Scripted stick, not human. 480 Hz, 750 g, USB mode, God off.\n"
            <<(profile==Profile::Snap?"RedLine Snap / Race, power sag on.\n":"V5.1 Classic / Freestyle, power sag off.\n")
            <<"Nominal 120 Hz. Runs 1 and 2 use seeded MT19937 uniform +/-0.03 raw radio noise (axes -1..1, throttle output 0..1) and 3..5 ticks per sample.\n";
        int passed=0;
        for(int repeat=0;repeat<3;++repeat)
            for(auto line:{Line::Signature,Line::Easy,Line::Expert})passed+=int(test(line,repeat,csv,profile));
        if(csv.is_open()){csv.close();if(!csv)throw std::runtime_error("CSV write failed");}
        const bool clear=openings();
        bool verified=true;
        if(argc==5)verified=sameTrace(argv[3],argv[4]);
        else if(profile==Profile::Classic)std::cout<<"Classic reference CSV not supplied. Exact reproduction unverified.\n";
        std::cout<<mode<<" completed "<<passed<<"/9 routes. Aperture sweeps "<<(clear?"PASS":"FAIL")<<".\n";
        return passed==9&&clear&&verified?0:1;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
