#pragma once
#include <cmath>
#include <cstdint>

namespace paseo {

constexpr float pi = 3.141592654f;
constexpr float tau = 2 * pi;

constexpr float clamp(float v, float lo, float hi) {
    return v < lo ? lo : v > hi ? hi : v;
}
struct Vec3 {
    float x{}, y{}, z{};
    constexpr Vec3 operator+(Vec3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    constexpr Vec3 operator-(Vec3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    constexpr Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    constexpr Vec3& operator+=(Vec3 b) { return *this = *this + b; }
    constexpr float dot(Vec3 b) const { return x * b.x + y * b.y + z * b.z; }
    constexpr Vec3 cross(Vec3 b) const {
        return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
    }
    constexpr float len2() const { return dot(*this); }
    float length() const { return std::sqrt(len2()); }
    Vec3 unit() const {
        const float l = length();
        return l < 1.e-7f ? Vec3{} : *this * (1.f / l);
    }
};
constexpr Vec3 mix(Vec3 a, Vec3 b, float t) {
    return a + (b - a) * t;
}
constexpr Vec3 Y{0, 1, 0};
inline Vec3 radial(float angle) {
    return {std::sin(angle), 0, std::cos(angle)};
}

// Right-handed local frame. Column vectors carry rotation, p carries translation.
struct Frame {
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, p{};
    Vec3 vector(Vec3 v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 point(Vec3 v) const { return vector(v) + p; }
    Frame operator*(const Frame& child) const {
        return {vector(child.x), vector(child.y), vector(child.z), point(child.p)};
    }
    Frame offset(Vec3 v) const { return {x, y, z, point(v)}; }
    Frame scaled(float s) const { return {x * s, y * s, z * s, p}; }
};
inline Frame at(Vec3 p) {
    Frame f;
    f.p = p;
    return f;
}
inline Frame facing(Vec3 dir, Vec3 origin = {}) {
    return {Y.cross(dir), Y, dir, origin};
}
inline Frame yaw(float a) {
    return facing(radial(a));
}
inline Frame pitch(float a) {
    float c = std::cos(a), s = std::sin(a);
    return {{1, 0, 0}, {0, c, s}, {0, -s, c}, {}};
}
inline Frame roll(float a) {
    float c = std::cos(a), s = std::sin(a);
    return {{c, s, 0}, {-s, c, 0}, {0, 0, 1}, {}};
}
inline Frame blend(const Frame& a, const Frame& b, float f) {
    // Linear matrix interpolation is cheap but may shorten axes slightly.
    // Only use it outside 9 m, for short intervals. The rig test measures
    // distortion across supported stride rates. Near poses never use this path.
    return {mix(a.x, b.x, f), mix(a.y, b.y, f), mix(a.z, b.z, f), mix(a.p, b.p, f)};
}

struct Random {
    uint32_t state;
    uint32_t next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    float value() { return (next() >> 8) * (1.f / 16777216.f); }
    float between(float a, float b) { return a + (b - a) * value(); }
};

struct Camera {
    Vec3 eye{}, right{}, up{}, forward{};
    float sx{}, sy{}, marginX{}, marginY{};
    void orbit(Vec3 center, float azimuth, float elevation, float radius, float aspect) {
        const Vec3 boom = radial(azimuth);
        forward = boom * (-std::cos(elevation)) - Y * std::sin(elevation);
        eye = center - forward * radius;
        right = Y.cross(boom);
        up = right.cross(forward);
        sy = .44523f; // tan(48 degrees / 2)
        sx = sy * aspect;
        marginX = std::sqrt(1 + sx * sx);
        marginY = std::sqrt(1 + sy * sy);
    }
    static constexpr float nearPlane = .08f, farPlane = 145.f;
    bool inView(Vec3 center, float radius) const {
        Vec3 q = center - eye;
        const float z = forward.dot(q);
        return z + radius >= nearPlane && z - radius <= farPlane &&
               std::abs(right.dot(q)) <= sx * z + radius * marginX &&
               std::abs(up.dot(q)) <= sy * z + radius * marginY;
    }
    void matrix(float* out) const {
        const float a = (farPlane + nearPlane) / (farPlane - nearPlane);
        const float b = -2.f * farPlane * nearPlane / (farPlane - nearPlane);
        const Vec3 u = right * (1 / sx), v = up * (1 / sy), w = forward * a;
        float m[16] = {u.x,
                       v.x,
                       w.x,
                       forward.x,
                       u.y,
                       v.y,
                       w.y,
                       forward.y,
                       u.z,
                       v.z,
                       w.z,
                       forward.z,
                       -u.dot(eye),
                       -v.dot(eye),
                       b - w.dot(eye),
                       -forward.dot(eye)};
        for (int i = 0; i < 16; ++i)
            out[i] = m[i];
    }
};
} // namespace paseo
