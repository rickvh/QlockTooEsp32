#include "configservice.h"
#include <SPIFFS.h>
#include <Preferences.h>
#include "Ticker.h"

using namespace qlocktoo;

static constexpr const char* NVS_NAMESPACE = "qlocktoo";
static constexpr const char* NVS_KEY = "config";
static constexpr const char* NVS_KEY_EFFECTS = "effects";
static constexpr const char* NVS_KEY_AMBIENT = "ambient";
static constexpr const char* NVS_KEY_OPTIONS = "options";
static constexpr size_t EFFECTS_JSON_SIZE = 3072;
    
Config ConfigService::CONFIG;
EffectsConfig ConfigService::EFFECTS;
AmbientConfig ConfigService::AMBIENT;
OptionsConfig ConfigService::OPTIONS;
bool ConfigService::connectedToWifi;
volatile bool ConfigService::configDirty = false;
Ticker ConfigService::flashTicker;

void ConfigService::saveInternally() {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, false);
    preferences.putBytes(NVS_KEY, &CONFIG, sizeof(Config));
    DynamicJsonDocument effects(EFFECTS_JSON_SIZE);
    effectsToJson(effects.to<JsonObject>());
    String effectsJson;
    serializeJson(effects, effectsJson);
    preferences.putString(NVS_KEY_EFFECTS, effectsJson);
    StaticJsonDocument<512> ambient;
    ambientToJson(ambient.to<JsonObject>());
    String ambientJson;
    serializeJson(ambient, ambientJson);
    preferences.putString(NVS_KEY_AMBIENT, ambientJson);
    StaticJsonDocument<256> options;
    optionsToJson(options.to<JsonObject>());
    String optionsJson;
    serializeJson(options, optionsJson);
    preferences.putString(NVS_KEY_OPTIONS, optionsJson);
    preferences.end();
    ESP_LOGI(LOG_TAG, "Config saved to NVS");
}

void ConfigService::saveEventually() {
    configDirty = true;
    ESP_LOGI(LOG_TAG, "Configuration scheduled to be stored in flash");
    flashTicker.once(MIN_INTERVAL_SECONDS, &saveInternally);
}

static bool loadFromNvs(Config& config) {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, true);
    bool loaded = preferences.getBytesLength(NVS_KEY) == sizeof(Config)
        && preferences.getBytes(NVS_KEY, &config, sizeof(Config)) == sizeof(Config);
    preferences.end();
    return loaded;
}


bool EffectsConfig::usesImage(const char *id) const {
    for (uint8_t i = 0; i < imageCount; i++) {
        if (strcmp(imageIds[i], id) == 0) return true;
    }
    return false;
}

void ConfigService::effectsFromJson(JsonObjectConst json) {
    JsonObjectConst fade = json["fade"];
    JsonObjectConst snake = json["snake"];
    JsonObjectConst gravity = json["gravity"];
    JsonObjectConst matrix = json["matrix"];
    JsonObjectConst wipe = json["wipe"];
    JsonObjectConst typewriter = json["typewriter"];
    JsonObjectConst ripple = json["ripple"];
    JsonObjectConst burn = json["burn"];
    JsonObjectConst scramble = json["scramble"];
    JsonObjectConst image = json["image"];
    EFFECTS.fadeEnabled = fade["enabled"] | EFFECTS.fadeEnabled;
    EFFECTS.fadeDurationSeconds = constrain(fade["duration"] | EFFECTS.fadeDurationSeconds, 0.5f, 10.0f);
    EFFECTS.snakeEnabled = snake["enabled"] | EFFECTS.snakeEnabled;
    EFFECTS.snakeSpeed = constrain(snake["speed"] | (int) EFFECTS.snakeSpeed, 1, 10);
    EFFECTS.gravityEnabled = gravity["enabled"] | EFFECTS.gravityEnabled;
    EFFECTS.gravityTogether = gravity["together"] | EFFECTS.gravityTogether;
    EFFECTS.gravityReverse = gravity["reverse"] | EFFECTS.gravityReverse;
    EFFECTS.gravitySpeed = constrain(gravity["speed"] | (int) EFFECTS.gravitySpeed, 1, 20);
    EFFECTS.matrixEnabled = matrix["enabled"] | EFFECTS.matrixEnabled;
    EFFECTS.matrixSpeed = constrain(matrix["speed"] | (int) EFFECTS.matrixSpeed, 1, 20);
    EFFECTS.wipeEnabled = wipe["enabled"] | EFFECTS.wipeEnabled;
    EFFECTS.wipeSpeed = constrain(wipe["speed"] | (int) EFFECTS.wipeSpeed, 1, 20);
    EFFECTS.typewriterEnabled = typewriter["enabled"] | EFFECTS.typewriterEnabled;
    EFFECTS.typewriterSpeed = constrain(typewriter["speed"] | (int) EFFECTS.typewriterSpeed, 1, 30);
    EFFECTS.rippleEnabled = ripple["enabled"] | EFFECTS.rippleEnabled;
    EFFECTS.rippleSpeed = constrain(ripple["speed"] | (int) EFFECTS.rippleSpeed, 1, 20);
    EFFECTS.burnEnabled = burn["enabled"] | EFFECTS.burnEnabled;
    EFFECTS.burnSpeed = constrain(burn["speed"] | (int) EFFECTS.burnSpeed, 1, 20);
    EFFECTS.scrambleEnabled = scramble["enabled"] | EFFECTS.scrambleEnabled;
    EFFECTS.scrambleSpeed = constrain(scramble["speed"] | (int) EFFECTS.scrambleSpeed, 1, 60);
    EFFECTS.imageEnabled = image["enabled"] | EFFECTS.imageEnabled;
    EFFECTS.imageSeconds = constrain(image["duration"] | (int) EFFECTS.imageSeconds, 10, 60);
    JsonArrayConst ids = image["ids"];
    if (!ids.isNull()) {
        uint8_t count = 0;
        for (const char *id : ids) {
            if (!id || count >= EffectsConfig::MAX_IMAGE_IDS || strlen(id) >= EffectsConfig::IMAGE_ID_SIZE) continue;
            strcpy(EFFECTS.imageIds[count++], id);
        }
        EFFECTS.imageCount = count;
    }
}

void ConfigService::effectsToJson(JsonObject json) {
    JsonObject fade = json.createNestedObject("fade");
    fade["enabled"] = EFFECTS.fadeEnabled;
    fade["duration"] = EFFECTS.fadeDurationSeconds;
    JsonObject snake = json.createNestedObject("snake");
    snake["enabled"] = EFFECTS.snakeEnabled;
    snake["speed"] = EFFECTS.snakeSpeed;
    JsonObject gravity = json.createNestedObject("gravity");
    gravity["enabled"] = EFFECTS.gravityEnabled;
    gravity["together"] = EFFECTS.gravityTogether;
    gravity["reverse"] = EFFECTS.gravityReverse;
    gravity["speed"] = EFFECTS.gravitySpeed;
    JsonObject matrix = json.createNestedObject("matrix");
    matrix["enabled"] = EFFECTS.matrixEnabled;
    matrix["speed"] = EFFECTS.matrixSpeed;
    JsonObject wipe = json.createNestedObject("wipe");
    wipe["enabled"] = EFFECTS.wipeEnabled;
    wipe["speed"] = EFFECTS.wipeSpeed;
    JsonObject typewriter = json.createNestedObject("typewriter");
    typewriter["enabled"] = EFFECTS.typewriterEnabled;
    typewriter["speed"] = EFFECTS.typewriterSpeed;
    JsonObject ripple = json.createNestedObject("ripple");
    ripple["enabled"] = EFFECTS.rippleEnabled;
    ripple["speed"] = EFFECTS.rippleSpeed;
    JsonObject burn = json.createNestedObject("burn");
    burn["enabled"] = EFFECTS.burnEnabled;
    burn["speed"] = EFFECTS.burnSpeed;
    JsonObject scramble = json.createNestedObject("scramble");
    scramble["enabled"] = EFFECTS.scrambleEnabled;
    scramble["speed"] = EFFECTS.scrambleSpeed;
    JsonObject image = json.createNestedObject("image");
    image["enabled"] = EFFECTS.imageEnabled;
    image["duration"] = EFFECTS.imageSeconds;
    JsonArray ids = image.createNestedArray("ids");
    for (uint8_t i = 0; i < EFFECTS.imageCount; i++) ids.add(String(EFFECTS.imageIds[i]));
}

static const char *const AMBIENT_MODE_NAMES[] = {"none", "snow", "twinkle"};

void ConfigService::ambientFromJson(JsonObjectConst json) {
    const char *mode = json["mode"] | "";
    for (uint8_t i = 0; i < sizeof(AMBIENT_MODE_NAMES) / sizeof(AMBIENT_MODE_NAMES[0]); i++) {
        if (strcmp(mode, AMBIENT_MODE_NAMES[i]) == 0) AMBIENT.mode = (AmbientMode) i;
    }
    JsonObjectConst snow = json["snow"];
    JsonObjectConst twinkle = json["twinkle"];
    AMBIENT.snowIntensity = constrain(snow["intensity"] | (int) AMBIENT.snowIntensity, 1, 10);
    AMBIENT.snowSpeed = constrain(snow["speed"] | (int) AMBIENT.snowSpeed, 1, 10);
    AMBIENT.snowBrightness = constrain(snow["brightness"] | (int) AMBIENT.snowBrightness, 1, 10);
    AMBIENT.twinkleIntensity = constrain(twinkle["intensity"] | (int) AMBIENT.twinkleIntensity, 1, 10);
    AMBIENT.twinkleSpeed = constrain(twinkle["speed"] | (int) AMBIENT.twinkleSpeed, 1, 10);
    AMBIENT.twinkleBrightness = constrain(twinkle["brightness"] | (int) AMBIENT.twinkleBrightness, 1, 10);
}

void ConfigService::ambientToJson(JsonObject json) {
    json["mode"] = AMBIENT_MODE_NAMES[(uint8_t) AMBIENT.mode];
    JsonObject snow = json.createNestedObject("snow");
    snow["intensity"] = AMBIENT.snowIntensity;
    snow["speed"] = AMBIENT.snowSpeed;
    snow["brightness"] = AMBIENT.snowBrightness;
    JsonObject twinkle = json.createNestedObject("twinkle");
    twinkle["intensity"] = AMBIENT.twinkleIntensity;
    twinkle["speed"] = AMBIENT.twinkleSpeed;
    twinkle["brightness"] = AMBIENT.twinkleBrightness;
}

void ConfigService::optionsFromJson(JsonObjectConst json) {
    OPTIONS.newYearCountdown = json["newYearCountdown"] | OPTIONS.newYearCountdown;
    OPTIONS.showMinutes = json["showMinutes"] | OPTIONS.showMinutes;
    OPTIONS.dimAtNight = json["dimAtNight"] | OPTIONS.dimAtNight;
    OPTIONS.dimFromHour = constrain(json["dimFromHour"] | (int) OPTIONS.dimFromHour, 0, 23);
    OPTIONS.dimToHour = constrain(json["dimToHour"] | (int) OPTIONS.dimToHour, 0, 23);
}

void ConfigService::optionsToJson(JsonObject json) {
    json["newYearCountdown"] = OPTIONS.newYearCountdown;
    json["showMinutes"] = OPTIONS.showMinutes;
    json["dimAtNight"] = OPTIONS.dimAtNight;
    json["dimFromHour"] = OPTIONS.dimFromHour;
    json["dimToHour"] = OPTIONS.dimToHour;
}

static void loadOptionsFromNvs() {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, true);
    String optionsJson = preferences.getString(NVS_KEY_OPTIONS, "");
    preferences.end();
    StaticJsonDocument<256> options;
    if (optionsJson.length() > 0 && deserializeJson(options, optionsJson) == DeserializationError::Ok) {
        ConfigService::optionsFromJson(options.as<JsonObjectConst>());
    }
}

static void loadAmbientFromNvs() {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, true);
    String ambientJson = preferences.getString(NVS_KEY_AMBIENT, "");
    preferences.end();
    StaticJsonDocument<512> ambient;
    if (ambientJson.length() > 0 && deserializeJson(ambient, ambientJson) == DeserializationError::Ok) {
        ConfigService::ambientFromJson(ambient.as<JsonObjectConst>());
    }
}

static void loadEffectsFromNvs() {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, true);
    String effectsJson = preferences.getString(NVS_KEY_EFFECTS, "");
    preferences.end();
    DynamicJsonDocument effects(EFFECTS_JSON_SIZE);
    if (effectsJson.length() > 0 && deserializeJson(effects, effectsJson) == DeserializationError::Ok) {
        ConfigService::effectsFromJson(effects.as<JsonObjectConst>());
    }
}

void ConfigService::init() {
    loadEffectsFromNvs();
    loadAmbientFromNvs();
    loadOptionsFromNvs();
    if (loadFromNvs(CONFIG)) {
        ESP_LOGI(LOG_TAG, "Config loaded from NVS");
    } else {
        ESP_LOGI(LOG_TAG, "No valid config found...Initializing defaults");
        CONFIG = Config();
        strcpy(CONFIG.networkConfig.hostname, "qlocktoo"); // TODO: add unique suffix based on MAC
        strcpy(CONFIG.networkConfig.ssid, "");
        strcpy(CONFIG.networkConfig.password, "");
    }
    printConfig();
}

void ConfigService::printConfig() {
    ESP_LOGI(LOG_TAG, "Hostname: %s", (char*) CONFIG.networkConfig.hostname);
    ESP_LOGI(LOG_TAG, "AP SSID: %s", (char*) CONFIG.networkConfig.ssid);
    ESP_LOGI(LOG_TAG, "AP password: %s", (char*) CONFIG.networkConfig.password);
    ESP_LOGI(LOG_TAG, "Clock color ItIs (H, S, B): %f, %f, %f", CONFIG.clockConfig.colorItIs.H, CONFIG.clockConfig.colorItIs.S, CONFIG.clockConfig.colorItIs.B);
    ESP_LOGI(LOG_TAG, "Clock color Words (H, S, B): %f, %f, %f", CONFIG.clockConfig.colorWords.H, CONFIG.clockConfig.colorWords.S, CONFIG.clockConfig.colorWords.B);
    ESP_LOGI(LOG_TAG, "Effects enabled: fade %d, snake %d, gravity %d, matrix %d, wipe %d, typewriter %d, ripple %d, burn %d, scramble %d, image %d", EFFECTS.fadeEnabled, EFFECTS.snakeEnabled, EFFECTS.gravityEnabled, EFFECTS.matrixEnabled, EFFECTS.wipeEnabled, EFFECTS.typewriterEnabled, EFFECTS.rippleEnabled, EFFECTS.burnEnabled, EFFECTS.scrambleEnabled, EFFECTS.imageEnabled);
    ESP_LOGI(LOG_TAG, "Clock color Hour (H, S, B): %f, %f, %f", CONFIG.clockConfig.colorHour.H, CONFIG.clockConfig.colorHour.S, CONFIG.clockConfig.colorHour.B);
}