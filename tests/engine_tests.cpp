#include "scene.hpp"
#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace paseo;

namespace {
// These should not live on the thread stack. A cache contains three whole rigs.
World crowd, replay;
Animator full, adaptive;
Scene scene;
constexpr float tol = 1.e-4f;

#define CHECK(expr)                                                                                     \
    do {                                                                                                \
        if (!(expr))                                                                                    \
            throw std::runtime_error(std::string(__func__) + " line " + std::to_string(__LINE__) +      \
                                     " failed " + #expr);                                               \
    } while (false)

void seedAndLimits() {
    crowd.reset(-10);
    CHECK(crowd.count == 1);
    crowd.reset(9000);
    CHECK(crowd.count == capacity);
    crowd.reset(128, 9);
    replay.reset(128, 9);
    for (int k = 0; k < 240; ++k) {
        crowd.step();
        replay.step();
    }
    for (int j = 0; j < 128; ++j) {
        CHECK((crowd.people[j].p - replay.people[j].p).len2() == 0);
        CHECK(crowd.people[j].style == replay.people[j].style);
    }
    replay.reset(128, 1254);
    CHECK(crowd.people[0].style != replay.people[0].style);
}

void walkwayAndObstacles() {
    crowd.reset(capacity);
    for (int tick = 0; tick < 720; ++tick) {
        crowd.step();
        for (const auto& w : crowd.people) {
            const float r = w.p.length();
            CHECK(std::isfinite(r));
            CHECK(r + tol >= coreRadius && r <= outerRadius + tol);
            CHECK(std::abs(w.heading.length() - 1) < tol);
            for (auto center : crowd.islands)
                CHECK((center - w.p).length() + tol >= gardenRadius);
        }
    }
    crowd.reset(2);
    crowd.people[0].p = crowd.people[1].p = {0, 0, 7};
    crowd.relax();
    CHECK((crowd.people[0].p - crowd.people[1].p).length() >= spacing - tol);
}

void projectionAndCulling() {
    Camera cam;
    cam.orbit({0, 0, 0}, 0, 0, 10, 1.25f);
    CHECK(cam.inView({0, 0, 0}, .1f));
    CHECK(!cam.inView({0, 0, 15}, 1));
    CHECK(!cam.inView({0, 8, 0}, 1));
    CHECK(!cam.inView({20, 0, 0}, 1));
    CHECK(!cam.inView({0, 0, -140}, 1));
    CHECK(cam.inView({10 * cam.sx + .4f, 0, 0}, .9f));
    CHECK(cam.inView({0, 0, 10}, .3f));
    float matrix[16];
    cam.matrix(matrix);
    CHECK(std::abs(matrix[15] - 10) < tol);
    CHECK(std::abs(matrix[12]) < tol && std::abs(matrix[13]) < tol);
    crowd.reset(4);
    full.invalidate();
    for (int i = 0; i < 4; i++) {
        auto& w = crowd.people[i];
        w.p = {0, -.893f * w.height, 10.f - i * 9};
    }
    auto s = full.evaluate(crowd, cam, true, false);
    CHECK(s.tiers[0] == 1 && s.tiers[1] == 1 && s.tiers[2] == 2);
    s = full.evaluate(crowd, cam, false, false);
    CHECK(s.samples == 4 && s.tiers[0] == 4);
}

void schedulingAndReentry() {
    Cache cache;
    for (int stride : {1, 2, 4}) {
        cache.update(0, 7, stride, 1.2f, .115f, 1.f);
        int work = 0;
        for (int tick = 1; tick <= 120; tick++)
            work += cache.update(tick, 7, stride, 1.2f, .115f, 1.f);
        CHECK(work == 120 / stride);
    }
    CHECK(cache.update(300, 0, 4, 1.2f, .115f, 1.f) == 2);
    auto expected = samplePose(1.2f + 300 * .115f, 1.f);
    CHECK((cache.out.j[Skull].p - expected.j[Skull].p).length() < tol);
    cache.update(301, 0, 1, 1.2f, .115f, 1.f);
    CHECK(cache.update(302, 0, 4, 1.2f, .115f, 1.f) == 2);
}

void rigAndInterpolation() {
    float distortion = 0, worstError = 0;
    for (float omega : {.064f, .083f, .107f, .13f}) {
        Cache cache;
        for (int i = 0; i < 1550; i++) {
            const Pose expected = samplePose(.374f + i * omega, 1.f);
            for (const auto& f : expected.j) {
                CHECK(std::abs(f.x.dot(f.y)) < tol);
                CHECK(std::abs(f.x.cross(f.y).dot(f.z) - 1) < tol);
            }
            const auto bottom = [](const Frame& f) {
                return f.point({0, -.089f, .06f}).y - .022f * std::abs(f.y.y) - .171f * std::abs(f.z.y);
            };
            CHECK(std::abs(std::min(bottom(expected.j[FootL]), bottom(expected.j[FootR])) - .003f) <
                  tol);
            cache.update(i, 13, 4, .374f, omega, 1.f);
            for (int j = 0; j < JointCount; j++) {
                const auto& a = cache.out.j[j];
                const auto& b = expected.j[j];
                worstError = std::max(worstError, (a.p - b.p).length());
                for (const auto v : {a.x, a.y, a.z})
                    distortion = std::max(distortion, std::abs(v.length() - 1));
            }
        }
    }
    std::cout << "  worst sampled joint delta " << worstError * 1000 << " mm, axis length change "
              << distortion * 100 << "%\n";
    CHECK(worstError < .025f);
    CHECK(distortion < .025f);
}

void pairedRoute() {
    crowd.reset(capacity);
    full.invalidate();
    adaptive.invalidate();
    int baseCount = 0, reducedCount = 0, nearCount = 0;
    for (int k = 0; k < 405; ++k) {
        crowd.step();
        const auto cam = tour(crowd.tick, 16.f / 9);
        const auto all = full.evaluate(crowd, cam, false, true);
        const auto smart = adaptive.evaluate(crowd, cam, true, true);
        CHECK(all.shown == smart.shown);
        CHECK(smart.tiers[0] + smart.tiers[1] + smart.tiers[2] == smart.shown);
        if (k >= 45) {
            baseCount += all.samples;
            reducedCount += smart.samples;
            nearCount += smart.tiers[0];
        }
        for (int i = 0; i < capacity; ++i) {
            CHECK(full.visible[i] == adaptive.visible[i]);
            if (!full.visible[i] || adaptive.tier[i] != 0)
                continue;
            for (int j = 0; j < JointCount; ++j) {
                const Frame a = full.memory[i].out.j[j], b = adaptive.memory[i].out.j[j];
                CHECK((a.p - b.p).len2() == 0);
                CHECK((a.x - b.x).len2() == 0 && (a.y - b.y).len2() == 0 && (a.z - b.z).len2() == 0);
            }
        }
    }
    CHECK(nearCount > 100 && reducedCount * 2 < baseCount);
}

void renderBuffers() {
    crowd.reset(capacity);
    scene.plaza();
    CHECK(!scene.overflow);
    CHECK(scene.list[Knot].count == 1 && scene.list[Paving].count == 1);
    for (float distance : {3.f, 22.f, 100.f}) {
        scene.clear(false);
        Camera cam;
        cam.orbit({0, 1, 0}, 0, .3f, distance, 1.77f);
        adaptive.invalidate();
        adaptive.evaluate(crowd, cam, true, false);
        for (int i = 0; i < capacity; ++i) {
            scene.person(crowd.people[i], adaptive.memory[i], cam, adaptive.tier[i], i == 0);
        }
        CHECK(!scene.overflow);
        CHECK(scene.list[Shade].count == capacity);
        for (auto& batch : scene.list)
            for (int i = 0; i < batch.count; ++i) {
                const auto& item = batch.slots[i];
                CHECK(std::isfinite(item.p.len2()));
                CHECK(item.x.len2() > 0 && item.y.len2() > 0 && item.z.len2() > 0);
            }
    }
}
} // namespace
int main() {
    try {
        auto run = [](const char* name, void (*test)()) {
            test();
            std::cout << "PASS  " << name << '\n';
        };
        run("seed replay and population limits", seedAndLimits);
        run("walkway, gardens and overlap separation", walkwayAndObstacles);
        run("frustum planes and threshold boundaries", projectionAndCulling);
        run("update cadence, cache misses and tier changes", schedulingAndReentry);
        run("rig geometry, shoe contact and interpolation bounds", rigAndInterpolation);
        run("same route, equal nearby joints and fewer samples", pairedRoute);
        run("full-size scene buffers and finite geometry", renderBuffers);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
