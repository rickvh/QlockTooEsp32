#pragma once

#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
    class Fade : public Transition {
        private:
            static constexpr const char* LOG_TAG = "fade";
            const uint32_t durationMs;
            uint32_t startMs = 0;
            bool done = false;

        public:
            Fade(Image &from, Image &to, float durationSeconds) : Transition(from, to), durationMs(durationSeconds * 1000) {};
            void update() override;
            bool isDone() override { return done; }
    };
}
