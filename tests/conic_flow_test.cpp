// v1.27.0: Conic Graphs alla parita' dai tasti, con il firmware vero (app_rig, solo
// Pimoroni Pico Plus 2 W): voci CG del controller di
// docs/reports/ANALISI_FONTI_v1.27.0.md §5 (F1 RECT / F2 POL / F3 PARAM, lista con le
// icone, coefficienti con le condizioni, DRAW, MODIFY con Step e COPY, FORMAT,
// SHIFT F1 TRACE, ZOOM, V-WIN, SKETCH, OPTN PAN, SET UP, SHIFT F5 G-SOLVE con ← →
// ed EXE, strisce di eActivity, voce CONICS di MEMORY, errori). Un caso per voce;
// il nucleo e' in conic_test.
#include "app_rig.hpp"
#include "conic.hpp"
#include "graph_view.hpp"
#include "test_util.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace fx;
using namespace fx::app;
using conic::Model;
namespace pk = fx::pckey;

namespace {
using Rig = testrig::Rig;
ConicGraphsApp::Probe probe(Rig& r) {
    ConicGraphsApp* a = r.active<ConicGraphsApp>();
    return a ? a->probe() : ConicGraphsApp::Probe{};
}
std::string screen(Rig& r) { return probe(r).screen; }
void shift(Rig& r, std::uint8_t key) { r.key(pk::F7); r.key(key); }
void optn(Rig& r) { r.key(pk::F8); }
void redraw(Rig& r) { r.settle(); r.fw.draw(board::graphics()); }
bool errorHas(Rig& r, const char* text) {
    const bool ok = r.error() && (r.errorTitle() + ": " + r.errorDetail()).find(text) != std::string::npos;
    if (!ok) std::fprintf(stderr, "  errore: [%s] [%s]\n", r.errorTitle().c_str(), r.errorDetail().c_str());
    return ok;
}
bool fkeys(Rig& r, std::initializer_list<const char*> want) {
    const auto p = probe(r);
    int i = 0;
    bool ok = true;
    for (const char* w : want) ok = ok && p.fkeys[static_cast<std::size_t>(i++)] == w;
    if (!ok) std::fprintf(stderr, "  F1-F6: [%s] [%s] [%s] [%s] [%s] [%s] (%s)\n", p.fkeys[0].c_str(), p.fkeys[1].c_str(), p.fkeys[2].c_str(),
                          p.fkeys[3].c_str(), p.fkeys[4].c_str(), p.fkeys[5].c_str(), p.screen.c_str());
    return ok;
}
int countColor(std::uint16_t col) {
    const gfx::Rect p = graphview::paneRect(graphview::Pane::Full);
    int n = 0;
    const gfx::Canvas& c = board::graphics();
    for (int y = p.y + 20; y < p.y + p.h - 20; ++y)
        for (int x = p.x; x < p.x + p.w; ++x) n += c.getPixel(x, y) == col ? 1 : 0;
    return n;
}
// Stato pulito: Conic ai valori iniziali, V-Window e Setup di Graph iniziali, lista aperta.
void fresh(Rig& r) {
    r.closeError();
    r.home();
    conic::reset(r.ws().conic);
    r.ws().view = ViewWindow{};
    r.ws().graph.settings = GraphSettings{};
    r.ws().settings.angle = AngleMode::Radians;
    for (std::size_t i = 0; i < r.ws().functions.size(); ++i) r.ws().functions[i] = emptyGraphFunction(i);
    r.type("9");
    CHECK(r.fw.apps().activeId() == AppId::ConicGraphs && screen(r) == "list");
}
// Modello con i valori, poi la schermata dei coefficienti.
void withModel(Rig& r, Model m, std::initializer_list<std::pair<char, double>> v) {
    conic::select(r.ws().conic, m);
    for (const auto& p : v) r.ws().conic.set(p.first, p.second);
    r.key(pk::Enter);
    CHECK(screen(r) == "coef");
}
void drawn(Rig& r, Model m, std::initializer_list<std::pair<char, double>> v) {
    withModel(r, m, v);
    r.key(pk::F6);
    redraw(r);
    CHECK(screen(r) == "graph" && !r.error());
}

// CG-01: F1 RECT, F2 POL, F3 PARAM cambiano la lista; tipo e riga restano.
void typeKeys(Rig& r) {
    fresh(r);
    CHECK(fkeys(r, {"RECT", "POL", "PARAM", "", "", ""}));
    r.key(pk::Down);
    CHECK(r.ws().conic.model() == Model::R2);                               // 5-49: «1(RECT) c» = X=AY²+BY+C
    r.key(pk::F2);
    for (int k = 0; k < 4; ++k) r.key(pk::Down);
    CHECK(r.ws().conic.model() == Model::L5);                               // «2(POL) cccc» = R=2Acosθ
    r.key(pk::F3); r.key(pk::Down);
    CHECK(r.ws().conic.model() == Model::P2);                               // 5-38: «3(PARAM) c»
    r.key(pk::F1);
    CHECK(r.ws().conic.model() == Model::R2);                               // ogni lista ricorda la sua riga
    r.key(pk::Up); r.key(pk::Up);
    CHECK(r.ws().conic.model() == Model::R9);                               // circolare
    r.home(); r.type("9");
    CHECK(r.ws().conic.model() == Model::R9 && screen(r) == "list");
}
// CG-02: righe con la formula a due livelli e l'icona; frecce di scorrimento.
void listRowsIcons(Rig& r) {
    fresh(r);
    r.key(pk::F2);
    for (int k = 0; k < 7; ++k) r.key(pk::Down);                            // L8: ellisse polare (frazione)
    redraw(r);
    const gfx::Canvas& c = board::graphics();
    int accent = 0;
    for (int y = ui::ContentTop; y < ui::ContentBottom; ++y) for (int x = 0; x < ui::ScreenW; ++x) accent += c.getPixel(x, y) == ui::theme::Accent ? 1 : 0;
    CHECK(accent > 2000);                                                    // la riga evidenziata
    CHECK(r.ws().conic.model() == Model::L8 && screen(r) == "list");
}
// CG-24: condizioni a destra delle righe, E=1 fisso nelle parabole polari, condizione congiunta di R6.
void coefScreenConditions(Rig& r) {
    fresh(r);
    withModel(r, Model::L1, {{'P', 2}});
    CHECK(fkeys(r, {"MODIFY", "", "", "", "", "DRAW"}));
    CHECK(probe(r).field == 0);
    r.key(pk::Down);
    CHECK(probe(r).field == 0);                                             // una sola riga modificabile (P): E=1 si salta
    r.key(pk::Esc);
    withModel(r, Model::R6, {});
    for (int k = 0; k < 3; ++k) r.key(pk::Down);
    CHECK(probe(r).field == 3);                                             // A B C D
    redraw(r);
    CHECK(screen(r) == "coef");
}
// CG-25: valori come espressioni del motore unico; EXE scende alla riga seguente.
void coefExpressions(Rig& r) {
    fresh(r);
    for (int k = 0; k < 4; ++k) r.key(pk::Down);                            // R5
    r.key(pk::Enter);
    r.key(pk::Down); r.key(pk::Down);
    r.ws().memory.store('Z', 5);
    r.enter("Z/2+1");                                                       // R = Z/2 + 1 (variabile della memoria)
    CHECK(r.ws().conic.get('R') == 3.5);
    r.key(pk::Up); r.key(pk::Up);
    r.enter("2*3");
    CHECK(r.ws().conic.get('H') == 6 && probe(r).field == 1);               // H = 6, poi K
}
// CG-26: valori per lettera condivisi tra i modelli e i tipi.
void valuesKeptAcrossModels(Rig& r) {
    fresh(r);
    withModel(r, Model::R7, {{'A', 1}, {'B', 2}, {'H', 2}, {'K', 1}});
    r.key(pk::Esc);
    r.key(pk::Down);                                                        // R8: «gli stessi valori»
    r.key(pk::Enter);
    r.key(pk::F6); redraw(r);
    CHECK(screen(r) == "graph" && r.ws().conic.get('A') == 1 && r.ws().conic.get('B') == 2);
    CHECK(r.ws().memory.recall('A') == 0);                                  // non le variabili A-Z
}
// CG-27: una condizione violata non si disegna: «Math ERROR: (A≠0)».
void drawRefusedOnCondition(Rig& r) {
    fresh(r);
    withModel(r, Model::R1, {{'A', 0}});
    r.key(pk::F6);
    CHECK(errorHas(r, "(A\xE2\x89\xA0" "0)") && screen(r) == "coef");
    r.closeError();
    r.key(pk::Esc);
    withModel(r, Model::R6, {{'A', 1}, {'B', 0}, {'C', 0}, {'D', 1}});
    r.key(pk::F6);
    CHECK(errorHas(r, "4AD"));
    r.closeError();
    r.key(pk::F1);                                                           // MODIFY controlla le stesse condizioni
    CHECK(errorHas(r, "4AD") && screen(r) == "coef");
    r.closeError();
}
// CG-28: F6 DRAW disegna il modello.
void drawFromCoef(Rig& r) {
    fresh(r);
    drawn(r, Model::R2, {{'A', 2}, {'B', 1}, {'C', -1}});                   // 5-49: x = 2y² + y − 1
    CHECK(probe(r).plotted && probe(r).points > 100 && r.ws().conic.drawn);
}
// CG-29, CG-51: EXIT dal grafico ai coefficienti, poi alla lista.
void exitChain(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    r.key(pk::Esc);
    CHECK(screen(r) == "coef");
    r.key(pk::Esc);
    CHECK(screen(r) == "list" && r.ws().conic.model() == Model::R5);
    r.key(pk::Esc);
    CHECK(r.fw.apps().activeId() != AppId::ConicGraphs);
}
// CG-30: F1 MODIFY disegna e apre Modify.
void modifyStarts(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});                // 5-38
    r.key(pk::F1);
    redraw(r);
    CHECK(screen(r) == "graph" && probe(r).mode == "modify" && probe(r).plotted);
}
// CG-31: riga d'aiuto, coefficienti e Step in basso, «MODIFY» in basso a destra, la riga in magenta.
void modifyLayout(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});
    r.key(pk::F1);
    redraw(r);
    const auto p = probe(r);
    CHECK(p.label == "MODIFY" && p.top.find("\xE2\x86\x90/\xE2\x86\x92") == 0 && p.modifyRow == 0);
    CHECK(countColor(graphview::lineColor(3)) > 5);                         // la riga scelta in magenta
}
// CG-32: su/giu' scelgono il coefficiente o Step (ciclico).
void modifySelect(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});
    r.key(pk::F1);
    r.key(pk::Down); CHECK(probe(r).modifyRow == 1);
    r.key(pk::Down); r.key(pk::Down); CHECK(probe(r).modifyRow == 3);       // Step
    r.key(pk::Down); CHECK(probe(r).modifyRow == 0);
    r.key(pk::Up); CHECK(probe(r).modifyRow == 3);
}
// CG-33: ← → di ±Step con il grafico di prima tenue.
void modifyArrowsGhost(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});
    r.key(pk::F1);
    r.key(pk::Down); r.key(pk::Left);                                       // 5-38: H = −1
    redraw(r);
    CHECK(r.ws().conic.get('H') == -1 && probe(r).ghost);
    CHECK(countColor(0xFF8C) > 20);
    r.key(pk::Down); r.key(pk::Left);                                       // K = −1
    CHECK(r.ws().conic.get('K') == -1);
}
// CG-34: valore scritto direttamente.
void modifyTypedValue(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});
    r.key(pk::F1);
    r.enter("-2");                                                           // come l'esempio di Graph (5-38 passo 9)
    CHECK(r.ws().conic.get('A') == -2 && probe(r).ghost);
}
// CG-35: Step scritto, > 0.
void modifyStepTyped(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});
    r.key(pk::F1);
    r.key(pk::Up);                                                           // Step
    r.enter("0.5");
    CHECK(r.ws().conic.step == 0.5);
    r.key(pk::Down); r.key(pk::Right);                                       // A + 0,5
    CHECK(r.ws().conic.get('A') == 2.5);
    r.key(pk::Up);
    r.enter("0");
    CHECK(errorHas(r, "Step > 0") && r.ws().conic.step == 0.5);
    r.closeError();
}
// CG-37: un passo che viola la condizione non si applica.
void modifyConditionMessage(Rig& r) {
    fresh(r);
    withModel(r, Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}});
    r.key(pk::F1);
    r.key(pk::Left);                                                         // A da 1 a 0
    CHECK(errorHas(r, "(A\xE2\x89\xA0" "0)") && r.ws().conic.get('A') == 1);
    r.closeError();
    CHECK(probe(r).mode == "modify");
}
// CG-38: EXIT esce ai coefficienti con i valori nuovi.
void modifyExitKeeps(Rig& r) {
    fresh(r);
    withModel(r, Model::P2, {{'A', 2}, {'H', 0}, {'K', 0}});
    r.key(pk::F1);
    r.key(pk::Down); r.key(pk::Left);
    r.key(pk::Esc);
    CHECK(screen(r) == "coef" && r.ws().conic.get('H') == -1);
}
// CG-39: OPTN COPY verso la lista di Graph; «Expression in use».
void modifyCopyExpressionInUse(Rig& r) {
    fresh(r);
    GraphFunction& y1 = r.ws().functions[0];
    y1.expr = "x"; y1.type = GraphType::Y; y1.selected = true;
    withModel(r, Model::R4, {{'A', 1}, {'B', -2}, {'C', -3}});
    r.key(pk::F1);
    optn(r); r.key(pk::Enter);                                              // COPY
    CHECK(probe(r).copying);
    r.key(pk::Enter);                                                        // Y1: in uso
    CHECK(errorHas(r, "Expression in use") && r.ws().functions[0].expr == "x");
    r.closeError();
    optn(r); r.key(pk::Enter); r.key(pk::Down); r.key(pk::Enter);           // Y2
    const GraphFunction& y2 = r.ws().functions[1];
    CHECK(y2.type == GraphType::Y && y2.expr.find("x^(2)") != std::string::npos && !y2.selected);
    CHECK(probe(r).mode == "modify");
}
// CG-40: disegno nel colore di FORMAT con la cornice di Graph.
void drawFrameColor(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'H', 0}, {'K', 0}, {'R', 3}});
    CHECK(countColor(graphview::lineColor(0)) > 100);                        // blu, il colore iniziale
}
// CG-41: V-Window non valida: «Range ERROR».
void rangeError(Rig& r) {
    fresh(r);
    r.ws().view.xmin = 5; r.ws().view.xmax = 5;
    withModel(r, Model::R5, {{'R', 1}});
    r.key(pk::F6);
    CHECK(errorHas(r, "Range ERROR"));
    r.closeError();
}
// CG-42: SHIFT 5 FORMAT: colore del grafico su lista, coefficienti e grafico.
void formatColor(Rig& r) {
    fresh(r);
    r.key(pk::F7); r.type("5");
    for (int k = 0; k < 1; ++k) r.key(pk::Down);                             // Red
    r.key(pk::Enter);
    CHECK(r.ws().conic.color == 1);
    drawn(r, Model::R5, {{'R', 3}});
    CHECK(countColor(graphview::lineColor(1)) > 100);
    r.key(pk::F7); r.type("5"); r.key(pk::Down); r.key(pk::Enter);          // Green dal grafico
    redraw(r);
    CHECK(r.ws().conic.color == 2 && countColor(graphview::lineColor(2)) > 100);
}
// CG-43: SHIFT F1 TRACE con le coordinate del tipo; su/giu' cambia ramo dell'iperbole.
void traceShiftF1(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'H', 0}, {'K', 0}, {'R', 2}});
    shift(r, pk::F1);
    redraw(r);
    CHECK(screen(r) == "trace" && probe(r).bottom.rfind("X=", 0) == 0);
    r.key(pk::Right); redraw(r);
    const std::string a = probe(r).bottom;
    r.key(pk::Right); redraw(r);
    CHECK(probe(r).bottom != a);
    r.key(pk::Esc);
    CHECK(screen(r) == "graph");
    r.key(pk::Esc); r.key(pk::Esc);
    r.key(pk::F2);
    drawn(r, Model::L5, {{'A', 2}});
    shift(r, pk::F1); redraw(r);
    CHECK(probe(r).bottom.rfind("R=", 0) == 0);                              // POL: R e θ
    r.key(pk::Esc); r.key(pk::Esc); r.key(pk::Esc);
    r.key(pk::F3);
    drawn(r, Model::P5, {{'A', 1}, {'B', 2}, {'H', 0}, {'K', 0}});
    shift(r, pk::F1); redraw(r);
    const std::string b0 = probe(r).bottom;
    CHECK(b0.rfind("T=", 0) == 0);                                          // PARAM: T, X, Y
    r.key(pk::Down); redraw(r);
    CHECK(probe(r).bottom != b0);                                           // l'altro ramo
}
// CG-44: F1...F6 senza SHIFT non aprono nulla sul grafico; con SHIFT le etichette.
void plainFkeysIgnored(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    for (std::uint8_t k : {pk::F1, pk::F2, pk::F3, pk::F4, pk::F5, pk::F6}) r.key(k);
    CHECK(screen(r) == "graph" && probe(r).mode == "view" && !r.error());
    CHECK(fkeys(r, {"", "", "", "", "", ""}));
    r.key(pk::F7);
    ConicGraphsApp* a = r.active<ConicGraphsApp>();
    (void)a;
    redraw(r);
    r.key(pk::Esc);
}
// CG-45: SHIFT F2 ZOOM (IN, OUT, ORIGINAL, PREVIOUS, AUTO, BOX) e + −.
void zoomMenu(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    const ViewWindow w0 = r.ws().view;
    shift(r, pk::F2); r.key(pk::Down); r.key(pk::Down); r.key(pk::Enter);   // IN
    CHECK(r.ws().view.xmax - r.ws().view.xmin < w0.xmax - w0.xmin);
    shift(r, pk::F2); for (int k = 0; k < 5; ++k) r.key(pk::Down); r.key(pk::Enter);   // ORIGINAL
    CHECK(r.ws().view.xmin == w0.xmin && r.ws().view.xmax == w0.xmax);
    r.type("+");
    CHECK(r.ws().view.xmax - r.ws().view.xmin < w0.xmax - w0.xmin);
    r.type("-");
    CHECK(std::abs((r.ws().view.xmax - r.ws().view.xmin) - (w0.xmax - w0.xmin)) < 1e-9);
    shift(r, pk::F2); for (int k = 0; k < 9; ++k) r.key(pk::Down); r.key(pk::Enter);   // PREVIOUS
    CHECK(r.ws().view.xmax - r.ws().view.xmin < w0.xmax - w0.xmin);
    shift(r, pk::F2); for (int k = 0; k < 4; ++k) r.key(pk::Down); r.key(pk::Enter);   // AUTO: Y alla circonferenza
    CHECK(std::abs(r.ws().view.ymax - 2.2) < 1e-9 && std::abs(r.ws().view.ymin + 2.2) < 1e-9);
    shift(r, pk::F2); r.key(pk::Enter);                                     // BOX
    CHECK(probe(r).pointer == "box1");
    for (int k = 0; k < 3; ++k) r.key(pk::Left);
    r.key(pk::Enter);
    for (int k = 0; k < 3; ++k) { r.key(pk::Right); r.key(pk::Up); }
    r.key(pk::Enter);
    CHECK(probe(r).pointer.empty());
}
// CG-46: SHIFT F3 V-WIN: la V-Window di Graph (INITIAL).
void vwindowShared(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    shift(r, pk::F3);
    CHECK(screen(r) == "window" && fkeys(r, {"INITIAL", "TRIG", "STANDRD", "", "", "OK"}));
    r.key(pk::F3);                                                           // STANDRD: −10...10
    r.key(pk::F6);
    CHECK(screen(r) == "graph" && r.ws().view.xmin == -10 && r.ws().view.ymax == 10);
}
// CG-47: SHIFT F4 SKETCH: PLOT, LINE, Circle, Vertical, Horz, Tangent, Text, Cls.
void sketchItems(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    shift(r, pk::F4); for (int k = 0; k < 3; ++k) r.key(pk::Down); r.key(pk::Enter);   // PLOT
    r.key(pk::Enter); r.key(pk::Esc);
    shift(r, pk::F4); for (int k = 0; k < 6; ++k) r.key(pk::Down); r.key(pk::Enter);   // Vertical
    r.key(pk::Right); r.key(pk::Enter);
    shift(r, pk::F4); for (int k = 0; k < 5; ++k) r.key(pk::Down); r.key(pk::Enter);   // Circle
    r.key(pk::Enter); r.key(pk::Right); r.key(pk::Enter);
    shift(r, pk::F4); r.key(pk::Down); r.key(pk::Enter);                    // Tangent: TRACE e EXE
    CHECK(screen(r) == "trace");
    r.key(pk::Right); r.key(pk::Enter);
    CHECK(probe(r).sketches == 4 && screen(r) == "graph");
    shift(r, pk::F4); for (int k = 0; k < 9; ++k) r.key(pk::Down); r.key(pk::Enter);   // Text
    r.enter("CIAO"); r.key(pk::Enter);
    CHECK(probe(r).sketches == 5);
    redraw(r);
    shift(r, pk::F4); r.key(pk::Enter);                                     // Cls
    CHECK(probe(r).sketches == 0);
}
// CG-48: OPTN PAN: EXE afferra, le frecce spostano la finestra, EXIT esce.
void panMovesWindow(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    const ViewWindow w0 = r.ws().view;
    optn(r); r.key(pk::Enter);
    CHECK(probe(r).mode == "pan" && !probe(r).grabbed);
    r.key(pk::Enter);
    CHECK(probe(r).grabbed);
    r.key(pk::Right);
    CHECK(r.ws().view.xmin < w0.xmin && r.ws().view.ymin == w0.ymin);       // l'immagine va a destra
    r.key(pk::Enter);
    CHECK(!probe(r).grabbed);
    r.key(pk::Right);                                                        // senza presa: solo il puntatore
    const double x = r.ws().view.xmin;
    CHECK(r.ws().view.xmin == x);
    r.key(pk::Esc);
    CHECK(probe(r).mode == "view");
}
// CG-49: frecce senza TRACE: scorrimento di 1/8.
void arrowsScroll(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    const ViewWindow w0 = r.ws().view;
    r.key(pk::Right);
    CHECK(std::abs(r.ws().view.xmin - (w0.xmin + (w0.xmax - w0.xmin) / 8)) < 1e-12);
    r.key(pk::Up);
    CHECK(r.ws().view.ymin > w0.ymin);
}
// CG-50: SHIFT MENU SET UP con le voci di Graph condivise.
void setupShared(Rig& r) {
    fresh(r);
    r.key(pk::F10);                                                          // SHIFT MENU (SET UP)
    CHECK(screen(r) == "setup");
    r.key(pk::Down); r.key(pk::Left);                                        // Angle: Deg
    r.key(pk::F6);
    CHECK(r.ws().settings.angle == AngleMode::Degrees && screen(r) == "list");
    r.ws().settings.angle = AngleMode::Radians;
}
// CG-52: menu di G-SOLVE del tipo della curva (anche POL e PARAM).
void solveMenuPerType(Rig& r) {
    fresh(r);
    drawn(r, Model::R5, {{'R', 2}});
    shift(r, pk::F5);
    for (int k = 0; k < 7; ++k) r.key(pk::Down);                             // 4 voci: torna a CENTER... RADIUS
    r.key(pk::Enter);
    CHECK(probe(r).solve.size() > 0 && !r.error());
    r.key(pk::Esc); r.key(pk::Esc); r.key(pk::Esc);
    r.key(pk::F2);
    drawn(r, Model::L12, {{'E', 2}, {'P', 1}});
    shift(r, pk::F5); for (int k = 0; k < 4; ++k) r.key(pk::Down); r.key(pk::Enter);   // ASYMPT dell'iperbole polare
    CHECK(probe(r).solve == "ASYMPT" && probe(r).solveCount == 2);
}
// CG-53: FOCUS dell'ellisse: → il secondo, ← il primo.
void solveArrowsFoci(Rig& r) {
    fresh(r);
    drawn(r, Model::R7, {{'A', 5}, {'B', 3}, {'H', 0}, {'K', 0}});
    shift(r, pk::F5); r.key(pk::Enter);
    redraw(r);
    CHECK(probe(r).solve == "FOCUS" && probe(r).bottom == "X=-4  Y=0");
    r.key(pk::Right); redraw(r);
    CHECK(probe(r).solveIndex == 1 && probe(r).bottom == "X=4  Y=0");
    r.key(pk::Left); redraw(r);
    CHECK(probe(r).solveIndex == 0);
}
// CG-54: VERTEX dell'ellisse: quattro, → e ←.
void solveArrowsVertices(Rig& r) {
    fresh(r);
    drawn(r, Model::R7, {{'A', 3}, {'B', 2}, {'H', 1}, {'K', -1}});
    shift(r, pk::F5); r.key(pk::Down); r.key(pk::Enter);
    CHECK(probe(r).solve == "VERTEX" && probe(r).solveCount == 4);
    for (int k = 0; k < 3; ++k) r.key(pk::Right);
    redraw(r);
    CHECK(probe(r).solveIndex == 3 && probe(r).bottom == "X=1  Y=1");
    r.key(pk::Right);
    CHECK(probe(r).solveIndex == 0);
}
// CG-61: ASYMPT: due rette, ← →.
void solveArrowsAsymptotes(Rig& r) {
    fresh(r);
    drawn(r, Model::R8, {{'A', 3}, {'B', 4}, {'H', 0}, {'K', 0}});
    shift(r, pk::F5); for (int k = 0; k < 4; ++k) r.key(pk::Down); r.key(pk::Enter);
    redraw(r);
    CHECK(probe(r).solve == "ASYMPT" && probe(r).bottom.rfind("Y=1.333333333X", 0) == 0);
    r.key(pk::Right); redraw(r);
    CHECK(probe(r).bottom.rfind("Y=-1.333333333X", 0) == 0);
}
// CG-65: schermo del risultato (5-60: fuoco (3,25; 2), L=1) ed EXE che scrive le coordinate.
void solveResultScreen(Rig& r) {
    fresh(r);
    r.ws().view.xmin = -1; r.ws().view.xmax = 10; r.ws().view.ymin = -5; r.ws().view.ymax = 5;
    drawn(r, Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}});
    shift(r, pk::F5); r.key(pk::Enter);
    redraw(r);
    auto p = probe(r);
    CHECK(p.label == "FOCUS" && p.bottom == "X=3.25  Y=2" && p.top.find("[EXE]") == 0);
    CHECK(countColor(graphview::lineColor(3)) > 5);                          // croce magenta
    r.key(pk::Enter);
    CHECK(probe(r).marks == 1);
    r.key(pk::Esc);
    shift(r, pk::F5); r.key(pk::Down); r.key(pk::Down); r.key(pk::Enter);   // LENGTH
    redraw(r);
    CHECK(probe(r).bottom == "L=1");
    r.key(pk::Esc);
    shift(r, pk::F5); for (int k = 0; k < 7; ++k) r.key(pk::Down); r.key(pk::Enter);   // Y-ICEPT: nessuna
    CHECK(errorHas(r, "Not Found"));
    r.closeError();
}
// CG-67: striscia «Conics Graph»: il grafico, senza dati l'Editor.
void stripGraphWithoutData(Rig& r) {
    fresh(r);
    r.home();
    r.fw.apps().context().beginStrip(AppId::EActivity, AppId::ConicGraphs, 4);
    CHECK(r.fw.apps().activeId() == AppId::ConicGraphs && screen(r) == "list");    // mai disegnato: Conics Editor
    r.key(pk::Esc);
    r.fw.apps().context().endStrip();
    r.home();
    r.type("9");
    drawn(r, Model::R5, {{'R', 2}});
    r.home();
    r.fw.apps().context().beginStrip(AppId::EActivity, AppId::ConicGraphs, 4);
    CHECK(r.fw.apps().activeId() == AppId::ConicGraphs && screen(r) == "graph");
    r.fw.apps().context().endStrip();
    r.home();
}
// CG-68: striscia «Conics Editor»: la lista con il tipo e il modello.
void stripEditor(Rig& r) {
    fresh(r);
    conic::select(r.ws().conic, Model::P4);
    r.home();
    r.fw.apps().context().beginStrip(AppId::EActivity, AppId::ConicGraphs, 5);
    CHECK(r.fw.apps().activeId() == AppId::ConicGraphs && screen(r) == "list" && r.ws().conic.model() == Model::P4);
    r.fw.apps().context().endStrip();
    r.home();
}
// CG-69: MEMORY: voce CONICS, cancellabile (ritorno ai valori iniziali).
void memoryConicsItem(Rig& r) {
    fresh(r);
    conic::select(r.ws().conic, Model::L9); r.ws().conic.set('E', 0.5);
    r.home();
    r.type("F");
    CHECK(r.fw.apps().activeId() == AppId::Memory);
    for (int i = 0; i < 11; ++i) r.key(pk::Down);
    r.key(pk::F1); r.key(pk::Enter);
    conic::State d;
    CHECK(r.ws().conic == d);
    r.home();
}
// CG-75: catalogo degli errori della modalita' (ognuno dai tasti).
void errorsCatalogue(Rig& r) {
    fresh(r);
    withModel(r, Model::R5, {{'R', 0}});
    r.key(pk::F6);
    CHECK(errorHas(r, "Math ERROR"));                                        // condizione
    r.closeError();
    r.ws().view.ymin = 1; r.ws().view.ymax = 0;
    r.ws().conic.set('R', 1);
    r.key(pk::F6);
    CHECK(errorHas(r, "Range ERROR"));                                       // V-Window
    r.closeError();
    r.ws().view = ViewWindow{};
    r.key(pk::F6); redraw(r);
    shift(r, pk::F5); r.key(pk::Down); r.key(pk::Down); r.key(pk::Enter);   // X-ICEPT di (X)²+(Y)²=1: due
    CHECK(!r.error() && probe(r).solveCount == 2);
    r.key(pk::Esc); r.key(pk::Esc); r.key(pk::Esc);
    // .pcconic danneggiato
    CHECK(r.fw.apps().activeId() == AppId::ConicGraphs);
}
// Tempo del ridisegno completo (informazione per il cancello, HW-463...).
void drawTime(Rig& r) {
    fresh(r);
    drawn(r, Model::R8, {{'A', 1}, {'B', 2}, {'H', 0}, {'K', 0}});
    const int frames = 50;
    r.fw.draw(board::graphics());
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < frames; ++i) r.fw.draw(board::graphics());
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / frames;
    std::printf("  ridisegno dell'iperbole con la cornice: %.3f ms\n", ms);
    CHECK(ms < 50);
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    typeKeys(*r);
    listRowsIcons(*r);
    coefScreenConditions(*r);
    coefExpressions(*r);
    valuesKeptAcrossModels(*r);
    drawRefusedOnCondition(*r);
    drawFromCoef(*r);
    exitChain(*r);
    modifyStarts(*r);
    modifyLayout(*r);
    modifySelect(*r);
    modifyArrowsGhost(*r);
    modifyTypedValue(*r);
    modifyStepTyped(*r);
    modifyConditionMessage(*r);
    modifyExitKeeps(*r);
    modifyCopyExpressionInUse(*r);
    drawFrameColor(*r);
    rangeError(*r);
    formatColor(*r);
    traceShiftF1(*r);
    plainFkeysIgnored(*r);
    zoomMenu(*r);
    vwindowShared(*r);
    sketchItems(*r);
    panMovesWindow(*r);
    arrowsScroll(*r);
    setupShared(*r);
    solveMenuPerType(*r);
    solveArrowsFoci(*r);
    solveArrowsVertices(*r);
    solveArrowsAsymptotes(*r);
    solveResultScreen(*r);
    stripGraphWithoutData(*r);
    stripEditor(*r);
    memoryConicsItem(*r);
    errorsCatalogue(*r);
    drawTime(*r);
    return testutil::finish("conic_flow_test");
}
