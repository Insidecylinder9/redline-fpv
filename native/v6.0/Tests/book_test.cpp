// Standalone C++17 persistence checks. No Unreal headers, disk or device I/O.
#include "TuneBook.h"
#include <iostream>

namespace {
using namespace rl::tune;
int failed=0;
void expect(bool ok,const char* label) {
    if (!ok) {std::cerr<<"FAIL "<<label<<'\n'; ++failed;}
}

void test() {
    const Book factory=defaultsBook();
    const std::string baseline=saveBook(factory);
    expect(valid(factory) && !baseline.empty(),"valid default file");
    expect(book_detail::footer("123456789")=="CRC32|CBF43926\n","standard CRC-32 check");
    for (int i=0; i<3; ++i) {
        auto frame=factory.frames[i];
        const auto snap=selected(frame);
        expect(frame.rate==0 && frame.feel==0 && snap.power==(i==1?1:0),"frame-specific motor default");
        expect(frame.rates[0].name=="RedLine Snap" && frame.feels[0].name=="RedLine Snap" &&
               frame.rates[2].name=="Custom" && frame.feels[2].name=="Custom","Snap and Custom names");
        expect(!snap.legacy && !snap.feel.classic && snap.feel.ff==120 && snap.feel.hz==0 &&
               snap.feel.idle==0 && snap.rates.kind==Kind::Actual &&
               dps(snap.rates,0,1.)==860. && dps(snap.rates,2,1.)==650.,"Snap control defaults");
        frame.rate=1;
        expect(selected(frame).legacy && !selected(frame).feel.classic,"independent rate selection");
        frame.feel=1;
        const auto classic=selected(frame);
        expect(frame.rates[1].name=="V5.1 Classic" && frame.feels[1].name=="V5.1 Classic" &&
               classic.legacy && classic.feel.classic && classic.feel.ff==100 &&
               classic.feel.hz==0 && classic.feel.mid==50 && !classic.feel.expo &&
               classic.feel.limit==100 && !classic.feel.idle && classic.power==frame.power,
               "neutral classic, independent power");
    }

    Book edited=factory;
    auto& five=edited.frames[1];
    five.rate=2; five.feel=2; five.power=2;
    five.rates[2].name="Bank 2 - Fast.10";
    five.rates[2].rates=defaults(Kind::Quick);
    five.rates[2].rates.quickExpo=true;
    five.rates[2].rates.axis[1]={255,200,100,200};
    five.feels[2].name="123456789012345678";
    five.feels[2].feel=Feel{250,255,0,100,1,2000,true,false};
    edited.frames[0].rate=1;
    edited.frames[0].feels[2]=edited.frames[0].feels[1];
    edited.frames[2].rates[0].rates=defaults(Kind::Betaflight);
    edited.frames[2].rates[0].rates.axis[2]={1,99,0,1998};
    edited.frames[2].feel=1;
    const std::string saved=saveBook(edited);
    Book copy;
    expect(!saved.empty() && saved!=baseline && loadBook(copy,saved) &&
           saveBook(copy)==saved,"canonical round trip");
    const auto applied=selected(copy.frames[1]);
    expect(applied.power==2 && !applied.legacy && applied.rates.quickExpo &&
           applied.rates.kind==Kind::Quick && applied.rates.axis[1].limit==200 &&
           applied.feel.clip && applied.feel.idle==2000 && applied.feel.hz==255,
           "extreme values and modes preserved");
    expect(copy.frames[0].feels[2].feel.classic && selected(copy.frames[0]).legacy &&
           !selected(copy.frames[0]).feel.classic &&
           selected(copy.frames[2]).rates.kind==Kind::Betaflight && selected(copy.frames[2]).feel.classic,
           "copy and selections isolated across frames");

    auto reject=[&](const std::string& raw) {
        Book fresh=edited;
        return !loadBook(fresh,raw) && saveBook(fresh)==baseline;
    };
    for (std::size_t n=0; n<saved.size(); ++n)
        if (!reject(saved.substr(0,n))) {expect(false,"every truncation resets the entire book");break;}
    std::string bad=saved;
    bad[bad.size()/2]^=1;
    expect(reject(bad) && reject(saved+"\n") && reject(saved+'\0') &&
           reject(std::string(5000,'a')),"checksum, suffix and file-size rejection");

    // Even a correct checksum cannot rescue a malformed or unsupported record.
    auto invalidRecord=[&](const char* old,const char* replacement) {
        std::string body=baseline.substr(0,baseline.size()-15);
        const auto pos=body.find(old);
        if (pos==std::string::npos) return false;
        body.replace(pos,std::string_view(old).size(),replacement);
        return reject(body+book_detail::footer(body));
    };
    for (const char* row : {"F|0|3|0|0","F|0|0|-1|0","F|0|0|0|3","F|0|0|00|0",
                            "F|0|0|0|0|0","F|0|0|0|9999999999999999999999","F|2|0|0|0"})
        expect(invalidRecord("F|0|0|0|0",row),row);
    expect(invalidRecord("R|1|","R|0|") && invalidRecord("RedLine Snap"," ") &&
           invalidRecord("RedLine Snap","Too-Long-Name-123456") &&
           invalidRecord("RedLine Snap","Bad|Name"),"duplicate slot and malformed names");
    expect(invalidRecord("Snap|0|0|0|20","Snap|2|0|0|20") &&
           invalidRecord("Snap|0|0|0|20","Snap|0|3|0|20") &&
           invalidRecord("20|86|54|1998","20|86|54|1999") &&
           invalidRecord("S|0|RedLine Snap|120","S|0|RedLine Snap|251"),
           "bad flag, enum or rate/feel range");
    for (const char* name : {"","   ","bad\nlabel","a_b","rate/2","\xc3\xa9","1234567890123456789"}) {
        Book broken=factory;
        broken.frames[2].feels[2].name=name;
        expect(!valid(broken) && saveBook(broken).empty(),"invalid inactive profile");
    }
    Book broken=factory;
    broken.frames[1].rate=-1;
    expect(!valid(broken) && saveBook(broken).empty() && selected(broken.frames[1]).legacy,
           "out-of-range selection fails safely");
}
} // namespace

int main() {
    test();
    if (failed) return 1;
    std::cout<<"PASS tuning defaults, independent frames, round trips, CRC and corrupt-file fallback\n";
    return 0;
}
