#include "transitions/effects.h"
#include <string.h>
#include <vector>
#include "configservice.h"
#include "transitions/fade.h"
#include "transitions/gravity.h"
#include "transitions/snake.h"

using namespace qlocktoo;

namespace {
    struct Effect {
        const char *id;
        bool (*enabled)();
        std::unique_ptr<Transition> (*create)(Image &, Image &);
    };

    const Effect effects[] = {
        {"fade",
         [] { return ConfigService::EFFECTS.fadeEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Fade(f, t, ConfigService::EFFECTS.fadeDurationSeconds)); }},
        {"snake",
         [] { return ConfigService::EFFECTS.snakeEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Snake(f, t, ConfigService::EFFECTS.snakeSpeed)); }},
        {"gravity",
         [] { return ConfigService::EFFECTS.gravityEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Gravity(f, t, ConfigService::EFFECTS.gravitySpeed, ConfigService::EFFECTS.gravityTogether)); }},
    };
    const int effectCount = sizeof(effects) / sizeof(effects[0]);

    int lastEffect = -1;
}

int qlocktoo::effectIndex(const char *id) {
    for (int i = 0; i < effectCount; i++) {
        if (strcmp(effects[i].id, id) == 0) return i;
    }
    return -1;
}

std::unique_ptr<Transition> qlocktoo::createTransition(int index, Image &from, Image &to) {
    if (index < 0 || index >= effectCount) return nullptr;
    return effects[index].create(from, to);
}

std::unique_ptr<Transition> qlocktoo::createRandomTransition(Image &from, Image &to) {
    std::vector<int> candidates;
    for (int i = 0; i < effectCount; i++) {
        if (effects[i].enabled()) candidates.push_back(i);
    }
    if (candidates.size() > 1) {
        for (size_t i = 0; i < candidates.size(); i++) {
            if (candidates[i] == lastEffect) {
                candidates.erase(candidates.begin() + i);
                break;
            }
        }
    }
    if (candidates.empty()) return nullptr;

    lastEffect = candidates[esp_random() % candidates.size()];
    return effects[lastEffect].create(from, to);
}
