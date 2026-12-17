// Standalone text protocol driven by flight-core-check.mjs. No engine headers.
#include "../native/v1.0/Source/RedLineFPV/FlightCore.h"
#include <iostream>
#include <iomanip>
#include <string>

namespace {
template<class T> void readValues(T& values) {
    for (auto& value : values) std::cin >> value;
}

template<class T> void printValues(const T& values) {
    for (const auto& value : values) std::cout << ' ' << value;
}

void printControls(const rl::Sticks& controls) {
    std::cout << ' ' << controls.roll << ' ' << controls.pitch
              << ' ' << controls.yaw << ' ' << controls.throttle;
}

void printFlight(const rl::Flight& f) {
    std::cout << f.steps << ' ' << f.crash << ' ' << f.impacts << ' ' << f.tilt()
              << ' ' << f.mass << ' ' << f.radius << ' ' << f.hover << ' ' << f.hoverSpeed;
    printValues(f.pos);
    printValues(f.vel);
    printValues(f.q);
    printValues(f.omega);
    printValues(f.motors);
    printValues(f.alpha);
    printValues(f.setpoint);
    printControls(f.sticks);
    printControls(f.keys);
    printControls(f.input);
    std::cout << '\n';
}
} // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::setprecision(17);
    rl::Flight f, saved;
    std::vector<rl::Solid> solids;
    std::string op;
    while (std::cin >> op) {
        if (op == "world") {
            std::size_t count = 0;
            std::cin >> count;
            solids.assign(count, {});
            for (auto& b : solids) {
                std::cin >> b.x >> b.z >> b.rx >> b.rz >> b.y0 >> b.y1 >> b.round >> b.oriented;
                if (b.oriented) {
                    std::cin >> b.y;
                    readValues(b.half);
                    readValues(b.axes);
                }
            }
        } else if (op == "reset") {
            rl::Config cfg;
            rl::Vec3 point{};
            double yaw = 0, deck = 0;
            std::cin >> cfg.frame >> cfg.profile >> cfg.classic >> cfg.usb >> cfg.assist
                     >> cfg.god >> cfg.mass >> cfg.rates >> cfg.wind >> cfg.tilt;
            readValues(point);
            std::cin >> yaw >> deck;
            f.reset(cfg, point, yaw, deck);
            printFlight(f);
        } else if (op == "state") {
            readValues(f.pos);
            readValues(f.vel);
            readValues(f.q);
        } else if (op == "god") {
            bool on = false;
            std::cin >> on;
            f.setGod(on);
        } else if (op == "step") {
            int count = 0;
            rl::Sticks pilot;
            std::cin >> count >> pilot.roll >> pilot.pitch >> pilot.yaw >> pilot.throttle;
            for (int i = 0; i < count; ++i) f.step(pilot, solids);
            printFlight(f);
        } else if (op == "save") {
            saved = f;
        } else if (op == "restore") {
            f = saved;
        } else if (op == "surface") {
            rl::Vec3 point{};
            readValues(point);
            auto hit = rl::surface(point, solids, f.radius);
            std::cout << hit.kind << ' ' << hit.depth;
            printValues(hit.n);
            std::cout << '\n';
        } else return 2;
        if (!std::cin) return 3;
    }
    return 0;
}
