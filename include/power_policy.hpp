#pragma once
// Risparmio energetico (v1.31.0, solo Pimoroni Pico Plus 2 W; manuale 12-2): macchina a
// stati pura. Ingressi: il tempo, l'ultimo tasto, «occupato»; uscite: che cosa deve fare
// la piattaforma. La luce si spegne dopo Backlight Duration, il riposo arriva dopo Auto
// Power Off (Q9, Q10).
#include <cstdint>

namespace fx::power {
enum class State : std::uint8_t { Lit, Dark, Resting };
enum class Action : std::uint8_t { None, LightOff, LightOn, Rest, Wake };

// Scelte di PWRProp; l'indice e' quello salvato nella sezione SYSTEM.
constexpr int AutoOffChoices = 3, BacklightChoices = 4;
constexpr std::uint32_t autoOffMs(int choice) noexcept { return choice == 0 ? 10u * 60'000u : choice == 1 ? 60u * 60'000u : 0u; }      // 2 = Off
constexpr std::uint32_t backlightMs(int choice) noexcept { return choice == 0 ? 30'000u : choice == 1 ? 60'000u : choice == 2 ? 180'000u : 0u; }   // 3 = Off
const char* autoOffName(int choice) noexcept;                  // "10 Min", "60 Min", "Off"
const char* backlightName(int choice) noexcept;                // "30 Sec", "1 Min", "3 Min", "Off"

class Policy {
public:
    void configure(std::uint32_t backlight, std::uint32_t autoOff) noexcept { backlight_ = backlight; autoOff_ = autoOff; }
    State state() const noexcept { return state_; }
    // Un tasto. LightOn: la luce si riaccende e il tasto agisce anche (V2); Wake: il tasto
    // serve solo a risvegliare.
    Action key(std::uint32_t now) noexcept;
    // Risveglio dall'esterno (cavo collegato con Wakeup On).
    Action wake(std::uint32_t now) noexcept;
    // `busy`: calcolo a passi, programma, rete o trasferimento in corso: niente riposo, e il
    // conto riparte quando finisce.
    Action tick(std::uint32_t now, bool busy) noexcept;
    std::uint32_t lastInput() const noexcept { return last_; }
private:
    std::uint32_t backlight_{30'000}, autoOff_{600'000}, last_{0}, idle_{0};
    State state_{State::Lit};
};

// Che cosa si fa allo scadere di Auto Power Off (D-6): il riposo tiene la memoria e la
// schermata; lo spegnimento vero solo con Wakeup Off e un controllore della tastiera che lo
// dichiara, mai durante Examination.
enum class OffPath : std::uint8_t { Rest, PowerOff };
constexpr OffPath offPath(bool wakeup, bool controllerCanPowerOff, bool exam) noexcept {
    return !wakeup && controllerCanPowerOff && !exam ? OffPath::PowerOff : OffPath::Rest;
}
// Versione del BIOS della tastiera (registro 0x01, BCD: 0x14 = 1.4): il registro di
// spegnimento 0x0E esiste dalla 1.4. 0 e 0xFF = non letta.
constexpr bool keyboardCanPowerOff(std::uint8_t version) noexcept { return version >= 0x14 && version != 0xFF; }
} // namespace fx::power
