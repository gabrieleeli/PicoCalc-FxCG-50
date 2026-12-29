// Distribution (v1.32.0, solo Pimoroni Pico Plus 2 W): disegno delle schermate del
// capitolo 18 e della tabella dei valori. Icone, retino e barre disegnati da noi;
// griglia, assi e curva con il modulo comune di Graph (graph_view).
#include "distribution_ui.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cmath>

namespace fx::app {
using namespace ui::theme;
using lang::tr;
using lang::trm;
namespace distui {
namespace {
constexpr int kHeaderH = dmode::kHeaderRows;           // formula e parametri sopra il grafico
// Campana in miniatura con la parte del Tail: 24 x 11 punti (tasti F1-F4 e riga Tail).
void tailIcon(gfx::Canvas& c, int x, int y, Region r, std::uint16_t ink, std::uint16_t fill) {
    int py = 0;
    for (int i = 0; i < 24; ++i) {
        const double t = (i - 11.5) / 4.6;
        const int h = static_cast<int>(std::lround(9 * std::exp(-0.5 * t * t)));
        const bool in = r == Region::Left ? i <= 14 : r == Region::Right ? i >= 9 : r == Region::Central ? i >= 8 && i <= 15 : i == 11 || i == 12;
        if (in && h > 0) c.vLine(x + i, y + 10 - h, h, fill);
        const int yy = y + 10 - h;
        if (i) c.line(x + i - 1, py, x + i, yy, ink);
        py = yy;
    }
    c.hLine(x, y + 10, 24, ink);
}
// Icona di una distribuzione nella schermata di scelta: barre o curva, 46 x 24.
void familyIcon(gfx::Canvas& c, int x, int y, Family f, std::uint16_t color) {
    c.rect(x, y, 46, 24, Bg, true);
    c.rect(x, y, 46, 24, color, false);
    const int base = y + 21;
    auto shape = [f](double t) {                                             // t in [0, 1], altezza in [0, 1]
        switch (f) {
        case Family::Geometric: return std::exp(-3.2 * t);
        case Family::Chi: { const double u = 8 * t; return u * std::exp(1 - u); }
        case Family::F: { const double u = 14 * t; return std::sqrt(u) * std::exp(0.5 - u / 2); }
        case Family::Poisson: { const double u = (t - 0.4) / 0.17; return std::exp(-0.5 * u * u); }
        case Family::Hypergeometric: { const double u = (t - 0.55) / 0.15; return std::exp(-0.5 * u * u); }
        case Family::T: { const double u = (t - 0.5) / 0.13; return 1 / (1 + 0.5 * u * u); }
        default: { const double u = (t - 0.5) / 0.17; return std::exp(-0.5 * u * u); }
        }
    };
    if (!dist::continuous(f)) {
        for (int i = 0; i < 13; ++i) { const int h = std::max(1, static_cast<int>(std::lround(17 * shape(i / 12.0)))); c.vLine(x + 5 + i * 3, base - h, h, color); }
    } else {
        int py = 0;
        for (int i = 0; i < 40; ++i) {
            const int h = static_cast<int>(std::lround(17 * shape(i / 39.0)));
            for (int k = 1; k < h; ++k) if ((i + k) % 2 == 0) c.pixel(x + 3 + i, base - k, color);
            if (i) c.line(x + 2 + i, py, x + 3 + i, base - h, color);
            py = base - h;
        }
    }
    c.hLine(x + 3, base, 40, color);
}
void title(gfx::Canvas& c, const std::string& text, std::uint16_t color) { ui::text(c, 6, ui::ContentTop + 3, text.c_str(), color); }

void drawSelect(Context& ctx, gfx::Canvas& c) {
    title(c, "Select Distribution", Select);
    constexpr int RowH = 32;
    for (std::size_t i = 0; i < dmode::kFamilies; ++i) {
        const Family f = dmode::familyAt(i);
        const int y = ui::ContentTop + 22 + static_cast<int>(i) * RowH;
        const bool on = i == st(ctx).row;
        const std::uint16_t color = colorOf(ctx, f);
        if (on) c.rect(0, y, ui::ScreenW, RowH, color, true);
        // Testo leggibile anche sui colori chiari (Yellow, Cyan, Green).
        const std::uint8_t k = st(ctx).set(f).color;
        const std::uint16_t onInk = k == 6 || k == 5 || k == 2 ? Ink : SelectInk;
        ui::text(c, 10, y + 8, dist::familyName(f), on ? onInk : color == graphview::lineColor(6) ? Ink : color);
        familyIcon(c, ui::ScreenW - 58, y + 4, f, color);
    }
}
void drawInput(Context& ctx, V& v, gfx::Canvas& c) {
    const Family f = family(ctx);
    const dmode::Set& s = set(ctx);
    title(c, dist::familyName(f), colorOf(ctx, f));
    const std::vector<std::string> lines = inputLines(ctx, v);
    constexpr int RowH = 22;
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        const int y = ui::ContentTop + 24 + i * RowH;
        const bool on = i == v.row;
        if (on) c.rect(0, y, ui::ScreenW, RowH, v.editing ? SelectSoft : Ink, true);
        const std::uint16_t ink = on && !v.editing ? 0xFFFF : Ink;
        const auto split = lines[static_cast<std::size_t>(i)].find('\t');
        ui::text(c, 8, y + 3, lines[static_cast<std::size_t>(i)].substr(0, split).c_str(), ink);
        if (split == std::string::npos) continue;
        ui::text(c, 92, y + 3, ":", ink);
        if (on && v.editing) { v.editor.draw(c, 104, y + 3, ui::ScreenW - 112, Ink, true); continue; }
        int x = 104;
        if (i == 0) { tailIcon(c, x, y + 5, s.region, ink, on && !v.editing ? 0xFFFF : colorOf(ctx, f)); x += 30; }
        ui::textFit(c, x, y + 3, lines[static_cast<std::size_t>(i)].substr(split + 1), ui::ScreenW - x - 6, ink);
    }
}
void drawDetail(Context& ctx, gfx::Canvas& c) {
    const Family f = family(ctx);
    title(c, dist::familyName(f), colorOf(ctx, f));
    int y = ui::ContentTop + 28;
    for (const char* l : dmode::details(f, set(ctx).region)) {
        std::string part[4];
        const std::size_t n = ui::wrapText(tr(l), 38, part, 4);
        for (std::size_t i = 0; i < n; ++i, y += 18) ui::text(c, 8, y, part[i].c_str(), Ink);
        y += 8;
    }
    ui::textCenter(c, ui::ScreenW / 2, ui::ContentBottom - 16, "Press:[EXIT]", Muted, font::Face::Small);
}
void drawWindow(const V& v, gfx::Canvas& c) {
    title(c, "View Window", Select);
    const ViewWindow& w = v.pic.window;
    const std::pair<const char*, double> rows[] = {{"Xmin", w.xmin}, {" max", w.xmax}, {" scale", w.xscl}, {"Ymin", w.ymin}, {" max", w.ymax}, {" scale", w.yscl}};
    int y = ui::ContentTop + 26;
    for (const auto& r : rows) { ui::text(c, 8, y, r.first, Ink); ui::text(c, 92, y, (":" + formNumber(r.second)).c_str(), Ink); y += 22; }
    ui::text(c, 8, ui::ContentBottom - 16, tr("Sola lettura: finestra automatica o dello sfondo"), Muted, font::Face::Small);
}

// ---------------------------------------------------------------- grafico
void drawBack(Context& ctx, const V& v, gfx::Canvas& c) {
    const dmode::State& s = st(ctx);
    v.pictures.drawBackground(c, pane(), ctx.ws.graph.settings.fade);
    GraphSettings g;
    g.grid = s.grid; g.axes = s.axes; g.label = s.label;
    graphview::drawFrame(c, graphview::viewport(v.pic.window, graphview::Pane::Full), g);
}
void drawPlot(Context& ctx, const V& v, gfx::Canvas& c) {
    const dmode::Picture& p = v.pic;
    const graph::Viewport vp = graphview::viewport(p.window, graphview::Pane::Full);
    const gfx::Rect a = pane();
    const std::uint16_t color = colorOf(ctx, p.family);
    const int bottom = a.y + a.h - 1;
    const auto rowOf = [&](double y) { return static_cast<int>(std::lround(std::clamp(vp.screenY(y), a.y - 4.0, bottom + 4.0))); };
    const int axis = std::clamp(rowOf(0), a.y, bottom);
    v.pictures.drawOverlay(c, a);
    if (!p.bars.empty()) {
        // Barre: piene nel colore dentro l'intervallo, tratteggiate fuori (18-2, 18-9).
        const double gap = p.bars.size() > 1 ? std::abs(vp.screenX(p.bars[1].x) - vp.screenX(p.bars[0].x)) : 40;
        const int w = gap >= 9 ? 3 : gap >= 5 ? 2 : 1;
        for (int pass = 0; pass < 2; ++pass)
            for (const dmode::Bar& b : p.bars) {
                if (b.in != (pass == 1)) continue;
                const int x = static_cast<int>(std::lround(vp.screenX(b.x))) - w / 2, y = rowOf(b.p);
                if (b.in) c.rect(x, y, w, axis - y + 1, color, true);
                else for (int k = y; k <= axis; ++k) for (int i = 0; i < w; ++i) if ((k + i) % 2 == 0) c.pixel(x + i, k, Ink);
            }
        return;
    }
    const int n = static_cast<int>(p.curve.size());
    // Area: retino nel colore, poi la curva (due punti di spessore).
    for (int i = 0; i < n; ++i) {
        const double x = vp.xAt(i), y = p.curve[static_cast<std::size_t>(i)];
        if (!(x >= p.lo && x <= p.hi) || !(y > 0)) continue;
        for (int k = std::max(a.y, rowOf(y)); k < axis; ++k) if ((k + i) % 2 == 0) c.pixel(a.x + i, k, color);
    }
    int py = 0;
    bool have = false;
    for (int i = 0; i < n; ++i) {
        const double y = p.curve[static_cast<std::size_t>(i)];
        if (!std::isfinite(y)) { have = false; continue; }
        const int row = rowOf(y);
        if (have) { c.line(a.x + i - 1, py, a.x + i, row, color); c.line(a.x + i - 1, py - 1, a.x + i, row - 1, color); }
        py = row;
        have = true;
    }
}
// Limiti di LIMIT: triangolo e linea sul valore evidenziato (EX-04).
void drawLimit(Context& ctx, const V& v, gfx::Canvas& c) {
    const graph::Viewport vp = graphview::viewport(v.pic.window, graphview::Pane::Full);
    const gfx::Rect a = pane();
    const double x = slotValue(v.pic.set, v.pic.p, v.focus);
    const double sx = std::clamp(vp.screenX(std::clamp(x, -1e98, 1e98)), double(a.x + 4), double(a.x + a.w - 5));
    const int X = static_cast<int>(std::lround(sx)), axis = static_cast<int>(std::lround(std::clamp(vp.screenY(0), double(a.y), double(a.y + a.h - 12))));
    for (int y = a.y + kHeaderH + 2; y < axis; y += 4) c.vLine(X, y, 2, Error);
    for (int k = 0; k < 6; ++k) c.hLine(X - k, axis + 2 + k, 2 * k + 1, Error);
    (void)ctx;
}
// Un campo della formula: sei caratteri allineati a destra, evidenziato in negativo.
int field(gfx::Canvas& c, int x, int y, const std::string& text, int width, bool on) {
    if (on) c.rect(x, y - 1, width, 17, Ink, true);
    ui::textRight(c, x + width - 1, y, text.c_str(), on ? 0xFFFF : Ink);
    return x + width;
}
void drawFormula(Context& ctx, const V& v, gfx::Canvas& c) {
    const gfx::Rect a = pane();
    const dmode::Set& s = v.pic.set;
    c.rect(a.x, a.y, a.w, kHeaderH, Bg, true);
    const int w = font::measure(font::Face::Medium, "-0.0000").width;
    const int y = a.y + 2;
    int x = 4;
    const auto put = [&](const char* t) { x += ui::text(c, x, y, t, Ink); };
    const auto value = [&](double d, int id) { x = field(c, x, y, dmode::fieldText(d), w, v.focus == id && !v.box); };
    if (s.region == Region::Central) {
        put("P("); value(s.lower, 0); put("\xE2\x89\xA4X\xE2\x89\xA4"); value(s.upper, 1); put(")="); value(v.pic.p, 2);
    } else {
        put(s.region == Region::Left ? "P(X\xE2\x89\xA4" : s.region == Region::Right ? "P(X\xE2\x89\xA5" : "P(X=");
        value(s.x, 0); put(")="); value(v.pic.p, 1);
    }
    // Parametri sotto la formula; con ↓ si evidenziano (EX-03).
    x = 4;
    for (std::size_t k = 0; k < dmode::parCount(v.pic.family); ++k) {
        const std::string t = std::string(dmode::parLabel(v.pic.family, k)) + "=";
        const std::string n = formNumber(s.par[k]);
        const int lw = font::measure(font::Face::Medium, t.c_str()).width, nw = font::measure(font::Face::Medium, n.c_str()).width;
        ui::text(c, x, y + 17, t.c_str(), Ink);
        const bool on = v.focus == kPar + static_cast<int>(k) && !v.box;
        if (on) c.rect(x + lw, y + 16, nw + 2, 16, Ink, true);
        ui::text(c, x + lw + 1, y + 17, n.c_str(), on ? 0xFFFF : Ink);
        x += std::max(lw + nw + 14, 104);
    }
    (void)ctx;
}
void drawBox(const V& v, gfx::Canvas& c) {
    const gfx::Rect r{30, 96, ui::ScreenW - 60, v.boxView ? 34 : 54};
    ui::panel(c, r, Bg, Select);
    c.rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, Select, false);
    int y = r.y + 9;
    if (!v.boxView) { ui::text(c, r.x + 10, y, "Enter Value", Ink); y += 20; }
    v.boxEditor.draw(c, r.x + 10, y, r.w - 20, Ink, !v.boxView);
}
void drawGraph(Context& ctx, V& v, gfx::Canvas& c) {
    const gfx::Rect a = pane();
    c.setClip(a);
    const auto layer = [&](gfx::Canvas& canvas, GraphPictures::Layer l) { if (l == GraphPictures::Back) drawBack(ctx, v, canvas); else drawPlot(ctx, v, canvas); };
    (void)v.pictures.capture(c, a, v.pic.window, layer);
    c.rect(a.x, a.y, a.w, a.h, Bg, true);
    layer(c, GraphPictures::Back);
    layer(c, GraphPictures::Graph);
    {   // assi e numeri di nuovo sopra il retino, che altrimenti li copre
        GraphSettings g;
        g.grid = GridMode::Off; g.axes = st(ctx).axes; g.label = false;
        graphview::drawFrame(c, graphview::viewport(v.pic.window, graphview::Pane::Full), g);
    }
    if (v.limit) drawLimit(ctx, v, c);
    drawFormula(ctx, v, c);
    c.resetClip();
    if (v.box) drawBox(v, c);
}

// ---------------------------------------------------------------- tabella (EX-05)
void drawTable(Context& ctx, V& v, gfx::Canvas& c) {
    const Family f = family(ctx);
    const std::vector<dmode::Row>& rows = v.table ? v.table->rows() : v.rows;
    title(c, std::string(dist::familyName(f)) + "  " + parameterText(v.pic.set, f), colorOf(ctx, f));
    const char* const heads[4] = {"x", dist::continuous(f) ? "f(x)" : "P(X=x)", "P(X\xE2\x89\xA4x)", "P(X\xE2\x89\xA5x)"};
    const int top = ui::ContentTop + 22, rowH = 18, visible = 12, n = static_cast<int>(rows.size());
    constexpr int ColW = 78;
    c.rect(0, top, ui::ScreenW, 16, SelectSoft, true);
    for (int k = 0; k < 4; ++k) ui::textRight(c, (k + 1) * ColW, top + 1, heads[k], Ink, font::Face::Small);
    if (v.tableRow < v.tableFirst) v.tableFirst = v.tableRow;
    if (v.tableRow >= v.tableFirst + visible) v.tableFirst = v.tableRow - visible + 1;
    for (int i = 0; i < visible && v.tableFirst + i < n; ++i) {
        const dmode::Row& r = rows[static_cast<std::size_t>(v.tableFirst + i)];
        const double cell[4] = {r.x, r.point, r.lower, r.upper};
        const int y = top + 18 + i * rowH;
        for (int k = 0; k < 4; ++k) {
            const bool on = v.tableFirst + i == v.tableRow && k == v.tableCol;
            if (on) c.rect(k * ColW + 4, y, ColW, rowH, Select, true);
            ui::textRight(c, (k + 1) * ColW, y + 1, dmode::fieldText(cell[k]).c_str(), on ? SelectInk : Ink);
        }
    }
    ui::scrollBar(c, ui::ScreenW - 4, top + 18, visible * rowH, n, visible, v.tableFirst);
    if (v.table) { ui::text(c, 6, ui::ContentBottom - 18, (std::to_string(v.runner.percent()) + " %").c_str(), Muted); }
    if (n > 0 && v.tableRow < n) {                                           // valore intero della cella
        const dmode::Row& r = rows[static_cast<std::size_t>(v.tableRow)];
        const double cell[4] = {r.x, r.point, r.lower, r.upper};
        ui::textRight(c, ui::ScreenW - 8, ui::ContentBottom - 18, formNumber(cell[v.tableCol]).c_str(), Ink);
    }
}
void tailKeys(Context& ctx, const V& v, gfx::Canvas& c) {
    // Icone di Tail nei tasti (18-2, 18-8), al posto del testo.
    if (v.shell.menu.open || v.pictures.active()) return;
    const bool input = v.page == Page::Input && v.row == 0 && !ctx.shift();
    const bool optn = v.page == Page::Graph && v.optn && v.shell.fkeys.page() == 0 && !ctx.shift();
    if (!input && !optn) return;
    const Family f = family(ctx);
    const Region now = input ? set(ctx).region : v.pic.set.region;
    for (int r = 0; r < 4; ++r) {
        if (!dmode::regionAllowed(f, static_cast<Region>(r))) continue;
        const int slot = r + (optn ? 1 : 0), x0 = slot * ui::ScreenW / 6, w = (slot + 1) * ui::ScreenW / 6 - x0 - 2;
        const int y = ui::ScreenH - ui::SoftKeyH;
        const bool on = static_cast<int>(now) == r;
        c.roundedRect(x0 + 1, y + 1, w, ui::SoftKeyH - 2, 3, on ? Select : KeyBg, true);
        tailIcon(c, x0 + 1 + (w - 24) / 2, y + 4, static_cast<Region>(r), KeyInk, gfx::rgb888To565(120, 190, 255));
    }
}
} // namespace

std::string formulaText(const dmode::Set& s, double p) {
    const auto t = [](double v) { return dmode::fieldText(v); };
    switch (s.region) {
    case Region::Left: return "P(X\xE2\x89\xA4" + t(s.x) + ")=" + t(p);
    case Region::Right: return "P(X\xE2\x89\xA5" + t(s.x) + ")=" + t(p);
    case Region::Point: return "P(X=" + t(s.x) + ")=" + t(p);
    default: return "P(" + t(s.lower) + "\xE2\x89\xA4X\xE2\x89\xA4" + t(s.upper) + ")=" + t(p);
    }
}
std::string parameterText(const dmode::Set& s, Family f) {
    std::string out;
    for (std::size_t k = 0; k < dmode::parCount(f); ++k) out += (k ? " " : "") + std::string(dmode::parLabel(f, k)) + "=" + formNumber(s.par[k]);
    return out;
}
// Righe della schermata dei parametri: "etichetta\tvalore", Execute senza valore.
std::vector<std::string> inputLines(Context& ctx, const V&) {
    const Family f = family(ctx);
    const dmode::Set& s = set(ctx);
    std::vector<std::string> out = {std::string("Tail\t") + dmode::regionText(s.region)};
    if (s.region == Region::Central) { out.push_back("Lower\t" + formNumber(s.lower)); out.push_back("Upper\t" + formNumber(s.upper)); }
    else out.push_back("x\t" + formNumber(s.x));
    for (std::size_t k = 0; k < dmode::parCount(f); ++k) out.push_back(std::string(dmode::parLabel(f, k)) + "\t" + formNumber(s.par[k]));
    out.push_back("Execute");
    return out;
}
// L'indicazione della guida, senza «Value»: accanto alle icone non ci sta.
const char* statusTitle(const V& v) { return v.page == Page::Graph ? "[OPTN][F1]:Edit/View" : "DISTRIBUTION"; }
void drawPage(Context& ctx, V& v, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, statusTitle(v));
    switch (v.page) {
    case Page::Select: drawSelect(ctx, c); break;
    case Page::Input: drawInput(ctx, v, c); break;
    case Page::Detail: drawDetail(ctx, c); break;
    case Page::Graph: drawGraph(ctx, v, c); break;
    case Page::Window: drawWindow(v, c); break;
    case Page::Setup: drawModeHeader(c, "SET UP (Distribution)"); v.form.draw(c, ui::ContentTop + 20, ui::ContentBottom); break;
    case Page::Table: drawTable(ctx, v, c); break;
    case Page::TableSet: drawModeHeader(c, "SET  Table"); v.form.draw(c, ui::ContentTop + 20, ui::ContentBottom); break;
    case Page::Running: {
        drawModeHeader(c, trm("Calcolo in corso"));
        const int pct = v.runner.percent();
        ui::textCenter(c, ui::ScreenW / 2, 118, (pct >= 0 ? std::to_string(pct) + " %" : std::string("...")).c_str(), Ink);
        ui::textCenter(c, ui::ScreenW / 2, 148, "AC: Break", Muted, font::Face::Small);
        break;
    }
    default: drawFunctions(ctx, v, c); break;
    }
    v.shell.fkeys.draw(c, ctx.shift());
    tailKeys(ctx, v, c);
    v.pictures.draw(ctx, c, pane());
    v.shell.drawModals(c);
    if (v.warning.differs) drawInverseWarning(c, v.warning, ctx.ws.settings.display);
}
} // namespace distui
} // namespace fx::app
