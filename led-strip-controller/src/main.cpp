#include <Arduino.h>
#include <Chase.h>

namespace {

chase::Pixel pixels[4];

}

void setup() {
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
    chase::render(millis(), pixels, sizeof(pixels) / sizeof(pixels[0]));
    digitalWrite(LED_BUILTIN, pixels[0].green != 0 ? HIGH : LOW);
}
