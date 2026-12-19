#pragma once

#include <Arduino.h>
#include "image.h"

namespace qlocktoo {
class ImageStore {
   public:
    static constexpr size_t MAX_IMAGES = 32;
    static constexpr size_t MAX_BODY_SIZE = 4096;

    static void begin();
    static bool isValidId(const String& id);
    static bool exists(const String& id);
    static bool load(const String& id, Image& image);
    static bool save(const String& id, const String& json);
    static bool remove(const String& id);
    static void writeAll(Print& out);
    static void select(const String& id);
    static String selected();
};
}  // namespace qlocktoo
