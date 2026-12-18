#pragma once

#include <array>
#include <vector>
#include "display.h"
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
enum class RunKind {
    DISAPPEARING,
    APPEARING,
    KEPT
};

enum class SnakeState {
    FADING_TO_GREEN,
    MOVING,
    SETTLING,
    FADING_TO_CLOCK
};

class Snake : public Transition {
    private:
        struct Run {
            uint8_t y, x1, x2;
        };
        struct Target {
            size_t startIndex, endIndex;
        };

        static constexpr const char* LOG_TAG = "snake";
        static constexpr size_t PIXEL_COUNT = Display::WIDTH * Display::HEIGHT;

        SnakeState state = SnakeState::FADING_TO_GREEN;
        bool done = false;
        uint8_t speed;
        uint32_t stateStartMs = 0;
        uint32_t lastStepMs = 0;

        std::vector<Coordinate> path;
        std::vector<Target> eatenWords;
        std::array<bool, PIXEL_COUNT> visited{};
        size_t bodyLength = 0;
        size_t headIndex = 0;
        size_t tailIndex = 0;
        size_t settleIndex = 0;
        size_t lastRunLength = 0;

        void setup();
        bool pixelMatches(uint8_t x, uint8_t y, RunKind kind);
        std::vector<Run> findRuns(RunKind kind);
        Run takeNearestRun(std::vector<Run> &runs, Coordinate position);
        bool appendRouteTo(Coordinate goal);
        void appendStraightRouteTo(Coordinate goal);
        size_t appendRun(const Run &run);
        void moveHead();
        void advanceTail(size_t desiredIndex, size_t maxSteps);
        void enterState(SnakeState next);
        void render(uint32_t now);

    public:
        Snake(Image &from, Image &to, uint8_t speed) : Transition(from, to), speed(speed) { setup(); };
        void update() override;
        bool isDone() override { return done; }
};
}
