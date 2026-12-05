// v1.23.0 (solo Pimoroni Pico Plus 2 W): schermata SYSTEM > FLASH della copia
// dei file della flash interna sulla microSD (flash_migration.hpp). Si apre da
// sola all'avvio e quando la microSD compare nel menu principale, con F3 da
// SYSTEM in ogni momento. F1 COPIA/RIPRENDI, F2 FILE (i file della flash in
// sola lettura), F3 CONCLUDI (file illeggibili, con conferma), AC Break, EXIT.
#include "flash_migration.hpp"

#include "app.hpp"
#include "diagnostics.hpp"
#include "ui_kit.hpp"

#include <algorithm>
#include <cstdio>

namespace fx::fmig {
using namespace app;
using namespace ui::theme;
namespace {
constexpr step::Runner::Config kRun{8, 30};       // al piu' 8 blocchi da 4 KB e 30 ms per tick

std::string kb(std::uint64_t bytes) { return std::to_string((bytes + 1023) / 1024) + " KB"; }
void startCopy(Context& ctx, Migration& m, bool abandon) {
    files::FileSystem* sd = ctx.platform.files();
    if (!sd || sd->status() != files::Status::Ok) {
        ctx.toast(sd ? std::string("microSD ") + files::statusMessage(sd->status()) : std::string("microSD non disponibile"), 3000);
        return;
    }
    if (m.state() != State::Pending) (void)m.probe();
    if (m.start(*sd, ctx.ws, ctx.saveRecord, abandon) != files::Status::Ok) return;
    m.ui.runner.start(m, kRun);
    m.ui.list = false;
}
bool canConclude(const Migration& m) { return m.state() == State::Unreadable || m.outcome() == Outcome::NeedsConfirm; }
} // namespace

void viewEnter(Context& ctx, bool autoStart) {
    Migration* m = ctx.migration;
    if (!m) return;
    m->ui.list = false; m->ui.top = 0; m->ui.confirm = false; m->ui.fromBoot = autoStart;
    if (m->running()) return;
    (void)m->probe();                                   // sola lettura
    if (autoStart && m->state() == State::Pending) startCopy(ctx, *m, false);
}

bool viewTick(Context& ctx) {
    Migration* m = ctx.migration;
    if (!m || !m->ui.runner.running()) return false;
    const bool ran = m->ui.runner.tick([&ctx]() { return ctx.now(); });
    if (!m->ui.runner.running()) {
        // Un errore (SD piena, protetta, Break...) non fa ripartire la copia da sola:
        // si riprova con F1, o togliendo e reinserendo la scheda.
        if (m->outcome() != Outcome::Done && m->outcome() != Outcome::NoCard) m->autoArmed = false;
    }
    return ran;
}

bool viewKey(Context& ctx, const KeyEvent& ev) {
    Migration* m = ctx.migration;
    if (!m) return false;
    if (m->ui.runner.running()) {
        if (ev.is(Key::AC)) { (void)m->ui.runner.interrupt(); m->autoArmed = false; }
        return true;                                    // gli altri tasti aspettano la fine della copia
    }
    if (m->ui.confirm) {
        if (ev.is(Key::Exe) || ev.is(Key::F1)) {
            m->ui.confirm = false;
            if (m->state() == State::Unreadable) (void)m->abandonUnreadable(ctx.ws, ctx.saveRecord);
            else startCopy(ctx, *m, true);
        } else if (ev.is(Key::Exit) || ev.is(Key::AC) || ev.is(Key::F6)) m->ui.confirm = false;
        return true;
    }
    if (m->ui.list) {
        const int n = static_cast<int>(m->files().size() + m->folders().size() + m->problems().size());
        switch (ev.key) {
        case Key::Up: m->ui.top = std::max(0, m->ui.top - 1); return true;
        case Key::Down: m->ui.top = std::min(std::max(0, n - 1), m->ui.top + 1); return true;
        case Key::Exit: case Key::F2: m->ui.list = false; return true;
        default: return true;
        }
    }
    switch (ev.key) {
    case Key::F1: if (m->state() == State::Pending) startCopy(ctx, *m, false); return true;
    case Key::F2: if (m->state() == State::Pending) { m->ui.list = true; m->ui.top = 0; } return true;
    case Key::F3: if (canConclude(*m)) m->ui.confirm = true; return true;
    case Key::Exit:
        // "piu' tardi" con la SD inserita: niente avvio automatico finche' la scheda non
        // viene tolta e reinserita. Senza SD resta armato: la copia parte quando arriva.
        if (m->state() == State::Pending) {
            files::FileSystem* sd = ctx.platform.files();
            if (sd && sd->status() == files::Status::Ok) m->autoArmed = false;
        }
        return false;
    default: return true;
    }
}

void viewDraw(Context& ctx, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "SYSTEM / FLASH");
    Migration* m = ctx.migration;
    int y = ui::ContentTop + 4;
    c.rect(0, y - 2, ui::ScreenW, 20, SelectSoft, true);
    ui::text(c, 6, y, "File della flash interna -> microSD", Ink);
    y += 24;
    auto para = [&](const std::string& s, std::uint16_t color) {
        std::string lines[6];
        const std::size_t n = ui::wrapText(s, 50, lines, 6);
        for (std::size_t k = 0; k < n && y < ui::ContentBottom - 14; ++k) { ui::text(c, 6, y, lines[k].c_str(), color, font::Face::Small); y += 14; }
        y += 4;
    };
    if (!m) {
        para("Migrazione non disponibile in questa build.", Muted);
        const char* k[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
        ui::softKeys(c, k);
        return;
    }
    if (m->ui.list) {
        std::vector<std::pair<std::string, std::string>> rows;
        for (const OldFile& f : m->files()) rows.push_back({f.path, std::to_string(f.size) + " B"});
        for (const std::string& d : m->folders()) rows.push_back({d + "/", "cartella"});
        for (const std::string& p : m->problems()) rows.push_back({p, "!"});
        para(std::to_string(m->files().size()) + " file, " + std::to_string(m->folders().size()) + " cartelle, " + kb(m->bytes()) +
                 " (sola lettura)", Muted);
        const int rowH = 14;
        const int visible = (ui::ContentBottom - 4 - y) / rowH;
        for (int i = 0; i < visible && m->ui.top + i < static_cast<int>(rows.size()); ++i) {
            const auto& r = rows[static_cast<std::size_t>(m->ui.top + i)];
            ui::textFit(c, 6, y, r.first.size() > 9 && r.first.compare(0, 9, "PICOCALC/") == 0 ? r.first.substr(9) : r.first, 236, Ink,
                        font::Face::Small);
            ui::textRight(c, ui::ScreenW - 8, y, r.second.c_str(), Muted, font::Face::Small);
            y += rowH;
        }
        ui::scrollBar(c, ui::ScreenW - 4, ui::ContentTop + 52, ui::ContentBottom - ui::ContentTop - 56, static_cast<int>(rows.size()), visible, m->ui.top);
        const char* k[6] = {nullptr, "BACK", nullptr, nullptr, nullptr, nullptr};
        ui::softKeys(c, k);
        return;
    }
    const ArchiveState& a = ctx.ws.archive;
    switch (m->state()) {
    case State::NoRegion:
        para("La flash interna non ha l'area dei file della v1.22.1 (immagine o scheda diverse): i file dell'utente sono sulla microSD.", Muted);
        break;
    case State::Absent:
        if (a.migrated) {
            para("Migrazione finita: " + std::to_string(a.copied) + " file copiati, " + std::to_string(a.identical) + " uguali saltati, " +
                     std::to_string(a.conflicts) + " conflitti, " + std::to_string(a.folders) + " cartelle.", Ok);
            if (!a.snapshot.empty())
                para("Conflitti: resta il file della microSD; la copia completa della flash e' in PICOCALC/" + a.snapshot +
                         " (eActivity la apre con la voce [" + a.snapshot + "]).", Ink);
            if (a.abandoned) para(std::to_string(a.abandoned) + " file illeggibili lasciati su conferma.", Warn);
            para(std::string("Rapporto: ") + ReportFile + ". La flash interna ora tiene solo il workspace.", Muted);
        } else {
            para("Nessun file nella flash interna: tutti i file dell'utente sono sulla microSD; la flash tiene solo il workspace.", Muted);
        }
        break;
    case State::Pending:
        para(std::to_string(m->files().size()) + " file e " + std::to_string(m->folders().size()) + " cartelle della v1.22.1 (" +
                 kb(m->bytes()) + ") da copiare sulla microSD nello stesso percorso. Nella flash restano intatti (sola lettura).", Ink);
        if (!m->problems().empty()) para(std::to_string(m->problems().size()) + " voci illeggibili (F2 FILE).", Warn);
        if (!m->ui.runner.running() && m->outcome() == Outcome::None) {
            files::FileSystem* sd = ctx.platform.files();
            const files::Status st = sd ? sd->status() : files::Status::NoCard;
            para(st == files::Status::Ok ? std::string("microSD pronta: F1 COPIA.")
                                         : std::string(files::statusMessage(st)) + ". La copia parte quando la scheda c'e'.",
                 st == files::Status::Ok ? Ok : Warn);
        }
        break;
    case State::Unreadable:
        para("Il LittleFS della v1.22.1 nella flash non si monta: nulla e' stato formattato o cancellato. F3 CONCLUDI libera l'area "
             "(quei dati si perdono); senza conferma resta com'e'.", Error);
        break;
    }
    if (m->ui.runner.running()) {
        const int pct = std::max(0, m->ui.runner.percent());
        c.rect(10, y, ui::ScreenW - 20, 14, Grid, true);
        c.rect(10, y, (ui::ScreenW - 20) * pct / 100, 14, Accent, true);
        char buf[32];
        std::snprintf(buf, sizeof buf, "%d%%", pct);
        ui::textCenter(c, ui::ScreenW / 2, y + 1, buf, Ink, font::Face::Small);
        y += 20;
        const std::string& cur = m->current();
        ui::textFit(c, 6, y, cur.size() > 9 && cur.compare(0, 9, "PICOCALC/") == 0 ? cur.substr(9) : cur, 300, Muted, font::Face::Small);
        y += 18;
        para("Copia in corso: ogni file si rilegge e si confronta byte per byte prima di prendere il suo nome. AC: Break (riprende dopo).", Muted);
    } else if (m->outcome() != Outcome::None && !m->message().empty()) {
        para(m->message(), m->outcome() == Outcome::Done ? Ok : m->outcome() == Outcome::Break ? Warn : Error);
    } else if (m->outcome() == Outcome::Done && m->state() == State::Absent) {
        // gia' detto sopra
    }
    if (m->ui.confirm)
        ui::errorBox(c, "CONCLUDI", m->state() == State::Unreadable
                                        ? "Liberare l'area del LittleFS illeggibile? I suoi dati si perdono. EXE = conferma, EXIT = annulla"
                                        : "Concludere senza i file illeggibili? Restano nella flash e si perdono quando l'area si libera. EXE = conferma");
    const bool idle = !m->ui.runner.running();
    const char* k[6] = {idle && m->state() == State::Pending ? (m->outcome() == Outcome::None ? "COPIA" : "RIPRENDI") : nullptr,
                        idle && m->state() == State::Pending ? "FILE" : nullptr, idle && canConclude(*m) ? "CONCLUDI" : nullptr, nullptr, nullptr, nullptr};
    ui::softKeys(c, k);
}

std::vector<diag::Line> diagLines(Context& ctx) {
    std::vector<diag::Line> out;
    Migration* m = ctx.migration;
    if (!m) { out.push_back({true, "flash interna: solo il workspace (file dell'utente sulla microSD)"}); return out; }
    const std::uint32_t t0 = ctx.now();
    const State s = m->running() ? m->state() : m->probe();    // sola lettura: monta ed elenca
    const std::uint32_t ms = ctx.now() - t0;
    const ArchiveState& a = ctx.ws.archive;
    char buf[160];
    switch (s) {
    case State::NoRegion: out.push_back({true, "LittleFS v1.22.1: regione non disponibile; file dell'utente sulla microSD"}); break;
    case State::Absent:
        out.push_back({true, "LittleFS v1.22.1: area libera (superblocco cancellato); la flash tiene solo il workspace"});
        if (a.migrated) {
            std::snprintf(buf, sizeof buf, "migrazione finita: %lu copiati, %lu uguali, %lu conflitti%s%s, %lu cartelle",
                          static_cast<unsigned long>(a.copied), static_cast<unsigned long>(a.identical), static_cast<unsigned long>(a.conflicts),
                          a.snapshot.empty() ? "" : " in PICOCALC/", a.snapshot.c_str(), static_cast<unsigned long>(a.folders));
            out.push_back({true, buf});
        }
        break;
    case State::Pending:
        std::snprintf(buf, sizeof buf, "LittleFS v1.22.1 montato in sola lettura in %lu ms: %u file, %u cartelle, %s; migrazione in sospeso (SYSTEM > FLASH)",
                      static_cast<unsigned long>(ms), static_cast<unsigned>(m->files().size()), static_cast<unsigned>(m->folders().size()),
                      kb(m->bytes()).c_str());
        out.push_back({true, buf});
        if (!m->problems().empty()) out.push_back({false, std::to_string(m->problems().size()) + " voci illeggibili nel LittleFS v1.22.1"});
        break;
    case State::Unreadable:
        out.push_back({false, "LittleFS v1.22.1 non montabile: nessuna formattazione (SYSTEM > FLASH)"});
        break;
    }
    return out;
}

} // namespace fx::fmig
