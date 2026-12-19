#include "model_file.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <sstream>

namespace {

constexpr const char* firstLine = "meteoroids-model 2";

std::optional<std::string> readAll(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

} // namespace

std::string toText(const ModelMesh& model)
{
    std::ostringstream text;
    text.precision(std::numeric_limits<float>::max_digits10);
    text << firstLine << '\n' << model.name << '\n';
    text << model.glint << ' ' << model.shininess << '\n';
    text << model.points.size() << ' ' << model.triangles.size() << '\n';
    for (std::size_t i = 0; i < model.points.size(); ++i) {
        const Vec3& p = model.points[i];
        const Vec3& n = model.normals[i];
        const Rgb& c = model.colours[i];
        const Rgb g = i < model.glows.size() ? model.glows[i] : Rgb{};
        text << p.x << ' ' << p.y << ' ' << p.z << ' ' << n.x << ' ' << n.y << ' ' << n.z << ' '
             << c.red << ' ' << c.green << ' ' << c.blue << ' ' << g.red << ' ' << g.green << ' '
             << g.blue << '\n';
    }
    for (const auto& [a, b, c] : model.triangles) {
        text << a << ' ' << b << ' ' << c << '\n';
    }
    text << "end\n";
    return text.str();
}

std::optional<ModelMesh> fromText(const std::string& text)
{
    std::istringstream in(text);
    std::string line;
    ModelMesh model;
    if (!std::getline(in, line) || line != firstLine || !std::getline(in, model.name)) {
        return std::nullopt;
    }
    std::size_t points = 0;
    std::size_t triangles = 0;
    // Every point takes a line of its own: a count larger than the text is
    // a broken file, not a model to make room for.
    if (!(in >> model.glint >> model.shininess >> points >> triangles) || points > text.size()
        || triangles > text.size()) {
        return std::nullopt;
    }
    for (std::size_t i = 0; i < points; ++i) {
        Vec3 p;
        Vec3 n;
        Rgb c;
        Rgb g;
        if (!(in >> p.x >> p.y >> p.z >> n.x >> n.y >> n.z >> c.red >> c.green >> c.blue >> g.red
                >> g.green >> g.blue)) {
            return std::nullopt;
        }
        model.points.push_back(p);
        model.normals.push_back(n);
        model.colours.push_back(c);
        model.glows.push_back(g);
    }
    for (std::size_t i = 0; i < triangles; ++i) {
        std::array<int, 3> corners{};
        for (int& corner : corners) {
            if (!(in >> corner) || corner < 0 || corner >= static_cast<int>(points)) {
                return std::nullopt;
            }
        }
        model.triangles.push_back(corners);
    }
    if (!(in >> line) || line != "end") {
        return std::nullopt;
    }
    return model;
}

std::filesystem::path previousOf(const std::filesystem::path& path)
{
    std::filesystem::path previous = path;
    previous.replace_extension(".previous.model");
    return previous;
}

bool saveModel(const ModelMesh& model, const std::filesystem::path& path)
{
    const std::string text = toText(model);
    if (readAll(path) == text) {
        return false;
    }
    std::filesystem::create_directories(path.parent_path());
    std::filesystem::path unfinished = path;
    unfinished += ".writing";
    {
        std::ofstream file(unfinished, std::ios::binary);
        file << text;
    }
    if (std::filesystem::exists(path)) {
        std::filesystem::copy_file(
            path, previousOf(path), std::filesystem::copy_options::overwrite_existing);
    }
    std::filesystem::rename(unfinished, path);
    return true;
}

std::optional<ModelMesh> loadModel(const std::filesystem::path& path)
{
    const std::optional<std::string> text = readAll(path);
    return text ? fromText(*text) : std::nullopt;
}

ModelBox boxOf(const ModelMesh& model)
{
    if (model.points.empty()) {
        return {};
    }
    ModelBox box{model.points.front(), model.points.front()};
    for (const Vec3& p : model.points) {
        box.low = {std::min(box.low.x, p.x), std::min(box.low.y, p.y), std::min(box.low.z, p.z)};
        box.high = {std::max(box.high.x, p.x), std::max(box.high.y, p.y), std::max(box.high.z, p.z)};
    }
    return box;
}

std::vector<Rgb> litModel(const ModelMesh& model, const SceneLight& light, Vec3 eye)
{
    std::vector<Rgb> lit;
    lit.reserve(model.points.size());
    for (std::size_t i = 0; i < model.points.size(); ++i) {
        const Vec3& point = model.points[i];
        const Vec3& normal = model.normals[i];
        Rgb colour = model.colours[i] * lightAt(light, point, normal);
        if (model.glint > 0.0f) {
            colour = colour
                + light.sunColour
                    * (model.glint * shineAt(light, point, normal, eye, model.shininess));
        }
        if (i < model.glows.size()) {
            colour = colour + model.glows[i];
        }
        lit.push_back({std::min(colour.red, 1.0f), std::min(colour.green, 1.0f),
            std::min(colour.blue, 1.0f)});
    }
    return lit;
}
