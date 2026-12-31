#pragma once
#include "app_registry.hpp"
#include "graphics_engine.hpp"
#include "hardware_info.hpp"
#include "keyboard_input.hpp"
#include "ui_kit.hpp"
#include "workspace.hpp"
#if FXAI_BOARD_PICO_PLUS_2W
#include "old_flash.hpp"
#endif
#if FXAI_SERVICE_MEMSYS
#include "exam_mode.hpp"
#endif
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace storage { class FlashDevice; }
namespace fx {
namespace net { class ChatTransport; }
namespace files { class FileSystem; }
namespace link { class Port; }
namespace net { class Fetcher; }

namespace app {

const char* mathInputName() noexcept;                         // "Math"; "M/M" nell'esame NL (guida 3.60, 1-35)

// Hardware services an application may use (implemented by the Pico and host ports).
class Platform {
public:
    virtual ~Platform() = default;
    virtual std::uint32_t millis() = 0;
    // v1.36.0 (R-03): AC premuto mentre un calcolo tiene occupato il ciclo principale. Legge la
    // tastiera ma non toglie nulla dalla coda: dropKeys() leva i tasti fino all'AC compreso.
    virtual bool breakPending() { return false; }
    virtual void dropKeys() {}
    virtual int batteryPercent() = 0;           // -1 when unknown
    virtual bool charging() = 0;
    virtual void setBacklight(std::uint8_t lcd, std::uint8_t keyboard) = 0;
    virtual std::size_t freeHeap() = 0;
    virtual std::size_t storageCapacity() = 0;  // bytes available for the workspace record
    virtual const char* name() = 0;
    virtual net::ChatTransport* chat() = 0;     // nullptr when networking is unavailable
    virtual files::FileSystem* files() = 0;     // user files (microSD); nullptr when not available
    // Hardware services for SYSTEM > INFO / DIAG (defaults: not available).
    virtual sysinfo::Hardware hardware() { return {}; }
    virtual storage::FlashDevice* diagnosticFlash() { return nullptr; }   // 4 KB scratch sector
    // LittleFS on the internal flash (v1.23.0: Pico 2 W only; nullptr on the Pico Plus 2 W).
    virtual files::FileSystem* internalFiles() { return nullptr; }
    virtual std::uint32_t benchmarkPresent() { return 0; }               // full LCD frame, us
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.17.0 (Link): la USB seriale (nullptr se non c'e').
    virtual link::Port* serialPort() { return nullptr; }
    // v1.20.0 (LIB): download HTTPS delle librerie (nullptr se non c'e').
    virtual net::Fetcher* fetcher() { return nullptr; }
    // v1.24.0: i due blocchi del superblocco del LittleFS vecchio (8 KiB a
    // 0x401000) in SOLA LETTURA, per il controllo di old_flash.hpp; nullptr se
    // l'immagine copre la regione o il chip e' piu' piccolo.
    virtual storage::FlashDevice* oldFlashSuperblock() { return nullptr; }
    // ---- v1.31.0: porta USB, riposo, aggiornamento (capitoli 12 e 13)
    // Un computer (o un'altra PicoCalc che fa da host) ha configurato la porta USB-C del modulo.
    virtual bool usbConfigured() { return false; }
    // Disco USB: la microSD passa al PC. Tra diskStart() e diskStop() il firmware non la tocca.
    enum class DiskState : std::uint8_t { Off, Preparing, Connected, Ejected, Unplugged };
    virtual bool diskStart() { return false; }
    virtual DiskState diskState() { return DiskState::Off; }
    virtual void diskStop() {}
    // Cavo USB-C – USB-C: la porta fa da host; connected() e' vero quando l'altra PicoCalc c'e'.
    virtual link::Port* hostStart() { return nullptr; }
    virtual void hostStop() {}
    virtual void setPanel(bool on) { (void)on; }                         // riposo: pannello LCD spento
    virtual bool canPowerOff() { return false; }                         // BIOS della tastiera con il registro 0x0E
    virtual void powerOff() {}
    virtual void rebootToUpdate() {}                                     // BOOTSEL: copia del nuovo UF2
    virtual void randomBytes(std::uint8_t* out, std::size_t n) { for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<std::uint8_t>(millis() >> (i % 4 * 8)) ^ static_cast<std::uint8_t>(i * 151); }
#endif
};

class AppManager;
#if FXAI_SERVICE_MEMSYS
class PlusServices;
#endif

class Context {
public:
    Context(Workspace& ws, Platform& platform, AppManager& manager) : ws(ws), platform(platform), manager_(manager) {}
    Workspace& ws;
    Platform& platform;

    void open(AppId id);
    void home();
    // SET UP (SHIFT MENU) aperto da una modalita': EXIT torna a quella modalita',
    // come sulla fx-CG50 (v1.12.0); altrimenti al menu principale.
    void leaveSetup();
    // Vero durante enter() della modalita' a cui torna il SET UP: la modalita'
    // puo' riprendere dalla schermata in cui era.
    bool resuming() const noexcept { return resuming_; }
    void markDirty() noexcept { dirty_ = true; }
    bool dirty() const noexcept { return dirty_; }
    void clearDirty() noexcept { dirty_ = false; }
    // v1.36.0 (A1): l'utente ha azzerato la memoria principale da SYSTEM: un record che non si
    // legge si puo' sovrascrivere e i salvataggi riprendono (Firmware::step).
    void releaseRecord() noexcept { release_ = true; }
    bool takeRelease() noexcept { const bool r = release_; release_ = false; return r; }
    void toast(const std::string& message, std::uint32_t durationMs = 1600);
    // Allocation-free (pre-reserved buffer): usable to report an out-of-memory error.
    void toast(const char* message, std::uint32_t durationMs = 1600);
    const std::string& toastText() const noexcept { return toast_; }   // message shown now (empty: none)
    bool shift() const noexcept { return shift_; }
    void setShift(bool on) noexcept { shift_ = on; }
    std::uint32_t now() { return platform.millis(); }
    ui::StatusInfo status(const char* title) const;
    void drawStatus(gfx::Canvas& c, const char* title) const;

    // Clipboard shared by every editor (Ctrl+C / Ctrl+V).
    std::shared_ptr<ast::Node> clipboard;
    // v1.15.0 (F5): clipboard di testo degli editor multiriga (TextEditor).
    std::string textClipboard;
    // Ultima schermata disegnata (CAPTURE di Run-Matrix, v1.12.0); nullptr prima del primo disegno.
    const gfx::Canvas* screen() const noexcept;

    // v1.16.0: sessione da striscia di eActivity (manuale 10-18...10-21). La
    // modalita' `target` e' aperta da una striscia del documento di `owner`:
    // la barra di stato e' azzurra, EXIT dalla schermata principale, MENU e
    // SHIFT ' tornano a `owner`, SHIFT , chiede di cambiare applicazione.
    // `entry` dice alla modalita' quale schermata aprire (eact::StripKind).
    struct StripSession {
        bool active{false};
        AppId owner{AppId::MainMenu};
        AppId target{AppId::MainMenu};
        std::uint8_t entry{0};
        bool switchRequested{false};
    };
    const StripSession& strip() const noexcept { return strip_; }
    bool inStrip(AppId self) const noexcept { return strip_.active && strip_.target == self; }
    void beginStrip(AppId owner, AppId target, std::uint8_t entry);   // apre `target`
    void endStrip() noexcept { strip_ = StripSession{}; }
    void clearStripSwitch() noexcept { strip_.switchRequested = false; }

#if FXAI_BOARD_PICO_PLUS_2W
    // Cartella dei conflitti della migrazione della v1.23.0 vista come PICOCALC
    // ("PICOCALC/FLASHOLD"; "" = nessuna; eActivity `[FLASHOLD]`, rooted_fs.hpp).
    // Vale solo mentre eActivity o una sua striscia sono attive.
    void setFileRoot(const std::string& root);
    const std::string& fileRoot() const noexcept { return fileRoot_; }
    bool fileRootActive() const noexcept;
    files::FileSystem* rootedFiles(files::FileSystem& sd);
    // v1.24.0: esito del controllo in sola lettura della flash delle versioni
    // <= v1.22.1 fatto all'avvio (riga INT di DIAG) e testo dell'avviso che
    // SYSTEM mostra a schermo intero ("" = nessuno; SYSTEM lo prende e lo svuota).
    oldflash::Report oldFlash;
    std::string oldFlashNotice;
#endif
#if FXAI_MODE_CAS
    // ---- v1.34.0: passaggio al CAS da un'altra modalita' (CA-61, CA-62, CA-65). Il testo va nella
    // riga di scrittura (run: si calcola subito); EXIT dal foglio torna a `from`.
    struct CasRequest {
        std::string input;
        bool run{false};
        AppId from{AppId::MainMenu};
        bool pending{false};                                             // da aprire finito il tasto
    };
    CasRequest casRequest;
    void openPendingCas();                                               // solo AppManager
    void openCas(const std::string& input, bool run);
    void returnTo(AppId id);                                             // la modalita' riprende dalla schermata in cui era
#endif
#if FXAI_SERVICE_MEMSYS
    // ---- v1.31.0
    // Vero durante enter() di SYSTEM aperto con SHIFT MENU: il modulo SET UP di sempre;
    // dal menu principale le schermate del capitolo 12.
    bool setupEntry() const noexcept { return setupEntry_; }
    // Richiesta a Link da un'altra parte del firmware (finestra USB, risveglio, STRGMEM).
    enum class LinkRequest : std::uint8_t { None, UsbFlash, Receive, Package };
    LinkRequest linkRequest{LinkRequest::None};
    std::string linkPackage;                                             // percorso del .pclink da aprire
    // Examination (exam_mode.hpp): le richieste le esegue Firmware, che ha il record.
    enum class ExamRequest : std::uint8_t { None, Enter, Restart, Exit };
    ExamRequest examRequest{ExamRequest::None};
    exam::ExitReason examReason{exam::ExitReason::None};
    exam::Type examType{exam::Type::IB};                      // v1.36.0: il tipo scelto per l'ingresso
    exam::Clock examClock;
    // Il workspace va salvato adesso (prima del riposo o di uno spegnimento).
    void requestSave() noexcept { saveNow_ = true; }
    bool takeSaveRequest() noexcept { const bool r = saveNow_; saveNow_ = false; return r; }
    PlusServices& services() noexcept;                                   // risparmio energetico, CAPTURE, finestra USB
#endif

private:
    friend class AppManager;
    AppManager& manager_;
    bool dirty_{};
    bool shift_{};
    bool resuming_{};
    bool release_{};
    StripSession strip_{};
    std::string toast_;
    std::uint32_t toastUntil_{};
#if FXAI_BOARD_PICO_PLUS_2W
#if FXAI_SERVICE_MEMSYS
    bool setupEntry_{false}, saveNow_{false};
#endif
    std::string fileRoot_;
    std::shared_ptr<files::FileSystem> rooted_;     // shared_ptr: files::FileSystem is incomplete here
    files::FileSystem* rootedBase_{nullptr};
#endif
};

// v1.16.0: schermate d'ingresso delle strisce di eActivity (Context::strip().entry),
// con i valori di eact::StripKind (controllati in src/eactivity.cpp).
namespace stripentry {
constexpr std::uint8_t Run = 0, Graph = 1, GraphEditor = 2, TableEditor = 3, ConicsGraph = 4, ConicsEditor = 5, StatGraph = 6, ListEditor = 7, Solver = 8,
                       MatrixEditor = 11, VectorEditor = 12, SimulEquation = 13, PolyEquation = 14, Graph3D = 20, Graph3DEditor = 21;
// LIST e MAT/VCT dal menu di eActivity (memorie del documento, nessuna striscia).
constexpr std::uint8_t MemoryLists = 200, MemoryMatrices = 201, MemoryVectors = 202;
} // namespace stripentry

class App {
public:
    virtual ~App() = default;
    virtual AppId id() const = 0;
    virtual void enter(Context&) {}
    virtual void leave(Context&) {}
    virtual void key(Context& ctx, const KeyEvent& event) = 0;
    virtual void draw(Context& ctx, gfx::Canvas& canvas) = 0;
    // Periodic work (network polling...). Returns true when a redraw is needed.
    virtual bool tick(Context&) { return false; }
    // True when the mode shows its own Setup items for SET UP (GRAPH, TABLE)
    // instead of the global SYSTEM settings.
    virtual bool ownsSetup() const { return false; }
    // v1.12.0, PxlTest( di Run-Matrix: la modalita' che possiede la schermata del
    // grafico (GRAPH) la disegna su `canvas` e dice se il pixel e' acceso (-1: no).
    virtual int probePixel(Context&, gfx::Canvas&, int row, int column) { (void)row; (void)column; return -1; }
#if FXAI_SERVICE_MEMSYS
    // v1.31.0: vero quando SHIFT 7 e' della modalita' (Run-Matrix e 3D Graph hanno gia' la loro
    // finestra di CAPTURE); altrimenti la cattura e' quella comune (PlusServices).
    virtual bool ownsCapture(const Context&) const { return false; }
#endif
};

// Routes input to the active application, handles the global keys (MENU,
// SHIFT, long EXIT) and converts exceptions into fx-CG50 style error boxes.
class AppManager {
public:
    AppManager(Workspace& ws, Platform& platform);
#if FXAI_SERVICE_MEMSYS
    ~AppManager();
    PlusServices& services() noexcept { return *services_; }
#endif
    void add(App& app);
    void start();
    void key(const KeyEvent& event);                           // non lancia
    bool tick();
    void draw(gfx::Canvas& canvas);
    void open(AppId id);
    void home();
    AppId activeId() const noexcept { return activeId_; }
    App* active() const noexcept { return active_; }
    Context& context() noexcept { return ctx_; }
    bool errorShown() const noexcept { return !errorTitle_.empty(); }
    const std::string& errorTitle() const noexcept { return errorTitle_; }
    const std::string& errorDetail() const noexcept { return errorDetail_; }
    // Shows an fx-CG50 error box; the next key closes it.
    void showError(const std::string& what);
    // Allocation-free (pre-reserved buffers, long texts are cut): reporting an
    // out-of-memory error must never allocate.
    void showError(const char* what);
    bool needsFullRedraw() noexcept { const bool r = fullRedraw_; fullRedraw_ = false; return r; }

private:
    App* find(AppId id) const noexcept;
    void switchTo(App* app, AppId id);
    AppId setupReturn_{AppId::MainMenu};     // modalita' da cui si e' aperto il SET UP
    Context ctx_;
    App* apps_[AppCount]{};
    void keyEvent(const KeyEvent& event);
    App* launcher_{};
    App* unavailable_{};
    App* active_{};
    AppId activeId_{AppId::MainMenu};
    std::string errorTitle_, errorDetail_;
#if FXAI_SERVICE_MEMSYS
    std::unique_ptr<PlusServices> services_;
#endif
    bool fullRedraw_{true};
    gfx::Canvas* canvas_{};          // ultima schermata disegnata (PxlTest( la riusa come VRAM)
    friend class Context;
public:
    void setLauncher(App& launcher) noexcept { launcher_ = &launcher; }
    void setUnavailable(App& unavailable) noexcept { unavailable_ = &unavailable; }
    AppId requestedUnavailable() const noexcept { return requested_; }
private:
    AppId requested_{AppId::MainMenu};
};

} // namespace app
} // namespace fx
