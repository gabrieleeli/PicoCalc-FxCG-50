// v1.32.0: Distribution alla parita' dai tasti, con il firmware vero (app_rig, solo
// Pimoroni Pico Plus 2 W): un caso per ogni voce DS con test «I» della tabella di
// docs/reports/ANALISI_FONTI_v1.32.0.md §4 e per le estensioni EX-01...EX-07. Gli esempi
// della guida si fanno con gli stessi tasti della guida. Il nucleo e' in distribution_test.
#include "app_rig.hpp"
#include "distribution.hpp"
#include "eactivity.hpp"
#include "exam_mode.hpp"
#include "file_store.hpp"
#include "graph_view.hpp"
#include "pict.hpp"
#include "test_util.hpp"
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>

using namespace fx;
using namespace fx::app;
using dmode::Family;
using dmode::Region;
namespace pk = fx::pckey;

namespace {
using Rig = testrig::Rig;
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, AC = pk::Break, SHIFT = pk::F7, OPTN = pk::F8, SETUP = pk::F10;
#define LE "\xE2\x89\xA4"
#define GE "\xE2\x89\xA5"
DistributionApp::Probe P(Rig& r) { auto* a = r.active<DistributionApp>(); return a ? a->probe(r.fw.apps().context()) : DistributionApp::Probe{}; }
std::string screen(Rig& r) { return P(r).screen; }
dmode::Set& set(Rig& r, Family f) { return r.ws().distribution.set(f); }
void shift(Rig& r, std::uint8_t key) { r.key(SHIFT); r.key(key); }
void key(Rig& r, std::uint8_t k) { r.key(k); r.settle(); }
bool errorHas(Rig& r, const char* text) {
    const bool ok = r.error() && (r.errorTitle() + ": " + r.errorDetail()).find(text) != std::string::npos;
    if (!ok) std::fprintf(stderr, "  errore: [%s] [%s], atteso [%s]\n", r.errorTitle().c_str(), r.errorDetail().c_str(), text);
    return ok;
}
bool same(const std::string& a, const std::string& b) { if (a != b) std::fprintf(stderr, "  [%s] atteso [%s]\n", a.c_str(), b.c_str()); return a == b; }
bool fkeys(Rig& r, std::initializer_list<const char*> want) {
    const auto p = P(r);
    int i = 0; bool ok = true;
    for (const char* w : want) ok = ok && p.fkeys[static_cast<std::size_t>(i++)] == w;
    if (!ok) std::fprintf(stderr, "  F1-F6: [%s] [%s] [%s] [%s] [%s] [%s] (%s)\n", p.fkeys[0].c_str(), p.fkeys[1].c_str(), p.fkeys[2].c_str(), p.fkeys[3].c_str(), p.fkeys[4].c_str(), p.fkeys[5].c_str(), p.screen.c_str());
    return ok;
}
int pixels(std::uint16_t color, gfx::Rect a = {0, ui::ContentTop, 320, 282}) {
    const gfx::Canvas& c = board::graphics();
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y) for (int x = a.x; x < a.x + a.w; ++x) n += c.getPixel(x, y) == color ? 1 : 0;
    return n;
}
const gfx::Rect kPlot{0, ui::ContentTop + dmode::kHeaderRows, 320, 282 - dmode::kHeaderRows};
std::uint16_t ink(std::uint8_t graphColor) { return graphview::lineColor(graphColor); }
// Stato pulito, schermata di scelta aperta.
void fresh(Rig& r) {
    if (exam::active()) { r.fw.apps().context().examRequest = Context::ExamRequest::Exit; r.settle(); }
    r.closeError();
    r.home();
    dmode::reset(r.ws().distribution);
    r.ws().graph.settings = GraphSettings{};
    r.type("o");
    r.settle();
    CHECK(r.fw.apps().activeId() == AppId::Distribution && screen(r) == "select");
}
void open(Rig& r, Family f) { r.ws().distribution.row = static_cast<std::uint8_t>(dmode::rowOf(f)); r.key(EXE); CHECK(screen(r) == "input"); }
// Scelta, valori e Execute: grafico mostrato.
void graph(Rig& r, Family f, Region region, double x, double lo, double hi, std::array<double, 3> par) {
    fresh(r);
    dmode::Set& s = set(r, f);
    s.region = region; s.x = x; s.lower = lo; s.upper = hi; s.par = par;
    open(r, f);
    key(r, EXE);
    CHECK(screen(r) == "graph" && !r.error());
}
void binomial(Rig& r) { graph(r, Family::Binomial, Region::Left, 2, 0, 0, {5, 0.5, 0}); }
void normal(Rig& r) { graph(r, Family::Normal, Region::Left, 36, 0, 0, {2, 35, 0}); }

// ---------------------------------------------------------------- scelta
void selectScreen(Rig& r) {
    fresh(r);
    const auto p = P(r);
    CHECK(p.lines == std::vector<std::string>({"Binomial", "Normal", "Poisson", "Geometric", "Hypergeometric", "Student-t", "\xCF\x87\xC2\xB2", "F"}) && p.row == 0);
    CHECK(fkeys(r, {"", "", "", "", "", "PD/CD"}));
}
void selectIcons(Rig& r) {
    fresh(r);
    // Ogni riga ha la sua icona a destra, tutte diverse.
    std::set<std::vector<std::uint16_t>> seen;
    for (int i = 0; i < 8; ++i) {
        std::vector<std::uint16_t> px;
        const int y0 = ui::ContentTop + 22 + i * 32 + 4;
        for (int y = y0; y < y0 + 24; ++y) for (int x = ui::ScreenW - 58; x < ui::ScreenW - 12; ++x) px.push_back(board::graphics().getPixel(x, y));
        CHECK(std::count(px.begin(), px.end(), ink(0)) > 100);
        seen.insert(px);
    }
    CHECK(seen.size() >= 7);
}
void selectOpen(Rig& r) {
    fresh(r);
    r.key(pk::Down);
    CHECK(P(r).row == 1);
    r.key(pk::Up); r.key(pk::Up);
    CHECK(P(r).row == 7);                                                    // circolare
    r.key(EXE);
    CHECK(screen(r) == "input" && P(r).lines[2] == "n:df\t1");
}
void exitChain(Rig& r) {
    normal(r);
    key(r, pk::Right); r.type("0.8"); key(r, EXE);
    r.key(EXIT);
    CHECK(screen(r) == "input" && P(r).lines[1] == "x\t36.68324247");         // i valori cambiati sul grafico (DS-56)
    r.key(EXIT);
    CHECK(screen(r) == "select" && P(r).row == 1);
    r.key(EXIT);
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}

// ---------------------------------------------------------------- parametri
void inputRows(Rig& r) {
    fresh(r);
    r.key(EXE);
    CHECK(P(r).lines == std::vector<std::string>({"Tail\t(X" LE ")", "x\t0", "Numtrial\t1", "p\t0", "Execute"}));    // 18-2
    r.key(pk::F2);
    CHECK(P(r).lines == std::vector<std::string>({"Tail\t(" LE "X" LE ")", "Lower\t0", "Upper\t0", "Numtrial\t1", "p\t0", "Execute"}));
    r.key(EXIT);
    open(r, Family::Poisson);
    CHECK(P(r).lines[2] == "\xCE\xBB\t1");
}
void tailKeys(Rig& r) {
    fresh(r);
    r.key(EXE);
    CHECK(fkeys(r, {"X" LE, LE "X" LE, "X" GE, "X=", "", "DETAIL"}));
    r.key(pk::F3); CHECK(set(r, Family::Binomial).region == Region::Right);
    r.key(pk::F4); CHECK(set(r, Family::Binomial).region == Region::Point && P(r).lines[0] == "Tail\t(X=)");
    r.key(pk::F1); CHECK(set(r, Family::Binomial).region == Region::Left);
    // le icone nei tasti, una diversa dall'altra
    r.settle();
    CHECK(pixels(gfx::rgb888To565(120, 190, 255), {0, 300, 53, 20}) > 0 && pixels(gfx::rgb888To565(120, 190, 255), {160, 300, 53, 20}) > 0);
    r.key(EXIT);
    open(r, Family::Normal);
    CHECK(fkeys(r, {"X" LE, LE "X" LE, "X" GE, "", "", "DETAIL"}));             // X= solo per le discrete
    r.key(pk::F4);
    CHECK(set(r, Family::Normal).region == Region::Left);
}
void inputEdit(Rig& r) {
    fresh(r);
    r.key(EXE); r.key(pk::Down);
    r.type("2+1");
    CHECK(P(r).boxText == "2+1" && set(r, Family::Binomial).x == 0);
    r.key(EXIT);                                                             // annulla
    CHECK(P(r).boxText.empty() && set(r, Family::Binomial).x == 0);
    r.enter("2+1");
    CHECK(set(r, Family::Binomial).x == 3);
    r.key(pk::Up); r.key(pk::Right);                                          // modifica del valore scritto
    CHECK(P(r).boxText == "3");
    r.type("0"); r.key(EXE);
    CHECK(set(r, Family::Binomial).x == 30);
    r.type("1+"); r.key(EXE);
    CHECK(r.error());
    r.closeError();
    CHECK(screen(r) == "input" && P(r).boxText == "1+");                      // l'errore lascia la riga in modifica
    r.key(EXIT);
}
void exeMovesDown(Rig& r) {
    // 18-7: F1 ↓ 36 EXE 2 EXE 35 EXE F1(EXE)
    fresh(r);
    r.key(pk::Down); r.key(EXE);
    r.key(pk::F1); r.key(pk::Down);
    r.enter("36"); CHECK(P(r).row == 2);
    r.enter("2"); CHECK(P(r).row == 3);
    r.enter("35"); CHECK(P(r).row == 4 && fkeys(r, {"EXE", "", "", "", "", "DETAIL"}));
    key(r, pk::F1);
    CHECK(screen(r) == "graph" && same(P(r).formula, "P(X" LE "36)=0.6914") && same(P(r).parameters, "\xCF\x83=2 \xCE\xBC=35"));   // X5
    r.type("37.5"); key(r, EXE);
    CHECK(same(P(r).formula, "P(X" LE "37.5)=0.8943"));                       // X6
    CHECK(std::abs(r.ws().memory.answer() - 0.8943502263331446) < 1e-15);     // EX-07
}
void execute(Rig& r) {
    // 18-2: Binomial, x 2, Numtrial 5, p 0.5 (X1), poi x = 4 (X2)
    fresh(r);
    r.key(EXE); r.key(pk::F1); r.key(pk::Down);
    r.enter("2"); r.enter("5"); r.enter("0.5");
    CHECK(P(r).row == 4);
    key(r, pk::F1);
    CHECK(screen(r) == "graph" && same(P(r).formula, "P(X" LE "2)=0.5") && same(P(r).parameters, "Numtrial=5 p=0.5"));
    r.type("4"); key(r, EXE);
    CHECK(same(P(r).formula, "P(X" LE "4)=0.9687"));
}
void exeAnywhere(Rig& r) {
    fresh(r);
    set(r, Family::Poisson).par[0] = 5; set(r, Family::Poisson).x = 3;
    open(r, Family::Poisson);
    for (int row = 0; row < 3; ++row) {
        for (int i = 0; i < row; ++i) r.key(pk::Down);
        CHECK(P(r).row == row);
        key(r, EXE);
        CHECK(screen(r) == "graph");
        r.key(EXIT);
    }
}
void detail(Rig& r) {
    fresh(r);
    r.key(EXE);
    r.key(pk::F6);
    auto p = P(r);
    CHECK(p.screen == "detail" && p.lines.size() == 3 && p.lines[1].rfind("Numtrial:", 0) == 0);
    r.key(EXIT);
    CHECK(screen(r) == "input");
    r.key(pk::F2); r.key(pk::Down); r.key(pk::F6);                            // da ogni riga, secondo il Tail
    CHECK(P(r).lines.size() == 4 && P(r).lines[0].rfind("Lower:", 0) == 0);
    r.key(EXIT);
}
void retained(Rig& r) {
    fresh(r);
    r.key(EXE); r.key(pk::Down); r.enter("3"); r.enter("9"); r.enter("0.25"); r.key(EXIT);
    open(r, Family::Geometric);
    CHECK(P(r).lines[1] == "x\t0" && P(r).lines[2] == "p\t0.5");
    r.key(pk::Down); r.enter("7"); r.enter("0.75"); r.key(EXIT);
    open(r, Family::Binomial);
    CHECK(P(r).lines[1] == "x\t3" && P(r).lines[3] == "p\t0.25");
}
void invalidStays(Rig& r) {
    fresh(r);
    open(r, Family::Normal);
    set(r, Family::Normal).par[0] = -1;
    key(r, EXE);
    CHECK(errorHas(r, "\xCF\x83>0"));
    r.closeError();
    CHECK(screen(r) == "input" && set(r, Family::Normal).par[0] == -1);
    // DS-59 sul grafico: Lower > Upper, i valori di prima restano
    graph(r, Family::Normal, Region::Central, 0, -1, 1, {1, 0, 0});
    r.type("5"); key(r, EXE);
    CHECK(errorHas(r, "Lower<=Upper"));
    r.closeError();
    CHECK(screen(r) == "graph" && same(P(r).formula, "P(-1" LE "X" LE "1)=0.6826") && set(r, Family::Normal).lower == -1);
    // un p fuori dominio nell'inversa
    r.key(pk::Left); r.type("1.5"); key(r, EXE);
    CHECK(errorHas(r, "0<p<1"));
    r.closeError();
    CHECK(same(P(r).formula, "P(-1" LE "X" LE "1)=0.6826"));
}

// ---------------------------------------------------------------- grafico
void graphHint(Rig& r) { binomial(r); CHECK(P(r).status == "[OPTN][F1]:Edit/View"); }
void formula(Rig& r) {
    binomial(r);
    CHECK(same(P(r).formula, "P(X" LE "2)=0.5"));
    graph(r, Family::Poisson, Region::Central, 0, 3, 5, {5, 0, 0});            // X8
    CHECK(same(P(r).formula, "P(3" LE "X" LE "5)=0.4913") && same(P(r).parameters, "\xCE\xBB=5"));
    graph(r, Family::Geometric, Region::Central, 0, 1, 3, {0.5, 0, 0});        // X9
    CHECK(same(P(r).formula, "P(1" LE "X" LE "3)=0.875"));
    graph(r, Family::Hypergeometric, Region::Point, 1, 0, 0, {5, 10, 20});     // X10
    CHECK(same(P(r).formula, "P(X=1)=0.1354") && same(P(r).parameters, "n=5 M=10 N=20"));
    graph(r, Family::T, Region::Central, 0, 0, 1, {1, 0, 0});                  // X11
    CHECK(same(P(r).formula, "P(0" LE "X" LE "1)=0.25"));
    graph(r, Family::Chi, Region::Central, 0, 1, 3, {1, 0, 0});                // X12
    CHECK(same(P(r).formula, "P(1" LE "X" LE "3)=0.234") && same(P(r).parameters, "df=1"));
    graph(r, Family::F, Region::Central, 0, 1, 3, {1, 2, 0});                  // X13
    CHECK(same(P(r).formula, "P(1" LE "X" LE "3)=0.1972") && same(P(r).parameters, "n:df=1 d:df=2"));
    graph(r, Family::Normal, Region::Right, 10, 0, 0, {1, 0, 0});
    CHECK(same(P(r).formula, "P(X" GE "10)=7E-24"));
}
void bars(Rig& r) {
    graph(r, Family::Binomial, Region::Left, 5, 0, 0, {12, 0.5, 0});           // X3
    CHECK(same(P(r).formula, "P(X" LE "5)=0.3872") && P(r).bars == 13 && P(r).filled == 6 && P(r).columns == 0);
    const int left = pixels(ink(0), kPlot);
    CHECK(left > 200);
    r.key(OPTN); key(r, pk::F5);                                              // X= : una barra sola
    CHECK(P(r).filled == 1 && P(r).bars == 13);
    // i pixel pieni stanno come le probabilita': 0.1933 su 0.3872 (gli assi ridisegnati sopra ne tolgono pochi)
    CHECK_NEAR(double(pixels(ink(0), kPlot)) / left, 0.193359375 / 0.38720703125, 0.04);
}
void area(Rig& r) {
    normal(r);
    CHECK(P(r).columns == 320 && P(r).bars == 0);
    const int narrow = pixels(ink(0), kPlot);
    r.type("40"); key(r, EXE);
    CHECK(pixels(ink(0), kPlot) > narrow + 500);                              // l'area cresce con x
}
void highlight(Rig& r) {
    graph(r, Family::Normal, Region::Central, 0, -1, 1, {1, 0, 0});
    CHECK(P(r).focus == 0);                                                   // Lower
    r.key(pk::Right); CHECK(P(r).focus == 1);
    r.key(pk::Right); CHECK(P(r).focus == 2);
    r.key(pk::Right); CHECK(P(r).focus == 0);
    r.key(pk::Left); CHECK(P(r).focus == 2);
    binomial(r);
    r.key(pk::Left); CHECK(P(r).focus == 1);                                  // x e p: ◀ e ▶ portano a p (18-8)
    r.key(pk::Left); CHECK(P(r).focus == 0);
}
void enterValue(Rig& r) {
    binomial(r);
    r.type("4");
    CHECK(P(r).box == "edit" && P(r).boxText == "4");
    key(r, EXIT);
    CHECK(P(r).box.empty() && same(P(r).formula, "P(X" LE "2)=0.5") && set(r, Family::Binomial).x == 2);
    r.type("4"); key(r, EXE);
    CHECK(P(r).box.empty() && same(P(r).formula, "P(X" LE "4)=0.9687") && set(r, Family::Binomial).x == 4);
}
void optnEdit(Rig& r) {
    graph(r, Family::Normal, Region::Left, 1.23456789, 0, 0, {1, 0, 0});
    r.key(OPTN);
    CHECK(fkeys(r, {"EDIT", "X" LE, LE "X" LE, "X" GE, "", "\xE2\x96\xB6"}));
    r.key(pk::F1);
    CHECK(P(r).box == "edit" && P(r).boxText == "1.23456789");                 // il valore intero
    r.key(EXIT);
    r.key(OPTN); r.key(EXIT);
    CHECK(screen(r) == "graph" && fkeys(r, {"LIMIT", "", "", "", "TABLE", "G\xE2\x87\x94T"}));
}
void inverseOnGraph(Rig& r) {
    // 18-8: dopo 37.5, ▶ o ◀, 0.8 EXE (X7)
    normal(r);
    r.type("37.5"); key(r, EXE);
    r.key(pk::Right); r.type("0.8"); key(r, EXE);
    CHECK(same(P(r).formula, "P(X" LE "36.683)=0.8") && std::abs(P(r).x - 36.68324246714583) < 1e-12);
    CHECK(std::abs(r.ws().memory.answer() - 36.68324246714583) < 1e-12);
    binomial(r);                                                             // D-7: il p vero di x
    r.key(pk::Right); r.type("0.8"); key(r, EXE);
    CHECK(same(P(r).formula, "P(X" LE "3)=0.8125"));
    graph(r, Family::Normal, Region::Central, 0, 0, 1, {2, 35, 0});
    r.key(pk::Left); r.type("0.95"); key(r, EXE);
    CHECK(same(P(r).formula, "P(31.08" LE "X" LE "38.919)=0.95") && std::abs(P(r).lower + P(r).upper - 70) < 1e-12);
}
void optnView(Rig& r) {
    graph(r, Family::Binomial, Region::Point, 5, 0, 0, {12, 0.5, 0});          // X4
    CHECK(same(P(r).formula, "P(X=5)=0.1933"));
    r.key(pk::Right);
    r.type("3");
    CHECK(P(r).box.empty());                                                 // le cifre non aprono la modifica
    r.key(OPTN);
    CHECK(P(r).fkeys[0] == "VIEW");
    r.key(pk::F1);
    CHECK(P(r).box == "view" && P(r).boxText == "0.193359375");
    r.type("9");
    CHECK(P(r).boxText == "0.193359375");
    r.key(EXIT);
    r.key(pk::Left); r.key(OPTN);
    CHECK(P(r).box.empty() && P(r).fkeys[0] == "EDIT");                       // su x si modifica
    r.key(EXIT);
    graph(r, Family::T, Region::Central, 0, 0, 1, {1, 0, 0});                  // ≤X≤ fuori dalla Normale
    r.key(pk::Left); r.key(OPTN);
    CHECK(P(r).fkeys[0] == "VIEW");
}
void tailOnGraph(Rig& r) {
    binomial(r);
    r.key(OPTN); CHECK(P(r).fkeys[4] == "X=");
    key(r, pk::F4);
    CHECK(same(P(r).formula, "P(X" GE "2)=0.8125") && set(r, Family::Binomial).region == Region::Right && P(r).focus == 0);
    r.key(OPTN); key(r, pk::F5); CHECK(same(P(r).formula, "P(X=2)=0.3125"));
    set(r, Family::Binomial).upper = 4;
    r.key(OPTN); key(r, pk::F2); CHECK(same(P(r).formula, "P(X" LE "2)=0.5"));
    normal(r);
    r.key(OPTN); key(r, pk::F5);
    CHECK(set(r, Family::Normal).region == Region::Left);                     // X= non c'e' per le continue
}
void gToT(Rig& r) {
    fresh(r);
    r.key(EXE);
    shift(r, pk::F6);
    CHECK(screen(r) == "input");                                             // nessun grafico ancora
    binomial(r);
    shift(r, pk::F6); CHECK(screen(r) == "input");
    shift(r, pk::F6); CHECK(screen(r) == "graph" && same(P(r).formula, "P(X" LE "2)=0.5"));
    r.key(pk::F6); CHECK(screen(r) == "input");
    r.key(pk::Down); r.enter("1");
    shift(r, pk::F6); CHECK(screen(r) == "input");                            // i valori sono cambiati: il grafico vecchio non si mostra
}
void vWindow(Rig& r) {
    normal(r);
    const ViewWindow graphView = r.ws().view;
    shift(r, pk::F3);
    const auto p = P(r);
    CHECK(p.screen == "window" && p.lines[0] == "Xmin=26.2" && p.lines[1] == "max=43.8" && p.lines[2] == "scale=2");
    r.type("5"); r.key(pk::Down);
    CHECK(P(r).lines == p.lines);                                            // sola lettura
    r.key(EXIT);
    CHECK(screen(r) == "graph" && r.ws().view == graphView);                  // la V-Window di Graph non si tocca
}
void graphLimitsUi(Rig& r) {
    fresh(r);
    set(r, Family::Binomial).par = {100000, 0.5, 0};
    open(r, Family::Binomial);
    key(r, EXE);
    CHECK(errorHas(r, "Numtrial < 100000"));
    r.closeError();
    CHECK(screen(r) == "input");
    binomial(r);                                                             // anche cambiando un parametro dal grafico
    r.key(pk::Down); r.type("100000"); key(r, EXE);
    CHECK(errorHas(r, "Numtrial < 100000"));
    r.closeError();
    CHECK(same(P(r).parameters, "Numtrial=5 p=0.5"));
}
// ---------------------------------------------------------------- colore, SET UP, immagini
void format(Rig& r) {
    fresh(r);
    r.key(SHIFT); r.type("5");
    auto p = P(r);
    CHECK(p.lines == std::vector<std::string>({"Black", "Blue", "Red", "Magenta", "Green", "Cyan", "Yellow", "White  (non attivo)"}));
    r.key(pk::Down); r.key(EXE);                                              // da Blue a Red (X14)
    CHECK(set(r, Family::Binomial).color == 1 && set(r, Family::Normal).color == 0);
    r.settle();
    CHECK(pixels(ink(1)) > 4000);                                            // riga evidenziata e icona
    r.key(EXE);
    r.settle();
    CHECK(pixels(ink(1), {0, ui::ContentTop, 320, 22}) > 20);                 // titolo
    r.key(SHIFT); r.type("55");                                              // cifra: Green, dalla schermata dei parametri
    CHECK(set(r, Family::Binomial).color == 2);
    binomial(r);
    r.key(SHIFT); r.type("54"); r.settle();                                   // dal grafico: Magenta
    CHECK(set(r, Family::Binomial).color == 3 && pixels(ink(3), kPlot) > 100 && pixels(ink(0), kPlot) == 0);
    r.key(SHIFT); r.type("5");
    for (int i = 0; i < 4; ++i) r.key(pk::Down);                              // White non e' attivo
    r.key(EXE);
    CHECK(set(r, Family::Binomial).color == 3);
    r.type("7"); key(r, EXIT);                                               // ora le cifre aprono di nuovo la finestra
}
void setup(Rig& r) {
    fresh(r);
    r.key(SETUP);
    CHECK(P(r).screen == "setup" && P(r).lines == std::vector<std::string>({"Angle=Rad", "Grid=Line", "Axes=Scale", "Label=On", "Background=None", "Display=Norm1"}));
    r.key(pk::Down); r.key(pk::Right);
    CHECK(r.ws().distribution.grid == GridMode::On);
    r.key(pk::Right); r.key(pk::Down); r.key(pk::Right); r.key(pk::Right); r.key(pk::Down); r.key(pk::Right);
    r.key(EXIT);
    CHECK(screen(r) == "select" && r.ws().distribution.grid == GridMode::Off && r.ws().distribution.axes == AxesMode::Off && !r.ws().distribution.label);
    CHECK(r.ws().graph.settings.grid == GridMode::Off && r.ws().graph.settings.axes == AxesMode::On);       // quelli di Graph restano
    binomial(r);                                                             // (stato pulito) con griglia e assi
    const int lines = pixels(ui::theme::Faint, kPlot);
    CHECK(lines > 500);
    r.key(SETUP);
    CHECK(screen(r) == "setup");
    r.key(pk::Down); r.key(pk::Left); key(r, EXIT);                           // Grid Off
    CHECK(screen(r) == "graph" && pixels(ui::theme::Faint, kPlot) < 50);
}
// Un'immagine di prova: righe di un colore, con una sua V-Window.
void savePicture(const std::string& path, std::uint16_t color, double xmax) {
    std::vector<std::uint16_t> px(320 * 282, 0xFFFF);
    for (int y = 100; y < 110; ++y) for (int x = 0; x < 320; ++x) px[static_cast<std::size_t>(y * 320 + x)] = color;
    pict::Image img;
    CHECK(pict::encode(px.data(), 320, 320, 282, img));
    img.view.xmin = -1; img.view.xmax = xmax; img.view.ymin = -0.2; img.view.ymax = 1;
    const auto bytes = pict::serialize(img);
    (void)board::host::ramCard().makeDirs(path.substr(0, path.rfind('/')));
    CHECK(files::writeAtomic(board::host::ramCard(), path, bytes.data(), bytes.size()) == files::Status::Ok);
}
pict::Image readPicture(const std::string& path) {
    std::vector<std::uint8_t> d;
    pict::Image img;
    if (files::readAll(board::host::ramCard(), path, d, 2000000) == files::Status::Ok) (void)pict::parse(d.data(), d.size(), img);
    return img;
}
constexpr std::uint16_t kGreen = gfx::rgb888To565(0, 200, 0);
const std::string kPict = "PICOCALC/PICT/";
void toBackground(Rig& r) { r.key(SETUP); for (int i = 0; i < 4; ++i) r.key(pk::Down); CHECK(P(r).row == 4 && fkeys(r, {"None", "PICT n", "OPEN", "", "", "OK"})); }
void background(Rig& r) {
    savePicture(kPict + "PICT03.pcpict", kGreen, 9);
    savePicture(kPict + "SCUOLA/AULA.pcpict", kGreen, 7);
    binomial(r);
    const ViewWindow before = P(r).window;
    toBackground(r);
    r.key(pk::F2); r.enter("5");
    CHECK(errorHas(r, "No File"));                                           // Pict 5 non c'e'
    r.closeError();
    r.key(pk::F2); r.enter("3");
    r.key(pk::F6);                                                           // V-Window dello sfondo: No
    CHECK(r.ws().graph.settings.background == 3 && P(r).lines[4] == "Background=PICT 3" && !r.ws().distribution.bgWindow);
    key(r, EXIT);
    CHECK(P(r).background && pixels(kGreen, kPlot) > 2000 && P(r).window == before);
    toBackground(r);
    r.key(pk::F3);                                                           // OPEN: cartella SCUOLA, AULA
    CHECK(P(r).picture == "Background" && P(r).lines[0] == "[SCUOLA]");
    r.key(EXE); r.key(EXE);
    CHECK(r.ws().graph.settings.backgroundFile == kPict + "SCUOLA/AULA.pcpict");
    r.key(pk::F1);                                                           // Yes: la sua V-Window
    CHECK(r.ws().distribution.bgWindow);
    key(r, EXIT);
    CHECK(P(r).window.xmax == 7 && same(P(r).formula, "P(X" LE "2)=0.5"));
    toBackground(r);
    r.key(pk::F1); key(r, EXIT);
    CHECK(!P(r).background && P(r).window == before && pixels(kGreen, kPlot) == 0);
}
void picture(Rig& r) {
    binomial(r);
    r.key(OPTN); r.key(pk::F6);
    CHECK(fkeys(r, {"PICTURE", "FadeI/O", "BGV-WIN", "", "", "\xE2\x96\xB6"}));
    r.key(pk::F1);
    CHECK(P(r).lines.size() == 4 && P(r).picture == "PICTURE");
    r.key(EXE); r.enter("7"); r.settle();                                     // STORE in Pict 7
    const pict::Image img = readPicture(kPict + "PICT07.pcpict");
    CHECK(img.width == 320 && img.height == 282 && img.layered() && img.view == P(r).window);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F1); r.key(pk::Down); r.key(EXE);     // STORE SAVE·AS nella radice
    r.key(pk::F1); r.enter("CAMPANA"); r.settle();
    CHECK(readPicture(kPict + "CAMPANA.pcpict").width == 320);
    // RECALL: dietro al grafico, un'altra immagine e' visibile e si toglie con SHIFT F4
    savePicture(kPict + "PICT08.pcpict", kGreen, 5);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F1); r.key(pk::Down); r.key(pk::Down); r.key(EXE); r.enter("8"); r.settle();
    CHECK(pixels(kGreen, kPlot) > 2000);
    shift(r, pk::F4); r.settle();
    CHECK(pixels(kGreen, kPlot) == 0);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F1); r.key(pk::Up); r.key(EXE);        // RECALL OPEN
    CHECK(P(r).picture == "RECALL" && P(r).lines.size() >= 3);
    r.key(EXIT);
    CHECK(screen(r) == "graph" && P(r).picture.empty());
}
void fade(Rig& r) {
    savePicture(kPict + "PICT03.pcpict", kGreen, 9);
    binomial(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2);
    CHECK(errorHas(r, "nessuna immagine di sfondo"));
    r.closeError();
    r.ws().graph.settings.background = 3;
    r.key(pk::Down); r.type("5"); key(r, EXE);
    CHECK(pixels(kGreen, kPlot) > 2000);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2);
    CHECK(P(r).picture == "Fade I/O");
    r.key(pk::Right); r.key(pk::Right);
    CHECK(r.ws().graph.settings.fade == 10);
    r.type("50"); r.key(EXE); r.settle();
    CHECK(r.ws().graph.settings.fade == 50 && pixels(kGreen, kPlot) == 0);
    r.key(EXIT); r.settle();
    CHECK(readPicture(kPict + "PICT03.pcpict").fade == 50);                    // resta nel file (5-12)
}
void bgvWin(Rig& r) {
    savePicture(kPict + "PICT03.pcpict", kGreen, 9);
    binomial(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F3);
    CHECK(errorHas(r, "nessuna immagine di sfondo"));
    r.closeError();
    r.ws().graph.settings.background = 3;
    r.key(pk::Down); r.type("5"); key(r, EXE);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F3); r.key(EXE);                      // SAVE
    r.key(pk::F6);                                                           // No
    CHECK(readPicture(kPict + "PICT03.pcpict").view.xmax == 9);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F3); r.key(EXE); r.key(pk::F1); r.settle();
    CHECK(readPicture(kPict + "PICT03.pcpict").view == P(r).window);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F3); r.key(pk::Down); r.key(EXE); r.key(pk::F1);     // SAVE·AS
    r.key(pk::F1); r.enter("NUOVO"); r.settle();
    CHECK(readPicture(kPict + "NUOVO.pcpict").view == P(r).window && r.ws().graph.settings.backgroundFile == kPict + "NUOVO.pcpict");
    r.ws().graph.settings = GraphSettings{};
}
// ---------------------------------------------------------------- integrazioni
void examination(Rig& r) {
    r.closeError(); r.home();
    r.fw.apps().context().examRequest = Context::ExamRequest::Enter;
    r.settle();
    CHECK(exam::active());
    r.type("o"); r.settle();
    CHECK(screen(r) == "select");
    r.key(EXE); r.key(pk::Down); r.enter("2"); r.enter("5"); r.enter("0.5"); key(r, EXE);
    CHECK(screen(r) == "graph" && same(P(r).formula, "P(X" LE "2)=0.5"));
    r.key(OPTN); r.key(pk::F6); r.key(pk::F1); r.key(EXE);
    CHECK(errorHas(r, "Examination"));                                       // PICTURE usa l'archivio
    r.closeError();
    r.home();
    r.fw.apps().context().examRequest = Context::ExamRequest::Exit;
    r.settle();
    CHECK(!exam::active());
}
void capture(Rig& r) {
    for (const char* f : {"PICOCALC/CAPT/CAPT05.pcpict", "PICOCALC/CAPT/CAPT05.bmp"}) (void)board::host::ramCard().remove(f);
    binomial(r);
    r.key(SHIFT); r.type("7");
    r.enter("5"); r.settle();
    files::Entry e;
    CHECK(board::host::ramCard().stat("PICOCALC/CAPT/CAPT05.pcpict", e) == files::Status::Ok || board::host::ramCard().stat("PICOCALC/CAPT/CAPT05.bmp", e) == files::Status::Ok);
    r.closeError();
}
void persist(std::unique_ptr<Rig>& r) {
    normal(*r);
    r->type("37.5"); key(*r, EXE);
    r->key(SHIFT); r->type("53");
    r->home();
    for (int i = 0; i < 400; ++i) { board::host::advance(100); if (r->fw.step()) r->fw.draw(board::graphics()); }
    r.reset(); r = std::make_unique<Rig>();
    const dmode::Set& s = set(*r, Family::Normal);
    CHECK(s.x == 37.5 && s.par[1] == 35 && s.color == 1 && r->ws().distribution.row == 1);
    r->type("o"); r->settle();
    CHECK(screen(*r) == "select" && P(*r).row == 1);
}
void acStops(Rig& r) {
    // Tabella da 999 righe: la tastiera resta pronta, AC torna al grafico.
    normal(r);
    r.key(pk::F5);
    r.key(pk::F1); r.enter("0"); r.enter("998"); r.enter("1");
    r.key(pk::F6);
    CHECK(screen(r) == "table" && P(r).computing && P(r).lines.size() < 999);
    r.key(pk::Down);
    CHECK(P(r).row == 1 && screen(r) == "table");                             // si scorre mentre si calcola
    r.key(AC);
    CHECK(screen(r) == "graph" && !P(r).computing && !r.error());
    // Le 24 funzioni in lista: Break
    std::vector<double> areas(999, 0.3);
    r.ws().setList(0, areas);
    r.ws().distribution.kind = 5; r.ws().distribution.listData = true;
    r.key(EXIT); r.key(EXIT); r.key(pk::F6); r.key(EXE); r.key(pk::F1);
    CHECK(screen(r) == "running");
    r.key(AC);
    CHECK(errorHas(r, "Break"));
    r.closeError();
    CHECK(screen(r) == "form");
}
void supersede(Rig& r) {
    // Una modifica annulla il calcolo superato: resta solo l'ultimo, i valori insieme.
    normal(r);
    r.type("3");                                                             // anteprima di x = 3 iniziata
    r.type("6"); r.type(".5");
    r.settle();
    CHECK(same(P(r).formula, "P(X" LE "36.5)=0.7733") && set(r, Family::Normal).x == 36);
    r.key(EXE);
    r.type("9");                                                             // subito un altro valore
    r.settle();
    r.key(EXIT); r.settle();
    const auto p = P(r);
    CHECK(std::abs(p.p - dmode::probability(Family::Normal, [&] { dmode::Set s = set(r, Family::Normal); s.x = p.x; return s; }())) < 1e-15);
}
// ---------------------------------------------------------------- estensioni
// EX-02: formula e grafico seguono la scrittura; EXIT rimette tutto.
void livePreview(Rig& r) {
    normal(r);
    const int area36 = pixels(ink(0), kPlot);
    r.type("4"); r.type("0"); r.settle();
    CHECK(P(r).preview && P(r).box == "edit" && same(P(r).formula, "P(X" LE "40)=0.9937") && set(r, Family::Normal).x == 36);
    r.type("*"); r.settle();                                                  // espressione incompleta: resta l'ultima buona
    CHECK(!r.error() && same(P(r).formula, "P(X" LE "40)=0.9937"));
    key(r, EXIT);
    CHECK(same(P(r).formula, "P(X" LE "36)=0.6914") && pixels(ink(0), kPlot) == area36);
    r.key(pk::Right); r.type("0.9"); r.settle();                               // anche l'inversa
    CHECK(same(P(r).formula, "P(X" LE "37.563)=0.9"));
    key(r, EXIT);
    CHECK(P(r).x == 36);
}
// EX-03: ↓ porta ai parametri.
void editParameters(Rig& r) {
    normal(r);
    r.key(pk::Down); CHECK(P(r).focus == 10);
    r.key(pk::Right); CHECK(P(r).focus == 11);
    r.type("36"); key(r, EXE);
    CHECK(same(P(r).parameters, "\xCF\x83=2 \xCE\xBC=36") && same(P(r).formula, "P(X" LE "36)=0.5") && set(r, Family::Normal).par[1] == 36);
    r.key(pk::Left); r.key(OPTN); r.key(pk::F1);
    CHECK(P(r).boxText == "2");
    r.key(EXIT); r.key(pk::Up);
    CHECK(P(r).focus == 0);
}
// EX-04: limiti con il cursore.
void limitCursor(Rig& r) {
    graph(r, Family::Binomial, Region::Central, 0, 1, 3, {5, 0.5, 0});
    r.key(pk::F1);
    CHECK(P(r).limit && fkeys(r, {"", "", "", "", "", "OK"}));
    key(r, pk::Right);
    CHECK(P(r).lower == 2 && same(P(r).formula, "P(2" LE "X" LE "3)=0.625") && set(r, Family::Binomial).lower == 1);
    key(r, pk::Right); key(r, pk::Right);
    CHECK(P(r).lower == 3);                                                  // Lower non supera Upper
    key(r, pk::Down); key(r, pk::Right); key(r, pk::Right); key(r, pk::Right);
    CHECK(P(r).upper == 5 && same(P(r).formula, "P(3" LE "X" LE "5)=0.5"));      // ne' il supporto
    key(r, EXE);
    CHECK(!P(r).limit && set(r, Family::Binomial).lower == 3 && set(r, Family::Binomial).upper == 5);
    r.key(pk::F1); key(r, pk::Left); key(r, EXIT);
    CHECK(P(r).upper == 5 && set(r, Family::Binomial).upper == 5);             // EXIT annulla
    // Continua: un pixel per volta, valori leggibili, p sempre quello del limite mostrato
    normal(r);
    r.key(pk::F1);
    for (int i = 0; i < 40; ++i) {
        r.key(i % 3 == 2 ? pk::Left : pk::Right);
        const auto p = P(r);
        dmode::Set s = set(r, Family::Normal); s.x = p.x;
        CHECK(std::abs(p.p - dmode::probability(Family::Normal, s)) < 1e-15);
    }
    r.settle();
    CHECK(P(r).x > 36 && std::abs(P(r).x / 0.05 - std::round(P(r).x / 0.05)) < 1e-6);
    key(r, EXE);
    CHECK(set(r, Family::Normal).x == P(r).x);
    // Tenendo premuto il disegno segue e finisce sull'ultimo valore
    r.key(pk::F1);
    for (int i = 0; i < 30; ++i) r.fw.rawKey(testrig::press(pk::Right));
    r.settle();
    const auto p = P(r);
    dmode::Set s = set(r, Family::Normal); s.x = p.x;
    CHECK(p.x > set(r, Family::Normal).x && std::abs(p.p - dmode::probability(Family::Normal, s)) < 1e-15);
    key(r, EXIT);
}
// EX-05: tabella con scorrimento, SET e STORE.
void valueTable(Rig& r) {
    binomial(r);
    key(r, pk::F5);
    auto p = P(r);
    CHECK(p.screen == "table" && p.lines.size() == 6 && same(p.lines[2], "2|0.3125|0.5|0.8125"));
    r.key(pk::Up); CHECK(P(r).row == 5);
    r.key(pk::Right); r.key(pk::Right); CHECK(P(r).column == 2);
    r.key(pk::F2);
    CHECK(P(r).lines == std::vector<std::string>({"x", "P(X=x)", "P(X" LE "x)", "P(X" GE "x)", "Tutte (4 liste)"}));
    r.key(EXE); r.enter("4");
    CHECK(r.ws().lists[3].size() == 6 && std::abs(r.ws().lists[3][2] - 0.5) < 1e-15);
    r.key(pk::F2); r.key(pk::Up); r.key(pk::Up); r.key(pk::Up); r.key(EXE); r.enter("23");
    CHECK(r.ws().lists[22].size() == 6 && r.ws().lists[25].size() == 6 && r.ws().lists[22][5] == 5);
    r.key(pk::F2); r.key(pk::Up); r.key(pk::Up); r.key(pk::Up); r.key(EXE); r.enter("24");
    CHECK(errorHas(r, "quattro liste"));
    r.closeError();
    r.key(pk::F1);
    CHECK(screen(r) == "tableset");
    r.enter("1"); r.enter("3"); r.enter("0.5"); r.key(pk::F6);
    CHECK(errorHas(r, "interi"));
    r.closeError();
    r.key(pk::Up); r.key(pk::Up); r.key(pk::Down); r.key(pk::Down); r.enter("2"); key(r, pk::F6);
    CHECK(P(r).lines.size() == 2 && P(r).lines[1].rfind("3|", 0) == 0);
    r.key(pk::F6);
    CHECK(screen(r) == "graph");
    graph(r, Family::Chi, Region::Left, 1, 0, 0, {4, 0, 0});
    key(r, pk::F5);
    CHECK(P(r).lines.size() > 10 && P(r).lines[0].rfind("0|0|0|1", 0) == 0);
}
// EX-06: striscia di eActivity: apertura, modifica, ritorno, salvataggio.
void strip(Rig& r) {
    fresh(r);
    r.home();
    auto& ctx = r.fw.apps().context();
    CHECK(eact::stripAvailable(eact::StripKind::Distribution) && std::string(eact::stripInfo(eact::StripKind::Distribution).name) == "Distribution");
    CHECK(static_cast<int>(eact::StripKind::Distribution) == 24);              // in coda: i documenti vecchi non cambiano
    // I valori del menu principale, diversi da quelli della striscia: devono restare.
    set(r, Family::Binomial).x = 7; set(r, Family::Normal).par[1] = 35; r.ws().distribution.row = 6;
    const dmode::State menu = r.ws().distribution;
    // Dai tasti: documento nuovo, STRIP › Distribution, titolo, apertura.
    auto& ram = board::host::ramCard();
    (void)ram.makeDirs("PICOCALC/EACT");
    r.type("3");
    r.key(pk::F2); r.enter("DISTR"); r.settle();
    auto* ea = r.active<EActivityApp>();
    CHECK(ea && ea->documentOpen());
    r.key(pk::F2);
    for (int k = 0; k < static_cast<int>(eact::StripKind::Distribution); ++k) r.key(pk::Down);
    r.key(EXE); r.key(EXE); r.settle();
    if (!r.active<DistributionApp>()) { r.key(EXE); r.settle(); }
    CHECK(ctx.inStrip(AppId::Distribution) && screen(r) == "select" && r.ws().distribution == dmode::State{});
    if (screen(r) != "select") return;
    r.key(EXE); r.key(pk::Down); r.enter("2"); r.enter("5"); r.enter("0.5"); key(r, EXE);
    CHECK(screen(r) == "graph" && same(P(r).formula, "P(X" LE "2)=0.5"));
    r.home();                                                                 // MENU: torna al documento
    CHECK(r.active<EActivityApp>() != nullptr && !r.error() && r.ws().distribution == menu);
    key(r, EXE);                                                              // riaperta sul grafico lasciato
    CHECK(ctx.inStrip(AppId::Distribution) && screen(r) == "graph" && same(P(r).formula, "P(X" LE "2)=0.5"));
    r.type("4"); key(r, EXE);                                                 // modifica
    CHECK(same(P(r).formula, "P(X" LE "4)=0.9687"));
    r.home();
    CHECK(r.active<EActivityApp>() != nullptr && r.ws().distribution == menu);
    r.key(pk::F1); r.key(pk::F1); r.settle();                                 // FILE > SAVE
    CHECK(!r.error() && [&] { std::vector<std::uint8_t> d; return files::readAll(ram, "PICOCALC/EACT/DISTR.pceact", d, 200000) == files::Status::Ok && d.size() > 400; }());
    r.key(EXIT); r.settle();                                                  // elenco dei file
    CHECK(r.active<EActivityApp>() != nullptr && !r.active<EActivityApp>()->documentOpen());
    dmode::reset(r.ws().distribution);
    r.key(EXE); r.settle();                                                   // dal file sulla microSD
    CHECK(r.active<EActivityApp>() && r.active<EActivityApp>()->documentOpen());
    for (int k = 0; k < 4 && !r.active<DistributionApp>(); ++k) { r.key(EXE); r.settle(); if (!r.active<DistributionApp>()) r.key(pk::Down); }
    CHECK(ctx.inStrip(AppId::Distribution) && screen(r) == "graph" && same(P(r).formula, "P(X" LE "4)=0.9687") && set(r, Family::Binomial).par[0] == 5);
    r.home();
    CHECK(r.ws().distribution == dmode::State{});
    r.key(EXIT); r.settle(); r.closeError(); r.home();
}
// EX-01: le 24 funzioni, con L.List, WARNING e z:Low/z:Up (ST-04, ST-05, ST-06).
void functions(Rig& r) {
    fresh(r);
    r.key(pk::F6);
    CHECK(screen(r) == "functions" && P(r).lines.size() == 24 && P(r).row == 1);
    r.key(EXE);
    CHECK(screen(r) == "form");
    key(r, pk::F1);                                                           // Normal C.D iniziale
    CHECK(screen(r) == "results" && std::abs(r.ws().memory.answer() - 0.6826894921370859) < 1e-15);
    key(r, pk::F6); CHECK(screen(r) == "curve");
    r.key(EXIT); r.key(EXIT); r.key(EXIT); r.key(EXIT);
    CHECK(screen(r) == "select");
    r.ws().setList(0, {0, 1, 2}); r.ws().setList(1, {1, 3, 5});
    dmode::State& s = r.ws().distribution;
    s.kind = 13; s.listData = true; s.params[13] = {0, 0, 5, 0.5}; s.saveRes = 3;
    r.key(pk::F6); r.key(EXE);
    CHECK(P(r).lines[1] == "L.List=0" && P(r).lines[2] == "U.List=List 2");
    key(r, pk::F1);
    CHECK(screen(r) == "results" && r.ws().lists[2].size() == 3 && std::abs(r.ws().lists[2][1] - 0.8125) < 1e-15);
    r.key(EXIT);
    r.key(pk::Down); r.key(pk::Right);                                         // L.List = List 1
    CHECK(P(r).lines[1] == "L.List=List 1" && !s.lowerZero);
    key(r, pk::F1);
    CHECK(std::abs(r.ws().lists[2][1] - 0.78125) < 1e-15);                      // P(1 <= X <= 3)
    r.key(EXIT); r.key(EXIT); r.key(EXIT);
    s.kind = 14; s.listData = false; s.params[14] = {1, 3, 0.02}; s.saveRes = 0;   // 6-60: WARNING!
    r.key(pk::F6); r.key(EXE);
    key(r, pk::F1);
    CHECK(P(r).warning && P(r).lines[0] == "xInv=3");
    r.key(EXIT);
    CHECK(!P(r).warning && screen(r) == "results");
    r.key(EXIT); r.key(EXIT); r.key(EXIT);
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    r->home();
    selectScreen(*r); selectIcons(*r); selectOpen(*r); exitChain(*r);
    inputRows(*r); tailKeys(*r); inputEdit(*r); exeMovesDown(*r); execute(*r); exeAnywhere(*r); detail(*r); retained(*r); invalidStays(*r);
    graphHint(*r); formula(*r); bars(*r); area(*r); highlight(*r); enterValue(*r); optnEdit(*r); inverseOnGraph(*r); optnView(*r); tailOnGraph(*r);
    gToT(*r); vWindow(*r); graphLimitsUi(*r); format(*r); setup(*r); background(*r); picture(*r); fade(*r); bgvWin(*r);
    examination(*r); capture(*r); persist(r); acStops(*r); supersede(*r);
    livePreview(*r); editParameters(*r); limitCursor(*r); valueTable(*r); strip(*r); functions(*r);
    return testutil::finish("distribution_flow_test");
}
