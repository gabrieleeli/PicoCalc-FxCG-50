#pragma once
// Nucleo di Conic Graphs (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita'
// Base con sei modelli cartesiani. v1.27.0: parita' con la fx-CG50 (manuale
// 5-48/5-49, 5-59...5-61, Modify 5-36...5-38; voci CG-01...CG-75 di
// docs/reports/ANALISI_FONTI_v1.27.0.md): i 30 modelli delle liste RECT (9),
// POL (15) e PARAM (6), i coefficienti per lettera con le condizioni, la forma
// canonica di ogni modello sopra il modulo comune fx::conicmath (lo stesso di
// Geometry, invariato), i rami per il disegno, G-Solve per tipo della curva,
// le intercette, i passi di Modify, la forma di Graph per COPY e le codifiche
// della sezione 0x0108 e del .pcconic (v2, la v1 della v1.17.0 si legge).
// Nessuna interfaccia e nessun parser qui: i valori arrivano gia' calcolati
// dal motore unico; gli angoli (C di L7, θ e T mostrati) sono nell'unita'
// del Setup, convertita in radianti con `angleScale` (radianti per unita').
#include "conic_math.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::conic {

constexpr std::uint16_t SectionVersion = 2;          // sezione 0x0108
constexpr std::uint16_t FileVersion = 2;             // .pcconic

// ---- tipi di funzione e modelli (ANALISI_FONTI_v1.27.0 §2)
enum class Kind : std::uint8_t { Rect = 0, Polar = 1, Param = 2 };
constexpr std::size_t KindCount = 3;
enum class Model : std::uint8_t {
    // RECT (F1)
    R1 = 0,   // X=A(Y-K)²+H
    R2,       // X=AY²+BY+C
    R3,       // Y=A(X-H)²+K
    R4,       // Y=AX²+BX+C
    R5,       // (X-H)²+(Y-K)²=R²
    R6,       // AX²+AY²+BX+CY+D=0
    R7,       // (X-H)²/A²+(Y-K)²/B²=1
    R8,       // (X-H)²/A²-(Y-K)²/B²=1
    R9,       // (Y-K)²/A²-(X-H)²/B²=1
    // POL (F2)
    L1, L2, L3, L4,        // parabole R=EP/(1-Ecosθ), (1+Ecosθ), (1-Esinθ), (1+Esinθ) con E=1
    L5,                    // R=2Acosθ
    L6,                    // R=2Asinθ
    L7,                    // A²=B²+R²-2BRcos(θ-C)
    L8, L9, L10, L11,      // ellissi (0<E<1), stesso ordine delle parabole
    L12, L13, L14, L15,    // iperboli (E>1)
    // PARAM (F3)
    P1,       // X=H+AT², Y=K+T
    P2,       // X=H+T, Y=K+AT²
    P3,       // X=H+RcosT, Y=K+RsinT
    P4,       // X=H+AcosT, Y=K+BsinT
    P5,       // X=H+A/cosT, Y=K+BtanT
    P6,       // X=H+BtanT, Y=K+A/cosT
    Count
};
constexpr std::size_t ModelCount = static_cast<std::size_t>(Model::Count);   // 30
Kind kindOf(Model m) noexcept;
int countOf(Kind k) noexcept;                        // 9, 15, 6
Model modelAt(Kind k, int index) noexcept;           // index nella lista del tipo (0...)
int indexOf(Model m) noexcept;                       // posizione nella lista del suo tipo
const char* kindName(Kind k) noexcept;               // "RECT", "POL", "PARAM"

// Tipo della curva di un modello (dal nucleo: anche per POL e PARAM).
enum class Curve : std::uint8_t { Parabola = 0, Circle, Ellipse, Hyperbola };
Curve curveOf(Model m) noexcept;
const char* curveName(Curve c) noexcept;             // "parabola", "circonferenza"...

// Formula da mostrare (UTF-8 lineare, "X=A(Y-K)²+H") e le sue parti per il
// motore matematico (sintassi del parser: membro sinistro, destro e, per
// PARAM, la seconda equazione): 2 o 4 testi.
const char* formula(Model m) noexcept;
int formulaParts(Model m, const char* out[4]) noexcept;

// ---- coefficienti: un valore per lettera, condiviso da tutti i modelli (Q2)
constexpr std::size_t LetterCount = 9;
constexpr char kLetters[LetterCount + 1] = "ABCDEHKPR";
int letterIndex(char c) noexcept;                    // -1 se non e' una lettera dei coefficienti
// Lettere del modello nell'ordine della schermata ("AKH", "HKR", "ABKH", "EP"...).
const char* letters(Model m) noexcept;
// Lettera fissa (E=1 delle parabole polari L1-L4): mostrata, non modificabile.
bool fixedLetter(Model m, char c) noexcept;
// Lettere modificabili (letters() meno quelle fisse).
std::string editableLetters(Model m);
// Condizione mostrata accanto alla lettera ("(A≠0)", "(0<E<1)") o nullptr;
// condizione congiunta su una riga propria (R6) o nullptr.
const char* condition(Model m, char c) noexcept;
const char* jointCondition(Model m) noexcept;

constexpr std::size_t ColorCount = 7;                // i sette colori di Graph (FORMAT)

struct State {
    Kind kind{Kind::Rect};
    std::array<std::uint8_t, KindCount> row{{0, 0, 0}};      // riga scelta della lista di ogni tipo
    std::array<double, LetterCount> value{};                  // A B C D E H K P R
    double step{1};                                           // Step di Modify (> 0)
    std::uint8_t color{0};                                    // indice dei colori di Graph (0 = Blue, FORMAT)
    bool drawn{false};                                        // grafico disegnato (striscia «Conics Graph»)
    Model model() const noexcept { return modelAt(kind, row[static_cast<std::size_t>(kind)]); }
    double get(char c) const noexcept;
    void set(char c, double v) noexcept;
    bool operator==(const State& o) const noexcept {
        return kind == o.kind && row == o.row && value == o.value && step == o.step && color == o.color && drawn == o.drawn;
    }
};
void reset(State& s);
// Sceglie il modello (tipo e riga della sua lista).
void select(State& s, Model m) noexcept;

// "" se i valori del modello rispettano le condizioni, altrimenti
// "Math ERROR: (A≠0)" con la prima condizione violata (Q4).
std::string check(const State& s);
std::string check(Model m, const std::array<double, LetterCount>& values);

// ---- forma canonica e quadrica (dopo check; false se non valida)
bool canonicalOf(const State& s, double angleScale, conicmath::Canonical& out) noexcept;
bool quadricOf(const State& s, double angleScale, conicmath::Quadric& out) noexcept;

// ---- rami per il disegno (Q6): parametro scelto dal nucleo, curva intera
// che copre la finestra; le iperboli hanno due rami.
struct Branch { double t0, t1, dt; };
constexpr int SamplesPerBranch = 400;
std::vector<Branch> branches(const State& s, double angleScale, double xmin, double xmax, double ymin, double ymax);
bool point(const State& s, double angleScale, std::size_t branch, double t, double& x, double& y) noexcept;
// Valori del TRACE nel punto (x, y) della curva (Q8): POL R e θ (nell'unita'
// dell'angolo, θ in [0, giro)), PARAM T (idem per gli angoli).
struct TraceValues { double r{0}, theta{0}, t{0}; };
TraceValues traceValues(const State& s, double angleScale, double x, double y) noexcept;

// ---- G-Solve (5-59...5-61)
enum class Solve : std::uint8_t { Focus = 0, Vertex, Length, Eccentricity, Directrix, Symmetry, XIntercept, YIntercept, Center, Radius, Asymptote };
const char* solveName(Solve s) noexcept;             // "FOCUS", "VERTEX", "LENGTH", "e", "DIRECTX", ...
std::vector<Solve> solveMenu(Curve c);               // voci del tipo, nell'ordine del manuale
struct Item {
    enum class Shape : std::uint8_t { Point, Value, Line } shape{Shape::Point};
    double x{0}, y{0};                               // Point
    double value{0};                                 // Value (L=, e=, R=)
    conicmath::Line line{};                          // Line (direttrice, asse, asintoto)
};
struct Result {
    Solve what{Solve::Focus};
    std::vector<Item> items;                         // ← → tra i risultati
};
// Lancia MathError: condizione violata, voce non del tipo della curva,
// "Math ERROR: Not Found" (intercette).
Result solve(const State& s, double angleScale, Solve what);
// Retta come testo: "X=…" (verticale), "Y=…" (orizzontale), "Y=mX+q".
struct LineForm { bool vertical{false}; double m{0}, q{0}, x{0}; };
LineForm lineForm(const conicmath::Line& l) noexcept;

// ---- Modify (5-36...5-38)
constexpr std::size_t ModifyMaxVariables = 5;
// "" o "Too Many Variables" (oltre cinque) / "Requires one variable expression." (nessuna).
std::string modifyCheck(std::size_t variables);
// ±Step sulla lettera: false (e `err`) se la condizione sarebbe violata, valore invariato.
bool modifyStep(State& s, char letter, int direction, std::string& err);
// Valore scritto: false (e `err`) se la condizione sarebbe violata.
bool modifySet(State& s, char letter, double value, std::string& err);
// "" o "Math ERROR: Step > 0".
std::string checkStep(double step);

// ---- COPY verso la lista di Graph (Q14)
enum class GraphForm : std::uint8_t { Y = 0, X, Polar, Param };
struct GraphCopy { GraphForm form{GraphForm::Y}; std::string expr, expr2; };   // expr2: Yt per Param
GraphCopy graphCopy(const State& s, double angleScale);

// ---- sezione 0x0108 e .pcconic: primo byte = versione (1 della v1.17.0, 2)
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);
bool decode(State& s, std::uint16_t sectionVersion, const std::uint8_t* data, std::size_t size);
} // namespace fx::conic
