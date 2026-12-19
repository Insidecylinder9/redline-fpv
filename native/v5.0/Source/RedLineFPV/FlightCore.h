#pragma once

// RedLineFPV's portable 480 Hz free-flight solver. See sim/{flight,physics,
// physics-v03,course,impacts}.mjs and tools/flight-core-check.mjs for parity.
// The engine adapter handles rendering, input calibration, and replay storage.
// Keep this state in metres, Y up, nose toward -Z, quaternion order XYZW.
#include <algorithm>
#include <cstddef>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace rl {

using Vec3 = std::array<double, 3>;
using Vec4 = std::array<double, 4>;
inline constexpr double Tick = 1.0 / 480.0;
inline constexpr double Gravity = 9.80665;
inline constexpr double Ground = -2.38;
inline constexpr double StandardRadius = 0.1843;
inline constexpr double DegreesToRadians = 3.14159265358979323846 / 180.0;

struct Sticks {
    // Positive right roll, nose-down pitch, right yaw. Radio throttle 0..1,
    // keyboard throttle is the signed climb key state (W minus S).
    double roll = 0, pitch = 0, yaw = 0, throttle = 0;
};

struct Config {
    int frame = 1;    // 0 micro, 1 five-inch, 2 heavy
    int profile = 0;  // 0 precision, 1 cinema, 2 agile
    bool classic = false, usb = false, assist = true, god = true;
    double mass = 0;  // grams, zero selects the frame's nominal weight
    double rates = 100, wind = 0, tilt = 0; // percent, m/s along X, degrees
    bool refined = false, sag = false, planted = false;
    bool blended = false; // optional midpoint between early and rotor damping
};

// Populate directly from world().solids, preserving array order. Bounds already
// include StandardRadius. For a rotated solid set oriented and copy the full
// column-major Three.js matrix, the y center, and the unexpanded half sizes.
struct Solid {
    double x = 0, z = 0, rx = 0, rz = 0, y0 = 0, y1 = 0, y = 0;
    bool round = false, oriented = false;
    Vec3 half{};
    std::array<double, 16> axes{};
};

struct Contact {
    int kind = 0;     // 0 clear, 1 structure, 2 flight volume boundary
    Vec3 n{};         // points into free space
    double depth = 0;
};

namespace detail {

struct Airframe {
    double base, prop, grams, low, high, tau, power;
};

inline constexpr Airframe Fleet[] = {
    {155, 3.5, 250, 205, 320, .016, .292},
    {239, 5.1, 750, 550, 950, .025, 1.0},
    {327, 7.5, 1275, 1100, 1650, .039, 1.44}
};

inline constexpr double lower(double a, double b) { return a < b ? a : b; }
inline constexpr double higher(double a, double b) { return a > b ? a : b; }
inline constexpr double bound(double x, double low, double high) {
    return higher(low, lower(high, x));
}
inline double channel(double x, double low = -1) {
    return std::isfinite(x) ? bound(x, low, 1) : 0;
}

inline void normalize(Vec4& value) {
    const double norm = std::sqrt(value[0]*value[0] + value[1]*value[1] +
                                  value[2]*value[2] + value[3]*value[3]);
    for (double& v : value) v /= norm;
}

// Six bench samples from 50 to 100% command, corrected to nominal 6S voltage.
inline constexpr double pull(double grams, double voltage) {
    return grams * .001 * Gravity * ((22.2 / voltage) * (22.2 / voltage));
}
inline constexpr double Pulls[] = {
    pull(564, 25.18), pull(785, 25.12), pull(1047, 25.08),
    pull(1248, 25.04), pull(1452, 24.97), pull(1678, 24.95)
};

inline Contact nearest(double x, double y, double z, double hx, double hy, double hz, double radius) {
    const double nx = x - bound(x, -hx, hx);
    const double ny = y - bound(y, -hy, hy);
    const double nz = z - bound(z, -hz, hz);
    const double d2 = nx*nx + ny*ny + nz*nz;
    if (d2 > radius*radius + 1e-9) return {};
    if (d2 > 1e-9) {
        const double d = std::sqrt(d2);
        return {1, {nx/d, ny/d, nz/d}, radius-d};
    }
    // Inside the obstacle, project onto the nearest face. Preserve JS tie order.
    const double a = hx - std::abs(x), b = hy - std::abs(y), c = hz - std::abs(z);
    if (a <= b && a <= c) return {1, {x < 0 ? -1.0 : 1.0, 0, 0}, radius+a};
    if (b <= c) return {1, {0, y < 0 ? -1.0 : 1.0, 0}, radius+b};
    return {1, {0, 0, z < 0 ? -1.0 : 1.0}, radius+c};
}

inline Contact obstacle(const Solid& b, const Vec3& p, double radius) {
    const double pad = radius - StandardRadius;
    const double dx = p[0]-b.x, dz = p[2]-b.z, y = p[1];
    if (y < b.y0-pad || y > b.y1+pad || std::abs(dx) > b.rx+pad || std::abs(dz) > b.rz+pad)
        return {};
    if (b.oriented) {
        const auto& e = b.axes;
        const double dy = y-b.y;
        Contact hit = nearest(e[0]*dx + e[1]*dy + e[2]*dz,
                              e[4]*dx + e[5]*dy + e[6]*dz,
                              e[8]*dx + e[9]*dy + e[10]*dz,
                              b.half[0], b.half[1], b.half[2], radius);
        if (hit.kind) {
            const auto [a, c, d] = hit.n;
            hit.n = {e[0]*a + e[4]*c + e[8]*d, e[1]*a + e[5]*c + e[9]*d, e[2]*a + e[6]*c + e[10]*d};
        }
        return hit;
    }
    if (b.round) {
        const double d = std::hypot(dx, dz);
        const double radial = b.rx+pad-d;
        if (radial < 0) return {};
        const double low = y-b.y0+pad, high = b.y1-y+pad;
        if (lower(low, high) < radial)
            return {1, {0, low < high ? -1.0 : 1.0, 0}, lower(low, high)};
        return {1, d > 0 ? Vec3{dx/d, 0, dz/d} : Vec3{1, 0, 0}, radial};
    }
    return nearest(dx, y-(b.y0+b.y1)/2, dz, b.rx-StandardRadius,
                   (b.y1-b.y0)/2-StandardRadius, b.rz-StandardRadius, radius);
}
} // namespace detail

#include "ScanCollision.inl"
inline Contact surface(const Vec3& pos, const std::vector<Solid>& solids, double radius = StandardRadius) {
    // Bounds belong to PracticeZone. Only actual surfaces cause impacts.
    const Contact scan = scanHit(pos,radius);
    if(scan.kind) return scan;
    for (const Solid& b : solids) {
        const Contact hit = detail::obstacle(b, pos, radius);
        if (hit.kind) return hit;
    }
    return {};
}

inline double motorThrust(double command) {
    using detail::Pulls;
    const double x = detail::channel(command, 0);
    if (x <= .5) return Pulls[0]*4*x*x;
    const double u = (x-.5)*10;
    const int i = u >= 4 ? 4 : static_cast<int>(u);
    return Pulls[i] + (u-i)*(Pulls[i+1]-Pulls[i]);
}

inline double motorCommand(double force) {
    using detail::Pulls;
    if (force <= Pulls[0]) return .5*std::sqrt(detail::higher(0,force)/Pulls[0]);
    for (int i = 1; i < 6; ++i) {
        if (force <= Pulls[i])
            return .4 + .1*(i + (force-Pulls[i-1])/(Pulls[i]-Pulls[i-1]));
    }
    return 1;
}

inline double driveLevel(const Vec4& motors) {
    double sum = 0;
    for (double speed : motors) sum += motorCommand(detail::Pulls[5]*speed*speed);
    return sum/4;
}

inline double freestyleRate(double stick) {
    const double s = detail::channel(stick), u = std::abs(s);
    return DegreesToRadians*206*s*(.98+.02*(u*u*u))/(1-.55*u);
}

inline double stickRate(double stick, bool yaw = false) {
    const double s = detail::channel(stick);
    return (yaw ? 460 : 660)*DegreesToRadians*s*(.30+.70*s*s);
}

inline double rateStick(double radiansPerSecond, bool yaw = false) {
    const double target = detail::channel(radiansPerSecond / ((yaw ? 460 : 660)*DegreesToRadians));
    if (target == 0) return 0;
    double s = 1;
    for (int i = 0; i < 7; ++i)
        s -= (s*(.3+.7*s*s) - std::abs(target))/(.3+2.1*s*s);
    return target < 0 ? -s : s;
}

// Fit to steady 8–60% stick segments. Smoothly extend toward the saved
// aircraft's nominal endpoints, without changing the older rate profiles.
inline double hangarRate(double x, int axis) {
    const double u=std::abs(detail::channel(x));
    const double center=axis==2?90.:100., peak=axis==2?800.:850.;
    const double expo=axis==1?.30:.25;
    const double gain=axis==0?.877:axis==1?.844:.901;
    const double t=detail::bound((u-.60)/.40,0.,1.);
    const double scale=gain+(1.-gain)*t*t*(3.-2.*t);
    return std::copysign(DegreesToRadians*scale*u*(center+(peak-center)*u*(1.-expo+expo*u*u*u*u)),x);
}
// Rotor-plane damping in kg/s. 75% constrained fit + 25% V1 prior.
// Fade to V1 at speeds below the range of the usable recording segments.
inline double flightDrag(double speed, double drive) {
    const double t=detail::bound((speed-2.)/4.,0.,1.);
    const double old=.007*speed+.50*drive;
    return old+t*t*(3.-2.*t)*(.01014*speed+.16045*drive-old);
}

// Planted uses a continuous slope through center. It keeps the Precision
// endpoint for recovery, including when the stick is reversed at low power.
inline double plantedRate(double s, bool yaw=false) {
    const double x=detail::channel(s), e=yaw?.31:.28;
    return freestyleRate(x)*(1.-e*(1.-x*x));
}
// Around hover, a 1-point input changes command by 0.80 points. The endpoints,
// hover, and the unit slope at zero and full remain pinned. No input delay.
inline double plantedThrottle(double input, double hover) {
    const double t=detail::channel(input,0), side=t<hover?hover:1.-hover;
    if(side<=0)return t;
    const double d=t-hover, w=1.-std::abs(d)/side;
    return t-.20*d*w*w;
}
// Copying Flight saves the complete filter, controller, and motor state. The
// scenery stays with the caller and no per-tick memory allocation is needed.
struct Flight {
    Config cfg{};
    Vec3 pos{}, vel{}, omega{}, alpha{}, setpoint{};
    Vec4 q{0,0,0,1}, motors{};
    Sticks sticks{}, keys{}, input{};
    std::uint64_t steps = 0;
    int crash = 0, impacts = 0;
    double wake=0, voltageFraction=1, cushion=0;
    bool tuned() const {return cfg.refined && cfg.frame==1 && !cfg.classic && !cfg.blended;}
    double mass = .75, radius = StandardRadius, hover = 0, hoverSpeed = 0;

    Flight() { reset(Config{}, {0,2.5,32}, 0); }

    // Reset when changing mass, airframe or input device. Point is the
    // keyboard hover position. A USB launch settles on the deck or ground.
    void reset(const Config& settings, Vec3 point, double yaw = 0, double deck = 0) {
        cfg = settings;
        if (cfg.frame < 0 || cfg.frame > 2) cfg.frame = 1;
        const auto& frame = detail::Fleet[cfg.frame];
        const double grams = (cfg.mass == 0 || !std::isfinite(cfg.mass)) ? frame.grams : cfg.mass;
        mass = std::round(detail::bound(grams, frame.low, frame.high))/1000;
        radius = cfg.frame == 1 ? StandardRadius : (frame.base+25.4*frame.prop)/2000;
        const double size = frame.base/239, inertia = frame.grams/750*size*size;
        ix = .0021*inertia;
        iy = .0043*inertia;
        iz = .0025*inertia;
        lever = .1195*size/std::sqrt(2.0);
        yawLever = 1.909e-8/1.563e-6*(frame.prop/5.1);
        area = (frame.prop/5.1)*(frame.prop/5.1);
        power = frame.power;
        maxForce = detail::Pulls[5]*power;
        motorLag = -std::expm1(-Tick/frame.tau);
        hoverForce = Gravity*mass/4;
        hover = motorCommand(hoverForce/power);
        hoverSpeed = std::sqrt(hoverForce/maxForce);

        pos = point;
        vel = omega = alpha = setpoint = {};
        q = {0, std::sin(yaw/2), 0, std::cos(yaw/2)};
        sticks = keys = input = {};
        motors.fill(cfg.usb ? 0 : hoverSpeed);
        if (cfg.usb) pos[1] = deck+radius+.015;
        else sticks.throttle = keys.throttle = input.throttle = hover;
        steps = 0;
        wake=cushion=0; voltageFraction=1;
        impacts = crash = 0;
    }

    bool assisted() const { return !cfg.usb && cfg.assist; }
    double tilt() const { return (assisted() && cfg.profile != 2 ? 8 : cfg.profile == 1 ? 10 : 20) + cfg.tilt; }
    void setGod(bool on) {
        cfg.god = on;
        if (on) crash = 0;
    }

    void step(const Sticks& pilot, const std::vector<Solid>& solids) {
        if (crash) return;
        controls(pilot);
        const Vec3 prev = pos;
        integrate();
        ++steps;
        resolveMotion(prev, solids);
    }

private:
    double ix = 0, iy = 0, iz = 0, lever = 0, yawLever = 0;
    double power = 1, maxForce = 0, hoverForce = 0, area = 1, motorLag = 0;

    void controls(const Sticks& pilot) {
        const bool cinema = cfg.profile == 1;
        const double factor = (cinema ? .53 : 1)*cfg.rates/100;
        if (!cfg.usb) {
            const double filter = 1-std::exp(-Tick*10);
            keys.roll += (pilot.roll-keys.roll)*filter;
            keys.pitch += (pilot.pitch-keys.pitch)*filter;
            keys.yaw += (pilot.yaw-keys.yaw)*filter;
            if (assisted()) {
                const auto [x,y,z,w] = q;
                const double up = 1-2*(x*x+z*z);
                const double roll = -std::atan2(2*(x*y+w*z),up);
                const double pitch = std::asin(detail::bound(2*(y*z-w*x),-1,1));
                const double scale = cinema ? .55 : 1;
                const double pitchKey=cfg.profile==4?keys.pitch*(.74+.26*keys.pitch*keys.pitch):keys.pitch;
                const double rollKey=cfg.profile==4?keys.roll*(.74+.26*keys.roll*keys.roll):keys.roll;
                input.pitch = rateStick((pitchKey*.69*scale-pitch)*5);
                input.roll = rateStick((rollKey*.69*scale-roll)*5);
                input.yaw = rateStick(keys.yaw*(cfg.profile==4?1.52:1.8)*factor,true);
                const double acc = detail::bound((pilot.throttle*(cfg.profile==4?3.35:4.)*scale-vel[1])*5,-8.5,21);
                input.throttle = keys.throttle = motorCommand(mass*(Gravity+acc)/(4*power*detail::higher(.42,up)));
                sticks = keys;
                return;
            }
            keys.throttle = detail::bound(keys.throttle + pilot.throttle*Tick*.34,0,1);
        }
        sticks = cfg.usb ? pilot : keys;
        const auto mapRate = [&](double stick, bool yaw) {
            const double s = cfg.usb ? stick : stick*.64;
            const double rate = cfg.profile==4 ? plantedRate(s,yaw) : cfg.profile == 2 ? stickRate(s,yaw) : freestyleRate(s);
            return rateStick(rate*factor,yaw);
        };
        input = {mapRate(sticks.roll,false), mapRate(sticks.pitch,false),
                 mapRate(sticks.yaw,true), cfg.profile==4 ? plantedThrottle(sticks.throttle,hover) : sticks.throttle};
    }

    // Preserve roll and pitch authority first, then fit yaw and collective.
    Vec4 mix(double collective, double tx, double ty, double tz) const {
        using detail::bound;
        using detail::higher;
        using detail::lower;
        const double pitch = tx/(4*lever), roll = tz/(4*lever);
        const double scale = (maxForce/2)/higher(maxForce/2,std::abs(pitch)+std::abs(roll));
        const double a = scale*(pitch-roll), b = scale*(pitch+roll);
        const double pa = std::abs(a), pb = std::abs(b);
        const double yawBudget = bound(lower(collective,maxForce-collective),1.04*hoverForce,2.8*power);
        const double limit = lower(yawBudget,(maxForce-pa-pb)/2);
        const double y = bound(ty/(4*yawLever),-limit,limit);
        const double c = bound(collective,higher(pa-y,pb+y),maxForce-higher(pa+y,pb-y));
        return {c+y+a, c-y+b, c+y-a, c-y-b}; // front left/right, rear right/left
    }

    // Right multiplication by the integrated body-frame angular velocity.
    void rotate(double wx, double wy, double wz) {
        const double speed = std::hypot(wx,wy,wz);
        if (speed == 0) return;
        const auto [x,y,z,w] = q;
        const double half = speed*Tick/2;
        const double s = std::sin(half)/speed, c = std::cos(half);
        q = {c*x+s*(w*wx+y*wz-z*wy),
             c*y+s*(w*wy+z*wx-x*wz),
             c*z+s*(w*wz+x*wy-y*wx),
             c*w-s*(x*wx+y*wy+z*wz)};
        detail::normalize(q);
    }

    void integrate() {
        using detail::bound;
        const auto [wx,wy,wz] = omega;

        const bool study=tuned();
        const bool loaded=study && cfg.planted;
        // Model a wider payload distribution about the same CG. Scale at
        // integration time so changing models mid-flight keeps the attitude,
        // motor state, mass and angular rates. No changes to gravity.
        const double jx=loaded?ix*1.105:ix,jy=loaded?iy*1.055:iy,jz=loaded?iz*1.10:iz;
        const double gx = (jz-jy)*wy*wz, gy = (jx-jz)*wz*wx, gz = (jy-jx)*wx*wy;
        const bool hangar=cfg.profile==3 && !assisted();
        const double scale=(cfg.usb?1.:.64);
        const auto actual=[&](double value,int axis){return -hangarRate(value*scale,axis)*cfg.rates/100;};
        const double px = hangar?actual(sticks.pitch,1):-stickRate(input.pitch);
        const double py = hangar?actual(sticks.yaw,2):-stickRate(input.yaw,true);
        const double pz = hangar?actual(sticks.roll,0):-stickRate(input.roll);

        // Rate controller with measured acceleration damping, rigid-body
        // cross-term cancellation, and bounded filtered stick feedforward.
        const double rc = -std::expm1(-Tick/(loaded?.011:.009)), gain = (loaded?1.59:1.70)/Tick;
        const double dx = rc*(px-setpoint[0]), dy = rc*(py-setpoint[1]), dz = rc*(pz-setpoint[2]);
        setpoint[0] += dx;
        setpoint[1] += dy;
        setpoint[2] += dz;
        const double tx = ix*(110*(px-wx) - 2.25*alpha[0] + bound(dx*gain,-235,235)) + gx;
        const double ty = study ? iy*(50*(py-wy) - .60*alpha[1] + bound(dy*gain,-44,44)) + gy
                                : iy*(38*(py-wy) - .82*alpha[1] + bound(dy*gain,-26,26)) + gy;
        const double tz = iz*(110*(pz-wz) - 2.25*alpha[2] + bound(dz*gain,-235,235)) + gz;
        Vec4 forces = mix(motorThrust(input.throttle)*power,tx,ty,tz);
        const Vec4 before=motors;
        if (study && cfg.sag) {
            // Optional bounded pack droop. A full practice pack recovers when unloaded.
            double load=0;
            for(double m:motors)load+=.25*m*m*m;
            const double goal=1.-.081*load;
            voltageFraction+=(goal-voltageFraction)*(-std::expm1(-Tick/(goal<voltageFraction?.065:.26)));
        } else voltageFraction=1.;
        for (int i = 0; i < 4; ++i) {
            const double target = voltageFraction*std::sqrt(bound(forces[i]/maxForce,0,1));
            motors[i] += motorLag*(target-motors[i]);
            forces[i] = maxForce*(motors[i]*motors[i]);
        }
        double spinReaction=0;
        if(study) {
            // Differential angular momentum, alternating spin directions.
            // Effective rotor inertia times operating angular speed is estimated.
            // Collective changes cancel. The time integral vanishes at equal RPM.
            // Regularize d(speed)/d(force) near idle. A square-root mixer
            // otherwise gives the derivative controller unbounded loop gain.
            const auto response=[](double m){return m<.40 ? m*m/.80 : m-.20;};
            for(int i=0;i<4;++i)
                spinReaction+=(i%2==0?1.:-1.)*(response(motors[i])-response(before[i]));
            spinReaction*=.0032/Tick;
            const auto [a,b,c,d]=q;
            const double nx=2*(a*b-c*d), ny=1-2*(a*a+c*c), nz=2*(b*c+a*d);
            const double dxv=vel[0]-cfg.wind;
            const double vn=dxv*nx+vel[1]*ny+vel[2]*nz;
            const double cross2=detail::higher(0,dxv*dxv+vel[1]*vel[1]+vel[2]*vel[2]-vn*vn);
            // Mild, deterministic wake primarily during powered vertical descents.
            const double current=(forces[0]+forces[1]+forces[2]+forces[3])/(4.*hoverForce);
            const double targetWake=bound((-vn-1.6)/3.4,0.,1.)*bound((17.+vn)/6.,0.,1.)*
                bound(current,0.,1.)/(1.+cross2/6.25);
            wake+=(targetWake-wake)*(-std::expm1(-Tick/(targetWake>wake?.115:.060)));
            if(wake>.0001) {
                const double phase=double(steps)*Tick*6.28318530718;
                for(int j=0;j<4;++j)forces[j]*=1.-wake*(.026+.019*std::sin(phase*(17.+j*2.7)+1.57*j));
            }
            if(steps%8==0) {
                // Probe nearby upward-facing scanned decks. A side wall gives no lift.
                constexpr double reach=.39;
                const auto floor=scanHit(pos,reach);
                const double proximity=floor.kind && floor.n[1]>.96?bound(floor.depth/(reach-radius),0.,1.):0.;
                cushion=.032*proximity*proximity*bound(ny,0.,1.)/(1.+cross2/9.);
            }
        } else wake=cushion=0;
        const auto [fl,fr,rr,rlMotor] = forces;
        const double thrust = (fl+fr+rr+rlMotor)*(1.+cushion);
        alpha = {(lever*((fl-rlMotor)+(fr-rr))-gx)/jx,
                 (yawLever*((fl-fr)+(rr-rlMotor))+spinReaction-gy)/jy,
                 (lever*((fr-fl)+(rr-rlMotor))-gz)/jz};
        for (int i = 0; i < 3; ++i) omega[i] += Tick*alpha[i];
        rotate((wx+omega[0])/2,(wy+omega[1])/2,(wz+omega[2])/2);

        // Resolve airflow into the rotor plane and the thrust axis. Classic
        // fixes the rotor-plane term. The load solver tracks motor speed.
        const auto [x,y,z,w] = q;
        const double ux = 2*(x*y-w*z), uy = 1-2*(x*x+z*z), uz = 2*(y*z+w*x);
        const double vx = vel[0]-cfg.wind, vy = vel[1], vz = vel[2];
        const double axial = vx*ux+vy*uy+vz*uz, speed = std::hypot(vx,vy,vz);
        const double drive = cfg.classic ? .30 : .50*driveLevel(motors);
        const double damping = (!cfg.classic && cfg.blended) ? .5*(drive+.30) : drive;
        const double planarDrag = (study ? flightDrag(speed,drive*2.) : damping+.007*speed)*area;
        const double axialDrag = (.15+.018*speed)*area;
        const double alongUp = thrust + (planarDrag-axialDrag)*axial;
        vel[0] += Tick*((alongUp*ux-planarDrag*vx)/mass);
        vel[1] += Tick*((alongUp*uy-planarDrag*vy)/mass-Gravity);
        vel[2] += Tick*((alongUp*uz-planarDrag*vz)/mass);
        for (int i = 0; i < 3; ++i) pos[i] += Tick*vel[i];
    }

    // Recover toward level on contact, retaining the horizontal heading
    // even if the aircraft was inverted or pointing nearly straight down.
    void settle(double amount) {
        const auto [x,y,z,w] = q;
        const double f = 2*(w*y+x*z), b = 1-2*(x*x+y*y);
        const double yaw = std::hypot(f,b) > .02 ? std::atan2(f,b) : std::atan2(2*(w*y-x*z),1-2*(y*y+z*z));
        double sy = std::sin(yaw/2), cy = std::cos(yaw/2);
        if (y*sy+w*cy < 0) { sy = -sy; cy = -cy; }
        const double keep = 1-amount;
        q = {x*keep, y*keep+sy*amount, z*keep, w*keep+cy*amount};
        detail::normalize(q);
        omega[0] *= keep;
        omega[2] *= keep;
        alpha[0] *= keep;
        alpha[2] *= keep;
    }

    void land() {
        const double speed = std::hypot(vel[0],vel[2]);
        const double loss = detail::higher(0,-vel[1])*.22+Tick*3.6;
        const double factor = speed > loss ? 1-loss/speed : 0;
        vel[0] *= factor;
        vel[2] *= factor;
        vel[1] = detail::higher(0,vel[1]);
        settle(q[0]*q[0]+q[2]*q[2] > .45 ? .65 : 1-std::exp(-Tick*23));
    }

    void resolveMotion(const Vec3& prev, const std::vector<Solid>& solids) {
        if (pos[1] <= Ground) {
            pos[1] = Ground;
            land();
        }
        Contact hit = surface(pos,solids,radius);
        bool struck = false;
        double impact = 0;
        for (int i = 0; i < 6 && hit.kind; ++i) {
            const Vec3& n = hit.n;
            const double speed = -(vel[0]*n[0]+vel[1]*n[1]+vel[2]*n[2]);
            for (int j = 0; j < 3; ++j) pos[j] += n[j]*(hit.depth+.00015);
            if (n[1] > .995 && hit.kind == 1) {
                land();
            } else {
                struck = true;
                if (!cfg.god) crash = hit.kind;
                if (speed > 0) {
                    const double rebound = speed > 1.2 ? .31 : 0;
                    for (int j = 0; j < 3; ++j) vel[j] += (1+rebound)*speed*n[j];
                    if (speed > 2.5 && i == 0) settle(.36);
                }
            }
            impact = detail::higher(impact,speed);
            if (pos[1] < Ground) {
                pos[1] = Ground;
                land();
            }
            hit = surface(pos,solids,radius);
        }
        if (struck && impact > 1.2) ++impacts;
        if (hit.kind) {
            pos = prev;
            vel.fill(0);
        }
    }
};
} // namespace rl
