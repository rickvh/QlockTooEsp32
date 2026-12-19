#include "ambient.h"
#include <algorithm>
#include <math.h>
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float MAX_FRAME_SECONDS = 0.2f;
constexpr size_t FLAKES_PER_INTENSITY = 3;
constexpr float BRIGHTNESS_PER_LEVEL = 0.1f;
constexpr float MAX_FLAKE_DRIFT = 0.4f;
constexpr float TWINKLE_COVERAGE_PER_INTENSITY = 0.03f;
constexpr float TWINKLE_SECONDS_AT_SPEED_1 = 3.0f;
const HsbColor TWINKLE_COLORS[] = {
    HsbColor(0.1f, 0.4f, 1.0f),
    HsbColor(0.0f, 1.0f, 1.0f),
    HsbColor(0.33f, 1.0f, 1.0f),
    HsbColor(0.12f, 1.0f, 1.0f),
};
}

bool Ambient::apply(Image &image) {
    const AmbientConfig &config = ConfigService::AMBIENT;
    uint32_t now = millis();
    float elapsedSeconds = std::min(MAX_FRAME_SECONDS, (now - lastFrameMs) / 1000.0f);
    lastFrameMs = now;

    if (config.mode != activeMode) {
        activeMode = config.mode;
        flakes.clear();
        twinkles.fill(Twinkle());
    }
    switch (activeMode) {
        case AmbientMode::SNOW:
            applySnow(image, elapsedSeconds, config);
            return true;
        case AmbientMode::TWINKLE:
            applyTwinkle(image, elapsedSeconds, config);
            return true;
        default:
            return false;
    }
}

// Flakes start above the display, except the first ones, which are spread over the screen so the snow is there right away.
Ambient::Flake Ambient::spawnFlake(bool initial) {
    float y = initial ? 0.5f + randomFraction() * 2 * Display::HEIGHT : Display::HEIGHT + 0.5f + randomFraction() * Display::HEIGHT;
    return {randomFraction() * Display::WIDTH, y, (randomFraction() - 0.5f) * 2 * MAX_FLAKE_DRIFT, 0.7f + 0.6f * randomFraction()};
}

void Ambient::applySnow(Image &image, float elapsedSeconds, const AmbientConfig &config) {
    size_t count = config.snowIntensity * FLAKES_PER_INTENSITY;
    while (flakes.size() < count) flakes.push_back(spawnFlake(true));
    flakes.resize(count);

    for (auto &flake : flakes) {
        flake.y -= config.snowSpeed * flake.speedFactor * elapsedSeconds;
        flake.x += flake.drift * elapsedSeconds;
        if (flake.y < 0.5f) flake = spawnFlake(false);

        long row = lroundf(flake.y);
        long column = ((lroundf(flake.x) % Display::WIDTH) + Display::WIDTH) % Display::WIDTH;
        if (row < 1 || row > Display::HEIGHT) continue;
        Coordinate cell = {(uint8_t)(column + 1), (uint8_t)row};
        if (image.getColor(cell).B == 0.0f) image.setColor(cell, HsbColor(0.0f, 0.0f, config.snowBrightness * BRIGHTNESS_PER_LEVEL));
    }
}

void Ambient::applyTwinkle(Image &image, float elapsedSeconds, const AmbientConfig &config) {
    float baseSeconds = TWINKLE_SECONDS_AT_SPEED_1 / config.twinkleSpeed;
    float startChance = config.twinkleIntensity * TWINKLE_COVERAGE_PER_INTENSITY / baseSeconds * elapsedSeconds;

    for (size_t i = 0; i < twinkles.size(); i++) {
        Twinkle &twinkle = twinkles[i];
        if (twinkle.duration > 0) {
            twinkle.age += elapsedSeconds;
            if (twinkle.age >= twinkle.duration) twinkle.duration = 0;
        } else if (randomFraction() < startChance) {
            twinkle.age = 0;
            twinkle.duration = baseSeconds * (0.7f + 0.6f * randomFraction());
            twinkle.color = TWINKLE_COLORS[esp_random() % (sizeof(TWINKLE_COLORS) / sizeof(TWINKLE_COLORS[0]))];
        }
        if (twinkle.duration <= 0) continue;

        Coordinate cell = {(uint8_t)(i % Display::WIDTH + 1), (uint8_t)(i / Display::WIDTH + 1)};
        if (image.getColor(cell).B != 0.0f) continue;
        float brightness = config.twinkleBrightness * BRIGHTNESS_PER_LEVEL * sinf(M_PI * twinkle.age / twinkle.duration);
        image.setColor(cell, HsbColor(twinkle.color.H, twinkle.color.S, brightness));
    }
}
