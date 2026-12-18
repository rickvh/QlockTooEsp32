#include "transitions/effects.h"
#include <vector>
#include "configservice.h"
#include "transitions/fade.h"
#include "transitions/snake.h"

using namespace qlocktoo;

namespace {
    struct Effect {
        bool enabled;
        std::unique_ptr<Transition> (*create)(Image &, Image &);
    };

    int lastEffect = -1;
}

std::unique_ptr<Transition> qlocktoo::createRandomTransition(Image &from, Image &to) {
    const EffectsConfig &config = ConfigService::EFFECTS;
    const Effect effects[] = {
        {config.fadeEnabled, [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Fade(f, t, ConfigService::EFFECTS.fadeDurationSeconds)); }},
        {config.snakeEnabled, [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Snake(f, t, ConfigService::EFFECTS.snakeSpeed)); }},
    };

    std::vector<int> candidates;
    for (int i = 0; i < (int)(sizeof(effects) / sizeof(effects[0])); i++) {
        if (effects[i].enabled) candidates.push_back(i);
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
