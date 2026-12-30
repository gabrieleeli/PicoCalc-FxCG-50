#pragma once
// Stato e parti condivise dei due sorgenti del controller del CAS (v1.33.0, solo Pimoroni Pico
// Plus 2 W): cas_app.cpp (tasti e calcoli) e cas_view.cpp (disegno).
#include "apps.hpp"
#include "cas.hpp"
#include "cas_expr.hpp"
#include "math_renderer.hpp"
#include <memory>
#include <string>
#include <vector>

namespace fx::app {
namespace casui {
enum class Page : std::uint8_t { Sheet, Setup, Vars, Files, Detail, Plot, Catalog };
enum Act : int { ActAlgebra = 1, ActCalculus, ActSolve, ActMath, ActDecimal, ActCopy, ActGraph, ActVars, ActDeleteAll, ActOpen, ActSave, ActRecall,
                 ActInsert, ActDelete, ActClear, ActOk,
                 ActMatrix, ActCatalog, ActExample, ActInsertCommand, ActTable, ActMatrixOut, ActMatrixIn, ActStudy, ActPlot, ActCopyItem, ActZoomIn, ActZoomOut, ActZoomOriginal, ActToGraph, ActMark, ActMulti, ActSeries };
enum MenuTag : int { MenuAlgebra = 1, MenuCalculus, MenuSolve, MenuMath, MenuVariable, MenuCopy, MenuRecall, MenuStudy, MenuMatrix, MenuMatrixOut, MenuMatrixIn, MenuMulti, MenuSeries };
enum ConfirmTag : int { ConfirmDeleteAll = 1, ConfirmClearVars, ConfirmOverwrite, ConfirmOpen, ConfirmDeleteEntry, ConfirmMatrix };

// Una riga gia' impaginata: si rifa' quando cambia.
struct Row {
    ast::NodePtr input, output;                    // output nullo: solo messaggio
    math::Size in, out;
    std::vector<std::string> lines;                // messaggio e note, a capo
    std::vector<std::uint8_t> tone;                // 0 messaggio, 1 nota (blu), 2 avviso (rosso)
    int height{0};
};
// Una voce di STUDY o un passaggio di STEPS, gia' impaginata (cas_detail.cpp).
struct Block {
    cas::Detail::Link link{cas::Detail::Link::Item};
    std::vector<std::string> title, note;
    ast::NodePtr body;
    math::Size size;
    int height{0};
};
struct PlotView;                                   // il grafico dello studio (cas_detail.cpp)
} // namespace casui

struct CasApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::Cas};
    MathField field;
    casui::Page page{casui::Page::Sheet};
    int selected{-1};                              // riga scelta; -1: la riga di input
    int editing{-1};                               // riga che si sta modificando
    int scrollX{0}, scrollY{0};                    // scorrimento del risultato scelto
    std::vector<casui::Row> rows;                  // come ws.cas.history (righe vuote: da impaginare)
    // calcolo in corso
    step::Runner runner;
    std::unique_ptr<cas::EvalTask> task;
    std::string input, variable;                   // quello che si sta calcolando
    int target{-1};                                // riga da sostituire (-1: nuova)
    std::vector<int> queue;                        // righe da ricalcolare dopo una modifica
    std::uint32_t started{0}, drawn{0};
    // altre schermate
    Form form;
    SelectList names;
    std::vector<std::string> values;               // COPY con piu' soluzioni
    std::vector<char> letters;                     // RECALL
    std::string pendingFile;
    // v1.34.0: voci dello studio o passaggi della riga detailRow
    std::vector<casui::Block> blocks;
    int detailRow{-1}, focus{0};
    AppId origin{AppId::MainMenu};                 // da dove si e' arrivati: EXIT ci torna
    std::vector<char> matrices;                    // MAT->CAS: le matrici definite
    CalcValue outgoing;                            // CAS->MAT: in attesa della lettera
    char letter{0};
    int catalog{0};                                // comando scelto in CATALOG
    std::shared_ptr<casui::PlotView> plot;
};

namespace casui {
using V = CasApp::View;
const FKeyMenu* menuOf(const V& v);
void drawSheet(Context& ctx, V& v, gfx::Canvas& c);
Row layoutRow(const Context& ctx, const cas::Entry& e, int width);
void ensureRows(const Context& ctx, V& v);
constexpr int RowLeft = 20, RowRight = 313;
inline int outputWidth() { return RowRight - RowLeft; }
void drawCatalog(V& v, gfx::Canvas& c);            // CATALOG e aiuto (cas_detail.cpp)
bool catalogKey(V& v, const KeyEvent& ev);
// ---- STUDY e STEPS (cas_detail.cpp)
bool openDetail(Context& ctx, V& v, int row);      // falso: la riga non ha voci
const cas::Result* detailResult(const Context& ctx, const V& v);
bool detailKey(V& v, const KeyEvent& ev);
void drawDetail(Context& ctx, V& v, gfx::Canvas& c);
bool openPlot(Context& ctx, V& v);                 // falso: nessun grafico
bool plotTick(V& v);                               // campiona un pezzo di curva; vero: da ridisegnare
bool plotDone(const V& v);
void plotZoom(V& v, double factor);                // 0: la finestra di partenza
bool plotKey(V& v, const KeyEvent& ev);
void nextMark(V& v);
std::string plotCaption(const V& v);
void drawPlot(V& v, gfx::Canvas& c);
// Testo decimale di un risultato: con ≈ se non e' esatto.
std::string decimalText(const cas::Result& r);
} // namespace casui
} // namespace fx::app
