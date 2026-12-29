#pragma once
#include "math.hpp"

namespace paseo {
// Each side is a chain. Keys contain world-within-rig transforms.
// The shoulder inherits torso twist, the shin inherits the hip rotation.
enum Joint {
    Trunk,
    Skull,
    UpperL,
    LowerL,
    ThighL,
    ShinL,
    FootL,
    UpperR,
    LowerR,
    ThighR,
    ShinR,
    FootR,
    JointCount
};
struct Pose {
    Frame j[JointCount];
    void between(const Pose& from, const Pose& to, float f) {
        for (int i = 0; i < JointCount; ++i)
            j[i] = blend(from.j[i], to.j[i], f);
    }
};

inline Pose samplePose(float phase, float sway) {
    Pose pose;
    const float wave = std::sin(phase);
    const float stride = std::cos(phase);
    const Frame hips = at({.024f * wave * sway, .789f, 0}) * yaw(-.09f * wave);
    const Frame trunk = hips * yaw(.21f * wave) * roll(.038f * stride) * pitch(.052f);
    pose.j[Trunk] = trunk;
    pose.j[Skull] = trunk.offset({0, .641f, .003f}) *
                    yaw(-.092f * wave + .14f * std::sin(phase * .25f)) * pitch(-.065f + .027f * stride);
    for (int side = 0; side < 2; ++side) {
        const float sign = side == 0 ? -1.f : 1.f;
        const int i = UpperL + side * 5;
        const float swing = sign * wave, t = sign * stride;
        const float knee = .12f + .58f * clamp(t, 0, 1);
        const float elbow = .34f + .16f * swing + .066f * t;
        pose.j[i] =
            trunk.offset({sign * .266f, .455f, 0}) * roll(.105f * sign) * pitch(.42f * swing + .105f);
        pose.j[i + 1] = pose.j[i].offset({0, -.274f, 0}) * pitch(-elbow);
        pose.j[i + 2] = hips.offset({sign * .124f, 0, 0}) * pitch(-.46f * swing - .40f * knee);
        pose.j[i + 3] = pose.j[i + 2].offset({0, -.34f, 0}) * pitch(knee);
        pose.j[i + 4] = pose.j[i + 3].offset({0, -.335f, 0}) * pitch(.35f * swing - .26f * knee);
    }
    // Put the lowest shoe corner on the ground. Translate the skeleton as
    // a unit so knees stay connected to hips and ankles.
    auto soleHeight = [](const Frame& foot) {
        const float center = foot.point({0, -.089f, .06f}).y;
        return center - .022f * std::abs(foot.y.y) - .171f * std::abs(foot.z.y);
    };
    const float a = soleHeight(pose.j[FootL]), b = soleHeight(pose.j[FootR]);
    for (auto& joint : pose.j)
        joint.p.y += .003f - (a < b ? a : b);
    return pose;
}

// Evaluate a periodic walk at virtual 60 Hz. Look ahead by one sample so there
// is no added playback delay. Stagger boundaries across agents to avoid spikes.
struct Cache {
    Pose a{}, b{}, out{};
    int key = -1, interval = 0;
    int update(int tick, int id, int step, float offset, float rate, float sway) {
        const auto sample = [=](int atTick) { return samplePose(offset + atTick * rate, sway); };
        if (step == 1) {
            interval = 1;
            key = tick;
            out = sample(tick);
            return 1;
        }
        const int k = tick - ((tick + id) % step);
        int work = 0;
        if (interval != step || key != k) {
            if (interval == step && key + step == k)
                a = b;
            else {
                a = sample(k);
                ++work;
            }
            b = sample(k + step);
            ++work;
            key = k;
            interval = step;
        }
        if (tick == k)
            out = a;
        else
            out.between(a, b, float(tick - k) / step);
        return work;
    }
};
} // namespace paseo
