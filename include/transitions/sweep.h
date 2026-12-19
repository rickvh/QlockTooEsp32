#pragma once

#include <array>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
// A glowing front moves over the display; pixels behind it show the new image. The front is a straight line (wipe) or a growing circle (ripple).
class Sweep : public Transition {
    public:
        enum class Kind { WIPE, RIPPLE };

    private:
        static constexpr const char* LOG_TAG = "sweep";

        bool done = false;
        float speed;
        uint32_t startMs = 0;
        float totalSeconds = 0;
        std::array<float, Display::WIDTH * Display::HEIGHT> distance;

    public:
        Sweep(Image &from, Image &to, uint8_t speed, Kind kind);
        void update() override;
        bool isDone() override { return done; }
};
}
