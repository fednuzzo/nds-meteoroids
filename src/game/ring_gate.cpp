#include "ring_gate.h"

#include <cmath>
#include <numbers>

namespace {

constexpr float fullTurn = 2.0f * std::numbers::pi_v<float>;

// Two directions across the ring's plane, at right angles to each other and
// to `normal`.
std::pair<Vec3, Vec3> planeAxes(Vec3 normal)
{
    const Vec3 helper = std::fabs(normal.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 u = normalized(cross(helper, normal));
    const Vec3 v = cross(normal, u);
    return {u, v};
}

} // namespace

std::vector<std::pair<Vec3, Vec3>> ringGateEdges(const RingGate& gate)
{
    using namespace ring_gate;
    const auto [u, v] = planeAxes(gate.normal);
    // A point of the tube's surface: `along` round the ring, `across` round the tube.
    auto at = [&](int along, int across) {
        const float theta = fullTurn * static_cast<float>(along) / segmentsAround;
        const float phi = fullTurn * static_cast<float>(across) / segmentsAcrossTube;
        const Vec3 outwards = u * std::cos(theta) + v * std::sin(theta);
        return gate.centre + outwards * (radius + tubeRadius * std::cos(phi))
            + gate.normal * (tubeRadius * std::sin(phi));
    };

    std::vector<std::pair<Vec3, Vec3>> edges;
    for (int across = 0; across < segmentsAcrossTube; ++across) {
        for (int along = 0; along < segmentsAround; ++along) {
            edges.emplace_back(at(along, across), at(along + 1, across));
        }
    }
    for (int along = 0; along < segmentsAround; along += tubeCircleEvery) {
        for (int across = 0; across < segmentsAcrossTube; ++across) {
            edges.emplace_back(at(along, across), at(along, across + 1));
        }
    }
    return edges;
}

bool passesThrough(Vec3 from, Vec3 to, const RingGate& gate)
{
    const float before = dot(from - gate.centre, gate.normal);
    const float after = dot(to - gate.centre, gate.normal);
    const bool crosses = (before < 0.0f && after >= 0.0f) || (before > 0.0f && after <= 0.0f);
    if (!crosses) {
        return false;
    }
    const float share = before / (before - after);
    const Vec3 onPlane = from + (to - from) * share;
    return length(onPlane - gate.centre) <= ring_gate::radius - ring_gate::tubeRadius;
}

RingCourse::RingCourse(std::vector<RingGate> gates)
    : gates_(std::move(gates))
{
}

bool RingCourse::update(Vec3 from, Vec3 to)
{
    if (next_ >= gates_.size() || !passesThrough(from, to, gates_[next_])) {
        return false;
    }
    gates_[next_].passed = true;
    ++next_;
    return true;
}

std::vector<RingGate> RingCourse::shown() const
{
    const std::size_t count = next_ < gates_.size() ? next_ + 1 : gates_.size();
    return {gates_.begin(), gates_.begin() + static_cast<std::ptrdiff_t>(count)};
}

std::optional<RingGate> RingCourse::next() const
{
    if (next_ >= gates_.size()) {
        return std::nullopt;
    }
    return gates_[next_];
}

int RingCourse::passedCount() const
{
    return static_cast<int>(next_);
}

int RingCourse::size() const
{
    return static_cast<int>(gates_.size());
}

void RingCourse::reset()
{
    for (RingGate& gate : gates_) {
        gate.passed = false;
    }
    next_ = 0;
}
