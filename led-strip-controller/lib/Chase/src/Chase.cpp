#include "Chase.h"

namespace chase {

void render(uint32_t elapsedMs, Pixel* pixels, size_t pixelCount) {
    if (pixelCount == 0) {
        return;
    }

    const size_t litIndex = (elapsedMs / stepMs) % pixelCount;
    for (size_t i = 0; i < pixelCount; ++i) {
        pixels[i] = i == litIndex ? Pixel{0, 32, 0} : Pixel{0, 0, 0};
    }
}

}
