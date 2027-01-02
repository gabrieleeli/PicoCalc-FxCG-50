#include "app.hpp"
#include <cstring>
#include "expression.hpp"
#if FXAI_SERVICE_OLDFLASH
#include "rooted_fs.hpp"
#endif
#if FXAI_SERVICE_MEMSYS
#include "exam_mode.hpp"
#include "plus_services.hpp"
#include "ui_language.hpp"
#endif
#include <cstdio>
#include <exception>
#include <new>

namespace fx::app {
namespace {
const char* angleName(AngleMode a) { return a == AngleMode::Degrees ? "Deg" : a == AngleMode::Radians ? "Rad" : "Gra"; }
const char* complexName(ComplexMode m) { return m == ComplexMode::Real ? "Real" : m == ComplexMode::Rectangular ? "a+bi" : "r\xE2\x88\xA0\xCE\xB8"; }
} // namespace

void Context::open(AppId id) { manager_.open(id); }
#if FXAI_BOARD_PICO_PLUS_2W
// v1.23.0: radice dei file della cartella dei conflitti (eActivity).
void Context::setFileRoot(const std::string& root) {
    if (root == fileRoot_) return;
    fileRoot_ = root;
    rooted_.reset();
    rootedBase_ = nullptr;
}
bool Context::fileRootActive() const noexcept {
    if (fileRoot_.empty()) return false;
    return manager_.activeId_ == AppId::EActivity || (strip_.active && strip_.owner == AppId::EActivity);
}
files::FileSystem* Context::rootedFiles(files::FileSystem& sd) {
#if FXAI_SERVICE_OLDFLASH
    if (!rooted_ || rootedBase_ != &sd) { rooted_ = oldflash::makeRooted(sd, fileRoot_); rootedBase_ = &sd; }
    return rooted_.get();
#else
    return &sd;
#endif
}
#endif
#if FXAI_SERVICE_MEMSYS
PlusServices& Context::services() noexcept { return manager_.services(); }
AppManager::~AppManager() = default;
#endif
const gfx::Canvas* Context::screen() const noexcept { return manager_.canvas_; }
void Context::home() {
    // v1.16.0: dalla modalita' di una striscia si torna all'eActivity.
    if (strip_.active && manager_.activeId_ != strip_.owner) { manager_.open(strip_.owner); return; }
    manager_.home();
}
void Context::beginStrip(AppId owner, AppId target, std::uint8_t entry) {
    strip_ = StripSession{true, owner, target, entry, false};
    try {
        manager_.open(target);
    } catch (...) {
        strip_ = StripSession{};
        throw;
    }
}
#if FXAI_MODE_CAS
void Context::openCas(const std::string& input, bool run) {
    if (strip_.active) { toast("CAS: non da una striscia di eActivity"); return; }
    // Si apre quando la modalita' ha finito con il tasto: leave() libera la sua schermata.
    casRequest = CasRequest{input, run, manager_.activeId_, true};
}
void Context::openPendingCas() {
    if (!casRequest.pending) return;
    casRequest.pending = false;
    try { manager_.open(AppId::Cas); } catch (...) { casRequest = CasRequest{}; throw; }
    casRequest = CasRequest{};                                       // presa in enter(), o rifiutata (Examination)
}
void Context::returnTo(AppId id) {
    resuming_ = true;
    try { manager_.open(id); } catch (...) { resuming_ = false; throw; }
    resuming_ = false;
}
#endif
void Context::leaveSetup() {
    const AppId back = manager_.setupReturn_;
    manager_.setupReturn_ = AppId::MainMenu;
    if (back == AppId::MainMenu || back == AppId::System) { manager_.home(); return; }
    resuming_ = true;
    try { manager_.open(back); } catch (...) { resuming_ = false; throw; }
    resuming_ = false;
}
namespace {
// Copies into the capacity already reserved: never allocates (the text is cut).
void assignReserved(std::string& dst, const char* s, std::size_t n) noexcept {
    if (n > dst.capacity()) n = dst.capacity();
    dst.assign(s, n);
}
constexpr std::size_t ToastCapacity = 160, TitleCapacity = 48, DetailCapacity = 200;
} // namespace

void Context::toast(const std::string& message, std::uint32_t durationMs) { toast(message.c_str(), durationMs); }
void Context::toast(const char* message, std::uint32_t durationMs) {
    if (toast_.capacity() < ToastCapacity) toast_.reserve(ToastCapacity);   // first use (normal conditions)
#if FXAI_SERVICE_MEMSYS
    message = lang::tr(message);
#endif
    assignReserved(toast_, message ? message : "", message ? std::strlen(message) : 0);
    toastUntil_ = platform.millis() + durationMs;
}
const char* mathInputName() noexcept {
#if FXAI_SERVICE_MEMSYS
    if (exam::mathMix()) return "M/M";
#endif
    return "Math";
}
ui::StatusInfo Context::status(const char* title) const {
    ui::StatusInfo s;
    s.title = title;
    s.angle = angleName(ws.settings.angle);
    s.display = displayModeName(ws.settings.display);
    s.complex = complexName(ws.settings.complex);
    s.fraction = ws.settings.mixedFractions ? "ab/c" : "d/c";
    s.input = ws.settings.inputMode == Settings::InputMode::Line ? "Line" : mathInputName();
    s.battery = platform.batteryPercent();
    s.charging = platform.charging();
    s.shift = shift_;
    // barra azzurra (manuale 10-20) anche nelle schermate aperte dalla modalita' della striscia
    s.strip = strip_.active && manager_.activeId_ != strip_.owner;
#if FXAI_SERVICE_MEMSYS
    s.exam = exam::active();
#endif
    return s;
}
void Context::drawStatus(gfx::Canvas& c, const char* title) const { ui::statusBar(c, status(title)); }

AppManager::AppManager(Workspace& ws, Platform& platform) : ctx_(ws, platform, *this) {
    // Reserved up front so that an out-of-memory error can always be shown.
    errorTitle_.reserve(TitleCapacity);
    errorDetail_.reserve(DetailCapacity);
    ctx_.toast_.reserve(ToastCapacity);
#if FXAI_SERVICE_MEMSYS
    services_ = std::make_unique<PlusServices>(ctx_, *this);
#endif
    // PxlTest( (v1.12.0): GRAPH disegna la sua schermata nel framebuffer, come
    // la VRAM della fx-CG50, e il pixel si legge da li'; la modalita' attiva
    // ridisegna subito dopo.
    ws.pixelProbe = [this](int row, int column) {
        App* graph = find(AppId::Graph);
        if (!graph || !canvas_) return 0;
        const int v = graph->probePixel(ctx_, *canvas_, row, column);
        fullRedraw_ = true;
        return v > 0 ? 1 : 0;
    };
}

void AppManager::add(App& a) {
    const auto i = static_cast<std::size_t>(a.id());
    if (i < AppCount) apps_[i] = &a;
}
App* AppManager::find(AppId id) const noexcept {
    const auto i = static_cast<std::size_t>(id);
    return i < AppCount ? apps_[i] : nullptr;
}
void AppManager::switchTo(App* next, AppId id) {
    if (active_) {
        try { active_->leave(ctx_); } catch (...) {}
    }
    active_ = next; activeId_ = id; fullRedraw_ = true;
    ctx_.shift_ = false;
    if (id != AppId::System) setupReturn_ = AppId::MainMenu;   // il ritorno vale solo per il SET UP appena aperto
    if (active_) {
        try { active_->enter(ctx_); }
        catch (const std::bad_alloc&) {
            // v1.36.0 (R-35): una modalita' aperta a meta' si fermava al primo tasto: si torna al menu.
            try { active_->leave(ctx_); } catch (...) {}
            active_ = launcher_; activeId_ = AppId::MainMenu; setupReturn_ = AppId::MainMenu;
            if (active_ && next != launcher_) { try { active_->enter(ctx_); } catch (...) {} }
            showError("Memory ERROR: memoria insufficiente");
        }
        catch (const std::exception& e) { showError(e.what()); }
    }
}
void AppManager::start() {
    ctx_.ws.apply();
    switchTo(launcher_, AppId::MainMenu);
#if FXAI_SERVICE_MEMSYS
    services_->start();
#endif
}
void AppManager::home() { switchTo(launcher_, AppId::MainMenu); }
void AppManager::open(AppId id) {
    if (id == AppId::MainMenu) { home(); return; }
#if FXAI_SERVICE_MEMSYS
    // Examination: un solo punto decide che cosa si apre (Q22).
    if (exam::active() && !exam::allowed(id)) { showError(exam::blockedReason(id)); return; }
#endif
    if (App* a = find(id)) { switchTo(a, id); return; }
    requested_ = id;
    switchTo(unavailable_, id);
}
void AppManager::showError(const std::string& what) { showError(what.c_str()); }
void AppManager::showError(const char* what) {
    // Split "Math ERROR: detail" into the fx-CG50 title and a detail line.
    if (!what) what = "";
    const char* colon = std::strchr(what, ':');
    const char* error = std::strstr(what, "ERROR");
    // Titoli della fx-CG50 senza la parola ERROR (Appendice α, tabella degli errori α-2, α-3).
    static const char* const kTitles[] = {"Can't Solve!", "Time Out", "No Variable", "Underflow", "No Solution", "Infinitely Many Solutions",
                                          "Complex Number In List", "Complex Number In Matrix", "Complex Number In Data",
                                          // v1.14.0 (3D Graph, Appendice α-12)
                                          "Invalid Setting", "Out of Domain", "INTSECT requires", "RELATION requires",
                                          // v1.16.0 (eActivity, Appendice α-6; Break del ricalcolo)
#if FXAI_MODE_SPREADSHEET
                                          "Invalid Data Size",      // v1.29.0 (CSV › LOAD di Spreadsheet, 9-4)
#endif
#if FXAI_SERVICE_MEMSYS
                                          // v1.31.0 (Memory, System e Link: 11-9, 11-10, Appendice α-7…α-9)
                                          "Memory Full", "Storage Memory Full", "Too Much Data", "Invalid Type", "No Data", "Invalid Data Number", "Examination", "Low Battery",
#endif
                                          "Not Found", "No MEMO", "Invalid Name", "Break"};
    bool known = false;
    if (colon) for (const char* t : kTitles) known = known || (std::strncmp(what, t, std::strlen(t)) == 0 && what + std::strlen(t) == colon);
    if (colon && ((error && error < colon) || known)) {
        assignReserved(errorTitle_, what, static_cast<std::size_t>(colon - what));
        const char* d = colon + 1;
        while (*d == ' ') ++d;
#if FXAI_SERVICE_MEMSYS
        d = lang::tr(d);
#endif
        assignReserved(errorDetail_, d, std::strlen(d));
    } else {
        assignReserved(errorTitle_, "ERROR", 5);
        assignReserved(errorDetail_, what, std::strlen(what));
    }
}
void AppManager::key(const KeyEvent& ev) {
    // v1.36.0 (R-35): anche cio' che sta attorno alla modalita' (finestre, cattura dello schermo) puo'
    // finire la memoria: l'eccezione non deve uscire da qui.
    try { keyEvent(ev); }
    catch (const std::bad_alloc&) { showError("Memory ERROR: memoria insufficiente"); }
    catch (const std::exception& e) { showError(e.what()); }
}
void AppManager::keyEvent(const KeyEvent& ev) {
    if (ev.none()) return;
#if FXAI_SERVICE_MEMSYS
    if (services_->wakeKey()) return;                                    // il tasto che risveglia non fa altro
#endif
    if (!errorTitle_.empty()) {   // any key closes the error box (EXIT on the CG50)
        errorTitle_.clear(); errorDetail_.clear();
        return;
    }
#if FXAI_SERVICE_MEMSYS
    if (services_->key(ev)) return;                                      // finestre sopra la modalita'
#endif
    // v1.16.0: dalla modalita' di una striscia MENU, SHIFT ' e SHIFT , tornano all'eActivity.
    // (anche da una modalita' aperta da quella della striscia, es. Graph da Table)
    const bool inStripApp = ctx_.strip_.active && activeId_ != ctx_.strip_.owner;
    if (inStripApp && ctx_.shift_ && ev.key == Key::Char && (ev.ch == '\'' || ev.ch == ',')) {
        ctx_.shift_ = false;
        ctx_.strip_.switchRequested = ev.ch == ',';
        open(ctx_.strip_.owner);
        return;
    }
    if (ev.is(Key::Menu) || (ev.is(Key::Exit) && ev.longPress)) {
        if (inStripApp) { open(ctx_.strip_.owner); return; }
        home();
        return;
    }
    if (ev.is(Key::Shift)) { ctx_.shift_ = !ctx_.shift_; return; }
#if FXAI_SERVICE_MEMSYS
    if (ctx_.shift_ && ev.isChar('7') && !ev.ctrl && !ev.alt && !(active_ && active_->ownsCapture(ctx_))) {
        ctx_.shift_ = false;
        services_->capture();
        return;
    }
#endif
    if (ev.is(Key::Setup) && activeId_ != AppId::System && !(active_ && active_->ownsSetup())) {
        const AppId from = activeId_;
#if FXAI_SERVICE_MEMSYS
        ctx_.setupEntry_ = true;
#endif
        open(AppId::System);
#if FXAI_SERVICE_MEMSYS
        ctx_.setupEntry_ = false;
#endif
        setupReturn_ = from;
        return;
    }
    if (!active_) return;
    const bool shiftBefore = ctx_.shift_;
    try {
        active_->key(ctx_, ev);
#if FXAI_MODE_CAS
        ctx_.openPendingCas();
#endif
    } catch (const std::bad_alloc&) {
        showError("Memory ERROR: memoria insufficiente");
    } catch (const SyntaxError& e) {
        // v1.36.0 (R-31): il titolo della fx-CG50 anche quando il messaggio dice solo il motivo.
        showError(e.what());
        if (errorTitle_ == "ERROR") assignReserved(errorTitle_, "Syntax ERROR", 12);
    } catch (const std::exception& e) {
        showError(e.what());
    }
#if FXAI_MODE_CAS
    ctx_.casRequest.pending = false;                                     // un errore dopo la richiesta: non si apre piu' tardi
#endif
    if (shiftBefore) ctx_.shift_ = false;   // SHIFT is one-shot, like the CG50
}
bool AppManager::tick() {
    bool redraw = false;
    if (active_) {
        try {
#if FXAI_MODE_CAS
            if (ctx_.casRequest.pending) { ctx_.openPendingCas(); redraw = true; }
            else
#endif
            redraw = active_->tick(ctx_);
        } catch (const std::bad_alloc&) {
            showError("Memory ERROR: memoria insufficiente"); redraw = true;
        } catch (const std::exception& e) {
            showError(e.what()); redraw = true;
        }
    }
#if FXAI_SERVICE_MEMSYS
    try { redraw = services_->tick(redraw) || redraw; }
    catch (const std::bad_alloc&) { showError("Memory ERROR: memoria insufficiente"); redraw = true; }
    catch (const std::exception& e) { showError(e.what()); redraw = true; }
#endif
    if (!ctx_.toast_.empty() && static_cast<std::int32_t>(ctx_.platform.millis() - ctx_.toastUntil_) >= 0) {
        ctx_.toast_.clear(); redraw = true;
    }
    return redraw;
}
void AppManager::draw(gfx::Canvas& c) {
    canvas_ = &c;
    c.resetClip();
    if (active_) {
        try { active_->draw(ctx_, c); }
        catch (const std::bad_alloc&) { ui::clear(c); ui::errorBox(c, "Memory ERROR", "memoria insufficiente"); }
        catch (const std::exception& e) { ui::clear(c); ui::errorBox(c, "ERROR", e.what()); }
    }
    c.resetClip();
#if FXAI_SERVICE_MEMSYS
    try { services_->draw(c); } catch (const std::exception&) {}         // resta la schermata senza la finestra
#endif
    if (!ctx_.toast_.empty()) ui::toast(c, ctx_.toast_.c_str());
    if (!errorTitle_.empty()) ui::errorBox(c, errorTitle_.c_str(), errorDetail_.c_str());   // allocation-free
}
} // namespace fx::app
