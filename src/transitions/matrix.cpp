#include "transitions/matrix.h"
#include <algorithm>
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float STREAK_HUE = 0.33f;
constexpr float STREAK_BRIGHTNESS = 0.75f;
constexpr float TRAIL_LENGTH = 4.0f;
constexpr float MAX_DELAY_SECONDS = 1.5f;
}

Matrix::Matrix(Image &from, Image &to, uint8_t speed) : Transition(from, to) {
    for (auto &column : columns) {
        column.delaySeconds = randomFraction() * MAX_DELAY_SECONDS;
        column.speed = speed * (0.7f + 0.6f * randomFraction());
        totalSeconds = std::max(totalSeconds, column.delaySeconds + (Display::HEIGHT + TRAIL_LENGTH) / column.speed);
    }
}

void Matrix::update() {
    if (startMs == 0) startMs = millis();
    float elapsed = (millis() - startMs) / 1000.0f;
    if (elapsed >= totalSeconds) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }

    Image frame;
    for (uint8_t x = 1; x <= Display::WIDTH; x++) {
        const Column &column = columns[x - 1];
        float head = Display::HEIGHT + 1 - std::max(0.0f, elapsed - column.delaySeconds) * column.speed;
        for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
            float behindHead = y - head;
            if (behindHead < 0) {
                frame.setColor({x, y}, from.getColor({x, y}));
            } else if (behindHead < TRAIL_LENGTH) {
                float saturation = behindHead < 1.0f ? 0.4f : 1.0f;
                frame.setColor({x, y}, HsbColor(STREAK_HUE, saturation, STREAK_BRIGHTNESS * (1.0f - behindHead / TRAIL_LENGTH)));
            } else {
                frame.setColor({x, y}, to.getColor({x, y}));
            }
        }
    }
    Display::drawImage(frame);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}
