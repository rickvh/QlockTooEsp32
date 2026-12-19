#include "transitions/scramble.h"
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float LEAD_IN_SECONDS = 0.6f;
constexpr float SETTLE_SECONDS = 0.3f;
constexpr uint32_t FLICKER_MS = 70;
}

Scramble::Scramble(Image &from, Image &to, uint8_t speed) : Transition(from, to), speed(speed) {
    for (size_t i = 0; i < PIXEL_COUNT; i++) {
        if (from.getPixel(i).B > 0.0f || to.getPixel(i).B > 0.0f) lockOrder[activeCount++] = i;
    }
    for (size_t i = 0; i < activeCount; i++) lockSeconds[lockOrder[i]] = LEAD_IN_SECONDS + i / this->speed;
    shuffleNoise();
}

void Scramble::shuffleNoise() {
    for (auto &color : noise) color = HsbColor(randomFraction(), 1.0f, 0.2f + 0.5f * randomFraction());
}

void Scramble::update() {
    uint32_t now = millis();
    if (startMs == 0) startMs = lastFlickerMs = now;
    float elapsed = (now - startMs) / 1000.0f;
    if (elapsed >= LEAD_IN_SECONDS + activeCount / speed + SETTLE_SECONDS) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }
    if (now - lastFlickerMs >= FLICKER_MS) {
        lastFlickerMs = now;
        shuffleNoise();
    }

    Image frame = to;
    for (size_t i = 0; i < activeCount; i++) {
        size_t cell = lockOrder[i];
        if (elapsed < lockSeconds[cell]) frame.setPixel(cell, noise[cell]);
    }
    Display::drawImage(frame);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}
