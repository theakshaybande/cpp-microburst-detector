#ifndef MICROBURST_DETECTOR_HPP
#define MICROBURST_DETECTOR_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace microburst {

struct Event {
    std::uint64_t timestamp_ns;
    double value;
};

template <std::size_t N>
class RollingWindow {
    static_assert(N > 1, "RollingWindow requires N > 1.");

public:
    constexpr RollingWindow() = default;

    void push(double value) noexcept {
        const double value_sq = value * value;

        if (count_ < N) {
            data_[head_] = value;
            head_ = next_index(head_);
            ++count_;
            sum_ += value;
            sum_sq_ += value_sq;
            return;
        }

        const double old = data_[head_];
        data_[head_] = value;
        head_ = next_index(head_);

        sum_ += value - old;
        sum_sq_ += value_sq - (old * old);
    }

    [[nodiscard]] constexpr std::size_t capacity() const noexcept { return N; }
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    [[nodiscard]] bool full() const noexcept { return count_ == N; }
    [[nodiscard]] double sum() const noexcept { return sum_; }
    [[nodiscard]] double squared_sum() const noexcept { return sum_sq_; }

    [[nodiscard]] double mean() const noexcept {
        if (count_ == 0) {
            return 0.0;
        }
        return sum_ / static_cast<double>(count_);
    }

    [[nodiscard]] double variance() const noexcept {
        if (count_ < 2) {
            return 0.0;
        }

        const double n = static_cast<double>(count_);
        const double mu = sum_ / n;
        double var = (sum_sq_ / n) - (mu * mu);

        // Clamp tiny negative values caused by floating-point cancellation.
        if (var < 0.0) {
            var = 0.0;
        }
        return var;
    }

    [[nodiscard]] double stddev() const noexcept {
        return std::sqrt(variance());
    }

private:
    [[nodiscard]] constexpr std::size_t next_index(std::size_t idx) const noexcept {
        return (idx + 1U) % N;
    }

    std::array<double, N> data_{};
    std::size_t head_{0};
    std::size_t count_{0};
    double sum_{0.0};
    double sum_sq_{0.0};
};

template <std::size_t WindowSize>
class alignas(64) MicroburstDetector {
    static_assert(WindowSize > 1, "MicroburstDetector requires WindowSize > 1.");

public:
    struct DetectionResult {
        double mean{0.0};
        double stddev{0.0};
        double z_score{0.0};
        bool burst_detected{false};
        bool window_ready{false};
    };

    explicit MicroburstDetector(double threshold = 4.0) noexcept : threshold_(threshold) {}

    [[nodiscard]] DetectionResult on_event(double value) noexcept {
        DetectionResult result{};

        if (window_.full()) {
            result.window_ready = true;
            result.mean = window_.mean();
            result.stddev = window_.stddev();

            if (result.stddev > std::numeric_limits<double>::epsilon()) {
                result.z_score = (value - result.mean) / result.stddev;
                result.burst_detected = std::fabs(result.z_score) > threshold_;
            }
        }

        window_.push(value);
        return result;
    }

    [[nodiscard]] DetectionResult on_event(const Event& event) noexcept {
        return on_event(event.value);
    }

    [[nodiscard]] double threshold() const noexcept { return threshold_; }
    void set_threshold(double value) noexcept { threshold_ = value; }
    [[nodiscard]] std::size_t samples_seen() const noexcept { return window_.size(); }
    [[nodiscard]] bool warm() const noexcept { return window_.full(); }

private:
    double threshold_{4.0};
    RollingWindow<WindowSize> window_{};
};

} // namespace microburst

#endif // MICROBURST_DETECTOR_HPP
