#pragma once

#include "Arduino.h"

namespace qlocktoo {
    inline float randomFraction() {
        return (esp_random() % 1000) / 1000.0f;
    }
}
