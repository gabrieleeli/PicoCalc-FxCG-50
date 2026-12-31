#pragma once
// Stato di SYSTEM (v1.31.0, solo Pimoroni Pico Plus 2 W): sezione comune 0x0003 del
// record, versione 1. Risparmio energetico, lingue, tipo di batteria, nome utente e il
// segno di Examination in corso. Le luci, il Wi-Fi e il relay restano in Settings.
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::sys {
enum class Language : std::uint8_t { Italian = 0, English = 1 };
constexpr int LanguageCount = 2;
constexpr std::size_t MaxUserText = 19, MaxPassword = 8;      // manuale 12-7

struct State {
    std::uint8_t autoOff{0};                                  // power::autoOffMs: 10 Min, 60 Min, Off
    std::uint8_t backlight{0};                                // power::backlightMs: 30 Sec, 1 Min, 3 Min, Off
    Language message{Language::Italian}, menu{Language::Italian};
    std::uint8_t battery{0};                                  // un solo tipo: 18650 agli ioni di litio (D5)
    bool firstRun{false};                                     // dopo RESET › ALL: le schermate della prima accensione
    bool exam{false};                                         // Examination in corso (Q21)
    std::uint8_t examType{0};                                 // v1.36.0: exam::Type; ha una sezione sua (0x0005), encode() resta quella di prima
    std::string userName, organization;
    bool hasPassword{false};
    std::array<std::uint8_t, 16> salt{};
    std::array<std::uint8_t, 32> hash{};                      // SHA-256(sale + password), ripetuto
    bool operator==(const State&) const = default;
};
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);
// Senza cio' che non deve uscire dalla calcolatrice: impronta della password, segno dell'esame.
void strip(State& s);

// ---- nome utente (12-7, 12-8)
bool validUserText(const std::string& s) noexcept;            // <= 19 caratteri ASCII stampabili
bool validPassword(const std::string& s) noexcept;            // 1..8 caratteri ASCII stampabili
bool userRegistered(const State& s) noexcept;
void setPassword(State& s, const std::string& password, const std::array<std::uint8_t, 16>& salt);
bool checkPassword(const State& s, const std::string& password);   // senza password registrata: sempre vero
void clearUser(State& s);
} // namespace fx::sys
