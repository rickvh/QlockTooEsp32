#include "transitions/effects.h"
#include <string.h>
#include <vector>
#include "configservice.h"
#include "imagestore.h"
#include "transitions/burn.h"
#include "transitions/fade.h"
#include "transitions/gravity.h"
#include "transitions/imageshow.h"
#include "transitions/matrix.h"
#include "transitions/scramble.h"
#include "transitions/sweep.h"
#include "transitions/typewriter.h"
#include "transitions/snake.h"

using namespace qlocktoo;

namespace {
    int nextImage = 0;

    // Cycles through the selected images, one per transition; skips images that cannot be loaded.
    std::unique_ptr<Transition> createImageShow(Image &from, Image &to) {
        const EffectsConfig &config = ConfigService::EFFECTS;
        for (int attempt = 0; attempt < config.imageCount; attempt++) {
            int index = nextImage++ % config.imageCount;
            Image image;
            if (ImageStore::load(config.imageIds[index], image)) {
                return std::unique_ptr<Transition>(new ImageShow(from, to, image, config.imageSeconds));
            }
        }
        return nullptr;
    }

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
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Gravity(f, t, ConfigService::EFFECTS.gravitySpeed, ConfigService::EFFECTS.gravityTogether, ConfigService::EFFECTS.gravityReverse)); }},
        {"matrix",
         [] { return ConfigService::EFFECTS.matrixEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Matrix(f, t, ConfigService::EFFECTS.matrixSpeed)); }},
        {"wipe",
         [] { return ConfigService::EFFECTS.wipeEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Sweep(f, t, ConfigService::EFFECTS.wipeSpeed, Sweep::Kind::WIPE)); }},
        {"typewriter",
         [] { return ConfigService::EFFECTS.typewriterEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Typewriter(f, t, ConfigService::EFFECTS.typewriterSpeed)); }},
        {"ripple",
         [] { return ConfigService::EFFECTS.rippleEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Sweep(f, t, ConfigService::EFFECTS.rippleSpeed, Sweep::Kind::RIPPLE)); }},
        {"burn",
         [] { return ConfigService::EFFECTS.burnEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Burn(f, t, ConfigService::EFFECTS.burnSpeed)); }},
        {"scramble",
         [] { return ConfigService::EFFECTS.scrambleEnabled; },
         [](Image &f, Image &t) -> std::unique_ptr<Transition> { return std::unique_ptr<Transition>(new Scramble(f, t, ConfigService::EFFECTS.scrambleSpeed)); }},
        {"image",
         [] { return ConfigService::EFFECTS.imageEnabled && ConfigService::EFFECTS.imageCount > 0; },
         createImageShow},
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
