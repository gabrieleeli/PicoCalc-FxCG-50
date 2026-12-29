#pragma once
// Stato e parti condivise dei tre sorgenti del controller di Distribution (v1.32.0,
// solo Pimoroni Pico Plus 2 W): distribution_app.cpp (tasti e calcoli del capitolo 18),
// distribution_view.cpp (disegno), distribution_functions.cpp (le 24 funzioni, EX-01).
#include "apps.hpp"
#include "dist_core.hpp"
#include "distribution.hpp"
#include "graph_pictures.hpp"
#include "graph_view.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace fx::app {
namespace distui {
using dmode::Family;
using dmode::Region;
enum class Page : std::uint8_t { Select, Input, Detail, Graph, Window, Setup, Table, TableSet, Functions, Form, Results, Curve, Running };
enum Act : int { ActTail = 1, ActTail4 = 4, ActExe, ActDetail, ActFunctions, ActEdit, ActLimit, ActTable, ActGt, ActVWin, ActPicture, ActFade, ActBgv, ActCls,
                 ActStore, ActSet, ActCalc, ActDraw, ActSelect, ActOk };
// Valori evidenziabili sul grafico: 0..2 quelli della formula, da kPar i parametri.
constexpr int kPar = 10;
struct Slot { int id; bool probability; };
// Riquadro del grafico: tutta l'area di Graph; la formula sta sopra nelle prime righe.
inline gfx::Rect pane() { return graphview::paneRect(graphview::Pane::Full); }
} // namespace distui

struct DistributionApp::View {
    ModeShell shell;
    distui::Page page{distui::Page::Select};
    distui::Page back{distui::Page::Select};       // da dove sono stati aperti SET UP, DETAIL, V-WIN
    // parametri
    int row{0};                                    // riga evidenziata (Tail, valori, parametri, Execute)
    LineEditor editor;
    bool editing{false};
    // grafico
    dmode::Picture pic;                            // quello mostrato, sempre calcolato tutto insieme
    dmode::Picture kept;                           // com'era prima della finestra o di LIMIT
    bool drawn{false};                             // c'e' un grafico della distribuzione scelta (G⇔T)
    int focus{0};
    bool optn{false};                              // barra di OPTN
    bool box{false}, boxView{false};               // «Enter Value», VIEW
    LineEditor boxEditor;
    std::string boxText;                           // testo dell'ultima anteprima
    bool limit{false};                             // LIMIT: il cursore sposta il valore evidenziato
    dmode::Set moving;                             // valori di LIMIT, anche se il disegno e' indietro
    bool moveAgain{false};                         // un altro spostamento mentre si calcolava
    int repeats{0};
    std::uint32_t lastMove{0};
    GraphPictures pictures;
    // calcoli a passi: uno solo per volta; uno nuovo annulla quello in corso
    step::Runner runner;
    std::unique_ptr<step::Task> task;
    std::function<void(Context&)> done;
    bool preview{false};                           // il calcolo in corso e' un'anteprima: gli errori non si mostrano
    distui::Page before{distui::Page::Input};      // schermata a cui torna AC
    // tabella dei valori (EX-05)
    dmode::TableSpec spec;
    std::vector<dmode::Row> rows;
    dmode::TableTask* table{nullptr};              // in calcolo: righe gia' pronte
    int tableRow{0}, tableCol{0}, tableFirst{0};
    // SET UP, SET della tabella, le 24 funzioni
    Form form;
    SelectList kinds;
    ResultList results;
    dist::GraphModel curve;
    std::vector<std::string> lines;
    bool drawAfter{false};
    dist::InverseCheck warning;
};

namespace distui {
using V = DistributionApp::View;
inline dmode::State& st(Context& ctx) { return ctx.ws.distribution; }
inline Family family(const Context& ctx) { return dmode::familyAt(ctx.ws.distribution.row); }
inline dmode::Set& set(Context& ctx) { return st(ctx).set(family(ctx)); }
std::uint16_t colorOf(const Context& ctx, Family f);

// ---- distribution_app.cpp
void toPage(Context& ctx, V& v, Page p);           // con la barra giusta
void barFor(Context& ctx, V& v);
void start(V& v, std::unique_ptr<step::Task> t, std::function<void(Context&)> done, bool wait);   // wait: schermata «Calcolo in corso»
void cancel(V& v);
std::vector<Slot> slots(const dmode::Set& s, Family f);
double slotValue(const dmode::Set& s, double p, int id);
void setupForm(Context& ctx, V& v);

// ---- distribution_functions.cpp
void openFunctions(Context& ctx, V& v);
void buildForm(Context& ctx, V& v);
bool functionsKey(Context& ctx, V& v, const KeyEvent& ev);     // schermate Functions, Form, Results, Curve
void drawFunctions(Context& ctx, V& v, gfx::Canvas& c);

// ---- distribution_view.cpp
std::string formulaText(const dmode::Set& s, double p);        // P(X≤2)=0.5 senza gli spazi dei campi
std::string parameterText(const dmode::Set& s, Family f);
std::vector<std::string> inputLines(Context& ctx, const V& v);
const char* statusTitle(const V& v);                           // barra di stato (18-1)
void drawPage(Context& ctx, V& v, gfx::Canvas& c);
} // namespace distui
} // namespace fx::app
