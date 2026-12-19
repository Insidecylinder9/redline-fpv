#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Raw WinMM values are normalized to [-1, 1]. Endpoints may be inverted
// and the two sides of a self-centering stick need not have equal travel.
namespace RedLineRadio
{
using Positions = std::array<double,6>;
struct Axis
{
    int Index=-1;
    double Center=0, Positive=0, Negative=0;
};
using Axes = std::array<Axis,4>;

inline bool Valid(const Axes& Map)
{
    unsigned Used=0;
    for (int I=0; I<4; ++I)
    {
        const auto& A=Map[I];
        if (A.Index<0 || A.Index>=6 || (Used & (1u<<A.Index))) return false;
        Used|=(1u<<A.Index);
        for (double V:{A.Center,A.Positive,A.Negative}) if(!std::isfinite(V)||std::abs(V)>1.0) return false;
        if (!I)
        {
            if(std::abs(A.Center-A.Negative)>.15 || std::abs(A.Positive-A.Negative)<.75) return false;
        }
        else if ((A.Positive-A.Center)*(A.Negative-A.Center)>=0 ||
                 std::min(std::abs(A.Positive-A.Center),std::abs(A.Negative-A.Center))<.35) return false;
    }
    return true;
}

inline double Signed(const Axis& A,double Value)
{
    const double D=Value-A.Center;
    const double Unit=D*(A.Positive-A.Center)>=0 ? D/(A.Positive-A.Center) : -D/(A.Negative-A.Center);
    constexpr double Dead=.012;
    const double Magnitude=std::clamp((std::abs(Unit)-Dead)/(1.-Dead),0.,1.);
    return Unit<0 ? -Magnitude : Magnitude;
}
inline double Throttle(const Axis& A,double Value)
{
    return std::clamp((Value-A.Negative)/(A.Positive-A.Negative),0.,1.);
}

enum class CaptureResult { Ok, Multiple, InUse, Short, Opposite, Idle, Invalid };
inline CaptureResult Record(int Step,Axes& Map,const Positions& Rest,const Positions& Raw)
{
    if(Step<1 || Step>9) return CaptureResult::Invalid;
    if(Step==9)
    {
        if (!Valid(Map)) return CaptureResult::Invalid;
        if (Throttle(Map[0],Raw[Map[0].Index])>.06) return CaptureResult::Idle;
        for(int I=1;I<=3;++I)
            if(std::abs(Signed(Map[I],Raw[Map[I].Index]))>.10) return CaptureResult::Idle;
        return CaptureResult::Ok;
    }
    const int Channel=(Step-1)/2;
    auto& A=Map[Channel];
    if(Step&1)
    {
        int Best=0;
        for(int J=1;J<6;++J)
            if(std::abs(Raw[J]-Rest[J])>std::abs(Raw[Best]-Rest[Best])) Best=J;
        for(int J=0;J<6;++J)
            if(J!=Best && std::abs(Raw[J]-Rest[J])>.18) return CaptureResult::Multiple;
        if(std::abs(Raw[Best]-Rest[Best])<(Channel?.35:.75)) return CaptureResult::Short;
        for(int J=0;J<Channel;++J) if(Map[J].Index==Best) return CaptureResult::InUse;
        A={Best,Rest[Best],Raw[Best],0};
    }
    else
    {
        if(A.Index<0 || A.Index>=6) return CaptureResult::Invalid;
        for(int J=0;J<6;++J)
            if(J!=A.Index && std::abs(Raw[J]-Rest[J])>.18) return CaptureResult::Multiple;
        const double Value=Raw[A.Index];
        if(!Channel ? (std::abs(Value-A.Center)>.15 || std::abs(Value-A.Positive)<.75) :
            ((Value-A.Center)*(A.Positive-A.Center)>=0 || std::abs(Value-A.Center)<.35))
            return CaptureResult::Opposite;
        A.Negative=Value;
    }
    return CaptureResult::Ok;
}
}
