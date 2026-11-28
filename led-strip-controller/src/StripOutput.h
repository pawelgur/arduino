#pragma once

#include "Board.h"
#include <Pixel.h>

namespace output {

    void begin();
    void present(const strip::Pixel (&frame)[board::pixelCount]);

}
