// Reuse the proof radio and closed-loop stick pilot without altering the game.
#define main proof_main
#include "tune_flights.cpp"
#undef main
struct LinePlan{
    Route r;
    double yaw,loop=-1.;
    bool land=false;
    void start(double x,double z,double angle,double h){
        yaw=(x==60?95.:x==180?-135.:0.)*DegreesToRadians;
        r.point({x,StandardRadius+.015,z},1,.40);r.point({x,h,z},3.2,.65);
        r.keys.push_back({{x,h,z},r.keys.back().time+.85,.55});
    }
    void stage(Vec3 p,double speed=11.,double spread=.98){r.point(p,speed,spread);}
    void circle(double x,double z,double y,double radius,double a,double delta,int n,double drop,double speed){
        for(int k=1;k<=n;++k){
            double phase=a+delta*k/n;
            stage({x+radius*cos(phase),y-drop*k/n,z+radius*sin(phase)},speed,.90);
        }
    }
    void down(){stage({60,.44,-45},2.1,.91);land=true;}
};
LinePlan design(std::string name){
    LinePlan t;const double pi=3.141592653589793;
    if(name=="yard"){
        t.start(60,-45,0,5);
        for(auto p:std::vector<Vec3>{{39,5,-45},{30,3,-61},{30,5,-77},{47,9,-94},{49,13,-121},{49,12,-138},{66,11,-145},{81,9,-135},{90,8,-120}})t.stage(p);
        t.circle(110,-120,11.5,20,pi,-4.5*pi,36,0.,10.);
        for(auto p:std::vector<Vec3>{{94,8,-96},{98,7,-89},{126,7,-89},{131,11,-49},{91,9,-45},{64,3,-45}})t.stage(p);
        t.down();
    }else if(name=="yardSky"){
        t.start(60,-45,0,6);
        t.stage({60,60,-45},14,1.7);
        t.r.keys.push_back({{60,60,-45},t.r.keys.back().time+1.7,.82});
        t.stage({40,60,-127},13,1.18);
        t.stage({75,60,-158},12,1.16);
        t.stage({150,60,-158},12,1.05);
        t.stage({170,60,-83},12,1.16);
        t.stage({120,60,-59},14,1.12);
    }else if(name=="yardHigh"){
        t.start(60,-45,0,8);
        for(auto p:std::vector<Vec3>{{80,43,-45},{110,61,0},{142,63,-6},{172,40,-87},{171,17,-164},{144,15,-178},{102,15,-180},{87,15,-201},{53,16,-193},{0,15,-194},{-26,16,-178},{-20,21,-128},{10,20,-89},{31,9,-68},{53,5,-45}})t.stage(p,14,1.25);
        t.down();
    }else if(name=="tower"){
        t.start(180,120,-1.03,9);
        t.stage({174,49,123},13,1.1);t.stage({187,96,119},14,1.34);
        t.stage({217,102,90},11,1.25);
        t.circle(230,90,102,13,pi,-4*pi,32,91,9.7);
        t.stage({210,5,90},8.8,.89);t.stage({191,4.5,90},10,.74);t.stage({162,6,90},13);
    }else if(name=="towerLoop"){
        t.start(180,120,-1.03,4.5);
        t.stage({196.25,4.5,106.95},8);t.stage({208,4.5,101},8);
        t.stage({219,12,94},8,.76);t.stage({230,17,90},8.5,.53);
        t.loop=t.r.keys.back().time-.28;
        t.stage({241,22,86},8.5,.53);
        t.r.pickup=t.r.keys.size();
        t.r.keys.push_back({{228,21,91},t.loop+2.,0.});
        t.stage({232,31,90},7,1.1);t.stage({230,104,90},15.,1.32);
        t.stage({192,104,90},13.);
    }else{
        t.start(150,40,-.65,8);
        for(auto p:std::vector<Vec3>{{163,10,2},{173,9,-49},{187,9,-49},{199,10,-55},{211,9,-49},{235,10,-49},{247,10,-21},{199,15,11},{131,10,22},{131,8,54},{149,8,58},{187,8,58},{230,28,37}})t.stage(p,11,1.);
        t.circle(230,90,28,53,-pi/2.,2*pi,22, -74.,15.);
        t.stage({230,101,77},11,1.12);t.stage({230,91,90},9,1.17);
        t.stage({230,18,90},11,1.7);t.stage({218,6,90},8,.97);
        for(auto p:std::vector<Vec3>{{190,4.5,90},{160,6,90},{120,18,57.5},{14,18,57.5},{2,14,38},{17,10,29},{133,9,30},{150,4,40}})t.stage(p,12,1.14);
    }
    return t;
}
int main(int argc,char**argv){
    if(argc<3)return 2;
    std::ifstream mesh(argv[1],std::ios::binary|std::ios::ate);
    auto bytes=mesh.tellg();if(bytes<=0)return 3;
    std::vector<float> data(size_t(bytes)/4);
    if(!mesh.seekg(0).read(reinterpret_cast<char*>(data.data()),bytes)||!loadScan(data.data(),data.size()))return 4;
    std::ofstream csv(argv[2]);
    if(!csv)return 5;
    csv<<std::setprecision(17)<<"line,tick,s,x,y,z,vx,vy,vz,qx,qy,qz,qw,roll,pitch,yaw,throttle,hull_gap,triangle,crash,impacts,raw0,raw1,raw2,raw3,event\n";
    std::cout<<std::fixed<<std::setprecision(4)<<"Scripted stick, not human. RedLine Snap 750 g Race 6S, sag on, God off. USB mode from idle at each marked pad. 480 Hz, virtual radio sampled 120 Hz.\n";
    int fail=0;
    for(std::string name:{"yard","yardHigh","yardSky","tower","towerLoop","north"}){
        if(argc>3&&name!=argv[3])continue;
        const auto t=design(name);
        auto f=initialize(t.r,Profile::Snap);f.reset(f.cfg,t.r.keys.front().p,t.yaw,0.);
        VirtualRadio radio(0);Sticks control{};
        const double stop=t.r.keys.back().time+1.1;
        const int ticks=int((stop+(t.land?1.:0.))/Tick);
        Meter m,whole;RatePeaks rates;
        bool inside=true,flip=false;
        double peak=0,travel=0,err=0;
        for(int i=0;i<=ticks;++i){
            const auto [x,y,z]=f.pos;
            const double time=Tick*i;
            if(y<Ground-.01||y>121.92||hypot(x-90,z+20)>260)inside=false;
            peak=std::max(peak,len(f.vel));rates.update(f,i);
            Nearest n{1e30,0xffffffffu};world.visit(0,f.pos,n);
            double gap=sqrt(n.distance2)-f.radius;
            whole.addSample(gap,f.pos);
            if((time>2.||y>=1.)&&!(t.land&&time>stop-4.&&y<1.))m.addSample(gap,f.pos);
            bool event=i==radio.next&&i<ticks&&!f.crash&&!f.impacts;
            if(event){
                Sticks s=time<stop?fly(t.r,f,time):Sticks{};
                if(t.loop>0&&time>=t.loop&&time<t.loop+2.){
                    const double phase=(time-t.loop)*3.141592653589793;
                    s={0,commandRate(f,1,-180.*DegreesToRadians),0,commandForce(f, f.mass*Gravity*.5*(1+cos(phase)))};
                    if(1.-2*(f.q[0]*f.q[0]+f.q[2]*f.q[2])<-.92)flip=true;
                }
                control=radio.send(i,s);
            }
            csv<<name<<','<<i<<','<<time<<',';xyz(csv,f.pos);csv<<',';xyz(csv,f.vel);
            for(double q:f.q)csv<<','<<q;
            csv<<','<<control.roll<<','<<control.pitch<<','<<control.yaw<<','<<control.throttle<<','<<gap<<','<<n.source<<','<<f.crash<<','<<f.impacts;
            for(int ch=0;ch<4;++ch)csv<<','<<radio.raw[ch];
            csv<<','<<int(event)<<'\n';
            if(i==ticks||f.crash||f.impacts)break;
            auto prev=f.pos;f.step(control,{});travel+=len(diff(f.pos,prev));
        }
        const bool pass=!f.crash&&!f.impacts&&inside&&m.gap>(name=="yardHigh"?.8:.05)&&(t.loop<0||flip)&&len(diff(f.pos,t.r.keys.back().p))<2.;
        fail+=!pass;
        std::cout<<(pass?"PASS ":"FAIL ")<<name<<"  t="<<f.steps*Tick<<" s  length="<<travel<<" m  peak="<<peak<<" m/s  gap="<<m.gap<<" m at ";xyz(std::cout,m.at);
        std::cout<<"  gap including pads="<<whole.gap<<" m  end=";xyz(std::cout,f.pos);
        std::cout<<" crash="<<f.crash<<" impacts="<<f.impacts<<" inside="<<inside<<" inverted during loop="<<flip<<"\n";
        rates.report(name);
    }
    std::cout<<"Flight gap excludes the pad below 1 m during the first 2 s and last landing phase. Contact on the marked flat touchdown area can give zero gap.\n";
    return fail;
}
