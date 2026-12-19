#pragma once

namespace qlocktoo {

enum class Mode {
    WifiConnecting,
    WifiSetupRequired,
    OTAinProgress,
    Clock,
    Swirl,
    Ledtest,
    Countdown,
    Xmas,
    Snow,
    Error
};

static const char *mode_str[] =
    { 
        "WifiConnecting", "WifiSetupRequired", "OTAinProgress", "Clock",
        "Swirl", "Ledtest", "Countdown", "Xmas", "Snow", "Error"
    };

const char *modeToString(Mode mode);
}