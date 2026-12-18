#include "apps/swirl.h"
#include "display.h"
#include <string>

using namespace qlocktoo;

std::string Swirl::name() {
    return "Swirl";
}

void Swirl::setup() {
    Display::clear();
}

void Swirl::loop() {
    uint16_t x_end = width + 1 - x_start;
    uint16_t y_end = height + 1 - y_start;

    hue += 0.01f;
    if (hue > 1) {
        hue = 0;
    }
    HsbColor color(hue, saturation, brightness);

    Display::drawLine(x_start, y_start, x_end, y_end, color);
    if (x_start == width) {
        if (y_start == height) {
            x_start = 1;
            y_start = 1;
        } else {
            y_start++;
        }
    } else {
        y_start = 1;
        x_start++;
    }

    acc += (1 * dir);
    speed += acc;
    if (speed >= 100) {
        speed = 100;
        dir = -1;
    } else if (speed <= 40) {
        speed = 40;
        dir = 1;
    }
    
    Display::show();
    delay(speed);
}