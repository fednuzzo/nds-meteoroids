#include "starfield.h"

#include <cmath>

Starfield::Starfield(int starCount, unsigned int seed)
    : random_(seed)
{
    // At the start the stars are spread at every depth, all inside the view.
    stars_.reserve(static_cast<std::size_t>(starCount));
    for (int i = 0; i < starCount; ++i) {
        Star star{};
        star.depth = randomBetween(nearDepth, farDepth);
        star.x = randomBetween(-star.depth, star.depth);
        star.y = randomBetween(-star.depth, star.depth);
        star.twinkle = randomTwinkle(random_);
        star.tint = randomStarTint(random_);
        stars_.push_back(star);
    }
}

void Starfield::update(float seconds)
{
    elapsedSeconds_ += seconds;
    for (Star& star : stars_) {
        star.depth -= speed * seconds;

        const bool tooClose = star.depth < nearDepth;
        const bool outOfView =
            std::abs(star.x) > star.depth || std::abs(star.y) > star.depth;
        if (tooClose || outOfView) {
            placeFarAway(star);
        }
    }
}

const std::vector<Star>& Starfield::stars() const
{
    return stars_;
}

float Starfield::elapsedSeconds() const
{
    return elapsedSeconds_;
}

StarInView Starfield::inView(const Star& star)
{
    StarInView view{};
    view.x = star.x / star.depth;
    view.y = star.y / star.depth;
    // Far stars are faint, near stars are bright.
    view.brightness = (farDepth - star.depth) / (farDepth - nearDepth);
    return view;
}

void Starfield::placeFarAway(Star& star)
{
    star.depth = farDepth;
    star.x = randomBetween(-farDepth, farDepth);
    star.y = randomBetween(-farDepth, farDepth);
}

float Starfield::randomBetween(float low, float high)
{
    std::uniform_real_distribution<float> distribution(low, high);
    return distribution(random_);
}
