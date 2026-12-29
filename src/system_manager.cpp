// Nucleo di SYSTEM (v1.31.0): vedi system_manager.hpp.
#include "system_manager.hpp"
#include "lib_manager.hpp"
#include "main_memory.hpp"
#include "storage_browser.hpp"
#include "workspace.hpp"
#include <algorithm>

#ifndef FXAI_VERSION_STRING
#define FXAI_VERSION_STRING "dev"
#endif

namespace fx::sys {
// ---------------------------------------------------------------- DISPLAY
int brightnessStep(std::uint8_t v) noexcept { return std::clamp((static_cast<int>(v) + 8) / 16 - 1, 0, BrightnessSteps - 1); }
std::uint8_t brightnessValue(int step) noexcept { return static_cast<std::uint8_t>(std::min(255, (std::clamp(step, 0, BrightnessSteps - 1) + 1) * 16)); }
std::uint8_t adjustBrightness(std::uint8_t v, int direction) noexcept { return brightnessValue(brightnessStep(v) + direction); }
int keyboardStep(std::uint8_t v) noexcept { return v == 0 ? 0 : brightnessStep(v) + 1; }
std::uint8_t adjustKeyboard(std::uint8_t v, int direction) noexcept {
    const int step = std::clamp(keyboardStep(v) + direction, 0, BrightnessSteps);
    return step == 0 ? 0 : brightnessValue(step - 1);
}

// ---------------------------------------------------------------- RESET
ResetScope resetScope(ResetOp op) noexcept {
    // Tabella di 12-5; ALL e' anche la prima accensione: Wi-Fi, relay, nome utente, luci.
    ResetScope s;
    switch (op) {
    case ResetOp::Setup: s.setup = true; break;
    case ResetOp::Main: s.setup = s.main = true; break;
    case ResetOp::AddIn: s.addIn = true; break;
    case ResetOp::Storage: s.storage = true; break;
    case ResetOp::AddInStorage: s.addIn = s.storage = true; break;
    case ResetOp::MainStorage: s.setup = s.main = s.storage = true; break;
    case ResetOp::All: s.setup = s.main = s.addIn = s.language = s.storage = s.personal = true; break;
    case ResetOp::Language: s.language = true; break;
    }
    return s;
}
const char* resetName(ResetOp op) noexcept {
    static const char* const n[ResetOps] = {"SETUP", "MAIN", "ADD-IN", "STRGMEM", "A&S", "M&S", "ALL", "LANGUAGE"};
    return n[static_cast<std::size_t>(op) < ResetOps ? static_cast<std::size_t>(op) : 0];
}
void resetSetup(Workspace& ws) {
    ws.selectListFile(0);                                     // SET UP «List File»: File 1
    mainmem::erase(ws, {mainmem::Kind::Setup, 0});
    mainmem::erase(ws, {mainmem::Kind::SheetSetting, 0});
}
void resetWorkspace(Workspace& ws, ResetOp op) {
    const ResetScope s = resetScope(op);
    if (s.main) mainmem::eraseAll(ws);
    else if (s.setup) resetSetup(ws);
    if (s.language) ws.system.message = ws.system.menu = Language::Italian;
    if (s.personal) {
        const bool exam = ws.system.exam;
        ws.settings = Settings{};
        ws.system = State{};
        ws.system.exam = exam;
        ws.system.firstRun = true;
    }
}
std::vector<std::string> resetPaths(files::FileSystem& fs, ResetOp op) {
    const ResetScope s = resetScope(op);
    std::vector<std::string> out;
    if (!s.files()) return out;
    std::vector<files::Entry> entries;
    if (fs.list(smem::Root, entries) != files::Status::Ok) return out;
    for (const files::Entry& e : entries) {
        std::string upper = e.name;
        for (char& c : upper) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
        const bool library = upper == "LIB" || upper == "LIBDATA";
        if (library ? s.addIn : s.storage) out.push_back(files::join(smem::Root, e.name));
    }
    std::sort(out.begin(), out.end());
    return out;
}

// ---------------------------------------------------------------- VERSION
std::vector<std::pair<std::string, std::string>> versionList(files::FileSystem* fs) {
    std::vector<std::pair<std::string, std::string>> v = {{"PicoCalc FX", FXAI_VERSION_STRING}};
    if (fs && fs->status() == files::Status::Ok)
        for (const libs::Installed& l : libs::listInstalled(*fs, ""))
            v.emplace_back("LIB " + (l.manifest.name.empty() ? l.root.substr(l.root.rfind('/') + 1) : l.manifest.name), l.manifestOk ? l.manifest.version.text() : "?");
    // Le due lingue sono dentro il firmware (D7): hanno la sua versione.
    for (const char* n : {"Message: Italiano", "Message: English", "Menu: Italiano", "Menu: English"}) v.emplace_back(n, FXAI_VERSION_STRING);
    return v;
}
} // namespace fx::sys
