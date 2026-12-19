#pragma once

#include <string>
#include "app.h"

namespace qlocktoo {
class Plasma : public App {
   protected:
    void setup() override;
    void loop() override;

   public:
    Plasma() : App() {}
    std::string name() override;
};
}
