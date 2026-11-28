#pragma once

#include "../Pixel.h"
#include <stddef.h>

namespace strip {

    enum class Brightness { Steady, Blink, Pulse };

    void renderFullStripLight(Brightness brightness, Pixel color, uint16_t phase,
                              Pixel* pixels, size_t count);

}
