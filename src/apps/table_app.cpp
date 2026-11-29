// TABLE (manual 5-32..5-35): the table relation list (functions shared with
// GRAPH, Y1..Y20), the table range or a list as the variable, number tables of
// the Y=, r= or Param functions (one type per table) with derivative columns,
// editing of the variable column (EDIT, ROW DELETE/INSERT/ADD), DELETE,
// LISTMEM and GPH-CON / GPH-PLT drawn by GRAPH. Every value comes from the
// GRAPH engine (the shared evaluator) through table_model.
#include "apps.hpp"
#include "graph_view.hpp"
#include "math_renderer.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;

namespace {
// v1.22.1: STYLE/FORMAT (E6), OPTN › ANGLE, Dual Screen T+G solo sulla Plus; il
// Pico 2 W congelato si comporta come la v1.16.0 (stessa tabella, graph_view.cpp).
constexpr bool kParity = features::kGraphParity;
std::uint16_t lineColor(std::uint8_t c) { return graphview::lineColor(c); }
std::vector<std::string> styleItems() { std::vector<std::string> v; for (std::uint8_t i = 0; i < LineStyleCount; ++i) v.emplace_back(lineStyleName(static_cast<LineStyle>(i))); return v; }
std::vector<std::string> colorItems() { std::vector<std::string> v; for (std::uint8_t i = 0; i < GraphColorCount; ++i) v.emplace_back(graphColorName(i)); return v; }
std::string prefix(GraphType t, int fn, int sub) {
    const std::string n = std::to_string(fn + 1);
    switch (t) {
    case GraphType::Polar: return "r" + n;
    case GraphType::Param: return (sub ? "Yt" : "Xt") + n;
    case GraphType::X: case GraphType::XGreater: case GraphType::XLess: case GraphType::XGreaterEq: case GraphType::XLessEq: return "X" + n;
    default: return "Y" + n;
    }
}
std::string relation(GraphType t) {
    if (t == GraphType::Polar || t == GraphType::Param) return "=";
    return std::string(graphTypeLabel(t)).substr(1);
}
const GraphType kTableTypes[] = {GraphType::Y, GraphType::Polar, GraphType::Param};
// v1.15.0 (F4): the F1-F6 bars of TABLE as tables of the mode shell.
enum Action : int { ActSelect = 0, ActDelete, ActType, ActStyle, ActSet, ActGenerate, ActFormula, ActRow, ActEdit, ActGphCon, ActGphPlt, ActOk };
const FKeyPage kListPage{{{"SELECT", ActSelect}, {"DELETE", ActDelete}, {"TYPE", ActType}, {"STYLE", ActStyle}, {"SET", ActSet}, {"TABLE", ActGenerate}}};
const FKeyMenu kListMenu{&kListPage, 1, nullptr};
const FKeyPage kTablePage{{{"FORMULA", ActFormula}, {"DELETE", ActDelete}, {"ROW", ActRow}, {"EDIT", ActEdit}, {"GPH-CON", ActGphCon}, {"GPH-PLT", ActGphPlt}}};
const FKeyMenu kTableMenu{&kTablePage, 1, nullptr};
const FKeyPage kErrorPage{{{"FORMULA", ActFormula}, {}, {}, {}, {}, {}}};
const FKeyMenu kErrorMenu{&kErrorPage, 1, nullptr};
const FKeyPage kSetPage{{{"OK", ActOk}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kSetMenu{&kSetPage, 1, nullptr};
const FKeyPage kSetupPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kSetupMenu{&kSetupPage, 1, nullptr};
} // namespace

// ---------------------------------------------------------------- lifecycle
void TableApp::enter(Context& ctx) {
    shell_.closeModals();
    built_ = false;
    ctx.ws.table.draw = TableRange::Draw::None;
    // A generated table is shown again (also after GPH-CON / GPH-PLT and G<->T).
    show(ctx.ws.table.generated && !ctx.ws.table.rows.empty() ? Screen::Table : Screen::List);
    row_ = std::clamp(row_, 0, std::max(0, static_cast<int>(ctx.ws.table.rows.size()) - 1));
}
void TableApp::leave(Context& ctx) {
    (void)ctx;
    cols_.clear(); cols_.shrink_to_fit();
    built_ = false;
}

GraphType TableApp::lineType(Context& ctx, int fn) const {
    const GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(fn)];
    return f.empty() ? ctx.ws.table.funcType : f.type;
}
std::vector<TableApp::Line> TableApp::lines(Context& ctx) const {
    std::vector<Line> out;
    for (int i = 0; i < static_cast<int>(ctx.ws.functions.size()); ++i) {
        out.push_back({i, 0});
        if (lineType(ctx, i) == GraphType::Param) out.push_back({i, 1});
    }
    return out;
}

// FNV-1a of everything the table depends on (functions, A-Z, lists, settings).
std::uint64_t TableApp::fingerprint(Context& ctx) const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&](const void* p, std::size_t n) { const auto* b = static_cast<const std::uint8_t*>(p); for (std::size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 1099511628211ull; } };
    for (const auto& f : ctx.ws.functions) {
        mix(f.expr.data(), f.expr.size()); mix(f.expr2.data(), f.expr2.size());
        const std::uint8_t meta[4] = {static_cast<std::uint8_t>(f.type), static_cast<std::uint8_t>(f.selected), f.color, static_cast<std::uint8_t>(f.style)};
        mix(meta, sizeof(meta));
    }
    for (char v = 'A'; v <= 'Z'; ++v) { const double d = ctx.ws.memory.recall(v); mix(&d, sizeof(d)); }
    for (const auto& l : ctx.ws.lists) { const std::size_t n = l.size(); mix(&n, sizeof(n)); for (double d : l) mix(&d, sizeof(d)); }
    const std::uint8_t s[3] = {static_cast<std::uint8_t>(ctx.ws.settings.angle), static_cast<std::uint8_t>(ctx.ws.graph.settings.derivative),
                               static_cast<std::uint8_t>(ctx.ws.table.funcType)};
    mix(s, sizeof(s));
    return h;
}

bool TableApp::ensure(Context& ctx) {
    const std::uint64_t fp = fingerprint(ctx);
    if (built_ && fp == fingerprint_) return buildError_.empty();
    built_ = true; fingerprint_ = fp;
    buildError_.clear(); cols_.clear();
    ctx.ws.apply();
    engine_.build({&ctx.ws.functions, &ctx.ws.memory, &ctx.ws, &ctx.ws.lists});
    try {
        cols_ = table::columns(engine_, ctx.ws.table.funcType, ctx.ws.graph.settings.derivative);
    } catch (const std::exception& e) {
        buildError_ = e.what();
    }
    col_ = std::clamp(col_, -1, static_cast<int>(cols_.size()) - 1);
    return buildError_.empty();
}

void TableApp::generate(Context& ctx) {
    TableRange& t = ctx.ws.table;
    built_ = false;
    if (!ensure(ctx)) throw MathError(buildError_);
    if (cols_.empty()) throw MathError(std::string("Math ERROR: nessuna funzione ") + graphTypeLabel(t.funcType) + " selezionata");
    t.rows = t.variable == TableRange::Variable::List ? table::listRows(ctx.ws.lists[t.list]) : table::rangeRows(t.start, t.end, t.step);
    t.generated = true;
    t.shown = TableRange::Draw::None;
    ctx.markDirty();                    // the rows are workspace data, not part of the GRAPH project
    row_ = 0; col_ = cols_.empty() ? -1 : 0; firstRow_ = 0; firstCol_ = 0;
    show(Screen::Table);
}

bool TableApp::cell(Context& ctx, int row, int column, double& out) {
    const auto& rows = ctx.ws.table.rows;
    if (row < 0 || row >= static_cast<int>(rows.size())) return false;
    const double v = rows[static_cast<std::size_t>(row)];
    if (column < 0) { out = v; return true; }
    if (!ensure(ctx) || column >= static_cast<int>(cols_.size())) return false;
    return table::cell(engine_, cols_[static_cast<std::size_t>(column)], v, out);
}
std::string TableApp::cellText(Context& ctx, int row, int column) {
    double v;
    return cell(ctx, row, column, v) ? table::cellText(v) : std::string("ERROR");
}

// ---------------------------------------------------------------- keys
void TableApp::key(Context& ctx, const KeyEvent& ev) {
    // Modals of the mode shell: confirmation, value prompt, menu (v1.15.0, F4).
    const bool modal = shell_.modalKey(ev,
        [&](int tag, bool yes) {
            if (!yes) return;
            if (static_cast<Confirm>(tag) == Confirm::DeleteFunction) {
                const auto ls = lines(ctx);
                const Line line = ls[static_cast<std::size_t>(std::clamp(listRow_, 0, static_cast<int>(ls.size()) - 1))];
                ctx.ws.functions[static_cast<std::size_t>(line.fn)] = emptyGraphFunction(static_cast<std::size_t>(line.fn));
                ctx.ws.graph.projectModified = true;
            } else {
                ctx.ws.table.rows.clear(); ctx.ws.table.generated = false; ctx.ws.table.shown = TableRange::Draw::None;
                show(Screen::List);
            }
            ctx.markDirty();
        },
        [&](int) { answer(ctx); },
        [&](int tag, int choice) { menuChoice(ctx, tag, choice); });
    if (modal) return;
    if (ev.is(Key::Setup) && current() != Screen::Edit) { openSetup(ctx); return; }
    switch (current()) {
    case Screen::List: listKey(ctx, ev); return;
    case Screen::Edit: editKey(ctx, ev); return;
    case Screen::Set: case Screen::Setup: formKey(ctx, ev); return;
    case Screen::Table: tableKey(ctx, ev); return;
    }
}

void TableApp::listKey(Context& ctx, const KeyEvent& ev) {
    const auto ls = lines(ctx);
    const int n = static_cast<int>(ls.size());
    listRow_ = std::clamp(listRow_, 0, n - 1);
    const Line line = ls[static_cast<std::size_t>(listRow_)];
    GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(line.fn)];
    shell_.fkeys.set(&kListMenu);
    int action = shell_.fkeys.key(ev, false);
    if (action == FKeyBar::None && (ev.is(Key::Del) || ev.is(Key::DelForward))) action = ActDelete;
    switch (action) {
    case ActSelect:
        if (f.defined()) { f.selected = !f.selected; ctx.markDirty(); ctx.ws.graph.projectModified = true; }
        return;
    case ActDelete:
        if (f.empty()) return;
        shell_.confirm.open("Eliminare " + prefix(f.type, line.fn, 0) + (f.type == GraphType::Param ? " e Yt" + std::to_string(line.fn + 1) : std::string()) + "?",
                            static_cast<int>(Confirm::DeleteFunction));
        return;
    case ActType: shell_.showMenu("TYPE (tabella)", {"Y=", "r=", "Param"}, static_cast<int>(Menu::Type)); return;
    case ActStyle: {
        if (f.empty()) return;
        if (!kParity) {   // Pico 2 W (v1.16.0): STYLE sceglie il colore
            shell_.showMenu("STYLE (colore)", colorItems(), static_cast<int>(Menu::FormatColor));
            shell_.menu.selected = f.color % GraphColorCount;
            return;
        }
        // STYLE: line style of the graph of GPH-CON / GPH-PLT (manual 5-3, 5-17); the colour is in FORMAT (E6).
        shell_.showMenu("STYLE", styleItems(), static_cast<int>(Menu::Style));
        shell_.menu.selected = static_cast<int>(f.style) % LineStyleCount;
        return;
    }
    case ActSet: openSet(ctx); return;
    case ActGenerate: generate(ctx); return;                          // TABLE
    default: break;
    }
    switch (ev.key) {
    case Key::Up: listRow_ = (listRow_ + n - 1) % n; return;
    case Key::Down: listRow_ = (listRow_ + 1) % n; return;
    case Key::PageUp: listRow_ = std::max(0, listRow_ - 6); return;
    case Key::PageDown: listRow_ = std::min(n - 1, listRow_ + 6); return;
    case Key::Home: listRow_ = 0; return;
    case Key::End: listRow_ = n - 1; return;
    case Key::Exe: case Key::Right: beginEdit(ctx, true); return;
    // FORMAT (Line Style, Line Color): the colour of the column and of the graph (manual 5-33, 5-15).
    case Key::Optn:
        if (kParity && !f.empty()) shell_.showMenu("FORMAT", {"Line Style \xE2\x96\xB6", "Line Color \xE2\x96\xB6"}, static_cast<int>(Menu::Format));
        return;
    case Key::Exit: ctx.home(); return;
    case Key::Char:
        if (!ev.ctrl) beginEdit(ctx, false, ev.ch);
        return;
    default: return;
    }
}

void TableApp::beginEdit(Context& ctx, bool keep, char first) {
    const auto ls = lines(ctx);
    const Line line = ls[static_cast<std::size_t>(std::clamp(listRow_, 0, static_cast<int>(ls.size()) - 1))];
    const GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(line.fn)];
    editFn_ = line.fn; editSub_ = line.sub;
    editNew_ = f.empty();
    editor_.clear();
    const std::string& text = line.sub ? f.expr2 : f.expr;
    if (keep && !text.empty()) editor_.setExpression(text);
    if (first) editor_.insert(first);
    shell_.screens.push(static_cast<int>(Screen::Edit));
}

void TableApp::storeEdit(Context& ctx) {
    GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(editFn_)];
    const std::string text = editor_.empty() ? std::string() : editor_.toExpression();
    if (!text.empty()) {
        if (text.size() > MaxGraphExpression) throw MathError("Memory ERROR: espressione troppo lunga");
        const graph::FunctionText t = graph::splitFunctionText(text);
        (void)parseExpression(t.body);                                // Syntax ERROR before storing
    }
    if (f.empty()) f.type = ctx.ws.table.funcType;
    if (editSub_ == 1) f.expr2 = text; else f.expr = text;
    if (f.type != GraphType::Param) f.expr2.clear();
    if (!text.empty()) f.selected = true;
    ctx.markDirty(); ctx.ws.graph.projectModified = true;
    show(Screen::List);
    listRow_ = std::min(listRow_ + 1, static_cast<int>(lines(ctx).size()) - 1);
}

void TableApp::editKey(Context& ctx, const KeyEvent& ev) {
    const GraphType t = lineType(ctx, editFn_);
    switch (ev.key) {
    case Key::Exe: storeEdit(ctx); return;
    case Key::Exit: show(Screen::List); return;
    case Key::Char:
        if (ev.ctrl) {
            if (ev.ch == 'c' || ev.ch == 'C') { ctx.clipboard = editor_.copyTree(); ctx.toast("Copiato"); }
            else if ((ev.ch == 'v' || ev.ch == 'V') && ctx.clipboard) editor_.paste(*ctx.clipboard);
            else if (ev.ch == 'z' || ev.ch == 'Z') editor_.undo();
            else if (ev.ch == 'y' || ev.ch == 'Y') editor_.redo();
            return;
        }
        editor_.insert(ev.ch);
        return;
    case Key::Left: editor_.moveLeft(); return;
    case Key::Right: editor_.moveRight(); return;
    case Key::Up: editor_.moveUp(); return;
    case Key::Down: editor_.moveDown(); return;
    case Key::Home: editor_.moveHome(); return;
    case Key::End: editor_.moveEnd(); return;
    case Key::Del: editor_.backspace(); return;
    case Key::DelForward: editor_.eraseForward(); return;
    case Key::AC: editor_.clear(); return;
    case Key::F1: editor_.insertFraction(); return;
    case Key::F2: editor_.insertRadical(); return;
    case Key::F3: editor_.insertPower(); return;
    case Key::F4: editor_.insertText(t == GraphType::Polar ? "theta" : t == GraphType::Param ? "t" : "x"); return;
    case Key::F5: editor_.insertAbs(); return;
    // v1.18.0: OPTN > ANGLE (°, ʳ, ᵍ) as in Graph (manual 5-4).
    case Key::Optn:
        if (kParity) shell_.showMenu("ANGLE", {"\xC2\xB0  gradi", "\xCA\xB3  radianti", "\xE1\xB5\x8D  gradi centesimali"}, static_cast<int>(Menu::Angle));
        return;
    default: return;
    }
}

void TableApp::openSet(Context& ctx) {
    const TableRange& t = ctx.ws.table;
    auto f = [](const char* l, double v) { return FormField{l, formatReal(v, {DisplayMode::Norm2, 0}), FormField::Type::Number, {}, 0}; };
    form_.fields = {f("Start", t.start), f("End", t.end), f("Step", t.step)};
    form_.selected = 0;
    if (current() != Screen::Set) shell_.screens.push(static_cast<int>(Screen::Set));   // EXIT returns where SET was opened
}
void TableApp::openSetup(Context& ctx) {
    const TableRange& t = ctx.ws.table;
    std::vector<std::string> vars = {"Range"};
    for (std::size_t i = 1; i <= Workspace::ListCount; ++i) vars.push_back("List " + std::to_string(i));
    auto choice = [](const char* l, std::vector<std::string> c, int sel) {
        const std::string text = c[static_cast<std::size_t>(sel)];
        return FormField{l, text, FormField::Type::Choice, std::move(c), sel};
    };
    form_.fields = {
        choice("Variable", vars, t.variable == TableRange::Variable::List ? 1 + t.list : 0),
        choice("Derivative", {"On", "Off"}, ctx.ws.graph.settings.derivative ? 0 : 1),
        choice("Angle", {"Deg", "Rad", "Gra"}, ctx.ws.settings.angle == AngleMode::Degrees ? 0 : ctx.ws.settings.angle == AngleMode::Radians ? 1 : 2),
#if FXAI_SERVICE_GRAPHPARITY
        choice("Dual Screen", {"T+G", "Off"}, t.dual ? 0 : 1),           // v1.22.1, Plus (manual 5-36)
#endif
    };
    form_.selected = 0;
    if (current() == Screen::Setup || current() == Screen::Set) shell_.screens.replace(static_cast<int>(Screen::Setup));
    else shell_.screens.push(static_cast<int>(Screen::Setup));
}

void TableApp::formKey(Context& ctx, const KeyEvent& ev) {
    if (form_.editing()) { (void)form_.key(ctx, ev); return; }
    shell_.fkeys.set(current() == Screen::Set ? &kSetMenu : &kSetupMenu);
    if (ev.is(Key::Exit) || shell_.fkeys.key(ev, false) == ActOk) {
        TableRange& t = ctx.ws.table;
        if (current() == Screen::Set) {
            try {
                const double start = form_.number(ctx, 0), end = form_.number(ctx, 1), step = form_.number(ctx, 2);
                (void)table::rangeRows(start, end, step);              // the same checks as generating the table
                t.start = start; t.end = end; t.step = step;
            } catch (...) {
                openSet(ctx);                                          // back to the stored values: EXIT leaves next time
                throw;
            }
        } else {
            const int var = form_.fields[0].choice;
            t.variable = var == 0 ? TableRange::Variable::Range : TableRange::Variable::List;
            if (var > 0) t.list = static_cast<std::uint8_t>(var - 1);
            ctx.ws.graph.settings.derivative = form_.fields[1].choice == 0;
            const int a = form_.fields[2].choice;
            ctx.ws.settings.angle = a == 0 ? AngleMode::Degrees : a == 1 ? AngleMode::Radians : AngleMode::Gradians;
            const bool dual = form_.fields.size() > 3 && form_.fields[3].choice == 0;
            if (dual != t.dual) { t.dual = dual; t.shown = TableRange::Draw::None; }
            ctx.ws.apply();
        }
        ctx.markDirty(); ctx.ws.graph.projectModified = true;
        // back where SET / SETUP was opened (the table only if it still exists)
        const Screen back = static_cast<Screen>(shell_.screens.below());
        show(back == Screen::Table && t.generated && !t.rows.empty() ? Screen::Table : Screen::List);
        if (current() == Screen::Table && !ensure(ctx)) { const std::string e = buildError_; show(Screen::List); throw MathError(e); }
        return;
    }
    (void)form_.key(ctx, ev);
}

void TableApp::tableKey(Context& ctx, const KeyEvent& ev) {
    TableRange& t = ctx.ws.table;
    shell_.fkeys.set(&kTableMenu);
    const int action = shell_.fkeys.key(ev, false);
    if (action == ActFormula || ev.is(Key::Exit)) { t.shown = TableRange::Draw::None; show(Screen::List); return; }   // FORMULA
    if (!ensure(ctx)) { show(Screen::List); throw MathError(buildError_); }
    const int rows = static_cast<int>(t.rows.size()), cols = static_cast<int>(cols_.size());
    if (rows == 0) { show(Screen::List); return; }
    row_ = std::clamp(row_, 0, rows - 1);
    switch (action) {
    case ActDelete: shell_.confirm.open("Eliminare la tabella?", static_cast<int>(Confirm::DeleteTable)); return;
    case ActRow: shell_.showMenu("ROW", {"DELETE", "INSERT", "ADD"}, static_cast<int>(Menu::Row)); return;
    case ActEdit:                                                         // EDIT: a new value of the variable
        shell_.ask.open(std::string(table::variableName(t.funcType)) + " (riga " + std::to_string(row_ + 1) + "):", static_cast<int>(Ask::EditValue));
        return;
    case ActGphCon: case ActGphPlt:
        // GPH-CON / GPH-PLT: GRAPH draws the points of the table (manual 5-35).
        if (cols_.empty()) throw MathError("Math ERROR: nessuna funzione selezionata");
        t.draw = action == ActGphCon ? TableRange::Draw::Connect : TableRange::Draw::Plot;
        t.shown = kParity && t.dual ? t.draw : TableRange::Draw::None;         // T+G: the graph stays above the table
        ctx.open(AppId::Graph);
        return;
    default: break;
    }
    switch (ev.key) {
    case Key::Exe:                                                     // EDIT
        shell_.ask.open(std::string(table::variableName(t.funcType)) + " (riga " + std::to_string(row_ + 1) + "):", static_cast<int>(Ask::EditValue));
        return;
    case Key::Up: row_ = std::max(0, row_ - 1); return;
    case Key::Down: row_ = std::min(rows - 1, row_ + 1); return;
    case Key::PageUp: row_ = std::max(0, row_ - 10); return;
    case Key::PageDown: row_ = std::min(rows - 1, row_ + 10); return;
    case Key::Home: row_ = 0; return;
    case Key::End: row_ = rows - 1; return;
    case Key::Left: col_ = std::max(-1, col_ - 1); return;
    case Key::Right: col_ = std::min(cols - 1, col_ + 1); return;
    case Key::Optn: shell_.showMenu("OPTN", {"LISTMEM (colonna -> List)"}, static_cast<int>(Menu::Optn)); return;
    case Key::AC:                                   // T+G: AC keeps the table active; otherwise nothing to clear
        return;
    case Key::Char:
        // A number typed in the table replaces the variable of the row (the other columns cannot be changed).
        if (!ev.ctrl && (std::isdigit(static_cast<unsigned char>(ev.ch)) || ev.ch == '-' || ev.ch == '.' || ev.ch == '('))
            shell_.ask.open(std::string(table::variableName(t.funcType)) + " (riga " + std::to_string(row_ + 1) + "):", static_cast<int>(Ask::EditValue), ev.ch);
        return;
    default: return;
    }
}

void TableApp::menuChoice(Context& ctx, int tag, int c) {
    TableRange& t = ctx.ws.table;
    const Menu m = static_cast<Menu>(tag);
    switch (m) {
    case Menu::Type: {
        const GraphType type = kTableTypes[std::clamp(c, 0, 2)];
        if (type != t.funcType) { t.funcType = type; t.generated = false; t.rows.clear(); }
        ctx.markDirty(); ctx.ws.graph.projectModified = true;
        return;
    }
    case Menu::Style: case Menu::FormatStyle: case Menu::FormatColor: {
        const auto ls = lines(ctx);
        const Line line = ls[static_cast<std::size_t>(std::clamp(listRow_, 0, static_cast<int>(ls.size()) - 1))];
        GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(line.fn)];
        if (m == Menu::FormatColor) f.color = static_cast<std::uint8_t>(c % GraphColorCount);
        else f.style = static_cast<LineStyle>(c % LineStyleCount);
        ctx.markDirty(); ctx.ws.graph.projectModified = true;
        return;
    }
    case Menu::Format: {
        const auto ls = lines(ctx);
        const Line line = ls[static_cast<std::size_t>(std::clamp(listRow_, 0, static_cast<int>(ls.size()) - 1))];
        const GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(line.fn)];
        if (c == 0) { shell_.showMenu("Line Style", styleItems(), static_cast<int>(Menu::FormatStyle)); shell_.menu.selected = static_cast<int>(f.style) % LineStyleCount; }
        else { shell_.showMenu("Line Color", colorItems(), static_cast<int>(Menu::FormatColor)); shell_.menu.selected = f.color % GraphColorCount; }
        return;
    }
    case Menu::Setup: return;
    case Menu::Row: {
        auto& rows = t.rows;
        if (rows.empty()) return;
        const auto at = rows.begin() + std::clamp(row_, 0, static_cast<int>(rows.size()) - 1);
        if (c == 0) {                                                  // DELETE
            rows.erase(at);
            if (rows.empty()) { t.generated = false; show(Screen::List); }
            row_ = std::min(row_, std::max(0, static_cast<int>(rows.size()) - 1));
        } else {
            // INSERT: a copy of the row above it; ADD: a copy below it (then EDIT changes the value).
            if (rows.size() >= table::MaxRows) throw MathError("Memory ERROR: massimo 999 righe");
            const double v = *at;
            if (c == 1) rows.insert(at, v); else { rows.insert(at + 1, v); ++row_; }
        }
        ctx.markDirty();
        return;
    }
    case Menu::Optn:
        shell_.ask.open("LISTMEM: colonna " + (col_ < 0 ? std::string(table::variableName(t.funcType)) : cols_[static_cast<std::size_t>(col_)].title) + (kParity ? " in List (1-26):" : " in List (1-6):"),
                        static_cast<int>(Ask::ListMem));
        return;
    case Menu::Angle: {
        static const char* const suffix[] = {"\xC2\xB0", "\xCA\xB3", "\xE1\xB5\x8D"};
        editor_.insertSymbol(suffix[std::clamp(c, 0, 2)]);
        return;
    }
    case Menu::None: return;
    }
}

void TableApp::answer(Context& ctx) {
    TableRange& t = ctx.ws.table;
    const Ask a = static_cast<Ask>(shell_.ask.tag());
    const std::string text = shell_.ask.text();
    if (text.empty()) return;
    EvalContext ec;
    ec.memory = &ctx.ws.memory;
    ec.names = &ctx.ws;
    // An illegal value (1/0, undefined) is an error and the original stays (manual 5-34).
    const double v = evaluateReal(*parseExpression(text), ec);
    if (!std::isfinite(v)) throw MathError("Math ERROR: valore non finito");
    if (a == Ask::EditValue) {
        if (row_ < 0 || row_ >= static_cast<int>(t.rows.size())) return;
        t.rows[static_cast<std::size_t>(row_)] = v;
        ctx.markDirty();
        return;
    }
    // LISTMEM (manual 5-35): the column under the cursor into List n.
    if (v != std::floor(v) || v < 1 || v > static_cast<double>(ctx.ws.lists.size()))
        throw MathError("Argument ERROR: List da 1 a " + std::to_string(ctx.ws.lists.size()));
    ctx.ws.checkListLength(static_cast<std::size_t>(v) - 1, t.rows.size());   // lunghezza e budget della scheda
    std::vector<double> values;
    values.reserve(t.rows.size());
    for (int r = 0; r < static_cast<int>(t.rows.size()); ++r) {
        double x;
        if (!cell(ctx, r, col_, x)) throw MathError("Math ERROR: valore non definito alla riga " + std::to_string(r + 1));
        values.push_back(x);
    }
    ctx.ws.setList(static_cast<std::size_t>(v) - 1, std::move(values));
    ctx.markDirty();
    ctx.toast("Copiata in List " + std::to_string(static_cast<int>(v)));
}

// ---------------------------------------------------------------- drawing
void TableApp::drawList(Context& ctx, gfx::Canvas& c) {
    (void)ensure(ctx);
    const auto ls = lines(ctx);
    listRow_ = std::clamp(listRow_, 0, static_cast<int>(ls.size()) - 1);
    const bool editing = current() == Screen::Edit;
    const int rowH = 28, top = ui::ContentTop + 1, panelH = editing ? 72 : 0;
    const int visible = (ui::ContentBottom - top - 16 - panelH) / rowH;
    if (listRow_ < listFirst_) listFirst_ = listRow_;
    if (listRow_ >= listFirst_ + visible) listFirst_ = listRow_ - visible + 1;
    // Table type and variable on the first line (Table Func, Setup Variable).
    const TableRange& tr = ctx.ws.table;
    const std::string head = std::string("Table Func: ") + graphTypeLabel(tr.funcType) + "   " + table::variableName(tr.funcType) + ": " +
                             (tr.variable == TableRange::Variable::List ? "List " + std::to_string(tr.list + 1) : std::string("Range"));
    c.rect(0, top, ui::ScreenW, 16, StatusBg, true);
    ui::text(c, 4, top + 2, head.c_str(), Muted, font::Face::Small);
    for (int k = 0; k < visible && listFirst_ + k < static_cast<int>(ls.size()); ++k) {
        const Line line = ls[static_cast<std::size_t>(listFirst_ + k)];
        const GraphFunction& f = ctx.ws.functions[static_cast<std::size_t>(line.fn)];
        const GraphType t = lineType(ctx, line.fn);
        const bool tabulated = t == tr.funcType;
        const int y = top + 16 + k * rowH, sy = y + rowH / 2;
        if (listFirst_ + k == listRow_) c.rect(0, y, ui::ScreenW, rowH, SelectSoft, true);
        c.rect(2, sy - 7, 3, 14, lineColor(f.color), true);
        const std::string p = prefix(t, line.fn, line.sub), rel = relation(t);
        const int pw = font::measure(font::Face::Medium, p.c_str()).width, rw = font::measure(font::Face::Medium, rel.c_str()).width;
        const std::uint16_t ink = tabulated || f.empty() ? Ink : Muted;
        ui::text(c, 10, sy - 8, p.c_str(), ink);
        const bool on = f.selected && f.defined() && tabulated;
        if (on) c.rect(10 + pw, sy - 9, rw + 2, 18, Accent, true);    // highlighted "=": in the table
        ui::text(c, 11 + pw, sy - 8, rel.c_str(), on ? 0xFFFF : ink);
        const std::string& text = line.sub ? f.expr2 : f.expr;
        if (!text.empty()) {
            NaturalEditor view;
            try { view.setExpression(text); } catch (...) { view.clear(); view.insertText("?"); }
            const auto sz = math::measure(view.root());
            const int ex = 16 + pw + rw;
            auto l = math::layout(view.root(), ex, sy - sz.height / 2 + sz.baseline, ui::ScreenW - ex - 4, rowH);
            math::draw(c, l, ink, Cursor, Placeholder);
            if (tabulated && f.defined() && !engine_.error(static_cast<std::size_t>(line.fn)).empty())
                ui::textRight(c, ui::ScreenW - 3, y + 1, "ERROR", Error, font::Face::Small);
        }
        c.hLine(0, y + rowH - 1, ui::ScreenW, Grid);
    }
    ui::scrollBar(c, ui::ScreenW - 3, top + 16, visible * rowH, static_cast<int>(ls.size()), visible, listFirst_);
    if (editing) {
        const int ey = ui::ContentBottom - panelH;
        c.rect(0, ey, ui::ScreenW, panelH, StatusBg, true);
        c.hLine(0, ey, ui::ScreenW, Faint);
        const GraphType t = lineType(ctx, editFn_);
        ui::text(c, 4, ey + 4, (prefix(t, editFn_, editSub_) + relation(t)).c_str(), Accent, font::Face::Small);
        const math::CursorTarget cur{editor_.activeRowPtr(), editor_.cursorIndex()};
        const auto sz = math::measure(editor_.root());
        auto l = math::layout(editor_.root(), 6, ey + 20 + sz.baseline, ui::ScreenW - 12, panelH - 22, math::Align::Left, &cur);
        math::draw(c, l, Ink, Cursor, Placeholder);
        const char* keys[6] = {"a/b", "\xE2\x88\x9A\xE2\x96\xA1", "\xE2\x96\xA1^", t == GraphType::Polar ? "\xCE\xB8" : t == GraphType::Param ? "T" : "X", "|\xE2\x96\xA1|", nullptr};
        ui::softKeys(c, keys);
        return;
    }
    shell_.fkeys.set(&kListMenu);
    shell_.fkeys.draw(c, false);
}

void TableApp::drawTable(Context& ctx, gfx::Canvas& c) {
    const TableRange& t = ctx.ws.table;
    const int bottom = ui::ContentBottom;
    // v1.18.0, T+G (manual 5-36): graph in the main screen (above), table in the sub-screen.
    const int top = kParity && t.dual ? graphgeo::SubTop : ui::ContentTop + 1;
    if (!ensure(ctx)) {
        ui::textCenter(c, ui::ScreenW / 2, 120, buildError_.c_str(), Error, font::Face::Small);
        shell_.fkeys.set(&kErrorMenu);
        shell_.fkeys.draw(c, false);
        return;
    }
    if (kParity && t.dual) {
        const graph::Viewport vp = graphview::viewport(ctx.ws.view, graphview::Pane::Main);
        if (t.shown != TableRange::Draw::None) {
            // The graph of the last GPH-CON / GPH-PLT stays drawn while the table is active (5-37).
            c.setClip(graphview::paneRect(graphview::Pane::Main));
            graphview::drawFrame(c, vp, ctx.ws.graph.settings);
            for (const auto& p : engine_.plots()) {
                if (p.type != t.funcType || p.pasted || p.variant != 0) continue;
                graph::Curve curve;
                graphview::tableCurve(engine_, p, t.rows, vp, t.shown == TableRange::Draw::Connect, curve);
                graphview::drawCurve(c, curve.xy, graphview::penFor(p.style, false), lineColor(p.color));
            }
            c.resetClip();
        }
        graphview::drawSeparator(c);
    }
    graphview::TableData d{&engine_, &cols_, &t.rows, t.funcType, ctx.ws.settings.display};
    graphview::TableCursor cur{row_, col_, firstRow_, firstCol_};
    graphview::drawTable(c, top, bottom, d, cur, true);
    row_ = cur.row; col_ = cur.col; firstRow_ = cur.firstRow; firstCol_ = cur.firstCol;
    shell_.fkeys.set(&kTableMenu);
    shell_.fkeys.draw(c, false);
}

void TableApp::draw(Context& ctx, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "TABLE");
    const int top = ui::ContentTop + 1;
    switch (current()) {
    case Screen::List: case Screen::Edit: drawList(ctx, c); break;
    case Screen::Table: drawTable(ctx, c); break;
    case Screen::Set: case Screen::Setup: {
        const bool set = current() == Screen::Set;
        drawFormScreen(c, set ? std::string("Table Setting (") + table::variableName(ctx.ws.table.funcType) + ")" : std::string("SET UP (Table)"),
                       form_, set ? 60 : 80, nullptr);
        if (set && ctx.ws.table.variable == TableRange::Variable::List)
            ui::text(c, 6, top + 112, ("Variable = List " + std::to_string(ctx.ws.table.list + 1) + ": il range non e' usato").c_str(), Muted, font::Face::Small);
        shell_.fkeys.set(set ? &kSetMenu : &kSetupMenu);
        shell_.fkeys.draw(c, false);
        break;
    }
    }
    shell_.drawModals(c);
}
} // namespace fx::app
