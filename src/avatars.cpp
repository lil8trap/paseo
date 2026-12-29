#include "scene.hpp"
#include <initializer_list>

namespace paseo {
namespace {
constexpr Color skinTones[] = {0xffc092, 0xbd7047, 0x8c4831, 0xf3ac77, 0x60362d, 0xf4c3a1, 0xe69b64};
constexpr Color jackets[] = {0x176eb5, 0xea5832, 0x502e96, 0x058678, 0xf4a519, 0x304462,
                             0xebe3d6, 0xd73748, 0x297f50, 0xef8799, 0x6958bf, 0x1e414e,
                             0x459aa5, 0xa9c96d, 0xf5883d, 0xe9cb9f};
constexpr Color trousers[] = {0x273856, 0x28475c, 0x282637, 0x3e5b86,
                              0x5b645c, 0x985540, 0xc5ae89, 0x313240};
constexpr Color hairTones[] = {0x241d26, 0x33211d, 0x603621, 0x1f202d,
                               0xbc5d28, 0xeab451, 0x332629, 0x47302b};
constexpr Color highlights[] = {0xfbd546, 0xfaf3e3, 0xdc4f30, 0x273c62,
                                0x30aaac, 0x89b556, 0xf8b9b0, 0x6f5cab};
} // namespace

void Scene::person(const Walker& w, const Cache& cache, const Camera& cam, int tint, bool selected) {
    const auto& pose = cache.out.j;
    const Frame root = facing(w.heading, w.p).scaled(w.height);
    const Frame body = root * pose[Trunk], head = root * pose[Skull];
    const uint32_t bits = w.style;
    const Color skin = skinTones[(bits >> 3) % 7], hair = hairTones[bits % 8];
    const Color top = tint >= 0 ? bands[tint] : jackets[(bits >> 8) % 16];
    const Color pants = trousers[(bits >> 12) % 8], trim = highlights[(bits >> 15) % 8];
    const int look = (bits >> 18) % 8;
    const bool jacket = bits & (1u << 22), bag = (bits >> 24) % 5 < 2;
    const float dist2 = (cam.eye - head.p).len2();
    const bool detail = dist2 < 23 * 23;
    const Mesh edge = dist2 < 21 * 21 ? Soft : Box;
    shadow(w.p, 1.38f * w.height, .98f * w.height, .52f);
    block(body, {0, .273f, 0}, {.47f, .564f, .308f}, top, edge);
    block(body, {0, .017f, 0}, {.462f, .108f, .293f}, pants, edge);
    block(head, {0, .141f, 0}, {.443f, .421f, .407f}, skin, edge);
    block(head, {0, .337f, -.026f}, {.485f, .171f, .456f}, hair, edge);
    block(head, {0, .195f, -.142f}, {.478f, look == 3 ? .54f : .246f, .19f}, hair, edge);
    if (detail) {
        block(body, {0, .55f, 0}, {.223f, .151f, .19f}, skin, Soft);
        if (jacket) {
            block(body, {0, .318f, .154f}, {.027f, .453f, .015f}, cream);
            block(body, {0, .50f, -.107f}, {.453f, .182f, .255f}, top, Soft);
        } else {
            block(body, {.096f, .372f, .155f}, {.085f, .061f, .012f}, trim);
        }
        if (bag) {
            block(body, {0, .286f, -.203f}, {.382f, .453f, .212f}, trim, Soft);
            block(body, {0, .247f, -.309f}, {.308f, .184f, .052f}, pants, Soft);
        }
        for (float sign : {-1.f, 1.f}) {
            if (bag)
                block(body, {.161f * sign, .391f, 0}, {.049f, .331f, .344f}, pants, Soft);
            if ((bits >> 21) % 6 == 2) {
                block(head, {.098f * sign, .142f, .214f}, {.151f, .092f, .025f}, ink, Soft);
                block(head, {0, .15f, .214f}, {.107f, .022f, .022f}, ink);
            } else {
                block(head, {.094f * sign, .131f, .204f}, {.032f, .058f, .015f}, 0x241e24, Soft);
            }
            block(head, {.219f * sign, .114f, -.025f}, {.068f, .10f, .076f}, skin, Soft);
        }
    }
    if (look == 0 || look == 4) { // cap
        block(head, {0, .385f, 0}, {.51f, .169f, .483f}, trim, edge);
        block(head, {0, .321f, .216f}, {.452f, .042f, .254f}, trim, edge);
    } else if (look == 1) {
        block(head, {0, .404f, 0}, {.488f, .215f, .458f}, pants, edge);
        block(head, {0, .322f, 0}, {.535f, .097f, .496f}, trim, edge);
    } else if (look == 2 || look == 5) {
        block(head, {0, .398f, -.014f}, {.56f, .382f, .536f}, hair, Canopy);
        if (look == 2)
            block(head, {0, .537f, -.164f}, {.282f, .28f, .281f}, hair, Canopy);
    } else {
        block(head.offset({.078f, .324f, .158f}) * roll(.137f), {}, {.305f, .165f, .157f}, hair, edge);
        if (look == 6)
            block(head, {0, .31f, -.273f}, {.22f, .39f, .21f}, hair, edge);
    }
    for (int k = UpperL; k <= UpperR; k += 5) {
        const Frame up = root * pose[k], lo = root * pose[k + 1], ft = root * pose[k + 4];
        block(up, {0, -.11f, 0}, {.174f, .327f, .207f}, top, edge);
        block(lo, {0, -.10f, 0}, {.148f, .258f, .169f}, jacket ? top : skin, edge);
        block(lo, {0, -.249f, .008f}, {.142f, .152f, .149f}, skin, edge);
        block(root * pose[k + 2], {0, -.159f, 0}, {.211f, .381f, .241f}, pants, edge);
        block(root * pose[k + 3], {0, -.159f, 0}, {.184f, .375f, .207f}, pants, edge);
        block(ft, {0, -.024f, .057f}, {.211f, .144f, .338f}, (bits & 32) ? ink : cream, edge);
        if (detail)
            block(ft, {0, -.089f, .06f}, {.214f, .044f, .342f}, cream, Soft);
    }
    if (selected) {
        for (int i = 0; i < 16; ++i) {
            const Frame loop = at(w.p) * yaw(i * tau / 16);
            block(loop, {0, .026f, .59f}, {.228f, .024f, .06f}, lime);
        }
    }
}
} // namespace paseo
