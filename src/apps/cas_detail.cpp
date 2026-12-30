// CAS (v1.34.0): le voci di STUDY e i passaggi di STEPS a tutto schermo, e il grafico dello
// studio, disegnato dal motore di Graph con una V-Window sua (quella di Graph non si tocca).
#include "cas_ui.hpp"
#include "cas_help.hpp"
#include "graph_engine.hpp"
#include "graph_view.hpp"
#include "ui_kit.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
namespace casui {
using Link = cas::Detail::Link;

struct PlotView {
    cas::Plot plot;
    std::array<GraphFunction, MaxGraphFunctions> functions{};   // solo quelle dello studio, non le righe Y dell'utente
    graph::GraphEngine engine;
    std::vector<graph::Curve> curves;
    ViewWindow window;
    std::size_t next{0};                           // curva da campionare
    int mark{-1};                                  // punto scelto
};

namespace {
math::Palette palette(std::uint16_t ink) {
    math::Palette p;
    p.ink = ink; p.cursor = Cursor; p.placeholder = Placeholder;
    for (int i = 0; i < 5; ++i) p.paren[i] = ink;
    p.selection = Highlight; p.error = ErrorHighlight;
    return p;
}
constexpr int Top = ui::ContentTop + 17, Bottom = ui::ContentBottom - 2, Left = 8, Right = 312;

const char* linkSign(Link l) {
    switch (l) {
    case Link::Equal: return "=";
    case Link::Equivalent: return "\xE2\x87\x94";
    case Link::Implies: return "\xE2\x87\x92";
    default: return "";
    }
}
Block blockOf(const cas::Detail& d) {
    Block b;
    b.link = d.link;
    const auto wrap = [&](const std::string& s, std::vector<std::string>& out, std::size_t most) {
        std::string part[6];
        const std::size_t n = ui::wrapText(s, 50, part, std::min<std::size_t>(most, 6));
        for (std::size_t i = 0; i < n; ++i) out.push_back(part[i]);
    };
    wrap(d.title, b.title, 3);
    if (!d.note.empty()) wrap(d.note, b.note, 4);
    if (!d.text.empty()) {
        try {
            b.body = cas::tree(cas::parseShown(d.text));
            if (!d.also.empty()) {
                b.body->children.push_back(ast::make(ast::Kind::Token, "  \xE2\x87\x94  "));
                const ast::NodePtr also = cas::tree(cas::parseShown(d.also));
                for (const auto& c : also->children) b.body->children.push_back(c);
            }
        } catch (const std::exception&) { b.note.push_back(d.text.substr(0, 50)); }
    }
    if (b.body) b.size = math::measure(*b.body);
    b.height = 4 + static_cast<int>(b.title.size()) * 13 + (b.body ? b.size.height + 5 : 0) + static_cast<int>(b.note.size()) * 13 + 3;
    return b;
}
} // namespace

bool openDetail(Context& ctx, V& v, int row) {
    if (row < 0 || row >= static_cast<int>(ctx.ws.cas.history.size())) return false;
    const cas::Result& r = ctx.ws.cas.history[static_cast<std::size_t>(row)].result;
    if (r.details.empty()) return false;
    std::vector<Block> blocks;
    for (const cas::Detail& d : r.details) blocks.push_back(blockOf(d));
    v.blocks = std::move(blocks);
    v.detailRow = row;
    v.focus = 0;
    v.scrollX = v.scrollY = 0;
    v.page = Page::Detail;
    return true;
}
const cas::Result* detailResult(const Context& ctx, const V& v) {
    return v.detailRow >= 0 && v.detailRow < static_cast<int>(ctx.ws.cas.history.size()) ? &ctx.ws.cas.history[static_cast<std::size_t>(v.detailRow)].result : nullptr;
}

// ↑ ↓ scelgono una voce (e la portano in vista), ◀ ▶ scorrono quella larga.
bool detailKey(V& v, const KeyEvent& ev) {
    const int n = static_cast<int>(v.blocks.size());
    const int wide = n ? std::max(0, v.blocks[static_cast<std::size_t>(v.focus)].size.width - (Right - Left - 16)) : 0;
    const auto go = [&](int k) { v.focus = std::clamp(k, 0, n - 1); v.scrollX = 0; };
    switch (ev.key) {
    case Key::Up: go(v.focus - 1); return true;
    case Key::Down: go(v.focus + 1); return true;
    case Key::Left: v.scrollX = std::max(0, v.scrollX - 64); return true;
    case Key::Right: v.scrollX = std::min(wide, v.scrollX + 64); return true;
    case Key::Home: go(0); return true;
    case Key::End: go(n - 1); return true;
    default: return false;
    }
}

void drawDetail(Context& ctx, V& v, gfx::Canvas& c) {
    const cas::Result* r = detailResult(ctx, v);
    char head[64];
    const bool study = r && !r->details.empty() && r->details[0].link == Link::Item;
    std::snprintf(head, sizeof head, "%s  %d/%d", study ? r->details[0].title == "Funzione" ? "Studio di funzione" : r->details[0].title.compare(0, 3, "Se ") == 0 ? "Casi" : "Risultati" : "Passaggi", v.focus + 1, static_cast<int>(v.blocks.size()));
    drawModeHeader(c, head);
    // la voce scelta resta in vista
    int total = 0, before = 0;
    for (std::size_t i = 0; i < v.blocks.size(); ++i) { if (static_cast<int>(i) < v.focus) before += v.blocks[i].height; total += v.blocks[i].height; }
    const int room = Bottom - Top, h = v.blocks.empty() ? 0 : v.blocks[static_cast<std::size_t>(v.focus)].height;
    if (before < v.scrollY) v.scrollY = before;
    if (before + h > v.scrollY + room) v.scrollY = std::min(before, before + h - room);
    v.scrollY = std::clamp(v.scrollY, 0, std::max(0, total - room));
    int y = Top - v.scrollY;
    for (std::size_t i = 0; i < v.blocks.size(); ++i) {
        const Block& b = v.blocks[i];
        const int top = y;
        y += b.height;
        if (y <= Top || top >= Bottom) continue;
        const bool on = static_cast<int>(i) == v.focus;
        c.setClip({0, Top, ui::ScreenW, room});
        if (on) c.rect(0, top, ui::ScreenW - 5, b.height - 1, SelectSoft, true);
        int at = top + 3;
        const std::uint16_t color = b.link == Link::Missing ? Error : Accent;
        for (const auto& s : b.title) { ui::text(c, Left, at, s.c_str(), color, font::Face::Small); at += 13; }
        if (b.body) {
            const int indent = *linkSign(b.link) ? 16 : 8, x = Left + indent, width = Right - x;
            if (indent == 16) ui::text(c, Left, at + b.size.baseline - 9, linkSign(b.link), Muted, font::Face::Small);
            const int shift = on ? v.scrollX : 0;
            const int clipTop = std::max(at, Top), clipBottom = std::min(at + b.size.height + 3, Bottom);
            if (clipBottom > clipTop) {
                c.setClip({x, clipTop, width, clipBottom - clipTop});
                math::draw(c, math::layout(*b.body, x - shift, at + 1 + b.size.baseline, b.size.width + 4000, b.size.height + 400), palette(Ink));
                c.setClip({0, Top, ui::ScreenW, room});
                if (b.size.width - shift > width) ui::text(c, Right - 2, at + b.size.baseline - 8, "\xE2\x96\xB6", Accent, font::Face::Small);
            }
            at += b.size.height + 5;
        }
        for (const auto& s : b.note) { ui::text(c, Left + 8, at, s.c_str(), b.link == Link::Missing ? Error : Muted, font::Face::Small); at += 13; }
        c.hLine(Left, top + b.height - 1, Right - Left, Grid);
        c.resetClip();
    }
    if (total > room) ui::scrollBar(c, ui::ScreenW - 3, Top, room, total, room, v.scrollY);
}

// ---------------------------------------------------------------- CATALOG
// In alto l'elenco dei comandi, in basso l'aiuto di quello scelto con il suo esempio.
bool catalogKey(V& v, const KeyEvent& ev) {
    std::size_t n = 0;
    const cas::HelpItem* list = cas::helpItems(n);
    const int last = static_cast<int>(n) - 1;
    switch (ev.key) {
    case Key::Up: v.catalog = v.catalog > 0 ? v.catalog - 1 : last; return true;
    case Key::Down: v.catalog = v.catalog < last ? v.catalog + 1 : 0; return true;
    case Key::Left: v.catalog = std::max(0, v.catalog - 8); return true;
    case Key::Right: v.catalog = std::min(last, v.catalog + 8); return true;
    case Key::Home: v.catalog = 0; return true;
    case Key::End: v.catalog = last; return true;
    case Key::Char:                                    // una lettera: il primo comando che comincia cosi' (o il seguente)
        for (int k = 1; k <= last + 1; ++k) {
            const int i = (v.catalog + k) % (last + 1);
            if (list[i].name[0] == ev.ch) { v.catalog = i; return true; }
        }
        return true;
    default: return false;
    }
}
void drawCatalog(V& v, gfx::Canvas& c) {
    drawModeHeader(c, "CATALOG del CAS");
    std::size_t n = 0;
    const cas::HelpItem* list = cas::helpItems(n);
    constexpr int Rows = 8, RowH = 16;
    const int first = std::clamp(v.catalog - Rows / 2, 0, std::max(0, static_cast<int>(n) - Rows));
    for (int i = 0; i < Rows && first + i < static_cast<int>(n); ++i) {
        const cas::HelpItem& h = list[first + i];
        const int y = Top + 2 + i * RowH;
        const bool on = first + i == v.catalog;
        if (on) c.rect(0, y, ui::ScreenW - 5, RowH, SelectSoft, true);
        ui::text(c, Left, y + 2, h.name, Ink, font::Face::Small);
        ui::text(c, Left + 74, y + 2, h.group, Muted, font::Face::Small);
        std::string part[1];
        (void)ui::wrapText(h.text, 30, part, 1);
        ui::text(c, Left + 116, y + 2, part[0].c_str(), on ? Ink : Muted, font::Face::Small);
    }
    ui::scrollBar(c, ui::ScreenW - 3, Top, Rows * RowH, static_cast<int>(n), Rows, first);
    const cas::HelpItem& h = list[v.catalog];
    int y = Top + 2 + Rows * RowH + 4;
    c.hLine(0, y - 2, ui::ScreenW, StatusLine);
    const auto lines = [&](const std::string& s, std::uint16_t color, std::size_t most) { std::string part[5]; const std::size_t k = ui::wrapText(s, 50, part, std::min<std::size_t>(most, 5)); for (std::size_t i = 0; i < k; ++i) { ui::text(c, Left, y, part[i].c_str(), color, font::Face::Small); y += 13; } };
    lines(h.syntax, Accent, 2);
    lines(h.text, Ink, 4);
    y += 2;
    ui::text(c, Left, y, "Esempio (F2 lo calcola)", Muted, font::Face::Small);
    y += 14;
    try {
        const ast::NodePtr t = cas::tree(cas::parseShown(h.example));
        const math::Size s = math::measure(*t);
        c.setClip({Left, y, Right - Left, Bottom - y});
        math::draw(c, math::layout(*t, Left, y + 1 + s.baseline, s.width + 400, s.height + 100), palette(Ink));
        y += s.height + 4;
        if (*h.result && std::string(h.name) != "study") {
            const ast::NodePtr r = cas::tree(cas::parseShown(h.result));
            const math::Size z = math::measure(*r);
            math::draw(c, math::layout(*r, std::max(Left + 20, Right - z.width - 4), y + 1 + z.baseline, z.width + 400, z.height + 100), palette(Accent));
        }
        c.resetClip();
    } catch (const std::exception&) { c.resetClip(); }
}

// ---------------------------------------------------------------- grafico
namespace {
graph::Viewport viewportOf(const PlotView& p) { return graphview::viewport(p.window, graphview::Pane::Full); }
double niceStep(double span) {                      // 5-10 tacche: 1, 2 o 5 per una potenza di 10
    const double raw = span / 8, p = std::pow(10.0, std::floor(std::log10(raw)));
    return (raw / p < 1.5 ? 1 : raw / p < 3.5 ? 2 : raw / p < 7.5 ? 5 : 10) * p;
}
void restart(PlotView& p) {
    ViewWindow& w = p.window;
    w.xscl = niceStep(w.xmax - w.xmin);
    w.yscl = niceStep(w.ymax - w.ymin);
    p.curves.assign(p.engine.plots().size(), {});
    p.next = 0;
}
} // namespace

bool openPlot(Context& ctx, V& v) {
    const cas::Result* r = detailResult(ctx, v);
    if (!r || r->plot.function.empty()) return false;
    auto p = std::make_shared<PlotView>();
    p->plot = r->plot;
    std::size_t count = 0;                         // una riga per tratto: «x^2,[-10,0]»
    for (std::size_t from = 0; from <= r->plot.function.size() && count < p->functions.size();) {
        const std::size_t end = std::min(r->plot.function.find('\n', from), r->plot.function.size());
        p->functions[count] = emptyGraphFunction(0);
        p->functions[count++].expr = r->plot.function.substr(from, end - from);
        from = end + 1;
    }
    graph::GraphSource source;
    source.memory = &ctx.ws.memory;
    source.functions = &p->functions;
    p->engine.build(source);
    if (p->engine.plots().empty()) return false;
    for (std::size_t i = 0; i < p->engine.plots().size(); ++i) p->engine.setPlotFormat(i, 0, LineStyle::Normal);
    p->window.xmin = r->plot.xmin; p->window.xmax = r->plot.xmax; p->window.ymin = r->plot.ymin; p->window.ymax = r->plot.ymax;
    restart(*p);
    v.plot = std::move(p);
    v.page = Page::Plot;
    return true;
}
bool plotTick(V& v) {
    if (v.page != Page::Plot || !v.plot) return false;
    PlotView& p = *v.plot;
    if (p.next >= p.curves.size()) return false;
    int budget = 60;
    const graph::Viewport vp = viewportOf(p);
    const int pane_h = vp.rows();
    while (budget > 0 && p.next < p.curves.size()) {
        graph::Curve& k = p.curves[p.next];
        if (!graph::sampleStep(p.engine, p.engine.plots()[p.next], vp, false, k, budget)) continue;
        ++p.next;
        // gli asintoti verticali sono noti: nessun tratto li attraversa
        std::vector<std::int16_t> xy;
        for (std::size_t i = 0; i + 1 < k.xy.size(); i += 2) {
            const bool linked = i >= 2 && k.xy[i] != graph::PenUp && k.xy[i - 2] != graph::PenUp;
            for (double x : p.plot.vertical) {
                const double s = vp.screenX(x);
                if (linked && std::min(k.xy[i], k.xy[i - 2]) <= s + 1 && std::max(k.xy[i], k.xy[i - 2]) >= s - 1 && std::abs(k.xy[i + 1] - k.xy[i - 1]) > pane_h / 3) { xy.push_back(graph::PenUp); xy.push_back(0); break; }
            }
            xy.push_back(k.xy[i]); xy.push_back(k.xy[i + 1]);
        }
        k.xy = std::move(xy);
    }
    return true;
}
bool plotDone(const V& v) { return !v.plot || v.plot->next >= v.plot->curves.size(); }
void plotZoom(V& v, double factor) {
    if (!v.plot) return;
    ViewWindow& w = v.plot->window;
    if (factor == 0) { const cas::Plot& p = v.plot->plot; w.xmin = p.xmin; w.xmax = p.xmax; w.ymin = p.ymin; w.ymax = p.ymax; v.plot->mark = -1; }
    else {
        const auto& marks = v.plot->plot.marks;
        const int k = v.plot->mark;
        const double cx = k >= 0 ? marks[static_cast<std::size_t>(k)].x : (w.xmin + w.xmax) / 2, cy = k >= 0 ? marks[static_cast<std::size_t>(k)].y : (w.ymin + w.ymax) / 2;
        const ViewWindow z = graph::zoomAt(w, cx, cy, factor, factor);
        if (!(z.xmax - z.xmin > 1e-9 * (1 + std::abs(z.xmin))) || !(z.ymax - z.ymin > 1e-9 * (1 + std::abs(z.ymin))) || z.xmax - z.xmin > 1e12) return;
        w = z;
    }
    restart(*v.plot);
}
bool plotKey(V& v, const KeyEvent& ev) {
    if (!v.plot) return false;
    ViewWindow& w = v.plot->window;
    const double dx = (w.xmax - w.xmin) / 8, dy = (w.ymax - w.ymin) / 8;
    const auto move = [&](double x, double y) { w.xmin += x; w.xmax += x; w.ymin += y; w.ymax += y; restart(*v.plot); return true; };
    switch (ev.key) {
    case Key::Left: return move(-dx, 0);
    case Key::Right: return move(dx, 0);
    case Key::Up: return move(0, dy);
    case Key::Down: return move(0, -dy);
    case Key::Char:
        if (ev.ch == '+') { plotZoom(v, 2); return true; }
        if (ev.ch == '-') { plotZoom(v, 0.5); return true; }
        return false;
    default: return false;
    }
}
void nextMark(V& v) {
    if (!v.plot || v.plot->plot.marks.empty()) return;
    PlotView& p = *v.plot;
    p.mark = (p.mark + 1) % static_cast<int>(p.plot.marks.size());
    const auto& m = p.plot.marks[static_cast<std::size_t>(p.mark)];
    ViewWindow& w = p.window;
    if (m.x > w.xmin && m.x < w.xmax && m.y > w.ymin && m.y < w.ymax) return;
    const double dx = m.x - (w.xmin + w.xmax) / 2, dy = m.y - (w.ymin + w.ymax) / 2;     // fuori vista: al centro
    w.xmin += dx; w.xmax += dx; w.ymin += dy; w.ymax += dy;
    restart(p);
}
std::string plotCaption(const V& v) {
    if (!v.plot || v.plot->mark < 0) return {};
    static const char* const names[] = {"Zero", "Massimo", "Minimo", "Flesso", "Punto"};
    const auto& m = v.plot->plot.marks[static_cast<std::size_t>(v.plot->mark)];
    return std::string(names[std::min<int>(m.kind, 4)]) + "  x=" + formNumber(m.x) + "  y=" + formNumber(m.y);
}
void drawPlot(V& v, gfx::Canvas& c) {
    if (!v.plot) return;
    PlotView& p = *v.plot;
    const graph::Viewport vp = viewportOf(p);
    const gfx::Rect pane = graphview::paneRect(graphview::Pane::Full);
    GraphSettings settings;
    settings.label = true;
    c.setClip(pane);
    c.rect(pane.x, pane.y, pane.w, pane.h, 0xFFFF, true);
    graphview::drawFrame(c, vp, settings);
    c.setClip(pane);
    const graphview::Pen dashed = graphview::penFor(LineStyle::Broken, false);
    const std::uint16_t asymptote = graphview::lineColor(3);
    for (double x : p.plot.vertical) graphview::mathSegment(c, vp, x, p.window.ymin, x, p.window.ymax, dashed, asymptote);
    for (const auto& l : p.plot.lines) graphview::mathSegment(c, vp, p.window.xmin, l.m * p.window.xmin + l.q, p.window.xmax, l.m * p.window.xmax + l.q, dashed, asymptote);
    const graphview::Pen pen = graphview::penFor(LineStyle::Thick, false);
    for (const auto& k : p.curves) graphview::drawCurve(c, k.xy, pen, graphview::lineColor(0));
    for (std::size_t i = 0; i < p.plot.marks.size(); ++i) {
        const auto& m = p.plot.marks[i];
        const double sx = vp.screenX(m.x), sy = vp.screenY(m.y);
        if (!vp.inside(sx, sy, 2)) continue;
        const int x = static_cast<int>(std::lround(sx)), y = static_cast<int>(std::lround(sy));
        const std::uint16_t color = m.kind == 0 ? Ink : m.kind == 3 ? graphview::lineColor(2) : graphview::lineColor(1);
        graphview::stamp(c, x, y, 5, color);
        if (static_cast<int>(i) == p.mark) c.rect(x - 6, y - 6, 13, 13, color, false);
    }
    const std::string caption = plotCaption(v);
    if (!caption.empty()) {
        c.rect(pane.x, pane.y + pane.h - 15, pane.w, 15, 0xFFFF, true);
        ui::text(c, pane.x + 4, pane.y + pane.h - 13, caption.c_str(), Ink, font::Face::Small);
    }
    c.resetClip();
}
} // namespace casui
} // namespace fx::app
