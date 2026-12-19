#include "imagestore.h"
#include <ArduinoJson.h>
#include <SPIFFS.h>

namespace qlocktoo {

static constexpr const char* LOG_TAG = "imagestore";
static constexpr const char* BASE_PATH = "/img";
static constexpr const char* PARTITION_LABEL = "userdata";
static constexpr const char* SEEDED_MARKER = "/.seeded";
static constexpr size_t MAX_ID_LENGTH = 16;
static constexpr size_t MAX_NAME_LENGTH = 24;

static fs::SPIFFSFS userdata;
static char selectedId[MAX_ID_LENGTH + 1] = "";

static String pathFor(const String& id) {
    return "/" + id + ".json";
}

static bool isImageFile(const String& name) {
    return name.endsWith(".json");
}

static size_t imageCount() {
    size_t count = 0;
    File root = userdata.open("/");
    for (File file = root.openNextFile(); file; file = root.openNextFile()) {
        if (isImageFile(file.name())) count++;
    }
    return count;
}

static String idFromFileName(const String& fileName) {
    int start = fileName.lastIndexOf("/") + 1;
    return fileName.substring(start, fileName.length() - 5);
}

struct SeedLayer {
    const uint8_t* pixels;
    size_t count;
    HsbColor color;
};

static const uint8_t TREE_GREEN[] = {
    16, 26, 27, 28, 38, 47, 48, 49, 50, 51, 60, 68, 69, 70, 71, 72, 73, 74, 82, 89, 90, 91, 92, 93, 94, 95, 96, 97};
static const uint8_t TREE_STAR[] = {5};
static const uint8_t TREE_BASE[] = {104};
static const uint8_t SNOWMAN_WHITE[] = {
    26, 27, 28, 37, 38, 39, 59, 60, 61, 69, 70, 71, 72, 73, 80, 81, 82, 83, 84, 91, 92, 93, 94, 95, 103, 104, 105};
static const uint8_t SNOWMAN_RED[] = {47, 48, 49, 50, 57};
static const uint8_t SNOWMAN_BLUE[] = {5, 15, 16, 17};

static void seed(const char* id, const char* name, std::initializer_list<SeedLayer> layers) {
    String colors[Image::PIXEL_COUNT];
    for (const auto& layer : layers) {
        RgbColor rgb(layer.color);
        char hex[7];
        snprintf(hex, sizeof(hex), "%02x%02x%02x", rgb.R, rgb.G, rgb.B);
        for (size_t i = 0; i < layer.count; i++) colors[layer.pixels[i]] = hex;
    }
    DynamicJsonDocument doc(4096);
    doc["name"] = name;
    JsonArray px = doc.createNestedArray("px");
    for (const auto& color : colors) px.add(color.isEmpty() ? "000000" : color);
    String json;
    serializeJson(doc, json);
    ImageStore::save(id, json);
}

static void seedDefaults() {
    if (userdata.exists(SEEDED_MARKER)) return;
    seed("tree", "Kerstboom", {
        {TREE_GREEN, sizeof(TREE_GREEN), HsbColor(0.24f, 1.0f, 0.75f)},
        {TREE_STAR, sizeof(TREE_STAR), HsbColor(0.1667f, 1.0f, 0.75f)},
        {TREE_BASE, sizeof(TREE_BASE), HsbColor(0.0f, 1.0f, 0.75f)}});
    seed("snowman", "Sneeuwman", {
        {SNOWMAN_WHITE, sizeof(SNOWMAN_WHITE), HsbColor(0.0f, 0.0f, 0.75f)},
        {SNOWMAN_RED, sizeof(SNOWMAN_RED), HsbColor(0.0f, 1.0f, 0.75f)},
        {SNOWMAN_BLUE, sizeof(SNOWMAN_BLUE), HsbColor(0.47f, 1.0f, 0.75f)}});
    File marker = userdata.open(SEEDED_MARKER, FILE_WRITE);
    marker.close();
}

void ImageStore::begin() {
    if (!userdata.begin(true, BASE_PATH, 5, PARTITION_LABEL)) {
        ESP_LOGE(LOG_TAG, "userdata partition cannot be mounted");
        return;
    }
    seedDefaults();
}

bool ImageStore::isValidId(const String& id) {
    if (id.isEmpty() || id.length() > MAX_ID_LENGTH) return false;
    for (char c : id) {
        if (!isalnum(c) || isupper(c)) return false;
    }
    return true;
}

bool ImageStore::exists(const String& id) {
    return isValidId(id) && userdata.exists(pathFor(id));
}

bool ImageStore::load(const String& id, Image& image) {
    if (!exists(id)) return false;
    File file = userdata.open(pathFor(id));
    DynamicJsonDocument doc(4096);
    if (deserializeJson(doc, file)) return false;
    JsonArray px = doc["px"];
    if (px.size() != Image::PIXEL_COUNT) return false;
    for (size_t i = 0; i < Image::PIXEL_COUNT; i++) {
        uint32_t rgb = strtoul(px[i] | "000000", nullptr, 16);
        image.setPixel(i, HsbColor(RgbColor((rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff)));
    }
    return true;
}

bool ImageStore::save(const String& id, const String& json) {
    if (!isValidId(id)) return false;
    if (!exists(id) && imageCount() >= MAX_IMAGES) return false;

    DynamicJsonDocument input(MAX_BODY_SIZE);
    if (deserializeJson(input, json)) return false;
    JsonArray px = input["px"];
    if (px.size() != Image::PIXEL_COUNT) return false;

    DynamicJsonDocument output(MAX_BODY_SIZE);
    String name = input["name"] | "";
    output["name"] = name.substring(0, MAX_NAME_LENGTH);
    JsonArray outPx = output.createNestedArray("px");
    for (JsonVariant value : px) {
        const char* hex = value | "";
        if (strlen(hex) != 6 || strspn(hex, "0123456789abcdefABCDEF") != 6) return false;
        outPx.add(hex);
    }

    File file = userdata.open(pathFor(id), FILE_WRITE);
    if (!file) return false;
    bool written = serializeJson(output, file) > 0;
    file.close();
    if (!written) userdata.remove(pathFor(id));
    return written;
}

bool ImageStore::remove(const String& id) {
    return exists(id) && userdata.remove(pathFor(id));
}

void ImageStore::writeAll(Print& out) {
    out.print("[");
    bool first = true;
    File root = userdata.open("/");
    for (File file = root.openNextFile(); file; file = root.openNextFile()) {
        String fileName = file.name();
        if (!isImageFile(fileName)) continue;
        if (!first) out.print(",");
        first = false;
        out.print("{\"id\":\"" + idFromFileName(fileName) + "\",\"image\":");
        while (file.available()) out.write(file.read());
        out.print("}");
    }
    out.print("]");
}

void ImageStore::select(const String& id) {
    strlcpy(selectedId, id.c_str(), sizeof(selectedId));
}

String ImageStore::selected() {
    return String(selectedId);
}

}  // namespace qlocktoo
