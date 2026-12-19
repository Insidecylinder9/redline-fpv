// Included by FlightCore.h inside namespace rl. SI unless a unit is named.
// Physical inputs and reference measurements in 02b-1b/forces/README.md.
struct Parts {
    double mass, base, prop, battery, voltage, resistance;
    Vec3 inertia, cda, rotorDrag;
    double reaction, tau, peak, amps, k0, kPack, hoverLoad;
    double lowGain, nominalHover, endSlope;
    double knee, kneeForce, rpm;
    double bandwidth, inflowScale, floorReach;
    bool tabulated;
    detail::ThrustCurve samples;

    double commandForce(double u) const {
        if(tabulated) return motorThrust(u,samples);
        if(u<=knee) return motorThrust(u,detail::PunchPulls)*lowGain;
        const double k=4.*detail::PunchPulls[0]*lowGain;
        const double z=(u-knee)/(1.-knee);
        const double shape=(1.-knee)*(2.*k-endSlope)+2.*(peak-k);
        return k*u*u+z*z*(peak-k+shape*(1.-z));
    }
};
namespace detail {
struct Layout {
    double baseMM,propInches,grams,lowGain,packMAh,cells;
    double motorG,propG,bellMM,statorMM,statorHeightMM,rpm,chordMM;
    double armG,packG,packHeightMM,packLengthMM,packWidthMM;
    double bodyLengthMM,bodyWidthMM,bodyHeightMM,cameraG,cameraYMM,cameraZMM;
    Vec3 cda;
};
inline constexpr Layout Layouts[]={
    {155,3.5,250,.292,850,4,11.6,1.50,9.5,16,4,40750.1*14.8/16.5,8.,
       22,96,24,65,30,88,36,26,0,0,0,{.0083,.0134,.0058}},
    {239,5.1,750,1.,1480,6,34.6,4.20,13,22,7,30000.,11.,
       72,213,39,78,39,130,43,32,100,42,65,{.0164,.0260,.0115}},
    {327,7.5,1275,1.44,3300,6,61.1,9.40,16,28,8,18942.7*22.2/24.2,12.,
       135,490,46,135,44,180,55,42,100,54,80,{.0268,.0410,.0176}}
};
// Point-mass locations are relative to the center plate (mm). A rectangular
// component also contributes its own distributed second moment. Average
// over the four equally spaced arms, then move the origin back to the CG.
inline Vec3 partMoments(const Layout& p){
    Vec3 second{},first{};
    auto box=[&](double grams,double width,double height,double length,double y,double z){
        first[1]+=grams*y;first[2]+=grams*z;
        second[0]+=grams*width*width/12.;
        second[1]+=grams*(height*height/12.+y*y);
        second[2]+=grams*(length*length/12.+z*z);
    };
    const double r=p.baseMM*.5;
    const double motorGroup=4.*(p.motorG+p.propG);
    const double radial=(motorGroup+p.armG/3.)*r*r*.5;
    second[0]+=radial;second[2]+=radial;
    box(p.packG,p.packWidthMM,p.packHeightMM,p.packLengthMM,(p.packHeightMM+p.bodyHeightMM)*.5,0.);
    box(p.cameraG,52.4,51.2,38.,p.cameraYMM,p.cameraZMM);
    box(p.grams-motorGroup-p.armG-p.packG-p.cameraG,p.bodyWidthMM,p.bodyHeightMM,p.bodyLengthMM,0.,0.);
    for(int j=0;j<3;++j)second[j]=(second[j]-first[j]*first[j]/p.grams)*1.e-9;
    return {second[1]+second[2],second[0]+second[2],second[0]+second[1]};
}
inline double rotorMomentum(const Layout& p){
    const double r=p.propInches*12.7;
    const double j=p.propG*r*r/3.+.25*p.motorG*p.bellMM*p.bellMM;
    return j*p.rpm; // same units on both sides of the reference ratio
}
struct MotorSample {double grams,volts,amps;};
inline constexpr MotorSample Bench[3][2]={
    {{380.5,16.6,11.0},{514.1,16.5,16.8}},
    {{1605.,23.10,37.90},{2108.,23.51,49.48}},
    {{2298.3,24.6,40.0},{2910.4,24.2,62.4}}
};
inline Parts assemble(int frame,int mode){
    const Layout& p=Layouts[frame];
    const Layout& ref=Layouts[1];
    Parts out{};
    out.mass=.001*p.grams;out.base=p.baseMM;out.prop=p.propInches;
    out.battery=p.packMAh;out.voltage=p.cells==6?22.2:14.8;
    out.resistance=(23.2276-6.*3.30)/168.*p.cells/6.*(1480./p.packMAh);
    // Only the five-inch has calibrated moments from the shipped V5.1 rig.
    out.inertia=frame==1?Vec3{.0021*1.105,.0043*1.055,.0025*1.10}:partMoments(p);
    out.cda=p.cda;
    const double disk=(p.propInches/ref.propInches)*(p.propInches/ref.propInches);
    // Linearized blade-element term: disk area x tip speed x solidity.
    // For three blades on all frames, the radius in tip speed cancels
    // the inverse radius in solidity. Rotor speed itself is applied per tick.
    const double bladeRatio=disk*(p.rpm/ref.rpm)*(p.chordMM/ref.chordMM);
    out.rotorDrag={.16045*bladeRatio,.15*bladeRatio,.16045*bladeRatio};
    const double jRatio=rotorMomentum(p)/rotorMomentum(ref);
    const double dia=p.statorMM/ref.statorMM;
    const double torqueRatio=dia*dia*(p.statorHeightMM/ref.statorHeightMM);
    out.reaction=.0032*jRatio;
    out.tau=(mode==1?.022:.025)*jRatio/torqueRatio;
    const auto& row=Bench[frame][mode];
    const double voltageRatio=out.voltage/row.volts;
    out.peak=row.grams*.001*Gravity*(voltageRatio*voltageRatio);
    out.amps=4.*row.amps*(voltageRatio*voltageRatio);
    out.kPack=out.amps*out.resistance/out.voltage;
    out.k0=out.kPack*(.1014803418574727/.162187825421428);
    const double rotorHover=std::sqrt(out.mass*Gravity/(4.*out.peak));
    out.hoverLoad=rotorHover*rotorHover*rotorHover;
    out.lowGain=p.lowGain;
    out.nominalHover=motorCommand(out.mass*Gravity/(4.*p.lowGain),PunchPulls);
    out.knee=out.nominalHover;
    out.kneeForce=out.mass*Gravity*.25;
    out.rpm=p.rpm;
    // Same normalized controller poles across sizes. Divide by the relative
    // motor time constant, and cap the requested change by the weaker
    // cyclic axis' torque / inertia during a 600 deg/s step.
    const double referenceTau=mode==1?.022:.025;
    const double arm=.0005*out.base/std::sqrt(2.);
    const double authority=2.*arm*out.peak/higher(out.inertia[0],out.inertia[2]);
    out.bandwidth=lower(referenceTau/out.tau,authority*referenceTau/(600.*DegreesToRadians));
    // Ratio of induced hover speeds sqrt(m g / (2 rho A)), A = 4 pi R^2.
    out.inflowScale=std::sqrt((p.grams/ref.grams)/disk);
    out.floorReach=.39*(p.propInches/ref.propInches);
    out.endSlope=(10.*(RacePulls[5]-RacePulls[4]))*(out.peak/RaceBench.back());
    out.tabulated=frame==1&&mode==0;
    if(out.tabulated)out.samples=PunchPulls;
    else for(int j=0;j<6;++j)out.samples[j]=out.commandForce(.5+.1*j);
    return out;
}
inline const Parts& selectedParts(int frame,int power){
    static const Parts builds[3][2]={
        {assemble(0,0),assemble(0,1)}, {assemble(1,0),assemble(1,1)}, {assemble(2,0),assemble(2,1)}
    };
    return builds[frame>=0&&frame<=2?frame:1][power==1?1:0];
}
// Payload changes weight and moments. Keep the same drive curve and battery
// load law, including both of their original transition points.
inline Parts assembleOwner(int mode,int cameraGrams){
    Parts out=selectedParts(1,mode);
    Layout layout=Layouts[1];
    const auto previous=partMoments(layout);
    layout.cameraG=std::clamp(cameraGrams,0,MaxCameraGrams);
    layout.grams=800.+layout.cameraG;
    out.mass=.001*layout.grams;
    const auto next=partMoments(layout);
    for(int i=0;i<3;++i)out.inertia[i]*=next[i]/previous[i];
    out.inflowScale=std::sqrt(layout.grams/Layouts[1].grams);
    double lo=out.knee,hi=1.;
    for(int j=0;j<48;++j){
        const double m=.5*(lo+hi);
        if(out.commandForce(m)<.25*out.mass*Gravity)lo=m;
        else hi=m;
    }
    out.nominalHover=.5*(lo+hi);
    return out;
}
inline const Parts& ownerParts(int mode,int cameraGrams){
    // The solver and saved rewind states share immutable airframes.
    struct Table {
        Parts frames[2][MaxCameraGrams+1];
        Table(){
            for(int m=0;m<2;++m)for(int g=0;g<=MaxCameraGrams;++g)
                frames[m][g]=assembleOwner(m,g);
        }
    };
    static const Table table;
    return table.frames[mode==1?1:0][std::clamp(cameraGrams,0,MaxCameraGrams)];
}
} // namespace detail
