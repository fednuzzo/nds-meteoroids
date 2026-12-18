#include "earth_view.h"

#include "star_glow.h"

#include "game/earth_surface.h"

#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <thread>
#include <vector>

namespace {

// The ball, of radius 1: meridians and parallels, the first and the last
// meridian in the same place, where the picture joins up with itself.
constexpr int meridians = 128;
constexpr int parallels = 64;
// Where raylib keeps a mesh's colours among its buffers on the graphics
// card (RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR in rlgl.h).
constexpr int colourBuffer = 3;

// The air: how far its picture reaches, as many times the Earth's radius,
// and how strong it is at the brightest.
constexpr int airPictureSize = 512;
constexpr float airReach = 1.12f;
constexpr float airStrength = 0.85f;

// The two pictures of one Earth, known by its seed.
struct EarthPictures {
    unsigned int seed = 0;
    Texture2D day{};
    Texture2D night{};
};

std::vector<EarthPictures> pictures;
Mesh ball{};
Material material{};
Texture2D airAllRound{};  // the edge, as bright all round
Texture2D airOneSide{};   // the same, bright on the right and dark on the left

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * std::clamp(value, 0.0f, 1.0f) + 0.5f);
}

Color toColour(Rgb colour)
{
    return {channel(colour.red), channel(colour.green), channel(colour.blue), 255};
}

void makeBall()
{
    ball = Mesh{};
    ball.vertexCount = (meridians + 1) * (parallels + 1);
    ball.triangleCount = meridians * parallels * 2;
    const auto vertexCount = static_cast<unsigned int>(ball.vertexCount);
    const auto triangleCount = static_cast<unsigned int>(ball.triangleCount);
    ball.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    ball.texcoords = static_cast<float*>(MemAlloc(vertexCount * 2 * sizeof(float)));
    ball.colors = static_cast<unsigned char*>(MemAlloc(vertexCount * 4));
    ball.indices = static_cast<unsigned short*>(MemAlloc(triangleCount * 3 * sizeof(unsigned short)));
    int v = 0;
    for (int p = 0; p <= parallels; ++p) {
        for (int m = 0; m <= meridians; ++m, ++v) {
            const float across = static_cast<float>(m) / static_cast<float>(meridians);
            const float down = static_cast<float>(p) / static_cast<float>(parallels);
            const Vec3 point = earthDirection(across, down);
            ball.vertices[3 * v] = point.x;
            ball.vertices[3 * v + 1] = point.y;
            ball.vertices[3 * v + 2] = point.z;
            ball.texcoords[2 * v] = across;
            ball.texcoords[2 * v + 1] = down;
            ball.colors[4 * v + 3] = 255;
        }
    }
    int i = 0;
    for (int p = 0; p < parallels; ++p) {
        for (int m = 0; m < meridians; ++m) {
            const int a = p * (meridians + 1) + m;
            const int b = a + 1;
            const int c = a + meridians + 1;
            for (const int corner : {a, b, c, b, c + 1, c}) {
                ball.indices[i++] = static_cast<unsigned short>(corner);
            }
        }
    }
    UploadMesh(&ball, true); // the light on it changes as it turns
}

Texture2D toPicture(Image image)
{
    Texture2D picture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&picture);
    SetTextureFilter(picture, TEXTURE_FILTER_TRILINEAR);
    return picture;
}

// The edge of the air, seen flat: a haze that thickens towards the Earth's
// edge, at distance 1 from the middle, and dies away quickly outside it.
Texture2D makeAir(bool oneSide)
{
    Image image = GenImageColor(airPictureSize, airPictureSize, BLACK);
    const float half = static_cast<float>(airPictureSize) / 2.0f;
    for (int y = 0; y < airPictureSize; ++y) {
        for (int x = 0; x < airPictureSize; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half * airReach;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half * airReach;
            const float distance = std::sqrt(dx * dx + dy * dy);
            float light = 0.0f;
            if (distance < 1.0f) {
                light = 0.80f * std::pow(distance, 9.0f);
            } else if (distance < airReach) {
                const float left = (airReach - distance) / (airReach - 1.0f);
                light = 0.80f * left * left * left;
            }
            if (oneSide) {
                light *= std::pow(std::max(0.0f, dx / std::max(distance, 1e-4f)), 0.7f);
            }
            // Paler right at the edge, bluer away from it.
            const float pale = light * light;
            ImageDrawPixel(&image, x, y,
                toColour({0.22f * light + 0.35f * pale, 0.48f * light + 0.25f * pale, light}));
        }
    }
    return toPicture(image);
}

// The matrix that makes the ball as large as `radius`, turns it as `pose`
// says and moves it there.
Matrix placedAs(const PlanetPose& pose, float radius)
{
    const Vec3 x = turnedToWorld(pose, Vec3{1.0f, 0.0f, 0.0f}) * radius;
    const Vec3 y = turnedToWorld(pose, Vec3{0.0f, 1.0f, 0.0f}) * radius;
    const Vec3 z = turnedToWorld(pose, Vec3{0.0f, 0.0f, 1.0f}) * radius;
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

// Colours the ball's points by how each faces the sun, which lies towards
// `toSun` in the ball's own frame, and sends them to the graphics card.
template <typename LightAt>
void lightBall(Vec3 toSun, LightAt lightAt)
{
    for (int v = 0; v < ball.vertexCount; ++v) {
        const Vec3 point{ball.vertices[3 * v], ball.vertices[3 * v + 1], ball.vertices[3 * v + 2]};
        const Rgb light = lightAt(dot(point, toSun));
        ball.colors[4 * v] = channel(light.red);
        ball.colors[4 * v + 1] = channel(light.green);
        ball.colors[4 * v + 2] = channel(light.blue);
    }
    UpdateMeshBuffer(ball, colourBuffer, ball.colors, ball.vertexCount * 4, 0);
}

// The pictures of the Earth made from `seed`, or nothing if not loaded.
const EarthPictures* picturesOf(unsigned int seed)
{
    const auto found = std::find_if(pictures.begin(), pictures.end(),
        [seed](const EarthPictures& earth) { return earth.seed == seed; });
    return found == pictures.end() ? nullptr : &*found;
}

// Draws the ball with `picture` on it.
void drawBall(const Texture2D& picture, const Matrix& place)
{
    material.maps[MATERIAL_MAP_DIFFUSE].texture = picture;
    DrawMesh(ball, material, place);
}

} // namespace

void loadEarth(const PlanetPlan& plan)
{
    if (ball.vertexCount == 0) {
        makeBall();
        material = LoadMaterialDefault();
        airAllRound = makeAir(false);
        airOneSide = makeAir(true);
    }
    if (picturesOf(plan.surfaceSeed) != nullptr) {
        return;
    }

    using namespace earth_surface;
    const EarthSurface surface(plan.surfaceSeed);
    Image day = GenImageColor(pictureWidth, pictureHeight, BLACK);
    Image night = GenImageColor(pictureWidth, pictureHeight, BLACK);
    auto* dayPoints = static_cast<Color*>(day.data);
    auto* nightPoints = static_cast<Color*>(night.data);
    auto paintRow = [&](int y) {
        for (int x = 0; x < pictureWidth; ++x) {
            const EarthPlace place = surface.at(
                earthDirection((static_cast<float>(x) + 0.5f) / static_cast<float>(pictureWidth),
                    (static_cast<float>(y) + 0.5f) / static_cast<float>(pictureHeight)));
            // Brightened as the eye, and the screen, need dark colours to be.
            auto shown = [](float value) { return std::pow(std::clamp(value, 0.0f, 1.0f), 0.75f); };
            dayPoints[y * pictureWidth + x] = toColour({shown(place.colour.red),
                shown(place.colour.green), shown(place.colour.blue)});
            nightPoints[y * pictureWidth + x] = toColour(place.nightLights);
        }
    };
    // Over a million points: the rows are shared out among the processor's
    // cores, each painting its own, so that nobody waits for long.
    const int painters = std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 1, 16);
    std::vector<std::thread> atWork;
    for (int painter = 0; painter < painters; ++painter) {
        atWork.emplace_back([&paintRow, painter, painters] {
            for (int y = painter; y < pictureHeight; y += painters) {
                paintRow(y);
            }
        });
    }
    for (std::thread& painter : atWork) {
        painter.join();
    }
    const EarthPictures earth{plan.surfaceSeed, toPicture(day), toPicture(night)};
    for (const Texture2D& picture : {earth.day, earth.night}) {
        // Joined up round the equator, but not from pole to pole.
        rlTextureParameters(picture.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);
    }
    pictures.push_back(earth);
}

void unloadEarthPictures()
{
    for (const EarthPictures& earth : pictures) {
        UnloadTexture(earth.day);
        UnloadTexture(earth.night);
    }
    pictures.clear();
}

void unloadEarth()
{
    unloadEarthPictures();
    if (ball.vertexCount == 0) {
        return;
    }
    UnloadTexture(airAllRound);
    UnloadTexture(airOneSide);
    UnloadMesh(ball);
    ball = Mesh{};
}

void drawEarth(const PlanetPlan& plan, const PlanetPose& pose, const SceneLight& light)
{
    const EarthPictures* earth = picturesOf(plan.surfaceSeed);
    if (earth == nullptr) {
        return;
    }
    const Matrix place = placedAs(pose, plan.radius);
    const Vec3 toSun = turnedToOwn(pose, directionToSun(light, pose.centre));

    lightBall(toSun, earthDaylight);
    drawBall(earth->day, place);

    // Over it, the cities' lights, added where it is night.
    lightBall(toSun, [](float facing) {
        const float shown = earthNight(facing);
        return Rgb{shown, shown, shown};
    });
    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);
    drawBall(earth->night, place);
    EndBlendMode();
}

void drawEarthAir(const PlanetPlan& plan, const PlanetPose& pose, const SceneLight& light,
    const Camera3D& camera)
{
    const Vec3 eye{camera.position.x, camera.position.y, camera.position.z};
    const Vec3 sight = pose.centre - eye;
    const float distance = length(sight);
    if (picturesOf(plan.surfaceSeed) == nullptr || distance <= 1.01f * plan.radius) {
        return;
    }
    // Drawn on a plane just in front of the Earth, as large as its edge
    // looks from here.
    const Vec3 ahead = sight * (1.0f / distance);
    const float nearer = distance - 1.005f * plan.radius;
    const float edge = nearer * std::tan(std::asin(plan.radius / distance));
    const Vec3 at = eye + ahead * nearer;

    // The way to the sun as the eye sees it: across the view, and towards
    // the eye when the Earth is seen in full light.
    const Vec3 toSun = directionToSun(light, pose.centre);
    const float full = -dot(toSun, ahead);
    const float across = std::sqrt(std::max(0.0f, 1.0f - full * full));
    // The picture is laid square to the line of sight, its right side
    // towards the sun.
    const Vec3 anyUp{camera.up.x, camera.up.y, camera.up.z};
    const Vec3 right = across > 1e-3f ? normalized(toSun + ahead * full) : normalized(cross(ahead, anyUp));
    const Vec3 up = cross(right, ahead);

    const float half = airReach * edge;
    auto drawAir = [&](const Texture2D& picture, float strength) {
        const unsigned char level = channel(airStrength * strength);
        auto corner = [&](float x, float y) {
            const Vec3 point = at + right * (x * half) + up * (y * half);
            rlTexCoord2f(0.5f + 0.5f * x, 0.5f - 0.5f * y);
            rlVertex3f(point.x, point.y, point.z);
        };
        rlSetTexture(picture.id);
        rlBegin(RL_QUADS);
        rlColor4ub(level, level, level, 255);
        corner(-1.0f, 1.0f);
        corner(-1.0f, -1.0f);
        corner(1.0f, -1.0f);
        corner(1.0f, 1.0f);
        rlEnd();
        rlSetTexture(0);
    };
    beginStarGlows();
    drawAir(airOneSide, across);
    // All round when the sun is behind the eye, and when it is right behind
    // the Earth, whose whole edge then lights up.
    drawAir(airAllRound, std::max(0.0f, full) + 0.8f * std::pow(std::max(0.0f, -full), 6.0f));
    endStarGlows();
}
