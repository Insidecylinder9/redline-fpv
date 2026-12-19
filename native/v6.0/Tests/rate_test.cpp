// Standalone C++17 test. Run rate_test.exe rates.csv and then
// python -X utf8 rate_reference.py rates.csv [rates.md].
#include "TuneRates.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>

using namespace rl::tune;

namespace {
int failures = 0;
void expect(bool ok, const char* name) {
    if (!ok) {
        std::cerr << "FAIL " << name << '\n';
        ++failures;
    }
}
bool closeTo(double a, double b) { return std::isfinite(a) && std::abs(a-b) < 1.e-6; }

void clipboardCases() {
    Rates rates;
    expect(valid(rates) && rates.kind == Kind::Actual, "initial Snap settings");
    expect(closeTo(dps(rates,0,1.),860.) && closeTo(dps(rates,2,-1.),-650.), "Snap limits");
    expect(closeTo(dps(rates,0,.5),181.46875), "Snap midpoint");
    expect(importRates(rates, "\xef\xbb\xbf# test\r\nset roll_srate=70\n"
                  "SET ROLL_RC_RATE = 100  # comment\rset roll_expo=0\r"
                  "set rates_type = BETAFLIGHT\nset unhandled_line = abc\nsave\n"),
           "type follows values, unrelated settings, text and line endings");
    expect(closeTo(dps(rates,0,1.),200./.3), "reference 666.667");
    expect(importRates(rates, "pitch_expo = 11\nset yaw_rate_limit=328\n"), "partial update");
    expect(rates.axis[1].expo==11 && rates.axis[0].max==70 && rates.axis[2].limit==328,
           "per-axis settings independent");
    const std::string before = exportRates(rates);
    for (const char* bad : {
            "save\nset unknown_field = 1", "set rates_type = RACEFLIGHT",
            "set rates_type = QUICK\nset rates_type = ACTUAL", "set roll_srate = 100",
            "set roll_rc_rate = 0", "set pitch_rc_rate=256", "set roll_expo=1.0",
            "set pitch_expo=25\nset yaw_expo = 101", "set yaw_expo=-1",
            "set rates_type=actual\nset roll_rc_rate=101", "set rates_type=actual\nset yaw_srate=201",
            "set pitch_rate_limit=199", "set roll_rate_limit=1999", "set quickrates_rc_expo = 5",
            "set yaw_srate = 9999999999999999999", "set roll_rc_rate 99", "set pitch_expo=",
            "set yaw_rc_rate = 45 trailing", "set roll_rc_rate=0\nset roll_rc_rate=55"}) {
        expect(!importRates(rates,bad), bad);
        expect(exportRates(rates)==before, "invalid import left profile unchanged");
    }
    expect(importRates(rates, "set rates_type=quick\nset quickrates_rc_expo = ON\nset roll_rc_rate = 255"),
           "Quick switch and expo flag");
    expect(rates.quickExpo && rates.axis[0].rc==255, "Quick assignment");
    expect(setKind(rates,Kind::Actual) && exportRates(rates)==exportRates(Rates{}), "reset across types");
    expect(adjust(rates,0,1,500) && rates.axis[0].max==200 && dps(rates,0,1.)==1998., "1998 endpoint");
    expect(adjust(rates,1,0,-500) && rates.axis[1].rc==1, "lower RC clamp");
    expect(adjust(rates,2,2,500) && rates.axis[2].expo==100, "expo clamp");
    expect(adjust(rates,0,3,-5000) && rates.axis[0].limit==200, "rate limit clamp");
    expect(!adjust(rates,-1,0,1) && !adjust(rates,0,7,1), "invalid edit");
    expect(dps(rates,0,std::numeric_limits<double>::quiet_NaN())==0. &&
           inverse(rates,2,std::numeric_limits<double>::infinity())==0., "nonfinite controls");
    expect(dps(rates,-1,1.)==0. && inverse(rates,3,2.)==0., "invalid axis");
    rates.kind = static_cast<Kind>(99);
    expect(!valid(rates) && exportRates(rates).empty(), "corrupt type");
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: rate_test.exe rates.csv\n";
        return 2;
    }
    clipboardCases();
    struct Case {Kind kind; const char* label; Axis axis; bool quickExpo;};
    constexpr Case cases[] = {
        {Kind::Actual, "ACTUAL", {20,86,54,1998}, false},
        {Kind::Actual, "ACTUAL", {20,65,40,1998}, false},
        {Kind::Actual, "ACTUAL", {7,67,0,1998}, false},
        {Kind::Actual, "ACTUAL", {1,200,100,1998}, false},
        {Kind::Actual, "ACTUAL", {100,42,75,701}, false},
        {Kind::Betaflight, "BETAFLIGHT", {100,70,0,1998}, false},
        {Kind::Betaflight, "BETAFLIGHT", {113,67,32,1998}, false},
        {Kind::Betaflight, "BETAFLIGHT", {217,20,42,1998}, false},
        {Kind::Betaflight, "BETAFLIGHT", {255,99,100,1300}, false},
        {Kind::Betaflight, "BETAFLIGHT", {1,0,100,200}, false},
        {Kind::Quick, "QUICK", {100,86,54,1998}, false},
        {Kind::Quick, "QUICK", {100,86,54,1998}, true},
        {Kind::Quick, "QUICK", {1,200,100,1998}, false},
        {Kind::Quick, "QUICK", {255,30,40,450}, true},
        {Kind::Quick, "QUICK", {134,115,0,1050}, false},
    };
    std::ofstream file(argv[1]);
    if (!file) return 2;
    file << "type,case,axis,rc,srate,expo,limit,quick_expo,stick,dps,inverse\n" << std::setprecision(17);
    int id=0;
    for (const auto& c : cases) {
        const int index=id%3;
        Rates rates=defaults(c.kind);
        rates.axis[index]=c.axis;
        rates.quickExpo=c.quickExpo;
        Rates decoded;
        const auto text=exportRates(rates);
        expect(valid(rates) && importRates(decoded,text) && exportRates(decoded)==text,"CLI round trip");
        double previous=-2000.;
        for (double x : {-1.,-.95,-.75,-.50,-.25,0.,.25,.50,.75,.95,1.}) {
            const double y=dps(rates,index,x), back=inverse(rates,index,y);
            expect(y>=previous && std::abs(y)<=c.axis.limit,"monotonic and bounded");
            expect(closeTo(y,-dps(rates,index,-x)), "odd symmetry");
            expect(closeTo(y,dps(rates,index,back)), "inverse setpoint replay");
            expect(closeTo(y,dps(decoded,index,x)), "same command after CLI import");
            file << c.label << ',' << id+1 << ',' << index << ',' << c.axis.rc << ',' << c.axis.max
                 << ',' << c.axis.expo << ',' << c.axis.limit << ',' << int(c.quickExpo)
                 << ',' << x << ',' << y << ',' << back << '\n';
            previous=y;
        }
        ++id;
    }
    file.close();
    if (!file) return 2;
    if (failures) return 1;
    std::cout << "PASS C++ properties, clipboard and rejection tests. Check CSV with rate_reference.py.\n";
    return 0;
}
