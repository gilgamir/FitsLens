#include "stretch.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace fits {
namespace {

constexpr double kShadowsClip = -2.8;
constexpr double kTargetBkg = 0.25;
constexpr size_t kMaxSamples = 500000;

double mtf(double m, double x) {
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    if (x == m) return 0.5;
    return (m - 1) * x / ((2 * m - 1) * x - m);
}

double median(std::vector<double>& v) {
    auto mid = v.begin() + v.size() / 2;
    std::nth_element(v.begin(), mid, v.end());
    return *mid;
}

} // namespace

void autoStretch(const float* in, size_t n, uint8_t* out) {
    // Échantillon des valeurs finies.
    const size_t stride = std::max<size_t>(1, n / kMaxSamples);
    std::vector<double> s;
    s.reserve(n / stride + 1);
    double lo = INFINITY, hi = -INFINITY;
    for (size_t i = 0; i < n; ++i) {
        float v = in[i];
        if (!std::isfinite(v)) continue;
        lo = std::min(lo, double(v));
        hi = std::max(hi, double(v));
        if (i % stride == 0) s.push_back(v);
    }
    if (s.empty()) { std::fill(out, out + n, uint8_t(0)); return; }
    if (!(hi > lo)) {
        for (size_t i = 0; i < n; ++i) out[i] = std::isfinite(in[i]) ? 128 : 0;
        return;
    }

    const double range = hi - lo;
    for (auto& v : s) v = (v - lo) / range;
    const double med = median(s);
    for (auto& v : s) v = std::fabs(v - med);
    const double madn = 1.4826 * median(s);

    double c0 = std::clamp(med + kShadowsClip * madn, 0.0, 1.0);
    double d = (med - c0) / (1.0 - c0);
    if (!(d > 1e-9)) { c0 = 0.0; d = med; }
    // m tel que mtf(m, d) == kTargetBkg ; repli linéaire si dégénéré.
    double m = d > 1e-9 ? mtf(kTargetBkg, d) : 0.5;
    if (!(m > 0.0 && m < 1.0)) m = 0.5;

    const double scale = 1.0 / (range * (1.0 - c0));
    for (size_t i = 0; i < n; ++i) {
        float v = in[i];
        if (!std::isfinite(v)) { out[i] = 0; continue; }
        double x = (double(v) - lo) * scale - c0 / (1.0 - c0);
        double y = mtf(m, std::clamp(x, 0.0, 1.0));
        out[i] = uint8_t(std::lround(y * 255.0));
    }
}

} // namespace fits
