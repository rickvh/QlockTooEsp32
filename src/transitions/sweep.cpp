#include "transitions/sweep.h"
#include <algorithm>
#include <math.h>
#include "transitions/blend.h"

using namespace qlocktoo;

namespace {
constexpr float GLOW_WIDTH = 1.0f;
constexpr float GLOW_STRENGTH = 0.7f;
const HsbColor GLOW_COLOR(0.0f, 0.0f, 0.75f);
}

Sweep::Sweep(Image &from, Image &to, uint8_t speed, Kind kind) : Transition(from, to), speed(speed) {
    uint32_t direction = esp_random() % 4;
    int originX = 1 + esp_random() % Display::WIDTH;
    int originY = 1 + esp_random() % Display::HEIGHT;
    float farthest = 0;
    for (int y = 1; y <= Display::HEIGHT; y++) {
        for (int x = 1; x <= Display::WIDTH; x++) {
            float d;
            if (kind == Kind::RIPPLE) {
                d = hypotf(x - originX, y - originY);
            } else {
                const float distances[4] = {(float)(x - 1), (float)(Display::WIDTH - x), (float)(y - 1), (float)(Display::HEIGHT - y)};
                d = distances[direction];
            }
            distance[(y - 1) * Display::WIDTH + (x - 1)] = d;
            farthest = std::max(farthest, d);
        }
    }
    totalSeconds = (farthest + 2 * GLOW_WIDTH) / speed;
}

void Sweep::update() {
    if (startMs == 0) startMs = millis();
    float elapsed = (millis() - startMs) / 1000.0f;
    if (elapsed >= totalSeconds) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }

    float front = elapsed * speed - GLOW_WIDTH;
    Image frame;
    for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
        for (uint8_t x = 1; x <= Display::WIDTH; x++) {
            float d = distance[(y - 1) * Display::WIDTH + (x - 1)];
            HsbColor color = d < front ? to.getColor({x, y}) : from.getColor({x, y});
            float fromFront = fabsf(d - front);
            if (fromFront < GLOW_WIDTH) color = blend(color, GLOW_COLOR, (1.0f - fromFront / GLOW_WIDTH) * GLOW_STRENGTH);
            frame.setColor({x, y}, color);
        }
    }
    Display::drawImage(frame);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}
