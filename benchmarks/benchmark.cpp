// Reproducible micro-benchmarks for the hand-written DSA library used by
// Hill Climb Adventure (include/DSA.h) -- no game/SFML code needed.
//
// Build:  g++ -std=c++17 -O3 -I <project-root>/include benchmark.cpp -o benchmark.exe
// Run:    benchmark.exe benchmark_results.csv
// (From the repo root: g++ -std=c++17 -O3 -I include benchmarks/benchmark.cpp -o benchmarks/benchmark.exe)
//
// Every row is the median of repeated trials on the same machine. These are
// micro-benchmarks of the data structures themselves, not FPS measurements.

#include "DSA.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

double msSince(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed) {}
    uint32_t next() {
        s ^= s << 13; s ^= s >> 7; s ^= s << 17;
        return static_cast<uint32_t>(s);
    }
};

struct Run {
    int distance = 0;
    int coins = 0;
    int environment = 0;
    bool completed = false;
    double timestamp = 0.0;
};

struct RunBetter {
    bool operator()(const Run& a, const Run& b) const {
        if (a.distance != b.distance) return a.distance > b.distance; // farthest first
        return a.timestamp > b.timestamp;                             // newest first on ties
    }
};

dsa::DynamicArray<Run> makeRuns(std::size_t n, Rng& rng) {
    dsa::DynamicArray<Run> out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        Run r;
        r.distance = static_cast<int>(rng.next() % 200000u);
        r.coins = static_cast<int>(rng.next() % 5000u);
        r.environment = static_cast<int>(rng.next() % 6u);
        r.completed = (rng.next() & 1u) != 0;
        r.timestamp = static_cast<double>(rng.next());
        out.push_back(r);
    }
    return out;
}

bool sameOrder(const dsa::DynamicArray<Run>& a, const dsa::DynamicArray<Run>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].distance != b[i].distance || a[i].timestamp != b[i].timestamp) return false;
    }
    return true;
}

volatile long long gSink = 0;

void benchSorting(std::ofstream& csv, std::size_t n, int trials) {
    Rng rng(0xC0FFEEu + n);
    const auto base = makeRuns(n, rng);
    std::vector<double> ins, mer;
    for (int t = 0; t < trials; ++t) {
        auto a = base;
        auto t0 = Clock::now();
        dsa::insertionSort(a, RunBetter{});
        double e = msSince(t0);
        gSink += a[n / 2].distance;
        ins.push_back(e);

        auto b = base;
        t0 = Clock::now();
        dsa::mergeSort(b, RunBetter{});
        e = msSince(t0);
        gSink += b[n / 2].distance;
        mer.push_back(e);
        if (t == 0 && !sameOrder(a, b)) {
            std::cerr << "ORDER MISMATCH at n=" << n << "\n";
            std::exit(2);
        }
    }
    csv << "sort," << n << "," << std::fixed << std::setprecision(4)
        << median(ins) << "," << median(mer) << "\n";
    std::cout << "sort n=" << std::setw(6) << n
              << "  insertion " << std::setw(10) << std::fixed << std::setprecision(2) << median(ins) << " ms"
              << "  merge " << std::setw(8) << std::setprecision(3) << median(mer) << " ms\n";
}

void benchHashMap(std::ofstream& csv, int trials) {
    const std::size_t N = 50000;
    const int Q = 1000;
    Rng rng(0xABCDEF01u);
    dsa::DynamicArray<std::string> keys;
    keys.reserve(N);
    dsa::DynamicArray<int> values;
    values.reserve(N);
    dsa::HashMap<std::string, int> map(N);
    for (std::size_t i = 0; i < N; ++i) {
        std::string k = "profile-stat-" + std::to_string(rng.next()) + "-" + std::to_string(i);
        keys.push_back(k);
        values.push_back(static_cast<int>(i));
        map[k] = static_cast<int>(i);
    }
    dsa::DynamicArray<int> queries;
    for (int q = 0; q < Q; ++q) queries.push_back(static_cast<int>(rng.next() % N));

    std::vector<double> hashMs, linearMs;
    for (int t = 0; t < trials; ++t) {
        long long hits = 0;
        auto t0 = Clock::now();
        for (int q = 0; q < Q; ++q) {
            int* v = map.find(keys[queries[q]]);
            if (v) hits += *v;
        }
        hashMs.push_back(msSince(t0));
        gSink += hits;

        hits = 0;
        t0 = Clock::now();
        for (int q = 0; q < Q; ++q) {
            const std::string& want = keys[queries[q]];
            for (std::size_t i = 0; i < keys.size(); ++i) {
                if (keys[i] == want) { hits += values[i]; break; }
            }
        }
        linearMs.push_back(msSince(t0));
        gSink += hits;
    }
    csv << "hash," << N << "," << std::fixed << std::setprecision(4)
        << median(hashMs) << "," << median(linearMs) << "\n";
    std::cout << "hash: " << Q << " lookups in " << N << " keys -> hashmap "
              << std::fixed << std::setprecision(4) << median(hashMs)
              << " ms vs linear " << std::setprecision(2) << median(linearMs) << " ms\n";
}

void benchBinarySearch(std::ofstream& csv, int trials) {
    const std::size_t N = 100000;
    const int Q = 1000;
    Rng rng(0x1234ABCDu);
    dsa::DynamicArray<float> bounds;
    bounds.reserve(N);
    float x = 0.0f;
    for (std::size_t i = 0; i < N; ++i) {
        x += 0.1f + static_cast<float>(rng.next() % 100u) * 0.001f;
        bounds.push_back(x);
    }
    dsa::DynamicArray<float> queries;
    for (int q = 0; q < Q; ++q) queries.push_back(static_cast<float>(rng.next() % static_cast<uint32_t>(x * 10.0f)) / 10.0f);

    std::vector<double> binMs, linMs;
    for (int t = 0; t < trials; ++t) {
        long long hits = 0;
        auto t0 = Clock::now();
        for (int q = 0; q < Q; ++q) {
            int idx = dsa::lowerBoundIndex(bounds, [&](float v) { return v >= queries[q]; });
            hits += idx;
        }
        binMs.push_back(msSince(t0));
        gSink += hits;

        hits = 0;
        t0 = Clock::now();
        for (int q = 0; q < Q; ++q) {
            for (std::size_t i = 0; i < bounds.size(); ++i) {
                if (bounds[i] >= queries[q]) { hits += static_cast<long long>(i); break; }
            }
        }
        linMs.push_back(msSince(t0));
        gSink += hits;
    }
    csv << "search," << N << "," << std::fixed << std::setprecision(4)
        << median(binMs) << "," << median(linMs) << "\n";
    std::cout << "search: " << Q << " lookups in " << N << " terrain segments -> binary "
              << std::fixed << std::setprecision(4) << median(binMs)
              << " ms vs linear " << std::setprecision(2) << median(linMs) << " ms\n";
}

void benchSpatialGrid(std::ofstream& csv, int trials) {
    const int N = 5000;
    const int Q = 2000;
    Rng rng(0x5EED1234u);
    std::vector<float> xs(N), ys(N);
    dsa::SpatialHashGrid grid(8.0f);
    for (int i = 0; i < N; ++i) {
        xs[i] = static_cast<float>(rng.next() % 100000u) / 100.0f; // 0..1000 m
        ys[i] = static_cast<float>(rng.next() % 20000u) / 100.0f;  // 0..200 m
        grid.insert(i, xs[i], ys[i]);
    }
    std::vector<float> qx(Q), qy(Q);
    for (int q = 0; q < Q; ++q) {
        qx[q] = static_cast<float>(rng.next() % 99000u) / 100.0f;
        qy[q] = static_cast<float>(rng.next() % 19000u) / 100.0f;
    }
    std::vector<double> gridMs, bruteMs;
    for (int t = 0; t < trials; ++t) {
        long long hits = 0;
        auto t0 = Clock::now();
        for (int q = 0; q < Q; ++q) {
            float x0 = qx[q] - 12.0f, x1 = qx[q] + 12.0f, y0 = qy[q] - 8.0f, y1 = qy[q] + 8.0f;
            grid.query(x0, y0, x1, y1, [&](int) { ++hits; });
        }
        gridMs.push_back(msSince(t0));
        gSink += hits;

        hits = 0;
        t0 = Clock::now();
        for (int q = 0; q < Q; ++q) {
            float x0 = qx[q] - 12.0f, x1 = qx[q] + 12.0f, y0 = qy[q] - 8.0f, y1 = qy[q] + 8.0f;
            for (int i = 0; i < N; ++i)
                if (xs[i] >= x0 && xs[i] <= x1 && ys[i] >= y0 && ys[i] <= y1) ++hits;
        }
        bruteMs.push_back(msSince(t0));
        gSink += hits;
    }
    csv << "grid," << N << "," << std::fixed << std::setprecision(4)
        << median(gridMs) << "," << median(bruteMs) << "\n";
    std::cout << "grid: " << Q << " box queries over " << N << " collectibles -> grid "
              << std::fixed << std::setprecision(4) << median(gridMs)
              << " ms vs brute " << std::setprecision(2) << median(bruteMs) << " ms\n";
}

} // namespace

int main(int argc, char** argv) {
    const std::string csvPath = argc > 1 ? argv[1] : "benchmark_results.csv";
    std::ofstream csv(csvPath);
    if (!csv) { std::cerr << "Cannot write " << csvPath << "\n"; return 1; }
    csv << "experiment,n,first_ms,second_ms\n";

    std::cout << "Hill Climb Adventure - DSA micro-benchmarks (median of trials)\n";
    // Warm-up + correctness check
    benchSorting(csv, 1000, 3);
    benchSorting(csv, 5000, 5);
    benchSorting(csv, 10000, 5);
    benchSorting(csv, 25000, 3);
    benchSorting(csv, 50000, 3);
    benchHashMap(csv, 7);
    benchBinarySearch(csv, 5);
    benchSpatialGrid(csv, 5);
    std::cout << "checksum " << gSink << "\n";
    return 0;
}
