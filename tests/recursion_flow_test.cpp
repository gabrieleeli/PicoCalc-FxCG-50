// v1.24.0: Recursion alla parita' dai tasti, con il firmware vero (app_rig, solo
// Pimoroni Pico Plus 2 W): voci RC-01...RC-32 di ANALISI_FONTI_v1.24.0 (elenco
// delle formule, TYPE, n.an··, SEL+S, DELETE, SET con l'origine, SET UP,
// TABLE a passi con AC = Break, FORMULA, DEL, PHASE, WEB passo a passo con il
// giudizio, GPH-CON/GPH-PLT, G⇔T, V-WIN, TRACE, ZOOM, SKETCH, pan, Dual Screen,
// G-Solve assente), FILE (.pcrecur) e riavvio (sezione 0x0107 v2).
#include "app_rig.hpp"
#include "recursion.hpp"
#include "run_matrix.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <cmath>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;

namespace {
RecursionApp::Probe probe(testrig::Rig& r) {
    RecursionApp* a = r.active<RecursionApp>();
    return a ? a->probe() : RecursionApp::Probe{};
}
std::string screen(testrig::Rig& r) { return probe(r).screen; }
void reboot(std::unique_ptr<testrig::Rig>& r) {
    CHECK(r->fw.saveNow());
    r.reset();
    r = std::make_unique<testrig::Rig>();
}
bool fileExists(const std::string& path) {
    files::Entry e;
    return board::host::ramCard().stat(path, e) == files::Status::Ok && !e.directory;
}
void shift(testrig::Rig& r, std::uint8_t key) { r.key(pk::F7); r.key(key); }
bool fkeys(testrig::Rig& r, std::initializer_list<const char*> want) {
    const auto p = probe(r);
    int i = 0;
    bool ok = true;
    for (const char* w : want) ok = ok && p.fkeys[static_cast<std::size_t>(i++)] == w;
    if (!ok) std::fprintf(stderr, "  F1-F6: [%s] [%s] [%s] [%s] [%s] [%s] (%s)\n", p.fkeys[0].c_str(), p.fkeys[1].c_str(), p.fkeys[2].c_str(),
                          p.fkeys[3].c_str(), p.fkeys[4].c_str(), p.fkeys[5].c_str(), p.screen.c_str());
    return ok;
}
// Campo k del modulo (SET: Start, End, termini iniziali, anStr...): lo seleziona e scrive il valore.
void field(testrig::Rig& r, int k, const std::string& value) {
    for (int i = 0; i < 20 && probe(r).field != k; ++i) r.key(pk::Down);
    r.enter(value);
}

// RC-01, RC-02, RC-05, RC-06: elenco, TYPE, n.an·· e scrittura delle formule.
void formulas(std::unique_ptr<testrig::Rig>& r) {
    r->type("8");
    CHECK(r->fw.apps().activeId() == AppId::Recursion && screen(*r) == "list");
    CHECK(fkeys(*r, {"SEL+S", "DELETE", "TYPE", "n.an\xC2\xB7\xC2\xB7", "SET", "TABLE"}));
    CHECK(r->ws().recursion.type == rec::Type::An1);
    // an+1 = 2an + 1 (riga an): un carattere apre la riga, F2 inserisce an
    r->type("2");
    CHECK(probe(*r).editing && fkeys(*r, {"n", "an", "bn", "cn", "", ""}));
    r->key(pk::F2); r->type("+1"); r->key(pk::Enter);
    CHECK(!probe(*r).editing && r->ws().modeVars.recFormula == "2rec_an+1");
    // bn+1 = 0.5bn (riga bn): EXE apre la riga, F3 inserisce bn
    r->key(pk::Down);
    CHECK(probe(*r).line == 1);
    r->key(pk::Enter); r->type("0.5"); r->key(pk::F3); r->key(pk::Enter);
    CHECK(r->ws().recursion.f[0][1] == "0.5rec_bn");
    // n.an·· (F4) apre la riga con il nome scelto
    r->key(pk::Down);
    r->key(pk::F4);
    CHECK(fkeys(*r, {"n", "an", "bn", "cn", "", ""}));
    r->key(pk::F1);                                                          // n
    CHECK(probe(*r).editing);
    r->type("+1"); r->key(pk::Enter);
    CHECK(r->ws().recursion.f[0][2] == "rec_n+1");
    // un nome che il tipo non ammette: Syntax ERROR, la formula non cambia
    r->key(pk::Enter); r->key(pk::Backspace); r->key(pk::Backspace); r->key(pk::Backspace); r->key(pk::Backspace); r->key(pk::Backspace);
    r->key(pk::Backspace); r->key(pk::Backspace); r->key(pk::Backspace);
    r->type("2"); r->key(pk::Enter);
    CHECK(!r->error() && r->ws().recursion.f[0][2] == "2");
    // TYPE (F3): an = f(n) ha solo n nel menu; an+2 ha due pagine
    r->key(pk::Up); r->key(pk::Up);
    r->key(pk::F3);
    CHECK(fkeys(*r, {"an", "an+1", "an+2", "", "", ""}));
    r->key(pk::F1);
    CHECK(r->ws().recursion.type == rec::Type::An);
    r->key(pk::F4);
    CHECK(fkeys(*r, {"n", "", "", "", "", ""}));
    r->key(pk::F1); r->type("+5"); r->key(pk::Enter);
    CHECK(r->ws().recursion.f[2][0] == "rec_n+5" && r->ws().modeVars.recFormula == "2rec_an+1");   // formule per tipo
    r->key(pk::F3); r->key(pk::F3);
    CHECK(r->ws().recursion.type == rec::Type::An2);
    r->key(pk::F4);
    CHECK(fkeys(*r, {"n", "an", "an+1", "bn", "bn+1", "\xE2\x96\xB6"}));
    r->key(pk::F3);                                                          // an+1
    r->type("+"); r->key(pk::F2); r->key(pk::Enter);
    CHECK(r->ws().recursion.f[1][0] == "rec_an1+rec_an");
    // an = f(n) non ammette an: Syntax ERROR
    r->key(pk::F3); r->key(pk::F1);
    r->key(pk::Down);
    r->key(pk::Enter); r->type("rec_an+1"); r->key(pk::Enter);
    CHECK(r->error() && r->errorTitle().find("Syntax") != std::string::npos && r->ws().recursion.f[2][1].empty());
    r->closeError();
    if (probe(*r).editing) r->key(pk::Esc);
    r->key(pk::Up);
    r->key(pk::F3); r->key(pk::F2);                                          // torna ad an+1
    CHECK(r->ws().recursion.type == rec::Type::An1 && probe(*r).line == 0);
}

// RC-07, RC-08: SEL+S (selezione, stile, colore) e DELETE con conferma.
void selectStyle(std::unique_ptr<testrig::Rig>& r) {
    r->key(pk::Down); r->key(pk::Down);                                      // riga cn ("2")
    r->key(pk::F1);
    CHECK(fkeys(*r, {"SELECT", "STYLE", "COLOR", "", "", ""}));
    r->key(pk::F1);
    CHECK(!r->ws().recursion.select[0][2]);
    r->key(pk::F1);                                                          // il sottomenu resta aperto
    CHECK(r->ws().recursion.select[0][2]);
    r->key(pk::F2);                                                          // STYLE: Normal Thick Broken Dot Thin
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Enter);
    CHECK(r->ws().recursion.look[0][2].style == LineStyle::Broken);
    r->key(pk::F1); r->key(pk::F3);                                          // COLOR
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Down); r->key(pk::Enter);
    CHECK(r->ws().recursion.look[0][2].color == 3 && fkeys(*r, {"SEL+S", "DELETE", "TYPE"}));   // la scelta torna alla barra
    r->key(pk::F2);                                                          // DELETE
    r->key(pk::F6);                                                          // No
    CHECK(r->ws().recursion.f[0][2] == "2");
    r->key(pk::F2); r->key(pk::F1);                                          // Si'
    CHECK(r->ws().recursion.f[0][2].empty());
    r->key(pk::Up); r->key(pk::Up);
}

// RC-09, RC-10, RC-11, RC-12: SET (Start, End, origine a0/a1, termini, anStr) e SET UP.
void set(std::unique_ptr<testrig::Rig>& r) {
    r->key(pk::F5);
    CHECK(screen(*r) == "set" && fkeys(*r, {"a0", "a1", "", "", "", "OK"}));
    field(*r, 1, "6");                                                       // End
    field(*r, 2, "1");                                                       // a0
    field(*r, 3, "4");                                                       // b0
    field(*r, 5, "3");                                                       // anStr (dopo c0)
    r->key(pk::F6);
    const ModeVariables& m = r->ws().modeVars;
    CHECK(screen(*r) == "list" && m.recStart == 0 && m.recEnd == 6 && m.recInitial[0] == 1 && m.recInitial[3] == 4 && m.recNStart[0] == 3);
    // origine a1: Start = 0 non va (Range ERROR), Start = 1 si'
    r->key(pk::F5); r->key(pk::F2);
    CHECK(screen(*r) == "set");
    r->key(pk::F6);
    CHECK(r->error() && r->errorTitle().find("Range") != std::string::npos);
    r->closeError();
    if (screen(*r) != "set") { r->key(pk::F5); r->key(pk::F2); }
    field(*r, 0, "1");                                                       // Start
    field(*r, 2, "1");                                                       // a1
    r->key(pk::F6);
    CHECK(!r->error() && r->ws().recursion.origin == 1 && r->ws().modeVars.recStart == 1 && r->ws().modeVars.recInitial[1] == 1);
    // ritorno all'origine a0 (Start 0, End 6)
    r->key(pk::F5); r->key(pk::F1);
    field(*r, 0, "0");
    r->key(pk::F6);
    CHECK(r->ws().recursion.origin == 0 && r->ws().modeVars.recStart == 0);
    // Start >= End: Range ERROR
    r->key(pk::F5); field(*r, 0, "6"); r->key(pk::F6);
    CHECK(r->error());
    r->closeError();
    if (screen(*r) == "set") { field(*r, 0, "0"); r->key(pk::F6); }
    CHECK(screen(*r) == "list" && r->ws().modeVars.recStart == 0);
    // SET UP (SHIFT MENU): ΣDisplay, Dual Screen, Draw Type
    r->key(pk::F10);
    CHECK(screen(*r) == "setup");
    r->key(pk::Esc);
    CHECK(screen(*r) == "list" && !r->ws().recursion.sigma);
    // V-WIN dalle formule (SHIFT F3)
    shift(*r, pk::F3);
    CHECK(screen(*r) == "window");
    r->key(pk::F6);
    CHECK(screen(*r) == "list");
}

// RC-13...RC-16, RC-24...RC-30, RC-32: tabella, grafici, TRACE, ZOOM, SKETCH, pan, G⇔T.
void tableGraph(std::unique_ptr<testrig::Rig>& r) {
    r->key(pk::F6);                                                          // TABLE
    r->settle();
    auto p = probe(*r);
    CHECK(screen(*r) == "table" && p.rows == 7 && p.firstN == 0 && p.columns == (std::vector<int>{0, 1}) && r->ws().recursion.table);
    CHECK(fkeys(*r, {"FORMULA", "DEL", "PHASE", "WEB-GPH", "GPH-CON", "GPH-PLT"}));
    CHECK_EQ_STR(p.cell, "an(0)=1");
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Right);
    p = probe(*r);
    CHECK(p.row == 2 && p.col == 1 && p.cell == "bn(2)=1");                  // bn: 4, 2, 1
    r->key(pk::End);
    CHECK_EQ_STR(probe(*r).cell, "bn(6)=0.0625");
    // VARS › RECURSION › Result: la tabella come matrice
    CHECK_NOTHROW(runCalculation(r->ws(), "rec_result"));
    // GPH-CON e TRACE: ←→ sui punti, ↑↓ cambia successione
    r->key(pk::F5);
    p = probe(*r);
    CHECK(screen(*r) == "graph" && p.graph == "con" && fkeys(*r, {"TRACE", "ZOOM", "V-WIN", "SKETCH", "", "G\xE2\x87\x94T"}));
    r->key(pk::F1);
    CHECK(probe(*r).tracing && probe(*r).trace == "n=0  an=1");
    r->key(pk::Right); r->key(pk::Right);
    CHECK_EQ_STR(probe(*r).trace, "n=2  an=7");
    r->key(pk::Down);
    CHECK_EQ_STR(probe(*r).trace, "n=2  bn=1");
    r->key(pk::Esc);
    CHECK(!probe(*r).tracing && screen(*r) == "graph");
    // G-Solve (F5) non c'e': nulla cambia
    r->key(pk::F5);
    CHECK(screen(*r) == "graph" && !r->error());
    // ZOOM: IN, OUT, ORIG, + e −, BOX, FACTOR, AUTO
    const ViewWindow v0 = r->ws().view;
    r->key(pk::F2);
    CHECK(fkeys(*r, {"BOX", "FACTOR", "IN", "OUT", "AUTO", "ORIG"}));
    r->key(pk::F3);
    CHECK(r->ws().view.xmax - r->ws().view.xmin < v0.xmax - v0.xmin);
    r->key(pk::F2); r->key(pk::F6);
    CHECK(r->ws().view == v0);
    r->type("-");
    CHECK(r->ws().view.xmax - r->ws().view.xmin > v0.xmax - v0.xmin);
    r->type("+");
    CHECK(std::abs((r->ws().view.xmax - r->ws().view.xmin) - (v0.xmax - v0.xmin)) < 1e-9);
    r->key(pk::F2); r->key(pk::F6);
    r->key(pk::F2); r->key(pk::F1);                                          // BOX
    CHECK(probe(*r).pointer == "box1");
    for (int i = 0; i < 10; ++i) r->key(pk::Right);
    r->key(pk::Enter);
    for (int i = 0; i < 10; ++i) { r->key(pk::Right); r->key(pk::Up); }
    r->key(pk::Enter);
    CHECK(probe(*r).pointer.empty() && r->ws().view.xmax - r->ws().view.xmin < v0.xmax - v0.xmin);
    r->key(pk::F2); r->key(pk::F2);                                          // FACTOR
    CHECK(screen(*r) == "factor");
    r->key(pk::F6);
    CHECK(screen(*r) == "graph");
    r->key(pk::F2); r->key(pk::F5);                                          // AUTO: tutti i punti
    CHECK(r->ws().view.xmin < 0 && r->ws().view.xmax > 6 && r->ws().view.ymax > 127);
    // pan
    const double x0 = r->ws().view.xmin;
    r->key(pk::Right);
    CHECK(r->ws().view.xmin > x0);
    r->key(pk::F2); r->key(pk::F6);
    // SKETCH: Vert, Line, Cls
    r->key(pk::F4);
    CHECK(fkeys(*r, {"Cls", "Plot", "Line", "Vert", "Hztl", ""}));
    r->key(pk::F4);
    CHECK(probe(*r).pointer == "vert");
    r->key(pk::Enter);
    CHECK(probe(*r).sketches == 1);
    r->key(pk::F4); r->key(pk::F3); r->key(pk::Enter); r->key(pk::Right); r->key(pk::Enter);
    CHECK(probe(*r).sketches == 2);
    r->key(pk::F4); r->key(pk::F1);
    CHECK(probe(*r).sketches == 0);
    // V-WIN dal grafico
    r->key(pk::F3);
    CHECK(screen(*r) == "window");
    r->key(pk::F6);
    CHECK(screen(*r) == "graph");
    // G⇔T (F6 e SHIFT F6)
    r->key(pk::F6);
    CHECK(screen(*r) == "table");
    shift(*r, pk::F6);
    CHECK(screen(*r) == "graph");
    r->key(pk::Esc);                                                         // EXIT: alla tabella
    CHECK(screen(*r) == "table");
    r->key(pk::F6);                                                          // GPH-PLT
    CHECK(screen(*r) == "graph" && probe(*r).graph == "plt");
    r->key(pk::Esc);
    // PHASE: due successioni, la prima su X
    r->key(pk::F3);
    p = probe(*r);
    CHECK(screen(*r) == "graph" && p.graph == "phase" && p.phaseX == 0 && p.phaseY == 1);
    r->key(pk::F1);
    CHECK_EQ_STR(probe(*r).trace, "n=0  an=1  bn=4");
    r->key(pk::Esc); r->key(pk::Esc);
    // DEL della tabella (conferma): Result non c'e' piu'
    r->key(pk::F2); r->key(pk::F1);
    CHECK(screen(*r) == "list" && !r->ws().recursion.table);
    CHECK_THROWS(runCalculation(r->ws(), "rec_result"));
    // FORMULA torna all'elenco
    r->key(pk::F6); r->settle();
    r->key(pk::F1);
    CHECK(screen(*r) == "list");
}

// RC-20...RC-23: WEB passo a passo con il giudizio (estensione).
void web(std::unique_ptr<testrig::Rig>& r) {
    r->key(pk::F6); r->settle();
    r->key(pk::F4);                                                          // WEB-GPH
    auto p = probe(*r);
    CHECK(screen(*r) == "web" && p.webSeq == 0 && p.webLines[0] == 0 && p.verdict == "an: EXE linea 0/12");
    r->key(pk::Enter); r->key(pk::Enter);
    CHECK(probe(*r).webLines[0] == 2);
    r->key(pk::Down);                                                        // bn
    CHECK(probe(*r).webSeq == 1);
    for (int i = 0; i < 12; ++i) r->key(pk::Enter);
    r->settle();
    p = probe(*r);
    CHECK(p.webLines[1] == 12 && p.verdict == "bn: converge a 0");
    r->key(pk::F1);
    CHECK(!probe(*r).tracing);                                               // TRACE non segue la ragnatela
    r->key(pk::Up);
    for (int i = 0; i < 10; ++i) r->key(pk::Enter);
    r->settle();
    CHECK(probe(*r).verdict == "an: diverge");                               // an+1 = 2an+1 da 3
    r->key(pk::Esc);
    CHECK(screen(*r) == "table");
    // WEB con an+2: errore
    r->key(pk::F1);
    r->key(pk::F3); r->key(pk::F3);                                          // TYPE an+2
    r->key(pk::F5); field(*r, 1, "6"); r->key(pk::F6);
    r->key(pk::F6); r->settle();
    CHECK(screen(*r) == "table" && probe(*r).columns == std::vector<int>{0});
    r->key(pk::F4);
    CHECK(r->error() && r->errorDetail().find("WEB") != std::string::npos);
    r->closeError();
    r->key(pk::F1);
    r->key(pk::F3); r->key(pk::F2);                                          // an+1
}

// RC-13 (AC = Break), RC-12 (Σ), RC-19 (PHASE con Σ), RC-31 (Dual Screen T+G).
void breakSigmaDual(std::unique_ptr<testrig::Rig>& r) {
    r->ws().modeVars.recFormula = "rec_an+1";                                // 2an+1 supera 1E100 prima di n = 999
    r->key(pk::F5); field(*r, 1, "999"); r->key(pk::F6);
    r->key(pk::F6);                                                          // 1000 righe a passi (200 per passo)
    CHECK(probe(*r).running);
    r->key(pk::Break);
    CHECK(r->error() && (r->errorTitle() + r->errorDetail()).find("Break") != std::string::npos);
    r->closeError();
    auto p = probe(*r);
    CHECK(!p.running && p.rows > 0 && p.rows < 1000 && !r->ws().recursion.table && screen(*r) == "table");
    r->ws().modeVars.recFormula = "2rec_an+1";
    r->key(pk::F1);
    r->key(pk::F5); field(*r, 1, "6"); r->key(pk::F6);
    // ΣDisplay On (SET UP): colonne Σan Σbn, GPH-CON con an / Σan, PHASE an / Σan
    r->key(pk::F10);
    r->key(pk::Right);                                                       // ΣDisplay: Off -> On
    r->key(pk::Down); r->key(pk::Left);                                      // Dual Screen: Off -> T+G
    r->key(pk::F6);
    CHECK(r->ws().recursion.sigma && r->ws().recursion.dual);
    r->key(pk::F6); r->settle();
    p = probe(*r);
    CHECK(screen(*r) == "table" && p.rows == 7);
    r->key(pk::End); r->key(pk::Right); r->key(pk::Right);
    CHECK_EQ_STR(probe(*r).cell, "\xCE\xA3" "an(6)=247");                    // 1+3+7+15+31+63+127
    r->key(pk::F5);
    CHECK(fkeys(*r, {"an", "", "", "", "", "\xCE\xA3" "an"}));
    r->key(pk::F6);
    p = probe(*r);
    CHECK(screen(*r) == "graph" && p.graph == "con" && p.sums && !p.dualTable);
    r->key(pk::F1);
    CHECK_EQ_STR(probe(*r).trace, "n=0  \xCE\xA3" "an=1");
    r->key(pk::Esc);
    r->key(pk::F6);                                                          // G⇔T: tabella sotto il grafico
    CHECK(screen(*r) == "table" && probe(*r).dualTable);
    r->key(pk::F3);
    CHECK(fkeys(*r, {"an", "", "", "", "", "\xCE\xA3" "an"}));
    r->key(pk::F1);
    CHECK(probe(*r).graph == "phase" && !probe(*r).sums);
    r->key(pk::Esc);
    r->key(pk::F10);
    r->key(pk::Left); r->key(pk::Down); r->key(pk::Right);                   // Σ Off, Dual Off
    r->key(pk::F6);
    CHECK(!r->ws().recursion.sigma && !r->ws().recursion.dual);
    r->key(pk::Esc);
    CHECK(screen(*r) == "list");
}

// RC-38: FILE (OPTN): SAVE·AS e OPEN del .pcrecur v2; RC-39: riavvio.
void filesAndReboot(std::unique_ptr<testrig::Rig>& r) {
    r->key(pk::F8);                                                          // OPTN: FILE
    r->key(pk::Down); r->key(pk::Enter);                                     // SAVE·AS
    r->enter("SUCC");
    CHECK(fileExists("PICOCALC/RECUR/SUCC.pcrecur"));
    const rec::State saved = r->ws().recursion;
    r->ws().modeVars.recEnd = 9; r->ws().recursion.f[0][1] = "";
    r->key(pk::F8); r->key(pk::Enter);                                       // OPEN
    r->key(pk::Enter);
    CHECK(!r->error() && r->ws().modeVars.recEnd == 6 && r->ws().recursion.f[0][1] == "0.5rec_bn" &&
          r->ws().modeVars.recFormula == "2rec_an+1" && r->ws().recursion.look[0][2] == saved.look[0][2]);
    r->home();
    reboot(r);
    CHECK(r->ws().recursion.f[0][1] == "0.5rec_bn" && r->ws().recursion.f[2][0] == "rec_n+5" &&
          r->ws().recursion.look[0][2].style == LineStyle::Broken && r->ws().modeVars.recNStart[0] == 3);
    r->type("8");
    CHECK(screen(*r) == "list");
    r->home();
}
} // namespace

int main() {
    auto r = std::make_unique<testrig::Rig>();
    formulas(r);
    selectStyle(r);
    set(r);
    tableGraph(r);
    web(r);
    breakSigmaDual(r);
    filesAndReboot(r);
    return testutil::finish("recursion_flow_test");
}
