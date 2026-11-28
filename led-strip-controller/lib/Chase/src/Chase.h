#pragma once

#include <stddef.h>
#include <stdint.h>

namespace chase {

struct Pixel {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

constexpr uint32_t stepMs = 25;
constexpr size_t lineLength = 18;

void render(uint32_t elapsedMs, Pixel* pixels, size_t pixelCount);

}
