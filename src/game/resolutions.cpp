#include "resolutions.h"

#include <algorithm>

namespace {

long area(Resolution size)
{
    return static_cast<long>(size.width) * static_cast<long>(size.height);
}

} // namespace

bool fitsOnScreen(Resolution size, int screenWidth, int screenHeight)
{
    if (screenWidth <= 0 || screenHeight <= 0) {
        return true;
    }
    return size.width < screenWidth && size.height < screenHeight;
}

std::vector<Resolution> resolutionsThatFit(int screenWidth, int screenHeight)
{
    std::vector<Resolution> fitting;
    for (const Resolution& size : presetResolutions) {
        if (fitsOnScreen(size, screenWidth, screenHeight)) {
            fitting.push_back(size);
        }
    }
    if (fitting.empty()) {
        fitting.push_back(presetResolutions.front());
    }
    return fitting;
}

Resolution nextResolution(const std::vector<Resolution>& choices, Resolution current)
{
    if (choices.empty()) {
        return current;
    }

    const auto found = std::find(choices.begin(), choices.end(), current);
    if (found != choices.end()) {
        const auto next = found + 1;
        return next == choices.end() ? choices.front() : *next;
    }

    for (const Resolution& size : choices) {
        if (area(size) > area(current)) {
            return size;
        }
    }
    return choices.front();
}

std::string resolutionText(Resolution size)
{
    return std::to_string(size.width) + "x" + std::to_string(size.height);
}
