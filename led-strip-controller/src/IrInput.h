#pragma once

#include <StripController.h>

namespace irInput {

    void begin();
    bool read(strip::Command& command);
    bool isIdle();

}
