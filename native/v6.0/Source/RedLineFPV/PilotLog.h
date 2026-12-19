#pragma once

#include "CoreMinimal.h"
#include "FlightCore.h"
#include "HAL/PlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

// Private, opt-in, game-thread CSV. Only records live flight frames. Timing
// starts at the WinMM poll and cannot include radio firmware, USB transport,
// or driver queuing before that poll. The mixer requests thrust in newtons.
class FRedLinePilotLog
{
    struct FMix
    {
        double At;
        rl::Vec4 Forces;
    };
    // Advance caps accumulated work to 80 ms plus less than one tick.
    FMix Commands[40]{};
    int32 Count=0, Frame=0;
    bool bOverflow=false, bUSB=false;
    double Origin=0, PollBegin=0, Sample=0, FrameMs=0;
    rl::Sticks Sticks{};
    TUniquePtr<IFileHandle> File;
    TArray<uint8> Pending;
    inline static thread_local FRedLinePilotLog* Observer=nullptr;
    void (*Previous)(const rl::Vec4&)=nullptr;

    static void OnMix(const rl::Vec4& Forces)
    {
        const double Time=FPlatformTime::Seconds();
        auto& Log=*Observer;
        if(Log.Count<int32(UE_ARRAY_COUNT(Log.Commands)))
            Log.Commands[Log.Count++]={Time,Forces};
        else Log.bOverflow=true;
    }
    bool Drain()
    {
        if(Pending.IsEmpty())return true;
        if(!File->Write(Pending.GetData(),Pending.Num()))return false;
        Pending.Reset();
        return true;
    }
    void Append(const FString& Row)
    {
        FTCHARToUTF8 Bytes(*Row);
        Pending.Append(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length());
    }
    double Ms(double Time)const{return (Time-Origin)*1000.;}

public:
    ~FRedLinePilotLog(){Stop();}
    bool Active()const{return File.IsValid();}
    bool CanCapture(bool bRadio)const{return Active() && (!bRadio || Sample>=Origin);}
    bool Start()
    {
        if(Active())return true;
        FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA"));
        FPaths::NormalizeDirectoryName(Root);
        if(Root.IsEmpty() || FPaths::IsRelative(Root) || Root.StartsWith(TEXT("//")) ||
           Root.Contains(TEXT("/OneDrive")))return false;
        const FString Directory=Root/TEXT("RedLineFPV/PilotLogs");
        IPlatformFile& Disk=FPlatformFileManager::Get().GetPlatformFile();
        if(!Disk.CreateDirectoryTree(*Directory))return false;
        const FString Path=Directory/(TEXT("Flight-")+FGuid::NewGuid().ToString()+TEXT(".csv"));
        File.Reset(Disk.OpenWrite(*Path));
        if(!Active())return false;
        Pending.Reset(73728);
        Append(TEXT("frame,frame_ms,input,poll_begin_ms,sample_ms,roll,pitch,yaw,throttle,mix_index,mix_ms,sample_to_mix_ms,fl_N,fr_N,rr_N,rl_N\n"));
        if(!Drain()){File.Reset();return false;}
        Frame=0;
        Origin=FPlatformTime::Seconds();
        PollBegin=Sample=0.;
        return true;
    }
    bool Stop()
    {
        if(!Active())return true;
        const bool bOK=Drain() && File->Flush();
        File.Reset();
        Pending.Empty();
        return bOK;
    }
    void StampPoll(double Begin,double End)
    {
        PollBegin=Begin;
        Sample=End;
    }
    void BeginFrame(double Delta,const rl::Sticks& Input,bool bRadio)
    {
        bUSB=bRadio;
        // Keyboard frames are distinctly labelled. Only the four normalized
        // controls enter the file, never hardware IDs, calibration or keys.
        if(!bUSB)PollBegin=Sample=FPlatformTime::Seconds();
        Sticks=Input;
        FrameMs=Delta*1000.;
        ++Frame;
        Count=0;
        bOverflow=false;
        Previous=rl::onMotorMix;
        Observer=this;
        rl::onMotorMix=&OnMix;
    }
    bool EndFrame()
    {
        rl::onMotorMix=Previous;
        Observer=nullptr;
        // Serialize only after observing all ticks. For poll-to-first-command
        // distributions use mix_index=0. Subsequent rows share one sample.
        const FString Prefix=FString::Printf(
            TEXT("%d,%.6f,%s,%.6f,%.6f,%.7f,%.7f,%.7f,%.7f,"),
            Frame,FrameMs,bUSB?TEXT("usb"):TEXT("keys"),Ms(PollBegin),Ms(Sample),
            Sticks.roll,Sticks.pitch,Sticks.yaw,Sticks.throttle);
        if(Count==0)Append(Prefix+TEXT(",,,,,,\n"));
        for(int32 I=0;I<Count;++I)
        {
            const auto& M=Commands[I];
            const auto& F=M.Forces;
            Append(Prefix+FString::Printf(TEXT("%d,%.6f,%.6f,%.7f,%.7f,%.7f,%.7f\n"),
                I,Ms(M.At),(M.At-Sample)*1000.,F[0],F[1],F[2],F[3]));
        }
        PollBegin=Sample=0.;
        if(bOverflow || (Pending.Num()>=65536 && !Drain()))
        {
            File.Reset();
            Pending.Empty();
            return false;
        }
        return true;
    }
};
