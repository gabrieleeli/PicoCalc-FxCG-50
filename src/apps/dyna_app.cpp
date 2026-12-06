// DYNA GRAPH (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base. v1.26.0:
// parita' con le sezioni 5-42...5-44 del manuale fx-CG50 v3.60 (descrizione
// del comportamento, nessun codice copiato) — docs/DYNA_GRAPH.md, voci
// DG-01...DG-40 di docs/reports/ANALISI_FONTI_v1.26.0.md:
//  * lista Y1-Y20 condivisa con Graph (tipi Y=, r=, Param, colori, stili), con
//    la selezione propria di Dyna: SELECT, DELETE, TYPE, VAR, BUILT-IN, RECALL;
//    OPTN: FORMAT e FILE (.pcdyna); SHIFT F3 V-Window; SHIFT MENU SET UP;
//  * VAR: coefficienti della funzione (variabili A-Z della memoria), SEL della
//    Dynamic Var, SET (Start, End, Pitch), SPEED (Stop&Go, Slow, Normal, Fast),
//    DYNA;
//  * disegno: ogni grafico calcolato a passi (dyna::FrameTask) e conservato
//    nella cache (dyna::FrameCache), avanti e indietro (Cont) o 10 disegni
//    (Stop), Stop&Go (EXE, frecce, + e -), Locus, sfondo con Fade I/O (OPTN),
//    AC = Break e menu della velocita' con STORE (Dynamic Graph Memory);
//  * DrawDyna (Run-Matrix e programmi) e la striscia "Dynamic Graph" di
//    eActivity aprono direttamente il disegno.
#include "apps.hpp"
#include "dyna.hpp"
#include "file_store.hpp"
#include "graph_engine.hpp"
#include "graph_view.hpp"
#include "pict.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace fx::app {
using namespace ui::theme;
namespace {
enum Act : int {
    ActSelect = 0, ActDelete, ActTypeY, ActTypeR, ActTypeParam, ActVar, ActBuiltIn, ActRecall,
    ActSel, ActSet, ActStopGo, ActSlow, ActNormal, ActFast, ActDyna, ActStore,
    ActOk, ActInitial, ActTrig, ActStandard, ActVwin,
};
// ---- lista delle relazioni (5-42 passo 1)
const FKeyPage kTypePage{{{"Y=", ActTypeY}, {"r=", ActTypeR}, {"Param", ActTypeParam}, {}, {}, {}}};
const FKeyMenu kTypeMenu{&kTypePage, 1, nullptr};
const FKeyPage kVwinShift{{{}, {}, {"V-WIN", ActVwin}, {}, {}, {}}};
const FKeyPage kListPage{{{"SELECT", ActSelect}, {"DELETE", ActDelete}, {"TYPE", -1, &kTypeMenu}, {"VAR", ActVar}, {"BUILT-IN", ActBuiltIn},
                          {"RECALL", ActRecall}}};
const FKeyMenu kListMenu{&kListPage, 1, &kVwinShift};
// ---- VAR (5-42 passi 6-9)
const FKeyPage kSpeedPage{{{"Stop&Go", ActStopGo}, {"Slow", ActSlow}, {"Normal", ActNormal}, {"Fast", ActFast}, {}, {}}};
const FKeyMenu kSpeedMenu{&kSpeedPage, 1, nullptr};
const FKeyPage kVarPage{{{"SEL", ActSel}, {"SET", ActSet}, {"SPEED", -1, &kSpeedMenu}, {}, {}, {"DYNA", ActDyna}}};
const FKeyMenu kVarMenu{&kVarPage, 1, &kVwinShift};
// ---- moduli
const FKeyPage kOkPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kOkMenu{&kOkPage, 1, nullptr};
const FKeyPage kWinPage{{{"INITIAL", ActInitial}, {"TRIG", ActTrig}, {"STANDRD", ActStandard}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kWinMenu{&kWinPage, 1, nullptr};
// ---- disegno: nessun tasto; in pausa (AC) il menu della velocita' con STORE (5-44)
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNoneMenu{&kNonePage, 1, nullptr};
const FKeyPage kPausePage{{{"Stop&Go", ActStopGo}, {"Slow", ActSlow}, {"Normal", ActNormal}, {"Fast", ActFast}, {"STORE", ActStore}, {}}};
const FKeyMenu kPauseMenu{&kPausePage, 1, nullptr};

enum Screen : int { List, Var, Set, Setup, Window, Format, Draw };
enum Tag : int { AskExpr = 1, AskExpr2, AskCoef, ConfirmDelete, ConfirmStore, MenuBuiltin, MenuOptn };
constexpr const char* kScreenNames[] = {"list", "var", "set", "setup", "window", "format", "draw"};
constexpr int kRows = 7;                                   // righe visibili della lista
constexpr int kFadeStep = 5;                               // Fade I/O a passi del 5 % (5-12)
} // namespace

struct DynaGraphApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::DynaGraph};
    Form form;
    int line{0}, first{0};
    int coef{0};                                           // coefficiente evidenziato nella VAR
    // disegno
    graph::GraphEngine engine;
    dyna::FrameCache cache;
    std::unique_ptr<dyna::FrameTask> task;
    std::size_t computing{0};
    std::vector<double> values;
    dyna::Sequence order;
    int drawLine{0};
    std::uint32_t frameAt{0};
    bool paused{false};                                    // AC: menu della velocita'
    bool finished{false};                                  // Stop: 10 disegni fatti
    bool fade{false};                                      // OPTN: Fade I/O
    bool fromRun{false};                                   // DrawDyna: EXIT torna a Run-Matrix
    bool locus{false};                                     // Setup Locus all'avvio del disegno
    int drawReturn{Var};
    std::string label, function;                           // testi mostrati (anche per i test)
    // sfondo (Setup Background di Graph)
    pict::Image background;
    std::string backgroundPath;
    ScreenStack screens;
};

DynaGraphApp::DynaGraphApp() = default;
DynaGraphApp::~DynaGraphApp() = default;

namespace {
using V = DynaGraphApp::View;
dyna::State& st(Context& ctx) { return ctx.ws.dyna; }
GraphFunction& fn(Context& ctx, int line) { return ctx.ws.functions[static_cast<std::size_t>(line)]; }
int screen(const V& v) { return v.screens.top(); }
void showScreen(V& v, int s) { if (v.screens.top() != s) v.screens.push(s); }
std::string num(double d) { return formNumber(d); }
// "Y1=", "r1=", "Xt1=" / "Yt1="
std::string prefix(GraphType t, int line, bool second = false) {
    const std::string n = std::to_string(line + 1);
    if (t == GraphType::Polar) return "r" + n + "=";
    if (t == GraphType::Param) return (second ? "Yt" : "Xt") + n + "=";
    return "Y" + n + "=";
}
void barFor(Context& ctx, V& v) {
    switch (screen(v)) {
    case List: v.shell.fkeys.set(&kListMenu); break;
    case Var: v.shell.fkeys.set(&kVarMenu); break;
    case Window: v.shell.fkeys.set(&kWinMenu); break;
    case Draw: v.shell.fkeys.set(v.paused ? &kPauseMenu : &kNoneMenu); break;
    default: v.shell.fkeys.set(&kOkMenu); break;
    }
    (void)ctx;
}
void back(Context& ctx, V& v) {
    if (!v.screens.pop()) v.screens.reset(List);
    barFor(ctx, v);
}

// ---------------------------------------------------------------- funzione selezionata
// Riga della funzione selezionata per Dyna con gli stessi errori del disegno
// (α-3), senza pretendere la Dynamic Var: la VAR la sceglie.
int selectedLine(Context& ctx) {
    int line = -1, count = 0;
    for (int i = 0; i < dyna::Lines; ++i)
        if (dyna::selected(st(ctx), i) && !fn(ctx, i).empty()) { ++count; if (line < 0) line = i; }
    if (count == 0) throw MathError("No item is selected");
    if (count > 1) throw MathError("Too Many Functions");
    if (!dyna::drawable(fn(ctx, line).type)) throw MathError("Invalid graph type");
    if (!fn(ctx, line).defined()) throw MathError("No item is selected");
    return line;
}
std::string coefficientsAt(Context& ctx, int line) { return dyna::coefficientsOf(fn(ctx, line)); }
// La riga diventa l'unica selezionata per Dyna (BUILT-IN, funzione scritta, RECALL).
void selectAlone(Context& ctx, int line) {
    st(ctx).select = 0;
    dyna::setSelected(st(ctx), line, true);
    ctx.markDirty();
}

// ---------------------------------------------------------------- moduli
void fillSet(Context& ctx, V& v) {
    const ModeVariables& m = ctx.ws.modeVars;
    v.form.fields = {numberField("Start", num(m.dynaStart)), numberField("End", num(m.dynaEnd)), numberField("Pitch", num(m.dynaPitch))};
    v.form.selected = 0;
}
void applySet(Context& ctx, V& v) {
    const double a = v.form.number(ctx, 0), b = v.form.number(ctx, 1), p = v.form.number(ctx, 2);
    (void)dyna::frameValues(a, b, p);                      // Argument ERROR / Range ERROR prima di scrivere
    ModeVariables& m = ctx.ws.modeVars;
    m.dynaStart = a; m.dynaEnd = b; m.dynaPitch = p;
    ctx.markDirty();
}
std::vector<std::string> backgroundChoices(Context& ctx) {
    const GraphSettings& g = ctx.ws.graph.settings;
    std::vector<std::string> back = {"None"};
    for (int i = 1; i <= pict::PictMemories; ++i) back.push_back("PICT " + std::to_string(i));
    if (!g.backgroundFile.empty()) back.push_back(files::stem(g.backgroundFile.substr(g.backgroundFile.rfind('/') + 1)));
    return back;
}
// SET UP (1-37): le tre voci di Dyna, poi quelle di Graph condivise.
void fillSetup(Context& ctx, V& v) {
    const GraphSettings& g = ctx.ws.graph.settings;
    const AngleMode a = ctx.ws.settings.angle;
    const auto back = backgroundChoices(ctx);
    v.form.fields = {
        choiceField("Dynamic Type", {"Cont", "Stop"}, st(ctx).loop ? 0 : 1),
        choiceField("Locus", {"On", "Off"}, st(ctx).locus ? 0 : 1),
        choiceField("Y=Draw Speed", {"Norm", "High"}, st(ctx).drawSpeed == dyna::DrawSpeed::High ? 1 : 0),
        choiceField("Draw Type", {"Connect", "Plot"}, g.plotDraw ? 1 : 0),
        choiceField("Angle", {"Deg", "Rad", "Gra"}, a == AngleMode::Degrees ? 0 : a == AngleMode::Radians ? 1 : 2),
        choiceField("Grid", {"On", "Off", "Line"}, g.grid == GridMode::On ? 0 : g.grid == GridMode::Off ? 1 : 2),
        choiceField("Axes", {"On", "Off", "Scale"}, g.axes == AxesMode::On ? 0 : g.axes == AxesMode::Off ? 1 : 2),
        choiceField("Label", {"On", "Off"}, g.label ? 0 : 1),
        choiceField("Graph Func", {"On", "Off"}, g.graphFunc ? 0 : 1),
        choiceField("Background", back, g.background == BackgroundFile ? static_cast<int>(back.size()) - 1 : g.background),
    };
    v.form.selected = 0;
}
void applySetup(Context& ctx, V& v) {
    const auto& f = v.form.fields;
    GraphSettings& g = ctx.ws.graph.settings;
    st(ctx).loop = f[0].choice == 0;
    st(ctx).locus = f[1].choice == 0;
    st(ctx).drawSpeed = f[2].choice == 1 ? dyna::DrawSpeed::High : dyna::DrawSpeed::Norm;
    g.plotDraw = f[3].choice == 1;
    ctx.ws.settings.angle = f[4].choice == 0 ? AngleMode::Degrees : f[4].choice == 1 ? AngleMode::Radians : AngleMode::Gradians;
    g.grid = f[5].choice == 0 ? GridMode::On : f[5].choice == 1 ? GridMode::Off : GridMode::Line;
    g.axes = f[6].choice == 0 ? AxesMode::On : f[6].choice == 1 ? AxesMode::Off : AxesMode::Scale;
    g.label = f[7].choice == 0;
    g.graphFunc = f[8].choice == 0;
    const int b = f[9].choice;
    g.background = b == 0 ? 0 : b <= pict::PictMemories ? static_cast<std::uint8_t>(b) : BackgroundFile;
    ctx.ws.apply();
    ctx.markDirty();
}
void loadWindow(V& v, const ViewWindow& w) {
    v.form.fields = {numberField("Xmin", num(w.xmin)), numberField("Xmax", num(w.xmax)), numberField("Xscale", num(w.xscl)),
                     numberField("Ymin", num(w.ymin)), numberField("Ymax", num(w.ymax)), numberField("Yscale", num(w.yscl)),
                     numberField("T\xCE\xB8min", num(w.tmin)), numberField("T\xCE\xB8max", num(w.tmax)),
                     numberField("T\xCE\xB8ptch", num(w.tstep))};
}
ViewWindow formWindow(Context& ctx, V& v) {
    ViewWindow w;
    w.xmin = v.form.number(ctx, 0); w.xmax = v.form.number(ctx, 1); w.xscl = v.form.number(ctx, 2);
    w.ymin = v.form.number(ctx, 3); w.ymax = v.form.number(ctx, 4); w.yscl = v.form.number(ctx, 5);
    w.tmin = v.form.number(ctx, 6); w.tmax = v.form.number(ctx, 7); w.tstep = v.form.number(ctx, 8);
    return w;
}
void applyWindow(Context& ctx, V& v) {
    const ViewWindow w = formWindow(ctx, v);
    const std::string e = validateView(w);
    if (!e.empty()) throw MathError(e);
    ctx.ws.view = w;                                       // la V-Window di Graph, condivisa (5-43)
    ctx.markDirty();
}
void fillFormat(Context& ctx, V& v) {
    std::vector<std::string> styles, colors;
    for (std::uint8_t k = 0; k < LineStyleCount; ++k) styles.emplace_back(lineStyleName(static_cast<LineStyle>(k)));
    for (std::uint8_t k = 0; k < GraphColorCount; ++k) colors.emplace_back(graphColorName(k));
    const GraphFunction& f = fn(ctx, v.line);
    v.form.fields = {choiceField("Line Style", styles, static_cast<int>(f.style)), choiceField("Line Color", colors, f.color)};
    v.form.selected = 0;
}
void applyFormat(Context& ctx, V& v) {
    GraphFunction& f = fn(ctx, v.line);
    f.style = static_cast<LineStyle>(v.form.fields[0].choice % LineStyleCount);
    f.color = static_cast<std::uint8_t>(v.form.fields[1].choice % GraphColorCount);
    ctx.markDirty();
}

// ---------------------------------------------------------------- sfondo
void loadBackground(Context& ctx, V& v) {
    const GraphSettings& g = ctx.ws.graph.settings;
    std::string path;
    if (g.background >= 1 && g.background <= pict::PictMemories) path = files::join(files::PictFolder, pict::memoryFileName(g.background));
    else if (g.background == BackgroundFile) path = g.backgroundFile;
    if (path.empty()) { v.background = pict::Image{}; v.backgroundPath.clear(); return; }
    if (path == v.backgroundPath) return;
    v.background = pict::Image{}; v.backgroundPath = path;   // un errore non si ripete a ogni disegno
    files::FileSystem* fs = userFiles(ctx);
    if (!fs || fs->status() != files::Status::Ok) return;
    std::vector<std::uint8_t> data;
    if (files::readAll(*fs, path, data, pict::maxEncodedBytes() + 256) != files::Status::Ok) return;
    pict::Image img;
    if (pict::parse(data.data(), data.size(), img).empty()) v.background = std::move(img);
}

// ---------------------------------------------------------------- disegno
graph::Viewport viewportOf(Context& ctx) { return graphview::viewport(ctx.ws.view, graphview::Pane::Full); }
void startFrame(Context& ctx, V& v) {
    const std::size_t i = v.order.current();
    v.task.reset();
    v.frameAt = ctx.now();
    if (v.cache.ready(i)) { v.cache.markDrawn(i); return; }
    v.computing = i;
    v.task = std::make_unique<dyna::FrameTask>(v.engine, dyna::framePlot(v.engine, fn(ctx, v.drawLine), st(ctx).variable, v.values[i]),
                                               viewportOf(ctx), st(ctx).drawSpeed, ctx.ws.graph.settings.plotDraw, v.cache.limitPerFrame());
}
// DYNA (5-42 passo 9), RECALL, DrawDyna, striscia: controlli, poi il primo grafico.
void startDraw(Context& ctx, V& v, int returnTo) {
    const int line = dyna::check(st(ctx), ctx.ws.functions);
    const ModeVariables& m = ctx.ws.modeVars;
    std::vector<double> values = dyna::frameValues(m.dynaStart, m.dynaEnd, m.dynaPitch);
    const GraphFunction& f = fn(ctx, line);
    // la funzione si legge prima del disegno (Syntax ERROR)
    v.engine.build({&ctx.ws.functions, &ctx.ws.memory, &ctx.ws, &ctx.ws.lists, nullptr});
    (void)dyna::framePlot(v.engine, f, st(ctx).variable, values[0]);
    const dyna::Memory now = dyna::capture(st(ctx), line, f, ctx.ws.memory, m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view);
    std::vector<dyna::Coefficient> others;
    for (const auto& c : now.coefficients) if (c.name != st(ctx).variable) others.push_back(c);
    v.cache.prepare(dyna::conditionsKey(f, st(ctx).variable, others, m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view, st(ctx).drawSpeed,
                                        ctx.ws.graph.settings.plotDraw),
                    values.size());
    v.cache.restart();
    v.values = std::move(values);
    v.drawLine = line;
    v.order = dyna::Sequence(v.values.size(), !st(ctx).loop);
    v.paused = v.finished = v.fade = false;
    v.locus = st(ctx).locus;
    v.drawReturn = returnTo;
    loadBackground(ctx, v);
    if (screen(v) != Draw) v.screens.push(Draw);
    barFor(ctx, v);
    startFrame(ctx, v);
}
void endDraw(Context& ctx, V& v) {
    v.task.reset();
    v.paused = v.fade = false;
    if (v.fromRun) { v.fromRun = false; v.screens.reset(List); barFor(ctx, v); ctx.open(AppId::RunMatrix); return; }
    if (ctx.inStrip(AppId::DynaGraph) && v.screens.depth() <= 1) { ctx.home(); return; }
    while (screen(v) == Draw && v.screens.pop()) {}
    if (screen(v) == Draw) v.screens.reset(List);
    barFor(ctx, v);
}
void resume(Context& ctx, V& v) {
    v.paused = false;
    barFor(ctx, v);
    if (!v.finished) startFrame(ctx, v);
}
void setSpeed(Context& ctx, dyna::Speed s) { st(ctx).speed = s; ctx.markDirty(); }
// Curva del grafico i (dalla cache, o quella in calcolo).
const std::vector<std::int16_t>* curveOf(const V& v, std::size_t i) {
    if (v.cache.ready(i)) return &v.cache.frame(i).xy;
    if (v.task && v.computing == i) return &v.task->curve().xy;
    return nullptr;
}
void drawCurve(Context& ctx, gfx::Canvas& c, const GraphFunction& f, const std::vector<std::int16_t>& xy) {
    const std::uint16_t col = graphview::lineColor(f.color);
    if (!ctx.ws.graph.settings.plotDraw) { graphview::drawCurve(c, xy, graphview::penFor(f.style, false), col); return; }
    for (std::size_t i = 0; i + 1 < xy.size(); i += 2)                 // Draw Type Plot: solo i punti calcolati
        if (xy[i] != graph::PenUp) c.rect(xy[i], xy[i + 1], 2, 2, col, true);
}
std::size_t shownCurves(const V& v, bool locus) {
    std::size_t n = curveOf(v, v.order.current()) ? 1 : 0;
    if (locus) n += v.cache.locus(v.order.current()).size();
    return n;
}

// ---------------------------------------------------------------- lista
void drawList(Context& ctx, V& v, gfx::Canvas& c) {
    drawModeHeader(c, "Dynamic Func");
    const int top = ui::ContentTop + 20;
    if (v.line < v.first) v.first = v.line;
    if (v.line >= v.first + kRows) v.first = v.line - kRows + 1;
    int y = top;
    for (int i = v.first; i < dyna::Lines && y < ui::ContentBottom - 24; ++i) {
        const GraphFunction& f = fn(ctx, i);
        const bool sel = dyna::selected(st(ctx), i) && !f.empty();
        const int rows = f.type == GraphType::Param ? 2 : 1;
        if (i == v.line) c.rect(0, y, ui::ScreenW, 24 * rows, SelectSoft, true);
        for (int r = 0; r < rows; ++r) {
            const std::string p = prefix(f.type, i, r == 1);
            const std::string name = p.substr(0, p.size() - 1);
            const int pw = font::measure(font::Face::Medium, name.c_str()).width;
            const int rw = font::measure(font::Face::Medium, "=").width;
            ui::text(c, 4, y + 3, name.c_str(), dyna::drawable(f.type) ? Ink : Muted);
            // "=" evidenziato (bianco sul colore della riga) = selezionata per Dyna (D SelOn)
            if (sel) c.rect(4 + pw, y + 3, rw + 2, 18, graphview::lineColor(f.color), true);
            ui::text(c, 5 + pw, y + 3, "=", sel ? 0xFFFF : Ink);
            const std::string& text = r == 0 ? f.expr : f.expr2;
            ui::textFit(c, 10 + pw + rw, y + 3, text, ui::ScreenW - 64 - pw - rw, Ink);
            if (r == 0) ui::text(c, ui::ScreenW - 50, y + 7, lineStyleName(f.style), Muted, font::Face::Small);
            y += 24;
        }
    }
}
// ---------------------------------------------------------------- VAR
void drawVar(Context& ctx, V& v, gfx::Canvas& c) {
    const GraphFunction& f = fn(ctx, v.line);
    drawModeHeader(c, "Dynamic Func " + prefix(f.type, v.line) + f.expr + (f.type == GraphType::Param ? ", " + f.expr2 : std::string()));
    std::string coefs;
    try { coefs = coefficientsAt(ctx, v.line); } catch (const std::exception&) {}
    int y = ui::ContentTop + 22;
    for (int k = 0; k < static_cast<int>(coefs.size()); ++k, y += 22) {
        const char name = coefs[static_cast<std::size_t>(k)];
        if (k == v.coef) c.rect(0, y, ui::ScreenW, 21, SelectSoft, true);
        const bool dyn = name == st(ctx).variable;
        if (dyn) c.rect(4, y + 2, 16, 17, Accent, true);        // Dynamic Var (SEL)
        const char nm[2] = {name, 0};
        ui::text(c, 7, y + 2, nm, dyn ? 0xFFFF : Ink);
        ui::text(c, 26, y + 2, ("=" + num(ctx.ws.memory.recall(name))).c_str(), Ink);
    }
    const ModeVariables& m = ctx.ws.modeVars;
    char info[160];
    std::snprintf(info, sizeof info, "Dynamic Var %c   Start=%s End=%s Pitch=%s", st(ctx).variable, num(m.dynaStart).c_str(),
                  num(m.dynaEnd).c_str(), num(m.dynaPitch).c_str());
    ui::text(c, 4, ui::ContentBottom - 38, info, Muted, font::Face::Small);
    std::snprintf(info, sizeof info, "Speed %s   %s   Locus %s", dyna::speedName(st(ctx).speed), st(ctx).loop ? "Cont" : "Stop",
                  st(ctx).locus ? "On" : "Off");
    ui::text(c, 4, ui::ContentBottom - 22, info, Muted, font::Face::Small);
}
// ---------------------------------------------------------------- disegno
void drawFrames(Context& ctx, V& v, gfx::Canvas& c) {
    const graph::Viewport vp = viewportOf(ctx);
    const gfx::Rect pane = graphview::paneRect(graphview::Pane::Full);
    c.setClip(pane);
    const GraphSettings& gs = ctx.ws.graph.settings;
    if (!v.background.empty()) {
        const int fade = gs.fade;
        pict::forEachSpan(v.background, [&](int x, int y, int n, std::uint16_t col) {
            if (y >= pane.h) return;
            c.hLine(pane.x + x, pane.y + y, n, fade ? gfx::Canvas::blend(0xFFFF, col, static_cast<std::uint8_t>(fade * 255 / 100)) : col);
        });
    }
    graphview::drawFrame(c, vp, gs);
    const GraphFunction& f = fn(ctx, v.drawLine);
    if (v.locus)
        for (std::size_t i : v.cache.locus(v.order.current())) drawCurve(ctx, c, f, v.cache.frame(i).xy);
    if (const auto* xy = curveOf(v, v.order.current())) drawCurve(ctx, c, f, *xy);
    c.resetClip();
    // valore del coefficiente in alto a sinistra, velocita' a destra; con Graph Func la funzione (Q8)
    const double value = v.values.empty() ? 0 : v.values[v.order.current()];
    v.label = std::string(1, st(ctx).variable) + "=" + num(value);
    ui::text(c, pane.x + 3, pane.y + 2, v.label.c_str(), Ink, font::Face::Small);
    std::string right = dyna::speedName(st(ctx).speed);
    if (v.finished) right += "  EXE";
    ui::textRight(c, pane.x + pane.w - 3, pane.y + 2, right.c_str(), Muted, font::Face::Small);
    v.function = gs.graphFunc ? prefix(f.type, v.drawLine) + f.expr + (f.type == GraphType::Param ? ", " + f.expr2 : std::string()) : std::string();
    if (!v.function.empty()) ui::text(c, pane.x + 3, pane.y + pane.h - 15, v.function.c_str(), Ink, font::Face::Small);
    if (v.fade) {
        char t[32];
        std::snprintf(t, sizeof t, "Fade I/O %d%%  \xE2\x86\x90\xE2\x86\x92", gs.fade);
        c.rect(pane.x + pane.w - 132, pane.y + pane.h - 20, 130, 18, StatusBg, true);
        ui::text(c, pane.x + pane.w - 128, pane.y + pane.h - 18, t, Ink, font::Face::Small);
    }
    if (v.paused) {
        c.rect(pane.x + pane.w / 2 - 60, pane.y + pane.h / 2 - 12, 120, 24, StatusBg, true);
        ui::textCenter(c, pane.x + pane.w / 2, pane.y + pane.h / 2 - 8, "Break: SPEED", Ink, font::Face::Small);
    }
}
} // namespace

void DynaGraphApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    v.screens.reset(List);
    if (dyna::adoptLegacy(st(ctx), ctx.ws.functions)) ctx.markDirty();   // funzione propria della v1.17.0
    v.line = std::clamp<int>(st(ctx).line, 0, dyna::Lines - 1);
    barFor(ctx, v);
    // DrawDyna (Q14) e striscia "Dynamic Graph" di eActivity (10-17): si apre sul disegno.
    const bool request = st(ctx).drawRequest;
    st(ctx).drawRequest = false;
    if (request || ctx.inStrip(AppId::DynaGraph)) {
        try {
            v.fromRun = request && !ctx.inStrip(AppId::DynaGraph);
            v.screens.reset(Draw);
            startDraw(ctx, v, List);
        } catch (const std::exception& e) {
            v.fromRun = false;
            v.screens.reset(List);
            barFor(ctx, v);
            ctx.toast(e.what(), 2500);
        }
    }
}
void DynaGraphApp::leave(Context&) { v_.reset(); }
std::string DynaGraphApp::screenName() const {
    if (!v_) return "closed";
    return kScreenNames[screen(*v_)];
}
DynaGraphApp::Probe DynaGraphApp::probe() const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    p.screen = screenName();
    p.line = v.line;
    p.field = v.form.selected;
    p.coefficient = v.coef;
    p.frame = v.order.current();
    p.frames = v.values.size();
    p.value = v.values.empty() ? 0 : v.values[v.order.current()];
    for (std::size_t i = 0; i < v.cache.size(); ++i) p.cached += v.cache.ready(i) ? 1 : 0;
    p.draws = v.order.draws();
    p.curves = shownCurves(v, v.locus);
    p.paused = v.paused;
    p.speedMenu = v.paused;
    p.fade = v.fade;
    p.finished = v.finished;
    p.computing = v.task != nullptr;
    p.label = v.label;
    p.function = v.function;
    const char* labels[6];
    v.shell.fkeys.labels(false, labels);
    for (int i = 0; i < 6; ++i) p.fkeys[static_cast<std::size_t>(i)] = labels[i] ? labels[i] : "";
    return p;
}

bool DynaGraphApp::tick(Context& ctx) {
    if (!v_ || screen(*v_) != Draw || v_->paused || v_->finished) return false;
    View& v = *v_;
    if (v.task) {
        // Un grafico a passi (budget di valutazioni e di tempo): la tastiera resta pronta.
        step::Clock clock = [&ctx] { return ctx.now(); };
        step::Budget b(160, 20, &clock);
        if (v.task->step(b)) {
            v.cache.store(v.computing, v.task->takeCurve());
            v.cache.markDrawn(v.computing);
            v.task.reset();
            v.frameAt = ctx.now();
        }
        return true;
    }
    if (v.order.finished()) { v.finished = true; return true; }          // Stop: 10 disegni, l'ultimo resta
    if (st(ctx).speed == dyna::Speed::StopGo) return false;            // aspetta EXE o le frecce
    if (ctx.now() - v.frameAt < dyna::frameDelayMs(st(ctx).speed)) return false;
    (void)v.order.advance();
    startFrame(ctx, v);
    return true;
}

void DynaGraphApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.files.active()) {
        if (v.files.key(ev) != 1) return;
        if (v.files.purpose() == TypedFileMenu::Purpose::Open) {
            const auto data = v.files.load(ctx, v.files.file());
            dyna::Memory f;
            if (!dyna::decodeFile(data.data(), data.size(), f)) throw MathError("Data ERROR: file Dyna Graph danneggiato");
            if (data.size() < 4 || data[3] == 0) f.line = v.line;            // .pcdyna v1: nella riga evidenziata
            ModeVariables& m = ctx.ws.modeVars;
            dyna::apply(f, st(ctx), ctx.ws.functions, ctx.ws.memory, m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view);
            v.line = f.line;
            ctx.markDirty();
        } else {
            const int line = selectedLine(ctx);
            const ModeVariables& m = ctx.ws.modeVars;
            v.files.save(ctx, v.files.file(),
                         dyna::encodeFile(dyna::capture(st(ctx), line, fn(ctx, line), ctx.ws.memory, m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view)));
            ctx.toast("Salvato " + v.files.file());
        }
        return;
    }
    // ---- disegno
    if (screen(v) == Draw && !v.shell.modalOpen()) {
        const int a = v.shell.fkeys.key(ev, false);
        if (v.paused) {
            // Menu della velocita' (5-44): F1-F4 scelgono e riprendono, F5 STORE, EXIT o AC riprendono.
            switch (a) {
            case ActStopGo: setSpeed(ctx, dyna::Speed::StopGo); resume(ctx, v); return;
            case ActSlow: setSpeed(ctx, dyna::Speed::Slow); resume(ctx, v); return;
            case ActNormal: setSpeed(ctx, dyna::Speed::Normal); resume(ctx, v); return;
            case ActFast: setSpeed(ctx, dyna::Speed::Fast); resume(ctx, v); return;
            case ActStore: v.shell.confirm.open("Store Dynamic Graph Memory?", ConfirmStore); return;
            default: break;
            }
            if (ev.is(Key::Exit) || ev.is(Key::AC)) resume(ctx, v);
            return;
        }
        if (v.fade) {
            int fade = ctx.ws.graph.settings.fade;
            if (ev.is(Key::Left)) fade = std::max(0, fade - kFadeStep);
            else if (ev.is(Key::Right)) fade = std::min(100, fade + kFadeStep);
            else if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::Optn)) { v.fade = false; return; }
            else return;
            ctx.ws.graph.settings.fade = static_cast<std::uint8_t>(fade);
            ctx.markDirty();
            return;
        }
        if (ev.is(Key::AC)) {
            // Break: il calcolo in corso si interrompe (il grafico parziale non resta) e si apre il menu.
            v.task.reset();
            v.paused = true;
            barFor(ctx, v);
            return;
        }
        if (ev.is(Key::Exit)) { endDraw(ctx, v); return; }
        if (ev.is(Key::Optn)) { v.fade = true; return; }
        if (v.finished) {
            if (ev.is(Key::Exe)) { v.finished = false; v.order.restart(); v.cache.restart(); startFrame(ctx, v); }   // ricomincia
            return;
        }
        if (st(ctx).speed == dyna::Speed::StopGo) {
            // Stop&Go (5-42 nota 3): EXE il grafico seguente, → o + il valore seguente, ← o − il precedente.
            if (v.task) return;
            if (ev.is(Key::Exe)) {
                if (!v.order.advance()) { v.finished = true; return; }
            } else if (ev.is(Key::Right) || ev.isChar('+')) v.order.next();
            else if (ev.is(Key::Left) || ev.isChar('-')) v.order.previous();
            else return;
            startFrame(ctx, v);
        }
        return;
    }
    // ---- modali
    auto listBar = [&] { if (!v.shell.ask.active()) barFor(ctx, v); };
    bool modal = false;
    try {
        modal = v.shell.modalKey(ev,
            [&](int tag, bool yes) {
                if (tag == ConfirmStore) {
                    if (yes) {
                        const ModeVariables& m = ctx.ws.modeVars;
                        st(ctx).memory = dyna::capture(st(ctx), v.drawLine, fn(ctx, v.drawLine), ctx.ws.memory, m.dynaStart, m.dynaEnd,
                                                       m.dynaPitch, ctx.ws.view);
                        st(ctx).memory.coefficients.erase(
                            std::remove_if(st(ctx).memory.coefficients.begin(), st(ctx).memory.coefficients.end(),
                                           [&](const dyna::Coefficient& c) { return c.name == st(ctx).variable; }),
                            st(ctx).memory.coefficients.end());
                        st(ctx).memoryUsed = true;
                        ctx.markDirty();
                        ctx.toast("Dynamic Graph Memory");
                    }
                    return;                                        // la ripresa e' dopo il modale (Si' o No)
                }
                if (!yes) return;
                if (tag == ConfirmDelete) {
                    fn(ctx, v.line) = emptyGraphFunction(static_cast<std::size_t>(v.line));
                    dyna::setSelected(st(ctx), v.line, false);
                    ctx.markDirty();
                }
            },
            [&](int tag) {
                const std::string text = v.shell.ask.text();
                if (tag == AskExpr || tag == AskExpr2) {
                    GraphFunction f = fn(ctx, v.line);
                    (tag == AskExpr ? f.expr : f.expr2) = text;
                    if (!text.empty()) {
                        GraphFunction probe = f;
                        if (probe.type == GraphType::Param && probe.expr2.empty()) probe.expr2 = "0";
                        if (probe.type == GraphType::Param && probe.expr.empty()) probe.expr = "0";
                        (void)dyna::coefficientsOf(probe);                  // Syntax ERROR prima di scrivere
                    }
                    fn(ctx, v.line) = f;
                    if (f.defined()) selectAlone(ctx, v.line);
                    ctx.markDirty();
                    if (tag == AskExpr && f.type == GraphType::Param && !text.empty()) {
                        v.shell.ask.open(prefix(f.type, v.line, true), AskExpr2);
                        if (!f.expr2.empty()) v.shell.ask.input().setExpression(f.expr2);
                        return;
                    }
                } else if (tag == AskCoef) {
                    const std::string coefs = coefficientsAt(ctx, v.line);
                    if (v.coef < static_cast<int>(coefs.size()) && !text.empty()) {
                        ctx.ws.memory.store(coefs[static_cast<std::size_t>(v.coef)], evalNumber(ctx, text));
                        ctx.markDirty();
                        v.coef = (v.coef + 1) % static_cast<int>(coefs.size());   // EXE passa al seguente
                    }
                }
                barFor(ctx, v);
            },
            [&](int tag, int choice) {
                if (tag == MenuBuiltin) {
                    GraphFunction& f = fn(ctx, v.line);
                    f.type = GraphType::Y;
                    f.expr = dyna::builtinText(choice);
                    f.expr2.clear();
                    selectAlone(ctx, v.line);
                } else if (tag == MenuOptn) {
                    if (choice == 0) { fillFormat(ctx, v); showScreen(v, Format); barFor(ctx, v); }
                    else if (choice == 1) v.files.openList(ctx);
                    else v.files.openSaveAs(ctx, "");
                }
            });
    } catch (...) {
        listBar();
        throw;
    }
    if (modal) {
        if (screen(v) == Draw && v.paused && !v.shell.confirm.active()) { resume(ctx, v); return; }   // dopo STORE
        listBar();
        return;
    }
    if (ev.is(Key::Setup) && (screen(v) == List || screen(v) == Var)) { fillSetup(ctx, v); showScreen(v, Setup); barFor(ctx, v); return; }
    const bool shift = ctx.shift();
    switch (screen(v)) {
    case List: {
        const int a = v.shell.fkeys.key(ev, shift);
        if (a == FKeyBar::Handled) return;
        GraphFunction& f = fn(ctx, v.line);
        switch (a) {
        case ActSelect:
            if (f.empty()) return;
            if (!dyna::drawable(f.type)) throw MathError("Invalid graph type");
            dyna::setSelected(st(ctx), v.line, !dyna::selected(st(ctx), v.line));
            ctx.markDirty();
            return;
        case ActDelete:
            if (!f.empty()) v.shell.confirm.open("Eliminare " + prefix(f.type, v.line) + "?", ConfirmDelete);
            return;
        case ActTypeY: case ActTypeR: case ActTypeParam: {
            const GraphType t = a == ActTypeY ? GraphType::Y : a == ActTypeR ? GraphType::Polar : GraphType::Param;
            if (f.type != t) {
                f.type = t;
                if (t != GraphType::Param) f.expr2.clear();
                if (!f.defined()) dyna::setSelected(st(ctx), v.line, false);
                ctx.markDirty();
            }
            barFor(ctx, v);
            return;
        }
        case ActVar: {
            const int line = selectedLine(ctx);
            const std::string coefs = coefficientsAt(ctx, line);
            if (coefs.empty()) throw MathError("No Variable");
            if (coefs.find(st(ctx).variable) == std::string::npos) { st(ctx).variable = coefs[0]; ctx.markDirty(); }
            v.line = line;
            v.coef = static_cast<int>(coefs.find(st(ctx).variable));
            showScreen(v, Var);
            barFor(ctx, v);
            return;
        }
        case ActBuiltIn: {
            std::vector<std::string> items;
            for (int k = 0; k < dyna::BuiltinCount; ++k) items.emplace_back(dyna::builtinLabel(k));
            v.shell.showMenu("BUILT-IN", std::move(items), MenuBuiltin);
            return;
        }
        case ActRecall: {
            // Dynamic Graph Memory (5-44): rimette le condizioni e disegna subito.
            if (!st(ctx).memoryUsed) throw MathError("Memory ERROR: Dynamic Graph Memory vuota");
            ModeVariables& m = ctx.ws.modeVars;
            dyna::apply(st(ctx).memory, st(ctx), ctx.ws.functions, ctx.ws.memory, m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view);
            v.line = st(ctx).memory.line;
            ctx.markDirty();
            startDraw(ctx, v, List);
            return;
        }
        case ActVwin: loadWindow(v, ctx.ws.view); v.form.selected = 0; showScreen(v, Window); barFor(ctx, v); return;
        default: break;
        }
        auto edit = [&](char first) {
            v.shell.ask.open(prefix(f.type, v.line), AskExpr, first);
            if (!first && !f.expr.empty()) v.shell.ask.input().setExpression(f.expr);
        };
        switch (ev.key) {
        case Key::Up: v.line = (v.line + dyna::Lines - 1) % dyna::Lines; st(ctx).line = static_cast<std::uint8_t>(v.line); return;
        case Key::Down: v.line = (v.line + 1) % dyna::Lines; st(ctx).line = static_cast<std::uint8_t>(v.line); return;
        case Key::Optn: v.shell.showMenu("OPTN", {"FORMAT", "OPEN", "SAVE\xC2\xB7" "AS"}, MenuOptn); return;
        case Key::Exe: edit(0); return;
        case Key::Exit: if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else ctx.home(); return;
        case Key::Char:
            if (!ev.ctrl && (std::isalnum(static_cast<unsigned char>(ev.ch)) || std::strchr("-+(.", ev.ch))) edit(ev.ch);
            return;
        default: return;
        }
    }
    case Var: {
        const int a = v.shell.fkeys.key(ev, shift);
        if (a == FKeyBar::Handled) return;
        const std::string coefs = coefficientsAt(ctx, v.line);
        const int n = static_cast<int>(coefs.size());
        switch (a) {
        case ActSel:
            if (v.coef < n) { st(ctx).variable = coefs[static_cast<std::size_t>(v.coef)]; ctx.markDirty(); }
            return;
        case ActSet: fillSet(ctx, v); showScreen(v, Set); barFor(ctx, v); return;
        case ActStopGo: setSpeed(ctx, dyna::Speed::StopGo); barFor(ctx, v); return;
        case ActSlow: setSpeed(ctx, dyna::Speed::Slow); barFor(ctx, v); return;
        case ActNormal: setSpeed(ctx, dyna::Speed::Normal); barFor(ctx, v); return;
        case ActFast: setSpeed(ctx, dyna::Speed::Fast); barFor(ctx, v); return;
        case ActDyna: startDraw(ctx, v, Var); return;
        case ActVwin: loadWindow(v, ctx.ws.view); v.form.selected = 0; showScreen(v, Window); barFor(ctx, v); return;
        default: break;
        }
        if (n == 0) { if (ev.is(Key::Exit)) back(ctx, v); return; }
        switch (ev.key) {
        case Key::Up: v.coef = (v.coef + n - 1) % n; return;
        case Key::Down: v.coef = (v.coef + 1) % n; return;
        case Key::Exe: {
            const char name = coefs[static_cast<std::size_t>(v.coef)];
            v.shell.ask.open(std::string(1, name) + "=", AskCoef);
            v.shell.ask.input().setExpression(num(ctx.ws.memory.recall(name)));
            return;
        }
        case Key::Exit: if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else back(ctx, v); return;
        case Key::Char:
            if (!ev.ctrl && (std::isdigit(static_cast<unsigned char>(ev.ch)) || std::strchr("-.(", ev.ch)))
                v.shell.ask.open(std::string(1, coefs[static_cast<std::size_t>(v.coef)]) + "=", AskCoef, ev.ch);
            return;
        default: return;
        }
    }
    case Set: case Setup: case Window: case Format: {
        const int scr = screen(v);
        if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
        const int a = v.shell.fkeys.key(ev, false);
        if (scr == Window && (a == ActInitial || a == ActTrig || a == ActStandard)) {
            const AngleMode angle = ctx.ws.settings.angle;
            ViewWindow w = ctx.ws.view;
            try { w = formWindow(ctx, v); } catch (const std::exception&) {}
            loadWindow(v, a == ActInitial ? graph::initialWindow(angle) : a == ActTrig ? graph::trigWindow(w, angle) : graph::standardWindow(w));
            return;
        }
        if (a == ActOk || ev.is(Key::Exit) || (scr == Format && ev.is(Key::Exe))) {
            if (scr == Set) applySet(ctx, v);
            else if (scr == Setup) applySetup(ctx, v);
            else if (scr == Window) applyWindow(ctx, v);
            else applyFormat(ctx, v);
            back(ctx, v);
            return;
        }
        (void)v.form.key(ctx, ev);
        return;
    }
    default: return;
    }
}

void DynaGraphApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "DYNA GRAPH");
    switch (screen(v)) {
    case List: drawList(ctx, v, c); break;
    case Var: drawVar(ctx, v, c); break;
    case Set: drawModeHeader(c, "Dynamic Var Range"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Setup: drawModeHeader(c, "SET UP (Dyna Graph)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Window: drawModeHeader(c, "V-Window (Graph)"); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Format: drawModeHeader(c, "FORMAT " + prefix(fn(ctx, v.line).type, v.line)); v.form.draw(c, ui::ContentTop + 18, ui::ContentBottom); break;
    case Draw: drawFrames(ctx, v, c); break;
    default: break;
    }
    if (screen(v) != Draw || v.paused) v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.files.draw(c);
}
} // namespace fx::app
