#include "sphere_mesh.h"

#include <map>
#include <utility>

namespace {

// The 12 corners of an icosahedron and its 20 faces, anticlockwise when
// seen from outside.
SphereMesh icosahedron()
{
    const float t = (1.0f + 2.2360680f) / 2.0f; // the golden ratio
    SphereMesh mesh;
    const Vec3 corners[] = {
        {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
        {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
        {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1},
    };
    for (const Vec3& corner : corners) {
        mesh.points.push_back(normalized(corner));
    }
    mesh.triangles = {
        {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
        {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
        {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
        {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1},
    };
    return mesh;
}

} // namespace

SphereMesh makeSphereMesh(int splits)
{
    SphereMesh mesh = icosahedron();

    for (int split = 0; split < splits; ++split) {
        // The point halfway along each edge, made once and shared by the two
        // triangles on either side of it.
        std::map<std::pair<unsigned short, unsigned short>, unsigned short> middles;
        auto middle = [&mesh, &middles](unsigned short a, unsigned short b) {
            const auto key = a < b ? std::make_pair(a, b) : std::make_pair(b, a);
            const auto found = middles.find(key);
            if (found != middles.end()) {
                return found->second;
            }
            const auto index = static_cast<unsigned short>(mesh.points.size());
            mesh.points.push_back(normalized(mesh.points[a] + mesh.points[b]));
            middles.emplace(key, index);
            return index;
        };

        std::vector<std::array<unsigned short, 3>> finer;
        finer.reserve(mesh.triangles.size() * 4);
        for (const auto& [a, b, c] : mesh.triangles) {
            const unsigned short ab = middle(a, b);
            const unsigned short bc = middle(b, c);
            const unsigned short ca = middle(c, a);
            finer.push_back({a, ab, ca});
            finer.push_back({b, bc, ab});
            finer.push_back({c, ca, bc});
            finer.push_back({ab, bc, ca});
        }
        mesh.triangles = std::move(finer);
    }
    return mesh;
}
