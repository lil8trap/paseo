#pragma once
#include "rig.hpp"

namespace paseo {
constexpr int capacity = 1000;
constexpr int trees = 9;
constexpr float coreRadius = 4.20f, outerRadius = 22.3f;
inline Vec3 garden(int i) {
    return radial((i + .5f) * tau / trees) * 16.6f;
}
constexpr float gardenRadius = 1.67f;
constexpr float dt = 1.f / 60;
constexpr float nearLimit = 9.f, middleLimit = 18.f;
constexpr float spacing = .76f;
struct Walker {
    Vec3 p, heading;
    float lane, speed, gait, height, sway, flow, offset;
    uint32_t style;
};

struct World {
    Walker people[capacity]{};
    Vec3 islands[trees]{};
    int count = 0, tick = 0;
    // Each cell is wider than one avatar. Check only previously inserted
    // neighbours, so each local pair can contribute a separation once per pass.
    static constexpr int width = 52;
    int heads[width * width]{}, links[capacity]{};
    void restrictToPath(Vec3& p) const {
        const float r2 = p.len2();
        if (r2 < coreRadius * coreRadius)
            p = r2 < .0001f ? Vec3{coreRadius, 0, 0} : p.unit() * coreRadius;
        if (r2 > outerRadius * outerRadius)
            p = p.unit() * outerRadius;
        if (r2 > 215 && r2 < 340) {
            for (auto c : islands) {
                const Vec3 d = p - c;
                if (d.len2() < gardenRadius * gardenRadius)
                    p = c + (d.len2() < 1.e-6f ? Vec3{1, 0, 0} : d.unit()) * gardenRadius;
            }
        }
    }
    void relax() {
        for (auto& v : heads)
            v = -1;
        for (int i = 0; i < count; i++) {
            auto& p = people[i].p;
            restrictToPath(p);
            const int cell = int(p.z + width / 2) * width + int(p.x + width / 2);
            for (int dz = -width; dz <= width; dz += width)
                for (int dx = -1; dx <= 1; ++dx) {
                    for (int other = heads[cell + dz + dx]; other >= 0; other = links[other]) {
                        auto& q = people[other].p;
                        const Vec3 delta = p - q;
                        const float d2 = delta.len2();
                        if (d2 < spacing * spacing) {
                            const Vec3 push = d2 < 1.e-8f
                                                  ? Vec3{spacing * .5f, 0, 0}
                                                  : delta * (.5f * (spacing / std::sqrt(d2) - 1));
                            p += push;
                            q += push * (-1);
                        }
                    }
                }
            links[i] = heads[cell];
            heads[cell] = i;
        }
        for (int i = 0; i < count; ++i)
            restrictToPath(people[i].p);
    }
    void reset(int n, uint32_t seed = 7123) {
        tick = 0;
        count = n < 1 ? 1 : n > capacity ? capacity : n;
        for (int i = 0; i < trees; ++i)
            islands[i] = garden(i);
        Random rng{seed ? seed : 1u};
        for (int i = 0; i < count; i++) {
            auto& w = people[i];
            float radius = std::sqrt(rng.between(21, 490));
            Vec3 dir = radial(rng.between(0, tau));
            w.p = dir * radius;
            w.lane = radius;
            w.flow = (int(radius / 2) % 2 == 0 ? 1.f : -1.f);
            if (rng.value() < .12f)
                w.flow *= -1;
            w.heading = Y.cross(dir) * w.flow;
            w.height = rng.between(.9f, 1.11f);
            w.speed = rng.between(1.05f, 1.72f);
            w.offset = rng.between(0, tau * 4);
            w.sway = rng.between(.6f, 1.22f);
            w.gait = w.speed * dt * 4.08f / w.height;
            w.style = rng.next();
        }
        for (int i = 0; i < 9; i++)
            relax();
    }
    void step() {
        ++tick;
        const float t = tick * dt;
        for (int i = 0; i < count; i++) {
            Walker& w = people[i];
            const Vec3 n = w.p.unit();
            // Alternating walking lanes plus a gentle inward/outward drift.
            float goal = w.lane + 1.8f * std::sin(.44f * t + w.offset);
            Vec3 target = Y.cross(n) * w.flow + n * clamp((goal - w.p.dot(n)) * .55f, -.86f, .86f);
            if (w.p.len2() > 135 && w.p.len2() < 460) {
                for (auto c : islands) {
                    const Vec3 d = c - w.p;
                    if (d.len2() > 21 || d.dot(target) < 0)
                        continue;
                    Vec3 side = Y.cross(target).unit();
                    float dist = side.dot(d);
                    float strength = clamp(2.25f - std::abs(dist), 0, 1.65f);
                    target += side * (dist > 0 ? -strength : strength);
                }
            }
            w.heading = mix(w.heading, target.unit(), .11f).unit();
            w.p += w.heading * (dt * w.speed);
        }
        relax();
        relax();
    }
};

struct Stats {
    int shown{}, tiers[3]{}, samples{};
};
struct Animator {
    Cache memory[capacity]{};
    int tier[capacity]{};
    bool visible[capacity]{};
    Stats stats{};
    void invalidate() {
        for (auto& c : memory)
            c.interval = 0;
    }
    Stats evaluate(const World& world, const Camera& cam, bool adaptive, bool culling) {
        stats = {};
        for (int i = 0; i < world.count; ++i) {
            auto& w = world.people[i];
            const Vec3 center = w.p + Y * (w.height * .893f);
            visible[i] = !culling || cam.inView(center, 1.16f * w.height);
            if (!visible[i])
                continue;
            ++stats.shown;
            const float d2 = (center - cam.eye).len2();
            tier[i] = !adaptive || d2 < nearLimit * nearLimit ? 0
                      : d2 < middleLimit * middleLimit        ? 1
                                                              : 2;
            ++stats.tiers[tier[i]];
            stats.samples += memory[i].update(world.tick, i, 1 << tier[i], w.offset, w.gait, w.sway);
        }
        return stats;
    }
};

inline Camera tour(int tick, float aspect) {
    const float time = tick * dt;
    Camera cam;
    cam.orbit({0, 1, 7}, .43f + .28f * time, .48f + .25f * std::sin(time * .7f),
              13 + 6 * std::sin(time * .92f), aspect);
    return cam;
}
} // namespace paseo
