// The models' viewer (NDS-METEOR-118): a window with a model in the middle
// of a grid, to turn it round with the mouse while it is being designed. It
// watches the model's file and shows the new shape as soon as it changes,
// from where one was looking. A tool for whoever works on the game: it never
// goes into the packages.
//
//   ModelViewer [model]                  the window
//   ModelViewer [model] --shot <png>     a picture of what the window showed
//                                        last, with no window to be seen
//   ... --view "<yaw> <pitch> <distance> <wires> <previous> <sun behind>
//                <in game>"
//                                        a picture from elsewhere
//   ... --folder <folder>                models from another folder
//
// Its own texts are in Italian, like the game's.

#include "model_file.h"
#include "orbit_view.h"

#include "game/ship_view_point.h"

#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>

namespace {

namespace fs = std::filesystem;

constexpr float fieldOfView = 40.0f;
constexpr double lookEverySeconds = 0.25; // at the file
constexpr double newsSeconds = 2.0;       // how long "aggiornato" shows
constexpr float degreesPerPixel = 0.4f;
constexpr float degreesPerSecond = 90.0f; // with the arrows

constexpr Color background{24, 27, 33, 255};
constexpr Color gridLine{60, 68, 82, 255};
constexpr Color gridBold{98, 112, 135, 255};
constexpr Color wireLine{115, 190, 255, 255};
constexpr Color textColour{205, 213, 225, 255};
constexpr Color quiet{130, 140, 156, 255};

Vector3 toRaylib(Vec3 v)
{
    return {v.x, v.y, v.z};
}

Color toColour(Rgb colour)
{
    auto level = [](float value) {
        return static_cast<unsigned char>(255.0f * std::clamp(value, 0.0f, 1.0f) + 0.5f);
    };
    return {level(colour.red), level(colour.green), level(colour.blue), 255};
}

// The models there are to show: the one being made, and the one before it.
struct Shown {
    std::optional<ModelMesh> now;
    std::optional<ModelMesh> before;

    void load(const fs::path& file)
    {
        // A broken file changes nothing: the last good one stays.
        if (std::optional<ModelMesh> model = loadModel(file)) {
            now = std::move(model);
        }
        if (std::optional<ModelMesh> model = loadModel(previousOf(file))) {
            before = std::move(model);
        }
    }

    const ModelMesh* chosen(const OrbitView& view) const
    {
        if (view.previous && before) {
            return &*before;
        }
        return now ? &*now : nullptr;
    }
};

float longest(Vec3 size)
{
    return std::max({size.x, size.y, size.z, 0.01f});
}

SceneLight lightFor(const OrbitView& view, Vec3 eye, Vec3 middle)
{
    SceneLight light;
    // As in the game's first map, up and to the right of the way ahead; or
    // over the shoulder of whoever looks.
    const Vec3 way = view.sunBehind
        ? normalized(normalized(eye - middle) + Vec3{0.0f, 0.35f, 0.0f})
        : normalized(Vec3{0.55f, 0.35f, -0.75f});
    light.sunPosition = middle + way * 10000.0f;
    return light;
}

void drawGrid(const ModelBox& box)
{
    using model_file::metresPerUnit;
    const float metres = longest(box.size()) * metresPerUnit;
    const float step = gridStepMetres(metres);
    const int lines = static_cast<int>(std::ceil(0.9f * metres / (5.0f * step))) * 5;
    const float unit = step / metresPerUnit;
    const float reach = unit * static_cast<float>(lines);
    const float floor = box.low.y - 0.08f * longest(box.size());
    const Vec3 middle = box.middle();
    for (int i = -lines; i <= lines; ++i) {
        const float at = unit * static_cast<float>(i);
        const Color colour = i % 5 == 0 ? gridBold : gridLine;
        DrawLine3D({middle.x + at, floor, middle.z - reach}, {middle.x + at, floor, middle.z + reach}, colour);
        DrawLine3D({middle.x - reach, floor, middle.z + at}, {middle.x + reach, floor, middle.z + at}, colour);
    }
    // An arrow on the floor, the way the model points.
    const float tip = middle.z - reach;
    const float wing = 1.2f * unit;
    DrawLine3D({middle.x, floor, tip}, {middle.x - wing, floor, tip + 1.6f * wing}, ORANGE);
    DrawLine3D({middle.x, floor, tip}, {middle.x + wing, floor, tip + 1.6f * wing}, ORANGE);
    DrawLine3D({middle.x, floor, tip}, {middle.x, floor, tip + 3.0f * wing}, ORANGE);
}

void drawModel(const ModelMesh& model, const SceneLight& light, Vec3 eye)
{
    const std::vector<Rgb> lit = litModel(model, light, eye);
    for (const auto& corners : model.triangles) {
        rlCheckRenderBatchLimit(3);
        rlBegin(RL_TRIANGLES);
        for (const int corner : corners) {
            const auto i = static_cast<std::size_t>(corner);
            const Color colour = toColour(lit[i]);
            rlColor4ub(colour.r, colour.g, colour.b, 255);
            rlVertex3f(model.points[i].x, model.points[i].y, model.points[i].z);
        }
        rlEnd();
    }
}

void drawWires(const ModelMesh& model, Vec3 eye)
{
    // A touch nearer than the faces, so that they do not hide them.
    auto lifted = [eye](Vec3 point) { return toRaylib(point + (eye - point) * 0.0015f); };
    for (const auto& [a, b, c] : model.triangles) {
        const Vector3 p = lifted(model.points[static_cast<std::size_t>(a)]);
        const Vector3 q = lifted(model.points[static_cast<std::size_t>(b)]);
        const Vector3 r = lifted(model.points[static_cast<std::size_t>(c)]);
        DrawLine3D(p, q, wireLine);
        DrawLine3D(q, r, wireLine);
        DrawLine3D(r, p, wireLine);
    }
}

// Everything, for a picture `width` by `height`.
void drawAll(const Shown& shown, const OrbitView& view, bool news, int width, int height)
{
    ClearBackground(background);
    const int font = std::max(10, height / 40);
    const int margin = font;
    const ModelMesh* model = shown.chosen(view);
    if (model == nullptr) {
        DrawText("Nessun modello ancora: cmake --build build --target models", margin, margin, font,
            textColour);
        return;
    }
    // Framed on the model being made, so that comparing does not shift it.
    const ModelBox frame = boxOf(shown.now ? *shown.now : *model);
    const ViewPoint player = viewPointOf(ShipPose{});
    const Vec3 eye =
        view.inGame ? player.eye : view.eye(frame.middle(), longest(frame.size()));
    Camera3D camera{};
    camera.position = toRaylib(eye);
    camera.target = toRaylib(view.inGame ? eye + player.forward : frame.middle());
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = view.inGame ? ship_view::verticalFieldOfViewDegrees : fieldOfView;
    camera.projection = CAMERA_PERSPECTIVE;

    const float size = longest(frame.size());
    rlSetClipPlanes(0.01 * size, 40.0 * size);
    BeginMode3D(camera);
    if (!view.inGame) {
        drawGrid(frame);
    }
    drawModel(*model, lightFor(view, eye, frame.middle()), eye);
    if (view.wires) {
        drawWires(*model, eye);
    }
    EndMode3D();

    using model_file::metresPerUnit;
    const Vec3 metres = boxOf(*model).size() * metresPerUnit;
    DrawText(model->name.c_str(), margin, margin, 2 * font, textColour);
    DrawText(std::format("{:.1f} m lunga, {:.1f} m larga, {:.1f} m alta", metres.z, metres.x, metres.y).c_str(),
        margin, margin + 5 * font / 2, font, textColour);
    DrawText(std::format("{} triangoli   griglia: {:.0f} m, linee forti ogni {:.0f} m",
                 model->triangles.size(), gridStepMetres(size * metresPerUnit),
                 5.0f * gridStepMetres(size * metresPerUnit)).c_str(),
        margin, margin + 4 * font, font, quiet);
    if (view.previous) {
        const char* text = shown.before ? "VERSIONE PRECEDENTE" : "Non c'è ancora una versione precedente";
        DrawText(text, width - margin - MeasureText(text, 3 * font / 2), margin, 3 * font / 2, ORANGE);
    } else if (news) {
        const char* text = "Aggiornato";
        DrawText(text, width - margin - MeasureText(text, 3 * font / 2), margin, 3 * font / 2, GREEN);
    }
    DrawText("Trascina o frecce: gira   Rotella: zoom   L: linee   Spazio: versione precedente   "
             "S: sole   G: come in gioco   R: da capo",
        margin, height - margin - font, font, quiet);
}

std::optional<OrbitView> savedView(const fs::path& file)
{
    std::ifstream in(file);
    return orbitViewFrom(std::string(std::istreambuf_iterator<char>(in), {}));
}

// A picture of the view, drawn in a window that is never shown: twice as
// large, then made smaller, for smooth edges.
int takeShot(const Shown& shown, const OrbitView& view, const std::string& picture)
{
    constexpr int width = 1600;
    constexpr int height = 1000;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(width, height, "ModelViewer");
    const RenderTexture2D canvas = LoadRenderTexture(2 * width, 2 * height);
    BeginTextureMode(canvas);
    drawAll(shown, view, false, 2 * width, 2 * height);
    EndTextureMode();
    Image image = LoadImageFromTexture(canvas.texture);
    ImageFlipVertical(&image);
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    ImageResize(&image, width, height);
    const bool done = ExportImage(image, picture.c_str());
    UnloadImage(image);
    UnloadRenderTexture(canvas);
    CloseWindow();
    return done ? 0 : 1;
}

void steer(OrbitView& view, float seconds)
{
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        const Vector2 moved = GetMouseDelta();
        view.turn(-moved.x * degreesPerPixel, moved.y * degreesPerPixel);
    }
    const float step = degreesPerSecond * seconds;
    auto held = [](int key) { return IsKeyDown(key) ? 1.0f : 0.0f; };
    view.turn(step * (held(KEY_RIGHT) - held(KEY_LEFT)), step * (held(KEY_UP) - held(KEY_DOWN)));
    view.zoom(GetMouseWheelMove());
    if (IsKeyPressed(KEY_L)) {
        view.wires = !view.wires;
    }
    if (IsKeyPressed(KEY_SPACE)) {
        view.previous = !view.previous;
    }
    if (IsKeyPressed(KEY_S)) {
        view.sunBehind = !view.sunBehind;
    }
    if (IsKeyPressed(KEY_G)) {
        view.inGame = !view.inGame;
    }
    if (IsKeyPressed(KEY_R)) {
        view = OrbitView{};
    }
}

void runWindow(const fs::path& modelFile, const fs::path& viewFile, Shown shown)
{
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 800, "Meteoroids: modelli");
    SetExitKey(KEY_ESCAPE);

    OrbitView view = savedView(viewFile).value_or(OrbitView{});
    OrbitView saved{};
    double lastLook = 0.0;
    double lastNews = -newsSeconds;
    std::error_code ignored;
    fs::file_time_type seen = fs::last_write_time(modelFile, ignored);

    while (!WindowShouldClose()) {
        const double now = GetTime();
        steer(view, GetFrameTime());
        if (now - lastLook > lookEverySeconds) {
            lastLook = now;
            std::error_code missing;
            const fs::file_time_type written = fs::last_write_time(modelFile, missing);
            if (!missing && written != seen) {
                seen = written;
                shown.load(modelFile);
                lastNews = now;
            }
            if (!(view == saved)) {
                saved = view;
                std::ofstream(viewFile) << toText(view);
            }
        }
        BeginDrawing();
        drawAll(shown, view, now - lastNews < newsSeconds, GetScreenWidth(), GetScreenHeight());
        EndDrawing();
    }
    CloseWindow();
}

} // namespace

int main(int argc, char** argv)
{
    std::string model = "navetta";
    std::optional<std::string> picture;
    std::optional<OrbitView> asked;
    fs::path folder = MODELS_FOLDER; // set by CMake: models/ in the build folder
    for (int i = 1; i < argc; ++i) {
        const std::string word = argv[i];
        if (word == "--shot" && i + 1 < argc) {
            picture = argv[++i];
        } else if (word == "--folder" && i + 1 < argc) {
            folder = argv[++i];
        } else if (word == "--view" && i + 1 < argc) {
            asked = orbitViewFrom(argv[++i]);
            if (!asked) {
                std::fprintf(stderr, "--view wants seven numbers\n");
                return 1;
            }
        } else {
            model = word;
        }
    }
    const fs::path modelFile = folder / (model + ".model");
    const fs::path viewFile = folder / (model + ".view");
    Shown shown;
    shown.load(modelFile);
    if (picture) {
        return takeShot(shown, asked.value_or(savedView(viewFile).value_or(OrbitView{})), *picture);
    }
    fs::create_directories(folder);
    runWindow(modelFile, viewFile, std::move(shown));
    return 0;
}
