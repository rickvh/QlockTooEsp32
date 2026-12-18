#pragma once

#include <memory>
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
    // Picks a random enabled effect, avoiding the previous one when possible. Returns nullptr when no effect is enabled.
    std::unique_ptr<Transition> createRandomTransition(Image &from, Image &to);
}
