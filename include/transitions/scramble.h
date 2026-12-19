#pragma once

#include <array>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
// Every letter flickers in random colors, then the cells lock onto the new image one by one in reading order.
class Scramble : public Transition {
    private:
        static constexpr size_t PIXEL_COUNT = Display::WIDTH * Display::HEIGHT;

        bool done = false;
        float speed;
        uint32_t startMs = 0;
        uint32_t lastFlickerMs = 0;
        std::array<HsbColor, PIXEL_COUNT> noise;
        std::array<size_t, PIXEL_COUNT> lockOrder;
        std::array<float, PIXEL_COUNT> lockSeconds;
        size_t activeCount = 0;

        void shuffleNoise();

    public:
        Scramble(Image &from, Image &to, uint8_t speed);
        void update() override;
        bool isDone() override { return done; }
};
}
