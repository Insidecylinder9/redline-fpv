// A feedback pilot, using the unmodified runtime flight core and level mesh.
#include "FlightCore.h"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace rl;
Vec3 inv(const Vec4&q,const Vec3&a){
    const auto [x,y,z,w]=q;
    Vec3 v{-x,-y,-z};
    auto t=scan_detail::mul(scan_detail::cross(v,a),2),d=scan_detail::cross(v,t);
    return {a[0]+w*t[0]+d[0],a[1]+w*t[1]+d[1],a[2]+w*t[2]+d[2]};
}
int main(){
    std::ifstream mesh("Content/FlightData/grigny.tri",std::ios::ate|std::ios::binary);
    if(!mesh)return 1;
    std::vector<float>b(size_t(mesh.tellg())/4);
    if(!mesh.seekg(0).read((char*)b.data(),b.size()*4)||!loadScan(b.data(),b.size()))return 2;
    std::ifstream file("guide.txt");
    std::ofstream poses("uncut.csv"),data("pilot.csv");
    poses<<std::setprecision(13);data<<std::setprecision(10);
    Flight f; Config setup;
    setup.usb=true; setup.profile=2; setup.tilt=-14; setup.god=false;
    std::vector<Solid> none;
    Vec3 p,v,h; double peak=0,low=100;int count=0;
    for(int i=0;i<22*480;i++){
      for(auto*row:{&p,&v,&h})for(auto&n:*row)if(!(file>>n))return 3;
      if(!i){f.reset(setup,p,atan2(-v[0],-v[2]));f.pos=p;f.vel=v;f.motors.fill(f.hoverSpeed);}
      Vec3 a;
      for(int k=0;k<3;k++)a[k]=6*(p[k]-f.pos[k])+4.5*(v[k]-f.vel[k]);
      a[1]+=Gravity;
      a=inv(f.q,a);h=inv(f.q,h);
      Sticks sticks{rateStick(7*atan2(a[0],a[1])),rateStick(-7*atan2(a[2],a[1])),rateStick(4*atan2(h[0],-h[2]),true),motorCommand(f.mass*sqrt(scan_detail::dot(a,a))/4)};
      if(i>=960&&i%8==0){
        const auto [x,y,z,w]=f.q;
        const auto [X,Y,Z]=f.pos;
        double c=cos(-f.tilt()*DegreesToRadians/2),s=sin(-f.tilt()*DegreesToRadians/2);
        poses<<"0,"<<-Z*100<<","<<X*100<<","<<Y*100<<","<<z*c+y*s<<","<<-x*c+w*s<<","<<-y*c-x*s<<","<<w*c+x*s<<"\n";
        double vel=sqrt(scan_detail::dot(f.vel,f.vel));
        data<<(i-960)/480.<<","<<vel<<","<<sticks.roll<<","<<sticks.pitch<<","<<sticks.yaw<<","<<sticks.throttle<<","<<driveLevel(f.motors)<<","<<X<<","<<Y<<","<<Z<<"\n";
        peak=std::max(peak,vel);low=std::min(low,Y);count++;
      }
      f.step(sticks,none);
      if(f.impacts||f.crash){
        std::cerr<<"Hit at "<<(i-960)/480.<<" s "<<f.pos[0]<<' '<<f.pos[1]<<' '<<f.pos[2]<<"\n";
        return 4;
      }
    }
    std::cout<<count<<" frames, "<<peak<<" m/s peak, "<<low<<" m min centre elevation, "<<f.mass<<" kg, "<<f.tilt()<<" deg tilt\n";
}
