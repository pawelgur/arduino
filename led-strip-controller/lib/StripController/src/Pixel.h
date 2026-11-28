#pragma once

#include <stdint.h>

namespace strip {

    struct Pixel {
        uint8_t red;
        uint8_t green;
        uint8_t blue;
    };

    inline Pixel scaleColor(Pixel color, uint8_t level) {
        const auto scale = [level](uint8_t channel) -> uint8_t {
            return (uint16_t(channel) * level + 127u) / 255u;
        };
        return {scale(color.red), scale(color.green), scale(color.blue)};
    }

}
