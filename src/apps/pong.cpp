#include "apps/pong.h"
#include <algorithm>
#include <math.h>
#include "display.h"
#include "image.h"
#include "transitions/random.h"

using namespace qlocktoo;

namespace {
constexpr float MAX_FRAME_SECONDS = 0.05f;
constexpr uint32_t FRAME_MS = 20;
constexpr float PADDLE_SPEED = 6.0f;
constexpr float PADDLE_HALF_HEIGHT = 1.5f;
constexpr float MAX_AIM_ERROR = 2.4f;
constexpr float BALL_SPEED_X = 7.0f;
constexpr float SERVE_PAUSE_SECONDS = 0.8f;
constexpr float POINT_FLASH_SECONDS = 0.4f;
constexpr float LEFT_EDGE = 1.5f;
constexpr float RIGHT_EDGE = Display::WIDTH - 0.5f;
constexpr float TOP_EDGE = Display::HEIGHT + 0.5f;
constexpr float BOTTOM_EDGE = 0.5f;
const HsbColor PADDLE_COLOR(0.55f, 1.0f, 0.6f);
const HsbColor BALL_COLOR(0.0f, 0.0f, 0.9f);
const HsbColor POINT_COLOR(0.0f, 1.0f, 0.6f);

float randomAimError() {
    return (randomFraction() - 0.5f) * 2 * MAX_AIM_ERROR;
}
}

std::string Pong::name() {
    return "Pong";
}

void Pong::setup() {
    Display::clear();
    lastFrameMs = millis();
    serve();
}

void Pong::serve() {
    ballX = Display::WIDTH / 2.0f + 0.5f;
    ballY = 1.0f + randomFraction() * (Display::HEIGHT - 1);
    velocityX = (esp_random() & 1 ? 1 : -1) * BALL_SPEED_X;
    velocityY = (randomFraction() - 0.5f) * 8.0f;
    left.aimOffset = randomAimError();
    right.aimOffset = randomAimError();
    pauseSeconds = SERVE_PAUSE_SECONDS;
}

void Pong::movePaddle(Paddle &paddle, float elapsed) {
    float delta = ballY + paddle.aimOffset - paddle.y;
    float maxMove = PADDLE_SPEED * elapsed;
    paddle.y += std::max(-maxMove, std::min(maxMove, delta));
    paddle.y = std::max(PADDLE_HALF_HEIGHT + 0.5f, std::min(Display::HEIGHT + 0.5f - PADDLE_HALF_HEIGHT, paddle.y));
}

bool Pong::hitsPaddle(const Paddle &paddle) const {
    return fabsf(ballY - paddle.y) <= PADDLE_HALF_HEIGHT + 0.5f;
}

void Pong::step(float elapsed) {
    movePaddle(left, elapsed);
    movePaddle(right, elapsed);

    ballX += velocityX * elapsed;
    ballY += velocityY * elapsed;

    if (ballY < BOTTOM_EDGE) {
        ballY = 2 * BOTTOM_EDGE - ballY;
        velocityY = -velocityY;
    } else if (ballY > TOP_EDGE) {
        ballY = 2 * TOP_EDGE - ballY;
        velocityY = -velocityY;
    }

    bool atLeft = ballX < LEFT_EDGE && velocityX < 0;
    bool atRight = ballX > RIGHT_EDGE && velocityX > 0;
    if (!atLeft && !atRight) return;

    Paddle &paddle = atLeft ? left : right;
    if (hitsPaddle(paddle)) {
        velocityX = -velocityX;
        velocityY += (ballY - paddle.y) * 2.5f;
        velocityY = std::max(-9.0f, std::min(9.0f, velocityY));
        ballX = atLeft ? 2 * LEFT_EDGE - ballX : 2 * RIGHT_EDGE - ballX;
        (atLeft ? right : left).aimOffset = randomAimError();
    } else if (ballX < 0.5f || ballX > Display::WIDTH + 0.5f) {
        flashSeconds = POINT_FLASH_SECONDS;
        serve();
    }
}

void Pong::render() {
    Image frame;
    HsbColor paddleColor = flashSeconds > 0 ? POINT_COLOR : PADDLE_COLOR;
    const struct { uint8_t column; const Paddle &paddle; } paddles[] = {{1, left}, {Display::WIDTH, right}};
    for (const auto &entry : paddles) {
        long bottom = lroundf(entry.paddle.y - PADDLE_HALF_HEIGHT);
        for (long y = bottom; y < bottom + 3; y++) {
            if (y >= 1 && y <= Display::HEIGHT) frame.setColor({entry.column, (uint8_t)y}, paddleColor);
        }
    }
    long x = lroundf(ballX), y = lroundf(ballY);
    if (x >= 1 && x <= Display::WIDTH && y >= 1 && y <= Display::HEIGHT) frame.setColor({(uint8_t)x, (uint8_t)y}, BALL_COLOR);
    Display::drawImage(frame);
    Display::show();
}

void Pong::loop() {
    uint32_t now = millis();
    float elapsed = std::min(MAX_FRAME_SECONDS, (now - lastFrameMs) / 1000.0f);
    lastFrameMs = now;

    flashSeconds = std::max(0.0f, flashSeconds - elapsed);
    if (pauseSeconds > 0) {
        pauseSeconds -= elapsed;
    } else {
        step(elapsed);
    }
    render();
    delay(FRAME_MS);
}
