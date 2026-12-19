// Writes the models made by the game's own code into a folder, for the
// viewer's window to show (NDS-METEOR-118). `cmake --build build --target
// models` builds it and runs it. To add a model, add it to allModels().

#include "model_file.h"

#include "game/nds88.h"
#include "game/ship_model.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace {

ModelMesh shipMesh()
{
    KitMesh ship = makeNds88();
    ModelMesh mesh;
    mesh.name = "NDS88";
    mesh.points = std::move(ship.points);
    mesh.normals = std::move(ship.normals);
    mesh.colours = std::move(ship.colours);
    mesh.glows = std::move(ship.glows);
    mesh.triangles = std::move(ship.triangles);
    mesh.glint = shipGlint;
    mesh.shininess = shipShininess;
    return mesh;
}

// Each with the name of its file.
std::vector<std::pair<std::string, ModelMesh>> allModels()
{
    return {{"navetta", shipMesh()}};
}

} // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::fprintf(stderr, "Usage: export_models <folder>\n");
        return 1;
    }
    for (const auto& [file, model] : allModels()) {
        const bool changed =
            saveModel(model, std::filesystem::path(argv[1]) / (file + ".model"));
        std::printf("%s: %zu triangles%s\n", file.c_str(), model.triangles.size(),
            changed ? ", updated" : ", as before");
    }
    return 0;
}
