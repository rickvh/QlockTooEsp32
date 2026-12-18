#pragma once

#include <vector>
#include "image.h"
#include "word.h"
#include "transitions/transition.h"

namespace qlocktoo {
enum class SnakeState {
    IDENTIFY,
    MOVING_TO_TARGET
};

class Snake : public Transition {
    private:
        SnakeState state;
        std::vector<Word> targets;


        static constexpr const char* LOG_TAG = "snake";
        bool done = false;
        uint8_t speed;
        int frame = 0;
        void setup();

    public:
        Snake(Image &from, Image &to, uint8_t speed) : Transition(from, to), speed(speed) { setup(); };
        void update() override;
        bool isDone() override { return done; }
};
}

