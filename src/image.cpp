#include "image.h"
#include <algorithm>
#include <array>
#include <string>
#include "display.h"

namespace qlocktoo {

// TODO: dit moet in de algehele config staan
const float BRIGHTNESS = 0.75f;
const float WIFI_BRIGHTNESS = 0.1f;

Image::Image() {
    fill(HsbColor(0.0f, 1.0f, 0.0f));
}

Image::Image(Preset preset) {
    HsbColor color(0.0f, 1.0f, 0.0f);
    fill(color);
    color.B = BRIGHTNESS;

    switch (preset) {
        case Preset::Error:
            color.H = 0.0f;

            for (uint8_t y = 0; y < HEIGHT; y++) {
                for (uint8_t x = 0; x < WIDTH; x++) {
                    uint8_t index = y * WIDTH + x;
                    for (const auto& pixel : IMG_ERROR) {
                        if (index == pixel) {
                            pixels[index] = color;
                            break;
                        }
                    }
                }
            }
            break;
        case Preset::Wifi1:
            color.H = 0.47f;
            color.B = WIFI_BRIGHTNESS;

            for (uint8_t y = 0; y < HEIGHT; y++) {
                for (uint8_t x = 0; x < WIDTH; x++) {
                    uint8_t index = y * WIDTH + x;
                    for (const auto& pixel : IMG_WIFI_FRAME_1) {
                        if (index == pixel) {
                            pixels[index] = color;
                            break;
                        }
                    }
                }
            }
            break;
        case Preset::Wifi2:
            color.H = 0.47f;
            color.B = WIFI_BRIGHTNESS;

            for (uint8_t y = 0; y < HEIGHT; y++) {
                for (uint8_t x = 0; x < WIDTH; x++) {
                    uint8_t index = y * WIDTH + x;
                    for (const auto& pixel : IMG_WIFI_FRAME_2) {
                        if (index == pixel) {
                            pixels[index] = color;
                            break;
                        }
                    }
                }
            }
            break;
        case Preset::Wifi3:
            color.H = 0.47f;
            color.B = WIFI_BRIGHTNESS;

            for (uint8_t y = 0; y < HEIGHT; y++) {
                for (uint8_t x = 0; x < WIDTH; x++) {
                    uint8_t index = y * WIDTH + x;
                    for (const auto& pixel : IMG_WIFI_FRAME_3) {
                        if (index == pixel) {
                            pixels[index] = color;
                            break;
                        }
                    }
                }
            }
            break;

        default:
            break;
    }
}

HsbColor Image::getColor(Coordinate coordinate) {
    if (coordinate.x < 1 || coordinate.x > WIDTH || coordinate.y < 1 || coordinate.y > HEIGHT) {
        return HsbColor(0.0f, 0.0f, 0.0f);
    }
    return pixels[pixelIndex(coordinate)];
}

void Image::setColor(Coordinate coordinate, HsbColor color) {
    pixels[pixelIndex(coordinate)] = color;
}

size_t Image::pixelIndex(Coordinate coordinate) {
    return (HEIGHT - coordinate.y) * WIDTH + (coordinate.x - 1);
}

HsbColor Image::getPixel(size_t index) const {
    return pixels[index];
}

void Image::setPixel(size_t index, HsbColor color) {
    pixels[index] = color;
}

void Image::fill(HsbColor color) {
    pixels.fill(color);
}

}  // namespace qlocktoo