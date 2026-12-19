#pragma once

#include "PilotTune.h"
#include <array>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace rl::tune {

struct RateSlot {
    std::string name;
    Rates rates{};
    bool legacy=false;
};
struct FeelSlot {
    std::string name;
    Feel feel{};
};
struct FrameBook {
    int rate=0, feel=0, power=0;
    std::array<RateSlot,3> rates{};
    std::array<FeelSlot,3> feels{};
};
struct Book { std::array<FrameBook,3> frames{}; };

inline Book defaultsBook() {
    Book book;
    const Tune classic;
    for (std::size_t i=0; i<book.frames.size(); ++i) {
        auto& frame=book.frames[i];
        const Tune snap=Tune::snap(static_cast<int>(i));
        frame.power=snap.power;
        frame.rates[0]={"RedLine Snap",snap.rates,false};
        frame.rates[1]={"V5.1 Classic",classic.rates,true};
        frame.rates[2]={"Custom",snap.rates,false};
        frame.feels[0]={"RedLine Snap",snap.feel};
        frame.feels[1]={"V5.1 Classic",classic.feel};
        frame.feels[2]={"Custom",snap.feel};
    }
    return book;
}

inline bool validName(std::string_view name) {
    if (name.empty() || name.size()>18 || name.find_first_not_of(' ')==name.npos)
        return false;
    for (char c : name)
        if (!(c>='a' && c<='z') && !(c>='A' && c<='Z') && !(c>='0' && c<='9')
                && c!=' ' && c!='-' && c!='.') return false;
    return true;
}

inline bool valid(const FrameBook& frame) {
    if (frame.rate<0 || frame.rate>2 || frame.feel<0 || frame.feel>2 ||
        frame.power<0 || frame.power>1) return false;
    for (const auto& slot : frame.rates)
        if (!validName(slot.name) || !valid(slot.rates)) return false;
    for (const auto& slot : frame.feels)
        if (!validName(slot.name) || !valid(slot.feel)) return false;
    return true;
}

inline bool valid(const Book& book) {
    for (const auto& frame : book.frames)
        if (!valid(frame)) return false;
    return true;
}

inline Tune selected(const FrameBook& frame) {
    // Rate, feel and motor build are independent. Selecting Classic rates
    // alone does not implicitly reset a pilot's other two selections.
    if (!valid(frame)) return Tune{};
    Tune out;
    out.rates=frame.rates[frame.rate].rates;
    out.legacy=frame.rates[frame.rate].legacy;
    out.feel=frame.feels[frame.feel].feel;
    out.power=frame.power;
    return out;
}

namespace book_detail {
using View=std::string_view;
inline constexpr char header[]="REDLINE-FPV-TUNING-3\n";
inline constexpr char transitional[]="REDLINE-FPV-TUNING-2\n";
inline constexpr char previous[]="REDLINE-FPV-TUNING-1\n";
inline constexpr std::size_t maxBytes=4096;

// CRC-32/ISO-HDLC covers the complete ASCII payload, including the final LF.
// It detects accidental corruption. It is not an authenticity mechanism.
inline std::string footer(View payload) {
    std::uint32_t crc=0xffffffffu;
    for (char c : payload) {
        crc ^= static_cast<unsigned char>(c);
        for (int bit=0; bit<8; ++bit)
            crc=(crc>>1) ^ ((crc&1u) ? 0xedb88320u : 0u);
    }
    crc ^= 0xffffffffu;
    std::string tail="CRC32|00000000\n";
    for (int i=13; i>=6; --i,crc>>=4)
        tail[i]="0123456789ABCDEF"[crc&15u];
    return tail;
}

struct Reader {
    View rest;
    bool token(View& value,char end='|') {
        const auto len=rest.find(end);
        if (!len || len==View::npos) return false;
        value=rest.substr(0,len);
        rest.remove_prefix(len+1);
        return true;
    }
    bool number(int& value,char end='|') {
        View s;
        if (!token(s,end) || s.front()<'0' || s.front()>'9' ||
            (s.size()>1 && s.front()=='0')) return false;
        const char* stop=s.data()+s.size();
        const auto parsed=std::from_chars(s.data(),stop,value);
        return parsed.ec==std::errc{} && parsed.ptr==stop;
    }
    bool flag(bool& value,char end='|') {
        int code=0;
        if (!number(code,end) || code>1) return false;
        value=code==1;
        return true;
    }
    bool row(char expected,int index) {
        View tag;
        int id=0;
        return token(tag) && tag.size()==1 && tag[0]==expected && number(id) && id==index;
    }
    bool name(std::string& value) {
        View text;
        if (!token(text) || !validName(text)) return false;
        value.assign(text.data(),text.size());
        return true;
    }
};

inline bool parse(Book& book, View text) {
    constexpr std::size_t footerBytes=15;
    constexpr std::size_t headerBytes=sizeof(header)-1;
    if (text.size()>maxBytes || text.size()<footerBytes+headerBytes ||
        (text.substr(0,headerBytes)!=header && text.substr(0,headerBytes)!=previous && text.substr(0,headerBytes)!=transitional)) return false;
    const View body=text.substr(0,text.size()-footerBytes);
    if (text.substr(body.size())!=footer(body)) return false;
    Reader r{body.substr(headerBytes)};
    if (text.substr(0,headerBytes)==transitional) {
        bool discarded=false;
        View tag;
        if (!r.token(tag) || tag!="MODEL" || !r.flag(discarded,'\n')) return false;
    }
    for (int i=0; i<3; ++i) {
        auto& frame=book.frames[i];
        if (!r.row('F',i) || !r.number(frame.rate) || !r.number(frame.feel) ||
            !r.number(frame.power,'\n')) return false;
        // Migrate the retired motor slot only when reading legacy presets.
        if(text.substr(0,headerBytes)!=header && frame.power==2)frame.power=1;
        for (int j=0; j<3; ++j) {
            auto& slot=frame.rates[j];
            int kind=0;
            if (!r.row('R',j) || !r.name(slot.name) || !r.flag(slot.legacy) ||
                !r.number(kind) || kind>2 || !r.flag(slot.rates.quickExpo)) return false;
            slot.rates.kind=static_cast<Kind>(kind);
            for (int axis=0; axis<3; ++axis) {
                auto& a=slot.rates.axis[axis];
                if (!r.number(a.rc) || !r.number(a.max) || !r.number(a.expo) ||
                    !r.number(a.limit,axis==2?'\n':'|')) return false;
            }
        }
        for (int j=0; j<3; ++j) {
            auto& slot=frame.feels[j];
            auto& f=slot.feel;
            if (!r.row('S',j) || !r.name(slot.name) || !r.number(f.ff) ||
                !r.number(f.hz) || !r.number(f.mid) || !r.number(f.expo) ||
                !r.number(f.limit) || !r.number(f.idle) || !r.flag(f.clip) ||
                !r.flag(f.classic,'\n')) return false;
            if (text.substr(0,headerBytes)!=previous &&
                (!r.row('B',j) || !r.number(f.boost) || !r.number(f.boostHz,'\n'))) return false;
        }
    }
    return r.rest.empty() && valid(book);
}
} // namespace book_detail

// Store the returned bytes exactly with LF line endings. An empty return
// signals invalid edits and should never replace a prior settings file.
inline std::string saveBook(const Book& book) {
    if (!valid(book)) return {};
    std::string out=book_detail::header;
    out.reserve(1800);

    const auto field=[&out](int v){out+='|'; out+=std::to_string(v);};
    for (int i=0; i<3; ++i) {
        const auto& frame=book.frames[i];
        out+='F'; field(i); field(frame.rate); field(frame.feel); field(frame.power); out+='\n';
        for (int j=0; j<3; ++j) {
            const auto& slot=frame.rates[j];
            out+='R'; field(j); out+='|'; out+=slot.name;
            field(slot.legacy); field(static_cast<int>(slot.rates.kind)); field(slot.rates.quickExpo);
            for (const auto& a : slot.rates.axis) {
                field(a.rc); field(a.max); field(a.expo); field(a.limit);
            }
            out+='\n';
        }
        for (int j=0; j<3; ++j) {
            const auto& slot=frame.feels[j];
            const auto& f=slot.feel;
            out+='S'; field(j); out+='|'; out+=slot.name;
            field(f.ff); field(f.hz); field(f.mid); field(f.expo);
            field(f.limit); field(f.idle); field(f.clip); field(f.classic); out+='\n';
            out+='B';field(j);field(f.boost);field(f.boostHz);out+='\n';
        }
    }
    out+=book_detail::footer(out);
    return out;
}

inline bool loadBook(Book& book, const std::string& text) {
    Book candidate;
    if (!book_detail::parse(candidate,text)) {
        book=defaultsBook();
        return false;
    }
    book=std::move(candidate);
    return true;
}

} // namespace rl::tune
