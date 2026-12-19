#pragma once

#include "NeoPixelBus.h"

namespace qlocktoo {
    // Linear blend in HSB; an unlit color adopts the hue and saturation of the other so blending from/to black doesn't shift hue.
    inline HsbColor blend(HsbColor a, HsbColor b, float t) {
        if (b.B == 0.0f) { b.H = a.H; b.S = a.S; }
        if (a.B == 0.0f) { a.H = b.H; a.S = b.S; }
        return HsbColor(a.H + (b.H - a.H) * t, a.S + (b.S - a.S) * t, a.B + (b.B - a.B) * t);
    }
}
