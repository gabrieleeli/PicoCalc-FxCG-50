// PICTURE PLOT (v1.30.0): AXTRANS (15-14...15-17) — a sinistra i punti X-Y
// sull'immagine (compressa, ritagliata con Cutout o proporzionale), a destra i punti
// (T, Y) o (T, X) con Grid Off, Label On e Axes On/Scale; Switch, Cutout, List,
// REG, P-LINK — e REG (15-10, 15-11) con le schermate di StatisticsApp (StatSource).
#include "picture_plot_ui.hpp"
#include <algorithm>
#include <cmath>

namespace fx::app {
using namespace ui::theme;
using namespace ppui;
namespace {
const FKeyPage kBarCutPage{{{"Switch", ActSwitch}, {"Cutout", ActCutout}, {"List", ActBackList}, {"REG", -1, &kStatRegMenu}, {"P-LINK", ActPLink}, {}}};
const FKeyMenu kBarCut{&kBarCutPage, 1, nullptr};
const FKeyPage kBarPage{{{"Switch", ActSwitch}, {}, {"List", ActBackList}, {"REG", -1, &kStatRegMenu}, {"P-LINK", ActPLink}, {}}};
const FKeyMenu kBar{&kBarPage, 1, nullptr};
constexpr int T = graphgeo::Top, Rows = pplot::Rows;
constexpr std::uint16_t kSeparator = 0xF81F;                    // magenta, come le schermate del manuale

pplot::State& st(Context& ctx) { return ctx.ws.pictplot; }
const FKeyMenu* barFor(const pplot::State& s) { return s.ax.layout == pplot::Layout::Cutout ? &kBarCut : &kBar; }

// Punto del piano X-Y -> pixel dello schermo nella meta' sinistra.
void leftScreen(const ViewWindow& view, const pplot::Transform& tr, double x, double y, double& sx, double& sy) {
    double px, py;
    pplot::toScreen(view, x, y, px, py);
    sx = tr.ox + tr.kx * px;
    sy = T + tr.oy + tr.ky * py;
}
void drawImage(gfx::Canvas& c, const pict::Image& img, const pplot::Transform& tr, int fade, int clipW) {
    c.setClip({0, T, clipW, Rows});
    (void)pict::forEachSpan(img, [&](int x, int y, int n, std::uint16_t col) {
        const std::uint16_t shown = pplot::fadePixel(col, fade);
        const int sy = T + static_cast<int>(std::floor(tr.oy + tr.ky * y));
        const int x0 = static_cast<int>(std::floor(tr.ox + tr.kx * x)), x1 = static_cast<int>(std::floor(tr.ox + tr.kx * (x + n)));
        if (x1 > x0) c.hLine(x0, sy, x1 - x0, shown);
        else c.pixel(x0, sy, shown);
    });
    c.resetClip();
}
void drawLeft(Context& ctx, V& v, gfx::Canvas& c, bool whole) {
    const pplot::State& s = st(ctx);
    const pplot::Transform tr = whole ? pplot::Transform{} : pplot::leftTransform(s.ax.layout, s.ax.cutout);
    const int width = whole ? pplot::Columns : pplot::LeftColumns;
    if (const pict::Image* img = frameImage(v, shownFrame(ctx, v))) drawImage(c, *img, tr, s.fade, width);
    c.setClip({0, T, width, Rows});
    // assi (Grid Off, Label On in AXTRANS, 15-16)
    const ViewWindow& view = ctx.ws.view;
    double ax, ay, bx, by;
    leftScreen(view, tr, 0, view.ymin, ax, ay); leftScreen(view, tr, 0, view.ymax, bx, by);
    if (ax >= 0 && ax < width) c.vLine(static_cast<int>(std::lround(ax)), T, Rows, Ink);
    double cx, cy, dx, dy;
    leftScreen(view, tr, view.xmin, 0, cx, cy); leftScreen(view, tr, view.xmax, 0, dx, dy);
    if (cy >= T && cy < T + Rows) c.hLine(0, static_cast<int>(std::lround(cy)), width, Ink);
    if (ax >= 0 && ax < width) ui::text(c, static_cast<int>(std::lround(ax)) + 3, T + 2, "y", Ink, font::Face::Small);
    if (cy >= T && cy < T + Rows) ui::text(c, width - 9, static_cast<int>(std::lround(cy)) - 13, "x", Ink, font::Face::Small);
    // punti
    for (std::size_t k = 0; k < s.points.size(); ++k) {
        double sx, sy;
        leftScreen(view, tr, s.points[k].x, s.points[k].y, sx, sy);
        if (sx < -8 || sx > width + 8 || sy < T - 8 || sy > T + Rows + 8) continue;
        drawShape(c, static_cast<int>(std::lround(sx)), static_cast<int>(std::lround(sy)), s.set.plotType, inkOf(s.points[k].color));
    }
    if (whole) {
        // Cutout (15-17): il riquadro della parte mostrata, spostato con ←/→
        const int x = s.ax.cutout;
        c.rect(x, T, pplot::LeftColumns, Rows, kSeparator, false);
        c.rect(x + 1, T + 1, pplot::LeftColumns - 2, Rows - 2, kSeparator, false);
    }
    c.resetClip();
}
graph::Viewport rightViewport(Context& ctx) {
    const pplot::RightWindow w = pplot::rightWindow(st(ctx), ctx.ws.view);
    ViewWindow r;
    r.xmin = w.tmin; r.xmax = w.tmax; r.xscl = w.tscl;
    r.ymin = w.vmin; r.ymax = w.vmax; r.yscl = w.vscl;
    return graph::Viewport(r, pplot::RightLeft, T, pplot::RightColumns, Rows);
}
void drawRight(Context& ctx, V& v, gfx::Canvas& c) {
    const pplot::State& s = st(ctx);
    const graph::Viewport rv = rightViewport(ctx);
    c.rect(pplot::RightLeft, T, pplot::RightColumns, Rows, 0xFFFF, true);
    GraphSettings g = ctx.ws.graph.settings;
    g.grid = GridMode::Off;                                     // 15-16
    g.axes = pplot::axtransAxes(g.axes);
    g.label = false;                                            // le etichette t e x/y sono queste sotto
    graphview::drawFrame(c, rv, g);
    c.setClip({pplot::RightLeft, T, pplot::RightColumns, Rows});
    const int axisY = static_cast<int>(std::lround(std::clamp(rv.screenY(0), double(T), double(T + Rows - 1))));
    const int axisX = static_cast<int>(std::lround(std::clamp(rv.screenX(0), double(pplot::RightLeft), double(ui::ScreenW - 1))));
    ui::text(c, ui::ScreenW - 9, axisY - 13, "t", Ink, font::Face::Small);
    ui::text(c, axisX + 3, T + 2, s.ax.plane == pplot::Plane::TY ? "y" : "x", Ink, font::Face::Small);
    // regressione del lato destro (DRAW di REG in AXTRANS)
    if (s.regT.present()) {
        const stats::Fit f = s.regT.fit();
        int lastY = 0;
        bool have = false;
        for (int sx = pplot::RightLeft; sx < ui::ScreenW; ++sx) {
            double y = 0;
            try { y = f.predict(rv.mathX(sx)); } catch (...) { have = false; continue; }
            if (!std::isfinite(y)) { have = false; continue; }
            const int sy = static_cast<int>(std::lround(std::clamp(rv.screenY(y), -4000.0, 4000.0)));
            if (have) c.line(sx - 1, lastY, sx, sy, inkOf(0));
            lastY = sy; have = true;
        }
    }
    for (std::size_t k = 0; k < s.points.size(); ++k) {
        double t, val;
        pplot::rightPoint(s, k, t, val);
        const double sx = rv.screenX(t), sy = rv.screenY(val);
        if (!rv.inside(sx, sy, 8)) continue;
        drawShape(c, static_cast<int>(std::lround(sx)), static_cast<int>(std::lround(sy)), s.set.plotType, inkOf(s.points[k].color));
    }
    c.resetClip();
    (void)v;
}
} // namespace

namespace ppui {
void openAxtrans(Context& ctx, V& v, pplot::Plane plane) {
    pplot::State& s = st(ctx);
    if (s.points.empty()) throw MathError("Argument ERROR: nessun punto per AXTRANS");   // V4
    if (s.ax.plane != plane) { s.ax.plane = plane; s.regT = {}; s.modified = true; }
    s.visited |= pplot::VisitedAxtrans;
    v.screen = Screen::Axtrans;
    v.mode = Mode::View;
    v.optn = false;
    v.shell.fkeys.set(barFor(s));
    ctx.markDirty();
}
void axtransKey(Context& ctx, V& v, const KeyEvent& ev) {
    pplot::State& s = st(ctx);
    const int n = static_cast<int>(s.points.size());
    if (v.mode == Mode::Cutout) {
        if (ev.is(Key::Left) || ev.is(Key::Right)) { s.ax.cutout = static_cast<std::uint16_t>(pplot::clampCutout(s.ax.cutout + (ev.is(Key::Left) ? -pplot::CutoutStep : pplot::CutoutStep))); return; }
        if (ev.is(Key::Exe)) { v.mode = Mode::View; markChanged(ctx); return; }
        if (ev.is(Key::Exit) || ev.is(Key::AC)) { s.ax.cutout = static_cast<std::uint16_t>(v.cutoutStart); v.mode = Mode::View; }
        return;
    }
    if (v.mode == Mode::PLink) {
        if (n > 0 && (ev.is(Key::Left) || ev.is(Key::Right))) { v.plink = (v.plink + (ev.is(Key::Left) ? n - 1 : 1)) % n; v.blinkStart = ctx.now(); return; }
        if (ev.is(Key::Exit) || ev.is(Key::AC) || n == 0) v.mode = Mode::View;
        return;
    }
    if (ctx.shift() && ev.is(Key::F6)) { cycle(ctx, v); return; }
    if (ev.is(Key::Setup)) { openSetup(ctx, v); return; }
    if (ctx.shift() && ev.is(Key::F3)) {
        // V-Window del lato destro (Axtrans Wind Manual, Q17)
        if (!s.set.axtransManual) throw MathError("Argument ERROR: con Axtrans Wind Auto l'asse segue la V-Window (SET UP)");
        const pplot::RightWindow w = pplot::rightWindow(s, ctx.ws.view);
        v.form.fields = {numberField(s.ax.plane == pplot::Plane::TY ? "Ymin" : "Xmin", formNumber(w.vmin)),
                         numberField(s.ax.plane == pplot::Plane::TY ? "Ymax" : "Xmax", formNumber(w.vmax)),
                         numberField(s.ax.plane == pplot::Plane::TY ? "Yscale" : "Xscale", formNumber(w.vscl))};
        v.form.selected = 0;
        v.screen = Screen::RightWin;
        return;
    }
    if (v.optn) {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        if (a >= 100 && a < 100 + static_cast<int>(stats::Reg::Count)) { v.optn = false; v.shell.fkeys.set(barFor(s)); startRegression(ctx, v, a, true); return; }
        switch (a) {
        case ActSwitch:
            // (1) compressa -> (2) ritaglio -> (3) proporzionale -> (1) (15-16)
            s.ax.layout = static_cast<pplot::Layout>((static_cast<int>(s.ax.layout) + 1) % 3);
            v.shell.fkeys.set(barFor(s));
            markChanged(ctx);
            return;
        case ActCutout:
            if (s.ax.layout != pplot::Layout::Cutout) return;
            v.mode = Mode::Cutout; v.cutoutStart = s.ax.cutout; v.optn = false;
            return;
        case ActBackList: openList(ctx, v); return;
        case ActPLink: v.mode = Mode::PLink; v.plink = 0; v.blinkStart = ctx.now(); v.optn = false; return;
        default: break;
        }
        if (ev.is(Key::Exit)) { if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else v.optn = false; return; }
        if (ev.is(Key::Optn)) { v.optn = false; return; }
        return;
    }
    if (ev.is(Key::Optn)) { v.optn = true; v.shell.fkeys.set(barFor(s)); return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) { openList(ctx, v); return; }   // 15-16 passo 3
}
void drawAxtrans(Context& ctx, V& v, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "PICTURE PLOT");
    const pplot::State& s = st(ctx);
    if (v.mode == Mode::Cutout) {
        drawLeft(ctx, v, c, true);
    } else {
        drawLeft(ctx, v, c, false);
        c.vLine(pplot::LeftColumns, T, Rows, kSeparator);
        c.vLine(pplot::LeftColumns + 1 - 1, T, Rows, kSeparator);
        drawRight(ctx, v, c);
        if (v.mode == Mode::PLink && v.plink < static_cast<int>(s.points.size())) {
            // P-LINK (15-17): lo stesso punto lampeggia a sinistra e a destra
            const bool on = ((ctx.now() - v.blinkStart) / 250) % 2 == 0;
            const std::size_t k = static_cast<std::size_t>(v.plink);
            const pplot::Transform tr = pplot::leftTransform(s.ax.layout, s.ax.cutout);
            double lx, ly;
            leftScreen(ctx.ws.view, tr, s.points[k].x, s.points[k].y, lx, ly);
            const graph::Viewport rv = rightViewport(ctx);
            double t, val;
            pplot::rightPoint(s, k, t, val);
            const std::uint16_t ring = on ? rgb888To565(240, 170, 0) : 0xFFFF;
            c.setClip({0, T, pplot::LeftColumns, Rows});
            c.circle(static_cast<int>(std::lround(lx)), static_cast<int>(std::lround(ly)), 9, ring, false);
            c.circle(static_cast<int>(std::lround(lx)), static_cast<int>(std::lround(ly)), 10, ring, false);
            c.setClip({pplot::RightLeft, T, pplot::RightColumns, Rows});
            c.circle(static_cast<int>(std::lround(rv.screenX(t))), static_cast<int>(std::lround(rv.screenY(val))), 9, ring, false);
            c.circle(static_cast<int>(std::lround(rv.screenX(t))), static_cast<int>(std::lround(rv.screenY(val))), 10, ring, false);
            c.resetClip();
        }
    }
    if (v.mode == Mode::Cutout) drawHeaderLine(c, "Cutout: \xE2\x97\x80 \xE2\x96\xB6  [EXE]:OK [EXIT]:Cancel", "");
    else if (v.mode == Mode::PLink) drawHeaderLine(c, "P-LINK " + std::to_string(v.plink + 1) + "/" + std::to_string(s.points.size()) + "  \xE2\x97\x80 \xE2\x96\xB6  [EXIT]", "");
    if (v.optn) v.shell.fkeys.draw(c, false);
    else { const char* none[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}; ui::softKeys(c, none); }
}

// ---------------------------------------------------------------- REG con StatisticsApp (Q2)
void Source::refreshCalc(bool) {
    std::vector<double> xs, ys;
    pplot::regressionData(ctx_.ws.pictplot, right_, xs, ys);
    for (auto& l : lists_) l.clear();
    lists_[TwoX] = xs; lists_[TwoY] = ys;
    lists_[OneX] = std::move(xs);
}
std::string Source::range(int index) const {
    const bool ty = ctx_.ws.pictplot.ax.plane == pplot::Plane::TY;
    switch (index) {
    case TwoX: case OneX: return right_ ? "T" : "X";
    case TwoY: return right_ ? (ty ? "Y" : "X") : "Y";
    default: return {};
    }
}
bool Source::drawFit(Context& ctx, const stats::Fit& fit) {
    pplot::State& s = ctx.ws.pictplot;
    (right_ ? s.regT : s.regXY) = pplot::Drawn::of(fit);
    s.modified = true;
    ctx.markDirty();
    drawn_ = true;
    return true;
}
void startRegression(Context& ctx, V& v, int action, bool right) {
    const pplot::State& s = st(ctx);
    if (s.points.empty()) throw MathError("Dimension ERROR: nessun punto");
    v.source = std::make_unique<Source>(ctx, right);
    v.statRight = right;
    v.statReturn = v.screen;
    v.optn = false;
    v.stat.host(ctx, v.source.get());
    v.screen = Screen::Stat;
    try { v.stat.hostAction(ctx, action); } catch (...) { closeStatIfIdle(ctx, v); throw; }
    closeStatIfIdle(ctx, v);
}
void closeStatIfIdle(Context& ctx, V& v) {
    if (v.screen != Screen::Stat || !v.stat.hostIdle()) return;
    const bool drawn = v.source && v.source->drawn();
    v.stat.leave(ctx);
    v.source.reset();
    // DRAW: la regressione sopra i punti (sinistra) o sul lato destro di AXTRANS (15-11, 15-16)
    if (drawn) { if (v.statRight) openAxtrans(ctx, v, st(ctx).ax.plane); else showMain(ctx, v); return; }
    switch (v.statReturn) {
    case Screen::List: openList(ctx, v); return;
    case Screen::Axtrans: openAxtrans(ctx, v, st(ctx).ax.plane); return;
    default: showMain(ctx, v); return;
    }
}
void statKey(Context& ctx, V& v, const KeyEvent& ev) {
    try { v.stat.key(ctx, ev); } catch (...) { closeStatIfIdle(ctx, v); throw; }
    closeStatIfIdle(ctx, v);
}
} // namespace ppui
} // namespace fx::app
