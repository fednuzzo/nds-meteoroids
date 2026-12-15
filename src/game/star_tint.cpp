#include "star_tint.h"

StarTint randomStarTint(std::mt19937& random)
{
    std::uniform_int_distribution<int> percent(0, 99);
    const int roll = percent(random);

    if (roll < 55) {
        return whiteStar;
    }
    if (roll < 75) {
        return bluishStar;
    }
    if (roll < 90) {
        return yellowishStar;
    }
    if (roll < 95) {
        return violetStar;
    }
    return reddishStar;
}
