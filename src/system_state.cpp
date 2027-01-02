// Stato di SYSTEM e nome utente (v1.31.0): vedi system_state.hpp.
#include "system_state.hpp"
#include "mode_codec.hpp"
#include "sha256.hpp"
#include <algorithm>

namespace fx::sys {
namespace {
bool printable(const std::string& s) noexcept {
    return std::all_of(s.begin(), s.end(), [](char c) { const auto u = static_cast<unsigned char>(c); return u >= 0x20 && u <= 0x7E; });
}
// 1 000 giri: abbastanza per non leggere la password dal record, pochi millisecondi sull'RP2350.
std::array<std::uint8_t, 32> digest(const std::array<std::uint8_t, 16>& salt, const std::string& password) {
    crypto::Sha256 h;
    h.update(salt.data(), salt.size());
    h.update(password);
    std::array<std::uint8_t, 32> d = h.finish();
    for (int k = 0; k < 1000; ++k) { h.reset(); h.update(salt.data(), salt.size()); h.update(d.data(), d.size()); d = h.finish(); }
    return d;
}
} // namespace
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(s.autoOff); w.u8(s.backlight); w.u8(static_cast<std::uint8_t>(s.message)); w.u8(static_cast<std::uint8_t>(s.menu));
    w.u8(s.battery); w.u8(s.firstRun ? 1 : 0); w.u8(s.exam ? 1 : 0);
    w.str(s.userName); w.str(s.organization); w.u8(s.hasPassword ? 1 : 0);
    out.insert(out.end(), s.salt.begin(), s.salt.end());
    out.insert(out.end(), s.hash.begin(), s.hash.end());
}
bool decode(State& s, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    State t;
    t.autoOff = r.u8(); t.backlight = r.u8();
    const auto message = r.u8(), menu = r.u8();
    t.battery = r.u8();
    const auto first = r.u8(), exam = r.u8();
    t.userName = r.str(MaxUserText); t.organization = r.str(MaxUserText);
    const auto has = r.u8();
    for (auto& b : t.salt) b = r.u8();
    for (auto& b : t.hash) b = r.u8();
    if (!r.end() || t.autoOff > 2 || t.backlight > 3 || message >= LanguageCount || menu >= LanguageCount || t.battery != 0 || first > 1 || exam > 1 || has > 1 ||
        !printable(t.userName) || !printable(t.organization)) return false;
    t.message = static_cast<Language>(message); t.menu = static_cast<Language>(menu);
    t.firstRun = first != 0; t.exam = exam != 0; t.hasPassword = has != 0;
    s = std::move(t);
    return true;
}
void strip(State& s) {
    s.hasPassword = false; s.salt.fill(0); s.hash.fill(0);
    s.exam = false; s.examType = 0; s.firstRun = false;
}
bool validUserText(const std::string& s) noexcept { return s.size() <= MaxUserText && printable(s); }
bool validPassword(const std::string& s) noexcept { return !s.empty() && s.size() <= MaxPassword && printable(s); }
bool userRegistered(const State& s) noexcept { return !s.userName.empty() || !s.organization.empty() || s.hasPassword; }
void setPassword(State& s, const std::string& password, const std::array<std::uint8_t, 16>& salt) {
    s.salt = salt; s.hash = digest(salt, password); s.hasPassword = true;
}
bool checkPassword(const State& s, const std::string& password) {
    if (!s.hasPassword) return true;
    const auto d = digest(s.salt, password);
    std::uint8_t diff = 0;                                    // confronto a tempo costante
    for (std::size_t i = 0; i < d.size(); ++i) diff = static_cast<std::uint8_t>(diff | (d[i] ^ s.hash[i]));
    return diff == 0;
}
void clearUser(State& s) {
    s.userName.clear(); s.organization.clear(); s.hasPassword = false; s.salt.fill(0); s.hash.fill(0);
}
} // namespace fx::sys
