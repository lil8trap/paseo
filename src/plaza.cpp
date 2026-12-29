#include "scene.hpp"
#include <initializer_list>

namespace paseo {
namespace {
constexpr Color limestone = 0xf2e5cb, metal = 0x294349, timber = 0xb35a30;
constexpr Color leaves[] = {0x629c46, 0x538c3f, 0x3d8351, 0x9cb748,
                            0x96b640, 0x7ca63f, 0x3a7653, 0x5d9340};
constexpr Color walls[] = {0xffeacf, 0xe9b891, 0xf7d8be, 0xc0cfc4, 0xc86147, 0xe3dac4, 0xe7bdaa};
constexpr Color awnings[] = {0x23968c, 0xf46746, 0x346782, 0xeaa52d, 0x246557, 0xe75d37, 0x366789};
} // namespace

void Scene::gardenTree(const Frame& a, Random& rng, float h, bool orange) {
    const Frame base = a.scaled(h / 5);
    cylinder(base, {0, 1.57f, 0}, .308f, 3.14f, 0x805637, Foliage);
    for (int j = 0; j < 3; j++) {
        auto limb = base.offset({0, 1.78f, 0}) * yaw(j * 2.094f) * pitch(.64f);
        cylinder(limb, {0, .82f, 0}, .146f, 1.65f, 0x7e5336, Foliage);
    }
    auto color = orange ? 0xeb7e36 : leaves[rng.next() % 8];
    block(base, {0, 4.28f, 0}, {3.22f, 3.47f, 3.23f}, color, Canopy, Foliage);
    for (int k = 0; k < 6; ++k) {
        Frame tuft = base * yaw(k * 1.0472f);
        float d = rng.between(1.85f, 2.52f);
        Color hue = orange ? (k % 2 ? 0xfa9f42 : 0xe16b37) : k % 3 ? color : leaves[rng.next() % 8];
        block(tuft, {0, rng.between(3.12f, 4.31f), 1.02f}, {d, d * rng.between(1.f, 1.34f), d}, hue,
              Canopy, Foliage);
    }
}

void Scene::plaza() {
    clear(true);
    Random rng{49473443};
    add(Paving, at({0, 0, 0}), {180, 1, 180}, 0xdccfb8, Masonry);
    // Stepped fountain, continuous bent-tube sculpture, low water basin.
    const Frame center{};
    cylinder(center, {0, .065f, 0}, 7.66f, .13f, 0xd6c4ae);
    cylinder(center, {0, .242f, 0}, 7.31f, .256f, limestone);
    cylinder(center, {0, .368f, 0}, 6.63f, .05f, 0x45bfc2, Pool);
    cylinder(center, {0, .51f, 0}, 2.75f, .333f, limestone);
    cylinder(center, {0, .75f, 0}, 1.98f, .17f, 0xb4a795);
    add(Knot, at({0, 3.01f, 0}) * yaw(.15f), {1, 1, 1}, 0xf2491b, Enamel);
    shadow({0, 0, 0}, 10.1f, 10.1f, .55f);
    for (int i = 0; i < 16; ++i) {
        auto s = yaw(i * tau / 16);
        block(s, {0, .397f, 3.012f}, {.26f, .015f, .145f}, 0x9df0e2, Soft);
    }
    for (int i = 0; i < trees; ++i) {
        const Frame f = at(garden(i)) * yaw((i + .5f) * tau / trees);
        shadow(f.p, 4.7f, 4.7f, .54f);
        cylinder(f, {0, .18f, 0}, 2.53f, .36f, 0xd3be9c);
        cylinder(f, {0, .39f, 0}, 2.72f, .14f, limestone);
        cylinder(f, {0, .476f, 0}, 2.09f, .10f, 0x4e7837);
        gardenTree(f, rng, rng.between(4.9f, 6.4f), i == 4 || i == 8);
        for (int j = 0; j < 11; ++j) {
            auto b = f * yaw(tau * j / 11);
            block(b, {0, .687f, .697f}, {.62f, rng.between(.49f, .83f), .693f}, leaves[j % 8], Canopy);
            block(b, {0, .935f, .789f}, {.185f, .17f, .193f}, j % 2 ? 0xffc659 : 0xff8055, Canopy);
        }
    }
    // The outer promenade and its benches, lanterns, planted terraces and wayfinding flags.
    for (int i = 0; i < 28; ++i) {
        const Frame side = yaw((i + .25f) * tau / 28);
        const Frame terrace = side.offset({0, 0, 25.3f});
        block(terrace, {0, .226f, 0}, {5.28f, .48f, 2.6f}, limestone, Soft);
        block(terrace, {0, .47f, 0}, {5.12f, .104f, 2.35f}, 0x497638);
        gardenTree(terrace, rng, rng.between(5.3f, 8.1f), i % 7 == 0);
        for (int j = 0; j < 9; ++j)
            block(terrace, {rng.between(-2, 2), .86f, rng.between(-.71f, .71f)},
                  {1.11f, rng.between(.78f, 1.52f), 1.015f}, leaves[rng.next() % 8], Canopy);
        Frame bench = side.offset({-.76f, 0, 23.30f});
        for (int k = 0; k < 4; ++k) {
            block(bench, {0, .444f, -.222f + .153f * k}, {2.50f, .075f, .128f}, timber);
            if (k < 3)
                block(bench, {0, .61f + .16f * k, .26f}, {2.50f, .13f, .067f}, timber);
        }
        for (float x : {-1.f, 1.f}) {
            block(bench, {x, .21f, 0}, {.12f, .42f, .53f}, metal);
            block(bench, {x, .66f, .33f}, {.074f, .68f, .075f}, metal);
        }
        auto lamp = side.offset({1.97f, 0, 23.28f});
        cylinder(lamp, {0, 1.972f, 0}, .089f, 3.94f, metal);
        cylinder(lamp, {0, .205f, 0}, .231f, .41f, metal);
        block(lamp, {0, 3.95f, -.372f}, {.109f, .108f, .91f}, metal);
        block(lamp, {0, 3.884f, -.77f}, {.576f, .114f, .578f}, metal, Soft);
        block(lamp, {0, 3.791f, -.77f}, {.48f, .075f, .48f}, 0xfff9e5, Soft);
        if (i % 2) {
            block(lamp, {-.461f, 2.70f, 0}, {.81f, 1.513f, .025f}, i % 4 == 1 ? 0xe94926 : 0x057674);
            block(lamp.offset({-.474f, 2.81f, -.026f}) * roll(.66f), {}, {.319f, .319f, .039f}, cream);
            block(lamp, {-.474f, 2.22f, -.026f}, {.424f, .055f, .039f}, cream);
        }
    }
    // A continuous arcade of little shops around the public square.
    for (int i = 0; i < 28; ++i) {
        const Frame shop = yaw((i + .26f) * tau / 28).offset({0, 0, 30});
        const int levels = 2 + rng.next() % 5;
        const float h = 4.1f + levels * 2.99f;
        const Color brick = walls[i % 7], cloth = awnings[(i * 3) % 7];
        block(shop, {0, h * .5f, 4.9f}, {6.84f, h, 9.74f}, brick);
        block(shop, {0, h + .06f, 4.7f}, {7.1f, .33f, 10.11f}, limestone);
        block(shop, {0, 1.61f, -.022f}, {5.96f, 3.16f, .174f}, 0x325968, Box, Window);
        for (int j = -2; j <= 2; ++j)
            block(shop, {j * 1.43f, 1.612f, -.154f}, {.085f, 3.21f, .15f}, limestone);
        block(shop, {0, 3.896f, 0}, {6.82f, .205f, .675f}, limestone);
        block(shop.offset({0, 3.126f, -.701f}) * pitch(-.264f), {}, {5.93f, .23f, 1.537f}, cloth, Box,
              Stripe);
        block(shop, {0, 2.858f, -1.40f}, {5.93f, .341f, .065f}, cloth, Box, Stripe);
        for (int j = 0; j < levels; ++j)
            for (int k = -1; k <= 1; ++k) {
                const Frame f = shop.offset({k * 1.982f, 5.47f + j * 2.99f, -.047f});
                block(f, {}, {1.38f, 2.06f, .15f}, 0xeee3d4);
                block(f, {0, 0, -.093f}, {1.189f, 1.883f, .073f}, j % 2 ? 0x45657b : 0x557d8b, Box,
                      Window);
                block(f, {0, -1.018f, -.127f}, {1.51f, .152f, .35f}, limestone);
                block(f, {0, .46f, -.153f}, {1.21f, .058f, .068f}, 0xdfdaca);
            }
        block(shop, {1.05f, h + .594f, 2.f}, {2.6f, 1.1f, 2.21f}, 0xa5a89e);
        const float behind = rng.between(10, 36);
        block(shop, {0, behind * .5f, 19}, {11, behind, 11}, 0xacc2c9);
    }
}
} // namespace paseo
