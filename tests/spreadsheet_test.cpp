// v1.29.0: nucleo di Spreadsheet alla parita' del capitolo 9 della fx-CG50 (voci
// SS del nucleo di docs/reports/ANALISI_FONTI_v1.29.0.md §4, una voce un caso):
// celle e costanti, riferimenti, comandi Cell…, ricalcolo a passi e cicli, CUT,
// COPY, FILL, SEQ, SORT, INSERT e DELETE con le regole R1…R8, CLEAR, FORMAT,
// condizioni, CSV, STORE e RECALL, intervalli di GRAPH e CALC, .pcsheet e sezione
// 0x0103 v1/v2. I valori attesi vengono dal riferimento Python indipendente
// (tests/spreadsheet_reference.py -> spreadsheet_reference_cases.inc) e dagli
// esempi stampati nel manuale (§1.1).
#include "spreadsheet.hpp"
#include "limits.hpp"
#include "mem_pools.hpp"
#include "mode_codec.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace fx;
using sheet::Block;
using sheet::CondOp;
using sheet::Condition;
using sheet::CondSet;
using sheet::CondValue;
using sheet::Err;
using sheet::Format;
using sheet::Kind;
using sheet::Ref;
using sheet::Sheet;

namespace {
struct RefCell { int sheet; const char* cell; const char* input; char kind; double value; };
struct RefShift { const char* in; int dc, dr; const char* out; };
struct RefMove { const char* in; int c0, r0, c1, r1, dc, dr; const char* out; };
struct RefStructure { const char* in; bool rows, insert; int at, count; const char* out; };
struct RefSequence { const char* expr; char variable; double start, end, step; int first, count; };
struct RefCondition { int op; double v1, v2, cell; bool yes; };
#include "spreadsheet_reference_cases.inc"

bool near(double a, double b, double rel = 1e-12) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }
std::string thrown(const std::function<void()>& f) {
    try { f(); } catch (const std::exception& e) { return e.what(); }
    return {};
}
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
Ref R(const char* t) { Ref r; CHECK(sheet::parseRef(t, r)); return r; }
Block B(const char* t) { Block b; CHECK(sheet::parseBlock(t, b)); return b; }

Workspace& ws() { static Workspace w; return w; }
EvalContext ec() { ws().settings.angle = AngleMode::Degrees; ws().apply(); return ws().evalContext(); }
void put(Sheet& s, const char* ref, const std::string& input) { sheet::enter(s, R(ref), input, ec()); }
Sheet make(std::initializer_list<std::pair<const char*, const char*>> cells) {
    Sheet s;
    for (const auto& c : cells) put(s, c.first, c.second);
    sheet::recalculate(s, ec());
    return s;
}
double val(const Sheet& s, const char* ref) { double v = NAN; return s.numberAt(R(ref), v) ? v : NAN; }
Err err(const Sheet& s, const char* ref) { const auto* c = s.cell(R(ref)); return c ? c->error : Err::None; }
std::string text(const Sheet& s, const char* ref) { const auto* c = s.cell(R(ref)); return c ? sheet::editText(*c) : std::string(); }
bool blank(const Sheet& s, const char* ref) { const auto* c = s.cell(R(ref)); return !c || c->blank(); }
double eval(const Sheet& s, const std::string& e) { return sheet::Evaluator(s, ec()).evaluate(e); }
Format fmt(std::uint8_t ink, std::uint8_t area, bool normal) { Format f; f.ink = ink; f.area = area; f.normal = normal; return f; }

// ---------------------------------------------------------------- 4.1 celle
void constants() {                                                  // SS-01, X1
    Sheet s;
    put(s, "A1", "7+3");
    put(s, "A2", "sin 30");
    put(s, "A3", "-1.5E3");
    CHECK(s.cell(R("A1"))->kind == Kind::Number && val(s, "A1") == 10 && val(s, "A2") == 0.5 && val(s, "A3") == -1500);
    CHECK_EQ_STR(text(s, "A1"), "10");
    put(s, "A4", "1/3");
    CHECK_EQ_STR(text(s, "A4"), "0.333333333333333");               // 15 cifre nella casella, valore pieno
    CHECK(val(s, "A4") == 1.0 / 3.0);
    put(s, "A5", "3>2");
    CHECK(val(s, "A5") == 1);
    // Q30: i valori a meno dell'arrotondamento binario sono quelli decimali della calcolatrice
    put(s, "B1", "0.1+0.2"); put(s, "B2", "B1=0.3"); put(s, "B3", "tan 45"); put(s, "B4", "1/3*3"); put(s, "B5", "1.23456789012345"); put(s, "B6", "1E-30/3");
    CHECK(val(s, "B1") == 0.3 && val(s, "B2") == 1 && val(s, "B3") == 1 && val(s, "B4") == 1 && val(s, "B5") == 1.23456789012345 && val(s, "B6") == 1e-30 / 3);
}
void constantWithCells() {                                          // SS-02
    Sheet s = make({{"A1", "4"}});
    put(s, "B1", "A1\xC3\x97" "2");
    CHECK(val(s, "B1") == 8 && s.cell(R("B1"))->kind == Kind::Number);
    put(s, "A1", "100");
    sheet::recalculate(s, ec());
    CHECK(val(s, "B1") == 8);                                       // resta fissa
}
void textOnlyQuoted() {                                             // SS-03
    Sheet s;
    put(s, "A1", "\"PRICE");
    CHECK(s.cell(R("A1"))->kind == Kind::Text && text(s, "A1") == "\"PRICE");
    ws().memory.store('A', 2); ws().memory.store('B', 3); ws().memory.store('C', 5);
    put(s, "A2", "ABC");                                            // A×B×C
    CHECK(s.cell(R("A2"))->kind == Kind::Number && val(s, "A2") == 30);
    put(s, "A3", "\"");
    CHECK(s.cell(R("A3"))->kind == Kind::Text);
    // caratteri di controllo e UTF-8 spezzato: rifiutati, altrimenti il file non si rileggerebbe (E1, fuzz_sheet)
    for (const std::string& t : {std::string("\"a\x01" "b"), std::string("\"\xC3"), std::string("=A1+\"\x93\""), std::string("\"\0t", 3)})
        CHECK(starts(thrown([&] { put(s, "B1", t); }), "Syntax ERROR") && !s.cell(R("B1")));
    CHECK(starts(thrown([&] { sheet::checkCondition("A1=\"\x02\""); }), "Syntax ERROR"));
    put(s, "B1", "\"caff\xC3\xA8");
    CHECK(text(s, "B1") == "\"caff\xC3\xA8");
}
void formulas() {                                                   // SS-04, SS-06
    ws().memory.store('A', 10);
    ws().lists[0] = {1, 2, 3};
    const Sheet s = make({{"A1", "2"}, {"B1", "=A1*3"}, {"C1", "=B1+A"}, {"D1", "=Sum(List 1)"}, {"E1", "=sqrt(A1+7)"}, {"F1", "=Sum(A1:B1)"}});
    CHECK(val(s, "B1") == 6 && val(s, "C1") == 16 && val(s, "D1") == 6 && val(s, "E1") == 3 && val(s, "F1") == 8);
    CHECK_EQ_STR(text(s, "B1"), "=A1*3");
}
void noComplex() {                                                  // SS-05
    Sheet s;
    CHECK(starts(thrown([&] { put(s, "A1", "sqrt(-1)"); }), "Non-Real ERROR") && s.empty());
    put(s, "A1", "=sqrt(-4)");
    sheet::recalculate(s, ec());
    CHECK(err(s, "A1") == Err::NonReal);
    ws().settings.complex = ComplexMode::Rectangular;               // anche con il modo complesso attivo
    CHECK(starts(thrown([&] { put(s, "A2", "sqrt(-1)"); }), "Non-Real ERROR"));
    ws().settings.complex = ComplexMode::Real;
}
void blankIsZero() {                                                // SS-07
    const Sheet s = make({{"A1", "=Z9+5"}, {"A2", "=B2*3"}});
    CHECK(val(s, "A1") == 5 && val(s, "A2") == 0);
    Sheet t;
    put(t, "A1", "B7+1");
    CHECK(val(t, "A1") == 1);
}
void errorPropagation() {                                           // SS-08, SS-20
    const Sheet s = make({{"A1", "\"abc"}, {"B1", "=A1+1"}, {"C1", "=1/0"}, {"D1", "=C1*2"}, {"E1", "=D1"}});
    CHECK(err(s, "B1") == Err::Math && err(s, "C1") == Err::Math && err(s, "D1") == Err::Math && err(s, "E1") == Err::Math);
    CHECK_EQ_STR(sheet::errorName(Err::Math), "Math ERROR");
    CHECK(std::isnan(val(s, "B1")));
}
Sheet& s2() { static Sheet s; return s; }
void gluedReferences() {                                            // SS-14
    const Sheet s = make({{"A1", "30"}, {"B2", "4"}, {"C1", "=sinA1"}, {"C2", "=2A1"}, {"C3", "=A1B2"}, {"C4", "=2*A1B2+1"}, {"C5", "=lnA1-ln(30)"}, {"C6", "=XA1"}});
    ws().memory.store('X', 0);
    CHECK(val(s, "C1") == 0.5 && val(s, "C2") == 60 && val(s, "C3") == 120 && val(s, "C4") == 241 && near(val(s, "C5"), 0) && val(s, "C6") == 0);
    Sheet t;
    CHECK(starts(thrown([&] { put(t, "A1", "=A1000"); }), "Syntax ERROR") && t.empty());
    // le parole e i numeri restano quelli: log10, ln2, 1E3, List 1
    ws().lists[0] = {7, 8};
    const Sheet u = make({{"A1", "=log10(100)"}, {"A2", "=1E3+E3"}, {"A3", "=List 1[2]"}, {"E3", "5"}});
    CHECK(val(u, "A1") == 2 && val(u, "A2") == 1005 && val(u, "A3") == 8);
    // i nomi interni del lessico non sono riferimenti (E2, trovato da fuzz_sheet)
    for (const char* t : {"=cell_b1", "=range_a1_b5", "=cellmark_out", "=CELL_B1+1"}) CHECK(starts(thrown([&] { put(s2(), "A1", t); }), "Syntax ERROR"));
}
void cellLimits() {                                                     // SS-16, SS-134
    Sheet s;
    CHECK(starts(thrown([&] { put(s, "A1", "\"" + std::string(255, 'x')); }), "Memory ERROR") && s.empty());
    put(s, "A1", "\"" + std::string(254, 'x'));
    CHECK(text(s, "A1").size() == 255);
    // celle: 26 000 con la PSRAM, 3 000 senza
    const sheet::Limits l = sheet::limitsNow();
    CHECK(l.cells == (limits::ram().graphLayerCache ? 26000u : 3000u));
    Sheet t;
    sheet::BlockEdit e;
    e.setFormat = true; e.newFormat = fmt(sheet::Red, sheet::White, false);
    if (l.cells < 25974u) {
        CHECK(starts(thrown([&] { sheet::BlockTask(t, B("A1:Z999"), e).runAll(); }), "Memory ERROR") && t.empty());
        mem::testing::simulatePsram(8u * 1024u * 1024u);
        CHECK(sheet::limitsNow().cells == 26000u);
        sheet::BlockTask(t, B("A1:Z999"), e).runAll();
        CHECK(t.size() == 25974u);
        t.clearAll();
        mem::testing::reset();
    } else {
        sheet::BlockTask(t, B("A1:Z999"), e).runAll();
        CHECK(t.size() == 25974u);
    }
    // byte: oltre il limite Memory ERROR e il foglio resta com'era
    Sheet big;
    const std::string longText = "\"" + std::string(250, 'a');
    std::string what;
    for (int i = 0; i < 2600 && what.empty(); ++i) what = thrown([&] { big.setText(Ref{i / 999, i % 999 + 1}, longText); });
    const std::size_t cells = big.size(), bytes = big.bytes();
    CHECK(starts(what, "Memory ERROR") && bytes <= sheet::limitsNow().bytes && bytes + 256 > sheet::limitsNow().bytes);
    CHECK(starts(thrown([&] { big.setText(Ref{25, 999}, longText); }), "Memory ERROR") && big.size() == cells && big.bytes() == bytes);
    big.clearContent(Ref{0, 1});
    CHECK(big.size() == cells - 1);
    // la stima dei byte e' la lunghezza vera dei dati delle celle
    Sheet n = make({{"A1", "1"}, {"B1", "\"ab"}, {"C1", "=A1"}});
    const std::size_t base = sheet::encodeFile(Sheet{}).size();
    CHECK(sheet::encodeFile(n).size() - base == n.bytes() + 2);     // piu' il valore della formula, un intero corto
    n.setNumber(R("D1"), 0.5); n.setNumber(R("D2"), 32768); n.setNumber(R("D3"), -32767);
    CHECK(sheet::encodeFile(n).size() - base == n.bytes() + 2 && n.bytes() == 5 + 8 + 8 + 11 + 11 + 5);
}

// ---------------------------------------------------------------- riferimento Python
void reference() {                                                  // SS-04, SS-49, SS-82…SS-87 su fogli casuali
    const std::size_t n = sizeof kRefCells / sizeof kRefCells[0];
    for (std::size_t i = 0; i < n;) {
        const int id = kRefCells[i].sheet;
        Sheet s;
        std::size_t e = i;
        for (; e < n && kRefCells[e].sheet == id; ++e) put(s, kRefCells[e].cell, kRefCells[e].input);
        sheet::recalculate(s, ec());
        for (; i < e; ++i) {
            const RefCell& c = kRefCells[i];
            const Err got = err(s, c.cell);
            const bool ok = c.kind == 'T' ? s.cell(R(c.cell))->kind == Kind::Text : c.kind == 'N' ? near(val(s, c.cell), c.value)
                          : c.kind == 'C' ? got == Err::Circular : got != Err::None;
            ::testutil::report(ok, "riferimento Python", __FILE__, __LINE__, std::to_string(id) + " " + c.cell + " " + c.input);
        }
    }
}

// ---------------------------------------------------------------- riferimenti
void copyRelative() {                                               // SS-15, SS-58, X4
    CHECK_EQ_STR(sheet::shiftReferences("=A1+5", 1, 2), "=B3+5");
    CHECK_EQ_STR(sheet::shiftReferences("=A1+$B$2+C$3+$D4+Sum(A1:A3)", 1, 2), "=B3+$B$2+D$3+$D6+Sum(B3:B5)");
    CHECK_EQ_STR(sheet::shiftReferences("=Ans+ln2+a1", 0, 1), "=Ans+ln2+A2");
    CHECK_EQ_STR(sheet::shiftReferences("\"A1", 3, 3), "\"A1");      // un testo non ha riferimenti
    for (const RefShift& c : kRefShifts) CHECK_EQ_STR(sheet::shiftReferences(c.in, c.dc, c.dr), c.out);
    Sheet s = make({{"A1", "1"}, {"B1", "=A1+5"}, {"B3", "20"}});
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("B1"), false, clip);
    sheet::PasteTask(s, clip, R("C3")).runAll();
    sheet::recalculate(s, ec());
    CHECK_EQ_STR(text(s, "C3"), "=B3+5");
    CHECK(val(s, "C3") == 25 && val(s, "B1") == 6);
}
void copyOutside() {                                                // SS-59
    Sheet s = make({{"B2", "=A1+5"}, {"C3", "=CellSum(A1:B2)"}});
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("B2"), false, clip);
    sheet::PasteTask(s, clip, R("A1")).runAll();
    sheet::copyBlock(s, B("C3"), false, clip);
    sheet::PasteTask(s, clip, R("C2")).runAll();
    sheet::recalculate(s, ec());
    CHECK_EQ_STR(text(s, "A1"), "=?\?+5");
    CHECK_EQ_STR(text(s, "C2"), "=CellSum(A?:B1)");
    CHECK(err(s, "A1") == Err::Range && err(s, "C2") == Err::Range);
    sheet::copyBlock(s, B("A1"), false, clip);                      // un "?" resta "?"
    sheet::PasteTask(s, clip, R("D9")).runAll();
    CHECK_EQ_STR(text(s, "D9"), "=?\?+5");
}
void cutKeepsReferences() {                                         // SS-60, X5
    Sheet s = make({{"A1", "1"}, {"B1", "=A1+5"}, {"C1", "=B1+5"}});
    CHECK(val(s, "B1") == 6 && val(s, "C1") == 11);
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("B1"), true, clip);
    CHECK(!blank(s, "B1"));                                         // fino a PASTE l'origine resta
    sheet::PasteTask(s, clip, R("B2")).runAll();
    sheet::recalculate(s, ec());
    CHECK(blank(s, "B1") && val(s, "B2") == 6 && val(s, "C1") == 5);
    CHECK_EQ_STR(text(s, "B2"), "=A1+5");
    CHECK_EQ_STR(text(s, "C1"), "=B1+5");
}
void cutInnerReferences() {                                         // SS-61, X6
    Sheet s = make({{"A1", "1"}, {"B1", "=A1+5"}, {"C1", "=B1+5"}});
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("B1:C1"), true, clip);
    sheet::PasteTask(s, clip, R("B2")).runAll();
    sheet::recalculate(s, ec());
    CHECK_EQ_STR(text(s, "C2"), "=B2+5");
    CHECK_EQ_STR(text(s, "B2"), "=A1+5");
    CHECK(val(s, "C2") == 11 && blank(s, "B1") && blank(s, "C1"));
    CHECK_EQ_STR(sheet::moveReferences("=$B$1+B1+A1+CellSum(B1:C1)+CellSum(A1:B1)", B("B1:C1"), 0, 1), "=$B$2+B2+A1+CellSum(B2:C2)+CellSum(A1:B1)");
    for (const RefMove& c : kRefMoves)
        CHECK_EQ_STR(sheet::moveReferences(c.in, Block{Ref{c.c0, c.r0}, Ref{c.c1, c.r1}}, c.dc, c.dr), c.out);
}
void pasteOverlap() {                                               // SS-63
    Sheet s = make({{"A1", "1"}, {"A2", "2"}, {"A3", "3"}});
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("A1:A3"), true, clip);
    sheet::PasteTask(s, clip, R("A2")).runAll();
    CHECK(blank(s, "A1") && val(s, "A2") == 1 && val(s, "A3") == 2 && val(s, "A4") == 3);
    sheet::copyBlock(s, B("A2:A5"), false, clip);                   // A5 vuota: svuota la destinazione
    put(s, "A6", "9");
    sheet::PasteTask(s, clip, R("A3")).runAll();
    CHECK(val(s, "A3") == 1 && val(s, "A5") == 3 && blank(s, "A6"));
}
void pasteRange() {                                                 // SS-64
    Sheet s = make({{"A1", "1"}, {"B2", "2"}});
    const Sheet before = s;
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("A1:B2"), false, clip);
    CHECK(starts(thrown([&] { sheet::PasteTask(s, clip, R("Z5")).runAll(); }), "Range ERROR"));
    CHECK(starts(thrown([&] { sheet::PasteTask(s, clip, R("C999")).runAll(); }), "Range ERROR") && s == before);
    CHECK_THROWS(sheet::PasteTask(s, sheet::Clipboard{}, R("A1")));
}
void pasteFormat() {                                                // SS-92
    Sheet s = make({{"A1", "1"}, {"C3", "7"}});
    s.setFormat(R("A1"), fmt(sheet::Red, sheet::Yellow, true));
    CondSet c;
    c[0].op = CondOp::Greater; c[0].kind = CondValue::Number; c[0].value = 5; c[0].hasFormat = true; c[0].format = fmt(sheet::Blue, sheet::White, false);
    s.setConditions(R("A1"), c);
    s.setFormat(R("C3"), fmt(sheet::Green, sheet::Green, true));
    sheet::Clipboard clip;
    sheet::copyBlock(s, B("A1:B1"), false, clip);
    sheet::PasteTask(s, clip, R("C3")).runAll();
    CHECK(s.cell(R("C3"))->format == fmt(sheet::Red, sheet::Yellow, true) && s.conditions(R("C3")) && *s.conditions(R("C3")) == c);
    CHECK(s.cell(R("D3")) == nullptr);
    sheet::copyBlock(s, B("A1"), true, clip);
    sheet::PasteTask(s, clip, R("E5")).runAll();
    CHECK(s.cell(R("A1")) == nullptr && s.cell(R("E5"))->format.area == sheet::Yellow && s.conditions(R("E5")));
}
void fillFormula() {                                                // SS-70, X7
    Sheet s = make({{"A1", "1"}, {"A2", "2"}, {"A3", "3"}, {"B2", "99"}});
    sheet::FillTask(s, B("B1:B3"), "=A1\xC3\x97" "2", ec()).runAll();
    sheet::recalculate(s, ec());
    CHECK_EQ_STR(text(s, "B2"), "=A2\xC3\x97" "2");
    CHECK(val(s, "B1") == 2 && val(s, "B2") == 4 && val(s, "B3") == 6);
    sheet::FillTask(s, B("C1:C3"), "=$A$2*2", ec()).runAll();
    CHECK_EQ_STR(text(s, "C3"), "=$A$2*2");
    sheet::FillTask(s, B("D1:D3"), "A1+0.5", ec()).runAll();        // costante: calcolata per ogni cella
    CHECK(val(s, "D1") == 1.5 && val(s, "D3") == 3.5 && s.cell(R("D3"))->kind == Kind::Number);
    sheet::FillTask(s, B("E1:F2"), "\"x", ec()).runAll();
    CHECK(text(s, "F2") == "\"x");
    CHECK(starts(thrown([&] { sheet::FillTask(s, B("G1:G2"), "=A1+", ec()).runAll(); }), "Syntax ERROR") && blank(s, "G1"));
}
void sequence() {                                                   // SS-66, X2
    Sheet s;
    sheet::Sequence q;
    q.expression = "X^2+1"; q.variable = 'X'; q.start = 2; q.end = 10; q.step = 2; q.first = R("B1");
    sheet::SequenceTask(s, q, ec()).runAll();
    CHECK(val(s, "B1") == 5 && val(s, "B2") == 17 && val(s, "B3") == 37 && val(s, "B4") == 65 && val(s, "B5") == 101 && blank(s, "B6"));
    CHECK(s.cell(R("B5"))->kind == Kind::Number);
    for (const RefSequence& c : kRefSequences) {
        Sheet t;
        q.expression = c.expr; q.variable = c.variable; q.start = c.start; q.end = c.end; q.step = c.step; q.first = R("A1");
        sheet::SequenceTask(t, q, ec()).runAll();
        CHECK(static_cast<int>(t.size()) == c.count);
        for (int k = 0; k < c.count; ++k) { double v = NAN; CHECK(t.numberAt(Ref{0, k + 1}, v) && near(v, kRefSequenceValues[c.first + k])); }
    }
}
void sequenceMove() {                                               // SS-66 (Move: Right)
    Sheet s;
    sheet::Sequence q;
    q.expression = "10N"; q.variable = 'N'; q.start = 1; q.end = 3; q.step = 1; q.first = R("X4"); q.right = true;
    sheet::SequenceTask(s, q, ec()).runAll();
    CHECK(val(s, "X4") == 10 && val(s, "Y4") == 20 && val(s, "Z4") == 30 && s.size() == 3);
}
void sequenceErrors() {                                             // SS-68
    Sheet s = make({{"A1", "5"}});
    const Sheet before = s;
    sheet::Sequence q;
    q.expression = "X"; q.start = 1; q.end = 10; q.step = 0; q.first = R("A1");
    auto run = [&] { return thrown([&] { sheet::SequenceTask(s, q, ec()).runAll(); }); };
    CHECK(starts(run(), "Argument ERROR"));
    q.step = -1; CHECK(starts(run(), "Argument ERROR"));
    q.step = 1; q.first = R("A995"); CHECK(starts(run(), "Range ERROR"));
    q.first = R("Z1"); q.right = true; CHECK(starts(run(), "Range ERROR"));
    q.right = false; q.first = R("A1"); q.expression = "1/(X-3)"; CHECK(starts(run(), "Math ERROR"));
    q.expression = "X+"; CHECK(starts(run(), "Syntax ERROR"));
    q.expression = "X"; q.variable = '3'; CHECK(starts(run(), "Argument ERROR"));
    CHECK(s == before);                                             // tutto o niente
}
void sortLine() {                                                   // SS-71
    Sheet s = make({{"A1", "3"}, {"A2", "-1"}, {"A4", "2"}, {"B1", "9"}});
    s.setFormat(R("A1"), fmt(sheet::Red, sheet::White, false));
    sheet::SortTask(s, B("A1:A4"), false).runAll();
    CHECK(val(s, "A1") == -1 && val(s, "A2") == 2 && val(s, "A3") == 3 && blank(s, "A4") && val(s, "B1") == 9);
    CHECK(s.cell(R("A1"))->format.ink == sheet::Red);               // i formati restano nelle celle (Q26)
    sheet::SortTask(s, B("A1:A3"), true).runAll();
    CHECK(val(s, "A1") == 3 && val(s, "A3") == -1);
    Sheet row = make({{"A2", "5"}, {"B2", "1"}, {"C2", "4"}});
    sheet::SortTask(row, B("A2:C2"), false).runAll();
    CHECK(val(row, "A2") == 1 && val(row, "B2") == 4 && val(row, "C2") == 5);
}
void sortErrors() {                                                 // SS-72
    Sheet s = make({{"A1", "3"}, {"A2", "=A1"}, {"B1", "\"x"}, {"B2", "1"}});
    const Sheet before = s;
    CHECK(starts(thrown([&] { sheet::SortTask(s, B("A1:A2"), false).runAll(); }), "Syntax ERROR"));
    CHECK(starts(thrown([&] { sheet::SortTask(s, B("B1:B2"), false).runAll(); }), "Syntax ERROR"));
    CHECK(starts(thrown([&] { sheet::SortTask(s, B("A1:B2"), false).runAll(); }), "Syntax ERROR") && s == before);
}

// ---------------------------------------------------------------- 4.6 INSERT, DELETE, CLEAR
void structureTask(Sheet& s, bool rows, bool insert, int at, int count) {
    sheet::StructureTask t(s, sheet::Structure{rows, insert, at, count});
    t.runAll();
    sheet::recalculate(s, ec());
}
void deleteRows() {                                                 // SS-74
    Sheet s = make({{"A1", "1"}, {"A2", "2"}, {"A3", "3"}, {"A4", "4"}, {"A5", "5"}, {"B5", "\"fine"}});
    s.setFormat(R("A5"), fmt(sheet::Red, sheet::White, false));
    structureTask(s, true, false, 2, 3);
    CHECK(val(s, "A1") == 1 && val(s, "A2") == 5 && blank(s, "A3") && text(s, "B2") == "\"fine" && s.cell(R("A2"))->format.ink == sheet::Red);
    std::size_t bytes = 0;
    { Sheet t = s; bytes = sheet::encodeFile(t).size() - sheet::encodeFile(Sheet{}).size(); }
    CHECK(s.bytes() == bytes);
}
void deleteColumns() {
    Sheet s = make({{"A1", "1"}, {"B1", "2"}, {"C1", "3"}, {"Z1", "26"}, {"D7", "=C1+Z1"}});
    structureTask(s, false, false, 2, 1);
    CHECK(val(s, "A1") == 1 && val(s, "B1") == 3 && val(s, "Y1") == 26 && blank(s, "Z1"));
    CHECK_EQ_STR(text(s, "C7"), "=B1+Y1");
    CHECK(val(s, "C7") == 29);
}
void insertRows() {                                                 // SS-76
    Sheet s = make({{"A1", "1"}, {"A2", "2"}, {"B2", "=A2*10"}});
    structureTask(s, true, true, 2, 3);
    CHECK(val(s, "A1") == 1 && blank(s, "A2") && blank(s, "A4") && val(s, "A5") == 2 && val(s, "B5") == 20);
    CHECK_EQ_STR(text(s, "B5"), "=A5*10");
}
void insertColumns() {
    Sheet s = make({{"A1", "1"}, {"B1", "2"}, {"C1", "=A1+B1"}});
    structureTask(s, false, true, 2, 2);
    CHECK(val(s, "A1") == 1 && blank(s, "B1") && val(s, "D1") == 2 && val(s, "E1") == 3);
    CHECK_EQ_STR(text(s, "E1"), "=A1+D1");
}
void insertRange() {                                                // SS-77
    Sheet s = make({{"A999", "1"}, {"Z1", "2"}});
    const Sheet before = s;
    CHECK(starts(thrown([&] { structureTask(s, true, true, 5, 1); }), "Range ERROR"));
    CHECK(starts(thrown([&] { structureTask(s, false, true, 26, 1); }), "Range ERROR") && s == before);
    Sheet f;                                                        // solo formattata: si perde senza errore
    f.setFormat(R("A999"), fmt(sheet::Red, sheet::White, false));
    f.setNumber(R("A1"), 1);
    structureTask(f, true, true, 5, 1);
    CHECK(f.size() == 1 && val(f, "A1") == 1);
}
void referencesInsert() {                                           // SS-78: R1…R3
    const sheet::Structure ins{true, true, 3, 2};
    CHECK_EQ_STR(sheet::restructureReferences("=A2+A3+$A$4", ins), "=A2+A5+$A$6");
    CHECK_EQ_STR(sheet::restructureReferences("=A998", ins), "=A?");
    for (const RefStructure& c : kRefStructures) if (c.insert) CHECK_EQ_STR(sheet::restructureReferences(c.in, sheet::Structure{c.rows, c.insert, c.at, c.count}), c.out);
}
void referencesDelete() {                                           // R4, R5, R7
    const sheet::Structure del{true, false, 3, 2};
    CHECK_EQ_STR(sheet::restructureReferences("=A2+A3+$A$5", del), "=A2+A?+$A$3");
    for (const RefStructure& c : kRefStructures) if (!c.insert) CHECK_EQ_STR(sheet::restructureReferences(c.in, sheet::Structure{c.rows, c.insert, c.at, c.count}), c.out);
    Sheet s = make({{"A1", "1"}, {"A3", "3"}, {"B5", "=A3"}, {"C5", "=CellSum(A3:A4)"}});
    structureTask(s, true, false, 3, 2);
    CHECK(err(s, "B3") == Err::Range && err(s, "C3") == Err::Range);
}
void referencesRanges() {                                           // R2, R3, R6, condizioni e intervalli dei grafici
    CHECK_EQ_STR(sheet::restructureReferences("=CellSum(A2:A6)", {true, true, 4, 2}), "=CellSum(A2:A8)");
    CHECK_EQ_STR(sheet::restructureReferences("=CellSum(A2:A6)", {true, false, 5, 4}), "=CellSum(A2:A4)");
    CHECK_EQ_STR(sheet::restructureReferences("=CellSum(B1:C9)", {false, false, 2, 1}), "=CellSum(B1:B9)");
    CHECK_EQ_STR(sheet::restructureReferences("=CellSum(A1:A999)", {true, true, 5, 2}), "=CellSum(A1:A999)");
    Sheet s = make({{"A5", "1"}, {"B1", "7"}});
    CondSet c;
    c[0].expression = true; c[0].expr = sheet::toRelative("B1>$B$1", R("A5")); c[0].hasFormat = true; c[0].format = fmt(sheet::Red, sheet::White, false);
    s.setConditions(R("A5"), c);
    structureTask(s, true, true, 1, 2);
    CHECK(s.conditions(R("A7")) != nullptr);
    CHECK_EQ_STR(sheet::fromRelative((*s.conditions(R("A7")))[0].expr, R("A7")), "B3>$B$3");
    sheet::StatSetup st;
    sheet::autoGraphRanges(st, B("A1:C5"));
    sheet::restructureRanges(st, {false, false, 2, 1});
    CHECK(st.ranges[0].x == "A1:A5" && st.ranges[0].y.empty() && st.ranges[0].freq == "B1:B5");
}
void clearKinds() {                                                 // SS-79…SS-81
    const Format f = fmt(sheet::Red, sheet::Yellow, true);
    auto base = [&] { Sheet s = make({{"A1", "1"}, {"A2", "=A1"}}); s.setFormat(R("A1"), f); CondSet c; c[1].hasFormat = true; s.setConditions(R("A1"), c); s.setFormat(R("B9"), f); return s; };
    sheet::BlockEdit e;
    Sheet s = base();
    e.content = true;
    sheet::BlockTask(s, B("A1:B9"), e).runAll();
    CHECK(blank(s, "A1") && s.cell(R("A1"))->format == f && s.conditions(R("A1")) && s.cell(R("A2")) == nullptr && s.cell(R("B9")));
    s = base(); e = {}; e.format = true;
    sheet::BlockTask(s, B("A1:B9"), e).runAll();
    CHECK(val(s, "A1") == 1 && s.cell(R("A1"))->format.isDefault() && !s.conditions(R("A1")) && s.cell(R("B9")) == nullptr);
    s = base(); e = {}; e.format = e.content = true;
    sheet::BlockTask(s, B("A1:B9"), e).runAll();
    CHECK(s.empty() && s.bytes() == 0);
}

// ---------------------------------------------------------------- 4.7 comandi
void cellIf() {                                                     // SS-82
    const Sheet s = make({{"A1", "5"}, {"B1", "3"}, {"C1", "=CellIf(A1>B1,A1,B1)"}, {"C2", "=CellIf(A1=B1,1,2"}, {"C3", "=CellIf(A1\xE2\x89\xA0" "0,10/A1,0)"},
                          {"C4", "=CellIf(Z1=0,0,1/Z1)"}, {"C5", "=CellIf(A1>1And B1<2,7,8)"}, {"C6", "=1+2CellIf(A1>=5,10,20)"}});
    CHECK(val(s, "C1") == 5 && val(s, "C2") == 2 && val(s, "C3") == 2 && val(s, "C4") == 0 && val(s, "C5") == 8 && val(s, "C6") == 21);
    Sheet t;
    CHECK(starts(thrown([&] { put(t, "A1", "=CellIf(3,1,2)"); }), "Syntax ERROR"));
    CHECK(!thrown([&] { put(t, "A1", "=CellIf(A1>2,1)"); }).empty() && t.empty());
}
void cellCommands() {                                               // SS-83…SS-85, X8
    Sheet s;
    for (int i = 1; i <= 5; ++i) { s.setNumber(Ref{0, i}, i); s.setNumber(Ref{1, i}, i + 5); }
    for (const auto& [cell, f] : {std::pair{"C1", "=CellSum(A1:B5)"}, {"C2", "=CellMin(A3:B5)"}, {"C3", "=CellMax(A3:B5)"}, {"C4", "=CellMean(A1:B5)"},
                                  {"C5", "=CellMedian(A1:B5)"}, {"C6", "=CellProd(B3:B5)"}, {"C7", "=CellSum(B5:A1)"}, {"C8", "=CellMedian(A1:A5)"}}) put(s, cell, f);
    sheet::recalculate(s, ec());
    CHECK(val(s, "C1") == 55 && val(s, "C2") == 3 && val(s, "C3") == 10 && val(s, "C4") == 5.5 && val(s, "C5") == 5.5 && val(s, "C6") == 720 && val(s, "C7") == 55 && val(s, "C8") == 3);
}
void cellClosing() {                                                // SS-86
    const Sheet s = make({{"A1", "2"}, {"A2", "4"}});
    CHECK(eval(s, "CellSum(A1:A2") == 6 && eval(s, "CellMin(A1:A2") == 2 && eval(s, "CellMax(A1:A2") == 4 && eval(s, "CellMean(A1:A2") == 3);
    CHECK(eval(s, "CellMedian(A1:A2") == 3 && eval(s, "CellProd(A1:A2") == 8 && eval(s, "CellIf(A1=2,CellSum(A1:A2),0") == 6);
}
void cellRangeContents() {                                          // SS-87
    const Sheet s = make({{"A1", "1"}, {"A2", "\"t"}, {"A4", "3"}, {"B1", "=1/0"}});
    CHECK(eval(s, "CellSum(A1:A9)") == 4 && eval(s, "CellMean(A1:A9)") == 2 && eval(s, "CellSum(C1:C9)") == 0 && eval(s, "CellSum(A4)") == 3);
    CHECK(starts(thrown([&] { (void)eval(s, "CellMin(C1:C9)"); }), "Math ERROR"));
    CHECK(starts(thrown([&] { (void)eval(s, "CellSum(A1:B1)"); }), "Math ERROR"));
}
void cellCommandsScope() {                                          // SS-88
    Sheet s = make({{"A1", "4"}, {"A2", "6"}});
    put(s, "B1", "CellSum(A1:A2)");                                 // in una costante
    CHECK(val(s, "B1") == 10 && s.cell(R("B1"))->kind == Kind::Number);
    CHECK_THROWS_AS(parseExpression("CellSum(1)"), SyntaxError);    // fuori da Spreadsheet
    CHECK_THROWS(evaluateReal(*parseExpression("CellSum(List 1)"), ec()));
    CHECK_THROWS_AS(sheet::checkExpression("CellSum(3)"), SyntaxError);
}

// ---------------------------------------------------------------- ricalcolo
void recalcSteps() {                                                // SS-46
    // Una catena di 999 righe e un intervallo grande: ogni passo fa poco lavoro.
    Sheet s;
    s.setNumber(R("A1"), 1);
    for (int i = 2; i <= 999; ++i) s.setFormula(Ref{0, i}, "=A" + std::to_string(i - 1) + "+1");
    for (int i = 1; i <= 50; ++i) s.setFormula(Ref{2, i}, "=CellSum($A$1:$B$999)");
    sheet::Recalc t(s, ec(), {R("C1")});
    std::size_t steps = 0;
    for (;; ++steps) {
        step::Budget b(20, 0, nullptr);
        const std::size_t before = t.done();
        const bool end = t.step(b);
        CHECK(b.used() <= 20 && (steps < 1 || t.done() - before <= 20));
        if (end) break;
        if (steps > 100000) break;
    }
    CHECK(steps > 50 && t.done() == t.total() && t.total() == 998 + 50);
    CHECK(val(s, "A999") == 999 && val(s, "C50") == 499500);
}
void recalcInterrupted() {                                          // SS-45
    Sheet s;
    s.setNumber(R("A1"), 1);
    for (int i = 2; i <= 20; ++i) s.setFormula(Ref{0, i}, "=A" + std::to_string(i - 1) + "+1");
    sheet::recalculate(s, ec());
    s.setNumber(R("A1"), 101);
    sheet::Recalc t(s, ec());
    for (int k = 0; k < 6; ++k) { step::Budget b(1, 0, nullptr); (void)t.step(b); }
    const auto done = static_cast<int>(t.done());
    CHECK(done > 0 && done < 19);
    for (int i = 2; i <= 20; ++i) CHECK(val(s, sheet::refName(Ref{0, i}).c_str()) == (i - 1 <= done ? 100 + i : i));
}
void autoCalcOff() {                                                // SS-48
    Sheet s = make({{"A1", "1"}, {"B1", "=A1+1"}, {"C1", "=B1+1"}});
    put(s, "A1", "10");
    put(s, "D1", "=B1*2");
    sheet::Recalc(s, ec(), {}, {R("D1")}).runAll();
    CHECK(val(s, "B1") == 2 && val(s, "C1") == 3 && val(s, "D1") == 4);   // solo D1, con i valori attuali
    put(s, "E1", "=E1+1");
    sheet::Recalc(s, ec(), {}, {R("E1")}).runAll();
    CHECK(err(s, "E1") == Err::Circular);
    sheet::recalculate(s, ec());
    CHECK(val(s, "B1") == 11 && val(s, "D1") == 22);
}
void circular() {                                                   // SS-49
    Sheet s = make({{"A1", "=A1"}, {"F1", "=G1+1"}, {"G1", "=F1+1"}, {"H1", "=F1*2"}, {"I1", "5"}, {"J1", "=I1"}, {"K1", "=CellIf(I1>9,F1,3)"}, {"L1", "=CellSum(L1:L3)"}});
    for (const char* c : {"A1", "F1", "G1", "H1", "L1"}) CHECK(err(s, c) == Err::Circular);
    CHECK(val(s, "J1") == 5 && val(s, "K1") == 3);
    put(s, "G1", "1");                                              // tolto il ciclo
    sheet::Recalc t(s, ec());
    t.runAll();
    CHECK(val(s, "F1") == 2 && val(s, "H1") == 4 && t.circular() == 2);
    // l'ordine della visita non cambia il risultato
    for (int first = 0; first < 4; ++first) {
        Sheet u;
        u.setFormula(R("A1"), "=B1+D1"); u.setFormula(R("B1"), "=A1"); u.setFormula(R("C1"), "=1"); u.setFormula(R("D1"), "=CellIf(1<2,5,B1)");
        sheet::Recalc(u, ec(), {Ref{first, 1}}).runAll();
        CHECK(err(u, "A1") == Err::Circular && err(u, "B1") == Err::Circular && err(u, "D1") == Err::Circular && val(u, "C1") == 1);
    }
}

// ---------------------------------------------------------------- 4.8, 4.9 formato e condizioni
void formatBlock() {                                                // SS-90
    Sheet s = make({{"A1", "1"}});
    sheet::BlockEdit e;
    e.setFormat = true; e.newFormat = fmt(sheet::Blue, sheet::Black, false);
    sheet::BlockTask(s, B("A1:B3"), e).runAll();
    CHECK(s.size() == 6 && s.cell(R("B3"))->format == e.newFormat && s.cell(R("B3"))->blank() && val(s, "A1") == 1);
    e.newFormat = Format{};
    sheet::BlockTask(s, B("A1:B3"), e).runAll();
    CHECK(s.size() == 1);                                           // vuote e senza formato: non occupano memoria
    Format f;
    CHECK(sheet::unpackFormat(sheet::packFormat(fmt(7, 6, true)), f) && f == fmt(7, 6, true) && !sheet::unpackFormat(0x0008, f) && !sheet::unpackFormat(0x0200, f));
}
Condition cond(CondOp op, double a, double b = 0) {
    Condition c;
    c.op = op;
    if (op == CondOp::Between || op == CondOp::Outside) { c.has1 = c.has2 = true; c.v1 = a; c.v2 = b; }
    else { c.kind = CondValue::Number; c.value = a; }
    c.hasFormat = true;
    return c;
}
Condition expression(const char* text, Ref at) {
    Condition c;
    c.expression = true;
    sheet::checkCondition(text);
    c.expr = sheet::toRelative(text, at);
    c.hasFormat = true;
    return c;
}
bool holds(const Sheet& s, const char* ref, const Condition& c) { return sheet::holds(s, R(ref), c, sheet::Evaluator(s, ec())); }
void conditionValues() {                                            // SS-95, Q14
    for (const RefCondition& c : kRefConditions) {
        Sheet s;
        s.setNumber(R("C3"), c.cell);
        ::testutil::report(holds(s, "C3", cond(static_cast<CondOp>(c.op), c.v1, c.v2)) == c.yes, "condizione", __FILE__, __LINE__,
                           std::to_string(c.op) + " " + std::to_string(c.cell));
    }
    const Sheet s = make({{"A1", "\"t"}, {"A2", "=1/0"}});
    for (const char* r : {"A1", "A2", "A3"}) for (int op = 0; op < 8; ++op) CHECK(!holds(s, r, cond(static_cast<CondOp>(op), -1e9, 1e9)));
    Condition half; half.op = CondOp::Between; half.has1 = true; half.hasFormat = true;
    Sheet n; n.setNumber(R("A1"), 5);
    CHECK(!holds(n, "A1", half) && !holds(n, "A1", Condition{}));   // Q15: incompleta
}
void conditionErrorBlank() {                                        // SS-97
    const Sheet s = make({{"A1", "1"}, {"A2", "=1/0"}, {"A3", "\"t"}});
    Condition e = cond(CondOp::Equal, 0), b = e;
    e.kind = CondValue::Error; b.kind = CondValue::Blank;
    CHECK(!holds(s, "A1", e) && holds(s, "A2", e) && !holds(s, "A3", e) && !holds(s, "A4", e));
    CHECK(!holds(s, "A1", b) && !holds(s, "A2", b) && !holds(s, "A3", b) && holds(s, "A4", b));
    e.op = b.op = CondOp::NotEqual;
    CHECK(holds(s, "A1", e) && !holds(s, "A2", e) && holds(s, "A4", e) && holds(s, "A1", b) && !holds(s, "A4", b));
    e.op = CondOp::Less;                                            // ERROR solo con = e ≠
    CHECK(!holds(s, "A2", e));
}
void conditionExpression() {                                        // SS-98, SS-100
    const Sheet s = make({{"A1", "4"}, {"B1", "1"}, {"B2", "2"}, {"C1", "10"}});
    const Ref a = R("A1");
    CHECK(holds(s, "A1", expression("A1\xC3\x97" "30>100", a)) && holds(s, "A1", expression("CellSum(B1:B30)\xE2\x89\xA4" "A1", a)));
    CHECK(!holds(s, "A1", expression("CellMin(A1:B10)>C1", a)) && holds(s, "A1", expression("0<A1 And A1<5", a)));
    CHECK(holds(s, "A1", expression("A1>9 Or B1=1", a)) && !holds(s, "A1", expression("A1>9 And B1=1", a)));
    CHECK(!holds(s, "A1", expression("1/0=1", a)));                 // errore: non si applica
    CHECK(starts(thrown([] { sheet::checkCondition("=A1>2"); }), "Syntax ERROR"));
    CHECK(starts(thrown([] { sheet::checkCondition("A1>" + std::string(255, '1')); }), "Memory ERROR"));
}
void conditionTests() {                                             // SS-99
    const Sheet s = make({{"A1", "\"ok"}, {"A2", "=1/0"}, {"A4", "3"}});
    const Ref a = R("A1");
    auto yes = [&](const char* t) { return holds(s, "A1", expression(t, a)); };
    CHECK(yes("A2=ERROR") && yes("ERROR=A2") && yes("A1\xE2\x89\xA0" "ERROR") && !yes("A1=ERROR"));
    CHECK(yes("A3=BLANK") && yes("BLANK=A3") && yes("A4\xE2\x89\xA0" "BLANK") && !yes("A1=BLANK"));
    CHECK(yes("A1=\"ok\"") && yes("\"ok\"=A1") && yes("A4\xE2\x89\xA0\"ok\"") && !yes("A4=\"3\"") && !yes("A1=\"OK\""));
    CHECK(yes("A2=ERROR And A3=BLANK") && yes("A4=BLANK Or A4>1") && !yes("A3=BLANK Or A2>1"));   // A2>1: errore, non si applica
    for (const char* bad : {"ERROR", "A1<ERROR", "ERROR=BLANK", "A1+1=ERROR", "\"a\"=\"a\"", "CellSum(A1:A3)=BLANK", "A1>\"x\"", "A1:A3=ERROR"})
        ::testutil::report(starts(thrown([&] { sheet::checkCondition(bad); }), "Syntax ERROR"), "solo <cella>=", __FILE__, __LINE__, bad);
}
void conditionRelative() {                                          // SS-101, Q13
    Sheet s = make({{"A1", "1"}, {"A2", "20"}, {"B1", "10"}, {"D1", "5"}});
    CHECK_EQ_STR(sheet::fromRelative(sheet::toRelative("A1<B$1+$D$1", R("A1")), R("A2")), "A2<B$1+$D$1");
    CHECK_EQ_STR(sheet::fromRelative(sheet::toRelative("CellSum(A1:B2)>0", R("C3")), R("D5")), "CellSum(B3:C4)>0");
    CHECK_EQ_STR(sheet::fromRelative(sheet::toRelative("A1>0", R("B2")), R("A1")), "?\?>0");
    sheet::BlockEdit e;
    e.conditions = 1;
    e.newConditions[0] = expression("A1<$D$1", R("A1"));
    sheet::BlockTask(s, B("A1:A999"), e).runAll();
    CHECK(holds(s, "A1", (*s.conditions(R("A1")))[0]) && !holds(s, "A2", (*s.conditions(R("A2")))[0]));
    CHECK(s.cell(R("A1"))->cond == s.cell(R("A999"))->cond);        // una sola voce per tutta la colonna
    CHECK(sheet::encodeFile(s).size() < 999 * 7 + 400);
}
void conditionPriority() {                                          // SS-104
    Sheet s;
    s.setNumber(R("A1"), 10);
    s.setFormat(R("A1"), fmt(sheet::Green, sheet::White, false));
    CondSet c;
    c[0] = cond(CondOp::Between, 0, 10); c[0].format = fmt(sheet::Red, sheet::White, false);
    c[1] = cond(CondOp::Between, 10, 20); c[1].format = fmt(sheet::Blue, sheet::White, false);
    s.setConditions(R("A1"), c);
    const auto shown = [&] { return sheet::shownFormat(s, R("A1"), sheet::Evaluator(s, ec())).ink; };
    CHECK(shown() == sheet::Red);
    s.setNumber(R("A1"), 15); CHECK(shown() == sheet::Blue);
    s.setNumber(R("A1"), 30); CHECK(shown() == sheet::Green);
    c[0].hasFormat = false; s.setConditions(R("A1"), c); s.setNumber(R("A1"), 10);
    CHECK(shown() == sheet::Blue);                                  // Q15: la prima senza formato non conta
}
void conditionManual() {                                            // SS-106, X9
    Sheet s = make({{"B3", "0"}, {"C3", "100"}, {"B4", "-1"}, {"C4", "110"}});
    sheet::BlockEdit e;
    e.conditions = 3;
    e.newConditions[0] = cond(CondOp::Less, 0); e.newConditions[0].format = fmt(sheet::Red, sheet::Yellow, true);
    e.newConditions[1] = cond(CondOp::Between, 0, 100); e.newConditions[1].format = fmt(sheet::Blue, sheet::Magenta, false);
    sheet::BlockTask(s, B("B3:C4"), e).runAll();
    const sheet::Evaluator v(s, ec());
    CHECK(sheet::shownFormat(s, R("B3"), v) == fmt(sheet::Blue, sheet::Magenta, false) && sheet::shownFormat(s, R("C3"), v) == fmt(sheet::Blue, sheet::Magenta, false));
    CHECK(sheet::shownFormat(s, R("B4"), v) == fmt(sheet::Red, sheet::Yellow, true) && sheet::shownFormat(s, R("C4"), v).isDefault());
}
void conditionSteps() {                                             // SS-107
    Sheet s;
    s.setNumber(R("A1"), 1);
    std::vector<Ref> cells;
    for (int i = 1; i <= 60; ++i) {
        CondSet c;
        c[0] = expression("CellSum($A$1:$A$999)>0", R("A1"));
        c[0].format = fmt(sheet::Red, sheet::White, false);
        s.setConditions(Ref{1, i}, c);
        cells.push_back(Ref{1, i});
    }
    sheet::FormatTask t(s, cells, ec());
    int steps = 0;
    for (;; ++steps) { step::Budget b(7, 0, nullptr); if (t.step(b)) break; CHECK(b.used() <= 7); }
    CHECK(steps == 8 && t.result().size() == 60 && t.result().at(sheet::key(Ref{1, 60})).ink == sheet::Red);
}

// ---------------------------------------------------------------- CSV, STORE, RECALL, GRAPH
std::vector<std::uint8_t> bytesOf(const std::string& t) { return {t.begin(), t.end()}; }
Sheet loadCsv(const std::string& t, csv::Format f = {}) {
    sheet::CsvLoadTask task(bytesOf(t), f);
    step::Budget all;
    (void)task.step(all);
    return task.take();
}
void csvLoad() {                                                    // SS-50, SS-53
    const Sheet s = loadCsv("1,2.5,\r\n,,-3E2\r\n4\r\n");
    CHECK(val(s, "A1") == 1 && val(s, "B1") == 2.5 && blank(s, "C1") && blank(s, "A2") && val(s, "C2") == -300 && val(s, "A3") == 4 && s.size() == 4);
    const Sheet h = loadCsv("\"PRICE\",\"QTY\"\n35,15\n");
    CHECK(val(h, "A1") == 35 && val(h, "B1") == 15 && h.size() == 2);   // riga 1 con virgolette ignorata
    const Sheet i = loadCsv("1,5;2\r3;4,25", {';', ','});
    CHECK(val(i, "A1") == 1.5 && val(i, "B2") == 4.25);
    // a passi
    std::string big;
    for (int r = 0; r < 999; ++r) { for (int c = 0; c < 26; ++c) { if (c) big += ','; big += std::to_string(r * 26 + c); } big += '\n'; }
    mem::testing::simulatePsram(8u * 1024u * 1024u);
    {
        sheet::CsvLoadTask task(bytesOf(big), {});
        int steps = 0;
        for (;; ++steps) { step::Budget b(100, 0, nullptr); if (task.step(b)) break; }
        CHECK(steps > 200 && task.done() == task.total());
        const Sheet all = task.take();
        CHECK(all.size() == 25974 && val(all, "Z999") == 25973);
    }
    mem::testing::reset();
}
void csvBadField() {                                                // SS-51
    const std::string e = thrown([] { (void)loadCsv("1,2,3\n4,5,abc\n"); });
    CHECK(starts(e, "Format ERROR") && e.find("riga 2, colonna 3") != std::string::npos);
    CHECK(thrown([] { (void)loadCsv("\"A\",\"B\"\n1,\"x\"\n"); }).find("riga 2, colonna 2") != std::string::npos);
    CHECK(thrown([] { (void)loadCsv("1,2\n3,1E200\n"); }).find("riga 2, colonna 2") != std::string::npos);
    CHECK(!thrown([] { (void)loadCsv(""); }).empty());
}
void csvTooBig() {                                                  // SS-52
    std::string wide = "1", tall;
    for (int i = 0; i < 26; ++i) wide += ",1";
    for (int i = 0; i < 1000; ++i) tall += "1\n";
    CHECK(starts(thrown([&] { (void)loadCsv(wide); }), "Invalid Data Size") && starts(thrown([&] { (void)loadCsv(tall); }), "Invalid Data Size"));
    CHECK(thrown([&] { (void)loadCsv(tall.substr(2)); }).empty());
}
void csvSave() {                                                    // SS-54, Q25
    Sheet s = make({{"A1", "\"PR\"ICE"}, {"B1", "\"QTY"}, {"A2", "35"}, {"B2", "=A2*2"}, {"C3", "=1/0"}, {"D3", "0.5"}});
    s.setNumber(R("A2"), 40);                                       // senza ricalcolo: B2 resta 70
    sheet::CsvSaveTask t(s, {});
    step::Budget all;
    CHECK(t.step(all));
    CHECK_EQ_STR(t.text(), "\"PR\"\"ICE\",\"QTY\",,\r\n40,70,,\r\n,,,0.5\r\n");
    CHECK(val(loadCsv(t.text()), "B1") == 70);                      // l'intestazione si rilegge senza errori
    CHECK(starts(thrown([] { sheet::CsvSaveTask(Sheet{}, {}); }), "Dimension ERROR"));
}
void storeValues() {                                                // SS-119
    Sheet s = make({{"A1", "1"}, {"A2", "\"t"}, {"A3", "=1/0"}, {"B1", "4"}});
    s.setFormat(R("A1"), fmt(sheet::Red, sheet::White, false));
    const sheet::Values v = sheet::blockValues(s, B("A1:B4"));
    CHECK(v.rows == 4 && v.cols == 2 && v.v == std::vector<double>({1, 4, 0, 0, 0, 0, 0, 0}) && v.ink[0] == sheet::Red && v.ink[1] == sheet::Black);
}
void storeColors() {                                                // SS-119, Q22: colori dei dati nel record (0x0002)
    auto w = std::make_unique<Workspace>();
    w->lists[2] = {9};
    w->storeListColumns(0, 1, {{1, 2, 3}, {4}}, {{1, 6, 2}, {6}});
    CHECK(w->lists[1] == std::vector<double>({1, 2, 3}) && w->lists[2] == std::vector<double>({4}));
    CHECK(w->listDataColor(0, 1, 0) == 1 && w->listDataColor(0, 1, 1) == 6 && w->listDataColor(0, 1, 2) == 2 && w->listDataColors.size() == 1);   // tutto nero: niente
    w->storeListColumns(3, 0, {{7, 8}}, {{0, 5}});                  // un altro List File
    CHECK(w->listsOfFile(3)[0] == std::vector<double>({7, 8}) && w->listDataColor(3, 0, 1) == 5);
    const auto rec = serializeWorkspace(*w);
    auto back = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(rec.data(), rec.size(), *back) && back->listDataColors == w->listDataColors);
    // tutto o niente: una colonna non valida non cambia nulla
    CHECK_THROWS(w->storeListColumns(0, 25, {{1}, {2}}, {}));
    CHECK_THROWS(w->storeListColumns(0, 1, {{5}, std::vector<double>(1000, 0.0)}, {}));
    CHECK_THROWS(w->storeListColumns(6, 0, {{1}}, {}));
    CHECK(w->lists[1].size() == 3 && w->listDataColor(0, 1, 2) == 2);
    w->setList(1, {1, 2, 3});                                       // dati nuovi: il colore della lista
    CHECK(w->listDataColor(0, 1, 2) == w->statistics.listColor[1]);
    std::size_t n = 0;
    const SectionCodec* c = workspaceSectionCodecs(n);
    while (n && c->id != 0x0002) { ++c; --n; }
    std::vector<std::uint8_t> d;
    c->encode(*back, d);
    for (std::size_t i = 0; i <= d.size(); ++i) {
        auto bad = d;
        if (i < d.size()) bad.resize(i); else bad.back() = 9;       // troncata, colore che non c'e'
        CHECK(!c->decode(*back, 1, bad.data(), bad.size()) && back->listDataColors.size() == 2);
    }
}
void recallValues() {                                               // SS-122, SS-124
    Sheet s = make({{"B2", "9"}});
    s.setFormat(R("B2"), fmt(sheet::Green, sheet::Yellow, true));
    sheet::Values v;
    v.rows = 2; v.cols = 2; v.v = {1, 2, 3, 4}; v.ink = {sheet::Red, 0, 0, 0};
    s.apply(sheet::recallChange(s, R("B2"), v));
    CHECK(val(s, "B2") == 1 && val(s, "C2") == 2 && val(s, "B3") == 3 && val(s, "C3") == 4 && s.cell(R("B2"))->format == fmt(sheet::Red, sheet::White, false));
    const Sheet before = s;
    CHECK(starts(thrown([&] { s.apply(sheet::recallChange(s, R("Z1"), v)); }), "Range ERROR"));
    CHECK(starts(thrown([&] { s.apply(sheet::recallChange(s, R("A999"), v)); }), "Range ERROR") && s == before);
    CHECK_THROWS(sheet::recallChange(s, R("A1"), sheet::Values{}));
}
void statRanges() {                                                 // SS-109, SS-116
    sheet::StatSetup s;
    sheet::autoGraphRanges(s, B("A1:B5"));
    CHECK(s.ranges[0].x == "A1:A5" && s.ranges[0].y == "B1:B5" && s.ranges[0].freq.empty() && s.ranges[2].category == "A1:A5" && s.ranges[2].data[0] == "B1:B5" && s.ranges[0].data[1].empty());
    sheet::autoCalcRanges(s, B("A1:B5"));
    CHECK(s.calc.oneX == "A1:A5" && s.calc.oneFreq == "B1:B5" && s.calc.twoX == "A1:A5" && s.calc.twoY == "B1:B5" && s.calc.twoFreq.empty());   // schermata 9-30
    sheet::autoGraphRanges(s, B("C2:E9"));
    sheet::autoCalcRanges(s, B("C2:E9"));
    CHECK(s.ranges[1].freq == "E2:E9" && s.calc.twoFreq == "E2:E9");
    sheet::autoGraphRanges(s, B("F1:F4"));
    CHECK(s.ranges[0].x == "F1:F4" && s.ranges[0].y == "D2:D9" && s.ranges[0].freq.empty() && s.ranges[0].category.empty() && s.ranges[0].data[0] == "F1:F4");
    // dati: le righe con una cella non numerica si saltano (Q18)
    const Sheet d = make({{"A1", "\"x"}, {"B1", "\"y"}, {"A2", "1"}, {"B2", "10"}, {"A3", "2"}, {"A4", "3"}, {"B4", "30"}});
    const auto c = sheet::collect(d, {"A1:A9", "B1:B9"});
    CHECK(c[0].v == std::vector<double>({1, 3}) && c[1].v == std::vector<double>({10, 30}) && c[0].cells[1] == R("A4"));
    CHECK(starts(thrown([&] { (void)sheet::collect(d, {"A1:A9", "B1:B8"}); }), "Dimension ERROR") && starts(thrown([&] { (void)sheet::collect(d, {"C1:C3"}); }), "Dimension ERROR"));
    CHECK(sheet::collect(make({{"A1", "1"}, {"B1", "2"}, {"C1", "3"}}), {"A1:C1"})[0].v.size() == 3);   // anche una riga
}
void colorLink() {                                                  // SS-113: i colori seguono i dati
    Sheet s = make({{"A1", "1"}, {"A2", "\"t"}, {"A3", "3"}});
    s.setFormat(R("A3"), fmt(sheet::Cyan, sheet::White, false));
    const auto c = sheet::collect(s, {"A1:A3"});
    CHECK(c[0].ink == std::vector<std::uint8_t>({sheet::Black, sheet::Cyan}));
}

// ---------------------------------------------------------------- 4.13 formati
sheet::State sampleState() {
    sheet::State st;
    st.sheet = make({{"A1", "1"}, {"B2", "\"testo \xC3\xA8"}, {"C3", "=A1*2"}, {"D4", "=1/0"}, {"Z999", "-0.125"}});
    st.sheet.setFormat(R("A1"), fmt(sheet::Red, sheet::Yellow, true));
    st.sheet.setFormat(R("H8"), fmt(sheet::Black, sheet::Cyan, false));
    CondSet c;
    c[0] = cond(CondOp::Between, -1, 5); c[1] = expression("A1=BLANK Or CellSum(A$1:B2)>3", R("C3")); c[1].format = fmt(sheet::Blue, sheet::White, false);
    st.sheet.setConditions(R("C3"), c);
    st.cursor = R("C7"); st.top = 3; st.left = 2; st.file = "CONTI.pcsheet"; st.autoCalc = false; st.showFormula = true; st.moveRight = true;
    sheet::autoGraphRanges(st.stat, B("A1:C5"));
    st.stat.graphs[1].type = stats::GraphType::Pie; st.stat.graphs[1].colorLink = 2; st.stat.graphs[2].hSet = true; st.stat.graphs[2].hWidth = 2.5;
    st.unsaved = true; st.synced = true; st.fileCrc = 0x12345678;
    return st;
}
void sectionV2() {                                                  // SS-130, Q12
    const sheet::State st = sampleState();
    std::vector<std::uint8_t> b;
    sheet::encode(st, b);
    sheet::State t;
    CHECK(sheet::decode(t, sheet::SectionVersion, b.data(), b.size()) && t == st);
    CHECK(val(t.sheet, "C3") == 2 && err(t.sheet, "D4") == Err::Math && t.sheet.cell(R("C3"))->computed);   // anche i valori
    std::vector<std::uint8_t> again;
    sheet::encode(t, again);
    CHECK(again == b && t.sheet.bytes() == st.sheet.bytes());
    CHECK(!sheet::decode(t, 1, b.data(), b.size()));                // una sezione v1 non contiene dati v2
    // foglio oltre il record, gia' sulla scheda: solo il nome (Q12)
    sheet::State big;
    big.file = "GRANDE.pcsheet"; big.synced = true;
    std::map<std::uint32_t, sheet::Cell> cells;
    for (int i = 0; i < 2000; ++i) { sheet::Cell c; c.kind = Kind::Text; c.text = "\"" + std::string(240, 'z'); cells[sheet::key(Ref{i / 999, i % 999 + 1})] = c; }
    big.sheet.load(std::move(cells));
    CHECK(big.sheet.bytes() > sheet::RecordBytes);
    b.clear();
    sheet::encode(big, b);
    CHECK(b.size() < 1000 && sheet::decode(t, 2, b.data(), b.size()) && t.detached && t.sheet.empty() && t.file == big.file);
    big.unsaved = true;                                             // non ancora sulla scheda: tutto nel record
    b.clear();
    sheet::encode(big, b);
    CHECK(b.size() > sheet::RecordBytes);
    // un foglio pieno: i valori delle formule restano fuori dal record quando non c'e' posto, le celle mai
    sheet::State full;
    cells.clear();
    for (int c = 0; c < 26; ++c)
        for (int r = 1; r <= 999; ++r) {
            sheet::Cell x;
            if (c < 13) { x.kind = Kind::Number; x.value = r * 0.1; }
            else { x.kind = Kind::Formula; x.text = "=A" + std::to_string(r) + "*2+$A$1+1"; x.value = r * 0.3; }
            cells[sheet::key(Ref{c, r})] = x;
        }
    full.sheet.load(std::move(cells));
    CHECK(full.sheet.bytes() < sheet::RecordBytes);
    b.clear();
    sheet::encode(full, b);
    CHECK(b.size() < sheet::RecordBytes + 500 && sheet::decode(t, 2, b.data(), b.size()) && t.sheet == full.sheet && !t.sheet.cell(R("N1"))->computed && val(t.sheet, "A5") == 0.5);
    mem::testing::simulatePsram(8u * 1024u * 1024u);
    {
        Sheet s;
        const auto file = sheet::encodeFile(full.sheet);
        CHECK(sheet::decodeFile(file.data(), file.size(), s) && val(s, "N1") == 0.3);   // nel file ci sono sempre
        CHECK(starts(thrown([&] { full.sheet.setText(R("A1"), "\"" + std::string(250, 'x')); for (int i = 1; i <= 999; ++i) full.sheet.setText(Ref{1, i}, "\"" + std::string(250, 'x')); }), "Memory ERROR"));
    }
    mem::testing::reset();
}
void fileV2() {
    const sheet::State st = sampleState();
    const auto b = sheet::encodeFile(st.sheet, st.stat);
    Sheet s;
    sheet::StatSetup g;
    CHECK(b[0] == 2 && sheet::decodeFile(b.data(), b.size(), s, g) && s == st.sheet && g == st.stat);
    CHECK_EQ_STR(sheet::fromRelative((*s.conditions(R("C3")))[1].expr, R("C3")), "A1=BLANK Or CellSum(A$1:B2)>3");
}
std::vector<std::pair<Ref, std::string>> v1Cells() {
    return {{R("A1"), "12"}, {R("B1"), "-3E2"}, {R("C1"), "Ciao"}, {R("D1"), "\"gia' con"}, {R("E1"), "1-"}, {R("A2"), "=A1*2"}, {R("B2"), "=A1000+1"},
            {R("C2"), std::string(255, 'x')}, {R("D2"), "7+3"}};
}
void checkV1(const Sheet& s) {
    CHECK(val(s, "A1") == 12 && val(s, "B1") == -300 && s.size() == 9);
    CHECK_EQ_STR(text(s, "C1"), "\"Ciao");                          // i testi senza virgolette restano testi
    CHECK_EQ_STR(text(s, "D1"), "\"gia' con");
    CHECK_EQ_STR(text(s, "E1"), "\"1-");
    CHECK(val(s, "D2") == 10);                                      // cifre e segni: la v1 lo calcolava gia'
    CHECK_EQ_STR(text(s, "B2"), "=A1000+1");                        // una formula che ora non si legge si conserva
    CHECK(text(s, "C2").size() == 256 && s.cell(R("A2"))->kind == Kind::Formula && !s.cell(R("A2"))->computed);
}
void fileV1() {                                                     // SS-131
    const auto b = sheet::encodeFileV1(v1Cells());
    Sheet s;
    CHECK(sheet::decodeFile(b.data(), b.size(), s));
    checkV1(s);
    sheet::recalculate(s, ec());
    CHECK(val(s, "A2") == 24 && err(s, "B2") == Err::Syntax);
    const auto v2 = sheet::encodeFile(s);
    Sheet again;
    CHECK(sheet::decodeFile(v2.data(), v2.size(), again) && again == s);   // v1 -> v2 senza perdite
}
void sectionV1() {
    std::vector<std::uint8_t> b = sheet::encodeFileV1(v1Cells());
    codec::Writer w{b};
    w.u8(2); w.u16(7); w.u8(1); w.u16(3); w.str("CONTI.pcsheet"); w.u8(0);
    sheet::State t;
    CHECK(sheet::decode(t, 1, b.data(), b.size()) && t.cursor == R("C7") && t.left == 1 && t.top == 3 && t.file == "CONTI.pcsheet" && !t.autoCalc && t.unsaved && !t.synced);
    checkV1(t.sheet);
    CHECK(sheet::decode(t, 2, b.data(), b.size()));                 // le strisce v1 passano dalla stessa funzione
}
void fileCorrupt() {                                                // SS-132
    const sheet::State st = sampleState();
    std::vector<std::uint8_t> b;
    sheet::encode(st, b);
    const auto f = sheet::encodeFile(st.sheet, st.stat);
    const sheet::State keep = sampleState();
    std::size_t rejected = 0;
    for (std::size_t i = 0; i < b.size(); ++i) {
        for (std::uint8_t v : {std::uint8_t(0xFF), std::uint8_t(b[i] ^ 1u)}) {
            auto x = b; x[i] = v;
            sheet::State t = keep;
            bool ok = false;
            CHECK_NOTHROW(ok = sheet::decode(t, 2, x.data(), x.size()));
            if (!ok) { ++rejected; CHECK(t == keep); }              // rifiutato: lo stato di prima resta
        }
        sheet::State t = keep;
        CHECK(!sheet::decode(t, 2, b.data(), i) && t == keep);      // troncato
    }
    CHECK(rejected > 200);
    for (std::size_t i = 0; i < f.size(); ++i) { Sheet s = keep.sheet; CHECK(!sheet::decodeFile(f.data(), i, s) && s == keep.sheet); }
}
void names() {
    Ref r;
    Block b;
    CHECK(sheet::parseRef("$z$999", r) && r.col == 25 && r.row == 999 && sheet::refName(Ref{1, 12}) == "B12");
    CHECK(!sheet::parseRef("A0", r) && !sheet::parseRef("A1000", r) && !sheet::parseRef("AA1", r) && !sheet::parseRef("1A", r) && !sheet::parseRef("A1 ", r));
    CHECK(sheet::parseBlock("b5:a1", b) && sheet::blockName(b) == "A1:B5" && b.cells() == 10 && !sheet::parseBlock("A1:", b) && !sheet::parseBlock("", b));
    CHECK(sheet::blockName(Block{R("C3"), R("C3")}) == "C3");
}
} // namespace

int main() {
    names();
    constants(); constantWithCells(); textOnlyQuoted(); formulas(); noComplex(); blankIsZero(); errorPropagation(); gluedReferences(); cellLimits();
    reference();
    copyRelative(); copyOutside(); cutKeepsReferences(); cutInnerReferences(); pasteOverlap(); pasteRange(); pasteFormat(); fillFormula();
    sequence(); sequenceMove(); sequenceErrors(); sortLine(); sortErrors();
    deleteRows(); deleteColumns(); insertRows(); insertColumns(); insertRange(); referencesInsert(); referencesDelete(); referencesRanges(); clearKinds();
    cellIf(); cellCommands(); cellClosing(); cellRangeContents(); cellCommandsScope();
    recalcSteps(); recalcInterrupted(); autoCalcOff(); circular();
    formatBlock(); conditionValues(); conditionErrorBlank(); conditionExpression(); conditionTests(); conditionRelative(); conditionPriority(); conditionManual(); conditionSteps();
    csvLoad(); csvBadField(); csvTooBig(); csvSave(); storeValues(); storeColors(); recallValues(); statRanges(); colorLink();
    sectionV2(); fileV2(); fileV1(); sectionV1(); fileCorrupt();
    return ::testutil::finish("spreadsheet_test");
}
