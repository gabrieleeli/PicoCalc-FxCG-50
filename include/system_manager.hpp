#pragma once
// Nucleo di SYSTEM (v1.31.0, solo Pimoroni Pico Plus 2 W; capitolo 12): luminosita',
// RESET, lista delle versioni. Lo stato e' in system_state.hpp, il risparmio energetico in
// power_policy.hpp, i testi nelle due lingue in ui_language.hpp.
#include "file_store.hpp"
#include "step_task.hpp"
#include "system_state.hpp"
#include <string>
#include <utility>
#include <vector>

namespace fx { struct Workspace; }
namespace fx::sys {
// ---- DISPLAY (12-1): 16 passi della luce, mai spenta del tutto con lo schermo in uso
constexpr int BrightnessSteps = 16;
constexpr std::uint8_t InitialBrightness = 160, InitialKeyboardLight = 0;
int brightnessStep(std::uint8_t value) noexcept;              // 0..15
std::uint8_t brightnessValue(int step) noexcept;              // 15..255; il passo 9 e' il valore iniziale
std::uint8_t adjustBrightness(std::uint8_t value, int direction) noexcept;
int keyboardStep(std::uint8_t value) noexcept;                // 0..16 (0 = spenta)
std::uint8_t adjustKeyboard(std::uint8_t value, int direction) noexcept;

// ---- RESET (12-4, 12-5)
enum class ResetOp : std::uint8_t { Setup, Main, AddIn, Storage, AddInStorage, MainStorage, All, Language };
constexpr int ResetOps = 8;
struct ResetScope {
    bool setup{}, main{}, addIn{}, language{}, storage{}, personal{};   // personal: Wi-Fi, relay, nome utente, luci, risparmio
    bool files() const noexcept { return addIn || storage; }
};
ResetScope resetScope(ResetOp op) noexcept;
const char* resetName(ResetOp op) noexcept;                   // "M&S"
// Le impostazioni ai valori iniziali (SET UP di tutte le modalita').
void resetSetup(Workspace& ws);
// La parte del workspace; i file sono cancellati da ResetFiles.
void resetWorkspace(Workspace& ws, ResetOp op);
// Percorsi che RESET cancella, sempre sotto PICOCALC (la scheda puo' avere altri dati).
std::vector<std::string> resetPaths(files::FileSystem& fs, ResetOp op);

// ---- VERSION (12-4): nome e versione, una riga ciascuno
std::vector<std::pair<std::string, std::string>> versionList(files::FileSystem* fs);
} // namespace fx::sys
