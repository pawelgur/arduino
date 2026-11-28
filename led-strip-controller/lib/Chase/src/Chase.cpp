#include "Chase.h"

namespace chase {

namespace {

constexpr Pixel lineColor{96, 26, 0};
constexpr Pixel black{0, 0, 0};

}

void render(uint32_t elapsedMs, Pixel* pixels, size_t pixelCount) {
    if (pixelCount == 0) {
        return;
    }

    const size_t start = (elapsedMs / stepMs) % pixelCount;
    for (size_t i = 0; i < pixelCount; ++i) {
        pixels[i] = i >= start && i - start < lineLength ? lineColor : black;
    }
}

}
