// v1.36.0 (solo Pimoroni Pico Plus 2 W): voci trovate rileggendo i capitoli con la guida inglese
// 3.60 (docs/reports/PARITA_v1.36.0.md). Un caso per voce, con l'identificativo della tabella.
// I numeri di confronto vengono da SciPy (o dagli esempi della guida, citati accanto).
#include "app_rig.hpp"
#include "dist_core.hpp"
#include "equation.hpp"
#include "exact.hpp"
#include "exam_mode.hpp"
#include "expression.hpp"
#include "geometry.hpp"
#include "run_matrix.hpp"
#include "plus_services.hpp"
#include "stat_engine.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;
using testrig::Rig;

namespace {
#define T(id, cond) ::testutil::report(static_cast<bool>(cond), id, __FILE__, __LINE__, #cond)
bool near(double a, double b, double rel = 1e-9) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }
void redraw(Rig& r) { r.fw.draw(board::graphics()); board::present(); }
std::size_t colorPixels(Rig& r, std::uint16_t color) {
    redraw(r);
    std::vector<std::uint16_t> px(static_cast<std::size_t>(ui::ScreenW) * ui::ScreenH);
    board::graphics().copyTo(gfx::Rect{0, 0, ui::ScreenW, ui::ScreenH}, px.data(), ui::ScreenW);
    std::size_t n = 0;
    for (std::size_t i = static_cast<std::size_t>(ui::ScreenW) * ui::ContentTop; i < static_cast<std::size_t>(ui::ScreenW) * ui::ContentBottom; ++i) n += px[i] == color;
    return n;
}
double resolve(Workspace& ws, const char* name) { double v = 0; return ws.resolve(name, v) ? v : std::nan(""); }
std::vector<double> listAns(Workspace& ws) { return ws.matrices.listAns.re; }

// ---- moduli di Statistics
int fieldIndex(StatisticsApp* st, const std::string& l) {
    const auto& f = st->form().fields;
    for (std::size_t i = 0; i < f.size(); ++i) if (f[i].label == l) return static_cast<int>(i);
    return -1;
}
bool selectField(Rig& r, StatisticsApp* st, const std::string& l) {
    const int target = fieldIndex(st, l);
    if (target < 0) { ::testutil::report(false, "campo del modulo", __FILE__, __LINE__, l); return false; }
    for (int k = 0; k < 60 && st->form().selected != target; ++k) r.key(pk::Down);
    return true;
}
void setChoice(Rig& r, StatisticsApp* st, const std::string& l, int choice) {
    if (!selectField(r, st, l)) return;
    const int i = fieldIndex(st, l);
    for (int k = 0; k < 60 && st->form().fields[static_cast<std::size_t>(i)].choice != choice; ++k) r.key(pk::Right);
}
std::vector<std::string> choices(StatisticsApp* st, const std::string& l) { const int i = fieldIndex(st, l); return i < 0 ? std::vector<std::string>{} : st->form().fields[static_cast<std::size_t>(i)].choices; }
void setNumber(Rig& r, StatisticsApp* st, const std::string& l, const std::string& text) { if (selectField(r, st, l)) { r.key(pk::Backspace); r.enter(text); } }
double rowValue(StatisticsApp* st, const std::string& l) {
    for (const auto& row : st->results().rows) if (row.first == l) return std::stod(row.second);
    ::testutil::report(false, "riga del risultato", __FILE__, __LINE__, l);
    return std::nan("");
}
StatisticsApp* openStat(Rig& r) { r.closeError(); r.home(); r.type("2"); return r.active<StatisticsApp>(); }
std::string soft(Rig& r, StatisticsApp* st, int i) { const char* const* l = st->softKeyLabels(r.fw.apps().context()); return l[i] ? l[i] : ""; }

// ================================================================ capitolo 6: Statistics
void statistics(Rig& r) {
    Workspace& ws = r.ws();
    const std::vector<double> x = {1.1, 2.3, 2.9, 4.2, 5.5}, y = {2.0, 2.7, 4.4, 5.1, 7.7};
    ws.lists[0] = x; ws.lists[1] = y; ws.lists[2] = {1, 2, 1, 3, 1};
    // C6-04, C6-05: Color Link e Graph Color per tipo
    StatisticsApp* st = openStat(r);
    r.key(pk::F1); r.key(pk::F6);                                              // GRAPH, SET
    T("C6-04 Color Link di Scatter", choices(st, "Color Link") == std::vector<std::string>({"Off", "X&Y", "OnlyX", "OnlyY"}));
    T("C6-05 Graph Color Auto", choices(st, "Graph Color").size() == 8 && choices(st, "Graph Color").back() == "Auto");
    setChoice(r, st, "Color Link", 1);
    T("C6-05 Link", choices(st, "Graph Color") == std::vector<std::string>{"Link"});
    ws.statistics.listColor[0] = 1; ws.statistics.listColor[1] = 1;            // liste rosse tutte e due
    r.key(pk::Esc); r.key(pk::F1); r.key(pk::F1);
    T("C6-04 X&Y, stesso colore", colorPixels(r, statplot::paletteColor(1)) > 20);
    r.key(pk::Esc);
    ws.statistics.listColor[1] = 3;                                            // diverse: nero
    r.key(pk::F1); r.key(pk::F1);
    T("C6-04 X&Y, colori diversi: nero", colorPixels(r, statplot::paletteColor(1)) == 0 && colorPixels(r, statplot::paletteColor(3)) == 0);
    r.key(pk::Esc);
    ws.statistics.graphs[0].colorLink = 3;                                     // OnlyY
    r.key(pk::F1); r.key(pk::F1);
    T("C6-04 OnlyY", colorPixels(r, statplot::paletteColor(3)) > 20);
    r.key(pk::Esc);
    ws.statistics.graphs[0].colorLink = 0;
    ws.statistics.graphs[0].color = stats::kAutoColor;                         // Auto: blu, rosso, verde, magenta, nero
    r.key(pk::F1); r.key(pk::F1);
    T("C6-05 Auto a giro", colorPixels(r, statplot::paletteColor(0)) > 0 && colorPixels(r, statplot::paletteColor(1)) > 0 && colorPixels(r, statplot::paletteColor(3)) > 0 && colorPixels(r, statplot::paletteColor(2)) > 0);
    r.key(pk::Esc);
    ws.statistics.graphs[0].color = 0;
    // R-07: xyLine con il primo punto a frequenza 0: nessuna linea dall'angolo dello schermo
    ws.lists[3] = {0, 1, 0, 0, 1};
    ws.statistics.graphs[0].type = stats::GraphType::XYLine; ws.statistics.graphs[0].freq = 4;
    r.key(pk::F1); r.key(pk::F1);
    redraw(r);
    {
        std::vector<std::uint16_t> px(60 * 30);
        board::graphics().copyTo(gfx::Rect{0, ui::ContentTop, 60, 30}, px.data(), 60);
        T("R-07 nessuna linea dall'angolo", std::count(px.begin(), px.end(), statplot::paletteColor(0)) == 0);
    }
    r.key(pk::Esc);
    ws.statistics.graphs[0].freq = 0;
    // C6-06…C6-09: parti di torta, istogramma, box e barre
    const struct { stats::GraphType type; std::vector<std::string> rows; } parts[] = {
        {stats::GraphType::Pie, {"Pie Area", "Paint Style", "Pie Border"}}, {stats::GraphType::Hist, {"Hist Area", "Paint Style", "Hist Border"}},
        {stats::GraphType::MedBox, {"Outliers", "Box", "Whisker", "Outlier Color", "Box Inside", "Paint Style"}},
        {stats::GraphType::Bar, {"D1 Area", "D1 Border", "D2 Area", "D2 Border", "D3 Area", "D3 Border"}}};
    for (const auto& p : parts) {
        ws.statistics.graphs[0].type = p.type;
        r.key(pk::F1); r.key(pk::F6);
        bool all = fieldIndex(st, "Graph Color") < 0;
        for (const auto& row : p.rows) all = all && fieldIndex(st, row) >= 0;
        T("C6-06 voci dei colori", all);
        r.key(pk::Esc);
    }
    // scorrendo i tipi con ▶ ogni tipo tiene i suoi colori
    ws.statistics.graphs[0].type = stats::GraphType::Scatter;
    r.key(pk::F1); r.key(pk::F6);
    for (int k = 0; k < static_cast<int>(stats::GraphType::Count); ++k) r.key(pk::Right);
    r.key(pk::Esc);
    T("C6-06 colori fermi cambiando tipo", ws.statistics.graphs[0].parts == stats::graphColors(ws.statistics.graphs[0].color));
    ws.statistics.graphs[0].type = stats::GraphType::Hist;
    r.key(pk::F1); r.key(pk::F6);
    setChoice(r, st, "Hist Area", 3); setChoice(r, st, "Paint Style", 0); setChoice(r, st, "Hist Border", stats::kNoBorder);
    r.key(pk::Esc);
    T("C6-07 scelte salvate", ws.statistics.graphs[0].parts.hist == (stats::AreaStyle{3, 0, stats::kNoBorder}));
    r.key(pk::F1); r.key(pk::F1); r.key(pk::Enter); r.key(pk::Enter);
    T("C6-07 istogramma verde senza bordo", colorPixels(r, statplot::paletteColor(3)) > 500 && colorPixels(r, statplot::paletteColor(0)) == 0);
    r.key(pk::Esc);
    // C6-08 Condition ERROR e Dimension ERROR delle barre, 20 dati della torta
    ws.statistics.graphs[0].type = stats::GraphType::Bar; ws.statistics.graphs[0].bar = {1, 0, 2};
    r.key(pk::F1); r.key(pk::F1);
    T("C6-08 Data3 senza Data2", r.error() && r.errorTitle() == "Condition ERROR"); r.closeError();
    ws.lists[4] = {1, 2};
    ws.statistics.graphs[0].bar = {1, 5, 0};
    r.key(pk::F1); r.key(pk::F1);
    T("C6-08 lunghezze diverse", r.error() && r.errorTitle() == "Dimension ERROR"); r.closeError();
    ws.statistics.graphs[0].bar = {1, 0, 0};
    ws.statistics.graphs[1].on = true;                                         // StatGraph2: Scatter
    r.key(pk::F1); r.key(pk::F4); r.key(pk::F6);
    T("C6-08 Bar con un altro tipo", r.error() && r.errorTitle() == "Condition ERROR"); r.closeError();
    ws.statistics.graphs[1].on = false;
    st = openStat(r);
    ws.lists[5].assign(21, 1.0);
    ws.statistics.graphs[0].type = stats::GraphType::Pie; ws.statistics.graphs[0].pieData = 5;
    r.key(pk::F1); r.key(pk::F1);
    T("C6-09 Pie oltre 20 dati", r.error()); r.closeError();
    ws.lists[5].pop_back();
    r.key(pk::F1); r.key(pk::F1);
    T("C6-09 Pie con 20 dati", !r.error() && st->screen() == StatisticsApp::Screen::Graph);
    r.key(pk::Esc);
    // C6-10 Y-CAL (6-26): retta di regressione, SHIFT F5
    ws.statistics.graphs[0] = stats::defaultGraph(0);
    ws.statistics.graphs[0].type = stats::GraphType::Linear;
    r.key(pk::F1); r.key(pk::F1);
    r.key(pk::F7); r.key(pk::F5); r.key(pk::F1);                               // SHIFT, G-SOLVE, Y-CAL
    r.enter("3");
    T("C6-10 Y-CAL", !r.error() && st->ycalValue(3) && near(st->ycalY(), 4.123793103448277));
    r.key(pk::Esc);
    T("C6-10 EXIT toglie i valori", !st->ycalValue(3) && st->screen() == StatisticsApp::Screen::Graph);
    r.key(pk::Esc);
    ws.statistics.graphs[0] = stats::defaultGraph(0);
    r.key(pk::F1); r.key(pk::F1); r.key(pk::F7); r.key(pk::F5); r.key(pk::F1);
    T("C6-10 senza regressione", r.error()); r.closeError(); r.key(pk::Esc);
    // C6-11 grafico di SinReg: Angle diventa Rad (6-20)
    st = openStat(r);
    ws.settings.angle = AngleMode::Degrees; ws.apply();
    ws.lists[6].clear(); ws.lists[7].clear();
    for (int k = 0; k < 12; ++k) { ws.lists[6].push_back(k * 0.5); ws.lists[7].push_back(2 * std::sin(1.3 * k * 0.5 + 0.4) + 1); }
    ws.statistics.graphs[0].type = stats::GraphType::Sin; ws.statistics.graphs[0].xList = 6; ws.statistics.graphs[0].yList = 7;
    r.key(pk::F1); r.key(pk::F1);
    T("C6-11 Sin porta gli angoli a Rad", !r.error() && ws.settings.angle == AngleMode::Radians);
    r.key(pk::Esc);
    ws.statistics.graphs[0] = stats::defaultGraph(0);
    // C6-12 grafico di un test: Z e P, due punti, variabili Z e P (6-34); GphColor (6-34)
    st = openStat(r);
    r.key(pk::F3); r.key(pk::F1); r.key(pk::F1);
    setChoice(r, st, "Data", 1);
    setNumber(r, st, "\xEE\x80\x81", "1"); setNumber(r, st, "n", "2"); setChoice(r, st, "GphColor", 1);
    r.key(pk::F6);
    T("C6-12 DRAW", !r.error() && st->screen() == StatisticsApp::Screen::DistGraph && soft(r, st, 0) == "Z" && soft(r, st, 1) == "P");
    T("C6-13 GphColor", st->distributionGraph().color == 1);
    r.key(pk::F1);
    T("C6-12 Z", near(ws.memory.recall('Z'), std::sqrt(2.0)) && near(st->distributionGraph().markX, std::sqrt(2.0)));
    r.key(pk::Left);
    T("C6-12 due code, due punti", near(st->distributionGraph().markX, -std::sqrt(2.0)));
    r.key(pk::F2);
    T("C6-12 P", near(ws.memory.recall('P'), 0.15729920705028502));
    r.key(pk::Esc); r.key(pk::Esc);
    {   // F a due code: l'altro punto lascia la stessa area (SciPy: f.isf)
        const stats::Outcome o = stats::fTest2S({true, x, {}, 0, 0, 0}, {true, {2.0, 2.7, 4.4, 5.1, 7.7, 8.0}, {}, 0, 0, 0}, 0);
        const auto p = dist::testPoints(o);
        T("C6-12 F, due punti", p.size() == 2 && near(p[0], 0.4685228068285853) && near(p[1], 1.9463094040013706, 1e-8));
    }
    // C6-14 ANOVA: TRACE dell'interazione (A e M), Save Res per colonne (6-43, 6-45)
    st = openStat(r);
    ws.lists[0] = {1, 1, 1, 1, 2, 2, 2, 2}; ws.lists[1] = {1, 1, 2, 2, 1, 1, 2, 2}; ws.lists[2] = {113, 116, 139, 132, 133, 131, 126, 122};
    r.key(pk::F3); r.key(pk::F5);
    setChoice(r, st, "How Many", 1); setChoice(r, st, "Dependent", 2); setChoice(r, st, "Save Res", 11);
    T("C6-14 Save Res fino a List 22", choices(st, "Save Res").size() == 23);
    r.key(pk::F1); r.settle();
    // Esempio di 6-46: p di A, B e AB
    if (r.error()) std::fprintf(stderr, "  %s %s\n", r.errorTitle().c_str(), r.errorDetail().c_str());
    T("C6-14 p(A)", !r.error() && ws.lists[14].size() == 3 && near(ws.lists[14][0], 0.2458019517) && near(ws.lists[14][1], 0.04222398836) && near(ws.lists[14][2], 2.78169946e-3));
    T("C6-14 colonna df", ws.lists[10] == std::vector<double>({1, 1, 1, 4}) && ws.lists[13].size() == 3);
    r.key(pk::F6);
    T("C6-15 interazione", st->screen() == StatisticsApp::Screen::Interaction && soft(r, st, 0) == "TRACE");
    r.key(pk::F1); r.key(pk::Right); r.key(pk::Down);
    T("C6-15 A e M", ws.memory.recall('A') == 2 && near(ws.memory.recall('M'), 124));
    // C6-16 C-Level tra 1 e 100 (6-48)
    T("C6-16 C-Level 95", near(stats::zInt1S({true, x, {}, 0, 0, 0}, 95, 2).rows[0].value, 1.4469549188468371) &&
                          near(stats::zInt1S({true, x, {}, 0, 0, 0}, 0.95, 2).rows[1].value, 4.953045081153164));
    // C6-17 frequenze negative: Out of Domain (6-2)
    try { const std::vector<double> f = {1, -1, 1, 1, 1}; (void)stats::oneVarEx(x, &f, stats::QuartileRule::Std); T("C6-17", false); }
    catch (const MathError& e) { T("C6-17 Out of Domain", std::string(e.what()).rfind("Out of Domain", 0) == 0); }
    // C6-18 ▶MAT del test chi^2 a due vie (6-42)
    st = openStat(r);
    CalcValue m = CalcValue::matrix(2, 3); m.re = {10, 20, 30, 15, 15, 40}; ws.storeMatrix(0, m);
    r.key(pk::F3); r.key(pk::F3); r.key(pk::F2);
    r.key(pk::F1);
    T("C6-18 chi^2", !r.error() && near(rowValue(st, "p"), 0.30304391468510006, 1e-8) && soft(r, st, 0) == "\xE2\x96\xB6MAT");
    r.key(pk::F1);
    T("C6-18 editor delle matrici", st->matrixOpen());
    r.key(pk::Esc);
    T("C6-18 ritorno", !st->matrixOpen() && st->screen() == StatisticsApp::Screen::Results);
    // Sezione 0x0101: la versione 2 solo con le voci nuove; andata e ritorno
    {
        stats::PlusState s;
        std::vector<std::uint8_t> b;
        stats::encode(s, b);
        T("C6-19 versione 1 senza voci nuove", b[0] == 1);
        s.graphs[2].type = stats::GraphType::MedBox; s.graphs[2].parts.whisker = 5; s.graphs[0].color = stats::kAutoColor; s.graphs[1].colorLink = 3;
        b.clear(); stats::encode(s, b);
        stats::PlusState back;
        T("C6-19 versione 2", b[0] == 2 && stats::decode(back, b.data(), b.size()) && back == s);
        for (std::size_t n = 0; n < b.size(); ++n) { stats::PlusState t; if (stats::decode(t, b.data(), n)) { T("C6-19 troncata", false); break; } }
    }
    for (auto& l : ws.lists) l.clear();
    ws.statistics = stats::PlusState{};
}

// ================================================================ 6-31, 6-32, 8-46…8-49: funzioni e comandi TEST in Run-Matrix
void testCommands(Rig& r) {
    Workspace& ws = r.ws();
    const std::vector<double> x = {1.1, 2.3, 2.9, 4.2, 5.5}, y = {2.0, 2.7, 4.4, 5.1, 7.7, 8.0};
    ws.lists[0] = x; ws.lists[1] = y; ws.lists[2] = {1, 2, 1, 3, 1}; ws.lists[3] = {2.0, 2.7, 4.4, 5.1, 7.7};
    auto run = [&](const std::string& e) { return runCalculation(ws, e); };
    auto ok = [&](const char* id, const std::string& e, const std::vector<double>& want, double rel = 1e-9) {
        try {
            run(e);
            const auto got = listAns(ws);
            bool same = got.size() >= want.size();
            for (std::size_t i = 0; i < want.size() && same; ++i) same = std::isnan(want[i]) || near(got[i], want[i], rel);
            ::testutil::report(same, id, __FILE__, __LINE__, e);
        } catch (const std::exception& ex) { ::testutil::report(false, id, __FILE__, __LINE__, e + ": " + ex.what()); }
    };
    auto fails = [&](const char* id, const std::string& e) { try { run(e); ::testutil::report(false, id, __FILE__, __LINE__, e); } catch (const std::exception&) { ::testutil::report(true, id, __FILE__, __LINE__, e); } };
    // Esempio di 6-32
    ok("C8-T1 OneSampleZTest", "OneSampleZTest 0,0,1,1,2", {std::sqrt(2.0), 0.15729920705028502, 1, 2});
    T("C8-T1 quattro valori", listAns(ws).size() == 4 && near(resolve(ws, "stat_res_z"), std::sqrt(2.0)));
    ok("C8-T1 con \xE2\x89\xA0", "OneSampleZTest \"\xE2\x89\xA0\",0,1,1,2", {std::sqrt(2.0), 0.15729920705028502, 1, 2});
    ok("C8-T1 liste e frequenze", "OneSampleZTest \">\",2.5,1.3,List1,List3", {1.8221597822884117, 0.03421537247239915, 3.3375, 1.4272225774959861, 8});
    ok("C8-T2 TwoSampleZTest", "TwoSampleZTest \"<\",1.5,2.1,List1,List2", {-1.6382242567561636, 0.05068746066042298, 3.2, 4.983333333333333});
    T("C8-T2 otto valori", listAns(ws).size() == 8);
    ok("C8-T3 OnePropZTest", "OnePropZTest 1,0.5,60,100", {2.0, 0.022750131948179212, 0.6, 100});
    ok("C8-T4 TwoPropZTest", "TwoPropZTest 0,5,20,9,25", {-0.7920253452165767, 0.428345897981267, 0.25, 0.36, 14.0 / 45, 20, 25});
    ok("C8-T5 OneSampleTTest", "OneSampleTTest 0,0,1,2,9", {1.5, 0.17200329195191122, 1, 2, 9});
    ok("C8-T6 TwoSampleTTest", "TwoSampleTTest 0,List1,List2", {-1.4047608683739117, 0.1945957771113129, 8.746725902645235, 3.2, 4.983333333333333, 1.7029386365926402});
    T("C8-T6 nove valori", listAns(ws).size() == 9);
    ok("C8-T6 Pooled", "TwoSampleTTest 0,List1,List2,{1,1,1,1,1},{1,1,1,1,1,1},1", {-1.354493079163185, 0.20860335096764154, 9, 3.2, 4.983333333333333, 1.7029386365926402, std::nan(""), std::nan(""), 5, 6});
    T("C8-T6 dieci valori", listAns(ws).size() == 10);
    ok("C8-T7 LinRegTTest", "LinRegTTest 0,List1,List4", {7.58808785444607, 0.004748601193809413, 3, 0.28068965517241384, 1.2810344827586209, std::nan(""), 0.974924587625871});
    T("C8-T7 otto valori", listAns(ws).size() == 8);
    ws.lists[4] = {16, 18, 16, 14, 12, 12}; ws.lists[5] = {16, 16, 16, 16, 16, 8};
    ok("C8-T8 ChiGOFTest", "ChiGOFTest List5,List6,5,List7", {3.5, 0.6233876277495822, 5});
    T("C8-T8 CNTRB", ws.lists[6].size() == 6 && near(ws.lists[6][5], 2.0));
    CalcValue m = CalcValue::matrix(2, 3); m.re = {10, 20, 30, 15, 15, 40}; ws.storeMatrix(0, m);
    ok("C8-T9 ChiTest", "ChiTest MatA,MatB", {2.3877551020408165, 0.30304391468510006, 2});
    CalcValue e;
    T("C8-T9 Expected in Mat B", ws.collection(CollectionResolver::Memory::Mat, 1, e) && e.rows == 2 && e.cols == 3 && near(e.re[0], 60.0 * 25 / 130));
    ok("C8-T10 TwoSampleFTest", "TwoSampleFTest 0,List1,List2", {0.4685228068285853, 0.48248236533466166, 3.2, 4.983333333333333});
    T("C8-T10 otto valori", listAns(ws).size() == 8);
    ok("C8-T10 con i valori", "TwoSampleFTest 0,2,10,3,12", {4.0 / 9});
    T("C8-T10 sei valori", listAns(ws).size() == 6);
    ws.lists[7] = {1, 1, 1, 1, 2, 2, 2, 2}; ws.lists[8] = {1, 1, 2, 2, 1, 1, 2, 2}; ws.lists[9] = {113, 116, 139, 132, 133, 131, 126, 122};
    CalcValue ans;
    run("OneWayANOVA List8,List10");
    T("C8-T11 OneWayANOVA in Mat Ans", (ans = ws.matrices.matAns, true) && ans.rows == 2 && ans.cols == 5 && near(ans.re[3], 0.19852941176470587) && near(ans.re[4], 0.671536756523439) && ans.re[8] == 0);
    run("TwoWayANOVA List8,List9,List10");
    T("C8-T12 TwoWayANOVA in Mat Ans", (ans = ws.matrices.matAns, true) && ans.rows == 4 && ans.cols == 5 && near(ans.re[14], 2.78169946e-3) && ans.re[19] == 0);
    fails("C8-T argomenti mancanti", "OneSampleZTest 0,0,1");
    fails("C8-T condizione", "OneSampleZTest 2,0,1,1,2");
    fails("C8-T lista al posto di un numero", "OnePropZTest 0,List1,5,10");
    fails("C8-T senza argomenti", "TwoWayANOVA ");
    // Dai tasti: OPTN, STAT, TEST e nessuna schermata di Graph
    r.home(); r.fw.apps().open(AppId::RunMatrix);
    r.enter("OneSampleZTest 0,0,1,1,2");
    T("C8-T resta in Run-Matrix", !r.error() && r.fw.apps().activeId() == AppId::RunMatrix && !ws.history.empty() && ws.history.back().command);
    // 6-31: StdDev_σ e Variance_σ² (dati di 6-31: 60 70 80 90 con frequenze 3 5 4 1)
    ws.lists[0] = {60, 70, 80, 90}; ws.lists[1] = {3, 5, 4, 1};
    auto num = [&](const char* t) { return evaluateReal(*parseExpression(t), ws.evalContext()); };
    T("C6-20 StdDev", near(num("s_dev(List1,List2)"), std::sqrt(13400.0 / 169 * 13 / 12)));
    T("C6-20 StdDev_\xCF\x83", near(num("s_dev_p(List1,List2)"), std::sqrt(num("stat_var(List1,List2)") * 12 / 13)));
    T("C6-20 Variance_\xCF\x83\xC2\xB2", near(num("stat_var_p(List1,List2)"), 13400.0 / 169));
    T("C6-20 una lista di un dato", num("stat_var_p({5})") == 0);
    for (auto& l : ws.lists) l.clear();
}

// ================================================================ capitolo 2: Run-Matrix (esempi della guida)
void runMatrix(Rig& r) {
    Workspace& ws = r.ws();
    ws.history.clear();
    ws.settings = Settings{};
    // 8-42...8-45: Lower facoltativo, coda come numero, liste, risultati in VARS (valori: SciPy)
    {
        auto one = [&](const char* e) { try { return runCalculation(ws, e).value.real(); } catch (const std::exception&) { return std::nan(""); } };
        T("C8-D1 BinomialCD(Lower,Upper,n,P)", near(one("binomial_cd(2,4,10,0.3)"), 0.7004233215000002));
        T("C8-D1 PoissonCD(Lower,Upper,Î»)", near(one("poisson_cd(1,3,2)"), 0.7217881772619343));
        T("C8-D1 GeoCD(Lower,Upper,P)", near(one("geo_cd(2,5,0.3)"), 0.53193));
        T("C8-D1 HypergeoCD(Lower,Upper,n,M,N)", near(one("hypergeo_cd(1,3,10,20,50)"), 0.36204342293429154));
        T("C8-D1 Lower > Upper: errore", std::isnan(one("binomial_cd(5,4,10,0.3)")));
        T("C8-D2 coda come numero", near(one("invnorm_cd(-1,0.3,1,0)"), -0.5244005127080407) && near(one("invnorm_cd(1,0.3)"), 0.5244005127080407));
        one("invnorm_cd({0.3,0.5})");
        T("C8-D3 InvNormCD con una lista", listAns(ws).size() == 2 && near(listAns(ws)[0], -0.5244005127080407) && listAns(ws)[1] == 0);
        one("norm_cd(-1,2,2,1)");
        T("C8-D4 p, zLow e zUp in VARS", near(resolve(ws, "stat_dist_p"), 0.532807207342556) && resolve(ws, "stat_dist_zlow") == -1 && resolve(ws, "stat_dist_zup") == 0.5);
        one("invt_cd(0.1,5)");
        T("C8-D4 xInv in VARS", near(resolve(ws, "stat_dist_xinv"), 1.4758840488244813));
        ws.history.clear();
    }
    // 2-28: SolveN senza soluzioni e con piu' di dieci
    {
        const RunOutcome ten = runCalculation(ws, "solve_n(sin(x),x,0,3600)"), two = runCalculation(ws, "solve_n(x^2-5x-6)");
        T("C2-11 SolveN: dieci soluzioni, forse altre", ten.moreSolutions && !two.moreSolutions);
        std::string message;
        try { (void)runCalculation(ws, "solve_n(x^2+1)"); } catch (const std::exception& e) { message = e.what(); }
        T("C2-11 SolveN: No Solution", message.rfind("No Solution", 0) == 0);
        ws.history.clear();
    }
    ws.settings.angle = AngleMode::Degrees;
    ws.apply();
    auto shown = [&](const std::string& e) -> std::string {
        try { runCalculation(ws, e); return resultText(ws.history.back(), ws.settings, ws.settings.inputMode == Settings::InputMode::Line); }
        catch (const std::exception& x) { const std::string w = x.what(); return "! " + w.substr(0, w.find(':')); }
    };
    auto is = [&](const char* id, const std::string& e, const std::string& want) { const std::string got = shown(e); ::testutil::report(got == want, id, __FILE__, __LINE__, e + " -> " + got + " invece di " + want); };
    auto complexMode = [&](ComplexMode m) { ws.settings.complex = m; ws.apply(); };
    // 2-37: 2∠30 × 3∠45 = 6∠75 (∠ prima di ×)
    complexMode(ComplexMode::Polar);
    is("C2-01 polare", "2\xE2\x88\xA0" "30*3\xE2\x88\xA0" "45", "6\xE2\x88\xA0" "75");
    is("C2-02 radice principale, r\xE2\x88\xA0\xCE\xB8", "root(3,-8)", "2\xE2\x88\xA0" "60");
    complexMode(ComplexMode::Rectangular);
    is("C2-02 radice principale, a+bi", "root(3,-8)", "1+1.732050808i");
    complexMode(ComplexMode::Real);
    is("C2-02 Real", "root(3,-8)", "-2");
    // 2-35, nota 1: un numero immaginario nel modo Real
    is("C2-03 ln 2i", "ln(2i)", "0.6931471806+1.570796327i");
    is("C2-03 ln 2i + ln(-2)", "ln(2i)+ln(-2)", "! Non-Real ERROR");
    is("C2-03 somma", "(1+2i)+(2+3i)", "3+5i");
    is("C2-03 senza i", "sqrt(-1)", "! Non-Real ERROR");
    is("C2-03 radice reale di un negativo con i altrove", "root(3,-8)+i", "-2+i");
    // 2-22: nPr e nCr tra i due numeri; la priorita' e' quella di 2-3
    is("C2-04 10P4", "10nPr4", "5040");
    is("C2-04 10C4", "10nCr4", "210");
    is("C2-04 con le parentesi", "10nCr(4)", "210");
    is("C2-04 come funzione", "3nCr(10,4)", "630");
    is("C2-04 prima di \xC3\x97", "2*10nCr4/10", "42");
    // 2-16: potenze in fila
    is("C2-05 Math", "2^3^2", "512");
    ws.settings.inputMode = Settings::InputMode::Line; ws.apply();
    is("C2-05 Line", "2^3^2", "64");
    is("C2-05 Line, esponente negativo", "2^-1^2", "1\xE2\x8C\x9F" "4");
    is("C2-05 Line, con le parentesi", "2^(3^2)", "512");
    ws.settings.inputMode = Settings::InputMode::Math; ws.apply();
    // 2-34: l'ultimo termine non sta prima del primo; \xCE\xB1-15: 0^0
    is("C2-06 \xCE\xA3 rovesciata", "sum(k,k,5,1)", "! Argument ERROR");
    is("C2-06 un termine", "sum(k,k,3,3)", "3");
    is("C2-07 0^0", "0^0", "! Math ERROR");
    is("C2-07 0^0 esatto", "(1-1)^(2-2)", "! Math ERROR");
    // \xCE\xB1-15: x\xE2\x88\x9Ay con un indice qualsiasi
    is("C2-08 indice decimale", "root(2.5,3)", "1.551845574");
    is("C2-08 indice negativo", "root(-2,4)", "0.5");
    is("C2-08 indice nullo", "root(0,4)", "! Math ERROR");
    // Altri esempi della guida, gia' giusti (2-1…2-34)
    const struct { const char* e; const char* want; } same[] = {
        {"56*(-12)/(-2.5)", "268.8"}, {"2+3*(4+5", "29"}, {"6/(4*5)", "3/10"}, {"6/2(1+2)", "1"}, {"1/(2+3)sin(30)", "2/5"}, {"sqrt(2)+sqrt(8)", "3\xE2\x88\x9A" "2"},
        {"2*(3-2sqrt(5))", "6-4\xE2\x88\x9A" "5"}, {"35sqrt(2)*3", "148.492424"}, {"23*(5-2sqrt(3))", "35.32566285"}, {"(1+sqrt(2)+sqrt(3))*(1-sqrt(2)-sqrt(3))", "-8.898979486"},
        {"sqrt(3)/11+sqrt(2)/10", "(11\xE2\x88\x9A" "2+10\xE2\x88\x9A" "3)/110"}, {"78pi*2", "156\xCF\x80"}, {"123456pi*9", "3490636.164"}, {"2pi+pi*258/3238", "6.533503684"},
        {"2/2sqrt(2)", "\xE2\x88\x9A" "2/2"}, {"4pi/2pi", "2"}, {"root(7,123)", "1.988647795"}, {"sinh(3.6)", "18.28545536"}, {"acosh(20/15)", "0.7953654612"},
        {"1/2578+1/4572", "6.066202547E-04"}, {"1/2*.5", "0.25"}, {"modexp(5,3,3)", "2"}, {"derivative(x^3+4x^2+x-6,3)", "52"}, {"derivative2(x^3+4x^2+x-6,3)", "26"},
        {"integral(2x^2+3x+4,1,5,1E-4)", "134.6666667"}, {"sum(k^2-3k+5,k,2,6)", "55"}, {"f_min(x^2-4x+9,0,3,6)", "{2,5}"}, {"solve_n(x^2-5x-6)", "{-1,6}"}};
    for (const auto& s : same) is("C2-09 esempi", s.e, s.want);
    ws.history.clear();
}

// ================================================================ capitolo 3: liste
void lists(Rig& r) {
    Workspace& ws = r.ws();
    files::RamFileSystem card(1u << 20);
    board::host::setFileSystem(&card);
    for (auto& l : ws.lists) l.clear();
    StatisticsApp* st = openStat(r);
    // 3-2: {6,7,8} in una cella
    r.type("{6,7,8}"); r.key(pk::Enter);
    T("C3-01 pi\xC3\xB9 valori insieme", !r.error() && ws.lists[0] == std::vector<double>({6, 7, 8}) && st->cursorRow() == 3);
    // 3-5: FORMAT di un dato e di una lista
    r.key(pk::Home); r.key(pk::Down);
    r.key(pk::F7); r.type("5"); r.key(pk::Down); r.key(pk::Enter);             // Red
    T("C3-02 colore di un dato", ws.listDataColor(ws.settings.listFile, 0, 1) == 1 && ws.listDataColor(ws.settings.listFile, 0, 0) != 1);
    r.key(pk::Up); r.key(pk::Up); r.key(pk::Up);
    r.key(pk::F7); r.type("5"); r.key(pk::Down); r.key(pk::Down); r.key(pk::Down); r.key(pk::Enter);   // Green
    T("C3-02 colore della lista", ws.listDataColor(ws.settings.listFile, 0, 0) == 3 && ws.listDataColor(ws.settings.listFile, 0, 1) == 3);
    // 3-5: List n[0] = sottonome
    ws.setListName(0, "YEAR");
    runCalculation(ws, "List 1[0]");
    T("C3-03 List 1[0]", ws.history.back().text == "YEAR");
    // 3-18, 3-19: CSV LOAD LIST dalla cella, FILE al posto di tutto; esempio di 3-19
    const std::string text = "20,20,20\r\n30,30,30\r\n40,40,40\r\n";
    std::string big; for (int i = 0; i < 1000; ++i) big += "1\n";
    (void)card.makeDirs("PICOCALC/CSV");
    (void)files::writeAtomic(card, "PICOCALC/CSV/A.csv", reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    (void)files::writeAtomic(card, "PICOCALC/CSV/B.csv", reinterpret_cast<const std::uint8_t*>(big.data()), big.size());
    for (int i = 0; i < 5; ++i) ws.lists[static_cast<std::size_t>(i)] = {1, 2, 3, 4};
    st = openStat(r);
    r.key(pk::Right);
    r.key(pk::F6); r.key(pk::F6); r.key(pk::F5); r.key(pk::F1); r.key(pk::F1); r.key(pk::Enter);
    const std::vector<double> kept = {1, 2, 3, 4}, merged = {20, 30, 40, 4};
    T("C3-04 LOAD LIST", !r.error() && ws.lists[0] == kept && ws.lists[1] == merged && ws.lists[3] == merged && ws.lists[4] == kept);
    r.key(pk::F2); r.key(pk::Enter);                                           // la barra resta su LIST e FILE
    T("C3-04 LOAD FILE", !r.error() && ws.lists[0] == std::vector<double>({20, 30, 40}) && ws.lists[2].size() == 3 && ws.lists[3].empty() && ws.lists[4].empty());
    r.key(pk::F2); r.key(pk::Down); r.key(pk::Enter);
    T("C3-05 Invalid Data Size", r.error() && r.errorTitle() == "Invalid Data Size" && ws.lists[0].size() == 3);
    r.closeError();
    // un file con una cella vuota in mezzo a una colonna: errore, e le liste restano
    const std::string hole = "1,2\r\n,3\r\n4,5\r\n";
    (void)files::writeAtomic(card, "PICOCALC/CSV/C.csv", reinterpret_cast<const std::uint8_t*>(hole.data()), hole.size());
    ws.statistics.listFormula[1] = "List 1*2";
    r.key(pk::F2); r.key(pk::Down); r.key(pk::Down); r.key(pk::Enter);
    T("C3-04 LOAD FILE rifiutato", r.error() && ws.lists[0] == std::vector<double>({20, 30, 40}) && ws.lists[2].size() == 3 && ws.statistics.listFormula[1] == "List 1*2");
    r.closeError(); ws.statistics.listFormula[1].clear();
    for (auto& l : ws.lists) l.clear();
    ws.listDataColors.clear();
    board::host::setFileSystem(nullptr);
}
// ---- capitolo 14: Geometry (14-45, 14-46, 14-53, 14-54)
void geometry(Rig& r) {
    r.home();
    geo::State& s = r.ws().geometry;
    s = geo::State{};
    r.type("h");
    GeometryApp* g = r.active<GeometryApp>();
    T("C14 Geometry aperto", g != nullptr);
    if (!g) return;
    auto value = [&](geo::MType t, std::vector<geo::Id> ops) { return geo::measure(s, geo::MSpec{t, std::move(ops)}).v[0]; };
    auto screenOf = [&](geo::Id p) {
        double x, y;
        const geo::Object* o = geo::find(s, p);
        geo::toScreen(s.view, 320, 200, o->g.a[0], o->g.a[1], x, y);
        return std::pair<double, double>{x, y};
    };
    // 14-46: la base di un triangolo portata a 120; gli altri lati e la vista cambiano nella stessa misura
    const geo::Id a = geo::addPoint(s, -2, -1), b = geo::addPoint(s, 2, -1), c = geo::addPoint(s, 0, 2);
    const geo::Id tri = geo::addPolygon(s, {a, b, c}, true);
    const geo::Id far = geo::addPoint(s, 3, 3);
    const geo::Id ab = s.objects[3].id, bc = s.objects[4].id;            // i lati nascono dopo i vertici
    const geo::Id on = geo::addPointOn(s, ab, 1, -1);
    const double bc0 = value(geo::MType::Distance, {bc}), area0 = value(geo::MType::Area, {tri});
    const auto far0 = screenOf(far);
    auto writeLength = [&](double x, double y, const char* text) {       // seleziona il lato, EXIT, valore, EXE
        for (int i = 0; i < 400 && std::abs(g->pointerX() - x) > 1e-9; ++i) { const double before = g->pointerX(); r.key(before < x ? pk::Right : pk::Left); if ((before < x) != (g->pointerX() < x)) break; }
        for (int i = 0; i < 400 && std::abs(g->pointerY() - y) > 1e-9; ++i) { const double before = g->pointerY(); r.key(before < y ? pk::Up : pk::Down); if ((before < y) != (g->pointerY() < y)) break; }
        r.key(pk::Enter);
        r.key(pk::Esc);
        r.enter(text);
        r.settle();
        r.key(pk::Esc);
        r.key(pk::Esc);
        r.key(pk::Break);
    };
    writeLength(-1, -1, "120");
    T("C14-01 la base vale 120", near(value(geo::MType::Distance, {ab}), 120));
    T("C14-01 gli altri lati e l'area cambiano nella stessa scala", near(value(geo::MType::Distance, {bc}), 30 * bc0) && near(value(geo::MType::Area, {tri}), 900 * area0));
    T("C14-01 anche gli altri oggetti", near(geo::find(s, far)->g.a[0], 90) && near(geo::find(s, far)->g.a[1], 90) && near(geo::find(s, on)->g.a[0], 30));
    const auto far1 = screenOf(far);
    T("C14-01 sullo schermo non si vede la differenza", std::abs(far1.first - far0.first) < 0.01 && std::abs(far1.second - far0.second) < 0.01);
    // la seconda misura non ridimensiona piu': cambia solo il lato
    writeLength(30, 45, "130");
    T("C14-01 la seconda misura non ridimensiona", near(value(geo::MType::Distance, {ab}), 120, 1e-6) && near(geo::find(s, far)->g.a[0], 90));
    // una funzione scritta non si puo' ridimensionare: si muove solo il segmento
    {
        geo::State t;
        const geo::Id p = geo::addPoint(t, 0, 0), q = geo::addPoint(t, 1, 0);
        const geo::Id seg = geo::addLine(t, geo::Kind::Segment, p, q);
        geo::State u = t;
        T("C14-01 fattore", geo::resizeFirst(t, geo::MSpec{geo::MType::Distance, {seg}}, 7) == 7 && geo::find(t, q)->g.a[0] == 7);
        geo::addFunction(u, "x^2");
        T("C14-01 con una funzione no", geo::resizeFirst(u, geo::MSpec{geo::MType::Distance, {seg}}, 7) == 1 && geo::find(u, q)->g.a[0] == 1);
        // un punto su una bisettrice (direzione unitaria): resta al posto giusto
        geo::State w;
        const geo::Id o = geo::addPoint(w, 0, 0), e = geo::addPoint(w, 4, 0), f = geo::addPoint(w, 0, 3);
        const geo::Id oe = geo::addLine(w, geo::Kind::Segment, o, e), of = geo::addLine(w, geo::Kind::Segment, o, f);
        const auto bis = geo::construct(w, geo::Construct::AngleBisector, {oe, of});
        const geo::Id m = geo::addPointOn(w, bis.at(0), 1.5, 1.5);
        geo::resizeFirst(w, geo::MSpec{geo::MType::Distance, {oe}}, 40);
        T("C14-01 punto su una bisettrice", near(geo::find(w, m)->g.a[0], 15) && near(geo::find(w, m)->g.a[1], 15));
    }
    // 14-45: ** davanti all'area di una figura intrecciata
    {
        geo::State t;
        const geo::Id p = geo::addPoint(t, 0, 0), q = geo::addPoint(t, 2, 2), u = geo::addPoint(t, 2, 0), v = geo::addPoint(t, 0, 2);
        const geo::Id cross = geo::addPolygon(t, {p, q, u, v}, true), plain = geo::addPolygon(t, {p, u, q, v}, true);
        T("C14-02 ** sull'area intrecciata", geo::measureValueText(t, geo::MSpec{geo::MType::Area, {cross}}, 2).rfind("**", 0) == 0);
        T("C14-02 un quadrato non intrecciato no", geo::measureValueText(t, geo::MSpec{geo::MType::Area, {plain}}, 2) == "4");
    }
    // 14-53: somma delle aree di due triangoli colorati
    r.home();
    s = geo::State{};
    const geo::Id t1 = geo::addPolygon(s, {geo::addPoint(s, -3, 0), geo::addPoint(s, -1, 0), geo::addPoint(s, -2, 2)}, true);
    const geo::Id t2 = geo::addPolygon(s, {geo::addPoint(s, 1, 0), geo::addPoint(s, 3, 0), geo::addPoint(s, 2, 3)}, true);
    r.type("h");
    g = r.active<GeometryApp>();
    auto areaCalc = [&] { r.key(pk::F2); r.key(pk::Right); r.type("8"); };
    areaCalc();
    T("C14-03 senza Area Color: errore", r.error());
    r.closeError();
    geo::find(s, t1)->style.area = 1;
    geo::find(s, t2)->style.area = 2;
    areaCalc();
    T("C14-03 si sceglie la figura", g->screenName() == "area-pick" && g->selection() == std::vector<geo::Id>{t1});
    r.key(pk::Right);
    T("C14-03 freccia: l'altra figura", g->selection() == std::vector<geo::Id>{t2});
    r.key(pk::Right);
    r.key(pk::Enter);                                   // @1 nel calcolo
    T("C14-03 EXE: la figura entra nel calcolo", g->screenName() == "form");
    r.type("+");
    r.key(pk::Up);                                       // di nuovo alle figure
    T("C14-03 freccia su: di nuovo alle figure", g->screenName() == "area-pick");
    r.key(pk::Right);
    r.key(pk::Enter);
    r.key(pk::Enter);
    const geo::Object& last = s.objects.back();
    T("C14-03 calcolo posato", !r.error() && g->screenName() == "main" && last.kind == geo::Kind::Expression && last.text == "@1+@2");
    T("C14-03 nomi delle figure e risultato", geo::measureText(s, last) == "\xCE\x94" "ABC+\xCE\x94" "DEF=5");
    T("C14-03 le due aree sono sulle figure", geo::measureText(s, s.objects[s.objects.size() - 3]) == "Area=2" && geo::measureText(s, s.objects[s.objects.size() - 2]) == "Area=3");
    const std::size_t count = s.objects.size();
    areaCalc();
    r.key(pk::Enter);
    r.key(pk::Esc);
    T("C14-03 EXIT annulla", s.objects.size() == count && g->screenName() == "main");
    r.home();
}

// ---------------------------------------------------------------- appendice β: i quattro esami
void examRequest(Rig& r, Context::ExamRequest q, exam::Type t = exam::Type::IB) {
    auto& c = r.fw.apps().context();
    r.closeError(); r.home();
    c.examType = t; c.examRequest = q;
    r.settle();
}
void examOut(Rig& r) { examRequest(r, Context::ExamRequest::Exit); r.key(pk::Esc); r.closeError(); r.home(); }
std::string lastText(Rig& r) { return r.ws().history.empty() ? std::string() : resultText(r.ws().history.back(), r.ws().settings); }
std::string runLine(Rig& r, const char* text) { r.closeError(); r.home(); r.fw.apps().open(AppId::RunMatrix); r.key(pk::Break); r.enter(text); r.settle(); return r.error() ? r.errorTitle() + ": " + r.errorDetail() : lastText(r); }
void exams(Rig& r) {
    using exam::Press; using exam::Step; using exam::Type;
    // β-2: gli altri tre tipi chiedono anche la conferma dell'avviso
    T("CB-01 passi IB", exam::enterStep(Step::Message, Press::Two, Type::IB) == Step::Started);
    T("CB-01 passi UK, NL, Texas", exam::enterStep(Step::Message, Press::Two, Type::UK) == Step::Attention && exam::enterStep(Step::Attention, Press::F1, Type::UK) == Step::Started && exam::enterStep(Step::Attention, Press::F6, Type::UK) == Step::Guide && exam::enterStep(Step::Attention, Press::Two, Type::UK) == Step::Attention);
    r.ws().system = sys::State{};
    r.ws().settings.inputMode = Settings::InputMode::Line;
    T("CB-01 salvataggio", r.fw.saveNow());
    struct Row { Type type; bool vectors, threeD, inequalities; const char* root; const char* input; };
    for (const Row& w : {Row{Type::IB, false, false, true, "2\xE2\x88\x9A" "2", "Math"}, Row{Type::UK, true, true, true, "2\xE2\x88\x9A" "2", "Math"},
                         Row{Type::NL, false, false, true, "2.828427125", "M/M"}, Row{Type::Texas, false, false, false, "2\xE2\x88\x9A" "2", "Math"}}) {
        const std::string name = std::string("CB-02 ") + exam::typeName(w.type) + ": ";
        // dalla schermata di Link, con i tasti
        r.closeError(); r.home(); r.fw.apps().open(AppId::Link);
        r.key(pk::F3); r.key(pk::F2);
        r.key(static_cast<std::uint8_t>(w.type == Type::IB ? pk::F1 : w.type == Type::UK ? pk::F2 : w.type == Type::NL ? pk::F3 : pk::F4));
        r.key(pk::F1); r.type("2");
        if (w.type != Type::IB) r.key(pk::F1);
        r.key(pk::Esc); r.settle();
        T((name + "in esame").c_str(), exam::active() && exam::type() == w.type && r.ws().system.examType == static_cast<std::uint8_t>(w.type));
        T((name + "colore della cornice").c_str(), colorPixels(r, exam::frameColor(w.type)) > 1000);
        T((name + "Input/Output").c_str(), r.ws().settings.inputMode == (w.type == Type::NL ? Settings::InputMode::Math : Settings::InputMode::Line));
        r.ws().settings.inputMode = Settings::InputMode::Math;
        T((name + "barra di stato").c_str(), std::string(r.fw.apps().context().status("").input) == w.input);
        T((name + "3D Graph").c_str(), exam::allowed(AppId::Graph3D) == w.threeD && !exam::allowed(AppId::Geometry) && !exam::allowed(AppId::PicturePlot) && !exam::allowed(AppId::Python) && exam::allowed(AppId::Distribution));
        T((name + "vettori").c_str(), exam::blockedCommand("DotP(Vct A,Vct B)").empty() == w.vectors && !exam::blockedCommand("1:2").empty() && !exam::blockedCommand("1\xE2\x97\xA2" "2").empty());
        T((name + "radici").c_str(), runLine(r, "sqrt(8)") == w.root);
        T((name + "frazioni").c_str(), runLine(r, "1/3+1/4") == "7/12");
        const std::string ineq = runLine(r, "Graph Y>x");
        T((name + "comando di disequazione").c_str(), (ineq.find("Examination") != std::string::npos) != w.inequalities);
        T((name + "Graph Y=").c_str(), runLine(r, "Graph Y=x").find("Examination") == std::string::npos);
        // Graph: TYPE, Y>
        r.closeError(); r.home(); r.fw.apps().open(AppId::Graph);
        r.key(pk::F3);
        for (int k = 0; k < 5; ++k) r.key(pk::Down);
        r.key(pk::Enter);
        T((name + "Graph TYPE Y>").c_str(), isInequality(r.ws().graph.settings.funcType) == w.inequalities && r.error() != w.inequalities);
        r.closeError();
        // riavvio: resta lo stesso esame
        exam::setActive(false);
        { Rig again; T((name + "dopo un riavvio").c_str(), exam::active() && exam::type() == w.type); examOut(again); T((name + "uscita").c_str(), !exam::active() && again.ws().system.examType == 0 && again.ws().settings.inputMode == Settings::InputMode::Line); }
        r.ws().system = sys::State{}; r.ws().settings.inputMode = Settings::InputMode::Line;
        T((name + "stato di prima").c_str(), r.fw.saveNow());
    }
    // POLY nell'esame NL: niente radici nemmeno li'
    r.ws().settings.inputMode = Settings::InputMode::Math;
    exam::setActive(true, exam::Type::NL);
    exact::Value two; (void)exact::sqrt(exact::Value::fromInteger(8), two);
    T("CB-03 NL: niente forma esatta con radici", !exact::fitsNatural(two, false) && !exact::fitsRelaxed(two));
    exam::setActive(false);
    T("CB-03 fuori dall'esame si'", exact::fitsNatural(two, false) && exact::fitsRelaxed(two));
    // un esame alla volta: per un altro tipo prima si esce (β-3)
    examRequest(r, Context::ExamRequest::Enter, Type::UK);
    r.fw.apps().open(AppId::Link); r.key(pk::F3); r.key(pk::F2); r.key(pk::F1);
    T("CB-04 altro tipo rifiutato", r.error() && exam::type() == Type::UK);
    r.closeError();
    examOut(r);
    examRequest(r, Context::ExamRequest::Enter);
    // luce: si abbassa e non si spegne (β-1)
    board::host::advance(40'000); (void)r.fw.step();
    T("CB-05 luce al minimo dopo 30 secondi", board::host::hardware().lcd > 0 && board::host::hardware().lcd < 40);
    examOut(r);
}
} // namespace

int main() {
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    Rig r;
    statistics(r);
    testCommands(r);
    runMatrix(r);
    lists(r);
    geometry(r);
    exams(r);
    return testutil::finish("parity_v1360_test");
}
