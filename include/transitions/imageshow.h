#pragma once

#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
    class ImageShow : public Transition {
        private:
            const uint32_t durationMs;
            Image image;
            uint32_t startMs = 0;
            bool done = false;

        public:
            ImageShow(Image &from, Image &to, const Image &image, uint8_t durationSeconds)
                : Transition(from, to), durationMs(durationSeconds * 1000), image(image) {};
            void update() override;
            bool isDone() override { return done; }
    };
}
