#include "nds88.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

using Section = ModelKit::Section;
using Ring = ModelKit::Ring;

// Here the ship is drawn with its nozzles at z = 0 and its tip at -length;
// once done, it is moved so that its middle is there.
constexpr Vec3 toMiddle{0.0f, 0.0f, 0.5f * nds88::length};
constexpr Vec3 gunMouth{nds88::gunMuzzle.x, nds88::gunMuzzle.y, nds88::gunMuzzle.z - toMiddle.z};

constexpr Paint white{{0.88f, 0.90f, 0.93f}};
constexpr Paint pale{{0.74f, 0.77f, 0.81f}};
constexpr Paint grey{{0.46f, 0.49f, 0.54f}};
constexpr Paint seam{{0.20f, 0.22f, 0.25f}};
constexpr Paint dark{{0.12f, 0.13f, 0.15f}};
constexpr Paint steel{{0.58f, 0.60f, 0.64f}};
constexpr Paint burnt{{0.36f, 0.33f, 0.32f}};
constexpr Paint glass{{0.05f, 0.09f, 0.15f}};
constexpr Paint orange{{0.93f, 0.43f, 0.10f}};
constexpr Paint fire{{0.2f, 0.3f, 0.4f}, {0.62f, 0.92f, 1.0f}};
constexpr Paint flame{{0.2f, 0.3f, 0.4f}, {0.16f, 0.58f, 0.95f}};
constexpr Paint ember{{0.16f, 0.18f, 0.22f}, {0.05f, 0.24f, 0.46f}};

// --- The fuselage: slender, its point forward -----------------------------

// One of its cross-sections: how wide it is, how high over and how deep under
// its middle line, which lies at `level`.
struct Frame {
    float z;
    float width;
    float top;
    float bottom;
    float level;
};

constexpr std::array<Frame, 13> frames{{
    {-2.44f, 0.012f, 0.010f, 0.010f, -0.050f},
    {-2.34f, 0.046f, 0.030f, 0.028f, -0.046f},
    {-2.16f, 0.092f, 0.058f, 0.048f, -0.038f},
    {-2.145f, 0.095f, 0.060f, 0.049f, -0.038f},
    {-1.86f, 0.146f, 0.100f, 0.072f, -0.028f},
    {-1.55f, 0.188f, 0.136f, 0.094f, -0.018f},
    {-1.24f, 0.216f, 0.160f, 0.110f, -0.010f},
    {-1.225f, 0.217f, 0.161f, 0.111f, -0.010f},
    {-0.92f, 0.226f, 0.166f, 0.118f, 0.0f},
    {-0.62f, 0.220f, 0.158f, 0.116f, 0.0f},
    {-0.605f, 0.219f, 0.157f, 0.115f, 0.0f},
    {-0.34f, 0.190f, 0.130f, 0.098f, 0.0f},
    {-0.16f, 0.140f, 0.092f, 0.072f, 0.0f},
}};

// The shape all the frames share, from the top round the right side.
constexpr std::array<std::array<float, 2>, 8> frameShape{{{0.0f, 1.0f}, {0.42f, 0.93f},
    {0.78f, 0.62f}, {1.0f, 0.10f}, {0.94f, -0.30f}, {0.66f, -0.78f}, {0.34f, -1.0f}, {0.0f, -1.0f}}};

float acrossOf(const std::array<float, 2>& p, const Frame& f)
{
    return f.level + (p[1] > 0.0f ? p[1] * f.top : p[1] * f.bottom);
}

Section frameSection(const Frame& f)
{
    Section section;
    for (const auto& p : frameShape) {
        section.push_back({p[0] * f.width, acrossOf(p, f), f.z});
    }
    for (std::size_t i = frameShape.size() - 2; i > 0; --i) {
        section.push_back({-frameShape[i][0] * f.width, acrossOf(frameShape[i], f), f.z});
    }
    return section;
}

// How high the fuselage's back is at `z`.
float topAt(float z)
{
    for (std::size_t i = 0; i + 1 < frames.size(); ++i) {
        const Frame& a = frames[i];
        const Frame& b = frames[i + 1];
        if (z <= b.z) {
            const float t = (z - a.z) / (b.z - a.z);
            return (a.level + a.top) * (1.0f - t) + (b.level + b.top) * t;
        }
    }
    return frames.back().level + frames.back().top;
}

void addFuselage(ModelKit& kit)
{
    std::vector<Section> sections;
    for (const Frame& frame : frames) {
        sections.push_back(frameSection(frame));
    }
    kit.loft(sections, [](int along, int round) {
        if (along == 2 || along == 6 || along == 9) {
            return seam; // the thin gaps between its panels
        }
        const bool belly = round >= 4 && round <= 9;
        if (along < 2) {
            return grey; // the nose cone
        }
        return belly ? grey : white;
    });

    // The probe at its very point.
    kit.lathe({0.0f, -0.05f, 0.0f},
        {{-nds88::length, 0.003f, steel}, {-2.47f, 0.006f, steel}, {-2.46f, 0.011f, steel},
            {-2.40f, 0.013f, steel}},
        8);
}

// --- The cockpit: a long dark canopy on the point of the arrow -------------

void addCockpit(ModelKit& kit)
{
    struct Arch {
        float z;
        float width;
        float rise; // over the fuselage's back
        bool frame; // a white frame from here to the next, rather than glass
    };
    const std::vector<Arch> arches{
        {-2.20f, 0.010f, 0.002f, false},
        {-2.08f, 0.054f, 0.032f, false},
        {-1.93f, 0.086f, 0.060f, true},
        {-1.915f, 0.088f, 0.062f, false},
        {-1.74f, 0.106f, 0.076f, false},
        {-1.62f, 0.110f, 0.076f, true},
        {-1.60f, 0.110f, 0.075f, false},
        {-1.42f, 0.100f, 0.056f, true},
        {-1.40f, 0.098f, 0.053f, true},
        {-1.10f, 0.050f, 0.012f, true},
    };
    constexpr int half = 5;
    std::vector<Section> sections;
    for (const Arch& arch : arches) {
        const float base = topAt(arch.z) - 0.05f;
        const float rise = arch.rise + 0.05f;
        Section section;
        for (int i = -half; i <= half; ++i) {
            const float turn = 1.5707963f * static_cast<float>(i) / static_cast<float>(half);
            section.push_back({arch.width * std::sin(turn), base + rise * std::cos(turn), arch.z});
        }
        sections.push_back(section);
    }
    kit.loft(sections, [&arches](int along, int round) {
        const bool sill = round == 0 || round >= 2 * half - 1;
        return sill || arches[static_cast<std::size_t>(along)].frame ? white : glass;
    });
}

// --- The wings: swept back, their trailing edges notched forward -----------

void addRightWing(ModelKit& kit)
{
    struct Station {
        float x;
        float leading;
        float trailing;
        float y;
        float thick;
    };
    const std::vector<Station> stations{
        {0.12f, -1.80f, -0.42f, -0.030f, 0.050f},
        {0.26f, -1.42f, -0.38f, -0.034f, 0.052f},
        {0.46f, -1.08f, -0.29f, -0.042f, 0.046f},
        {0.465f, -1.072f, -0.288f, -0.042f, 0.046f},
        {0.76f, -0.64f, -0.15f, -0.056f, 0.032f},
        {0.765f, -0.633f, -0.148f, -0.056f, 0.032f},
        {0.83f, -0.54f, -0.115f, -0.060f, 0.029f},
        {0.97f, -0.32f, -0.04f, -0.068f, 0.020f},
        {nds88::halfSpan, -0.22f, -0.03f, -0.070f, 0.008f},
    };
    std::vector<Section> sections;
    for (const Station& s : stations) {
        sections.push_back(wingSection(
            {s.x, s.y, s.leading}, {s.x, s.y, s.trailing}, {0.0f, s.thick, 0.0f}));
    }
    kit.loft(sections, [](int along, int round) {
        if (along == 2 || along == 4 || isFlapGap(round)) {
            return seam;
        }
        if (along == 5) {
            return orange; // the band before the tip
        }
        if (isFlap(round)) {
            return pale;
        }
        const bool edge = round == 0 || round == 11;
        if (edge) {
            return grey;
        }
        return round > 6 ? grey : white;
    });
}

// --- The engines: two long barrels over the roots of the wings -------------

constexpr Vec3 rightEngine{0.315f, 0.045f, 0.0f};

void addRightEngine(ModelKit& kit)
{
    constexpr int sides = 28;
    // From deep in the air intake, out over its lip, along the cowling to
    // the nozzle, and into that down to the fire.
    kit.lathe(rightEngine,
        {{-0.86f, 0.0f, dark}, {-0.86f, 0.084f, dark}, {-1.10f, 0.100f, steel},
            {-1.125f, 0.108f, steel}, {-1.10f, 0.120f, white}, {-0.96f, 0.138f, white},
            {-0.80f, 0.146f, seam}, {-0.788f, 0.146f, white}, {-0.50f, 0.146f, orange},
            {-0.465f, 0.145f, white}, {-0.30f, 0.138f, seam}, {-0.288f, 0.126f, burnt},
            {-0.235f, 0.122f, seam}, {-0.225f, 0.132f, burnt}, {-0.10f, 0.124f, steel},
            {0.0f, 0.112f, steel}, {0.010f, 0.105f, burnt}, {-0.015f, 0.100f, ember},
            {-0.055f, 0.094f, flame}, {-0.10f, 0.088f, fire}, {-0.105f, 0.0f, fire}},
        sides);
    // The cone in the air intake.
    kit.lathe(rightEngine,
        {{-1.20f, 0.0f, steel}, {-1.08f, 0.028f, steel}, {-0.94f, 0.052f, grey},
            {-0.85f, 0.054f, grey}},
        sides);
    // The plug in the nozzle, dark against the fire.
    kit.lathe(rightEngine,
        {{-0.12f, 0.036f, burnt}, {-0.06f, 0.030f, burnt}, {0.0f, 0.0f, burnt}}, sides);

    // A small fin on its back, leaning out.
    const Vec3 out = normalized(Vec3{0.34f, 1.0f, 0.0f});
    const Vec3 thick = normalized(Vec3{1.0f, -0.34f, 0.0f});
    const Vec3 root = rightEngine + out * 0.12f;
    auto finSection = [&](float up, float leading, float trailing, float half) {
        const Vec3 at = root + out * up;
        return wingSection({at.x, at.y, leading}, {at.x, at.y, trailing}, thick * half);
    };
    kit.loft({finSection(0.0f, -0.56f, -0.17f, 0.014f), finSection(0.13f, -0.41f, -0.12f, 0.010f),
                 finSection(0.135f, -0.405f, -0.118f, 0.010f),
                 finSection(0.19f, -0.33f, -0.10f, 0.007f), finSection(0.20f, -0.30f, -0.11f, 0.003f)},
        [](int along, int round) {
            return along == 1 || isFlapGap(round) ? seam : along >= 2 ? orange : white;
        });
}

// --- The guns: a housing on the wing's edge, and the barrel out of it ------

void addRightGun(ModelKit& kit)
{
    const float x = gunMouth.x;
    const float y = gunMouth.y;
    const float muzzle = gunMouth.z;

    // The housing.
    auto box = [&](float z, float w, float h, float cut) {
        return cutBoxSection({x, y, z}, w, h, cut);
    };
    kit.loft({box(-1.31f, 0.030f, 0.030f, 0.012f), box(-1.26f, 0.046f, 0.046f, 0.016f),
                 box(-1.08f, 0.056f, 0.056f, 0.018f), box(-1.065f, 0.056f, 0.056f, 0.018f),
                 box(-0.78f, 0.056f, 0.056f, 0.018f), box(-0.765f, 0.056f, 0.056f, 0.018f),
                 box(-0.60f, 0.048f, 0.050f, 0.016f), box(-0.42f, 0.014f, 0.020f, 0.006f)},
        [](int along, int) {
            return along == 2 || along == 4 ? seam : along == 3 ? pale : grey;
        });

    // The barrel: cooling rings where it leaves the housing, a long plain
    // tube, and a thicker mouth with its dark bore.
    std::vector<Ring> rings;
    float z = -1.28f;
    rings.push_back({z, 0.030f, steel});
    for (int i = 0; i < 5; ++i) {
        rings.push_back({z - 0.006f, 0.034f, steel});
        rings.push_back({z - 0.022f, 0.034f, steel});
        rings.push_back({z - 0.024f, 0.024f, dark});
        rings.push_back({z - 0.040f, 0.024f, dark});
        z -= 0.040f;
    }
    const float mouth = muzzle + 0.13f;
    rings.push_back({z - 0.004f, 0.022f, steel});
    rings.push_back({mouth + 0.02f, 0.019f, steel});
    rings.push_back({mouth, 0.030f, steel});
    rings.push_back({mouth - 0.045f, 0.030f, dark});
    rings.push_back({mouth - 0.050f, 0.024f, dark});
    rings.push_back({mouth - 0.066f, 0.024f, dark});
    rings.push_back({mouth - 0.070f, 0.030f, steel});
    rings.push_back({muzzle + 0.006f, 0.030f, steel});
    rings.push_back({muzzle, 0.026f, steel});
    rings.push_back({muzzle + 0.001f, 0.016f, dark});
    rings.push_back({muzzle + 0.07f, 0.014f, dark});
    kit.lathe({x, y, 0.0f}, rings, 20);
}

// --- The small things ------------------------------------------------------

// A low ridge down its back: how high over the fuselage it stands.
float spineRise(float z)
{
    constexpr float from = -1.18f;
    constexpr float to = -0.17f;
    constexpr float full = 0.034f;
    return full * std::min({1.0f, (z - from) / 0.16f, (to - z) / 0.28f + 0.3f});
}

void addSpine(ModelKit& kit)
{
    // It follows the fuselage, so that the slits lie flat on it.
    std::vector<Section> sections;
    constexpr int steps = 20;
    for (int i = 0; i <= steps; ++i) {
        const float z = -1.17f + static_cast<float>(i) * 0.05f;
        const float half = 0.5f * spineRise(z) + 0.02f;
        const float width = 0.026f + 0.7f * spineRise(z);
        sections.push_back(
            cutBoxSection({0.0f, topAt(z) + spineRise(z) - half, z}, width, half, 0.010f));
    }
    kit.loft(sections, pale);
    // Slits to let the heat out: dark, hardly proud of the ridge.
    for (int i = 0; i < 4; ++i) {
        const float z = -0.92f + 0.07f * static_cast<float>(i);
        auto slit = [](float at) {
            return cutBoxSection({0.0f, topAt(at) + spineRise(at) - 0.004f, at}, 0.034f, 0.0055f, 0.001f);
        };
        kit.loft({slit(z), slit(z + 0.018f), slit(z + 0.036f)}, dark);
    }
}

void addSensor(ModelKit& kit)
{
    // The explorer's eye, under the nose.
    kit.lathe({0.0f, -0.118f, 0.0f},
        {{-1.80f, 0.0f, glass}, {-1.79f, 0.024f, glass}, {-1.765f, 0.040f, glass},
            {-1.72f, 0.050f, steel}, {-1.70f, 0.050f, grey}, {-1.56f, 0.036f, grey},
            {-1.46f, 0.0f, grey}},
        20);
}

} // namespace

KitMesh makeNds88()
{
    ModelKit kit;
    addFuselage(kit);
    addCockpit(kit);
    addSpine(kit);
    addSensor(kit);

    const std::size_t right = kit.mark();
    addRightWing(kit);
    addRightEngine(kit);
    addRightGun(kit);
    kit.mirrorFrom(right);

    kit.shift(toMiddle);
    return kit.finish(32.0f);
}

KitMesh makeNds88Outline()
{
    ModelKit kit;
    auto flat = [](float z, float halfWidth, float top, float bottom) {
        return Section{{halfWidth, 0.0f, z}, {0.0f, top, z}, {-halfWidth, 0.0f, z}, {0.0f, -bottom, z}};
    };
    kit.loft({flat(-2.44f, 0.01f, 0.01f, 0.05f), flat(-1.6f, 0.19f, 0.21f, 0.11f),
                 flat(-0.6f, 0.22f, 0.17f, 0.12f), flat(-0.16f, 0.14f, 0.10f, 0.07f)},
        white);
    const std::size_t right = kit.mark();
    auto blade = [](float x, float leading, float trailing) {
        return Section{{x, -0.03f, leading}, {x, 0.0f, 0.5f * (leading + trailing)},
            {x, -0.04f, trailing}, {x, -0.09f, 0.5f * (leading + trailing)}};
    };
    kit.loft({blade(0.12f, -1.80f, -0.42f), blade(0.46f, -1.08f, -0.29f),
                 blade(nds88::halfSpan, -0.28f, -0.03f)},
        white);
    kit.lathe(rightEngine, {{-1.12f, 0.11f, white}, {-0.8f, 0.146f, white}, {0.0f, 0.12f, white}}, 8);
    kit.lathe({gunMouth.x, gunMouth.y, 0.0f},
        {{gunMouth.z, 0.028f, white}, {-1.28f, 0.03f, white}, {-1.08f, 0.056f, white},
            {-0.5f, 0.05f, white}},
        4);
    kit.mirrorFrom(right);
    kit.shift(toMiddle);
    return kit.finish(32.0f);
}
