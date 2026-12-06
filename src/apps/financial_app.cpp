// FINANCIAL (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base.
// v1.28.0: parita' con il capitolo 7 della fx-CG50 (descrizione del
// comportamento, nessun codice, testo o grafica copiati); voci FN-01…FN-105
// di docs/reports/ANALISI_FONTI_v1.28.0.md:
//  * menu a due schermate Financial(1/2) e (2/2) con F6 ▷; OPTN: FILE
//    (OPEN, SAVE·AS dei .pcfin);
//  * SHIFT MENU SET UP: Payment, Date Mode, Periods/YR., Graph Color, Label,
//    Background e Fade I/O (le ultime tre sono quelle di Graph, Q6);
//  * nove pagine d'inserimento con i F-tasti del manuale (Simple, Compound,
//    Cash Flow con LIST e ▶LIST, Amortization, Conversion, Cost/Sel/Margin,
//    Days con «Input a Date», Depreciation con FP › FP/I%, Bond);
//  * schermata del risultato con REPEAT, AMORTZN/COMPND, TABLE, MEMO, GRAPH
//    (OPTN: →Ans, estensione della Base, D9); TABLE di Depreciation; MEMO di
//    Bond con EXE che scorre le date delle cedole (solo 365);
//  * grafico con la V-Window automatica, etichette CASH/TIME, sfondo,
//    SHIFT F1 TRACE (◀ ▶), SHIFT 5 FORMAT (Graph Color), EXIT all'inserimento.
// I calcoli sono quelli del nucleo fx::fin (lo stesso di OPTN › FINANCE).
#include "apps.hpp"
#include "financial.hpp"
#include "graph_view.hpp"
#include "pict.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace fx::app {
using namespace ui::theme;
using fin::Calc;
using fin::Page;
namespace {
enum Screen : int { ScrMenu = 0, ScrInput, ScrResult, ScrGraph, ScrTable, ScrMemo, ScrSetup, ScrList };
// Azioni dei F-tasti: 1…31 = fin::Calc; poi le altre.
enum Act : int {
    ActRepeat = 100, ActGraph, ActTable, ActMemo, ActToAmort, ActToCompound, ActList, ActListEdit, ActNext, ActTrace, ActOk,
    ActPage = 200,      // + fin::Page dal menu
};
constexpr int C(Calc c) { return static_cast<int>(c); }
constexpr int P(Page p) { return ActPage + static_cast<int>(p); }
#define ARROW "\xE2\x96\xB6"
#define SIGMA "\xCE\xA3"
// ---- barre F1-F6
const FKeyPage kMenu1{{{"SIMPLE", P(Page::Simple)}, {"COMPND", P(Page::Compound)}, {"CASH", P(Page::Cash)}, {"AMORTZN", P(Page::Amort)},
                       {"CONVERT", P(Page::Convert)}, {"\xE2\x96\xB7", ActNext}}};
const FKeyPage kMenu2{{{"COST", P(Page::Cost)}, {"DAYS", P(Page::Days)}, {"DEPREC", P(Page::Depr)}, {"BOND", P(Page::Bond)}, {}, {"\xE2\x96\xB7", ActNext}}};
const FKeyMenu kMenu1Bar{&kMenu1, 1, nullptr}, kMenu2Bar{&kMenu2, 1, nullptr};
const FKeyPage kSimplePage{{{"SI", C(Calc::SI)}, {"SFV", C(Calc::SFV)}, {}, {}, {}, {}}};
const FKeyPage kCompoundPage{{{"n", C(Calc::N)}, {"I%", C(Calc::I)}, {"PV", C(Calc::PV)}, {"PMT", C(Calc::PMT)}, {"FV", C(Calc::FV)}, {"AMORTZN", ActToAmort}}};
const FKeyPage kCashPage{{{"NPV", C(Calc::NPV)}, {"IRR", C(Calc::IRR)}, {"PBP", C(Calc::PBP)}, {"NFV", C(Calc::NFV)}, {ARROW "LIST", ActListEdit}, {"LIST", ActList}}};
const FKeyPage kAmortPage{{{"BAL", C(Calc::BAL)}, {"INT", C(Calc::INT)}, {"PRN", C(Calc::PRN)}, {SIGMA "INT", C(Calc::SINT)}, {SIGMA "PRN", C(Calc::SPRN)},
                           {"COMPND", ActToCompound}}};
const FKeyPage kConvertPage{{{ARROW "EFF", C(Calc::EFF)}, {ARROW "APR", C(Calc::APR)}, {}, {}, {}, {}}};
const FKeyPage kCostPage{{{"COST", C(Calc::COST)}, {"SELL", C(Calc::SELL)}, {"MARGIN", C(Calc::MARGIN)}, {}, {}, {}}};
const FKeyPage kDaysPage{{{"PRD", C(Calc::PRD)}, {"d1+D", C(Calc::ADD)}, {"d1-D", C(Calc::SUB)}, {}, {}, {}}};
const FKeyPage kFpPage{{{"FP", C(Calc::FP)}, {"I%", C(Calc::FPI)}, {}, {}, {}, {}}};
const FKeyMenu kFpMenu{&kFpPage, 1, nullptr};
const FKeyPage kDeprPage{{{"SL", C(Calc::SL)}, {"FP", -1, &kFpMenu}, {"SYD", C(Calc::SYD)}, {"DB", C(Calc::DB)}, {}, {}}};
const FKeyPage kBondPage{{{"PRC", C(Calc::PRC)}, {"YLD", C(Calc::YLD)}, {}, {}, {}, {}}};
const FKeyMenu kSimpleBar{&kSimplePage, 1, nullptr}, kCompoundBar{&kCompoundPage, 1, nullptr}, kCashBar{&kCashPage, 1, nullptr},
    kAmortBar{&kAmortPage, 1, nullptr}, kConvertBar{&kConvertPage, 1, nullptr}, kCostBar{&kCostPage, 1, nullptr}, kDaysBar{&kDaysPage, 1, nullptr},
    kDeprBar{&kDeprPage, 1, nullptr}, kBondBar{&kBondPage, 1, nullptr};
// risultati (7-3…7-19)
const FKeyPage kResRepeat{{{"REPEAT", ActRepeat}, {}, {}, {}, {}, {}}};
const FKeyPage kResGraph{{{"REPEAT", ActRepeat}, {}, {}, {}, {}, {"GRAPH", ActGraph}}};
const FKeyPage kResCompound{{{"REPEAT", ActRepeat}, {}, {}, {"AMORTZN", ActToAmort}, {}, {"GRAPH", ActGraph}}};
const FKeyPage kResAmort{{{"REPEAT", ActRepeat}, {}, {}, {"COMPND", ActToCompound}, {}, {"GRAPH", ActGraph}}};
const FKeyPage kResDepr{{{"REPEAT", ActRepeat}, {}, {}, {}, {}, {"TABLE", ActTable}}};
const FKeyPage kResBond{{{"REPEAT", ActRepeat}, {}, {}, {}, {"MEMO", ActMemo}, {"GRAPH", ActGraph}}};
const FKeyMenu kResRepeatBar{&kResRepeat, 1, nullptr}, kResGraphBar{&kResGraph, 1, nullptr}, kResCompoundBar{&kResCompound, 1, nullptr},
    kResAmortBar{&kResAmort, 1, nullptr}, kResDeprBar{&kResDepr, 1, nullptr}, kResBondBar{&kResBond, 1, nullptr};
const FKeyMenu kTableBar{&kResGraph, 1, nullptr};
const FKeyPage kEmpty{{{}, {}, {}, {}, {}, {}}};
const FKeyPage kGraphShift{{{"TRACE", ActTrace}, {}, {}, {}, {}, {}}};
const FKeyMenu kGraphBar{&kEmpty, 1, &kGraphShift};
const FKeyMenu kEmptyBar{&kEmpty, 1, nullptr};
const FKeyPage kOkPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kOkBar{&kOkPage, 1, nullptr};

enum Tag : int { AskMonth = 1, AskDay, AskYear, AskList, MenuFile, MenuColor, MenuOptnResult };
const char* const kPageTitle[] = {"Financial", "Simple Interest", "Compound Interest", "Cash Flow", "Amortization", "Conversion",
                                  "Cost/Sel/Margin", "Days Calculation", "Depreciation", "Bond Calculation"};
const char* const kPageName[] = {"menu", "simple", "compound", "cash", "amort", "convert", "cost", "days", "depr", "bond"};
// Righe delle due schermate del menu (7-1).
const char* const kMenuRows[2][5] = {{"F1:Simple Interest", "F2:Compound Interest", "F3:Cash Flow", "F4:Amortization", "F5:Conversion"},
                                     {"F1:Cost/Sel/Margin", "F2:Days Calculation", "F3:Depreciation", "F4:Bond Calculation", nullptr}};
const Page kMenuPages[2][5] = {{Page::Simple, Page::Compound, Page::Cash, Page::Amort, Page::Convert},
                               {Page::Cost, Page::Days, Page::Depr, Page::Bond, Page::Menu}};
// Colori del SET UP (Black…Yellow, 7-2) -> indice di Graph (graph_model: Blue, Red, Green, Magenta, Black, Cyan, Yellow).
std::uint8_t graphColor(fin::Color c) {
    static const std::uint8_t map[] = {4, 0, 1, 3, 2, 5, 6};
    return map[static_cast<int>(c) % 7];
}
} // namespace

struct FinancialApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::Financial};
    Form form;                               // inserimento e SET UP
    int inputRow{0};                         // riga dell'inserimento (REPEAT la ritrova)
    fin::Result result;
    fin::Graph graph;
    int trace{-1};                           // voce del TRACE, -1 senza TRACE
    std::vector<fin::Date> cpd;              // MEMO: date delle cedole (EXE)
    int cpdIndex{-1};                        // -1: le righe di MEMO
    std::vector<fin::DeprRow> table;
    int tableRow{0};
    CellGrid grid;                           // ▶LIST
    std::vector<std::string> shown;          // testi dei campi come scritti da fillPage (un campo non toccato tiene il valore pieno)
    fin::Date pendingDate;                   // «Input a Date»
    int dateField{-1};
    pict::Image background;
    std::string backgroundPath;
    std::string bottomText;                  // per i test (TRACE, cella della tabella)
};

FinancialApp::FinancialApp() = default;
FinancialApp::~FinancialApp() = default;

namespace {
using V = FinancialApp::View;
fin::State& st(Context& ctx) { return ctx.ws.financial; }
int screen(const V& v) { return v.shell.screens.top(); }
fin::Tvm tvmOf(Context& ctx) {
    const ModeVariables& m = ctx.ws.modeVars;
    fin::Tvm t;
    t.n = m.tvmN; t.i = m.tvmI; t.pv = m.tvmPV; t.pmt = m.tvmPMT; t.fv = m.tvmFV; t.py = m.tvmPY; t.cy = m.tvmCY;
    return t;
}
void storeTvm(Context& ctx, const fin::Tvm& t) {
    ModeVariables& m = ctx.ws.modeVars;
    m.tvmN = t.n; m.tvmI = t.i; m.tvmPV = t.pv; m.tvmPMT = t.pmt; m.tvmFV = t.fv; m.tvmPY = t.py; m.tvmCY = t.cy;
    ctx.markDirty();
}
std::vector<double> cashOf(Context& ctx) {
    const std::size_t k = static_cast<std::size_t>(std::clamp<int>(st(ctx).cashList, 1, 26) - 1);
    return ctx.ws.lists[k];
}
std::string num(double v) { return formNumber(v); }
std::string listText(int n) { return "List " + std::to_string(n); }

// ---------------------------------------------------------------- inserimento
bool isDateField(Page p, int row) { return (p == Page::Days || p == Page::Bond) && (row == 0 || row == 1); }
bool isListField(Page p, int row) { return p == Page::Cash && row == 1; }
void fillPage(Context& ctx, V& v) {
    const fin::State& s = st(ctx);
    auto& f = v.form.fields;
    f.clear();
    switch (s.page) {
    case Page::Simple: f = {numberField("n", num(s.smplN)), numberField("I%", num(s.smplI)), numberField("PV", num(s.smplPV))}; break;
    case Page::Compound: case Page::Amort: {
        const fin::Tvm t = tvmOf(ctx);
        f = {numberField("n", num(t.n)), numberField("I%", num(t.i)), numberField("PV", num(t.pv)), numberField("PMT", num(t.pmt)),
             numberField("FV", num(t.fv)), numberField("P/Y", num(t.py)), numberField("C/Y", num(t.cy))};
        if (s.page == Page::Amort) f.insert(f.begin(), {numberField("PM1", num(s.pm1)), numberField("PM2", num(s.pm2))});
        break;
    }
    case Page::Cash: f = {numberField("I%", num(s.cashI)), textField("Csh", listText(s.cashList))}; break;
    case Page::Convert: f = {numberField("n", num(s.cnvN)), numberField("I%", num(s.cnvI))}; break;
    case Page::Cost: f = {numberField("Cst", num(s.cst)), numberField("Sel", num(s.sel)), numberField("Mrg", num(s.mrg))}; break;
    case Page::Days: f = {textField("d1", fin::dateText(s.d1)), textField("d2", fin::dateText(s.d2)), numberField("D", num(s.daysD))}; break;
    case Page::Depr:
        f = {numberField("n", num(s.dprN)), numberField("I%", num(s.dprI)), numberField("PV", num(s.dprPV)), numberField("FV", num(s.dprFV)),
             numberField("j", num(s.dprJ)), numberField("Y-1", num(s.dprY1))};
        break;
    case Page::Bond:
        f = {textField("d1", fin::dateText(s.b1)), textField("d2", fin::dateText(s.b2)), numberField("RDV", num(s.rdv)), numberField("CPN", num(s.cpn)),
             numberField("PRC", num(s.prc)), numberField("YLD", num(s.yld))};
        break;
    default: break;
    }
    v.form.selected = std::clamp(v.inputRow, 0, std::max(0, static_cast<int>(f.size()) - 1));
    v.shown.clear();
    for (const FormField& x : f) v.shown.push_back(x.text);
}
// I campi nel workspace (prima di ogni calcolo e uscendo): un valore non valido lascia tutto com'era.
void applyPage(Context& ctx, V& v) {
    fin::State s = st(ctx);
    // Il campo mostra 10 cifre: se il testo e' quello scritto da fillPage il valore resta quello pieno.
    auto read = [&](std::size_t i, double& target) {
        if (i < v.shown.size() && v.form.fields[i].text == v.shown[i]) return;
        target = v.form.number(ctx, i);
    };
    switch (s.page) {
    case Page::Simple: read(0, s.smplN); read(1, s.smplI); read(2, s.smplPV); break;
    case Page::Compound: case Page::Amort: {
        const std::size_t o = s.page == Page::Amort ? 2 : 0;
        if (s.page == Page::Amort) { read(0, s.pm1); read(1, s.pm2); }
        fin::Tvm t = tvmOf(ctx);
        read(o, t.n); read(o + 1, t.i); read(o + 2, t.pv); read(o + 3, t.pmt); read(o + 4, t.fv); read(o + 5, t.py); read(o + 6, t.cy);
        if (!(t.py > 0) || !(t.cy > 0)) throw MathError("Argument ERROR: P/Y e C/Y positivi");
        storeTvm(ctx, t);
        break;
    }
    case Page::Cash: read(0, s.cashI); break;
    case Page::Convert: read(0, s.cnvN); read(1, s.cnvI); break;
    case Page::Cost: read(0, s.cst); read(1, s.sel); read(2, s.mrg); break;
    case Page::Days: read(2, s.daysD); break;
    case Page::Depr: read(0, s.dprN); read(1, s.dprI); read(2, s.dprPV); read(3, s.dprFV); read(4, s.dprJ); read(5, s.dprY1); break;
    case Page::Bond: read(2, s.rdv); read(3, s.cpn); read(4, s.prc); read(5, s.yld); break;
    default: break;
    }
    if (!(s == st(ctx))) { st(ctx) = s; ctx.markDirty(); }
}
const FKeyMenu* inputBar(Page p) {
    switch (p) {
    case Page::Simple: return &kSimpleBar;
    case Page::Compound: return &kCompoundBar;
    case Page::Cash: return &kCashBar;
    case Page::Amort: return &kAmortBar;
    case Page::Convert: return &kConvertBar;
    case Page::Cost: return &kCostBar;
    case Page::Days: return &kDaysBar;
    case Page::Depr: return &kDeprBar;
    case Page::Bond: return &kBondBar;
    default: return &kEmptyBar;
    }
}
const FKeyMenu* resultBar(Page p) {
    switch (p) {
    case Page::Simple: case Page::Cash: return &kResGraphBar;
    case Page::Compound: return &kResCompoundBar;
    case Page::Amort: return &kResAmortBar;
    case Page::Depr: return &kResDeprBar;
    case Page::Bond: return &kResBondBar;
    default: return &kResRepeatBar;
    }
}
void barFor(Context& ctx, V& v) {
    switch (screen(v)) {
    case ScrMenu: v.shell.fkeys.set(st(ctx).menuScreen ? &kMenu2Bar : &kMenu1Bar); break;
    case ScrInput: v.shell.fkeys.set(inputBar(st(ctx).page)); break;
    case ScrResult: v.shell.fkeys.set(resultBar(st(ctx).page)); break;
    case ScrTable: v.shell.fkeys.set(&kTableBar); break;
    case ScrGraph: v.shell.fkeys.set(&kGraphBar); break;
    case ScrSetup: v.shell.fkeys.set(&kOkBar); break;
    default: v.shell.fkeys.set(&kEmptyBar); break;
    }
}
void toMenu(Context& ctx, V& v) {
    v.shell.screens.reset(ScrMenu);
    st(ctx).page = Page::Menu;
    ctx.markDirty();
    barFor(ctx, v);
}
// Inserimento della pagina p (dal menu, REPEAT, EXIT dal grafico, AMORTZN/COMPND).
void toInput(Context& ctx, V& v, Page p, bool keepRow) {
    if (st(ctx).page != p) { st(ctx).page = p; ctx.markDirty(); }
    if (!keepRow) v.inputRow = 0;
    v.shell.screens.reset(ScrMenu);
    v.shell.screens.push(ScrInput);
    v.trace = -1;
    fillPage(ctx, v);
    barFor(ctx, v);
}
void calculate(Context& ctx, V& v, Calc c) {
    applyPage(ctx, v);
    fin::Tvm t = tvmOf(ctx);
    fin::State s = st(ctx);
    v.result = fin::compute(s, t, c, cashOf(ctx));     // un errore lascia stato e variabili com'erano
    st(ctx) = s;
    storeTvm(ctx, t);
    v.inputRow = v.form.selected;
    v.shell.screens.reset(ScrMenu);
    v.shell.screens.push(ScrInput);
    v.shell.screens.push(ScrResult);
    barFor(ctx, v);
}
// ---------------------------------------------------------------- grafico
void loadBackground(Context& ctx, V& v) {
    const GraphSettings& g = ctx.ws.graph.settings;
    std::string path;
    if (g.background >= 1 && g.background <= pict::PictMemories) path = files::join(files::PictFolder, pict::memoryFileName(g.background));
    else if (g.background == BackgroundFile) path = g.backgroundFile;
    if (path.empty()) { v.background = pict::Image{}; v.backgroundPath.clear(); return; }
    if (path == v.backgroundPath) return;
    v.background = pict::Image{}; v.backgroundPath = path;
    files::FileSystem* fs = userFiles(ctx);
    if (!fs || fs->status() != files::Status::Ok) return;
    std::vector<std::uint8_t> data;
    if (files::readAll(*fs, path, data, pict::maxEncodedBytes() + 256) != files::Status::Ok) return;
    pict::Image img;
    if (pict::parse(data.data(), data.size(), img).empty()) v.background = std::move(img);
}
void openGraph(Context& ctx, V& v) {
    v.graph = fin::graph(st(ctx), tvmOf(ctx), st(ctx).last, cashOf(ctx));
    if (v.graph.marks.empty()) return;
    v.trace = -1;
    loadBackground(ctx, v);
    v.shell.screens.push(ScrGraph);
    barFor(ctx, v);
}
std::string traceText(Context& ctx, const V& v) {
    if (v.trace < 0 || v.trace >= static_cast<int>(v.graph.trace.size())) return {};
    const fin::TraceItem& it = v.graph.trace[static_cast<std::size_t>(v.trace)];
    std::string out;
    for (int k = 0; k < it.count; ++k) {
        if (k) out += "  ";
        out += std::string(it.name[static_cast<std::size_t>(k)]) + "=" + fmt(ctx, it.value[static_cast<std::size_t>(k)]);
    }
    if (it.dateItem) out += "  " + fin::dateText(it.date);
    return out;
}
// ---------------------------------------------------------------- SET UP (7-2, Q6)
std::vector<std::string> backgroundChoices(Context& ctx) {
    const GraphSettings& g = ctx.ws.graph.settings;
    std::vector<std::string> back = {"None"};
    for (int i = 1; i <= pict::PictMemories; ++i) back.push_back("PICT " + std::to_string(i));
    if (!g.backgroundFile.empty()) back.push_back(files::stem(g.backgroundFile.substr(g.backgroundFile.rfind('/') + 1)));
    return back;
}
void fillSetup(Context& ctx, V& v) {
    const fin::Settings& s = st(ctx).set;
    const GraphSettings& g = ctx.ws.graph.settings;
    std::vector<std::string> colors, fades;
    for (int k = 0; k < static_cast<int>(fin::Color::Count); ++k) colors.emplace_back(fin::colorName(static_cast<fin::Color>(k)));
    for (int i = 0; i <= 100; i += 5) fades.push_back(std::to_string(i) + "%");
    const auto back = backgroundChoices(ctx);
    v.form.fields = {
        choiceField("Payment", {"BEGIN", "END"}, s.begin ? 0 : 1),
        choiceField("Date Mode", {"365", "360"}, s.days360 ? 1 : 0),
        choiceField("Periods/YR.", {"Annual", "Semi"}, s.semi ? 1 : 0),
        choiceField("Graph Color", colors, static_cast<int>(s.color)),
        choiceField("Label", {"On", "Off"}, g.label ? 0 : 1),
        choiceField("Background", back, g.background == BackgroundFile ? static_cast<int>(back.size()) - 1 : g.background),
        choiceField("Fade I/O", fades, g.fade / 5),
    };
    v.form.selected = 0;
}
void applySetup(Context& ctx, V& v) {
    const auto& f = v.form.fields;
    fin::Settings& s = st(ctx).set;
    s.begin = f[0].choice == 0;
    s.days360 = f[1].choice == 1;
    s.semi = f[2].choice == 1;
    s.color = static_cast<fin::Color>(f[3].choice % static_cast<int>(fin::Color::Count));
    GraphSettings& g = ctx.ws.graph.settings;
    g.label = f[4].choice == 0;
    const int b = f[5].choice;
    g.background = b == 0 ? 0 : b <= pict::PictMemories ? static_cast<std::uint8_t>(b) : BackgroundFile;
    g.fade = static_cast<std::uint8_t>(f[6].choice * 5);
    ctx.markDirty();
}
// ---------------------------------------------------------------- ▶LIST
void setupGrid(Context& ctx, V& v) {
    CellGrid& g = v.grid;
    g.rows = static_cast<int>(Workspace::MaxListLength);
    g.cols = 1;
    g.visibleCols = 1;
    g.growRows = true;
    g.rowLabels = true;
    g.row = 0; g.col = 0;
    const int list = st(ctx).cashList;
    g.header = [list](int) { return listText(list); };
    Workspace* ws = &ctx.ws;
    const std::size_t k = static_cast<std::size_t>(list - 1);
    g.columnLength = [ws, k](int) { return static_cast<int>(ws->lists[k].size()); };
    g.get = [ws, k](int r, int, double& out) {
        if (r < 0 || static_cast<std::size_t>(r) >= ws->lists[k].size()) return false;
        out = ws->lists[k][static_cast<std::size_t>(r)];
        return true;
    };
    g.set = [ws, k](int r, int, double value) {
        std::vector<double> l = ws->lists[k];
        if (static_cast<std::size_t>(r) >= l.size()) l.resize(static_cast<std::size_t>(r) + 1, 0.0);
        l[static_cast<std::size_t>(r)] = value;
        ws->setList(k, std::move(l));
    };
    g.erase = [ws, k](int r, int) {
        std::vector<double> l = ws->lists[k];
        if (r >= 0 && static_cast<std::size_t>(r) < l.size()) l.erase(l.begin() + r);
        ws->setList(k, std::move(l));
    };
}
// ---------------------------------------------------------------- strisce e flussi della v1
void adoptPendingCash(Context& ctx) {
    fin::State& s = st(ctx);
    if (s.pendingCash.empty()) return;
    if (ctx.ws.lists[0].empty()) {
        ctx.ws.setList(0, s.pendingCash);
        ctx.toast("Flussi della v1.17.0 in List 1");
    } else ctx.toast("List 1 non vuota: flussi della v1.17.0 non copiati");
    s.pendingCash.clear();
    s.cashList = 1;
    ctx.markDirty();
}
} // namespace

void FinancialApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    adoptPendingCash(ctx);
    fin::State& s = st(ctx);
    v.shell.screens.reset(ScrMenu);
    barFor(ctx, v);
    if (ctx.inStrip(AppId::Financial)) {
        // Striscia «Financial» (10-17): la schermata del risultato dell'ultimo calcolo, o l'inserimento.
        if (s.last != Calc::None) {
            const Page p = fin::pageOf(s.last);
            toInput(ctx, v, p, false);
            try { calculate(ctx, v, s.last); } catch (const std::exception&) { toInput(ctx, v, p, false); }
        } else toInput(ctx, v, s.page == Page::Menu ? Page::Compound : s.page, false);
    } else if (s.page != Page::Menu) toInput(ctx, v, s.page, false);
}
void FinancialApp::leave(Context& ctx) {
    if (v_ && screen(*v_) == ScrInput && !v_->form.editing()) { try { applyPage(ctx, *v_); } catch (const std::exception&) {} }
    v_.reset();
}
std::string FinancialApp::screenName() const {
    if (!v_) return "closed";
    switch (screen(*v_)) {
    case ScrMenu: return "menu";
    case ScrResult: return "result";
    case ScrGraph: return v_->trace >= 0 ? "trace" : "graph";
    case ScrTable: return "table";
    case ScrMemo: return v_->cpdIndex >= 0 ? "cpd" : "memo";
    case ScrSetup: return "setup";
    case ScrList: return "list";
    default: return "input";
    }
}
bool FinancialApp::tick(Context&) { return false; }

FinancialApp::Probe FinancialApp::probe(Context& ctx) const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    p.screen = screenName();
    p.page = kPageName[static_cast<int>(ctx.ws.financial.page) % 10];
    p.menuScreen = ctx.ws.financial.menuScreen;
    p.row = v.form.selected;
    for (const FormField& f : v.form.fields) p.fields.push_back(f.label + "=" + f.text);
    for (const fin::Line& l : v.result.lines) p.lines.push_back(l.name + "=" + (l.isDate ? fin::dateText(l.date) : fmt(ctx, l.value)));
    p.trace = traceText(ctx, v);
    p.marks = v.graph.marks.size();
    p.traceCount = v.graph.trace.size();
    p.tableRows = v.table.size();
    p.tableRow = v.tableRow;
    p.cpd = v.cpdIndex >= 0 && v.cpdIndex < static_cast<int>(v.cpd.size()) ? "CPD=" + fin::dateText(v.cpd[static_cast<std::size_t>(v.cpdIndex)]) : std::string();
    p.bottom = v.bottomText;
    const char* labels[6]{};
    v.shell.fkeys.labels(ctx.shift(), labels);
    for (int i = 0; i < 6; ++i) p.fkeys[static_cast<std::size_t>(i)] = labels[i] ? labels[i] : "";
    p.indicator = indicator(ctx);
    p.background = !v.background.empty();
    return p;
}
std::string FinancialApp::indicator(Context& ctx) const {
    if (!v_) return {};
    const fin::Settings& s = ctx.ws.financial.set;
    const Page pg = ctx.ws.financial.page;
    const char* days = s.days360 ? "360" : "365";
    switch (pg) {
    case Page::Compound: case Page::Amort: return s.begin ? "\xE2\x86\x92" "Bgn" : "\xE2\x86\x92" "End";
    case Page::Simple: case Page::Days: return days;
    case Page::Bond: return std::string(s.semi ? "Semi " : "Annu ") + days;
    default: return {};
    }
}

void FinancialApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    fin::State& s = st(ctx);
    if (v.files.active()) {
        if (v.files.key(ev) != 1) return;
        if (v.files.purpose() == TypedFileMenu::Purpose::Open) {
            const auto data = v.files.load(ctx, v.files.file());
            fin::FileData f;
            if (!fin::decodeFile(data.data(), data.size(), f)) throw MathError("Data ERROR: file Financial danneggiato");
            f.state.page = Page::Menu;
            f.state.menuScreen = s.menuScreen;
            st(ctx) = f.state;
            storeTvm(ctx, f.tvm);
            adoptPendingCash(ctx);
            toMenu(ctx, v);
        } else {
            v.files.save(ctx, v.files.file(), fin::encodeFile({s, tvmOf(ctx)}));
            ctx.toast("Salvato " + v.files.file());
        }
        return;
    }
    const bool modal = v.shell.modalKey(ev, [](int, bool) {},
        [&](int tag) {
            const std::string text = v.shell.ask.text();
            if (text.empty()) return;
            const double value = evalNumber(ctx, text);
            auto whole = [&](double lo, double hi, const char* what) {
                if (!(value >= lo && value <= hi) || value != std::floor(value)) throw MathError(std::string("Argument ERROR: ") + what);
                return static_cast<int>(value);
            };
            switch (tag) {
            case AskMonth:
                v.pendingDate.m = whole(1, 12, "mese 1-12");
                v.shell.ask.open("Input a Date  ...Day  D[1~31]:", AskDay);
                return;
            case AskDay:
                v.pendingDate.d = whole(1, 31, "giorno 1-31");
                v.shell.ask.open("Input a Date  ...Year  Y[1901~2099]:", AskYear);
                return;
            case AskYear: {
                v.pendingDate.y = whole(fin::DaysMinYear, fin::DaysMaxYear, "anno 1901-2099");
                fin::Date& d = s.page == Page::Bond ? (v.dateField == 0 ? s.b1 : s.b2) : (v.dateField == 0 ? s.d1 : s.d2);
                d = v.pendingDate;
                ctx.markDirty();
                const int row = v.form.selected;
                fillPage(ctx, v);
                v.form.selected = std::min(row + 1, static_cast<int>(v.form.fields.size()) - 1);
                return;
            }
            case AskList: {
                s.cashList = static_cast<std::uint8_t>(whole(1, 26, "List 1-26"));
                ctx.markDirty();
                fillPage(ctx, v);
                v.form.selected = 1;
                return;
            }
            default: return;
            }
        },
        [&](int tag, int choice) {
            if (choice < 0) return;
            switch (tag) {
            case MenuFile: if (choice == 0) v.files.openList(ctx); else v.files.openSaveAs(ctx, ""); return;
            case MenuColor: s.set.color = static_cast<fin::Color>(choice % static_cast<int>(fin::Color::Count)); ctx.markDirty(); return;
            case MenuOptnResult: {
                for (const fin::Line& l : v.result.lines)
                    if (!l.isDate) { ctx.ws.memory.setAnswer(l.value); ctx.markDirty(); ctx.toast(l.name + " \xE2\x86\x92 Ans"); return; }
                return;
            }
            default: return;
            }
        });
    if (modal) return;
    // SHIFT MENU: SET UP (7-2) da ogni schermata della modalita'.
    if (ev.is(Key::Setup) && screen(v) != ScrSetup && !v.form.editing()) {
        if (screen(v) == ScrInput) applyPage(ctx, v);
        fillSetup(ctx, v);
        v.shell.screens.push(ScrSetup);
        barFor(ctx, v);
        return;
    }
    switch (screen(v)) {
    case ScrMenu: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        if (a == ActNext) { s.menuScreen = s.menuScreen ? 0 : 1; ctx.markDirty(); barFor(ctx, v); return; }
        if (a >= ActPage) { toInput(ctx, v, static_cast<Page>(a - ActPage), false); return; }
        const int count = s.menuScreen ? 4 : 5;
        if (ev.key == Key::Char && ev.ch >= '1' && ev.ch < '1' + count) { toInput(ctx, v, kMenuPages[s.menuScreen][ev.ch - '1'], false); return; }
        switch (ev.key) {
        case Key::Up: case Key::Down: {
            // ↑/↓ scorrono le righe delle due schermate (Q1); la riga e' inputRow finche' non si entra.
            const int total = 9;
            int pos = (s.menuScreen ? 5 : 0) + v.inputRow % 5;
            pos = (pos + (ev.key == Key::Down ? 1 : total - 1)) % total;
            s.menuScreen = pos >= 5 ? 1 : 0;
            v.inputRow = pos % 5;
            ctx.markDirty();
            barFor(ctx, v);
            return;
        }
        case Key::Exe: toInput(ctx, v, kMenuPages[s.menuScreen][std::min(v.inputRow, count - 1)], false); return;
        case Key::Optn: v.shell.showMenu("FILE", {"OPEN", "SAVE\xC2\xB7" "AS"}, MenuFile); return;
        case Key::Exit: ctx.home(); return;
        default: return;
        }
    }
    case ScrInput: {
        if (v.form.editing()) { (void)v.form.key(ctx, ev); if (!v.form.editing()) applyPage(ctx, v); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        if (a > 0 && a < C(Calc::Count)) { calculate(ctx, v, static_cast<Calc>(a)); return; }
        if (a == ActToAmort || a == ActToCompound) { applyPage(ctx, v); toInput(ctx, v, a == ActToAmort ? Page::Amort : Page::Compound, false); return; }
        if (a == ActList) { v.shell.ask.open("Csh = List n  [1~26]:", AskList); return; }
        if (a == ActListEdit) { applyPage(ctx, v); setupGrid(ctx, v); v.shell.screens.push(ScrList); barFor(ctx, v); return; }
        const int row = v.form.selected;
        if (isDateField(s.page, row) && (ev.is(Key::Exe) || (ev.key == Key::Char && std::isdigit(static_cast<unsigned char>(ev.ch))))) {
            // «Input a Date» (7-14): mese, giorno, anno con EXE dopo ognuno.
            v.dateField = row;
            v.pendingDate = fin::Date{};
            v.shell.ask.open("Input a Date  ...Month  M[1~12]:", AskMonth, ev.key == Key::Char ? ev.ch : 0);
            return;
        }
        if (isListField(s.page, row) && (ev.is(Key::Exe) || ev.key == Key::Char)) {
            v.shell.ask.open("Csh = List n  [1~26]:", AskList, ev.key == Key::Char && std::isdigit(static_cast<unsigned char>(ev.ch)) ? ev.ch : 0);
            return;
        }
        if (ev.is(Key::Exit)) {
            if (v.shell.fkeys.inSubmenu()) { v.shell.fkeys.back(); return; }
            applyPage(ctx, v);
            toMenu(ctx, v);
            return;
        }
        (void)v.form.key(ctx, ev);
        v.inputRow = v.form.selected;
        if (!v.form.editing()) applyPage(ctx, v);
        return;
    }
    case ScrResult: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActRepeat || ev.is(Key::Exit)) { toInput(ctx, v, s.page, true); return; }
        if (a == ActToAmort || a == ActToCompound) { toInput(ctx, v, a == ActToAmort ? Page::Amort : Page::Compound, false); return; }
        if (a == ActGraph && fin::hasGraph(s.last)) { openGraph(ctx, v); return; }
        if (a == ActTable && s.page == Page::Depr) {
            const Calc c = s.last;
            const fin::Depr m = c == Calc::SL ? fin::Depr::SL : c == Calc::SYD ? fin::Depr::SYD : c == Calc::DB ? fin::Depr::DB : fin::Depr::FP;
            v.table = fin::depreciationTable(m, s.dprN, s.dprI, s.dprPV, s.dprFV, s.dprY1);
            v.tableRow = std::clamp(static_cast<int>(s.dprJ) - 1, 0, static_cast<int>(v.table.size()) - 1);
            v.shell.screens.push(ScrTable);
            barFor(ctx, v);
            return;
        }
        if (a == ActMemo && s.page == Page::Bond) {
            v.cpd = fin::couponDates(s.b1, s.b2, s.set.semi);
            v.cpdIndex = -1;
            v.shell.screens.push(ScrMemo);
            barFor(ctx, v);
            return;
        }
        if (ev.is(Key::Optn)) { v.shell.showMenu("OPTN", {"\xE2\x86\x92" "Ans"}, MenuOptnResult); return; }
        return;
    }
    case ScrTable: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActRepeat) { toInput(ctx, v, s.page, true); return; }
        if (a == ActGraph) { openGraph(ctx, v); return; }
        const int n = static_cast<int>(v.table.size());
        if (ev.is(Key::Up) && n) { v.tableRow = (v.tableRow + n - 1) % n; return; }
        if (ev.is(Key::Down) && n) { v.tableRow = (v.tableRow + 1) % n; return; }
        if (ev.is(Key::Exit)) { v.shell.screens.pop(); barFor(ctx, v); return; }
        return;
    }
    case ScrMemo: {
        if (ev.is(Key::Exe) && !s.set.days360 && !v.cpd.empty()) {
            // EXE: le date delle cedole dal rimborso all'acquisto, poi di nuovo MEMO (7-20, solo 365).
            v.cpdIndex = v.cpdIndex + 1 >= static_cast<int>(v.cpd.size()) ? -1 : v.cpdIndex + 1;
            return;
        }
        if (ev.is(Key::Exit)) { v.cpdIndex = -1; v.shell.screens.pop(); barFor(ctx, v); return; }
        return;
    }
    case ScrList: {
        if (v.grid.editing()) { (void)v.grid.key(ctx, ev); return; }
        if (ev.is(Key::Exit)) { v.shell.screens.pop(); barFor(ctx, v); fillPage(ctx, v); return; }
        (void)v.grid.key(ctx, ev);
        return;
    }
    case ScrSetup: {
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActOk || ev.is(Key::Exit)) {
            applySetup(ctx, v);
            v.shell.screens.pop();
            barFor(ctx, v);
            if (screen(v) == ScrInput) fillPage(ctx, v);
            if (screen(v) == ScrGraph) loadBackground(ctx, v);
            return;
        }
        (void)v.form.key(ctx, ev);
        return;
    }
    case ScrGraph: break;
    default: return;
    }
    // ---- schermata del grafico (7-2): TRACE, FORMAT; niente Zoom, Scroll, Sketch, V-Window
    if (ctx.shift() && ev.isChar('5')) {
        std::vector<std::string> colors;
        for (int k = 0; k < static_cast<int>(fin::Color::Count); ++k) colors.emplace_back(fin::colorName(static_cast<fin::Color>(k)));
        v.shell.showMenu("FORMAT (Graph Color)", std::move(colors), MenuColor);
        v.shell.menu.selected = static_cast<int>(s.set.color);
        return;
    }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == ActTrace && !v.graph.trace.empty()) { v.trace = 0; return; }
    const int n = static_cast<int>(v.graph.trace.size());
    if (v.trace >= 0 && n) {
        if (ev.is(Key::Right)) { v.trace = (v.trace + 1) % n; return; }
        if (ev.is(Key::Left)) { v.trace = (v.trace + n - 1) % n; return; }
        if (ev.is(Key::Exit)) { v.trace = -1; return; }
    }
    if (ev.is(Key::Exit)) { toInput(ctx, v, s.page, true); return; }   // FN-17: all'inserimento
}

// ---------------------------------------------------------------- disegno
namespace {
void drawHeader(Context& ctx, const FinancialApp& app, gfx::Canvas& c, const std::string& title) {
    drawModeHeader(c, title);
    const std::string ind = app.indicator(ctx);
    if (!ind.empty()) ui::textRight(c, ui::ScreenW - 4, ui::ContentTop + 2, ind.c_str(), Ink, font::Face::Small);
}
void drawMenu(Context& ctx, const V& v, gfx::Canvas& c) {
    const int scr = st(ctx).menuScreen;
    int y = ui::ContentTop + 22;
    for (int i = 0; i < 5; ++i, y += 24) {
        const char* row = kMenuRows[scr][i];
        if (!row) continue;
        const bool on = i == v.inputRow % 5;
        if (on) c.rect(0, y - 2, ui::ScreenW, 22, SelectSoft, true);
        ui::text(c, 8, y + 2, row, Ink);
    }
    ui::text(c, 8, y + 26, "F6:Next Page", Ink);
}
void drawLines(Context& ctx, const V& v, gfx::Canvas& c) {
    int y = ui::ContentTop + 22;
    for (const fin::Line& l : v.result.lines) {
        const std::string t = l.name + "=" + (l.isDate ? fin::dateText(l.date) : fmt(ctx, l.value));
        ui::textFit(c, 8, y, t, ui::ScreenW - 16, Ink);
        y += 22;
    }
}
void drawTable(Context& ctx, V& v, gfx::Canvas& c) {
    const fin::State& s = st(ctx);
    const char* method = s.last == Calc::SL ? "SL" : s.last == Calc::SYD ? "SYD" : s.last == Calc::DB ? "DB" : "FP";
    const int top = ui::ContentTop + 20, rowH = 18, x0 = 8, x1 = 70, x2 = 200;
    ui::text(c, x0 + 8, top, "j", Ink, font::Face::Small);
    ui::text(c, x1 + 40, top, method, Error, font::Face::Small);
    ui::text(c, x2 + 40, top, "RDV", Select, font::Face::Small);
    const int visible = 11;
    const int n = static_cast<int>(v.table.size());
    const int first = std::clamp(v.tableRow - visible + 1, 0, std::max(0, n - visible));
    for (int i = first, y = top + rowH; i < n && i < first + visible; ++i, y += rowH) {
        const bool on = i == v.tableRow;
        if (on) c.rect(0, y - 1, ui::ScreenW, rowH, SelectSoft, true);
        const fin::DeprRow& r = v.table[static_cast<std::size_t>(i)];
        ui::text(c, x0 + 8, y, std::to_string(i + 1).c_str(), Ink, font::Face::Small);
        ui::textRight(c, x2 - 10, y, graphview::shortNumber(r.amount).c_str(), Error, font::Face::Small);
        ui::textRight(c, ui::ScreenW - 10, y, graphview::shortNumber(r.rdv).c_str(), Select, font::Face::Small);
    }
    if (n) {
        const fin::DeprRow& r = v.table[static_cast<std::size_t>(v.tableRow)];
        v.bottomText = std::string(method) + "=" + fmt(ctx, r.amount) + "  RDV=" + fmt(ctx, r.rdv);
        ui::textRight(c, ui::ScreenW - 6, ui::ContentBottom - 18, v.bottomText.c_str(), Ink, font::Face::Small);
    }
}
void drawMemo(Context& ctx, V& v, gfx::Canvas& c) {
    const fin::State& s = st(ctx);
    if (v.cpdIndex >= 0 && v.cpdIndex < static_cast<int>(v.cpd.size())) {
        v.bottomText = "CPD=" + fin::dateText(v.cpd[static_cast<std::size_t>(v.cpdIndex)]);
        ui::text(c, 8, ui::ContentTop + 22, v.bottomText.c_str(), Ink);
        return;
    }
    const fin::BondDays b = fin::bondDays(s.b1, s.b2, s.set.semi, s.set.days360);
    const std::string rows[] = {"PRD=" + std::to_string(b.prd), "N  =" + std::to_string(b.n), "A  =" + fmt(ctx, b.a), "B  =" + fmt(ctx, b.b),
                                "D  =" + fmt(ctx, b.d)};
    const std::uint16_t cols[] = {Error, graphview::lineColor(2), graphview::lineColor(5), graphview::lineColor(6), graphview::lineColor(3)};
    int y = ui::ContentTop + 22;
    for (int i = 0; i < 5; ++i, y += 22) ui::text(c, 8, y, rows[i].c_str(), cols[i]);
    // schema delle date (A, B, D tra la cedola precedente e la seguente), disegnato da noi
    const int base = y + 30, l = 30, r = ui::ScreenW - 30;
    c.hLine(l, base, r - l, Ink);
    const double frac = b.d > 0 ? b.a / b.d : 0;
    const int m = l + static_cast<int>(std::lround(frac * (r - l)));
    c.vLine(l, base - 8, 16, Ink);
    c.vLine(r, base - 8, 16, Ink);
    c.vLine(m, base - 12, 24, Error);
    ui::text(c, l + 2, base + 10, "A", graphview::lineColor(5), font::Face::Small);
    ui::text(c, m + 4, base + 10, "B", graphview::lineColor(6), font::Face::Small);
    ui::text(c, m - 6, base - 26, "d1", Error, font::Face::Small);
    v.bottomText = rows[0];
}
void drawGraph(Context& ctx, V& v, gfx::Canvas& c) {
    const fin::Graph& g = v.graph;
    const gfx::Rect pane = graphview::paneRect(graphview::Pane::Full);
    ViewWindow w;
    w.xmin = g.xmin; w.xmax = g.xmax; w.xscl = 1; w.ymin = g.ymin; w.ymax = g.ymax; w.yscl = 1;
    const graph::Viewport vp = graphview::viewport(w, graphview::Pane::Full);
    const GraphSettings& gs = ctx.ws.graph.settings;
    c.setClip(pane);
    if (!v.background.empty()) {
        const int fade = gs.fade;
        pict::forEachSpan(v.background, [&](int x, int y, int n, std::uint16_t col) {
            if (y >= pane.h) return;
            c.hLine(pane.x + x, pane.y + y, n, fade ? gfx::Canvas::blend(0xFFFF, col, static_cast<std::uint8_t>(fade * 255 / 100)) : col);
        });
    }
    // assi del tempo e delle somme (Axes, Grid e Dual Screen non valgono in Financial, 7-2)
    const int ay = static_cast<int>(std::lround(std::clamp(vp.screenY(0), double(pane.y), double(pane.y + pane.h - 1))));
    const int ax = static_cast<int>(std::lround(std::clamp(vp.screenX(0), double(pane.x), double(pane.x + pane.w - 1))));
    c.hLine(pane.x, ay, pane.w, Ink);
    c.vLine(ax, pane.y, pane.h, Ink);
    if (gs.label) {
        ui::text(c, pane.x + 8, pane.y + 20, "CASH", Ink, font::Face::Small);
        ui::textRight(c, pane.x + pane.w - 8, std::min(ay + 6, pane.y + pane.h - 16), "TIME", Ink, font::Face::Small);
    }
    const std::uint16_t col = graphview::lineColor(graphColor(st(ctx).set.color));
    const std::uint16_t red = graphview::lineColor(1);
    const graphview::Pen dot = graphview::penFor(LineStyle::Dot, false);
    const fin::Mark* prev = nullptr;
    for (const fin::Mark& m : g.marks) {
        const int sx = static_cast<int>(std::lround(vp.screenX(m.t)));
        const int sy = static_cast<int>(std::lround(std::clamp(vp.screenY(m.v), double(pane.y), double(pane.y + pane.h - 1))));
        switch (m.kind) {
        case fin::Mark::Bar:
            c.vLine(sx, std::min(ay, sy), std::abs(sy - ay) + 1, col);
            c.vLine(sx + 1, std::min(ay, sy), std::abs(sy - ay) + 1, col);
            break;
        case fin::Mark::Square: c.rect(sx - 3, sy - 3, 7, 7, red, false); c.rect(sx - 2, sy - 2, 5, 5, red, false); break;
        case fin::Mark::Point:
            if (prev && g.joined) graphview::mathSegment(c, vp, prev->t, prev->v, m.t, m.v, dot, col);
            prev = &m;
            break;
        }
    }
    v.bottomText.clear();
    if (v.trace >= 0 && v.trace < static_cast<int>(g.trace.size())) {
        const fin::TraceItem& it = g.trace[static_cast<std::size_t>(v.trace)];
        const int sx = static_cast<int>(std::lround(vp.screenX(it.t))), sy = static_cast<int>(std::lround(vp.screenY(it.v)));
        c.hLine(sx - 5, sy, 11, graphview::lineColor(3));
        c.vLine(sx, sy - 5, 11, graphview::lineColor(3));
        v.bottomText = traceText(ctx, v);
        const int lines = it.count + (it.dateItem ? 1 : 0);
        const int top = pane.y + pane.h - 14 * lines - 2;
        c.rect(pane.x, top, pane.w, 14 * lines + 2, Bg, true);
        int y = top + 1;
        if (it.dateItem) { ui::text(c, pane.x + 4, y, fin::dateText(it.date).c_str(), Ink, font::Face::Small); y += 14; }
        for (int k = 0; k < it.count; ++k, y += 14) {
            const std::string t = std::string(it.name[static_cast<std::size_t>(k)]) + "=" + fmt(ctx, it.value[static_cast<std::size_t>(k)]);
            ui::text(c, pane.x + 4, y, t.c_str(), Ink, font::Face::Small);
        }
    }
    c.resetClip();
}
} // namespace

void FinancialApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "FINANCIAL");
    const fin::State& s = st(ctx);
    const std::string title = kPageTitle[static_cast<int>(s.page) % 10];
    switch (screen(v)) {
    case ScrMenu: drawHeader(ctx, *this, c, s.menuScreen ? "Financial(2/2)" : "Financial(1/2)"); drawMenu(ctx, v, c); break;
    case ScrInput: drawHeader(ctx, *this, c, title); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case ScrResult: drawHeader(ctx, *this, c, title); drawLines(ctx, v, c); break;
    case ScrTable: drawHeader(ctx, *this, c, title); drawTable(ctx, v, c); break;
    case ScrMemo: drawHeader(ctx, *this, c, title); drawMemo(ctx, v, c); break;
    case ScrList: drawHeader(ctx, *this, c, listText(s.cashList) + " (Csh)"); v.grid.draw(ctx, c, ui::ContentTop + 18, ui::ContentBottom); break;
    case ScrSetup: drawModeHeader(c, "SET UP (Financial)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case ScrGraph: drawGraph(ctx, v, c); break;
    default: break;
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.files.draw(c);
}
} // namespace fx::app
