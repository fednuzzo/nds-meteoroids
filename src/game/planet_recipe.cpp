#include "planet_recipe.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

Rgb blend(Rgb a, Rgb b, float t)
{
    return a * (1.0f - t) + b * t;
}

PlanetRecipe earth()
{
    PlanetRecipe recipe;
    recipe.kind = PlanetKind::Earth;
    const Rgb sand{0.82f, 0.76f, 0.56f};
    const Rgb lowland{0.22f, 0.50f, 0.18f};
    const Rgb highland{0.42f, 0.48f, 0.20f};
    const Rgb hills{0.45f, 0.34f, 0.22f};
    const Rgb snow{0.94f, 0.95f, 0.97f};
    recipe.landColours = {
        {0.0f, sand}, {0.06f, sand}, {0.06f, lowland}, {0.4f, highland},
        {0.7f, hills}, {0.7f, snow},
    };
    recipe.deepSea = {0.06f, 0.18f, 0.45f};
    recipe.shallowSea = {0.10f, 0.32f, 0.62f};
    recipe.polarCaps = true;
    recipe.capColour = {0.86f, 0.90f, 0.95f};
    return recipe;
}

PlanetRecipe rocky()
{
    PlanetRecipe recipe;
    recipe.kind = PlanetKind::Rocky;
    recipe.hasSea = false;
    recipe.frequency = 2.2f;
    recipe.relief = 0.035f;
    recipe.seaBias = 0.0f;
    recipe.landColours = {
        {-1.0f, {0.26f, 0.23f, 0.21f}},
        {0.0f, {0.44f, 0.40f, 0.35f}},
        {1.0f, {0.64f, 0.60f, 0.54f}},
    };
    recipe.craterCount = 40;
    recipe.smallestCrater = 0.04f;
    recipe.largestCrater = 0.25f;
    recipe.craterDepth = 0.9f;
    return recipe;
}

PlanetRecipe gas()
{
    PlanetRecipe recipe;
    recipe.kind = PlanetKind::Gas;
    recipe.hasLand = false;
    recipe.bands = {
        {0.90f, 0.82f, 0.66f}, // cream
        {0.80f, 0.60f, 0.36f}, // ochre
        {0.94f, 0.88f, 0.76f}, // pale
        {0.62f, 0.36f, 0.24f}, // rust
        {0.55f, 0.40f, 0.30f}, // brown
    };
    recipe.bandCount = 9.0f;
    recipe.bandWarp = 0.25f;
    return recipe;
}

PlanetRecipe ice()
{
    PlanetRecipe recipe;
    recipe.kind = PlanetKind::Ice;
    recipe.relief = 0.03f;
    recipe.seaBias = 0.0f;
    recipe.landColours = {
        {0.0f, {0.82f, 0.90f, 0.97f}},
        {0.5f, {0.93f, 0.96f, 1.0f}},
        {1.0f, {1.0f, 1.0f, 1.0f}},
    };
    recipe.deepSea = {0.40f, 0.56f, 0.72f};
    recipe.shallowSea = {0.58f, 0.74f, 0.88f};
    recipe.crackWidth = 0.05f;
    recipe.crackColour = {0.35f, 0.50f, 0.68f};
    return recipe;
}

// A direction picked evenly over the whole sphere.
Vec3 randomDirection(std::mt19937& random)
{
    std::uniform_real_distribution<float> height(-1.0f, 1.0f);
    std::uniform_real_distribution<float> turn(0.0f, 6.28318531f);
    const float y = height(random);
    const float ring = std::sqrt(1.0f - y * y);
    const float angle = turn(random);
    return {ring * std::cos(angle), y, ring * std::sin(angle)};
}

} // namespace

PlanetRecipe recipeFor(PlanetKind kind)
{
    switch (kind) {
    case PlanetKind::Rocky:
        return rocky();
    case PlanetKind::Gas:
        return gas();
    case PlanetKind::Ice:
        return ice();
    case PlanetKind::Earth:
        break;
    }
    return earth();
}

std::vector<Crater> cratersOf(const PlanetRecipe& recipe, unsigned int seed)
{
    std::mt19937 random(seed + 1000u);
    std::uniform_real_distribution<float> size(0.0f, 1.0f);
    std::vector<Crater> craters;
    for (int i = 0; i < recipe.craterCount; ++i) {
        const Vec3 direction = randomDirection(random);
        // Small craters are many, large ones few.
        const float t = size(random);
        const float crater = recipe.smallestCrater
            + (recipe.largestCrater - recipe.smallestCrater) * t * t;
        craters.push_back({direction, crater});
    }
    return craters;
}

float craterShape(const std::vector<Crater>& craters, float depth, Vec3 direction)
{
    float shape = 0.0f;
    for (const Crater& crater : craters) {
        const float cosine = std::clamp(dot(direction, crater.direction), -1.0f, 1.0f);
        const float distance = std::acos(cosine) / crater.size; // 1 at the edge
        if (distance >= 1.3f) {
            continue;
        }
        if (distance < 1.0f) {
            shape += depth * (distance * distance - 1.0f); // the bowl
        }
        const float rim = 1.0f - std::abs(distance - 1.0f) / 0.3f;
        if (rim > 0.0f) {
            shape += 0.35f * depth * rim; // the raised edge
        }
    }
    return shape;
}

Rgb colourAt(const std::vector<ColourStop>& stops, float height)
{
    if (stops.empty()) {
        return {};
    }
    if (height <= stops.front().height) {
        return stops.front().colour;
    }
    for (std::size_t i = 1; i < stops.size(); ++i) {
        const ColourStop& below = stops[i - 1];
        const ColourStop& above = stops[i];
        if (height < above.height) {
            const float span = above.height - below.height;
            return blend(below.colour, above.colour, (height - below.height) / span);
        }
    }
    return stops.back().colour;
}
