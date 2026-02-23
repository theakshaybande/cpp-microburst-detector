#include "microburst_detector.hpp"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>

int main() {
    constexpr std::size_t kWindowSize = 256;
    constexpr std::uint64_t kNumEvents = 10'000'000ULL;

    microburst::MicroburstDetector<kWindowSize> detector(4.0);
    std::mt19937_64 rng(7);
    std::normal_distribution<double> flow_dist(0.0, 1.0);

    std::uint64_t burst_count = 0;
    double z_score_sink = 0.0;

    const auto t0 = std::chrono::high_resolution_clock::now();

    for (std::uint64_t i = 0; i < kNumEvents; ++i) {
        double value = flow_dist(rng);

        // Inject periodic microbursts.
        if ((i % 50'000ULL) < 50ULL) {
            value += 8.0;
        }

        const auto result = detector.on_event(value);
        burst_count += static_cast<std::uint64_t>(result.burst_detected);
        z_score_sink += result.z_score;
    }

    const auto t1 = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double> elapsed = t1 - t0;
    const double events_per_second = static_cast<double>(kNumEvents) / elapsed.count();

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Processed events: " << kNumEvents << '\n';
    std::cout << "Total time (s):   " << elapsed.count() << '\n';
    std::cout << "Events/second:    " << events_per_second << '\n';
    std::cout << "Burst count:      " << burst_count << '\n';

    if (z_score_sink == -1.0) {
        std::cout << "Unreachable sink value: " << z_score_sink << '\n';
    }

    return 0;
}
