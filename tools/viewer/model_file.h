#pragma once

#include "game/sun_light.h"
#include "game/vec3.h"

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// A model on its way from the code that makes it to the viewer's window
// (NDS-METEOR-118): a plain file in the build folder, never in the
// repository (ADR-4). tools/viewer/export_models writes it each time the
// code changes, and tools/viewer/model_viewer shows it.
// Plain C++: no raylib here, so it can be tested without a window.

struct ModelMesh {
    std::string name;          // as shown: "Navetta"
    std::vector<Vec3> points;  // in the scene's units, forward is -Z, up +Y
    std::vector<Vec3> normals; // outward, of length 1
    std::vector<Rgb> colours;  // its own colours, before any light
    std::vector<Rgb> glows;    // and the light of its own, where it has any
    std::vector<std::array<int, 3>> triangles;
    float glint = 0.0f;      // how strong the sun's glint is on it, 0 for none
    float shininess = 32.0f; // and how sharp
};

namespace model_file {
// How long one unit of the scene is (Federico's decision).
constexpr float metresPerUnit = 5.0f;
} // namespace model_file

// The model as text, and back; nothing if the text is broken or cut short.
std::string toText(const ModelMesh& model);
std::optional<ModelMesh> fromText(const std::string& text);

// Writes `model` to `path`, all at once, so that whoever is watching the
// file never reads half of it. A different model that was there is kept
// beside it, as previousOf(path). Says whether anything changed.
bool saveModel(const ModelMesh& model, const std::filesystem::path& path);
std::optional<ModelMesh> loadModel(const std::filesystem::path& path);
std::filesystem::path previousOf(const std::filesystem::path& path);

// The box the model fits in.
struct ModelBox {
    Vec3 low;
    Vec3 high;

    Vec3 size() const { return high - low; }
    Vec3 middle() const { return (low + high) * 0.5f; }
};
ModelBox boxOf(const ModelMesh& model);

// Its colours lit as in the game, seen from `eye` (ADR-12).
std::vector<Rgb> litModel(const ModelMesh& model, const SceneLight& light, Vec3 eye);
