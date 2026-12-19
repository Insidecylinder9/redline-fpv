#pragma once
#include "FlightCore.h"

namespace rl {

// A 101 m yard surrounds the 57 m roundhouse. Distances are in metres.
inline constexpr double PracticeRadius = 158.;
inline constexpr double PracticeCeiling = 400.*.3048;
inline constexpr double PracticeRunoff = 5.;

// Only suppress upward travel. Lateral speed, attitude and descent stay free.
inline void limitAltitude(Vec3& p,Vec3& v) {
    if(p[1] >= PracticeCeiling){
        p[1]=PracticeCeiling;
        if(v[1]>0)v[1]=0;
    }
}

struct ZoneStatus {
    double distance;  // metres to indicated limit, negative outside
    Vec3 inward;      // unit vector in solver coordinates (Y up)
    bool warning;
    bool outside;
    bool hard;        // bypass grace period
};

// Guidance only. Crossing a practice limit must never report a strike or
// alter angular velocity. The caller handles the grace timer and recovery.
inline ZoneStatus practiceZone(const Vec3& p, const Vec3& v = {}) {
    for (int i=0; i<3; ++i) {
        if (!std::isfinite(p[i]) || !std::isfinite(v[i]))
            return {-PracticeRunoff, {0,-1,0}, true,true,true};
    }
    if (p[1] < Ground-.01)
        return {p[1]-Ground, {0,1,0}, true,true,true};
    const double r = std::hypot(p[0],p[2]);
    const double side = PracticeRadius-r;
    const double top = PracticeCeiling-p[1];
    if (side < 0 || top < 0) {
        // Project onto the nearest point inside the cylinder. A pilot
        // beyond both limits needs a diagonal cue back and down.
        const double over = side < 0 ? -side : 0;
        const double above = top < 0 ? -top : 0;
        const double d = std::hypot(over,above);
        const double scale = r > 0 ? -(over/d)/r : 0;
        return {-d, {p[0]*scale,-above/d,p[2]*scale}, true,true,
                over >= PracticeRunoff || above >= PracticeRunoff};
    }

    // Predict straight-line travel including tangential departures. Only
    // the warning starts earlier at speed. Never shrink the playable area.
    constexpr double lead = .75;
    const double nextR = std::hypot(p[0]+v[0]*lead,p[2]+v[2]*lead);
    const double sideBand = detail::bound(3.5+detail::higher(0,nextR-r),3.5,18.);
    const double topBand = detail::bound(4.+v[1]*lead,4.,18.);
    const bool warning = side<=sideBand || top<=topBand;
    // A pilot moving fast toward the side can also be near the roof.
    // Show the threatened boundary even if the other one is closer.
    const bool showSide = warning ? side/sideBand<=top/topBand : side<=top;
    if (showSide && r>0)
        return {side, {-p[0]/r,0,-p[2]/r}, warning,false,false};
    return {top, {0,-1,0}, warning,false,false};
}
} // namespace rl
