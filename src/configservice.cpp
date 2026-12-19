#include "configservice.h"
#include <SPIFFS.h>
#include <Preferences.h>
#include "Ticker.h"

using namespace qlocktoo;

static constexpr const char* NVS_NAMESPACE = "qlocktoo";
static constexpr const char* NVS_KEY = "config";
static constexpr const char* NVS_KEY_EFFECTS = "effects";
    
Config ConfigService::CONFIG;
EffectsConfig ConfigService::EFFECTS;
bool ConfigService::connectedToWifi;
volatile bool ConfigService::configDirty = false;
Ticker ConfigService::flashTicker;

void ConfigService::saveInternally() {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, false);
    preferences.putBytes(NVS_KEY, &CONFIG, sizeof(Config));
    StaticJsonDocument<1024> effects;
    effectsToJson(effects.to<JsonObject>());
    String effectsJson;
    serializeJson(effects, effectsJson);
    preferences.putString(NVS_KEY_EFFECTS, effectsJson);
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


void ConfigService::effectsFromJson(JsonObjectConst json) {
    JsonObjectConst fade = json["fade"];
    JsonObjectConst snake = json["snake"];
    JsonObjectConst gravity = json["gravity"];
    JsonObjectConst matrix = json["matrix"];
    JsonObjectConst wipe = json["wipe"];
    JsonObjectConst typewriter = json["typewriter"];
    JsonObjectConst ripple = json["ripple"];
    JsonObjectConst burn = json["burn"];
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
}

static void loadEffectsFromNvs() {
    Preferences preferences;
    preferences.begin(NVS_NAMESPACE, true);
    String effectsJson = preferences.getString(NVS_KEY_EFFECTS, "");
    preferences.end();
    StaticJsonDocument<1024> effects;
    if (effectsJson.length() > 0 && deserializeJson(effects, effectsJson) == DeserializationError::Ok) {
        ConfigService::effectsFromJson(effects.as<JsonObjectConst>());
    }
}

void ConfigService::init() {
    loadEffectsFromNvs();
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
    ESP_LOGI(LOG_TAG, "Effects enabled: fade %d, snake %d, gravity %d, matrix %d, wipe %d, typewriter %d, ripple %d, burn %d", EFFECTS.fadeEnabled, EFFECTS.snakeEnabled, EFFECTS.gravityEnabled, EFFECTS.matrixEnabled, EFFECTS.wipeEnabled, EFFECTS.typewriterEnabled, EFFECTS.rippleEnabled, EFFECTS.burnEnabled);
    ESP_LOGI(LOG_TAG, "Clock color Hour (H, S, B): %f, %f, %f", CONFIG.clockConfig.colorHour.H, CONFIG.clockConfig.colorHour.S, CONFIG.clockConfig.colorHour.B);
}