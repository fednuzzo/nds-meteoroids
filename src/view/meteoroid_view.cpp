#include "meteoroid_view.h"

#include "star_glow.h"
#include "world_fall_view.h"

#include "raylib.h"

#include <algorithm>

#include <cstring>
#include <map>
#include <set>

namespace {

// Where raylib keeps a mesh's colours among its buffers on the graphics
// card (RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR in rlgl.h).
constexpr int colourBuffer = 3;

// The flash where a laser hits a hard one.
constexpr float strikeFlashSeconds = 0.35f;
constexpr float strikeFlashSize = 9.0f;
constexpr StarTint strikeTint{1.0f, 0.55f, 0.2f}; // orange

struct LoadedRock {
    MeteoroidShape shape;
    Mesh mesh{};
    std::vector<float> cracks; // of a hard one, opened by the hits
    // Which rock it is: in two scenes (the debug scene and a mission) two
    // different meteoroids may have the same id.
    MeteoroidSize size{};
    unsigned int seed = 0;
};

std::map<int, LoadedRock> rocks; // by meteoroid id
Material plain{};
bool plainLoaded = false;

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * value + 0.5f);
}

// `opacity` from 0 (see-through) to 1 (solid): far away, meteoroids fade.
void setColours(Mesh& mesh, const std::vector<Rgb>& colours, float opacity = 1.0f)
{
    const unsigned char alpha = channel(opacity);
    for (std::size_t i = 0; i < colours.size(); ++i) {
        mesh.colors[4 * i] = channel(colours[i].red);
        mesh.colors[4 * i + 1] = channel(colours[i].green);
        mesh.colors[4 * i + 2] = channel(colours[i].blue);
        mesh.colors[4 * i + 3] = alpha;
    }
}

Mesh toMesh(const MeteoroidShape& shape)
{
    Mesh mesh{};
    mesh.vertexCount = static_cast<int>(shape.points.size());
    mesh.triangleCount = static_cast<int>(shape.triangles.size());
    const auto vertexCount = static_cast<unsigned int>(mesh.vertexCount);
    const auto triangleCount = static_cast<unsigned int>(mesh.triangleCount);
    mesh.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(vertexCount * 4));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(triangleCount * 3 * sizeof(unsigned short)));
    for (std::size_t i = 0; i < shape.points.size(); ++i) {
        mesh.vertices[3 * i] = shape.points[i].x;
        mesh.vertices[3 * i + 1] = shape.points[i].y;
        mesh.vertices[3 * i + 2] = shape.points[i].z;
        mesh.normals[3 * i] = shape.normals[i].x;
        mesh.normals[3 * i + 1] = shape.normals[i].y;
        mesh.normals[3 * i + 2] = shape.normals[i].z;
    }
    setColours(mesh, shape.colours);
    std::memcpy(mesh.indices, shape.triangles.data(),
        shape.triangles.size() * 3 * sizeof(unsigned short));
    UploadMesh(&mesh, true); // dynamic: the colours change as it turns
    return mesh;
}

// The matrix that turns the rock as `pose` says, then moves it to its place.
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

} // namespace

void drawMeteoroids(const std::vector<Meteoroid>& meteoroids, const SceneLight& light)
{
    if (!plainLoaded) {
        plain = LoadMaterialDefault();
        plainLoaded = true;
    }

    // Rocks of meteoroids that have left the scene are let go.
    std::set<int> present;
    for (const Meteoroid& meteoroid : meteoroids) {
        present.insert(meteoroid.id);
    }
    for (auto it = rocks.begin(); it != rocks.end();) {
        if (!present.contains(it->first)) {
            UnloadMesh(it->second.mesh);
            it = rocks.erase(it);
        } else {
            ++it;
        }
    }

    for (const Meteoroid& meteoroid : meteoroids) {
        auto found = rocks.find(meteoroid.id);
        if (found != rocks.end()
            && (found->second.size != meteoroid.size || found->second.seed != meteoroid.seed)) {
            // Another meteoroid with the same id: its own rock replaces the old one.
            UnloadMesh(found->second.mesh);
            rocks.erase(found);
            found = rocks.end();
        }
        if (found == rocks.end()) {
            LoadedRock rock;
            rock.shape = makeMeteoroidShape(meteoroid.size, meteoroid.seed);
            rock.mesh = toMesh(rock.shape);
            if (isHard(meteoroid.size)) {
                rock.cracks = cracksOf(rock.shape, meteoroid.seed);
            }
            rock.size = meteoroid.size;
            rock.seed = meteoroid.seed;
            found = rocks.emplace(meteoroid.id, std::move(rock)).first;
        }
        LoadedRock& rock = found->second;
        if (meteoroid.visibility <= 0.0f) {
            continue; // not there yet, or gone
        }
        const PlanetPose pose = meteoroid.pose();
        std::vector<Rgb> colours = litColours(rock.shape, pose, light);
        if (!meteoroid.strikes.empty() && !rock.cracks.empty()) {
            // The cracks glow with a light of their own, over the sun's.
            const std::vector<Rgb> glow = damageGlow(rock.shape, rock.cracks, meteoroid);
            for (std::size_t i = 0; i < colours.size(); ++i) {
                colours[i] = {std::min(1.0f, colours[i].red + glow[i].red),
                    std::min(1.0f, colours[i].green + glow[i].green),
                    std::min(1.0f, colours[i].blue + glow[i].blue)};
            }
        }
        setColours(rock.mesh, colours, meteoroid.visibility);
        UpdateMeshBuffer(rock.mesh, colourBuffer, rock.mesh.colors, rock.mesh.vertexCount * 4, 0);
        DrawMesh(rock.mesh, plain, placedAs(pose));
    }
}

void drawMeteoroidStrikes(const std::vector<Meteoroid>& meteoroids,
    const std::vector<MeteoroidBurst>& bursts, const Camera3D& camera)
{
    beginStarGlows();
    for (const Meteoroid& meteoroid : meteoroids) {
        const float radius = radiusOf(meteoroid.size);
        for (const MeteoroidStrike& strike : meteoroid.strikes) {
            const float left = 1.0f - strike.seconds / strikeFlashSeconds;
            if (left <= 0.0f) {
                continue;
            }
            const Vec3 at = meteoroid.position
                + turnedToWorld(meteoroid.pose(), strike.at) * (1.08f * radius);
            const Vector3 where{at.x, at.y, at.z};
            drawStarGlow3D(camera, where, strikeFlashSize * (1.6f - 0.6f * left), strikeTint, left);
            drawStarGlow3D(camera, where, 0.4f * strikeFlashSize, whiteStar, left * left);
        }
    }
    for (const MeteoroidBurst& burst : bursts) {
        drawFirePuffs(burstFire(burst), 0.0f, camera);
    }
    endStarGlows();
}

void unloadMeteoroids()
{
    for (auto& [id, rock] : rocks) {
        UnloadMesh(rock.mesh);
    }
    rocks.clear();
    if (plainLoaded) {
        UnloadMaterial(plain);
        plain = Material{};
        plainLoaded = false;
    }
}
