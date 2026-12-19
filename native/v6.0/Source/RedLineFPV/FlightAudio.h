#pragma once
#include "FlightCore.h"
#include <array>
#include <cmath>
#include <cstdint>

// Own synthesis only. The quad's motor state, air-relative velocity and
// attitude drive an onboard stereo microphone. Frequencies are estimates.
namespace rl::audio {
inline constexpr int SampleHz=48000;
inline float unit(double value) {
    return std::isfinite(value) ? float(value<0?0:value>1?1:value) : 0.f;
}
struct Frame {
    std::array<float,4> motor{};
    float air=0,slip=0,wash=0,room=0,gain=0,shaftHz=435;
};
inline Frame observe(const Flight& f,bool flying=true,float volume=.65f) {
    Frame r;
    for(int i=0;i<4;++i) r.motor[i]=unit(f.motors[i]);
    // Approximate loaded shaft frequency at full drive by prop class.
    r.shaftHz=f.cfg.frame==0 ? 590.f : f.cfg.frame==2 ? 310.f : 435.f;
    // Motor speeds are normalized to this preset's peak. Match the
    // simulated pitch at equal thrust on the same propeller.
    if(f.punchActive()) r.shaftHz*=float(std::sqrt(detail::PunchPulls.back()/detail::Pulls.back()));
    const auto [x,y,z,w]=f.q;
    const double vx=f.vel[0]-f.cfg.wind, vy=f.vel[1], vz=f.vel[2];
    const double axial=vx*2*(x*y-w*z)+vy*(1-2*(x*x+z*z))+vz*2*(y*z+w*x);
    const double cross2=vx*vx+vy*vy+vz*vz-axial*axial;
    r.air=unit(std::hypot(vx,vy,vz)/30.);
    r.slip=unit(std::sqrt(cross2>0?cross2:0)/21.);
    r.wash=unit(f.wake);
    // The Grigny roof is centered at the origin. Fade at the open bays
    // and roof, so crossing a threshold does not switch reverbs abruptly.
    const double dist=std::hypot(f.pos[0],f.pos[2]);
    r.room=unit((32.-dist)/8.)*unit((15.-f.pos[1])/6.);
    r.gain=flying ? unit(volume):0.f;
    return r;
}
class Synth {
    struct Rotor { float p=0,s=0; };
    std::array<Rotor,4> rotors{{{.03f,0},{.34f,0},{.72f,0},{.86f,0}}};
    std::array<float,8192> reflections{};
    std::uint32_t noiseState=0xb1269a37u;
    unsigned cursor=0;
    float air=0,room=0,gain=0,wash=0,slip=0,low=0,mid=0,boom=0,side=0,late=0,diffuse=0;
    float noise() {
        noiseState^=noiseState<<13;noiseState^=noiseState>>17;noiseState^=noiseState<<5;
        return float(noiseState>>8)*(1.f/8388608.f)-1.f;
    }
    static std::int16_t pcm(float v) {
        // Smooth conservative limiter. Maximum output is below -5 dBFS.
        return std::int16_t(17600.f*v/std::sqrt(1.f+v*v));
    }
    float tap(unsigned delay) const {return reflections[(cursor-delay)&8191u];}
public:
    void render(std::int16_t* dst,int frames,const Frame& target) {
        // Avoid generating any sound while waiting in the menu.
        if(target.gain<=0 && gain<.000001f){
            if(gain!=0)*this=Synth{};
            for(int i=0;i<frames*2;++i)dst[i]=0;
            return;
        }
        constexpr float detune[]={.995f,1.003f,.999f,1.006f};
        constexpr float width[]={-.24f,.24f,.16f,-.16f};
        for(int j=0;j<frames;++j) {
            gain+=.00165f*(target.gain-gain);
            room+=.00035f*(target.room-room);
            air+=.001f*(target.air-air);slip+=.0018f*(target.slip-slip);
            wash+=.0016f*(target.wash-wash);
            const float white=noise();
            low+=.032f*(white-low); mid+=.215f*(white-mid);
            boom+=.009f*(white-boom); side+=.060f*(noise()-side);
            float body=0, stereo=0,load=0;
            for(int i=0;i<4;++i){
                auto& rotor=rotors[i];
                // The physics engine already models motor lag. A short
                // interpolation prevents stepped pitch at low video FPS.
                rotor.s+=.0036f*(target.motor[i]-rotor.s);
                const float m=rotor.s;
                const float flicker=1.f+(.008f+.017f*slip+.04f*wash)*low+.002f*side*width[i];
                rotor.p+=m*target.shaftHz*detune[i]*flicker/SampleHz;
                if(rotor.p>=1.f)rotor.p-=1.f;
                if(m<.004f)continue;
                const float a=6.28318531f*rotor.p;
                const float shaft=std::sin(a);
                const float blade=std::sin(3.f*a+.07f*shaft+.25f*low);
                const float edge=std::sin(6.f*a+.41f)+.44f*std::sin(9.f*a+.8f);
                const float level=m*(.89f+.11f*m);
                const float tone=level*(.138f*shaft+.275f*blade+.082f*edge+
                    .052f*std::sin(7.f*a+.45f*blade)+(.17f+.12f*slip)*blade*(mid-low));
                body+=tone;stereo+=width[i]*tone;load+=level*.25f;
            }
            const float wind=.075f+.97f*air+.29f*slip+.39f*wash;
            body+=wind*(.87f*(low-boom)+.92f*boom)+(.28f*air+.31f*load)*(mid-low);
            stereo+=.19f*wind*side;
            // Unequal wall returns at 23/37 ms and a damped diffuse tail.
            const float l=tap(1109),r=tap(1789);
            late+=.18f*(tap(3947)-late);
            diffuse+=.105f*(tap(6353)-diffuse);
            reflections[cursor]=room*(body+.29f*late+.22f*diffuse);
            cursor=(cursor+1u)&8191u;
            const float tail=.15f*late+.13f*diffuse;
            const float out=.86f*gain;
            *dst++=pcm(out*(body-stereo+room*(.17f*l+.05f*r+tail)));
            *dst++=pcm(out*(body+stereo+room*(.06f*l+.16f*r+tail)));
        }
    }
};
}

#if defined(WITH_ENGINE) && WITH_ENGINE
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeLock.h"
namespace rl::audio {
class EngineSound {
    // Deferred audio callbacks retain only the synth and copied fields.
    // No reference to a pawn, its flight state or stack survives Update.
    struct Stream {
        FCriticalSection Mutex;
        Frame Values{};
        Synth DSP;
    };
    TSharedPtr<Stream,ESPMode::ThreadSafe> Channel;
public:
    void Start(AActor* Owner,TObjectPtr<UAudioComponent>& Speaker,TObjectPtr<USoundWaveProcedural>& Wave) {
        if(!Owner || Channel.IsValid())return;
        Channel=MakeShared<Stream,ESPMode::ThreadSafe>();
        Wave=NewObject<USoundWaveProcedural>(Owner);
        Wave->SetSampleRate(SampleHz); Wave->NumChannels=2;
        Wave->Duration=10000.f; Wave->bLooping=false;
        Wave->OnSoundWaveProceduralUnderflow.BindLambda([State=Channel](USoundWaveProcedural* Source,int32 Required){
            Frame Target;
            { FScopeLock Lock(&State->Mutex); Target=State->Values; }
            std::array<std::int16_t,1024> Block;
            for(int32 Remaining=Required;Remaining>=2;){
                const int32 Count=FMath::Min(Remaining,1024)&~1;
                State->DSP.render(Block.data(),Count/2,Target);
                Source->QueueAudio(reinterpret_cast<const uint8*>(Block.data()),Count*int32(sizeof(std::int16_t)));
                Remaining-=Count;
            }
        });
        Speaker=NewObject<UAudioComponent>(Owner);
        Speaker->bAutoActivate=false;
        Speaker->bAutoDestroy=false;
        Speaker->bStopWhenOwnerDestroyed=true;
        Speaker->bAllowSpatialization=false;
        Speaker->RegisterComponent();
        Speaker->SetSound(Wave.Get());
        Speaker->Play();
    }
    void Update(const Flight& Model,bool Active,float Volume=.65f) {
        if(!Channel.IsValid())return;
        const Frame Target=observe(Model,Active,Volume);
        FScopeLock Lock(&Channel->Mutex);Channel->Values=Target;
    }
    void Stop(UAudioComponent* Speaker){
        if(Speaker)Speaker->Stop();
        Channel.Reset();
    }
};
}
#endif
