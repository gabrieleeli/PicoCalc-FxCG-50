#pragma once
// Nucleo della modalita' Python (v1.17.0, Base; solo Pimoroni Pico Plus 2 W).
//
// MicroPython v1.24.1 (porta "embed", licenza MIT, third_party/micropython)
// gira come un LAVORO A PASSI: l'interprete esegue su una propria pila (una
// coroutine: ucontext sul PC, cambio di contesto Cortex-M33 sul dispositivo)
// e l'hook della VM gli fa restituire il controllo al ciclo del firmware ogni
// fetta di tempo, cosi' la tastiera e il display restano vivi. AC chiede un
// KeyboardInterrupt; input() sospende lo script finche' arriva una riga.
// L'heap di MicroPython e' separato da quello del firmware: 512 KB nella PSRAM
// (48 KB in SRAM senza PSRAM) e viene liberato all'uscita dalla modalita'.
// v1.22.0: import dei file .py (fornitore py::Files: cartella dello script,
// librerie di LIB/PY, moduli turtle e matplotl scritti in Python nella flash),
// nome del file negli errori e cornici dell'errore, righe d'errore marcate,
// tela di casioplot di 384 x 192 punti con le primitive private dei moduli.
#include "step_task.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace gfx { class Canvas; }

namespace fx::py {

constexpr std::size_t PsramHeapBytes = 512u * 1024u;
constexpr std::size_t SramHeapBytes = 48u * 1024u;
// Pila della coroutine e margine sotto il limite di MicroPython (RecursionError):
// sul dispositivo il margine copre il lancio dell'eccezione e gli IRQ, che usano
// la pila attiva; sul PC i sanitizer usano molta piu' pila negli intercettori.
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
constexpr std::size_t StackBytes = 24u * 1024u;
constexpr std::size_t StackMarginBytes = 4u * 1024u;
#else
constexpr std::size_t StackBytes = 64u * 1024u;
constexpr std::size_t StackMarginBytes = 16u * 1024u;
#endif
constexpr std::size_t ConsoleLines = 200;               // storia della SHELL (capitolo 17-14)
constexpr std::size_t ConsoleColumns = 509;             // riga del risultato; oltre si va a capo
constexpr std::size_t PromptColumns = 255;              // riga di comando della SHELL
constexpr int CanvasW = 384, CanvasH = 192;             // area di casioplot (x 0-383, y 0-191)
// v1.22.1: la tela ridotta di 5/6 sullo schermo (320 x 160) con la priorita'
// all'inchiostro: di ogni gruppo di punti vince quello piu' lontano dal bianco,
// cosi' le linee sottili restano; i punti bianchi non si disegnano. E' il ciclo
// caldo del disegno di casioplot: sta nel nucleo (-O2) e non nel controller
// python_app.cpp, compilato a -Os sulla Plus dalla v1.22.1.
constexpr int ReducedW = 320, ReducedH = 160;
void drawReduced(gfx::Canvas& c, const std::uint16_t* px, int ox, int oy);

enum class TextSize : std::uint8_t { Small, Medium, Large };
// Celle del testo di draw_string nella tela: Spleen 6x12, Unifont 8x16, Unifont ingrandito 12x24.
void textCell(TextSize size, int& advance, int& height) noexcept;
int textWidth(const std::string& utf8, TextSize size) noexcept;

// Disegno di casioplot (coordinate della tela 384 x 192).
class Canvas {
public:
    virtual ~Canvas() = default;
    virtual void setPixel(int x, int y, std::uint8_t r, std::uint8_t g, std::uint8_t b) = 0;
    virtual bool getPixel(int x, int y, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) = 0;
    virtual void drawString(int x, int y, const std::string& s, std::uint8_t r, std::uint8_t g, std::uint8_t b, TextSize size) = 0;
    virtual void clear() = 0;
    virtual void show() = 0;
    // v1.22.0, primitive private (casioplot._line, _rect, _turtle) per turtle e matplotl:
    // linea di Bresenham con lo spessore (pennello quadrato), rettangolo pieno, tartaruga sopra la tela
    virtual void line(int x0, int y0, int x1, int y1, std::uint8_t r, std::uint8_t g, std::uint8_t b, int width);
    virtual void fillRect(int x, int y, int w, int h, std::uint8_t r, std::uint8_t g, std::uint8_t b);
    virtual void turtle(double x, double y, double heading, bool visible, std::uint8_t r, std::uint8_t g, std::uint8_t b) {
        (void)x; (void)y; (void)heading; (void)visible; (void)r; (void)g; (void)b;
    }
};

// Fornitore dei file per import. I percorsi sono quelli di sys.path: "" e' la
// cartella dello script ("util.py", "pacchetto/__init__.py"), "/lib/<nome>/..."
// le librerie; "/builtin/..." (turtle, matplotl) lo serve la sessione.
class Files {
public:
    enum class Kind : std::uint8_t { None, File, Dir };
    virtual ~Files() = default;
    virtual Kind stat(const std::string& path) = 0;
    virtual bool read(const std::string& path, std::string& out) = 0;
};
// Sorgente dei moduli scritti in Python (src/python_modules/*.py, nella flash): nullptr se non c'e'.
const char* builtinModuleSource(const std::string& name) noexcept;
const std::vector<std::string>& builtinModuleNames();

// Una cornice dell'ultimo errore: file e riga, dalla piu' interna.
struct ErrorFrame {
    std::string file;
    int line{0};
};

enum class Outcome : std::uint8_t { Ok, Exception, Interrupted, Exit };

// L'interprete. Uno solo alla volta (MicroPython ha uno stato globale).
class Session final : public step::Task {
public:
    using Clock = std::function<std::uint32_t()>;
    // Prepara heap e pila (std::bad_alloc se la memoria non basta).
    Session(Clock clock, Canvas* canvas);
    ~Session() override;
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
    static bool active() noexcept;                   // una sessione esiste
    std::size_t heapBytes() const noexcept { return heapBytes_; }
    // v1.22.0: file per import e sys.path (prima di runScript/runLine; vale dal lavoro seguente).
    void setFiles(Files* files) noexcept;
    void setSysPath(std::vector<std::string> path);
    // Avvia l'esecuzione di uno script (file, con il nome che compare negli errori) o di una riga della SHELL.
    void runScript(const std::string& source, const std::string& name = "<stdin>");
    void runLine(const std::string& source);
    // Una riga della SHELL e' completa o serve un'altra riga (blocchi con ':').
    bool needsMoreInput(const std::string& text) const;
    bool running() const noexcept { return state_ == State::Running || state_ == State::WaitingInput; }
    bool waitingInput() const noexcept { return state_ == State::WaitingInput; }
    void provideInput(const std::string& line);      // riga per input()
    // v1.22.0 (17-17): inizializza la SHELL: un interprete nuovo (variabili, funzioni e moduli
    // importati si perdono), la console resta. Solo a riposo; false se non e' riuscito.
    bool restart();
    void interrupt() noexcept;                       // AC: KeyboardInterrupt
    Outcome outcome() const noexcept { return outcome_; }
    // step::Task: esegue fino alla fine della fetta di tempo.
    bool step(step::Budget& budget) override;
    void cancelled() override { interrupt(); }
    // Console: testo scritto da print() e dagli errori (righe d'errore marcate: consoleError).
    const std::vector<std::string>& console() const noexcept { return lines_; }
    bool consoleError(std::size_t line) const noexcept { return line < kinds_.size() && kinds_[line] != 0; }
    void clearConsole() { lines_.assign(1, std::string()); kinds_.assign(1, 0); cols_ = 0; }
    void write(const char* s, std::size_t n);
    void setErrorOutput(bool on) noexcept { errorOut_ = on; }
    // Cornici dell'ultimo errore (vuote dopo un lavoro senza errori).
    const std::vector<ErrorFrame>& errorFrames() const noexcept { return frames_; }
    void noteErrorFrame(const std::string& file, int line) { frames_.push_back(ErrorFrame{file, line}); }
    std::uint32_t clockNow() const { return clock_ ? clock_() : 0u; }
    // Interne (chiamate dalla colla C).
    struct Impl;
private:
    enum class State : std::uint8_t { Idle, Running, WaitingInput };
    std::unique_ptr<Impl> impl_;
    Clock clock_;
    std::size_t heapBytes_{0};
    State state_{State::Idle};
    Outcome outcome_{Outcome::Ok};
    std::vector<std::string> lines_;
    std::vector<std::uint8_t> kinds_;
    std::size_t cols_{0};                            // caratteri dell'ultima riga
    std::vector<ErrorFrame> frames_;
    bool errorOut_{false};
    friend struct Impl;
};

// Stato della modalita' nel workspace (sezione 0x0114, versione 2 dalla v1.22.0; la 1 si legge).
struct State {
    std::string folder;                              // cartella dell'elenco, relativa a CODE/PY ("" = CODE/PY)
    std::string lastScript;                          // ultimo script aperto, relativo a CODE/PY
    bool migrationOffered{false};                    // migrazione di PICOCALC/PY gia' proposta
    bool operator==(const State& o) const noexcept {
        return folder == o.folder && lastScript == o.lastScript && migrationOffered == o.migrationOffered;
    }
};
void reset(State& s);
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);

} // namespace fx::py
