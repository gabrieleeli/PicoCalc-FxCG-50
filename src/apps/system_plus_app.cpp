// SYSTEM (v1.31.0, solo Pimoroni Pico Plus 2 W): le schermate del capitolo 12 della fx-CG50.
// Il modulo SET UP di sempre (system_app.cpp) si apre con SHIFT MENU e da F3 della seconda pagina.
#include "apps.hpp"
#if FXAI_MODE_CAS
#include "cas_bench.hpp"
#endif
#include "app_widgets.hpp"
#include "mode_shell.hpp"
#include "plus_services.hpp"
#include "power_policy.hpp"
#include "step_task.hpp"
#include "storage_browser.hpp"
#include "memory_browser.hpp"
#include "system_manager.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
using lang::tr;
using lang::trf;
using lang::trm;
namespace {
enum Act : int { ActDisplay, ActPower, ActLanguage, ActVersion, ActReset, ActBattery, ActUser, ActSetup, ActInfo, ActUpdate, ActDiag,
                 ActInitial, ActChoice1, ActChoice2, ActChoice3, ActSelect, ActMenu, ActMessage, ActEdit, ActDelete, ActReset0 = 100 };
const FKeyPage kHomePages[] = {
    {{{"DISPLAY", ActDisplay}, {"PWRProp", ActPower}, {"LANGUAGE", ActLanguage}, {"VERSION", ActVersion}, {"RESET", ActReset}, {}}},
    {{{"BattSet", ActBattery}, {"UserName", ActUser}, {"SETUP", ActSetup}, {"INFO", ActInfo}, {"OSUpdate", ActUpdate}, {}}},
    {{{"DIAG", ActDiag}, {}, {}, {}, {}, {}}}};
const FKeyMenu kHome{kHomePages, 3, nullptr};
const FKeyPage kDisplayPage{{{"INITIAL", ActInitial}, {}, {}, {}, {}, {}}};
const FKeyMenu kDisplay{&kDisplayPage, 1, nullptr};
const FKeyPage kOffPage{{{"10Min", ActChoice1}, {"60Min", ActChoice2}, {"Off", ActChoice3}, {}, {}, {}}};
const FKeyMenu kOff{&kOffPage, 1, nullptr};
const FKeyPage kLightPage{{{"30Sec", ActChoice1}, {"1Min", ActChoice2}, {"3Min", ActChoice3}, {"Off", ActChoice3 + 100}, {}, {}}};
const FKeyMenu kLight{&kLightPage, 1, nullptr};
const FKeyPage kMessagePage{{{"SELECT", ActSelect}, {}, {}, {}, {}, {"MENU", ActMenu}}};
const FKeyMenu kMessage{&kMessagePage, 1, nullptr};
const FKeyPage kMenuPage{{{"SELECT", ActSelect}, {}, {}, {}, {}, {"MESSAGE", ActMessage}}};
const FKeyMenu kMenuLanguage{&kMenuPage, 1, nullptr};
const FKeyPage kResetPages[] = {
    {{{"SETUP", ActReset0}, {"MAIN", ActReset0 + 1}, {"ADD-IN", ActReset0 + 2}, {"STRGMEM", ActReset0 + 3}, {"A&S", ActReset0 + 4}, {}}},
    {{{"M&S", ActReset0 + 5}, {"ALL", ActReset0 + 6}, {"LANGUAGE", ActReset0 + 7}, {}, {}, {}}}};
const FKeyMenu kReset{kResetPages, 2, nullptr};
const FKeyPage kBatteryPage{{{"SELECT", ActSelect}, {}, {}, {}, {}, {}}};
const FKeyMenu kBattery{&kBatteryPage, 1, nullptr};
const FKeyPage kUserPage{{{"EDIT", ActEdit}, {"DELETE", ActDelete}, {}, {}, {}, {}}};
const FKeyMenu kUser{&kUserPage, 1, nullptr};
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNone{&kNonePage, 1, nullptr};
enum class Page : std::uint8_t { Home, Display, Power, Message, Menu, Version, Reset, Battery, User, UserEdit, Work };
constexpr int ConfirmReset = 1, ConfirmFiles = 2, ConfirmBattery = 3, ConfirmUser = 4, ConfirmUserDelete = 5, ConfirmUpdate = 6;
// Che cosa si perde, per la conferma (12-5).
const char* resetLoss(sys::ResetOp op) {
    static const char* const t[sys::ResetOps] = {
        "SETUP: impostazioni ai valori iniziali", "MAIN: si cancella tutta la memoria principale",
        "ADD-IN: si cancellano le librerie installate", "STRGMEM: si cancellano i file di PICOCALC",
        "A&S: si cancellano librerie e file", "M&S: si cancellano memoria principale e file",
        "ALL: tutto, anche Wi-Fi e nome utente", "LANGUAGE: si torna alla lingua iniziale"};
    return t[static_cast<std::size_t>(op)];
}
} // namespace

struct SystemApp::View {
    ModeShell shell;
    Page page{Page::Home};
    int row{0};
    std::vector<std::pair<std::string, std::string>> versions;
    sys::ResetOp op{sys::ResetOp::Setup};
    std::vector<std::string> paths;
    std::unique_ptr<smem::RemoveTree> remove;
    step::Runner runner;
    std::string notice;
    bool afterReset{false};                                   // «Reset!» chiuso: menu, o la prima accensione
    // UserName
    enum class Field : std::uint8_t { Name, Organization, Password, OldPassword };
    Field field{Field::Name};
    LineEditor name{sys::MaxUserText}, organization{sys::MaxUserText}, password{sys::MaxPassword};
    bool deleting{false}, wrong{false};
    bool firstRun{false};                                     // sequenza dopo RESET › ALL (12-6)
};

SystemApp::SystemApp() = default;
SystemApp::~SystemApp() = default;
void SystemApp::leavePages() { v_.reset(); formFromPages_ = false; }

namespace {
using View = SystemApp::View;
const FKeyMenu* menuOf(const View& v) {
    switch (v.page) {
    case Page::Home: return &kHome;
    case Page::Display: return &kDisplay;
    case Page::Power: return v.row == 0 ? &kOff : &kLight;
    case Page::Message: return &kMessage;
    case Page::Menu: return &kMenuLanguage;
    case Page::Reset: return &kReset;
    case Page::Battery: return &kBattery;
    case Page::User: return &kUser;
    default: return &kNone;
    }
}
void go(Context& ctx, View& v, Page p) {
    v.page = p;
    v.row = 0;
    if (p == Page::Message) v.row = static_cast<int>(ctx.ws.system.message);
    if (p == Page::Menu) v.row = static_cast<int>(ctx.ws.system.menu);
    if (p == Page::Version) v.versions = sys::versionList(userFiles(ctx));
    v.shell.fkeys.set(menuOf(v));
}
void settingsChanged(Context& ctx) { ctx.markDirty(); ctx.services().applySettings(); }

// ---- RESET
// Vero: serve la seconda conferma, perche' si cancellano file della microSD.
bool askFiles(Context& ctx, View& v) {
    v.paths.clear();
    if (!sys::resetScope(v.op).files()) return false;
    checkCard(memoryCard(ctx).status());
    v.paths = sys::resetPaths(memoryCard(ctx), v.op);
    if (v.paths.empty()) return false;
    v.shell.confirm.open(trf("Cancellare i file della microSD? (%s cartelle)", std::to_string(v.paths.size())), ConfirmFiles);
    return true;
}
void finishReset(Context& ctx, View& v) {
    // La memoria principale per ultima, in un solo salvataggio del record: dopo un'interruzione
    // e' quella vecchia o quella nuova (12-5).
    if (exam::active() && sys::resetScope(v.op).main) { ctx.examRequest = Context::ExamRequest::Restart; return; }
    sys::resetWorkspace(ctx.ws, v.op);
    ctx.ws.apply();
    if (sys::resetScope(v.op).main) ctx.releaseRecord();      // A1
    ctx.markDirty();
    ctx.requestSave();
    ctx.services().start();
    v.notice = "Reset!";
    v.afterReset = true;
    v.runner.reset();
    v.remove.reset();
    go(ctx, v, Page::Reset);
}
void runReset(Context& ctx, View& v) {
    if (v.paths.empty()) { finishReset(ctx, v); return; }
    v.remove = std::make_unique<smem::RemoveTree>(memoryCard(ctx), v.paths);
    v.runner.reset();
    v.runner.start(*v.remove, step::Runner::Config{16, 25});
    v.page = Page::Work;
    v.shell.fkeys.set(&kNone);
}
void nextFirstRun(Context& ctx, View& v) {
    // Lingua, luminosita', risparmio energetico, batteria (12-6).
    const Page order[] = {Page::Message, Page::Display, Page::Power, Page::Battery};
    for (std::size_t i = 0; i < 4; ++i)
        if (v.page == order[i]) {
            if (i + 1 < 4) { go(ctx, v, order[i + 1]); return; }
            v.firstRun = false;
            ctx.ws.system.firstRun = false;
            ctx.markDirty();
            ctx.home();
            return;
        }
}
void beginEdit(Context& ctx, View& v, bool deleting) {
    const sys::State& s = ctx.ws.system;
    v.name.set(s.userName); v.organization.set(s.organization); v.password.clear();
    v.deleting = deleting; v.wrong = false;
    // Con dati gia' registrati prima la password (12-7).
    v.field = sys::userRegistered(s) && s.hasPassword ? View::Field::OldPassword : View::Field::Name;
    v.page = Page::UserEdit;
    v.shell.fkeys.set(&kNone);
    if (deleting && v.field == View::Field::Name) v.shell.confirm.open("Cancellare nome utente e societa'?", ConfirmUserDelete);
}
void userKey(Context& ctx, View& v, const KeyEvent& ev) {
    using Field = View::Field;
    LineEditor& e = v.field == Field::Name ? v.name : v.field == Field::Organization ? v.organization : v.password;
    if (ev.is(Key::Exit) || ev.is(Key::AC)) { go(ctx, v, Page::User); return; }
    if (!ev.is(Key::Exe) && !ev.is(Key::Down)) {
        if (!ev.is(Key::Char) || (ev.ch >= 0x20 && ev.ch < 0x7F)) (void)e.key(ev);
        return;
    }
    switch (v.field) {
    case Field::OldPassword:
        if (!ev.is(Key::Exe)) return;
        v.wrong = !sys::checkPassword(ctx.ws.system, v.password.text());
        v.password.clear();
        if (v.wrong) return;                                  // resta su Password
        v.field = Field::Name;
        if (v.deleting) v.shell.confirm.open("Cancellare nome utente e societa'?", ConfirmUserDelete);
        return;
    case Field::Name: v.field = Field::Organization; return;
    case Field::Organization: v.field = Field::Password; return;
    case Field::Password:
        if (!ev.is(Key::Exe)) return;
        v.shell.confirm.open("Registrare nome utente e societa'?", ConfirmUser);
        return;
    }
}
} // namespace

void SystemApp::enterPages(Context& ctx) {
    v_ = std::make_unique<View>();
    formFromPages_ = false;
    go(ctx, *v_, Page::Home);
    if (ctx.ws.system.firstRun) { v_->firstRun = true; go(ctx, *v_, Page::Message); }
}
bool SystemApp::tick(Context& ctx) {
    // OS Update: prima il salvataggio (Firmware, dopo questo giro), poi il riavvio in BOOTSEL.
    if (updatePending_ > 0 && --updatePending_ == 0) ctx.platform.rebootToUpdate();
#if FXAI_MODE_CAS
    if (!v_ && casTick()) return true;
#endif
    if (!v_ || v_->page != Page::Work) return false;
    View& v = *v_;
    if (v.runner.running()) v.runner.tick([&ctx] { return ctx.now(); });
    if (!v.runner.running()) {
        const files::Status st = v.remove->status();
        const bool broke = v.runner.state() == step::State::Break;
        if (broke || st != files::Status::Ok) {               // la memoria principale non e' stata toccata
            v.runner.reset(); v.remove.reset();
            go(ctx, v, Page::Reset);
            checkCard(st);
            return true;
        }
        finishReset(ctx, v);
    }
    return true;
}

void SystemApp::pagesKey(Context& ctx, const KeyEvent& ev) {
    View& v = *v_;
    if (!v.notice.empty()) {
        if (!(ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC))) return;
        v.notice.clear();
        if (v.afterReset) {
            v.afterReset = false;
            if (ctx.ws.system.firstRun) { v.firstRun = true; go(ctx, v, Page::Message); } else go(ctx, v, Page::Home);
        }
        return;
    }
    if (v.page == Page::Work) {
        if (ev.is(Key::AC)) { v.runner.interrupt(); (void)tick(ctx); }
        return;
    }
    if (v.shell.confirm.active()) {
        const int tag = v.shell.confirm.tag(), r = v.shell.confirm.key(ev);
        if (r < 0) return;
        v.shell.confirm.close();
        if (r == 0) { if (tag == ConfirmUser || tag == ConfirmUserDelete) go(ctx, v, Page::User); return; }
        sys::State& s = ctx.ws.system;
        switch (tag) {
        case ConfirmReset: if (!askFiles(ctx, v)) runReset(ctx, v); return;
        case ConfirmFiles: runReset(ctx, v); return;
        case ConfirmBattery: s.battery = 0; ctx.markDirty(); if (v.firstRun) nextFirstRun(ctx, v); else go(ctx, v, Page::Home); return;
        case ConfirmUser: {
            s.userName = v.name.text(); s.organization = v.organization.text();
            if (!v.password.empty()) {
                std::array<std::uint8_t, 16> salt{};
                ctx.platform.randomBytes(salt.data(), salt.size());
                sys::setPassword(s, v.password.text(), salt);
            }
            ctx.markDirty();
            go(ctx, v, Page::User);
            return;
        }
        case ConfirmUserDelete: sys::clearUser(s); ctx.markDirty(); go(ctx, v, Page::User); return;
        case ConfirmUpdate: ctx.markDirty(); ctx.requestSave(); updatePending_ = 2; return;
        default: return;
        }
    }
    if (v.page == Page::UserEdit) { userKey(ctx, v, ev); return; }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == FKeyBar::Handled) return;
    const bool exit = ev.is(Key::Exit);
    sys::State& s = ctx.ws.system;
    switch (v.page) {
    case Page::Home:
        switch (a) {
        case ActDisplay: go(ctx, v, Page::Display); return;
        case ActPower: go(ctx, v, Page::Power); return;
        case ActLanguage: go(ctx, v, Page::Message); return;
        case ActVersion: go(ctx, v, Page::Version); return;
        case ActReset: go(ctx, v, Page::Reset); return;
        case ActBattery: go(ctx, v, Page::Battery); return;
        case ActUser:
            if (exam::active()) throw MathError("Examination: nome utente non disponibile durante l'esame");
            go(ctx, v, Page::User);
            return;
        case ActSetup: case ActInfo: case ActDiag:
            v_.reset();
            enterForm(ctx);
            formFromPages_ = true;
            if (a == ActInfo) info_ = true;
            if (a == ActDiag) runDiagnostics(ctx);
            return;
        case ActUpdate:
            if (exam::active()) throw MathError("Examination: OS Update non disponibile durante l'esame");
            v.shell.confirm.open("Riavviare per copiare un nuovo UF2?", ConfirmUpdate);
            return;
        default: if (exit) ctx.home(); return;
        }
    case Page::Display: {
        Settings& st = ctx.ws.settings;
        if (ev.is(Key::Up) || ev.is(Key::Down)) v.row ^= 1;
        else if (ev.is(Key::Left) || ev.is(Key::Right)) {
            const int d = ev.is(Key::Right) ? 1 : -1;         // → piu' chiaro, ← piu' scuro (12-1)
            if (v.row == 0) st.lcdBacklight = sys::adjustBrightness(st.lcdBacklight, d); else st.kbdBacklight = sys::adjustKeyboard(st.kbdBacklight, d);
        } else if (a == ActInitial) { if (v.row == 0) st.lcdBacklight = sys::InitialBrightness; else st.kbdBacklight = sys::InitialKeyboardLight; }
        else break;
        ctx.platform.setBacklight(st.lcdBacklight, st.kbdBacklight);
        ctx.markDirty();
        return;
    }
    case Page::Power:
        if (ev.is(Key::Up) || ev.is(Key::Down)) { v.row ^= 1; v.shell.fkeys.set(menuOf(v)); return; }
        if (a >= ActChoice1) {
            const int k = a >= 100 ? 3 : a - ActChoice1;
            (v.row == 0 ? s.autoOff : s.backlight) = static_cast<std::uint8_t>(k);
            settingsChanged(ctx);
            return;
        }
        break;
    case Page::Message: case Page::Menu:
        if (ev.is(Key::Up) || ev.is(Key::Down)) { v.row = (v.row + 1) % sys::LanguageCount; return; }
        if (a == ActMenu) { go(ctx, v, Page::Menu); return; }
        if (a == ActMessage) { go(ctx, v, Page::Message); return; }
        if (a == ActSelect) {
            const auto l = static_cast<sys::Language>(v.row);
            (v.page == Page::Message ? s.message : s.menu) = l;
            settingsChanged(ctx);
            // La finestra e' nella lingua scelta (12-3).
            v.notice = v.page == Page::Message ? tr("I messaggi sono in italiano.") : trm("I menu sono in italiano.");
            return;
        }
        break;
    case Page::Version: {
        const int n = static_cast<int>(v.versions.size());
        if (ev.is(Key::Up)) { v.row = std::max(0, v.row - 1); return; }
        if (ev.is(Key::Down)) { v.row = std::min(n - 1, v.row + 1); return; }
        break;
    }
    case Page::Reset:
        if (a >= ActReset0) {
            v.op = static_cast<sys::ResetOp>(a - ActReset0);
            if (exam::active() && v.op != sys::ResetOp::Setup && v.op != sys::ResetOp::Main) throw MathError("Examination: durante l'esame solo RESET SETUP e MAIN");
            v.shell.confirm.open(resetLoss(v.op), ConfirmReset);
            return;
        }
        break;
    case Page::Battery:
        if (a == ActSelect) { v.shell.confirm.open("Usare le batterie 18650 agli ioni di litio?", ConfirmBattery); return; }
        break;
    case Page::User:
        if (a == ActEdit || a == ActDelete) {
            if (a == ActDelete && !sys::userRegistered(s)) return;
            beginEdit(ctx, v, a == ActDelete);
            return;
        }
        break;
    default: break;
    }
    if (exit) { if (v.firstRun) nextFirstRun(ctx, v); else go(ctx, v, Page::Home); }
}

std::string SystemApp::screenName() const {
    if (!v_) return info_ ? "info" : diag_ ? "diag" : "form";
    static const char* const n[] = {"home", "display", "power", "message", "menu", "version", "reset", "battery", "user", "useredit", "work"};
    return n[static_cast<std::size_t>(v_->page)];
}
namespace {
// Testo piccolo a capo: le due lingue hanno lunghezze diverse.
void smallText(gfx::Canvas& c, int x, int y, const char* text, std::uint16_t color) {
    std::string lines[3];
    const std::size_t n = ui::wrapText(text, 48, lines, 3);
    for (std::size_t i = 0; i < n; ++i) ui::text(c, x, y + static_cast<int>(i) * 13, lines[i].c_str(), color, font::Face::Small);
}
std::vector<std::string> pageLines(const Context& ctx, const View& v) {
    const sys::State& s = ctx.ws.system;
    std::vector<std::string> out;
    switch (v.page) {
    case Page::Home:
        return {"F1: Display Settings", "F2: Power Properties", "F3: Language", "F4: Version", "F5: Reset", "\xE2\x96\xB6 F1: Battery Settings", "\xE2\x96\xB6 F2: User Name",
                "\xE2\x96\xB6 F3: SET UP, Wi-Fi, AI", "\xE2\x96\xB6 F4: Info", "\xE2\x96\xB6 F5: OS Update", "\xE2\x96\xB6\xE2\x96\xB6 F1: Diagnostics"};
    case Page::Power:
        return {std::string("Auto Power Off     :") + power::autoOffName(s.autoOff), std::string("Backlight Duration :") + power::backlightName(s.backlight)};
    case Page::Message: case Page::Menu:
        for (int i = 0; i < sys::LanguageCount; ++i) out.emplace_back(lang::languageName(static_cast<sys::Language>(i)));
        return out;
    case Page::Version: for (const auto& [n, t] : v.versions) out.push_back(n + "  " + t); return out;
    case Page::Reset:
        for (int i = 0; i < sys::ResetOps; ++i) out.push_back((i < 5 ? "F" + std::to_string(i + 1) : "\xE2\x96\xB6 F" + std::to_string(i - 4)) + ": " + trm(resetLoss(static_cast<sys::ResetOp>(i))));
        return out;
    case Page::Battery: return {trm("18650 agli ioni di litio")};
    case Page::User:
        return {"User Name    : " + s.userName, "Organization : " + s.organization, std::string("Password     : ") + trm(s.hasPassword ? "registrata" : "nessuna")};
    default: return out;
    }
}
} // namespace
SystemApp::Probe SystemApp::probe(Context& ctx) const {
    Probe p;
    if (!v_) return p;
    p.lines = pageLines(ctx, *v_);
    p.selected = v_->row;
    p.notice = v_->notice;
    p.page = v_->shell.fkeys.page();
    if (v_->shell.confirm.active()) p.confirm = v_->shell.confirm.text();
    return p;
}

void SystemApp::drawPages(Context& ctx, gfx::Canvas& c) {
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "SYSTEM");
    const int top = ui::ContentTop + 1;
    static const char* const titles[] = {"System Manager", "Display Settings", "Power Properties", "Message Language", "Menu Language", "Version", "Reset", "Battery Settings", "User Name", "User Name", "Reset"};
    drawModeHeader(c, titles[static_cast<std::size_t>(v.page)]);
    const auto lines = pageLines(ctx, v);
    switch (v.page) {
    case Page::Home: {
        const std::size_t page = v.shell.fkeys.page();
        for (std::size_t i = 0; i < lines.size(); ++i) ui::text(c, 14, top + 28 + static_cast<int>(i) * 21, lines[i].c_str(), (i < 5 ? 0u : i < 10 ? 1u : 2u) == page ? Ink : Muted);
        break;
    }
    case Page::Display: {
        const Settings& s = ctx.ws.settings;
        for (int i = 0; i < 2; ++i) {
            const int y = top + 50 + i * 80, step = i == 0 ? sys::brightnessStep(s.lcdBacklight) + 1 : sys::keyboardStep(s.kbdBacklight);
            const bool sel = v.row == i;
            ui::text(c, 20, y, trm(i == 0 ? "Luce dello schermo" : "Luce della tastiera"), sel ? Accent : Ink);
            c.rect(20, y + 22, 258, 14, sel ? Accent : Faint, false);
            for (int k = 0; k < step; ++k) c.rect(22 + k * 16, y + 24, 14, 10, sel ? Accent : Muted, true);
            ui::text(c, 284, y + 21, std::to_string(step).c_str(), Ink);
        }
        ui::text(c, 20, ui::ContentBottom - 34, tr("◀ più scuro   ▶ più chiaro   ▲▼ riga"), Muted, font::Face::Small);
        break;
    }
    case Page::Work: drawProgress(c, tr("Cancellazione..."), "", v.runner.percent()); break;
    case Page::Version: {
        const int visible = 13, first = std::clamp(v.row - visible / 2, 0, std::max(0, static_cast<int>(lines.size()) - visible));
        for (int i = 0; i < visible && first + i < static_cast<int>(lines.size()); ++i) {
            const auto& [n, t] = v.versions[static_cast<std::size_t>(first + i)];
            ui::listRow(c, top + 24 + i * 18, 18, n.c_str(), t.c_str(), first + i == v.row);
        }
        ui::scrollBar(c, ui::ScreenW - 4, top + 24, visible * 18, static_cast<int>(lines.size()), visible, first);
        break;
    }
    case Page::Reset:
        for (std::size_t i = 0; i < lines.size(); ++i) ui::textFit(c, 8, top + 28 + static_cast<int>(i) * 22, lines[i], ui::ScreenW - 14, Ink, font::Face::Small);
        ui::text(c, 8, ui::ContentBottom - 34, tr("I file si cancellano solo dentro PICOCALC"), Muted, font::Face::Small);
        break;
    case Page::UserEdit: {
        const LineEditor* edit[] = {&v.name, &v.organization, &v.password};
        const char* const label[] = {"User Name", "Organization", "Password"};
        const int active = v.field == View::Field::Name ? 0 : v.field == View::Field::Organization ? 1 : 2;
        for (int i = 0; i < 3; ++i) {
            const int y = top + 34 + i * 46;
            ui::text(c, 12, y, label[i], i == active ? Accent : Ink);
            c.rect(12, y + 18, ui::ScreenW - 24, 20, i == active ? Accent : Faint, false);
            edit[i]->draw(c, 18, y + 20, ui::ScreenW - 36, Ink, i == active, i == 2);
        }
        const char* hint = v.wrong ? "Password errata" : v.field == View::Field::OldPassword ? "Password registrata, poi EXE" : "Nome e societa' fino a 19 caratteri, password fino a 8";
        smallText(c, 12, top + 180, tr(hint), v.wrong ? Error : Muted);
        break;
    }
    default:
        for (std::size_t i = 0; i < lines.size(); ++i) ui::listRow(c, top + 30 + static_cast<int>(i) * 24, 24, lines[i].c_str(), nullptr, static_cast<int>(i) == v.row && v.page != Page::User);
        if (v.page == Page::Battery) {
            const int b = ctx.platform.batteryPercent();
            const std::string text = b < 0 ? std::string(trm("Carica: non disponibile (USB)")) : std::string(trm("Carica: ")) + std::to_string(b) + "%" + (ctx.platform.charging() ? trm(", in carica") : "");
            ui::text(c, 14, top + 80, text.c_str(), Ink);
            smallText(c, 14, top + 110, tr("Con altre batterie la ricarica della PicoCalc e' pericolosa"), Muted);
        }
        if (v.page == Page::Power) ui::text(c, 14, top + 100, tr("▲▼ riga, F1...F4 valore"), Muted, font::Face::Small);
        break;
    }
    if (v.firstRun) ui::text(c, 8, ui::ContentBottom - 16, tr("Prima configurazione: EXIT passa alla schermata seguente"), Accent, font::Face::Small);
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    if (!v.notice.empty()) drawNotice(c, v.notice);
}
} // namespace fx::app
