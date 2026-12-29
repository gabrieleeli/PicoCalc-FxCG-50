// Modalita' Examination (v1.31.0): vedi exam_mode.hpp.
#include "exam_mode.hpp"
#include "workspace.hpp"
#include <atomic>
#include <cctype>
#include <cstdio>

namespace fx::exam {
namespace {
std::atomic<bool> g_active{false};
bool wordAt(const std::string& s, std::size_t at, const char* word) {
    // Parola intera: "vct" di "Vct A", non dentro un altro nome; senza badare alle maiuscole.
    std::size_t n = 0;
    for (; word[n]; ++n) if (at + n >= s.size() || std::tolower(static_cast<unsigned char>(s[at + n])) != word[n]) return false;
    auto inName = [&](std::size_t i) { return i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_'); };
    return !(at > 0 && inName(at - 1)) && !inName(at + n);
}
} // namespace
bool active() noexcept { return g_active.load(std::memory_order_relaxed); }
void setActive(bool on) noexcept { g_active.store(on, std::memory_order_relaxed); }

bool allowed(app::AppId id) noexcept {
    using app::AppId;
    switch (id) {
    case AppId::RunMatrix: case AppId::Statistics: case AppId::Spreadsheet: case AppId::Graph: case AppId::DynaGraph: case AppId::Table:
    case AppId::Recursion: case AppId::ConicGraphs: case AppId::Equation: case AppId::Financial: case AppId::Link: case AppId::System:
    case AppId::Geometry: case AppId::PicturePlot: case AppId::Graph3D: case AppId::Distribution: case AppId::MainMenu:
        return true;
    default:
        return false;                                         // eActivity, Memory, Program e cio' che la fx-CG50 non ha
    }
}
const char* blockedReason(app::AppId id) noexcept { return allowed(id) ? "" : "Examination: modalita' non disponibile durante l'esame"; }

std::string blockedCommand(const std::string& e) {
    static const char* const kText = "Examination: comando non disponibile durante l'esame";
    for (std::size_t i = 0; i < e.size(); ++i) {
        if (e[i] == '"') {                                    // il testo fra virgolette non e' un comando
            const std::size_t end = e.find('"', i + 1);
            if (end == std::string::npos) return "";
            i = end;
            continue;
        }
        if (e[i] == ':' || e[i] == '\n' || e.compare(i, 3, "\xE2\x97\xA2") == 0) return kText;
        for (const char* w : {"vct", "vctans", "dotp", "crossp", "unitv", "norm", "angle"}) if (wordAt(e, i, w)) return kText;
    }
    return "";
}

void makeWorkspace(const Workspace& user, Workspace& out) {
    const std::function<int(int, int)> probe = out.pixelProbe;
    out.resetAll();
    out.pixelProbe = probe;
    out.system = user.system;
    out.system.exam = true;
    out.system.userName.clear(); out.system.organization.clear();
    sys::strip(out.system);
    out.system.exam = true;
    Settings& s = out.settings;
    const Settings& u = user.settings;
    s.inputMode = u.inputMode; s.mixedFractions = u.mixedFractions; s.angle = u.angle; s.complex = u.complex; s.display = u.display;
    s.lcdBacklight = u.lcdBacklight; s.kbdBacklight = u.kbdBacklight;
    out.statistics.quartiles = user.statistics.quartiles;     // Q1Q3 Type
}

std::string elapsedText(std::uint64_t ms) {
    const auto s = static_cast<unsigned long>(ms / 1000);
    char b[32];
    std::snprintf(b, sizeof b, "%02lu:%02lu:%02lu", s / 3600, s / 60 % 60, s % 60);
    return b;
}
bool iconOn(std::uint64_t ms) noexcept {
    const std::uint64_t half = ms < SlowBlinkMs ? 500 : 2000;
    return ms / half % 2 == 0;
}

Step enterStep(Step s, Press p) noexcept {
    switch (s) {
    case Step::Guide: return p == Press::F1 ? Step::Confirm : p == Press::Exit ? Step::Cancelled : s;
    case Step::Confirm: return p == Press::F1 ? Step::Message : p == Press::F6 || p == Press::Exit ? Step::Cancelled : s;
    case Step::Message: return p == Press::Two ? Step::Started : p == Press::Exit ? Step::Cancelled : s;
    case Step::Started: return p == Press::Exit ? Step::Finished : s;
    default: return s;
    }
}
const char* exitText(ExitReason r) noexcept {
    switch (r) {
    case ExitReason::Computer: return "Examination terminata: collegamento con il computer";
    case ExitReason::TwelveHours: return "Examination terminata: sono passate 12 ore";
    case ExitReason::Unlock: return "Examination terminata da un'altra PicoCalc";
    default: return "";
    }
}
} // namespace fx::exam
