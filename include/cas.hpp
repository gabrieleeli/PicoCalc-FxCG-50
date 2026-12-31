#pragma once
// CAS (v1.33.0, solo Pimoroni Pico Plus 2 W): calcolo simbolico con il motore Giac.
// docs/reports/PROGETTO_CAS.md, docs/CAS.md.
//
// Questa e' l'unica interfaccia: chi la usa vede testo, mai oggetti di Giac.
#include "cas_port.hpp"
#include "cas_state.hpp"
#include "cas_verify.hpp"
#include "coroutine.hpp"
#include "step_task.hpp"
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace fx { class CalculatorMemory; struct CalcValue; }
namespace fx::cas {

using port::Stop;

// Pila della coroutine di calcolo: 48 KB di SRAM sulla scheda (misurati fino a 14 KB);
// sul PC le cornici a 64 bit e senza ottimizzazione sono piu' grandi.
constexpr std::size_t StackBytes = sizeof(void*) == 8 ? 512u * 1024u : 48u * 1024u;
constexpr std::size_t StackReserve = sizeof(void*) == 8 ? 64u * 1024u : 8u * 1024u;   // sotto: Stack ERROR (tools/cas_probe: oltre il controllo al piu' 4,2 KB)
constexpr std::uint32_t DefaultTimeMs = 120000;                                        // poi Time Out

// Messaggio mostrato per un arresto ("Memory ERROR: ...").
const char* stopMessage(Stop stop) noexcept;

// Un lavoro qualsiasi del CAS su una pila sua, a passi: ogni step() riprende la coroutine
// finche' il tempo del passo non e' finito. AC (cancelled) lo ferma dal primo punto in cui
// Giac chiede se deve continuare, e la coroutine finisce sempre prima di essere distrutta.
class Job : public step::Task {
public:
    using Body = std::function<void()>;
    // clock: millisecondi, per il limite di tempo (senza orologio nessun limite).
    explicit Job(Body body, step::Clock clock = {}, std::uint32_t timeMs = DefaultTimeMs);
    ~Job() override;
    bool step(step::Budget& budget) override;        // rilancia le eccezioni del corpo (non gli arresti)
    void cancelled() override;
    bool finished() const noexcept { return finished_; }
    Stop stopped() const noexcept { return stop_; }  // perche' il corpo si e' fermato
    std::size_t stackPeak() const noexcept { return stackPeak_; }

    // Dal corpo di un lavoro: un punto dei nostri cicli in cui fermarsi o cedere il controllo.
    static void checkpoint();
    [[noreturn]] static void stackExhausted();       // guardStack() (cas_expr.hpp): la pila e' finita
    // Dopo un StopError preso dal corpo: vero (e si continua con un motore nuovo) se era la
    // memoria, la pila o un numero troppo grande; AC e il tempo scaduto fermano sempre tutto.
    static bool recover() noexcept;
    // Dal corpo di un lavoro: un comando di Giac. Un arresto lancia port::detail::StopError.
    static port::Reply run(const std::string& command, const port::Settings& settings);
    // Come run, ma un arresto per pila, memoria o numero troppo grande torna in reply.stop e il
    // lavoro continua (il motore riparte da solo); AC e tempo scaduto lanciano sempre.
    // most (v1.35.0): quante richieste di arresto lasciare al motore, 0 = senza tetto; finite,
    // reply.stop e' TooBig. Certe semplificazioni facoltative di Giac non arrivano in fondo.
    static port::Reply attempt(const std::string& command, const port::Settings& settings, std::uint32_t most = 0);
private:
    static void entry(void* self);
    static Stop poll(void* self);
    Stop ask();
    void finish() noexcept;
    Body body_;
    step::Clock clock_;
    std::uint32_t timeMs_, started_{0};
    std::unique_ptr<coro::Coroutine> coroutine_;
    step::Budget* budget_{nullptr};
    std::exception_ptr error_;
    Stop stop_{Stop::None}, request_{Stop::None};
    std::size_t stackPeak_{0};
    std::uint32_t allowance_{0};                     // richieste rimaste al comando facoltativo in corso
    bool finished_{false};
};

// ---------------------------------------------------------------- calcolo
// Una funzione di x come testo per Graph, Table o una riga Y; "" se quel parser non la legge
// con gli stessi valori.
std::string graphText(const E& f, const std::string& x, const Env& env);
// Un calcolo della modalita' CAS. La sessione non viene toccata: il risultato si legge alla
// fine e lo applica il chiamante; con AC o con un errore resta tutto com'era.
class EvalTask final : public step::Task {
public:
    EvalTask(std::string input, const Memory& memory, const Options& options, step::Clock clock = {}, std::string variable = {},
             std::uint32_t timeMs = DefaultTimeMs);
    bool step(step::Budget& budget) override { return job_.step(budget) ? (finish(), true) : false; }
    void cancelled() override { job_.cancelled(); finish(); }
    const Result& result() const noexcept { return result_; }
    std::size_t stackPeak() const noexcept { return job_.stackPeak(); }
private:
    void run();
    void finish();
    std::string input_, variable_;
    Memory memory_;
    Options options_;
    Result result_;
    bool finished_{false};
    Job job_;
};

// Il motore e' uno solo e sta aperto finche' la modalita' e' aperta. Dopo un arresto va
// rimesso a nuovo: lo fa il calcolo successivo.
class Engine {
public:
    static void open();                              // std::bad_alloc se manca la memoria
    static void close() noexcept;                    // tutta la memoria torna
    static bool isOpen() noexcept;
    static void markDirty() noexcept;                // un calcolo si e' fermato a meta'
    static void configure(const port::Config& config) noexcept;   // tetto della memoria (test)
};

// ---------------------------------------------------------------- collegamenti (v1.34.0, cas_link.cpp)
// Un'espressione della calcolatrice (una riga di Graph, l'equazione del Solver) come testo del
// CAS: le memorie A-Z diventano il loro valore. Vuoto, con il motivo, se il CAS non la legge con
// gli stessi valori.
struct Imported { std::string text, replaced, why; };      // replaced: "A=2, B=1/3"
Imported importFunction(const std::string& text, const char* variable, const CalculatorMemory& memory, bool radians = false);   // radians: Geometry
std::string casVariable(const std::string& name);          // il nome della variabile scelta nel CAS (X -> x)
// solve(P(x) op 0,x), system(...) e k0x²+k1xy+k2y²+k3x+k4y+k5=0
std::string polynomialText(const std::vector<std::string>& coefficients, const char* op);
std::string systemText(const std::vector<std::string>& rows, const std::vector<std::string>& unknowns);
std::string curveText(const double k[6]);
std::string importMatrix(const CalcValue& m);              // [[1,2][3,4]], con le forme esatte
// Solo matrici di numeri reali; altrimenti falso e il motivo da mostrare.
bool exportMatrix(const std::string& canonical, CalcValue& out, std::string& why);

// ---------------------------------------------------------------- da fuori della modalita' (v1.34.0)
// Falso in Examination: allora ogni calcolo risponde con questo testo, da qualunque strada
// arrivi (modalita', eActivity, Python, Program, collegamenti).
bool allowed() noexcept;
extern const char* const BlockedText;

// Il motore per la durata di un oggetto: aperto se non lo era gia', richiuso alla fine.
class Lease {
public:
    Lease();                                         // std::bad_alloc se manca la memoria
    ~Lease();
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;
private:
    bool opened_{false};
};
// Un comando intero, a passi: `pause` si chiama tra un passo e l'altro (chi chiama cede il
// controllo al ciclo del firmware) e risponde vero se l'utente ha premuto AC.
Result runCommand(const std::string& input, const Options& options, const Memory& memory, const std::function<bool()>& pause, step::Clock clock = {}, std::uint32_t timeMs = DefaultTimeMs);

} // namespace fx::cas
