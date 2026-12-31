#include "firmware.hpp"
#include "apps.hpp"
#include "expression.hpp"
#include "features.hpp"
#if FXAI_SERVICE_OLDFLASH
#include "old_flash.hpp"
#endif
#if FXAI_SERVICE_MEMSYS
#include "exam_mode.hpp"
#include "plus_services.hpp"
#endif
#include <cstdio>
#include <new>

namespace fx {
struct Firmware::Apps {
    explicit Apps(app::AppManager& m) : unavailable(m) {}
    app::LauncherApp launcher;
    app::UnavailableApp unavailable;
    app::RunMatrixApp runMatrix;
    app::SymbolsApp symbols;
    app::EquationApp equation;
    app::StatisticsApp statistics;
    app::GraphApp graph;
    app::TableApp table;
    app::SystemApp system;
    app::MemoryApp memory;
    app::ConversionApp conversion;
    app::AiChatApp aiChat;
    app::Graph3DApp graph3d;
#if FXAI_MODE_EACTIVITY
    app::EActivityApp eactivity;    // v1.16.0, su entrambe le schede
#endif
    // v1.17.0: modalita' Base della Pimoroni Pico Plus 2 W.
#if FXAI_MODE_SPREADSHEET
    app::SpreadsheetApp spreadsheet;
#endif
#if FXAI_MODE_DYNAGRAPH
    app::DynaGraphApp dyna;
#endif
#if FXAI_MODE_RECURSION
    app::RecursionApp recursion;
#endif
#if FXAI_MODE_CONICGRAPHS
    app::ConicGraphsApp conic;
#endif
#if FXAI_MODE_PROGRAM
    app::ProgramApp program;
#endif
#if FXAI_MODE_FINANCIAL
    app::FinancialApp financial;
#endif
#if FXAI_MODE_LINK
    app::LinkApp link;
#endif
#if FXAI_MODE_GEOMETRY
    app::GeometryApp geometry;
#endif
#if FXAI_MODE_PICTUREPLOT
    app::PicturePlotApp pictplot;
#endif
#if FXAI_MODE_PYTHON
    app::PythonApp python;
#endif
#if FXAI_MODE_DISTRIBUTION
    app::DistributionApp distribution;
#endif
#if FXAI_MODE_CAS
    app::CasApp cas;
#endif
};

namespace { constexpr std::uint32_t AutosaveDelayMs = 2500; }

Firmware::Firmware(app::Platform& platform, storage::FlashDevice& flash, storage::FlashDevice* legacy)
    : platform_(platform), store_(flash), legacy_(legacy), manager_(ws_, platform), apps_(std::make_unique<Apps>(manager_)) {
#if FXAI_SERVICE_MEMSYS
    registerApps();
}
void Firmware::registerApps() {
#endif
    manager_.setLauncher(apps_->launcher);
    manager_.setUnavailable(apps_->unavailable);
    app::App* list[] = {&apps_->runMatrix, &apps_->symbols, &apps_->equation, &apps_->statistics, &apps_->graph,
                        &apps_->table, &apps_->system, &apps_->memory, &apps_->conversion, &apps_->aiChat,
                        &apps_->graph3d};
    for (app::App* a : list) {
        manager_.add(*a);
        apps_->launcher.setAvailability(static_cast<std::size_t>(a->id()), true);
    }
#if FXAI_MODE_EACTIVITY
    manager_.add(apps_->eactivity);
    apps_->launcher.setAvailability(static_cast<std::size_t>(app::AppId::EActivity), true);
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    app::App* base[] = {
#if FXAI_MODE_SPREADSHEET
        &apps_->spreadsheet,
#endif
#if FXAI_MODE_DYNAGRAPH
        &apps_->dyna,
#endif
#if FXAI_MODE_RECURSION
        &apps_->recursion,
#endif
#if FXAI_MODE_CONICGRAPHS
        &apps_->conic,
#endif
#if FXAI_MODE_PROGRAM
        &apps_->program,
#endif
#if FXAI_MODE_FINANCIAL
        &apps_->financial,
#endif
#if FXAI_MODE_LINK
        &apps_->link,
#endif
#if FXAI_MODE_GEOMETRY
        &apps_->geometry,
#endif
#if FXAI_MODE_PICTUREPLOT
        &apps_->pictplot,
#endif
#if FXAI_MODE_PYTHON
        &apps_->python,
#endif
#if FXAI_MODE_DISTRIBUTION
        &apps_->distribution,
#endif
#if FXAI_MODE_CAS
        &apps_->cas,
#endif
        nullptr};
    for (app::App* a : base) {
        if (!a) continue;
        manager_.add(*a);
        apps_->launcher.setAvailability(static_cast<std::size_t>(a->id()), true);
    }
#endif
}
Firmware::~Firmware() = default;

// v1.36.0 (A1): un record integro (CRC giusto) che non si legge non e' un record perso: di solito
// lo ha scritto un firmware piu' recente. Si prova la copia precedente dell'altro slot e, letta o
// no, i salvataggi si sospendono: due salvataggi li cancellerebbero tutti e due.
void Firmware::loadRecord(std::vector<std::uint8_t>& blob) {
    loaded_ = deserializeWorkspace(blob.data(), blob.size(), ws_);
    if (loaded_) return;
    unreadable_ = storageLocked_ = true;
    loaded_ = store_.loadPrevious(blob) && deserializeWorkspace(blob.data(), blob.size(), ws_);
}

void Firmware::boot() {
    try {
        std::vector<std::uint8_t> blob;
#if FXAI_BOARD_PICO_PLUS_2W
        // v1.24.0: niente piu' import del record della v1.8.0 (0x3E0000): il controllo
        // in sola lettura qui sotto avvisa se c'e' ancora (installare la v1.23.0).
        if (store_.load(blob)) {
            recordFound_ = true;
            loadRecord(blob);
        }
#else
        if (store_.load(blob)) {
            loadRecord(blob);
        } else if (legacy_) {
            // No record yet: import the workspace of the older firmware (its store
            // is only read; the next autosave writes the record to the new store).
            storage::RecordStore old(*legacy_);
            if (old.load(blob) && deserializeWorkspace(blob.data(), blob.size(), ws_)) loaded_ = migrated_ = true;
        }
#endif
    } catch (const std::bad_alloc&) {
        // Record piu' grande della memoria libera (deserializeWorkspace lascia
        // ws_ intatto in caso di errore): si parte vuoti e i salvataggi sono
        // sospesi, cosi' i dati in flash restano leggibili con piu' memoria.
        loaded_ = migrated_ = false;
        storageLocked_ = true;
    }
#if FXAI_SERVICE_MEMSYS
    // v1.31.0: l'accensione durante Examination la fa ripartire con un workspace vuoto (β-2); la
    // memoria dell'utente resta nel record, che non si scrive piu' fino all'uscita.
    if (loaded_ && ws_.system.exam) startExam();
    else exam::setActive(false);
#endif
    seedRandom(platform_.millis() * 2654435761u + 1u);
    platform_.setBacklight(ws_.settings.lcdBacklight, ws_.settings.kbdBacklight);
    manager_.start();
    if (migrated_) {
        manager_.context().markDirty();
        manager_.context().toast("Dati della v1.8.0 importati", 3000);
    }
    if (unreadable_)
        manager_.showError(loaded_ ? "Data ERROR: si vede la copia precedente dei dati, nulla si salva. Per salvare: SYSTEM, RESET"
                                   : "Data ERROR: dati salvati da un'altra versione, conservati. Per salvare ancora: SYSTEM, RESET");
    else if (storageLocked_)
        manager_.showError("Memory ERROR: dati salvati troppo grandi per la memoria libera; salvataggio sospeso per non perderli");
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.17.0 (record v12): sezioni di modalita' danneggiate isolate alla lettura.
    if (!ws_.damagedSections.empty() && !storageLocked_) {
        std::string m = "Data ERROR: dati danneggiati di";
        for (std::uint16_t id : ws_.damagedSections) { m += ' '; m += sectionModeName(id); }
        m += ": ripartono dai valori iniziali";
        manager_.showError(m);
        manager_.context().markDirty();
    }
#endif
#if FXAI_SERVICE_OLDFLASH
    // v1.24.0: chi arriva da una versione <= v1.22.1 senza passare dalla v1.23.0 ha
    // ancora i file nella flash interna: si guardano in sola lettura (superblocco del
    // LittleFS a 0x401000, record della v1.8.0 a 0x3E0000) e lo si dice a schermo
    // intero. Nessuna scrittura; senza memoria per controllare si parte e basta.
    // Un workspace della v1.8.0 la v1.23.0 lo importa solo se il record nuovo manca:
    // finche' c'e', la v1.24.0 non scrive il record (salvataggi sospesi, come con
    // la memoria piena), cosi' resta importabile e l'avviso torna a ogni avvio.
    try {
        app::Context& ctx = manager_.context();
        const bool locked = storageLocked_;
        ctx.oldFlash = oldflash::check(platform_.oldFlashSuperblock(), legacy_, recordFound_, ws_);
        if (ctx.oldFlash.v180) storageLocked_ = true;
        ctx.oldFlashNotice = oldflash::noticeText(ctx.oldFlash);
        if (!ctx.oldFlashNotice.empty() && !locked) manager_.open(app::AppId::System);
    } catch (const std::bad_alloc&) {}
#endif
    redraw_ = true;
}
void Firmware::notice(const std::string& message) { notice(message.c_str()); }
void Firmware::notice(const char* message) {
    manager_.showError(message);
    redraw_ = true;
}
void Firmware::rawKey(std::uint16_t raw) { key(decoder_.decode(raw)); }
struct Firmware::BreakWatch {
    Firmware& f;
    BreakWatch(Firmware& fw, bool key) : f(fw) {
        f.inKey_ = key; f.broken_ = false;
        f.callStart_ = f.lastAsk_ = f.platform_.millis();
        setBreakAsk(&Firmware::askBreak, &f);
    }
    ~BreakWatch() {
        setBreakAsk(nullptr, nullptr);
        if (f.inKey_ && f.broken_) f.platform_.dropKeys();   // l'AC ha gia' fatto il suo lavoro
    }
};
bool Firmware::askBreak(void* self) {
    auto& f = *static_cast<Firmware*>(self);
    if (f.broken_) return true;                               // finche' la chiamata non e' finita
    const std::uint32_t now = f.platform_.millis();
    if (!f.inKey_ && now - f.callStart_ < 1500) return false;
    if (now - f.lastAsk_ < 30 && now != f.lastAsk_) return false;
    f.lastAsk_ = now;
    return f.broken_ = f.platform_.breakPending();
}
void Firmware::key(const KeyEvent& ev) {
    if (ev.none()) return;
    {
        const BreakWatch watch(*this, true);
        manager_.key(ev);
    }
    lastInput_ = platform_.millis();
    redraw_ = true;
}
#if FXAI_SERVICE_MEMSYS
void Firmware::startExam() {
    const auto fresh = std::make_unique<Workspace>();
    fresh->pixelProbe = ws_.pixelProbe;
    exam::makeWorkspace(ws_, *fresh);
    ws_ = std::move(*fresh);
    exam::setActive(true, static_cast<exam::Type>(ws_.system.examType));
    manager_.context().examClock.start(platform_.millis());
    manager_.context().clearDirty();
}
// Modalita' nuove, come all'accensione: niente passa da una parte all'altra (riga di input di
// Run-Matrix, appunti, annulla, posizioni degli elenchi).
void Firmware::renewApps() {
    manager_.home();                                          // la modalita' aperta lascia il workspace di prima
    const auto old = std::move(apps_);                        // vive finche' il gestore non e' passato al menu nuovo
    apps_ = std::make_unique<Apps>(manager_);
    registerApps();
    manager_.home();
    manager_.context().clipboard.reset();
    manager_.context().textClipboard.clear();
}
// Ingresso, ripartenza e uscita da Examination: solo qui, dove c'e' il record (Q21).
void Firmware::serviceExam() {
    app::Context& ctx = manager_.context();
    const auto request = ctx.examRequest;
    if (request == app::Context::ExamRequest::None) return;
    ctx.examRequest = app::Context::ExamRequest::None;
    redraw_ = true;
    if (request == app::Context::ExamRequest::Exit) {
        if (!exam::active()) return;
        std::unique_ptr<Workspace> user;
        bool ok = false;
        try {
            std::vector<std::uint8_t> blob;
            user = std::make_unique<Workspace>();
            ok = store_.load(blob) && deserializeWorkspace(blob.data(), blob.size(), *user);
        } catch (const std::bad_alloc&) {}
        if (!ok) {
            // Uscire salverebbe il workspace dell'esame sopra quello dell'utente: si resta
            // nell'esame e la flash non si tocca. Al riavvio il record si rilegge da capo.
            manager_.showError("Data ERROR: memoria principale non leggibile, riaccendere la PicoCalc");
            return;
        }
        exam::setActive(false);
        renewApps();
        user->pixelProbe = ws_.pixelProbe;
        ws_ = std::move(*user);
        ws_.system.exam = false; ws_.system.examType = 0;
        ctx.markDirty();
        (void)saveNow();
        manager_.start();
        manager_.services().notice(exam::exitText(ctx.examReason));
        return;
    }
    if (request == app::Context::ExamRequest::Enter && !exam::active()) {
        // Prima il record con il segno: senza un salvataggio riuscito non si entra.
        ws_.system.exam = true; ws_.system.examType = static_cast<std::uint8_t>(ctx.examType);
        bool saved = false;
        try { saved = saveNow(); } catch (const std::bad_alloc&) {}
        if (!saved) {
            ws_.system.exam = false; ws_.system.examType = 0;
            manager_.showError("Memory ERROR: la memoria principale non si puo' salvare, Examination non parte");
            return;
        }
    }
    renewApps();
    startExam();
    manager_.start();
}
#endif
bool Firmware::saveNow() {
    if (storageLocked_) return false;
#if FXAI_SERVICE_MEMSYS
    if (exam::active()) return false;                         // Examination: la flash non si scrive
#endif
    const auto blob = serializeWorkspace(ws_);
    if (!store_.save(blob)) return false;
    manager_.context().clearDirty();
    ++saves_;
    return true;
}
bool Firmware::step() {
    {
        const BreakWatch watch(*this, false);
        if (manager_.tick()) redraw_ = true;
    }
    auto& ctx = manager_.context();
#if FXAI_SERVICE_MEMSYS
    serviceExam();
    if (exam::active() && ctx.dirty()) ctx.clearDirty();
    if (ctx.takeSaveRequest() && ctx.dirty()) lastInput_ = platform_.millis() - AutosaveDelayMs - 1;   // subito
#endif
    // Leaving an app or a quiet period after changes triggers an autosave.
    const bool appChanged = manager_.activeId() != lastApp_;
    lastApp_ = manager_.activeId();
    if (ctx.takeRelease() && unreadable_) unreadable_ = storageLocked_ = false;   // RESET scelto dall'utente (A1)
    if (storageLocked_ && ctx.dirty()) ctx.clearDirty();     // salvataggi sospesi (vedi boot())
    if (ctx.dirty() && (appChanged || platform_.millis() - lastInput_ > AutosaveDelayMs)) {
        // The autosave runs outside the AppManager: no exception may leave it
        // (an escaped std::bad_alloc would terminate the firmware).
        char msg[112];
        bool saved = false, retry = false;
        try {
            saved = saveNow();
            if (!saved) {
                // A record larger than the slot can never be saved: say why and how to fix it.
                const std::size_t room = store_.capacity();
                const std::size_t bytes = room ? serializeWorkspace(ws_).size() : 0;
                if (room == 0)   // region disabled at boot (flash chip smaller than the build's layout)
                    std::snprintf(msg, sizeof(msg), "Salvataggio non disponibile: area dati della flash disattivata");
                else if (bytes > room)
                    std::snprintf(msg, sizeof(msg), "Memoria flash piena: %u KB > %u KB (cancella memorie grafiche, SKETCH, chat)",
                                  static_cast<unsigned>((bytes + 1023) / 1024), static_cast<unsigned>(room / 1024));
                else
                    std::snprintf(msg, sizeof(msg), "Errore salvataggio flash");
            }
        } catch (const std::bad_alloc&) {
            // Running out of memory is temporary (a mode holding large buffers,
            // a long computation): the changes stay pending and are saved as
            // soon as the memory is back, instead of being lost at power-off.
            std::snprintf(msg, sizeof(msg), "Memory ERROR: salvataggio rimandato (memoria insufficiente)");
            retry = true;
        }
        if (!saved) {
            // A record that does not fit or a failing flash cannot be fixed by
            // trying again (and repeated erases would wear the flash): the next
            // change triggers a new attempt.
            if (retry) lastInput_ = platform_.millis();   // next attempt after AutosaveDelayMs
            else ctx.clearDirty();
            ctx.toast(static_cast<const char*>(msg), 4000);   // allocation-free
            redraw_ = true;
        }
    }
    const bool r = redraw_;
    return r;
}
void Firmware::draw(gfx::Canvas& canvas) {
    manager_.draw(canvas);
    redraw_ = false;
}
} // namespace fx
