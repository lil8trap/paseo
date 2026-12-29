// WebAssembly boundary. Only the viewer uses this translation unit.
// Native benchmarks and tests use the exact same World, Animator and Scene.
#include "scene.hpp"
#include <new>
using namespace paseo;
#define API(name) extern "C" __attribute__((export_name(#name)))

namespace {
World world, lab;
// Construct caches in zero-initialized memory at module startup. This avoids
// embedding thousands of repeated identity frames in the download.
struct Scratch {
    alignas(Animator) unsigned char bytes[sizeof(Animator)];
    Animator& construct() { return *new (bytes) Animator{}; }
};
Scratch banks[3];
Animator& live = banks[0].construct();
Animator& reference = banks[1].construct();
Animator& reduced = banks[2].construct();
Camera cam, labCam;
Scene town, actors;
float results[32]{};
bool ready = false;
} // namespace

API(setup) void setup() {
    if (!ready) {
        town.plaza();
        ready = true;
    }
}
API(reset) void reset(int n) {
    world.reset(n);
    live.invalidate();
}
API(moveOne) void moveOne() {
    world.step();
}
API(aim) void aim(float x, float y, float z, float yawAngle, float tilt, float radius, float aspect) {
    cam.orbit({x, y, z}, yawAngle, tilt, radius, aspect);
}
API(animate) int animate(int adaptive, int cull) {
    return live.evaluate(world, cam, adaptive, cull).samples;
}
API(compose) float* compose(int color, int selected) {
    actors.clear(false);
    for (int i = 0; i < world.count; ++i)
        if (live.visible[i])
            actors.person(world.people[i], live.memory[i], cam, color ? live.tier[i] : -1,
                          selected == i);
    cam.matrix(results);
    results[16] = cam.eye.x;
    results[17] = cam.eye.y;
    results[18] = cam.eye.z;
    results[19] = float(live.stats.shown);
    for (int j = 0; j < 3; ++j)
        results[20 + j] = float(live.stats.tiers[j]);
    results[23] = float(world.tick);
    results[24] = float(actors.overflow || town.overflow);
    return results;
}
API(batch) Instance* batch(int fixed, int mesh) {
    return (fixed ? town : actors).list[mesh].slots;
}
API(sizeOfBatch) int sizeOfBatch(int fixed, int mesh) {
    return (fixed ? town : actors).list[mesh].count;
}
API(pick) int pick(float x, float y) {
    const Vec3 dir = (cam.forward + cam.right * (x * cam.sx) + cam.up * (y * cam.sy)).unit();
    int found = -1;
    float best = Camera::farPlane;
    for (int i = 0; i < world.count; ++i) {
        const auto& w = world.people[i];
        for (int j = 0; j < 4; ++j) {
            const Vec3 q = w.p + Y * ((.326f + .391f * j) * w.height) - cam.eye;
            float depth = q.dot(dir);
            if (depth > .10f && depth < best && (q - dir * depth).len2() < .134f * w.height * w.height) {
                best = depth;
                found = i;
            }
        }
    }
    return found;
}
API(position) float* position(int id) {
    if (id < 0 || id >= world.count)
        return nullptr;
    const Walker& w = world.people[id];
    results[28] = w.p.x;
    results[29] = w.p.z;
    return results + 28;
}

// The two policies share simulation state, camera and visibility settings.
// Independent caches make it possible to alternate the evaluation order.
API(labStart) void labStart(int n) {
    lab.reset(n);
    reference.invalidate();
    reduced.invalidate();
}
API(labNext) void labNext() {
    lab.step();
    labCam = tour(lab.tick, 16.f / 9);
}
API(labEval) int labEval(int adaptive, int cull) {
    return (adaptive ? reduced : reference).evaluate(lab, labCam, adaptive, cull).samples;
}
API(labError) float labError() {
    float error = 0;
    bool found = false;
    for (int i = 0; i < lab.count; ++i)
        if (reference.visible[i] && reduced.tier[i] == 0) {
            found = true;
            for (int joint = 0; joint < JointCount; joint++) {
                auto a = reference.memory[i].out.j[joint].p;
                auto b = reduced.memory[i].out.j[joint].p;
                const float e = (a - b).len2();
                if (e > error)
                    error = e;
            }
        }
    return found ? std::sqrt(error) : -1.f;
}
