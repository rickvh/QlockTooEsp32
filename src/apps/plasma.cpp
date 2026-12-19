#include "apps/plasma.h"
#include <math.h>
#include "display.h"
#include "image.h"

using namespace qlocktoo;

namespace {
constexpr float BRIGHTNESS = 0.6f;
constexpr float TIME_SCALE = 0.0008f;
constexpr uint32_t FRAME_MS = 30;
}

std::string Plasma::name() {
    return "Plasma";
}

void Plasma::setup() {
    Display::clear();
}

void Plasma::loop() {
    float t = millis() * TIME_SCALE;
    Image frame;
    for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
        for (uint8_t x = 1; x <= Display::WIDTH; x++) {
            float v = sinf(x * 0.6f + t * 2.0f) + sinf(y * 0.7f - t * 1.5f) + sinf((x + y) * 0.4f + t) +
                      sinf(sqrtf((x - 5.5f) * (x - 5.5f) + (y - 5.0f) * (y - 5.0f)) * 0.8f - t * 2.5f);
            float hue = v / 8.0f + 0.5f + t * 0.1f;
            frame.setColor({x, y}, HsbColor(hue - floorf(hue), 1.0f, BRIGHTNESS));
        }
    }
    Display::drawImage(frame);
    Display::show();
    delay(FRAME_MS);
}
