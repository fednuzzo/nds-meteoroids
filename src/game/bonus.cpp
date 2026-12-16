#include "bonus.h"

#include "shield_icon.h"
#include "shield_look.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

constexpr float fullTurn = 2.0f * std::numbers::pi_v<float>;
constexpr float radiansPerDegree = std::numbers::pi_v<float> / 180.0f;

// The shield in the middle of the recharge, before turning: the icon's
// outline, its top up, at the front and at the back, joined at each point.
void addShield(std::vector<std::pair<Vec3, Vec3>>& edges)
{
    using namespace bonus;
    const float height = symbolShare * 2.0f * radius;
    const float width = height * static_cast<float>(shield_icon::width)
        / static_cast<float>(shield_icon::height);
    const std::vector<IconPoint> outline = shieldIconOutline();
    auto at = [&](const IconPoint& point, float z) {
        return Vec3{(point.across - 0.5f) * width, (0.5f - point.down) * height, z};
    };
    const float front = 0.5f * symbolThickness;
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const IconPoint& here = outline[i];
        const IconPoint& next = outline[(i + 1) % outline.size()];
        edges.emplace_back(at(here, front), at(next, front));
        edges.emplace_back(at(here, -front), at(next, -front));
        edges.emplace_back(at(here, front), at(here, -front));
    }
}

} // namespace

Rgb bonusColour(BonusKind kind)
{
    switch (kind) {
    case BonusKind::ShieldRecharge:
        return shield_look::colour;
    }
    return shield_look::colour;
}

std::vector<std::pair<Vec3, Vec3>> bonusEdges(const Bonus& item)
{
    using namespace bonus;
    std::vector<std::pair<Vec3, Vec3>> local;
    // The coin, its face across the Z axis.
    auto onRim = [](int step, float z) {
        const float angle = fullTurn * static_cast<float>(step) / segments;
        return Vec3{radius * std::cos(angle), radius * std::sin(angle), z};
    };
    const float face = 0.5f * thickness;
    for (int step = 0; step < segments; ++step) {
        local.emplace_back(onRim(step, face), onRim(step + 1, face));
        local.emplace_back(onRim(step, -face), onRim(step + 1, -face));
        if (step % rimEvery == 0) {
            local.emplace_back(onRim(step, face), onRim(step, -face));
        }
    }
    switch (item.kind) {
    case BonusKind::ShieldRecharge:
        addShield(local);
        break;
    }

    std::vector<std::pair<Vec3, Vec3>> edges;
    edges.reserve(local.size());
    const Vec3 up{0.0f, 1.0f, 0.0f};
    for (const auto& [from, to] : local) {
        edges.emplace_back(item.position + rotated(from, up, item.spin),
            item.position + rotated(to, up, item.spin));
    }
    return edges;
}

bool takes(Vec3 ship, const Bonus& item)
{
    return length(item.position - ship) <= bonus::takeDistance;
}

std::vector<Bonus> Bonuses::update(float seconds, std::optional<Vec3> ship)
{
    const float turn = bonus::spinDegreesPerSecond * radiansPerDegree * seconds;
    for (Bonus& item : items_) {
        item.spin = std::fmod(item.spin + turn, fullTurn);
    }
    std::vector<Bonus> taken;
    if (!ship) {
        return taken;
    }
    for (const Bonus& item : items_) {
        if (takes(*ship, item)) {
            taken.push_back(item);
        }
    }
    std::erase_if(items_, [&](const Bonus& item) { return takes(*ship, item); });
    return taken;
}

void Bonuses::add(Bonus item)
{
    items_.push_back(item);
}

void Bonuses::clear()
{
    items_.clear();
}

const std::vector<Bonus>& Bonuses::items() const
{
    return items_;
}
