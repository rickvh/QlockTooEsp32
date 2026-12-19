#include "apps/matrixrain.h"
#include <algorithm>
#include <math.h>
#include "image.h"
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float GREEN_HUE = 0.33f;
constexpr float MAX_FRAME_SECONDS = 0.1f;
constexpr uint32_t FRAME_MS = 40;
}

std::string MatrixRain::name() {
    return "MatrixRain";
}

void MatrixRain::respawn(Column &column, bool initial) {
    column.length = 3 + esp_random() % 5;
    column.speed = 3.0f + 6.0f * randomFraction();
    column.head = initial ? Display::HEIGHT * randomFraction() * 2 : Display::HEIGHT + randomFraction() * Display::HEIGHT;
}

void MatrixRain::setup() {
    for (auto &column : columns) respawn(column, true);
    lastFrameMs = millis();
}

void MatrixRain::loop() {
    uint32_t now = millis();
    float elapsed = std::min(MAX_FRAME_SECONDS, (now - lastFrameMs) / 1000.0f);
    lastFrameMs = now;

    Image frame;
    for (size_t i = 0; i < columns.size(); i++) {
        Column &column = columns[i];
        column.head -= column.speed * elapsed;
        if (column.head + column.length < 1) respawn(column, false);

        for (int k = 0; k < column.length; k++) {
            int y = (int)floorf(column.head) + k;
            if (y < 1 || y > Display::HEIGHT) continue;
            HsbColor color = k == 0 ? HsbColor(GREEN_HUE, 0.3f, 0.9f)
                                    : HsbColor(GREEN_HUE, 1.0f, 0.7f * (1.0f - (float)k / column.length));
            frame.setColor({(uint8_t)(i + 1), (uint8_t)y}, color);
        }
    }
    Display::drawImage(frame);
    Display::show();
    delay(FRAME_MS);
}
