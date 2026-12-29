#pragma once
#include "crowd.hpp"

namespace paseo {
using Color = uint32_t;
enum Mesh { Box, Soft, Canopy, Cylinder, Paving, Shade, Knot, Kinds };
enum Finish { Matte, Masonry, Pool, Enamel, Stripe, Window, Foliage };
constexpr Color lime = 0xc0f560, blue = 0x65c8fe, ember = 0xff9560, cream = 0xfff4dc, ink = 0x202837;
constexpr Color bands[3] = {lime, blue, ember};

// An instance is four tightly packed vec4s. The unused fourth component of
// each basis column carries one color channel. Dimensions are full extents.
struct Instance {
    Vec3 x;
    float r;
    Vec3 y;
    float g;
    Vec3 z;
    float b;
    Vec3 p;
    float finish;
};
static_assert(sizeof(Instance) == 64);
struct Batch {
    Instance* slots;
    int limit, count;
};
struct Scene {
    Instance storage[86000];
    Batch list[Kinds]{};
    bool overflow = false;
    void clear(bool staticScene) {
        int base = 0;
        for (int i = 0; i < Kinds; ++i) {
            constexpr int dynamicSizes[Kinds] = {40100, 42000, 2100, 0, 0, 1000, 0};
            constexpr int staticSizes[Kinds] = {20000, 3000, 13000, 13000, 1, 900, 1};
            int capacity = staticScene ? staticSizes[i] : dynamicSizes[i];
            list[i] = {storage + base, capacity, 0};
            base += capacity;
        }
        overflow = false;
    }
    void add(Mesh mesh, const Frame& f, Vec3 dims, Color c, Finish surface = Matte) {
        Batch& batch = list[mesh];
        if (batch.count >= batch.limit) {
            overflow = true;
            return;
        }
        batch.slots[batch.count++] = {
            f.x * dims.x, ((c >> 16) & 255) / 255.f, f.y * dims.y, ((c >> 8) & 255) / 255.f,
            f.z * dims.z, (c & 255) / 255.f,         f.p,          float(surface)};
    }
    void block(const Frame& a, Vec3 offset, Vec3 size, Color c, Mesh mesh = Box, Finish finish = Matte) {
        add(mesh, a.offset(offset), size, c, finish);
    }
    void cylinder(const Frame& a, Vec3 offset, float diameter, float height, Color c,
                  Finish finish = Matte) {
        block(a, offset, {diameter, height, diameter}, c, Cylinder, finish);
    }
    void shadow(Vec3 center, float w, float d, float opacity) {
        add(Shade, at(center + Y * .012f), {w, 1, d}, Color(int(opacity * 255)));
    }
    void person(const Walker& walker, const Cache& cache, const Camera& cam, int tint, bool selected);
    void plaza();
    void gardenTree(const Frame& root, Random& rng, float height, bool orange);
};
} // namespace paseo
