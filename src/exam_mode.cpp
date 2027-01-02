// Modalita' Examination (v1.31.0): vedi exam_mode.hpp.
#include "exam_mode.hpp"
#include "exact.hpp"
#include "graphics_engine.hpp"
#include "workspace.hpp"
#include <atomic>
#include <cctype>
#include <cstdio>

namespace fx::exam {
namespace {
std::atomic<bool> g_active{false};
std::atomic<Type> g_type{Type::IB};
bool wordAt(const std::string& s, std::size_t at, const char* word) {
    // Parola intera: "vct" di "Vct A", non dentro un altro nome; senza badare alle maiuscole.
    std::size_t n = 0;
    for (; word[n]; ++n) if (at + n >= s.size() || std::tolower(static_cast<unsigned char>(s[at + n])) != word[n]) return false;
    auto inName = [&](std::size_t i) { return i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_'); };
    return !(at > 0 && inName(at - 1)) && !inName(at + n);
}
} // namespace
bool active() noexcept { return g_active.load(std::memory_order_relaxed); }
Type type() noexcept { return g_type.load(std::memory_order_relaxed); }
void setActive(bool on, Type type) noexcept {
    g_type.store(type, std::memory_order_relaxed);
    g_active.store(on, std::memory_order_relaxed);
    exact::setRationalOnly(on && type == Type::NL);           // β-1, nota 1: radici e pi greco in decimali
}
const char* typeName(Type t) noexcept { return t == Type::UK ? "UK" : t == Type::NL ? "NL" : t == Type::Texas ? "Texas (US)" : "IB"; }
const char* typeIcon(Type t) noexcept { return t == Type::UK ? "UK" : t == Type::NL ? "NL" : t == Type::Texas ? "TX" : "IB"; }
std::uint16_t frameColor(Type t) noexcept {
    return t == Type::UK ? gfx::rgb888To565(230, 0, 160) : t == Type::NL ? gfx::rgb888To565(250, 210, 0) : t == Type::Texas ? gfx::rgb888To565(0, 200, 230) : gfx::rgb888To565(0, 170, 60);
}

bool allowed(app::AppId id) noexcept {
    using app::AppId;
    switch (id) {
    case AppId::RunMatrix: case AppId::Statistics: case AppId::Spreadsheet: case AppId::Graph: case AppId::DynaGraph: case AppId::Table:
    case AppId::Recursion: case AppId::ConicGraphs: case AppId::Equation: case AppId::Financial: case AppId::Link: case AppId::System:
    case AppId::Distribution: case AppId::MainMenu:
        return true;
    // v1.36.0: applicazioni aggiuntive della fx-CG50; l'esame UK ammette solo 3D Graph (β-1).
    case AppId::Graph3D:
        return type() == Type::UK;
    default:
        return false;                                         // eActivity, Memory, Program, Python, Geometry, Picture Plot e cio' che la fx-CG50 non ha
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
        if (type() == Type::UK) continue;                     // l'esame UK ammette i vettori
        for (const char* w : {"vct", "vctans", "dotp", "crossp", "unitv", "norm", "angle"}) if (wordAt(e, i, w)) return kText;
    }
    return "";
}

bool inequalityGraphs() noexcept { return !active() || type() != Type::Texas; }
void requireInequalityGraphs() { if (!inequalityGraphs()) throw MathError("Examination: grafici di disequazioni non disponibili durante l'esame"); }
bool mathMix() noexcept { return active() && type() == Type::NL; }

void makeWorkspace(const Workspace& user, Workspace& out) {
    const std::function<int(int, int)> probe = out.pixelProbe;
    out.resetAll();
    out.pixelProbe = probe;
    out.system = user.system;
    out.system.exam = true;
    out.system.userName.clear(); out.system.organization.clear();
    sys::strip(out.system);
    out.system.exam = true;
    out.system.examType = user.system.examType;
    Settings& s = out.settings;
    const Settings& u = user.settings;
    if (user.system.examType != static_cast<std::uint8_t>(Type::NL)) s.inputMode = u.inputMode;   // NL comincia da M/M
    s.mixedFractions = u.mixedFractions; s.angle = u.angle; s.complex = u.complex; s.display = u.display;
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

Step enterStep(Step s, Press p, Type type) noexcept {
    switch (s) {
    case Step::Guide: return p == Press::F1 ? Step::Confirm : p == Press::Exit ? Step::Cancelled : s;
    case Step::Confirm: return p == Press::F1 ? Step::Message : p == Press::F6 || p == Press::Exit ? Step::Cancelled : s;
    case Step::Message: return p == Press::Two ? (type == Type::IB ? Step::Started : Step::Attention) : p == Press::Exit ? Step::Cancelled : s;
    case Step::Attention: return p == Press::F1 ? Step::Started : p == Press::F6 || p == Press::Exit ? Step::Guide : s;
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
