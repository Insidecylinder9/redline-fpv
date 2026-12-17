// c++ -std=c++17 radio.cpp -o radio-test
// Pure stick-capture checks. No device, settings file or UE installation needed.
#include "../Source/RedLineFPV/RadioCalibration.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace RedLineRadio;

int main()
{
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
