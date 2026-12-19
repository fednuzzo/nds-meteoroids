#include "model_kit.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <utility>

namespace {

constexpr float fullTurn = 6.28318531f;
constexpr float tiny = 1e-6f;

// A corner's place, rounded, to find the faces that share it.
using Place = std::tuple<int, long, long, long>;

Place placeOf(int solid, Vec3 p)
{
    return {solid, std::lround(p.x * 20000.0f), std::lround(p.y * 20000.0f),
        std::lround(p.z * 20000.0f)};
}

// How a wing section's thickness goes along its chord.
struct ChordStep {
    float along;
    float thick;
};
constexpr std::array<ChordStep, 7> upperSide{{{0.0f, 0.0f}, {0.04f, 0.42f}, {0.16f, 0.80f},
    {0.42f, 1.0f}, {0.78f, 0.58f}, {0.795f, 0.56f}, {1.0f, 0.08f}}};
constexpr float lowerShare = 0.6f;

} // namespace

void ModelKit::triangle(Vec3 a, Vec3 b, Vec3 c, Paint paint)
{
    if (length(cross(b - a, c - a)) > tiny * tiny) {
        faces_.push_back({{a, b, c}, paint, solids_});
    }
}

void ModelKit::quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Paint paint)
{
    // Cut along the shorter diagonal, so that the skin folds gently.
    if (length(c - a) <= length(d - b)) {
        triangle(a, b, c, paint);
        triangle(a, c, d, paint);
    } else {
        triangle(a, b, d, paint);
        triangle(b, c, d, paint);
    }
}

void ModelKit::faceOut(std::size_t first)
{
    float volume = 0.0f;
    const Vec3 from = faces_[first].corners[0];
    for (std::size_t i = first; i < faces_.size(); ++i) {
        const auto& [a, b, c] = faces_[i].corners;
        volume += dot(a - from, cross(b - from, c - from));
    }
    if (volume < 0.0f) {
        for (std::size_t i = first; i < faces_.size(); ++i) {
            std::swap(faces_[i].corners[1], faces_[i].corners[2]);
        }
    }
}

void ModelKit::loft(
    const std::vector<Section>& sections, const std::function<Paint(int, int)>& paint)
{
    const std::size_t first = faces_.size();
    const int count = static_cast<int>(sections.size());
    const int round = static_cast<int>(sections.front().size());
    auto point = [&](int s, int r) {
        return sections[static_cast<std::size_t>(s)][static_cast<std::size_t>(r % round)];
    };
    for (int s = 0; s + 1 < count; ++s) {
        for (int r = 0; r < round; ++r) {
            quad(point(s, r), point(s, r + 1), point(s + 1, r + 1), point(s + 1, r), paint(s, r));
        }
    }
    // The two ends, each a fan round its middle.
    for (const int end : {0, count - 1}) {
        Vec3 middle{};
        for (int r = 0; r < round; ++r) {
            middle = middle + point(end, r) * (1.0f / static_cast<float>(round));
        }
        for (int r = 0; r < round; ++r) {
            const Paint look = paint(std::min(end, count - 2), r);
            if (end == 0) {
                triangle(middle, point(end, r + 1), point(end, r), look);
            } else {
                triangle(middle, point(end, r), point(end, r + 1), look);
            }
        }
    }
    faceOut(first);
    ++solids_;
}

void ModelKit::loft(const std::vector<Section>& sections, Paint paint)
{
    loft(sections, [paint](int, int) { return paint; });
}

void ModelKit::lathe(Vec3 centre, const std::vector<Ring>& rings, int sides)
{
    const std::size_t first = faces_.size();
    auto point = [&](const Ring& ring, int side) {
        const float turn = fullTurn * static_cast<float>(side % sides) / static_cast<float>(sides);
        return centre + Vec3{ring.radius * std::cos(turn), ring.radius * std::sin(turn), ring.z};
    };
    for (std::size_t i = 0; i + 1 < rings.size(); ++i) {
        for (int side = 0; side < sides; ++side) {
            quad(point(rings[i], side), point(rings[i], side + 1), point(rings[i + 1], side + 1),
                point(rings[i + 1], side), rings[i].paint);
        }
    }
    const Vec3 start = centre + Vec3{0.0f, 0.0f, rings.front().z};
    const Vec3 end = centre + Vec3{0.0f, 0.0f, rings.back().z};
    for (int side = 0; side < sides; ++side) {
        triangle(start, point(rings.front(), side + 1), point(rings.front(), side),
            rings.front().paint);
        triangle(end, point(rings.back(), side), point(rings.back(), side + 1), rings.back().paint);
    }
    faceOut(first);
    ++solids_;
}

std::size_t ModelKit::mark() const
{
    return faces_.size();
}

void ModelKit::mirrorFrom(std::size_t mark)
{
    const std::size_t end = faces_.size();
    const int solidsBefore = solids_;
    for (std::size_t i = mark; i < end; ++i) {
        Face face = faces_[i];
        for (Vec3& corner : face.corners) {
            corner.x = -corner.x;
        }
        std::swap(face.corners[1], face.corners[2]); // a mirror turns it inside out
        face.solid += solidsBefore;
        faces_.push_back(face);
    }
    solids_ = 2 * solidsBefore;
}

void ModelKit::shift(Vec3 by)
{
    for (Face& face : faces_) {
        for (Vec3& corner : face.corners) {
            corner = corner + by;
        }
    }
}

KitMesh ModelKit::finish(float creaseDegrees) const
{
    // Each face's own direction, as long as the face is large.
    std::vector<Vec3> facing;
    std::map<Place, std::vector<std::size_t>> sharing;
    for (std::size_t i = 0; i < faces_.size(); ++i) {
        const auto& [a, b, c] = faces_[i].corners;
        facing.push_back(cross(b - a, c - a));
        for (const Vec3& corner : faces_[i].corners) {
            sharing[placeOf(faces_[i].solid, corner)].push_back(i);
        }
    }
    const float crease = std::cos(creaseDegrees * fullTurn / 360.0f);

    KitMesh mesh;
    using Look = std::array<float, 12>; // place, normal, colour, glow
    std::map<Look, int> known;
    for (std::size_t i = 0; i < faces_.size(); ++i) {
        const Vec3 own = normalized(facing[i]);
        std::array<int, 3> corners{};
        for (std::size_t k = 0; k < 3; ++k) {
            const Vec3 corner = faces_[i].corners[k];
            Vec3 normal{};
            for (const std::size_t other : sharing[placeOf(faces_[i].solid, corner)]) {
                if (dot(normalized(facing[other]), own) >= crease) {
                    normal = normal + facing[other];
                }
            }
            normal = normalized(normal);
            const Rgb& colour = faces_[i].paint.colour;
            const Rgb& glow = faces_[i].paint.glow;
            const Look look{corner.x, corner.y, corner.z, normal.x, normal.y, normal.z, colour.red,
                colour.green, colour.blue, glow.red, glow.green, glow.blue};
            const auto [at, isNew] = known.try_emplace(look, static_cast<int>(mesh.points.size()));
            if (isNew) {
                mesh.points.push_back(corner);
                mesh.normals.push_back(normal);
                mesh.colours.push_back(colour);
                mesh.glows.push_back(glow);
            }
            corners[k] = at->second;
        }
        mesh.triangles.push_back(corners);
    }
    return mesh;
}

ModelKit::Section wingSection(Vec3 leading, Vec3 trailing, Vec3 up)
{
    ModelKit::Section section;
    const Vec3 chord = trailing - leading;
    for (const ChordStep& step : upperSide) {
        section.push_back(leading + chord * step.along + up * step.thick);
    }
    for (std::size_t i = upperSide.size() - 1; i > 0; --i) {
        section.push_back(
            leading + chord * upperSide[i].along - up * (lowerShare * upperSide[i].thick));
    }
    return section;
}

bool isFlap(int round)
{
    return round == 5 || round == 7;
}

bool isFlapGap(int round)
{
    return round == 4 || round == 8;
}

ModelKit::Section cutBoxSection(Vec3 centre, float halfWidth, float halfHeight, float cut)
{
    const float w = halfWidth;
    const float h = halfHeight;
    const float c = cut;
    ModelKit::Section section;
    for (const auto& [x, y] : {std::pair{w, -h + c}, {w, h - c}, {w - c, h}, {-w + c, h},
             {-w, h - c}, {-w, -h + c}, {-w + c, -h}, {w - c, -h}}) {
        section.push_back(centre + Vec3{x, y, 0.0f});
    }
    return section;
}
