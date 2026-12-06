// DYNA GRAPH (v1.17.0, modalita' Base; solo Pimoroni Pico Plus 2 W).
// Funzioni minime della sezione 5-42 del manuale fx-CG50 (descrizione del
// comportamento, nessun codice copiato): una funzione Y= con un coefficiente
// variabile, Start/End/Pitch (le variabili di VARS › DYNA), animazione a passi
// sulla V-Window di Graph con velocita' regolabile, ciclo continuo o passata
// singola, AC per fermarla.
// v1.26.0 fase 2: lo stesso modulo sul nucleo nuovo (la funzione e' la riga
// evidenziata della lista di Graph, ogni grafico e' un dyna::FrameTask); il
// controller completo della parita' arriva con la fase 3.
#include "apps.hpp"
#include "dyna.hpp"
#include "graph_engine.hpp"
#include "graph_view.hpp"
#include <algorithm>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
namespace {
enum Act : int { ActDyna = 0, ActVwin, ActNew, ActOpen, ActSaveAs, ActOk, ActSlower, ActFaster };
const FKeyPage kFilePage{{{"OPEN", ActOpen}, {"SAVE\xC2\xB7" "AS", ActSaveAs}, {}, {}, {}, {}}};
const FKeyMenu kFileMenu{&kFilePage, 1, nullptr};
const FKeyPage kMainPage{{{"DYNA", ActDyna}, {"V-WIN", ActVwin}, {}, {}, {"FILE", -1, &kFileMenu}, {}}};
const FKeyMenu kMainMenu{&kMainPage, 1, nullptr};
const FKeyPage kAnimPage{{{"SLOWER", ActSlower}, {"FASTER", ActFaster}, {}, {}, {}, {}}};
const FKeyMenu kAnimMenu{&kAnimPage, 1, nullptr};
const FKeyPage kWinPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kWinMenu{&kWinPage, 1, nullptr};
enum Screen : int { Main = 0, Window = 1, Anim = 2 };
std::string num(double v) { return formNumber(v); }
} // namespace

struct DynaGraphApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::DynaGraph};
    Form form;
    Form window;
    Screen screen{Main};
    std::vector<double> frames;
    dyna::Sequence order;
    std::uint32_t frameAt{0};
    bool stopped{false};
    int line{0};
    graph::GraphEngine engine;
    std::unique_ptr<dyna::FrameTask> task;
    std::vector<std::int16_t> shown;
    graph::Viewport viewport;
};

DynaGraphApp::DynaGraphApp() = default;
DynaGraphApp::~DynaGraphApp() = default;

namespace {
void fillForm(Context& ctx, DynaGraphApp::View& v) {
    const dyna::State& s = ctx.ws.dyna;
    const ModeVariables& m = ctx.ws.modeVars;
    v.form.fields.clear();
    v.form.fields.push_back(textField("Y=", ctx.ws.functions[s.line % dyna::Lines].expr));
    std::vector<std::string> letters;
    for (char c = 'A'; c <= 'Z'; ++c) letters.push_back(std::string(1, c));
    v.form.fields.push_back(choiceField("Dynamic Var", letters, s.variable - 'A'));
    v.form.fields.push_back(numberField("Start", num(m.dynaStart)));
    v.form.fields.push_back(numberField("End", num(m.dynaEnd)));
    v.form.fields.push_back(numberField("Pitch", num(m.dynaPitch)));
    v.form.fields.push_back(choiceField("Dynamic Type", {"Cont", "Stop"}, s.loop ? 0 : 1));
    v.form.fields.push_back(choiceField("Speed", {"Slow", "Normal", "Fast"}, std::min(2, static_cast<int>(s.speed))));
}
// Il modulo nel workspace (dopo ogni modifica): validazione come la calcolatrice.
void applyForm(Context& ctx, DynaGraphApp::View& v) {
    dyna::State s = ctx.ws.dyna;
    const int line = s.line % dyna::Lines;
    GraphFunction f = ctx.ws.functions[static_cast<std::size_t>(line)];
    f.expr = v.form.fields[0].text;
    f.type = GraphType::Y;
    s.variable = static_cast<char>('A' + v.form.fields[1].choice);
    s.loop = v.form.fields[5].choice == 0;
    s.speed = static_cast<dyna::Speed>(v.form.fields[6].choice);
    if (!f.expr.empty()) (void)dyna::coefficientsOf(f);  // Syntax ERROR prima di scrivere
    const double a = v.form.number(ctx, 2), b = v.form.number(ctx, 3), p = v.form.number(ctx, 4);
    (void)dyna::frameValues(a, b, p);                  // Range ERROR / Argument ERROR prima di scrivere
    ctx.ws.modeVars.dynaStart = a; ctx.ws.modeVars.dynaEnd = b; ctx.ws.modeVars.dynaPitch = p;
    s.select = 0;
    dyna::setSelected(s, line, !f.expr.empty());
    ctx.ws.functions[static_cast<std::size_t>(line)] = f;
    ctx.ws.dyna = s;
    ctx.markDirty();
}
void fillWindow(Context& ctx, DynaGraphApp::View& v) {
    const ViewWindow& w = ctx.ws.view;
    v.window.fields = {numberField("Xmin", num(w.xmin)), numberField("Xmax", num(w.xmax)), numberField("Xscale", num(w.xscl)),
                       numberField("Ymin", num(w.ymin)), numberField("Ymax", num(w.ymax)), numberField("Yscale", num(w.yscl))};
}
void applyWindow(Context& ctx, DynaGraphApp::View& v) {
    ViewWindow w = ctx.ws.view;
    w.xmin = v.window.number(ctx, 0); w.xmax = v.window.number(ctx, 1); w.xscl = v.window.number(ctx, 2);
    w.ymin = v.window.number(ctx, 3); w.ymax = v.window.number(ctx, 4); w.yscl = v.window.number(ctx, 5);
    if (!(w.xmin < w.xmax) || !(w.ymin < w.ymax) || w.xscl < 0 || w.yscl < 0) throw MathError("Range ERROR: V-Window");
    ctx.ws.view = w;                                    // la V-Window di Graph, condivisa
    ctx.markDirty();
}
void startFrame(Context& ctx, DynaGraphApp::View& v) {
    const GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(v.line)];
    v.task = std::make_unique<dyna::FrameTask>(v.engine, dyna::framePlot(v.engine, f, ctx.ws.dyna.variable, v.frames[v.order.current()]),
                                               v.viewport, ctx.ws.dyna.drawSpeed, ctx.ws.graph.settings.plotDraw, graph::maxCurvePoints());
}
// Funzione propria della v1.17.0 nella lista (una volta), poi la riga e i fotogrammi.
void startAnimation(Context& ctx, DynaGraphApp::View& v) {
    v.line = dyna::check(ctx.ws.dyna, ctx.ws.functions);
    v.frames = dyna::frameValues(ctx.ws.modeVars.dynaStart, ctx.ws.modeVars.dynaEnd, ctx.ws.modeVars.dynaPitch);
    v.order = dyna::Sequence(v.frames.size(), !ctx.ws.dyna.loop);
    v.stopped = false;
    v.shown.clear();
    v.engine.build({&ctx.ws.functions, &ctx.ws.memory, &ctx.ws, &ctx.ws.lists, nullptr});
    v.viewport = graphview::viewport(ctx.ws.view, graphview::Pane::Full);
    startFrame(ctx, v);
}
} // namespace

void DynaGraphApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    v_->shell.fkeys.set(&kMainMenu);
    if (dyna::adoptLegacy(ctx.ws.dyna, ctx.ws.functions)) ctx.markDirty();
    fillForm(ctx, *v_);
    // Striscia "Dynamic Graph" di eActivity: si apre sull'animazione.
    if (ctx.inStrip(AppId::DynaGraph)) {
        try {
            startAnimation(ctx, *v_);
            v_->screen = Anim;
            v_->shell.fkeys.set(&kAnimMenu);
        } catch (const std::exception&) { v_->screen = Main; v_->shell.fkeys.set(&kMainMenu); }
    }
}
void DynaGraphApp::leave(Context&) { v_.reset(); }
std::string DynaGraphApp::screenName() const {
    if (!v_) return "closed";
    return v_->screen == Anim ? (v_->stopped ? "stopped" : "anim") : v_->screen == Window ? "vwin" : "main";
}

bool DynaGraphApp::tick(Context& ctx) {
    if (!v_ || v_->screen != Anim || v_->stopped || !v_->task) return false;
    View& v = *v_;
    if (!v.task->finished()) {
        // Un fotogramma a passi (budget di valutazioni e di tempo): la tastiera resta pronta.
        step::Clock clock = [&ctx] { return ctx.now(); };
        step::Budget b(160, 20, &clock);
        (void)v.task->step(b);
        if (v.task->finished()) { v.frameAt = ctx.now(); v.shown = v.task->curve().xy; }
        return true;
    }
    if (ctx.now() - v.frameAt < dyna::frameDelayMs(ctx.ws.dyna.speed)) return false;
    // Fotogramma seguente: avanti e indietro, senza fine (Cont) o 10 disegni (Stop).
    if (!v.order.advance()) { v.stopped = true; return true; }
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
            f.line = ctx.ws.dyna.line % dyna::Lines;    // nella riga evidenziata
            ModeVariables& m = ctx.ws.modeVars;
            dyna::apply(f, ctx.ws.dyna, ctx.ws.functions, ctx.ws.memory, m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view);
            ctx.markDirty();
            fillForm(ctx, v);
        } else {
            const ModeVariables& m = ctx.ws.modeVars;
            const int line = ctx.ws.dyna.line % dyna::Lines;
            v.files.save(ctx, v.files.file(),
                         dyna::encodeFile(dyna::capture(ctx.ws.dyna, line, ctx.ws.functions[static_cast<std::size_t>(line)], ctx.ws.memory,
                                                        m.dynaStart, m.dynaEnd, m.dynaPitch, ctx.ws.view)));
            ctx.toast("Salvato " + v.files.file());
        }
        return;
    }
    if (v.screen == Anim) {
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        int speed = static_cast<int>(ctx.ws.dyna.speed);
        if (a == ActSlower || ev.is(Key::Left)) speed = std::max(0, speed - 1);
        else if (a == ActFaster || ev.is(Key::Right)) speed = std::min(2, speed + 1);
        else if (ev.is(Key::AC)) { v.stopped = true; return; }                       // AC ferma l'animazione
        else if (ev.is(Key::Exe) && v.stopped) { v.stopped = false; v.frameAt = ctx.now(); return; }
        else if (ev.is(Key::Exit)) { v.screen = Main; v.task.reset(); v.shown.clear(); v.shell.fkeys.set(&kMainMenu); return; }
        else return;
        ctx.ws.dyna.speed = static_cast<dyna::Speed>(speed);
        v.form.fields[6].choice = speed;
        ctx.markDirty();
        return;
    }
    Form& f = v.screen == Window ? v.window : v.form;
    const bool editing = f.editing();
    if (!editing) {
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        if (a == FKeyBar::Handled) return;
        if (v.screen == Window) {
            if (a == ActOk || ev.is(Key::Exit)) { if (a == ActOk) applyWindow(ctx, v); v.screen = Main; v.shell.fkeys.set(&kMainMenu); return; }
        } else {
            switch (a) {
            case ActDyna:
                applyForm(ctx, v);
                startAnimation(ctx, v);
                v.screen = Anim;
                v.shell.fkeys.set(&kAnimMenu);
                return;
            case ActVwin: fillWindow(ctx, v); v.screen = Window; v.shell.fkeys.set(&kWinMenu); return;
            case ActOpen: v.shell.fkeys.set(&kMainMenu); v.files.openList(ctx); return;
            case ActSaveAs: v.shell.fkeys.set(&kMainMenu); applyForm(ctx, v); v.files.openSaveAs(ctx, ""); return;
            default: break;
            }
            if (ev.is(Key::Exit)) { if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else ctx.home(); return; }
        }
    }
    if (f.key(ctx, ev) && editing && !f.editing() && v.screen == Main) applyForm(ctx, v);
    else if (v.screen == Main && (ev.is(Key::Left) || ev.is(Key::Right)) && !f.editing()) applyForm(ctx, v);
}

void DynaGraphApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "DYNA GRAPH");
    if (v.screen == Anim) {
        c.setClip(graphview::paneRect(graphview::Pane::Full));
        graphview::drawFrame(c, v.viewport, ctx.ws.graph.settings);
        const GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(v.line)];
        const auto& xy = v.task && !v.task->finished() ? v.task->curve().xy : v.shown;
        graphview::drawCurve(c, xy, graphview::penFor(f.style, false), graphview::lineColor(f.color));
        c.resetClip();
        char label[64];
        std::snprintf(label, sizeof label, "%c=%s%s", ctx.ws.dyna.variable, num(v.frames.empty() ? 0 : v.frames[v.order.current()]).c_str(),
                      v.stopped ? "  [EXE]" : "");
        ui::text(c, 4, ui::ContentTop + 2, label, Ink, font::Face::Small);
        ui::textRight(c, ui::ScreenW - 4, ui::ContentTop + 2, dyna::speedName(ctx.ws.dyna.speed), Muted, font::Face::Small);
    } else {
        drawModeHeader(c, v.screen == Window ? "V-Window (Graph)" : "Dynamic Func: " + std::string(1, ctx.ws.dyna.variable) + " varia");
        (v.screen == Window ? v.window : v.form).draw(c, ui::ContentTop + 18, ui::ContentBottom);
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.files.draw(c);
}
} // namespace fx::app
