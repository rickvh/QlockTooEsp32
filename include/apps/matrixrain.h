#pragma once

#include <array>
#include <string>
#include "app.h"
#include "display.h"

namespace qlocktoo {
class MatrixRain : public App {
   private:
    struct Column {
        float head, speed;
        uint8_t length;
    };

    std::array<Column, Display::WIDTH> columns;
    uint32_t lastFrameMs = 0;

    void respawn(Column &column, bool initial);

   protected:
    void setup() override;
    void loop() override;

   public:
    MatrixRain() : App() {}
    std::string name() override;
};
}
