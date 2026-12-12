#pragma once
#include <cstdint>

namespace dingosdk::overlay::detail {
// Finish at the outermost read, after Steam/remappers may have supplied a cached pad.
// The overlay's own raw reads bypass this, so a claimed modifier remains readable by Studio.
// A capture empties the pad except for `passed_on_capture`: the game's menu button, while ReSkate keeps only gameplay input.
template <class State, class Filter>
void finish_gamepad_read(State& output, bool game_poll, bool capture, std::uint16_t hidden, std::uint16_t passed_on_capture,
    Filter&& filter) noexcept {
    if (!game_poll) return;
    if (capture) {
        const auto passed = static_cast<std::uint16_t>(output.Gamepad.wButtons & passed_on_capture);
        output.Gamepad = {};
        output.Gamepad.wButtons = passed;
        output.dwPacketNumber ^= 0x80000000u;
    } else {
        filter(output);
        if (hidden) {
            output.Gamepad.wButtons &= static_cast<std::uint16_t>(~hidden);
            // A change in ownership must be noticed even if the physical packet did not change.
            output.dwPacketNumber ^= 0x40000000u;
        }
    }
}
}
