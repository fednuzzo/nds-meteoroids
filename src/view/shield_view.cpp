#include "shield_view.h"

#include "game/shield_look.h"
#include "game/sphere_mesh.h"

#include "raylib.h"
#include "rlgl.h"

#include <cstring>

namespace {

// Where raylib keeps a mesh's colours among its buffers on the graphics
// card (RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR in rlgl.h).
constexpr int colourBuffer = 3;

SphereMesh sphere;
Mesh bubble{};
Material plain{};
bool loaded = false;

unsigned char channel(float value)
{
    const float clamped = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
    return static_cast<unsigned char>(255.0f * clamped + 0.5f);
}

void load()
{
    sphere = makeSphereMesh(shield_look::splits);
    bubble.vertexCount = static_cast<int>(sphere.points.size());
    bubble.triangleCount = static_cast<int>(sphere.triangles.size());
    const auto vertexCount = static_cast<unsigned int>(bubble.vertexCount);
    const auto triangleCount = static_cast<unsigned int>(bubble.triangleCount);
    bubble.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    bubble.colors = static_cast<unsigned char*>(MemAlloc(vertexCount * 4));
    bubble.indices = static_cast<unsigned short*>(MemAlloc(triangleCount * 3 * sizeof(unsigned short)));
    for (std::size_t i = 0; i < sphere.points.size(); ++i) {
        bubble.vertices[3 * i] = sphere.points[i].x;
        bubble.vertices[3 * i + 1] = sphere.points[i].y;
        bubble.vertices[3 * i + 2] = sphere.points[i].z;
    }
    std::memcpy(bubble.indices, sphere.triangles.data(),
        sphere.triangles.size() * 3 * sizeof(unsigned short));
    UploadMesh(&bubble, true); // dynamic: its glow changes every frame
    plain = LoadMaterialDefault();
    loaded = true;
}

} // namespace

void drawShield(const Shield& shield, Vec3 centre, Vec3 eye)
{
    // Not there while it charges, unless it is still glowing from a knock.
    if (!shield.charged() && shield.secondsSinceHit() >= shield::flashSeconds) {
        return;
    }
    if (!loaded) {
        load();
    }
    using namespace shield_look;
    for (std::size_t i = 0; i < sphere.points.size(); ++i) {
        bubble.colors[4 * i] = channel(colour.red);
        bubble.colors[4 * i + 1] = channel(colour.green);
        bubble.colors[4 * i + 2] = channel(colour.blue);
        const Vec3 sight = normalized(centre + sphere.points[i] * shield::radius - eye);
        bubble.colors[4 * i + 3] = channel(shieldSeenAt(shield, sphere.points[i], sight));
    }
    UpdateMeshBuffer(bubble, colourBuffer, bubble.colors, bubble.vertexCount * 4, 0);

    // A sphere of radius 1, grown to the shield's radius round `centre`.
    Matrix placed{};
    placed.m0 = shield::radius;
    placed.m5 = shield::radius;
    placed.m10 = shield::radius;
    placed.m12 = centre.x;
    placed.m13 = centre.y;
    placed.m14 = centre.z;
    placed.m15 = 1.0f;

    // Seen from inside as well as from outside; its light adds to what is
    // behind, and it hides nothing.
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    DrawMesh(bubble, plain, placed);
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}

void unloadShield()
{
    if (loaded) {
        UnloadMesh(bubble);
        UnloadMaterial(plain);
        bubble = Mesh{};
        plain = Material{};
        loaded = false;
    }
}
