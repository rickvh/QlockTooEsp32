#pragma once
#include "display.h"
#include "Ticker.h"
#include <ArduinoJson.h>

using namespace std;

namespace qlocktoo {

typedef struct {
    HsbColor colorItIs;
    HsbColor colorWords;
    HsbColor colorHour;
} ClockConfig;

// Persisted as JSON (see ConfigService), not as a raw struct: new effects or options can be added without invalidating stored settings.
struct EffectsConfig {
    bool fadeEnabled = false;
    float fadeDurationSeconds = 2.0f;
    bool snakeEnabled = false;
    uint8_t snakeSpeed = 5;
    bool gravityEnabled = false;
    bool gravityTogether = false;
    bool gravityReverse = false;
    uint8_t gravitySpeed = 6;
    bool matrixEnabled = false;
    uint8_t matrixSpeed = 8;
    bool wipeEnabled = false;
    uint8_t wipeSpeed = 8;
    bool typewriterEnabled = false;
    uint8_t typewriterSpeed = 10;
    bool rippleEnabled = false;
    uint8_t rippleSpeed = 6;
    bool burnEnabled = false;
    uint8_t burnSpeed = 4;
    bool scrambleEnabled = false;
    uint8_t scrambleSpeed = 20;
    static constexpr uint8_t MAX_IMAGE_IDS = 32;
    static constexpr uint8_t IMAGE_ID_SIZE = 17;
    bool imageEnabled = false;
    uint8_t imageSeconds = 30;
    uint8_t imageCount = 0;
    char imageIds[MAX_IMAGE_IDS][IMAGE_ID_SIZE] = {};
    bool usesImage(const char *id) const;
};

enum class AmbientMode : uint8_t { NONE, SNOW, TWINKLE };

struct AmbientConfig {
    AmbientMode mode = AmbientMode::NONE;
    uint8_t snowIntensity = 4;
    uint8_t snowSpeed = 2;
    uint8_t snowBrightness = 4;
    uint8_t twinkleIntensity = 4;
    uint8_t twinkleSpeed = 5;
    uint8_t twinkleBrightness = 5;
};

struct OptionsConfig {
    bool newYearCountdown = false;
    bool showMinutes = true;
    bool dimAtNight = false;
    uint8_t dimFromHour = 22;
    uint8_t dimToHour = 7;
};

typedef struct {
    char hostname[32];
    char ssid[32];
    char password[64];
    bool connectedToWifi;
} NetworkConfig;

typedef struct {
    ClockConfig clockConfig;
    NetworkConfig networkConfig;
} Config;


class ConfigService {
    private:
        static constexpr const char* LOG_TAG = "configservice";
        static constexpr const char* CONFIGFILE = "/settings.cfg";
        static const uint16_t MIN_INTERVAL_SECONDS = 60;
        static void printConfig();
        static void saveInternally();
        static Ticker flashTicker;
    
    public:
        // Holds the configuration of QlockToo. Configuration is loaded upon class initialisation.
        static Config CONFIG;
        static EffectsConfig EFFECTS;
        static AmbientConfig AMBIENT;
        static OptionsConfig OPTIONS;
        // Fields missing from the JSON keep their current value; values are clamped to their valid range.
        static void effectsFromJson(JsonObjectConst json);
        static void effectsToJson(JsonObject json);
        static void ambientFromJson(JsonObjectConst json);
        static void ambientToJson(JsonObject json);
        static void optionsFromJson(JsonObjectConst json);
        static void optionsToJson(JsonObject json);
        static bool connectedToWifi;
        // Set when the configuration changed; consumers clear it after applying the change.
        static volatile bool configDirty;
        /**
         * Store config in flash, while also taking care not to write too frequently to flash memory in order to minimize wear leveling. After each save action, the next save action
         * is hold back x seconds before it's actually being written to flash again. The values to store are evaluated at the moment
         * when the write-to-flash eventually happens.
        */
        static void saveEventually();
        static void init();
};
}
