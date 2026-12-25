#pragma once

#include <cmath>
#include <cstdint>

struct Vec3 {
    double x = 0, y = 0, z = 0;
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(Vec3 a, Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline Vec3 operator*(Vec3 a, double t) { return {a.x * t, a.y * t, a.z * t}; }
inline Vec3 operator*(double t, Vec3 a) { return a * t; }
inline Vec3 operator/(Vec3 a, double t) { return a * (1.0 / t); }

inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(Vec3 a) { return a / length(a); }

inline Vec3 reflect(Vec3 v, Vec3 n) { return v - 2 * dot(v, n) * n; }

// uv y n unitarios, con n mirando contra uv. ratio = n1 / n2.
inline Vec3 refract(Vec3 uv, Vec3 n, double ratio) {
    const double cos_t = std::fmin(dot(-uv, n), 1.0);
    const Vec3 perp = ratio * (uv + cos_t * n);
    const Vec3 para = -std::sqrt(std::fabs(1.0 - dot(perp, perp))) * n;
    return perp + para;
}

// Generador propio (splitmix64): da la misma secuencia en cualquier compilador,
// cosa que las distribuciones de <random> no garantizan.
class Rng {
public:
    explicit Rng(std::uint64_t seed) : state_(seed) {}

    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    // [0, 1)
    double uniform() { return static_cast<double>(next() >> 11) * 0x1.0p-53; }

    Vec3 unit_vector() {
        for (;;) {
            const Vec3 p{2 * uniform() - 1, 2 * uniform() - 1, 2 * uniform() - 1};
            const double l2 = dot(p, p);
            if (l2 > 1e-12 && l2 <= 1) return p / std::sqrt(l2);
        }
    }

private:
    std::uint64_t state_;
};
