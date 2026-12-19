// Included inside Flight. At low drive, a force-domain torque floor can turn
// a small yaw correction into hover. Work in motor command space instead.
// Axis order is pitch, yaw, roll in body coordinates. Tuning and independent
// reference measurements are documented in deliverables/02b-1c/fall/mixer.
struct LowMixState {
    Vec3 previous{}, slow{}, integral{}, derivative{}, damping{};
    double yaw=0, span=0;
} lowMix;

void mixBelowHover(Vec4& force, const Vec3& target, double feedforward) {
    using detail::bound;
    using detail::higher;
    const double u=input.throttle;
    auto& m=lowMix;
    if(u>=.60*hover){
        // Track the existing setpoint so a chop doesn't introduce a rate step.
        m={};
        m.previous=m.slow=target;
        return;
    }
    // Normalized drive gains per degree/s, degree and degree/s^2. Keep a
    // bounded integral during sustained turns and reduce it near saturation.
    constexpr Vec3 kp{.00186,.00179,.00179}, ki{.0257,.0611,.0244};
    constexpr Vec3 kd{.0000238,0.,.0000212}, kf{.00000316,.00000303,.00000303};
    constexpr auto pole=[](double hz) { return (6.283185307179586*Tick*hz)/(1.+6.283185307179586*Tick*hz); };
    const double antiWindup=bound((1.-m.span)/.15,0.,1.);
    Vec3 drive{};
    for(int i=0;i<3;++i){
        const double error=(target[i]-omega[i])/DegreesToRadians;
        m.slow[i]+=pole(15)*(target[i]-m.slow[i]);
        const double relax=i==1?1.:higher(0.,1.-std::abs(target[i]-m.slow[i])/(40.*DegreesToRadians));
        // Leave 20% of yaw authority for immediate braking after a long chop.
        const double reserve=i==1?.32:.40;
        m.integral[i]=bound(m.integral[i]+ki[i]*error*Tick*relax*antiWindup,-reserve,reserve);
        // No sustained load at neutral in this airframe model. Bleed off
        // stored bias over 160 ms as a low-speed stop comes to rest.
        const double neutral=bound(1.-std::abs(target[i])/(2.*DegreesToRadians),0.,1.);
        const double settled=bound((20.-std::abs(error))/10.,0.,1.);
        m.integral[i]*=1.-neutral*settled*(Tick/.16);
        m.derivative[i]+=pole(75)*(alpha[i]/DegreesToRadians-m.derivative[i]);
        m.damping[i]+=pole(150)*(m.derivative[i]-m.damping[i]);
        const double slew=(target[i]-m.previous[i])/(DegreesToRadians*Tick);
        m.previous[i]=target[i];
        double p=kp[i]*error;
        if(i==1){m.yaw+=pole(100)*(p-m.yaw);p=m.yaw;}
        const double cap=i==1?.4:.5;
        drive[i]=bound(p+m.integral[i]-kd[i]*m.damping[i]+kf[i]*slew*(feedforward/1.2),-cap,cap);
    }
    const auto [pitch,yaw,roll]=drive;
    const Vec4 offset{pitch+yaw-roll,pitch-yaw+roll,-pitch+yaw+roll,-pitch-yaw-roll};
    const auto limits=std::minmax_element(offset.begin(),offset.end());
    m.span=*limits.second-*limits.first;
    const double scale=1./higher(1.,m.span);
    // Reserve only the configured idle travel. Hand authority continuously
    // back to the established torque loop between 35% and 60% of hover.
    const double idle=idleSpeed();
    const double floor=idle>0.?staticCommand(maxForce*idle*idle):0.;
    const double travel=higher(1.-floor,1.e-9);
    const double base=bound((u-floor)/travel,-*limits.first*scale,1.-*limits.second*scale);
    const double x=bound((u/hover-.35)/.25,0.,1.);
    const double blend=1.-x*x*(3.-2.*x);
    for(int i=0;i<4;++i){
        const double command=base+offset[i]*scale;
        const double low=staticThrust(floor+(1.-floor)*command);
        force[i]=blend*low+(1.-blend)*force[i];
    }
}
