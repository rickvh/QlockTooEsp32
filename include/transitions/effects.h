#pragma once

#include <memory>
#include "image.h"
#include "transitions/transition.h"

namespace qlocktoo {
    // Picks a random enabled effect, avoiding the previous one when possible. Returns nullptr when no effect is enabled.
    std::unique_ptr<Transition> createRandomTransition(Image &from, Image &to);

    // Index of the effect with this id, or -1 when unknown.
    int effectIndex(const char *id);

    // Creates the effect regardless of whether it is enabled. Returns nullptr for an invalid index.
    std::unique_ptr<Transition> createTransition(int index, Image &from, Image &to);
}
