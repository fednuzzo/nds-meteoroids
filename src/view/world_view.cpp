#include "world_view.h"

#include "raylib.h"

#include <cstring>

namespace {

std::vector<Mesh> slices;
Material plain{};

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * value + 0.5f);
}

Mesh toMesh(const WorldSlice& slice)
{
    Mesh mesh{};
    mesh.vertexCount = static_cast<int>(slice.points.size());
    mesh.triangleCount = static_cast<int>(slice.triangles.size());
    const auto vertexCount = static_cast<unsigned int>(mesh.vertexCount);
    const auto triangleCount = static_cast<unsigned int>(mesh.triangleCount);
    mesh.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(vertexCount * 4));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(triangleCount * 3 * sizeof(unsigned short)));
    for (std::size_t i = 0; i < slice.points.size(); ++i) {
        mesh.vertices[3 * i] = slice.points[i].x;
        mesh.vertices[3 * i + 1] = slice.points[i].y;
        mesh.vertices[3 * i + 2] = slice.points[i].z;
        mesh.colors[4 * i] = channel(slice.colours[i].red);
        mesh.colors[4 * i + 1] = channel(slice.colours[i].green);
        mesh.colors[4 * i + 2] = channel(slice.colours[i].blue);
        mesh.colors[4 * i + 3] = 255;
    }
    std::memcpy(mesh.indices, slice.triangles.data(),
        slice.triangles.size() * 3 * sizeof(unsigned short));
    UploadMesh(&mesh, false);
    return mesh;
}

} // namespace

void loadWorld(const std::vector<WorldSlice>& cap)
{
    plain = LoadMaterialDefault();
    for (const WorldSlice& slice : cap) {
        slices.push_back(toMesh(slice));
    }
}

void unloadWorld()
{
    if (slices.empty()) {
        return;
    }
    for (Mesh& mesh : slices) {
        UnloadMesh(mesh);
    }
    slices.clear();
    UnloadMaterial(plain);
    plain = Material{};
}

void drawWorld()
{
    Matrix inPlace{};
    inPlace.m0 = inPlace.m5 = inPlace.m10 = inPlace.m15 = 1.0f;
    for (const Mesh& mesh : slices) {
        DrawMesh(mesh, plain, inPlace);
    }
}
