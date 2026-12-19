#pragma once

#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderPipelineCache.h"

// Game-thread only. Opens permission to REQUEST launch. Never queues a
// request, changes throttle, pauses the player or starts a flight itself.
// Live play and the first windowed benchmark pass use the same thresholds.
class FStartReadiness
{
    static constexpr double MinimumSeconds = 3.0;
    static constexpr double MaximumSeconds = 6.0;
    static constexpr double QuietSeconds = .600;
    static constexpr double HitchSeconds = .033;
    static constexpr int32 MinimumStableFrames = 18;

    struct FStartupRow
    {
        uint64 Counter;
        double At, Elapsed, Interval, Quiet;
        uint32 Remaining;
        int32 Stable;
        bool bHitch, bReady, bTimeout;
    };
    TArray<FStartupRow> Samples;
    // Resets and pad changes leave this object alone. A later level load
    // during the same live session must not repeat the boot delay either.
    inline static bool bLiveBootComplete=false;
    bool bStarted=false, bReady=false, bJustReady=false, bTimeout=false;
    double First=0., Last=0., QuietFrom=0.;
    int32 Stable=0;

public:
    bool IsReady() const {return bReady;}
    bool JustReady() const {return bJustReady;}
    bool TimedOut() const {return bTimeout;}
    double ElapsedSeconds() const {return Last-First;}

    // Supply FPlatformTime::Seconds at the top of the first local pilot Tick,
    // then every tick. Never pass scaled, simulated or clamped game delta.
    void Tick(double Now, bool bEnabled, bool bCapture, bool bLoadingGarage=false)
    {
        bJustReady=false;
        if(bReady)return;
        if(!bEnabled || (!bCapture && !bLoadingGarage && bLiveBootComplete))
        {
            bReady=true;
            return;
        }
        const bool bInitial=!bStarted;
        if(bInitial)
        {
            bStarted=true;
            First=Last=QuietFrom=Now;
            if(bCapture)Samples.Reserve(4096);
        }
        const double Interval=Now-Last;
        Last=Now;
        const uint32 Remaining=FShaderPipelineCache::NumPrecompilesRemaining();
        const bool bHitch=Interval>HitchSeconds;
        if(bInitial || bHitch || Interval<=0. || Remaining>0)
        {
            Stable=0;
            QuietFrom=Now;
        }
        else ++Stable;
        const double Quiet=Now-QuietFrom;
        const double Elapsed=ElapsedSeconds();
        const bool bSettled=Elapsed>=MinimumSeconds && Quiet>=QuietSeconds &&
                            Stable>=MinimumStableFrames && Remaining==0;
        // The first tick on or after the deadline always releases the gate,
        // including on low-end systems running below 30 frames per second.
        bTimeout=!bSettled && Elapsed>=MaximumSeconds && (!bLoadingGarage || Remaining==0);
        bReady=bSettled || bTimeout;
        bJustReady=bReady;
        if(bReady && !bCapture)bLiveBootComplete=true;
        if(bCapture)
            Samples.Add(FStartupRow{GFrameCounter,Now,Elapsed,Interval,Quiet,Remaining,Stable,
                                    bHitch,bReady,bTimeout});
    }

    // Call only after the final measured pass. No files in normal play.
    // These are pilot tick intervals, distinct from the native Present log.
    bool Save() const
    {
        if(Samples.IsEmpty())return false;
        FString Csv=TEXT("startup_frame,game_counter,wall_s,elapsed_s,interval_ms,precompiles_remaining,stable_frames,quiet_s,hitch,ready,timed_out\n");
        Csv.Reserve(256+Samples.Num()*112);
        for(int32 I=0;I<Samples.Num();++I)
        {
            const auto& R=Samples[I];
            // No preceding local tick exists for the first sample.
            const FString Dt=I?FString::Printf(TEXT("%.6f"),R.Interval*1000.):FString();
            Csv+=FString::Printf(TEXT("%d,%llu,%.9f,%.9f,%s,%u,%d,%.9f,%d,%d,%d\n"),
                I,static_cast<unsigned long long>(R.Counter),R.At,R.Elapsed,*Dt,
                R.Remaining,R.Stable,R.Quiet,int32(R.bHitch),int32(R.bReady),int32(R.bTimeout));
        }
        return FFileHelper::SaveStringToFile(Csv,*(FPaths::ProjectSavedDir()/TEXT("startup.csv")),
                                             FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
};
