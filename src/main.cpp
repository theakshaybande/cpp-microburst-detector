#include "microburst_detector.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>

int main() {
    constexpr std::size_t kWindowSize = 128;
    microburst::MicroburstDetector<kWindowSize> detector(4.0);

    std::mt19937_64 rng(42);
    std::normal_distribution<double> normal_flow(100.0, 4.0);

    constexpr std::uint64_t kStartTimestampNs = 1'700'000'000'000'000'000ULL;
    constexpr std::uint64_t kStepNs = 1'000ULL;
    constexpr std::size_t kNumEvents = 400;
    constexpr std::size_t kBurstStart = 220;
    constexpr std::size_t kBurstEnd = 235;

    std::cout << "timestamp_ns,value,z_score,burst_detected\n";
    std::cout << std::fixed << std::setprecision(6) << std::boolalpha;

    for (std::size_t i = 0; i < kNumEvents; ++i) {
        double value = normal_flow(rng);
        if (i >= kBurstStart && i < kBurstEnd) {
            value += 45.0;
        }

        const microburst::Event event{
            kStartTimestampNs + (static_cast<std::uint64_t>(i) * kStepNs),
            value
        };

        const auto result = detector.on_event(event);

        std::cout << event.timestamp_ns << ','
                  << event.value << ','
                  << result.z_score << ','
                  << result.burst_detected << '\n';
    }

    return 0;
}
