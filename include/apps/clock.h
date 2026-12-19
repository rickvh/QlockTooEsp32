#pragma once

#include <memory>
#include <vector>
#include "ambient.h"
#include "app.h"
#include "display.h"
#include "configservice.h"
#include "coordinate.h"
#include "transitions/transition.h"

namespace qlocktoo {
class Clock : public App {
   private:
    static constexpr const char* LOG_TAG = "clock";

    const std::vector<Coordinate> HETIS = {{1, 10}, {2, 10}, {3, 10}, {5, 10}, {6, 10}};
    const std::vector<Coordinate> VIJF = {{8, 10}, {9, 10}, {10, 10}, {11, 10}};
    const std::vector<Coordinate> TIEN = {{1, 9}, {2, 9}, {3, 9}, {4, 9}};
    const std::vector<Coordinate> KWART = {{7, 8}, {8, 8}, {9, 8}, {10, 8}, {11, 8}};
    const std::vector<Coordinate> VOOR1 = {{8, 9}, {9, 9}, {10, 9}, {11, 9}};
    const std::vector<Coordinate> OVER1 = {{1, 8}, {2, 8}, {3, 8}, {4, 8}};
    const std::vector<Coordinate> HALF = {{1, 7}, {2, 7}, {3, 7}, {4, 7}};
    const std::vector<Coordinate> UUR = {{9, 1}, {10, 1}, {11, 1}};
    const std::vector<Coordinate> VOOR2 = {{1, 6}, {2, 6}, {3, 6}, {4, 6}};
    const std::vector<Coordinate> OVER2 = {{8, 7}, {9, 7}, {10, 7}, {11, 7}};
    const std::vector<std::vector<Coordinate>> GETAL = {
        {{}},
        {{8, 6}, {9, 6}, {10, 6}},
        {{1, 5}, {2, 5}, {3, 5}, {4, 5}},
        {{8, 5}, {9, 5}, {10, 5}, {11, 5}},
        {{1, 4}, {2, 4}, {3, 4}, {4, 4}},
        {{5, 4}, {6, 4}, {7, 4}, {8, 4}},
        {{9, 4}, {10, 4}, {11, 4}},
        {{1, 3}, {2, 3}, {3, 3}, {4, 3}, {5, 3}},
        {{1, 2}, {2, 2}, {3, 2}, {4, 2}},
        {{7, 3}, {8, 3}, {9, 3}, {10, 3}, {11, 3}},
        {{5, 2}, {6, 2}, {7, 2}, {8, 2}},
        {{9, 2}, {10, 2}, {11, 2}},
        {{1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1}}
    };

    struct tm previousTime, currentTime;
    bool clockInitialised = false;
    uint8_t timeBrightness();
    void setColor(Image &image, const std::vector<Coordinate> &coordinates, HsbColor color);
    std::unique_ptr<Transition> transition;
    Image baseImage;
    Ambient ambient;
    Image getImageFromTime(const tm &time);
    static volatile int requestedSimulation;

   protected:
    void setup() override;
    void loop() override;

   public:
    Clock() : App() {};
    std::string name() override;
    // Runs the effect once, from the time 5 minutes ago to now, the next time the clock app loops.
    static void simulateTransition(int effectIndex) { requestedSimulation = effectIndex; }
};
}