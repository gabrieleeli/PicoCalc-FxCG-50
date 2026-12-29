#pragma once
// Modalita' Examination (v1.31.0, solo Pimoroni Pico Plus 2 W; manuale β-1…β-4).
//
// Entrando si salva il record con il segno «esame in corso» e da quel momento la flash non
// si scrive piu': la memoria principale dell'utente e' li' (Q21). In RAM si lavora su un
// workspace nuovo che tiene solo sei impostazioni. Che cosa e' permesso si decide qui
// (Q22): cio' che non e' nell'elenco e' bloccato. Non e' una garanzia per una commissione:
// il firmware si puo' sostituire dalla porta USB (Q23).
#include "app_registry.hpp"
#include <cstdint>
#include <string>

namespace fx { struct Workspace; }
namespace fx::exam {
constexpr std::uint32_t SlowBlinkMs = 15u * 60'000u;          // β-2: dopo circa 15 minuti l'icona rallenta
constexpr std::uint32_t AutoOffMs = 60u * 60'000u;            // β-2
constexpr std::uint32_t ExpiryMs = 12u * 60u * 60'000u;       // β-3

// Interruttore letto dai servizi (file, rete, Link, comandi di Run-Matrix).
bool active() noexcept;
void setActive(bool on) noexcept;

bool allowed(app::AppId id) noexcept;                         // modalita' che si aprono durante l'esame
const char* blockedReason(app::AppId id) noexcept;
// Comandi disattivati in Run-Matrix (β-1): vettori, «:», «◢» e l'a capo. "" = permesso.
std::string blockedCommand(const std::string& expression);

// Workspace dell'esame da quello dell'utente: Input/Output, Frac Result, Angle, Complex Mode,
// Display, Q1Q3 Type, lingue, batteria (piu' luci e risparmio, che non sono dati).
void makeWorkspace(const Workspace& user, Workspace& out);

// Tempo dell'esame: conta ad apparecchio acceso o a riposo; un riavvio lo fa ripartire.
class Clock {
public:
    void start(std::uint32_t now) noexcept { last_ = now; elapsed_ = 0; }
    void tick(std::uint32_t now) noexcept { elapsed_ += now - last_; last_ = now; }   // somma i passi: oltre 49 giorni di millis
    std::uint64_t elapsedMs() const noexcept { return elapsed_; }
    bool expired() const noexcept { return elapsed_ >= ExpiryMs; }
private:
    std::uint32_t last_{0};
    std::uint64_t elapsed_{0};
};
std::string elapsedText(std::uint64_t ms);                    // "01:23:45"
bool iconOn(std::uint64_t elapsedMs) noexcept;                // lampeggio: 0,5 s, poi 2 s

// Ingresso (β-1): guida -> F1 -> conferma F1 Yes -> messaggio, tasto 2 -> finestra -> EXIT.
enum class Step : std::uint8_t { Guide, Confirm, Message, Started, Finished, Cancelled };
enum class Press : std::uint8_t { F1, F6, Two, Exit, Other };
Step enterStep(Step s, Press p) noexcept;

enum class ExitReason : std::uint8_t { None, Computer, TwelveHours, Unlock };
const char* exitText(ExitReason r) noexcept;
} // namespace fx::exam
