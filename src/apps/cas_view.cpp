// CAS (v1.33.0): disegno del foglio di lavoro (vedi cas_ui.hpp).
#include "cas_ui.hpp"
#include "ui_kit.hpp"
#include <algorithm>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
using namespace casui;

namespace casui {
namespace {
math::Palette palette(std::uint16_t ink) {
    math::Palette p;
    p.ink = ink; p.cursor = Cursor; p.placeholder = Placeholder;
    for (int i = 0; i < 5; ++i) p.paren[i] = ink;
    p.selection = Highlight; p.error = ErrorHighlight;
    return p;
}
ast::NodePtr plainTree(const std::string& s) {
    auto r = ast::make(ast::Kind::Row);
    r->children.push_back(ast::make(ast::Kind::Token, s));
    return r;
}
// L'espressione come l'utente l'ha scritta, con i modelli 2D (∫, d/dx, lim, Σ).
ast::NodePtr inputTree(const Context& ctx, const std::string& text, const std::string& variable) {
    static const std::string arrow = "\xE2\x86\x92";
    const std::size_t at = text.rfind(arrow);
    cas::Names names;
    for (const auto& d : ctx.ws.cas.memory.definitions) if (!d.parameters.empty()) names.functions.push_back(d.name);
    try {
        ast::NodePtr t = cas::tree(cas::parseShown(text.substr(0, at), names), variable);
        if (at != std::string::npos) t->children.push_back(ast::make(ast::Kind::Token, text.substr(at)));
        return t;
    } catch (const std::exception&) {
        return plainTree(text.substr(0, 200));             // una funzione che non c'e' piu'
    }
}
} // namespace

std::string decimalText(const cas::Result& r) {
    // 3/10 = 0.3 e' esatto; √2 ≈ 1.414213562 no
    try {
        std::int64_t a, b, c, d;
        if (cas::rational(cas::tidy(cas::parseStored(r.text)), a, b) && cas::rational(cas::tidy(cas::parse(r.approx)), c, d) && a == c && b == d) return r.approx;
    } catch (const std::exception&) {}
    return "\xE2\x89\x88" + r.approx;
}

Row layoutRow(const Context& ctx, const cas::Entry& e, int width) {
    Row row;
    const cas::Result& r = e.result;
    using State = cas::Result::State;
    row.input = inputTree(ctx, e.input, e.variable);
    row.in = math::measure(*row.input);
    if (r.state == State::Value) {
        if (e.showApprox && !r.approx.empty()) row.output = plainTree(decimalText(r));
        else {
            try {
                const cas::E e = cas::parseShown(r.text);
                row.output = cas::tree(e);
                // Un valore numerico (integrale senza primitiva, approx) si riconosce da ≈.
                const auto digits = std::count_if(r.text.begin(), r.text.end(), [](char c) { return c >= '0' && c <= '9'; });
                if (e->op == cas::Op::Dec && (digits >= 10 || !r.notes.empty())) row.output->children.insert(row.output->children.begin(), ast::make(ast::Kind::Token, "\xE2\x89\x88"));
            } catch (const std::exception&) { row.output = plainTree(r.text.substr(0, 400)); }
            if (r.primitive && ctx.ws.cas.showConstant) { row.output->children.push_back(ast::make(ast::Kind::Token, "+")); row.output->children.push_back(ast::make(ast::Kind::Token, "C")); }
        }
    } else if (r.state == State::Refused) row.output = inputTree(ctx, e.input, e.variable);     // l'input resta com'era
    if (row.output) row.out = math::measure(*row.output);
    const auto wrap = [&](const std::string& s, std::uint8_t tone) {
        std::string part[4];
        const std::size_t n = ui::wrapText(s, static_cast<std::size_t>(width / 6), part, 4);
        for (std::size_t i = 0; i < n; ++i) { row.lines.push_back(part[i]); row.tone.push_back(tone); }
    };
    if (r.state == State::Empty) wrap("da calcolare: EXE", 0);
    if (r.state == State::Message) wrap(r.message, 0);
    if (!r.details.empty()) wrap((r.details[0].link == cas::Detail::Link::Item ? std::to_string(r.details.size()) + " voci" : std::to_string(r.details.size()) + " passaggi") + ": F4 le mostra", 1);
    if (r.state == State::Refused || r.state == State::Error) wrap(r.message, 2);
    for (const auto& n : r.notes) wrap(n, 1);
    row.height = 5 + row.in.height + (row.output ? row.out.height + 4 : 0) + static_cast<int>(row.lines.size()) * 13 + 3;
    return row;
}

void ensureRows(const Context& ctx, V& v) {
    const auto& h = ctx.ws.cas.history;
    v.rows.resize(h.size());
    for (std::size_t i = 0; i < h.size(); ++i) if (!v.rows[i].input) v.rows[i] = layoutRow(ctx, h[i], outputWidth());
}

namespace {
void drawTree(gfx::Canvas& c, const ast::Node& tree, const math::Size& size, int x, int top, int clipX, int clipY, int clipW, int clipH, std::uint16_t ink) {
    c.setClip({clipX, clipY, clipW, clipH});
    const auto l = math::layout(tree, x, top + size.baseline, size.width + 4000, size.height + 400);
    math::draw(c, l, palette(ink));
    c.resetClip();
}

void drawEntry(const V& v, gfx::Canvas& c, std::size_t index, int y, int areaTop, int areaBottom) {
    const Row& r = v.rows[index];
    const bool chosen = v.selected == static_cast<int>(index);
    if (chosen) {
        const int top = std::max(y, areaTop), bottom = std::min(y + r.height, areaBottom);
        c.rect(0, top, ui::ScreenW, bottom - top, SelectSoft, true);
    }
    const int h = areaBottom - areaTop;
    char n[12];
    std::snprintf(n, sizeof n, "%u", static_cast<unsigned>(index + 1));
    c.setClip({0, areaTop, ui::ScreenW, h});
    ui::text(c, 2, y + 6, n, Muted, font::Face::Small);
    c.resetClip();
    int top = y + 5;
    drawTree(c, *r.input, r.in, RowLeft, top, RowLeft, areaTop, r.in.width > outputWidth() ? outputWidth() - 5 : outputWidth(), h, Ink);
    if (r.in.width > outputWidth()) { c.setClip({0, areaTop, ui::ScreenW, h}); ui::text(c, RowRight - 4, top + r.in.baseline - 8, "\xE2\x96\xB6", Muted, font::Face::Small); c.resetClip(); }
    top += r.in.height + 4;
    if (r.output) {
        const bool wide = r.out.width > outputWidth();
        const int shift = chosen && wide ? v.scrollX : 0;
        const int x = wide ? RowLeft - shift : RowRight - r.out.width;
        drawTree(c, *r.output, r.out, x, top, RowLeft, areaTop, wide ? outputWidth() - 5 : outputWidth() + 2, h, Ink);
        if (wide) {
            c.setClip({0, areaTop, ui::ScreenW, h});
            if (shift > 0) ui::text(c, RowLeft - 8, top + r.out.baseline - 8, "\xE2\x97\x80", Accent, font::Face::Small);
            if (shift < r.out.width - outputWidth()) ui::text(c, RowRight - 4, top + r.out.baseline - 8, "\xE2\x96\xB6", Accent, font::Face::Small);
            c.resetClip();
        }
        top += r.out.height + 1;
    }
    c.setClip({0, areaTop, ui::ScreenW, h});
    for (std::size_t i = 0; i < r.lines.size(); ++i) {
        if (r.tone[i]) ui::text(c, RowLeft, top + 2, r.lines[i].c_str(), r.tone[i] == 2 ? Error : Accent, font::Face::Small);
        else ui::textRight(c, RowRight, top + 2, r.lines[i].c_str(), Ink, font::Face::Small);
        top += 13;
    }
    c.hLine(RowLeft, y + r.height - 1, outputWidth(), Grid);
    c.resetClip();
}
} // namespace

void drawSheet(Context& ctx, V& v, gfx::Canvas& c) {
    ensureRows(ctx, v);
    // ---- riga di input, in basso
    const math::Size in = math::measure(v.field.editor().root());
    const bool running = v.runner.running();
    const int inputH = std::clamp(running ? 40 : in.height + 10, 26, 130);
    const int areaTop = ui::ContentTop + 1, areaBottom = ui::ContentBottom - inputH - 1;
    // ---- cronologia, dal basso; la riga scelta si vede sempre
    int total = 0;
    for (const Row& r : v.rows) total += r.height;
    const int room = areaBottom - areaTop;
    int first = areaBottom - total;                                    // y della prima riga: l'ultima tocca l'input
    if (total < room) first = areaTop;
    if (v.selected >= 0 && v.selected < static_cast<int>(v.rows.size())) {
        int before = 0;
        for (int i = 0; i < v.selected; ++i) before += v.rows[static_cast<std::size_t>(i)].height;
        const int h = v.rows[static_cast<std::size_t>(v.selected)].height;
        const int y = first + before;
        if (h > room) first += areaTop - y - v.scrollY;                  // piu' alta dello schermo: scorre
        else if (y < areaTop) first += areaTop - y;
        else if (y + h > areaBottom) first -= y + h - areaBottom;
    }
    int y = first;
    for (std::size_t i = 0; i < v.rows.size(); ++i) {
        if (y + v.rows[i].height > areaTop && y < areaBottom) drawEntry(v, c, i, y, areaTop, areaBottom);
        y += v.rows[i].height;
    }
    if (total > room) ui::scrollBar(c, ui::ScreenW - 3, areaTop, room, total, room, areaTop - first);
    if (v.rows.empty() && v.field.empty() && !running) {
        ui::text(c, RowLeft, areaTop + 14, "Calcolo simbolico esatto.", Ink);
        const char* const help[] = {"Scrivi un'espressione e premi EXE:", "  x^4-5x\xC2\xB2+4   poi F1 factor", "  diff(x\xC2\xB2sin(x))   int(x e^x)", "  solve(x\xC2\xB2=2)   limit(sin(x)/x,x,0)", "F4: studio di funzione e passaggi.", "Ogni lettera \xC3\xA8 una variabile: xy = x per y."};
        int ty = areaTop + 40;
        for (const char* s : help) { ui::text(c, RowLeft, ty, s, Muted, font::Face::Small); ty += 16; }
    }
    c.hLine(0, areaBottom, ui::ScreenW, StatusLine);
    const int top = areaBottom + 1;
    if (running) {
        const std::uint32_t ms = ctx.now() - v.started;
        char b[64];
        std::snprintf(b, sizeof b, "Calcolo\xE2\x80\xA6 %lu s", static_cast<unsigned long>(ms / 1000));
        ui::text(c, 6, top + 4, b, Ink, font::Face::Small);
        ui::textRight(c, 314, top + 4, "AC: ferma", Accent, font::Face::Small);
        // la durata non si conosce: una barra che va avanti e indietro
        c.rect(6, top + 22, 308, 8, StatusLine, false);
        const int span = 308 - 60, p = static_cast<int>(ms / 12 % static_cast<std::uint32_t>(2 * span));
        c.rect(7 + (p < span ? p : 2 * span - p), top + 23, 58, 6, Accent, true);
        return;
    }
    if (v.editing >= 0) {
        c.rect(0, top, 3, inputH, Warn, true);
    }
    ui::text(c, 6, top + 4 + in.baseline - 12, v.selected < 0 ? "\xE2\x96\xB6" : " ", Accent, font::Face::Small);
    c.setClip({0, top, ui::ScreenW, inputH});
    v.field.draw(c, RowLeft, top + 4 + std::max(in.baseline, 12), outputWidth(), inputH);
    c.resetClip();
}

const FKeyMenu* menuOf(const V& v) {
    static const FKeyPage sheet[] = {
        {{{"ALGEB", ActAlgebra}, {"CALC", ActCalculus}, {"SOLVE", ActSolve}, {"STUDY", ActStudy}, {"MATH", ActMath}, {}}},
        {{{"S\xE2\x87\x94" "D", ActDecimal}, {"COPY", ActCopy}, {"GRAPH", ActGraph}, {"VARS", ActVars}, {"DEL-ALL", ActDeleteAll}, {}}},
        {{{"OPEN", ActOpen}, {"SAVE\xC2\xB7" "AS", ActSave}, {"RECALL", ActRecall}, {"MATRIX", ActMatrix}, {"CATALOG", ActCatalog}, {}}},
        {{{"TABLE", ActTable}, {"\xE2\x96\xB6MAT", ActMatrixOut}, {"MAT\xE2\x96\xB6", ActMatrixIn}, {"MULTI", ActMulti}, {"SERIES", ActSeries}, {}}}};
    static const FKeyMenu sheetMenu{sheet, 4, nullptr};
    static const FKeyPage vars{{{"INSERT", ActInsert}, {"DELETE", ActDelete}, {"DEL-ALL", ActClear}, {"RECALL", ActRecall}, {}, {}}};
    static const FKeyMenu varsMenu{&vars, 1, nullptr};
    static const FKeyPage setup{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
    static const FKeyMenu setupMenu{&setup, 1, nullptr};
    static const FKeyPage study{{{"GRAPH", ActPlot}, {"COPY", ActCopyItem}, {}, {}, {}, {}}};
    static const FKeyMenu studyMenu{&study, 1, nullptr};
    static const FKeyPage steps{{{}, {"COPY", ActCopyItem}, {}, {}, {}, {}}};
    static const FKeyMenu stepsMenu{&steps, 1, nullptr};
    static const FKeyPage plot{{{"IN", ActZoomIn}, {"OUT", ActZoomOut}, {"ORIG", ActZoomOriginal}, {"POINT", ActMark}, {}, {"\xE2\x96\xB6GRAPH", ActToGraph}}};
    static const FKeyMenu plotMenu{&plot, 1, nullptr};
    static const FKeyPage catalog{{{"INSERT", ActInsertCommand}, {"EXAMPLE", ActExample}, {}, {}, {}, {}}};
    static const FKeyMenu catalogMenu{&catalog, 1, nullptr};
    if (v.page == Page::Catalog) return &catalogMenu;
    if (v.page == Page::Plot) return &plotMenu;
    if (v.page == Page::Detail) return !v.blocks.empty() && v.blocks[0].link == cas::Detail::Link::Item && !v.blocks[0].title.empty() && v.blocks[0].title[0] == "Funzione" ? &studyMenu : &stepsMenu;
    return v.page == Page::Vars ? &varsMenu : v.page == Page::Setup ? &setupMenu : &sheetMenu;
}
} // namespace casui

void CasApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) return;
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "CAS");
    if (v.page == Page::Setup) {
        const char* keys[6];
        v.shell.fkeys.labels(false, keys);
        drawFormScreen(c, "CAS / SET UP", v.form, 150, keys);
        return;
    }
    if (v.page == Page::Vars) {
        drawModeHeader(c, "Variabili e funzioni del CAS");
        if (v.names.items.empty()) {
            ui::text(c, 10, 60, "Nessuna.", Ink);
            ui::text(c, 10, 84, "3\xE2\x86\x92" "a definisce un valore, x^2-1\xE2\x86\x92" "f(x) una funzione.", Muted, font::Face::Small);
            ui::text(c, 10, 100, "Le variabili A-Z di Run-Matrix restano separate: F4 le copia.", Muted, font::Face::Small);
        } else v.names.draw(c, {4, 42, 312, ui::ContentBottom - 46}, 20);
    } else if (v.page == Page::Catalog) drawCatalog(v, c);
    else if (v.page == Page::Plot) drawPlot(v, c);
    else if (v.page == Page::Detail) drawDetail(ctx, v, c);
    else drawSheet(ctx, v, c);
    v.shell.fkeys.draw(c, ctx.shift());
    if (v.files.active()) v.files.draw(c);
    v.shell.drawModals(c);
}
} // namespace fx::app
