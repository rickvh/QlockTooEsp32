#pragma once

#include <array>
#include <vector>
#include "configservice.h"
#include "display.h"
#include "image.h"

namespace qlocktoo {
// Always-on background effect drawn into the unlit cells of the clock face, so the words stay on top.
class Ambient {
    private:
        struct Flake {
            float x, y, drift, speedFactor;
        };
        struct Twinkle {
            float age = 0;
            float duration = 0; // 0 while the cell is dark
            HsbColor color;
        };

        AmbientMode activeMode = AmbientMode::NONE;
        uint32_t lastFrameMs = 0;
        std::vector<Flake> flakes;
        std::array<Twinkle, Display::WIDTH * Display::HEIGHT> twinkles;

        static Flake spawnFlake(bool initial);
        void applySnow(Image &image, float elapsedSeconds, const AmbientConfig &config);
        void applyTwinkle(Image &image, float elapsedSeconds, const AmbientConfig &config);

    public:
        // Returns true when an effect is active, meaning the caller should redraw frequently.
        bool apply(Image &image);
};
}
