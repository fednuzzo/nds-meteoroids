#include "planet_view.h"

#include "raylib.h"

#include <cstring>

namespace {

struct PlanetMeshes {
    Mesh land{};
    Mesh sea{};
};

std::vector<PlanetMeshes> loaded;
Material plain{};

// The matrix that moves a mesh so that its centre is at `centre`.
Matrix movedTo(Vec3 centre)
{
    Matrix matrix{};
    matrix.m0 = 1.0f;
    matrix.m5 = 1.0f;
    matrix.m10 = 1.0f;
    matrix.m15 = 1.0f;
    matrix.m12 = centre.x;
    matrix.m13 = centre.y;
    matrix.m14 = centre.z;
    return matrix;
}

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * value + 0.5f);
}

// One sphere of a planet as a raylib mesh: its points, normals, lit colours
// and triangles.
Mesh toMesh(const PlanetSurface& surface, const std::vector<Rgb>& colours)
{
    Mesh mesh{};
    if (surface.points.empty()) {
        return mesh; // this kind of planet has no such sphere
    }
    mesh.vertexCount = static_cast<int>(surface.points.size());
    mesh.triangleCount = static_cast<int>(surface.triangles.size());

    const auto vertexCount = static_cast<unsigned int>(mesh.vertexCount);
    const auto triangleCount = static_cast<unsigned int>(mesh.triangleCount);
    mesh.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(vertexCount * 4));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(triangleCount * 3 * sizeof(unsigned short)));

    for (std::size_t i = 0; i < surface.points.size(); ++i) {
        const Vec3& point = surface.points[i];
        const Vec3& normal = surface.normals[i];
        const Rgb& colour = colours[i];
        mesh.vertices[3 * i] = point.x;
        mesh.vertices[3 * i + 1] = point.y;
        mesh.vertices[3 * i + 2] = point.z;
        mesh.normals[3 * i] = normal.x;
        mesh.normals[3 * i + 1] = normal.y;
        mesh.normals[3 * i + 2] = normal.z;
        mesh.colors[4 * i] = channel(colour.red);
        mesh.colors[4 * i + 1] = channel(colour.green);
        mesh.colors[4 * i + 2] = channel(colour.blue);
        mesh.colors[4 * i + 3] = 255;
    }
    std::memcpy(mesh.indices, surface.triangles.data(),
        surface.triangles.size() * 3 * sizeof(unsigned short));

    // Dynamic: the colours will change when the planets spin.
    UploadMesh(&mesh, true);
    return mesh;
}

} // namespace

void loadPlanets(const std::vector<Planet>& planets, const SceneLight& light)
{
    plain = LoadMaterialDefault();
    for (const Planet& planet : planets) {
        PlanetMeshes meshes;
        meshes.land = toMesh(planet.land, litColours(planet.land, planet.centre, light));
        meshes.sea = toMesh(planet.sea, litColours(planet.sea, planet.centre, light));
        loaded.push_back(meshes);
    }
}

void unloadPlanets()
{
    for (PlanetMeshes& meshes : loaded) {
        if (meshes.land.vertexCount > 0) {
            UnloadMesh(meshes.land);
        }
        if (meshes.sea.vertexCount > 0) {
            UnloadMesh(meshes.sea);
        }
    }
    loaded.clear();
    UnloadMaterial(plain);
    plain = Material{};
}

void drawPlanets(const std::vector<Planet>& planets)
{
    for (std::size_t i = 0; i < planets.size() && i < loaded.size(); ++i) {
        const Matrix place = movedTo(planets[i].centre);
        if (loaded[i].sea.vertexCount > 0) {
            DrawMesh(loaded[i].sea, plain, place);
        }
        if (loaded[i].land.vertexCount > 0) {
            DrawMesh(loaded[i].land, plain, place);
        }
    }
}
