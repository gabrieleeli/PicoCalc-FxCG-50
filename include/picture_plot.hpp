#pragma once
// Nucleo di Picture Plot (solo Pimoroni Pico Plus 2 W).
// v1.17.0: modalita' Base (sfondo, punti, regressione, .pcplot v1).
// v1.30.0: parita' con il capitolo 15 del manuale fx-CG50 (descrizione del
// comportamento, nessun codice copiato) — docs/PICTURE_PLOT.md, voci
// PP-01...PP-112 di docs/reports/ANALISI_FONTI_v1.30.0.md:
//  * immagine (.pcpict) o flipbook (.pcbook, fino a 30 fotogrammi) con i dati
//    di Picture Plot nel file compagno .pcplot v2 accanto (risposta D-1);
//  * punti con colore proprio (fino a 999 su un'immagine, uno per fotogramma
//    su un flipbook), UNDO che rimette, salti 1-9, EDIT, Plot List con il
//    tempo T = Start + k*Step, STORE e RECALL;
//  * AXTRANS: lato sinistro compresso, ritagliato o proporzionale, lato
//    destro T-Y o T-X con Axtrans Wind Auto/Manual;
//  * SET UP proprio, impostazioni comuni e V-Window salvate nel file, Fade I/O,
//    regressioni disegnate (sinistra e destra), PLAY.
// Nessun disegno e nessuna interfaccia: il controller e' in src/apps/picture_plot_*.cpp.
#include "graph_model.hpp"
#include "pict.hpp"
#include "stat_engine.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::pplot {
constexpr std::size_t MaxPoints = 999;          // immagine singola (D-4: come la Base)
constexpr std::size_t MaxFrames = 30;           // fotogrammi di un flipbook (manuale 15-8)
constexpr std::size_t MaxBookBytes = 4u * 1024u * 1024u;   // flipbook letto tutto in memoria (Q5)
constexpr int Columns = graphgeo::Columns, Rows = graphgeo::Rows;   // area dell'immagine (320 x 282)
// AXTRANS (Q16): due meta' con una colonna di separazione.
constexpr int LeftColumns = 159, RightLeft = 160, RightColumns = 160;
constexpr int CutoutMax = Columns - LeftColumns;    // 161
constexpr int CutoutStep = 8;
constexpr double TimeLimit = 1e10;              // -1E+10 < Start < 1E+10, 0 < Step < 1E+10 (15-15)

enum class Kind : std::uint8_t { None = 0, Picture = 1, Book = 2 };
enum class Shape : std::uint8_t { Square = 0, Cross = 1, Filled = 2 };        // Plot Type (15-2)
enum class Plane : std::uint8_t { TY = 0, TX = 1 };                         // AXTRANS (15-15)
enum class Layout : std::uint8_t { Compressed = 0, Cutout = 1, Proportional = 2 };   // Switch (15-16)
enum : std::uint8_t { VisitedAxtrans = 1, VisitedList = 2 };                // G<->T (Q22)

struct Point {
    double x{}, y{};
    std::uint8_t color{static_cast<std::uint8_t>(GraphColor::Magenta)};
    bool operator==(const Point&) const = default;
};
// Regressione disegnata (DRAW): tipo e coefficienti, abbastanza per la formula.
struct Drawn {
    int type{-1};                               // stats::Reg, -1 = nessuna
    std::array<double, 5> coef{};
    std::uint8_t ncoef{0};
    bool operator==(const Drawn&) const = default;
    bool present() const noexcept { return type >= 0; }
    stats::Fit fit() const;                     // Fit con tipo e coefficienti (predict, expression)
    static Drawn of(const stats::Fit& f);
};
// Voci del SET UP salvate nel file (15-6): proprie e comuni.
struct Settings {
    bool axtransManual{false};                  // Axtrans Wind: Auto (false) / Manual
    std::uint8_t plotColor{static_cast<std::uint8_t>(GraphColor::Magenta)};
    Shape plotType{Shape::Cross};
    std::uint8_t sketchColor{static_cast<std::uint8_t>(GraphColor::Magenta)};
    LineStyle sketchLine{LineStyle::Normal};    // comuni (*2): tornano entrando
    GridMode grid{GridMode::Off};
    AxesMode axes{AxesMode::On};
    bool label{false};
    bool operator==(const Settings&) const = default;
};
struct Axtrans {
    Plane plane{Plane::TY};
    Layout layout{Layout::Compressed};
    std::uint16_t cutout{0};                    // prima colonna del ritaglio (0..CutoutMax)
    ViewWindow right{};                         // asse verticale del lato destro con Manual (ymin/ymax/yscl)
    bool rightSet{false};                       // V-WIN del lato destro cambiata a mano
    bool operator==(const Axtrans&) const = default;
};

struct State {
    std::string path;                           // immagine aperta (percorso sulla scheda), "" = nessuna
    Kind kind{Kind::None};
    std::uint32_t imageCrc{0};                  // CRC dei dati dell'immagine del compagno
    std::vector<Point> points;
    double tStart{0}, tStep{1};
    std::uint8_t fade{0};                       // 0..100 %
    Settings set;
    ViewWindow view{};                          // V-Window del file (Q3: quella di lavoro e' ws.view)
    Drawn regXY, regT;                          // regressioni disegnate (sinistra, destra di AXTRANS)
    Axtrans ax;
    std::uint16_t frame{0};                     // fotogramma mostrato
    std::uint8_t visited{0};                    // VisitedAxtrans | VisitedList
    bool modified{false};                       // da salvare (FILE > SAVE)
    bool everOpened{false};                     // PP-01: la lista dei file solo al primo ingresso
    bool operator==(const State&) const = default;
};
void reset(State& s);

// ---- punti (PP-26, PP-31, PP-35, PP-36)
std::size_t plotLimit(const State& s, std::size_t frames) noexcept;   // 999 o i fotogrammi
// Aggiunge un punto (colore = Plot Color). "Too many plots" oltre il limite. Ritorna l'indice.
std::size_t addPoint(State& s, double x, double y, std::size_t frames);
// UNDO che rimette (PP-27, Q12): il punto tolto si ricorda finche' non se ne mette un altro.
struct UndoBuffer { bool has{false}; Point p{}; };
bool undo(State& s, UndoBuffer& u, std::size_t frames);   // false se non c'e' nulla da fare
void movePoint(State& s, std::size_t k, double x, double y);
void setCoordinate(State& s, std::size_t k, int column, double v);    // column 0 = X, 1 = Y
// DEL·BTM (PP-56): sull'ultima riga la cancella (true), altrimenti sposta row sull'ultima.
bool deleteBottom(State& s, int& row);
void deleteAll(State& s);
void recolorAll(State& s, std::uint8_t color);            // anche Plot Color (PP-47, PP-48)
void recolorOne(State& s, std::size_t k, std::uint8_t color);
std::vector<double> column(const State& s, int column);
// RECALL (PP-65, Q15): la lista nella colonna; righe aggiunte (0, Plot Color) o tolte.
void recallColumn(State& s, int column, const std::vector<double>& values, std::size_t frames);
// Fotogramma del punto da mettere (Plot) o dell'ultimo messo (schermata), Q13.
std::uint16_t frameForNext(const State& s, std::size_t frames) noexcept;
std::uint16_t frameForShown(const State& s, std::size_t frames) noexcept;

// ---- tempo T (PP-58...PP-60, X1-X3)
std::string validateTime(double start, double step);      // "" = valido
double timeAt(const State& s, std::size_t k) noexcept;    // Start + k*Step

// ---- schermo (PP-25, PP-26, X5): pixel dell'area 320 x 282 <-> coordinate della V-Window
void toPlane(const ViewWindow& v, double px, double py, double& x, double& y) noexcept;
void toScreen(const ViewWindow& v, double x, double y, double& px, double& py) noexcept;
// Tasti 1-9: centro della zona (7 8 9 in alto, 1 2 3 in basso). False per altri tasti.
bool jumpZone(int digit, int& px, int& py) noexcept;

// ---- AXTRANS (PP-69...PP-74, Q16, Q17)
// Trasformazione pixel dell'immagine -> pixel della meta' sinistra: s = o + k*p.
struct Transform { double kx{1}, ky{1}, ox{0}, oy{0}; };
Transform leftTransform(Layout layout, int cutout) noexcept;
int clampCutout(int cutout) noexcept;
struct RightWindow { double tmin{0}, tmax{1}, vmin{0}, vmax{1}, tscl{1}, vscl{1}; };
// Lato destro: asse T dai punti (10 % di margine), asse verticale Auto = V-Window
// di sinistra (Y per T-Y, X per T-X), Manual = valori con il 10 % o quello impostato.
RightWindow rightWindow(const State& s, const ViewWindow& left);
// Punto k nel piano del lato destro: (T, Y) o (T, X).
void rightPoint(const State& s, std::size_t k, double& t, double& v) noexcept;
// In AXTRANS Grid e' sempre Off, Label sempre On e Axes solo On o Scale (PP-72).
AxesMode axtransAxes(AxesMode a) noexcept;
// Impostazioni salvate nel file (PP-105): entrando tornano quelle del file aperto
// (Sketch Line, Grid, Axes, Label e la V-Window); uscendo e salvando si copiano dal lavoro.
void applyShared(const State& s, GraphSettings& g, ViewWindow& view);
void captureShared(State& s, const GraphSettings& g, const ViewWindow& view);
// Asse delle scale (1, 2, 5 x 10^n) per circa 8 tacche.
double niceScale(double span) noexcept;

// ---- Fade I/O (PP-92...PP-94)
int fadeStep(int fade, int direction) noexcept;           // passi del 5 % tra 0 e 100
std::uint16_t fadePixel(std::uint16_t rgb565, int fade) noexcept;
// ---- PLAY (PP-38, Q13): tre giri di tutti i fotogrammi
constexpr int PlayLoops = 3;
constexpr std::uint32_t PlayFrameMs = 300;
std::size_t playLength(std::size_t frames) noexcept;      // passi di PLAY Auto
std::size_t playFrame(std::size_t step, std::size_t frames) noexcept;

// ---- regressioni (PP-80...PP-85, Q18): dati del lato sinistro (X, Y) o destro (T, Y/X)
void regressionData(const State& s, bool right, std::vector<double>& xs, std::vector<double>& ys);
// Quando i punti cambiano le regressioni disegnate si tolgono (PP-85).
void pointsChanged(State& s);

// ---- formati (PP-111, §7)
// Sezione 0x0111: v2 (v1 della v1.17.0 letta).
constexpr std::uint8_t SectionVersion = 2;
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);
// Compagno .pcplot v2 (il contenuto, senza l'intestazione dei file tipizzati);
// version 1 = .pcplot della v1.17.0 (V1File: nome dello sfondo da cercare in PICT/CAPT).
std::vector<std::uint8_t> encodeFile(const State& s);
struct V1File { std::string background; };
bool decodeFile(const std::uint8_t* data, std::size_t size, std::uint16_t version, State& out, V1File* v1 = nullptr);
std::string companionPath(const std::string& imagePath);    // .pcpict/.pcbook -> .pcplot
constexpr const char* BookExtension = ".pcbook";
constexpr const char* PlotExtension = ".pcplot";

// Flipbook .pcbook v1: fotogrammi .pcpict della stessa dimensione (Q5).
struct Book {
    std::uint16_t width{0}, height{0};
    std::vector<pict::Image> frames;
};
std::string parseBook(const std::uint8_t* data, std::size_t size, Book& out);   // "" = letto
std::vector<std::uint8_t> serializeBook(const Book& b);
// MAKE (D8): fotogrammi gia' serializzati (.pcpict) -> .pcbook; "" se va bene.
std::string makeBook(const std::vector<std::vector<std::uint8_t>>& pictures, std::vector<std::uint8_t>& out);
} // namespace fx::pplot
