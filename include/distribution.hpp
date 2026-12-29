#pragma once
// Nucleo della modalita' Distribution (solo Pimoroni Pico Plus 2 W).
// v1.32.0, parita' con il capitolo 18 della fx-CG50 (guida 3.60): otto
// distribuzioni con quattro Tail, calcolo di p, calcolo inverso, limiti del
// grafico, finestra automatica, modello del grafico (curva o barre), testo dei
// valori della formula, DETAIL, tabella dei valori (estensione EX-05), stato e
// sezione 0x0117 v2. In coda lo stato delle 24 funzioni della v1.18.0 (estensione
// EX-01), con il nucleo dist_core condiviso con il DIST di Statistics.
// Tabella di parita': docs/reports/ANALISI_FONTI_v1.32.0.md (DS-01...DS-81).
#include "dist_core.hpp"
#include "graph_model.hpp"
#include "step_task.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::dmode {
using dist::Family;
constexpr std::size_t kKinds = 24;                    // dist::KindCount
constexpr std::size_t kFamilies = dist::FamilyCount;

// Tail nell'ordine dei tasti F1-F4 (18-2): X<=, <=X<=, X>=, X= (solo discrete).
enum class Region : std::uint8_t { Left = 0, Central = 1, Right = 2, Point = 3 };
const char* regionText(Region r) noexcept;            // "(X≤)", "(≤X≤)", "(X≥)", "(X=)"
bool regionAllowed(Family f, Region r) noexcept;
// Ordine della schermata di scelta (18-1): Binomial, Normal, Poisson, Geometric,
// Hypergeometric, Student-t, chi^2, F.
Family familyAt(std::size_t row) noexcept;
std::size_t rowOf(Family f) noexcept;
std::size_t parCount(Family f) noexcept;
const char* parLabel(Family f, std::size_t i) noexcept;   // "Numtrial", "p", "λ", "n:df"...

// Valori di una distribuzione: conservati separatamente per ognuna (18-4).
struct Set {
    Region region{Region::Left};
    double x{0}, lower{0}, upper{0};
    std::array<double, 3> par{};
    std::uint8_t color{0};                            // GraphColor (Blue)
    bool operator==(const Set&) const = default;
};
Set defaults(Family f) noexcept;

// ---- calcoli (MathError con il motivo; gli argomenti non cambiano in caso di errore)
void checkParameters(Family f, const Set& s);         // dominio dei parametri e Lower <= Upper
void checkGraphLimits(Family f, const Set& s);        // limiti di 18-11
double probability(Family f, const Set& s);           // p della formula, con il Tail di s
bool canInverse(Family f, Region r) noexcept;         // 18-6, 18-7
Set inverse(Family f, const Set& s, double p);        // x (o Lower e Upper) da p
double support(Family f, const Set& s, bool upper) noexcept;   // estremi, anche infiniti
double pointValue(Family f, const Set& s, double x);  // P(X = x) o densita'

// ---- testi
using dist::fieldText;                                // valori della formula: sei caratteri, troncati (18-2, 18-7)
// Righe di DETAIL: i parametri mostrati, secondo Tail e distribuzione (18-2).
std::vector<const char*> details(Family f, Region r);

// ---- grafico
// Finestra dell'intero riquadro 320 x 282 di Graph (cosi' sfondo, PICTURE e BGV-WIN
// valgono anche in Graph): le prime kHeaderRows righe stanno sotto la formula.
constexpr int kHeaderRows = 36;
ViewWindow autoWindow(Family f, const Set& s);
struct Bar { double x{0}, p{0}; bool in{false}; };
struct Picture {
    Family family{Family::Binomial};
    Set set;                                          // valori con cui e' stato calcolato
    double p{0};
    ViewWindow window;
    std::vector<Bar> bars;                            // discrete
    std::vector<double> curve;                        // continue: densita' per colonna (NaN fuori dal grafico)
    double lo{0}, hi{0};                              // intervallo evidenziato (anche infinito)
};
constexpr int kColumns = 320;
// Calcolo completo di una schermata del grafico, a passi: controlli, inversa se
// richiesta, p, finestra, curva o barre. Il risultato si usa solo alla fine.
class PictureTask final : public step::Task {
public:
    PictureTask(Family f, const Set& s) { out_.family = f; out_.set = s; }
    PictureTask(Family f, const Set& s, double newP) : PictureTask(f, s) { inverse_ = true; wanted_ = newP; }
    void useWindow(const ViewWindow& w) { fixed_ = true; out_.window = w; }     // V-Window dello sfondo
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return total_; }
    std::size_t done() const override { return next_; }
    Picture take() { return std::move(out_); }
private:
    Picture out_;
    bool inverse_{false}, fixed_{false};
    double wanted_{0};
    int stage_{0};
    std::size_t next_{0}, total_{kColumns};
    double first_{0}, stride_{1};
};

// ---- tabella dei valori (EX-05)
struct TableSpec { double start{0}, end{0}, step{1}; };
constexpr std::size_t kMaxRows = 999;
struct Row { double x{0}, point{0}, lower{0}, upper{0}; };    // x, P(X=x) o densita', P(X<=x), P(X>=x)
TableSpec defaultTable(Family f, const Set& s);
std::size_t checkTable(const TableSpec& t);                   // numero di righe (MathError se non valida)
Row tableRow(Family f, const Set& s, double x);
class TableTask final : public step::Task {
public:
    TableTask(Family f, const Set& s, const TableSpec& t) : family_(f), set_(s), spec_(t), total_(checkTable(t)) { rows_.reserve(total_); }
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return total_; }
    std::size_t done() const override { return rows_.size(); }
    const std::vector<Row>& rows() const noexcept { return rows_; }
private:
    Family family_;
    Set set_;
    TableSpec spec_;
    std::size_t total_;
    std::vector<Row> rows_;
};

// ---- stato della modalita'
struct State {
    // Capitolo 18
    std::uint8_t row{0};                              // distribuzione evidenziata nella scelta
    std::array<Set, kFamilies> sets;                  // indice = Family
    GridMode grid{GridMode::Line};                    // SET UP propri (V6)
    AxesMode axes{AxesMode::Scale};
    bool label{true};
    bool bgWindow{false};                             // V-Window dello sfondo al posto di quella automatica (5-11)
    std::uint8_t shown{0};                            // striscia di eActivity: 0 scelta, 1 parametri, 2 grafico
    // Le 24 funzioni (EX-01, v1.18.0)
    std::uint8_t kind{1};                             // indice di dist::kindAt (iniziale: Normal C.D)
    std::array<std::vector<double>, kKinds> params{}; // vuoto = valori iniziali della funzione
    std::uint8_t tail{0};                             // Inverse Normal: Left, Right, Central
    bool listData{false};                             // Data: Variable / List
    std::uint8_t list1{0}, list2{1};                  // liste dei dati (indici 0..25)
    bool lowerZero{true};                             // v1.32.0: L.List = 0 nelle C.D discrete (6-59)
    std::uint8_t saveRes{0};                          // 0 None, k = List k
    bool hasResult{false};
    double lastResult{0};
    State();
    bool operator==(const State& o) const noexcept;
    Set& set(Family f) noexcept { return sets[static_cast<std::size_t>(f)]; }
    const Set& set(Family f) const noexcept { return sets[static_cast<std::size_t>(f)]; }
};
void reset(State& s);
// Parametri della funzione k (i valori iniziali di dist::paramSpecs se mai cambiati).
std::vector<double> paramsOf(const State& s, std::size_t kind);
// "" se valido, altrimenti il motivo.
std::string validate(const State& s);
void encode(const State& s, std::vector<std::uint8_t>& out);              // versione 2
void encodeV1(const State& s, std::vector<std::uint8_t>& out);            // solo le 24 funzioni (test di compatibilita')
// Versione 1 o 2; solo dati validi (numeri finiti, indici nei limiti, numero di parametri giusto); s invariato se false.
bool decode(State& s, const std::uint8_t* data, std::size_t size);
} // namespace fx::dmode
