#pragma once

#include <Arduino.h>

namespace board {

    constexpr uint8_t irReceiverPin = 6;
    constexpr uint8_t backgroundPin = 7;
    constexpr uint8_t preDropPin = 8;
    constexpr uint8_t postDropPin = 9;
    constexpr uint8_t uncategorizedPin = 10;
    constexpr uint8_t dataPin = 12;
    constexpr uint8_t tempoPin = A0;
    // B10K potentiometer reserved for future use. ATmega328P PC1/ADC1 (ADMUX MUX[3:0] = 0001).
    constexpr uint8_t auxiliaryPotPin = A1;
    constexpr size_t pixelCount = 60;

}
