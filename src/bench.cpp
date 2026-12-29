#include "crowd.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace paseo;

namespace {
constexpr int warmup = 45, measured = 360;
using Clock = std::chrono::steady_clock;
struct Series {
    std::array<double, measured> us{};
    int samples = 0;
    double mean() const {
        double sum = 0;
        for (double v : us)
            sum += v;
        return sum / measured;
    }
    double p95() const {
        auto sorted = us;
        std::sort(sorted.begin(), sorted.end());
        return sorted[(95 * measured + 99) / 100 - 1];
    }
};
World world;
Animator methods[2];

int run(int n, bool cull, std::ofstream& csv) {
    world.reset(n);
    Series results[2];
    for (auto& a : methods)
        a.invalidate();
    double nearError = 0, farError = 0;
    long nearCount = 0;
    for (int index = -warmup; index < measured; ++index) {
        world.step();
        const Camera cam = tour(world.tick, 16.f / 9);
        for (int pass = 0; pass < 2; ++pass) {
            const int mode = (world.tick + pass + 1) % 2;
            auto start = Clock::now();
            const auto st = methods[mode].evaluate(world, cam, mode != 0, cull);
            auto end = Clock::now();
            if (index >= 0) {
                results[mode].us[index] = std::chrono::duration<double, std::micro>(end - start).count();
                results[mode].samples += st.samples;
            }
        }
        if (index < 0)
            continue;
        double tickError = 0;
        for (int j = 0; j < n; j++)
            if (methods[0].visible[j]) {
                const bool near = methods[1].tier[j] == 0;
                nearCount += near;
                for (int k = 0; k < JointCount; k++) {
                    const Frame& a = methods[0].memory[j].out.j[k];
                    const Frame& b = methods[1].memory[j].out.j[k];
                    double mm = (a.p - b.p).length() * 1000.;
                    if (near)
                        tickError = std::max(tickError, mm);
                    else
                        farError = std::max(farError, mm);
                }
            }
        nearError = std::max(nearError, tickError);
        if (csv.is_open())
            csv << world.tick << ',' << n << ',' << cull << ',' << methods[0].stats.samples << ','
                << methods[1].stats.samples << ',' << results[0].us[index] / 1000. << ','
                << results[1].us[index] / 1000. << ',' << tickError / 1000. << '\n';
    }
    const int full = results[0].samples;
    std::cout << "\n"
              << n << " avatars, frustum culling " << (cull ? "on" : "off") << "\n"
              << "Mode       samples/tick   mean (us)    p95 (us)\n";
    for (int i = 0; i < 2; i++) {
        const auto& result = results[i];
        std::cout << (i ? "Adaptive" : "Full    ") << std::setw(14) << result.samples / double(measured)
                  << std::setw(12) << result.mean() << std::setw(12) << result.p95() << '\n';
    }
    if (full)
        std::cout << "Pose samples saved = " << 100. * (1. - results[1].samples / double(full)) << "%\n";
    std::cout << "Maximum rig-space joint delta (mm), near = ";
    if (nearCount)
        std::cout << nearError;
    else
        std::cout << "n/a";
    std::cout << ", other tiers = " << farError << '\n';
    return nearError > 1.e-4;
}
} // namespace

int main(int argc, char** argv) {
    int n = 0;
    bool culling = true;
    std::ofstream csv;
    for (int i = 1; i < argc; i++) {
        std::string_view arg = argv[i];
        if (arg == "--count" && i + 1 < argc) {
            char* end = nullptr;
            long value = std::strtol(argv[++i], &end, 10);
            if (*end || value < 1 || value > capacity) {
                std::cerr << "Expected --count between 1 and 1000.\n";
                return 2;
            }
            n = int(value);
        } else if (arg == "--no-cull")
            culling = false;
        else if (arg == "--csv" && i + 1 < argc) {
            csv.open(argv[++i]);
            if (!csv) {
                std::cerr << "Unable to open CSV file.\n";
                return 2;
            }
            csv << "tick,avatars,culling,full_samples,adaptive_samples,full_ms,adaptive_ms,near_max_"
                   "joint_delta_m\n";
        } else {
            std::cerr << "Usage: paseo_bench [--count N] [--no-cull] [--csv path]\n";
            return arg == "--help" ? 0 : 2;
        }
    }
    std::cout
        << std::fixed << std::setprecision(3)
        << "Paseo | 45 warm-up ticks, 360 timed ticks per mode | CPU animation and visibility only\n";
    int status = 0;
    if (n)
        status = run(n, culling, csv);
    else
        for (int size : {100, 360, 1000})
            status |= run(size, culling, csv);
    if (csv.is_open() && !csv.flush()) {
        std::cerr << "CSV write failed.\n";
        return 2;
    }
    return status;
}
