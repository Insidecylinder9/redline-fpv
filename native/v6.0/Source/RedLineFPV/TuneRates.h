#pragma once
// RedLine FPV. Units and governing equations are documented in rates-research.md.
// All axes are stored as integer CLI values. Roll, pitch, yaw use indices 0,1,2.
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

namespace rl::tune {

enum class Kind { Actual = 0, Betaflight = 1, Quick = 2 };
struct Axis {
    int rc = 20, max = 86, expo = 54, limit = 1998;
};
struct Rates {
    Kind kind = Kind::Actual;
    std::array<Axis,3> axis{Axis{}, Axis{}, Axis{20,65,40,1998}};
    bool quickExpo = false;
};

namespace rate_detail {
inline bool known(Kind kind) {
    return kind == Kind::Actual || kind == Kind::Betaflight || kind == Kind::Quick;
}
// Project limits are deliberately narrower than the firmware's upper bounds
// for Actual center sensitivity and Betaflight Super Rate. Never clip pasted data.
inline int rcMax(Kind kind) { return kind == Kind::Actual ? 100 : 255; }
inline int peakMax(Kind kind) { return kind == Kind::Betaflight ? 99 : 200; }
inline bool allowed(Kind kind, const Axis& a) {
    return a.rc >= 1 && a.rc <= rcMax(kind) && a.max >= 0 && a.max <= peakMax(kind)
        && a.expo >= 0 && a.expo <= 100 && a.limit >= 200 && a.limit <= 1998;
}

// Positive half of the odd transfer function. Parameter u is in [0,1].
inline double magnitude(Kind kind, const Axis& a, bool quickExpo, double u) {
    const double e = a.expo * .01, u2 = u*u;
    double speed = 0.;
    switch (kind) {
    case Kind::Actual: {
        const double center = 10.*a.rc;
        const double rise = (std::max)(0., 10.*a.max - center);
        speed = u*(center + rise*u*(1. - e + e*u2*u2));
        break;
    }
    case Kind::Betaflight: {
        const double base = a.rc*.01;
        const double rc = base + 14.54*(std::max)(0., base - 2.);
        speed = 200.*rc*u*(1. - e + e*u2*u)/(std::max)(.01, 1. - .01*a.max*u);
        break;
    }
    case Kind::Quick: {
        const double center = 2.*a.rc;
        const double boost = 1. - center/(std::max)(center, 10.*a.max);
        const double curved = u*(1. - e + e*u2);
        const double numerator = center*(quickExpo ? curved : u);
        const double denominator = 1. - boost*(quickExpo ? u : curved);
        speed = numerator/(std::max)(.01, denominator);
        break;
    }
    }
    return (std::min)(double(a.limit), speed);
}
} // namespace rate_detail

inline bool valid(const Rates& rates) {
    if (!rate_detail::known(rates.kind)) return false;
    for (const auto& a : rates.axis)
        if (!rate_detail::allowed(rates.kind, a)) return false;
    return true;
}

inline Rates defaults(Kind kind) {
    Rates rates;
    if (!rate_detail::known(kind)) return rates;
    rates.kind = kind;
    if (kind == Kind::Betaflight)
        rates.axis = {Axis{100,70,0,1998}, Axis{100,70,0,1998}, Axis{100,65,0,1998}};
    if (kind == Kind::Quick)
        for (auto& a : rates.axis) a.rc = 100;
    return rates;
}

inline bool setKind(Rates& rates, Kind kind) {
    if (!rate_detail::known(kind)) return false;
    if (rates.kind != kind) rates = defaults(kind);
    return valid(rates);
}

// For menu edits only. Steps are raw CLI units, including tens of deg/s
// for Actual center and Actual/Quick maximum. A max of 200 reaches the
// 1998 deg/s limit. A lower explicit limit is preserved.
inline bool adjust(Rates& rates, int axis, int field, int steps) {
    if (axis < 0 || axis > 2 || !valid(rates)) return false;
    auto& a = rates.axis[axis];
    auto edit = [steps](int& value, int lo, int hi) {
        value += std::clamp(steps, lo - value, hi - value);
    };
    switch (field) {
    case 0: edit(a.rc, 1, rate_detail::rcMax(rates.kind)); break;
    case 1: edit(a.max, 0, rate_detail::peakMax(rates.kind)); break;
    case 2: edit(a.expo, 0, 100); break;
    case 3: edit(a.limit, 200, 1998); break;
    default: return false;
    }
    return true;
}

inline double dps(const Rates& rates, int axis, double stick) {
    if (axis < 0 || axis > 2 || !std::isfinite(stick) || !rate_detail::known(rates.kind)
            || !rate_detail::allowed(rates.kind, rates.axis[axis])) return 0.;
    const double u = (std::min)(1., std::abs(stick));
    return std::copysign(rate_detail::magnitude(rates.kind, rates.axis[axis], rates.quickExpo, u), stick);
}

// Scripted controller only. Human Acro input goes straight through dps().
// Saturated requests map to the endpoint, including flat limited regions.
inline double inverse(const Rates& rates, int axis, double degreesPerSecond) {
    if (!std::isfinite(degreesPerSecond) || degreesPerSecond == 0.) return 0.;
    const double peak = dps(rates, axis, 1.);
    if (peak <= 0.) return 0.;
    const double target = std::abs(degreesPerSecond);
    if (target >= peak) return std::copysign(1., degreesPerSecond);
    double lo = 0., hi = 1.;
    for (int i=0; i<48; ++i) {
        const double mid = .5*(lo + hi);
        if (rate_detail::magnitude(rates.kind, rates.axis[axis], rates.quickExpo, mid) < target)
            lo = mid;
        else
            hi = mid;
    }
    return std::copysign(.5*(lo + hi), degreesPerSecond);
}

namespace rate_detail {
using View = std::string_view;
inline constexpr std::array<View,3> names{"roll", "pitch", "yaw"};
inline constexpr std::array<View,4> fields{"_rc_rate", "_srate", "_expo", "_rate_limit"};
inline constexpr std::array<int Axis::*,4> members{&Axis::rc, &Axis::max, &Axis::expo, &Axis::limit};
inline constexpr std::array<const char*,3> types{"ACTUAL", "BETAFLIGHT", "QUICK"};

inline View trim(View s) {
    constexpr View blank = " \t\r\n";
    const auto first = s.find_first_not_of(blank);
    if (first == View::npos) return {};
    return s.substr(first, s.find_last_not_of(blank) - first + 1);
}
inline View take(View& line) {
    const View token = line.substr(0, line.find_first_of(" \t="));
    line = trim(line.substr(token.size()));
    return token;
}
inline bool decimal(View s, int& result) {
    if (s.empty() || s.front() < '0' || s.front() > '9') return false;
    const char* end = s.data() + s.size();
    const auto parsed = std::from_chars(s.data(), end, result, 10);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}
} // namespace rate_detail

// The clipboard is data only. Accept a single rate profile, including partial
// "set" lines or bare "get" values. Type may appear last. Ignore unrelated
// settings, reject malformed supported fields, commit only on complete success.
inline bool importRates(Rates& rates, const std::string& text) {
    using namespace rate_detail;
    if (text.find('\0') != std::string::npos) return false;
    std::string normalized = text;
    for (char& c : normalized) {
        if (c >= 'A' && c <= 'Z') c = char(c + ('a' - 'A'));
        if (c == '\r') c = '\n';
    }
    Kind requested = rates.kind;
    bool sawType = false, recognized = false;
    Rates pending = rates;
    for (int pass=0; pass<2; ++pass) {
        if (pass == 1 && !setKind(pending, requested)) return false;
        View rest(normalized);
        if (rest.substr(0,3) == "\xef\xbb\xbf") rest.remove_prefix(3);
        while (!rest.empty()) {
            const auto end = rest.find('\n');
            View line = rest.substr(0, end);
            rest.remove_prefix(end == View::npos ? rest.size() : end+1);
            line = trim(line.substr(0, line.find('#')));
            View key = take(line);
            if (key == "set") key = take(line);
            if (key.empty()) continue;
            const bool hasEquals = !line.empty() && line.front() == '=';
            const View value = hasEquals ? trim(line.substr(1)) : View{};
            if (pass == 0) {
                if (key != "rates_type") continue;
                Kind next;
                if (value == "actual") next = Kind::Actual;
                else if (value == "betaflight") next = Kind::Betaflight;
                else if (value == "quick") next = Kind::Quick;
                else return false;
                if (sawType && next != requested) return false;
                requested = next;
                sawType = recognized = true;
                continue;
            }
            if (key == "quickrates_rc_expo") {
                if (value != "on" && value != "off") return false;
                pending.quickExpo = value == "on";
                recognized = true;
                continue;
            }
            for (std::size_t i=0; i<names.size(); ++i) {
                if (key.substr(0,names[i].size()) != names[i]) continue;
                const View suffix = key.substr(names[i].size());
                for (std::size_t j=0; j<fields.size(); ++j) {
                    if (suffix != fields[j]) continue;
                    int parsed = 0;
                    if (!decimal(value, parsed)) return false;
                    pending.axis[i].*members[j] = parsed;
                    if (!allowed(pending.kind, pending.axis[i])) return false;
                    recognized = true;
                }
            }
        }
    }
    if (!recognized || !valid(pending)) return false;
    rates = pending;
    return true;
}

inline std::string exportRates(const Rates& rates) {
    using namespace rate_detail;
    if (!valid(rates)) return {};
    std::string text = "set rates_type = ";
    text += types[static_cast<std::size_t>(rates.kind)];
    text += rates.quickExpo ? "\nset quickrates_rc_expo = ON\n" : "\nset quickrates_rc_expo = OFF\n";
    for (std::size_t i=0; i<names.size(); ++i)
        for (std::size_t j=0; j<fields.size(); ++j) {
            text += "set ";
            text += names[i];
            text += fields[j];
            text += " = " + std::to_string(rates.axis[i].*members[j]) + "\n";
        }
    return text;
}

} // namespace rl::tune
