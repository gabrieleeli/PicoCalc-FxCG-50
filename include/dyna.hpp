#pragma once
// Nucleo di Dyna Graph (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base
// (una funzione propria con un coefficiente). v1.26.0: parita' con le sezioni
// 5-42...5-44 del manuale fx-CG50 v3.60 (descrizione del comportamento, nessun
// codice copiato) — voci DG-01...DG-40 di docs/reports/ANALISI_FONTI_v1.26.0.md:
//  * la funzione e' una riga Y1-Y20 della lista di Graph (condivisa), con la
//    selezione propria di Dyna (D SelOn/D SelOff) e i tipi Y=, r=, Param;
//  * i sette tipi BUILT-IN; i coefficienti sono le variabili A-Z della memoria,
//    la Dynamic Var e' legata solo nel calcolo (Plot::bindName);
//  * Start/End/Pitch (VARS › DYNA), al piu' 100 grafici;
//  * ordine dei disegni: avanti e indietro, senza fine (Cont) o 10 disegni
//    (Stop); Stop&Go con EXE e con i valori seguente/precedente;
//  * ogni grafico campionato a passi (StepTask) da graph::sampleStep, anche
//    con Y=Draw Speed High (una colonna si' e una no) e conservato nella cache
//    dei fotogrammi (Locus: i grafici restano sovrapposti);
//  * Dynamic Graph Memory: un insieme di condizioni (STORE / RECALL);
//  * codifica della sezione 0x0105 v2 (v1 letta) e dei file .pcdyna v2 (v1 letti).
#include "graph_engine.hpp"
#include "graph_model.hpp"
#include "step_task.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace fx {
class CalculatorMemory;
}

namespace fx::dyna {
constexpr std::size_t MaxFrames = 100;                 // Range ERROR oltre (ANALISI Q5)
constexpr int StopDraws = 10;                          // Dynamic Type Stop: arresto dopo 10 disegni (1-37)
constexpr std::uint16_t SectionVersion = 2;            // sezione 0x0105
constexpr std::uint16_t FileVersion = 2;               // .pcdyna
constexpr std::size_t MaxText = 255;                   // testo di una funzione nella memoria e nei file
constexpr int Lines = static_cast<int>(MaxGraphFunctions);

// Velocita' (5-42 passo 8). I valori 0..2 sono quelli della v1.17.0; StopGo e' nuovo.
enum class Speed : std::uint8_t { Slow = 0, Normal = 1, Fast = 2, StopGo = 3 };
constexpr std::uint8_t SpeedCount = 4;
// Pausa dopo ogni grafico: Slow = meta' della Normal, Fast = il doppio (Q6). Stop&Go: 0 (aspetta EXE).
std::uint32_t frameDelayMs(Speed s) noexcept;
const char* speedName(Speed s) noexcept;               // "Stop&Go", "Slow", "Normal", "Fast"
enum class DrawSpeed : std::uint8_t { Norm = 0, High = 1 };   // Setup "Y=Draw Speed" (5-44)

// ---- BUILT-IN (5-42 nota 1): sette tipi, nell'ordine della lista.
constexpr int BuiltinCount = 7;
const char* builtinText(int i) noexcept;               // testo lineare di Y= ("A*x+B"...), "" fuori dall'intervallo
const char* builtinLabel(int i) noexcept;              // "Y=Ax+B"...

// ---- Dynamic Graph Memory (5-44, Q3): un insieme di condizioni.
struct Coefficient {
    char name{'A'};
    double value{0};
    bool operator==(const Coefficient&) const = default;
};
struct Memory {
    int line{0};                                       // riga d'origine (0..19)
    GraphType type{GraphType::Y};
    std::string expr, expr2;                           // expr2: Yt di Param
    std::uint8_t color{0};
    LineStyle style{LineStyle::Normal};
    char variable{'A'};                                // Dynamic Var
    std::vector<Coefficient> coefficients;             // valori delle variabili A-Z della funzione
    double start{1}, end{5}, pitch{1};
    Speed speed{Speed::Normal};
    bool stop{false};                                  // Dynamic Type Stop
    bool locus{false};
    DrawSpeed drawSpeed{DrawSpeed::Norm};
    ViewWindow view{};
    bool operator==(const Memory&) const = default;
};

// ---- stato della modalita' (sezione 0x0105).
struct State {
    char variable{'A'};                                // Dynamic Var (D Var)
    bool loop{true};                                   // Dynamic Type: true Cont, false Stop
    Speed speed{Speed::Normal};
    bool locus{false};                                 // Setup Locus
    DrawSpeed drawSpeed{DrawSpeed::Norm};              // Setup Y=Draw Speed
    std::uint32_t select{0};                           // bit i: Yi+1 selezionata per Dyna (D SelOn)
    std::uint8_t line{0};                              // riga evidenziata della lista
    bool memoryUsed{false};
    Memory memory;                                     // Dynamic Graph Memory
    // Funzione propria della v1.17.0 (sezione v1, .pcdyna v1) non ancora
    // messa nella lista (adoptLegacy); vuota dopo l'adozione.
    std::string legacy;
    // Non salvato: DrawDyna chiede alla Run-Matrix di aprire il disegno (Q14).
    bool drawRequest{false};
    bool operator==(const State& o) const noexcept {
        return variable == o.variable && loop == o.loop && speed == o.speed && locus == o.locus && drawSpeed == o.drawSpeed &&
               select == o.select && line == o.line && memoryUsed == o.memoryUsed && (!memoryUsed || memory == o.memory) &&
               legacy == o.legacy;
    }
};
void reset(State& s);
// Codifica della sezione (e della parte delle strisce): primo byte = versione
// del formato (1 o 2). decode accetta le due versioni (version e' quella della
// sezione nel record, <= SectionVersion); false: dati non validi.
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, std::uint16_t version, const std::uint8_t* data, std::size_t size);
bool decode(State& s, const std::uint8_t* data, std::size_t size);

// ---- funzioni della lista
// Y=, r=, Param: i tipi che Dyna disegna (8-55, menu TYPE dei programmi).
constexpr bool drawable(GraphType t) noexcept { return t == GraphType::Y || t == GraphType::Polar || t == GraphType::Param; }
bool selected(const State& s, int line) noexcept;
void setSelected(State& s, int line, bool on) noexcept;
// Coefficienti della funzione (lettere A-Z diverse dalla sua variabile), in
// ordine alfabetico; Param: di Xt e Yt insieme. Lancia SyntaxError se non si legge.
std::string coefficientsOf(const GraphFunction& f);
// Controllo prima del disegno (α-3, 5-42): riga della funzione selezionata.
// Lancia MathError: "No item is selected", "Too Many Functions", "Invalid graph
// type", "No Variable" (nessun coefficiente o Dynamic Var assente).
int check(const State& s, const std::array<GraphFunction, MaxGraphFunctions>& functions);
// v1.17.0 → v1.26.0: mette la funzione propria nella prima riga vuota (o in
// Y20), come Y=, e la seleziona da sola. Vero se ha cambiato qualcosa.
bool adoptLegacy(State& s, std::array<GraphFunction, MaxGraphFunctions>& functions);

// ---- intervallo (Q5)
// Valori del coefficiente: k-esimo = start + k*pitch. Lancia MathError:
// "Argument ERROR" con pitch nullo o di segno sbagliato, "Range ERROR" oltre MaxFrames.
std::vector<double> frameValues(double start, double end, double pitch);

// ---- ordine dei disegni (DG-18...DG-20)
class Sequence {
public:
    Sequence() = default;
    Sequence(std::size_t frames, bool stopAfterTen) noexcept : n_(frames), stop_(stopAfterTen) {}
    std::size_t current() const noexcept { return cur_; }
    int draws() const noexcept { return draws_; }      // grafici mostrati (il primo conta 1)
    bool finished() const noexcept { return stop_ && draws_ >= StopDraws; }
    // Grafico seguente nell'ordine avanti e indietro; false (fermo) se Stop ha finito.
    bool advance() noexcept;
    // Stop&Go: valore seguente / precedente, fermi agli estremi (non contano come ordine).
    void next() noexcept;
    void previous() noexcept;
    void restart() noexcept { cur_ = 0; dir_ = 1; draws_ = 1; }
private:
    std::size_t n_{1}, cur_{0};
    int dir_{1}, draws_{1};
    bool stop_{false};
};

// ---- un grafico (fotogramma)
// Plot della funzione con il coefficiente legato (bindName = variabile in
// minuscolo). Param: Xt e Yt. Lancia SyntaxError se il testo non si legge.
graph::Plot framePlot(const graph::GraphEngine& engine, const GraphFunction& f, char variable, double value);
// Calcolo a passi di un grafico in punti di schermo con graph::sampleStep: con
// Y=Draw Speed High un Y= si campiona come curva parametrica (x, f(x)) con passo
// 2·Xdot, cioe' una colonna si' e una no (5-44). Un'unita' = una valutazione.
class FrameTask final : public step::Task {
public:
    FrameTask(const graph::GraphEngine& engine, graph::Plot plot, const graph::Viewport& vp, DrawSpeed speed, bool plotOnly,
              std::size_t limit);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return total_; }
    std::size_t done() const override { return curve_.next; }
    bool finished() const noexcept { return curve_.done || curve_.next >= total_; }
    const graph::Curve& curve() const noexcept { return curve_; }
    graph::Curve takeCurve() { return std::move(curve_); }
    void runAll();
private:
    const graph::GraphEngine& engine_;
    bool high_;
    graph::Plot plot_;
    graph::Viewport vp_;
    bool plotOnly_;
    std::size_t total_{0};
    graph::Curve curve_;
};
// Numero di valutazioni di un grafico (Y=: colonne o meta'; r=, Param: passi di Tθ).
std::size_t frameSamples(const graph::Plot& plot, const graph::Viewport& vp, DrawSpeed speed);
// Valore della variabile (x, θ o T) della valutazione k.
double frameParameter(const graph::Plot& plot, const graph::Viewport& vp, DrawSpeed speed, std::size_t k);

// ---- cache dei fotogrammi (Q1, Q2) e Locus (DG-29)
struct Frame {
    std::vector<std::int16_t> xy;                      // punti di schermo, x == graph::PenUp spezza la linea
    bool ready{false}, truncated{false};
};
class FrameCache {
public:
    // Svuota la cache se la chiave (hash delle condizioni) e' cambiata.
    void prepare(std::uint64_t key, std::size_t frames);
    std::uint64_t key() const noexcept { return key_; }
    std::size_t size() const noexcept { return frames_.size(); }
    // Punti concessi a un grafico: il totale di graph::maxTotalCurvePoints() diviso tra i grafici.
    std::size_t limitPerFrame() const noexcept;
    bool ready(std::size_t i) const noexcept { return i < frames_.size() && frames_[i].ready; }
    const Frame& frame(std::size_t i) const { return frames_.at(i); }
    void store(std::size_t i, graph::Curve&& curve);
    std::size_t points() const noexcept;              // coppie x,y conservate
    // Locus: grafici da mostrare insieme al corrente (tutti quelli gia' disegnati, in ordine).
    std::vector<std::size_t> locus(std::size_t current) const;
    void markDrawn(std::size_t i);
    void restart() { drawn_.assign(frames_.size(), false); }   // un disegno nuovo: il Locus ricomincia
    void clear() noexcept { frames_.clear(); drawn_.clear(); key_ = 0; }
private:
    std::uint64_t key_{0};
    std::vector<Frame> frames_;
    std::vector<bool> drawn_;
};
// Chiave delle condizioni di un disegno (funzione, coefficiente, valori della
// memoria usati, intervallo, V-Window, Y=Draw Speed, Draw Type).
std::uint64_t conditionsKey(const GraphFunction& f, char variable, const std::vector<Coefficient>& coefficients, double start,
                            double end, double pitch, const ViewWindow& view, DrawSpeed speed, bool plotOnly);

// ---- Dynamic Graph Memory (DG-33, DG-34)
// Condizioni attuali della riga `line` (coefficienti dalla memoria A-Z).
Memory capture(const State& s, int line, const GraphFunction& f, const CalculatorMemory& memory, double start, double end, double pitch,
               const ViewWindow& view);
// Rimette le condizioni: riga (selezionata da sola), coefficienti nella memoria, V-Window, intervallo, Setup.
void apply(const Memory& m, State& s, std::array<GraphFunction, MaxGraphFunctions>& functions, CalculatorMemory& memory, double& start,
           double& end, double& pitch, ViewWindow& view);
std::string validate(const Memory& m);                 // "" se valida

// ---- file .pcdyna (DG-39): v2 = una Dynamic Graph Memory (i primi 4 byte
// 02 00 FF FF la distinguono); v1 = sezione v1 + Start/End/Pitch (il primo u32
// e' la lunghezza della sezione, quindi il quarto byte e' 0). Un v1 diventa una
// Memory con la funzione propria come Y= nella riga 0 (il controller la mette
// nella riga evidenziata) e la Dynamic Var della sezione; decodeFile accetta
// solo dati validi.
std::vector<std::uint8_t> encodeFile(const Memory& m);
bool decodeFile(const std::uint8_t* data, std::size_t size, Memory& out);
} // namespace fx::dyna
