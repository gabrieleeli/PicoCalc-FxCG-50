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
enum class Page : std::uint8_t { Sheet, Setup, Vars, Files };
enum Act : int { ActAlgebra = 1, ActCalculus, ActSolve, ActMath, ActDecimal, ActCopy, ActGraph, ActVars, ActDeleteAll, ActOpen, ActSave, ActRecall,
                 ActInsert, ActDelete, ActClear, ActOk };
enum MenuTag : int { MenuAlgebra = 1, MenuCalculus, MenuSolve, MenuMath, MenuVariable, MenuCopy, MenuRecall };
enum ConfirmTag : int { ConfirmDeleteAll = 1, ConfirmClearVars, ConfirmOverwrite, ConfirmOpen, ConfirmDeleteEntry };

// Una riga gia' impaginata: si rifa' quando cambia.
struct Row {
    ast::NodePtr input, output;                    // output nullo: solo messaggio
    math::Size in, out;
    std::vector<std::string> lines;                // messaggio e note, a capo
    std::vector<std::uint8_t> tone;                // 0 messaggio, 1 nota (blu), 2 avviso (rosso)
    int height{0};
};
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
};

namespace casui {
using V = CasApp::View;
const FKeyMenu* menuOf(const V& v);
void drawSheet(Context& ctx, V& v, gfx::Canvas& c);
Row layoutRow(const Context& ctx, const cas::Entry& e, int width);
void ensureRows(const Context& ctx, V& v);
constexpr int RowLeft = 20, RowRight = 313;
inline int outputWidth() { return RowRight - RowLeft; }
// Testo decimale di un risultato: con ≈ se non e' esatto.
std::string decimalText(const cas::Result& r);
} // namespace casui
} // namespace fx::app
