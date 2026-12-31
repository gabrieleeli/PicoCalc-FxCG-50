// Servizi sopra le modalita' (v1.31.0): vedi plus_services.hpp.
#include "plus_services.hpp"
#include "app_widgets.hpp"
#include "board_config.hpp"
#include "file_store.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cstdio>

#ifndef FXAI_VERSION_STRING
#define FXAI_VERSION_STRING "dev"
#endif

namespace fx::app {
using namespace ui::theme;
using lang::tr;

std::string captureName(int n, link::Capture format) {
    char name[32];
    std::snprintf(name, sizeof name, "CAPT%02d%s", n, format == link::Capture::Bmp ? files::BmpExtension : files::PictExtension);
    return name;
}
void writeCaptureFile(Context& ctx, const pict::Image& image, int n) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: archivio non disponibile");
    const link::Capture format = ctx.ws.link.capture;
    files::Status st = fs->makeDirs(files::CaptureFolder);
    const std::string path = files::join(files::CaptureFolder, captureName(n, format));
    if (st == files::Status::Ok) {
        if (format == link::Capture::Bmp) st = files::writeAtomic(*fs, path, [&](files::Writer& w) { return pict::writeBmp(image, w); });
        else { const auto data = pict::serialize(image); st = files::writeAtomic(*fs, path, data.data(), data.size()); }
    }
    if (st != files::Status::Ok) throw MathError(std::string("Storage ERROR: ") + files::statusMessage(st));
}
void drawNotice(gfx::Canvas& c, const std::string& text) {
    std::string lines[6];
    const std::size_t n = ui::wrapText(text, 32, lines, 6);
    const int h = 44 + static_cast<int>(n) * 18;
    const gfx::Rect r{24, (ui::ScreenH - h) / 2 - 10, ui::ScreenW - 48, h};
    ui::panel(c, r, Bg, Ink);
    for (std::size_t i = 0; i < n; ++i) ui::textCenter(c, ui::ScreenW / 2, r.y + 10 + static_cast<int>(i) * 18, lines[i].c_str(), Ink);
    ui::textCenter(c, ui::ScreenW / 2, r.y + h - 24, "Press:[EXIT]", Muted);
}

PlusServices::PlusServices(Context& ctx, AppManager& manager) : ctx_(ctx), manager_(manager) {}
PlusServices::~PlusServices() = default;

link::Hello PlusServices::hello() const {
    link::Hello h;
    h.board = board::config::kBoardName;
    h.firmware = FXAI_VERSION_STRING;
    return h;
}
void PlusServices::start() {
    window_ = Window::None;
    work_ = busy_ = false;
    if (exam::active()) stopScreenServer();                    // v1.36.0 (R-33): ScreenRecv aperto prima dell'esame mandava ancora lo schermo
    applySettings();
    act(power_.wake(ctx_.now()));
    lights();
}
void PlusServices::applySettings() {
    const sys::State& s = ctx_.ws.system;
    lang::set(s.message, s.menu);
    // Durante Examination lo spegnimento e' sempre dopo circa 60 minuti (β-2) e la luce scende dopo 30 secondi (β-1).
    power_.configure(exam::active() ? 30'000u : power::backlightMs(s.backlight), exam::active() ? exam::AutoOffMs : power::autoOffMs(s.autoOff));
}
constexpr std::uint8_t DimLevel = 16;                          // il gradino piu' basso che si legge ancora
void PlusServices::lights() {
    const Settings& s = ctx_.ws.settings;
    if (power_.state() == power::State::Lit) ctx_.platform.setBacklight(s.lcdBacklight, s.kbdBacklight);
    else if (exam::active() && power_.state() == power::State::Dark) ctx_.platform.setBacklight(std::min<std::uint8_t>(s.lcdBacklight, DimLevel), 0);   // β-1: la luce si abbassa, non si spegne
    else ctx_.platform.setBacklight(0, 0);
}
void PlusServices::act(power::Action a) {
    switch (a) {
    case power::Action::None: return;
    case power::Action::Rest: {
        ctx_.requestSave();                                   // Firmware salva al prossimo giro
        ctx_.platform.setPanel(false);
        lights();
        if (power::offPath(ctx_.ws.link.wakeup, ctx_.platform.canPowerOff(), exam::active()) == power::OffPath::PowerOff) ctx_.platform.powerOff();
        return;
    }
    case power::Action::Wake:
        ctx_.platform.setPanel(true);
        lights();
        // Dopo 12 ore Examination finisce al primo risveglio (β-3).
        if (exam::active() && ctx_.examClock.expired()) { ctx_.examReason = exam::ExitReason::TwelveHours; ctx_.examRequest = Context::ExamRequest::Exit; }
        return;
    case power::Action::LightOn: case power::Action::LightOff: lights(); return;
    }
}
bool PlusServices::wakeKey() {
    const power::Action a = power_.key(ctx_.now());
    act(a);
    return a == power::Action::Wake;
}

// ---------------------------------------------------------------- finestre
void PlusServices::notice(const std::string& text) { notice_ = lang::trText(text); window_ = Window::Notice; }
void PlusServices::openConnectionDialog() { window_ = Window::Connection; }
void PlusServices::capture() {
    shot_ = pict::Image{};
    const gfx::Canvas* screen = ctx_.screen();
    if (!screen || !pict::encode(screen->pixels(), screen->width(), screen->width(), screen->height(), shot_)) {
        shot_ = pict::Image{};
        ctx_.toast("Memory ERROR: schermata non catturabile");
        return;
    }
    number_.clear();
    window_ = Window::Capture;
}
void PlusServices::saveCapture(int n) {
    writeCaptureFile(ctx_, shot_, n);
    shot_ = pict::Image{};
    window_ = Window::None;
    ctx_.toast(lang::trf("Capture %s salvata", std::to_string(n)));
}
bool PlusServices::key(const KeyEvent& ev) {
    if (window_ == Window::None) {
        // ALPHA (−) durante Examination: il tempo trascorso (β-2). ALPHA e' Alt, come per le variabili.
        if (exam::active() && ev.alt && ev.isChar('-')) { window_ = Window::ExamTime; return true; }
        return false;
    }
    if (ev.is(Key::Menu)) { window_ = Window::None; shot_ = pict::Image{}; return false; }
    switch (window_) {
    case Window::Notice: case Window::ExamTime:
        if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) window_ = Window::None;
        return true;
    case Window::Capture:
        if (ev.is(Key::Exit) || ev.is(Key::AC)) { window_ = Window::None; shot_ = pict::Image{}; return true; }
        if (ev.is(Key::Exe)) {
            const std::string t = number_.text();
            const int n = t.empty() ? 0 : std::stoi(t);
            if (n < 1 || n > 20) { manager_.showError("Argument ERROR: Capture da 1 a 20"); return true; }
            try { saveCapture(n); } catch (const std::exception& e) { window_ = Window::None; shot_ = pict::Image{}; manager_.showError(e.what()); }
            return true;
        }
        if (!ev.is(Key::Char) || (ev.ch >= '0' && ev.ch <= '9')) (void)number_.key(ev);
        return true;
    case Window::Connection:
        if (ev.is(Key::Exit) || ev.is(Key::AC)) window_ = Window::None;
        else if (ev.is(Key::F1)) {
            window_ = Window::None;
            ctx_.linkRequest = Context::LinkRequest::UsbFlash;
            manager_.open(AppId::Link);
        } else if (ev.is(Key::F2) && !exam::active()) {
            window_ = Window::None;
            link::Port* port = ctx_.platform.serialPort();
            if (!port) { manager_.showError(link::errorText("USB Connect ERROR")); return true; }
            link::Environment env;
            env.screenOnly = true;
            env.self = hello();
            env.screen = [this]() -> const std::uint16_t* { const gfx::Canvas* c = ctx_.screen(); return c && c->width() == ui::ScreenW && c->height() == ui::ScreenH ? c->pixels() : nullptr; };
            screen_ = std::make_unique<link::Responder>(*port, [this] { return ctx_.now(); }, std::move(env));
            ctx_.toast("ScreenRecv: schermo inviato al computer", 2500);
        }
        return true;
    default: return false;
    }
}
void PlusServices::stopScreenServer() { screen_.reset(); }

// ---------------------------------------------------------------- tempo
bool PlusServices::tick(bool appRedraw) {
    const std::uint32_t now = ctx_.now();
    bool redraw = false;
    // «Occupato»: la modalita' lavora da sola (calcolo a passi, programma, animazione, rete,
    // trasferimento) quando ridisegna senza tasti a meno di 300 ms una volta dall'altra; un
    // cursore o una figura che lampeggia va piu' piano.
    if (appRedraw) { work_ = now - lastWork_ < 300 && now != lastWork_; lastWork_ = now; }
    else if (now - lastWork_ >= 1000) work_ = false;
    busy_ = work_;
    act(power_.tick(now, busy_));
    if (screen_) {
        step::Budget budget(16, 0, nullptr);
        (void)screen_->step(budget);
        if (screen_->status() != link::Status::Running) screen_.reset();
    }
#if FXAI_MODE_LINK
    // Un computer o un'altra PicoCalc si collega.
    const bool usb = ctx_.platform.usbConfigured();
    const bool dialog = watch_.update(usb, busy_ || ctx_.linkRequest != Context::LinkRequest::None || manager_.activeId() == AppId::Link, now);
    if (usb && !usbWas_ && resting()) {
        const link::WakeAction w = link::wakeAction(ctx_.ws.link.wakeup, ctx_.ws.link.cable);
        if (w != link::WakeAction::None) {
            act(power_.wake(now));
            redraw = true;
            if (w == link::WakeAction::ConnectionDialog) openConnectionDialog();
            else { ctx_.linkRequest = Context::LinkRequest::Receive; manager_.open(AppId::Link); }
        }
    } else if (dialog && !resting() && window_ == Window::None && ctx_.ws.link.cable == link::Cable::Usb && !screen_) {
        openConnectionDialog();
        redraw = true;
    }
    usbWas_ = usb;
#endif
    if (exam::active()) {
        ctx_.examClock.tick(now);
        const std::uint64_t ms = ctx_.examClock.elapsedMs();
        const bool on = exam::iconOn(ms);
        if (on != iconOn_) { iconOn_ = on; redraw = true; }
        const auto second = static_cast<std::uint32_t>(ms / 1000);
        if (window_ == Window::ExamTime && second != examSecond_) { examSecond_ = second; redraw = true; }
    }
    return redraw && !resting();
}

// ---------------------------------------------------------------- disegno
void PlusServices::draw(gfx::Canvas& c) {
    if (exam::active()) {
        const exam::Type type = exam::type();
        const std::uint16_t color = exam::frameColor(type);
        for (int k = 0; k < 3; ++k) c.rect(k, k, ui::ScreenW - 2 * k, ui::ScreenH - 2 * k, color, false);
        if (iconOn_) {                                        // icona nella barra di stato, accanto alla batteria
            c.roundedRect(ui::ScreenW - 58, 3, 28, 13, 3, Accent, true);
            ui::textCenter(c, ui::ScreenW - 44, 4, exam::typeIcon(type), 0xFFFF, font::Face::Small);
        }
    }
    switch (window_) {
    case Window::None: return;
    case Window::Notice: drawNotice(c, notice_); return;
    case Window::ExamTime: drawNotice(c, lang::trf("Examination: tempo trascorso %s", exam::elapsedText(ctx_.examClock.elapsedMs())) + "  v" FXAI_VERSION_STRING); return;
    case Window::Capture: {
        const gfx::Rect r{40, 110, ui::ScreenW - 80, 76};
        ui::panel(c, r, Bg, Ink);
        ui::text(c, r.x + 10, r.y + 8, tr("Memorizza la schermata"), Ink);
        ui::text(c, r.x + 10, r.y + 30, "Capt[1~20]:", Accent);
        number_.draw(c, r.x + 110, r.y + 30, 60, Ink, true);
        ui::text(c, r.x + 10, r.y + 56, tr("EXE salva, EXIT annulla"), Muted, font::Face::Small);
        return;
    }
    case Window::Connection: {
        const gfx::Rect r{24, 90, ui::ScreenW - 48, 130};
        ui::panel(c, r, Bg, Ink);
        ui::textCenter(c, ui::ScreenW / 2, r.y + 8, "Select Connection Mode", Accent);
        ui::text(c, r.x + 12, r.y + 34, tr("[F1] USB Flash: disco USB"), Ink);
        ui::text(c, r.x + 12, r.y + 56, tr("[F2] ScreenRecv: schermo al PC"), exam::active() ? Faint : Ink);
        ui::text(c, r.x + 12, r.y + 84, tr("Cavo collegato alla porta USB-C del modulo"), Muted, font::Face::Small);
        ui::textCenter(c, ui::ScreenW / 2, r.y + 106, "[EXIT]", Muted);
        return;
    }
    }
}
} // namespace fx::app
