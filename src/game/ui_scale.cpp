#include "ui_scale.h"

#include <algorithm>
#include <cmath>

UiScale::UiScale(int windowHeight)
{
    if (windowHeight > 0) {
        factor_ = static_cast<float>(windowHeight) / static_cast<float>(referenceHeight);
    }
}

float UiScale::factor() const
{
    return factor_;
}

int UiScale::px(int sizeAt720) const
{
    const auto scaled = static_cast<int>(std::lround(static_cast<float>(sizeAt720) * factor_));
    return std::max(1, scaled);
}
