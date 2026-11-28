#include "InputFilters.h"
#include "StripController.h"

namespace strip {

    bool Button::pressed(bool down, uint32_t nowMs) {
        if (down != lastSample) {
            changedAt = nowMs;
            lastSample = down;
        }
        if (down != stable && nowMs - changedAt >= 20) {
            stable = down;
            return down;
        }
        return false;
    }

    bool TempoKnob::read(uint16_t sample, uint16_t limit, uint16_t& bpm) {
        constexpr int16_t maxSample = 1023;
        constexpr int16_t deadband = 4;
        const int16_t raw = sample > maxSample ? maxSample : sample;
        const int16_t movement = raw - accepted;
        const bool atEnd = raw == 0 || raw == maxSample;
        const bool withinDeadband = movement == 0 || (!atEnd && movement > -deadband && movement < deadband);
        if (accepted >= 0 && limit == previousLimit && withinDeadband) {
            return false;
        }
        previousLimit = limit;
        accepted = raw;
        bpm = minBpm + (uint32_t(raw) * (limit - minBpm) + maxSample / 2) / maxSample;
        return true;
    }

}
