#pragma once

#include "Arduino.h"

namespace qlocktoo {
    inline float randomFraction() {
        return (esp_random() >> 8) / 16777216.0f;
    }
}
