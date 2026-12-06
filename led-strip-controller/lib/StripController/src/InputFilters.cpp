#include "InputFilters.h"

namespace strip {

    bool mapRemoteButton(uint16_t address, uint16_t button, Command& command) {
        if (address != 0x00) {
            return false;
        }

        // Command bytes from the legacy 17-button remote.
        switch (button) {
            case 0x18:  // Up
                command = Command::PreviousGroup;
                return true;
            case 0x52:  // Down
                command = Command::NextGroup;
                return true;
            case 0x08:  // Left
                command = Command::PreviousAnimation;
                return true;
            case 0x5A:  // Right
                command = Command::NextAnimation;
                return true;
            case 0x16:  // *
                command = Command::NextVariation;
                return true;
            case 0x19:  // 0
                command = Command::ToggleBlackout;
                return true;
            case 0x0D:  // #
                command = Command::Auxiliary;
                return true;
        }

        constexpr uint8_t numberButtons[] = {0x45, 0x46, 0x47, 0x44, 0x40, 0x43, 0x07, 0x15, 0x09};
        for (uint8_t i = 0; i < sizeof(numberButtons); ++i) {
            if (button == numberButtons[i]) {
                command = {Command::SelectAnimation, uint8_t(i + 1)};
                return true;
            }
        }
        return false;
    }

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
