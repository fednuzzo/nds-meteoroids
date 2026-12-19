#include "model_file.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <filesystem>
#include <fstream>

using Catch::Matchers::WithinAbs;
namespace fs = std::filesystem;

namespace {

ModelMesh wedge(float height)
{
    ModelMesh model;
    model.name = "Cuneo di prova";
    model.points = {{0.0f, height, 0.1f}, {-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 1.0f / 3.0f}};
    model.normals = {{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
    model.colours = {{0.5f, 0.6f, 0.7f}, {0.5f, 0.6f, 0.7f}, {0.5f, 0.6f, 0.7f}};
    model.glows = {{}, {0.1f, 0.2f, 0.3f}, {}};
    model.triangles = {{0, 1, 2}};
    model.glint = 0.8f;
    return model;
}

// A folder of its own for each test, gone at the end.
struct TestFolder {
    explicit TestFolder(const char* name)
        : path(fs::temp_directory_path() / (std::string("meteoroids-") + name))
    {
        fs::remove_all(path);
    }
    ~TestFolder() { fs::remove_all(path); }
    fs::path path;
};

} // namespace

TEST_CASE("a model written and read back is the same, to the last digit")
{
    const ModelMesh model = wedge(0.123456789f);
    const auto back = fromText(toText(model));
    REQUIRE(back.has_value());
    REQUIRE(back->name == model.name);
    REQUIRE(back->points == model.points);
    REQUIRE(back->normals == model.normals);
    REQUIRE(back->triangles == model.triangles);
    REQUIRE(back->glows[1].blue == 0.3f);
    REQUIRE(back->glint == model.glint);
    REQUIRE(toText(*back) == toText(model));
}

TEST_CASE("a model cut short or broken is refused")
{
    const std::string whole = toText(wedge(1.0f));
    for (std::size_t length = 0; length + 2 < whole.size(); length += 7) {
        REQUIRE_FALSE(fromText(whole.substr(0, length)).has_value());
    }
    REQUIRE_FALSE(fromText("something else").has_value());
    std::string wrongCorner = whole;
    wrongCorner.replace(wrongCorner.find("0 1 2\nend"), 5, "0 1 9");
    REQUIRE_FALSE(fromText(wrongCorner).has_value());
}

TEST_CASE("saving keeps the version before, only when the model has changed")
{
    const TestFolder folder("saving");
    const fs::path file = folder.path / "cuneo.model";
    REQUIRE_FALSE(loadModel(file).has_value());

    REQUIRE(saveModel(wedge(1.0f), file));
    REQUIRE_FALSE(fs::exists(previousOf(file)));
    REQUIRE_FALSE(saveModel(wedge(1.0f), file)); // the same: nothing to do
    REQUIRE_FALSE(fs::exists(previousOf(file)));

    REQUIRE(saveModel(wedge(2.0f), file));
    REQUIRE(loadModel(file)->points[0].y == 2.0f);
    REQUIRE(loadModel(previousOf(file))->points[0].y == 1.0f);
    REQUIRE_FALSE(saveModel(wedge(2.0f), file));
    REQUIRE(loadModel(previousOf(file))->points[0].y == 1.0f);
}

TEST_CASE("the box of a model holds it all")
{
    const ModelBox box = boxOf(wedge(2.0f));
    REQUIRE(box.size().x == 2.0f);
    REQUIRE(box.size().y == 2.0f);
    REQUIRE(box.middle().x == 0.0f);
    REQUIRE(boxOf(ModelMesh{}).size().x == 0.0f);
}

TEST_CASE("a model is lit as in the game: bright towards the sun, dark away from it")
{
    ModelMesh model = wedge(1.0f);
    model.glint = 0.0f;
    SceneLight light;
    light.sunPosition = {0.0f, 1000.0f, 0.0f};
    const float bright = litModel(model, light, {0.0f, 5.0f, 5.0f})[0].red;
    light.sunPosition = {0.0f, -1000.0f, 0.0f};
    const float dark = litModel(model, light, {0.0f, 5.0f, 5.0f})[0].red;
    REQUIRE_THAT(dark, WithinAbs(0.5 * light.ambient, 1e-4));
    REQUIRE(bright > 5.0f * dark);
    // What glows does so in the dark too.
    REQUIRE(litModel(model, light, {0.0f, 5.0f, 5.0f})[1].blue > dark + 0.2f);
}
