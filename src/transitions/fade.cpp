#include "transitions/fade.h"
#include "display.h"
#include "image.h"

using namespace qlocktoo;

static float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

void Fade::update() {
    if (startMs == 0) startMs = millis();
    float progress = durationMs == 0 ? 1.0f : min(1.0f, (float)(millis() - startMs) / durationMs);

    Image frame = to;
    for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
        for (uint8_t x = 1; x <= Display::WIDTH; x++) {
            auto fromColor = HsbColor(from.getColor({x, y}));
            auto toColor = HsbColor(to.getColor({x, y}));
            frame.setColor({x, y}, HsbColor(
                lerp(fromColor.H, toColor.H, progress),
                lerp(fromColor.S, toColor.S, progress),
                lerp(fromColor.B, toColor.B, progress)
            ));
        }
    }
    Display::drawImage(frame);
    Display::show();
    done = progress >= 1.0f;
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}
