// SPREADSHEET (v1.29.0): disegno della griglia, della casella di modifica, di
// CONDIT e della finestra FORMAT. Colori e simboli sono nostri (D7, D8).
#include "spreadsheet_ui.hpp"
#include "number_format.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fx::app::sheetui {
using namespace ui::theme;
namespace {
constexpr auto Small = font::Face::Small;
constexpr std::uint8_t Lighter = 90;                                // parte di colore di un'area Lighter (su 255)
const char* const kOpText[] = {"V1\xE2\x89\xA4" "Cell\xE2\x89\xA4V2", "Cell<V1,V2<Cell", "Cell=Value", "Cell\xE2\x89\xA0Value", "Cell>Value", "Cell<Value", "Cell\xE2\x89\xA5Value", "Cell\xE2\x89\xA4Value"};
std::string cut(const std::string& s, std::size_t glyphs) {         // primi `glyphs` caratteri UTF-8
    std::size_t i = 0;
    while (i < s.size() && glyphs > 0) { ++i; while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i; --glyphs; }
    return s.substr(0, i);
}
std::string number(Context& ctx, double v, std::size_t glyphs) {
    std::string s = fmt(ctx, v);
    if (font::glyphCount(s.c_str()) <= glyphs) return s;
    for (int digits = static_cast<int>(glyphs); digits > 0; --digits) {          // meno cifre finche' ci sta
        char b[40];
        std::snprintf(b, sizeof b, "%.*G", digits, v);
        s = b;
        for (std::size_t e = s.find("E+"); e != std::string::npos; e = std::string::npos) s.erase(e + 1, 1);
        const std::size_t e = s.find('E');
        if (e != std::string::npos) { std::size_t z = e + 1; if (z < s.size() && s[z] == '-') ++z; while (z + 1 < s.size() && s[z] == '0') s.erase(z, 1); }
        if (s.size() <= glyphs) return s;
    }
    return s;
}
std::uint16_t areaColor(const sheet::Format& f) {
    return f.normal ? colorOf(f.area) : gfx::Canvas::blend(colorOf(f.area), Bg, Lighter);
}
void frame(gfx::Canvas& c, int x, int y, int w, int h, std::uint16_t col, bool thick) {
    c.rect(x, y, w, h, col, false);
    if (thick) c.rect(x + 1, y + 1, w - 2, h - 2, col, false);
}
void sample(gfx::Canvas& c, int x, int y, int w, const sheet::Format& f, const char* text) {
    if (f.area != sheet::White) c.rect(x, y, w, 16, areaColor(f), true);
    c.rect(x, y, w, 16, Muted, false);
    ui::text(c, x + 4, y + 2, text, colorOf(f.ink), Small);
}
} // namespace

const char* colorName(int k) {
    static const char* const names[] = {"Black", "Blue", "Red", "Magenta", "Green", "Cyan", "Yellow", "White"};
    return names[k & 7];
}
std::uint16_t colorOf(int k) {
    static const std::uint8_t palette[] = {6, 0, 1, 2, 3, 4, 5};    // la tavolozza dei grafici di Statistics
    return k == sheet::White ? static_cast<std::uint16_t>(0xFFFF) : statplot::paletteColor(palette[k % 7]);
}
std::string pretty(const std::string& t) {
    std::string out;
    bool quoted = false;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const char ch = t[i];
        if (ch == '"') quoted = !quoted;
        if (quoted) { out += ch; continue; }
        if (ch == '*') out += "\xC3\x97";
        else if (ch == '/') out += "\xC3\xB7";
        else if ((ch == '<' || ch == '>') && i + 1 < t.size() && t[i + 1] == '=') { out += ch == '<' ? "\xE2\x89\xA4" : "\xE2\x89\xA5"; ++i; }
        else out += ch;
    }
    return out;
}
std::string cellText(Context& ctx, const sheet::Cell* c, std::size_t glyphs) {
    if (!c || c->blank()) return {};
    if (c->kind == sheet::Kind::Text) return cut(c->text.substr(1), glyphs);
    if (c->kind == sheet::Kind::Formula) {
        if (st(ctx).showFormula) return cut(pretty(c->text), glyphs);              // Show Cell: Form (SS-126)
        if (c->error != sheet::Err::None) return "ERROR";
        if (!c->computed) return {};
    }
    return number(ctx, c->value, glyphs);
}
sheet::Format shownOf(const View& v, const sheet::State& s, Ref r) {
    const auto it = v.shown.find(sheet::key(r));
    const sheet::Cell* c = s.sheet.cell(r);
    if (c && c->cond && it != v.shown.end()) return it->second;
    return c ? c->format : sheet::Format{};
}
std::string boxText(Context& ctx, const View& v) {
    const sheet::State& s = st(ctx);
    if (v.sel == Sel::All) return stemOf(s);
    const Block b = selection(v, s);
    if (!b.single()) return sheet::blockName(b);
    const sheet::Cell* c = s.sheet.cell(s.cursor);
    if (c && c->kind == sheet::Kind::Text) return c->text.substr(1);               // le virgolette non si mostrano (9-10)
    return c ? pretty(sheet::editText(*c)) : std::string();
}

// ---------------------------------------------------------------- griglia
void drawGrid(Context& ctx, View& v, gfx::Canvas& c) {
    const sheet::State& s = st(ctx);
    const int top = v.grab ? v.grabTop : s.top, left = v.grab ? v.grabLeft : s.left;
    const Block sel = v.grab ? Block{v.grabClip ? v.grabAnchor : v.grabCursor, v.grabCursor} : selection(v, s);
    const Ref anchor = v.grab ? v.grabAnchor : v.anchor;
    const bool clip = v.grab ? v.grabClip : v.clipping;
    // intestazioni
    c.rect(0, GridTop, HeadW, HeadH, StatusBg, true);
    ui::text(c, 2, GridTop + 3, cut(stemOf(s), 4).c_str(), Ink, Small);
    for (int k = 0; k < VisibleCols; ++k) {
        const int col = left + k, x = HeadW + k * CellW;
        const bool on = col >= sel.c0() && col <= sel.c1();
        c.rect(x, GridTop, CellW, HeadH, on ? Ink : SelectSoft, true);
        const char name[2] = {static_cast<char>('A' + col), 0};
        ui::textCenter(c, x + CellW / 2, GridTop + 3, name, on ? Bg : Ink, Small);
    }
    for (int k = 0; k < VisibleRows; ++k) {
        const int row = top + k, y = CellsTop + k * RowH;
        const bool on = row >= sel.r0() && row <= sel.r1();
        c.rect(0, y, HeadW, RowH, on ? Ink : SelectSoft, true);
        ui::textRight(c, HeadW - 3, y + 4, std::to_string(row).c_str(), on ? Bg : Ink, Small);
    }
    // celle
    for (int r = 0; r < VisibleRows; ++r)
        for (int k = 0; k < VisibleCols; ++k) {
            const Ref at{left + k, top + r};
            const sheet::Cell* cell = s.sheet.cell(at);
            if (!cell) continue;
            const int x = HeadW + k * CellW, y = CellsTop + r * RowH;
            const sheet::Format f = shownOf(v, s, at);
            if (f.area != sheet::White) c.rect(x, y, CellW, RowH, areaColor(f), true);
            const std::string text = cellText(ctx, cell, CellGlyphs);
            const std::uint16_t ink = colorOf(f.ink);
            if (cell->kind == sheet::Kind::Text) {                 // barra del colore del carattere, testo a sinistra e tagliato
                c.rect(x + 2, y + 3, 2, RowH - 5, ink, true);
                ui::text(c, x + 6, y + 4, text.c_str(), ink, Small);
            } else if (cell->kind == sheet::Kind::Formula && s.showFormula) ui::text(c, x + 3, y + 4, text.c_str(), ink, Small);
            else if (!cell->blank()) ui::textRight(c, x + CellW - 3, y + 4, text.c_str(), ink, Small);
        }
    for (int k = 0; k <= VisibleCols; ++k) c.vLine(std::min(HeadW + k * CellW, ui::ScreenW - 1), GridTop, HeadH + VisibleRows * RowH, Faint);
    for (int k = 0; k <= VisibleRows; ++k) c.hLine(0, CellsTop + k * RowH, ui::ScreenW, Faint);
    // cursore e intervallo: bordo spesso, la prima cella di CLIP sottile (9-7)
    for (int r = 0; r < VisibleRows; ++r)
        for (int k = 0; k < VisibleCols; ++k) {
            const Ref at{left + k, top + r};
            if (!sel.contains(at)) continue;
            const int x = HeadW + k * CellW, y = CellsTop + r * RowH;
            frame(c, x, y, CellW + (k + 1 < VisibleCols ? 1 : 0), RowH + 1, v.grab ? Select : Ink, !(clip && at == anchor && !sel.single()));
        }
    // blocco di CUT o COPY in attesa di PASTE: angoli blu
    if (v.pasting && !v.grab) {
        const Block& b = v.clip.source;
        const int x0 = HeadW + (std::max(b.c0(), left) - left) * CellW, x1 = HeadW + (std::min(b.c1(), left + VisibleCols - 1) - left + 1) * CellW;
        const int y0 = CellsTop + (std::max(b.r0(), top) - top) * RowH, y1 = CellsTop + (std::min(b.r1(), top + VisibleRows - 1) - top + 1) * RowH;
        if (x1 > x0 && y1 > y0) c.rect(x0 + 2, y0 + 2, x1 - x0 - 3, y1 - y0 - 3, Select, false);
    }
}
void drawBox(Context& ctx, View& v, gfx::Canvas& c) {
    const sheet::State& s = st(ctx);
    c.rect(0, BoxTop, ui::ScreenW, ui::ContentBottom - BoxTop, Bg, true);
    c.hLine(0, BoxTop, ui::ScreenW, Muted);
    const int y = BoxTop + 4;
    if (v.runner.running() && v.modalJob) {
        const int p = v.runner.percent();
        const std::string t = v.jobName + (p >= 0 ? " " + std::to_string(p) + " %" : std::string()) + "   AC: annulla";
        ui::text(c, 6, y + 2, t.c_str(), Warn, Small);
        return;
    }
    if (v.editing) {
        if (v.grab) {                                              // il riferimento che SET inserirebbe
            const std::string ref = sheet::blockName(v.grabClip ? Block{v.grabAnchor, v.grabCursor} : Block{v.grabCursor, v.grabCursor});
            const int w = static_cast<int>(ref.size()) * font::advance(font::Face::Medium) + 10;
            v.edit.draw(c, 6, y, ui::ScreenW - 12 - w, Ink, false);
            ui::textRight(c, ui::ScreenW - 6, y, ref.c_str(), Select);
        } else v.edit.draw(c, 6, y, ui::ScreenW - 12, Ink);
        return;
    }
    if (v.screen == Screen::Condition) { ui::text(c, 6, y + 2, "EXIT: applica alle celle", Muted, Small); return; }
    const std::string text = boxText(ctx, v);
    const sheet::Cell* cell = s.sheet.cell(s.cursor);
    const bool one = v.sel == Sel::Cell && selection(v, s).single();
    std::string note;
    if (v.runner.running()) note = "Calcolo\xE2\x80\xA6 AC: ferma";
    else if (one && cell && cell->error != sheet::Err::None) note = sheet::errorName(cell->error);
    const int noteW = note.empty() ? 0 : static_cast<int>(font::glyphCount(note.c_str())) * font::advance(Small) + 8;
    if (!note.empty()) ui::text(c, 4, y + 2, note.c_str(), v.runner.running() ? Warn : Error, Small);
    const int width = ui::ScreenW - 12 - noteW;
    const bool right = one && cell && (cell->kind == sheet::Kind::Number || cell->kind == sheet::Kind::Formula);        // 9-1: a destra a riposo
    if (right && font::measure(font::Face::Medium, text.c_str()).width <= width) ui::textRight(c, ui::ScreenW - 6, y, text.c_str(), Ink);
    else ui::textFit(c, 6 + noteW, y, text, width, Ink);
}
void drawConditionIcon(gfx::Canvas& c, int titleWidth) {            // tabellina con due celle colorate e «<»
    const int x = ui::ScreenW - 26 - 8 - titleWidth - 24, y = 3;
    c.rect(x, y, 18, 12, Bg, true);
    c.rect(x, y, 18, 12, StatusInk, false);
    c.rect(x + 1, y + 1, 7, 5, colorOf(sheet::Yellow), true);
    c.rect(x + 1, y + 6, 7, 5, colorOf(sheet::Magenta), true);
    c.vLine(x + 8, y, 12, StatusInk);
    c.line(x + 15, y + 3, x + 11, y + 6, Error);
    c.line(x + 11, y + 6, x + 15, y + 9, Error);
}

// ---------------------------------------------------------------- CONDIT
std::vector<CondRow> conditionRows(const View& v) {
    const sheet::Condition& c = v.cond[static_cast<std::size_t>(v.condIndex)];
    std::vector<CondRow> r{CondRow::Number, CondRow::Type, CondRow::Expre};
    if (!c.expression) {
        if (c.op == sheet::CondOp::Between || c.op == sheet::CondOp::Outside) { r.push_back(CondRow::V1); r.push_back(CondRow::V2); }
        else r.push_back(CondRow::Value);
    }
    r.push_back(CondRow::Format);
    return r;
}
std::string conditionText(const sheet::Condition& c, CondRow row, Ref first) {
    switch (row) {
    case CondRow::Type: return c.expression ? "Expression" : "Value Of Cell";
    case CondRow::Expre: return c.expression ? sheet::fromRelative(c.expr, first) : kOpText[static_cast<int>(c.op) & 7];
    case CondRow::Value: return c.kind == sheet::CondValue::Error ? "ERROR" : c.kind == sheet::CondValue::Blank ? "BLANK" : c.kind == sheet::CondValue::Number ? formNumber(c.value) : "";
    case CondRow::V1: return c.has1 ? formNumber(c.v1) : "";
    case CondRow::V2: return c.has2 ? formNumber(c.v2) : "";
    case CondRow::Format: return c.hasFormat ? "1234567890ABCXYZ" : "No Format Set";
    default: return "";
    }
}
void drawCondition(Context&, View& v, gfx::Canvas& c) {
    static const char* const labels[] = {"", "Type", "Expre", "Value", "V1", "V2", "Format"};
    const sheet::Condition& cond = v.cond[static_cast<std::size_t>(v.condIndex)];
    drawModeHeader(c, sheet::blockName(v.condBlock));
    const auto rows = conditionRows(v);
    int y = ui::ContentTop + 20;
    for (std::size_t i = 0; i < rows.size(); ++i, y += 24) {
        const bool on = static_cast<int>(i) == v.condRow;
        const CondRow row = rows[i];
        if (on) c.rect(0, y, ui::ScreenW, 22, v.editing ? SelectSoft : Select, true);
        const std::uint16_t ink = on && !v.editing ? SelectInk : Ink;
        if (row == CondRow::Number) { ui::text(c, 6, y + 3, v.condIndex == 0 ? "Condition1" : "Condition2", ink); continue; }
        ui::text(c, 6, y + 3, labels[static_cast<int>(row)], ink);
        ui::text(c, 66, y + 3, ":", ink);
        const std::string text = conditionText(cond, row, v.condBlock.a);
        if (row == CondRow::Format && cond.hasFormat) { sample(c, 82, y + 3, 110, cond.format, text.c_str()); continue; }
        ui::textFit(c, 82, y + 3, row == CondRow::Expre && cond.expression ? pretty(text) : text, ui::ScreenW - 88, ink);
    }
}

// ---------------------------------------------------------------- FORMAT e GO
void drawFormat(const View& v, gfx::Canvas& c) {
    const FormatDialog& d = v.format;
    if (!d.open) return;
    static const char* const rows[] = {"1:Char Color", "2:Area Color", "3:Paint Style"};
    const gfx::Rect r{30, 70, ui::ScreenW - 60, 124};
    ui::panel(c, r, Bg, Accent);
    ui::text(c, r.x + 8, r.y + 6, "FORMAT", Accent, Small);
    for (int i = 0; i < 3; ++i) {
        const int y = r.y + 24 + i * 24;
        if (i == d.row) c.rect(r.x + 4, y, r.w - 8, 22, Select, true);
        ui::text(c, r.x + 10, y + 3, rows[i], i == d.row ? SelectInk : Ink);
        const int x = r.x + r.w - 100;
        if (i < 2) {
            const int k = i == 0 ? d.value.ink : d.value.area;
            c.rect(x, y + 4, 28, 14, colorOf(k), true);
            c.rect(x, y + 4, 28, 14, Ink, false);
            ui::text(c, x + 34, y + 5, colorName(k), i == d.row ? SelectInk : Ink, Small);
        } else {
            c.rect(x, y + 4, 28, 14, d.value.normal ? Ink : gfx::Canvas::blend(Ink, Bg, Lighter), true);
            c.rect(x, y + 4, 28, 14, Ink, false);
            ui::text(c, x + 34, y + 5, d.value.normal ? "Normal" : "Lighter", i == d.row ? SelectInk : Ink, Small);
        }
    }
    ui::text(c, r.x + 8, r.y + r.h - 18, "EXIT: OK   AC: annulla", Muted, Small);
    if (d.pick < 0) return;
    const int n = d.row == 2 ? 2 : static_cast<int>(sheet::ColorCount);
    const gfx::Rect p{120, 60, 150, 16 + n * 20 + 4};
    ui::panel(c, p, Bg, Ink);
    ui::text(c, p.x + 6, p.y + 3, rows[d.row] + 2, Accent, Small);
    for (int i = 0; i < n; ++i) {
        const int y = p.y + 17 + i * 20;
        if (i == d.pick) c.rect(p.x + 2, y, p.w - 4, 20, Select, true);
        const std::uint16_t ink = i == d.pick ? SelectInk : Ink;
        const std::string name = std::to_string(i + 1) + ":" + (d.row == 2 ? (i == 0 ? "Normal" : "Lighter") : colorName(i));
        ui::text(c, p.x + 6, y + 2, name.c_str(), ink);
        const std::uint16_t col = d.row != 2 ? colorOf(i) : i == 0 ? Ink : gfx::Canvas::blend(Ink, Bg, Lighter);
        c.rect(p.x + p.w - 34, y + 3, 26, 14, col, true);
        c.rect(p.x + p.w - 34, y + 3, 26, 14, ink, false);
    }
}
void drawAsk(const View& v, gfx::Canvas& c) {
    if (!v.asking) return;
    const gfx::Rect r{40, 110, ui::ScreenW - 80, 62};
    ui::panel(c, r, Bg, Accent);
    ui::text(c, r.x + 8, r.y + 6, "GO  (A1~Z999)", Accent, Small);
    v.ask.draw(c, r.x + 8, r.y + 24, r.w - 16, Ink);
    ui::text(c, r.x + 8, r.y + 45, "EXE: vai   EXIT: annulla", Muted, Small);
}
} // namespace fx::app::sheetui
