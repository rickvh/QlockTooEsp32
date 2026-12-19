#pragma once

#include <array>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
// Green streaks fall down each column; the old letters turn into the streak and the new letters are left behind it.
class Matrix : public Transition {
    private:
        struct Column {
            float delaySeconds;
            float speed;
        };

        static constexpr const char* LOG_TAG = "matrix";

        bool done = false;
        uint32_t startMs = 0;
        float totalSeconds = 0;
        std::array<Column, Display::WIDTH> columns;

    public:
        Matrix(Image &from, Image &to, uint8_t speed);
        void update() override;
        bool isDone() override { return done; }
};
}
