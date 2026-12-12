#include "IrInput.h"
#include "StripOutput.h"
#include <InputFilters.h>
#include <StripController.h>

namespace {

    struct ControlButton {
        uint8_t pin;
        strip::Command command;
        strip::Button filter;
    };

    ControlButton buttons[] = {
        {board::backgroundPin, strip::Command::forGroup(strip::Group::Background), {}},
        {board::preDropPin, strip::Command::forGroup(strip::Group::PreDrop), {}},
        {board::postDropPin, strip::Command::forGroup(strip::Group::PostDrop), {}},
        {board::blackoutPin, strip::Command::ToggleBlackoutInstantly, {}}
    };
    strip::TempoKnob tempoKnob;
    strip::TempoKnob flashRateKnob{strip::minFlashRate};
    strip::Controller controller;
    strip::Pixel frame[board::pixelCount];

    constexpr uint32_t frameIntervalMs = 25;
    uint32_t lastFrameMs;

    void pollInputs(uint32_t nowMs) {
        for (auto& button : buttons) {
            if (button.filter.pressed(digitalRead(button.pin) == LOW, nowMs)) {
                controller.apply(button.command, nowMs);
            }
        }
        strip::Command remoteCommand;
        if (irInput::read(remoteCommand)) {
            controller.apply(remoteCommand, nowMs);
        }
        uint16_t bpm;
        if (tempoKnob.read(analogRead(board::tempoPin), controller.tempoLimit(), bpm)) {
            controller.setTempo(bpm, nowMs);
        }
        uint16_t flashRate;
        if (flashRateKnob.read(analogRead(board::flashRatePin), strip::maxBlinkBpm, flashRate)) {
            controller.setFlashRate(flashRate, nowMs);
        }
    }

}

void setup() {
    for (const auto& button : buttons) {
        pinMode(button.pin, INPUT_PULLUP);
    }
    output::begin();
    irInput::begin();
    lastFrameMs = millis() - frameIntervalMs;
}

void loop() {
    const uint32_t nowMs = millis();
    pollInputs(nowMs);

    const uint32_t sinceFrame = nowMs - lastFrameMs;
    if (sinceFrame >= frameIntervalMs) {
        lastFrameMs = nowMs - sinceFrame % frameIntervalMs;
        controller.render(nowMs, frame, board::pixelCount);
        // FastLED masks interrupts while sending pixels, so skip a frame during IR reception.
        if (irInput::isIdle()) {
            output::present(frame);
        }
    }
}
