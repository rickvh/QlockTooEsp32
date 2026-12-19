#pragma once

#include <string>
#include <vector>
#include "app.h"

namespace qlocktoo {
class Fireworks : public App {
   private:
    struct Rocket {
        float x, y, speed, burstY, hue;
    };
    struct Spark {
        float x, y, vx, vy, age, life, hue;
    };

    std::vector<Rocket> rockets;
    std::vector<Spark> sparks;
    uint32_t lastFrameMs = 0;
    float launchCountdown = 0;

    void launch();
    void burst(const Rocket &rocket);

   protected:
    void setup() override;
    void loop() override;

   public:
    Fireworks() : App() {}
    std::string name() override;
};
}
