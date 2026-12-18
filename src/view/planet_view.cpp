#include "planet_view.h"

#include "cloud_puff.h"
#include "earth_view.h"
#include "star_glow.h"

#include "raylib.h"

#include <algorithm>

#include <cstring>
#include <optional>

namespace {

// How much a puff of cloud covers what is behind it, and how bright the
// dust is at its heart, when fully lit.
constexpr float cloudCover = 0.55f;
constexpr float dustStrength = 0.45f;

// Where raylib keeps a mesh's colours among its buffers on the graphics
// card (RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR in rlgl.h).
constexpr int colourBuffer = 3;

struct PlanetMeshes {
    Mesh land{};
    Mesh sea{};
    std::optional<PlanetPose> litFor; // the pose its colours were lit for
};

std::vector<PlanetMeshes> loaded;
Material plain{};

// The matrix that turns a mesh as `pose` says, then moves its centre to
// the pose's centre. Its columns are where the three axes end up.
Matrix placedAs(const PlanetPose& pose)
{
    const Vec3 x = turnedToWorld(pose, Vec3{1.0f, 0.0f, 0.0f});
    const Vec3 y = turnedToWorld(pose, Vec3{0.0f, 1.0f, 0.0f});
    const Vec3 z = turnedToWorld(pose, Vec3{0.0f, 0.0f, 1.0f});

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
    matrix.m12 = pose.centre.x;
    matrix.m13 = pose.centre.y;
    matrix.m14 = pose.centre.z;
    matrix.m15 = 1.0f;
    return matrix;
}

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * value + 0.5f);
}

// Writes `colours` into the mesh's own copy of its colours.
void setColours(Mesh& mesh, const std::vector<Rgb>& colours)
{
    for (std::size_t i = 0; i < colours.size(); ++i) {
        mesh.colors[4 * i] = channel(colours[i].red);
        mesh.colors[4 * i + 1] = channel(colours[i].green);
        mesh.colors[4 * i + 2] = channel(colours[i].blue);
        mesh.colors[4 * i + 3] = 255;
    }
}

// One sphere of a planet as a raylib mesh: its points, normals, colours
// (its own, not yet lit) and triangles.
Mesh toMesh(const PlanetSurface& surface)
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
        mesh.vertices[3 * i] = point.x;
        mesh.vertices[3 * i + 1] = point.y;
        mesh.vertices[3 * i + 2] = point.z;
        mesh.normals[3 * i] = normal.x;
        mesh.normals[3 * i + 1] = normal.y;
        mesh.normals[3 * i + 2] = normal.z;
    }
    setColours(mesh, surface.colours);
    std::memcpy(mesh.indices, surface.triangles.data(),
        surface.triangles.size() * 3 * sizeof(unsigned short));

    // Dynamic: the colours change as the planets move and turn.
    UploadMesh(&mesh, true);
    return mesh;
}

// Lights `mesh` again for a planet in `pose`, and sends the new colours.
void relight(Mesh& mesh, const PlanetSurface& surface, const PlanetPose& pose,
    const SceneLight& light)
{
    if (mesh.vertexCount == 0) {
        return;
    }
    setColours(mesh, litColours(surface, pose, light));
    UpdateMeshBuffer(mesh, colourBuffer, mesh.colors, mesh.vertexCount * 4, 0);
}

} // namespace

void loadPlanets(const std::vector<SystemPlanet>& planets)
{
    plain = LoadMaterialDefault();
    for (const SystemPlanet& member : planets) {
        if (member.plan.kind == PlanetKind::Earth) {
            loadEarth(member.plan);
        }
        PlanetMeshes meshes;
        meshes.land = toMesh(member.planet.land);
        meshes.sea = toMesh(member.planet.sea);
        loaded.push_back(meshes);
    }
}

void unloadPlanets()
{
    unloadEarthPictures();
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

void drawPlanets(const std::vector<SystemPlanet>& planets, const std::vector<PlanetPose>& poses,
    const SceneLight& light)
{
    for (std::size_t i = 0; i < planets.size() && i < poses.size() && i < loaded.size(); ++i) {
        PlanetMeshes& meshes = loaded[i];
        const PlanetPose& pose = poses[i];
        if (planets[i].plan.kind == PlanetKind::Earth) {
            drawEarth(planets[i].plan, pose, light);
            continue;
        }
        if (meshes.litFor != pose) {
            relight(meshes.land, planets[i].planet.land, pose, light);
            relight(meshes.sea, planets[i].planet.sea, pose, light);
            meshes.litFor = pose;
        }

        const Matrix place = placedAs(pose);
        if (meshes.sea.vertexCount > 0) {
            DrawMesh(meshes.sea, plain, place);
        }
        if (meshes.land.vertexCount > 0) {
            DrawMesh(meshes.land, plain, place);
        }
    }
}

void drawPlanetParticles(const std::vector<SystemPlanet>& planets,
    const std::vector<PlanetPose>& poses, const std::vector<PlanetParticles>& particles,
    const SceneLight& light, const Camera3D& camera)
{
    auto clamp01 = [](float value) { return std::clamp(value, 0.0f, 1.0f); };
    const std::size_t count = std::min({planets.size(), poses.size(), particles.size()});

    // Each particle as the sun lights it, handed to `draw` with its place.
    auto forEach = [&](ParticleKind kind, auto draw) {
        for (std::size_t i = 0; i < count; ++i) {
            for (const Particle& particle : particles[i].particles) {
                if (particle.kind != kind) {
                    continue;
                }
                const Rgb lit = particle.colour
                    * particleLight(particle, poses[i], planets[i].plan.radius, light);
                const Vec3 place = particleInScene(particle, poses[i]);
                draw(particle, Rgb{clamp01(lit.red), clamp01(lit.green), clamp01(lit.blue)},
                    Vector3{place.x, place.y, place.z});
            }
        }
    };

    // The dust: small lights that add to what is behind them.
    beginStarGlows();
    forEach(ParticleKind::Dust, [&](const Particle& grain, Rgb lit, Vector3 place) {
        drawStarGlow3D(camera, place, grain.size, StarTint{lit.red, lit.green, lit.blue},
            dustStrength);
    });
    endStarGlows();

    // The clouds: puffs that veil the ground, white by day, dark by night.
    beginCloudPuffs();
    forEach(ParticleKind::Cloud, [&](const Particle& puff, Rgb lit, Vector3 place) {
        auto level = [](float value) { return static_cast<unsigned char>(255.0f * value + 0.5f); };
        const Color colour{level(lit.red), level(lit.green), level(lit.blue), level(cloudCover)};
        drawCloudPuff3D(camera, place, puff.size, puff.turn, colour);
    });
    endCloudPuffs();

    for (std::size_t i = 0; i < count; ++i) {
        if (planets[i].plan.kind == PlanetKind::Earth) {
            drawEarthAir(planets[i].plan, poses[i], light, camera);
        }
    }
}
