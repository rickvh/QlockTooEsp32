#include "apps/countdown.h"
#include <sys/time.h>
#include <time.h>
#include "configservice.h"
#include "display.h"
#include "image.h"

using namespace qlocktoo;

extern QueueHandle_t xChangeAppQueue;

namespace {
constexpr int32_t COUNTDOWN_MS = 60 * 1000;
constexpr int DIGIT_WIDTH = 4;
constexpr int DIGIT_HEIGHT = 7;
constexpr int DIGIT_BOTTOM_ROW = 2;

// Top row first; per row the highest of the DIGIT_WIDTH bits is the leftmost column.
constexpr uint8_t DIGITS[10][DIGIT_HEIGHT] = {
    {0b0110, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b0110},
    {0b0010, 0b0110, 0b0010, 0b0010, 0b0010, 0b0010, 0b0111},
    {0b0110, 0b1001, 0b0001, 0b0010, 0b0100, 0b1000, 0b1111},
    {0b0110, 0b1001, 0b0001, 0b0110, 0b0001, 0b1001, 0b0110},
    {0b0001, 0b0011, 0b0101, 0b1001, 0b1111, 0b0001, 0b0001},
    {0b1111, 0b1000, 0b1110, 0b0001, 0b0001, 0b1001, 0b0110},
    {0b0110, 0b1000, 0b1000, 0b1110, 0b1001, 0b1001, 0b0110},
    {0b1111, 0b0001, 0b0010, 0b0010, 0b0100, 0b0100, 0b0100},
    {0b0110, 0b1001, 0b1001, 0b0110, 0b1001, 0b1001, 0b0110},
    {0b0110, 0b1001, 0b1001, 0b0111, 0b0001, 0b0001, 0b0110},
};

void drawDigit(Image &image, int digit, int left, HsbColor color) {
    for (int row = 0; row < DIGIT_HEIGHT; row++) {
        for (int column = 0; column < DIGIT_WIDTH; column++) {
            if (DIGITS[digit][row] & (1 << (DIGIT_WIDTH - 1 - column))) {
                image.setColor({(uint8_t)(left + column), (uint8_t)(DIGIT_BOTTOM_ROW + DIGIT_HEIGHT - 1 - row)}, color);
            }
        }
    }
}
}

std::string Countdown::name() {
    return "Countdown";
}

// Started during the last minute of the year, the countdown continues from the wall clock so it ends exactly at midnight.
void Countdown::setup() {
    Display::begin();
    Display::clear();
    Display::show();

    struct timeval now;
    gettimeofday(&now, nullptr);
    struct tm local;
    localtime_r(&now.tv_sec, &local);
    if (local.tm_hour == 23 && local.tm_min == 59) {
        startOffsetMs = local.tm_sec * 1000 + now.tv_usec / 1000;
    }
    startMs = millis();
}

void Countdown::loop() {
    if (!finished) {
        int32_t remainingMs = COUNTDOWN_MS - startOffsetMs - (int32_t)(millis() - startMs);
        if (remainingMs <= 0) {
            finish();
        } else {
            int number = (remainingMs + 999) / 1000;
            if (number != shownNumber) showNumber(number);
        }
    }
    delay(30);
}

void Countdown::showNumber(int number) {
    shownNumber = number;
    HsbColor color = ConfigService::CONFIG.clockConfig.colorWords;
    Image image;
    if (number >= 10) {
        drawDigit(image, number / 10, 2, color);
        drawDigit(image, number % 10, 2 + DIGIT_WIDTH + 1, color);
    } else {
        drawDigit(image, number, (Display::WIDTH - DIGIT_WIDTH) / 2 + 1, color);
    }
    Display::drawImage(image);
    Display::show();
}

void Countdown::finish() {
    finished = true;
    ESP_LOGI(LOG_TAG, "Countdown finished");
    AmbientConfig &ambient = ConfigService::AMBIENT;
    ambient.mode = AmbientMode::TWINKLE;
    ambient.twinkleIntensity = 10;
    ambient.twinkleSpeed = 10;
    ambient.twinkleBrightness = 10;
    ConfigService::saveEventually();

    Mode clock = Mode::Clock;
    xQueueOverwrite(xChangeAppQueue, &clock);
}
