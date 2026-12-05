// RECURSION (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base. v1.24.0:
// parita' con le sezioni 5-45...5-49 del manuale fx-CG50 (descrizione del
// comportamento, nessun codice copiato) — docs/RECURSION.md, voci RC-01...RC-39
// di docs/reports/ANALISI_FONTI_v1.24.0.md:
//  * elenco delle formule del tipo scelto (an, an+1, an+2) per an, bn, cn con
//    SEL+S (selezione, stile e colore di Graph), DELETE, TYPE, n.an·· (nomi
//    legati del tipo), SET (Start, End, origine a0/a1, termini iniziali, anStr)
//    e TABLE; SHIFT MENU = SET UP (ΣDisplay, Dual Screen, Draw Type);
//  * tabella a passi (AC = Break) con le colonne delle successioni selezionate
//    e le somme Σ; FORMULA, DEL, PHASE, WEB-GPH, GPH-CON, GPH-PLT;
//  * grafici sulla V-Window di Graph (condivisa) con TRACE, ZOOM (BOX, FACTOR,
//    IN, OUT, AUTO, ORIG, + e −), V-WIN, SKETCH (Cls, Plot, Line, Vert, Hztl),
//    pan con le frecce e G⇔T; G-Solve non c'e' (come sulla calcolatrice);
//  * WEB a passi (EXE una linea, ↑↓ la successione) con il giudizio di
//    convergenza (estensione: converge, diverge, ciclo, indeterminato);
//  * Dual Screen T+G: grafico sopra e tabella sotto, come TABLE (5-37).
// FILE (OPEN, SAVE·AS dei .pcrecur) e' nel menu OPTN dell'elenco.
#include "apps.hpp"
#include "graph2d.hpp"
#include "graph_view.hpp"
#include "recursion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
using rec::Type;
namespace {
enum Act : int {
    ActSelect = 0, ActStyle, ActColor, ActDelete, ActTypeAn, ActTypeAn1, ActTypeAn2, ActSet, ActTable,
    ActInsN, ActInsA, ActInsA1, ActInsB, ActInsB1, ActInsC, ActInsC1,
    ActOrigin0, ActOrigin1, ActOk, ActVwin,
    ActFormula, ActDel, ActPhase, ActWeb, ActCon, ActPlt, ActConA, ActConS, ActPltA, ActPltS,
    ActPhA, ActPhS, ActPhAB, ActPhBC, ActPhAC, ActPhSAB, ActPhSBC, ActPhSAC,
    ActTrace, ActGT, ActZBox, ActZFactor, ActZIn, ActZOut, ActZAuto, ActZOrig,
    ActSkCls, ActSkPlot, ActSkLine, ActSkVert, ActSkHztl,
};
// ---- elenco delle formule
const FKeyPage kSelPage{{{"SELECT", ActSelect}, {"STYLE", ActStyle}, {"COLOR", ActColor}, {}, {}, {}}};
const FKeyMenu kSelMenu{&kSelPage, 1, nullptr};
const FKeyPage kTypePage{{{"an", ActTypeAn}, {"an+1", ActTypeAn1}, {"an+2", ActTypeAn2}, {}, {}, {}}};
const FKeyMenu kTypeMenu{&kTypePage, 1, nullptr};
const FKeyPage kInsAnPage{{{"n", ActInsN}, {}, {}, {}, {}, {}}};
const FKeyMenu kInsAnMenu{&kInsAnPage, 1, nullptr};
const FKeyPage kInsAn1Page{{{"n", ActInsN}, {"an", ActInsA}, {"bn", ActInsB}, {"cn", ActInsC}, {}, {}}};
const FKeyMenu kInsAn1Menu{&kInsAn1Page, 1, nullptr};
const FKeyPage kInsAn2Pages[2] = {{{{"n", ActInsN}, {"an", ActInsA}, {"an+1", ActInsA1}, {"bn", ActInsB}, {"bn+1", ActInsB1}, {}}},
                                  {{{"cn", ActInsC}, {"cn+1", ActInsC1}, {}, {}, {}, {}}}};
const FKeyMenu kInsAn2Menu{kInsAn2Pages, 2, nullptr};
const FKeyPage kVwinShift{{{}, {}, {"V-WIN", ActVwin}, {}, {}, {}}};
// Indice = rec::typeIndex (An1 = 0, An2 = 1, An = 2, come i valori salvati della v1.17.0).
const FKeyPage kListPages[3] = {
    {{{"SEL+S", -1, &kSelMenu}, {"DELETE", ActDelete}, {"TYPE", -1, &kTypeMenu}, {"n.an\xC2\xB7\xC2\xB7", -1, &kInsAn1Menu}, {"SET", ActSet}, {"TABLE", ActTable}}},
    {{{"SEL+S", -1, &kSelMenu}, {"DELETE", ActDelete}, {"TYPE", -1, &kTypeMenu}, {"n.an\xC2\xB7\xC2\xB7", -1, &kInsAn2Menu}, {"SET", ActSet}, {"TABLE", ActTable}}},
    {{{"SEL+S", -1, &kSelMenu}, {"DELETE", ActDelete}, {"TYPE", -1, &kTypeMenu}, {"n.an\xC2\xB7\xC2\xB7", -1, &kInsAnMenu}, {"SET", ActSet}, {"TABLE", ActTable}}}};
const FKeyMenu kListMenus[3] = {{&kListPages[0], 1, &kVwinShift}, {&kListPages[1], 1, &kVwinShift}, {&kListPages[2], 1, &kVwinShift}};
// ---- SET, SET UP, V-WIN, FACTOR
const FKeyPage kSetPage{{{"a0", ActOrigin0}, {"a1", ActOrigin1}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kSetMenu{&kSetPage, 1, nullptr};
const FKeyPage kOkPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kOkMenu{&kOkPage, 1, nullptr};
// ---- tabella: PHASE e GPH con ΣDisplay On (menu an / Σan, 5-48)
const FKeyPage kConSPage{{{"an", ActConA}, {}, {}, {}, {}, {"\xCE\xA3" "an", ActConS}}};
const FKeyMenu kConSMenu{&kConSPage, 1, nullptr};
const FKeyPage kPltSPage{{{"an", ActPltA}, {}, {}, {}, {}, {"\xCE\xA3" "an", ActPltS}}};
const FKeyMenu kPltSMenu{&kPltSPage, 1, nullptr};
const FKeyPage kPh2SPage{{{"an", ActPhA}, {}, {}, {}, {}, {"\xCE\xA3" "an", ActPhS}}};
const FKeyMenu kPh2SMenu{&kPh2SPage, 1, nullptr};
const FKeyPage kPh3Page{{{"a\xE2\x80\xA2" "b", ActPhAB}, {"b\xE2\x80\xA2" "c", ActPhBC}, {"a\xE2\x80\xA2" "c", ActPhAC}, {}, {}, {}}};
const FKeyMenu kPh3Menu{&kPh3Page, 1, nullptr};
const FKeyPage kPh3SPage{{{"a\xE2\x80\xA2" "b", ActPhAB}, {"b\xE2\x80\xA2" "c", ActPhBC}, {"a\xE2\x80\xA2" "c", ActPhAC},
                          {"\xCE\xA3" "a\xE2\x80\xA2" "b", ActPhSAB}, {"\xCE\xA3" "b\xE2\x80\xA2" "c", ActPhSBC}, {"\xCE\xA3" "a\xE2\x80\xA2" "c", ActPhSAC}}};
const FKeyMenu kPh3SMenu{&kPh3SPage, 1, nullptr};
const FKeyPage kTableShift{{{}, {}, {"V-WIN", ActVwin}, {}, {}, {"G\xE2\x87\x94T", ActGT}}};
// [sigma][menu di PHASE: 0 diretto, 1 an/Σan, 2 tre successioni]
const FKeyPage kTablePages[2][3] = {
    {{{{"FORMULA", ActFormula}, {"DEL", ActDel}, {"PHASE", ActPhase}, {"WEB-GPH", ActWeb}, {"GPH-CON", ActCon}, {"GPH-PLT", ActPlt}}},
     {{{"FORMULA", ActFormula}, {"DEL", ActDel}, {"PHASE", ActPhase}, {"WEB-GPH", ActWeb}, {"GPH-CON", ActCon}, {"GPH-PLT", ActPlt}}},
     {{{"FORMULA", ActFormula}, {"DEL", ActDel}, {"PHASE", -1, &kPh3Menu}, {"WEB-GPH", ActWeb}, {"GPH-CON", ActCon}, {"GPH-PLT", ActPlt}}}},
    {{{{"FORMULA", ActFormula}, {"DEL", ActDel}, {"PHASE", ActPhase}, {"WEB-GPH", ActWeb}, {"GPH-CON", -1, &kConSMenu}, {"GPH-PLT", -1, &kPltSMenu}}},
     {{{"FORMULA", ActFormula}, {"DEL", ActDel}, {"PHASE", -1, &kPh2SMenu}, {"WEB-GPH", ActWeb}, {"GPH-CON", -1, &kConSMenu}, {"GPH-PLT", -1, &kPltSMenu}}},
     {{{"FORMULA", ActFormula}, {"DEL", ActDel}, {"PHASE", -1, &kPh3SMenu}, {"WEB-GPH", ActWeb}, {"GPH-CON", -1, &kConSMenu}, {"GPH-PLT", -1, &kPltSMenu}}}}};
const FKeyMenu kTableMenus[2][3] = {
    {{&kTablePages[0][0], 1, &kTableShift}, {&kTablePages[0][1], 1, &kTableShift}, {&kTablePages[0][2], 1, &kTableShift}},
    {{&kTablePages[1][0], 1, &kTableShift}, {&kTablePages[1][1], 1, &kTableShift}, {&kTablePages[1][2], 1, &kTableShift}}};
// ---- grafico: TRACE, ZOOM, V-WIN, SKETCH, (G-Solve assente), G⇔T, anche con SHIFT
const FKeyPage kZoomPage{{{"BOX", ActZBox}, {"FACTOR", ActZFactor}, {"IN", ActZIn}, {"OUT", ActZOut}, {"AUTO", ActZAuto}, {"ORIG", ActZOrig}}};
const FKeyMenu kZoomMenu{&kZoomPage, 1, nullptr};
const FKeyPage kSketchPage{{{"Cls", ActSkCls}, {"Plot", ActSkPlot}, {"Line", ActSkLine}, {"Vert", ActSkVert}, {"Hztl", ActSkHztl}, {}}};
const FKeyMenu kSketchMenu{&kSketchPage, 1, nullptr};
const FKeyPage kGraphPage{{{"TRACE", ActTrace}, {"ZOOM", -1, &kZoomMenu}, {"V-WIN", ActVwin}, {"SKETCH", -1, &kSketchMenu}, {}, {"G\xE2\x87\x94T", ActGT}}};
const FKeyMenu kGraphMenu{&kGraphPage, 1, &kGraphPage};

enum Screen : int { List, Set, Setup, Window, Factor, TableScr, Graph };
enum class Kind : std::uint8_t { None, Con, Plt, Phase, Web };
enum class Pointer : std::uint8_t { None, Box1, Box2, Plot, Line1, Line2, Vert, Hztl };
enum Tag : int { AskFormula = 1, ConfirmDelete, ConfirmDel, MenuStyle, MenuColor, MenuFile };
struct Sketch { int kind; double x0, y0, x1, y1; };          // 0 punto, 1 segmento, 2 verticale, 3 orizzontale
constexpr const char* kPointerNames[] = {"", "box1", "box2", "plot", "line1", "line2", "vert", "hztl"};
constexpr const char* kKindNames[] = {"", "con", "plt", "phase", "web"};
} // namespace

struct RecursionApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::Recursion};
    Form form;
    int line{0};
    // tabella
    step::Runner runner;
    std::unique_ptr<rec::Table> task;
    rec::Setup setup;
    std::vector<rec::Row> rows;
    std::vector<int> cols;                                    // successioni mostrate
    int row{0}, col{0}, firstRow{0}, firstCol{0};
    bool haveTable{false};
    // grafico
    Kind kind{Kind::None};
    bool sums{false};
    int phaseX{0}, phaseY{1};
    ViewWindow orig;
    bool tracing{false};
    int traceSeq{0}, traceIdx{0};
    Pointer pointer{Pointer::None};
    double px{0}, py{0}, bx{0}, by{0};
    std::vector<Sketch> sketches;
    bool graphFocus{true};                                    // Dual Screen: tasti al grafico o alla tabella
    int formOrigin{0};                                        // origine mostrata nel SET (prima di OK)
    // WEB
    std::array<std::unique_ptr<rec::WebFunction>, rec::Seqs> web;
    std::array<int, rec::Seqs> webLines{};
    std::array<std::string, rec::Seqs> verdict;
    std::unique_ptr<rec::Judge> judge;
    int judgeSeq{-1};
    int webSeq{0};
    std::array<std::vector<std::int16_t>, rec::Seqs> webCurve;   // y = f(x) in punti di schermo
    // testi mostrati in basso (anche per i test)
    std::string cellText, traceText, verdictText;
    ScreenStack screens;
};

RecursionApp::RecursionApp() = default;
RecursionApp::~RecursionApp() = default;

namespace {
using V = RecursionApp::View;
rec::State& st(Context& ctx) { return ctx.ws.recursion; }
int ti(Context& ctx) { return rec::typeIndex(st(ctx).type); }
const std::string& formulaOf(Context& ctx, int s) {
    if (st(ctx).type == Type::An1 && s == 0) return ctx.ws.modeVars.recFormula;
    return st(ctx).f[static_cast<std::size_t>(ti(ctx))][static_cast<std::size_t>(s)];
}
void invalidate(Context& ctx, V& v) {
    st(ctx).table = false;
    v.haveTable = false;
    v.rows.clear();
    v.kind = Kind::None;
    ctx.markDirty();
}
void setFormula(Context& ctx, V& v, int s, const std::string& f) {
    if (!f.empty()) {
        const std::string e = rec::checkFormula(st(ctx).type, f);
        if (!e.empty()) {
            if (e.rfind("Syntax", 0) == 0) throw SyntaxError(e, 0);
            throw MathError(e);
        }
    }
    if (st(ctx).type == Type::An1 && s == 0) ctx.ws.setRecursionFormula(f);
    else st(ctx).f[static_cast<std::size_t>(ti(ctx))][static_cast<std::size_t>(s)] = f;
    if (!f.empty()) st(ctx).select[static_cast<std::size_t>(ti(ctx))][static_cast<std::size_t>(s)] = true;   // come una formula nuova di Graph
    invalidate(ctx, v);
}
std::string prompt(Context& ctx, int s) { return rec::termName(st(ctx).type, s) + "="; }
void showScreen(V& v, int s) { if (v.screens.top() != s) v.screens.push(s); }
void back(V& v) { if (!v.screens.pop()) v.screens.reset(List); }
int screen(const V& v) { return v.screens.top(); }

// ---------------------------------------------------------------- SET, SET UP, V-WIN, FACTOR
void fillSet(Context& ctx, V& v, int origin) {
    // I testi gia' scritti restano quando si cambia l'origine.
    std::vector<std::pair<std::string, std::string>> typed;
    for (const FormField& f : v.form.fields) typed.emplace_back(f.label, f.text);
    auto text = [&](const std::string& label, double value) {
        for (const auto& p : typed) if (p.first == label) return p.second;
        return formNumber(value);
    };
    const ModeVariables& m = ctx.ws.modeVars;
    v.form.fields = {numberField("Start", text("Start", m.recStart)), numberField("End", text("End", m.recEnd))};
    const Type t = st(ctx).type;
    if (t != Type::An)
        for (int s = 0; s < rec::Seqs; ++s)
            for (int k = 0; k < (t == Type::An2 ? 2 : 1); ++k) {
                const std::string label = std::string(rec::seqName(s)) + std::to_string(origin + k);
                v.form.fields.push_back(numberField(label, text(label, m.recInitial[static_cast<std::size_t>(rec::initIndex(s, origin, k))])));
            }
    for (int s = 0; s < rec::Seqs; ++s) {
        const std::string label = std::string(rec::seqName(s)) + "nStr";
        v.form.fields.push_back(numberField(label, text(label, m.recNStart[static_cast<std::size_t>(s)])));
    }
    v.form.selected = std::min(v.form.selected, static_cast<int>(v.form.fields.size()) - 1);
    if (v.form.selected < 0) v.form.selected = 0;
}
void applySet(Context& ctx, V& v) {
    const double a = v.form.number(ctx, 0), b = v.form.number(ctx, 1);
    if (a != std::floor(a) || b != std::floor(b) || a < v.formOrigin || b > rec::MaxN || a >= b)
        throw MathError(std::string("Range ERROR: ") + (v.formOrigin ? "1" : "0") + " <= Start < End <= 999 (interi)");
    ModeVariables m = ctx.ws.modeVars;
    m.recStart = a; m.recEnd = b;
    std::size_t i = 2;
    const Type t = st(ctx).type;
    if (t != Type::An)
        for (int s = 0; s < rec::Seqs; ++s)
            for (int k = 0; k < (t == Type::An2 ? 2 : 1); ++k) m.recInitial[static_cast<std::size_t>(rec::initIndex(s, v.formOrigin, k))] = v.form.number(ctx, i++);
    for (int s = 0; s < rec::Seqs; ++s) m.recNStart[static_cast<std::size_t>(s)] = v.form.number(ctx, i++);
    ctx.ws.modeVars = m;
    st(ctx).origin = static_cast<std::uint8_t>(v.formOrigin);
    invalidate(ctx, v);
}
void fillSetup(Context& ctx, V& v) {
    v.form.fields = {choiceField("\xCE\xA3" "Display", {"On", "Off"}, st(ctx).sigma ? 0 : 1),
                     choiceField("Dual Screen", {"T+G", "Off"}, st(ctx).dual ? 0 : 1),
                     choiceField("Draw Type", {"Connect", "Plot"}, ctx.ws.graph.settings.plotDraw ? 1 : 0)};
    v.form.selected = 0;
}
void applySetupForm(Context& ctx, V& v) {
    const bool sigma = v.form.fields[0].choice == 0;
    if (sigma != st(ctx).sigma) v.kind = Kind::None;          // le colonne della tabella cambiano
    st(ctx).sigma = sigma;
    st(ctx).dual = v.form.fields[1].choice == 0;
    ctx.ws.graph.settings.plotDraw = v.form.fields[2].choice == 1;
    ctx.markDirty();
}
void fillWindow(Context& ctx, V& v) {
    const ViewWindow& w = ctx.ws.view;
    v.form.fields = {numberField("Xmin", formNumber(w.xmin)), numberField("Xmax", formNumber(w.xmax)), numberField("Xscale", formNumber(w.xscl)),
                     numberField("Ymin", formNumber(w.ymin)), numberField("Ymax", formNumber(w.ymax)), numberField("Yscale", formNumber(w.yscl))};
    v.form.selected = 0;
}
void applyWindow(Context& ctx, V& v) {
    ViewWindow w = ctx.ws.view;
    w.xmin = v.form.number(ctx, 0); w.xmax = v.form.number(ctx, 1); w.xscl = v.form.number(ctx, 2);
    w.ymin = v.form.number(ctx, 3); w.ymax = v.form.number(ctx, 4); w.yscl = v.form.number(ctx, 5);
    const std::string e = validateView(w);
    if (!e.empty()) throw MathError(e);
    ctx.ws.view = w;                                          // la V-Window di Graph, condivisa
    ctx.markDirty();
}
void fillFactor(Context& ctx, V& v) {
    v.form.fields = {numberField("Xfact", formNumber(ctx.ws.graph.settings.xFactor)), numberField("Yfact", formNumber(ctx.ws.graph.settings.yFactor))};
    v.form.selected = 0;
}
void applyFactor(Context& ctx, V& v) {
    const double x = v.form.number(ctx, 0), y = v.form.number(ctx, 1);
    if (!(x > 0) || !(y > 0) || !std::isfinite(x) || !std::isfinite(y)) throw MathError("Range ERROR: fattori di zoom > 0");
    ctx.ws.graph.settings.xFactor = x; ctx.ws.graph.settings.yFactor = y;
    ctx.markDirty();
}

// ---------------------------------------------------------------- tabella
const FKeyMenu* tableMenu(Context& ctx, const V& v) {
    const int n = static_cast<int>(v.cols.size());
    const int phase = n >= 3 ? 2 : (n == 2 && st(ctx).sigma ? 1 : 0);
    return &kTableMenus[st(ctx).sigma ? 1 : 0][phase];
}
rec::Setup setupOf(Context& ctx) {
    const ModeVariables& m = ctx.ws.modeVars;
    return rec::setupOf(st(ctx), m.recFormula, m.recStart, m.recEnd, m.recInitial);
}
void startTable(Context& ctx, V& v) {
    rec::Setup s = setupOf(ctx);
    std::vector<int> cols;
    const auto& sel = st(ctx).select[static_cast<std::size_t>(ti(ctx))];
    for (int k = 0; k < rec::Seqs; ++k) if (!s.f[static_cast<std::size_t>(k)].empty() && sel[static_cast<std::size_t>(k)]) cols.push_back(k);
    const std::string e = rec::validate(s);
    if (!e.empty()) { if (e.rfind("Syntax", 0) == 0) throw SyntaxError(e, 0); throw MathError(e); }
    if (cols.empty()) throw MathError("Math ERROR: nessuna successione selezionata");
    v.runner.reset();
    v.rows.clear();
    v.task = std::make_unique<rec::Table>(s, ctx.ws.evalContext());
    v.setup = s;
    v.cols = std::move(cols);
    v.row = v.col = v.firstRow = v.firstCol = 0;
    v.kind = Kind::None;
    v.haveTable = false;
    v.runner.start(*v.task, step::Runner::Config{200, 25});
    v.screens.reset(List);
    v.screens.push(TableScr);
    v.shell.fkeys.set(tableMenu(ctx, v));
}
void finishTable(Context& ctx, V& v) {
    if (!v.task) return;
    v.rows = v.task->takeRows();
    v.task.reset();
    v.haveTable = true;
    st(ctx).table = true;
    ctx.markDirty();
}
int columnsShown(Context& ctx, const V& v) { return static_cast<int>(v.cols.size()) * (st(ctx).sigma ? 2 : 1); }
// Colonna c della tabella (dopo n): successione e somma.
void columnOf(Context& ctx, const V& v, int c, int& seq, bool& sum) {
    const int n = static_cast<int>(v.cols.size());
    sum = st(ctx).sigma && c >= n;
    seq = v.cols[static_cast<std::size_t>(sum ? c - n : c)];
}
std::string number(double d) {
    char b[24];
    std::snprintf(b, sizeof b, "%.6g", d == 0 ? 0.0 : d);
    return b;
}

// ---------------------------------------------------------------- grafici
graph::Viewport viewportOf(Context& ctx) {
    return graphview::viewport(ctx.ws.view, st(ctx).dual ? graphview::Pane::Main : graphview::Pane::Full);
}
gfx::Rect paneOf(Context& ctx) { return graphview::paneRect(st(ctx).dual ? graphview::Pane::Main : graphview::Pane::Full); }
double valueAt(const V& v, int seq, int idx, bool sum) {
    const rec::Row& r = v.rows[static_cast<std::size_t>(idx)];
    return sum ? r.sum[seq] : r.v[seq];
}
void pointOf(const V& v, int seq, int idx, double& x, double& y) {
    if (v.kind == Kind::Phase) { x = valueAt(v, v.phaseX, idx, v.sums); y = valueAt(v, v.phaseY, idx, v.sums); }
    else { x = v.setup.start + idx; y = valueAt(v, seq, idx, v.sums); }
}
void buildWebCurves(Context& ctx, V& v) {
    const graph::Viewport vp = viewportOf(ctx);
    for (int s = 0; s < rec::Seqs; ++s) {
        auto& xy = v.webCurve[static_cast<std::size_t>(s)];
        xy.clear();
        if (!v.web[static_cast<std::size_t>(s)]) continue;
        bool pen = false;
        for (int col = 0; col < vp.columns(); ++col) {
            double y = 0;
            const bool ok = v.web[static_cast<std::size_t>(s)]->eval(vp.xAt(col), y) && std::abs(vp.rowOf(y)) < 4.0 * vp.rows();
            if (!ok) { if (pen) { xy.push_back(graph::PenUp); xy.push_back(graph::PenUp); } pen = false; continue; }
            xy.push_back(static_cast<std::int16_t>(vp.left() + col));
            xy.push_back(static_cast<std::int16_t>(std::lround(vp.screenY(y))));
            pen = true;
        }
    }
}
void openGraph(Context& ctx, V& v, Kind kind, bool sums, int px = 0, int py = 1) {
    if (!v.haveTable || v.rows.empty()) throw MathError("Memory ERROR: nessuna tabella");
    if (sums && !st(ctx).sigma) sums = false;
    v.kind = kind; v.sums = sums; v.phaseX = px; v.phaseY = py;
    v.tracing = false; v.pointer = Pointer::None; v.traceIdx = 0; v.traceSeq = 0;
    v.orig = ctx.ws.view;
    v.graphFocus = true;
    showScreen(v, Graph);
    v.shell.fkeys.set(&kGraphMenu);
}
void openPhase(Context& ctx, V& v, int a, int b, bool sums) {
    auto has = [&](int s) { return std::find(v.cols.begin(), v.cols.end(), s) != v.cols.end(); };
    if (static_cast<int>(v.cols.size()) < 2 || !has(a) || !has(b)) throw MathError("Memory ERROR: PHASE richiede due successioni selezionate");
    openGraph(ctx, v, Kind::Phase, sums, std::min(a, b), std::max(a, b));   // la prima in ordine alfabetico su X
}
void openWeb(Context& ctx, V& v) {
    if (!v.haveTable) throw MathError("Memory ERROR: nessuna tabella");
    int first = -1;
    for (int s = 0; s < rec::Seqs; ++s) { v.web[static_cast<std::size_t>(s)].reset(); v.webLines[static_cast<std::size_t>(s)] = 0; v.verdict[static_cast<std::size_t>(s)].clear(); }
    std::string err;
    for (int s : v.cols) {
        const std::string e = rec::webCheck(v.setup, s);
        if (!e.empty()) { err = e; continue; }
        v.web[static_cast<std::size_t>(s)] = std::make_unique<rec::WebFunction>(v.setup.f[static_cast<std::size_t>(s)], s, ctx.ws.evalContext());
        if (first < 0) first = s;
    }
    if (first < 0) throw MathError(err.empty() ? "Math ERROR: WEB richiede an+1=f(an)" : err);
    v.judge.reset(); v.judgeSeq = -1;
    openGraph(ctx, v, Kind::Web, false);
    v.webSeq = first;
    buildWebCurves(ctx, v);
}
int webMaxLines(const V& v) { return 2 * (v.setup.end - v.setup.start); }
void startJudge(Context& ctx, V& v, int s) {
    v.runner.reset();
    v.judge = std::make_unique<rec::Judge>(*v.web[static_cast<std::size_t>(s)], ctx.ws.modeVars.recNStart[static_cast<std::size_t>(s)]);
    v.judgeSeq = s;
    v.runner.start(*v.judge, step::Runner::Config{200, 25});
}
void finishJudge(Context& ctx, V& v) {
    if (!v.judge || !v.judge->finished()) return;
    v.verdict[static_cast<std::size_t>(v.judgeSeq)] = rec::verdictText(v.judge->result(), ctx.ws.settings.display);
    v.judge.reset();
    v.judgeSeq = -1;
}
void webStep(Context& ctx, V& v) {
    const int s = v.webSeq;
    int& lines = v.webLines[static_cast<std::size_t>(s)];
    if (lines >= webMaxLines(v) || !v.verdict[static_cast<std::size_t>(s)].empty()) return;
    std::vector<double> xs, ys;
    if (!rec::webVertex(*v.web[static_cast<std::size_t>(s)], ctx.ws.modeVars.recNStart[static_cast<std::size_t>(s)], lines + 1, xs, ys)) {
        v.verdict[static_cast<std::size_t>(s)] = "diverge";              // f non definita: la ragnatela si ferma
        return;
    }
    ++lines;
    if (lines >= webMaxLines(v)) startJudge(ctx, v, s);
}
// Punti (indice delle righe) e curve mostrate: successioni del grafico.
std::vector<int> graphSeqs(const V& v) {
    if (v.kind == Kind::Phase) return {v.phaseX};
    if (v.kind == Kind::Web) {
        std::vector<int> out;
        for (int s = 0; s < rec::Seqs; ++s) if (v.web[static_cast<std::size_t>(s)]) out.push_back(s);
        return out;
    }
    return v.cols;
}
void autoZoom(Context& ctx, V& v) {
    double xmin = 1e300, xmax = -1e300, ymin = 1e300, ymax = -1e300;
    if (v.kind == Kind::Web) {
        // WEB: X e Y sono entrambi valori della successione (an, an+1) e anStr.
        for (int s : graphSeqs(v)) {
            double lo = ctx.ws.modeVars.recNStart[static_cast<std::size_t>(s)], hi = lo;
            for (const rec::Row& r : v.rows) { lo = std::min(lo, r.v[s]); hi = std::max(hi, r.v[s]); }
            xmin = std::min(xmin, lo); xmax = std::max(xmax, hi);
        }
        ymin = xmin; ymax = xmax;
    } else
    for (int s : graphSeqs(v))
        for (int i = 0; i < static_cast<int>(v.rows.size()); ++i) {
            double x, y;
            pointOf(v, s, i, x, y);
            xmin = std::min(xmin, x); xmax = std::max(xmax, x); ymin = std::min(ymin, y); ymax = std::max(ymax, y);
        }
    if (!(xmin <= xmax)) return;
    ViewWindow w = ctx.ws.view;
    if (xmax - xmin < 1e-9) { xmin -= 1; xmax += 1; }
    if (ymax - ymin < 1e-9) { ymin -= 1; ymax += 1; }
    const double mx = (xmax - xmin) * 0.05, my = (ymax - ymin) * 0.05;
    w.xmin = xmin - mx; w.xmax = xmax + mx; w.ymin = ymin - my; w.ymax = ymax + my;
    if (validateView(w).empty()) { ctx.ws.view = w; ctx.markDirty(); }
}
void setView(Context& ctx, V& v, const ViewWindow& w) {
    if (!validateView(w).empty()) throw MathError("Range ERROR: V-Window");
    ctx.ws.view = w;
    ctx.markDirty();
    if (v.kind == Kind::Web) buildWebCurves(ctx, v);
}
void startPointer(Context& ctx, V& v, Pointer p) {
    const ViewWindow& w = ctx.ws.view;
    v.pointer = p; v.tracing = false;
    v.px = (w.xmin + w.xmax) / 2; v.py = (w.ymin + w.ymax) / 2;
}
void pointerExe(Context& ctx, V& v) {
    switch (v.pointer) {
    case Pointer::Box1: v.bx = v.px; v.by = v.py; v.pointer = Pointer::Box2; return;
    case Pointer::Box2: {
        if (v.px == v.bx || v.py == v.by) return;              // riquadro vuoto: si aspetta
        setView(ctx, v, graph2d::zoomBox(ctx.ws.view, v.bx, v.by, v.px, v.py));
        v.pointer = Pointer::None;
        return;
    }
    case Pointer::Plot: v.sketches.push_back({0, v.px, v.py, v.px, v.py}); return;
    case Pointer::Line1: v.bx = v.px; v.by = v.py; v.pointer = Pointer::Line2; return;
    case Pointer::Line2: v.sketches.push_back({1, v.bx, v.by, v.px, v.py}); v.pointer = Pointer::None; return;
    case Pointer::Vert: v.sketches.push_back({2, v.px, 0, v.px, 0}); v.pointer = Pointer::None; return;
    case Pointer::Hztl: v.sketches.push_back({3, 0, v.py, 0, v.py}); v.pointer = Pointer::None; return;
    case Pointer::None: return;
    }
}
void traceStep(V& v, int d) {
    const int n = static_cast<int>(v.rows.size());
    if (n > 0) v.traceIdx = std::clamp(v.traceIdx + d, 0, n - 1);
}

// ---------------------------------------------------------------- disegno
void drawFormulaList(Context& ctx, V& v, gfx::Canvas& c) {
    const Type t = st(ctx).type;
    drawModeHeader(c, t == Type::An ? "an = f(n)" : t == Type::An1 ? "an+1 = f(n, an, bn, cn)" : "an+2 = f(n, an, an+1, bn, bn+1, cn, cn+1)");
    const int top = ui::ContentTop + 20;
    for (int s = 0; s < rec::Seqs; ++s) {
        const int y = top + s * 26;
        if (s == v.line) c.rect(0, y, ui::ScreenW, 24, SelectSoft, true);
        const std::string& f = formulaOf(ctx, s);
        const bool sel = st(ctx).select[static_cast<std::size_t>(ti(ctx))][static_cast<std::size_t>(s)] && !f.empty();
        const rec::Look& look = st(ctx).look[static_cast<std::size_t>(ti(ctx))][static_cast<std::size_t>(s)];
        // il segno "=" evidenziato (bianco sul colore della successione) = selezionata, come Graph
        const std::string name = rec::termName(st(ctx).type, s);
        const int pw = font::measure(font::Face::Medium, name.c_str()).width;
        const int rw = font::measure(font::Face::Medium, "=").width;
        const int lw = pw + rw + 2;
        ui::text(c, 4, y + 3, name.c_str(), Ink);
        if (sel) c.rect(4 + pw, y + 3, rw + 2, 18, graphview::lineColor(look.color), true);
        ui::text(c, 5 + pw, y + 3, "=", sel ? 0xFFFF : Ink);
        ui::textFit(c, 8 + lw, y + 3, rec::shown(f), ui::ScreenW - 60 - lw, Ink);
        ui::text(c, ui::ScreenW - 50, y + 7, lineStyleName(look.style), Muted, font::Face::Small);
    }
    const ModeVariables& m = ctx.ws.modeVars;
    char info[120];
    std::snprintf(info, sizeof info, "Start=%s End=%s  origine %s", formNumber(m.recStart).c_str(), formNumber(m.recEnd).c_str(),
                  st(ctx).origin ? "a1" : "a0");
    ui::text(c, 4, top + 3 * 26 + 6, info, Muted, font::Face::Small);
}
void drawTableArea(Context& ctx, V& v, gfx::Canvas& c, int top, int bottom, bool active) {
    const int ncols = columnsShown(ctx, v);
    const int colW = 70, firstW = 40;
    const int visible = std::max(1, (ui::ScreenW - firstW) / colW);
    if (v.col < v.firstCol) v.firstCol = v.col;
    if (v.col >= v.firstCol + visible) v.firstCol = v.col - visible + 1;
    c.rect(0, top, ui::ScreenW, 18, StatusBg, true);
    ui::textCenter(c, firstW / 2, top + 1, "n", Ink);
    for (int k = 0; k < visible && v.firstCol + k < ncols; ++k) {
        int seq; bool sum;
        columnOf(ctx, v, v.firstCol + k, seq, sum);
        const std::string name = std::string(sum ? "\xCE\xA3" : "") + rec::seqName(seq) + "n";
        const rec::Look& look = st(ctx).look[static_cast<std::size_t>(rec::typeIndex(v.setup.type))][static_cast<std::size_t>(seq)];
        ui::textCenter(c, firstW + k * colW + colW / 2, top + 1, name.c_str(), graphview::lineColor(look.color));
    }
    const int rowH = 18, rows = std::max(1, (bottom - top - 18 - 18) / rowH);
    const int n = static_cast<int>(v.rows.size());
    if (n > 0) v.row = std::clamp(v.row, 0, n - 1);
    if (v.row < v.firstRow) v.firstRow = v.row;
    if (v.row >= v.firstRow + rows) v.firstRow = v.row - rows + 1;
    for (int k = 0; k < rows && v.firstRow + k < n; ++k) {
        const int i = v.firstRow + k, y = top + 18 + k * rowH;
        ui::textRight(c, firstW - 4, y + 1, std::to_string(v.setup.start + i).c_str(), Ink);
        for (int j = 0; j < visible && v.firstCol + j < ncols; ++j) {
            int seq; bool sum;
            columnOf(ctx, v, v.firstCol + j, seq, sum);
            const int x = firstW + j * colW;
            const bool cur = i == v.row && v.firstCol + j == v.col;
            if (cur) c.rect(x, y, colW, rowH, active ? SelectSoft : Muted, active);
            ui::textRight(c, x + colW - 4, y + 1, number(valueAt(v, seq, i, sum)).c_str(), Ink);
        }
    }
    v.cellText.clear();
    if (n > 0 && ncols > 0) {
        int seq; bool sum;
        columnOf(ctx, v, std::clamp(v.col, 0, ncols - 1), seq, sum);
        v.cellText = std::string(sum ? "\xCE\xA3" : "") + rec::seqName(seq) + "n(" + std::to_string(v.setup.start + v.row) + ")=" + fmt(ctx, valueAt(v, seq, v.row, sum));
        ui::text(c, 4, bottom - 17, v.cellText.c_str(), Ink, font::Face::Small);
    }
    if (v.runner.running() && v.task) {
        const std::string p = std::to_string(std::max(0, v.runner.percent())) + "%";
        ui::textRight(c, ui::ScreenW - 4, bottom - 17, p.c_str(), Warn, font::Face::Small);
    }
}
void drawGraphArea(Context& ctx, V& v, gfx::Canvas& c) {
    const graph::Viewport vp = viewportOf(ctx);
    c.setClip(paneOf(ctx));
    graphview::drawFrame(c, vp, ctx.ws.graph.settings);
    const auto& looks = st(ctx).look[static_cast<std::size_t>(rec::typeIndex(v.setup.type))];
    const bool connect = v.kind == Kind::Con || (v.kind == Kind::Phase && !ctx.ws.graph.settings.plotDraw);
    auto dot = [&](double x, double y, std::uint16_t col) {
        const double sx = vp.screenX(x), sy = vp.screenY(y);
        if (vp.inside(sx, sy, 2)) c.rect(static_cast<int>(std::lround(sx)) - 1, static_cast<int>(std::lround(sy)) - 1, 3, 3, col, true);
    };
    if (v.kind == Kind::Web) {
        const graphview::Pen thin = graphview::penFor(LineStyle::Thin, false);
        graphview::mathSegment(c, vp, ctx.ws.view.xmin, ctx.ws.view.xmin, ctx.ws.view.xmax, ctx.ws.view.xmax, thin, Muted);   // y = x
        for (int s = 0; s < rec::Seqs; ++s) {
            if (!v.web[static_cast<std::size_t>(s)]) continue;
            const rec::Look& look = looks[static_cast<std::size_t>(s)];
            const std::uint16_t col = graphview::lineColor(look.color);
            const auto& xy = v.webCurve[static_cast<std::size_t>(s)];
            if (!ctx.ws.graph.settings.plotDraw) graphview::drawCurve(c, xy, graphview::penFor(look.style, false), col);
            else for (std::size_t i = 0; i + 1 < xy.size(); i += 6) if (xy[i] != graph::PenUp) c.pixel(xy[i], xy[i + 1], col);   // Plot: lo stile non vale
            std::vector<double> xs, ys;
            (void)rec::webVertex(*v.web[static_cast<std::size_t>(s)], ctx.ws.modeVars.recNStart[static_cast<std::size_t>(s)],
                                 v.webLines[static_cast<std::size_t>(s)], xs, ys);
            const graphview::Pen pen = graphview::penFor(LineStyle::Normal, false);
            for (std::size_t i = 0; i + 1 < xs.size(); ++i) graphview::mathSegment(c, vp, xs[i], ys[i], xs[i + 1], ys[i + 1], pen, col);
            if (s == v.webSeq && !xs.empty()) {                      // puntatore alla fine della ragnatela
                const int sx = static_cast<int>(std::lround(vp.screenX(xs.back()))), sy = static_cast<int>(std::lround(vp.screenY(ys.back())));
                c.line(sx - 4, sy, sx + 4, sy, Error); c.line(sx, sy - 4, sx, sy + 4, Error);
            }
        }
    } else {
        for (int s : graphSeqs(v)) {
            const rec::Look& look = looks[static_cast<std::size_t>(s)];
            const std::uint16_t col = graphview::lineColor(look.color);
            const graphview::Pen pen = graphview::penFor(look.style, false);
            double px = 0, py = 0;
            for (int i = 0; i < static_cast<int>(v.rows.size()); ++i) {
                double x, y;
                pointOf(v, s, i, x, y);
                if (connect && i > 0) graphview::mathSegment(c, vp, px, py, x, y, pen, col);
                else if (!connect) dot(x, y, col);
                px = x; py = y;
            }
        }
    }
    // SKETCH (mai salvati: ridisegnati dopo zoom e pan)
    const std::uint16_t skc = graphview::lineColor(ctx.ws.graph.settings.plotColor);
    const graphview::Pen skp = graphview::penFor(ctx.ws.graph.settings.sketchLine, false);
    const ViewWindow& w = ctx.ws.view;
    for (const Sketch& k : v.sketches) {
        if (k.kind == 0) dot(k.x0, k.y0, skc);
        else if (k.kind == 1) graphview::mathSegment(c, vp, k.x0, k.y0, k.x1, k.y1, skp, skc);
        else if (k.kind == 2) graphview::mathSegment(c, vp, k.x0, w.ymin, k.x0, w.ymax, skp, skc);
        else graphview::mathSegment(c, vp, w.xmin, k.y0, w.xmax, k.y0, skp, skc);
    }
    // TRACE e puntatore
    v.traceText.clear();
    if (v.tracing && !v.rows.empty()) {
        const std::vector<int> seqs = graphSeqs(v);
        const int s = seqs[static_cast<std::size_t>(std::clamp(v.traceSeq, 0, static_cast<int>(seqs.size()) - 1))];
        double x, y;
        pointOf(v, s, v.traceIdx, x, y);
        const int sx = static_cast<int>(std::lround(vp.screenX(x))), sy = static_cast<int>(std::lround(vp.screenY(y)));
        c.line(sx - 5, sy, sx + 5, sy, Error); c.line(sx, sy - 5, sx, sy + 5, Error);
        const std::string pre = v.sums ? "\xCE\xA3" : "";
        if (v.kind == Kind::Phase)
            v.traceText = "n=" + std::to_string(v.setup.start + v.traceIdx) + "  " + pre + rec::seqName(v.phaseX) + "n=" + fmt(ctx, x) + "  " + pre +
                          rec::seqName(v.phaseY) + "n=" + fmt(ctx, y);
        else v.traceText = "n=" + std::to_string(v.setup.start + v.traceIdx) + "  " + pre + rec::seqName(s) + "n=" + fmt(ctx, y);
    }
    if (v.pointer != Pointer::None) {
        const int sx = static_cast<int>(std::lround(vp.screenX(v.px))), sy = static_cast<int>(std::lround(vp.screenY(v.py)));
        c.line(sx - 4, sy, sx + 4, sy, Ink); c.line(sx, sy - 4, sx, sy + 4, Ink);
        if (v.pointer == Pointer::Box2 || v.pointer == Pointer::Line2) {
            const int bx = static_cast<int>(std::lround(vp.screenX(v.bx))), by = static_cast<int>(std::lround(vp.screenY(v.by)));
            if (v.pointer == Pointer::Box2) c.rect(std::min(bx, sx), std::min(by, sy), std::abs(sx - bx) + 1, std::abs(sy - by) + 1, Accent, false);
            else c.line(bx, by, sx, sy, skc);
        }
    }
    c.resetClip();
    const gfx::Rect pane = paneOf(ctx);
    const int textY = pane.y + pane.h - 15;
    v.verdictText.clear();
    if (v.kind == Kind::Web) {
        const int s = v.webSeq;
        const std::string& vd = v.verdict[static_cast<std::size_t>(s)];
        v.verdictText = std::string(rec::seqName(s)) + "n: " + (!vd.empty() ? vd
                        : v.judgeSeq == s ? std::string("giudizio... ") + std::to_string(std::max(0, v.runner.percent())) + "%"
                        : "EXE linea " + std::to_string(v.webLines[static_cast<std::size_t>(s)]) + "/" + std::to_string(webMaxLines(v)));
        ui::text(c, 4, textY, v.verdictText.c_str(), Ink, font::Face::Small);
    } else if (!v.traceText.empty()) ui::text(c, 4, textY, v.traceText.c_str(), Ink, font::Face::Small);
    else if (v.pointer != Pointer::None && ctx.ws.graph.settings.coord) {
        const std::string t = "X=" + fmt(ctx, v.px) + "  Y=" + fmt(ctx, v.py);
        ui::text(c, 4, textY, t.c_str(), Ink, font::Face::Small);
    }
}
} // namespace

void RecursionApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    v_->screens.reset(List);
    v_->shell.fkeys.set(&kListMenus[ti(ctx)]);
}
void RecursionApp::leave(Context&) { v_.reset(); }
std::string RecursionApp::screenName() const {
    if (!v_) return "closed";
    static const char* const n[] = {"list", "set", "setup", "window", "factor", "table", "graph"};
    const int s = v_->screens.top();
    if (s == Graph && v_->kind == Kind::Web) return "web";
    return n[s];
}
RecursionApp::Probe RecursionApp::probe() const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    p.screen = screenName();
    p.line = v.line;
    p.field = v.form.selected;
    p.rows = v.rows.size();
    p.firstN = v.setup.start;
    p.columns = v.cols;
    p.row = v.row; p.col = v.col;
    p.cell = v.cellText;
    p.graph = kKindNames[static_cast<int>(v.kind)];
    p.sums = v.sums;
    p.phaseX = v.kind == Kind::Phase ? v.phaseX : -1;
    p.phaseY = v.kind == Kind::Phase ? v.phaseY : -1;
    p.tracing = v.tracing;
    p.trace = v.traceText;
    p.pointer = kPointerNames[static_cast<int>(v.pointer)];
    p.sketches = v.sketches.size();
    p.webSeq = v.kind == Kind::Web ? v.webSeq : -1;
    p.webLines = v.webLines;
    p.verdict = v.verdictText;
    p.running = v.runner.running();
    p.editing = v.shell.ask.active();
    p.dualTable = !v.graphFocus;
    const char* labels[6];
    v.shell.fkeys.labels(false, labels);
    for (int i = 0; i < 6; ++i) p.fkeys[i] = labels[i] ? labels[i] : "";
    return p;
}
bool RecursionApp::tick(Context& ctx) {
    if (!v_ || !v_->runner.running()) return false;
    View& v = *v_;
    v.runner.tick([&ctx] { return ctx.now(); });
    if (!v.runner.running()) {
        if (v.task) finishTable(ctx, v);
        if (v.judge) finishJudge(ctx, v);
    }
    return true;
}

void RecursionApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.runner.running() && ev.is(Key::AC)) {
        v.runner.interrupt();
        if (v.task) { v.rows = v.task->takeRows(); v.task.reset(); v.haveTable = !v.rows.empty(); }
        if (v.judge) { v.judge.reset(); v.judgeSeq = -1; }
        throw MathError("Break: calcolo interrotto");
    }
    if (v.files.active()) {
        if (v.files.key(ev) != 1) return;
        if (v.files.purpose() == TypedFileMenu::Purpose::Open) {
            const auto data = v.files.load(ctx, v.files.file());
            rec::FileData f;
            if (!rec::decodeFile(data.data(), data.size(), f)) throw MathError("Data ERROR: file Recursion danneggiato");
            ctx.ws.setRecursionFormula(f.an1);
            ctx.ws.recursion = f.state;
            ModeVariables& m = ctx.ws.modeVars;
            m.recStart = f.start; m.recEnd = f.end; m.recInitial = f.init; m.recNStart = f.nstart;
            invalidate(ctx, v);
            v.shell.fkeys.set(&kListMenus[ti(ctx)]);
        } else {
            const ModeVariables& m = ctx.ws.modeVars;
            rec::FileData f{ctx.ws.recursion, m.recFormula, m.recStart, m.recEnd, m.recInitial, m.recNStart};
            f.state.table = false;
            v.files.save(ctx, v.files.file(), rec::encodeFile(f));
            ctx.toast("Salvato " + v.files.file());
        }
        return;
    }
    // Riga di modifica della formula: il menu n.an·· inserisce i nomi legati del tipo.
    if (v.shell.ask.active() && v.shell.ask.tag() == AskFormula) {
        const int a = v.shell.fkeys.key(ev, false);
        static const char* const names[] = {"rec_n", "rec_an", "rec_an1", "rec_bn", "rec_bn1", "rec_cn", "rec_cn1"};
        if (a >= ActInsN && a <= ActInsC1) { v.shell.ask.input().insertSymbol(names[a - ActInsN]); return; }
        if (a >= 0 || a == FKeyBar::Handled) return;
    }
    // Un errore nella formula (Syntax ERROR...) chiude la riga: torna la barra dell'elenco.
    auto listKeys = [&] { if (!v.shell.ask.active() && screen(v) == List) v.shell.fkeys.set(&kListMenus[ti(ctx)]); };
    bool modal = false;
    try {
    modal = v.shell.modalKey(ev,
        [&](int tag, bool yes) {
            if (!yes) return;
            if (tag == ConfirmDelete) setFormula(ctx, v, v.line, "");
            else if (tag == ConfirmDel) { invalidate(ctx, v); v.screens.reset(List); v.shell.fkeys.set(&kListMenus[ti(ctx)]); }
        },
        [&](int tag) {
            if (tag != AskFormula) return;
            setFormula(ctx, v, v.line, v.shell.ask.text());
            v.shell.fkeys.set(&kListMenus[ti(ctx)]);
        },
        [&](int tag, int choice) {
            auto& look = st(ctx).look[static_cast<std::size_t>(ti(ctx))][static_cast<std::size_t>(v.line)];
            if (tag == MenuStyle) look.style = static_cast<LineStyle>(choice % LineStyleCount);
            else if (tag == MenuColor) look.color = static_cast<std::uint8_t>(choice % GraphColorCount);
            else if (tag == MenuFile) { if (choice == 0) v.files.openList(ctx); else v.files.openSaveAs(ctx, ""); return; }
            ctx.markDirty();
        });
    } catch (...) {
        listKeys();
        throw;
    }
    if (modal) { listKeys(); return; }
    if (ev.is(Key::Setup) && (screen(v) == List || screen(v) == TableScr)) { fillSetup(ctx, v); showScreen(v, Setup); v.shell.fkeys.set(&kOkMenu); return; }
    const bool shift = ctx.shift();
    switch (screen(v)) {
    case List: {
        const int a = v.shell.fkeys.key(ev, shift);
        if (a == FKeyBar::Handled) return;
        const auto t = static_cast<std::size_t>(ti(ctx)), s = static_cast<std::size_t>(v.line);
        switch (a) {
        case ActSelect:
            if (!formulaOf(ctx, v.line).empty()) { st(ctx).select[t][s] = !st(ctx).select[t][s]; invalidate(ctx, v); }
            return;
        case ActStyle: v.shell.showMenu("STYLE", {"Normal", "Thick", "Broken", "Dot", "Thin"}, MenuStyle); return;
        case ActColor: {
            std::vector<std::string> names;
            for (std::uint8_t k = 0; k < GraphColorCount; ++k) names.emplace_back(graphColorName(k));
            v.shell.showMenu("COLOR", std::move(names), MenuColor);
            return;
        }
        case ActDelete:
            if (!formulaOf(ctx, v.line).empty()) v.shell.confirm.open("Eliminare " + prompt(ctx, v.line) + "?", ConfirmDelete);
            return;
        case ActTypeAn: case ActTypeAn1: case ActTypeAn2: {
            const Type nt = a == ActTypeAn ? Type::An : a == ActTypeAn1 ? Type::An1 : Type::An2;
            if (nt != st(ctx).type) { st(ctx).type = nt; invalidate(ctx, v); }
            v.shell.fkeys.set(&kListMenus[ti(ctx)]);
            return;
        }
        case ActInsN: case ActInsA: case ActInsA1: case ActInsB: case ActInsB1: case ActInsC: case ActInsC1: {
            static const char* const names[] = {"rec_n", "rec_an", "rec_an1", "rec_bn", "rec_bn1", "rec_cn", "rec_cn1"};
            v.shell.ask.open(prompt(ctx, v.line), AskFormula);
            if (!formulaOf(ctx, v.line).empty()) v.shell.ask.input().setExpression(formulaOf(ctx, v.line));
            v.shell.ask.input().insertSymbol(names[a - ActInsN]);
            return;
        }
        case ActSet: v.formOrigin = st(ctx).origin; v.form.fields.clear(); fillSet(ctx, v, v.formOrigin); v.form.selected = 0; showScreen(v, Set); v.shell.fkeys.set(&kSetMenu); return;
        case ActTable: startTable(ctx, v); return;
        case ActVwin: fillWindow(ctx, v); showScreen(v, Window); v.shell.fkeys.set(&kOkMenu); return;
        default: break;
        }
        switch (ev.key) {
        case Key::Up: v.line = (v.line + rec::Seqs - 1) % rec::Seqs; return;
        case Key::Down: v.line = (v.line + 1) % rec::Seqs; return;
        case Key::Optn: v.shell.showMenu("FILE", {"OPEN", "SAVE\xC2\xB7" "AS"}, MenuFile); return;
        case Key::Exe:
            v.shell.ask.open(prompt(ctx, v.line), AskFormula);
            if (!formulaOf(ctx, v.line).empty()) v.shell.ask.input().setExpression(formulaOf(ctx, v.line));
            v.shell.fkeys.set(st(ctx).type == Type::An ? &kInsAnMenu : st(ctx).type == Type::An1 ? &kInsAn1Menu : &kInsAn2Menu);
            return;
        case Key::Exit: if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else ctx.home(); return;
        case Key::Char:
            if (!ev.ctrl && (std::isalnum(static_cast<unsigned char>(ev.ch)) || std::strchr("-+(.", ev.ch))) {
                v.shell.ask.open(prompt(ctx, v.line), AskFormula, ev.ch);
                v.shell.fkeys.set(st(ctx).type == Type::An ? &kInsAnMenu : st(ctx).type == Type::An1 ? &kInsAn1Menu : &kInsAn2Menu);
            }
            return;
        default: return;
        }
    }
    case Set: case Setup: case Window: case Factor: {
        const int scr = screen(v);
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (scr == Set && (a == ActOrigin0 || a == ActOrigin1)) { v.formOrigin = a == ActOrigin1 ? 1 : 0; fillSet(ctx, v, v.formOrigin); return; }
        if (a == ActOk || ev.is(Key::Exit)) {
            if (scr == Set) applySet(ctx, v);
            else if (scr == Setup) applySetupForm(ctx, v);
            else if (scr == Window) { applyWindow(ctx, v); if (v.kind == Kind::Web) buildWebCurves(ctx, v); }
            else applyFactor(ctx, v);
            back(v);
            const int to = screen(v);
            if (to == List) v.shell.fkeys.set(&kListMenus[ti(ctx)]);
            else if (to == TableScr) { if (!v.haveTable) { v.screens.reset(List); v.shell.fkeys.set(&kListMenus[ti(ctx)]); } else v.shell.fkeys.set(tableMenu(ctx, v)); }
            else if (to == Graph) { if (v.kind == Kind::None) { v.screens.reset(List); v.shell.fkeys.set(&kListMenus[ti(ctx)]); } else v.shell.fkeys.set(&kGraphMenu); }
            return;
        }
        (void)v.form.key(ctx, ev);
        return;
    }
    case TableScr: {
        if (v.runner.running()) return;                                   // AC interrompe (sopra)
        const int a = v.shell.fkeys.key(ev, shift);
        if (a == FKeyBar::Handled) return;
        const int ncols = columnsShown(ctx, v), n = static_cast<int>(v.rows.size());
        switch (a) {
        case ActFormula: v.screens.reset(List); v.shell.fkeys.set(&kListMenus[ti(ctx)]); return;
        case ActDel: v.shell.confirm.open("Eliminare la tabella?", ConfirmDel); return;
        case ActPhase: {
            if (static_cast<int>(v.cols.size()) < 2) throw MathError("Memory ERROR: PHASE richiede due successioni selezionate");
            openPhase(ctx, v, v.cols[0], v.cols[1], false);
            return;
        }
        case ActPhA: case ActPhS: openPhase(ctx, v, v.cols[0], v.cols[1], a == ActPhS); return;
        case ActPhAB: openPhase(ctx, v, 0, 1, false); return;
        case ActPhBC: openPhase(ctx, v, 1, 2, false); return;
        case ActPhAC: openPhase(ctx, v, 0, 2, false); return;
        case ActPhSAB: openPhase(ctx, v, 0, 1, true); return;
        case ActPhSBC: openPhase(ctx, v, 1, 2, true); return;
        case ActPhSAC: openPhase(ctx, v, 0, 2, true); return;
        case ActWeb: openWeb(ctx, v); return;
        case ActCon: case ActConA: openGraph(ctx, v, Kind::Con, false); return;
        case ActConS: openGraph(ctx, v, Kind::Con, true); return;
        case ActPlt: case ActPltA: openGraph(ctx, v, Kind::Plt, false); return;
        case ActPltS: openGraph(ctx, v, Kind::Plt, true); return;
        case ActVwin: fillWindow(ctx, v); showScreen(v, Window); v.shell.fkeys.set(&kOkMenu); return;
        case ActGT: if (v.kind != Kind::None) { showScreen(v, Graph); v.graphFocus = true; v.shell.fkeys.set(&kGraphMenu); } return;
        default: break;
        }
        switch (ev.key) {
        case Key::Up: v.row = std::max(0, v.row - 1); return;
        case Key::Down: v.row = std::min(std::max(0, n - 1), v.row + 1); return;
        case Key::PageUp: v.row = std::max(0, v.row - 10); return;
        case Key::PageDown: v.row = std::min(std::max(0, n - 1), v.row + 10); return;
        case Key::Home: v.row = 0; return;
        case Key::End: v.row = std::max(0, n - 1); return;
        case Key::Left: v.col = std::max(0, v.col - 1); return;
        case Key::Right: v.col = std::min(std::max(0, ncols - 1), v.col + 1); return;
        case Key::Exit: if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else { v.screens.reset(List); v.shell.fkeys.set(&kListMenus[ti(ctx)]); } return;
        default: return;
        }
    }
    case Graph: {
        if (v.runner.running()) return;
        const int a = v.shell.fkeys.key(ev, shift);
        if (a == FKeyBar::Handled) return;
        const ViewWindow w = ctx.ws.view;
        const double cx = (w.xmin + w.xmax) / 2, cy = (w.ymin + w.ymax) / 2;
        const GraphSettings& gs = ctx.ws.graph.settings;
        if (a >= 0) v.pointer = Pointer::None;                            // una voce nuova spegne il puntatore di BOX/SKETCH
        switch (a) {
        case ActTrace:
            if (v.kind == Kind::Web) return;                              // la ragnatela si segue con EXE
            v.tracing = !v.tracing; v.pointer = Pointer::None;
            return;
        case ActZBox: startPointer(ctx, v, Pointer::Box1); v.shell.fkeys.set(&kGraphMenu); return;
        case ActZFactor: fillFactor(ctx, v); showScreen(v, Factor); v.shell.fkeys.set(&kOkMenu); return;
        case ActZIn: setView(ctx, v, graph2d::zoomIn(w, cx, cy, gs.xFactor, gs.yFactor)); v.shell.fkeys.set(&kGraphMenu); return;
        case ActZOut: setView(ctx, v, graph2d::zoomOut(w, cx, cy, gs.xFactor, gs.yFactor)); v.shell.fkeys.set(&kGraphMenu); return;
        case ActZAuto: autoZoom(ctx, v); if (v.kind == Kind::Web) buildWebCurves(ctx, v); v.shell.fkeys.set(&kGraphMenu); return;
        case ActZOrig: setView(ctx, v, v.orig); v.shell.fkeys.set(&kGraphMenu); return;
        case ActVwin: fillWindow(ctx, v); showScreen(v, Window); v.shell.fkeys.set(&kOkMenu); return;
        case ActSkCls: v.sketches.clear(); v.pointer = Pointer::None; v.shell.fkeys.set(&kGraphMenu); return;
        case ActSkPlot: startPointer(ctx, v, Pointer::Plot); v.shell.fkeys.set(&kGraphMenu); return;
        case ActSkLine: startPointer(ctx, v, Pointer::Line1); v.shell.fkeys.set(&kGraphMenu); return;
        case ActSkVert: startPointer(ctx, v, Pointer::Vert); v.shell.fkeys.set(&kGraphMenu); return;
        case ActSkHztl: startPointer(ctx, v, Pointer::Hztl); v.shell.fkeys.set(&kGraphMenu); return;
        case ActGT: v.screens.reset(List); v.screens.push(TableScr); v.graphFocus = false; v.tracing = false; v.pointer = Pointer::None;
                    v.shell.fkeys.set(tableMenu(ctx, v)); return;
        default: break;
        }
        if (a >= 0) return;                                               // F5 (G-Solve): niente, come la calcolatrice
        const graph::Viewport vp = viewportOf(ctx);
        const int step = ev.ctrl ? 10 : 1;
        if (v.pointer != Pointer::None) {
            switch (ev.key) {
            case Key::Left: v.px -= step * vp.xdot(); return;
            case Key::Right: v.px += step * vp.xdot(); return;
            case Key::Up: v.py += step * vp.ydot(); return;
            case Key::Down: v.py -= step * vp.ydot(); return;
            case Key::Exe: pointerExe(ctx, v); return;
            case Key::Exit: case Key::AC: v.pointer = Pointer::None; return;
            default: return;
            }
        }
        if (v.tracing) {
            const int seqs = static_cast<int>(graphSeqs(v).size());
            switch (ev.key) {
            case Key::Left: traceStep(v, -step); return;
            case Key::Right: traceStep(v, step); return;
            case Key::Up: if (seqs > 0) v.traceSeq = (v.traceSeq + seqs - 1) % seqs; return;
            case Key::Down: if (seqs > 0) v.traceSeq = (v.traceSeq + 1) % seqs; return;
            case Key::Exit: case Key::AC: v.tracing = false; return;
            default: return;
            }
        }
        if (v.kind == Kind::Web) {
            const std::vector<int> seqs = graphSeqs(v);
            auto it = std::find(seqs.begin(), seqs.end(), v.webSeq);
            const int at = it == seqs.end() ? 0 : static_cast<int>(it - seqs.begin()), k = static_cast<int>(seqs.size());
            if (ev.is(Key::Exe)) { webStep(ctx, v); return; }
            if (ev.is(Key::Up) && k > 0) { v.webSeq = seqs[static_cast<std::size_t>((at + k - 1) % k)]; return; }
            if (ev.is(Key::Down) && k > 0) { v.webSeq = seqs[static_cast<std::size_t>((at + 1) % k)]; return; }
        }
        switch (ev.key) {
        case Key::Left: case Key::Right: {                                // pan di 1/8 della finestra
            const double d = (w.xmax - w.xmin) / 8 * (ev.is(Key::Left) ? -1 : 1);
            ViewWindow n = w; n.xmin += d; n.xmax += d;
            setView(ctx, v, n);
            return;
        }
        case Key::Up: case Key::Down: {
            if (v.kind == Kind::Web) return;
            const double d = (w.ymax - w.ymin) / 8 * (ev.is(Key::Up) ? 1 : -1);
            ViewWindow n = w; n.ymin += d; n.ymax += d;
            setView(ctx, v, n);
            return;
        }
        case Key::Char:
            if (ev.ch == '+') setView(ctx, v, graph2d::zoomIn(w, cx, cy, gs.xFactor, gs.yFactor));
            else if (ev.ch == '-') setView(ctx, v, graph2d::zoomOut(w, cx, cy, gs.xFactor, gs.yFactor));
            return;
        case Key::Exit: case Key::AC:
            if (v.shell.fkeys.inSubmenu()) { v.shell.fkeys.back(); return; }
            v.screens.reset(List); v.screens.push(TableScr); v.graphFocus = false;
            v.shell.fkeys.set(tableMenu(ctx, v));
            return;
        default: return;
        }
    }
    default: return;
    }
}

void RecursionApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "RECURSION");
    switch (screen(v)) {
    case List: drawFormulaList(ctx, v, c); break;
    case Set: {
        drawModeHeader(c, std::string("Table Setting (origine ") + (v.formOrigin ? "a1)" : "a0)"));
        v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom);
        break;
    }
    case Setup: drawModeHeader(c, "SET UP (Recursion)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Window: drawModeHeader(c, "V-Window (Graph)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Factor: drawModeHeader(c, "Zoom Factor"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case TableScr:
        if (st(ctx).dual && v.kind != Kind::None) {
            drawGraphArea(ctx, v, c);
            graphview::drawSeparator(c);
            drawTableArea(ctx, v, c, graphgeo::SubTop, ui::ContentBottom, true);
        } else drawTableArea(ctx, v, c, ui::ContentTop, ui::ContentBottom, true);
        break;
    case Graph:
        drawGraphArea(ctx, v, c);
        if (st(ctx).dual) { graphview::drawSeparator(c); drawTableArea(ctx, v, c, graphgeo::SubTop, ui::ContentBottom, false); }
        break;
    default: break;
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.files.draw(c);
}
} // namespace fx::app
