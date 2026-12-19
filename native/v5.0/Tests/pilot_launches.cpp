// Build against the Grigny game's Source/RedLineFPV directory.
// check.exe grigny.tri [poses.csv [fps]]
#include "PracticeZone.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using rl::Vec3;
const std::vector<rl::Solid> empty;

void load(const char* path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    const std::streamoff bytes = in.tellg();
    if (bytes <= 0 || bytes % (9 * sizeof(float))) throw std::runtime_error("Expected nonempty XYZ float32 triangle data");
    std::vector<float> data(static_cast<size_t>(bytes) / sizeof(float));
    if (!in.seekg(0).read(reinterpret_cast<char*>(data.data()), bytes) ||
        !rl::loadScan(data.data(), data.size())) throw std::runtime_error("Mesh load failed");
    std::cout << "Loaded " << rl::scan_detail::world.tris.size() << " of " << data.size()/9
              << " triangles. Five-inch collision radius " << rl::StandardRadius << " m\n";
}

bool landing(bool god) {
    rl::Config cfg; cfg.refined=cfg.planted=true;cfg.profile=4;
    cfg.frame = 1;
    cfg.god = god;
    rl::Flight f;
    f.reset(cfg, {45, 1.5, 1.8});
    double low=1e9, high=-1e9, peak=0;
    for (int i=0; i<600; ++i) {
        f.step({0,0,0,-.6}, empty);
        if (i>=504) {
            low=std::min(low,f.pos[1]);
            high=std::max(high,f.pos[1]);
            peak=std::max(peak,std::abs(f.vel[1]));
        }
    }
    const double deck = f.pos[1];
    // A 0.15 mm depenetration offset allows several ticks between contacts.
    const bool landed = deck > .10 && deck < .24 && high-low<.001 && peak<.07 &&
                        rl::scanHit(f.pos, f.radius+.002).n[1] > .995;
    for (int i=0; i<240; ++i) f.step({0,0,0,.8}, empty);
    const bool ok = landed && f.pos[1] > deck+.6 && f.crash==0 && f.steps==840;
    std::cout << (ok ? "PASS" : "FAIL") << " landing god=" << god << " center Y=" << deck
              << " m, settled range=" << (high-low)*1000 << " mm, peak speed=" << peak
              << " m/s, after takeoff Y=" << f.pos[1] << " m, crash=" << f.crash << '\n';
    return ok;
}

bool wall(bool god) {
    rl::Config cfg; cfg.refined=cfg.planted=true;cfg.profile=4;
    cfg.frame = 1;
    cfg.god = god;
    rl::Flight f;
    // Straight outward into the solid fourth bay. No initial stick deflection.
    const double x = std::cos(30*rl::DegreesToRadians), z = std::sin(30*rl::DegreesToRadians);
    f.reset(cfg, {54.55*x, 2.5, 54.55*z});
    f.vel = {8*x, 0, 8*z};
    double contact = -1, rebound = 0;
    for (int i=0; i<360; ++i) {
        f.step({}, empty);
        if (f.impacts && contact<0) {
            contact = std::hypot(f.pos[0],f.pos[2]);
            rebound = f.vel[0]*x + f.vel[2]*z;
        }
    }
    const double end = std::hypot(f.pos[0],f.pos[2]);
    const bool ok = contact>55 && contact<57 && rebound<0 &&
        (god ? f.crash==0 && f.steps==360 && end<contact-.25 : f.crash==1 && f.steps<360);
    std::cout << (ok ? "PASS" : "FAIL") << " wall god=" << god << " contact R=" << contact
              << " m, rebound=" << rebound << " m/s, final R=" << end << " m, impacts="
              << f.impacts << ", crash=" << f.crash << ", steps=" << f.steps << '\n';
    return ok;
}

struct Closest {
    double gap=1e30, frame=0;
    Vec3 point{};
    void report(double fps) const {
        std::cout << " minimum clearance " << gap << " m at frame " << frame << " (" << frame/fps
                  << " s), XYZ=[" << point[0] << ',' << point[1] << ',' << point[2] << "]\n";
    }
};

double clearance(const Vec3& a) {
    rl::scan_detail::Nearest nearest{1e30,0xffffffffU};
    rl::scan_detail::world.visit(0,a,nearest);
    return std::min({std::sqrt(nearest.distance2)-rl::StandardRadius,
                     rl::PracticeCeiling-a[1],rl::PracticeRadius-std::hypot(a[0],a[2])});
}

bool launches(std::filesystem::path file) {
    file.replace_extension(".json");
    if (!std::filesystem::exists(file)) return true;
    std::ifstream in(file);
    // Read the fixed launch-list schema emitted by reality/collision.py.
    const auto expect=[&](char token) {
        char c;
        if (!(in>>c) || c!=token) throw std::runtime_error("Unexpected launch sidecar format");
    };
    const auto field=[&](const char* key) {
        std::string k;
        if (!(in>>std::quoted(k)) || k!=key) throw std::runtime_error(std::string("Expected ")+key);
        expect(':');
    };
    expect('{'); field("launches"); expect('[');
    bool ok=true;
    do {
        std::string name;
        Vec3 p{};
        double deck=0,yaw=0;
        expect('{'); field("name"); in>>std::quoted(name); expect(',');
        field("point"); expect('['); in>>p[0]; expect(','); in>>p[1]; expect(','); in>>p[2]; expect(']'); expect(',');
        field("deck"); in>>deck; expect(','); field("yaw"); in>>yaw; expect('}');
        rl::Config cfg; cfg.refined=cfg.planted=true;cfg.profile=4;
        cfg.god=false;
        rl::Flight f;
        const double keyboard=clearance(p);
        cfg.usb=true;
        f.reset(cfg,p,yaw,deck);
        const double usb=clearance(f.pos);
        for (int i=0;i<240;++i) f.step({},empty);
        const double settled=f.pos[1];
        const bool grounded=rl::scanHit(f.pos,f.radius+.002).n[1]>.995 && std::abs(settled-deck-f.radius)<.1;
        for (int i=0;i<144;++i) f.step({0,0,0,.52},empty);
        const bool pass=keyboard>0 && usb>0 && grounded && !f.crash && f.pos[1]>settled+.15;
        std::cout << (pass ? "PASS " : "FAIL ") << name << " keyboard gap=" << keyboard
                  << " m, USB gap=" << usb << " m, settled Y=" << settled << " m, lift="
                  << f.pos[1]-settled << " m, crash=" << f.crash << '\n';
        ok=pass && ok;
        in>>std::ws;
        if (in.peek()==']') break;
        expect(',');
    } while (true);
    return ok;
}

bool sweep(const char* path, double fps) {
    std::ifstream in(path);
    if (!in || !(fps>0) || !std::isfinite(fps)) throw std::runtime_error("Invalid CSV path or frame rate");
    std::string row, shot;
    Vec3 prev{};
    Closest segment, overall;
    size_t frames=0, samples=0, hits=0;
    double first=-1, last=-1;
    auto endHit = [&]() {
        if (first<0) return;
        std::cout << "HIT shot " << shot << ", frames " << first << ".." << last
                  << " (" << first/fps << ".." << last/fps << " s)\n";
        first=-1;
    };
    auto endShot = [&]() {
        endHit();
        std::cout << "Shot " << shot;
        segment.report(fps);
        segment={};
    };
    while (std::getline(in,row)) {
        if (row.find_first_not_of(" \t\r")==std::string::npos) continue;
        std::replace(row.begin(),row.end(),',',' ');
        std::istringstream line(row);
        std::string id, extra;
        double x,y,z,qx,qy,qz,qw;
        if (!(line>>id>>x>>y>>z>>qx>>qy>>qz>>qw) || line>>extra ||
            !std::isfinite(x+y+z+qx+qy+qz+qw))
            throw std::runtime_error("Malformed pose at frame "+std::to_string(frames));
        const Vec3 p{y*.01,z*.01,-x*.01};
        if (id!=shot) {
            if (frames) endShot();
            shot=id;
            prev=p; // never trace a line across a cut
        }
        const Vec3 d=rl::scan_detail::diff(p,prev);
        const double length=std::sqrt(rl::scan_detail::norm2(d));
        if (!(length<10000)) throw std::runtime_error("Invalid adjacent positions");
        const int n=std::max(1,static_cast<int>(std::ceil(length/.03)));
        for (int j=1;j<=n;++j) {
            const double t=double(j)/n, frame=double(frames)-1+t;
            const Vec3 a{prev[0]+t*d[0],prev[1]+t*d[1],prev[2]+t*d[2]};
            const double gap=clearance(a);
            if (gap<segment.gap) segment={gap,frame,a};
            if (gap<overall.gap) overall=segment;
            ++samples;
            if (rl::surface(a,empty).kind) {
                if (first<0) first=frame;
                last=frame;
                ++hits;
            } else endHit();
        }
        prev=p;
        ++frames;
    }
    if (!frames || in.bad()) throw std::runtime_error("No poses or CSV read error");
    endShot();
    std::cout << (hits ? "FAIL" : "PASS") << " " << frames << " frames at " << fps
              << " fps, " << samples << " samples (<=3 cm), " << hits << " contacts,";
    overall.report(fps);
    return hits==0;
}
}

int main(int argc, char** argv) {
    if (argc<2 || argc>4) {
        std::cerr << "Usage: check.exe grigny.tri [poses.csv [fps=30]]\n";
        return 2;
    }
    try {
        std::cout << std::fixed << std::setprecision(5);
        load(argv[1]);
        bool ok=landing(true);
        ok=wall(true) && ok;
        ok=landing(false) && ok;
        ok=wall(false) && ok;
        ok=launches(argv[1]) && ok;
        if (argc>=3) ok=sweep(argv[2],argc==4 ? std::stod(argv[3]) : 30.) && ok;
        return ok ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 2;
    }
}
