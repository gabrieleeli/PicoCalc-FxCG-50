// STATISTICS della Pimoroni Pico Plus 2 W (v1.18.0): parita' con il capitolo 6
// del manuale fx-CG50 (descrizione del comportamento, nessun codice o testo
// copiato). Tabella delle voci e decisioni: docs/reports/ANALISI_FONTI_v1.18.0.md.
//
//  * editor di List 1-26 su tre pagine di tasti: GRAPH CALC TEST INTR DIST /
//    SRT-A SRT-D DEL DEL-ALL INS / ADD JUMP COLOR FILE CSV; riga SUB, testa
//    della lista con la formula (ricalcolo automatico, Circular ERROR);
//  * StatGraph1-3 (SET, SELECT, DefG), 20 tipi di grafico, Stat Wind, TRACE,
//    V-Window, CALC dal grafico (stat_plot.cpp per il disegno);
//  * CALC 1-VAR, 2-VAR, REG (12 regressioni) con SET, residui (Resid List),
//    COPY nell'elenco delle relazioni di GRAPH e DRAW;
//  * TEST, INTR, DIST con Data List/Variable, Save Res, CALC e DRAW;
//  * SET UP della modalita'; i lavori lunghi in step::Task con AC ("Break").
#include "apps.hpp"
#include "csv_io.hpp"
#include "dist_core.hpp"
#include "stat_engine.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <memory>

namespace fx::app {
using namespace ui::theme;
using stats::GraphType;
using stats::Reg;
using Screen = StatisticsApp::Screen;

namespace {
// ---------------------------------------------------------------- azioni dei tasti
enum Act : int {
    ActSrtA = 1, ActSrtD, ActDel, ActDelAll, ActIns, ActAdd, ActColor, ActFile, ActJumpTop, ActJumpBottom, ActJumpRow, ActPcal,
    ActCsvLoad, ActCsvLoadAll, ActCsvSave, ActCsvSet,
    ActGraph1, ActGraph2, ActGraph3, ActSelect, ActGraphSet,
    Act1Var, Act2Var, ActCalcSet,
    ActCopy, ActDraw, ActTrace, ActVWin, ActCalcRun,
    ActGph1, ActGph2, ActGph3, ActDefG,
    ActOn, ActOff,
    ActYcal, ActStatValue, ActPValue, ActMat, ActShowMat,
#if FXAI_MODE_SPREADSHEET
    ActCell, ActOne, ActColon,
#endif
    ActRegBase = 100,       // + Reg
    ActTestBase = 200,      // + TestKind
    ActDistBase = 300,      // + indice di dist::Kind
};
enum TestKind : int { TZ1S = 0, TZ2S, TZ1P, TZ2P, TT1S, TT2S, TTReg, TChiGof, TChi2W, TF2S, TAnova, IZ1S, IZ2S, IZ1P, IZ2P, IT1S, IT2S, TestKindCount };
const char* const kTestTitles[TestKindCount] = {
    "1-Sample ZTest", "2-Sample ZTest", "1-Prop ZTest", "2-Prop ZTest", "1-Sample tTest", "2-Sample tTest", "LinearReg tTest",
    "\xCF\x87\xC2\xB2 GOF Test", "\xCF\x87\xC2\xB2 2-way Test", "2-Sample FTest", "ANOVA",
    "1-Sample ZInterval", "2-Sample ZInterval", "1-Prop ZInterval", "2-Prop ZInterval", "1-Sample tInterval", "2-Sample tInterval"};
constexpr int reg(Reg r) { return ActRegBase + static_cast<int>(r); }
constexpr int test(TestKind t) { return ActTestBase + static_cast<int>(t); }
constexpr int distAct(dist::Family f, dist::Func fn) { return ActDistBase + static_cast<int>(f) * 3 + static_cast<int>(fn); }

// ---------------------------------------------------------------- barre F1-F6
// Regressioni (CALC › REG e CALC dal grafico): X › ax+b / a+bx, Exp › ae^bx / ab^x.
const FKeyPage kXPage{{{"ax+b", reg(Reg::LinearAx)}, {"a+bx", reg(Reg::LinearA)}, {}, {}, {}, {}}};
const FKeyMenu kXMenu{&kXPage, 1, nullptr};
const FKeyPage kExpPage{{{"ae^bx", reg(Reg::ExpE)}, {"ab^x", reg(Reg::ExpAb)}, {}, {}, {}, {}}};
const FKeyMenu kExpMenu{&kExpPage, 1, nullptr};
const FKeyPage kRegPages[] = {
    {{{"X", -1, &kXMenu}, {"Med", reg(Reg::MedMed)}, {"X\xC2\xB2", reg(Reg::Quad)}, {"X\xC2\xB3", reg(Reg::Cubic)}, {"X\xE2\x81\xB4", reg(Reg::Quart)}, {}}},
    {{{"Log", reg(Reg::Log)}, {"Exp", -1, &kExpMenu}, {"Pwr", reg(Reg::Power)}, {"Sin", reg(Reg::Sin)}, {"Lgst", reg(Reg::Logistic)}, {}}}};
const FKeyMenu kRegMenu{kRegPages, 2, nullptr};
const FKeyPage kCalcPage{{{"1-VAR", Act1Var}, {"2-VAR", Act2Var}, {"REG", -1, &kRegMenu}, {}, {}, {"SET", ActCalcSet}}};
const FKeyMenu kCalcMenu{&kCalcPage, 1, nullptr};
const FKeyPage kGraphPage{{{"GRAPH1", ActGraph1}, {"GRAPH2", ActGraph2}, {"GRAPH3", ActGraph3}, {"SELECT", ActSelect}, {}, {"SET", ActGraphSet}}};
const FKeyMenu kGraphMenu{&kGraphPage, 1, nullptr};
const FKeyPage kZTestPage{{{"1-SMPL", test(TZ1S)}, {"2-SMPL", test(TZ2S)}, {"1-PROP", test(TZ1P)}, {"2-PROP", test(TZ2P)}, {}, {}}};
const FKeyMenu kZTestMenu{&kZTestPage, 1, nullptr};
const FKeyPage kTTestPage{{{"1-SMPL", test(TT1S)}, {"2-SMPL", test(TT2S)}, {"REG", test(TTReg)}, {}, {}, {}}};
const FKeyMenu kTTestMenu{&kTTestPage, 1, nullptr};
const FKeyPage kChiPage{{{"GOF", test(TChiGof)}, {"2WAY", test(TChi2W)}, {}, {}, {}, {}}};
const FKeyMenu kChiMenu{&kChiPage, 1, nullptr};
const FKeyPage kTestPage{{{"Z", -1, &kZTestMenu}, {"t", -1, &kTTestMenu}, {"CHI", -1, &kChiMenu}, {"F", test(TF2S)}, {"ANOVA", test(TAnova)}, {}}};
const FKeyMenu kTestMenu{&kTestPage, 1, nullptr};
const FKeyPage kZIntPage{{{"1-SMPL", test(IZ1S)}, {"2-SMPL", test(IZ2S)}, {"1-PROP", test(IZ1P)}, {"2-PROP", test(IZ2P)}, {}, {}}};
const FKeyMenu kZIntMenu{&kZIntPage, 1, nullptr};
const FKeyPage kTIntPage{{{"1-SMPL", test(IT1S)}, {"2-SMPL", test(IT2S)}, {}, {}, {}, {}}};
const FKeyMenu kTIntMenu{&kTIntPage, 1, nullptr};
const FKeyPage kIntrPage{{{"Z", -1, &kZIntMenu}, {"t", -1, &kTIntMenu}, {}, {}, {}, {}}};
const FKeyMenu kIntrMenu{&kIntrPage, 1, nullptr};
using dist::Family;
using dist::Func;
#define FXAI_DIST_MENU(NAME, FAM, L1, L2, L3)                                                                       \
    const FKeyPage kD##NAME##Page{{{L1, distAct(Family::FAM, Func::PD)}, {L2, distAct(Family::FAM, Func::CD)},      \
                                   {L3, distAct(Family::FAM, Func::Inv)}, {}, {}, {}}};                            \
    const FKeyMenu kD##NAME##Menu{&kD##NAME##Page, 1, nullptr};
FXAI_DIST_MENU(Norm, Normal, "Npd", "Ncd", "InvN")
FXAI_DIST_MENU(T, T, "tpd", "tcd", "Invt")
FXAI_DIST_MENU(Chi, Chi, "Cpd", "Ccd", "InvC")
FXAI_DIST_MENU(F, F, "Fpd", "Fcd", "InvF")
FXAI_DIST_MENU(Bin, Binomial, "Bpd", "Bcd", "InvB")
FXAI_DIST_MENU(Poi, Poisson, "Ppd", "Pcd", "InvP")
FXAI_DIST_MENU(Geo, Geometric, "Gpd", "Gcd", "InvG")
FXAI_DIST_MENU(Hyp, Hypergeometric, "Hpd", "Hcd", "InvH")
#undef FXAI_DIST_MENU
const FKeyPage kDistPages[] = {
    {{{"NORM", -1, &kDNormMenu}, {"t", -1, &kDTMenu}, {"CHI", -1, &kDChiMenu}, {"F", -1, &kDFMenu}, {"BINOMIAL", -1, &kDBinMenu}, {}}},
    {{{"POISSON", -1, &kDPoiMenu}, {"GEO", -1, &kDGeoMenu}, {"H.GEO", -1, &kDHypMenu}, {}, {}, {}}}};
const FKeyMenu kDistMenu{kDistPages, 2, nullptr};
const FKeyPage kJumpPage{{{"TOP", ActJumpTop}, {"BOTTOM", ActJumpBottom}, {"ROW", ActJumpRow}, {}, {}, {}}};
const FKeyMenu kJumpMenu{&kJumpPage, 1, nullptr};
// LOAD (3-18): LIST dalla cella del cursore, FILE al posto di tutte le liste.
const FKeyPage kCsvLoadPage{{{"LIST", ActCsvLoad}, {"FILE", ActCsvLoadAll}, {}, {}, {}, {}}};
const FKeyMenu kCsvLoadMenu{&kCsvLoadPage, 1, nullptr};
const FKeyPage kCsvPage{{{"LOAD", -1, &kCsvLoadMenu}, {"SAVE\xC2\xB7" "AS", ActCsvSave}, {"SET", ActCsvSet}, {}, {}, {}}};
const FKeyMenu kCsvMenu{&kCsvPage, 1, nullptr};
// E01: tre pagine dell'editor delle liste.
const FKeyPage kListPages[] = {
    {{{"GRAPH", -1, &kGraphMenu}, {"CALC", -1, &kCalcMenu}, {"TEST", -1, &kTestMenu}, {"INTR", -1, &kIntrMenu}, {"DIST", -1, &kDistMenu}, {}}},
    {{{"SRT-A", ActSrtA}, {"SRT-D", ActSrtD}, {"DEL", ActDel}, {"DEL-ALL", ActDelAll}, {"INS", ActIns}, {}}},
    {{{"ADD", ActAdd}, {"JUMP", -1, &kJumpMenu}, {"COLOR", ActColor}, {"FILE", ActFile}, {"CSV", -1, &kCsvMenu}, {}}}};
const FKeyMenu kListMenu{kListPages, 3, nullptr};
// Schermata del grafico: CALC (1-VAR, 2-VAR e regressioni sulle liste del grafico), TRACE, V-WIN.
const FKeyPage kGraphCalcPages[] = {
    {{{"1-VAR", Act1Var}, {"2-VAR", Act2Var}, {"X", -1, &kXMenu}, {"Med", reg(Reg::MedMed)}, {"X\xC2\xB2", reg(Reg::Quad)}, {}}},
    {{{"X\xC2\xB3", reg(Reg::Cubic)}, {"X\xE2\x81\xB4", reg(Reg::Quart)}, {"Log", reg(Reg::Log)}, {"Exp", -1, &kExpMenu}, {"Pwr", reg(Reg::Power)}, {}}},
    {{{"Sin", reg(Reg::Sin)}, {"Lgst", reg(Reg::Logistic)}, {}, {}, {}, {}}}};
const FKeyMenu kGraphCalcMenu{kGraphCalcPages, 3, nullptr};
const FKeyPage kPlotPage{{{"CALC", -1, &kGraphCalcMenu}, {"TRACE", ActTrace}, {"V-WIN", ActVWin}, {}, {}, {}}};
// v1.36.0 (6-26): SHIFT F5 G-SOLVE > Y-CAL sul grafico di una regressione.
const FKeyPage kYcalPage{{{"Y-CAL", ActYcal}, {}, {}, {}, {}, {}}};
const FKeyMenu kYcalMenu{&kYcalPage, 1, nullptr};
const FKeyPage kPlotShift{{{"TRACE", ActTrace}, {}, {"V-WIN", ActVWin}, {}, {"G-SOLVE", -1, &kYcalMenu}, {}}};
const FKeyMenu kPlotMenu{&kPlotPage, 1, &kPlotShift};
const FKeyPage kRegResultPage{{{}, {}, {}, {}, {"COPY", ActCopy}, {"DRAW", ActDraw}}};
const FKeyMenu kRegResultMenu{&kRegResultPage, 1, nullptr};
const FKeyPage kDrawPage{{{}, {}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kDrawMenu{&kDrawPage, 1, nullptr};
const FKeyPage kEmptyPage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kEmptyMenu{&kEmptyPage, 1, nullptr};
// v1.36.0: risultato del test chi^2 a due vie (6-42) e grafici dei test (6-34, 6-37, 6-40, 6-43, 6-45).
const FKeyPage kMatDrawPage{{{"\xE2\x96\xB6MAT", ActShowMat}, {}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kMatDrawMenu{&kMatDrawPage, 1, nullptr};
const FKeyPage kTestGraphPages[] = {{{{"Z", ActStatValue}, {"P", ActPValue}, {}, {}, {}, {}}}, {{{"T", ActStatValue}, {"P", ActPValue}, {}, {}, {}, {}}},
                                    {{{"CHI", ActStatValue}, {"P", ActPValue}, {}, {}, {}, {}}}, {{{"F", ActStatValue}, {"P", ActPValue}, {}, {}, {}, {}}}};
const FKeyMenu kTestGraphMenus[] = {{&kTestGraphPages[0], 1, nullptr}, {&kTestGraphPages[1], 1, nullptr}, {&kTestGraphPages[2], 1, nullptr}, {&kTestGraphPages[3], 1, nullptr}};
const FKeyPage kInteractionPage{{{"TRACE", ActTrace}, {}, {}, {}, {}, {}}};
const FKeyMenu kInteractionMenu{&kInteractionPage, 1, &kInteractionPage};
const FKeyPage kMatFormPage{{{"CALC", ActCalcRun}, {"\xE2\x96\xB6MAT", ActShowMat}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kMatFormMenu{&kMatFormPage, 1, nullptr};
const FKeyPage kFormPage{{{"CALC", ActCalcRun}, {}, {}, {}, {}, {"DRAW", ActDraw}}};
// v1.32.0 (6-52): grafico di una P.D, SHIFT F5 G-SOLVE > P-CAL.
const FKeyPage kPcalPage{{{"P-CAL", ActPcal}, {}, {}, {}, {}, {}}};
const FKeyMenu kPcalMenu{&kPcalPage, 1, nullptr};
const FKeyPage kDistShift{{{}, {}, {}, {}, {"G-SOLVE", -1, &kPcalMenu}, {}}};
const FKeyMenu kDistGraphMenu{&kEmptyPage, 1, &kDistShift};
const FKeyMenu kFormMenu{&kFormPage, 1, nullptr};
const FKeyPage kFormCalcPage{{{"CALC", ActCalcRun}, {}, {}, {}, {}, {}}};
const FKeyMenu kFormCalcMenu{&kFormCalcPage, 1, nullptr};
const FKeyPage kSetPage{{{"GPH1", ActGph1}, {"GPH2", ActGph2}, {"GPH3", ActGph3}, {}, {"DefG", ActDefG}, {}}};
const FKeyMenu kSetMenu{&kSetPage, 1, nullptr};
const FKeyPage kSelectPage{{{"On", ActOn}, {"Off", ActOff}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kSelectMenu{&kSelectPage, 1, nullptr};
#if FXAI_MODE_SPREADSHEET
// v1.29.0: SET con gli intervalli di celle (9-29, 9-30): F1 CELL modifica, F1 ":" mentre si
// scrive; per le frequenze F1 "1" e F2 CELL.
const FKeyPage kRangePage{{{"CELL", ActCell}, {}, {}, {}, {}, {}}};
const FKeyMenu kRangeMenu{&kRangePage, 1, nullptr};
const FKeyPage kFreqPage{{{"1", ActOne}, {"CELL", ActCell}, {}, {}, {}, {}}};
const FKeyMenu kFreqMenu{&kFreqPage, 1, nullptr};
const FKeyPage kNonePage{{{"None", ActOne}, {"CELL", ActCell}, {}, {}, {}, {}}};
const FKeyMenu kNoneMenu{&kNonePage, 1, nullptr};
const FKeyPage kColonPage{{{":", ActColon}, {}, {}, {}, {}, {}}};
const FKeyMenu kColonMenu{&kColonPage, 1, nullptr};
#endif

// ---------------------------------------------------------------- scelte dei moduli
std::vector<std::string> listNames(const char* none) {
    std::vector<std::string> v;
    if (none) v.emplace_back(none);
    for (int i = 1; i <= 26; ++i) v.push_back("List " + std::to_string(i));
    return v;
}
std::vector<std::string> matNames() {
    std::vector<std::string> v;
    for (char c = 'A'; c <= 'Z'; ++c) v.push_back(std::string("Mat ") + c);
    return v;
}
std::vector<std::string> paletteNames() {
    std::vector<std::string> v;
    for (std::uint8_t i = 0; i < stats::kPaletteColors; ++i) v.push_back(stats::paletteName(i));
    return v;
}
const char* const kOrdinals[] = {"Base", "Second", "Third", "Fourth", "Fifth", "Sixth"};
std::string tailChoice(const char* lhs, int tail, const char* rhs) {
    return std::string(lhs) + (tail == 1 ? "<" : tail == 2 ? ">" : "\xE2\x89\xA0") + rhs;
}
FormField tailField(const char* label, const char* lhs, const char* rhs, int choice) {
    return choiceField(label, {tailChoice(lhs, 0, rhs), tailChoice(lhs, 1, rhs), tailChoice(lhs, 2, rhs)}, choice);
}
// Verso del test dalla scelta (0 ≠, 1 <, 2 >) al segno del nucleo (0, -1, +1).
int tailOf(int choice) { return choice == 1 ? -1 : choice == 2 ? 1 : 0; }

// Lavoro di un solo passo (calcolo singolo della DIST, test): stesso percorso dei lavori lunghi.
class FnTask final : public step::Task {
public:
    explicit FnTask(std::function<void()> fn) : fn_(std::move(fn)) {}
    bool step(step::Budget&) override { fn_(); done_ = 1; return true; }
    std::size_t total() const override { return 1; }
    std::size_t done() const override { return done_; }
private:
    std::function<void()> fn_;
    std::size_t done_{0};
};
} // namespace
#if FXAI_MODE_SPREADSHEET
const FKeyMenu kStatGraphMenu{&kGraphPage, 1, nullptr};
const FKeyMenu kStatCalcMenu{&kCalcPage, 1, nullptr};
#if FXAI_MODE_PICTUREPLOT
const FKeyMenu kStatRegMenu{kRegPages, 2, nullptr};
#endif
bool isStatAction(int a) noexcept {
    return (a >= ActGraph1 && a <= ActGraphSet) || a == Act1Var || a == Act2Var || a == ActCalcSet || (a >= ActRegBase && a < ActRegBase + static_cast<int>(Reg::Count));
}
#endif

// ---------------------------------------------------------------- vista
struct StatisticsApp::View {
    ModeShell shell;
    FileDialog dialog;
    bool saving{false}, loadAll{false};         // CSV: LOAD > FILE
    Screen screen{Screen::Lists};
    std::vector<Screen> back;                   // schermate da cui si e' arrivati (EXIT)
    // editor delle liste
    int row{0}, col{0}, firstRow{0}, firstCol{0};
    bool editing{false};
    LineEditor editor{240};
    // SRT-A / SRT-D: domande in sequenza
    bool sortDesc{false};
    int sortCount{0};
    std::vector<int> sortLists;
    // risultati
    ResultList results;
    enum class Kind { None, OneVar, TwoVar, Reg, Outcome, Dist, DistList, Anova } kind{Kind::None};
    stats::Fit fit;
    std::vector<double> fitX, fitY, fitF;
    std::size_t fitXList{0}, fitYList{1};
    stats::Outcome outcome;
    stats::AnovaTable anova;
    dist::GraphModel distGraph;
    bool distPd{false};                                    // v1.32.0: grafico di una P.D (P-CAL)
    std::vector<double> testPoints;                        // v1.36.0: punti di F1 sul grafico di un test (due code: due)
    std::size_t testPoint{0};
    int testShow{0};                                       // 0 niente, 1 statistica, 2 p
    std::uint8_t testColor{0};                             // GphColor
    int traceA{-1}, traceB{0};                             // TRACE del grafico d'interazione
    MatrixEditorView matrix;                               // ▶MAT del test chi^2 a due vie
    // Y-CAL (6-26): 0 no, 1 scelta del grafico, 2 valori mostrati
    int ycal{0};
    std::size_t ycalPlot{0};
    double ycalX{0}, ycalY{0};
    dist::InverseCheck warning;                            // v1.32.0: WARNING delle inverse discrete (6-60)
    std::vector<std::string> graphLines;
    // grafici
    std::vector<statplot::Plot> plots;
    statplot::Window window;
    bool overlay{false};
    bool tracing{false};
    std::size_t tracePlot{0}, traceIndex{0};
    std::string traceLabel;
    std::vector<std::size_t> pendingDraw;       // grafici da disegnare dopo Start/Width
    std::size_t histGraph{0};
    std::uint8_t histAsked{0};                  // Start/Width gia' chiesti in questo DRAW (bit per StatGraph)
    // moduli
    Form form;
    int formKind{-1};                           // TestKind o ActDistBase + indice
    int setGraph{0};
    int builtData{-1}, builtMany{-1};           // Data e How Many con cui e' stato costruito il modulo
    std::map<std::string, std::pair<std::string, int>> remembered;   // valori dei moduli per etichetta
    SelectList copyList;
    // lavori lunghi
    step::Runner runner;
    std::unique_ptr<step::Task> task;
    std::function<void(Context&)> onDone;
    int askTag{0};
#if FXAI_MODE_SPREADSHEET
    StatSource* source{nullptr};                // v1.29.0: dati di un'altra modalita'
#endif
};

StatisticsApp::StatisticsApp() = default;
StatisticsApp::~StatisticsApp() = default;

namespace {
using View = StatisticsApp::View;
#if FXAI_MODE_SPREADSHEET
// v1.29.0: StatGraph, SET di CALC, risultati e dati: di Statistics o della sorgente.
stats::PlusState& stat(Context& ctx, View& v) { return v.source ? v.source->state() : ctx.ws.statistics; }
const std::array<std::vector<double>, 26>& data(Context& ctx, View& v) { return v.source ? v.source->lists() : ctx.ws.lists; }
std::string dataName(View& v, std::size_t i) { return v.source ? v.source->range(static_cast<int>(i)) : "List " + std::to_string(i + 1); }
#else
stats::PlusState& stat(Context& ctx, View&) { return ctx.ws.statistics; }
const std::array<std::vector<double>, 26>& data(Context& ctx, View&) { return ctx.ws.lists; }
std::string dataName(View&, std::size_t i) { return "List " + std::to_string(i + 1); }
#endif
const std::vector<double>* freqList(Context& ctx, View& v, std::uint8_t f) { return f == 0 ? nullptr : &data(ctx, v)[f - 1u]; }
void go(View& v, Screen s) { v.back.push_back(v.screen); v.screen = s; }
void barFor(View& v);
void goBack(View& v) {
    if (v.back.empty()) v.screen = Screen::Lists;
    else { v.screen = v.back.back(); v.back.pop_back(); }
    if (v.screen == Screen::Lists) v.back.clear();
    barFor(v);
}
// CALC e DRAW di un modulo: senza DRAW dove non c'e' un grafico (6-40, 6-44, 6-47, 6-58).
const FKeyMenu* formBar(int kind) {
    if (kind >= ActDistBase) return dist::continuous(dist::kindAt(static_cast<std::size_t>(kind - ActDistBase)).family) ? &kFormMenu : &kFormCalcMenu;
    if (kind == TChi2W) return &kMatFormMenu;
    return kind == TTReg || kind >= IZ1S ? &kFormCalcMenu : &kFormMenu;
}
void barFor(View& v) {
    switch (v.screen) {
    case Screen::Lists: v.shell.fkeys.set(&kListMenu); break;
    case Screen::Graph: v.shell.fkeys.set(&kPlotMenu); break;
    case Screen::Results:
        if (v.kind == View::Kind::Reg) v.shell.fkeys.set(&kRegResultMenu);
        else if (v.kind == View::Kind::Outcome && v.formKind == TChi2W) v.shell.fkeys.set(&kMatDrawMenu);
        else if ((v.kind == View::Kind::Outcome && v.outcome.curve != stats::Curve::None) || (v.kind == View::Kind::Dist && v.distGraph.available) ||
                 (v.kind == View::Kind::Anova && v.anova.twoWay)) v.shell.fkeys.set(&kDrawMenu);
        else v.shell.fkeys.set(&kEmptyMenu);
        break;
    case Screen::Form: v.shell.fkeys.set(formBar(v.formKind)); break;
    case Screen::Set: v.shell.fkeys.set(&kSetMenu); break;
    case Screen::Select: v.shell.fkeys.set(&kSelectMenu); break;
    case Screen::DistGraph:
        v.shell.fkeys.set(v.distPd ? &kDistGraphMenu : v.kind == View::Kind::Outcome && v.outcome.curve != stats::Curve::None ? &kTestGraphMenus[static_cast<int>(v.outcome.curve) - 1] : &kEmptyMenu);
        break;
    case Screen::Interaction: v.shell.fkeys.set(&kInteractionMenu); break;
    default: v.shell.fkeys.set(&kEmptyMenu); break;
    }
}

// ---------------------------------------------------------------- formule nella testa delle liste (E11)
// Liste citate da una formula ("List 3", "list12").
std::vector<int> referencedLists(const std::string& f) {
    std::vector<int> out;
    for (std::size_t i = 0; i + 4 <= f.size(); ++i) {
        if ((f[i] != 'L' && f[i] != 'l') || f.compare(i + 1, 3, "ist") != 0) continue;
        if (i > 0 && (std::isalnum(static_cast<unsigned char>(f[i - 1])) || f[i - 1] == '_')) continue;
        std::size_t j = i + 4;
        while (j < f.size() && f[j] == ' ') ++j;
        int n = 0, digits = 0;
        while (j < f.size() && std::isdigit(static_cast<unsigned char>(f[j])) && digits < 3) { n = n * 10 + (f[j] - '0'); ++j; ++digits; }
        if (digits && n >= 1 && n <= 26) out.push_back(n - 1);
    }
    return out;
}
// Ordine di calcolo delle liste con formula; false se c'e' un ciclo.
bool formulaOrder(const std::array<std::string, 26>& formulas, std::vector<int>& order) {
    std::array<int, 26> state{};                // 0 da visitare, 1 in corso, 2 fatto
    order.clear();
    std::function<bool(int)> visit = [&](int i) {
        if (state[static_cast<std::size_t>(i)] == 2) return true;
        if (state[static_cast<std::size_t>(i)] == 1) return false;
        state[static_cast<std::size_t>(i)] = 1;
        for (int d : referencedLists(formulas[static_cast<std::size_t>(i)]))
            if (!formulas[static_cast<std::size_t>(d)].empty() && !visit(d)) return false;
            else if (d == i) return false;
        state[static_cast<std::size_t>(i)] = 2;
        order.push_back(i);
        return true;
    };
    for (int i = 0; i < 26; ++i) if (!formulas[static_cast<std::size_t>(i)].empty() && !visit(i)) return false;
    return true;
}
std::vector<double> evaluateFormula(Context& ctx, const std::string& f) {
    const CalcValue cv = evaluateAny(*parseExpression(f), ctx.ws.evalContext());
    if (cv.type != ValueType::List) throw MathError("Argument ERROR: la formula della lista deve dare una lista");
    if (cv.complex()) throw MathError("Non-Real ERROR: lista con valori complessi");
    return cv.re;
}
// Ricalcola le liste con formula (dopo ogni modifica delle liste). strict: errori visibili.
void recalcFormulas(Context& ctx, bool strict) {
    auto& formulas = ctx.ws.statistics.listFormula;
    std::vector<int> order;
    if (!formulaOrder(formulas, order)) { if (strict) throw MathError("Circular ERROR: formula delle liste circolare"); return; }
    for (int i : order) {
        try {
            std::vector<double> v = evaluateFormula(ctx, formulas[static_cast<std::size_t>(i)]);
            if (ctx.ws.lists[static_cast<std::size_t>(i)] != v) { ctx.ws.setList(static_cast<std::size_t>(i), std::move(v)); ctx.markDirty(); }
        } catch (const MathError&) {
            if (strict) throw;
        }
    }
}
void setFormula(Context& ctx, int list, const std::string& text) {
    auto& f = ctx.ws.statistics.listFormula;
    if (text.empty()) { f[static_cast<std::size_t>(list)].clear(); ctx.markDirty(); return; }
    if (text.size() > stats::kFormulaMax) throw MathError("Argument ERROR: formula troppo lunga");
    std::array<std::string, 26> trial = f;
    trial[static_cast<std::size_t>(list)] = text;
    std::vector<int> order;
    if (!formulaOrder(trial, order)) throw MathError("Circular ERROR: la formula cita la propria lista");
    std::vector<double> v = evaluateFormula(ctx, text);              // errori della formula visibili subito
    ctx.ws.setList(static_cast<std::size_t>(list), std::move(v));
    f[static_cast<std::size_t>(list)] = text;
    ctx.markDirty();
    recalcFormulas(ctx, false);
}
// Una lista modificata a mano perde la formula (Q8).
void touchList(Context& ctx, int list) {
    auto& f = ctx.ws.statistics.listFormula[static_cast<std::size_t>(list)];
    if (!f.empty()) f.clear();
    ctx.markDirty();
    recalcFormulas(ctx, false);
}

// ---------------------------------------------------------------- editor (E02-E08)
#if FXAI_MODE_SPREADSHEET
// v1.29.0: i colori dei singoli dati (scritti da STORE di Spreadsheet) seguono le modifiche della lista.
void editColors(Context& ctx, int list, const std::function<void(std::vector<std::uint8_t>&)>& fn) {
    auto& all = ctx.ws.listDataColors;
    const auto it = all.find(static_cast<std::uint16_t>(ctx.ws.settings.listFile * 26 + list));
    if (it == all.end()) return;
    if (it->second.size() == ctx.ws.lists[static_cast<std::size_t>(list)].size()) fn(it->second);
    else it->second.clear();
    if (it->second.empty()) all.erase(it);
}
#endif
std::size_t lengthOf(Context& ctx, int c) { return ctx.ws.lists[static_cast<std::size_t>(c)].size(); }
void clampRow(Context& ctx, View& v) {
    if (v.row >= 0) v.row = std::min(v.row, static_cast<int>(lengthOf(ctx, v.col)));
}
void setCell(Context& ctx, View& v, double value) {
    auto& l = ctx.ws.lists[static_cast<std::size_t>(v.col)];
    const std::size_t r = static_cast<std::size_t>(v.row);
    if (r >= l.size()) ctx.ws.checkListLength(static_cast<std::size_t>(v.col), r + 1);
#if FXAI_MODE_SPREADSHEET
    if (r >= l.size()) editColors(ctx, v.col, [&](std::vector<std::uint8_t>& c) { c.resize(r + 1, 6); });   // un dato nuovo e' nero (3-6)
#endif
    if (r >= l.size()) l.resize(r + 1, 0.0);
    l[r] = value;
    touchList(ctx, v.col);
    ++v.row;
}
void deleteCell(Context& ctx, View& v) {
    auto& l = ctx.ws.lists[static_cast<std::size_t>(v.col)];
    if (v.row < 0 || static_cast<std::size_t>(v.row) >= l.size()) return;
#if FXAI_MODE_SPREADSHEET
    editColors(ctx, v.col, [&](std::vector<std::uint8_t>& c) { c.erase(c.begin() + v.row); });
#endif
    l.erase(l.begin() + v.row);
    touchList(ctx, v.col);
    clampRow(ctx, v);
}
void insertCell(Context& ctx, View& v, bool after) {
    auto& l = ctx.ws.lists[static_cast<std::size_t>(v.col)];
    ctx.ws.checkListLength(static_cast<std::size_t>(v.col), l.size() + 1);
    const std::size_t at = std::min(l.size(), static_cast<std::size_t>(std::max(0, v.row)) + (after && !l.empty() ? 1 : 0));
#if FXAI_MODE_SPREADSHEET
    editColors(ctx, v.col, [&](std::vector<std::uint8_t>& c) { c.insert(c.begin() + static_cast<long>(at), 6); });
#endif
    l.insert(l.begin() + static_cast<long>(at), 0.0);
    touchList(ctx, v.col);
    v.row = static_cast<int>(at);
}
// SRT-A / SRT-D: la lista base ordinata, le altre riordinate come lei (stabile).
void sortLists(Context& ctx, const std::vector<int>& lists, bool desc) {
    auto& L = ctx.ws.lists;
    const auto& base = L[static_cast<std::size_t>(lists.front())];
    for (int i : lists)
        if (L[static_cast<std::size_t>(i)].size() != base.size()) throw DimensionError("Dimension ERROR: liste da ordinare di lunghezza diversa");
    std::vector<std::size_t> idx(base.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return desc ? base[a] > base[b] : base[a] < base[b]; });
    std::vector<std::vector<double>> sorted;
#if FXAI_MODE_SPREADSHEET
    for (int i : lists) editColors(ctx, i, [&](std::vector<std::uint8_t>& c) { const std::vector<std::uint8_t> old = c; for (std::size_t k = 0; k < idx.size(); ++k) c[k] = old[idx[k]]; });
#endif
    for (int i : lists) {
        std::vector<double> s;
        for (std::size_t k : idx) s.push_back(L[static_cast<std::size_t>(i)][k]);
        sorted.push_back(std::move(s));
    }
    for (std::size_t k = 0; k < lists.size(); ++k) { L[static_cast<std::size_t>(lists[k])] = std::move(sorted[k]); ctx.ws.statistics.listFormula[static_cast<std::size_t>(lists[k])].clear(); }
    ctx.markDirty();
    recalcFormulas(ctx, false);
}
enum AskTag : int { AskSortCount = 1, AskSortList, AskJumpRow, AskFormula, AskPcal, AskYcal };
void askSortNext(View& v) {
    const std::size_t k = v.sortLists.size();
    const std::string q = v.sortCount == 1 ? "Select List  List No:" : std::string("Select ") + kOrdinals[k] + " List  List No:";
    v.shell.ask.open(q, AskSortList);
}
} // namespace

namespace {
// ---------------------------------------------------------------- lavori lunghi
void startTask(View& v, std::unique_ptr<step::Task> t, std::function<void(Context&)> done) {
    v.task = std::move(t);
    v.onDone = std::move(done);
    v.runner.reset();
    v.runner.start(*v.task, step::Runner::Config{200, 25});
    go(v, Screen::Running);
    barFor(v);
}
// Dalla schermata "in corso" a quella del risultato.
void leaveRunning(View& v) { if (v.screen == Screen::Running) { v.screen = v.back.empty() ? Screen::Lists : v.back.back(); if (!v.back.empty()) v.back.pop_back(); } }
void showResults(View& v) { leaveRunning(v); go(v, Screen::Results); barFor(v); }

// Save Res (Q12): i valori in colonna nella lista scelta (0 = None).
void saveRes(Context& ctx, int choice, const std::vector<double>& values) {
    if (choice <= 0 || values.empty()) return;
    ctx.ws.setList(static_cast<std::size_t>(choice - 1), values);
    ctx.ws.statistics.listFormula[static_cast<std::size_t>(choice - 1)].clear();
    ctx.markDirty();
}
void storeVars(Context& ctx, View& v, const std::vector<std::pair<std::uint8_t, double>>& vars) { stat(ctx, v).store(vars); ctx.markDirty(); }

// ---------------------------------------------------------------- CALC (C01-C05, R01-R18)
void showOneVar(Context& ctx, View& v, std::size_t xList, std::uint8_t freq) {
    const stats::OneVar o = stats::oneVarEx(data(ctx, v)[xList], freqList(ctx, v, freq), ctx.ws.statistics.quartiles);
    v.results.clear();
    v.results.title = "1-Variable  (" + dataName(v, xList) + ")";
    auto add = [&](const char* l, double x) { v.results.add(l, fmt(ctx, x)); };
    add("\xEE\x80\x81", o.mean); add("\xCE\xA3x", o.sum); add("\xCE\xA3x\xC2\xB2", o.sumSq); add("\xCF\x83x", o.popSd); add("sx", o.sampleSd); add("n", o.n);
    add("minX", o.min); add("Q1", o.q1); add("Med", o.median); add("Q3", o.q3); add("maxX", o.max);
    std::string modes;
    for (std::size_t i = 0; i < o.modes.size() && i < 4; ++i) { if (i) modes += ", "; modes += fmt(ctx, o.modes[i]); }
    if (o.modes.size() > 4) modes += ", ...";
    v.results.add("Mod", modes); add("Mod:n", static_cast<double>(o.modes.size())); add("Mod:F", o.modeCount);
    std::vector<std::pair<std::uint8_t, double>> vars;
    stats::oneVarVars(o, vars);
    storeVars(ctx, v, vars);
    v.kind = View::Kind::OneVar;
    showResults(v);
}
void showTwoVar(Context& ctx, View& v, std::size_t xl, std::size_t yl, std::uint8_t freq) {
    const stats::TwoVar t = stats::twoVarEx(data(ctx, v)[xl], data(ctx, v)[yl], freqList(ctx, v, freq));
    v.results.clear();
    v.results.title = "2-Variable  (" + dataName(v, xl) + ", " + dataName(v, yl) + ")";
    auto add = [&](const char* l, double x) { v.results.add(l, fmt(ctx, x)); };
    add("\xEE\x80\x81", t.meanX); add("\xCE\xA3x", t.sumX); add("\xCE\xA3x\xC2\xB2", t.sumX2); add("\xCF\x83x", t.popSdX); add("sx", t.sampleSdX); add("n", t.n);
    add("\xEE\x80\x82", t.meanY); add("\xCE\xA3y", t.sumY); add("\xCE\xA3y\xC2\xB2", t.sumY2); add("\xCF\x83y", t.popSdY); add("sy", t.sampleSdY);
    add("\xCE\xA3xy", t.sumXY); add("minX", t.minX); add("maxX", t.maxX); add("minY", t.minY); add("maxY", t.maxY);
    std::vector<std::pair<std::uint8_t, double>> vars;
    stats::twoVarVars(t, vars);
    storeVars(ctx, v, vars);
    v.kind = View::Kind::TwoVar;
    showResults(v);
}
void startRegression(Context& ctx, View& v, Reg type, std::size_t xl, std::size_t yl, std::uint8_t freq) {
    v.fitX = data(ctx, v)[xl]; v.fitY = data(ctx, v)[yl];
    v.fitF = freq ? data(ctx, v)[freq - 1u] : std::vector<double>{};
    v.fitXList = xl; v.fitYList = yl;
    auto* task = new stats::FitTask(type, v.fitX, v.fitY, v.fitF);
    View* self = &v;
    startTask(v, std::unique_ptr<step::Task>(task), nullptr);
    v.onDone = [self, task, type](Context& c) {
        View& w = *self;
        w.fit = task->result();
#if FXAI_MODE_SPREADSHEET
        if (!w.source)                               // x^ e y^ di Run-Matrix restano quelli di Statistics
#endif
        c.ws.settings.statRegType = static_cast<std::uint8_t>(type);
        std::vector<std::pair<std::uint8_t, double>> vars;
        stats::fitVars(w.fit, vars);
        storeVars(c, w, vars);
        // R14: residui nella lista del SET UP Resid List.
        if (c.ws.statistics.residList > 0) saveRes(c, c.ws.statistics.residList, stats::residuals(w.fit, w.fitX, w.fitY));
        w.results.clear();
        w.results.title = std::string(stats::regTitle(type)) + "  " + stats::regModel(type);
        for (const auto& [label, value] : stats::fitRows(w.fit)) w.results.add(label, fmt(c, value));
        w.kind = View::Kind::Reg;
        showResults(w);
    };
}

// ---------------------------------------------------------------- moduli di TEST, INTR, DIST
bool isDistForm(int kind) { return kind >= ActDistBase; }
dist::Kind distKindOf(int kind) { return dist::kindAt(static_cast<std::size_t>(kind - ActDistBase)); }
std::string formKey(int kind) { return std::to_string(kind) + ":"; }
int fieldIndex(const Form& f, const std::string& label) {
    for (std::size_t i = 0; i < f.fields.size(); ++i) if (f.fields[i].label == label) return static_cast<int>(i);
    return -1;
}
int choiceOf(const Form& f, const std::string& label, int def = 0) { const int i = fieldIndex(f, label); return i < 0 ? def : f.fields[static_cast<std::size_t>(i)].choice; }
double numberOf(Context& ctx, const Form& f, const std::string& label) {
    const int i = fieldIndex(f, label);
    if (i < 0) throw MathError("Argument ERROR: campo " + label);
    return evalNumber(ctx, f.fields[static_cast<std::size_t>(i)].text);
}
void remember(View& v) {
    for (const FormField& f : v.form.fields) v.remembered[formKey(v.formKind) + f.label] = {f.text, f.choice};
}
void restore(View& v) {
    for (FormField& f : v.form.fields) {
        const auto it = v.remembered.find(formKey(v.formKind) + f.label);
        if (it == v.remembered.end()) continue;
        if (f.type == FormField::Type::Choice) {
            if (it->second.second >= 0 && static_cast<std::size_t>(it->second.second) < f.choices.size()) { f.choice = it->second.second; f.text = f.choices[static_cast<std::size_t>(f.choice)]; }
        } else f.text = it->second.first;
    }
}
int rememberedChoice(View& v, const std::string& label, int def) {
    const auto it = v.remembered.find(formKey(v.formKind) + label);
    return it == v.remembered.end() ? def : it->second.second;
}
std::vector<std::string> distColors() {
    std::vector<std::string> c;
    for (std::uint8_t k = 0; k < GraphColorCount; ++k) c.emplace_back(graphColorName(k));
    return c;
}
void buildForm(View& v) {
    const int k = v.formKind;
    std::vector<FormField> f;
    auto num = [&](const char* label, const char* def) { f.push_back(numberField(label, def)); };
    auto lst = [&](const char* label, int def) { f.push_back(choiceField(label, listNames(nullptr), def)); };
    auto frq = [&](const char* label) { f.push_back(choiceField(label, listNames("1"), 0)); };
    auto save = [&]() { f.push_back(choiceField("Save Res", listNames("None"), 0)); };
    auto color = [&]() { f.push_back(choiceField("GphColor", distColors(), 0)); };                       // 6-34
    auto data = [&](int def) { const int c = rememberedChoice(v, "Data", def); f.push_back(choiceField("Data", {"List", "Variable"}, c)); return c == 0; };
    if (isDistForm(k)) {
        const dist::Kind dk = distKindOf(k);
        const bool list = data(1);
        if (dist::hasTail(dk)) f.push_back(choiceField("Tail", {"Left", "Right", "Central"}, 0));
        const auto spec = dist::paramSpecs(dk);
        const std::size_t args = dist::argCount(dk);
        if (list) {
            const auto labels = dist::listLabels(dk);
            // C.D discrete (6-59): L.List una lista oppure 0 per tutti.
            if (dist::lowerListOptional(dk)) { f.push_back(choiceField(labels[0], listNames("0"), 1)); lst(labels[1], 1); }
            else { int d = 0; for (const char* l : labels) lst(l, d++); }
        }
        for (std::size_t i = list ? args : 0; i < spec.size(); ++i) num(spec[i].label, formNumber(spec[i].def).c_str());
        if (!list && dist::continuous(dk.family)) f.push_back(choiceField("GphColor", distColors(), 0));   // 6-51
        save();
    } else {
        switch (k) {
        case TZ1S: { const bool l = data(0); f.push_back(tailField("\xCE\xBC", "", "\xCE\xBC" "0", 0)); num("\xCE\xBC" "0", "0"); num("\xCF\x83", "1");
                     if (l) { lst("List", 0); frq("Freq"); } else { num("\xEE\x80\x81", "0"); num("n", "10"); } save(); color(); break; }
        case TZ2S: { const bool l = data(0); f.push_back(tailField("\xCE\xBC" "1", "", "\xCE\xBC" "2", 0)); num("\xCF\x83" "1", "1"); num("\xCF\x83" "2", "1");
                     if (l) { lst("List(1)", 0); lst("List(2)", 1); frq("Freq(1)"); frq("Freq(2)"); }
                     else { num("\xEE\x80\x81" "1", "0"); num("n1", "10"); num("\xEE\x80\x81" "2", "0"); num("n2", "10"); }
                     save(); color(); break; }
        case TZ1P: f.push_back(tailField("Prop", "", "p0", 0)); num("p0", "0.5"); num("x", "5"); num("n", "10"); save(); color(); break;
        case TZ2P: f.push_back(tailField("p1", "", "p2", 0)); num("x1", "5"); num("n1", "10"); num("x2", "5"); num("n2", "10"); save(); color(); break;
        case TT1S: { const bool l = data(0); f.push_back(tailField("\xCE\xBC", "", "\xCE\xBC" "0", 0)); num("\xCE\xBC" "0", "0");
                     if (l) { lst("List", 0); frq("Freq"); } else { num("\xEE\x80\x81", "0"); num("sx", "1"); num("n", "10"); } save(); color(); break; }
        case TT2S: case IT2S: {
            const bool l = data(0);
            if (k == TT2S) f.push_back(tailField("\xCE\xBC" "1", "", "\xCE\xBC" "2", 0)); else num("C-Level", "0.95");
            if (l) { lst("List(1)", 0); lst("List(2)", 1); frq("Freq(1)"); frq("Freq(2)"); }
            else { num("\xEE\x80\x81" "1", "0"); num("sx1", "1"); num("n1", "10"); num("\xEE\x80\x81" "2", "0"); num("sx2", "1"); num("n2", "10"); }
            f.push_back(choiceField("Pooled", {"Off", "On"}, 0)); save(); if (k == TT2S) color(); break;
        }
        case TTReg: lst("XList", 0); lst("YList", 1); frq("Freq"); f.push_back(tailField("\xCE\xB2 & \xCF\x81", "", "0", 0)); save(); break;
        case TChiGof: lst("Observed", 0); lst("Expected", 1); num("df", "1"); f.push_back(choiceField("CNTRB", listNames("None"), 3)); save(); color(); break;
        case TChi2W: f.push_back(choiceField("Observed", matNames(), 0)); f.push_back(choiceField("Expected", matNames(), 1)); save(); color(); break;
        case TF2S: { const bool l = data(0); f.push_back(tailField("\xCF\x83" "1", "", "\xCF\x83" "2", 0));
                     if (l) { lst("List(1)", 0); lst("List(2)", 1); frq("Freq(1)"); frq("Freq(2)"); }
                     else { num("sx1", "1"); num("n1", "10"); num("sx2", "1"); num("n2", "10"); }
                     save(); color(); break; }
        case TAnova: { const int many = rememberedChoice(v, "How Many", 0); f.push_back(choiceField("How Many", {"1", "2"}, many));
                       lst("Factor A", 0); if (many == 1) lst("Factor B", 1); lst("Dependent", many == 1 ? 2 : 1);
                       { auto first = listNames("None"); first.resize(23); f.push_back(choiceField("Save Res", first, 0)); }   // List 1-22 (6-43)
                       if (many == 1) color();
                       break; }
        case IZ1S: { const bool l = data(0); num("C-Level", "0.95"); num("\xCF\x83", "1");
                     if (l) { lst("List", 0); frq("Freq"); } else { num("\xEE\x80\x81", "0"); num("n", "10"); } save(); break; }
        case IZ2S: { const bool l = data(0); num("C-Level", "0.95"); num("\xCF\x83" "1", "1"); num("\xCF\x83" "2", "1");
                     if (l) { lst("List(1)", 0); lst("List(2)", 1); frq("Freq(1)"); frq("Freq(2)"); }
                     else { num("\xEE\x80\x81" "1", "0"); num("n1", "10"); num("\xEE\x80\x81" "2", "0"); num("n2", "10"); }
                     save(); break; }
        case IZ1P: num("C-Level", "0.95"); num("x", "5"); num("n", "10"); save(); break;
        case IZ2P: num("C-Level", "0.95"); num("x1", "5"); num("n1", "10"); num("x2", "5"); num("n2", "10"); save(); break;
        case IT1S: { const bool l = data(0); num("C-Level", "0.95");
                     if (l) { lst("List", 0); frq("Freq"); } else { num("\xEE\x80\x81", "0"); num("sx", "1"); num("n", "10"); } save(); break; }
        default: break;
        }
    }
    const int selected = v.form.selected;
    v.form.fields = std::move(f);
    restore(v);
    v.form.selected = std::min(std::max(0, selected), static_cast<int>(v.form.fields.size()) - 1);
    v.builtData = fieldIndex(v.form, "Data") >= 0 ? choiceOf(v.form, "Data") : -1;
    v.builtMany = fieldIndex(v.form, "How Many") >= 0 ? choiceOf(v.form, "How Many") : -1;
}
// ANOVA: DRAW solo con due fattori (6-44).
void formBarFor(View& v) { v.shell.fkeys.set(v.formKind == TAnova && v.builtMany != 1 ? &kFormCalcMenu : formBar(v.formKind)); }
void openForm(View& v, int kind) {
    if (v.formKind >= 0 && !v.form.fields.empty()) remember(v);
    v.formKind = kind;
    v.form.selected = 0;
    buildForm(v);
    go(v, Screen::Form);
    formBarFor(v);
}
// Il cambio di Data o di How Many ricostruisce il modulo (campi diversi).
void formChanged(View& v) {
    remember(v);
    const int data = fieldIndex(v.form, "Data") >= 0 ? choiceOf(v.form, "Data") : -1;
    const int many = fieldIndex(v.form, "How Many") >= 0 ? choiceOf(v.form, "How Many") : -1;
    if (data != v.builtData || many != v.builtMany) { buildForm(v); formBarFor(v); }
}
stats::Sample sampleOf(Context& ctx, const Form& f, const std::string& sfx, bool withSd) {
    stats::Sample s;
    s.list = choiceOf(f, "Data") == 0;
    if (s.list) {
        s.x = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "List" + (sfx.empty() ? std::string() : "(" + sfx + ")")))];
        const int fr = choiceOf(f, "Freq" + (sfx.empty() ? std::string() : "(" + sfx + ")"));
        if (fr > 0) s.f = ctx.ws.lists[static_cast<std::size_t>(fr - 1)];
    } else {
        if (fieldIndex(f, "\xEE\x80\x81" + sfx) >= 0) s.mean = numberOf(ctx, f, "\xEE\x80\x81" + sfx);
        if (withSd) s.sd = numberOf(ctx, f, "sx" + sfx);
        s.n = numberOf(ctx, f, "n" + sfx);
    }
    return s;
}
void showOutcome(Context& ctx, View& v, const stats::Outcome& o, int save) {
    v.outcome = o;
    v.results.clear();
    v.results.title = o.title;
    std::vector<double> values;
    for (const stats::Row& r : o.rows) { v.results.add(r.label, fmt(ctx, r.value)); values.push_back(r.value); }
    storeVars(ctx, v, o.vars);
    saveRes(ctx, save, values);
    v.kind = View::Kind::Outcome;
    showResults(v);
}
void runTestForm(Context& ctx, View& v) {
    remember(v);
    const Form& f = v.form;
    const int k = v.formKind;
    const int save = choiceOf(f, "Save Res");
    v.testColor = static_cast<std::uint8_t>(choiceOf(f, "GphColor"));
    auto tail = [&](const char* label) { return tailOf(choiceOf(f, label)); };
    auto n = [&](const char* label) { return numberOf(ctx, f, label); };
    View* self = &v;
    if (k == TAnova) {
        const bool two = choiceOf(f, "How Many") == 1;
        const auto& A = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "Factor A"))];
        const std::vector<double> B = two ? ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "Factor B"))] : std::vector<double>{};
        const auto& Y = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "Dependent"))];
        auto* task = new stats::AnovaTask(A, B, Y);
        startTask(v, std::unique_ptr<step::Task>(task), [self, task, save](Context& c) {
            self->anova = task->table();
            showOutcome(c, *self, task->outcome(), 0);
            if (save > 0) {                                      // una lista per colonna: df, SS, MS, F, p (6-43)
                const stats::AnovaTable& t = self->anova;
                std::vector<double> col[5];
                auto row = [&](double df, double ss, double ms, double F, double p) { const double r[] = {df, ss, ms, F, p}; for (int k = 0; k < 5; ++k) col[k].push_back(r[k]); };
                row(t.dfA, t.ssA, t.msA, t.fA, t.pA);
                if (t.twoWay) row(t.dfB, t.ssB, t.msB, t.fB, t.pB);
                if (t.twoWay && t.interaction) row(t.dfAB, t.ssAB, t.msAB, t.fAB, t.pAB);
                for (int k = 0; k < 3; ++k) { const double r[] = {t.dfE, t.ssE, t.msE}; col[k].push_back(r[k]); }
                for (int k = 0; k < 5; ++k) saveRes(c, save + k, col[k]);
            }
            self->kind = View::Kind::Anova;
            barFor(*self);
        });
        return;
    }
    // Gli altri test sono brevi (una formula chiusa): calcolo diretto.
    stats::Outcome out;
    std::vector<double> expected;
    std::size_t rows = 0, cols = 0;
    std::function<void()> fn;
    switch (k) {
    case TZ1S: { const auto s = sampleOf(ctx, f, "", false); const double mu = n("\xCE\xBC" "0"), sg = n("\xCF\x83"); const int t = tail("\xCE\xBC");
                 fn = [&out, s, mu, sg, t] { out = stats::zTest1S(s, mu, sg, t); }; break; }
    case TZ2S: { const auto a = sampleOf(ctx, f, "1", false), b = sampleOf(ctx, f, "2", false); const double s1 = n("\xCF\x83" "1"), s2 = n("\xCF\x83" "2"); const int t = tail("\xCE\xBC" "1");
                 fn = [&out, a, b, s1, s2, t] { out = stats::zTest2S(a, b, s1, s2, t); }; break; }
    case TZ1P: { const double p0 = n("p0"), x = n("x"), nn = n("n"); const int t = tail("Prop"); fn = [&out, p0, x, nn, t] { out = stats::zTest1P(p0, x, nn, t); }; break; }
    case TZ2P: { const double x1 = n("x1"), n1 = n("n1"), x2 = n("x2"), n2 = n("n2"); const int t = tail("p1"); fn = [&out, x1, n1, x2, n2, t] { out = stats::zTest2P(x1, n1, x2, n2, t); }; break; }
    case TT1S: { const auto s = sampleOf(ctx, f, "", true); const double mu = n("\xCE\xBC" "0"); const int t = tail("\xCE\xBC"); fn = [&out, s, mu, t] { out = stats::tTest1S(s, mu, t); }; break; }
    case TT2S: { const auto a = sampleOf(ctx, f, "1", true), b = sampleOf(ctx, f, "2", true); const bool pooled = choiceOf(f, "Pooled") == 1; const int t = tail("\xCE\xBC" "1");
                 fn = [&out, a, b, pooled, t] { out = stats::tTest2S(a, b, pooled, t); }; break; }
    case TTReg: { const auto x = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "XList"))], y = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "YList"))];
                  const int fr = choiceOf(f, "Freq"); const std::vector<double> fq = fr ? ctx.ws.lists[static_cast<std::size_t>(fr - 1)] : std::vector<double>{};
                  const int t = tail("\xCE\xB2 & \xCF\x81");
                  fn = [&out, x, y, fq, t] { out = stats::tTestReg(x, y, fq.empty() ? nullptr : &fq, t); }; break; }
    case TChiGof: { const auto o = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "Observed"))], e = ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, "Expected"))];
                    const double df = n("df"); fn = [&out, o, e, df] { out = stats::chiGof(o, e, df); }; break; }
    case TChi2W: {
        CalcValue m;
        if (!ctx.ws.collection(CollectionResolver::Memory::Mat, choiceOf(f, "Observed"), m) || m.type != ValueType::Matrix)
            throw MathError(std::string("Dimension ERROR: ") + "Mat " + static_cast<char>('A' + choiceOf(f, "Observed")) + " non definita");
        if (m.complex()) throw MathError("Non-Real ERROR: matrice complessa");
        const std::vector<double> obs = m.re; rows = m.rows; cols = m.cols;
        fn = [&out, &expected, obs, rows, cols] { out = stats::chi2Way(obs, rows, cols, expected); };
        break;
    }
    case TF2S: { const auto a = sampleOf(ctx, f, "1", true), b = sampleOf(ctx, f, "2", true); const int t = tail("\xCF\x83" "1"); fn = [&out, a, b, t] { out = stats::fTest2S(a, b, t); }; break; }
    case IZ1S: { const auto s = sampleOf(ctx, f, "", false); const double c = n("C-Level"), sg = n("\xCF\x83"); fn = [&out, s, c, sg] { out = stats::zInt1S(s, c, sg); }; break; }
    case IZ2S: { const auto a = sampleOf(ctx, f, "1", false), b = sampleOf(ctx, f, "2", false); const double c = n("C-Level"), s1 = n("\xCF\x83" "1"), s2 = n("\xCF\x83" "2");
                 fn = [&out, a, b, c, s1, s2] { out = stats::zInt2S(a, b, c, s1, s2); }; break; }
    case IZ1P: { const double c = n("C-Level"), x = n("x"), nn = n("n"); fn = [&out, c, x, nn] { out = stats::zInt1P(c, x, nn); }; break; }
    case IZ2P: { const double c = n("C-Level"), x1 = n("x1"), n1 = n("n1"), x2 = n("x2"), n2 = n("n2"); fn = [&out, c, x1, n1, x2, n2] { out = stats::zInt2P(c, x1, n1, x2, n2); }; break; }
    case IT1S: { const auto s = sampleOf(ctx, f, "", true); const double c = n("C-Level"); fn = [&out, s, c] { out = stats::tInt1S(s, c); }; break; }
    case IT2S: { const auto a = sampleOf(ctx, f, "1", true), b = sampleOf(ctx, f, "2", true); const double c = n("C-Level"); const bool pooled = choiceOf(f, "Pooled") == 1;
                 fn = [&out, a, b, c, pooled] { out = stats::tInt2S(a, b, c, pooled); }; break; }
    default: return;
    }
    fn();
    if (k == TChiGof) {
        const int cntrb = choiceOf(f, "CNTRB");
        if (cntrb > 0) saveRes(ctx, cntrb, out.listOut);
    }
    if (k == TChi2W) {
        CalcValue e = CalcValue::matrix(rows, cols);
        e.re = expected;
        ctx.ws.storeMatrix(static_cast<std::size_t>(choiceOf(f, "Expected")), e);
        ctx.markDirty();
    }
    showOutcome(ctx, v, out, save);
}
void runDistForm(Context& ctx, View& v) {
    remember(v);
    const Form& f = v.form;
    const dist::Kind dk = distKindOf(v.formKind);
    const auto spec = dist::paramSpecs(dk);
    const std::size_t args = dist::argCount(dk);
    const bool list = choiceOf(f, "Data") == 0;
    const int save = choiceOf(f, "Save Res");
    dist::Input in;
    in.tail = static_cast<dist::Tail>(choiceOf(f, "Tail"));
    for (std::size_t i = 0; i < spec.size(); ++i) in.values.push_back(list && i < args ? 0.0 : numberOf(ctx, f, spec[i].label));
    View* self = &v;
    if (list) {
        const auto labels = dist::listLabels(dk);
        const int lower = choiceOf(f, labels[0]) - (dist::lowerListOptional(dk) ? 1 : 0);       // -1: L.List = 0
        std::vector<double> second = labels.size() > 1 ? ctx.ws.lists[static_cast<std::size_t>(choiceOf(f, labels[1]))] : std::vector<double>{};
        std::vector<double> first = lower >= 0 ? ctx.ws.lists[static_cast<std::size_t>(lower)] : std::move(second);
        if (lower < 0) second.clear();
        auto* task = new dist::ListTask(dk, in, std::move(first), std::move(second));
        startTask(v, std::unique_ptr<step::Task>(task), [self, task, dk, save](Context& c) {
            View& w = *self;
            const std::vector<double>& out = task->results();
            CalcValue lv = CalcValue::list(out.size());
            lv.re = out;
            c.ws.storeCollectionAnswer(lv);                              // ListAns (D09)
            saveRes(c, save, out);
            w.results.clear();
            w.results.title = std::string(dist::kindName(dk)) + (dk.func == Func::Inv ? "  xInv" : "  p");
            for (const auto& column : task->extra()) w.results.title += "  " + column.first;      // z:Low, z:Up (6-53)
            for (std::size_t i = 0; i < out.size(); ++i) {
                std::string row = fmt(c, out[i]);
                for (const auto& column : task->extra()) row += "  " + dist::fieldText(column.second[i]);
                w.results.add(std::to_string(i + 1), row);
            }
            w.kind = View::Kind::DistList;
            w.distGraph = {};
            c.markDirty();
            showResults(w);
        });
        return;
    }
    auto result = std::make_shared<dist::Result>();
    auto warning = std::make_shared<dist::InverseCheck>();
    const int color = choiceOf(f, "GphColor");
    startTask(v, std::make_unique<FnTask>([result, warning, dk, in] { *result = dist::compute(dk, in); *warning = dist::checkInverse(dk, in, result->main); }),
              [self, result, warning, dk, in, save, color](Context& c) {
        View& w = *self;
        w.warning = *warning;
        w.results.clear();
        w.results.title = dist::kindName(dk);
        std::vector<double> values;
        w.graphLines.clear();
        for (const auto& [label, value] : result->rows) { w.results.add(label, fmt(c, value)); values.push_back(value); w.graphLines.push_back(label + "=" + fmt(c, value)); }
        storeVars(c, w, result->vars);
        c.ws.memory.setAnswer(result->main);                         // D12 / Q11
        saveRes(c, save, values);
        w.distGraph = dist::graphModel(dk, in, *result);
        w.distGraph.color = static_cast<std::uint8_t>(color);
        w.distPd = dk.func == Func::PD;
        w.kind = View::Kind::Dist;
        c.markDirty();
        showResults(w);
    });
}
} // namespace

namespace {
// ---------------------------------------------------------------- grafici (G01-G19)
statplot::Window viewWindow(const ViewWindow& w) {
    statplot::Window o;
    o.xmin = w.xmin; o.xmax = w.xmax; o.xscl = w.xscl; o.ymin = w.ymin; o.ymax = w.ymax; o.yscl = w.yscl;
    return o;
}
void continueDraw(Context& ctx, View& v);
void openHistAsk(Context& ctx, View& v, std::size_t gi) {
    const stats::StatGraph& g = stat(ctx, v).graphs[gi];
    const auto& x = data(ctx, v)[g.xList];
    if (x.empty()) throw DimensionError("Dimension ERROR: " + dataName(v, g.xList) + " vuota");
    double start = g.hStart, width = g.hWidth;
    if (!g.hSet) {
        const auto mm = std::minmax_element(x.begin(), x.end());
        start = *mm.first;
        width = *mm.second > *mm.first ? (*mm.second - *mm.first) / 10 : 1;
    }
    v.form.fields = {numberField("Start", formNumber(start)), numberField("Width", formNumber(width))};
    v.form.selected = 0;
    v.histGraph = gi;
    go(v, Screen::HistAsk);
    barFor(v);
}
void startDraw(Context& ctx, View& v, std::vector<std::size_t> idx) {
    if (idx.empty()) throw MathError("Argument ERROR: nessuno StatGraph in DrawOn (SELECT)");
#if FXAI_MODE_SPREADSHEET
    if (v.source) for (std::size_t gi : idx) v.source->refreshGraph(static_cast<int>(gi));
#endif
    v.pendingDraw = std::move(idx);
    v.histAsked = 0;
    v.overlay = false;
    continueDraw(ctx, v);
}
// Dato (indice) di ogni punto di NPPlot: i dati in ordine, ripetuti secondo le frequenze.
std::vector<std::size_t> probabilityOrder(const statplot::Plot& p) {
    std::vector<std::size_t> order(p.x.size()), out;
    for (std::size_t k = 0; k < order.size(); ++k) order[k] = k;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return p.x[a] < p.x[b]; });
    for (std::size_t k : order) for (long r = p.f.empty() ? 1 : std::lround(p.f[k]); r > 0 && out.size() < p.nx.size(); --r) out.push_back(k);
    return out;
}
// Classe di Hist e Broken di un dato (npos: fuori).
std::size_t classOf(const statplot::Plot& p, std::size_t k) {
    const double c = std::floor((p.x[k] - p.hist.start) / p.hist.width);
    return c >= 0 && c < static_cast<double>(p.hist.counts.size()) ? static_cast<std::size_t>(c) : static_cast<std::size_t>(-1);
}
// v1.29.0: etichette e colori delle celle (Color Link di 6-3, 6-4 e 9-32): 1 = X&Y,
// X&Freq, Category o On; 2 = OnlyX o Data; 3 = OnlyY. Colori diversi: nero (6-3).
// v1.36.0 (6-3, 6-4): lo stesso con le liste, che hanno il colore dell'editor (3-5).
struct LinkSource {
    enum Role { X, Y, Freq, Category, Data1, Data2, Data3 };
    Workspace& ws;
    [[maybe_unused]] View& v;
    const statplot::Plot& p;
    std::uint16_t operator()(int role, std::size_t k) const {
#if FXAI_MODE_SPREADSHEET
        if (v.source) {
            static const int slots[] = {StatSource::X, StatSource::Y, StatSource::Freq, StatSource::Category, StatSource::Data1, StatSource::Data2, StatSource::Data3};
            return v.source->ink(StatSource::slot(static_cast<int>(p.index), slots[role]), k);
        }
#endif
        const stats::StatGraph& g = p.g;
        const std::size_t list = role == X ? g.xList : role == Y ? g.yList : role == Freq ? g.freq - 1u : g.type == GraphType::Pie ? g.pieData : g.bar[static_cast<std::size_t>(role - Data1)] - 1u;
#if FXAI_MODE_SPREADSHEET
        return statplot::paletteColor(ws.listDataColor(ws.settings.listFile, list, k));
#else
        (void)k;
        return statplot::paletteColor(ws.statistics.listColor[list]);
#endif
    }
};
void linkColors(Workspace& ws, View& v, statplot::Plot& p) {
    const LinkSource at{ws, v, p};
    auto both = [](std::uint16_t a, std::uint16_t b) { return a == b ? a : static_cast<std::uint16_t>(Ink); };
    const std::uint8_t link = p.g.colorLink;
    if (p.g.type == GraphType::Pie || p.g.type == GraphType::Bar) {
        const bool pie = p.g.type == GraphType::Pie;
        std::size_t n = pie ? p.pie.size() : 0;
        for (const auto& b : p.bars) n = std::max(n, b.size());
        bool category = false;                                  // con le celle: 1 Category, 2 Data; con le liste: 1 On
#if FXAI_MODE_SPREADSHEET
        if (v.source) {
            p.cells = true;
            category = link == 1;
            for (std::size_t k = 0; k < n; ++k) {
                std::string label = v.source->category(static_cast<int>(p.index), k);
                if (label.empty()) label = pie ? std::string(1, static_cast<char>('A' + k % 26)) : "[" + std::to_string(k + 1) + "]";
                p.labels.push_back(std::move(label));
            }
        }
#endif
        if (link == 0) return;
        if (pie) { for (std::size_t k = 0; k < n; ++k) p.ink.push_back(at(category ? LinkSource::Category : LinkSource::Data1, k)); return; }
        for (int d = 0; d < 3; ++d)
            for (std::size_t k = 0; k < p.bars[static_cast<std::size_t>(d)].size(); ++k)
                p.barInk[static_cast<std::size_t>(d)].push_back(at(category ? LinkSource::Category : LinkSource::Data1 + d, k));
        return;
    }
#if FXAI_MODE_SPREADSHEET
    p.cells = v.source != nullptr;
#endif
    if (link == 0) return;
    if (p.g.type == GraphType::Scatter || p.g.type == GraphType::XYLine) {
        for (std::size_t k = 0; k < p.x.size(); ++k)
            p.ink.push_back(link == 1 ? both(at(LinkSource::X, k), at(LinkSource::Y, k)) : at(link == 2 ? LinkSource::X : LinkSource::Y, k));
    } else if (p.g.type == GraphType::NPPlot) {
        // I punti sono i dati in ordine, ripetuti secondo le frequenze.
        for (std::size_t k : probabilityOrder(p)) p.ink.push_back(at(LinkSource::X, k));
    } else if (p.g.type == GraphType::Hist || p.g.type == GraphType::Broken) {
        // Una classe ha il colore dei suoi dati se e' uno solo.
        std::vector<int> found(p.hist.counts.size(), 0);
        p.ink.assign(p.hist.counts.size(), Ink);
        for (std::size_t k = 0; k < p.x.size(); ++k) {
            const std::size_t i = classOf(p, k);
            if (i >= found.size()) continue;
            const std::uint16_t col = link == 1 && !p.f.empty() ? both(at(LinkSource::X, k), at(LinkSource::Freq, k)) : at(LinkSource::X, k);
            p.ink[i] = found[i] == 0 ? col : both(p.ink[i], col);
            found[i] = 1;
        }
    }
}
std::vector<statplot::Plot> buildPlots(Context& ctx, View& v) {
    const auto& graphs = stat(ctx, v).graphs;
    std::vector<statplot::Plot> plots;
    #if FXAI_MODE_SPREADSHEET
    for (std::size_t gi : v.pendingDraw) {
        plots.push_back(statplot::build(data(ctx, v), gi, graphs[gi], ctx.ws.statistics.quartiles));
        linkColors(ctx.ws, v, plots.back());
    }
#else
    for (std::size_t gi : v.pendingDraw) { plots.push_back(statplot::build(ctx.ws, gi, graphs[gi], ctx.ws.statistics.quartiles)); linkColors(ctx.ws, v, plots.back()); }
#endif
    // 6-10: Bar insieme a un grafico di un altro tipo.
    std::size_t bars = 0;
    for (const auto& p : plots) bars += p.g.type == GraphType::Bar ? 1 : 0;
    if (bars && bars != plots.size()) throw MathError("Condition ERROR: Bar non si disegna insieme a un altro tipo di grafico");
    return plots;
}
// 6-20: il grafico di una regressione sinusoidale porta l'unita' degli angoli a Rad.
void sineAngle(Context& ctx) {
    if (ctx.ws.settings.angle == AngleMode::Radians) return;
    ctx.ws.settings.angle = AngleMode::Radians;
    ctx.ws.apply();
    ctx.markDirty();
}
void continueDraw(Context& ctx, View& v) {
    const auto& graphs = stat(ctx, v).graphs;
    for (std::size_t gi : v.pendingDraw) {
        const GraphType t = graphs[gi].type;
        if ((t == GraphType::Hist || t == GraphType::Broken) && !(v.histAsked & (1u << gi))) { openHistAsk(ctx, v, gi); return; }
    }
    std::vector<statplot::Plot> plots = buildPlots(ctx, v);
    std::vector<std::pair<std::uint8_t, double>> vars;
    for (const auto& p : plots)
        if (p.g.type == GraphType::Hist || p.g.type == GraphType::Broken) { vars.emplace_back(stats::VHStart, p.hist.start); vars.emplace_back(stats::VHPitch, p.hist.width); }
    if (!vars.empty()) storeVars(ctx, v, vars);
    // G12: Pie con % Sto List: le percentuali delle fette nella lista scelta.
    for (const auto& p : plots) if (p.g.type == GraphType::Pie && p.g.pieStore > 0) saveRes(ctx, p.g.pieStore, p.pie);
    v.plots = std::move(plots);
    for (const auto& p : v.plots) if (p.g.type == GraphType::Sin) sineAngle(ctx);
    v.window = ctx.ws.statistics.statWindManual ? viewWindow(ctx.ws.view) : statplot::autoWindow(v.plots);
    v.tracing = false;
    v.ycal = 0;
    v.tracePlot = v.traceIndex = 0;
    go(v, Screen::Graph);
    barFor(v);
}
// DRAW della regressione: punti delle liste usate e curva sopra (R13, G17).
void drawRegression(Context& ctx, View& v) {
    stats::StatGraph g;
    g.type = GraphType::Scatter;
    g.xList = static_cast<std::uint8_t>(v.fitXList); g.yList = static_cast<std::uint8_t>(v.fitYList);
    g.color = 0;
#if FXAI_MODE_SPREADSHEET
    statplot::Plot p = statplot::build(data(ctx, v), 0, g, ctx.ws.statistics.quartiles);
#else
    statplot::Plot p = statplot::build(ctx.ws, 0, g, ctx.ws.statistics.quartiles);
#endif
    p.f = v.fitF;
    v.plots = {std::move(p)};
    v.window = ctx.ws.statistics.statWindManual ? viewWindow(ctx.ws.view) : statplot::autoWindow(v.plots);
    v.overlay = true;
    if (v.fit.type == Reg::Sin) sineAngle(ctx);
    v.tracing = false;
    v.ycal = 0;
    go(v, Screen::Graph);
    barFor(v);
}
void drawResult(Context& ctx, View& v) {
    if (v.kind == View::Kind::Reg) return;
    if (v.kind == View::Kind::Anova && v.anova.twoWay) { v.traceA = -1; v.traceB = 0; go(v, Screen::Interaction); barFor(v); return; }
    if (v.kind == View::Kind::Outcome && v.outcome.curve != stats::Curve::None) {
        v.distPd = false;
        v.distGraph = dist::testGraph(v.outcome);
        v.distGraph.color = v.testColor;
        v.testPoints = dist::testPoints(v.outcome);
        v.testPoint = 0;
        v.testShow = 0;
        v.graphLines.clear();
        for (std::size_t i = 0; i < v.outcome.rows.size() && i < 2; ++i) {
            char b[64];
            std::snprintf(b, sizeof b, "%s=%s", v.outcome.rows[i].label.c_str(), formatReal(v.outcome.rows[i].value, {DisplayMode::Sci, 6}).c_str());
            v.graphLines.push_back(b);
        }
    }
    if (!v.distGraph.available) return;
    if (v.kind == View::Kind::Dist && stat(ctx, v).statWindManual) dist::useWindow(v.distGraph, ctx.ws.view.xmin, ctx.ws.view.xmax, ctx.ws.view.ymin, ctx.ws.view.ymax);   // 6-52
    go(v, Screen::DistGraph);
    barFor(v);
}
void traceUpdate(View& v) {
    if (v.plots.empty()) { v.tracing = false; return; }
    v.tracePlot = std::min(v.tracePlot, v.plots.size() - 1);
    const std::size_t n = statplot::traceCount(v.plots[v.tracePlot]);
    if (n == 0) { v.traceLabel = "TRACE: nessun punto"; return; }
    v.traceIndex = std::min(v.traceIndex, n - 1);
    double x = 0, y = 0;
    (void)statplot::tracePoint(v.plots[v.tracePlot], v.traceIndex, x, y, v.traceLabel);
}

#if FXAI_MODE_SPREADSHEET
// SHIFT 5 sul grafico delle celle (9-33): in TRACE il colore va alla cella del dato
// (Category o Data, X, Y o Freq secondo Color Link); con Color Link Off e' Graph Color.
void recolorTrace(Context& ctx, View& v, int color) {
    if (!v.source || v.plots.empty()) return;
    const statplot::Plot& p = v.plots[std::min(v.tracePlot, v.plots.size() - 1)];
    const int g = static_cast<int>(p.index);
    const std::uint8_t link = p.g.colorLink;
    const std::size_t k = v.traceIndex;
    auto cell = [&](int s, std::size_t i) { v.source->recolor(StatSource::slot(g, s), i, color); };
    if (link == 0) {
        static const std::uint8_t palette[8] = {6, 0, 1, 2, 3, 4, 5, 6};           // Black, Blue… -> tavolozza di Statistics
        stats::StatGraph& sg = v.source->state().graphs[p.index];
        const std::uint8_t c = palette[color & 7];
        // Le parti del tipo (area e bordo), o Graph Color.
        switch (sg.type) {
        case GraphType::Pie: sg.parts.pie.area = c; break;
        case GraphType::Hist: sg.parts.hist.area = sg.parts.hist.border = c; break;
        case GraphType::MedBox: sg.parts.box.area = sg.parts.box.border = sg.parts.whisker = sg.parts.outlier = c; break;
        case GraphType::Bar: sg.parts.bar[0].area = sg.parts.bar[0].border = c; break;
        default: sg.color = c; break;
        }
    } else {
        if (!v.tracing) throw MathError("Argument ERROR: con Color Link si sceglie prima il dato con TRACE (SHIFT F1)");
        switch (p.g.type) {
        case GraphType::Pie: case GraphType::Bar: cell(link == 1 ? StatSource::Category : StatSource::Data1, k); break;
        case GraphType::NPPlot: { const auto order = probabilityOrder(p); if (k < order.size()) cell(StatSource::X, order[k]); break; }
        case GraphType::Hist: case GraphType::Broken:
            for (std::size_t i = 0; i < p.x.size(); ++i) if (classOf(p, i) == k) { cell(StatSource::X, i); if (link == 1 && !p.f.empty()) cell(StatSource::Freq, i); }
            break;
        default:
            if (link != 3) cell(StatSource::X, k);
            if (link != 2) cell(StatSource::Y, k);
            break;
        }
    }
    ctx.markDirty();
    for (std::size_t gi : v.pendingDraw) v.source->refreshGraph(static_cast<int>(gi));
    v.plots = buildPlots(ctx, v);
    if (v.tracing) traceUpdate(v);
}
#endif
// ---------------------------------------------------------------- SET di StatGraph (G02, R16), SELECT (G03), SET di CALC, SET UP
std::vector<std::string> graphTypeNames() {
    std::vector<std::string> v;
    for (int i = 0; i < static_cast<int>(GraphType::Count); ++i) v.push_back(stats::graphTypeName(static_cast<GraphType>(i)));
    return v;
}
// v1.36.0 (6-4…6-7): i colori di un grafico. Con Color Link acceso le voci mostrano solo «Link».
struct PartRow { const char* label; std::uint8_t* value; enum class Kind { Area, Paint, Border, Line } kind; };
std::vector<PartRow> partRows(stats::StatGraph& g) {
    using K = PartRow::Kind;
    stats::GraphColors& p = g.parts;
    switch (g.type) {
    case GraphType::Pie: return {{"Pie Area", &p.pie.area, K::Area}, {"Paint Style", &p.pie.paint, K::Paint}, {"Pie Border", &p.pie.border, K::Border}};
    case GraphType::Hist: return {{"Hist Area", &p.hist.area, K::Area}, {"Paint Style", &p.hist.paint, K::Paint}, {"Hist Border", &p.hist.border, K::Border}};
    case GraphType::MedBox: return {{"Box", &p.box.border, K::Line}, {"Whisker", &p.whisker, K::Line}, {"Outlier Color", &p.outlier, K::Line},
                                    {"Box Inside", &p.box.area, K::Area}, {"Paint Style", &p.box.paint, K::Paint}};
    case GraphType::Bar: {
        static const char* const label[3][3] = {{"D1 Area", "D1 Paint", "D1 Border"}, {"D2 Area", "D2 Paint", "D2 Border"}, {"D3 Area", "D3 Paint", "D3 Border"}};
        std::vector<PartRow> r;
        for (std::size_t k = 0; k < 3; ++k) {
            r.push_back({label[k][0], &p.bar[k].area, K::Area}); r.push_back({label[k][1], &p.bar[k].paint, K::Paint}); r.push_back({label[k][2], &p.bar[k].border, K::Border});
        }
        return r;
    }
    default: return {};
    }
}
void colorRows(std::vector<FormField>& f, stats::StatGraph g) {
    const bool link = g.colorLink != 0;
    auto add = [&](const char* label, std::vector<std::string> names, int choice) { f.push_back(link ? choiceField(label, {"Link"}, 0) : choiceField(label, std::move(names), choice)); };
    const std::vector<PartRow> rows = partRows(g);
    for (const PartRow& r : rows) {
        std::vector<std::string> names = r.kind == PartRow::Kind::Paint ? std::vector<std::string>{"Normal", "Lighter"} : paletteNames();
        if (r.kind == PartRow::Kind::Area) names.emplace_back("Auto");
        if (r.kind == PartRow::Kind::Border) names.emplace_back("Clear");
        add(r.label, std::move(names), *r.value);
    }
    if (!rows.empty()) return;
    std::vector<std::string> names = paletteNames();
    if (stats::autoColorAllowed(g.type)) names.emplace_back("Auto");
    const int choice = std::min<int>(g.color, static_cast<int>(names.size()) - 1);   // prima di spostare names: l'ordine degli argomenti e' libero
    add("Graph Color", std::move(names), choice);
}
#if FXAI_MODE_SPREADSHEET
// v1.29.0: SET di Spreadsheet (9-28, 9-29, 9-32, 9-33): intervalli scritti, Color Link per tipo.
const char* const kOne = "1";
const char* const kNone = "None";
std::vector<std::string> cellLinks(GraphType t) {
    switch (t) {
    case GraphType::Scatter: case GraphType::XYLine: return {"Off", "X&Y", "OnlyX", "OnlyY"};
    case GraphType::Pie: case GraphType::Bar: return {"Off", "Category", "Data"};
    case GraphType::Hist: case GraphType::Broken: return {"Off", "X&Freq", "OnlyX"};
    case GraphType::NPPlot: return {"Off", "On"};
    default: return {};
    }
}
struct RangeField { const char* label; int slot; const char* empty; };   // empty: testo senza intervallo (nullptr: "")
const RangeField kRangeFields[] = {{"XCellRange", StatSource::X, nullptr}, {"YCellRange", StatSource::Y, nullptr}, {"Frequency", StatSource::Freq, kOne},
                                   {"Category", StatSource::Category, kNone}, {"Data", StatSource::Data1, nullptr}, {"Data1", StatSource::Data1, nullptr},
                                   {"Data2", StatSource::Data2, kNone}, {"Data3", StatSource::Data3, kNone}};
const RangeField kCalcFields[] = {{"1Var XCell", StatSource::OneX, nullptr}, {"1Var Freq", StatSource::OneFreq, kOne}, {"2Var XCell", StatSource::TwoX, nullptr},
                                  {"2Var YCell", StatSource::TwoY, nullptr}, {"2Var Freq", StatSource::TwoFreq, kOne}};
FormField rangeField(View& v, const RangeField& r, int slot) {
    const std::string t = v.source->range(slot);
    return textField(r.label, t.empty() && r.empty ? r.empty : t);
}
const RangeField* rangeOf(const View& v) {                     // riga selezionata che e' un intervallo
    if (!v.source || (v.screen != Screen::Set && v.screen != Screen::CalcSet) || v.form.selected >= static_cast<int>(v.form.fields.size())) return nullptr;
    const std::string& l = v.form.fields[static_cast<std::size_t>(v.form.selected)].label;
    if (v.screen == Screen::Set) { for (const RangeField& r : kRangeFields) if (l == r.label) return &r; }
    else for (const RangeField& r : kCalcFields) if (l == r.label) return &r;
    return nullptr;
}
void storeRange(View& v, const RangeField& r, const std::string& text) {
    std::string t;
    for (char ch : text) if (ch != ' ') t += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    if (r.empty && (t == "1" || t == "NONE")) t.clear();
    v.source->setRange(v.screen == Screen::Set ? StatSource::slot(v.setGraph, r.slot) : r.slot, t);
}
// Gli indici delle "liste" di un grafico sono i posti della sorgente; frequenza e Data2, Data3 solo se scritti.
void bindRanges(View& v) {
    auto opt = [&](int i) { return static_cast<std::uint8_t>(v.source->range(i).empty() ? 0 : i + 1); };
    for (int k = 0; k < 3; ++k) {
        stats::StatGraph& g = v.source->state().graphs[static_cast<std::size_t>(k)];
        g.xList = static_cast<std::uint8_t>(StatSource::slot(k, StatSource::X));
        g.yList = static_cast<std::uint8_t>(StatSource::slot(k, StatSource::Y));
        g.freq = opt(StatSource::slot(k, StatSource::Freq));
        g.pieData = static_cast<std::uint8_t>(StatSource::slot(k, StatSource::Data1));
        g.bar = {static_cast<std::uint8_t>(g.pieData + 1), opt(StatSource::slot(k, StatSource::Data2)), opt(StatSource::slot(k, StatSource::Data3))};
    }
}
void buildCellSetForm(View& v) {
    const stats::StatGraph& g = v.source->state().graphs[static_cast<std::size_t>(v.setGraph)];
    const GraphType t = g.type;
    std::vector<FormField> f;
    auto range = [&](const char* label) { for (const RangeField& r : kRangeFields) if (std::string(r.label) == label) f.push_back(rangeField(v, r, StatSource::slot(v.setGraph, r.slot))); };
    f.push_back(choiceField("Graph Type", graphTypeNames(), static_cast<int>(t)));
    if (t == GraphType::Pie) {
        range("Category"); range("Data");
        f.push_back(choiceField("Display", {"%", "Data", "None"}, g.pieDisplay));
        f.push_back(choiceField("% Sto Mem", listNames("None"), g.pieStore));
    } else if (t == GraphType::Bar) {
        range("Category"); range("Data1"); range("Data2"); range("Data3");
        f.push_back(choiceField("Stick Style", {"Length", "Horiz"}, g.stick));
    } else {
        range("XCellRange");
        if (stats::graphNeedsY(t)) range("YCellRange");
        range("Frequency");
        if (t == GraphType::Scatter || t == GraphType::XYLine || t == GraphType::NPPlot || stats::graphIsRegression(t))
            f.push_back(choiceField("Mark Type", {"Square", "Cross", "Dot", "Circle"}, g.mark));
    }
    const auto links = cellLinks(t);
    if (!links.empty()) f.push_back(choiceField("Color Link", links, std::min<int>(g.colorLink, static_cast<int>(links.size()) - 1)));
    if (t == GraphType::MedBox) f.push_back(choiceField("Outliers", {"Off", "On"}, g.outliers ? 1 : 0));
    colorRows(f, g);
    const int sel = v.form.selected;
    v.form.fields = std::move(f);
    v.form.selected = std::min(std::max(0, sel), static_cast<int>(v.form.fields.size()) - 1);
}
// La barra segue la riga: CELL per gli intervalli, GPH1-3 e DefG per le altre voci.
void rangeBar(View& v) {
    if (!v.source) return;
    const RangeField* r = rangeOf(v);
    if (!r) { v.shell.fkeys.set(v.screen == Screen::Set ? &kSetMenu : &kEmptyMenu); return; }
    v.shell.fkeys.set(v.form.editing() ? &kColonMenu : !r->empty ? &kRangeMenu : r->empty == kOne ? &kFreqMenu : &kNoneMenu);
}
// Tasti di un intervallo in SET (Graph e CALC); true se usati.
bool rangeKey(Context& ctx, View& v, const KeyEvent& ev) {
    const RangeField* r = rangeOf(v);
    if (!r) return false;
    FormField& f = v.form.fields[static_cast<std::size_t>(v.form.selected)];
    const std::string before = f.text;
    if (v.form.editing()) {
        if (ev.is(Key::F1)) { KeyEvent colon; colon.key = Key::Char; colon.ch = ':'; (void)v.form.key(ctx, colon); return true; }
        const int row = v.form.selected;
        (void)v.form.key(ctx, ev);
        if (!v.form.editing()) {
            FormField& done = v.form.fields[static_cast<std::size_t>(row)];
            try {
                if (!ev.is(Key::Exit)) storeRange(v, *r, done.text);
            } catch (...) { done.text = before; v.form.selected = row; rangeBar(v); throw; }
            const std::string now = v.source->range(v.screen == Screen::Set ? StatSource::slot(v.setGraph, r->slot) : r->slot);
            done.text = now.empty() && r->empty ? r->empty : now;
            ctx.markDirty();
        }
        rangeBar(v);
        return true;
    }
    const int a = v.shell.fkeys.key(ev, false);
    if (a == ActOne) { storeRange(v, *r, kOne); f.text = r->empty; ctx.markDirty(); return true; }
    if (a == ActCell) { KeyEvent exe; exe.key = Key::Exe; (void)v.form.key(ctx, exe); rangeBar(v); return true; }
    return a != FKeyBar::None;
}
#endif
// Color Link con le liste (6-3, 6-4).
std::vector<std::string> listLinks(GraphType t) {
    switch (stats::colorLinkChoices(t)) {
    case 3: return {"Off", "X&Y", "OnlyX", "OnlyY"};
    case 2: return {"Off", "X&Freq", "OnlyX"};
    case 1: return {"Off", "On"};
    default: return {};
    }
}
void buildSetForm(Context& ctx, View& v) {
#if FXAI_MODE_SPREADSHEET
    if (v.source) { buildCellSetForm(v); return; }
#endif
    const stats::StatGraph& g = ctx.ws.statistics.graphs[static_cast<std::size_t>(v.setGraph)];
    const GraphType t = g.type;
    std::vector<FormField> f;
    f.push_back(choiceField("Graph Type", graphTypeNames(), static_cast<int>(t)));
    if (t == GraphType::Pie) {
        f.push_back(choiceField("Data", listNames(nullptr), g.pieData));
        f.push_back(choiceField("Display", {"%", "Data", "None"}, g.pieDisplay));
        f.push_back(choiceField("% Sto List", listNames("None"), g.pieStore));
    } else if (t == GraphType::Bar) {
        f.push_back(choiceField("Data1", listNames(nullptr), std::max(0, g.bar[0] - 1)));
        f.push_back(choiceField("Data2", listNames("None"), g.bar[1]));
        f.push_back(choiceField("Data3", listNames("None"), g.bar[2]));
        f.push_back(choiceField("Stick Style", {"Length", "Horiz"}, g.stick));
    } else {
        f.push_back(choiceField("XList", listNames(nullptr), g.xList));
        if (stats::graphNeedsY(t)) f.push_back(choiceField("YList", listNames(nullptr), g.yList));
        f.push_back(choiceField("Frequency", listNames("1"), g.freq));
        if (t == GraphType::Scatter || t == GraphType::XYLine || t == GraphType::NPPlot || stats::graphIsRegression(t))
            f.push_back(choiceField("Mark Type", {"Square", "Cross", "Dot", "Circle"}, g.mark));
        if (t == GraphType::MedBox) f.push_back(choiceField("Outliers", {"Off", "On"}, g.outliers ? 1 : 0));
    }
    if (const auto links = listLinks(t); !links.empty()) f.push_back(choiceField("Color Link", links, std::min<int>(g.colorLink, static_cast<int>(links.size()) - 1)));
    colorRows(f, g);
    const int sel = v.form.selected;
    v.form.fields = std::move(f);
    v.form.selected = std::min(std::max(0, sel), static_cast<int>(v.form.fields.size()) - 1);
}
void applySetForm(Context& ctx, View& v) {
    stats::StatGraph& g = stat(ctx, v).graphs[static_cast<std::size_t>(v.setGraph)];
    const stats::StatGraph before = g;
    const Form& f = v.form;
    g.type = static_cast<GraphType>(choiceOf(f, "Graph Type"));
    auto c8 = [&](const char* label, std::uint8_t& out, int add = 0) { const int i = fieldIndex(f, label); if (i >= 0) out = static_cast<std::uint8_t>(f.fields[static_cast<std::size_t>(i)].choice + add); };
    c8("XList", g.xList); c8("YList", g.yList); c8("Frequency", g.freq); c8("Mark Type", g.mark); c8("Color Link", g.colorLink);
    if (const int i = fieldIndex(f, "Graph Color"); i >= 0 && f.fields[static_cast<std::size_t>(i)].choices.size() > 1) {
        g.color = static_cast<std::uint8_t>(f.fields[static_cast<std::size_t>(i)].choice);
    }
    // Se e' cambiato il tipo le righe sono ancora quelle di prima, e «Paint Style» c'e' in piu' tipi.
    if (g.type == before.type) for (const PartRow& r : partRows(g))
        if (const int i = fieldIndex(f, r.label); i >= 0 && f.fields[static_cast<std::size_t>(i)].choices.size() > 1) *r.value = static_cast<std::uint8_t>(f.fields[static_cast<std::size_t>(i)].choice);
    c8("Data", g.pieData); c8("Display", g.pieDisplay); c8("% Sto List", g.pieStore);
    c8("Data1", g.bar[0], 1); c8("Data2", g.bar[1]); c8("Data3", g.bar[2]); c8("Stick Style", g.stick);
#if FXAI_MODE_SPREADSHEET
    if (v.source) {
        c8("% Sto Mem", g.pieStore);
        bindRanges(v);
    }
#endif
    if (g.type != before.type) {
        g.colorLink = 0;                                       // le voci di Color Link cambiano con il tipo
        if (g.color == stats::kAutoColor && !stats::autoColorAllowed(g.type)) g.color = stats::defaultGraph(static_cast<std::size_t>(v.setGraph)).color;
    }
    if (fieldIndex(f, "Outliers") >= 0) g.outliers = choiceOf(f, "Outliers") == 1;
    if (!(g == before)) ctx.markDirty();
    if (g.type != before.type || (g.colorLink != 0) != (before.colorLink != 0)) buildSetForm(ctx, v);   // voci diverse per il tipo nuovo; Link al posto dei colori
}
void openSet(Context& ctx, View& v, int graph) {
    v.setGraph = graph;
    v.form.selected = 0;
    buildSetForm(ctx, v);
    if (v.screen != Screen::Set) go(v, Screen::Set);
    barFor(v);
}
void buildSelectForm(Context& ctx, View& v) {
    v.form.fields.clear();
    for (std::size_t i = 0; i < 3; ++i)
        v.form.fields.push_back(choiceField("StatGraph" + std::to_string(i + 1), {"DrawOn", "DrawOff"}, stat(ctx, v).graphs[i].on ? 0 : 1));
}
void applySelectForm(Context& ctx, View& v) {
    for (std::size_t i = 0; i < 3 && i < v.form.fields.size(); ++i) {
        const bool on = v.form.fields[i].choice == 0;
        if (stat(ctx, v).graphs[i].on != on) { stat(ctx, v).graphs[i].on = on; ctx.markDirty(); }
    }
}
void openCalcSet(Context& ctx, View& v) {
#if FXAI_MODE_SPREADSHEET
    if (v.source) {                                            // 9-30: gli intervalli di CALC
        v.form.fields.clear();
        for (const RangeField& r : kCalcFields) v.form.fields.push_back(rangeField(v, r, r.slot));
        v.form.selected = 0;
        go(v, Screen::CalcSet);
        rangeBar(v);
        return;
    }
#endif
    const stats::PlusState& s = ctx.ws.statistics;
    v.form.fields = {choiceField("1Var XList", listNames(nullptr), s.var1X), choiceField("1Var Freq", listNames("1"), s.var1Freq),
                     choiceField("2Var XList", listNames(nullptr), ctx.ws.settings.statXList), choiceField("2Var YList", listNames(nullptr), ctx.ws.settings.statYList),
                     choiceField("2Var Freq", listNames("1"), s.var2Freq)};
    v.form.selected = 0;
    go(v, Screen::CalcSet);
    barFor(v);
}
void applyCalcSet(Context& ctx, View& v) {
#if FXAI_MODE_SPREADSHEET
    if (v.source) return;                                      // ogni intervallo si salva con EXE
#endif
    stats::PlusState& s = ctx.ws.statistics;
    s.var1X = static_cast<std::uint8_t>(choiceOf(v.form, "1Var XList"));
    s.var1Freq = static_cast<std::uint8_t>(choiceOf(v.form, "1Var Freq"));
    ctx.ws.settings.statXList = static_cast<std::uint8_t>(choiceOf(v.form, "2Var XList"));
    ctx.ws.settings.statYList = static_cast<std::uint8_t>(choiceOf(v.form, "2Var YList"));
    s.var2Freq = static_cast<std::uint8_t>(choiceOf(v.form, "2Var Freq"));
    ctx.markDirty();
}
void openSetup(Context& ctx, View& v) {
    const stats::PlusState& s = ctx.ws.statistics;
    const Settings& st = ctx.ws.settings;
    std::vector<std::string> files;
    for (int i = 1; i <= 6; ++i) files.push_back("File " + std::to_string(i));
    const int angle = st.angle == AngleMode::Degrees ? 0 : st.angle == AngleMode::Radians ? 1 : 2;
    v.form.fields = {choiceField("Stat Wind", {"Auto", "Manual"}, s.statWindManual ? 1 : 0), choiceField("Resid List", listNames("None"), s.residList),
                     choiceField("Q1Q3 Type", {"Std", "OnData"}, static_cast<int>(s.quartiles)), choiceField("List File", files, st.listFile),
                     choiceField("Sub Name", {"On", "Off"}, st.subName ? 0 : 1), choiceField("Angle", {"Deg", "Rad", "Gra"}, angle),
                     choiceField("Display", {"Norm1", "Norm2", "Fix", "Sci", "Eng"}, static_cast<int>(st.display.mode))};
    v.form.selected = 0;
    go(v, Screen::Setup);
    barFor(v);
}
void applySetup(Context& ctx, View& v) {
    stats::PlusState& s = ctx.ws.statistics;
    Settings& st = ctx.ws.settings;
    s.statWindManual = choiceOf(v.form, "Stat Wind") == 1;
    s.residList = static_cast<std::uint8_t>(choiceOf(v.form, "Resid List"));
    s.quartiles = static_cast<stats::QuartileRule>(choiceOf(v.form, "Q1Q3 Type"));
    const int file = choiceOf(v.form, "List File");
    if (file != st.listFile) ctx.ws.selectListFile(static_cast<std::size_t>(file));
    st.subName = choiceOf(v.form, "Sub Name") == 0;
    const int a = choiceOf(v.form, "Angle");
    st.angle = a == 0 ? AngleMode::Degrees : a == 1 ? AngleMode::Radians : AngleMode::Gradians;
    st.display.mode = static_cast<DisplayMode>(choiceOf(v.form, "Display"));
    ctx.ws.apply();
    ctx.markDirty();
}
void openVWindow(Context&, View& v) {
    const statplot::Window& w = v.window;
    v.form.fields = {numberField("Xmin", formNumber(w.xmin)), numberField("Xmax", formNumber(w.xmax)), numberField("Xscale", formNumber(w.xscl)),
                     numberField("Ymin", formNumber(w.ymin)), numberField("Ymax", formNumber(w.ymax)), numberField("Yscale", formNumber(w.yscl))};
    v.form.selected = 0;
    go(v, Screen::VWindow);
    barFor(v);
}
void applyVWindow(Context& ctx, View& v) {
    statplot::Window w;
    w.xmin = numberOf(ctx, v.form, "Xmin"); w.xmax = numberOf(ctx, v.form, "Xmax"); w.xscl = numberOf(ctx, v.form, "Xscale");
    w.ymin = numberOf(ctx, v.form, "Ymin"); w.ymax = numberOf(ctx, v.form, "Ymax"); w.yscl = numberOf(ctx, v.form, "Yscale");
    if (!(w.xmin < w.xmax) || !(w.ymin < w.ymax)) throw MathError("Range ERROR: Xmin < Xmax e Ymin < Ymax");
    v.window = w;
    ViewWindow& vw = ctx.ws.view;
    vw.xmin = w.xmin; vw.xmax = w.xmax; vw.xscl = w.xscl; vw.ymin = w.ymin; vw.ymax = w.ymax; vw.yscl = w.yscl;
    ctx.markDirty();
}

// ---------------------------------------------------------------- COPY (R15)
void openCopy(Context& ctx, View& v) {
    v.copyList.items.clear();
    for (std::size_t i = 0; i < ctx.ws.functions.size(); ++i) {
        const std::string& e = ctx.ws.functions[i].expr;
        v.copyList.items.push_back("Y" + std::to_string(i + 1) + ": " + (e.empty() ? std::string() : e));
    }
    v.copyList.selected = 0;
    for (std::size_t i = 0; i < ctx.ws.functions.size(); ++i) if (ctx.ws.functions[i].expr.empty()) { v.copyList.selected = static_cast<int>(i); break; }
    go(v, Screen::Copy);
    barFor(v);
}
void copyTo(Context& ctx, View& v) {
    const std::size_t slot = static_cast<std::size_t>(v.copyList.selected);
    if (slot >= ctx.ws.functions.size()) return;
    ctx.ws.functions[slot] = emptyGraphFunction(slot);
    ctx.ws.functions[slot].expr = v.fit.expression();
    ctx.markDirty();
    ctx.toast("Copiato in Y" + std::to_string(slot + 1));
    goBack(v);
}

// ---------------------------------------------------------------- CSV (E13)
void csvList(Context& ctx, View& v, bool save) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: archivio file non disponibile in questa build");
    v.saving = save;
    if (save) { v.dialog.openName("CSV SAVE\xC2\xB7" "AS  liste 1-26", ""); return; }
    std::vector<std::string> names;
    const files::Status st = csv::list(*fs, names);
    if (st != files::Status::Ok) throw MathError(std::string("Storage ERROR: ") + files::statusMessage(st));
    v.dialog.openList(v.loadAll ? "CSV LOAD  tutte le liste" : "CSV LOAD  da List " + std::to_string(v.col + 1), std::move(names));
}
void csvChosen(Context& ctx, View& v) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: archivio file non disponibile in questa build");
    const std::string name = v.dialog.name();
    if (v.saving) {
        v.saving = false;
        const files::Status st = csv::save(*fs, name, csv::encodeLists(ctx.ws));
        if (st != files::Status::Ok) throw MathError(std::string("Storage ERROR: ") + files::statusMessage(st));
        ctx.toast("Salvato " + name + ".csv");
        return;
    }
    std::vector<std::uint8_t> bytes;
    const files::Status st = csv::load(*fs, name, bytes);
    if (st != files::Status::Ok) throw MathError(std::string("Storage ERROR: ") + files::statusMessage(st));
    clampRow(ctx, v);
    const std::size_t first = v.loadAll ? 0 : static_cast<std::size_t>(v.col), row = v.loadAll ? 0 : static_cast<std::size_t>(std::max(0, v.row));
    const csv::Table t = csv::decode(bytes.data(), bytes.size(), csv::formatOf(ctx.ws), Workspace::MaxListLength, Workspace::ListCount - first);
    // FILE: al posto di tutte le liste, ma solo se il file si accetta (una cella vuota in mezzo a una colonna no).
    std::array<std::vector<double>, Workspace::ListCount> before;
    if (v.loadAll) before.swap(ctx.ws.lists);
    std::size_t n = 0;
    try { n = csv::mergeLists(ctx.ws, first, row, t); }
    catch (...) { if (v.loadAll) before.swap(ctx.ws.lists); throw; }
    if (v.loadAll) {
        for (auto& f : ctx.ws.statistics.listFormula) f.clear();
        v.row = v.col = 0;
    }
    for (std::size_t i = first; i < first + n && i < 26; ++i) {
        ctx.ws.statistics.listFormula[i].clear();
#if FXAI_MODE_SPREADSHEET
        ctx.ws.listDataColors.erase(static_cast<std::uint16_t>(ctx.ws.settings.listFile * 26 + i));
#endif
    }
    ctx.markDirty();
    recalcFormulas(ctx, false);
    ctx.toast(std::to_string(n) + (n == 1 ? " lista caricata da " : " liste caricate da ") + name + ".csv");
}
void openCsvSet(Context& ctx, View& v) {
    const Settings& st = ctx.ws.settings;
    v.form.fields = {choiceField("CSV Separator", {",", ";"}, st.csvSeparator == ';' ? 1 : 0), choiceField("CSV Decimal", {".", ","}, st.csvDecimal == ',' ? 1 : 0)};
    v.form.selected = 0;
    v.formKind = -2;                              // modulo del formato CSV (schermata Setup)
    go(v, Screen::Setup);
    barFor(v);
}
void applyCsvSet(Context& ctx, View& v) {
    const csv::Format f{choiceOf(v.form, "CSV Separator") == 1 ? ';' : ',', choiceOf(v.form, "CSV Decimal") == 1 ? ',' : '.'};
    const std::string bad = csv::validate(f);
    if (!bad.empty()) throw MathError("Argument ERROR: " + bad);
    ctx.ws.settings.csvSeparator = f.separator; ctx.ws.settings.csvDecimal = f.decimal;
    ctx.markDirty();
}

// ---------------------------------------------------------------- azioni dell'editor
bool memoryListsStrip(Context& ctx) { return ctx.inStrip(AppId::Statistics) && ctx.strip().entry == stripentry::MemoryLists; }
void calcAction(Context& ctx, View& v, int a, bool fromGraph) {
    std::size_t x1 = ctx.ws.statistics.var1X, x2 = ctx.ws.settings.statXList, y2 = ctx.ws.settings.statYList;
    std::uint8_t f1 = ctx.ws.statistics.var1Freq, f2 = ctx.ws.statistics.var2Freq;
#if FXAI_MODE_SPREADSHEET
    if (v.source && !fromGraph) {
        v.source->refreshCalc(a != Act1Var);
        x1 = StatSource::OneX; x2 = StatSource::TwoX; y2 = StatSource::TwoY;
        f1 = v.source->range(StatSource::OneFreq).empty() ? 0 : StatSource::OneFreq + 1;
        f2 = v.source->range(StatSource::TwoFreq).empty() ? 0 : StatSource::TwoFreq + 1;
    }
#endif
    if (fromGraph && !v.plots.empty()) {
        const stats::StatGraph& g = v.plots.front().g;
        x1 = x2 = g.xList; y2 = g.yList; f1 = f2 = g.freq;
    }
    if (a == Act1Var) showOneVar(ctx, v, x1, f1);
    else if (a == Act2Var) showTwoVar(ctx, v, x2, y2, f2);
    else if (a >= ActRegBase && a < ActRegBase + static_cast<int>(Reg::Count)) startRegression(ctx, v, static_cast<Reg>(a - ActRegBase), x2, y2, f2);
}
void listAction(Context& ctx, View& v, int a) {
    switch (a) {
    case ActSrtA: case ActSrtD:
        v.sortDesc = a == ActSrtD; v.sortLists.clear();
        v.shell.ask.open("How Many Lists?  (1-6)", AskSortCount);
        return;
    case ActDel: deleteCell(ctx, v); return;
    case ActDelAll: v.shell.confirm.open("Delete All Data?  (List " + std::to_string(v.col + 1) + ")", 1); return;
    case ActIns: insertCell(ctx, v, false); return;
    case ActAdd: insertCell(ctx, v, true); return;
    case ActColor: v.shell.showMenu("COLOR  List", paletteNames(), 1); return;
    case ActFile: {
        std::vector<std::string> files;
        for (int i = 1; i <= 6; ++i) files.push_back("List File " + std::to_string(i));
        v.shell.showMenu("FILE", std::move(files), 2);
        return;
    }
    case ActJumpTop: v.row = 0; return;
    case ActJumpBottom: v.row = std::max(0, static_cast<int>(lengthOf(ctx, v.col)) - 1); return;
    case ActJumpRow: v.shell.ask.open("JUMP  riga", AskJumpRow); return;
    case ActCsvLoad: case ActCsvLoadAll: v.loadAll = a == ActCsvLoadAll; csvList(ctx, v, false); return;
    case ActCsvSave: csvList(ctx, v, true); return;
    case ActCsvSet: openCsvSet(ctx, v); return;
    case ActGraph1: case ActGraph2: case ActGraph3: startDraw(ctx, v, {static_cast<std::size_t>(a - ActGraph1)}); return;
    case ActSelect: buildSelectForm(ctx, v); v.form.selected = 0; go(v, Screen::Select); barFor(v); return;
    case ActGraphSet: openSet(ctx, v, 0); return;
    case ActCalcSet: openCalcSet(ctx, v); return;
    default: break;
    }
    if (a == Act1Var || a == Act2Var || (a >= ActRegBase && a < ActTestBase)) { calcAction(ctx, v, a, false); return; }
    if (a >= ActTestBase && a < ActTestBase + static_cast<int>(TestKindCount)) { openForm(v, a - ActTestBase); return; }
    if (a >= ActDistBase && a < ActDistBase + static_cast<int>(dist::KindCount)) { openForm(v, a); return; }
}
std::vector<std::size_t> selectedGraphs(Context& ctx, View& v) {
    std::vector<std::size_t> idx;
    for (std::size_t i = 0; i < 3; ++i) if (stat(ctx, v).graphs[i].on) idx.push_back(i);
    return idx;
}
void commitEdit(Context& ctx, View& v) {
    const std::string t = v.editor.text();
    v.editing = false;
    if (v.row == StatisticsApp::SubRow) { ctx.ws.setListName(static_cast<std::size_t>(v.col), t); ctx.markDirty(); v.row = 0; return; }
    if (v.row == StatisticsApp::HeadRow) { setFormula(ctx, v.col, t); return; }
    if (t.empty()) return;
    // {6,7,8} (3-2): tutti i valori dalla cella in giu'.
    if (t.front() == '{') {
        const CalcValue values = evaluateAny(*parseExpression(t), ctx.ws.evalContext());
        if (!values.isList() || values.complex()) throw MathError("Argument ERROR: una lista di numeri reali");
        ctx.ws.checkListLength(static_cast<std::size_t>(v.col), static_cast<std::size_t>(v.row) + values.re.size());
        for (double d : values.re) setCell(ctx, v, d);
        return;
    }
    setCell(ctx, v, evalNumber(ctx, t));
}
void startEdit(Context& ctx, View& v, const KeyEvent* first) {
    v.editor.clear();
    if (first) v.editor.insert(std::string(1, first->ch));
    else if (v.row == StatisticsApp::SubRow) v.editor.set(ctx.ws.listName(static_cast<std::size_t>(v.col)));
    else if (v.row == StatisticsApp::HeadRow) v.editor.set(ctx.ws.statistics.listFormula[static_cast<std::size_t>(v.col)]);
    else if (static_cast<std::size_t>(v.row) < lengthOf(ctx, v.col)) v.editor.set(formatReal(ctx.ws.lists[static_cast<std::size_t>(v.col)][static_cast<std::size_t>(v.row)], {DisplayMode::Norm2, 0}));
    v.editing = true;
}
void listsKey(Context& ctx, View& v, const KeyEvent& ev) {
    if (v.editing) {
        if (ev.is(Key::Exe) || ev.is(Key::Down)) { commitEdit(ctx, v); return; }
        if (ev.is(Key::Exit)) { v.editing = false; return; }
        (void)v.editor.key(ev);
        return;
    }
    // 'LIST di eActivity: solo la modifica delle liste (la prima pagina non c'e').
    if (memoryListsStrip(ctx) && !v.shell.fkeys.inSubmenu() && v.shell.fkeys.page() == 0 &&
        (ev.is(Key::F1) || ev.is(Key::F2) || ev.is(Key::F3) || ev.is(Key::F4) || ev.is(Key::F5))) return;
#if FXAI_MODE_SPREADSHEET
    // SHIFT 5 FORMAT (3-5, 3-6): il colore del dato, o di tutta la lista dalla testa.
    if (ctx.shift() && ev.isChar('5')) {
        const std::size_t n = lengthOf(ctx, v.col);
        if (n == 0 || v.row == StatisticsApp::SubRow || v.row >= static_cast<int>(n)) return;
        v.shell.showMenu(v.row < 0 ? "FORMAT  List" : "FORMAT  dato", paletteNames(), v.row < 0 ? 1 : 5);
        return;
    }
#endif
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == FKeyBar::Handled) return;
    if (a >= 0) { listAction(ctx, v, a); return; }
    const bool sub = ctx.ws.settings.subName;
    const int len = static_cast<int>(lengthOf(ctx, v.col));
    switch (ev.key) {
    case Key::Up:
        if (v.row > 0) --v.row;
        else if (v.row == 0) v.row = sub ? StatisticsApp::SubRow : StatisticsApp::HeadRow;
        else if (v.row == StatisticsApp::SubRow) v.row = StatisticsApp::HeadRow;
        return;
    case Key::Down:
        if (v.row == StatisticsApp::HeadRow) v.row = sub ? StatisticsApp::SubRow : 0;
        else if (v.row == StatisticsApp::SubRow) v.row = 0;
        else v.row = std::min(v.row + 1, len);
        return;
    case Key::Left: v.col = std::max(0, v.col - 1); clampRow(ctx, v); return;
    case Key::Right: v.col = std::min(25, v.col + 1); clampRow(ctx, v); return;
    case Key::PageUp: if (v.row >= 0) v.row = std::max(0, v.row - 10); return;
    case Key::PageDown: if (v.row >= 0) v.row = std::min(len, v.row + 10); return;
    case Key::Home: v.row = 0; return;
    case Key::End: v.row = std::max(0, len - 1); return;
    case Key::Exe: startEdit(ctx, v, nullptr); return;
    case Key::Char: if (!ev.ctrl) startEdit(ctx, v, &ev); return;
    case Key::Del: case Key::DelForward:
        if (v.row == StatisticsApp::SubRow) { ctx.ws.setListName(static_cast<std::size_t>(v.col), std::string()); ctx.markDirty(); }
        else if (v.row == StatisticsApp::HeadRow) setFormula(ctx, v.col, std::string());
        else deleteCell(ctx, v);
        return;
    case Key::Optn:
        v.shell.showMenu("LIST", {"CSV LOAD  (da List " + std::to_string(v.col + 1) + ")", "CSV SAVE\xC2\xB7" "AS", "CSV SET  formato", "DEL-ALL  tutte le liste"}, 3);
        return;
    case Key::Exit: ctx.home(); return;
    default: return;
    }
}
void onConfirm(Context& ctx, View& v, int tag, bool yes) {
    if (!yes) return;
    if (tag == 1) {
        ctx.ws.lists[static_cast<std::size_t>(v.col)].clear();
        ctx.ws.statistics.listFormula[static_cast<std::size_t>(v.col)].clear();
        v.row = 0;
        ctx.markDirty();
        recalcFormulas(ctx, false);
    } else if (tag == 2) {
        for (auto& l : ctx.ws.lists) l.clear();
        for (auto& f : ctx.ws.statistics.listFormula) f.clear();
        v.row = 0;
        ctx.markDirty();
        ctx.toast("Liste 1-26 cancellate");
    }
}
// Y-CAL (6-26): le regressioni disegnate (StatGraph e curva di CALC sopra i punti).
std::vector<const stats::Fit*> drawnFits(View& v) {
    std::vector<const stats::Fit*> out;
    for (const auto& p : v.plots) if (p.hasFit) out.push_back(&p.fit);
    if (v.overlay) out.push_back(&v.fit);
    return out;
}
bool isNumberKey(const KeyEvent& ev) { return ev.key == Key::Char && !ev.ctrl && (std::isdigit(static_cast<unsigned char>(ev.ch)) || ev.ch == '.' || ev.ch == '-'); }
// Vero se il tasto e' di Y-CAL.
bool ycalKey(View& v, const KeyEvent& ev) {
    if (v.ycal == 1) {                                         // piu' grafici: ↑ ↓ e EXE
        const std::size_t n = drawnFits(v).size();
        if (ev.is(Key::Up)) v.ycalPlot = (v.ycalPlot + n - 1) % n;
        else if (ev.is(Key::Down)) v.ycalPlot = (v.ycalPlot + 1) % n;
        else if (ev.is(Key::Exit)) v.ycal = 0;
        else if (ev.is(Key::Exe)) { v.ycal = 0; v.shell.ask.open("x=", AskYcal); }
        return true;
    }
    if (v.ycal == 2) {
        const bool number = isNumberKey(ev);
        if (number || ev.isChar('x') || ev.isChar('X')) { v.shell.ask.open("x=", AskYcal, number ? ev.ch : 0); return true; }
        if (ev.is(Key::Exit)) { v.ycal = 0; return true; }
    }
    return false;
}
void openYcal(View& v) {
    const std::size_t n = drawnFits(v).size();
    if (n == 0) throw MathError("Argument ERROR: Y-CAL vuole il grafico di una regressione");
    v.tracing = false;
    v.shell.fkeys.set(&kPlotMenu);
    v.ycalPlot = std::min(v.ycalPlot, n - 1);
    if (n > 1) v.ycal = 1; else { v.ycal = 0; v.ycalPlot = 0; v.shell.ask.open("x=", AskYcal); }
}
// F1 e F2 sul grafico di un test: puntatore e valore, copiati in Z, T, C o F e in P (6-34…6-43).
void testValues(Context& ctx, View& v, int show) {
    static const char letter[] = {0, 'Z', 'T', 'C', 'F'};
    v.testShow = show;
    const double p = v.outcome.rows.size() > 1 ? v.outcome.rows[1].value : 0;
    ctx.ws.memory.store(letter[static_cast<int>(v.outcome.curve)], v.outcome.stat);
    ctx.ws.memory.store('P', p);
    ctx.markDirty();
    if (show == 1 && !v.testPoints.empty()) {
        // Il puntatore parte dalla statistica trovata.
        v.testPoint = v.testPoints.size() == 2 && v.outcome.stat == v.testPoints[1] ? 1 : 0;
        v.distGraph.markX = v.testPoints[v.testPoint]; v.distGraph.markY = dist::density(v.distGraph, v.distGraph.markX);
    }
}
void onAnswer(Context& ctx, View& v, int tag) {
    const std::string t = v.shell.ask.text();
    if (t.empty()) return;
    const double n = evalNumber(ctx, t);
    if (tag == AskSortCount) {
        if (n != std::floor(n) || n < 1 || n > 6) throw MathError("Argument ERROR: da 1 a 6 liste");
        v.sortCount = static_cast<int>(n);
        askSortNext(v);
    } else if (tag == AskSortList) {
        if (n != std::floor(n) || n < 1 || n > 26) throw MathError("Argument ERROR: List da 1 a 26");
        const int idx = static_cast<int>(n) - 1;
        if (std::find(v.sortLists.begin(), v.sortLists.end(), idx) != v.sortLists.end()) throw MathError("Argument ERROR: lista gia' scelta");
        v.sortLists.push_back(idx);
        if (static_cast<int>(v.sortLists.size()) < v.sortCount) { askSortNext(v); return; }
        sortLists(ctx, v.sortLists, v.sortDesc);
    } else if (tag == AskPcal) {
        dist::GraphModel& g = v.distGraph;
        g.markX = n; g.markY = dist::density(g, n); g.pcal = true;
        ctx.ws.memory.store('X', n); ctx.ws.memory.store('P', g.markY);                       // variabili X e P (6-52)
        ctx.markDirty();
    } else if (tag == AskYcal) {
        const auto fits = drawnFits(v);
        if (fits.empty()) return;
        const stats::Fit& f = *fits[std::min(v.ycalPlot, fits.size() - 1)];
        const double y = f.predict(n);
        if (!std::isfinite(y)) throw MathError("Math ERROR: la regressione non e' definita in quel punto");
        v.ycalX = n; v.ycalY = y; v.ycal = 2;
    } else if (tag == AskJumpRow) {
        if (n != std::floor(n) || n < 1) throw MathError("Argument ERROR: riga >= 1");
        v.row = std::min(static_cast<int>(n) - 1, static_cast<int>(lengthOf(ctx, v.col)));
    }
}
void onMenu(Context& ctx, View& v, int tag, int choice) {
    if (tag == 1) {
        ctx.ws.statistics.listColor[static_cast<std::size_t>(v.col)] = static_cast<std::uint8_t>(choice);
#if FXAI_MODE_SPREADSHEET
        ctx.ws.listDataColors.erase(static_cast<std::uint16_t>(ctx.ws.settings.listFile * 26 + v.col));   // tutta la lista (3-6)
#endif
        ctx.markDirty();
    }
    else if (tag == 2) { ctx.ws.selectListFile(static_cast<std::size_t>(choice)); ctx.markDirty(); recalcFormulas(ctx, false); }
    else if (tag == 3) {
        if (choice == 0) { v.loadAll = false; csvList(ctx, v, false); }
        else if (choice == 1) csvList(ctx, v, true);
        else if (choice == 2) openCsvSet(ctx, v);
        else v.shell.confirm.open("Delete All Lists?  (List 1-26)", 2);
    }
#if FXAI_MODE_SPREADSHEET
    else if (tag == 4) recolorTrace(ctx, v, choice);
    else if (tag == 5 && v.row >= 0 && static_cast<std::size_t>(v.row) < lengthOf(ctx, v.col)) {
        const std::size_t list = static_cast<std::size_t>(v.col), n = lengthOf(ctx, v.col), file = ctx.ws.settings.listFile;
        std::vector<std::uint8_t> colors(n);
        for (std::size_t k = 0; k < n; ++k) colors[k] = ctx.ws.listDataColor(file, list, k);
        colors[static_cast<std::size_t>(v.row)] = static_cast<std::uint8_t>(choice);
        ctx.ws.listDataColors[static_cast<std::uint16_t>(file * 26 + list)] = std::move(colors);
        ctx.markDirty();
    }
#endif
}
// Moduli con applicazione all'uscita (SET UP, SET di CALC, V-Window, SELECT, Start/Width).
bool formScreenKey(Context& ctx, View& v, const KeyEvent& ev, const std::function<void()>& apply) {
    if (v.form.editing()) { (void)v.form.key(ctx, ev); return true; }
    if (ev.is(Key::Exit) || ev.is(Key::Exe)) { apply(); return false; }
    (void)v.form.key(ctx, ev);
    return true;
}
} // namespace

// ---------------------------------------------------------------- App
void StatisticsApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    barFor(v);
    recalcFormulas(ctx, false);
    // v1.16.0: striscia Stat Graph di eActivity: gli StatGraph accesi (StatGraph1 se nessuno).
    if (ctx.inStrip(AppId::Statistics) && ctx.strip().entry == stripentry::StatGraph) {
        try {
            std::vector<std::size_t> idx = selectedGraphs(ctx, v);
            if (idx.empty()) idx.push_back(0);
            bool hist = false;
            for (std::size_t i : idx) hist = hist || ctx.ws.statistics.graphs[i].type == GraphType::Hist || ctx.ws.statistics.graphs[i].type == GraphType::Broken;
            if (!hist) startDraw(ctx, v, idx);
        } catch (const MathError&) {
            v.screen = Screen::Lists; v.back.clear(); barFor(v);
        }
    }
}
#if FXAI_MODE_SPREADSHEET
// ---------------------------------------------------------------- v1.29.0: dentro Spreadsheet
void StatisticsApp::host(Context&, StatSource* source) {
    v_ = std::make_unique<View>();
    v_->source = source;
    v_->shell.fkeys.set(&kEmptyMenu);
    bindRanges(*v_);
}
void StatisticsApp::hostAction(Context& ctx, int action) {
    View& v = *v_;
    bindRanges(v);
    listAction(ctx, v, action);
    if (v.screen == Screen::Set) rangeBar(v);
}
bool StatisticsApp::hostIdle() const noexcept { return !v_ || (v_->screen == Screen::Lists && !v_->shell.modalOpen() && !v_->runner.running()); }
const std::vector<std::uint16_t>& StatisticsApp::plotInk(std::size_t plot) const noexcept {
    static const std::vector<std::uint16_t> none;
    if (!v_ || plot >= v_->plots.size()) return none;
    return v_->plots[plot].g.type == GraphType::Bar ? v_->plots[plot].barInk[0] : v_->plots[plot].ink;
}
std::vector<std::string> StatisticsApp::plotLabels(std::size_t plot) const { return v_ && plot < v_->plots.size() ? v_->plots[plot].labels : std::vector<std::string>{}; }
#endif
void StatisticsApp::leave(Context&) { v_.reset(); }
bool StatisticsApp::tick(Context& ctx) {
    if (!v_ || !v_->task) return false;
    View& v = *v_;
    if (v.runner.running()) {
        try { v.runner.tick([&ctx] { return ctx.now(); }); }
        catch (...) { v.task.reset(); v.onDone = nullptr; leaveRunning(v); barFor(v); throw; }
    }
    if (v.runner.state() == step::State::Done) {
        auto done = std::move(v.onDone);
        v.onDone = nullptr;
        try { if (done) done(ctx); } catch (...) { v.task.reset(); leaveRunning(v); barFor(v); throw; }
        v.task.reset();
        v.runner.reset();
    }
    return true;
}

void StatisticsApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.runner.running()) {
        if (ev.is(Key::AC)) {
            v.runner.interrupt(); v.task.reset(); v.onDone = nullptr; v.runner.reset();
            leaveRunning(v); barFor(v);
            throw MathError("Break: calcolo interrotto (AC)");
        }
        return;
    }
    if (v.warning.differs) { if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) v.warning.differs = false; return; }   // WARNING! (6-60)
    if (v.dialog.active()) { if (v.dialog.key(ev) == 1) csvChosen(ctx, v); return; }
    if (v.matrix.isOpen()) { v.matrix.key(ctx, ev); return; }
    if (v.shell.modalOpen()) {
        (void)v.shell.modalKey(ev, [&](int tag, bool yes) { onConfirm(ctx, v, tag, yes); }, [&](int tag) { onAnswer(ctx, v, tag); },
                               [&](int tag, int choice) { onMenu(ctx, v, tag, choice); });
        return;
    }
#if FXAI_MODE_SPREADSHEET
    if (v.source && ev.is(Key::Setup)) return;                 // il SET UP e' quello di Spreadsheet, dalla griglia
#endif
    if (ev.is(Key::Setup) && !v.editing && v.screen != Screen::Setup) { openSetup(ctx, v); return; }
    switch (v.screen) {
    case Screen::Lists:
        // Un errore di un'azione dell'editor riporta la barra alla prima pagina (come EXIT da un'altra schermata).
        try { listsKey(ctx, v, ev); } catch (...) { if (v.screen == Screen::Lists && !v.editing) barFor(v); throw; }
        return;
    case Screen::Results: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActCopy && v.kind == View::Kind::Reg) { openCopy(ctx, v); return; }
        if (a == ActShowMat) { v.matrix.open(ctx, false); return; }
#if FXAI_MODE_PICTUREPLOT
        // Picture Plot (15-11): DRAW disegna la regressione sopra i punti, Statistics torna inattiva.
        if (a == ActDraw && v.kind == View::Kind::Reg && v.source && v.source->drawFit(ctx, v.fit)) { v.back.clear(); v.screen = Screen::Lists; barFor(v); return; }
#endif
        if (a == ActDraw) { if (v.kind == View::Kind::Reg) drawRegression(ctx, v); else drawResult(ctx, v); return; }
        if (ev.is(Key::Exit)) { goBack(v); return; }
        (void)v.results.key(ev);
        return;
    }
    case Screen::Graph: {
#if FXAI_MODE_SPREADSHEET
        if (v.source && ctx.shift() && ev.is(Key::F1)) { v.tracing = !v.tracing; if (v.tracing) traceUpdate(v); return; }   // 9-33: SHIFT F1 TRACE
        if (v.source && ctx.shift() && ev.isChar('5')) { v.shell.showMenu("FORMAT", {"Black", "Blue", "Red", "Magenta", "Green", "Cyan", "Yellow", "White"}, 4); return; }
#endif
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        if (a == FKeyBar::Handled) return;
        if (a == ActTrace) { v.tracing = !v.tracing; v.ycal = 0; if (v.tracing) traceUpdate(v); return; }
        if (a == ActYcal) { openYcal(v); return; }
        if (a < 0 && ycalKey(v, ev)) return;
        if (a == ActVWin) { openVWindow(ctx, v); return; }
        if (a >= 0) { calcAction(ctx, v, a, true); return; }
        if (v.tracing) {
#if FXAI_MODE_SPREADSHEET
            // 9-33: in una torta il puntatore si sposta tra le fette con ↑ e ↓ (come con ← →).
            if (v.source && v.plots.size() == 1 && v.plots[0].g.type == GraphType::Pie && (ev.is(Key::Up) || ev.is(Key::Down))) {
                if (ev.is(Key::Down)) ++v.traceIndex; else if (v.traceIndex) --v.traceIndex;
                traceUpdate(v);
                return;
            }
#endif
            if (ev.is(Key::Right)) { ++v.traceIndex; traceUpdate(v); return; }
            if (ev.is(Key::Left)) { if (v.traceIndex) --v.traceIndex; traceUpdate(v); return; }
            if (ev.is(Key::Up) || ev.is(Key::Down)) { v.tracePlot = (v.tracePlot + (ev.is(Key::Up) ? v.plots.size() - 1 : 1)) % std::max<std::size_t>(1, v.plots.size()); v.traceIndex = 0; traceUpdate(v); return; }
            if (ev.is(Key::Exit)) { v.tracing = false; return; }
        }
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) { goBack(v); return; }
        return;
    }
    case Screen::Form: {
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActShowMat) { v.matrix.open(ctx, false); return; }
        if (a == ActCalcRun || a == ActDraw) {
            const bool draw = a == ActDraw;
            if (isDistForm(v.formKind)) {
                runDistForm(ctx, v);
                if (draw) { View* self = &v; auto prev = std::move(v.onDone); v.onDone = [self, prev](Context& c) { if (prev) prev(c); drawResult(c, *self); }; }
            } else {
                runTestForm(ctx, v);
                if (draw) {
                    if (v.task) { View* self = &v; auto prev = std::move(v.onDone); v.onDone = [self, prev](Context& c) { if (prev) prev(c); drawResult(c, *self); }; }
                    else drawResult(ctx, v);
                }
            }
            return;
        }
        if (ev.is(Key::Exit)) { remember(v); goBack(v); return; }
        (void)v.form.key(ctx, ev);
        formChanged(v);
        return;
    }
    case Screen::Set: {
#if FXAI_MODE_SPREADSHEET
        if (v.source && rangeKey(ctx, v, ev)) { if (!v.form.editing()) bindRanges(v); return; }
#endif
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActGph1 || a == ActGph2 || a == ActGph3) { openSet(ctx, v, a - ActGph1); return; }
        if (a == ActDefG) {
            stat(ctx, v).graphs[static_cast<std::size_t>(v.setGraph)] = stats::defaultGraph(static_cast<std::size_t>(v.setGraph));
#if FXAI_MODE_SPREADSHEET
            if (v.source) bindRanges(v);
#endif
            ctx.markDirty(); buildSetForm(ctx, v); return;
        }
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) { goBack(v); return; }
        (void)v.form.key(ctx, ev);
        applySetForm(ctx, v);
#if FXAI_MODE_SPREADSHEET
        rangeBar(v);
#endif
        return;
    }
    case Screen::Select: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActOn || a == ActOff) { v.form.fields[static_cast<std::size_t>(v.form.selected)].choice = a == ActOn ? 0 : 1; applySelectForm(ctx, v); buildSelectForm(ctx, v); return; }
        if (a == ActDraw) { applySelectForm(ctx, v); goBack(v); startDraw(ctx, v, selectedGraphs(ctx, v)); return; }
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) { applySelectForm(ctx, v); goBack(v); return; }
        (void)v.form.key(ctx, ev);
        applySelectForm(ctx, v);
        return;
    }
    case Screen::CalcSet:
#if FXAI_MODE_SPREADSHEET
        if (v.source) {
            if (rangeKey(ctx, v, ev)) return;
            if (ev.is(Key::Exit) || ev.is(Key::Exe)) { goBack(v); return; }
            (void)v.form.key(ctx, ev);
            rangeBar(v);
            return;
        }
#endif
        if (!formScreenKey(ctx, v, ev, [&] { applyCalcSet(ctx, v); })) goBack(v);
        return;
    case Screen::Setup:
        if (!formScreenKey(ctx, v, ev, [&] { if (v.formKind == -2) { applyCsvSet(ctx, v); v.formKind = -1; } else applySetup(ctx, v); })) goBack(v);
        return;
    case Screen::VWindow:
        if (!formScreenKey(ctx, v, ev, [&] { applyVWindow(ctx, v); })) goBack(v);
        return;
    case Screen::HistAsk: {
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        if (ev.is(Key::Exit)) { goBack(v); return; }
        // EXE su Start passa a Width; EXE su Width disegna (come la finestra della fx-CG50).
        if (ev.is(Key::Exe) && v.form.selected == 0) { v.form.selected = 1; return; }
        if (ev.is(Key::Exe) && v.form.selected == 1) {
            stats::StatGraph& g = stat(ctx, v).graphs[v.histGraph];
            const double start = numberOf(ctx, v.form, "Start"), width = numberOf(ctx, v.form, "Width");
            if (!(width > 0) || !std::isfinite(start)) throw MathError("Argument ERROR: Width > 0");
            g.hStart = start; g.hWidth = width; g.hSet = true;
            ctx.markDirty();
            v.histAsked = static_cast<std::uint8_t>(v.histAsked | (1u << v.histGraph));
            goBack(v);
            continueDraw(ctx, v);
            return;
        }
        (void)v.form.key(ctx, ev);
        return;
    }
    case Screen::Copy:
        if (ev.is(Key::Exe)) { copyTo(ctx, v); return; }
        if (ev.is(Key::Exit)) { goBack(v); return; }
        (void)v.copyList.key(ev);
        return;
    case Screen::DistGraph:
        // P-CAL (6-52): SHIFT F5 G-SOLVE > F1; poi X o una cifra ripropongono la richiesta, EXIT toglie i valori.
        if (v.distPd) {
            const int a = v.shell.fkeys.key(ev, ctx.shift());
            const bool digit = ev.key == Key::Char && (std::isdigit(static_cast<unsigned char>(ev.ch)) || ev.ch == '.' || ev.ch == '-');
            if (a == ActPcal || (v.distGraph.pcal && (digit || ev.isChar('x') || ev.isChar('X')))) { v.shell.fkeys.set(&kDistGraphMenu); v.shell.ask.open("x=", AskPcal, digit ? ev.ch : 0); return; }
            if (a == FKeyBar::Handled) return;
            if (ev.is(Key::Exit) && v.distGraph.pcal) { v.distGraph.pcal = false; return; }
        }
        if (!v.distPd && v.kind == View::Kind::Outcome) {
            const int a = v.shell.fkeys.key(ev, false);
            if (a == ActStatValue || a == ActPValue) { testValues(ctx, v, a == ActStatValue ? 1 : 2); return; }
            if (v.testShow == 1 && v.testPoints.size() == 2 && (ev.is(Key::Left) || ev.is(Key::Right))) {
                v.testPoint = ev.is(Key::Right) ? 1 : 0;
                v.distGraph.markX = v.testPoints[v.testPoint]; v.distGraph.markY = dist::density(v.distGraph, v.distGraph.markX);
                return;
            }
            if (v.testShow && ev.is(Key::Exit)) { v.testShow = 0; return; }
        }
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) goBack(v);
        return;
    case Screen::Interaction: {
        // TRACE (6-45): ← → lungo i livelli di A, ↑ ↓ tra le linee di B; A e la media vanno in A e M.
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        const int na = static_cast<int>(v.anova.levelsA.size()), nb = static_cast<int>(v.anova.levelsB.size());
        if (a == ActTrace) v.traceA = v.traceA < 0 ? 0 : -1;
        else if (v.traceA >= 0 && ev.is(Key::Left)) v.traceA = std::max(0, v.traceA - 1);
        else if (v.traceA >= 0 && ev.is(Key::Right)) v.traceA = std::min(na - 1, v.traceA + 1);
        else if (v.traceA >= 0 && ev.is(Key::Up)) v.traceB = (v.traceB + nb - 1) % nb;
        else if (v.traceA >= 0 && ev.is(Key::Down)) v.traceB = (v.traceB + 1) % nb;
        else if (v.traceA >= 0 && ev.is(Key::Exit)) { v.traceA = -1; return; }
        else { if (ev.is(Key::Exit) || ev.is(Key::Exe)) goBack(v); return; }
        if (v.traceA >= 0) {
            ctx.ws.memory.store('A', v.traceA + 1);
            ctx.ws.memory.store('M', v.anova.cellMeans[static_cast<std::size_t>(v.traceA * nb + v.traceB)]);
            ctx.markDirty();
        }
        return;
    }
    case Screen::Running: return;
    }
}

namespace {
// ---------------------------------------------------------------- disegno
void drawEditor(Context& ctx, View& v, gfx::Canvas& c) {
    const int top = ui::ContentTop + 1, bottom = ui::ContentBottom;
    constexpr int labelW = 26, cols = 4, headH = 16, rowH = 18, editH = 22;
    const bool sub = ctx.ws.settings.subName;
    const int subH = sub ? 14 : 0;
    const int colW = (ui::ScreenW - labelW - 4) / cols;
    const int visibleRows = std::max(1, (bottom - top - headH - subH - editH) / rowH);
    if (v.col < v.firstCol) v.firstCol = v.col;
    if (v.col >= v.firstCol + cols) v.firstCol = v.col - cols + 1;
    const int focus = std::max(0, v.row);
    if (focus < v.firstRow) v.firstRow = focus;
    if (focus >= v.firstRow + visibleRows) v.firstRow = focus - visibleRows + 1;
    c.rect(0, top, ui::ScreenW, headH + subH, StatusBg, true);
    const int file = ctx.ws.settings.listFile;
    for (int k = 0; k < cols; ++k) {
        const int cc = v.firstCol + k, x = labelW + k * colW;
        const std::size_t ci = static_cast<std::size_t>(cc);
        const bool formula = !ctx.ws.statistics.listFormula[ci].empty();
        const bool headSel = v.row == StatisticsApp::HeadRow && v.col == cc;
        if (headSel) c.rect(x + 1, top, colW - 1, headH, v.editing ? SelectSoft : Select, true);
        const std::string name = (file ? "F" + std::to_string(file + 1) + " " : std::string()) + "List " + std::to_string(cc + 1);
        ui::textCenter(c, x + colW / 2, top + 2, name.c_str(), headSel && !v.editing ? SelectInk : formula ? Accent : Ink, font::Face::Small);
        if (formula) c.hLine(x + 6, top + headH - 2, colW - 12, headSel ? SelectInk : Accent);
        if (sub) {
            const bool sel = v.row == StatisticsApp::SubRow && v.col == cc;
            if (sel) c.rect(x + 1, top + headH, colW - 1, subH, v.editing ? SelectSoft : Select, true);
            ui::textCenter(c, x + colW / 2, top + headH + 1, ctx.ws.listName(ci).c_str(), sel && !v.editing ? SelectInk : Accent, font::Face::Small);
        }
        c.vLine(x, top, headH + subH + visibleRows * rowH, Faint);
    }
    if (sub) ui::textRight(c, labelW - 3, top + headH + 1, "SUB", Muted, font::Face::Small);
    if (v.firstCol > 0) ui::text(c, 1, top + 2, "\xE2\x97\x80", Accent, font::Face::Small);
    if (v.firstCol + cols < 26) ui::textRight(c, ui::ScreenW - 1, top + 2, "\xE2\x96\xB6", Accent, font::Face::Small);
    const int gridTop = top + headH + subH;
    for (int r = 0; r < visibleRows; ++r) {
        const int rr = v.firstRow + r, y = gridTop + r * rowH;
        char lbl[16]; std::snprintf(lbl, sizeof lbl, "%d", rr + 1);
        ui::textRight(c, labelW - 3, y + 3, lbl, Muted, font::Face::Small);
        for (int k = 0; k < cols; ++k) {
            const int cc = v.firstCol + k, x = labelW + k * colW;
            const auto& l = ctx.ws.lists[static_cast<std::size_t>(cc)];
            const bool sel = rr == v.row && cc == v.col;
            if (sel) c.rect(x + 1, y, colW - 1, rowH, v.editing ? SelectSoft : Select, true);
            if (static_cast<std::size_t>(rr) < l.size()) {
                const double val = l[static_cast<std::size_t>(rr)];
                std::string s = formatReal(val, ctx.ws.settings.display);
                const int maxGlyphs = (colW - 4) / 6;
                if (static_cast<int>(font::glyphCount(s.c_str())) > maxGlyphs) s = formatReal(val, {DisplayMode::Sci, static_cast<std::uint8_t>(std::max(1, maxGlyphs - 5))});
                // E10: i dati nel colore della lista.
                #if FXAI_MODE_SPREADSHEET
                const std::uint8_t own = ctx.ws.listDataColor(ctx.ws.settings.listFile, static_cast<std::size_t>(cc), static_cast<std::size_t>(rr));
#else
                const std::uint8_t own = ctx.ws.statistics.listColor[static_cast<std::size_t>(cc)];
#endif
                const std::uint16_t ink = sel && !v.editing ? SelectInk : statplot::paletteColor(own);
                ui::textRight(c, x + colW - 3, y + 3, s.c_str(), ink, font::Face::Small);
            }
        }
        c.hLine(labelW, y + rowH - 1, ui::ScreenW - labelW, Grid);
    }
    const int ey = bottom - editH + 3;
    c.hLine(0, bottom - editH, ui::ScreenW, Faint);
    const std::size_t ci = static_cast<std::size_t>(v.col);
    if (v.editing) {
        const char* prefix = v.row == StatisticsApp::HeadRow ? "=" : nullptr;
        int x = 6;
        if (prefix) x += ui::text(c, 6, ey, ("List " + std::to_string(v.col + 1) + " " + prefix).c_str(), Accent) + 4;
        v.editor.draw(c, x, ey, ui::ScreenW - x - 6, Ink);
    } else if (v.row == StatisticsApp::HeadRow) {
        const std::string& f = ctx.ws.statistics.listFormula[ci];
        ui::textFit(c, 6, ey, "List " + std::to_string(v.col + 1) + (f.empty() ? std::string("  (EXE: formula)") : " = " + f), ui::ScreenW - 12, Muted);
    } else if (v.row == StatisticsApp::SubRow) {
        ui::text(c, 6, ey, ("SUB: " + ctx.ws.listName(ci)).c_str(), Muted);
    } else if (static_cast<std::size_t>(v.row) < ctx.ws.lists[ci].size()) {
        ui::text(c, 6, ey, formatReal(ctx.ws.lists[ci][static_cast<std::size_t>(v.row)], ctx.ws.settings.display).c_str(), Muted);
    }
}
void drawTitle(gfx::Canvas& c, const std::string& title) {
    const int top = ui::ContentTop + 1;
    c.rect(0, top, ui::ScreenW, 20, SelectSoft, true);
    ui::textFit(c, 6, top + 2, title, ui::ScreenW - 12, Ink);
}
std::string formTitle(const View& v) {
    if (isDistForm(v.formKind)) return dist::kindName(distKindOf(v.formKind));
    return v.formKind >= 0 && v.formKind < TestKindCount ? kTestTitles[v.formKind] : "";
}
} // namespace

void StatisticsApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.matrix.isOpen()) { v.matrix.draw(ctx, c); return; }
    ui::clear(c);
#if FXAI_MODE_SPREADSHEET
    ctx.drawStatus(c, v.source ? v.source->title() : "STATISTICS");
#else
    ctx.drawStatus(c, "STATISTICS");
#endif
    const int top = ui::ContentTop + 1, bottom = ui::ContentBottom;
    switch (v.screen) {
    case Screen::Lists: drawEditor(ctx, v, c); break;
    case Screen::Results: v.results.draw(c, top, bottom); break;
    case Screen::Graph:
#if FXAI_MODE_SPREADSHEET
        if (v.source) {
            const bool flat = v.tracing && !v.plots.empty() && (v.plots[0].g.type == GraphType::Pie || v.plots[0].g.type == GraphType::Bar);
            statplot::drawCells(c, v.window, v.plots, v.overlay ? &v.fit : nullptr, ctx.ws, flat ? static_cast<int>(v.traceIndex) : -1);
            bool linked = false;
            for (const auto& p : v.plots) linked = linked || (p.cells && p.g.colorLink != 0);
            if (linked) {                                       // indicatore di Color Link nella barra di stato
                const int x = ui::ScreenW - 26 - 8 - font::measure(font::Face::Small, v.source->title()).width - 16;
                for (int k = 0; k < 4; ++k) c.rect(x + (k % 2) * 6, 3 + (k / 2) * 6, 5, 5, statplot::paletteColor(static_cast<std::uint8_t>(k)), true);
            }
        } else
#endif
        statplot::draw(c, v.window, v.plots, v.overlay ? &v.fit : nullptr, ctx.ws);
        if (v.tracing && !v.plots.empty()) {
            double x = 0, y = 0;
            std::string label;
            if (statplot::tracePoint(v.plots[v.tracePlot], v.traceIndex, x, y, label)) statplot::drawTraceCursor(c, v.window, x, y);
            c.rect(0, bottom - 16, ui::ScreenW, 16, Bg, true);
            ui::textFit(c, 4, bottom - 15, v.traceLabel, ui::ScreenW - 8, Ink, font::Face::Small);
        }
        if (v.ycal) {
            const auto fits = drawnFits(v);
            const std::size_t i = std::min(v.ycalPlot, fits.size() - 1);
            std::string line = std::string(stats::regModel(fits[i]->type));
            if (v.ycal == 1) line += "  \xE2\x86\x91 \xE2\x86\x93  EXE";
            else {
                if (v.ycalX >= v.window.xmin && v.ycalX <= v.window.xmax && v.ycalY >= v.window.ymin && v.ycalY <= v.window.ymax) statplot::drawTraceCursor(c, v.window, v.ycalX, v.ycalY);
                line = ctx.ws.graph.settings.coord ? "x=" + fmt(ctx, v.ycalX) + "  y=" + fmt(ctx, v.ycalY) : std::string();
            }
            if (!line.empty()) { c.rect(0, bottom - 16, ui::ScreenW, 16, Bg, true); ui::textFit(c, 4, bottom - 15, line, ui::ScreenW - 8, Ink, font::Face::Small); }
        }
        break;
    case Screen::Form: case Screen::Set: case Screen::Select: case Screen::CalcSet: case Screen::Setup: case Screen::VWindow: case Screen::HistAsk: {
        std::string title;
        switch (v.screen) {
        case Screen::Form: title = formTitle(v); break;
        case Screen::Set: title = "StatGraph" + std::to_string(v.setGraph + 1); break;
        case Screen::Select: title = "SELECT  DrawOn / DrawOff"; break;
        case Screen::CalcSet: title = "SET  1-VAR / 2-VAR"; break;
        case Screen::Setup: title = v.formKind == -2 ? "CSV SET  formato" : "SET UP  Statistics"; break;
        case Screen::VWindow: title = "V-Window"; break;
        default: title = "Histogram  Start / Width"; break;
        }
        drawTitle(c, title);
        v.form.draw(c, top + 24, bottom);
        break;
    }
    case Screen::Copy:
        drawTitle(c, "COPY  " + std::string(stats::regModel(v.fit.type)) + "  \xE2\x86\x92 Yn");
        v.copyList.draw(c, gfx::Rect{0, top + 22, ui::ScreenW, bottom - top - 22}, 18);
        break;
    case Screen::Running: {
        drawTitle(c, "Calcolo in corso");
        const int pct = v.runner.percent();
        const std::string t = pct >= 0 ? std::to_string(pct) + " %" : "...";
        ui::textCenter(c, ui::ScreenW / 2, top + 100, t.c_str(), Ink);
        c.rect(40, top + 124, ui::ScreenW - 80, 10, Faint, false);
        if (pct > 0) c.rect(41, top + 125, (ui::ScreenW - 82) * pct / 100, 8, Accent, true);
        ui::textCenter(c, ui::ScreenW / 2, top + 150, "AC: Break", Muted, font::Face::Small);
        break;
    }
    case Screen::DistGraph:
        drawDistributionGraph(c, statplot::plotArea(), v.distGraph, v.graphLines);
        if (v.distGraph.pcal) {
            c.rect(0, bottom - 17, ui::ScreenW, 17, Bg, true);
            ui::text(c, 4, bottom - 16, ("x=" + fmt(ctx, v.distGraph.markX)).c_str(), Ink);
            ui::text(c, 160, bottom - 16, ("p=" + fmt(ctx, v.distGraph.markY)).c_str(), Ink);
        }
        if (v.testShow) {
            c.rect(0, bottom - 17, ui::ScreenW, 17, Bg, true);
            static const char* const name[] = {"", "z=", "t=", "\xCF\x87\xC2\xB2=", "F="};
            ui::text(c, 4, bottom - 16, (v.testShow == 1 ? name[static_cast<int>(v.outcome.curve)] + fmt(ctx, v.distGraph.markX)
                                                          : "p=" + fmt(ctx, v.outcome.rows.size() > 1 ? v.outcome.rows[1].value : 0)).c_str(), Ink);
        }
        break;
    case Screen::Interaction:
        statplot::drawInteraction(c, v.anova, v.testColor, v.traceA, v.traceB);
        if (v.traceA >= 0) {
            c.rect(0, bottom - 17, ui::ScreenW, 17, Bg, true);
            ui::text(c, 4, bottom - 16, ("A=" + std::to_string(v.traceA + 1)).c_str(), Ink);
            ui::text(c, 160, bottom - 16, ("M=" + fmt(ctx, v.anova.cellMeans[static_cast<std::size_t>(v.traceA) * v.anova.levelsB.size() + static_cast<std::size_t>(v.traceB)])).c_str(), Ink);
        }
        break;
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.dialog.draw(c);
    if (v.warning.differs) drawInverseWarning(c, v.warning, ctx.ws.settings.display);
}

// ---------------------------------------------------------------- accessori (test e simulatore)
StatisticsApp::Screen StatisticsApp::screen() const noexcept { return v_ ? v_->screen : Screen::Lists; }
std::string StatisticsApp::screenName() const {
    if (!v_) return "closed";
    static const char* const n[] = {"lists", "results", "graph", "form", "set", "select", "calcset", "setup", "vwindow", "histask", "copy", "running", "distgraph", "interaction"};
    return n[static_cast<int>(v_->screen)];
}
bool StatisticsApp::ycalValue(double x) const noexcept { return v_ && v_->ycal == 2 && v_->ycalX == x; }
double StatisticsApp::ycalY() const noexcept { return v_ ? v_->ycalY : 0; }
bool StatisticsApp::matrixOpen() const noexcept { return v_ && v_->matrix.isOpen(); }
bool StatisticsApp::warningShown() const noexcept { return v_ && v_->warning.differs; }
const dist::GraphModel& StatisticsApp::distributionGraph() const noexcept { static const dist::GraphModel empty; return v_ ? v_->distGraph : empty; }
const ResultList& StatisticsApp::results() const noexcept { static const ResultList empty; return v_ ? v_->results : empty; }
int StatisticsApp::cursorRow() const noexcept { return v_ ? v_->row : 0; }
int StatisticsApp::cursorColumn() const noexcept { return v_ ? v_->col : 0; }
int StatisticsApp::firstColumn() const noexcept { return v_ ? v_->firstCol : 0; }
const Form& StatisticsApp::form() const noexcept { static const Form empty; return v_ ? v_->form : empty; }
const FileDialog& StatisticsApp::fileDialog() const noexcept { static const FileDialog empty; return v_ ? v_->dialog : empty; }
const char* const* StatisticsApp::softKeyLabels(Context& ctx) const {
    static const char* labels[6] = {};
    for (auto& l : labels) l = nullptr;
    if (v_) v_->shell.fkeys.labels(ctx.shift(), labels);
    return labels;
}
std::size_t StatisticsApp::drawnPlots() const noexcept { return v_ ? v_->plots.size() : 0; }
std::string StatisticsApp::traceText() const { return v_ && v_->tracing ? v_->traceLabel : std::string(); }
} // namespace fx::app
