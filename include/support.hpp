#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <queue>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using Cost = long long;
const Cost INF = std::numeric_limits<Cost>::max() / 4;
inline void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
inline int integer(const std::string& text, int low, int high) {
    std::size_t used = 0;
    long long n = std::stoll(text, &used);
    require(used == text.size() && n >= low && n <= high, "Integer outside allowed range: " + text);
    return static_cast<int>(n);
}
struct Timer {
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    double ms() const {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    }
};
// mt19937 output with a specified modulo mapping: reproducible across STL implementations.
// The tiny modulo bias is acceptable for these synthetic workloads, not security.
inline int draw(std::mt19937& rng, int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); }
inline double percentile(std::vector<double> x, double p) {
    if (x.empty()) return 0;
    std::sort(x.begin(), x.end());
    return x[static_cast<std::size_t>(std::ceil(p * x.size())) - 1];
}
struct DSU {
    std::vector<int> parent, size;
    explicit DSU(int n) : parent(n), size(n, 1) { std::iota(parent.begin(), parent.end(), 0); }
    int find(int x) {
        while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
        return x;
    }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (size[a] < size[b]) std::swap(a, b);
        parent[b] = a; size[a] += size[b]; return true;
    }
};
