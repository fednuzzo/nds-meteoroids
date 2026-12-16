// Paints the app's icon (NDS-METEOR-97) from its shape in src/game/app_icon
// and writes it twice: as the set of pictures macOS's iconutil turns into
// Meteoroids.icns, and as Windows' Meteoroids.ico (NDS-METEOR-102). It runs
// on the Mac while the game is built, also for Windows; nothing it writes
// goes into the repository.
//
//   meteoroids_icon <folder ending in .iconset> <file ending in .ico>
//
// The painting is plain arithmetic on a 1024-pixel square of colours; raylib
// only shrinks it to the smaller sizes and makes the PNG pictures.

#include "game/app_icon.h"
#include "game/ico_file.h"

#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int size = 1024;

struct Rgb {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

// The colours, from 0 to 1.
constexpr Rgb skyTop{0.09f, 0.11f, 0.26f};
constexpr Rgb skyBottom{0.02f, 0.03f, 0.09f};
constexpr Rgb rockLine{1.0f, 0.78f, 0.47f}; // warm, like the sun on the rock
constexpr Rgb starLight{0.85f, 0.9f, 1.0f};

// The middle of pixel number `i`.
float middle(int i)
{
    return static_cast<float>(i) + 0.5f;
}

// How far, in pixels, from the point to the segment.
float distanceToSegment(float px, float py, float x0, float y0, float x1, float y1)
{
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float lengthSquared = dx * dx + dy * dy;
    float t = lengthSquared > 0.0f ? ((px - x0) * dx + (py - y0) * dy) / lengthSquared : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    const float ex = px - (x0 + t * dx);
    const float ey = py - (y0 + t * dy);
    return std::sqrt(ex * ex + ey * ey);
}

// How much of the pixel the rounded square covers, from 0 to 1, for a soft edge.
float tileCover(const AppIcon& icon, float px, float py)
{
    const float half = app_icon::tileSize * size / 2.0f;
    const float radius = app_icon::cornerRadius * size;
    const float centre = (icon.tileLeft * size) + half;
    const float qx = std::abs(px - centre) - (half - radius);
    const float qy = std::abs(py - centre) - (half - radius);
    const float outside = std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f))
        + std::min(std::max(qx, qy), 0.0f) - radius;
    return std::clamp(0.5f - outside, 0.0f, 1.0f);
}

void addLight(std::vector<Rgb>& light, int x, int y, Rgb colour, float amount)
{
    Rgb& pixel = light[static_cast<std::size_t>(y * size + x)];
    pixel.r += colour.r * amount;
    pixel.g += colour.g * amount;
    pixel.b += colour.b * amount;
}

std::vector<Rgb> paintLight(const AppIcon& icon)
{
    std::vector<Rgb> light(static_cast<std::size_t>(size * size));

    // The stars: soft dots.
    for (const IconStar& star : icon.stars) {
        const float cx = star.x * size;
        const float cy = star.y * size;
        const float r = star.radius * size;
        const int reach = static_cast<int>(r * 4.0f) + 2;
        for (int y = std::max(0, static_cast<int>(cy) - reach); y <= std::min(size - 1, static_cast<int>(cy) + reach); ++y) {
            for (int x = std::max(0, static_cast<int>(cx) - reach); x <= std::min(size - 1, static_cast<int>(cx) + reach); ++x) {
                const float d = std::hypot(middle(x) - cx, middle(y) - cy) / r;
                addLight(light, x, y, starLight, star.brightness * std::exp(-d * d));
            }
        }
    }

    // The rock's lines: a bright core and a wide soft glow, brighter at the front.
    constexpr float core = 2.6f;  // half width of the line, in pixels
    constexpr float glow = 14.0f; // how far the glow reaches
    for (const IconLine& line : icon.lines) {
        const float x0 = line.x0 * size;
        const float y0 = line.y0 * size;
        const float x1 = line.x1 * size;
        const float y1 = line.y1 * size;
        const float brightness = 0.25f + 0.75f * line.nearness;
        const int left = std::max(0, static_cast<int>(std::min(x0, x1) - 2.0f * glow));
        const int right = std::min(size - 1, static_cast<int>(std::max(x0, x1) + 2.0f * glow));
        const int top = std::max(0, static_cast<int>(std::min(y0, y1) - 2.0f * glow));
        const int bottom = std::min(size - 1, static_cast<int>(std::max(y0, y1) + 2.0f * glow));
        for (int y = top; y <= bottom; ++y) {
            for (int x = left; x <= right; ++x) {
                const float d = distanceToSegment(middle(x), middle(y), x0, y0, x1, y1);
                const float coreAmount = std::clamp(core + 0.5f - d, 0.0f, 1.0f);
                const float glowAmount = 0.1f * std::exp(-(d / glow) * (d / glow));
                addLight(light, x, y, rockLine, brightness * (0.9f * coreAmount + glowAmount));
            }
        }
    }
    return light;
}

Image paintIcon()
{
    const AppIcon icon = makeAppIcon();
    const std::vector<Rgb> light = paintLight(icon);

    Image image = GenImageColor(size, size, BLANK);
    auto* pixels = static_cast<Color*>(image.data);
    const float top = icon.tileTop * size;
    const float height = app_icon::tileSize * size;
    for (int y = 0; y < size; ++y) {
        const float t = std::clamp((static_cast<float>(y) - top) / height, 0.0f, 1.0f);
        for (int x = 0; x < size; ++x) {
            const float cover = tileCover(icon, middle(x), middle(y));
            if (cover <= 0.0f) {
                continue;
            }
            const Rgb& extra = light[static_cast<std::size_t>(y * size + x)];
            // The sky, from the top down, with the light added and gently
            // kept below white.
            const auto channel = [t](float from, float to, float added) {
                const float value = from + (to - from) * t + added;
                const float shown = (1.0f - std::exp(-2.2f * value)) / (1.0f - std::exp(-2.2f));
                return static_cast<unsigned char>(255.0f * std::clamp(shown, 0.0f, 1.0f));
            };
            pixels[y * size + x] = Color{
                channel(skyTop.r, skyBottom.r, extra.r),
                channel(skyTop.g, skyBottom.g, extra.g),
                channel(skyTop.b, skyBottom.b, extra.b),
                static_cast<unsigned char>(255.0f * cover),
            };
        }
    }
    return image;
}

// The picture at `side` pixels, as a PNG file in memory.
std::vector<std::uint8_t> pngAt(const Image& full, int side)
{
    Image picture = ImageCopy(full);
    ImageResize(&picture, side, side);
    int length = 0;
    unsigned char* data = ExportImageToMemory(picture, ".png", &length);
    UnloadImage(picture);
    std::vector<std::uint8_t> png;
    if (data != nullptr) {
        png.assign(data, data + length);
        MemFree(data);
    }
    return png;
}

// Writes Windows' icon: the sizes Explorer and the taskbar use, in one file.
bool writeIco(const Image& full, const std::filesystem::path& file)
{
    std::vector<IcoPicture> pictures;
    for (const int side : {16, 24, 32, 48, 64, 128, 256}) {
        IcoPicture picture{side, pngAt(full, side)};
        if (picture.png.empty()) {
            return false;
        }
        pictures.push_back(std::move(picture));
    }
    const std::vector<std::uint8_t> bytes = makeIcoFile(pictures);
    std::ofstream out(file, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

} // namespace

int main(int argc, char** argv)
{
    if (argc != 3) {
        std::fprintf(stderr, "usage: meteoroids_icon <folder.iconset> <file.ico>\n");
        return 2;
    }
    SetTraceLogLevel(LOG_WARNING);
    const std::filesystem::path folder = argv[1];
    std::filesystem::create_directories(folder);

    const Image full = paintIcon();
    // The sizes macOS asks of an icon set, in points, each also at twice the pixels.
    const std::array<int, 5> points{16, 32, 128, 256, 512};
    bool written = true;
    for (const int side : points) {
        for (const int scale : {1, 2}) {
            Image picture = ImageCopy(full);
            ImageResize(&picture, side * scale, side * scale);
            const std::string name = "icon_" + std::to_string(side) + "x" + std::to_string(side)
                + (scale == 2 ? "@2x" : "") + ".png";
            written = ExportImage(picture, (folder / name).string().c_str()) && written;
            UnloadImage(picture);
        }
    }
    written = writeIco(full, argv[2]) && written;
    UnloadImage(full);
    return written ? 0 : 1;
}
