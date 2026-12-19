#pragma once

#include <vector>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
class Gravity : public Transition {
    private:
        enum class State { FALLING_OUT, WAITING, FALLING_IN };

        struct Letter {
            Coordinate target;
            HsbColor color;
            float delaySeconds;
            float originY;
        };

        static constexpr const char* LOG_TAG = "gravity";

        State state = State::FALLING_OUT;
        bool done = false;
        float speed;
        bool together;
        bool reverse;
        uint32_t stateStartMs = 0;
        std::vector<Letter> outgoing;
        std::vector<Letter> incoming;
        float outgoingSeconds = 0;
        float incomingSeconds = 0;

        std::vector<Letter> collectLetters(Image &image, bool entering);
        void enterState(State next);
        void render(float elapsedSeconds);

    public:
        Gravity(Image &from, Image &to, uint8_t speed, bool together, bool reverse);
        void update() override;
        bool isDone() override { return done; }
};
}
