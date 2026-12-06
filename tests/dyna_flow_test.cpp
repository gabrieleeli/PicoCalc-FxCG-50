// v1.26.0: Dyna Graph alla parita' dai tasti, con il firmware vero (app_rig, solo
// Pimoroni Pico Plus 2 W): voci DG-01...DG-40 di ANALISI_FONTI_v1.26.0 (lista
// condivisa con Graph, SELECT, DELETE, TYPE, scrittura, FORMAT, BUILT-IN,
// RECALL, VAR, SEL, SET, SPEED, DYNA, Stop, Stop&Go, AC e menu della velocita',
// EXIT, valori sullo schermo, colori e stili, SET UP, Locus, V-Window, Fade I/O,
// STORE, DrawDyna da Run-Matrix, striscia di eActivity, MEMORY) e l'errore E1
// (BUILT-IN di Graph). Un caso per voce; il nucleo e' in dyna_test.
#include "app_rig.hpp"
#include "dyna.hpp"
#include "graph_engine.hpp"
#include "graph_view.hpp"
#include "test_util.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;

namespace {
using Rig = testrig::Rig;
DynaGraphApp::Probe probe(Rig& r) {
    DynaGraphApp* a = r.active<DynaGraphApp>();
    return a ? a->probe() : DynaGraphApp::Probe{};
}
std::string screen(Rig& r) { return probe(r).screen; }
void shift(Rig& r, std::uint8_t key) { r.key(pk::F7); r.key(key); }
void ticks(Rig& r, int n, std::uint32_t ms = 30) {
    for (int i = 0; i < n; ++i) { board::host::advance(ms); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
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
// Stato pulito: lista vuota, Dyna ai valori iniziali, poi Dyna aperta sulla lista.
void fresh(Rig& r) {
    r.closeError();
    r.home();
    for (std::size_t i = 0; i < r.ws().functions.size(); ++i) r.ws().functions[i] = emptyGraphFunction(i);
    dyna::reset(r.ws().dyna);
    r.ws().modeVars.dynaStart = 1; r.ws().modeVars.dynaEnd = 5; r.ws().modeVars.dynaPitch = 1;
    r.ws().view = ViewWindow{};
    r.ws().graph.settings = GraphSettings{};
    r.ws().memory.store('A', 0); r.ws().memory.store('B', 0);
    r.type("6");
    CHECK(r.fw.apps().activeId() == AppId::DynaGraph && screen(r) == "list");
}
// Y1 = text (selezionata per Dyna da sola), poi la VAR.
void withFunction(Rig& r, const std::string& text, int line = 0) {
    GraphFunction& f = r.ws().functions[static_cast<std::size_t>(line)];
    f.expr = text; f.type = GraphType::Y;
    r.ws().dyna.select = 1u << line;
}
// Disegno fino al calcolo del grafico corrente.
void computed(Rig& r, int max = 400) {
    for (int i = 0; i < max && probe(r).computing; ++i) ticks(r, 1, 5);
}
bool errorHas(Rig& r, const char* text) {
    const bool ok = r.error() && (r.errorTitle() + ": " + r.errorDetail()).find(text) != std::string::npos;
    if (!ok) std::fprintf(stderr, "  errore: [%s] [%s]\n", r.errorTitle().c_str(), r.errorDetail().c_str());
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

// DG-01: lista Y1-Y20 condivisa con Graph, selezione propria di Dyna, tasti della lista.
void listSharedWithGraph(Rig& r) {
    fresh(r);
    CHECK(fkeys(r, {"SELECT", "DELETE", "TYPE", "VAR", "BUILT-IN", "RECALL"}));
    r.enter("2X");                                                     // un carattere apre la riga Y1
    CHECK(r.ws().functions[0].expr == "2X" && r.ws().functions[0].type == GraphType::Y);
    CHECK(dyna::selected(r.ws().dyna, 0));
    r.ws().functions[3].expr = "X+1";                                  // scritta da Graph: Dyna la vede
    r.home(); r.type("6");
    for (int i = 0; i < 3; ++i) r.key(pk::Down);
    CHECK(probe(r).line == 3 && !dyna::selected(r.ws().dyna, 3));
    r.key(pk::F1);
    CHECK(dyna::selected(r.ws().dyna, 3) && r.ws().functions[3].selected);   // la selezione di Graph non cambia
}
// DG-02: SELECT alterna; i tipi che Dyna non disegna danno "Invalid graph type".
void selectToggle(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F1);
    CHECK(!dyna::selected(r.ws().dyna, 0));
    r.key(pk::F1);
    CHECK(dyna::selected(r.ws().dyna, 0));
    r.ws().functions[1].expr = "Y"; r.ws().functions[1].type = GraphType::X;
    r.key(pk::Down);
    r.key(pk::F1);
    CHECK(errorHas(r, "Invalid graph type") && !dyna::selected(r.ws().dyna, 1));
    r.closeError();
}
// DG-03: DELETE con conferma.
void deleteLine(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F2);
    r.key(pk::F6);                                                     // No
    CHECK(r.ws().functions[0].expr == "AX");
    r.key(pk::F2);
    r.key(pk::F1);                                                     // Si'
    CHECK(r.ws().functions[0].empty() && !dyna::selected(r.ws().dyna, 0));
}
// DG-04: TYPE Y=, r=, Param.
void typeMenu(Rig& r) {
    fresh(r);
    r.key(pk::F3);
    CHECK(fkeys(r, {"Y=", "r=", "Param", "", "", ""}));
    r.key(pk::F2);
    CHECK(r.ws().functions[0].type == GraphType::Polar && fkeys(r, {"SELECT", "DELETE", "TYPE", "VAR", "BUILT-IN", "RECALL"}));
    r.key(pk::F3); r.key(pk::F1);
    CHECK(r.ws().functions[0].type == GraphType::Y);
}
// DG-05: scrittura della funzione (Param su due righe Xt e Yt), Syntax ERROR prima di scrivere.
void editFunction(Rig& r) {
    fresh(r);
    r.key(pk::F3); r.key(pk::F3);                                      // Param
    r.enter("AT");                                                     // Xt1
    CHECK(r.ws().functions[0].expr == "AT" && !dyna::selected(r.ws().dyna, 0));
    r.enter("T");                                                      // Yt1
    CHECK(r.ws().functions[0].expr2 == "T" && dyna::selected(r.ws().dyna, 0));
    r.key(pk::Down);
    r.enter("X+");
    CHECK(r.error() && r.ws().functions[1].empty());
    r.closeError();
}
// DG-06: FORMAT (OPTN): stile e colore della riga, gli stessi di Graph.
void formatColorStyle(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F8); r.type("1");                                        // OPTN › FORMAT
    CHECK(screen(r) == "format");
    r.key(pk::Right);                                                  // Line Style: Thick
    r.key(pk::Down); r.key(pk::Right); r.key(pk::Right);               // Line Color: la terza
    r.key(pk::Esc);
    CHECK(screen(r) == "list" && r.ws().functions[0].style == LineStyle::Thick && r.ws().functions[0].color == 2);
}
// DG-07: BUILT-IN, i sette tipi; la scelta va nella riga evidenziata come Y= e si seleziona.
void builtinSelect(Rig& r) {
    fresh(r);
    withFunction(r, "AX", 4);
    r.key(pk::Down);
    r.key(pk::F5);
    r.type("2");                                                       // A(x-B)²+C
    CHECK(r.ws().functions[1].expr == dyna::builtinText(1) && r.ws().functions[1].type == GraphType::Y);
    CHECK(r.ws().dyna.select == (1u << 1));
}
// DG-08: RECALL rimette la Dynamic Graph Memory e disegna; vuota: errore.
void recallDraws(Rig& r) {
    fresh(r);
    r.key(pk::F6);
    CHECK(r.error());
    r.closeError();
    dyna::Memory m;
    m.line = 2; m.expr = "AX+B"; m.variable = 'A'; m.coefficients = {{'B', 3}}; m.start = 0; m.end = 2; m.pitch = 1;
    m.view.xmin = -2; m.view.xmax = 2;
    r.ws().dyna.memory = m; r.ws().dyna.memoryUsed = true;
    r.key(pk::F6);
    CHECK(screen(r) == "draw" && r.ws().functions[2].expr == "AX+B" && r.ws().memory.recall('B') == 3 && r.ws().view.xmax == 2);
    CHECK(probe(r).frames == 3 && r.ws().dyna.select == (1u << 2));
    r.key(pk::Esc);
    CHECK(screen(r) == "list");
}
// DG-09: VAR, i coefficienti con i valori della memoria; EXE passa al seguente.
void varValues(Rig& r) {
    fresh(r);
    withFunction(r, "AX+B");
    r.key(pk::F4);
    CHECK(screen(r) == "var" && fkeys(r, {"SEL", "SET", "SPEED", "", "", "DYNA"}));
    r.enter("5");                                                      // A = 5
    CHECK(r.ws().memory.recall('A') == 5 && probe(r).coefficient == 1);
    r.enter("-2");                                                     // B = -2
    CHECK(r.ws().memory.recall('B') == -2 && probe(r).coefficient == 0);
    r.key(pk::Esc);
    withFunction(r, "3X");
    r.key(pk::F4);
    CHECK(errorHas(r, "No Variable"));
    r.closeError();
}
// DG-10: SEL sceglie la Dynamic Var.
void varSelectDynamic(Rig& r) {
    fresh(r);
    withFunction(r, "AX+B");
    r.key(pk::F4);
    r.key(pk::Down);
    r.key(pk::F1);
    CHECK(r.ws().dyna.variable == 'B');
}
// DG-12, DG-13: SET (Start, End, Pitch), errori prima di scrivere.
void setRange(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F2);
    CHECK(screen(r) == "set");
    r.enter("2"); r.enter("8"); r.enter("2");                        // EXE passa al campo seguente
    r.key(pk::Esc);
    CHECK(screen(r) == "var" && r.ws().modeVars.dynaStart == 2 && r.ws().modeVars.dynaEnd == 8 && r.ws().modeVars.dynaPitch == 2);
    r.key(pk::F2); r.key(pk::Down); r.key(pk::Down); r.enter("0.01");  // 601 grafici
    r.key(pk::Esc);
    CHECK(errorHas(r, "Range ERROR") && r.ws().modeVars.dynaPitch == 2);
    r.closeError();
}
// DG-14: SPEED: Stop&Go, Slow, Normal, Fast.
void speedMenu(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F3);
    CHECK(fkeys(r, {"Stop&Go", "Slow", "Normal", "Fast", "", ""}));
    r.key(pk::F2);
    CHECK(r.ws().dyna.speed == dyna::Speed::Slow && fkeys(r, {"SEL", "SET", "SPEED", "", "", "DYNA"}));
    r.key(pk::F3); r.key(pk::F1);
    CHECK(r.ws().dyna.speed == dyna::Speed::StopGo);
}
// DG-16, DG-17: DYNA avvia il disegno a passi; la tastiera resta pronta. Due funzioni: errore.
void dynaStarts(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F6);
    CHECK(screen(r) == "draw" && probe(r).frames == 5);
    computed(r);
    CHECK(!probe(r).computing && probe(r).cached >= 1);
    ticks(r, 60);
    CHECK(probe(r).draws > 1);
    r.key(pk::Esc);
    r.key(pk::Esc);
    r.ws().functions[5].expr = "BX"; r.ws().dyna.select |= 1u << 5;
    r.key(pk::F4);
    CHECK(errorHas(r, "Too Many Functions"));
    r.closeError();
}
// DG-19: Stop: 10 disegni avanti e indietro, l'ultimo resta; EXE ricomincia.
void stopAfterTen(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.ws().dyna.loop = false; r.ws().dyna.speed = dyna::Speed::Fast;
    r.ws().modeVars.dynaStart = 2; r.ws().modeVars.dynaEnd = 5;
    r.key(pk::F4); r.key(pk::F6);
    for (int i = 0; i < 400 && !probe(r).finished; ++i) ticks(r, 1, 40);
    CHECK(probe(r).finished && probe(r).draws == 10 && probe(r).value == 5);   // 2,3,4,5,4,3,2,3,4,5
    ticks(r, 40);
    CHECK(probe(r).draws == 10);
    r.key(pk::Enter);
    CHECK(!probe(r).finished && probe(r).draws == 1 && probe(r).value == 2);
}
// DG-20: Stop&Go: EXE il seguente nell'ordine, → o + il valore seguente, ← o − il precedente.
void stopGoKeys(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.ws().dyna.speed = dyna::Speed::StopGo;
    r.key(pk::F4); r.key(pk::F6);
    computed(r);
    ticks(r, 40);
    CHECK(probe(r).frame == 0 && probe(r).draws == 1);                  // fermo sul primo
    r.key(pk::Enter); computed(r);
    CHECK(probe(r).frame == 1);
    r.key(pk::Right); computed(r);
    CHECK(probe(r).frame == 2);
    r.key(pk::Left); computed(r);
    CHECK(probe(r).frame == 1);
    r.type("+"); computed(r);
    CHECK(probe(r).frame == 2);
    r.type("-"); r.type("-"); r.type("-"); computed(r);
    CHECK(probe(r).frame == 0);                                         // fermo all'estremo
    r.key(pk::Esc);
    CHECK(screen(r) == "var");
}
// DG-21: AC: Break e menu della velocita'; F1-F4 riprendono alla velocita' scelta, EXIT o AC riprendono.
void acSpeedMenu(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F6);
    r.key(pk::Break);
    CHECK(probe(r).paused && !probe(r).computing && fkeys(r, {"Stop&Go", "Slow", "Normal", "Fast", "STORE", ""}));
    const std::size_t draws = static_cast<std::size_t>(probe(r).draws);
    ticks(r, 40);
    CHECK(static_cast<std::size_t>(probe(r).draws) == draws);           // fermo
    r.key(pk::F4);
    CHECK(!probe(r).paused && r.ws().dyna.speed == dyna::Speed::Fast);
    r.key(pk::Break);
    r.key(pk::Esc);
    CHECK(!probe(r).paused && screen(r) == "draw" && r.ws().dyna.speed == dyna::Speed::Fast);
    r.key(pk::Break); r.key(pk::Break);
    CHECK(!probe(r).paused);
}
// DG-22: EXIT durante il disegno torna alla VAR.
void exitToVar(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F6);
    ticks(r, 3);
    r.key(pk::Esc);
    CHECK(screen(r) == "var" && !probe(r).computing);
}
// DG-23: il valore del coefficiente e, con Graph Func On, la funzione.
void valueShown(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F6);
    computed(r);
    CHECK(probe(r).label == "A=1" && probe(r).function == "Y1=AX");
    r.key(pk::Esc);
    r.ws().graph.settings.graphFunc = false;
    r.key(pk::F6); computed(r);
    CHECK(probe(r).label == "A=1" && probe(r).function.empty());
}
// DG-24: colore e stile della riga, Draw Type Plot del Setup.
void frameColorStyle(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.ws().functions[0].color = 1;
    r.key(pk::F4); r.key(pk::F6);
    computed(r);
    const int connect = countColor(graphview::lineColor(1));
    CHECK(connect > 100);
    r.key(pk::Esc);
    r.ws().graph.settings.plotDraw = true;
    r.ws().view.xmin = -6.3; r.ws().view.xmax = 6.3;
    r.key(pk::F6); computed(r);
    const int plot = countColor(graphview::lineColor(1));
    CHECK(plot > 0 && plot != connect);
    r.key(pk::Esc);
}
// DG-28: SET UP: Dynamic Type, Locus, Y=Draw Speed, poi le voci di Graph condivise.
void setupItems(Rig& r) {
    fresh(r);
    r.key(pk::F10);
    CHECK(screen(r) == "setup");
    r.key(pk::Right);                                                  // Dynamic Type: Stop
    r.key(pk::Down); r.key(pk::Left);                                  // Locus: On
    r.key(pk::Down); r.key(pk::Right);                                 // Y=Draw Speed: High
    r.key(pk::Down); r.key(pk::Right);                                 // Draw Type: Plot (di Graph)
    r.key(pk::Esc);
    const dyna::State& s = r.ws().dyna;
    CHECK(screen(r) == "list" && !s.loop && s.locus && s.drawSpeed == dyna::DrawSpeed::High && r.ws().graph.settings.plotDraw);
}
// DG-29: Locus: i grafici gia' disegnati restano sovrapposti.
void locusOverlay(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.ws().dyna.locus = true; r.ws().dyna.speed = dyna::Speed::Fast;
    r.key(pk::F4); r.key(pk::F6);
    for (int i = 0; i < 400 && probe(r).draws < 4; ++i) ticks(r, 1, 20);
    computed(r);
    CHECK(probe(r).curves == 4);
    r.key(pk::Esc);
    r.ws().dyna.locus = false;
    r.key(pk::F6);
    for (int i = 0; i < 400 && probe(r).draws < 4; ++i) ticks(r, 1, 20);
    computed(r);
    CHECK(probe(r).curves == 1 && probe(r).cached >= 4);              // la cache resta (stesse condizioni)
}
// DG-31: V-Window di Graph (SHIFT F3) con INITIAL, TRIG, STANDRD.
void vwindowInitial(Rig& r) {
    fresh(r);
    r.ws().view.xmin = -1; r.ws().view.xmax = 1;
    shift(r, pk::F3);
    CHECK(screen(r) == "window" && fkeys(r, {"INITIAL", "TRIG", "STANDRD", "", "", "OK"}));
    r.key(pk::F1);
    r.key(pk::F6);
    const ViewWindow init = graph::initialWindow(r.ws().settings.angle);
    CHECK(screen(r) == "list" && r.ws().view.xmin == init.xmin && r.ws().view.xmax == init.xmax && r.ws().view.ymin == init.ymin &&
          r.ws().view.ymax == init.ymax);
    shift(r, pk::F3); r.key(pk::F3); r.key(pk::Esc);
    CHECK(r.ws().view.xmin == -10 && r.ws().view.xmax == 10);
}
// DG-32: OPTN durante il disegno: Fade I/O a passi del 5 %.
void backgroundFade(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F6);
    r.key(pk::F8);
    CHECK(probe(r).fade);
    r.key(pk::Right); r.key(pk::Right);
    CHECK(r.ws().graph.settings.fade == 10);
    r.key(pk::Left);
    CHECK(r.ws().graph.settings.fade == 5);
    r.key(pk::Esc);
    CHECK(!probe(r).fade && screen(r) == "draw");
    r.key(pk::Esc);
}
// DG-33, DG-34: STORE con conferma; un secondo STORE sostituisce il primo.
void storeConfirm(Rig& r) {
    fresh(r);
    withFunction(r, "AX+B");
    r.ws().memory.store('B', 4);
    r.key(pk::F4); r.key(pk::F6);
    r.key(pk::Break); r.key(pk::F5);
    r.key(pk::F6);                                                     // No
    CHECK(!r.ws().dyna.memoryUsed && !probe(r).paused);
    r.key(pk::Break); r.key(pk::F5); r.key(pk::F1);                    // Si'
    const dyna::State& s = r.ws().dyna;
    CHECK(s.memoryUsed && s.memory.expr == "AX+B" && s.memory.coefficients.size() == 1 && s.memory.coefficients[0].value == 4);
    r.key(pk::Esc);
    r.ws().memory.store('B', 7);
    r.key(pk::F6);
    r.key(pk::Break); r.key(pk::F5); r.key(pk::F1);
    CHECK(r.ws().dyna.memory.coefficients[0].value == 7);
    r.key(pk::Esc);
}
// DG-36: DrawDyna da Run-Matrix apre il disegno, EXIT torna a Run-Matrix; D SelOn non apre nulla.
void drawDynaFromRun(Rig& r) {
    fresh(r);
    r.ws().functions[1].expr = "AX"; r.ws().functions[1].type = GraphType::Y;
    r.home();
    r.type("1");
    CHECK(r.fw.apps().activeId() == AppId::RunMatrix);
    r.enter("D SelOn 2");
    CHECK(r.fw.apps().activeId() == AppId::RunMatrix && dyna::selected(r.ws().dyna, 1));
    r.enter("DrawDyna");
    CHECK(r.fw.apps().activeId() == AppId::DynaGraph && screen(r) == "draw" && !r.ws().dyna.drawRequest);
    r.key(pk::Esc);
    CHECK(r.fw.apps().activeId() == AppId::RunMatrix);
    r.home();
}
// DG-37: la striscia "Dynamic Graph" di eActivity si apre sul disegno.
void stripOpensDraw(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.home();
    r.fw.apps().context().beginStrip(AppId::EActivity, AppId::DynaGraph, 0);
    CHECK(r.fw.apps().activeId() == AppId::DynaGraph && screen(r) == "draw");
    r.key(pk::Esc);
    CHECK(r.fw.apps().activeId() == AppId::EActivity);
    r.fw.apps().context().endStrip();
    r.home();
}
// DG-38: MEMORY: voce DYNA MEM, cancellabile.
void memoryManagerItem(Rig& r) {
    fresh(r);
    r.ws().dyna.memory.expr = "AX"; r.ws().dyna.memoryUsed = true;
    r.home();
    r.type("F");
    CHECK(r.fw.apps().activeId() == AppId::Memory);
    for (int i = 0; i < 10; ++i) r.key(pk::Down);
    r.key(pk::F1); r.key(pk::Enter);
    CHECK(!r.ws().dyna.memoryUsed);
    r.home();
}
// Nessun TRACE, ZOOM ne' tabella nel disegno di Dyna (come la calcolatrice): F1-F6 non fanno nulla.
void noTraceNoTable(Rig& r) {
    fresh(r);
    withFunction(r, "AX");
    r.key(pk::F4); r.key(pk::F6);
    for (std::uint8_t k : {pk::F1, pk::F2, pk::F3, pk::F5}) r.key(k);
    CHECK(screen(r) == "draw" && !probe(r).paused && fkeys(r, {"", "", "", "", "", ""}));
    r.key(pk::Esc);
}
// E1: il BUILT-IN di Graph scrive A·sin(Bx+C), non l'arcoseno.
void graphBuiltinE1(Rig& r) {
    r.home();
    for (std::size_t i = 0; i < r.ws().functions.size(); ++i) r.ws().functions[i] = emptyGraphFunction(i);
    r.type("5");
    CHECK(r.fw.apps().activeId() == AppId::Graph);
    r.key(pk::F4); r.type("3"); r.type("5");                           // TOOL › BUILT-IN › Asin(Bx+C)
    const GraphFunction& f = r.ws().functions[0];
    CHECK(f.expr == "A sin(Bx+C)");
    r.ws().memory.store('A', 2); r.ws().memory.store('B', 1); r.ws().memory.store('C', 0);
    graph::GraphEngine e;
    e.build({&r.ws().functions, &r.ws().memory, &r.ws(), &r.ws().lists, nullptr});
    double y = 0;
    CHECK(!e.plots().empty() && e.eval(e.plots()[0], 3, y) && std::abs(y - 2 * std::sin(3.0)) < 1e-9);
    r.home();
}
// ---------------------------------------------------------------- tempo del fotogramma
// VINCOLI della v1.26.0 (DG-16, DG-29): il calcolo di un grafico e il disegno con Locus di
// 100 grafici (il massimo, Q5) devono stare nei tempi del fotogramma. Sul PC si misurano il
// calcolo dei 100 grafici di Y1 = A sin(Bx+C) (Normal e High), di r = Aθ e di un Param, e
// r.fw.draw del disegno con un grafico e con Locus dei 100 grafici in cache. I numeri sono
// stampati e riportati in docs/reports/SVILUPPO_v1.26.0.md; sul dispositivo: HW-441...
double msCompute(Workspace& ws, const GraphFunction& f, dyna::DrawSpeed speed, const std::vector<double>& values) {
    graph::GraphEngine engine;
    engine.build({&ws.functions, &ws.memory, &ws, &ws.lists, nullptr});
    const graph::Viewport vp(ws.view);
    const auto t0 = std::chrono::steady_clock::now();
    for (double v : values) {
        dyna::FrameTask task(engine, dyna::framePlot(engine, f, 'A', v), vp, speed, false, graph::maxCurvePoints());
        task.runAll();
    }
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / static_cast<double>(values.size());
}
double msDraw(Rig& r, int frames) {
    r.fw.draw(board::graphics());
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < frames; ++i) r.fw.draw(board::graphics());
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / frames;
}
void frameTime(Rig& r) {
    fresh(r);
    Workspace& ws = r.ws();
    ws.memory.store('B', 1); ws.memory.store('C', 0);
    const auto values = dyna::frameValues(0.1, 10, 0.1);
    CHECK(values.size() == dyna::MaxFrames);
    GraphFunction y; y.type = GraphType::Y; y.expr = "A sin(Bx+C)";
    GraphFunction polar; polar.type = GraphType::Polar; polar.expr = "A\xCE\xB8";
    GraphFunction param; param.type = GraphType::Param; param.expr = "A cos(T)"; param.expr2 = "sin(BT)";
    ws.view.tmin = 0; ws.view.tmax = 6.283185307179586; ws.view.tstep = 6.283185307179586 / 100;
    const double norm = msCompute(ws, y, dyna::DrawSpeed::Norm, values), high = msCompute(ws, y, dyna::DrawSpeed::High, values);
    const double pol = msCompute(ws, polar, dyna::DrawSpeed::Norm, values), par = msCompute(ws, param, dyna::DrawSpeed::Norm, values);
    CHECK(high < norm);
    // disegno: Y1 = A sin(Bx+C), A da 0.1 a 10 a passi di 0.1, Locus, Fast, Cont
    ws.view = ViewWindow{};
    withFunction(r, "A sin(Bx+C)");
    ws.modeVars.dynaStart = 0.1; ws.modeVars.dynaEnd = 10; ws.modeVars.dynaPitch = 0.1;
    ws.view.ymin = -10; ws.view.ymax = 10;
    ws.dyna.speed = dyna::Speed::Fast;
    r.key(pk::F4); r.key(pk::F6);
    computed(r);
    const double one = msDraw(r, 20);
    r.key(pk::Esc);
    ws.dyna.locus = true;
    r.key(pk::F6);
    for (int i = 0; i < 20000 && probe(r).cached < dyna::MaxFrames; ++i) ticks(r, 1, 20);
    computed(r);
    const auto p = probe(r);
    CHECK(p.cached == dyna::MaxFrames && p.frames == dyna::MaxFrames);
    // Locus: i grafici gia' disegnati; si misura con tutti e 100 sovrapposti
    for (int i = 0; i < 400 && probe(r).frame != dyna::MaxFrames - 1; ++i) ticks(r, 1, 20);
    const double locus = msDraw(r, 20);
    r.key(pk::Esc);
    ws.dyna.locus = false;
    std::printf("tempo del fotogramma (PC, ms): calcolo di un grafico Y= Normal %.3f, Y= High %.3f, r= %.3f, Param %.3f; "
                "disegno con un grafico %.3f, con Locus di 100 grafici %.3f\n", norm, high, pol, par, one, locus);
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    listSharedWithGraph(*r);
    selectToggle(*r);
    deleteLine(*r);
    typeMenu(*r);
    editFunction(*r);
    formatColorStyle(*r);
    builtinSelect(*r);
    recallDraws(*r);
    varValues(*r);
    varSelectDynamic(*r);
    setRange(*r);
    speedMenu(*r);
    dynaStarts(*r);
    stopAfterTen(*r);
    stopGoKeys(*r);
    acSpeedMenu(*r);
    exitToVar(*r);
    valueShown(*r);
    frameColorStyle(*r);
    setupItems(*r);
    locusOverlay(*r);
    vwindowInitial(*r);
    backgroundFade(*r);
    storeConfirm(*r);
    drawDynaFromRun(*r);
    stripOpensDraw(*r);
    memoryManagerItem(*r);
    noTraceNoTable(*r);
    graphBuiltinE1(*r);
    frameTime(*r);
    return testutil::finish("dyna_flow_test");
}
