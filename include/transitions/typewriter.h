#pragma once

#include <vector>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
// The old letters are backspaced one by one, then the new letters are typed in reading order, both with a blinking cursor.
class Typewriter : public Transition {
    private:
        struct Letter {
            Coordinate position;
            HsbColor color;
        };

        static constexpr const char* LOG_TAG = "typewriter";

        bool done = false;
        float speed;
        uint32_t startMs = 0;
        std::vector<Letter> erasing;
        std::vector<Letter> typing;

        std::vector<Letter> collectLetters(Image &image);

    public:
        Typewriter(Image &from, Image &to, uint8_t speed);
        void update() override;
        bool isDone() override { return done; }
};
}
