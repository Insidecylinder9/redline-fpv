#include "RotorRadio.h"
#include "Misc/ConfigCacheIni.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <mmsystem.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
bool SampleJoystick(int32 Id, FRotorRadio::FPositions& Positions)
{
#if PLATFORM_WINDOWS
    JOYINFOEX Axes{};
    Axes.dwSize = sizeof(Axes);
    Axes.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(Id, &Axes) != JOYERR_NOERROR) return false;
    const unsigned long Values[6] = {Axes.dwXpos, Axes.dwYpos, Axes.dwZpos, Axes.dwRpos, Axes.dwUpos, Axes.dwVpos};
    for (int32 I=0; I<6; ++I) Positions[I] = Values[I]/32767.5 - 1.0;
    return true;
#else
    return false;
#endif
}

std::vector<FRotorRadio::FDevice> FindJoysticks()
{
    std::vector<FRotorRadio::FDevice> Result;
#if PLATFORM_WINDOWS
    const int32 Count = FMath::Min(16,static_cast<int32>(joyGetNumDevs()));
    for (int32 Id=0; Id<Count; ++Id)
    {
        FRotorRadio::FDevice Candidate;
        if (!SampleJoystick(Id,Candidate.Positions)) continue;
        JOYCAPSW Caps{};
        if (joyGetDevCapsW(Id,&Caps,sizeof(Caps)) != JOYERR_NOERROR || Caps.wNumAxes < 4) continue;
        Candidate.Id = Id;
        Candidate.Profile = FString::Printf(TEXT("RedLineFPV.Radio.%u.%u.%u.%d"), static_cast<uint32>(Caps.wMid),
            static_cast<uint32>(Caps.wPid),static_cast<uint32>(Caps.wNumAxes),Id);
        Result.push_back(Candidate);
    }
#endif
    return Result;
}
}

void FRotorRadio::Disconnect()
{
    bReady = false;
    Device = INDEX_NONE;
    Stage = -1;
    Hardware.Reset();
    Candidates.clear();
    bAmbiguous=false;
}

bool FRotorRadio::Poll(bool bRescan)
{
    if (Stage==1)
    {
        // The first full-throttle sweep identifies the pilot's radio, even
        // when a gamepad occupies an earlier Windows joystick slot.
        double Best=-1;
        int32 Moving=0;
        for (const auto& Candidate:Candidates)
        {
            FPositions Current{};
            if(!SampleJoystick(Candidate.Id,Current))continue;
            double Travel=0;
            for(int32 J=0;J<6;++J)Travel=FMath::Max(Travel,FMath::Abs(Current[J]-Candidate.Positions[J]));
            if(Travel>=.75)++Moving;
            if(Travel<=Best)continue;
            Best=Travel; Device=Candidate.Id; Hardware=Candidate.Profile;
            Raw=Current; Rest=Candidate.Positions;
        }
        bAmbiguous=Moving>1;
        if(Best>=0)return true;
    }
    else if (Device!=INDEX_NONE && (bReady || Stage>=0 || !bRescan))
    {
        if(SampleJoystick(Device,Raw))return true;
    }
    else
    {
        if(Preferred.IsEmpty() && GConfig)
            GConfig->GetString(TEXT("RedLineFPV.Radio"),TEXT("Selected"),Preferred,GGameUserSettingsIni);
        const auto Found=FindJoysticks();
        for(const auto& Candidate:Found)
        {
            if(!Preferred.IsEmpty() && Candidate.Profile!=Preferred)continue;
            Hardware=Candidate.Profile;
            if(!Load())continue;
            Device=Candidate.Id; Raw=Candidate.Positions;
            Preferred=Hardware; bReady=true;
            return true;
        }
        if(!Found.empty())
        {
            // An uncalibrated device can be selected with C. Never hand a
            // disconnected transmitter's live flight to a different device.
            Device=Found.front().Id; Hardware=Found.front().Profile;
            Raw=Found.front().Positions; bReady=false;
            return true;
        }
    }
    Disconnect();
    return false;
}

bool FRotorRadio::Valid() const
{
    for (int32 I=0; I<4; ++I)
    {
        const auto& A=Axis[I];
        if (A.Index<0 || A.Index>=6 || !FMath::IsFinite(A.Center) || !FMath::IsFinite(A.Positive) || !FMath::IsFinite(A.Negative)) return false;
        if (FMath::Abs(A.Positive-A.Negative)<.55) return false;
        if (I && ((A.Positive-A.Center)*(A.Negative-A.Center) >= 0 ||
            FMath::Min(FMath::Abs(A.Positive-A.Center),FMath::Abs(A.Negative-A.Center))<.17)) return false;
        for (int32 J=0; J<I; ++J) if (Axis[J].Index==A.Index) return false;
    }
    return true;
}

bool FRotorRadio::Load()
{
    if (!GConfig) return false;
    for (int32 I=0; I<4; ++I)
    {
        FString Record;
        const FString Key=FString::Printf(TEXT("Axis%d"),I);
        if (!GConfig->GetString(*Hardware,*Key,Record,GGameUserSettingsIni)) return false;
        TArray<FString> V;
        Record.ParseIntoArray(V,TEXT(","),false);
        if (V.Num()!=4) return false;
        Axis[I]={FCString::Atoi(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]),FCString::Atod(*V[3])};
    }
    return Valid();
}
void FRotorRadio::Save() const
{
    if (!GConfig || !Valid()) return;
    GConfig->SetString(TEXT("RedLineFPV.Radio"),TEXT("Selected"),*Hardware,GGameUserSettingsIni);
    for (int32 I=0;I<4;++I)
    {
        const auto& A=Axis[I];
        const FString Key=FString::Printf(TEXT("Axis%d"),I);
        const FString Record=FString::Printf(TEXT("%d,%.7f,%.7f,%.7f"), A.Index,A.Center,A.Positive,A.Negative);
        GConfig->SetString(*Hardware,*Key,*Record,GGameUserSettingsIni);
    }
    GConfig->Flush(false,GGameUserSettingsIni);
}
void FRotorRadio::BeginCalibration()
{
    if (Device==INDEX_NONE) return;
    bReady=false;
    bAmbiguous=false;
    Candidates.clear();
    Stage=0;
    Status.Reset();
    for (auto& A:Axis) A=FAxis{};
}

void FRotorRadio::Capture()
{
    if (Stage<0 || Device==INDEX_NONE) return;
    Status.Reset();
    if (Stage==0)
    {
        Candidates=FindJoysticks();
        if(Candidates.empty()){Status=TEXT("Reconnect the transmitter");return;}
        ++Stage;
        return;
    }
    if (Stage==9)
    {
        for (const auto& A:Axis)
        {
            if (FMath::Abs(Raw[A.Index]-A.Center)>.15) { Status=TEXT("Return all sticks to their starting positions"); return; }
        }
        if (!Valid()) { BeginCalibration(); Status=TEXT("Mapping invalid. Retry with one axis at a time."); return; }
        Stage=-1; bReady=true; Preferred=Hardware; Save();
        return;
    }
    const int32 Channel=(Stage-1)/2;
    auto& A=Axis[Channel];
    if ((Stage&1)!=0)
    {
        if(Stage==1 && bAmbiguous){Status=TEXT("Move only the radio throttle");return;}
        int32 Best=0;
        for (int32 J=1;J<6;++J) if (FMath::Abs(Raw[J]-Rest[J])>FMath::Abs(Raw[Best]-Rest[Best])) Best=J;
        for (int32 J=0;J<6;++J) if (J!=Best && FMath::Abs(Raw[J]-Rest[J])>.18) { Status=TEXT("Move only the requested stick"); return; }
        for (int32 J=0;J<Channel;++J) if (Axis[J].Index==Best) { Status=TEXT("That axis is already in use"); return; }
        if (FMath::Abs(Raw[Best]-Rest[Best])<(Channel?.35:.75)) { Status=TEXT("Move the stick to its limit"); return; }
        A.Index=Best; A.Center=Rest[Best]; A.Positive=Raw[Best];
        if(Stage==1)Candidates.clear();
    }
    else
    {
        const double Value=Raw[A.Index];
        if (Channel==0 ? FMath::Abs(Value-A.Center)>.15 :
            ((Value-A.Center)*(A.Positive-A.Center)>=0 || FMath::Abs(Value-A.Center)<.35))
        { Status=TEXT("Move the same axis fully to the opposite side"); return; }
        A.Negative=Value;
    }
    ++Stage;
}

rl::Sticks FRotorRadio::Read() const
{
    if (!bReady) return {};
    const auto Signed=[this](int32 Index)
    {
        const auto& A=Axis[Index];
        const double D=Raw[A.Index]-A.Center;
        const double Unit=D*(A.Positive-A.Center)>=0 ? D/(A.Positive-A.Center) : -D/(A.Negative-A.Center);
        return FMath::Abs(Unit)<.01 ? 0. : FMath::Clamp(Unit,-1.,1.);
    };
    const auto& T=Axis[0];
    return {Signed(1),Signed(2),Signed(3),FMath::Clamp((Raw[T.Index]-T.Negative)/(T.Positive-T.Negative),0.,1.)};
}
