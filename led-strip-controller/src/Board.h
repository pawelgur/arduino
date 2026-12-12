#pragma once

#include <Arduino.h>

namespace board {

    constexpr uint8_t irReceiverPin = 6;
    constexpr uint8_t backgroundPin = 7;
    constexpr uint8_t preDropPin = 8;
    constexpr uint8_t postDropPin = 9;
    constexpr uint8_t blackoutPin = 10;
    constexpr uint8_t dataPin = 12;
    constexpr uint8_t tempoPin = A0;
    constexpr uint8_t flashRatePin = A1;
    constexpr size_t pixelCount = 60;

}
