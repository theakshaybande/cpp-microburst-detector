# cpp-microburst-detector

Low-latency C++20 microburst detector for streaming market data, designed as a header-only core component for production-style trading infrastructure.

## What Is A Microburst In HFT?

In high-frequency trading, a microburst is a very short-lived, high-intensity deviation in event flow (trade size, quote updates, order flow imbalance, cancels, etc.). Detecting microbursts quickly helps with:

- real-time risk controls,
- adaptive quoting and throttling,
- identifying regime changes and liquidity stress.

## Why Rolling Statistics Matter

Market streams are non-stationary. Static thresholds are brittle. A rolling mean and rolling standard deviation provide a local baseline that adapts to recent conditions. Using a Z-score:

`z = (value - mean) / stddev`

lets you trigger on statistically unusual events instead of fixed-value cutoffs.

## Architecture

- Header-only core logic in `include/microburst_detector.hpp`
- Fixed-size rolling window (`std::array<double, N>`)
- Circular buffer indexing
- O(1) updates per event
- No heap allocation in the hot path
- Integer nanosecond timestamps (`uint64_t`)
- Cache-line aligned detector class: `alignas(64)`

## Core Components

### 1. `Event`

```cpp
struct Event {
    uint64_t timestamp_ns;
    double value;
};
```

### 2. `RollingWindow<N>`

Maintains:

- running sum,
- running squared sum,
- circular write index,
- count.

Each `push(value)` is O(1). When the window is full, the oldest value is overwritten and removed from the running aggregates.

Statistics are computed in O(1):

- `mean = sum / n`
- `variance = (sum_sq / n) - mean^2`
- `stddev = sqrt(variance)`

Negative variance from floating-point cancellation is clamped to zero.

### 3. `MicroburstDetector<WindowSize>`

`on_event(double value)`:

1. Reads rolling mean/stddev from prior window state.
2. Computes `z`.
3. Triggers burst when `|z| > threshold`.
4. Pushes event into the rolling window.

This ordering helps detect sudden outliers against historical context.

## Complexity Analysis

- Time per tick: **O(1)**
- Memory: **O(WindowSize)**
- No dynamic allocations in the hot path
- Branching is minimal and predictable after warm-up

## Memory Footprint

For `WindowSize = N`, core rolling data is approximately:

- `N * sizeof(double)` bytes for samples,
- plus a few scalars (`sum`, `sum_sq`, `head`, `count`, threshold).

Example:

- `N = 256` -> samples use about `256 * 8 = 2048` bytes.

This is compact and cache-friendly for low-latency streaming workloads.

## Build

```bash
cmake -S . -B build
cmake --build build --config Release
```

The project is configured for C++20 with:

- `-O3`
- `-march=native`
- `-Wall -Wextra -Wpedantic`

(MSVC uses equivalent strict flags in `CMakeLists.txt`.)

## Run

Demo stream with injected burst:

```bash
./build/microburst_demo
```

10M-event throughput benchmark:

```bash
./build/microburst_benchmark
```

## Extension Ideas

### Order Flow Imbalance

Use signed imbalance (`buy_volume - sell_volume`) per interval as the event `value`.

### Trade Clustering

Feed inter-arrival intensity or clustered trade volume into the same detector.

### Multi-Dimensional Detection

Run multiple detectors in parallel for features such as:

- volume,
- imbalance,
- spread change,
- cancel rate.

Then combine scores into a composite trigger.

### SIMD Acceleration

For multi-stream deployments (many symbols), batch update independent detectors and vectorize arithmetic with SIMD intrinsics or compiler auto-vectorization where beneficial.
