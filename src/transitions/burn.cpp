#include "transitions/burn.h"
#include "transitions/blend.h"
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float BURN_SECONDS = 0.7f;
constexpr float FADE_IN_SECONDS = 1.0f;
constexpr float FRONT_JITTER_ROWS = 1.5f;
constexpr float ORANGE_HUE = 0.08f;
constexpr float FIRE_BRIGHTNESS = 0.85f;
const HsbColor ASH(0.0f, 1.0f, 0.0f);
}

Burn::Burn(Image &from, Image &to, uint8_t speed) : Transition(from, to) {
    for (int y = 1; y <= Display::HEIGHT; y++) {
        for (int x = 1; x <= Display::WIDTH; x++) {
            ignitionSeconds[(y - 1) * Display::WIDTH + (x - 1)] = (y - 1 + randomFraction() * FRONT_JITTER_ROWS) / speed;
        }
    }
    totalSeconds = (Display::HEIGHT - 1 + FRONT_JITTER_ROWS) / speed + BURN_SECONDS + FADE_IN_SECONDS;
}

void Burn::update() {
    if (startMs == 0) startMs = millis();
    float elapsed = (millis() - startMs) / 1000.0f;
    if (elapsed >= totalSeconds) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }

    Image frame;
    for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
        for (uint8_t x = 1; x <= Display::WIDTH; x++) {
            float age = elapsed - ignitionSeconds[(y - 1) * Display::WIDTH + (x - 1)];
            HsbColor color;
            if (age < 0) {
                color = from.getColor({x, y});
            } else if (age < BURN_SECONDS) {
                float t = age / BURN_SECONDS;
                color = ASH;
                if (from.getColor({x, y}).B > 0.0f) {
                    color = HsbColor(ORANGE_HUE * (1.0f - t), 1.0f, FIRE_BRIGHTNESS * (1.0f - t) * (0.7f + 0.3f * randomFraction()));
                }
            } else if (age < BURN_SECONDS + FADE_IN_SECONDS) {
                color = blend(ASH, to.getColor({x, y}), (age - BURN_SECONDS) / FADE_IN_SECONDS);
            } else {
                color = to.getColor({x, y});
            }
            frame.setColor({x, y}, color);
        }
    }
    Display::drawImage(frame);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}
