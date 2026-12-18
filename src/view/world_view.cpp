#include "world_view.h"

#include "raylib.h"

#include <cstring>
#include <utility>

namespace {

// Where raylib keeps a mesh's points and colours among its buffers on the
// graphics card (RL_DEFAULT_SHADER_ATTRIB_LOCATION_... in rlgl.h).
constexpr int pointBuffer = 0;
constexpr int colourBuffer = 3;

std::optional<WorldGround> untouched; // as it was before any crater
std::optional<WorldGround> world;     // as it is now
std::size_t dug = 0;                  // how many craters there are in it
std::vector<Mesh> slices;
Material plain{};

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * value + 0.5f);
}

// Writes the slice's points and colours into the mesh's own copy of them.
void setPoints(Mesh& mesh, const WorldSlice& slice)
{
    for (std::size_t i = 0; i < slice.points.size(); ++i) {
        mesh.vertices[3 * i] = slice.points[i].x;
        mesh.vertices[3 * i + 1] = slice.points[i].y;
        mesh.vertices[3 * i + 2] = slice.points[i].z;
        mesh.colors[4 * i] = channel(slice.colours[i].red);
        mesh.colors[4 * i + 1] = channel(slice.colours[i].green);
        mesh.colors[4 * i + 2] = channel(slice.colours[i].blue);
        mesh.colors[4 * i + 3] = 255;
    }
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
    setPoints(mesh, slice);
    std::memcpy(mesh.indices, slice.triangles.data(),
        slice.triangles.size() * 3 * sizeof(unsigned short));
    UploadMesh(&mesh, true); // dynamic: craters change it
    return mesh;
}

// Sends a slice again, as it is now.
void refresh(int which)
{
    Mesh& mesh = slices[static_cast<std::size_t>(which)];
    setPoints(mesh, world->slice(which, false));
    UpdateMeshBuffer(mesh, pointBuffer, mesh.vertices,
        mesh.vertexCount * 3 * static_cast<int>(sizeof(float)), 0);
    UpdateMeshBuffer(mesh, colourBuffer, mesh.colors, mesh.vertexCount * 4, 0);
}

// Digs the next crater that is not there yet: one a frame, so that none
// takes long, the flash of the blast hiding the wait. Fewer than before means that the
// flight has started over: the ground is whole again first.
void digNew(const std::vector<WorldCrater>& craters)
{
    if (craters.size() < dug) {
        world = untouched;
        dug = 0;
        for (int which = 0; which < defended_world::slices; ++which) {
            refresh(which);
        }
    }
    if (dug < craters.size()) {
        for (const int which : world->dig(craters[dug])) {
            refresh(which);
        }
        ++dug;
    }
}

} // namespace

void loadWorld(std::optional<WorldGround> ground)
{
    if (!ground) {
        return;
    }
    plain = LoadMaterialDefault();
    untouched = ground;
    world = std::move(ground);
    dug = 0;
    for (int which = 0; which < defended_world::slices; ++which) {
        slices.push_back(toMesh(world->slice(which)));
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
    untouched.reset();
    world.reset();
}

void drawWorld(const std::vector<WorldCrater>& craters)
{
    if (slices.empty()) {
        return;
    }
    digNew(craters);
    Matrix inPlace{};
    inPlace.m0 = inPlace.m5 = inPlace.m10 = inPlace.m15 = 1.0f;
    for (const Mesh& mesh : slices) {
        DrawMesh(mesh, plain, inPlace);
    }
}
