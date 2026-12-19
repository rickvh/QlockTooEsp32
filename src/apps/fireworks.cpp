#include "apps/fireworks.h"
#include <algorithm>
#include <math.h>
#include "display.h"
#include "image.h"
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float MAX_FRAME_SECONDS = 0.1f;
constexpr uint32_t FRAME_MS = 30;
constexpr size_t MAX_ROCKETS = 2;
constexpr size_t SPARKS_PER_BURST = 14;
constexpr float GRAVITY = 4.0f;
constexpr float DRAG_PER_SECOND = 0.6f;
}

std::string Fireworks::name() {
    return "Fireworks";
}

void Fireworks::setup() {
    Display::clear();
    lastFrameMs = millis();
}

void Fireworks::launch() {
    rockets.push_back({1.0f + randomFraction() * (Display::WIDTH - 1), 0.5f, 9.0f + 3.0f * randomFraction(),
                       5.5f + 3.5f * randomFraction(), randomFraction()});
}

void Fireworks::burst(const Rocket &rocket) {
    float speed = 3.0f + 2.0f * randomFraction();
    for (size_t i = 0; i < SPARKS_PER_BURST; i++) {
        float angle = 2.0f * M_PI * i / SPARKS_PER_BURST;
        float s = speed * (0.7f + 0.3f * randomFraction());
        sparks.push_back({rocket.x, rocket.y, cosf(angle) * s, sinf(angle) * s, 0, 1.0f + 0.6f * randomFraction(),
                          rocket.hue + 0.05f * randomFraction()});
    }
}

void Fireworks::loop() {
    uint32_t now = millis();
    float elapsed = std::min(MAX_FRAME_SECONDS, (now - lastFrameMs) / 1000.0f);
    lastFrameMs = now;

    launchCountdown -= elapsed;
    if (launchCountdown <= 0 && rockets.size() < MAX_ROCKETS) {
        launch();
        launchCountdown = 0.6f + 1.6f * randomFraction();
    }

    Image frame;
    for (size_t i = 0; i < rockets.size();) {
        Rocket &rocket = rockets[i];
        rocket.y += rocket.speed * elapsed;
        if (rocket.y >= rocket.burstY) {
            burst(rocket);
            rockets.erase(rockets.begin() + i);
            continue;
        }
        frame.setColor({(uint8_t)lroundf(rocket.x), (uint8_t)std::max(1L, lroundf(rocket.y))}, HsbColor(0.1f, 0.3f, 0.3f));
        i++;
    }

    float drag = expf(-DRAG_PER_SECOND * elapsed);
    for (size_t i = 0; i < sparks.size();) {
        Spark &spark = sparks[i];
        spark.age += elapsed;
        spark.vx *= drag;
        spark.vy = spark.vy * drag - GRAVITY * elapsed;
        spark.x += spark.vx * elapsed;
        spark.y += spark.vy * elapsed;
        long x = lroundf(spark.x), y = lroundf(spark.y);
        if (spark.age >= spark.life || y < 1) {
            sparks.erase(sparks.begin() + i);
            continue;
        }
        i++;
        if (x < 1 || x > Display::WIDTH || y > Display::HEIGHT) continue;

        float fade = 0.3f - spark.age / spark.life;
        Coordinate cell = {(uint8_t)x, (uint8_t)y};
        if (frame.getColor(cell).B < fade) {
            frame.setColor(cell, HsbColor(spark.hue - floorf(spark.hue), 1.0f - 0.5f * (0.6f - fade), fade));
        }
    }

    Display::drawImage(frame);
    Display::show();
    delay(FRAME_MS);
}
