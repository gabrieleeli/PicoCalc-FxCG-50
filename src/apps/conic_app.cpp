// CONIC GRAPHS (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base.
// v1.27.0: parita' con la fx-CG50 — manuale 5-48/5-49, 5-59...5-61, Modify
// 5-36...5-38, Pan 5-9 (descrizione del comportamento, nessun codice, testo
// o grafica copiati); voci CG-01...CG-75 di docs/reports/ANALISI_FONTI_v1.27.0.md:
//  * lista «Select Equation» con F1 RECT, F2 POL, F3 PARAM (30 modelli) e le
//    icone disegnate da noi; OPTN: FILE (OPEN, SAVE·AS dei .pcconic);
//  * coefficienti con le condizioni a destra (E=1 fisso nelle parabole
//    polari), F1 MODIFY, F6 DRAW;
//  * Modify: coefficienti e Step in basso, la riga scelta in magenta, ← →
//    di Step con il grafico di prima tenue, valori scritti, OPTN COPY verso
//    la lista di Graph («Expression in use»), EXIT;
//  * grafico sulla V-Window di Graph con SHIFT F1 TRACE, SHIFT F2 ZOOM,
//    SHIFT F3 V-WIN, SHIFT F4 SKETCH, SHIFT F5 G-SOLVE (menu del tipo della
//    curva, ← → tra i risultati, EXE scrive le coordinate), OPTN PAN,
//    SHIFT 5 FORMAT (colore), SHIFT MENU SET UP (voci di Graph condivise).
#include "apps.hpp"
#if FXAI_MODE_CAS
#include "cas.hpp"
#endif
#include "conic.hpp"
#include "graph2d.hpp"
#include "graph_view.hpp"
#include "font_renderer.hpp"
#include "pict.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace fx::app {
using namespace ui::theme;
namespace {
constexpr double Pi = 3.14159265358979323846;
enum Act : int {
    ActRect = 0, ActPol, ActParam, ActModify, ActDraw, ActOk, ActInitial, ActTrig, ActStandard,
    ActTrace, ActZoom, ActVwin, ActSketch, ActSolve,
};
// ---- barre F1-F6
const FKeyPage kListPage{{{"RECT", ActRect}, {"POL", ActPol}, {"PARAM", ActParam}, {}, {}, {}}};
const FKeyMenu kListMenu{&kListPage, 1, nullptr};
const FKeyPage kCoefPage{{{"MODIFY", ActModify}, {}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kCoefMenu{&kCoefPage, 1, nullptr};
const FKeyPage kEmptyPage{{{}, {}, {}, {}, {}, {}}};
// Grafico: le funzioni stanno su SHIFT (5-60: SHIFT F5 G-SOLVE), senza SHIFT niente.
const FKeyPage kGraphShift{{{"TRACE", ActTrace}, {"ZOOM", ActZoom}, {"V-WIN", ActVwin}, {"SKETCH", ActSketch}, {"G-SOLV", ActSolve}, {}}};
const FKeyMenu kGraphMenu{&kEmptyPage, 1, &kGraphShift};
const FKeyPage kOkPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kOkMenu{&kOkPage, 1, nullptr};
const FKeyPage kWinPage{{{"INITIAL", ActInitial}, {"TRIG", ActTrig}, {"STANDRD", ActStandard}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kWinMenu{&kWinPage, 1, nullptr};

enum Screen : int { List, Coef, Graph, Setup, Window, Factor };
enum class Mode : std::uint8_t { View, Trace, Pointer, Results, Modify, Pan };
enum class Pointer : std::uint8_t { None, Box1, Box2, Plot, Line1, Line2, Circle1, Circle2, Vert, Hztl, Text, Pen };
enum class TracePurpose : std::uint8_t { None, Tangent, Normal };
enum Tag : int { AskCoef = 1, AskModify, AskStep, AskText, MenuFile, MenuColor, MenuZoom, MenuSketch, MenuSolve, MenuOptn, MenuModifyOptn, MenuCopy };
constexpr const char* kZoomItems[] = {"BOX", "FACTOR", "IN", "OUT", "AUTO", "ORIGINAL", "SQUARE", "ROUND", "INTEGER", "PREVIOUS", "TRIG", "STANDRD", "INITIAL"};
constexpr const char* kSketchItems[] = {"Cls", "Tangent", "Norm", "PLOT", "LINE", "Circle", "Vertical", "Horz", "PEN", "Text"};
constexpr const char* kPointerNames[] = {"", "box1", "box2", "plot", "line1", "line2", "circle1", "circle2", "vert", "hztl", "text", "pen"};
constexpr const char* kModeNames[] = {"view", "trace", "pointer", "results", "modify", "pan"};
// SKETCH (mai salvati, come Graph): 0 punto, 1 segmento, 2 verticale, 3 orizzontale,
// 4 circonferenza (centro, punto), 5 testo, 6 retta a x + b y + c = 0 (tangente, normale).
struct Sketch { int kind; double x0, y0, x1, y1; std::string text; };
struct Mark { double x, y; };
constexpr std::size_t MaxMarks = 16;
constexpr std::uint16_t kGhost = 0xFF8C;        // giallo chiaro: il grafico prima della modifica (5-37)
} // namespace

struct ConicGraphsApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::Conic};
    Form form;                                   // SET UP, V-Window, FACTOR
    int coefRow{0};                              // riga della schermata dei coefficienti (lettere modificabili)
    // grafico
    Mode mode{Mode::View};
    graph::Viewport viewport;
    std::vector<std::unique_ptr<graph2d::ParametricSource>> sources;
    std::vector<std::unique_ptr<graph2d::Plotter>> plots;
    std::vector<std::vector<std::int16_t>> ghost;    // Modify: il grafico prima dell'ultima modifica
    ViewWindow orig;
    std::vector<ViewWindow> previous;
    // TRACE
    std::unique_ptr<graph2d::TraceCursor> trace;
    std::size_t traceBranch{0};
    TracePurpose purpose{TracePurpose::None};
    // puntatore (ZOOM BOX, SKETCH, PAN)
    Pointer pointer{Pointer::None};
    double px{0}, py{0}, bx{0}, by{0};
    bool penDown{false}, grabbed{false};
    std::string pendingText;
    std::vector<Sketch> sketches;
    std::vector<Mark> marks;
    // G-Solve
    conic::Result result;
    std::size_t resultIndex{0};
    // Modify
    int modifyRow{0};
    // testi mostrati (anche per i test)
    std::string topText, bottomText, labelText;
    // sfondo (Setup Background di Graph)
    pict::Image background;
    std::string backgroundPath;
};

ConicGraphsApp::ConicGraphsApp() = default;
ConicGraphsApp::~ConicGraphsApp() = default;

namespace {
using V = ConicGraphsApp::View;
conic::State& st(Context& ctx) { return ctx.ws.conic; }
int screen(const V& v) { return v.shell.screens.top(); }
double angleScale(const Context& ctx) {
    switch (ctx.ws.settings.angle) {
    case AngleMode::Degrees: return Pi / 180;
    case AngleMode::Gradians: return Pi / 200;
    default: return 1;
    }
}
std::string num(double v) { return formNumber(std::abs(v) < 1e-13 ? 0.0 : v); }
// v1.34.0 (CA-65): la conica scelta, con i valori di adesso.
void openCas(Context& ctx) {
#if !FXAI_MODE_CAS
    ctx.toast("CAS non compresa in questo firmware");
#else
    conicmath::Quadric q;
    const std::string wrong = conic::check(st(ctx));
    if (!wrong.empty()) throw MathError(wrong);
    if (!conic::quadricOf(st(ctx), angleScale(ctx), q)) throw MathError("Math ERROR: conica non definita");
    const double k[6] = {q.A, q.B, q.C, q.D, q.E, q.F};
    ctx.openCas(cas::curveText(k), false);
#endif
}
void barFor(V& v) {
    switch (screen(v)) {
    case List: v.shell.fkeys.set(&kListMenu); break;
    case Coef: v.shell.fkeys.set(&kCoefMenu); break;
    case Graph: v.shell.fkeys.set(&kGraphMenu); break;
    case Window: v.shell.fkeys.set(&kWinMenu); break;
    default: v.shell.fkeys.set(&kOkMenu); break;
    }
}
void show(V& v, int s) { if (screen(v) != s) v.shell.screens.push(s); barFor(v); }
void toList(V& v) { v.shell.screens.reset(List); barFor(v); }
std::string editable(Context& ctx) { return conic::editableLetters(st(ctx).model()); }
void throwIf(const std::string& e) {
    if (e.empty()) return;
    throw MathError(e);
}

// ---------------------------------------------------------------- formule e icone
// Formula del modello su due livelli: «{num|den}» e' una frazione (testo
// nostro, la stessa matematica di conic::formula()).
#define SQ "\xC2\xB2"
#define TH "\xCE\xB8"
#define P_COS(s) "R={EP|1" s "Ecos" TH "}"
#define P_SIN(s) "R={EP|1" s "Esin" TH "}"
const char* const kMarkup[conic::ModelCount] = {
    "X=A(Y-K)" SQ "+H", "X=AY" SQ "+BY+C", "Y=A(X-H)" SQ "+K", "Y=AX" SQ "+BX+C", "(X-H)" SQ "+(Y-K)" SQ "=R" SQ, "AX" SQ "+AY" SQ "+BX+CY+D=0",
    "{(X-H)" SQ "|A" SQ "}+{(Y-K)" SQ "|B" SQ "}=1", "{(X-H)" SQ "|A" SQ "}-{(Y-K)" SQ "|B" SQ "}=1", "{(Y-K)" SQ "|A" SQ "}-{(X-H)" SQ "|B" SQ "}=1",
    P_COS("-"), P_COS("+"), P_SIN("-"), P_SIN("+"), "R=2Acos" TH, "R=2Asin" TH, "A" SQ "=B" SQ "+R" SQ "-2BRcos(" TH "-C)",
    P_COS("-"), P_COS("+"), P_SIN("-"), P_SIN("+"), P_COS("-"), P_COS("+"), P_SIN("-"), P_SIN("+"),
    "X=H+AT" SQ ", Y=K+T", "X=H+T, Y=K+AT" SQ, "X=H+RcosT, Y=K+RsinT", "X=H+AcosT, Y=K+BsinT", "X=H+{A|cosT}, Y=K+BtanT", "X=H+BtanT, Y=K+{A|cosT}",
};
#undef P_COS
#undef P_SIN
#undef SQ
#undef TH
// Larghezza (draw = false) o disegno della formula con il centro verticale in midY.
int formulaPass(gfx::Canvas* c, const char* m, int x, int midY, std::uint16_t ink, font::Face face) {
    const int lh = font::lineHeight(face);
    int cx = x;
    std::string run;
    auto flush = [&] {
        if (run.empty()) return;
        if (c) font::draw(*c, face, cx, midY - lh / 2, run.c_str(), ink);
        cx += font::measure(face, run.c_str()).width;
        run.clear();
    };
    for (const char* p = m; *p; ++p) {
        if (*p != '{') { run += *p; continue; }
        flush();
        const char* bar = std::strchr(p, '|');
        const char* end = bar ? std::strchr(bar, '}') : nullptr;
        if (!bar || !end) break;
        const std::string num(p + 1, bar), den(bar + 1, end);
        const int wn = font::measure(face, num.c_str()).width, wd = font::measure(face, den.c_str()).width, w = std::max(wn, wd) + 4;
        if (c) {
            font::draw(*c, face, cx + (w - wn) / 2, midY - lh - 1, num.c_str(), ink);
            c->hLine(cx, midY, w, ink);
            font::draw(*c, face, cx + (w - wd) / 2, midY + 2, den.c_str(), ink);
        }
        cx += w + 1;
        p = end;
    }
    flush();
    return cx - x;
}
int drawFormula(gfx::Canvas& c, conic::Model m, int x, int midY, int maxW, std::uint16_t ink) {
    const char* mk = kMarkup[static_cast<std::size_t>(m)];
    const font::Face face = formulaPass(nullptr, mk, x, midY, ink, font::Face::Medium) <= maxW ? font::Face::Medium : font::Face::Small;
    return formulaPass(&c, mk, x, midY, ink, face);
}
// Icona del tipo della curva (disegnata da noi, D4).
void drawIcon(gfx::Canvas& c, conic::Model m, int x, int y, int w, int h, std::uint16_t col) {
    c.rect(x, y, w, h, col, false);
    const int cx = x + w / 2, cy = y + h / 2;
    c.hLine(x + 1, cy, w - 2, Muted); c.vLine(cx, y + 1, h - 2, Muted);
    conic::State s;
    conic::select(s, m);
    // Valori tipici per la forma dell'icona.
    s.set('A', 1); s.set('B', 0.6); s.set('C', 0); s.set('D', -0.5); s.set('H', 0); s.set('K', 0); s.set('R', 0.7); s.set('P', 0.5);
    s.set('E', conic::curveOf(m) == conic::Curve::Ellipse ? 0.6 : 2);
    if (m == conic::Model::R2 || m == conic::Model::R4) { s.set('A', 1); s.set('B', 0); s.set('C', -0.6); }
    if (m == conic::Model::R7 || m == conic::Model::P4) { s.set('A', 0.8); s.set('B', 0.45); }
    if (conic::curveOf(m) == conic::Curve::Hyperbola && conic::kindOf(m) != conic::Kind::Polar) { s.set('A', 0.35); s.set('B', 0.35); }
    if (m == conic::Model::R6) { s.set('A', 1); s.set('B', 0); s.set('C', 0); s.set('D', -0.5); }
    if (m == conic::Model::L5 || m == conic::Model::L6) s.set('A', 0.4);
    if (m == conic::Model::L7) { s.set('A', 0.5); s.set('B', 0.3); s.set('C', 0.5); }
    if (conic::kindOf(m) == conic::Kind::Polar && conic::curveOf(m) != conic::Curve::Circle) s.set('P', conic::curveOf(m) == conic::Curve::Hyperbola ? 0.4 : 0.6);
    const double sx = (w - 4) / 2.4, sy = (h - 4) / 2.4;
    const auto bs = conic::branches(s, 1, -1.2, 1.2, -1.2, 1.2);
    c.setClip({x + 1, y + 1, w - 2, h - 2});
    for (std::size_t b = 0; b < bs.size(); ++b) {
        bool have = false;
        int lx = 0, ly = 0;
        for (int k = 0; k <= 80; ++k) {
            double px, py;
            if (!conic::point(s, 1, b, bs[b].t0 + (bs[b].t1 - bs[b].t0) * k / 80, px, py)) { have = false; continue; }
            const int qx = cx + static_cast<int>(std::lround(px * sx)), qy = cy - static_cast<int>(std::lround(py * sy));
            if (have && std::abs(qx - lx) < w && std::abs(qy - ly) < h) c.line(lx, ly, qx, qy, col);
            lx = qx; ly = qy; have = true;
        }
    }
    c.resetClip();
}

// ---------------------------------------------------------------- SET UP, V-Window, FACTOR
std::vector<std::string> backgroundChoices(Context& ctx) {
    const GraphSettings& g = ctx.ws.graph.settings;
    std::vector<std::string> back = {"None"};
    for (int i = 1; i <= pict::PictMemories; ++i) back.push_back("PICT " + std::to_string(i));
    if (!g.backgroundFile.empty()) back.push_back(files::stem(g.backgroundFile.substr(g.backgroundFile.rfind('/') + 1)));
    return back;
}
// Le voci di Graph condivise (Q20), come Dyna Graph e Recursion.
void fillSetup(Context& ctx, V& v) {
    const GraphSettings& g = ctx.ws.graph.settings;
    const AngleMode a = ctx.ws.settings.angle;
    const auto back = backgroundChoices(ctx);
    std::vector<std::string> styles, colors;
    for (std::uint8_t k = 0; k < LineStyleCount; ++k) styles.emplace_back(lineStyleName(static_cast<LineStyle>(k)));
    for (std::uint8_t k = 0; k < GraphColorCount; ++k) colors.emplace_back(graphColorName(k));
    v.form.fields = {
        choiceField("Draw Type", {"Connect", "Plot"}, g.plotDraw ? 1 : 0),
        choiceField("Angle", {"Deg", "Rad", "Gra"}, a == AngleMode::Degrees ? 0 : a == AngleMode::Radians ? 1 : 2),
        choiceField("Coord", {"On", "Off"}, g.coord ? 0 : 1),
        choiceField("Grid", {"On", "Off", "Line"}, g.grid == GridMode::On ? 0 : g.grid == GridMode::Off ? 1 : 2),
        choiceField("Axes", {"On", "Off", "Scale"}, g.axes == AxesMode::On ? 0 : g.axes == AxesMode::Off ? 1 : 2),
        choiceField("Label", {"On", "Off"}, g.label ? 0 : 1),
        choiceField("Graph Func", {"On", "Off"}, g.graphFunc ? 0 : 1),
        choiceField("Background", back, g.background == BackgroundFile ? static_cast<int>(back.size()) - 1 : g.background),
        choiceField("Sketch Line", styles, static_cast<int>(g.sketchLine)),
        choiceField("Plot/LineCol", colors, g.plotColor),
    };
    v.form.selected = 0;
}
void applySetup(Context& ctx, V& v) {
    const auto& f = v.form.fields;
    GraphSettings& g = ctx.ws.graph.settings;
    g.plotDraw = f[0].choice == 1;
    ctx.ws.settings.angle = f[1].choice == 0 ? AngleMode::Degrees : f[1].choice == 1 ? AngleMode::Radians : AngleMode::Gradians;
    g.coord = f[2].choice == 0;
    g.grid = f[3].choice == 0 ? GridMode::On : f[3].choice == 1 ? GridMode::Off : GridMode::Line;
    g.axes = f[4].choice == 0 ? AxesMode::On : f[4].choice == 1 ? AxesMode::Off : AxesMode::Scale;
    g.label = f[5].choice == 0;
    g.graphFunc = f[6].choice == 0;
    const int b = f[7].choice;
    g.background = b == 0 ? 0 : b <= pict::PictMemories ? static_cast<std::uint8_t>(b) : BackgroundFile;
    g.sketchLine = static_cast<LineStyle>(f[8].choice % LineStyleCount);
    g.plotColor = static_cast<std::uint8_t>(f[9].choice % GraphColorCount);
    ctx.ws.apply();
    ctx.markDirty();
}
void loadWindow(V& v, const ViewWindow& w) {
    v.form.fields = {numberField("Xmin", num(w.xmin)), numberField("Xmax", num(w.xmax)), numberField("Xscale", num(w.xscl)),
                     numberField("Ymin", num(w.ymin)), numberField("Ymax", num(w.ymax)), numberField("Yscale", num(w.yscl)),
                     numberField("T\xCE\xB8min", num(w.tmin)), numberField("T\xCE\xB8max", num(w.tmax)), numberField("T\xCE\xB8ptch", num(w.tstep))};
}
ViewWindow formWindow(Context& ctx, V& v) {
    ViewWindow w = ctx.ws.view;
    w.xmin = v.form.number(ctx, 0); w.xmax = v.form.number(ctx, 1); w.xscl = v.form.number(ctx, 2);
    w.ymin = v.form.number(ctx, 3); w.ymax = v.form.number(ctx, 4); w.yscl = v.form.number(ctx, 5);
    w.tmin = v.form.number(ctx, 6); w.tmax = v.form.number(ctx, 7); w.tstep = v.form.number(ctx, 8);
    return w;
}
void fillFactor(Context& ctx, V& v) {
    v.form.fields = {numberField("Xfact", num(ctx.ws.graph.settings.xFactor)), numberField("Yfact", num(ctx.ws.graph.settings.yFactor))};
    v.form.selected = 0;
}
void applyFactor(Context& ctx, V& v) {
    const double x = v.form.number(ctx, 0), y = v.form.number(ctx, 1);
    if (!(x > 0) || !(y > 0) || !std::isfinite(x) || !std::isfinite(y)) throw MathError("Range ERROR: fattori di zoom > 0");
    ctx.ws.graph.settings.xFactor = x; ctx.ws.graph.settings.yFactor = y;
    ctx.markDirty();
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
// Rami della conica per la V-Window di oggi (CG-40); «Range ERROR» se la finestra non vale (CG-41).
void rebuild(Context& ctx, V& v) {
    const ViewWindow& w = ctx.ws.view;
    const std::string e = validateView(w);
    if (!e.empty()) throw MathError("Range ERROR: " + e);
    v.viewport = graphview::viewport(w, graphview::Pane::Full);
    v.trace.reset();
    v.sources.clear(); v.plots.clear();
    const conic::State s = st(ctx);
    const double scale = angleScale(ctx);
    const auto bs = conic::branches(s, scale, w.xmin, w.xmax, w.ymin, w.ymax);
    for (std::size_t b = 0; b < bs.size(); ++b) {
        v.sources.push_back(std::make_unique<graph2d::ParametricSource>(
            [s, b, scale](double t, double& x, double& y) { return conic::point(s, scale, b, t, x, y); }, bs[b].t0, bs[b].t1, bs[b].dt));
        v.plots.push_back(std::make_unique<graph2d::Plotter>(*v.sources.back(), v.viewport));
    }
    if (v.mode == Mode::Trace) {
        v.traceBranch = std::min(v.traceBranch, v.sources.empty() ? 0 : v.sources.size() - 1);
        if (!v.sources.empty()) {
            v.trace = std::make_unique<graph2d::TraceCursor>(*v.sources[v.traceBranch], v.viewport);
            v.trace->jump((v.sources[v.traceBranch]->start() + v.sources[v.traceBranch]->end()) / 2);
        }
    }
    loadBackground(ctx, v);
}
void finishPlots(V& v) { for (auto& p : v.plots) p->runAll(); }
// DRAW (e MODIFY): condizioni, poi il grafico.
void openGraph(Context& ctx, V& v, Mode mode) {
    throwIf(conic::check(st(ctx)));
    v.mode = Mode::View;
    v.pointer = Pointer::None;
    v.ghost.clear(); v.sketches.clear(); v.marks.clear(); v.previous.clear();
    v.orig = ctx.ws.view;
    rebuild(ctx, v);
    if (mode == Mode::Modify) {
        throwIf(conic::modifyCheck(editable(ctx).size()));
        v.mode = Mode::Modify;
        v.modifyRow = 0;
    }
    if (!st(ctx).drawn) { st(ctx).drawn = true; ctx.markDirty(); }
    v.shell.screens.reset(List);
    v.shell.screens.push(Coef);
    show(v, Graph);
}
void setView(Context& ctx, V& v, const ViewWindow& w) {
    if (!validateView(w).empty()) throw MathError("Range ERROR: V-Window");
    v.previous.push_back(ctx.ws.view);
    if (v.previous.size() > 8) v.previous.erase(v.previous.begin());
    ctx.ws.view = w;
    ctx.markDirty();
    rebuild(ctx, v);
}
void startPointer(Context& ctx, V& v, Pointer p) {
    const ViewWindow& w = ctx.ws.view;
    v.mode = Mode::Pointer; v.pointer = p; v.penDown = false;
    v.px = (w.xmin + w.xmax) / 2; v.py = (w.ymin + w.ymax) / 2;
}
void startTrace(Context& ctx, V& v, TracePurpose purpose) {
    if (v.sources.empty()) rebuild(ctx, v);
    if (v.sources.empty()) throw MathError("Math ERROR: nessun grafico da tracciare");
    v.mode = Mode::Trace; v.purpose = purpose; v.pointer = Pointer::None;
    v.traceBranch = 0;
    v.trace = std::make_unique<graph2d::TraceCursor>(*v.sources[0], v.viewport);
    v.trace->jump((v.sources[0]->start() + v.sources[0]->end()) / 2);
}
// ZOOM AUTO (Q9): X resta, Y copre la curva tra Xmin e Xmax con il 5 % di margine.
void autoZoom(Context& ctx, V& v) {
    ViewWindow w = ctx.ws.view;
    const conic::State s = st(ctx);
    const double scale = angleScale(ctx);
    double lo = 1e300, hi = -1e300;
    const auto bs = conic::branches(s, scale, w.xmin, w.xmax, w.ymin, w.ymax);
    for (std::size_t b = 0; b < bs.size(); ++b)
        for (int k = 0; k <= conic::SamplesPerBranch * 4; ++k) {
            double x, y;
            if (!conic::point(s, scale, b, bs[b].t0 + (bs[b].t1 - bs[b].t0) * k / (conic::SamplesPerBranch * 4), x, y)) continue;
            if (x < w.xmin || x > w.xmax) continue;
            lo = std::min(lo, y); hi = std::max(hi, y);
        }
    if (!(lo <= hi)) return;
    if (hi - lo < 1e-9) { lo -= 1; hi += 1; }
    const double m = (hi - lo) * 0.05;
    w.ymin = lo - m; w.ymax = hi + m;
    setView(ctx, v, w);
}
void zoomChoice(Context& ctx, V& v, int choice) {
    const ViewWindow w = ctx.ws.view;
    const GraphSettings& gs = ctx.ws.graph.settings;
    const double cx = (w.xmin + w.xmax) / 2, cy = (w.ymin + w.ymax) / 2;
    switch (choice) {
    case 0: startPointer(ctx, v, Pointer::Box1); return;
    case 1: fillFactor(ctx, v); show(v, Factor); return;
    case 2: setView(ctx, v, graph2d::zoomIn(w, cx, cy, gs.xFactor, gs.yFactor)); return;
    case 3: setView(ctx, v, graph2d::zoomOut(w, cx, cy, gs.xFactor, gs.yFactor)); return;
    case 4: autoZoom(ctx, v); return;
    case 5: setView(ctx, v, v.orig); return;
    case 6: setView(ctx, v, graph::squareWindow(w)); return;
    case 7: setView(ctx, v, graph::roundWindow(w, cx, cy)); return;
    case 8: setView(ctx, v, graph::integerWindow(w, cx, cy)); return;
    case 9: {
        if (v.previous.empty()) return;
        const ViewWindow p = v.previous.back();
        v.previous.pop_back();
        ctx.ws.view = p; ctx.markDirty();
        rebuild(ctx, v);
        return;
    }
    case 10: setView(ctx, v, graph::trigWindow(w, ctx.ws.settings.angle)); return;
    case 11: setView(ctx, v, graph::standardWindow(w)); return;
    default: setView(ctx, v, graph::initialWindow(ctx.ws.settings.angle)); return;
    }
}
void sketchChoice(Context& ctx, V& v, int choice) {
    switch (choice) {
    case 0: v.sketches.clear(); v.marks.clear(); v.mode = Mode::View; v.pointer = Pointer::None; return;
    case 1: startTrace(ctx, v, TracePurpose::Tangent); return;
    case 2: startTrace(ctx, v, TracePurpose::Normal); return;
    case 3: startPointer(ctx, v, Pointer::Plot); return;
    case 4: startPointer(ctx, v, Pointer::Line1); return;
    case 5: startPointer(ctx, v, Pointer::Circle1); return;
    case 6: startPointer(ctx, v, Pointer::Vert); return;
    case 7: startPointer(ctx, v, Pointer::Hztl); return;
    case 8: startPointer(ctx, v, Pointer::Pen); return;
    default: v.shell.ask.open("Testo:", AskText); return;
    }
}
void pointerExe(Context& ctx, V& v) {
    switch (v.pointer) {
    case Pointer::Box1: v.bx = v.px; v.by = v.py; v.pointer = Pointer::Box2; return;
    case Pointer::Box2:
        if (v.px == v.bx || v.py == v.by) return;
        v.pointer = Pointer::None; v.mode = Mode::View;
        setView(ctx, v, graph2d::zoomBox(ctx.ws.view, v.bx, v.by, v.px, v.py));
        return;
    case Pointer::Plot: v.sketches.push_back({0, v.px, v.py, v.px, v.py, {}}); return;
    case Pointer::Line1: v.bx = v.px; v.by = v.py; v.pointer = Pointer::Line2; return;
    case Pointer::Line2: v.sketches.push_back({1, v.bx, v.by, v.px, v.py, {}}); v.pointer = Pointer::None; v.mode = Mode::View; return;
    case Pointer::Circle1: v.bx = v.px; v.by = v.py; v.pointer = Pointer::Circle2; return;
    case Pointer::Circle2: v.sketches.push_back({4, v.bx, v.by, v.px, v.py, {}}); v.pointer = Pointer::None; v.mode = Mode::View; return;
    case Pointer::Vert: v.sketches.push_back({2, v.px, 0, v.px, 0, {}}); v.pointer = Pointer::None; v.mode = Mode::View; return;
    case Pointer::Hztl: v.sketches.push_back({3, 0, v.py, 0, v.py, {}}); v.pointer = Pointer::None; v.mode = Mode::View; return;
    case Pointer::Text: v.sketches.push_back({5, v.px, v.py, v.px, v.py, v.pendingText}); v.pointer = Pointer::None; v.mode = Mode::View; return;
    case Pointer::Pen: v.penDown = !v.penDown; return;
    case Pointer::None: return;
    }
}
// Tangente o normale alla conica nel punto del TRACE (Q10).
void traceExe(Context& ctx, V& v) {
    if (!v.trace) return;
    double x, y;
    if (!v.trace->point(x, y)) return;
    if (v.purpose == TracePurpose::None) return;
    conicmath::Canonical c;
    conicmath::Line l;
    if (!conic::canonicalOf(st(ctx), angleScale(ctx), c) || !conicmath::tangentAt(c, {x, y}, l)) throw MathError("Math ERROR: tangente non definita");
    if (v.purpose == TracePurpose::Normal) l = conicmath::Line{l.b, -l.a, -(l.b * x - l.a * y)};
    v.sketches.push_back({6, l.a, l.b, l.c, 0, {}});
    v.mode = Mode::View; v.purpose = TracePurpose::None; v.trace.reset();
}
void solveChoice(Context& ctx, V& v, int choice) {
    const auto menu = conic::solveMenu(conic::curveOf(st(ctx).model()));
    if (choice < 0 || static_cast<std::size_t>(choice) >= menu.size()) return;
    v.result = conic::solve(st(ctx), angleScale(ctx), menu[static_cast<std::size_t>(choice)]);
    v.resultIndex = 0;
    v.mode = Mode::Results; v.pointer = Pointer::None; v.trace.reset();
}
// ---------------------------------------------------------------- Modify
// Ultimo grafico disegnato: resta tenue dietro a quello nuovo (5-37).
void keepGhost(V& v) {
    finishPlots(v);
    v.ghost.clear();
    for (const auto& p : v.plots) v.ghost.push_back(p->points());
}
void modifyApply(Context& ctx, V& v, char letter, int dir, double typed, bool isTyped) {
    std::string err;
    conic::State s = st(ctx);
    const bool ok = isTyped ? conic::modifySet(s, letter, typed, err) : conic::modifyStep(s, letter, dir, err);
    if (!ok) throw MathError(err);
    keepGhost(v);
    st(ctx) = s;
    ctx.markDirty();
    rebuild(ctx, v);
}
void copyTo(Context& ctx, V& v, int line) {
    GraphFunction& dst = ctx.ws.functions[static_cast<std::size_t>(line)];
    if (dst.selected && dst.defined()) throw MathError("Argument ERROR: Expression in use (espressione in uso)");
    const conic::GraphCopy g = conic::graphCopy(st(ctx), angleScale(ctx));
    GraphFunction f = emptyGraphFunction(static_cast<std::size_t>(line));
    f.type = g.form == conic::GraphForm::Y ? GraphType::Y : g.form == conic::GraphForm::X ? GraphType::X : g.form == conic::GraphForm::Polar ? GraphType::Polar : GraphType::Param;
    f.expr = g.expr; f.expr2 = g.expr2;
    f.color = st(ctx).color;
    f.selected = false;
    dst = f;
    ctx.markDirty();
    (void)v;
    ctx.toast("Copiato in " + std::string(f.type == GraphType::Param ? "Xt/Yt" : f.type == GraphType::Polar ? "r" : f.type == GraphType::X ? "X" : "Y") +
              std::to_string(line + 1));
}

// ---------------------------------------------------------------- testi
std::string pointText(double x, double y) { return "X=" + num(x) + "  Y=" + num(y); }
std::string lineText(const conicmath::Line& l) {
    const conic::LineForm f = conic::lineForm(l);
    if (f.vertical) return "X=" + num(f.x);
    if (f.m == 0) return "Y=" + num(f.q);
    if (std::abs(f.q) < 1e-13 * std::max(1.0, std::abs(f.m))) return "Y=" + num(f.m) + "X";
    return "Y=" + num(f.m) + "X" + (f.q < 0 ? "" : "+") + num(f.q);
}
std::string itemText(conic::Solve w, const conic::Item& it) {
    switch (it.shape) {
    case conic::Item::Shape::Point: return pointText(it.x, it.y);
    case conic::Item::Shape::Line: return lineText(it.line);
    default: return std::string(w == conic::Solve::Length ? "L=" : w == conic::Solve::Radius ? "R=" : "e=") + num(it.value);
    }
}
std::string traceText(Context& ctx, V& v, double x, double y) {
    const conic::Kind k = conic::kindOf(st(ctx).model());
    const conic::TraceValues tv = conic::traceValues(st(ctx), angleScale(ctx), x, y);
    (void)v;
    if (k == conic::Kind::Polar) return "R=" + num(tv.r) + "  \xCE\xB8=" + num(tv.theta);
    if (k == conic::Kind::Param) return "T=" + num(tv.t) + "  X=" + num(x) + "  Y=" + num(y);
    return pointText(x, y);
}
} // namespace

// ---------------------------------------------------------------- ciclo di vita
void ConicGraphsApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    v.shell.screens.reset(List);
    barFor(v);
    // Strisce di eActivity: Conics Graph apre il grafico se c'e' (altrimenti Conics Editor).
    if (ctx.inStrip(AppId::ConicGraphs) && ctx.strip().entry == stripentry::ConicsGraph && st(ctx).drawn &&
        conic::check(st(ctx)).empty()) {
        try { openGraph(ctx, v, Mode::View); } catch (const std::exception&) { toList(v); }
    }
}
void ConicGraphsApp::leave(Context&) { v_.reset(); }
std::string ConicGraphsApp::screenName() const {
    if (!v_) return "closed";
    static const char* const n[] = {"list", "coef", "graph", "setup", "window", "factor"};
    const int s = v_->shell.screens.top();
    if (s == Graph && v_->mode == Mode::Trace) return "trace";
    return n[s];
}
ConicGraphsApp::Probe ConicGraphsApp::probe() const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    p.screen = screenName();
    p.mode = kModeNames[static_cast<int>(v.mode)];
    p.pointer = kPointerNames[static_cast<int>(v.pointer)];
    p.field = v.coefRow;
    p.modifyRow = v.modifyRow;
    p.top = v.topText; p.bottom = v.bottomText; p.label = v.labelText;
    if (v.mode == Mode::Results) {
        p.solve = conic::solveName(v.result.what);
        p.solveIndex = static_cast<int>(v.resultIndex);
        p.solveCount = static_cast<int>(v.result.items.size());
    }
    p.ghost = !v.ghost.empty();
    p.grabbed = v.grabbed;
    p.sketches = v.sketches.size();
    p.marks = v.marks.size();
    p.plotted = !v.plots.empty();
    for (const auto& pl : v.plots) p.points += pl->points().size() / 2;
    p.copying = v.shell.menu.open && v.shell.menuTag == MenuCopy;
    const char* labels[6];
    v.shell.fkeys.labels(false, labels);
    for (int i = 0; i < 6; ++i) p.fkeys[i] = labels[i] ? labels[i] : "";
    return p;
}
bool ConicGraphsApp::tick(Context&) {
    if (!v_ || screen(*v_) != Graph) return false;
    for (auto& p : v_->plots) {
        if (p->finished()) continue;
        step::Budget b(400, 0, nullptr);
        (void)p->step(b);
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- tasti
void ConicGraphsApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.files.active()) {
        if (v.files.key(ev) != 1) return;
        if (v.files.purpose() == TypedFileMenu::Purpose::Open) {
            const auto data = v.files.load(ctx, v.files.file());
            conic::State s;
            if (!conic::decode(s, data.data(), data.size())) throw MathError("Data ERROR: file Conic Graphs danneggiato");
            s.drawn = false;
            st(ctx) = s;
            ctx.markDirty();
            toList(v);
        } else {
            conic::State s = st(ctx);
            s.drawn = false;
            std::vector<std::uint8_t> out;
            conic::encode(s, out);
            v.files.save(ctx, v.files.file(), out);
            ctx.toast("Salvato " + v.files.file());
        }
        return;
    }
    const bool modal = v.shell.modalKey(ev, [](int, bool) {},
        [&](int tag) {
            const std::string text = v.shell.ask.text();
            if (tag == AskText) {
                if (text.empty()) return;
                v.pendingText = text;
                startPointer(ctx, v, Pointer::Text);
                return;
            }
            if (text.empty()) return;
            const double value = evalNumber(ctx, text);
            if (!std::isfinite(value)) throw MathError("Math ERROR: valore non finito");
            const std::string letters = editable(ctx);
            if (tag == AskCoef) {
                if (v.coefRow >= 0 && v.coefRow < static_cast<int>(letters.size())) {
                    st(ctx).set(letters[static_cast<std::size_t>(v.coefRow)], value);
                    st(ctx).drawn = false;
                    ctx.markDirty();
                    v.coefRow = std::min(v.coefRow + 1, static_cast<int>(letters.size()) - 1);   // EXE: riga seguente
                }
            } else if (tag == AskStep) {
                throwIf(conic::checkStep(value));
                st(ctx).step = value;
                ctx.markDirty();
            } else if (tag == AskModify) {
                modifyApply(ctx, v, letters[static_cast<std::size_t>(v.modifyRow)], 0, value, true);
            }
        },
        [&](int tag, int choice) {
            if (choice < 0) return;
            switch (tag) {
            case MenuFile:
                if (choice == 2) { openCas(ctx); return; }
                if (choice == 0) v.files.openList(ctx); else v.files.openSaveAs(ctx, "");
                return;
            case MenuColor: st(ctx).color = static_cast<std::uint8_t>(choice % GraphColorCount); ctx.markDirty(); return;
            case MenuZoom: zoomChoice(ctx, v, choice); return;
            case MenuSketch: sketchChoice(ctx, v, choice); return;
            case MenuSolve: solveChoice(ctx, v, choice); return;
            case MenuOptn:
                           if (choice == 1) { openCas(ctx); return; }
                           v.mode = Mode::Pan; v.grabbed = false; v.pointer = Pointer::None; v.trace.reset();
                           v.px = (ctx.ws.view.xmin + ctx.ws.view.xmax) / 2; v.py = (ctx.ws.view.ymin + ctx.ws.view.ymax) / 2; return;
            case MenuModifyOptn: {
                std::vector<std::string> items;
                for (std::size_t i = 0; i < MaxGraphFunctions; ++i) {
                    const GraphFunction& f = ctx.ws.functions[i];
                    items.push_back(std::string(f.type == GraphType::Param ? "Xt" : f.type == GraphType::Polar ? "r" : f.type == GraphType::X ? "X" : "Y") +
                                    std::to_string(i + 1) + (f.defined() ? (f.selected ? " = (in uso)" : " = " + f.expr) : ":"));
                }
                v.shell.showMenu("COPY in", std::move(items), MenuCopy);
                return;
            }
            case MenuCopy: copyTo(ctx, v, choice); return;
            default: return;
            }
        });
    if (modal) return;
    // SHIFT 5 FORMAT su ogni schermata della modalita' (5-49).
    if (ctx.shift() && ev.isChar('5') && (screen(v) == List || screen(v) == Coef || screen(v) == Graph)) {
        std::vector<std::string> colors;
        for (std::uint8_t k = 0; k < GraphColorCount; ++k) colors.emplace_back(graphColorName(k));
        v.shell.showMenu("FORMAT (colore)", std::move(colors), MenuColor);
        v.shell.menu.selected = st(ctx).color;
        return;
    }
    if (ev.is(Key::Setup) && screen(v) != Setup && screen(v) != Window && screen(v) != Factor && v.mode != Mode::Modify) {
        fillSetup(ctx, v); show(v, Setup); return;
    }
    switch (screen(v)) {
    case List: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        auto& s = st(ctx);
        if (a == ActRect || a == ActPol || a == ActParam) {
            const auto k = static_cast<conic::Kind>(a - ActRect);
            if (s.kind != k) { s.kind = k; ctx.markDirty(); }
            return;
        }
        const int n = conic::countOf(s.kind);
        auto& row = s.row[static_cast<std::size_t>(s.kind)];
        switch (ev.key) {
        case Key::Up: row = static_cast<std::uint8_t>((row + n - 1) % n); ctx.markDirty(); return;
        case Key::Down: row = static_cast<std::uint8_t>((row + 1) % n); ctx.markDirty(); return;
        case Key::Exe: v.coefRow = 0; show(v, Coef); return;
        case Key::Optn: v.shell.showMenu("OPTN", {"OPEN", "SAVE\xC2\xB7" "AS", "\xE2\x86\x92 CAS"}, MenuFile); return;
        case Key::Exit: ctx.home(); return;
        default: return;
        }
    }
    case Coef: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActDraw) { openGraph(ctx, v, Mode::View); return; }
        if (a == ActModify) { openGraph(ctx, v, Mode::Modify); return; }
        const int n = static_cast<int>(editable(ctx).size());
        switch (ev.key) {
        case Key::Up: v.coefRow = (v.coefRow + n - 1) % n; return;
        case Key::Down: v.coefRow = (v.coefRow + 1) % n; return;
        case Key::Exe: {
            const char l = editable(ctx)[static_cast<std::size_t>(v.coefRow)];
            v.shell.ask.open(std::string(1, l) + "=", AskCoef);
            v.shell.ask.input().setExpression(num(st(ctx).get(l)));
            return;
        }
        case Key::Exit: toList(v); return;
        case Key::Char:
            if (!ev.ctrl && (std::isalnum(static_cast<unsigned char>(ev.ch)) || std::strchr("-+(.", ev.ch)))
                v.shell.ask.open(std::string(1, editable(ctx)[static_cast<std::size_t>(v.coefRow)]) + "=", AskCoef, ev.ch);
            return;
        default: return;
        }
    }
    case Setup: case Window: case Factor: {
        const int scr = screen(v);
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (scr == Window && (a == ActInitial || a == ActTrig || a == ActStandard)) {
            const AngleMode angle = ctx.ws.settings.angle;
            const ViewWindow w = formWindow(ctx, v);
            const int sel = v.form.selected;
            loadWindow(v, a == ActInitial ? graph::initialWindow(angle) : a == ActTrig ? graph::trigWindow(w, angle) : graph::standardWindow(w));
            v.form.selected = sel;
            return;
        }
        if (a == ActOk || ev.is(Key::Exit)) {
            if (scr == Setup) applySetup(ctx, v);
            else if (scr == Factor) applyFactor(ctx, v);
            else {
                const ViewWindow w = formWindow(ctx, v);
                const std::string e = validateView(w);
                if (!e.empty()) throw MathError("Range ERROR: " + e);
                ctx.ws.view = w; ctx.markDirty();
            }
            v.shell.screens.pop();
            barFor(v);
            if (screen(v) == Graph) rebuild(ctx, v);
            return;
        }
        (void)v.form.key(ctx, ev);
        return;
    }
    case Graph: break;
    default: return;
    }
    // ---- schermata del grafico
    const graph::Viewport& vp = v.viewport;
    const int step = ev.ctrl ? 10 : 1;
    if (v.mode == Mode::Modify) {
        const std::string letters = editable(ctx);
        const int n = static_cast<int>(letters.size());
        switch (ev.key) {
        case Key::Up: v.modifyRow = (v.modifyRow + n) % (n + 1); return;
        case Key::Down: v.modifyRow = (v.modifyRow + 1) % (n + 1); return;
        case Key::Left: case Key::Right:
            if (v.modifyRow < n) modifyApply(ctx, v, letters[static_cast<std::size_t>(v.modifyRow)], ev.is(Key::Left) ? -1 : 1, 0, false);
            return;
        case Key::Exe:
            if (v.modifyRow >= n) { v.shell.ask.open("Step=", AskStep); v.shell.ask.input().setExpression(num(st(ctx).step)); }
            else { v.shell.ask.open(std::string(1, letters[static_cast<std::size_t>(v.modifyRow)]) + "=", AskModify);
                   v.shell.ask.input().setExpression(num(st(ctx).get(letters[static_cast<std::size_t>(v.modifyRow)]))); }
            return;
        case Key::Optn: v.shell.showMenu("OPTN", {"COPY"}, MenuModifyOptn); return;
        case Key::Exit: case Key::AC:
            v.mode = Mode::View; v.ghost.clear();
            v.coefRow = 0;
            v.shell.screens.pop(); barFor(v);                       // ai coefficienti con i valori nuovi (5-37 p.9)
            return;
        case Key::Char:
            if (!ev.ctrl && (std::isdigit(static_cast<unsigned char>(ev.ch)) || std::strchr("-.(", ev.ch))) {
                if (v.modifyRow >= n) v.shell.ask.open("Step=", AskStep, ev.ch);
                else v.shell.ask.open(std::string(1, letters[static_cast<std::size_t>(v.modifyRow)]) + "=", AskModify, ev.ch);
            }
            return;
        default: return;
        }
    }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == FKeyBar::Handled) return;
    switch (a) {
    case ActTrace:
        if (v.mode == Mode::Trace && v.purpose == TracePurpose::None) { v.mode = Mode::View; v.trace.reset(); }
        else startTrace(ctx, v, TracePurpose::None);
        return;
    case ActZoom: { std::vector<std::string> it(std::begin(kZoomItems), std::end(kZoomItems)); v.shell.showMenu("ZOOM", std::move(it), MenuZoom); return; }
    case ActVwin: loadWindow(v, ctx.ws.view); v.form.selected = 0; show(v, Window); return;
    case ActSketch: { std::vector<std::string> it(std::begin(kSketchItems), std::end(kSketchItems)); v.shell.showMenu("SKETCH", std::move(it), MenuSketch); return; }
    case ActSolve: {
        std::vector<std::string> items;
        for (conic::Solve w : conic::solveMenu(conic::curveOf(st(ctx).model()))) items.emplace_back(conic::solveName(w));
        v.shell.showMenu("G-SOLVE", std::move(items), MenuSolve);
        return;
    }
    default: break;
    }
    if (ev.is(Key::F1) || ev.is(Key::F2) || ev.is(Key::F3) || ev.is(Key::F4) || ev.is(Key::F5) || ev.is(Key::F6)) return;   // senza SHIFT: niente (CG-44)
    switch (v.mode) {
    case Mode::Trace:
        switch (ev.key) {
        case Key::Left: for (int k = 0; k < step; ++k) v.trace->left(); return;
        case Key::Right: for (int k = 0; k < step; ++k) v.trace->right(); return;
        case Key::Up: case Key::Down:
            if (v.sources.size() > 1) {
                const double t = v.trace->parameter();
                v.traceBranch = (v.traceBranch + 1) % v.sources.size();
                v.trace = std::make_unique<graph2d::TraceCursor>(*v.sources[v.traceBranch], v.viewport);
                v.trace->jump(t);
            }
            return;
        case Key::Exe: traceExe(ctx, v); return;
        case Key::Exit: case Key::AC: v.mode = Mode::View; v.trace.reset(); v.purpose = TracePurpose::None; return;
        default: return;
        }
    case Mode::Pointer: {
        const double ox = v.px, oy = v.py;
        switch (ev.key) {
        case Key::Left: v.px -= step * vp.xdot(); break;
        case Key::Right: v.px += step * vp.xdot(); break;
        case Key::Up: v.py += step * vp.ydot(); break;
        case Key::Down: v.py -= step * vp.ydot(); break;
        case Key::Exe: pointerExe(ctx, v); return;
        case Key::Exit: case Key::AC: v.pointer = Pointer::None; v.mode = Mode::View; v.penDown = false; return;
        default: return;
        }
        if (v.pointer == Pointer::Pen && v.penDown) v.sketches.push_back({1, ox, oy, v.px, v.py, {}});
        return;
    }
    case Mode::Results: {
        const std::size_t n = v.result.items.size();
        switch (ev.key) {
        case Key::Right: if (n) v.resultIndex = (v.resultIndex + 1) % n; return;
        case Key::Left: if (n) v.resultIndex = (v.resultIndex + n - 1) % n; return;
        case Key::Exe: {
            const conic::Item& it = v.result.items[v.resultIndex];
            if (it.shape == conic::Item::Shape::Point) {
                if (v.marks.size() >= MaxMarks) v.marks.erase(v.marks.begin());
                v.marks.push_back({it.x, it.y});
            }
            return;
        }
        case Key::Exit: case Key::AC: v.mode = Mode::View; return;
        default: return;
        }
    }
    case Mode::Pan: {
        // 5-9: EXE afferra (e rilascia ridisegnando), le frecce spostano il puntatore o lo schermo.
        const double dx = step * 8 * vp.xdot(), dy = step * 8 * vp.ydot();
        double mx = 0, my = 0;
        switch (ev.key) {
        case Key::Left: mx = -dx; break;
        case Key::Right: mx = dx; break;
        case Key::Up: my = dy; break;
        case Key::Down: my = -dy; break;
        case Key::Exe: v.grabbed = !v.grabbed; if (!v.grabbed) rebuild(ctx, v); return;
        case Key::Exit: case Key::AC: v.mode = Mode::View; v.grabbed = false; rebuild(ctx, v); return;
        default: return;
        }
        if (v.grabbed) {
            ViewWindow w = ctx.ws.view;                                  // l'immagine segue il puntatore
            w.xmin -= mx; w.xmax -= mx; w.ymin -= my; w.ymax -= my;
            ctx.ws.view = w; ctx.markDirty();
            rebuild(ctx, v);
        } else { v.px += mx; v.py += my; }
        return;
    }
    default: break;
    }
    // Mode::View
    const ViewWindow w = ctx.ws.view;
    switch (ev.key) {
    case Key::Left: case Key::Right: {
        const double d = (w.xmax - w.xmin) / 8 * (ev.is(Key::Left) ? -1 : 1);
        ViewWindow n = w; n.xmin += d; n.xmax += d;
        setView(ctx, v, n);
        return;
    }
    case Key::Up: case Key::Down: {
        const double d = (w.ymax - w.ymin) / 8 * (ev.is(Key::Up) ? 1 : -1);
        ViewWindow n = w; n.ymin += d; n.ymax += d;
        setView(ctx, v, n);
        return;
    }
    case Key::Optn: v.shell.showMenu("OPTN", {"PAN", "\xE2\x86\x92 CAS"}, MenuOptn); return;
    case Key::Char: {
        const GraphSettings& gs = ctx.ws.graph.settings;
        const double cx = (w.xmin + w.xmax) / 2, cy = (w.ymin + w.ymax) / 2;
        if (ev.ch == '+') setView(ctx, v, graph2d::zoomIn(w, cx, cy, gs.xFactor, gs.yFactor));
        else if (ev.ch == '-') setView(ctx, v, graph2d::zoomOut(w, cx, cy, gs.xFactor, gs.yFactor));
        return;
    }
    case Key::Exit: case Key::AC:
        v.shell.screens.pop(); barFor(v);                                // ai coefficienti
        return;
    default: return;
    }
}

// ---------------------------------------------------------------- disegno
namespace {
void drawList(Context& ctx, gfx::Canvas& c) {
    const conic::State& s = st(ctx);
    drawModeHeader(c, std::string("Select Equation  (") + conic::kindName(s.kind) + ")");
    const int top = ui::ContentTop + 20, rowH = 58;
    const int rows = (ui::ContentBottom - 20 - top) / rowH;
    const int n = conic::countOf(s.kind), sel = s.row[static_cast<std::size_t>(s.kind)];
    int first = std::clamp(sel - rows + 1, 0, std::max(0, n - rows));
    if (sel < first) first = sel;
    for (int i = 0; i < rows && first + i < n; ++i) {
        const conic::Model m = conic::modelAt(s.kind, first + i);
        const int y = top + i * rowH;
        const bool on = first + i == sel;
        if (on) c.rect(0, y, ui::ScreenW - 10, rowH - 2, Accent, true);
        const std::uint16_t ink = on ? 0xFFFF : Accent;
        drawFormula(c, m, 4, y + rowH / 2 - 1, ui::ScreenW - 84, ink);
        drawIcon(c, m, ui::ScreenW - 76, y + 4, 60, rowH - 10, on ? 0xFFFF : Accent);
    }
    if (first > 0) ui::text(c, ui::ScreenW - 9, top, "\xE2\x86\x91", Error, font::Face::Small);
    if (first + rows < n) ui::text(c, ui::ScreenW - 9, top + rows * rowH - 16, "\xE2\x86\x93", Error, font::Face::Small);
}
void drawCoef(Context& ctx, V& v, gfx::Canvas& c) {
    const conic::State& s = st(ctx);
    const conic::Model m = s.model();
    const int top = ui::ContentTop + 2;
    drawFormula(c, m, 4, top + 22, ui::ScreenW - 84, Accent);
    drawIcon(c, m, ui::ScreenW - 72, top + 2, 64, 40, Accent);
    const std::string editableL = conic::editableLetters(m);
    int y = top + 50;
    int row = 0;
    for (const char* p = conic::letters(m); *p; ++p) {
        const bool fixed = conic::fixedLetter(m, *p);
        const bool on = !fixed && row == v.coefRow;
        if (on) c.rect(0, y, ui::ScreenW, 22, Ink, true);
        const std::uint16_t ink = on ? 0xFFFF : fixed ? Muted : Ink;
        const std::string t = std::string(1, *p) + "=" + num(fixed ? 1.0 : s.get(*p));
        ui::text(c, 10, y + 3, t.c_str(), ink);
        if (const char* cond = conic::condition(m, *p)) ui::textRight(c, ui::ScreenW - 8, y + 3, cond, ink);
        y += 24;
        if (!fixed) ++row;
    }
    if (const char* j = conic::jointCondition(m)) ui::textRight(c, ui::ScreenW - 8, y + 3, j, Ink);
}
void cross(gfx::Canvas& c, int x, int y, std::uint16_t col) { c.hLine(x - 5, y, 11, col); c.vLine(x, y - 5, 11, col); }
void drawSegmentMath(gfx::Canvas& c, const graph::Viewport& vp, double x0, double y0, double x1, double y1, std::uint16_t col) {
    graphview::mathSegment(c, vp, x0, y0, x1, y1, graphview::penFor(LineStyle::Normal, false), col);
}
// Retta a x + b y + c = 0 tagliata alla finestra.
void drawLine(gfx::Canvas& c, const graph::Viewport& vp, const ViewWindow& w, const conicmath::Line& l, const graphview::Pen& pen, std::uint16_t col) {
    if (std::abs(l.b) > std::abs(l.a)) graphview::mathSegment(c, vp, w.xmin, -(l.a * w.xmin + l.c) / l.b, w.xmax, -(l.a * w.xmax + l.c) / l.b, pen, col);
    else graphview::mathSegment(c, vp, -(l.b * w.ymin + l.c) / l.a, w.ymin, -(l.b * w.ymax + l.c) / l.a, w.ymax, pen, col);
}
void drawGraph(Context& ctx, V& v, gfx::Canvas& c) {
    const graph::Viewport& vp = v.viewport;
    const gfx::Rect pane = graphview::paneRect(graphview::Pane::Full);
    const GraphSettings& gs = ctx.ws.graph.settings;
    const ViewWindow& w = ctx.ws.view;
    c.setClip(pane);
    if (!v.background.empty()) {
        const int fade = gs.fade;
        pict::forEachSpan(v.background, [&](int x, int y, int n, std::uint16_t col) {
            if (y >= pane.h) return;
            c.hLine(pane.x + x, pane.y + y, n, fade ? gfx::Canvas::blend(0xFFFF, col, static_cast<std::uint8_t>(fade * 255 / 100)) : col);
        });
    }
    graphview::drawFrame(c, vp, gs);
    const graphview::Pen pen = graphview::penFor(LineStyle::Normal, false);
    for (const auto& g : v.ghost) graphview::drawCurve(c, g, pen, kGhost);
    const std::uint16_t col = graphview::lineColor(st(ctx).color);
    for (const auto& p : v.plots) {
        if (gs.plotDraw) {
            const auto& xy = p->points();
            for (std::size_t i = 0; i + 1 < xy.size(); i += 2) if (xy[i] != graph::PenUp) graphview::stamp(c, xy[i], xy[i + 1], 2, col);
        } else graphview::drawCurve(c, p->points(), pen, col);
    }
    // SKETCH
    const std::uint16_t skc = graphview::lineColor(gs.plotColor);
    const graphview::Pen skp = graphview::penFor(gs.sketchLine, false);
    for (const Sketch& k : v.sketches) {
        switch (k.kind) {
        case 0: graphview::stamp(c, static_cast<int>(std::lround(vp.screenX(k.x0))), static_cast<int>(std::lround(vp.screenY(k.y0))), 3, skc); break;
        case 1: graphview::mathSegment(c, vp, k.x0, k.y0, k.x1, k.y1, skp, skc); break;
        case 2: graphview::mathSegment(c, vp, k.x0, w.ymin, k.x0, w.ymax, skp, skc); break;
        case 3: graphview::mathSegment(c, vp, w.xmin, k.y0, w.xmax, k.y0, skp, skc); break;
        case 4: {
            const double r = std::hypot(k.x1 - k.x0, k.y1 - k.y0);
            for (int i = 0; i < 120; ++i) {
                const double t0 = 2 * Pi * i / 120, t1 = 2 * Pi * (i + 1) / 120;
                graphview::mathSegment(c, vp, k.x0 + r * std::cos(t0), k.y0 + r * std::sin(t0), k.x0 + r * std::cos(t1), k.y0 + r * std::sin(t1), skp, skc);
            }
            break;
        }
        case 5: ui::text(c, static_cast<int>(std::lround(vp.screenX(k.x0))), static_cast<int>(std::lround(vp.screenY(k.y0))), k.text.c_str(), skc, font::Face::Small); break;
        default: drawLine(c, vp, w, conicmath::Line{k.x0, k.y0, k.x1}, skp, skc); break;
        }
    }
    for (const Mark& m : v.marks) {
        const int sx = static_cast<int>(std::lround(vp.screenX(m.x))), sy = static_cast<int>(std::lround(vp.screenY(m.y)));
        cross(c, sx, sy, Ink);
        const std::string t = "(" + graphview::shortNumber(m.x) + "," + graphview::shortNumber(m.y) + ")";
        ui::text(c, sx + 4 > pane.x + pane.w - 70 ? sx - 74 : sx + 4, sy - 13, t.c_str(), Ink, font::Face::Small);
    }
    v.topText.clear(); v.bottomText.clear(); v.labelText.clear();
    const std::uint16_t magenta = graphview::lineColor(3);
    // G-Solve
    if (v.mode == Mode::Results && !v.result.items.empty()) {
        const conic::Item& it = v.result.items[v.resultIndex];
        v.topText = "[EXE]: coordinate";
        v.labelText = conic::solveName(v.result.what);
        if (it.shape == conic::Item::Shape::Point) {
            const int sx = static_cast<int>(std::lround(vp.screenX(it.x))), sy = static_cast<int>(std::lround(vp.screenY(it.y)));
            if (vp.inside(sx, sy)) {
                const int ay = static_cast<int>(std::lround(std::clamp(vp.screenY(0), double(pane.y), double(pane.y + pane.h - 1))));
                const int ax = static_cast<int>(std::lround(std::clamp(vp.screenX(0), double(pane.x), double(pane.x + pane.w - 1))));
                for (int yy = std::min(sy, ay); yy <= std::max(sy, ay); yy += 3) c.pixel(sx, yy, Muted);
                for (int xx = std::min(sx, ax); xx <= std::max(sx, ax); xx += 3) c.pixel(xx, sy, Muted);
                cross(c, sx, sy, magenta);
            }
        } else if (it.shape == conic::Item::Shape::Line) {
            for (const conic::Item& o : v.result.items) drawLine(c, vp, w, o.line, pen, &o == &it ? magenta : graphview::lineColor(1));
        }
        v.bottomText = itemText(v.result.what, it);
        if (v.result.items.size() > 1) v.labelText += " " + std::to_string(v.resultIndex + 1) + "/" + std::to_string(v.result.items.size());
    }
    // TRACE
    if (v.mode == Mode::Trace && v.trace) {
        double x, y;
        if (v.trace->point(x, y)) {
            const int sx = static_cast<int>(std::lround(vp.screenX(x))), sy = static_cast<int>(std::lround(vp.screenY(y)));
            if (vp.inside(sx, sy)) cross(c, sx, sy, Error);
            if (gs.coord) v.bottomText = traceText(ctx, v, x, y);
            if (v.purpose != TracePurpose::None) v.labelText = v.purpose == TracePurpose::Tangent ? "Tangent" : "Norm";
        }
    }
    // puntatore (ZOOM BOX, SKETCH, PAN)
    if (v.mode == Mode::Pointer || v.mode == Mode::Pan) {
        const int sx = static_cast<int>(std::lround(vp.screenX(v.px))), sy = static_cast<int>(std::lround(vp.screenY(v.py)));
        cross(c, sx, sy, v.mode == Mode::Pan && v.grabbed ? Accent : Ink);
        if (v.pointer == Pointer::Box2 || v.pointer == Pointer::Line2 || v.pointer == Pointer::Circle2) {
            const int bx = static_cast<int>(std::lround(vp.screenX(v.bx))), by = static_cast<int>(std::lround(vp.screenY(v.by)));
            if (v.pointer == Pointer::Box2) c.rect(std::min(bx, sx), std::min(by, sy), std::abs(sx - bx) + 1, std::abs(sy - by) + 1, Accent, false);
            else drawSegmentMath(c, vp, v.bx, v.by, v.px, v.py, skc);
        }
        if (v.mode == Mode::Pan) v.labelText = v.grabbed ? "PAN (afferrato)" : "PAN (EXE: afferra)";
        else if (gs.coord) v.bottomText = pointText(v.px, v.py);
    }
    // Modify: coefficienti e Step in basso a sinistra, la riga scelta in magenta (5-36)
    if (v.mode == Mode::Modify) {
        v.topText = "\xE2\x86\x90/\xE2\x86\x92 o un valore";
        v.labelText = "MODIFY";
        const std::string letters = editable(ctx);
        const int n = static_cast<int>(letters.size());
        int y = pane.y + pane.h - 14 * (n + 1) - 2;
        for (int i = 0; i <= n; ++i, y += 14) {
            const bool on = i == v.modifyRow;
            const std::string t = std::string(on ? "\xE2\x96\xB6" : " ") +
                                  (i < n ? std::string(1, letters[static_cast<std::size_t>(i)]) + "=" + num(st(ctx).get(letters[static_cast<std::size_t>(i)])) : "Step=" + num(st(ctx).step));
            ui::text(c, pane.x + 2, y, t.c_str(), on ? magenta : (i < n ? Ink : graphview::lineColor(0)), font::Face::Small);
        }
    }
    // Graph Func: la formula in alto a sinistra
    if (gs.graphFunc || v.mode == Mode::Modify) drawFormula(c, st(ctx).model(), pane.x + 2, pane.y + 19, pane.w - 4, col);
    if (!v.bottomText.empty()) {
        c.rect(pane.x, pane.y + pane.h - 15, pane.w, 15, Bg, true);
        ui::textFit(c, pane.x + 2, pane.y + pane.h - 14, v.bottomText, pane.w - 90, Ink, font::Face::Small);
    }
    if (!v.labelText.empty()) ui::textRight(c, pane.x + pane.w - 3, pane.y + pane.h - 28, v.labelText.c_str(), Ink, font::Face::Small);
    c.resetClip();
}
} // namespace

void ConicGraphsApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    const int scr = screen(v);
    if (scr == Graph) finishPlots(v);                                   // il disegno completo coincide con quello a passi
    if (scr == Graph && (v.mode == Mode::Modify || v.mode == Mode::Results)) {
        // riga d'aiuto al posto del titolo (5-37, 5-60)
        ctx.drawStatus(c, v.mode == Mode::Modify ? "\xE2\x86\x90/\xE2\x86\x92 o un valore" : "[EXE]: coordinate");
    } else ctx.drawStatus(c, "CONIC GRAPHS");
    switch (scr) {
    case List: drawList(ctx, c); break;
    case Coef: drawCoef(ctx, v, c); break;
    case Graph: drawGraph(ctx, v, c); break;
    case Setup: drawModeHeader(c, "SET UP (Conic Graphs)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Window: drawModeHeader(c, "V-Window (Graph)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Factor: drawModeHeader(c, "Zoom Factor"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    default: break;
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.files.draw(c);
}
} // namespace fx::app
