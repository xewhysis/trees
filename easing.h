#pragma once

// Функции плавности: t ∈ [0,1] -> [0,1].
namespace easing {
inline double linear(double t) { return t; }
inline double easeOutCubic(double t) { const double u = 1.0 - t; return 1.0 - u * u * u; }
inline double easeInOutCubic(double t) {
    return t < 0.5 ? 4.0 * t * t * t : 1.0 - ((-2.0 * t + 2.0) * (-2.0 * t + 2.0) * (-2.0 * t + 2.0)) / 2.0;
}
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
}
