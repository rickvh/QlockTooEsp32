#include "transitions/snake.h"
#include <algorithm>
#include "display.h"
#include "image.h"

using namespace qlocktoo;

namespace {
constexpr float SNAKE_HUE = 0.33f;
constexpr float SNAKE_BRIGHTNESS = 0.75f;
constexpr uint32_t FADE_TO_GREEN_MS = 500;
constexpr uint32_t FADE_TO_CLOCK_MS = 1000;
constexpr size_t TAIL_CATCH_UP_STEPS = 2;

float mix(float a, float b, float t) {
    return a + (b - a) * t;
}

HsbColor blend(HsbColor a, HsbColor b, float t) {
    if (b.B == 0.0f) { b.H = a.H; b.S = a.S; }
    if (a.B == 0.0f) { a.H = b.H; a.S = b.S; }
    return HsbColor(mix(a.H, b.H, t), mix(a.S, b.S, t), mix(a.B, b.B, t));
}

constexpr int DIRECTION_X[4] = {1, 0, -1, 0};
constexpr int DIRECTION_Y[4] = {0, 1, 0, -1};
constexpr int LEFT = 2;

size_t pixelIndex(Coordinate c) {
    return (Display::HEIGHT - c.y) * Display::WIDTH + (c.x - 1);
}

float progressSince(uint32_t startMs, uint32_t durationMs, uint32_t now) {
    return std::min(1.0f, (float)(now - startMs) / durationMs);
}
}

bool Snake::pixelMatches(uint8_t x, uint8_t y, RunKind kind) {
    bool litBefore = from.getColor({x, y}).B > 0.0f;
    bool litAfter = to.getColor({x, y}).B > 0.0f;
    switch (kind) {
        case RunKind::DISAPPEARING: return litBefore && !litAfter;
        case RunKind::APPEARING: return litAfter && !litBefore;
        default: return litBefore && litAfter;
    }
}

// Words are horizontal runs of matching pixels, in reading order.
std::vector<Snake::Run> Snake::findRuns(RunKind kind) {
    std::vector<Run> runs;
    for (uint8_t y = Display::HEIGHT; y >= 1; y--) {
        uint8_t x = 1;
        while (x <= Display::WIDTH) {
            if (!pixelMatches(x, y, kind)) {
                x++;
                continue;
            }
            uint8_t start = x;
            while (x <= Display::WIDTH && pixelMatches(x, y, kind)) x++;
            runs.push_back({y, start, (uint8_t)(x - 1)});
        }
    }
    return runs;
}

Snake::Run Snake::takeNearestRun(std::vector<Run> &runs, Coordinate position) {
    size_t best = 0;
    int bestDistance = 1000;
    for (size_t i = 0; i < runs.size(); i++) {
        int distance = abs((int)runs[i].x1 - position.x) + abs((int)runs[i].y - position.y);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    Run run = runs[best];
    runs.erase(runs.begin() + best);
    return run;
}

// Shortest route that never reverses direction, never crosses the snake's body, and enters the goal
// moving anywhere but left (the snake then continues rightwards through the word).
bool Snake::appendRouteTo(Coordinate goal) {
    constexpr size_t STATES = PIXEL_COUNT * 4;
    Coordinate head = path.back();

    std::array<bool, PIXEL_COUNT> blocked{};
    size_t bodyCells = std::min(path.size() - 1, std::max(bodyLength, lastRunLength) - 1);
    for (size_t i = path.size() - 1 - bodyCells; i + 1 < path.size(); i++) blocked[pixelIndex(path[i])] = true;

    int startDirection = 0;
    if (path.size() >= 2) {
        Coordinate previous = path[path.size() - 2];
        for (int d = 0; d < 4; d++) {
            if (previous.x + DIRECTION_X[d] == head.x && previous.y + DIRECTION_Y[d] == head.y) startDirection = d;
        }
    }

    std::array<int16_t, STATES> parent;
    parent.fill(-2);
    std::vector<int16_t> queue;
    int start = pixelIndex(head) * 4 + startDirection;
    parent[start] = -1;
    queue.push_back(start);

    int found = -1;
    for (size_t q = 0; q < queue.size() && found < 0; q++) {
        int state = queue[q];
        int direction = state % 4;
        int cell = state / 4;
        int x = cell % Display::WIDTH + 1;
        int y = Display::HEIGHT - cell / Display::WIDTH;
        for (int next = 0; next < 4; next++) {
            if (next == (direction + 2) % 4) continue;
            int nx = x + DIRECTION_X[next];
            int ny = y + DIRECTION_Y[next];
            if (nx < 1 || nx > Display::WIDTH || ny < 1 || ny > Display::HEIGHT) continue;
            size_t nextCell = pixelIndex({(uint8_t)nx, (uint8_t)ny});
            int nextState = nextCell * 4 + next;
            if (blocked[nextCell] || parent[nextState] != -2) continue;
            parent[nextState] = state;
            queue.push_back(nextState);
            if (nx == goal.x && ny == goal.y && next != LEFT) {
                found = nextState;
                break;
            }
        }
    }
    if (found < 0) return false;

    std::vector<Coordinate> route;
    for (int state = found; state != start; state = parent[state]) {
        int cell = state / 4;
        route.push_back({(uint8_t)(cell % Display::WIDTH + 1), (uint8_t)(Display::HEIGHT - cell / Display::WIDTH)});
    }
    path.insert(path.end(), route.rbegin(), route.rend());
    return true;
}

void Snake::appendStraightRouteTo(Coordinate goal) {
    Coordinate p = path.back();
    while (p.x != goal.x) {
        p.x += p.x < goal.x ? 1 : -1;
        path.push_back(p);
    }
    while (p.y != goal.y) {
        p.y += p.y < goal.y ? 1 : -1;
        path.push_back(p);
    }
}

// Routes to the run's tail (left end) and on to its head (right end). Returns the path index of the run's tail.
size_t Snake::appendRun(const Run &run) {
    Coordinate tail = {run.x1, run.y};
    if (!appendRouteTo(tail)) appendStraightRouteTo(tail);
    size_t tailOfRun = path.size() - 1;
    for (uint8_t x = run.x1 + 1; x <= run.x2; x++) path.push_back({x, run.y});
    lastRunLength = run.x2 - run.x1 + 1;
    return tailOfRun;
}

void Snake::setup() {
    auto disappearing = findRuns(RunKind::DISAPPEARING);
    auto snakeCandidates = disappearing.empty() ? findRuns(RunKind::KEPT) : disappearing;
    if (snakeCandidates.empty()) return;

    Run snake = snakeCandidates[esp_random() % snakeCandidates.size()];
    if (!disappearing.empty()) {
        disappearing.erase(std::find_if(disappearing.begin(), disappearing.end(), [&](const Run &r) {
            return r.y == snake.y && r.x1 == snake.x1;
        }));
    }
    for (uint8_t x = snake.x1; x <= snake.x2; x++) {
        path.push_back({x, snake.y});
        visited[pixelIndex({x, snake.y})] = true;
    }
    bodyLength = path.size();
    lastRunLength = bodyLength;
    headIndex = bodyLength - 1;

    while (!disappearing.empty()) {
        Run target = takeNearestRun(disappearing, path.back());
        size_t tailOfTarget = appendRun(target);
        eatenWords.push_back({tailOfTarget, path.size() - 1});
    }

    auto appearing = findRuns(RunKind::APPEARING);
    while (!appearing.empty()) {
        Run word = takeNearestRun(appearing, path.back());
        settleIndex = appendRun(word);
    }

    ESP_LOGD(LOG_TAG, "path of %u cells, %u words to eat", (unsigned)path.size(), (unsigned)eatenWords.size());
}

void Snake::moveHead() {
    headIndex++;
    visited[pixelIndex(path[headIndex])] = true;

    size_t desired = headIndex + 1 > bodyLength ? headIndex + 1 - bodyLength : 0;
    for (const auto &word : eatenWords) {
        if (headIndex >= word.startIndex && headIndex <= word.endIndex) {
            desired = std::min(desired, word.startIndex);
        }
    }
    advanceTail(desired, TAIL_CATCH_UP_STEPS);
}

void Snake::advanceTail(size_t desiredIndex, size_t maxSteps) {
    if (desiredIndex > tailIndex) tailIndex = std::min(desiredIndex, tailIndex + maxSteps);
}

void Snake::enterState(SnakeState next) {
    state = next;
    stateStartMs = millis();
    lastStepMs = stateStartMs;
}

void Snake::update() {
    if (path.empty()) {
        Display::drawImage(to);
        Display::show();
        done = true;
        return;
    }

    if (stateStartMs == 0) enterState(SnakeState::FADING_TO_GREEN);
    uint32_t now = millis();
    uint32_t stepMs = 1000 / speed;

    switch (state) {
        case SnakeState::FADING_TO_GREEN:
            if (now - stateStartMs >= FADE_TO_GREEN_MS) enterState(SnakeState::MOVING);
            break;
        case SnakeState::MOVING:
            if (now - lastStepMs >= stepMs) {
                lastStepMs = now;
                moveHead();
                if (headIndex == path.size() - 1) enterState(SnakeState::SETTLING);
            }
            break;
        case SnakeState::SETTLING:
            if (tailIndex >= settleIndex) {
                enterState(SnakeState::FADING_TO_CLOCK);
            } else if (now - lastStepMs >= stepMs) {
                lastStepMs = now;
                advanceTail(settleIndex, 1);
            }
            break;
        case SnakeState::FADING_TO_CLOCK:
            if (now - stateStartMs >= FADE_TO_CLOCK_MS) {
                Display::drawImage(to);
                Display::show();
                done = true;
                return;
            }
            break;
    }

    render(now);
    Display::show();
    delay(20); // Keep at least 0 to allow RTOS to switch tasks and prevent a watchdog reset.
}

void Snake::render(uint32_t now) {
    Image frame = to;
    for (uint8_t y = 1; y <= Display::HEIGHT; y++) {
        for (uint8_t x = 1; x <= Display::WIDTH; x++) {
            if (!visited[pixelIndex({x, y})]) frame.setColor({x, y}, from.getColor({x, y}));
        }
    }

    HsbColor green(SNAKE_HUE, 1.0f, SNAKE_BRIGHTNESS);
    for (size_t i = tailIndex; i <= headIndex; i++) {
        Coordinate c = path[i];
        switch (state) {
            case SnakeState::FADING_TO_GREEN:
                frame.setColor(c, blend(from.getColor(c), green, progressSince(stateStartMs, FADE_TO_GREEN_MS, now)));
                break;
            case SnakeState::FADING_TO_CLOCK:
                frame.setColor(c, blend(green, to.getColor(c), progressSince(stateStartMs, FADE_TO_CLOCK_MS, now)));
                break;
            default:
                frame.setColor(c, green);
        }
    }
    Display::drawImage(frame);
}
