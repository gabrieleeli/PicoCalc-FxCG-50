// Macchina del risparmio energetico (v1.31.0): vedi power_policy.hpp.
#include "power_policy.hpp"

namespace fx::power {
const char* autoOffName(int c) noexcept { return c == 0 ? "10 Min" : c == 1 ? "60 Min" : "Off"; }
const char* backlightName(int c) noexcept { return c == 0 ? "30 Sec" : c == 1 ? "1 Min" : c == 2 ? "3 Min" : "Off"; }

Action Policy::wake(std::uint32_t now) noexcept {
    last_ = idle_ = now;
    if (state_ == State::Lit) return Action::None;
    const Action a = state_ == State::Resting ? Action::Wake : Action::LightOn;
    state_ = State::Lit;
    return a;
}
Action Policy::key(std::uint32_t now) noexcept { return wake(now); }
Action Policy::tick(std::uint32_t now, bool busy) noexcept {
    if (state_ == State::Resting) return Action::None;
    if (busy) idle_ = now;
    // Differenze senza segno: il contatore dei millisecondi puo' ricominciare da zero.
    if (autoOff_ && !busy && now - last_ >= autoOff_ && now - idle_ >= autoOff_) { state_ = State::Resting; return Action::Rest; }
    if (state_ == State::Lit && backlight_ && now - last_ >= backlight_) { state_ = State::Dark; return Action::LightOff; }
    return Action::None;
}
} // namespace fx::power
