#include <Arduino.h>
#include <Chase.h>
#include <FastLED.h>

namespace {

constexpr uint8_t dataPin = 11;
constexpr size_t pixelCount = 60;

chase::Pixel pixels[pixelCount];
CRGB stripPixels[pixelCount];
uint32_t lastStep = UINT32_MAX;

}

void setup() {
    FastLED.addLeds<NEOPIXEL, dataPin>(stripPixels, pixelCount);
    FastLED.setDither(0);
}

void loop() {
    const uint32_t elapsedMs = millis();
    const uint32_t step = elapsedMs / chase::stepMs;
    if (step == lastStep) {
        return;
    }
    lastStep = step;

    chase::render(elapsedMs, pixels, pixelCount);
    for (size_t i = 0; i < pixelCount; ++i) {
        stripPixels[i].setRGB(pixels[i].red, pixels[i].green, pixels[i].blue);
    }
    FastLED.show();
}
