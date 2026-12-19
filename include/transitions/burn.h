#pragma once

#include <array>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
// A ragged flame front climbs from the bottom; letters burn away in orange and red and the new letters fade in from the ashes.
class Burn : public Transition {
    private:
        static constexpr const char* LOG_TAG = "burn";

        bool done = false;
        uint32_t startMs = 0;
        float totalSeconds = 0;
        std::array<float, Display::WIDTH * Display::HEIGHT> ignitionSeconds;

    public:
        Burn(Image &from, Image &to, uint8_t speed);
        void update() override;
        bool isDone() override { return done; }
};
}
