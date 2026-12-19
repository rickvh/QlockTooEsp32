#include "transitions/gravity.h"
#include <algorithm>
#include <numeric>
#include <math.h>

using namespace qlocktoo;

namespace {
constexpr float WAIT_SECONDS = 3.0f;
constexpr float STAGGER_SECONDS = 0.15f;
}

Gravity::Gravity(Image &from, Image &to, uint8_t speed, bool together, bool reverse)
    : Transition(from, to), speed(speed), together(together), reverse(reverse) {
    outgoing = collectLetters(from, false);
    incoming = collectLetters(to, true);
    for (const auto &letter : outgoing) {
        outgoingSeconds = std::max(outgoingSeconds, letter.delaySeconds + letter.target.y / this->speed);
    }
    for (const auto &letter : incoming) {
        incomingSeconds = std::max(incomingSeconds, letter.delaySeconds + (letter.originY - letter.target.y) / this->speed);
    }
}

// Letters live in a space where gravity points down; reversing mirrors that space vertically so letters rise instead.
// Letters are collected per column from the bottom up, so the letter before a letter in the same column is the one below it.
// A letter never starts before the one below it, and entering letters leave a row of space, so letters never overlap while falling.
std::vector<Gravity::Letter> Gravity::collectLetters(Image &image, bool entering) {
    std::vector<Letter> letters;
    for (uint8_t x = 1; x <= Display::WIDTH; x++) {
        for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
            HsbColor color = image.getColor({x, (uint8_t)(reverse ? Display::HEIGHT + 1 - y : y)});
            if (color.B <= 0.0f) continue;
            float originY = entering ? (together ? y + Display::HEIGHT : Display::HEIGHT + 1) : y;
            letters.push_back({{x, y}, color, 0.0f, originY});
        }
    }
    if (together) return letters;

    std::vector<size_t> order(letters.size());
    std::iota(order.begin(), order.end(), 0);
    for (size_t i = order.size(); i > 1; i--) std::swap(order[i - 1], order[esp_random() % i]);
    for (size_t rank = 0; rank < order.size(); rank++) letters[order[rank]].delaySeconds = rank * STAGGER_SECONDS;

    for (size_t i = 1; i < letters.size(); i++) {
        if (letters[i].target.x != letters[i - 1].target.x) continue;
        letters[i].delaySeconds = std::max(letters[i].delaySeconds, letters[i - 1].delaySeconds + 1.0f / speed);
    }
    return letters;
}

void Gravity::enterState(State next) {
    state = next;
    stateStartMs = millis();
}

void Gravity::update() {
    if (stateStartMs == 0) enterState(State::FALLING_OUT);
    float elapsed = (millis() - stateStartMs) / 1000.0f;

    if (state == State::FALLING_OUT && elapsed >= outgoingSeconds) {
        enterState(State::WAITING);
        elapsed = 0;
    }
    if (state == State::WAITING && elapsed >= WAIT_SECONDS) {
        enterState(State::FALLING_IN);
        elapsed = 0;
    }
    if (state == State::FALLING_IN && elapsed >= incomingSeconds) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }

    render(elapsed);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}

void Gravity::render(float elapsedSeconds) {
    Image frame;
    auto draw = [&](const Letter &letter, float y) {
        long row = lroundf(y);
        if (row >= 1 && row <= Display::HEIGHT) frame.setColor({letter.target.x, (uint8_t)(reverse ? Display::HEIGHT + 1 - row : row)}, letter.color);
    };

    if (state == State::FALLING_OUT) {
        for (const auto &letter : outgoing) {
            float fallen = std::max(0.0f, elapsedSeconds - letter.delaySeconds) * speed;
            draw(letter, letter.target.y - fallen);
        }
    } else if (state == State::FALLING_IN) {
        for (const auto &letter : incoming) {
            float fallen = std::max(0.0f, elapsedSeconds - letter.delaySeconds) * speed;
            draw(letter, std::max((float)letter.target.y, letter.originY - fallen));
        }
    }
    Display::drawImage(frame);
}
