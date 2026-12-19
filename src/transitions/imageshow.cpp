#include "transitions/imageshow.h"
#include "display.h"

using namespace qlocktoo;

void ImageShow::update() {
    if (startMs == 0) {
        startMs = millis();
        Display::drawImage(image);
        Display::show();
    }
    done = millis() - startMs >= durationMs;
    delay(100);
}
