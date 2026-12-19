// c++ -std=c++17 radio.cpp -o radio-test
// Pure stick-capture checks. No device, settings file or UE installation needed.
#include "../Source/RedLineFPV/RadioCalibration.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
using namespace RedLineRadio;

// Optional input is the four saved Axis values via stdin. Never store a
// transmitter ID or personal calibration in the binary or the test output.
static bool CheckSaved()
{
    Axes Saved{};
    for (auto& A : Saved)
    {
        std::string Raw;
        if (!std::getline(std::cin,Raw)) return false;
        std::istringstream Fields(Raw);
        char X,Y,Z;
        if (!(Fields >> A.Index >> X >> A.Center >> Y >> A.Positive >> Z >> A.Negative)) return false;
        char Canonical[128]{};
        // Match FRotorRadio::Load's exact decimal round trip.
        std::snprintf(Canonical,sizeof Canonical,"%d,%.7f,%.7f,%.7f",A.Index,A.Center,A.Positive,A.Negative);
        if (Raw!=Canonical) return false;
    }
    if (!Valid(Saved)) return false;
    // Model the 16-bit WinMM full scale and sample simultaneous six-axis reports.
    auto Quantize=[](double V) { return std::round((V+1.)*32767.5)/32767.5-1.; };
    Positions Rest{};
    for (const auto& A : Saved) Rest[A.Index]=Quantize(A.Center);
    if (Record(9,Saved,Rest,Rest)!=CaptureResult::Ok) return false;
    auto Read=[&](int I,const Positions& Values)
    {
        const auto& A=Saved[I];
        return I ? Signed(A,Values[A.Index]) : Throttle(A,Values[A.Index]);
    };
    if (Read(0,Rest)>.06) return false;
    for (int C=0; C<4; ++C)
    {
        const auto& A=Saved[C];
        double Previous=-2.;
        for (int N=C ? -100 : 0; N<=100; ++N)
        {
            auto Sample=Rest;
            const double T=N*.01;
            const double V=C ? A.Center+std::abs(T)*((T>=0 ? A.Positive : A.Negative)-A.Center)
                              : A.Negative+T*(A.Positive-A.Negative);
            Sample[A.Index]=Quantize(V);
            const double Out=Read(C,Sample);
            if (!std::isfinite(Out) || Out<Previous || std::abs(Out-T)>(C ? .0121 : .0001)) return false;
            Previous=Out;
            for (int J=0;J<4;++J)
                if (C!=J && Read(J,Sample)!=Read(J,Rest)) return false;
            if (N==100 && Record(9,Saved,Rest,Sample)!=CaptureResult::Idle) return false;
        }
    }
    std::cout << "PASS saved calibration, 704 simulated WinMM reports, idle interlock and axis isolation\n";
    return true;
}

int main(int argc,char** argv)
{
    if (argc!=1) return argc==2 && std::string(argv[1])=="--saved-calibration" && CheckSaved() ? 0 : 1;
    using R=CaptureResult;
    const Positions Low={.00197,-.00002,-.99609,-1.,-1.,-.00002};
    const int Channels[]={2,0,1,5};
    const double High[]={1.,.98434,1.,-1.};
    const double Other[]={-.99609,-.99121,-1.,.97552};
    Axes Map{};
    assert(!Valid(Map));
    assert(Record(9,Map,Low,Low)==R::Invalid);
    for(int C=0;C<4;++C)
    {
        const int Step=2*C+1;
        auto Sample=Low;
        assert(Record(Step,Map,Low,Sample)==R::Short);
        if(C>0)
        {
            Sample[2]=1.;
            assert(Record(Step,Map,Low,Sample)==R::InUse);
            Sample=Low;
        }
        Sample[Channels[C]]=High[C];
        Sample[4]=1.;
        assert(Record(Step,Map,Low,Sample)==R::Multiple);
        Sample[4]=-1.;
        assert(Record(Step,Map,Low,Sample)==R::Ok);
        assert(Record(Step+1,Map,Low,Sample)==R::Opposite);
        Sample[Channels[C]]=Other[C];
        Sample[4]=1.;
        assert(Record(Step+1,Map,Low,Sample)==R::Multiple);
        Sample[4]=-1.;
        assert(Record(Step+1,Map,Low,Sample)==R::Ok);
    }
    assert(Record(9,Map,Low,Low)==R::Ok && Valid(Map));
    auto Sample=Low;
    Sample[2]=0.;
    assert(Record(9,Map,Low,Sample)==R::Idle);
    Sample=Low;
    Sample[0]=.15;
    assert(Record(9,Map,Low,Sample)==R::Idle);
    for(int I=0;I<4;++I)
    {
        const auto& A=Map[I];
        assert(A.Index==Channels[I]);
        if(I==0)
        {
            assert(Throttle(A,A.Negative)==0. && Throttle(A,A.Positive)==1.);
            auto Inverted=A;
            std::swap(Inverted.Positive,Inverted.Negative);
            assert(Throttle(Inverted,A.Negative)==1. && Throttle(Inverted,A.Positive)==0.);
        }
        else
        {
            assert(Signed(A,A.Center)==0. && Signed(A,A.Center+.004)==0.);
            assert(Signed(A,A.Positive)==1. && Signed(A,A.Negative)==-1.);
        }
        for(double V:{std::numeric_limits<double>::quiet_NaN(),2.,-1.5})
        {
            auto Broken=Map;
            Broken[I].Positive=V;
            assert(!Valid(Broken));
        }
        auto Duplicate=Map;
        Duplicate[I].Index=Map[(I+1)%4].Index;
        assert(!Valid(Duplicate));
    }
    std::cout << "PASS Pocket endpoints, center/deadband, inversion, interlocks and invalid profiles\n";
}
