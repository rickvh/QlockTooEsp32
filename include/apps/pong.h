#pragma once

#include <string>
#include "app.h"

namespace qlocktoo {
// Two computer players; the paddles aim with a random error so points are scored now and then.
class Pong : public App {
   private:
    struct Paddle {
        float y, aimOffset;
    };

    Paddle left{5.5f, 0}, right{5.5f, 0};
    float ballX = 0, ballY = 0, velocityX = 0, velocityY = 0;
    float pauseSeconds = 0;
    float flashSeconds = 0;
    uint32_t lastFrameMs = 0;

    void serve();
    void movePaddle(Paddle &paddle, float elapsed);
    bool hitsPaddle(const Paddle &paddle) const;
    void step(float elapsed);
    void render();

   protected:
    void setup() override;
    void loop() override;

   public:
    Pong() : App() {}
    std::string name() override;
};
}
