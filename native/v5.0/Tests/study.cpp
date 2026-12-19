#define main baselineMain
#include "handling.cpp"
#undef main
int main(){
 try {
    std::cout << std::fixed << std::setprecision(4);
    rl::Config cfg;cfg.refined=true;
    auto a=run(cfg,"V4.1");
    angular(cfg);
    check(a.idleMetres>10.5&&a.idleMetres<11.4,"idle distance");
    check(a.cruiseMetres>10.27&&a.cruiseMetres<11.5,"carry");
    std::cout<<"PASS\n";
 }catch(const std::exception& e){std::cerr<<"Failed "<<e.what()<<"\n";return 1;}
}
