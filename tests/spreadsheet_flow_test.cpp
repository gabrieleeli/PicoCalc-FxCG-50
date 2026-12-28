// v1.29.0 (solo Pimoroni Pico Plus 2 W): Spreadsheet alla parita' del capitolo 9
// con i tasti veri del firmware simulato, un caso per ogni voce «I» della tabella
// di docs/reports/ANALISI_FONTI_v1.29.0.md (§4): griglia, immissione, GRAB, CLIP,
// file con Auto Save (SD assente, piena, protetta, estratta, file diverso), CSV,
// SEQ, FILL, SORT, INSERT, DELETE, CLEAR, FORMAT, CONDIT, GRAPH, CALC, STORE,
// RECALL, SET UP, striscia di eActivity, MEMORY e Geometry.
#include "app_rig.hpp"
#include "app_registry.hpp"
#include "csv_io.hpp"
#include "eactivity.hpp"
#include "mem_pools.hpp"
#include "geometry.hpp"
#include "spreadsheet.hpp"
#include "stat_engine.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::app;
using files::Status;
using testrig::Rig;
namespace pk = fx::pckey;

namespace {
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, SHIFT = pk::F7, OPTN = pk::F8, VARS = pk::F9, SETUP = pk::F10, AC = pk::Break;
files::RamFileSystem& card() { return static_cast<files::RamFileSystem&>(board::host::ramCard()); }
SpreadsheetApp* app(Rig& r) { return r.active<SpreadsheetApp>(); }
SpreadsheetApp::Probe P(Rig& r) { auto* a = app(r); return a ? a->probe(r.fw.apps().context()) : SpreadsheetApp::Probe{}; }
std::string box(Rig& r) { return P(r).box; }
std::string sel(Rig& r) { return P(r).selection; }
sheet::State& S(Rig& r) { return r.ws().sheet; }
sheet::Ref R(const std::string& t) { sheet::Ref x; CHECK(sheet::parseRef(t, x)); return x; }
SpreadsheetApp::Shown shown(Rig& r, const char* t) { const sheet::Ref x = R(t); return app(r)->shown(r.fw.apps().context(), x.col, x.row); }
double val(Rig& r, const char* t) { double v = NAN; return S(r).sheet.numberAt(R(t), v) ? v : NAN; }
std::string text(Rig& r, const char* t) { const auto* c = S(r).sheet.cell(R(t)); return c ? sheet::editText(*c) : std::string(); }
bool blank(Rig& r, const char* t) { const auto* c = S(r).sheet.cell(R(t)); return !c || c->blank(); }
void clearCard() {
    card().setPresent(true);
    card().setCapacity(16u * 1024u * 1024u);
    for (const char* dir : {"PICOCALC/SHEET", "PICOCALC/CSV"}) {
        std::vector<files::Entry> list;
        if (card().list(dir, list) == Status::Ok) for (const auto& e : list) if (!e.directory) CHECK(card().remove(files::join(dir, e.name)) == Status::Ok);
    }
}
bool onCard(const std::string& name) { return card().exists("PICOCALC/SHEET/" + name + ".pcsheet"); }
// Foglio di un file sulla scheda.
sheet::Sheet fileSheet(const std::string& name) {
    std::vector<std::uint8_t> payload;
    sheet::Sheet s;
    CHECK(files::TypedStore(card()).open(files::FileType::Spreadsheet, name + ".pcsheet", payload) == Status::Ok);
    CHECK(sheet::decodeFile(payload.data(), payload.size(), s));
    return s;
}
void writeSheet(const std::string& name, const sheet::Sheet& s) {
    CHECK(files::TypedStore(card()).save(files::FileType::Spreadsheet, name + ".pcsheet", sheet::encodeFile(s)) == Status::Ok);
}
// La modalita' da un foglio vuoto e una scheda senza fogli.
void fresh(Rig& r) {
    r.closeError();
    r.home();
    clearCard();
    sheet::reset(S(r));
    r.ws().settings.angle = AngleMode::Degrees;
    r.ws().settings.display = {};
    r.type("4");
    r.settle();
    CHECK(app(r) != nullptr && P(r).screen == "grid");
}
void go(Rig& r, const std::string& cell) { r.key(pk::F2); r.key(pk::F4); r.key(pk::F1); r.enter(cell); r.settle(); }   // EDIT, JUMP, GO
void put(Rig& r, const std::string& cell, const std::string& input) { go(r, cell); r.enter(input); r.settle(); }
void fillCells(Rig& r, std::initializer_list<std::pair<const char*, const char*>> cells) { for (const auto& c : cells) put(r, c.first, c.second); }
void shiftKey(Rig& r, const char* ch) { r.key(SHIFT); r.type(ch); }
std::string error(Rig& r) { const std::string t = r.error() ? r.errorTitle() + ": " + r.errorDetail() : ""; r.closeError(); return t; }
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
bool near(double a, double b, double rel = 1e-9) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }
using Keys = std::array<std::string, 6>;
#define UP "\xE2\x86\x91"
#define DOWN "\xE2\x86\x93"
#define LEFT "\xE2\x86\x90"
#define RIGHT "\xE2\x86\x92"
#define MORE "\xE2\x96\xB6"

// ================================================================ 4.1 celle e immissione
void enterConstants(Rig& r) {                                       // SS-01, SS-02
    fresh(r);
    r.enter("7+3");
    r.enter("sin(30)");
    CHECK(val(r, "A1") == 10 && val(r, "A2") == 0.5 && S(r).cursor == R("A3"));
    CHECK_EQ_STR(shown(r, "A1").text, "10");
    r.enter("A1*2");
    CHECK(val(r, "A3") == 20 && S(r).sheet.cell(R("A3"))->kind == sheet::Kind::Number);
    put(r, "A1", "50");
    CHECK(val(r, "A3") == 20);                                      // fissata
}
void enterText(Rig& r) {                                            // SS-03
    fresh(r);
    r.enter("\"PRICE");
    CHECK(S(r).sheet.cell(R("A1"))->kind == sheet::Kind::Text && shown(r, "A1").text == "PRICE");
    r.key(pk::Up);
    CHECK_EQ_STR(box(r), "PRICE");                                  // le virgolette non si mostrano…
    r.key(EXE);
    CHECK_EQ_STR(box(r), "\"PRICE");                                // …se non in modifica
    r.key(EXE);
    r.ws().memory.store('A', 2); r.ws().memory.store('B', 5);
    r.enter("AB");
    CHECK(val(r, "A2") == 10);                                      // senza virgolette: A×B
}
void priceTable(Rig& r) {                                           // SS-04, X3 (9-11)
    fresh(r);
    fillCells(r, {{"A1", "\"PRICE"}, {"B1", "\"QUANTITY"}, {"C1", "\"TOTAL"}, {"A2", "35"}, {"A3", "52"}, {"A4", "78"}, {"B2", "15"}, {"B3", "15"}, {"B4", "20"}});
    put(r, "C2", "=A2*B2");
    CHECK(val(r, "C2") == 525);
    go(r, "C2");
    CHECK_EQ_STR(box(r), "=A2\xC3\x97" "B2");
    r.key(pk::F2); r.key(pk::F2);                                   // EDIT, COPY
    r.key(pk::Down); r.key(pk::F1);                                 // PASTE in C3
    r.key(pk::Down); r.key(pk::F1);                                 // PASTE in C4
    r.settle();
    r.key(EXIT);
    CHECK(val(r, "C3") == 780 && val(r, "C4") == 1560);
    CHECK_EQ_STR(text(r, "C4"), "=A4*B4");
}
void enterErrors(Rig& r) {                                          // SS-05, SS-13
    fresh(r);
    r.enter("5");
    go(r, "A1");
    r.enter("=3+");
    CHECK(starts(error(r), "Syntax ERROR") && P(r).editing && val(r, "A1") == 5);
    CHECK_EQ_STR(box(r), "=3+");
    r.enter("4");
    CHECK(val(r, "A1") == 7 && !P(r).editing);
    r.enter("1/0");
    CHECK(starts(error(r), "Math ERROR") && P(r).editing && blank(r, "A2"));
    r.key(EXIT);
    r.enter("sqrt(-1)");
    CHECK(starts(error(r), "Non-Real ERROR"));
    r.key(EXIT);
    CHECK(P(r).screen == "grid" && blank(r, "A2"));
}
void catalogVars(Rig& r) {                                          // SS-06
    fresh(r);
    r.ws().lists[0] = {1, 2, 3};
    r.type("=");
    r.key(OPTN);
    CHECK(P(r).screen == "menu");
    r.type("s");                                                    // salta alla lettera
    r.key(EXE);
    CHECK(P(r).editing && box(r).size() > 1 && box(r)[0] == '=');
    r.key(AC);
    r.type("=Sum(");
    r.key(VARS);
    CHECK(P(r).screen == "menu");
    r.key(EXIT);
    r.type("List 1)*A2");
    r.key(EXE);
    r.settle();
    CHECK(val(r, "A1") == 0);
    put(r, "A2", "2");
    CHECK(val(r, "A1") == 12);
}
void overwrite(Rig& r) {                                            // SS-09
    fresh(r);
    r.enter("12");
    go(r, "A1");
    CHECK_EQ_STR(box(r), "12");
    r.type("9");
    CHECK(P(r).screen == "edit" && box(r) == "9");
    r.key(EXE);
    CHECK(val(r, "A1") == 9);
}
void exitRestores(Rig& r) {                                         // SS-10
    fresh(r);
    r.enter("12");
    go(r, "A1");
    r.type("999");
    r.key(EXIT);
    CHECK(val(r, "A1") == 12 && P(r).screen == "grid" && S(r).cursor == R("A1") && box(r) == "12");
}
void editCell(Rig& r) {                                             // SS-11 (9-8)
    fresh(r);
    r.enter("=1+2");
    go(r, "A1");
    r.key(pk::F2); r.key(pk::F3);                                   // EDIT, CELL: cursore di testo all'inizio
    CHECK(P(r).editing && box(r) == "=1+2");
    r.key(pk::Right); r.type("5");
    CHECK_EQ_STR(box(r), "=51+2");
    r.key(EXIT);
    CHECK_EQ_STR(text(r, "A1"), "=1+2");
    r.key(pk::F2); r.key(pk::F3); r.key(pk::Right); r.type("5"); r.key(EXE);
    r.settle();
    CHECK(val(r, "A1") == 53);
    put(r, "B1", "1/3");                                            // un numero non toccato tiene tutte le cifre (Q1)
    go(r, "B1"); r.key(pk::F2); r.key(pk::F3); r.key(EXE);
    CHECK(val(r, "B1") == 1.0 / 3);
}
void moveAfterEntry(Rig& r) {                                       // SS-12
    fresh(r);
    r.enter("1");
    CHECK(S(r).cursor == R("A2"));
    r.key(SETUP);
    r.key(pk::Down); r.key(pk::Down); r.key(pk::Right);             // Move: Right
    r.key(EXIT);
    CHECK(S(r).moveRight);
    r.enter("2");
    CHECK(S(r).cursor == R("B2") && val(r, "A2") == 2);
}
void entryMenu(Rig& r) {                                            // SS-15, SS-23
    fresh(r);
    r.type("=");
    CHECK(P(r).fkeys == Keys({"GRAB", "$", ":", "If", "CELL", "RELATNL"}));
    r.key(pk::F4); r.type("A1"); r.key(pk::F6);
    CHECK(P(r).fkeys == Keys({"=", "\xE2\x89\xA0", ">", "<", "\xE2\x89\xA5", "\xE2\x89\xA4"}));
    r.key(pk::F2);
    CHECK(P(r).fkeys[0] == "GRAB");                                 // dopo la scelta si torna alla prima barra
    r.type("0,1,");
    r.key(pk::F5);
    CHECK(P(r).fkeys == Keys({"Min", "Max", "Mean", "Med", "Sum", "Prod"}));
    r.key(pk::F5);
    r.key(pk::F2); r.type("B"); r.key(pk::F2); r.type("1"); r.key(pk::F3); r.type("B2");
    CHECK_EQ_STR(box(r), "=CellIf(A1\xE2\x89\xA0" "0,1,CellSum($B$1:B2");
    r.key(pk::F6); r.key(EXIT);                                     // EXIT esce dal sottomenu
    CHECK(P(r).editing && P(r).fkeys[0] == "GRAB");
    r.key(EXIT);                                                    // poi annulla
    CHECK(!P(r).editing && blank(r, "A1"));
    r.enter("CellSum(1)");                                          // non e' un intervallo
    CHECK(starts(error(r), "Syntax ERROR"));
}

// ================================================================ 4.2 griglia, casella, menu
void fileNameShown(Rig& r) {                                        // SS-17
    fresh(r);
    CHECK_EQ_STR(P(r).title, "SHEET");
    r.key(pk::F1); r.key(pk::F1); r.enter("CONTI");
    CHECK_EQ_STR(P(r).title, "CONTI");
}
void editBox(Rig& r) {                                              // SS-18
    fresh(r);
    r.enter("=2*3/4");
    go(r, "A1");
    CHECK_EQ_STR(box(r), "=2\xC3\x97" "3\xC3\xB7" "4");
    shiftKey(r, "8"); r.key(pk::Right); r.key(pk::Down);
    CHECK_EQ_STR(box(r), "A1:B2");
    r.key(EXIT);
    r.key(pk::Home); r.key(pk::Left); r.key(pk::Left);
    CHECK_EQ_STR(box(r), "SHEET");
}
void textBar(Rig& r) {                                              // SS-19
    fresh(r);
    r.enter("\"QUANTITATIVO");
    CHECK_EQ_STR(shown(r, "A1").text, "QUANTITA");                 // tagliato alla cella
    r.enter("123456789012");
    CHECK_EQ_STR(shown(r, "A2").text, "1.235E11");                 // meno cifre finche' ci sta
    r.enter("1/3");
    CHECK_EQ_STR(shown(r, "A3").text, "0.333333");
    r.key(EXIT);
    // la barra: pixel neri nella prima colonna della cella di testo, nessuno accanto al numero
    r.home(); r.type("4"); r.settle();
    std::vector<std::uint16_t> px(320u * 320u);
    r.fw.draw(board::graphics());
    board::graphics().copyTo(gfx::Rect{0, 0, 320, 320}, px.data(), 320);
    int bar = 0, none = 0;
    for (int y = 42; y < 50; ++y) { bar += px[static_cast<std::size_t>(y * 320 + 33)] == statplot::paletteColor(6); none += px[static_cast<std::size_t>((y + 20) * 320 + 33)] == statplot::paletteColor(6); }
    CHECK(bar == 8 && none == 0);
}
void errorShown(Rig& r) {                                           // SS-20
    fresh(r);
    r.enter("=1/B1");
    CHECK_EQ_STR(shown(r, "A1").text, "ERROR");
    put(r, "B1", "4");
    CHECK_EQ_STR(shown(r, "A1").text, "0.25");
}
void mainMenu(Rig& r) {                                             // SS-21
    fresh(r);
    CHECK(P(r).fkeys == Keys({"FILE", "EDIT", "DELETE", "INSERT", "CLEAR", MORE}));
    r.key(pk::F6);
    CHECK(P(r).fkeys == Keys({"GRAPH", "CALC", "STORE", "RECALL", "CONDIT", MORE}));
    r.key(pk::F1);
    CHECK(P(r).fkeys == Keys({"GRAPH1", "GRAPH2", "GRAPH3", "SELECT", "", "SET"}));
    r.key(EXIT); r.key(pk::F6); r.key(pk::F2);
    CHECK(P(r).fkeys[0] == "1-VAR" && P(r).fkeys[1] == "2-VAR" && P(r).fkeys[2] == "REG" && P(r).fkeys[5] == "SET");
    r.key(EXIT); r.key(pk::F6); r.key(pk::F3);
    CHECK(P(r).fkeys == Keys({"VAR", "LIST", "FILE", "MAT", "VCT", ""}));
    r.key(EXIT); r.key(pk::F6); r.key(pk::F4);
    CHECK(P(r).fkeys == Keys({"LIST", "FILE", "MAT", "VCT", "", ""}));
    r.key(EXIT);
    r.key(pk::F1);
    CHECK(P(r).fkeys == Keys({"NEW", "OPEN", "SAVE\xC2\xB7" "AS", "RECALCS", "CSV", ""}));
    r.key(EXIT); r.key(pk::F2);
    CHECK(P(r).fkeys == Keys({"CUT", "COPY", "CELL", "JUMP", "SEQ", MORE}));
    r.key(pk::F6);
    CHECK(P(r).fkeys == Keys({"FILL", "SORTASC", "SORTDES", "", "", MORE}));
    r.key(EXIT);
    CHECK(P(r).fkeys[0] == "FILE" && P(r).screen == "grid");
}
void wholeRowMenu(Rig& r) {                                         // SS-22
    fresh(r);
    r.key(pk::Left);
    CHECK(P(r).fkeys == Keys({"", "EDIT", "DELETE", "INSERT", "CLEAR", MORE}));
    r.key(pk::F1);
    CHECK(P(r).fkeys[1] == "EDIT" && P(r).screen == "grid");        // F1 vuoto
    r.key(EXIT);
    CHECK(P(r).fkeys[0] == "FILE");
}
void grab(Rig& r) {                                                 // SS-24 (9-12)
    fresh(r);
    r.enter("7");
    go(r, "B1");
    r.type("=");
    r.key(pk::F1);
    CHECK(P(r).screen == "grab" && P(r).fkeys == Keys({"SET", "GO", "TOP" UP, "TOP" LEFT, "BTM" DOWN, "BTM" RIGHT}));
    r.key(pk::Left);
    r.key(pk::F1);
    r.type("+5");
    CHECK_EQ_STR(box(r), "=A1+5");
    r.key(EXE); r.settle();
    CHECK(val(r, "B1") == 12);
    r.type("="); r.key(pk::F1); r.key(pk::F5); CHECK(sel(r) == "B999");
    r.key(pk::F6); CHECK(sel(r) == "Z999");
    r.key(pk::F3); CHECK(sel(r) == "Z1");
    r.key(pk::F4); CHECK(sel(r) == "A1");
    r.key(pk::F2); r.enter("D7"); CHECK(sel(r) == "D7");
    r.key(EXIT);
    CHECK(P(r).screen == "edit" && box(r) == "=" && S(r).cursor == R("B2"));   // GRAB annullato
    r.key(EXIT);
}
void grabClip(Rig& r) {                                             // SS-25, X8 (9-20)
    fresh(r);
    for (int i = 1; i <= 5; ++i) { S(r).sheet.setNumber(sheet::Ref{0, i}, i); S(r).sheet.setNumber(sheet::Ref{1, i}, i + 5); }
    go(r, "C1");
    r.type("="); r.key(pk::F5); r.key(pk::F5);                      // CELL, Sum
    r.key(pk::F1); r.key(pk::F4);                                   // GRAB, TOP←
    shiftKey(r, "8");
    r.key(pk::Right); for (int i = 0; i < 4; ++i) r.key(pk::Down);
    CHECK(sel(r) == "A1:B5");
    r.key(EXE);
    CHECK_EQ_STR(box(r), "=CellSum(A1:B5");
    r.type(")"); r.key(EXE); r.settle();
    CHECK(val(r, "C1") == 55);
}

// ================================================================ 4.3 selezione
void cursorKeys(Rig& r) {                                           // SS-26
    fresh(r);
    for (int i = 0; i < 20; ++i) r.key(pk::Down);
    for (int i = 0; i < 8; ++i) r.key(pk::Right);
    CHECK(S(r).cursor == R("I21") && S(r).top == 10 && S(r).left == 4);
    r.key(pk::Up); r.key(pk::Left);
    CHECK(S(r).cursor == R("H20"));
    r.key(pk::F2); r.key(pk::F4); r.key(pk::F4); r.key(pk::F2); r.key(pk::F4); r.key(pk::F5);   // BTM↓, BTM→
    r.key(pk::Right); r.key(pk::Down);
    CHECK(S(r).cursor == R("Z999") && sel(r) == "Z999");
}
void wholeRow(Rig& r) {                                             // SS-27
    fresh(r);
    go(r, "A2");
    r.key(pk::Left);
    CHECK(sel(r) == "A2:Z2" && box(r) == "A2:Z2");
    r.key(pk::Down);
    CHECK(sel(r) == "A3:Z3");
    r.key(pk::Right);
    CHECK(sel(r) == "A3");
}
void wholeColumn(Rig& r) {                                          // SS-28
    fresh(r);
    go(r, "C1");
    r.key(pk::Up);
    CHECK(sel(r) == "C1:C999");
    r.key(pk::Right);
    CHECK(sel(r) == "D1:D999");
    r.key(pk::Down);
    CHECK(sel(r) == "D1");
}
void wholeSheet(Rig& r) {                                           // SS-29
    fresh(r);
    r.key(pk::Left); r.key(pk::Left);
    CHECK(sel(r) == "A1:Z999" && box(r) == "SHEET");
    r.key(EXIT);
    CHECK(sel(r) == "A1");
    r.key(pk::Up); r.key(pk::Up);
    CHECK(sel(r) == "A1:Z999");
    r.key(pk::Down);
    CHECK(sel(r) == "A1");
}
void clip(Rig& r) {                                                 // SS-30 (9-7)
    fresh(r);
    go(r, "B2");
    shiftKey(r, "8");
    r.key(pk::Right); r.key(pk::Down); r.key(pk::Down);
    CHECK(sel(r) == "B2:C4" && box(r) == "B2:C4");
    r.key(EXIT);
    CHECK(sel(r) == "C4" && S(r).cursor == R("C4") && P(r).screen == "grid");
    shiftKey(r, "8"); r.key(pk::Up); r.key(pk::Left);
    CHECK(sel(r) == "B3:C4");
    r.key(EXIT);
}
void clipRows(Rig& r) {                                             // SS-31
    fresh(r);
    go(r, "A3"); r.key(pk::Left);
    shiftKey(r, "8"); r.key(pk::Down); r.key(pk::Down); r.key(pk::Right);
    CHECK(sel(r) == "A3:Z5");
    r.key(EXIT);
    go(r, "B1"); r.key(pk::Up);
    shiftKey(r, "8"); r.key(pk::Right);
    CHECK(sel(r) == "B1:C999");
    r.key(EXIT);
}
void jump(Rig& r) {                                                 // SS-32
    fresh(r);
    auto j = [&](std::uint8_t k) { r.key(pk::F2); r.key(pk::F4); r.key(k); };
    r.key(pk::F2); r.key(pk::F4);
    CHECK(P(r).fkeys == Keys({"GO", "TOP" UP, "TOP" LEFT, "BTM" DOWN, "BTM" RIGHT, ""}));
    r.key(EXIT); r.key(EXIT);
    CHECK(P(r).screen == "grid");
    go(r, "k25"); CHECK(sel(r) == "K25");
    j(pk::F2); CHECK(sel(r) == "K1");
    j(pk::F4); CHECK(sel(r) == "K999");
    j(pk::F3); CHECK(sel(r) == "A999");
    j(pk::F5); CHECK(sel(r) == "Z999");
    j(pk::F1); r.enter("A1000");
    CHECK(starts(error(r), "Argument ERROR"));
    r.key(EXIT);
    CHECK(P(r).screen == "grid");
    go(r, "B2:C3"); CHECK(sel(r) == "B2:C3");                       // estensione Q28
    r.key(EXIT);
}

// ================================================================ 4.4 file, Auto Save, CSV, ricalcolo
void newFile(Rig& r, const std::string& name) { r.key(pk::F1); r.key(pk::F1); r.enter(name); r.settle(); }
void defaultSheet(Rig& r) {                                         // SS-33
    fresh(r);
    CHECK(S(r).file == "SHEET.pcsheet" && S(r).sheet.empty() && !onCard("SHEET"));   // A7: niente scheda finche' e' vuoto
}
void fileNew(Rig& r) {                                              // SS-34
    fresh(r);
    r.enter("1");
    newFile(r, "CONTI");
    CHECK(!r.error() && S(r).file == "CONTI.pcsheet" && S(r).sheet.empty() && onCard("SHEET") && onCard("CONTI"));
    CHECK(fileSheet("SHEET").size() == 1);                          // il foglio di prima salvato
    r.key(pk::F1); r.key(pk::F1);
    r.type("ABCDEFGHI");                                            // al piu' 8 caratteri
    r.key(EXE); r.settle();
    CHECK(S(r).file == "ABCDEFGH.pcsheet");
}
void fileNewExisting(Rig& r) {                                      // SS-35
    fresh(r);
    sheet::Sheet s;
    s.setNumber(R("B2"), 42);
    writeSheet("CONTI", s);
    newFile(r, "CONTI");
    CHECK(S(r).file == "CONTI.pcsheet" && val(r, "B2") == 42 && S(r).synced && !S(r).unsaved);
}
void fileOpen(Rig& r) {                                             // SS-36
    fresh(r);
    sheet::Sheet s;
    s.setNumber(R("A1"), 5);
    s.setFormula(R("A2"), "=A1*2");
    writeSheet("AAA", s);
    s.setNumber(R("A1"), 7);
    writeSheet("BBB", s);
    r.key(pk::F1); r.key(pk::F2);
    CHECK(P(r).screen == "open" && P(r).fkeys[0] == "DELETE");
    r.key(pk::Down); r.key(EXE); r.settle();
    CHECK(S(r).file == "BBB.pcsheet" && val(r, "A2") == 14);
    r.key(pk::F1); r.key(pk::F2); r.key(EXIT);
    CHECK(S(r).file == "BBB.pcsheet" && P(r).screen == "grid");
}
void fileDelete(Rig& r) {                                           // SS-37
    fresh(r);
    writeSheet("AAA", sheet::Sheet{});
    writeSheet("BBB", sheet::Sheet{});
    r.key(pk::F1); r.key(pk::F2);
    r.key(pk::F1);                                                  // DELETE
    CHECK(P(r).screen == "confirm");
    r.key(pk::F6);                                                  // No
    CHECK(onCard("AAA") && P(r).screen == "open");
    r.key(pk::F1); r.key(pk::F1);                                   // Yes
    CHECK(!onCard("AAA") && onCard("BBB") && P(r).screen == "open" && S(r).file == "SHEET.pcsheet");
    r.key(EXIT);
    CHECK(P(r).screen == "grid");
}
void fileDeleteOpen(Rig& r) {                                       // SS-38
    fresh(r);
    newFile(r, "CONTI");
    r.enter("5"); r.settle();
    r.key(pk::F1); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1);
    CHECK(!onCard("CONTI") && S(r).file == "SHEET.pcsheet" && S(r).sheet.empty());
    r.key(EXIT);
    r.home();
    CHECK(!onCard("CONTI") && !onCard("SHEET"));                    // e non ritorna
}
void fileSaveAs(Rig& r) {                                           // SS-39
    fresh(r);
    r.enter("5");
    writeSheet("VECCHIO", sheet::Sheet{});
    r.key(pk::F1); r.key(pk::F3);
    CHECK(P(r).screen == "save");
    for (int i = 0; i < 8; ++i) r.key(pk::Backspace);
    r.enter("VECCHIO");                                             // esiste: conferma
    CHECK(P(r).screen == "save" && fileSheet("VECCHIO").empty());
    r.key(pk::F6);                                                  // No: si torna al nome
    CHECK(P(r).screen == "save");
    r.key(EXE); r.key(pk::F1);                                      // Si'
    CHECK(P(r).screen == "grid" && S(r).file == "VECCHIO.pcsheet" && fileSheet("VECCHIO").size() == 1 && !S(r).unsaved);
}
void autoSaveLeave(Rig& r) {                                        // SS-40 (A2)
    fresh(r);
    r.enter("5"); r.enter("=A1*2"); r.settle();
    CHECK(S(r).unsaved && !onCard("SHEET"));
    r.home();
    CHECK(onCard("SHEET") && !S(r).unsaved && S(r).synced && fileSheet("SHEET") == S(r).sheet);
    r.type("4"); r.settle();
    CHECK(val(r, "A2") == 10 && !S(r).unsaved);                     // rientrando niente da salvare
    r.home();
}
void idle(Rig& r, std::uint32_t ms) { for (std::uint32_t t = 0; t < ms; t += 250) { board::host::advance(250); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } } }
void autoSaveIdle(Rig& r) {                                         // SS-40 (A2, A3)
    fresh(r);
    r.enter("5"); r.settle();
    idle(r, 25000);
    CHECK(!onCard("SHEET"));
    idle(r, 8000);
    CHECK(onCard("SHEET") && !S(r).unsaved);                        // dopo 30 s di riposo
    r.enter("6"); r.settle();
    idle(r, 32000);
    CHECK(fileSheet("SHEET").size() == 1);                          // al piu' una scrittura al minuto
    idle(r, 35000);
    CHECK(fileSheet("SHEET").size() == 2);
    // a passi: una modifica durante la scrittura resta da salvare
    for (int i = 1; i <= 900; ++i) S(r).sheet.setText(sheet::Ref{2, i}, "\"riga di testo numero " + std::to_string(i));
    r.enter("7"); r.settle();
    for (int i = 0; i < 1000 && !P(r).writing; ++i) idle(r, 250);
    CHECK(P(r).writing);
    r.enter("8"); r.settle();
    idle(r, 5000);
    CHECK(!P(r).writing && S(r).unsaved && fileSheet("SHEET").size() == 903);
    r.home();
    CHECK(!S(r).unsaved && fileSheet("SHEET").size() == 904);
}
void autoSaveNoCard(Rig& r) {                                       // SS-41 (A4, A5): assente ed estratta
    fresh(r);
    card().setPresent(false);
    r.enter("5"); r.settle();
    idle(r, 32000);
    CHECK(S(r).unsaved && P(r).title == "! SHEET" && !r.error());
    r.home();
    CHECK(S(r).unsaved && val(r, "A1") == 5);                       // resta nel record
    CHECK(r.fw.saveNow());
    r.type("4"); r.settle();
    r.key(pk::F1); r.key(pk::F1); r.enter("ALTRO");                 // A5: NEW chiede prima di perderlo
    CHECK(P(r).screen == "confirm");
    r.key(pk::F6);
    CHECK(S(r).file == "SHEET.pcsheet" && val(r, "A1") == 5);
    card().setPresent(true);
    r.home();
    CHECK(onCard("SHEET") && !S(r).unsaved);                        // tornata la scheda si salva
    r.type("4"); r.settle();
    r.enter("6");
    r.key(pk::F1); r.key(pk::F2);                                   // con l'elenco aperto la scheda si estrae
    card().setPresent(false);
    r.key(EXE);
    CHECK(P(r).screen == "confirm" || r.error());
    r.closeError();
    r.key(pk::F6);
    r.closeError();
    CHECK(val(r, "A1") == 5);
    card().setPresent(true);
    r.home();
}
void autoSaveFull(Rig& r) {                                         // SS-41: piena
    fresh(r);
    r.enter("5"); r.home();
    CHECK(onCard("SHEET"));
    r.type("4"); r.settle();
    r.enter("6"); r.settle();
    card().setCapacity(card().used() + 8);
    r.home();
    CHECK(S(r).unsaved && fileSheet("SHEET").size() == 1);          // il file di prima e' intero
    card().setCapacity(16u * 1024u * 1024u);
    r.type("4"); r.home();
    CHECK(!S(r).unsaved && fileSheet("SHEET").size() == 2);
}
class Locked final : public files::FileSystem {                     // microSD protetta in scrittura
public:
    explicit Locked(files::FileSystem& u) : u_(u) {}
    const char* name() const noexcept override { return u_.name(); }
    Status status() override { return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& o) override { return u_.list(d, o); }
    Status stat(const std::string& p, files::Entry& o) override { return u_.stat(p, o); }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& o) override { return u_.openRead(p, o); }
    Status openWrite(const std::string&, std::unique_ptr<files::Writer>&) override { ++writes; return Status::IoError; }
    Status remove(const std::string&) override { return Status::IoError; }
    Status rename(const std::string&, const std::string&) override { return Status::IoError; }
    Status makeDirs(const std::string& p) override { files::Entry e; return u_.stat(p, e) == Status::Ok ? Status::Ok : Status::IoError; }
    Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
    int writes{0};
private:
    files::FileSystem& u_;
};
void autoSaveProtected(Rig& r) {                                    // SS-41: protetta
    fresh(r);
    r.enter("5"); r.home(); r.type("4"); r.settle();
    r.enter("6"); r.settle();
    Locked locked(card());
    board::host::setFileSystem(&locked);
    idle(r, 32000);
    CHECK(S(r).unsaved && P(r).title == "! SHEET" && locked.writes == 1);
    idle(r, 50000);
    CHECK(locked.writes == 1);                                      // un tentativo al minuto
    idle(r, 12000);
    CHECK(locked.writes == 2);
    board::host::setFileSystem(&card());
    r.home();
    CHECK(!S(r).unsaved && fileSheet("SHEET").size() == 2);
}
void autoSaveConflict(Rig& r) {                                     // SS-42 (A6)
    fresh(r);
    r.enter("5"); r.home();
    sheet::Sheet other;                                             // il file cambia dal PC (o e' un'altra scheda)
    other.setNumber(R("Z9"), 99);
    writeSheet("SHEET", other);
    r.type("4"); r.settle(); r.enter("6"); r.home();
    CHECK(fileSheet("SHEET") == other && onCard("SHEET2") && fileSheet("SHEET2").size() == 2 && S(r).file == "SHEET2.pcsheet");
    r.type("4"); r.settle(); r.enter("7"); r.home();
    CHECK(fileSheet("SHEET2").size() == 3 && !onCard("SHEET3"));    // il nome nuovo e' suo
    // un file con le stesse celle non e' un conflitto
    writeSheet("SHEET2", S(r).sheet);
    S(r).synced = false; S(r).unsaved = true;
    r.type("4"); r.home();
    CHECK(S(r).file == "SHEET2.pcsheet" && !onCard("SHEET3") && !S(r).unsaved);
}
class Counting final : public files::FileSystem {
public:
    explicit Counting(files::FileSystem& u) : u_(u) {}
    const char* name() const noexcept override { return u_.name(); }
    Status status() override { ++ops; return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& o) override { ++ops; return u_.list(d, o); }
    Status stat(const std::string& p, files::Entry& o) override { ++ops; return u_.stat(p, o); }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& o) override { ++ops; return u_.openRead(p, o); }
    Status openWrite(const std::string& p, std::unique_ptr<files::Writer>& o) override { ++ops; ++writes; return u_.openWrite(p, o); }
    Status remove(const std::string& p) override { ++ops; return u_.remove(p); }
    Status rename(const std::string& a, const std::string& b) override { ++ops; return u_.rename(a, b); }
    Status makeDirs(const std::string& p) override { ++ops; return u_.makeDirs(p); }
    Status freeSpace(std::uint64_t& b) override { ++ops; return u_.freeSpace(b); }
    int ops{0}, writes{0};
private:
    files::FileSystem& u_;
};
void autoSaveNoWear(Rig& r) {                                       // SS-43 (A1, A7)
    fresh(r);
    r.enter("5"); r.enter("=A1+1"); r.home();
    Counting n(card());
    board::host::setFileSystem(&n);
    r.type("4"); r.settle();
    r.key(pk::Down); r.key(pk::Right);
    go(r, "A1"); r.key(pk::F2); r.key(pk::F3); r.key(EXE);          // modifica che non cambia nulla
    r.settle();
    idle(r, 95000);
    r.home();
    CHECK(n.ops == 0);
    r.type("4"); r.settle();
    for (int k = 0; k < 40; ++k) { r.enter(std::to_string(k)); idle(r, 3000); }   // due minuti di immissioni continue
    CHECK(n.writes == 0);
    idle(r, 31000);
    CHECK(n.writes == 1);
    r.home();
    CHECK(n.writes == 1);
    board::host::setFileSystem(&card());
}
void setAuto(Rig& r, bool on) { r.key(SETUP); if (S(r).autoCalc != on) r.key(pk::Right); r.key(EXIT); r.settle(); CHECK(S(r).autoCalc == on); }
void recalcManual(Rig& r) {                                         // SS-44
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"B1", "=A1+1"}, {"C1", "=B1+1"}});
    setAuto(r, false);
    put(r, "A1", "10");
    CHECK(val(r, "B1") == 2 && val(r, "C1") == 3);
    r.key(pk::F1); r.key(pk::F4); r.settle();                       // FILE, RECALCS
    CHECK(val(r, "B1") == 11 && val(r, "C1") == 12);
}
void recalcAC(Rig& r) {                                             // SS-45, SS-46
    fresh(r);
    r.enter("1");
    for (int i = 2; i <= 999; ++i) S(r).sheet.setFormula(sheet::Ref{0, i}, "=A" + std::to_string(i - 1) + "+1");
    sheet::recalculate(S(r).sheet, r.ws().evalContext());
    CHECK(val(r, "A999") == 999);
    setAuto(r, false);
    put(r, "A1", "1001");
    r.key(pk::F1); r.fw.rawKey(testrig::press(pk::F4));             // RECALCS: parte, un passo solo
    CHECK(P(r).busy && !P(r).modal);
    r.fw.rawKey(testrig::press(pk::Down));                          // la tastiera risponde
    CHECK(S(r).cursor == R("A3"));
    r.fw.rawKey(testrig::press(AC));
    r.settle();
    int fresh_ = 0, old = 0;
    for (int i = 2; i <= 999; ++i) { const double v = val(r, sheet::refName(sheet::Ref{0, i}).c_str()); fresh_ += v == 1000 + i; old += v == i; }
    CHECK(fresh_ > 0 && old > 0 && fresh_ + old == 998);            // calcolate: valore nuovo; le altre: quello di prima
    setAuto(r, true);
    CHECK(val(r, "A999") == 1999);
}
void autoCalcOnOff(Rig& r) {                                        // SS-47, SS-48
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"B1", "=A1+1"}});
    CHECK(val(r, "B1") == 2);
    put(r, "A1", "5");
    CHECK(val(r, "B1") == 6);
    setAuto(r, false);
    put(r, "A1", "7");
    put(r, "C1", "=B1*2");                                          // solo la formula appena scritta
    CHECK(val(r, "B1") == 6 && val(r, "C1") == 12);
    setAuto(r, true);
    CHECK(val(r, "B1") == 8 && val(r, "C1") == 16);
    // all'apertura di un file
    sheet::Sheet s;
    s.setNumber(R("A1"), 3); s.setFormula(R("A2"), "=A1*5");
    writeSheet("ZZZ", s);
    newFile(r, "ZZZ");
    CHECK(val(r, "A2") == 15);
}
void circular(Rig& r) {                                             // SS-49
    fresh(r);
    r.enter("=A1"); r.settle();
    CHECK(starts(error(r), "Circular ERROR") && shown(r, "A1").text == "ERROR");
    put(r, "B1", "=5");
    CHECK(!r.error());                                              // il ciclo di prima non riapre la finestra
    put(r, "A1", "3");
    CHECK(shown(r, "A1").text == "3" && val(r, "B1") == 5);
}
void writeCsv(const std::string& name, const std::string& t) { CHECK(csv::save(card(), name, t) == Status::Ok); }
void loadCsv(Rig& r, int index = 0) { r.key(pk::F1); r.key(pk::F5); r.key(pk::F1); for (int i = 0; i < index; ++i) r.key(pk::Down); r.key(EXE); r.settle(); }
void csvLoad(Rig& r) {                                              // SS-50
    fresh(r);
    writeCsv("DATI", "1,2\n,3.5\n");
    put(r, "Z9", "77");
    loadCsv(r);
    CHECK(!r.error() && val(r, "A1") == 1 && val(r, "B1") == 2 && blank(r, "A2") && val(r, "B2") == 3.5 && blank(r, "Z9") && S(r).sheet.size() == 3 && S(r).unsaved);
}
void csvErrors(Rig& r) {                                            // SS-51, SS-52
    fresh(r);
    r.enter("5");
    std::string wide = "1";
    for (int i = 0; i < 26; ++i) wide += ",1";
    writeCsv("A", "1,2,3\n4,5,ciao\n");
    writeCsv("B", wide + "\n");
    loadCsv(r, 0);
    CHECK(r.errorTitle() == "Format ERROR" && r.errorDetail().find("riga 2, colonna 3") != std::string::npos);
    r.closeError();
    loadCsv(r, 1);
    CHECK(r.errorTitle() == "Invalid Data Size");
    r.closeError();
    CHECK(val(r, "A1") == 5 && S(r).sheet.size() == 1 && P(r).screen == "grid");
}
void csvSave(Rig& r) {                                              // SS-54
    fresh(r);
    fillCells(r, {{"A1", "2"}, {"B1", "=A1*3"}, {"A2", "=1/0"}, {"B2", "1.5"}});
    r.key(pk::F1); r.key(pk::F5); r.key(pk::F2);
    CHECK(P(r).screen == "csv");
    for (int i = 0; i < 8; ++i) r.key(pk::Backspace);
    r.enter("USCITA"); r.settle();
    std::vector<std::uint8_t> b;
    CHECK(csv::load(card(), "USCITA", b) == Status::Ok);
    CHECK_EQ_STR(std::string(b.begin(), b.end()), "2,6\r\n,1.5\r\n");
}
void csvSet(Rig& r) {                                               // SS-55 (3-20)
    fresh(r);
    r.key(pk::F1); r.key(pk::F5); r.key(pk::F3);
    CHECK(P(r).screen == "form" && P(r).lines == std::vector<std::string>({"CSV Separator=,", "CSV Decimal=."}));
    r.key(pk::Down); r.key(pk::Right); r.key(EXIT);
    CHECK(starts(error(r), "Argument ERROR"));                      // , e , insieme no
    r.key(pk::Up); r.key(pk::Right); r.key(EXIT);
    CHECK(r.ws().settings.csvSeparator == ';' && r.ws().settings.csvDecimal == ',');
    writeCsv("IT", "1,5;2\n");
    loadCsv(r);
    CHECK(val(r, "A1") == 1.5 && val(r, "B1") == 2);
    r.ws().settings.csvSeparator = ','; r.ws().settings.csvDecimal = '.';
}

// ================================================================ 4.5 EDIT
void pasteReplacesCut(Rig& r) {                                     // SS-56
    fresh(r);
    r.enter("5"); go(r, "A1");
    r.key(pk::F2); r.key(pk::F2);
    CHECK(P(r).pasting && P(r).fkeys == Keys({"PASTE", "COPY", "CELL", "JUMP", "SEQ", MORE}));
    r.key(EXIT);
    CHECK(!P(r).pasting && P(r).fkeys[0] == "FILE");
    r.key(pk::F2);
    CHECK(P(r).fkeys[0] == "CUT");
    r.key(pk::F1);
    CHECK(P(r).pasting && P(r).fkeys[0] == "PASTE" && val(r, "A1") == 5);
    r.key(pk::Down); r.key(pk::F1); r.settle();
    CHECK(blank(r, "A1") && val(r, "A2") == 5 && !P(r).pasting);
}
void pasteRepeat(Rig& r) {                                          // SS-57
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"B1", "2"}});
    go(r, "A1:B1");
    r.key(pk::F2); r.key(pk::F2);
    r.key(pk::Left);                                                // dopo CLIP il cursore e' alla fine
    r.key(pk::Down); r.key(pk::F1);
    r.key(pk::Down); r.key(pk::F1);
    r.settle();
    CHECK(P(r).pasting && val(r, "A2") == 1 && val(r, "B2") == 2 && val(r, "A3") == 1 && val(r, "B3") == 2);
    r.key(EXIT);
    CHECK(!P(r).pasting);
}
void pasteOutside(Rig& r) {                                         // SS-59, SS-64
    fresh(r);
    put(r, "B2", "=A1+5");
    go(r, "B2"); r.key(pk::F2); r.key(pk::F2);
    r.key(pk::Up); r.key(pk::F1); r.settle();                       // B1: la riga esce
    CHECK_EQ_STR(text(r, "B1"), "=A?+5");
    CHECK(shown(r, "B1").text == "ERROR");
    r.key(EXIT);
    go(r, "B1:B2"); r.key(pk::F2); r.key(pk::F2);
    r.key(pk::F4); r.key(pk::F1); r.enter("B999");                  // JUMP durante PASTE: si torna a PASTE
    CHECK(P(r).pasting && P(r).fkeys[0] == "PASTE" && sel(r) == "B999");
    r.key(pk::F1);
    CHECK(starts(error(r), "Range ERROR") && blank(r, "B999"));
    r.key(EXIT);
}
void cutRecalculates(Rig& r) {                                      // SS-62, X5 (9-15)
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"B1", "=A1+5"}, {"C1", "=B1+5"}});
    setAuto(r, false);
    go(r, "B1"); r.key(pk::F2); r.key(pk::F1);
    r.key(pk::Down); r.key(pk::F1); r.settle();
    CHECK(val(r, "B2") == 6 && val(r, "C1") == 5 && blank(r, "B1"));
}
void sequence(Rig& r) {                                             // SS-65, SS-67, X2 (9-9)
    fresh(r);
    put(r, "B3", "99");
    go(r, "B1");
    r.key(pk::F2); r.key(pk::F5);
    CHECK(P(r).formTitle == "Sequence" && P(r).lines == std::vector<std::string>({"Expr=", "Var=X", "Start=", "End=", "Incre=1", "1st Cell=B1"}));
    r.enter("X^2+1"); r.enter("X"); r.enter("2"); r.enter("10"); r.enter("2");
    CHECK(P(r).fkeys[5] == "EXE");
    r.key(pk::F6); r.settle();
    CHECK(P(r).screen == "grid" && val(r, "B1") == 5 && val(r, "B2") == 17 && val(r, "B3") == 37 && val(r, "B4") == 65 && val(r, "B5") == 101 && blank(r, "B6"));
    r.key(pk::F2); r.key(pk::F5);                                   // errore: il modulo resta
    r.enter("1/X"); r.enter("X"); r.enter("0"); r.enter("3"); r.enter("1"); r.key(EXE); r.settle();
    CHECK(starts(error(r), "Math ERROR") && P(r).screen == "form" && val(r, "B1") == 5);
    r.key(EXIT);
    CHECK(P(r).screen == "grid");
}
void fill(Rig& r) {                                                 // SS-69 (9-16)
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"A2", "2"}, {"A3", "3"}, {"B1", "=A1*2"}, {"B3", "9"}});
    go(r, "B1:B3");
    r.key(pk::F2); r.key(pk::F6); r.key(pk::F1);
    CHECK(P(r).formTitle == "Fill" && P(r).lines == std::vector<std::string>({"Formula==A1*2", "Cell Range=B1:B3"}));
    r.key(pk::F6); r.settle();
    CHECK(val(r, "B2") == 4 && val(r, "B3") == 6);
    CHECK_EQ_STR(text(r, "B3"), "=A3*2");
}
void sort(Rig& r) {                                                 // SS-71, SS-72
    fresh(r);
    fillCells(r, {{"A1", "3"}, {"A2", "1"}, {"A3", "2"}});
    go(r, "A1:A3"); r.key(pk::F2); r.key(pk::F6); r.key(pk::F2); r.settle();
    CHECK(val(r, "A1") == 1 && val(r, "A2") == 2 && val(r, "A3") == 3);
    go(r, "A1:A3"); r.key(pk::F2); r.key(pk::F6); r.key(pk::F3); r.settle();
    CHECK(val(r, "A1") == 3 && val(r, "A3") == 1);
    put(r, "A2", "=1+1");
    go(r, "A1:A3"); r.key(pk::F2); r.key(pk::F6); r.key(pk::F2);
    CHECK(starts(error(r), "Syntax ERROR") && val(r, "A1") == 3);
}

// ================================================================ 4.6 DELETE, INSERT, CLEAR
void rows123(Rig& r) { fresh(r); fillCells(r, {{"A1", "1"}, {"A2", "2"}, {"A3", "3"}, {"B3", "=A1+A3"}}); }
void deleteWhole(Rig& r) {                                          // SS-73
    rows123(r);
    go(r, "A2"); r.key(pk::Left); r.key(pk::F3); r.settle();
    CHECK(val(r, "A2") == 3 && val(r, "B2") == 4 && blank(r, "A3") && sel(r) == "A2");
    CHECK_EQ_STR(text(r, "B2"), "=A1+A2");
}
void deleteMenu(Rig& r) {                                           // SS-74
    rows123(r);
    go(r, "B1:B2"); r.key(pk::F3);
    CHECK(P(r).fkeys == Keys({"ROW", "COLUMN", "ALL", "", "", ""}));
    r.key(EXIT);
    CHECK(P(r).fkeys[2] == "DELETE" && val(r, "A2") == 2);
    r.key(pk::F3); r.key(pk::F1); r.settle();
    CHECK(val(r, "A1") == 3 && blank(r, "A2"));
    CHECK_EQ_STR(text(r, "B1"), "=A?+A1");
    CHECK(shown(r, "B1").text == "ERROR");
    go(r, "A5"); r.key(pk::F3); r.key(pk::F2); r.settle();          // COLUMN
    CHECK(blank(r, "B1") && !blank(r, "A1"));
}
void deleteAll(Rig& r) {                                            // SS-75
    rows123(r);
    r.key(pk::F3); r.key(pk::F3);
    CHECK(P(r).screen == "confirm");
    r.key(pk::F6);
    CHECK(S(r).sheet.size() == 4);
    r.key(pk::F3); r.key(pk::F3); r.key(pk::F1);
    CHECK(S(r).sheet.empty() && sel(r) == "A1");
}
void insertMenu(Rig& r) {                                           // SS-76, SS-77
    rows123(r);
    go(r, "A2:A3"); r.key(pk::F4);
    CHECK(P(r).fkeys == Keys({"ROW", "COLUMN", "", "", "", ""}));
    r.key(pk::F1); r.settle();
    CHECK(blank(r, "A2") && blank(r, "A3") && val(r, "A4") == 2 && val(r, "B5") == 4);
    CHECK_EQ_STR(text(r, "B5"), "=A1+A5");
    put(r, "A999", "7");
    go(r, "A1"); r.key(pk::F4); r.key(pk::F1);
    CHECK(starts(error(r), "Range ERROR") && val(r, "A999") == 7 && val(r, "A1") == 1);
    go(r, "B1"); r.key(pk::Up); r.key(pk::F4); r.settle();          // colonna intera: subito
    CHECK(blank(r, "B5") && val(r, "C5") == 4);
}
void clearMenu(Rig& r) {                                            // SS-79…SS-81
    const sheet::Format red{sheet::Red, sheet::Yellow, true};
    auto setup = [&] { fresh(r); r.enter("5"); S(r).sheet.setFormat(R("A1"), red); go(r, "A1"); r.key(pk::F5); };
    setup();
    CHECK(P(r).fkeys == Keys({"CONTENT", "FORMAT", "ALL", "", "", ""}));
    r.key(pk::F1); r.settle();
    CHECK(blank(r, "A1") && S(r).sheet.cell(R("A1"))->format == red);
    setup(); r.key(pk::F2); r.settle();
    CHECK(val(r, "A1") == 5 && S(r).sheet.cell(R("A1"))->format.isDefault());
    setup(); r.key(pk::F3); r.settle();
    CHECK(S(r).sheet.empty());
}

// ================================================================ 4.8 FORMAT
void formatDialog(Rig& r) {                                         // SS-89 (9-13)
    fresh(r);
    r.enter("5"); go(r, "A1");
    shiftKey(r, "5");
    CHECK(P(r).screen == "format");
    r.type("13");                                                   // Char Color, Red
    r.type("27");                                                   // Area Color, Yellow
    r.type("31");                                                   // Paint Style, Normal
    r.key(EXIT); r.settle();
    CHECK(P(r).screen == "grid" && S(r).sheet.cell(R("A1"))->format == (sheet::Format{sheet::Red, sheet::Yellow, true}));
    shiftKey(r, "5"); r.type("12"); r.key(AC); r.settle();          // Cancel
    CHECK(S(r).sheet.cell(R("A1"))->format.ink == sheet::Red && P(r).screen == "grid");
    shiftKey(r, "5"); r.key(EXE); r.key(pk::Up); r.key(EXE); r.key(EXIT); r.settle();   // con le frecce
    CHECK(S(r).sheet.cell(R("A1"))->format.ink == sheet::Blue);
}
void formatRange(Rig& r) {                                          // SS-90
    fresh(r);
    go(r, "B1"); r.key(pk::Up);                                     // colonna intera
    shiftKey(r, "5"); r.type("26"); r.key(EXIT); r.settle();
    CHECK(S(r).sheet.size() == 999 && shown(r, "B1").area == sheet::Cyan && S(r).sheet.cell(R("B999"))->format.area == sheet::Cyan);
}
std::size_t pixels(Rig& r, int x, int y, int w, int h, std::uint16_t col) {
    std::vector<std::uint16_t> px(320u * 320u);
    r.fw.draw(board::graphics());
    board::graphics().copyTo(gfx::Rect{0, 0, 320, 320}, px.data(), 320);
    std::size_t n = 0;
    for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) n += px[static_cast<std::size_t>(j * 320 + i)] == col;
    return n;
}
void formatDrawn(Rig& r) {                                          // SS-91
    fresh(r);
    fillCells(r, {{"B2", "88"}, {"C2", "88"}});
    const std::uint16_t yellow = statplot::paletteColor(5), red = statplot::paletteColor(1);
    S(r).sheet.setFormat(R("B2"), sheet::Format{sheet::Red, sheet::Yellow, true});
    S(r).sheet.setFormat(R("C2"), sheet::Format{sheet::Red, sheet::Yellow, false});
    CHECK(pixels(r, 88, 56, 58, 20, yellow) > 700 && pixels(r, 146, 56, 58, 20, yellow) == 0);   // Normal pieno, Lighter chiaro
    CHECK(pixels(r, 88, 56, 58, 20, red) > 10 && pixels(r, 146, 56, 58, 20, red) > 10);
}

// ================================================================ 4.9 CONDIT
void openCondit(Rig& r) { r.key(pk::F6); r.key(pk::F5); }
void conditionScreen(Rig& r) {                                      // SS-93…SS-96, SS-103
    fresh(r);
    go(r, "A1:B2"); openCondit(r);
    CHECK(P(r).screen == "condition" && P(r).fkeys[0] == "COND1" && P(r).fkeys[1] == "COND2");
    CHECK(P(r).lines == std::vector<std::string>({"", "Value Of Cell", "Cell<Value", "", "No Format Set"}));
    r.key(pk::Down);
    CHECK(P(r).fkeys[0] == "CELLVAL" && P(r).fkeys[1] == "EXPRESS");
    r.key(pk::F2);
    CHECK(P(r).lines.size() == 4 && P(r).lines[1] == "Expression");
    r.key(pk::F1);
    r.key(pk::Down);
    CHECK(P(r).fkeys[2] == "C=\xE2\x96\xA1" && P(r).fkeys[5] == MORE);
    r.key(pk::F1);
    CHECK(P(r).lines.size() == 6);                                  // V1 e V2
    r.key(pk::Down); r.enter("2*3"); r.enter("10^2");
    CHECK(P(r).lines[3] == "6" && P(r).lines[4] == "100");          // valori
    CHECK(P(r).fkeys[0] == "SETFORM" && P(r).fkeys[1] == "NOFORM");
    r.key(pk::F1); r.type("13"); r.key(EXIT);
    CHECK(P(r).lines[5] == "1234567890ABCXYZ");
    r.key(pk::F2);
    CHECK(P(r).lines[5] == "No Format Set");
    r.key(pk::F1); r.type("13"); r.key(EXIT);
    r.key(EXIT); r.settle();
    const auto* c = S(r).sheet.conditions(R("B2"));
    CHECK(P(r).screen == "grid" && c && (*c)[0].op == sheet::CondOp::Between && (*c)[0].v2 == 100 && (*c)[0].format.ink == sheet::Red && !(*c)[1].hasFormat);
    openCondit(r);                                                  // riaperta: gli stessi valori
    CHECK(P(r).lines[3] == "6");
    r.key(EXIT);
}
void conditionErrorBlank(Rig& r) {                                  // SS-97
    fresh(r);
    fillCells(r, {{"A1", "=1/0"}, {"A2", "5"}});
    go(r, "A1:A3"); openCondit(r);
    r.key(pk::Down); r.key(pk::Down); r.key(pk::F3); r.key(pk::Down);                            // C=□
    CHECK(P(r).fkeys[1] == "ERROR" && P(r).fkeys[2] == "BLANK");
    r.key(pk::F2);
    CHECK(P(r).lines[3] == "ERROR");
    r.key(pk::Down); r.key(pk::F1); r.type("13"); r.key(EXIT);
    r.key(pk::Down); r.key(pk::F2);                                 // Condition2: C=BLANK
    r.key(pk::Down); r.key(pk::Down); r.key(pk::F3); r.key(pk::Down); r.key(pk::F3);
    r.key(pk::Down); r.key(pk::F1); r.type("26"); r.key(EXIT);
    r.key(EXIT); r.settle();
    CHECK(shown(r, "A1").ink == sheet::Red && shown(r, "A2").ink == sheet::Black && shown(r, "A2").area == sheet::White && shown(r, "A3").area == sheet::Cyan);
}
void conditionExpression(Rig& r) {                                  // SS-98, SS-101, SS-102
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"A2", "9"}, {"B1", "5"}, {"B2", "5"}});
    go(r, "A1:A2"); openCondit(r);
    r.key(pk::Down); r.key(pk::F2); r.key(pk::Down);
    r.type("A");
    CHECK(P(r).editing && P(r).fkeys == Keys({"GRAB", "TYPE", ":", "If", "CELL", "RELATNL"}));
    r.key(pk::Backspace);
    r.key(pk::F1); r.key(pk::F1);                                   // GRAB, SET: A1
    r.key(pk::F6); r.key(pk::F3);                                   // >
    r.type("B1");
    r.key(pk::F2);
    CHECK(P(r).fkeys == Keys({"$", "ERROR", "BLANK", "And", "Or", ""}));
    r.key(pk::F4); r.type("A1<100");
    CHECK_EQ_STR(box(r), "A1>B1 And A1<100");
    r.key(EXE);
    CHECK_EQ_STR(P(r).lines[2], "A1>B1 And A1<100");
    r.key(pk::F1); r.type("12"); r.key(EXIT); r.key(EXIT); r.settle();
    CHECK(shown(r, "A1").ink == sheet::Black && shown(r, "A2").ink == sheet::Blue);   // relativa: A2>B2
    openCondit(r); r.key(pk::Down); r.key(pk::Down); r.enter("=A1>2");
    CHECK(starts(error(r), "Syntax ERROR"));
    r.key(EXIT); r.key(EXIT);
    CHECK(shown(r, "A2").ink == sheet::Blue);
}
void conditionIcon(Rig& r) {                                        // SS-105
    fresh(r);
    r.enter("5"); go(r, "A1");
    CHECK(!P(r).conditionIcon);
    const std::size_t before = pixels(r, 200, 0, 90, 17, statplot::paletteColor(5));
    openCondit(r); r.key(pk::Down); r.key(pk::Down); r.key(pk::Down); r.enter("9"); r.key(pk::F1); r.type("13"); r.key(EXIT); r.key(EXIT); r.settle();
    CHECK(P(r).conditionIcon && pixels(r, 200, 0, 90, 17, statplot::paletteColor(5)) > before + 20 && shown(r, "A1").ink == sheet::Red);
    r.key(pk::Down);
    CHECK(!P(r).conditionIcon);
}
void conditionManual(Rig& r) {                                      // SS-106, X9 (9-25)
    fresh(r);
    fillCells(r, {{"B3", "0"}, {"C3", "100"}, {"B4", "-1"}, {"C4", "110"}});
    go(r, "B3:C4");
    openCondit(r);
    r.key(pk::Down); r.key(pk::F1);                                 // CELLVAL
    r.key(pk::Down); r.key(pk::F6); r.key(pk::F1);                  // ▶, C<□
    r.key(pk::Down); r.enter("0");
    r.key(pk::F1); r.type("13"); r.type("27"); r.type("31"); r.key(EXIT);   // Red, Yellow, Normal
    r.key(pk::Down); r.key(pk::F2);                                 // COND2
    r.key(pk::Down); r.key(pk::Down); r.key(pk::F1);                // V1≤C≤V2
    r.key(pk::Down); r.enter("0"); r.enter("100");
    r.key(pk::F1); r.type("12"); r.type("24"); r.type("32"); r.key(EXIT);   // Blue, Magenta, Lighter
    r.key(EXIT); r.settle();
    for (const char* c : {"B3", "C3"}) CHECK(shown(r, c).ink == sheet::Blue && shown(r, c).area == sheet::Magenta && !shown(r, c).normal);
    CHECK(shown(r, "B4").ink == sheet::Red && shown(r, "B4").area == sheet::Yellow && shown(r, "B4").normal);
    CHECK(shown(r, "C4").ink == sheet::Black && shown(r, "C4").area == sheet::White);
    put(r, "C4", "50");                                             // il formato segue il valore
    CHECK(shown(r, "C4").ink == sheet::Blue);
}
void conditionSteps(Rig& r) {                                       // SS-107
    fresh(r);
    r.enter("1");
    sheet::CondSet c;
    c[0].expression = true; c[0].hasFormat = true; c[0].format.ink = sheet::Red;
    c[0].expr = sheet::toRelative("CellSum($A$1:$Z$999)>0", R("A1"));
    for (int i = 1; i <= 999; ++i) S(r).sheet.setConditions(sheet::Ref{1, i}, c);
    r.home(); r.type("4"); r.settle();
    CHECK(shown(r, "B12").ink == sheet::Red);
    r.fw.rawKey(testrig::press(pk::PageDown));                      // scorrendo si valutano solo le celle visibili
    CHECK(S(r).cursor == R("A14") || S(r).cursor == R("A13"));
    r.settle();
    CHECK(shown(r, "B13").ink == sheet::Red && !P(r).busy);
}

// ================================================================ 4.10 GRAPH, CALC
const StatisticsApp* stat(Rig& r) { return app(r) ? app(r)->statistics() : nullptr; }
std::string statKey(Rig& r, int i) { const char* const* l = stat(r)->softKeyLabels(r.fw.apps().context()); return l[i] ? l[i] : ""; }
double row(Rig& r, const std::string& label) {
    if (stat(r)) for (const auto& x : stat(r)->results().rows) if (x.first == label) return std::stod(x.second);
    ::testutil::report(false, "riga del risultato", __FILE__, __LINE__, label);
    return NAN;
}
std::string field(Rig& r, const std::string& label) { if (stat(r)) for (const auto& f : stat(r)->form().fields) if (f.label == label) return f.text; return "<manca>"; }
void selectField(Rig& r, const std::string& label) {
    for (int k = 0; k < 20; ++k) { if (stat(r)->form().fields[static_cast<std::size_t>(stat(r)->form().selected)].label == label) return; r.key(pk::Down); }
    ::testutil::report(false, "campo", __FILE__, __LINE__, label);
}
void setChoice(Rig& r, const std::string& label, int choice) {
    selectField(r, label);
    for (int k = 0; k < 60 && stat(r)->form().fields[static_cast<std::size_t>(stat(r)->form().selected)].choice != choice; ++k) r.key(pk::Right);
}
void data(Rig& r) {                                                 // esempio di 9-27
    fresh(r);
    const double x[] = {0.5, 1.2, 2.4, 4.0, 5.2}, y[] = {-2.1, 0.3, 1.5, 2.0, 2.4};
    for (int i = 0; i < 5; ++i) { S(r).sheet.setNumber(sheet::Ref{0, i + 1}, x[i]); S(r).sheet.setNumber(sheet::Ref{1, i + 1}, y[i]); }
    go(r, "A1:B5");
}
void graph(Rig& r, std::uint8_t k = pk::F1) { r.key(pk::F6); r.key(pk::F1); r.key(k); r.settle(); }
void graphScatter(Rig& r) {                                         // SS-108, X10
    data(r);
    graph(r);
    CHECK(P(r).screen == "stat-graph" && stat(r)->drawnPlots() == 1);
    r.key(EXIT);
    CHECK(P(r).screen == "grid" && sel(r) == "A1:B5" && S(r).stat.ranges[0].x == "A1:A5" && S(r).stat.ranges[0].y == "B1:B5");
}
void graphSelect(Rig& r) {                                          // SS-108: SELECT e DRAW di piu' grafici
    data(r);
    graph(r, pk::F4);
    CHECK(P(r).screen == "stat-select");
    CHECK(field(r, "StatGraph1") == "DrawOn");
    r.key(pk::Down); r.key(pk::F1); r.key(pk::F6); r.settle();
    CHECK(P(r).screen == "stat-graph" && stat(r)->drawnPlots() == 2);
    r.key(EXIT); r.key(EXIT);
    CHECK(P(r).screen == "grid" && S(r).stat.graphs[1].on);
}
void graphSet(Rig& r) {                                             // SS-109, SS-110 (9-28)
    data(r);
    graph(r, pk::F6);
    CHECK(P(r).screen == "stat-set" && field(r, "XCellRange") == "A1:A5" && field(r, "YCellRange") == "B1:B5" && field(r, "Frequency") == "1");
    selectField(r, "XCellRange");
    CHECK(statKey(r, 0) == "CELL");
    r.key(pk::F1);
    CHECK(statKey(r, 0) == ":");
    for (int i = 0; i < 6; ++i) r.key(pk::Backspace);
    r.type("A2"); r.key(pk::F1); r.enter("A4");
    CHECK(field(r, "XCellRange") == "A2:A4" && S(r).stat.ranges[0].x == "A2:A4");
    selectField(r, "Frequency");
    CHECK(statKey(r, 0) == "1" && statKey(r, 1) == "CELL");
    r.key(pk::F2); r.key(AC); r.enter("zz");
    CHECK(starts(error(r), "Syntax ERROR"));
    r.key(EXIT);
    r.key(EXIT); r.closeError();
    while (P(r).screen != "grid" && P(r).screen != "" ) r.key(EXIT);
    // una colonna sola: X e Data; tre: anche Frequency
    go(r, "C1:E3"); graph(r, pk::F6);
    CHECK(field(r, "XCellRange") == "C1:C3" && field(r, "YCellRange") == "D1:D3" && field(r, "Frequency") == "E1:E3");
    r.key(EXIT);
    graph(r, pk::F6);
    CHECK(field(r, "XCellRange") == "C1:C3");
    r.key(EXIT);
}
void graphTypes(Rig& r) {                                           // SS-111: tutti i tipi di Statistics
    data(r);
    for (int i = 0; i < 5; ++i) S(r).sheet.setNumber(sheet::Ref{1, i + 1}, 1.5 + i * 1.25 + (i % 2) * 0.2);
    for (int t = 0; t < static_cast<int>(stats::GraphType::Count); ++t) {
        graph(r, pk::F6);
        setChoice(r, "Graph Type", t);
        r.key(EXIT);
        graph(r);
        if (P(r).screen == "stat-histask") { r.key(EXE); r.key(EXE); r.settle(); }   // Start e Width
        for (int k = 0; k < 400 && P(r).screen == "stat-running"; ++k) r.settle();
        ::testutil::report(!r.error() && P(r).screen == "stat-graph" && stat(r)->drawnPlots() == 1, "tipo di grafico", __FILE__, __LINE__,
                           std::to_string(t) + " " + P(r).screen + " " + error(r));
        for (int k = 0; k < 4 && P(r).screen != "grid"; ++k) r.key(EXIT);
    }
    // CALC dal grafico e la curva sopra i punti
    graph(r, pk::F6); setChoice(r, "Graph Type", 0); r.key(EXIT);
    graph(r);
    r.key(pk::F1);
    CHECK(statKey(r, 0) == "1-VAR");
    r.key(EXIT); r.key(EXIT); r.key(EXIT);
}
void graphTrace(Rig& r) {                                           // SS-112
    data(r);
    graph(r);
    r.key(SHIFT); r.key(pk::F1);
    CHECK(stat(r)->traceText().find("0.5") != std::string::npos);
    r.key(pk::Right);
    CHECK(stat(r)->traceText().find("1.2") != std::string::npos);
    r.key(EXIT); if (P(r).screen != "grid") r.key(EXIT);
    CHECK(P(r).screen == "grid");
}
void pieData(Rig& r) {                                              // esempio di 9-32
    fresh(r);
    const int ink[] = {sheet::Red, sheet::Blue, sheet::Green, sheet::Cyan, sheet::Magenta};
    const double v[] = {10, 38, 49, 80, 15};
    for (int i = 0; i < 5; ++i) {
        S(r).sheet.setText(sheet::Ref{0, i + 1}, std::string("\"") + static_cast<char>('A' + i));
        S(r).sheet.setFormat(sheet::Ref{0, i + 1}, sheet::Format{static_cast<std::uint8_t>(ink[i]), sheet::White, false});
        S(r).sheet.setNumber(sheet::Ref{1, i + 1}, v[i]);
    }
    go(r, "A1:B5");
    graph(r, pk::F6);
    setChoice(r, "Graph Type", static_cast<int>(stats::GraphType::Pie));
    CHECK(field(r, "Category") == "A1:A5" && field(r, "Data") == "B1:B5");
    setChoice(r, "Color Link", 1);                                  // Category
    r.key(EXIT);
    graph(r);
}
void pieColorLink(Rig& r) {                                         // SS-113, X12 (9-33)
    pieData(r);
    CHECK(P(r).screen == "stat-graph" && stat(r)->plotLabels(0) == std::vector<std::string>({"A", "B", "C", "D", "E"}));
    CHECK(stat(r)->plotInk(0) == std::vector<std::uint16_t>({statplot::paletteColor(1), statplot::paletteColor(0), statplot::paletteColor(3), statplot::paletteColor(4), statplot::paletteColor(2)}));
    r.key(SHIFT); r.key(pk::F1);
    const char* const percent[] = {"5.2083%", "19.791%", "25.52%", "41.666%", "7.8125%"};
    for (int i = 0; i < 5; ++i) {
        ::testutil::report(stat(r)->traceText().find(percent[i]) != std::string::npos, "percentuale", __FILE__, __LINE__, stat(r)->traceText());
        r.key(pk::Down);
    }
    r.key(EXIT); if (P(r).screen != "grid") r.key(EXIT);
}
void pieRecolor(Rig& r) {                                           // SS-114, X12
    pieData(r);
    r.key(SHIFT); r.key(pk::F1);
    r.key(pk::Down); r.key(pk::Down); r.key(pk::Down);              // fetta D
    shiftKey(r, "5"); r.type("2"); r.settle();                      // Blue
    CHECK(stat(r)->plotInk(0)[3] == statplot::paletteColor(0) && S(r).sheet.cell(R("A4"))->format.ink == sheet::Blue);
    CHECK(S(r).sheet.cell(R("B4"))->format.ink == sheet::Black && S(r).unsaved);
    r.key(EXIT); if (P(r).screen != "grid") r.key(EXIT);
    CHECK(shown(r, "A4").ink == sheet::Blue);
}
void colorLinkTypes(Rig& r) {                                       // SS-113 (6-3, 6-4)
    data(r);
    const std::uint16_t red = statplot::paletteColor(1), blue = statplot::paletteColor(0), black = ui::theme::Ink, cellBlack = statplot::paletteColor(6);
    S(r).sheet.setFormat(R("A1"), sheet::Format{sheet::Red, sheet::White, false});
    S(r).sheet.setFormat(R("B1"), sheet::Format{sheet::Red, sheet::White, false});
    S(r).sheet.setFormat(R("A2"), sheet::Format{sheet::Blue, sheet::White, false});
    auto inks = [&](stats::GraphType t, int link) {
        graph(r, pk::F6);
        setChoice(r, "Graph Type", static_cast<int>(t));
        setChoice(r, "Color Link", link);
        r.key(EXIT);
        graph(r);
        if (P(r).screen == "stat-histask") { r.key(EXE); r.key(EXE); r.settle(); }
        const auto out = stat(r) ? stat(r)->plotInk(0) : std::vector<std::uint16_t>{};
        for (int k = 0; k < 4 && P(r).screen != "grid"; ++k) r.key(EXIT);
        return out;
    };
    auto i = inks(stats::GraphType::Scatter, 1);                           // X&Y: diversi = nero
    CHECK(i.size() == 5 && i[0] == red && i[1] == black && i[2] == cellBlack);
    i = inks(stats::GraphType::Scatter, 2); CHECK(i.size() == 5 && i[0] == red && i[1] == blue);        // OnlyX
    i = inks(stats::GraphType::XYLine, 3); CHECK(i.size() == 5 && i[0] == red && i[1] == cellBlack);    // OnlyY
    CHECK(inks(stats::GraphType::Scatter, 0).empty());
    i = inks(stats::GraphType::NPPlot, 1); CHECK(i.size() == 5 && i[0] == red && i[1] == blue);
    i = inks(stats::GraphType::Hist, 2); CHECK(!i.empty() && std::find(i.begin(), i.end(), red) != i.end());
    i = inks(stats::GraphType::Bar, 2); CHECK(i.size() == 5 && i[0] == red && i[1] == cellBlack);       // Data: i colori di B
    i = inks(stats::GraphType::Bar, 1); CHECK(i.size() == 5 && i[1] == blue);                           // Category: quelli di A
}
void calc(Rig& r, std::uint8_t k) { r.key(pk::F6); r.key(pk::F2); r.key(k); r.settle(); }
void calcTwoVar(Rig& r) {                                           // SS-115, X11 (9-29)
    data(r);
    calc(r, pk::F2);
    CHECK(P(r).screen == "stat-results" && stat(r)->results().title.find("A1:A5") != std::string::npos);
    CHECK(!stat(r)->results().rows.empty() && near(std::stod(stat(r)->results().rows[0].second), 2.66));   // x̄
    double sx = 0, sx2 = 0, n = 0;
    for (const auto& x : stat(r)->results().rows) {
        const double v = std::stod(x.second);
        if (x.first == "\xCE\xA3x") sx = v;
        if (x.first == "\xCE\xA3x\xC2\xB2") sx2 = v;
        if (x.first == "n") n = v;
    }
    CHECK(near(sx, 13.3) && near(sx2, 50.49) && n == 5);
    CHECK(near(row(r, "\xCF\x83x"), 1.7385051, 1e-7) && near(row(r, "sx"), 1.943707798, 1e-7));
    r.key(EXIT);
    CHECK(P(r).screen == "grid");
}
void calcOneVar(Rig& r) {                                           // SS-115
    fresh(r);
    fillCells(r, {{"A1", "\"X"}, {"A2", "2"}, {"A3", "4"}, {"A4", "9"}});
    go(r, "A1:A9");                                                 // intestazione e celle vuote saltate (Q18)
    calc(r, pk::F1);
    CHECK(P(r).screen == "stat-results" && row(r, "n") == 3 && row(r, "\xCE\xA3x") == 15);
    r.key(EXIT);
}
void calcRegression(Rig& r) {                                       // SS-115
    data(r);
    r.key(pk::F6); r.key(pk::F2); r.key(pk::F3); r.key(pk::F1); r.key(pk::F1);   // REG, X, ax+b
    r.settle();
    CHECK(P(r).screen == "stat-results");
    const double x[] = {0.5, 1.2, 2.4, 4.0, 5.2}, y[] = {-2.1, 0.3, 1.5, 2.0, 2.4};
    double sx = 0, sy = 0, sxy = 0, sxx = 0;
    for (int i = 0; i < 5; ++i) { sx += x[i]; sy += y[i]; sxy += x[i] * y[i]; sxx += x[i] * x[i]; }
    const double a = (5 * sxy - sx * sy) / (5 * sxx - sx * sx);
    CHECK(near(row(r, "a"), a, 1e-8));
    r.key(EXIT);
}
void calcSet(Rig& r) {                                              // SS-116 (9-30)
    data(r);
    calc(r, pk::F6);
    CHECK(P(r).screen == "stat-calcset" && field(r, "1Var XCell") == "A1:A5" && field(r, "1Var Freq") == "B1:B5" && field(r, "2Var XCell") == "A1:A5" &&
          field(r, "2Var YCell") == "B1:B5" && field(r, "2Var Freq") == "1");
    selectField(r, "1Var Freq");
    r.key(pk::F1);
    CHECK(field(r, "1Var Freq") == "1" && S(r).stat.calc.oneFreq.empty());
    r.key(EXIT);
    CHECK(P(r).screen == "grid");
}
void statisticsUntouched(Rig& r) {                                  // SS-117
    data(r);
    r.ws().lists[0] = {9, 8, 7};
    r.ws().lists[1] = {1, 2, 3};
    r.ws().statistics.graphs[0].type = stats::GraphType::Bar;
    r.ws().statistics.store({{0, 123.0}});
    r.ws().settings.statRegType = 0xFF;
    const stats::PlusState before = r.ws().statistics;
    const auto lists = r.ws().lists;
    const Settings set = r.ws().settings;
    calc(r, pk::F2); r.key(EXIT);
    graph(r); r.key(EXIT);
    r.key(pk::F6); r.key(pk::F2); r.key(pk::F3); r.key(pk::F1); r.key(pk::F1); r.settle(); r.key(EXIT);
    pieData(r); r.key(EXIT);
    CHECK(r.ws().statistics == before && r.ws().lists == lists && r.ws().settings.statRegType == set.statRegType && r.ws().settings.statXList == set.statXList);
    stats::reset(r.ws().statistics);
}

// ================================================================ 4.11 STORE, RECALL
void store(Rig& r, std::uint8_t k) { r.key(pk::F6); r.key(pk::F3); r.key(k); }
void recall(Rig& r, std::uint8_t k) { r.key(pk::F6); r.key(pk::F4); r.key(k); }
void storeVar(Rig& r) {                                             // SS-118
    fresh(r);
    fillCells(r, {{"A1", "42"}, {"A2", "\"t"}});
    go(r, "A1"); store(r, pk::F1);
    CHECK(P(r).formTitle == "Store In Variable" && P(r).lines[0] == "Cell Value=A1");
    r.key(pk::Down); r.type("k"); r.key(pk::F6);
    CHECK(r.ws().memory.recall('K') == 42 && P(r).screen == "grid");
    store(r, pk::F1); r.key(pk::Down); r.key(pk::Left); r.key(EXE);  // θ, l'ultima
    CHECK(r.ws().memory.recall(CalculatorMemory::ThetaSlot) == 42);
    for (const char* c : {"A2", "A3"}) { go(r, c); store(r, pk::F1); r.key(pk::F6); CHECK(starts(error(r), "Argument ERROR")); r.key(EXIT); }
}
void storeList(Rig& r) {                                            // SS-119
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"A2", "\"t"}, {"A3", "=1/0"}, {"A5", "5"}, {"B1", "7"}});
    S(r).sheet.setFormat(R("A5"), sheet::Format{sheet::Red, sheet::Yellow, true});
    go(r, "A1:A5"); store(r, pk::F2);
    CHECK(P(r).formTitle == "Store In List Memory" && P(r).lines[0] == "Cell Range=A1:A5");
    r.key(pk::Down); r.enter("3"); r.key(pk::F6);
    CHECK(r.ws().lists[2] == std::vector<double>({1, 0, 0, 0, 5}) && r.ws().listDataColor(0, 2, 4) == 1 && r.ws().listDataColor(0, 2, 0) == 6);
    go(r, "A1:B2"); store(r, pk::F2); r.key(pk::F6);
    CHECK(starts(error(r), "Dimension ERROR"));
    r.key(EXIT);
    // Statistics mostra i colori dei dati e la modifica della lista li segue
    r.home(); r.type("2");
    CHECK(pixels(r, 0, 0, 320, 300, statplot::paletteColor(1)) > 5);
    r.home(); r.type("4"); r.settle();
}
void storeFile(Rig& r) {                                            // SS-120
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"A2", "2"}, {"B1", "3"}, {"B2", "4"}});
    go(r, "A1:B2"); store(r, pk::F3); r.key(pk::Down); r.enter("4"); r.key(pk::F6);
    CHECK(r.ws().listsOfFile(3)[0] == std::vector<double>({1, 2}) && r.ws().listsOfFile(3)[1] == std::vector<double>({3, 4}) && r.ws().settings.listFile == 0);
}
void storeMatVct(Rig& r) {                                          // SS-121
    fresh(r);
    fillCells(r, {{"A1", "1"}, {"A2", "2"}, {"B1", "3"}, {"B2", "\"t"}});
    go(r, "A1:B2"); store(r, pk::F4); r.key(pk::Down); r.type("c"); r.key(pk::F6);
    const CalcValue& m = r.ws().matrices.mat[2];
    CHECK(m.rows == 2 && m.cols == 2 && m.re == std::vector<double>({1, 3, 2, 0}));
    go(r, "A1:A2"); store(r, pk::F5); r.key(pk::Down); r.type("b"); r.key(pk::F6);
    CHECK(r.ws().matrices.vct[1].rows == 2 && r.ws().matrices.vct[1].cols == 1);
    go(r, "A1:B2"); store(r, pk::F5); r.key(pk::F6);
    CHECK(starts(error(r), "Dimension ERROR"));
    r.key(EXIT);
}
void recallList(Rig& r) {                                           // SS-122, SS-124
    fresh(r);
    r.ws().storeListColumns(0, 0, {{1, 2, 3}}, {{0, 6, 1}});
    S(r).sheet.setFormat(R("B2"), sheet::Format{sheet::Green, sheet::Yellow, true});
    go(r, "B2"); recall(r, pk::F1);
    CHECK(P(r).formTitle == "Recall From List Memory" && P(r).lines[1] == "1st Cell=B2");
    r.key(pk::F6); r.settle();
    CHECK(val(r, "B2") == 1 && val(r, "B4") == 3 && S(r).sheet.cell(R("B2"))->format == (sheet::Format{sheet::Blue, sheet::White, false}) && S(r).sheet.cell(R("B4"))->format.ink == sheet::Red);
    S(r).moveRight = true;
    go(r, "C6"); recall(r, pk::F1); r.key(pk::F6); r.settle();
    CHECK(val(r, "C6") == 1 && val(r, "E6") == 3);
    const auto before = S(r).sheet;
    go(r, "Y1"); recall(r, pk::F1); r.key(pk::F6);
    CHECK(starts(error(r), "Range ERROR") && S(r).sheet == before);
    r.key(EXIT);
}
void recallFileMatVct(Rig& r) {                                     // SS-123
    fresh(r);
    r.ws().storeListColumns(4, 0, {{1, 2, 3}, {7}}, {});
    put(r, "B2", "99");
    go(r, "A1"); recall(r, pk::F2); r.enter("5"); r.key(pk::F6); r.settle();
    CHECK(val(r, "A3") == 3 && val(r, "B1") == 7 && val(r, "B2") == 99);
    CalcValue m = CalcValue::matrix(2, 2);
    m.re = {1, 2, 3, 4};
    r.ws().storeMatrix(1, m);
    go(r, "D1"); recall(r, pk::F3); r.type("B"); r.key(pk::F6); r.settle();
    CHECK(val(r, "D1") == 1 && val(r, "E1") == 2 && val(r, "D2") == 3 && val(r, "E2") == 4);
    CalcValue v = CalcValue::matrix(1, 3, ValueType::Vector);
    v.re = {5, 6, 7};
    r.ws().storeVector(0, v);
    go(r, "D5"); recall(r, pk::F4); r.key(pk::F6); r.settle();
    CHECK(val(r, "D5") == 5 && val(r, "F5") == 7);
    go(r, "G1"); recall(r, pk::F3); r.type("Q"); r.key(pk::F6);     // non definita
    CHECK(!error(r).empty() && blank(r, "G1"));
    r.key(EXIT);
}

// ================================================================ 4.12, 4.13
void setup(Rig& r) {                                                // SS-125
    fresh(r);
    r.key(SETUP);
    std::vector<std::string> labels;
    for (const auto& l : P(r).lines) labels.push_back(l.substr(0, l.find('=')));
    CHECK(labels == std::vector<std::string>({"Auto Calc", "Show Cell", "Move", "Stat Wind", "Resid List", "Q1Q3 Type", "Angle", "Display"}));
    CHECK(P(r).lines[0].find("On") != std::string::npos && P(r).lines[2].find("Low") != std::string::npos);
    for (int i = 0; i < 6; ++i) r.key(pk::Down);
    r.key(pk::Right);                                               // Angle: Rad
    r.key(EXIT); r.settle();
    CHECK(r.ws().settings.angle == AngleMode::Radians && r.fw.apps().activeId() == AppId::Spreadsheet);
}
void showCell(Rig& r) {                                             // SS-126
    fresh(r);
    fillCells(r, {{"A1", "5"}, {"A2", "=A1*2"}});
    CHECK_EQ_STR(shown(r, "A2").text, "10");
    r.key(SETUP); r.key(pk::Down); r.key(pk::Right); r.key(EXIT); r.settle();
    CHECK(S(r).showFormula);
    CHECK_EQ_STR(shown(r, "A2").text, "=A1\xC3\x97" "2");
    CHECK_EQ_STR(shown(r, "A1").text, "5");
}
void strip(Rig& r) {                                                // SS-127 (10-17)
    fresh(r);
    r.enter("11"); r.home();
    const auto files = [&] { std::vector<files::Entry> l; (void)card().list("PICOCALC/SHEET", l); return l.size(); };
    const std::size_t before = files();
    const sheet::State menu = S(r);
    r.type("3");
    if (P(r).screen.empty()) { r.key(pk::F2); r.enter("NOTE"); }
    Context& ctx = r.fw.apps().context();
    // la striscia: dati propri della parte Spreadsheet
    auto* ea = r.active<EActivityApp>();
    CHECK(ea && ea->documentOpen());
    r.key(pk::F2);                                                  // STRIP: elenco dei tipi
    for (int k = 0; k < static_cast<int>(eact::StripKind::SpreadSheet); ++k) r.key(pk::Down);
    r.key(EXE); r.key(EXE); r.settle();
    if (!app(r)) { r.key(EXE); r.settle(); }
    CHECK(app(r) && ctx.inStrip(AppId::Spreadsheet) && S(r).sheet.empty());
    if (app(r)) {
        r.enter("22"); r.enter("=A1+1"); r.settle();
        S(r).sheet.setFormat(R("A1"), sheet::Format{sheet::Red, sheet::White, false});
        r.key(pk::F1);
        CHECK(P(r).fkeys[0].empty() && P(r).fkeys[1] == "OPEN");    // niente NEW (A8)
        r.key(EXIT);
        idle(r, 95000);
        CHECK(files() == before);                                   // niente Auto Save
        r.home();                                                   // MENU: torna al documento
    }
    CHECK(r.active<EActivityApp>() != nullptr && S(r) == menu);     // il foglio del menu principale non cambia
    r.key(EXE); r.settle();                                         // riaperta: i suoi dati
    CHECK(app(r) && val(r, "A2") == 23 && S(r).sheet.cell(R("A1"))->format.ink == sheet::Red);
    r.home(); r.key(EXIT); r.key(pk::F6); r.closeError(); r.home();
    CHECK(files() == before);
}
void memoryItem(Rig& r) {                                           // SS-128 (11-4)
    fresh(r);
    r.enter("5"); r.home();
    r.fw.apps().open(AppId::Memory);
    r.key(pk::Up); r.key(pk::Up);                                   // la penultima voce: S-SHEET (v1.30.0: l'ultima e' PICTPLOT)
    r.key(pk::F1); r.key(EXE);
    CHECK(S(r).sheet.empty() && onCard("SHEET"));                   // il file resta (FILES)
    r.home();
}
void geometryStore(Rig& r) {                                        // SS-129 (14-64)
    fresh(r);
    r.home();
    geo::State& g = r.ws().geometry;
    geo::reset(g);
    g.columns.resize(2);
    g.tableRows = 3;
    g.table = {1, 2, 3, 4, 5, geo::NoValue};
    r.fw.apps().open(AppId::Geometry);
    r.settle();
    auto* a = r.active<GeometryApp>();
    r.key(pk::F6); r.type("8"); r.settle();                         // Display Table
    CHECK(a && a->screenName() == "table");
    r.key(pk::F1); r.type("2");                                     // STORE, S-SHT
    CHECK(a && a->screenName() == "sheet-file");
    r.enter("ANIMA");
    CHECK(!r.error() && onCard("ANIMA"));
    const sheet::Sheet s = fileSheet("ANIMA");
    double x = 0;
    CHECK(s.size() == 5 && s.numberAt(R("A1"), x) && x == 1 && s.numberAt(R("B1"), x) && x == 2 && s.numberAt(R("A3"), x) && x == 5 && s.cell(R("B3")) == nullptr);
    CHECK(S(r).file != "ANIMA.pcsheet" && S(r).sheet.empty());      // il foglio aperto non cambia
    r.key(pk::F1); r.type("2"); r.enter("ANIMA");
    CHECK(a && a->screenName() == "sheet-file");                    // esiste: conferma
    r.key(pk::F1);
    CHECK(a && a->screenName() == "table" && !r.error());
    r.home();
    geo::reset(g);
    r.type("4"); r.settle();
    newFile(r, "ANIMA");                                            // e si apre in Spreadsheet
    CHECK(val(r, "B2") == 4);
}
void fileCorrupt(Rig& r) {                                          // SS-132
    fresh(r);
    r.enter("5"); r.settle();
    std::vector<std::uint8_t> bad(40, 9);
    CHECK(files::TypedStore(card()).save(files::FileType::Spreadsheet, "ROTTO.pcsheet", bad) == Status::Ok);
    r.key(pk::F1); r.key(pk::F1); r.enter("ROTTO");
    CHECK(starts(error(r), "Data ERROR") && val(r, "A1") == 5 && S(r).file == "SHEET.pcsheet" && P(r).screen == "grid");
    std::vector<std::uint8_t> raw = files::encodeTypedFile(files::FileType::Spreadsheet, sheet::encodeFile(S(r).sheet));
    raw.back() ^= 1;                                                // CRC
    CHECK(files::writeAtomic(card(), "PICOCALC/SHEET/CRC.pcsheet", raw.data(), raw.size()) == Status::Ok);
    r.key(pk::F1); r.key(pk::F1); r.enter("CRC");
    CHECK(starts(error(r), "Data ERROR") && val(r, "A1") == 5);
}
void largeSheet(Rig& r) {                                           // Q12: oltre il record resta il nome, il foglio si rilegge
    fresh(r);
    sheet::Sheet s;
    std::map<std::uint32_t, sheet::Cell> cells;
    for (int i = 0; i < 2100; ++i) { sheet::Cell c; c.kind = sheet::Kind::Text; c.text = "\"" + std::string(230, 'k'); cells[sheet::key(sheet::Ref{i / 999, i % 999 + 1})] = c; }
    s.load(std::move(cells));
    writeSheet("GRANDE", s);
    newFile(r, "GRANDE");
    CHECK(S(r).sheet.size() == 2100 && !r.error());
    r.home();
    const auto rec = serializeWorkspace(r.ws());
    CHECK(rec.size() < 200000);
    Workspace back;
    CHECK(deserializeWorkspace(rec.data(), rec.size(), back) && back.sheet.detached);
    S(r) = back.sheet;
    r.type("4"); r.settle();
    CHECK(S(r).sheet.size() == 2100 && !S(r).detached && !S(r).unsaved);
    r.home();
    S(r) = back.sheet;
    card().setPresent(false);
    r.type("4");
    CHECK(!error(r).empty());
    r.type("5");                                                    // senza scheda non si puo' scrivere sul foglio
    CHECK(!error(r).empty() && S(r).detached && !P(r).editing);
    card().setPresent(true);
    r.key(pk::Down); r.settle();
    CHECK(S(r).sheet.size() == 2100);
    r.home();
    CHECK(fileSheet("GRANDE").size() == 2100);
}
void editCancel(Rig& r) {                                          // Q11: AC annulla una modifica lunga, foglio intatto
    fresh(r);
    r.enter("5");
    r.key(pk::Home); r.key(pk::Left); r.key(pk::Left);              // tutto il foglio
    shiftKey(r, "5"); r.type("26");
    r.fw.rawKey(testrig::press(EXIT));                              // OK: 25 974 celle a passi
    CHECK(P(r).modal && P(r).busy);
    r.fw.rawKey(testrig::press('7'));                               // la modifica in corso non accetta altri tasti
    CHECK(P(r).modal && !P(r).editing);
    r.fw.rawKey(testrig::press(AC));
    r.settle();
    CHECK(!P(r).modal && S(r).sheet.size() == 1 && S(r).sheet.cell(R("A1"))->format.isDefault());
    shiftKey(r, "5"); r.type("26"); r.key(EXIT); r.settle();        // lasciata finire
    CHECK(S(r).sheet.size() == 25974 && shown(r, "E12").area == sheet::Cyan && val(r, "A1") == 5);
    r.key(pk::F5); r.key(pk::F2); r.settle();                       // CLEAR, FORMAT
    CHECK(S(r).sheet.size() == 1);
}
void waitRecalc(Rig& r) {                                          // SS-138: chi legge i valori aspetta il ricalcolo
    fresh(r);
    sheet::Sheet& s = S(r).sheet;
    s.clearAll();                                                   // una catena di 4 994 formule: A1, A2…A999, C1…C999, …, F999
    s.setNumber(R("A1"), 1);
    std::string before = "A1";
    for (int c : {0, 2, 3, 4, 5})
        for (int i = c == 0 ? 2 : 1; i <= 999; ++i) { const sheet::Ref at{c, i}; s.setFormula(at, "=" + before + "+1"); before = sheet::refName(at); }
    auto slow = [&](const char* keys) { for (const char* p = keys; *p; ++p) r.fw.rawKey(testrig::press(static_cast<std::uint8_t>(*p))); };
    r.key(pk::Home);
    slow("101"); r.fw.rawKey(testrig::press(EXE));                  // parte il ricalcolo
    CHECK(P(r).busy && !P(r).modal);
    r.fw.rawKey(testrig::press(pk::Right));
    slow("F999*2"); r.fw.rawKey(testrig::press(EXE));               // una costante che cita l'ultima
    CHECK(P(r).modal && P(r).editing);
    r.settle();
    CHECK(!P(r).editing && val(r, "B2") == 2 * 5095);
    slow("7"); r.fw.rawKey(testrig::press(EXE));                    // STORE › VAR di una cella lontana
    r.key(pk::Home);
    slow("1"); r.fw.rawKey(testrig::press(EXE));
    CHECK(P(r).busy);
    r.fw.rawKey(testrig::press(pk::F6)); r.fw.rawKey(testrig::press(pk::F3)); r.fw.rawKey(testrig::press(pk::F1));
    slow("F999"); r.fw.rawKey(testrig::press(EXE)); r.fw.rawKey(testrig::press(pk::F6));
    CHECK(P(r).modal);
    r.settle();
    CHECK(r.ws().memory.recall('A') == 4995);
    // AC ferma il ricalcolo e l'azione non parte; l'immissione resta aperta
    r.key(pk::Home);
    slow("501"); r.fw.rawKey(testrig::press(EXE));
    r.fw.rawKey(testrig::press(pk::Right));
    slow("F999"); r.fw.rawKey(testrig::press(EXE));
    CHECK(P(r).modal);
    r.fw.rawKey(testrig::press(AC));
    CHECK(P(r).editing && !P(r).modal && val(r, "F999") == 4995);
    r.key(EXIT);
    r.home();
}
void available(Rig& r) {                                            // SS-133
    const AppInfo& a = appInfo(AppId::Spreadsheet);
    CHECK(a.status == AppStatus::Available && a.missing == nullptr);
    (void)r;
}
} // namespace

int main() {
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);   // 26 000 celle come sulla Plus
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    auto r = std::make_unique<Rig>();
#define RUN(f) do { const int before = ::testutil::failures(); f(*r); r->closeError(); if (::testutil::failures() != before) std::fprintf(stderr, "  in %s\n", #f); } while (0)
    RUN(enterConstants); RUN(enterText); RUN(priceTable); RUN(enterErrors); RUN(catalogVars); RUN(overwrite); RUN(exitRestores); RUN(editCell); RUN(moveAfterEntry); RUN(entryMenu);
    RUN(fileNameShown); RUN(editBox); RUN(textBar); RUN(errorShown); RUN(mainMenu); RUN(wholeRowMenu); RUN(grab); RUN(grabClip);
    RUN(cursorKeys); RUN(wholeRow); RUN(wholeColumn); RUN(wholeSheet); RUN(clip); RUN(clipRows); RUN(jump);
    RUN(defaultSheet); RUN(fileNew); RUN(fileNewExisting); RUN(fileOpen); RUN(fileDelete); RUN(fileDeleteOpen); RUN(fileSaveAs);
    RUN(autoSaveLeave); RUN(autoSaveIdle); RUN(autoSaveNoCard); RUN(autoSaveFull); RUN(autoSaveProtected); RUN(autoSaveConflict); RUN(autoSaveNoWear);
    RUN(recalcManual); RUN(recalcAC); RUN(autoCalcOnOff); RUN(circular); RUN(csvLoad); RUN(csvErrors); RUN(csvSave); RUN(csvSet);
    RUN(pasteReplacesCut); RUN(pasteRepeat); RUN(pasteOutside); RUN(cutRecalculates); RUN(sequence); RUN(fill); RUN(sort);
    RUN(deleteWhole); RUN(deleteMenu); RUN(deleteAll); RUN(insertMenu); RUN(clearMenu); RUN(formatDialog); RUN(formatRange); RUN(formatDrawn);
    RUN(conditionScreen); RUN(conditionErrorBlank); RUN(conditionExpression); RUN(conditionIcon); RUN(conditionManual); RUN(conditionSteps);
    RUN(graphScatter); RUN(graphSelect); RUN(graphSet); RUN(graphTypes); RUN(graphTrace); RUN(pieColorLink); RUN(pieRecolor); RUN(colorLinkTypes);
    RUN(calcTwoVar); RUN(calcOneVar); RUN(calcRegression); RUN(calcSet); RUN(statisticsUntouched);
    RUN(storeVar); RUN(storeList); RUN(storeFile); RUN(storeMatVct); RUN(recallList); RUN(recallFileMatVct); RUN(setup); RUN(showCell);
    RUN(strip); RUN(memoryItem); RUN(geometryStore); RUN(fileCorrupt); RUN(largeSheet); RUN(editCancel); RUN(waitRecalc); RUN(available);
    return ::testutil::finish("spreadsheet_flow_test");
}
