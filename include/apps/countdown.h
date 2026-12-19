#pragma once

#include <string>
#include "app.h"

namespace qlocktoo {
// Counts down from 60 to 1, then switches back to the clock with the twinkle lights at full strength.
class Countdown : public App {
   private:
    static constexpr const char* LOG_TAG = "countdown";

    uint32_t startMs = 0;
    int32_t startOffsetMs = 0;
    int shownNumber = 0;
    bool finished = false;

    void showNumber(int number);
    void finish();

   protected:
    void setup() override;
    void loop() override;

   public:
    Countdown() : App() {}
    std::string name() override;
};
}
