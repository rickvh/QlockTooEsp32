#include "transitions/typewriter.h"
#include <algorithm>

using namespace qlocktoo;

namespace {
constexpr float PAUSE_SECONDS = 0.6f;
constexpr uint32_t CURSOR_BLINK_MS = 250;
const HsbColor CURSOR_COLOR(0.0f, 0.0f, 0.6f);
const Coordinate HOME = {1, Display::HEIGHT};
}

Typewriter::Typewriter(Image &from, Image &to, uint8_t speed) : Transition(from, to), speed(speed) {
    erasing = collectLetters(from);
    typing = collectLetters(to);
}

std::vector<Typewriter::Letter> Typewriter::collectLetters(Image &image) {
    std::vector<Letter> letters;
    for (uint8_t y = Display::HEIGHT; y >= 1; y--) {
        for (uint8_t x = 1; x <= Display::WIDTH; x++) {
            HsbColor color = image.getColor({x, y});
            if (color.B > 0.0f) letters.push_back({{x, y}, color});
        }
    }
    return letters;
}

void Typewriter::update() {
    if (startMs == 0) startMs = millis();
    float elapsed = (millis() - startMs) / 1000.0f;
    float eraseSeconds = erasing.size() / speed;
    float typeStart = eraseSeconds + PAUSE_SECONDS;
    if (elapsed >= typeStart + typing.size() / speed) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }

    Image frame;
    Coordinate cursor = HOME;
    if (elapsed < eraseSeconds) {
        size_t remaining = erasing.size() - std::min(erasing.size(), (size_t)(elapsed * speed));
        for (size_t i = 0; i < remaining; i++) frame.setColor(erasing[i].position, erasing[i].color);
        if (remaining > 0) cursor = erasing[remaining - 1].position;
    } else if (elapsed >= typeStart) {
        size_t typed = std::min(typing.size() - 1, (size_t)((elapsed - typeStart) * speed));
        for (size_t i = 0; i < typed; i++) frame.setColor(typing[i].position, typing[i].color);
        cursor = typing[typed].position;
    }
    if ((millis() / CURSOR_BLINK_MS) % 2 == 0) frame.setColor(cursor, CURSOR_COLOR);

    Display::drawImage(frame);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}
