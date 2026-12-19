#pragma once
#include "DisplayMeter.h"
// Only active on explicit Corvid proof runs. Normal play reads no traces.
struct FRouteProof
{
    FDisplayMeter Display;
    bool bTiming=false, bReady=false, bFinished=false;
    int32 Pass=0, Drain=0;
    struct FSample { rl::Vec3 Pos; RedLineRadio::Positions Raw; bool Event; };
    TArray<FSample> Samples;
    FRotorRadio Virtual;
    FString Label,Report,Events;
    bool bFilm=false,bBench=false;
    int32 Warm=330, At=0, Frame=0, Requested=0, Saved=0;
    double Last=0, Debt=0, PeakError=0;
    rl::Sticks Controls{};
    inline static thread_local double MixTime=0;
    static void Stamp(const rl::Vec4&){MixTime=FPlatformTime::Seconds();}
    bool Active()const{return bBench||bFilm;}
    void Start()
    {
        bFilm=FParse::Param(FCommandLine::Get(),TEXT("RedLineFilmRun"));
        bBench=!bFilm && FParse::Param(FCommandLine::Get(),TEXT("RedLineBench"));
        bTiming=bBench && FParse::Param(FCommandLine::Get(),TEXT("RedLineDisplay"));
        if(!Active())return;
        TArray<FString> Rows;
        if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectSavedDir()/TEXT("route.csv"))) ||
           Rows.Num()<3||Rows.Num()>100000)UE_LOG(LogTemp,Fatal,TEXT("Invalid flight trace"));
        for(int32 I=1;I<Rows.Num();++I)
        {
            TArray<FString> A; Rows[I].ParseIntoArray(A,TEXT(","),false);
            if(A.Num()!=26||FCString::Atoi(*A[1])!=I-1)UE_LOG(LogTemp,Fatal,TEXT("Invalid virtual stick row"));
            if(I==1)Label=A[0];
            auto& Row=Samples.AddDefaulted_GetRef();
            for(int32 K=0;K<3;++K)Row.Pos[K]=FCString::Atod(*A[K+3]);
            for(int32 K=0;K<4;++K)
            {
                double V=FCString::Atod(*A[K+21]);
                if(!FMath::IsFinite(V)||FMath::Abs(V)>1.)UE_LOG(LogTemp,Fatal,TEXT("Axis out of range"));
                Row.Raw[K]=V;
            }
            Row.Event=A[25]==TEXT("1");
        }
        Virtual.bReady=true;
        for(int32 I=0;I<4;++I)Virtual.Axis[I]={I,I?0.:-1.,1.,-1.};
        if(!RedLineRadio::Valid(Virtual.Axis)||!Samples[0].Event||Samples[0].Raw[0]>-.99)
            UE_LOG(LogTemp,Fatal,TEXT("Radio calibration or idle check failed"));
        Report=TEXT("frame,frame_ms,tick,x_m,y_m,z_m,max_position_error_m,impacts,crash,width,height\n");
        Events=TEXT("tick,virtual_event_to_mixer_us\n");
        Report.Reserve(4500000); Events.Reserve(650000);
        if(bFilm)
        {
            Warm=150;
            UGameViewportClient::OnScreenshotCaptured().AddLambda([this](int32 W,int32 H,const TArray<FColor>& Pixels)
            {
                const auto File=FPaths::ProjectSavedDir()/TEXT("Frames")/FString::Printf(TEXT("%04d.bgra"),Saved);
                if(W!=1920||H!=1080||!FFileHelper::SaveArrayToFile(TArrayView<const uint8>(
                    reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)),*File))
                    UE_LOG(LogTemp,Fatal,TEXT("Proof frame failed"));
                ++Saved;
            });
        }
    }
    template<typename T> void Run(T& S, double Now, FIntPoint Size)
    {
        if(bFinished||(bFilm && Saved!=Requested))return;
        if(bTiming && !bReady && S.Readiness.ElapsedSeconds()>=.25)
        {
            bReady=Display.Start();
            if(!bReady)UE_LOG(LogTemp,Fatal,TEXT("No native viewport for present timing"));
        }
        if(bTiming && Pass==0 ? (!S.Readiness.IsReady() || S.Readiness.JustReady()) : (Warm-->0)){
            if(bReady)Display.Record(-1,Frame,0,0.,0.,0.);
            Last=Now;return;
        }
        const double Dt=Now-Last; Last=Now;
        const auto& F=S.Sim;
        if(Frame>0 && bBench && Drain==0)
            Report+=FString::Printf(TEXT("%d,%.6f,%d,%.5f,%.5f,%.5f,%.9f,%d,%d,%d,%d\n"),
                      Frame,Dt*1000,At,F.pos[0],F.pos[1],F.pos[2],PeakError,int32(F.impacts),int32(F.crash),Size.X,Size.Y);
        if(At==Samples.Num()-1)
        {
            if(bTiming && Drain++<12){Display.Record(-1,Frame,At,0.,0.,0.);return;}
            if(bTiming && Pass<3)
            {
                ++Pass;S.Reset();At=Frame=Drain=0;Warm=85;Debt=PeakError=0.;
                Controls={};
                Display.Record(-1,0,0,0.,0.,0.);
                return;
            }
            bFinished=true;
            if(bTiming)
            {
                const bool bMatched=Display.Save();
                const bool bBootLog=S.Readiness.Save();
                if(!bMatched||!bBootLog)UE_LOG(LogTemp,Fatal,TEXT("Failed present log or boot log"));
            }
            if(!FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||
               !FFileHelper::SaveStringToFile(Events,*(FPaths::ProjectSavedDir()/TEXT("events.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
                UE_LOG(LogTemp,Fatal,TEXT("Cannot save measurement logs"));
            FPlatformMisc::RequestExit(false);return;
        }
        Debt+=bFilm?8.0:Dt*480.;
        double EventTime=0.,TickTime=0.,MotorTime=0.;
        while(Debt>=1. && At+1<Samples.Num())
        {
            const auto& R=Samples[At];
            double T0=0.;
            if(R.Event)
            {
                rl::onMotorMix=&Stamp;
                T0=FPlatformTime::Seconds();
                Virtual.Raw=R.Raw;
                Controls=Virtual.Read();
            }
            if(R.Event && bTiming && !EventTime){EventTime=T0;TickTime=FPlatformTime::Seconds();}
            S.Sim.step(Controls,S.Solids);
            if(R.Event)
            {
                rl::onMotorMix=nullptr;
                if(!MotorTime)MotorTime=MixTime;
                Events+=FString::Printf(TEXT("%d,%.6f\n"),At,1e6*(MixTime-T0));
            }
            ++At;Debt-=1.;
            if(S.ZoneStep()||F.crash)UE_LOG(LogTemp,Fatal,TEXT("Flight diverged at tick %d"),At);
            const auto& P=Samples[At].Pos;
            PeakError=FMath::Max(PeakError,std::hypot(P[0]-F.pos[0],P[1]-F.pos[1],P[2]-F.pos[2]));
            if(F.steps%8==0){S.Memory.push_back(F);if(S.Memory.size()>3601)S.Memory.pop_front();}
        }
        if(bFilm){++Requested;FScreenshotRequest::RequestScreenshot(false);}
        if(bTiming)Display.Record(Pass,Frame,At,EventTime,TickTime,MotorTime);
        ++Frame;
    }
};
