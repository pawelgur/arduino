#pragma once

#include <Arduino.h>

namespace board {

    constexpr uint8_t irReceiverPin = 7;
    constexpr uint8_t previousPresetPin = 8;
    constexpr uint8_t nextPresetPin = 9;
    constexpr uint8_t variationPin = 10;
    constexpr uint8_t tempoPin = A0;
    constexpr uint8_t dataPin = 11;
    constexpr size_t pixelCount = 60;

}
