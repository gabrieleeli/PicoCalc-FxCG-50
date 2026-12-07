// v1.28.0: Financial alla parita' dai tasti, con il firmware vero (app_rig, solo
// Pimoroni Pico Plus 2 W): voci FN del controller e delle integrazioni di
// docs/reports/ANALISI_FONTI_v1.28.0.md §4 (menu a due schermate, SET UP, nove
// pagine con il risultato, REPEAT, AMORTZN/COMPND, LIST e ▶LIST, «Input a
// Date», FP › I%, TABLE, MEMO con le date delle cedole, GRAPH con TRACE,
// FORMAT, etichette e sfondo, OPTN › FINANCE, VARS › FINANCE e CATALOG di
// Run-Matrix, libreria fx di Program, striscia di eActivity, voce FINANCE di
// MEMORY, errori). Un caso per voce; il nucleo e' in financial_test.
#include "app_rig.hpp"
#include "calc_library.hpp"
#include "eactivity.hpp"
#include "file_store.hpp"
#include "financial.hpp"
#include "graph_view.hpp"
#include "pict.hpp"
#include "program.hpp"
#include "test_util.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace fx;
using namespace fx::app;
using fin::Page;
namespace pk = fx::pckey;

namespace {
using Rig = testrig::Rig;
FinancialApp::Probe probe(Rig& r) {
    FinancialApp* a = r.active<FinancialApp>();
    return a ? a->probe(r.fw.apps().context()) : FinancialApp::Probe{};
}
std::string screen(Rig& r) { return probe(r).screen; }
void shift(Rig& r, std::uint8_t key) { r.key(pk::F7); r.key(key); }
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
bool line(Rig& r, std::size_t i, const std::string& want) {
    const auto p = probe(r);
    const bool ok = i < p.lines.size() && p.lines[i] == want;
    if (!ok) std::fprintf(stderr, "  riga %zu: [%s] attesa [%s]\n", i, i < p.lines.size() ? p.lines[i].c_str() : "-", want.c_str());
    return ok;
}
bool has(const std::string& s, const char* part) {
    const bool ok = s.find(part) != std::string::npos;
    if (!ok) std::fprintf(stderr, "  [%s] senza [%s]\n", s.c_str(), part);
    return ok;
}
int darkIn(int x0, int y0, int w, int h) {
    const gfx::Canvas& c = board::graphics();
    int n = 0;
    for (int y = y0; y < y0 + h; ++y)
        for (int x = x0; x < x0 + w; ++x) n += c.getPixel(x, y) != 0xFFFF ? 1 : 0;
    return n;
}
const std::string Arrow = "\xE2\x96\xB6", Next = "\xE2\x96\xB6", Sigma = "\xCE\xA3";
// Stato pulito: Financial e SET UP iniziali, variabili TVM iniziali, menu aperto.
void fresh(Rig& r) {
    r.closeError();
    r.home();
    fin::reset(r.ws().financial);
    ModeVariables& m = r.ws().modeVars;
    m.tvmN = m.tvmI = m.tvmPV = m.tvmPMT = m.tvmFV = 0; m.tvmPY = m.tvmCY = 12;
    r.ws().graph.settings = GraphSettings{};
    r.type("c");
    CHECK(r.fw.apps().activeId() == AppId::Financial && screen(r) == "menu");
}
// Pagina dal menu (F-tasti della schermata 1 o 2).
void page(Rig& r, Page p) {
    const int k = static_cast<int>(p);
    const int want = k >= static_cast<int>(Page::Cost) ? 1 : 0;
    if (probe(r).menuScreen != want) r.key(pk::F6);
    if (want) r.key(static_cast<std::uint8_t>(pk::F1 + (k - static_cast<int>(Page::Cost))));
    else r.key(static_cast<std::uint8_t>(pk::F1 + (k - 1)));
    CHECK(screen(r) == "input" && r.ws().financial.page == p);
}

// FN-01: Financial(1/2) con le cinque righe e SIMPLE COMPND CASH AMORTZN CONVERT ▶.
void menuPage1(Rig& r) {
    fresh(r);
    CHECK(fkeys(r, {"SIMPLE", "COMPND", "CASH", "AMORTZN", "CONVERT", Next.c_str()}) && probe(r).menuScreen == 0);
}
// FN-02: F6 ▷ porta alla seconda schermata (COST DAYS DEPREC BOND) e ritorna.
void menuPage2(Rig& r) {
    fresh(r);
    r.key(pk::F6);
    CHECK(fkeys(r, {"COST", "DAYS", "DEPREC", "BOND", "", Next.c_str()}) && probe(r).menuScreen == 1);
    r.key(pk::F6);
    CHECK(probe(r).menuScreen == 0);
}
// FN-03: cifre, ↑/↓ con EXE, EXIT esce; OPTN FILE.
void menuKeys(Rig& r) {
    fresh(r);
    r.type("2");
    CHECK(screen(r) == "input" && r.ws().financial.page == Page::Compound);
    r.key(pk::Esc);
    CHECK(screen(r) == "menu");
    for (int i = 0; i < 6; ++i) r.key(pk::Down);                            // riga 7: Days (seconda schermata)
    r.key(pk::Enter);
    CHECK(r.ws().financial.page == Page::Days);
    r.key(pk::Esc);
    r.key(pk::F8);
    CHECK(!r.error());
    r.key(pk::Esc);
    r.key(pk::Esc);
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}
// FN-04…FN-07: SET UP con i valori iniziali del manuale e le scelte.
void setupOpen(Rig& r) { r.key(pk::F10); CHECK(screen(r) == "setup"); }
void setupPayment(Rig& r) {
    fresh(r);
    setupOpen(r);
    CHECK(has(probe(r).fields[0], "Payment=END"));
    r.key(pk::Left); r.key(pk::F6);
    CHECK(r.ws().financial.set.begin && screen(r) == "menu");
}
void setupDateMode(Rig& r) {
    fresh(r);
    setupOpen(r);
    CHECK(has(probe(r).fields[1], "Date Mode=365"));
    r.key(pk::Down); r.key(pk::Right); r.key(pk::Esc);
    CHECK(r.ws().financial.set.days360);
}
void setupPeriods(Rig& r) {
    fresh(r);
    setupOpen(r);
    CHECK(has(probe(r).fields[2], "Periods/YR.=Annual"));
    r.key(pk::Down); r.key(pk::Down); r.key(pk::Right); r.key(pk::F6);
    CHECK(r.ws().financial.set.semi);
}
void setupGraphColor(Rig& r) {
    fresh(r);
    setupOpen(r);
    CHECK(has(probe(r).fields[3], "Graph Color=Blue"));
    for (int i = 0; i < 3; ++i) r.key(pk::Down);
    r.key(pk::Right); r.key(pk::F6);
    CHECK(r.ws().financial.set.color == fin::Color::Red);
}
// FN-08: Label, Background e Fade I/O sono quelli di Graph.
void setupGraphItems(Rig& r) {
    fresh(r);
    setupOpen(r);
    for (int i = 0; i < 4; ++i) r.key(pk::Down);
    CHECK(has(probe(r).fields[4], "Label=Off"));                             // Label di Graph: Off all'inizio
    r.key(pk::Right);                                                        // Label On
    r.key(pk::Down); r.key(pk::Right);                                       // Background PICT 1
    r.key(pk::Down); r.key(pk::Right); r.key(pk::Right);                     // Fade 10%
    r.key(pk::F6);
    const GraphSettings& g = r.ws().graph.settings;
    CHECK(g.label && g.background == 1 && g.fade == 10);
    r.ws().graph.settings = GraphSettings{};
}
// FN-09: indicatori della testata.
void headerIndicators(Rig& r) {
    fresh(r);
    page(r, Page::Compound);
    CHECK(probe(r).indicator == "\xE2\x86\x92" "End");
    r.ws().financial.set.begin = true;
    CHECK(probe(r).indicator == "\xE2\x86\x92" "Bgn");
    r.key(pk::Esc); page(r, Page::Simple);
    CHECK(probe(r).indicator == "365");
    r.key(pk::Esc); page(r, Page::Bond);
    r.ws().financial.set.semi = true; r.ws().financial.set.days360 = true;
    CHECK(probe(r).indicator == "Semi 360");
    r.key(pk::Esc); page(r, Page::Cost);
    CHECK(probe(r).indicator.empty());
}
// Simple con n=90, I%=7.25, PV=-1500 (7-3, X5).
void simpleInputs(Rig& r) {
    fresh(r);
    page(r, Page::Simple);
    r.enter("90"); r.enter("7.25"); r.enter("-1500");
}
// FN-18: schermata d'inserimento di Simple Interest.
void simpleScreen(Rig& r) {
    fresh(r);
    page(r, Page::Simple);
    const auto p = probe(r);
    CHECK(p.fields.size() == 3 && p.fields[0] == "n=0" && p.fields[1] == "I%=0" && p.fields[2] == "PV=0");
    CHECK(fkeys(r, {"SI", "SFV", "", "", "", ""}));
}
// FN-21: risultato con REPEAT e GRAPH; REPEAT ritrova il cursore.
void simpleResult(Rig& r) {
    simpleInputs(r);
    r.key(pk::F1);
    CHECK(screen(r) == "result" && line(r, 0, "SI=26.81506849") && fkeys(r, {"REPEAT", "", "", "", "", "GRAPH"}));
    r.key(pk::F1);
    CHECK(screen(r) == "input" && probe(r).row == 2 && probe(r).fields[2] == "PV=-1500");
}
// FN-11: GRAPH dal risultato con la V-Window automatica.
void graphFromResult(Rig& r) {
    simpleInputs(r);
    r.key(pk::F2); r.key(pk::F6);
    redraw(r);
    CHECK(screen(r) == "graph" && probe(r).marks == 3 && !r.error());
}
// FN-22: TRACE di Simple: PV → SI → SFV, ◀ all'inverso.
void simpleTrace(Rig& r) {
    simpleInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    shift(r, pk::F1);
    CHECK(screen(r) == "trace" && probe(r).trace == "PV=-1500");
    r.key(pk::Right);
    CHECK(probe(r).trace == "SI=26.81506849");
    r.key(pk::Right);
    CHECK(probe(r).trace == "SFV=1526.815068");
    r.key(pk::Left); r.key(pk::Left); r.key(pk::Left);
    CHECK(probe(r).trace == "SFV=1526.815068");
}
// FN-12: etichette CASH e TIME con Label On, niente con Off.
void graphLabels(Rig& r) {
    simpleInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    redraw(r);
    const gfx::Rect pane = graphview::paneRect(graphview::Pane::Full);
    const int off = darkIn(pane.x + 6, pane.y + 18, 40, 14);
    r.ws().graph.settings.label = true;
    redraw(r);
    const int on = darkIn(pane.x + 6, pane.y + 18, 40, 14);
    CHECK(on > 20 && off < on / 4);
    r.ws().graph.settings.label = false;
}
// FN-13: TRACE ciclico, EXIT chiude TRACE.
void traceCycle(Rig& r) {
    fresh(r);
    r.ws().modeVars.tvmN = 3; r.ws().modeVars.tvmI = 5; r.ws().modeVars.tvmPV = -1000; r.ws().modeVars.tvmPY = r.ws().modeVars.tvmCY = 1;
    page(r, Page::Compound);
    r.key(pk::F5); r.key(pk::F6);
    shift(r, pk::F1);
    const auto p = probe(r);
    CHECK(p.traceCount == 4 && has(p.trace, "n=0") && has(p.trace, "PV=-1000"));
    r.key(pk::Left);
    CHECK(has(probe(r).trace, "n=3") && has(probe(r).trace, "FV=1157.625"));
    r.key(pk::Esc);
    CHECK(screen(r) == "graph");
}
// FN-14: SHIFT 5 FORMAT cambia Graph Color.
void formatColor(Rig& r) {
    simpleInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    r.key(pk::F7); r.type("5");
    r.key(pk::Down); r.key(pk::Enter);                                       // Blue -> Red
    CHECK(r.ws().financial.set.color == fin::Color::Red && screen(r) == "graph");
}
// FN-15: niente Zoom, V-Window, Sketch, Scroll, OPTN sul grafico.
void graphNoZoom(Rig& r) {
    simpleInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    shift(r, pk::F2); shift(r, pk::F3); shift(r, pk::F4);
    r.key(pk::F8); r.key(pk::Up); r.key(pk::Left);
    CHECK(screen(r) == "graph" && !r.error() && fkeys(r, {"", "", "", "", "", ""}));
}
// FN-16: immagine di sfondo dal SET UP (Background di Graph).
void graphBackground(Rig& r) {
    {
        std::vector<std::uint16_t> px(320 * 100, 0xFFFF);
        for (int x = 0; x < 320; ++x) px[50 * 320 + x] = 0x001F;
        pict::Image img;
        CHECK(pict::encode(px.data(), 320, 320, 100, img));
        const auto bytes = pict::serialize(img);
        (void)board::host::ramCard().makeDirs(files::PictFolder);
        CHECK(files::writeAtomic(board::host::ramCard(), "PICOCALC/PICT/PICT01.pcpict", bytes.data(), bytes.size()) == files::Status::Ok);
    }
    simpleInputs(r);
    r.ws().graph.settings.background = 1;
    r.key(pk::F1); r.key(pk::F6);
    redraw(r);
    CHECK(probe(r).background);
    r.ws().graph.settings = GraphSettings{};
}
// FN-17: EXIT dal grafico torna all'inserimento.
void graphExitToInput(Rig& r) {
    simpleInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    r.key(pk::Esc);
    CHECK(screen(r) == "input" && r.ws().financial.page == Page::Simple);
}
// FN-23: un risultato oltre 1E100 e' un errore; l'inserimento resta.
void simpleErrors(Rig& r) {
    fresh(r);
    page(r, Page::Simple);
    r.enter("1E99"); r.enter("1E99"); r.enter("1");
    r.key(pk::F1);
    CHECK(errorHas(r, "Math ERROR"));
    r.closeError();
    CHECK(screen(r) == "input");
}
// FN-24: Compound Interest con P/Y=C/Y=12 e i sei F-tasti.
void compoundScreen(Rig& r) {
    fresh(r);
    page(r, Page::Compound);
    const auto p = probe(r);
    CHECK(p.fields.size() == 7 && p.fields[5] == "P/Y=12" && p.fields[6] == "C/Y=12");
    CHECK(fkeys(r, {"n", "I%", "PV", "PMT", "FV", "AMORTZN"}));
}
// FN-29: I% risolto nel campo e nella variabile, REPEAT, AMORTZN, GRAPH.
void compoundResult(Rig& r) {
    fresh(r);
    page(r, Page::Compound);
    r.enter("10"); r.key(pk::Down); r.enter("-100"); r.enter("0"); r.enter("200"); r.enter("1"); r.enter("1");
    r.key(pk::F2);
    CHECK(screen(r) == "result" && line(r, 0, "I%=7.177346254") && fkeys(r, {"REPEAT", "", "", "AMORTZN", "", "GRAPH"}));
    CHECK(std::abs(r.ws().modeVars.tvmI - 7.177346254) < 1e-9);
    r.key(pk::F1);
    CHECK(probe(r).fields[1] == "I%=7.177346254");
}
// FN-30: AMORTZN dall'inserimento e dal risultato.
void compoundToAmortization(Rig& r) {
    fresh(r);
    page(r, Page::Compound);
    r.key(pk::F6);
    CHECK(screen(r) == "input" && r.ws().financial.page == Page::Amort);
    r.key(pk::F6);
    CHECK(r.ws().financial.page == Page::Compound);
    r.key(pk::Esc);
    r.ws().modeVars.tvmN = 12; r.ws().modeVars.tvmI = 6; r.ws().modeVars.tvmPV = 1000;
    page(r, Page::Compound);
    r.key(pk::F4);
    r.key(pk::F4);
    CHECK(r.ws().financial.page == Page::Amort && probe(r).fields[2] == "n=12");
}
// FN-31: grafico di Compound, un flusso per periodo.
void compoundTrace(Rig& r) {
    fresh(r);
    r.ws().modeVars.tvmN = 4; r.ws().modeVars.tvmI = 12; r.ws().modeVars.tvmPV = 1000;
    page(r, Page::Compound);
    r.key(pk::F4); r.key(pk::F6);
    shift(r, pk::F1); r.key(pk::Right);
    CHECK(probe(r).traceCount == 5 && has(probe(r).trace, "n=1") && has(probe(r).trace, "PMT=-256.2"));
}
// FN-32: n senza soluzione: Math ERROR, campi e variabili invariati.
void compoundErrorKeepsFields(Rig& r) {
    fresh(r);
    page(r, Page::Compound);
    r.key(pk::Down); r.enter("7"); r.enter("1000"); r.enter("-1"); r.enter("0");
    r.key(pk::F1);
    CHECK(errorHas(r, "Math ERROR"));
    r.closeError();
    CHECK(screen(r) == "input" && r.ws().modeVars.tvmN == 0 && r.ws().modeVars.tvmPMT == -1 && probe(r).fields[0] == "n=0");
}
// FN-33: Cash Flow con I% e Csh=List 1.
void cashScreen(Rig& r) {
    fresh(r);
    page(r, Page::Cash);
    CHECK(probe(r).fields[0] == "I%=0" && probe(r).fields[1] == "Csh=List 1");
    CHECK(fkeys(r, {"NPV", "IRR", "PBP", "NFV", (Arrow + "LIST").c_str(), "LIST"}));
}
// FN-34: F6 LIST chiede il numero della lista.
void cashListChoose(Rig& r) {
    fresh(r);
    page(r, Page::Cash);
    r.key(pk::F6); r.enter("3");
    CHECK(r.ws().financial.cashList == 3 && probe(r).fields[1] == "Csh=List 3");
    r.key(pk::F6); r.enter("27");
    CHECK(errorHas(r, "Argument ERROR"));
    r.closeError();
}
// FN-35: F5 ▶LIST: l'editor della List n condivisa.
void cashListEditor(Rig& r) {
    fresh(r);
    r.ws().setList(2, {});
    page(r, Page::Cash);
    r.key(pk::F6); r.enter("3");
    r.key(pk::F5);
    CHECK(screen(r) == "list");
    r.enter("-100"); r.enter("60"); r.enter("70");
    r.key(pk::Esc);
    CHECK(screen(r) == "input" && (r.ws().lists[2] == std::vector<double>{-100, 60, 70}));
}
// FN-40: NPV, GRAPH e TRACE dei flussi.
void cashResultTrace(Rig& r) {
    fresh(r);
    r.ws().setList(0, {-1000, 300, 400, 500});
    page(r, Page::Cash);
    r.enter("10");
    r.key(pk::F2);
    CHECK(line(r, 0, "IRR=8.896339469") && fkeys(r, {"REPEAT", "", "", "", "", "GRAPH"}));
    r.key(pk::F6); shift(r, pk::F1);
    CHECK(probe(r).traceCount == 4 && probe(r).trace == "n=0  CF=-1000");
}
// FN-42: Amortization con PM1, PM2, n…C/Y e COMPND.
void amortScreen(Rig& r) {
    fresh(r);
    page(r, Page::Amort);
    const auto p = probe(r);
    CHECK(p.fields.size() == 9 && p.fields[0] == "PM1=0" && p.fields[1] == "PM2=0" && p.fields[2] == "n=0" && p.fields[6] == "FV=0");
    CHECK(fkeys(r, {"BAL", "INT", "PRN", (Sigma + "INT").c_str(), (Sigma + "PRN").c_str(), "COMPND"}));
}
void amortInputs(Rig& r) {
    fresh(r);
    page(r, Page::Amort);
    r.enter("1"); r.enter("12"); r.enter("12"); r.enter("6"); r.enter("10000"); r.enter("-860.6642970708"); r.enter("0");
}
// FN-47: risultato con REPEAT, COMPND, GRAPH.
void amortResult(Rig& r) {
    amortInputs(r);
    r.key(pk::F2);
    CHECK(line(r, 0, "INT=-50") && fkeys(r, {"REPEAT", "", "", "COMPND", "", "GRAPH"}));
    r.key(pk::F4);
    CHECK(screen(r) == "input" && r.ws().financial.page == Page::Compound);
}
// FN-48: TRACE di Amortization dalla rata 1.
void amortTrace(Rig& r) {
    amortInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    shift(r, pk::F1);
    CHECK(probe(r).traceCount == 12 && has(probe(r).trace, "n=1") && has(probe(r).trace, "INT=-50") && has(probe(r).trace, "PRN=-810.66"));
    r.key(pk::Right);
    CHECK(has(probe(r).trace, "n=2"));
}
// FN-50, FN-52: Conversion.
void conversionScreen(Rig& r) {
    fresh(r);
    page(r, Page::Convert);
    CHECK(probe(r).fields.size() == 2 && fkeys(r, {(Arrow + "EFF").c_str(), (Arrow + "APR").c_str(), "", "", "", ""}));
}
void conversionResult(Rig& r) {
    fresh(r);
    page(r, Page::Convert);
    r.enter("4"); r.enter("12");
    r.key(pk::F1);
    CHECK(line(r, 0, "EFF=12.550881") && fkeys(r, {"REPEAT", "", "", "", "", ""}));
    r.key(pk::F1);
    r.key(pk::Up); r.enter("0");
    r.key(pk::F2);
    CHECK(errorHas(r, "Argument ERROR"));
    r.closeError();
}
// FN-53, FN-55: Cost/Sel/Margin.
void costScreen(Rig& r) {
    fresh(r);
    page(r, Page::Cost);
    CHECK(probe(r).fields[0] == "Cst=0" && probe(r).fields[1] == "Sel=0" && probe(r).fields[2] == "Mrg=0");
    CHECK(fkeys(r, {"COST", "SELL", "MARGIN", "", "", ""}));
}
void costResultErrors(Rig& r) {
    fresh(r);
    page(r, Page::Cost);
    r.key(pk::Down); r.enter("2000"); r.enter("15");
    r.key(pk::F1);
    CHECK(line(r, 0, "Cst=1700") && fkeys(r, {"REPEAT", "", "", "", "", ""}));          // 7-13 (X4)
    r.key(pk::F1);
    CHECK(probe(r).row == 2);                                                // REPEAT: il cursore su Mrg
    r.enter("100");
    r.key(pk::F2);
    CHECK(errorHas(r, "Math ERROR"));
    r.closeError();
}
// FN-56: Days con le date «01M01D1997Y(WED)» e D=1.
void daysScreen(Rig& r) {
    fresh(r);
    page(r, Page::Days);
    CHECK(probe(r).fields[0] == "d1=01M01D1997Y(WED)" && probe(r).fields[1] == "d2=01M01D1997Y(WED)" && probe(r).fields[2] == "D=1");
    CHECK(fkeys(r, {"PRD", "d1+D", "d1-D", "", "", ""}));
}
// FN-57: «Input a Date» con mese, giorno, anno; mese 13 rifiutato.
void daysInputDate(Rig& r) {
    fresh(r);
    page(r, Page::Days);
    r.type("8"); r.key(pk::Enter); r.enter("15"); r.enter("2026");
    CHECK(r.ws().financial.d1 == (fin::Date{2026, 8, 15}) && probe(r).fields[0] == "d1=08M15D2026Y(SAT)" && probe(r).row == 1);
    r.type("1"); r.type("3"); r.key(pk::Enter);
    CHECK(errorHas(r, "Argument ERROR"));
    r.closeError();
    CHECK(r.ws().financial.d2 == (fin::Date{1997, 1, 1}));
}
// FN-59: d1+D con la data risultante.
void daysAddResult(Rig& r) {
    fresh(r);
    page(r, Page::Days);
    r.key(pk::Down); r.key(pk::Down); r.enter("30");
    r.key(pk::F2);
    CHECK(line(r, 0, "d1+D=01M31D1997Y(FRI)"));
}
// FN-61: con 360 giorni d1±D danno errore.
void days360Error(Rig& r) {
    fresh(r);
    r.ws().financial.set.days360 = true;
    page(r, Page::Days);
    r.key(pk::F3);
    CHECK(errorHas(r, "Argument ERROR"));
    r.closeError();
}
// FN-63: PRD con il solo REPEAT.
void daysResult(Rig& r) {
    fresh(r);
    r.ws().financial.d2 = fin::Date{1997, 12, 31};
    page(r, Page::Days);
    r.key(pk::F1);
    CHECK(line(r, 0, "PRD=364") && fkeys(r, {"REPEAT", "", "", "", "", ""}));
}
// FN-64: Depreciation con i valori della schermata del manuale.
void deprScreen(Rig& r) {
    fresh(r);
    page(r, Page::Depr);
    const auto p = probe(r);
    CHECK(p.fields.size() == 6 && p.fields[0] == "n=5" && p.fields[1] == "I%=25" && p.fields[2] == "PV=12000" && p.fields[5] == "Y-1=12");
    CHECK(fkeys(r, {"SL", "FP", "SYD", "DB", "", ""}));
}
// FN-67: F2 FP apre FP e I%; I% va nel campo.
void deprFpSubmenu(Rig& r) {
    fresh(r);
    page(r, Page::Depr);
    r.key(pk::Down); r.key(pk::Down); r.key(pk::Down); r.enter("1000");
    r.key(pk::F2);
    CHECK(fkeys(r, {"FP", "I%", "", "", "", ""}));
    r.key(pk::Esc);
    CHECK(fkeys(r, {"SL", "FP", "SYD", "DB", "", ""}) && screen(r) == "input");
    r.key(pk::F2); r.key(pk::F2);
    CHECK(screen(r) == "result" && line(r, 0, "I%=39.16356581") && std::abs(r.ws().financial.dprI - (1 - std::pow(1.0 / 12, 0.2)) * 100) < 1e-10);
}
// FN-71: SYD=4000 (7-17, X2) con REPEAT e TABLE.
void deprResult(Rig& r) {
    fresh(r);
    page(r, Page::Depr);
    r.key(pk::F3);
    CHECK(line(r, 0, "SYD=4000") && fkeys(r, {"REPEAT", "", "", "", "", "TABLE"}));
}
// FN-72: TABLE con j, SYD e RDV.
void deprTable(Rig& r) {
    deprResult(r);
    r.key(pk::F6);
    redraw(r);
    CHECK(screen(r) == "table" && probe(r).tableRows == 5 && probe(r).tableRow == 0 && fkeys(r, {"REPEAT", "", "", "", "", "GRAPH"}));
    r.key(pk::Down);
    redraw(r);
    CHECK(probe(r).bottom == "SYD=3200  RDV=4800");
}
// FN-73: GRAPH e TRACE di Depreciation.
void deprTrace(Rig& r) {
    deprResult(r);
    r.key(pk::F6); r.key(pk::F6);
    shift(r, pk::F1);
    CHECK(screen(r) == "trace" && probe(r).marks == 10 && probe(r).trace == "j=1  SYD=4000  RDV=8000");
}
// Bond con le date di X6 e CPN=3, YLD=2.456148579.
void bondInputs(Rig& r) {
    fresh(r);
    r.ws().financial.b1 = fin::Date{2009, 1, 1};
    r.ws().financial.b2 = fin::Date{2012, 1, 1};
    page(r, Page::Bond);
    r.key(pk::Down); r.key(pk::Down); r.enter("100"); r.enter("3"); r.enter("0"); r.enter("2.456148579");
}
// FN-75: Bond Calculation con d1, d2, RDV, CPN, PRC, YLD.
void bondScreen(Rig& r) {
    fresh(r);
    page(r, Page::Bond);
    const auto p = probe(r);
    CHECK(p.fields.size() == 6 && p.fields[0] == "d1=01M01D1997Y(WED)" && p.fields[2] == "RDV=0" && p.fields[5] == "YLD=0");
    CHECK(fkeys(r, {"PRC", "YLD", "", "", "", ""}));
}
// FN-81: PRC, INT, CST (7-19, X7).
void bondPrcResult(Rig& r) {
    bondInputs(r);
    r.key(pk::F1);
    CHECK(line(r, 0, "PRC=-101.5545715") && line(r, 1, "INT=0") && line(r, 2, "CST=-101.5545715"));
}
// FN-83: REPEAT, MEMO, GRAPH dopo PRC e dopo YLD.
void bondResultKeys(Rig& r) {
    bondInputs(r);
    r.key(pk::F1);
    CHECK(fkeys(r, {"REPEAT", "", "", "", "MEMO", "GRAPH"}));
    r.key(pk::F1);
    r.key(pk::F2);
    CHECK(line(r, 0, "YLD=2.456148579") && fkeys(r, {"REPEAT", "", "", "", "MEMO", "GRAPH"}));
}
// FN-84: MEMO con PRD, N, A, B, D.
void bondMemo(Rig& r) {
    bondInputs(r);
    r.key(pk::F1); r.key(pk::F5);
    redraw(r);
    CHECK(screen(r) == "memo" && probe(r).bottom == "PRD=1095");
    r.key(pk::Esc);
    CHECK(screen(r) == "result");
}
// FN-85: EXE su MEMO: le date delle cedole (solo con 365).
void bondMemoCpd(Rig& r) {
    bondInputs(r);
    r.key(pk::F1); r.key(pk::F5);
    r.key(pk::Enter);
    CHECK(screen(r) == "cpd" && probe(r).cpd == "CPD=01M01D2012Y(SUN)");
    r.key(pk::Enter);
    CHECK(probe(r).cpd == "CPD=01M01D2011Y(SAT)");
    r.key(pk::Enter); r.key(pk::Enter);
    CHECK(screen(r) == "memo");
    r.ws().financial.set.days360 = true;
    r.key(pk::Enter);
    CHECK(screen(r) == "memo");
}
// FN-86: grafico e TRACE di Bond.
void bondTrace(Rig& r) {
    bondInputs(r);
    r.key(pk::F1); r.key(pk::F6);
    shift(r, pk::F1);
    CHECK(probe(r).traceCount == 4 && has(probe(r).trace, "PRC=-101.5545715") && has(probe(r).trace, "01M01D2009Y"));
    r.key(pk::Left);
    CHECK(has(probe(r).trace, "RDV=100") && has(probe(r).trace, "01M01D2012Y"));
}
// FN-88: OPTN › FINANCE › BOND › PRC in Run-Matrix.
void optnFinance(Rig& r) {
    r.closeError();
    r.home();
    r.type("1");
    auto* rm = r.active<RunMatrixApp>();
    CHECK(rm != nullptr);
    r.key(pk::F8);
    for (int i = 0; i < 15; ++i) r.key(pk::Down);
    r.key(pk::Enter);                                                         // FINANCE
    r.type("8"); r.type("1");                                                 // BOND, PRC
    CHECK_EQ_STR(rm->editor().toExpression(), "bond_prc(");
    r.key(pk::Esc);
}
// FN-96: CATALOG con le funzioni e i comandi di Financial.
void catalogFinance(Rig& r) {
    (void)r;
    for (const char* n : {"Bond_PRC(", "Bond_YLD(", "DateMode365", "DateMode360", "PmtBgn", "PmtEnd", "PeriodsAnnual", "PeriodsSemi",
                          "Smpl_SI(", "Cmpd_n(", "Cash_IRR(", "Amt_BAL(", "Cnvt_EFF(", "Cost(", "Days_Prd("}) {
        bool hit = false;
        for (const calclib::CatalogEntry* c = calclib::catalog(); c->shown; ++c) hit = hit || std::strcmp(c->shown, n) == 0;
        CHECK(hit);
    }
    CHECK(std::strcmp(calclib::displayName("bond_prc"), "Bond_PRC") == 0);
}
// FN-97: VARS › FINANCE.
void varsFinance(Rig& r) {
    r.closeError();
    r.home();
    r.type("1");
    auto* rm = r.active<RunMatrixApp>();
    r.key(pk::F9);
    for (int i = 0; i < 10; ++i) r.key(pk::Down);
    r.key(pk::Enter);                                                         // FINANCE
    r.key(pk::Enter);                                                         // n
    CHECK(rm && has(rm->editor().toExpression(), "tvm_n"));
    r.key(pk::Esc);
}
// FN-95: comandi di SET UP dalla riga di Run-Matrix (non aprono il grafico).
void setupCommandsKeys(Rig& r) {
    r.closeError();
    r.home();
    fin::reset(r.ws().financial);
    r.type("1");
    r.enter("PeriodsSemi");
    CHECK(r.ws().financial.set.semi && r.fw.apps().activeId() == AppId::RunMatrix && !r.error());
    r.enter("DateMode360");
    CHECK(r.ws().financial.set.days360);
    r.home();
}
// FN-98: libreria fx di Program nei quattro linguaggi.
std::string runProgram(const std::string& src, prog::Dialect d) {
    Workspace ws;
    ws.financial.set.semi = true;
    prog::WorkspaceHost host{ws};
    static files::RamFileSystem card;
    host.fs = &card;
    host.folder = "PICOCALC/CODE/TEST";
    (void)card.makeDirs(host.folder);
    try {
        auto p = prog::compile(src, d);
        prog::Machine m(p, host);
        m.runToEnd(5000000);
    } catch (const std::exception& e) { return host.output + "ERR[" + e.what() + "]"; }
    return host.output;
}
void fxFinanceV128(Rig& r) {
    (void)r;
    const double prc = fin::bondPrice(fin::Date{2026, 3, 15}, fin::Date{2031, 9, 15}, 100, 4.5, 5, true, false).prc;
    char want[64];
    std::snprintf(want, sizeof want, "1700 2000 15 %.6f", prc);
    CHECK_EQ_STR(runProgram("#include <stdio.h>\nint main(void) { printf(\"%g %g %g %.6f\", fx_cost(2000, 15), fx_sell(1700, 15), fx_margin(1700, 2000), "
                            "fx_bond_prc(3, 15, 2026, 9, 15, 2031, 100, 4.5, 5)); return 0; }", prog::Dialect::C), want);
    CHECK_EQ_STR(runProgram("#include <cstdio>\nint main() { std::printf(\"%g\", fx::cost(2000, 15)); fx::command(\"PeriodsAnnual\"); "
                            "std::printf(\" %.6f\", fx::bondYld(1, 1, 2009, 1, 1, 2012, 100, 3, -101.55457149295282)); return 0; }", prog::Dialect::Cpp),
                 "1700 2.456149");
    CHECK_EQ_STR(runProgram("class P { static void Main() { System.Console.Write(Fx.Margin(1500, 2000)); } }", prog::Dialect::CSharp), "25");
    CHECK(has(runProgram("class P { public static void main(String[] a) { System.out.print(Fx.sell(1700, 15) + \" \" + Fx.calc(\"Smpl_SI(730,5,300)\")); } }",
                         prog::Dialect::Java), "2000.0 -30.0"));
}
// FN-99: la striscia «Financial» riapre la schermata del risultato.
void stripReopensResult(Rig& r) {
    fresh(r);
    page(r, Page::Depr);
    r.key(pk::F3);
    r.home();
    r.fw.apps().context().beginStrip(AppId::EActivity, AppId::Financial, static_cast<std::uint8_t>(eact::StripKind::Financial));
    r.settle();
    CHECK(r.fw.apps().activeId() == AppId::Financial && screen(r) == "result" && line(r, 0, "SYD=4000"));
    r.fw.apps().context().endStrip();
    r.home();
    fin::reset(r.ws().financial);
    r.fw.apps().context().beginStrip(AppId::EActivity, AppId::Financial, static_cast<std::uint8_t>(eact::StripKind::Financial));
    r.settle();
    CHECK(screen(r) == "input" && r.ws().financial.page == Page::Compound);
    r.fw.apps().context().endStrip();
    r.home();
}
// FN-100: voce FINANCE di MEMORY.
void memoryFinanceItem(Rig& r) {
    fresh(r);
    r.ws().financial.set.begin = true; r.ws().financial.cst = 5;
    r.home();
    r.type("F");
    CHECK(r.fw.apps().activeId() == AppId::Memory);
    for (int i = 0; i < 12; ++i) r.key(pk::Down);
    r.key(pk::F1); r.key(pk::Enter);
    fin::State d;
    CHECK(r.ws().financial == d);
    r.home();
}
// FN-103: i messaggi della modalita' dai tasti.
void errorsCatalogue(Rig& r) {
    fresh(r);
    r.ws().setList(0, {100, 50, 60});
    page(r, Page::Cash);
    r.key(pk::F2);
    CHECK(errorHas(r, "Math ERROR"));                                         // IRR senza radice
    r.closeError();
    r.key(pk::Esc); page(r, Page::Amort);
    r.enter("3"); r.enter("2");
    r.key(pk::F1);
    CHECK(errorHas(r, "Argument ERROR"));                                     // PM1 > PM2
    r.closeError();
    r.enter("1+");
    CHECK(errorHas(r, "Syntax ERROR"));                                       // campo non valido
    r.closeError();
    r.key(pk::Esc); r.key(pk::Esc);
    (void)board::host::ramCard().makeDirs("PICOCALC/FIN");
    const std::uint8_t junk[] = {1, 2, 3};
    CHECK(files::writeAtomic(board::host::ramCard(), "PICOCALC/FIN/ROTTO.pcfin", junk, sizeof junk) == files::Status::Ok);
    if (screen(r) != "menu") { r.home(); r.type("c"); }
    r.key(pk::F8); r.key(pk::Enter);                                          // FILE › OPEN
    for (int i = 0; i < 8 && r.error() == false; ++i) {
        r.key(pk::Enter);
        if (r.error() || screen(r) == "menu") break;
    }
    CHECK(r.error());
    r.closeError();
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    menuPage1(*r);
    menuPage2(*r);
    menuKeys(*r);
    setupPayment(*r);
    setupDateMode(*r);
    setupPeriods(*r);
    setupGraphColor(*r);
    setupGraphItems(*r);
    headerIndicators(*r);
    simpleScreen(*r);
    simpleResult(*r);
    graphFromResult(*r);
    simpleTrace(*r);
    graphLabels(*r);
    traceCycle(*r);
    formatColor(*r);
    graphNoZoom(*r);
    graphBackground(*r);
    graphExitToInput(*r);
    simpleErrors(*r);
    compoundScreen(*r);
    compoundResult(*r);
    compoundToAmortization(*r);
    compoundTrace(*r);
    compoundErrorKeepsFields(*r);
    cashScreen(*r);
    cashListChoose(*r);
    cashListEditor(*r);
    cashResultTrace(*r);
    amortScreen(*r);
    amortResult(*r);
    amortTrace(*r);
    conversionScreen(*r);
    conversionResult(*r);
    costScreen(*r);
    costResultErrors(*r);
    daysScreen(*r);
    daysInputDate(*r);
    daysAddResult(*r);
    days360Error(*r);
    daysResult(*r);
    deprScreen(*r);
    deprFpSubmenu(*r);
    deprResult(*r);
    deprTable(*r);
    deprTrace(*r);
    bondScreen(*r);
    bondPrcResult(*r);
    bondResultKeys(*r);
    bondMemo(*r);
    bondMemoCpd(*r);
    bondTrace(*r);
    optnFinance(*r);
    catalogFinance(*r);
    varsFinance(*r);
    setupCommandsKeys(*r);
    fxFinanceV128(*r);
    stripReopensResult(*r);
    memoryFinanceItem(*r);
    errorsCatalogue(*r);
    return testutil::finish("financial_flow_test");
}
