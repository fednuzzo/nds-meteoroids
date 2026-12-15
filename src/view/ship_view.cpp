#include "ship_view.h"

#include "raylib.h"

#include <cstring>

namespace {

// Where raylib keeps a mesh's colours among its buffers on the graphics
// card (RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR in rlgl.h).
constexpr int colourBuffer = 3;

Mesh shipMesh{};
Material plain{};

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * value + 0.5f);
}

void setColours(Mesh& mesh, const std::vector<Rgb>& colours)
{
    for (std::size_t i = 0; i < colours.size(); ++i) {
        mesh.colors[4 * i] = channel(colours[i].red);
        mesh.colors[4 * i + 1] = channel(colours[i].green);
        mesh.colors[4 * i + 2] = channel(colours[i].blue);
        mesh.colors[4 * i + 3] = 255;
    }
}

// The matrix that turns the ship's own frame as `pose` says and moves it
// to the pose's position. Its columns are where the three axes end up.
Matrix placedAs(const ShipPose& pose)
{
    const Vec3 x = pose.turnedToScene({1.0f, 0.0f, 0.0f});
    const Vec3 y = pose.turnedToScene({0.0f, 1.0f, 0.0f});
    const Vec3 z = pose.turnedToScene({0.0f, 0.0f, 1.0f});

    Matrix matrix{};
    matrix.m0 = x.x;
    matrix.m1 = x.y;
    matrix.m2 = x.z;
    matrix.m4 = y.x;
    matrix.m5 = y.y;
    matrix.m6 = y.z;
    matrix.m8 = z.x;
    matrix.m9 = z.y;
    matrix.m10 = z.z;
    matrix.m12 = pose.position.x;
    matrix.m13 = pose.position.y;
    matrix.m14 = pose.position.z;
    matrix.m15 = 1.0f;
    return matrix;
}

} // namespace

void loadShip(const ShipModel& model)
{
    plain = LoadMaterialDefault();

    Mesh mesh{};
    mesh.vertexCount = static_cast<int>(model.points.size());
    mesh.triangleCount = static_cast<int>(model.triangles.size());
    const auto vertexCount = static_cast<unsigned int>(mesh.vertexCount);
    const auto triangleCount = static_cast<unsigned int>(mesh.triangleCount);
    mesh.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(vertexCount * 4));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(triangleCount * 3 * sizeof(unsigned short)));

    for (std::size_t i = 0; i < model.points.size(); ++i) {
        mesh.vertices[3 * i] = model.points[i].x;
        mesh.vertices[3 * i + 1] = model.points[i].y;
        mesh.vertices[3 * i + 2] = model.points[i].z;
        mesh.normals[3 * i] = model.normals[i].x;
        mesh.normals[3 * i + 1] = model.normals[i].y;
        mesh.normals[3 * i + 2] = model.normals[i].z;
    }
    setColours(mesh, model.colours);
    std::memcpy(mesh.indices, model.triangles.data(),
        model.triangles.size() * 3 * sizeof(unsigned short));

    // Dynamic: the colours change on every frame.
    UploadMesh(&mesh, true);
    shipMesh = mesh;
}

void unloadShip()
{
    if (shipMesh.vertexCount > 0) {
        UnloadMesh(shipMesh);
    }
    shipMesh = Mesh{};
    UnloadMaterial(plain);
    plain = Material{};
}

void drawShip(const ShipModel& model, const ShipPose& pose, const SceneLight& light, Vec3 eye)
{
    if (shipMesh.vertexCount == 0) {
        return;
    }
    setColours(shipMesh, litShip(model, pose, light, eye));
    UpdateMeshBuffer(shipMesh, colourBuffer, shipMesh.colors, shipMesh.vertexCount * 4, 0);
    DrawMesh(shipMesh, plain, placedAs(pose));
}
