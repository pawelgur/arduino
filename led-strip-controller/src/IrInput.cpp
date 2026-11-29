#include "IrInput.h"
#include "Board.h"
#include <InputFilters.h>

#define DECODE_NEC
#define ENABLE_COMPLETE_REPEAT_CHECK
// A full NEC frame takes 68 entries. Leave room to detect the gap after it.
#define RAW_BUFFER_LENGTH 70
#include <IRremote.hpp>

namespace irInput {

    void begin() {
        IrReceiver.begin(board::irReceiverPin, DISABLE_LED_FEEDBACK);
        pinMode(board::irReceiverPin, INPUT_PULLUP);
    }

    bool read(strip::Command& command) {
        if (!IrReceiver.decode()) {
            return false;
        }

        const auto& data = IrReceiver.decodedIRData;
        constexpr uint8_t ignoredFlags = IRDATA_FLAGS_IS_REPEAT | IRDATA_FLAGS_PARITY_FAILED;
        const bool mapped = data.protocol == NEC && !(data.flags & ignoredFlags)
            && strip::mapRemoteButton(data.address, data.command, command);
        IrReceiver.resume();
        return mapped;
    }

    bool isIdle() {
        return IrReceiver.isIdle();
    }

}
