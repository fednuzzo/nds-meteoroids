#include "noise.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>

namespace {

// The smooth step used to blend between the corners of a cell: flat at both
// ends, so the noise has no visible seams.
float fade(float t)
{
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

float mix(float a, float b, float t)
{
    return a + t * (b - a);
}

// The slope at a corner, chosen by its hash among the 12 directions to the
// edges of a cube, dotted with the offset from that corner.
float slope(int hash, float x, float y, float z)
{
    switch (hash & 15) {
    case 0: return x + y;
    case 1: return -x + y;
    case 2: return x - y;
    case 3: return -x - y;
    case 4: return x + z;
    case 5: return -x + z;
    case 6: return x - z;
    case 7: return -x - z;
    case 8: return y + z;
    case 9: return -y + z;
    case 10: return y - z;
    case 11: return -y - z;
    case 12: return x + y;
    case 13: return -y + z;
    case 14: return -x + y;
    default: return -y - z;
    }
}

} // namespace

Noise::Noise(unsigned int seed)
{
    std::array<int, 256> values{};
    std::iota(values.begin(), values.end(), 0);
    std::mt19937 random(seed);
    std::shuffle(values.begin(), values.end(), random);
    for (std::size_t i = 0; i < 512; ++i) {
        permutation_[i] = values[i % 256];
    }
}

float Noise::at(Vec3 point) const
{
    const float floorX = std::floor(point.x);
    const float floorY = std::floor(point.y);
    const float floorZ = std::floor(point.z);
    const int cellX = static_cast<int>(floorX) & 255;
    const int cellY = static_cast<int>(floorY) & 255;
    const int cellZ = static_cast<int>(floorZ) & 255;
    const float x = point.x - floorX;
    const float y = point.y - floorY;
    const float z = point.z - floorZ;

    const auto& p = permutation_;
    auto hash = [&p](int i) { return p[static_cast<std::size_t>(i)]; };
    const int a = hash(cellX) + cellY;
    const int aa = hash(a) + cellZ;
    const int ab = hash(a + 1) + cellZ;
    const int b = hash(cellX + 1) + cellY;
    const int ba = hash(b) + cellZ;
    const int bb = hash(b + 1) + cellZ;

    const float u = fade(x);
    const float v = fade(y);
    const float w = fade(z);

    const float value = mix(
        mix(mix(slope(hash(aa), x, y, z), slope(hash(ba), x - 1, y, z), u),
            mix(slope(hash(ab), x, y - 1, z), slope(hash(bb), x - 1, y - 1, z), u), v),
        mix(mix(slope(hash(aa + 1), x, y, z - 1), slope(hash(ba + 1), x - 1, y, z - 1), u),
            mix(slope(hash(ab + 1), x, y - 1, z - 1), slope(hash(bb + 1), x - 1, y - 1, z - 1), u), v),
        w);
    return std::clamp(value, -1.0f, 1.0f);
}

float Noise::fractal(Vec3 point, int octaves) const
{
    float sum = 0.0f;
    float strength = 1.0f;
    float total = 0.0f;
    Vec3 scaled = point;
    for (int i = 0; i < octaves; ++i) {
        sum += strength * at(scaled);
        total += strength;
        strength *= 0.5f;
        scaled = scaled * 2.0f;
    }
    return total > 0.0f ? sum / total : 0.0f;
}
