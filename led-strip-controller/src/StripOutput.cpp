#include "StripOutput.h"
#include <FastLED.h>

namespace output {

    namespace {
        CRGB driverPixels[board::pixelCount];
    }

    void begin() {
        FastLED.addLeds<NEOPIXEL, board::dataPin>(driverPixels, board::pixelCount);
        FastLED.setDither(0);
    }

    void present(const strip::Pixel (&frame)[board::pixelCount]) {
        for (size_t i = 0; i < board::pixelCount; ++i) {
            driverPixels[i].setRGB(frame[i].red, frame[i].green, frame[i].blue);
        }
        FastLED.show();
    }

}
