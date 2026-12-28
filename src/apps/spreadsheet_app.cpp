// SPREADSHEET (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base.
// v1.29.0: parita' con il capitolo 9 della fx-CG50 (descrizione del
// comportamento, nessun codice, testo o grafica copiati); voci SS-01…SS-138 di
// docs/reports/ANALISI_FONTI_v1.29.0.md. In questo file i tasti della griglia:
//  * barra FILE, EDIT, DELETE, INSERT, CLEAR ▶ GRAPH, CALC, STORE, RECALL, CONDIT;
//    durante l'immissione GRAB, $, :, If, CELL, RELATNL;
//  * selezione: SHIFT 8 (CLIP), ← dalla colonna A (riga), ↑ dalla riga 1
//    (colonna), ancora ← o ↑ (tutto), JUMP;
//  * SHIFT 5 FORMAT, CONDIT, GRAPH e CALC (schermate di StatisticsApp con i dati
//    delle celle: CellSource in spreadsheet_forms.cpp);
//  * i lavori (ricalcolo, PASTE, SEQ, SORT, CSV…) sono step::Task: la tastiera
//    risponde, AC li interrompe.
// Moduli, file, Auto Save, STORE e RECALL: spreadsheet_forms.cpp; disegno:
// spreadsheet_view.cpp; il nucleo e' fx::sheet.
#include "spreadsheet_ui.hpp"
#include <algorithm>
#include <cctype>

namespace fx::app {
using namespace ui::theme;
using namespace sheetui;

namespace {
#define MID "\xC2\xB7"
#define UP "\xE2\x86\x91"
#define DOWN "\xE2\x86\x93"
#define LEFT "\xE2\x86\x90"
#define RIGHT "\xE2\x86\x92"
#define LE "\xE2\x89\xA4"
#define GE "\xE2\x89\xA5"
#define NE "\xE2\x89\xA0"
// ---- barre F1-F6 (9-2, 9-3)
const FKeyPage kCsvPage{{{"LOAD", ActCsvLoad}, {"SAVE" MID "AS", ActCsvSave}, {"SET", ActCsvSet}, {}, {}, {}}};
const FKeyMenu kCsvMenu{&kCsvPage, 1, nullptr};
const FKeyPage kFilePage{{{"NEW", ActNew}, {"OPEN", ActOpen}, {"SAVE" MID "AS", ActSaveAs}, {"RECALCS", ActRecalc}, {"CSV", -1, &kCsvMenu}, {}}};
const FKeyMenu kFileMenu{&kFilePage, 1, nullptr};
const FKeyPage kStripFilePage{{{}, {"OPEN", ActOpen}, {"SAVE" MID "AS", ActSaveAs}, {"RECALCS", ActRecalc}, {"CSV", -1, &kCsvMenu}, {}}};
const FKeyMenu kStripFileMenu{&kStripFilePage, 1, nullptr};      // striscia di eActivity: niente NEW (A8)
const FKeyPage kJumpPage{{{"GO", ActGo}, {"TOP" UP, ActTop}, {"TOP" LEFT, ActLeftmost}, {"BTM" DOWN, ActBottom}, {"BTM" RIGHT, ActRightmost}, {}}};
const FKeyMenu kJumpMenu{&kJumpPage, 1, nullptr};
const FKeyPage kEditPages[] = {{{{"CUT", ActCut}, {"COPY", ActCopy}, {"CELL", ActCell}, {"JUMP", -1, &kJumpMenu}, {"SEQ", ActSeq}, {}}},
                               {{{"FILL", ActFill}, {"SORTASC", ActSortAsc}, {"SORTDES", ActSortDes}, {}, {}, {}}}};
const FKeyMenu kEditMenu{kEditPages, 2, nullptr};
const FKeyPage kPastePages[] = {{{{"PASTE", ActPaste}, {"COPY", ActCopy}, {"CELL", ActCell}, {"JUMP", -1, &kJumpMenu}, {"SEQ", ActSeq}, {}}},
                                {{{"FILL", ActFill}, {"SORTASC", ActSortAsc}, {"SORTDES", ActSortDes}, {}, {}, {}}}};
const FKeyMenu kPasteMenu{kPastePages, 2, nullptr};
const FKeyPage kDeletePage{{{"ROW", ActDelRow}, {"COLUMN", ActDelCol}, {"ALL", ActDelAll}, {}, {}, {}}};
const FKeyMenu kDeleteMenu{&kDeletePage, 1, nullptr};
const FKeyPage kInsertPage{{{"ROW", ActInsRow}, {"COLUMN", ActInsCol}, {}, {}, {}, {}}};
const FKeyMenu kInsertMenu{&kInsertPage, 1, nullptr};
const FKeyPage kClearPage{{{"CONTENT", ActClrContent}, {"FORMAT", ActClrFormat}, {"ALL", ActClrAll}, {}, {}, {}}};
const FKeyMenu kClearMenu{&kClearPage, 1, nullptr};
const FKeyPage kStorePage{{{"VAR", ActStoreVar}, {"LIST", ActStoreList}, {"FILE", ActStoreFile}, {"MAT", ActStoreMat}, {"VCT", ActStoreVct}, {}}};
const FKeyMenu kStoreMenu{&kStorePage, 1, nullptr};
const FKeyPage kRecallPage{{{"LIST", ActRecallList}, {"FILE", ActRecallFile}, {"MAT", ActRecallMat}, {"VCT", ActRecallVct}, {}, {}}};
const FKeyMenu kRecallMenu{&kRecallPage, 1, nullptr};
#define SECOND_PAGE {{{"GRAPH", -1, &kStatGraphMenu}, {"CALC", -1, &kStatCalcMenu}, {"STORE", -1, &kStoreMenu}, {"RECALL", -1, &kRecallMenu}, {"CONDIT", ActCondit}, {}}}
#define MAIN_BAR(name, file, edit)                                                                                                                     \
    const FKeyPage name##Pages[] = {{{{"FILE", -1, &file}, {"EDIT", -1, &edit}, {"DELETE", -1, &kDeleteMenu}, {"INSERT", -1, &kInsertMenu},            \
                                      {"CLEAR", -1, &kClearMenu}, {}}}, SECOND_PAGE};                                                                   \
    const FKeyMenu name{name##Pages, 2, nullptr};
MAIN_BAR(kMain, kFileMenu, kEditMenu)
MAIN_BAR(kMainPaste, kFileMenu, kPasteMenu)
MAIN_BAR(kStrip, kStripFileMenu, kEditMenu)
MAIN_BAR(kStripPaste, kStripFileMenu, kPasteMenu)
// Con righe, colonne o tutto il foglio selezionato (9-6): niente FILE, DELETE e INSERT agiscono subito.
#define WHOLE_BAR(name, edit)                                                                                                                          \
    const FKeyPage name##Pages[] = {{{{}, {"EDIT", -1, &edit}, {"DELETE", ActDelWhole}, {"INSERT", ActInsWhole}, {"CLEAR", -1, &kClearMenu}, {}}},     \
                                    SECOND_PAGE};                                                                                                      \
    const FKeyMenu name{name##Pages, 2, nullptr};
WHOLE_BAR(kWhole, kEditMenu)
WHOLE_BAR(kWholePaste, kPasteMenu)
// immissione
const FKeyPage kCellPage{{{"Min", ActMin}, {"Max", ActMax}, {"Mean", ActMean}, {"Med", ActMed}, {"Sum", ActSum}, {"Prod", ActProd}}};
const FKeyMenu kCellMenu{&kCellPage, 1, nullptr};
const FKeyPage kRelPage{{{"=", ActEq}, {NE, ActNe}, {">", ActGt}, {"<", ActLt}, {GE, ActGe}, {LE, ActLe}}};
const FKeyMenu kRelMenu{&kRelPage, 1, nullptr};
const FKeyPage kEntryPage{{{"GRAB", ActGrab}, {"$", ActDollar}, {":", ActColon}, {"If", ActIf}, {"CELL", -1, &kCellMenu}, {"RELATNL", -1, &kRelMenu}}};
const FKeyMenu kEntryBar{&kEntryPage, 1, nullptr};
const FKeyPage kTypePage{{{"$", ActDollar}, {"ERROR", ActError}, {"BLANK", ActBlank}, {"And", ActAnd}, {"Or", ActOr}, {}}};
const FKeyMenu kTypeMenu{&kTypePage, 1, nullptr};
const FKeyPage kExprPage{{{"GRAB", ActGrab}, {"TYPE", -1, &kTypeMenu}, {":", ActColon}, {"If", ActIf}, {"CELL", -1, &kCellMenu}, {"RELATNL", -1, &kRelMenu}}};
const FKeyMenu kExprBar{&kExprPage, 1, nullptr};                   // Expression di CONDIT (9-24)
const FKeyPage kGrabPage{{{"SET", ActSet}, {"GO", ActGo}, {"TOP" UP, ActTop}, {"TOP" LEFT, ActLeftmost}, {"BTM" DOWN, ActBottom}, {"BTM" RIGHT, ActRightmost}}};
const FKeyMenu kGrabBar{&kGrabPage, 1, nullptr};
// CONDIT (9-22…9-24); "□" e' il valore, V1 e V2 i due limiti
const FKeyPage kCondPage{{{"COND1", ActCond1}, {"COND2", ActCond2}, {}, {}, {}, {}}};
const FKeyMenu kCondBar{&kCondPage, 1, nullptr};
const FKeyPage kCondTypePage{{{"CELLVAL", ActCellVal}, {"EXPRESS", ActExpress}, {}, {}, {}, {}}};
const FKeyMenu kCondTypeBar{&kCondTypePage, 1, nullptr};
#define BOX "\xE2\x96\xA1"
#define OP(o) (ActOp + static_cast<int>(sheet::CondOp::o))
const FKeyPage kOpPages[] = {{{{"V1" LE "C" LE "V2", OP(Between)}, {"<V1,V2<", OP(Outside)}, {"C=" BOX, OP(Equal)}, {"C" NE BOX, OP(NotEqual)}, {"C>" BOX, OP(Greater)}, {}}},
                             {{{"C<" BOX, OP(Less)}, {"C" GE BOX, OP(GreaterEq)}, {"C" LE BOX, OP(LessEq)}, {}, {}, {}}}};
const FKeyMenu kOpBar{kOpPages, 2, nullptr};
const FKeyPage kValuePage{{{}, {"ERROR", ActValError}, {"BLANK", ActValBlank}, {}, {}, {}}};
const FKeyMenu kValueBar{&kValuePage, 1, nullptr};
const FKeyPage kFormatPage{{{"SETFORM", ActSetForm}, {"NOFORM", ActNoForm}, {}, {}, {}, {}}};
const FKeyMenu kFormatBar{&kFormatPage, 1, nullptr};
const FKeyPage kEmptyPage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kEmptyBar{&kEmptyPage, 1, nullptr};
const FKeyPage kExePage{{{}, {}, {}, {}, {}, {"EXE", ActSet}}};
const FKeyMenu kExeBar{&kExePage, 1, nullptr};
const FKeyPage kListPage{{{"DELETE", ActDelRow}, {}, {}, {}, {}, {}}};
const FKeyMenu kListBar{&kListPage, 1, nullptr};                   // FILE › OPEN: F1 DELETE (9-4)

const FKeyMenu* barOf(Context& ctx, const View& v) {
    if (v.files.active()) return v.files.purpose() == TypedFileMenu::Purpose::Open ? &kListBar : &kEmptyBar;
    if (v.csv.active() || v.format.open) return &kEmptyBar;
    if (v.editing) return v.grab ? &kGrabBar : v.target == Target::Expression ? &kExprBar : &kEntryBar;
    if (v.screen == sheetui::Screen::Form) return v.formKind == FormKind::Setup || v.formKind == FormKind::CsvSet ? &kEmptyBar : &kExeBar;
    if (v.screen == sheetui::Screen::Condition) {
        const sheet::Condition& c = v.cond[static_cast<std::size_t>(v.condIndex)];
        switch (conditionRows(v)[static_cast<std::size_t>(v.condRow)]) {
        case CondRow::Number: return &kCondBar;
        case CondRow::Type: return &kCondTypeBar;
        case CondRow::Expre: return c.expression ? &kEmptyBar : &kOpBar;
        case CondRow::Value: return c.op == sheet::CondOp::Equal || c.op == sheet::CondOp::NotEqual ? &kValueBar : &kEmptyBar;
        case CondRow::Format: return &kFormatBar;
        default: return &kEmptyBar;
        }
    }
    if (v.sel != Sel::Cell) return v.pasting ? &kWholePaste : &kWhole;
    if (inStrip(ctx)) return v.pasting ? &kStripPaste : &kStrip;
    return v.pasting ? &kMainPaste : &kMain;
}
void refreshBar(Context& ctx, View& v) {
    const FKeyMenu* want = barOf(ctx, v);
    if (v.bar == want) return;
    v.bar = want;
    v.shell.fkeys.set(want);
}
// Dopo COPY e CUT la barra resta su EDIT, con PASTE al posto di CUT (9-14).
void reopenEdit(Context& ctx, View& v) {
    refreshBar(ctx, v);
    KeyEvent f2;
    f2.key = Key::F2;
    if (!v.shell.fkeys.inSubmenu()) (void)v.shell.fkeys.key(f2, false);
}
void rootBar(View& v) { v.bar = nullptr; }                         // torna alla radice al prossimo refreshBar

std::vector<Ref> visibleCells(const sheet::State& s) {
    std::vector<Ref> out;
    for (int r = 0; r < VisibleRows && s.top + r <= sheet::Rows; ++r)
        for (int c = 0; c < VisibleCols && s.left + c < sheet::Columns; ++c) out.push_back(Ref{s.left + c, s.top + r});
    return out;
}
} // namespace

// ================================================================ funzioni comuni
namespace sheetui {
bool inStrip(Context& ctx) { return ctx.inStrip(AppId::Spreadsheet); }
Block selection(const View& v, const sheet::State& s) {
    const Ref a = v.clipping ? v.anchor : s.cursor, b = s.cursor;
    switch (v.sel) {
    case Sel::Rows: return Block{Ref{0, std::min(a.row, b.row)}, Ref{sheet::Columns - 1, std::max(a.row, b.row)}};
    case Sel::Columns: return Block{Ref{std::min(a.col, b.col), 1}, Ref{std::max(a.col, b.col), sheet::Rows}};
    case Sel::All: return Block{Ref{0, 1}, Ref{sheet::Columns - 1, sheet::Rows}};
    default: return Block{Ref{std::min(a.col, b.col), std::min(a.row, b.row)}, Ref{std::max(a.col, b.col), std::max(a.row, b.row)}};
    }
}
std::string stemOf(const sheet::State& s) { return s.file.empty() ? std::string(sheet::DefaultName) : TypedFileMenu::stem(s.file); }
void clearSelection(View& v) { v.sel = Sel::Cell; v.clipping = false; }
void showCell(int& top, int& left, Ref r) {
    if (r.row < top) top = r.row;
    if (r.row >= top + VisibleRows) top = r.row - VisibleRows + 1;
    if (r.col < left) left = r.col;
    if (r.col >= left + VisibleCols) left = r.col - VisibleCols + 1;
    top = std::clamp(top, 1, sheet::Rows - VisibleRows + 1);
    left = std::clamp(left, 0, sheet::Columns - VisibleCols);
}

// ---------------------------------------------------------------- lavori a passi
void stopWork(View& v) {
    if (v.runner.running()) {
        if (!v.modalJob) v.recalcAgain = true;
        (void)v.runner.interrupt();
    }
    v.runner.reset();
    v.task.reset();
    v.done = {};
    v.modalJob = v.waiting = false;
    v.shownTask.reset();
    v.shownDirty = true;
}
bool afterRecalc(View& v, std::function<void()> then) {
    if (!v.runner.running() || v.modalJob) return false;
    v.modalJob = v.waiting = true;
    v.done = [before = std::move(v.done), then = std::move(then)] { if (before) before(); then(); };
    return true;
}
void run(Context& ctx, View& v, std::unique_ptr<step::Task> task, std::string name, std::function<void()> done) {
    stopWork(v);
    v.task = std::move(task);
    v.done = std::move(done);
    v.modalJob = true;
    v.jobName = std::move(name);
    v.runner.start(*v.task, step::Runner::Config{200, 25});
    (void)ctx;
}
bool pump(Context& ctx, View& v) {
    if (!v.runner.running()) return false;
    const auto clock = [&ctx] { return ctx.now(); };
    bool failed = true;
    try {
        (void)v.runner.tick(clock);
        failed = false;
    } catch (...) {
        const bool again = v.recalcAgain;
        stopWork(v);
        v.recalcAgain = false;
        if (again && st(ctx).autoCalc) recalc(ctx, v, {}, false);
        throw;
    }
    (void)failed;
    if (v.runner.running()) return true;
    // Finito: il lavoro resta vivo finche' `done` non l'ha applicato.
    const std::unique_ptr<step::Task> task = std::move(v.task);
    const std::function<void()> done = std::move(v.done);
    const bool modal = v.modalJob;
    v.runner.reset();
    v.done = {};
    v.modalJob = v.waiting = false;
    v.shownDirty = true;
    const bool again = modal && v.recalcAgain;
    if (modal) v.recalcAgain = false;
    try {
        if (done) done();
    } catch (...) {
        if (again && !v.runner.running() && st(ctx).autoCalc) recalc(ctx, v, {}, false);
        throw;
    }
    if (again && !v.runner.running() && st(ctx).autoCalc) recalc(ctx, v, {}, false);
    return true;
}
void recalc(Context& ctx, View& v, std::vector<Ref> only, bool announce, bool manual) {
    stopWork(v);
    v.recalcAgain = false;
    ctx.ws.apply();
    const bool limited = !only.empty();
    auto task = std::make_unique<sheet::Recalc>(st(ctx).sheet, ctx.ws.evalContext(), visibleCells(st(ctx)), std::move(only));
    const sheet::Recalc* r = task.get();
    v.task = std::move(task);
    v.jobName = "RECALCS";
    v.done = [&ctx, &v, r, announce, manual, limited] {
        const std::size_t before = limited ? 0 : v.circular;
        if (!limited) v.circular = r->circular();
        if (manual) touched(ctx, v);                               // i valori ricalcolati a mano vanno nel file
        if (announce && r->circular() > before) throw MathError(std::string(sheet::CircularError) + ": una formula cita se stessa");
    };
    v.runner.start(*v.task, step::Runner::Config{200, 25});
}
void touched(Context& ctx, View& v) {
    ++v.revision;
    st(ctx).unsaved = !inStrip(ctx);
    v.shownDirty = true;
    ctx.markDirty();
}
void changed(Context& ctx, View& v, std::vector<Ref> formulas, bool all) {
    touched(ctx, v);
    if (all || st(ctx).autoCalc) recalc(ctx, v, {}, true);
    else if (!formulas.empty()) recalc(ctx, v, std::move(formulas), true);
}
void edit(Context& ctx, View& v, std::unique_ptr<sheet::EditTask> task, const char* name, bool all, std::function<void()> after) {
    sheet::EditTask* t = task.get();
    run(ctx, v, std::move(task), name, [&ctx, &v, t, all, after = std::move(after)] {
        std::vector<Ref> formulas = t->formulas();
        t->apply();
        if (after) after();
        changed(ctx, v, std::move(formulas), all);
    });
}
} // namespace sheetui

// ================================================================ immissione
namespace {
void startEntry(Context& ctx, View& v, Target target, const std::string& text, const char* first) {
    v.editing = true;
    v.target = target;
    v.grab = v.grabClip = false;
    v.original = text;
    if (first) { v.edit.clear(); v.edit.insert(first); }
    else {                                                         // EDIT › CELL: cursore di testo all'inizio (9-8)
        v.edit.set(text);
        KeyEvent home;
        home.key = Key::Home;
        (void)v.edit.key(home);
    }
    (void)ctx;
}
void endEntry(View& v) { v.editing = v.grab = v.grabClip = false; rootBar(v); }
void startCell(Context& ctx, View& v, const char* first) {
    clearSelection(v);
    const sheet::Cell* c = st(ctx).sheet.cell(st(ctx).cursor);
    startEntry(ctx, v, Target::Cell, c ? sheet::editText(*c) : std::string(), first);
}
// Conferma dell'immissione: un errore lascia la casella aperta (SS-13).
void commit(Context& ctx, View& v, int dc, int dr) {
    sheet::State& s = st(ctx);
    const std::string text = v.edit.text();
    ctx.ws.apply();
    // Una costante si fissa adesso: se cita delle celle servono i loro valori nuovi.
    const bool constant = v.target != Target::Expression && !text.empty() && text[0] != '=' && text[0] != '"' && text != v.original;
    if (constant && !sheet::references(text).empty() && afterRecalc(v, [&ctx, &v, dc, dr] { commit(ctx, v, dc, dr); })) return;
    if (v.target == Target::Cell) {
        const Ref at = s.cursor;
        const bool same = text == v.original;                      // un numero non toccato tiene tutte le cifre (Q1)
        if (!same) { stopWork(v); sheet::enter(s.sheet, at, text, ctx.ws.evalContext()); }
        endEntry(v);
        s.cursor.col = std::clamp(at.col + dc, 0, sheet::Columns - 1);
        s.cursor.row = std::clamp(at.row + dr, 1, sheet::Rows);
        showCell(s.top, s.left, s.cursor);
        if (same) return;
        const sheet::Cell* c = s.sheet.cell(at);
        changed(ctx, v, c && c->kind == sheet::Kind::Formula ? std::vector<Ref>{at} : std::vector<Ref>{});
        return;
    }
    sheet::Condition& c = v.cond[static_cast<std::size_t>(v.condIndex)];
    if (v.target == Target::Expression) {
        if (!text.empty()) sheet::checkCondition(text);
        c.expr = sheet::toRelative(text, v.condBlock.a);
    } else {
        if (text.empty()) throw SyntaxError("Syntax ERROR: valore mancante");
        sheet::checkExpression(text);
        const double x = sheet::Evaluator(s.sheet, ctx.ws.evalContext()).evaluate(text);   // V1, V2 e Value sono valori (9-24)
        if (v.target == Target::V1) { c.v1 = x; c.has1 = true; }
        else if (v.target == Target::V2) { c.v2 = x; c.has2 = true; }
        else { c.value = x; c.kind = sheet::CondValue::Number; }
    }
    v.condDirty |= static_cast<std::uint8_t>(1u << v.condIndex);
    endEntry(v);
    v.condRow = std::min(v.condRow + 1, static_cast<int>(conditionRows(v).size()) - 1);
}
void openItems(Context& ctx, View& v, bool vars) {                  // OPTN: CATALOG, VARS: variabili e liste
    v.items = vars ? varsItems(ctx) : shellCatalog();
    std::vector<std::string> names;
    names.reserve(v.items.size());
    for (const VarsItem& i : v.items) names.push_back(i.label);
    v.shell.showMenu(vars ? "VARS" : "CATALOG", std::move(names), vars ? MenuVars : MenuCatalog);
}
void jump(Ref& r, int action) {
    switch (action) {
    case ActTop: r.row = 1; break;
    case ActLeftmost: r.col = 0; break;
    case ActBottom: r.row = sheet::Rows; break;
    case ActRightmost: r.col = sheet::Columns - 1; break;
    default: break;
    }
}
const char* insertText(int action) {
    switch (action) {
    case ActDollar: return "$";
    case ActColon: return ":";
    case ActIf: return "CellIf(";
    case ActMin: return "CellMin(";
    case ActMax: return "CellMax(";
    case ActMean: return "CellMean(";
    case ActMed: return "CellMedian(";
    case ActSum: return "CellSum(";
    case ActProd: return "CellProd(";
    case ActEq: return "=";
    case ActNe: return NE;
    case ActGt: return ">";
    case ActLt: return "<";
    case ActGe: return GE;
    case ActLe: return LE;
    case ActError: return "ERROR";
    case ActBlank: return "BLANK";
    case ActAnd: return " And ";
    case ActOr: return " Or ";
    default: return nullptr;
    }
}
void startGrab(Context& ctx, View& v) {                             // 9-11: il cursore sceglie una cella
    const sheet::State& s = st(ctx);
    v.grab = true;
    v.grabClip = false;
    v.grabCursor = v.target == Target::Cell ? s.cursor : v.condBlock.a;
    v.grabTop = s.top;
    v.grabLeft = s.left;
    showCell(v.grabTop, v.grabLeft, v.grabCursor);
}
Block grabbed(const View& v) { return v.grabClip ? Block{v.grabAnchor, v.grabCursor} : Block{v.grabCursor, v.grabCursor}; }
void grabKey(Context& ctx, View& v, const KeyEvent& ev) {
    if (ctx.shift() && ev.isChar('8')) { if (!v.grabClip) { v.grabClip = true; v.grabAnchor = v.grabCursor; } return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) { if (v.grabClip) v.grabClip = false; else v.grab = false; return; }
    const int a = ev.is(Key::Exe) ? static_cast<int>(ActSet) : v.shell.fkeys.key(ev, false);
    if (a == ActSet) { v.edit.insert(sheet::blockName(grabbed(v))); v.grab = v.grabClip = false; return; }
    if (a == ActGo) { v.asking = true; v.ask.clear(); return; }
    jump(v.grabCursor, a);
    if (ev.is(Key::Left)) --v.grabCursor.col;
    if (ev.is(Key::Right)) ++v.grabCursor.col;
    if (ev.is(Key::Up)) --v.grabCursor.row;
    if (ev.is(Key::Down)) ++v.grabCursor.row;
    if (ev.is(Key::PageUp)) v.grabCursor.row -= VisibleRows;
    if (ev.is(Key::PageDown)) v.grabCursor.row += VisibleRows;
    v.grabCursor.col = std::clamp(v.grabCursor.col, 0, sheet::Columns - 1);
    v.grabCursor.row = std::clamp(v.grabCursor.row, 1, sheet::Rows);
    showCell(v.grabTop, v.grabLeft, v.grabCursor);
}
void entryKey(Context& ctx, View& v, const KeyEvent& ev) {
    if (ev.is(Key::Exe)) {
        const bool right = st(ctx).moveRight;                      // Move (1-37)
        commit(ctx, v, right ? 1 : 0, right ? 0 : 1);
        return;
    }
    if (v.target == Target::Cell && (ev.is(Key::Up) || ev.is(Key::Down))) { commit(ctx, v, 0, ev.is(Key::Up) ? -1 : 1); return; }
    if (ev.is(Key::Optn)) { openItems(ctx, v, false); return; }
    if (ev.is(Key::Vars)) { openItems(ctx, v, true); return; }
    const int a = v.shell.fkeys.key(ev, false);
    if (a == FKeyBar::Handled) return;
    if (a == ActGrab) { startGrab(ctx, v); return; }
    if (const char* t = insertText(a)) { v.edit.insert(t); rootBar(v); return; }
    if (ev.is(Key::Exit)) { endEntry(v); return; }                 // la cella resta com'era (9-8)
    if (ev.is(Key::Store)) return;                                 // niente assegnazioni in una cella
    (void)v.edit.key(ev);
}

// ================================================================ griglia
void moveCursor(View& v, sheet::State& s, int dc, int dr) {
    if (v.clipping) {
        if (v.sel == Sel::Rows) dc = 0;
        if (v.sel == Sel::Columns) dr = 0;
        if (v.sel == Sel::All) dc = dr = 0;
    } else {
        switch (v.sel) {
        case Sel::Cell:
            if (dc < 0 && s.cursor.col == 0) { v.sel = Sel::Rows; return; }              // 9-6
            if (dr < 0 && s.cursor.row == 1) { v.sel = Sel::Columns; return; }
            break;
        case Sel::Rows:
            if (dc < 0) { v.sel = Sel::All; return; }
            if (dc > 0) { v.sel = Sel::Cell; return; }
            break;
        case Sel::Columns:
            if (dr < 0) { v.sel = Sel::All; return; }
            if (dr > 0) { v.sel = Sel::Cell; return; }
            break;
        case Sel::All:
            if (dc > 0 || dr > 0) { v.sel = Sel::Cell; s.cursor = Ref{0, 1}; showCell(s.top, s.left, s.cursor); }
            return;
        }
    }
    s.cursor.col = std::clamp(s.cursor.col + dc, 0, sheet::Columns - 1);
    s.cursor.row = std::clamp(s.cursor.row + dr, 1, sheet::Rows);
    showCell(s.top, s.left, s.cursor);
}
void structure(Context& ctx, View& v, bool rows, bool insert) {
    sheet::State& s = st(ctx);
    const Block b = selection(v, s);
    const sheet::Structure x{rows, insert, rows ? b.r0() : b.c0() + 1, rows ? b.rows() : b.columns()};
    rootBar(v);
    stopWork(v);
    edit(ctx, v, std::make_unique<sheet::StructureTask>(s.sheet, x), insert ? "INSERT" : "DELETE", false, [&ctx, &v, x, b] {
        sheet::State& t = st(ctx);
        sheet::restructureRanges(t.stat, x);
        clearSelection(v);
        v.pasting = false;                                         // il blocco di CUT o COPY non e' piu' dov'era
        v.clip = sheet::Clipboard{};
        v.statFilled = false;
        t.cursor = Ref{x.rows ? t.cursor.col : b.c0(), x.rows ? b.r0() : t.cursor.row};
        showCell(t.top, t.left, t.cursor);
    });
}
void blockEdit(Context& ctx, View& v, const sheet::BlockEdit& e, const char* name) {
    stopWork(v);
    edit(ctx, v, std::make_unique<sheet::BlockTask>(st(ctx).sheet, selection(v, st(ctx)), e), name);
}
void openFormat(Context& ctx, View& v, bool condition, const sheet::Format& f) {
    v.format = FormatDialog{};
    v.format.open = true;
    v.format.condition = condition;
    v.format.value = f;
    (void)ctx;
}
void openCondition(Context& ctx, View& v) {
    const sheet::State& s = st(ctx);
    v.condBlock = selection(v, s);
    const sheet::CondSet* c = s.sheet.conditions(v.condBlock.a);    // quelle della prima cella dell'intervallo
    v.cond = c ? *c : sheet::CondSet{};
    v.condIndex = v.condRow = 0;
    v.condDirty = 0;
    v.screen = sheetui::Screen::Condition;
}
void openStat(Context& ctx, View& v, int action) {
    if (afterRecalc(v, [&ctx, &v, action] { openStat(ctx, v, action); })) return;
    sheet::State& s = st(ctx);
    const Block b = selection(v, s);
    if (!b.single() && !(v.statFilled && v.statBlock == b)) {       // 9-28, 9-30: intervalli dalla selezione nuova (Q19)
        sheet::autoGraphRanges(s.stat, b);
        sheet::autoCalcRanges(s.stat, b);
        v.statBlock = b;
        v.statFilled = true;
        touched(ctx, v);
    }
    ctx.ws.apply();
    v.source = std::make_unique<CellSource>(ctx, s, [&ctx, &v] { touched(ctx, v); });
    v.stat.host(ctx, v.source.get());
    v.screen = sheetui::Screen::Stat;
    rootBar(v);
    v.stat.hostAction(ctx, action);
}
void closeStatIfIdle(Context& ctx, View& v) {
    if (v.screen != sheetui::Screen::Stat || !v.stat.hostIdle()) return;
    v.source->store();
    v.stat.leave(ctx);
    v.source.reset();
    v.screen = sheetui::Screen::Grid;
}
void clip(Context& ctx, View& v, bool cut) {
    const sheet::State& s = st(ctx);
    sheet::copyBlock(s.sheet, selection(v, s), cut, v.clip);
    v.pasting = true;
    clearSelection(v);
    reopenEdit(ctx, v);
}
void paste(Context& ctx, View& v) {
    sheet::State& s = st(ctx);
    const bool cut = v.clip.cut;
    stopWork(v);
    edit(ctx, v, std::make_unique<sheet::PasteTask>(s.sheet, v.clip, selection(v, s).a), "PASTE", cut, [&ctx, &v, cut] {   // CUT: ricalcola tutto (9-15)
        if (cut) { v.pasting = false; v.clip = sheet::Clipboard{}; }
        clearSelection(v);
        if (!cut) reopenEdit(ctx, v);
    });
}
void gridAction(Context& ctx, View& v, int a) {
    sheet::State& s = st(ctx);
    if (isStatAction(a) && v.shell.fkeys.inSubmenu()) { openStat(ctx, v, a); return; }
    sheet::BlockEdit e;
    switch (a) {
    case ActNew: case ActOpen: case ActSaveAs: case ActRecalc: case ActCsvLoad: case ActCsvSave: case ActCsvSet: rootBar(v); fileAction(ctx, v, a); return;
    case ActCut: clip(ctx, v, true); return;
    case ActCopy: clip(ctx, v, false); return;
    case ActPaste: paste(ctx, v); return;
    case ActCell: startCell(ctx, v, nullptr); return;
    case ActGo: rootBar(v); v.asking = true; v.ask.clear(); return;
    case ActTop: case ActLeftmost: case ActBottom: case ActRightmost: rootBar(v); clearSelection(v); jump(s.cursor, a); showCell(s.top, s.left, s.cursor); if (v.pasting) reopenEdit(ctx, v); return;
    case ActSeq: rootBar(v); openForm(ctx, v, FormKind::Seq); return;
    case ActFill: rootBar(v); openForm(ctx, v, FormKind::Fill); return;
    case ActSortAsc: case ActSortDes:
        rootBar(v);
        stopWork(v);
        edit(ctx, v, std::make_unique<sheet::SortTask>(s.sheet, selection(v, s), a == ActSortDes), "SORT");
        return;
    case ActDelRow: structure(ctx, v, true, false); return;
    case ActDelCol: structure(ctx, v, false, false); return;
    case ActInsRow: structure(ctx, v, true, true); return;
    case ActInsCol: structure(ctx, v, false, true); return;
    case ActDelWhole:                                              // V11: con tutto il foglio, come ALL
        if (v.sel == Sel::All) { v.shell.confirm.open("Cancellare tutto il foglio?", ConfirmDelAll); return; }
        structure(ctx, v, v.sel == Sel::Rows, false);
        return;
    case ActInsWhole:
        if (v.sel == Sel::All) throw MathError("Range ERROR: non c'e' posto oltre A1:Z999");
        structure(ctx, v, v.sel == Sel::Rows, true);
        return;
    case ActDelAll: rootBar(v); v.shell.confirm.open("Cancellare tutto il foglio?", ConfirmDelAll); return;
    case ActClrContent: rootBar(v); e.content = true; blockEdit(ctx, v, e, "CLEAR"); return;
    case ActClrFormat: rootBar(v); e.format = true; blockEdit(ctx, v, e, "CLEAR"); return;
    case ActClrAll: rootBar(v); e.content = e.format = true; blockEdit(ctx, v, e, "CLEAR"); return;
    case ActStoreVar: rootBar(v); openForm(ctx, v, FormKind::StoreVar); return;
    case ActStoreList: rootBar(v); openForm(ctx, v, FormKind::StoreList); return;
    case ActStoreFile: rootBar(v); openForm(ctx, v, FormKind::StoreFile); return;
    case ActStoreMat: rootBar(v); openForm(ctx, v, FormKind::StoreMat); return;
    case ActStoreVct: rootBar(v); openForm(ctx, v, FormKind::StoreVct); return;
    case ActRecallList: rootBar(v); openForm(ctx, v, FormKind::RecallList); return;
    case ActRecallFile: rootBar(v); openForm(ctx, v, FormKind::RecallFile); return;
    case ActRecallMat: rootBar(v); openForm(ctx, v, FormKind::RecallMat); return;
    case ActRecallVct: rootBar(v); openForm(ctx, v, FormKind::RecallVct); return;
    case ActCondit: openCondition(ctx, v); return;
    default: return;
    }
}
void gridKey(Context& ctx, View& v, const KeyEvent& ev) {
    sheet::State& s = st(ctx);
    if (ev.is(Key::Setup)) { openForm(ctx, v, FormKind::Setup); return; }
    if (ctx.shift() && ev.isChar('8')) { if (!v.clipping && v.sel != Sel::All) { v.clipping = true; v.anchor = s.cursor; } return; }   // CLIP (9-7)
    if (ctx.shift() && ev.isChar('5')) { const sheet::Cell* c = s.sheet.cell(selection(v, s).a); openFormat(ctx, v, false, c ? c->format : sheet::Format{}); return; }
    if (ev.is(Key::Exit) && v.pasting) { v.pasting = false; v.clip = sheet::Clipboard{}; rootBar(v); return; }          // fine di PASTE (9-14)
    const int a = v.shell.fkeys.key(ev, false);
    if (a == FKeyBar::Handled) return;
    if (a >= 0) { gridAction(ctx, v, a); return; }
    switch (ev.key) {
    case Key::Left: moveCursor(v, s, -1, 0); return;
    case Key::Right: moveCursor(v, s, 1, 0); return;
    case Key::Up: moveCursor(v, s, 0, -1); return;
    case Key::Down: moveCursor(v, s, 0, 1); return;
    case Key::PageUp: for (int i = 0; i < VisibleRows && s.cursor.row > 1; ++i) moveCursor(v, s, 0, -1); return;
    case Key::PageDown: for (int i = 0; i < VisibleRows; ++i) moveCursor(v, s, 0, 1); return;
    case Key::Home: clearSelection(v); s.cursor = Ref{0, 1}; showCell(s.top, s.left, s.cursor); return;
    case Key::Exe: startCell(ctx, v, nullptr); return;
    case Key::Del: case Key::DelForward: { sheet::BlockEdit e; e.content = true; blockEdit(ctx, v, e, "CLEAR"); return; }
    case Key::Optn: startCell(ctx, v, ""); openItems(ctx, v, false); return;
    case Key::Vars: startCell(ctx, v, ""); openItems(ctx, v, true); return;
    case Key::Exit:
        if (v.clipping || v.sel != Sel::Cell) { clearSelection(v); return; }                                             // il cursore resta alla fine (9-7)
        ctx.home();
        return;
    case Key::Char: {
        if (ev.ctrl) return;
        const char text[2] = {ev.ch, 0};
        startCell(ctx, v, text);
        return;
    }
    default: return;
    }
}

// ================================================================ FORMAT (9-13)
int formatChoices(int row) { return row == 2 ? 2 : static_cast<int>(sheet::ColorCount); }
void applyFormat(Context& ctx, View& v) {
    v.format.open = false;
    if (v.format.condition) {
        sheet::Condition& c = v.cond[static_cast<std::size_t>(v.condIndex)];
        c.format = v.format.value;
        c.hasFormat = true;
        v.condDirty |= static_cast<std::uint8_t>(1u << v.condIndex);
        return;
    }
    sheet::BlockEdit e;
    e.setFormat = true;
    e.newFormat = v.format.value;
    blockEdit(ctx, v, e, "FORMAT");
}
void formatKey(Context& ctx, View& v, const KeyEvent& ev) {
    FormatDialog& d = v.format;
    if (ev.is(Key::AC)) { d.open = false; return; }                // Cancel
    const int n = d.pick < 0 ? 3 : formatChoices(d.row);
    int& at = d.pick < 0 ? d.row : d.pick;
    int choice = -1;
    if (ev.key == Key::Char && ev.ch >= '1' && ev.ch - '1' < n) choice = ev.ch - '1';
    else if (ev.is(Key::Exe) || (d.pick < 0 && ev.is(Key::Right))) choice = at;
    if (ev.is(Key::Up)) at = (at + n - 1) % n;
    if (ev.is(Key::Down)) at = (at + 1) % n;
    if (ev.is(Key::Exit)) { if (d.pick >= 0) d.pick = -1; else applyFormat(ctx, v); return; }   // OK
    if (choice < 0) return;
    if (d.pick < 0) {
        d.row = choice;
        d.pick = choice == 0 ? d.value.ink : choice == 1 ? d.value.area : d.value.normal ? 0 : 1;
        return;
    }
    if (d.row == 0) d.value.ink = static_cast<std::uint8_t>(choice);
    else if (d.row == 1) d.value.area = static_cast<std::uint8_t>(choice);
    else d.value.normal = choice == 0;
    d.pick = -1;
}

// ================================================================ CONDIT (9-21…9-24)
void conditionKey(Context& ctx, View& v, const KeyEvent& ev) {
    const auto rows = conditionRows(v);
    const int n = static_cast<int>(rows.size());
    sheet::Condition& c = v.cond[static_cast<std::size_t>(v.condIndex)];
    const CondRow row = rows[static_cast<std::size_t>(v.condRow)];
    auto dirty = [&] { v.condDirty |= static_cast<std::uint8_t>(1u << v.condIndex); };
    const int a = v.shell.fkeys.key(ev, false);
    if (a == FKeyBar::Handled) return;
    if (a >= ActOp) { c.op = static_cast<sheet::CondOp>(a - ActOp); if (c.kind == sheet::CondValue::Error || c.kind == sheet::CondValue::Blank) c.kind = sheet::CondValue::None; dirty(); rootBar(v); return; }
    switch (a) {
    case ActCond1: case ActCond2: v.condIndex = a == ActCond1 ? 0 : 1; return;
    case ActCellVal: case ActExpress: if (c.expression != (a == ActExpress)) { c.expression = a == ActExpress; dirty(); } return;
    case ActValError: c.kind = sheet::CondValue::Error; dirty(); return;
    case ActValBlank: c.kind = sheet::CondValue::Blank; dirty(); return;
    case ActSetForm: openFormat(ctx, v, true, c.hasFormat ? c.format : sheet::Format{}); return;
    case ActNoForm: c.hasFormat = false; c.format = sheet::Format{}; dirty(); return;
    default: break;
    }
    const bool text = row == CondRow::Value || row == CondRow::V1 || row == CondRow::V2 || (row == CondRow::Expre && c.expression);
    const Target target = row == CondRow::Value ? Target::Value : row == CondRow::V1 ? Target::V1 : row == CondRow::V2 ? Target::V2 : Target::Expression;
    switch (ev.key) {
    case Key::Up: v.condRow = (v.condRow + n - 1) % n; return;
    case Key::Down: v.condRow = (v.condRow + 1) % n; return;
    case Key::Exe: case Key::Right:
        if (text) startEntry(ctx, v, target, conditionText(c, row, v.condBlock.a), nullptr);
        return;
    case Key::Char:
        if (text && !ev.ctrl) { const char t[2] = {ev.ch, 0}; startEntry(ctx, v, target, conditionText(c, row, v.condBlock.a), t); }
        return;
    case Key::Optn: case Key::Vars:
        if (text) { startEntry(ctx, v, target, conditionText(c, row, v.condBlock.a), ""); openItems(ctx, v, ev.is(Key::Vars)); }
        return;
    case Key::Exit: {                                              // le condizioni vanno a tutte le celle selezionate
        v.screen = sheetui::Screen::Grid;
        if (!v.condDirty) return;
        sheet::BlockEdit e;
        e.conditions = v.condDirty;
        e.newConditions = v.cond;
        stopWork(v);
        edit(ctx, v, std::make_unique<sheet::BlockTask>(st(ctx).sheet, v.condBlock, e), "CONDIT");
        return;
    }
    default: return;
    }
}

void askKey(Context& ctx, View& v, const KeyEvent& ev) {            // GO: una cella o un intervallo (Q28)
    if (ev.is(Key::Exit)) { v.asking = false; return; }
    if (!ev.is(Key::Exe)) { (void)v.ask.key(ev); return; }
    Block b;
    std::string text;
    for (char ch : v.ask.text()) if (ch != ' ') text += ch;
    if (!sheet::parseBlock(text, b)) throw MathError("Argument ERROR: cella da A1 a Z999");
    v.asking = false;
    if (v.pasting && !v.editing) reopenEdit(ctx, v);               // JUMP tra un PASTE e l'altro
    if (v.editing) {
        v.grabCursor = b.b;
        v.grabAnchor = b.a;
        v.grabClip = !b.single();
        showCell(v.grabTop, v.grabLeft, v.grabCursor);
        return;
    }
    sheet::State& s = st(ctx);
    clearSelection(v);
    v.anchor = b.a;
    v.clipping = !b.single();
    s.cursor = b.b;
    showCell(s.top, s.left, s.cursor);
}
void menuChosen(View& v, int choice) {
    if (choice >= 0 && static_cast<std::size_t>(choice) < v.items.size()) v.edit.insert(v.items[static_cast<std::size_t>(choice)].insert);
    v.items.clear();
}
void confirmed(Context& ctx, View& v, int tag) {
    if (tag != ConfirmDelAll) { fileConfirmed(ctx, v, tag); return; }
    stopWork(v);
    sheet::State& s = st(ctx);
    s.sheet.clearAll();                                            // 9-17: contenuto, formati e condizioni
    s.cursor = Ref{0, 1};
    s.top = 1;
    s.left = 0;
    v.circular = 0;
    clearSelection(v);
    v.pasting = false;
    v.clip = sheet::Clipboard{};
    touched(ctx, v);
}
void dispatch(Context& ctx, View& v, const KeyEvent& ev) {
    if (v.screen == sheetui::Screen::Stat) {
        try { v.stat.key(ctx, ev); } catch (...) { closeStatIfIdle(ctx, v); throw; }
        closeStatIfIdle(ctx, v);
        return;
    }
    if (v.runner.running() && v.modalJob) {                        // una modifica in corso: solo AC o EXIT, tutto o niente
        if (ev.is(Key::AC) || ev.is(Key::Exit)) {
            const bool again = v.recalcAgain, waiting = v.waiting;
            stopWork(v);
            v.recalcAgain = false;
            if (again && st(ctx).autoCalc) recalc(ctx, v, {}, false);
            ctx.toast(waiting ? "Break: ricalcolo interrotto" : "Break: annullato");
        }
        return;
    }
    if (v.runner.running() && ev.is(Key::AC)) {                    // 9-5: ferma il ricalcolo, i valori nuovi restano
        stopWork(v);
        v.recalcAgain = false;
        ctx.toast("Break: ricalcolo interrotto");
        return;
    }
    if (v.shell.modalOpen()) {
        if (v.shell.menu.open && ev.key == Key::Char && std::isalpha(static_cast<unsigned char>(ev.ch))) {              // CATALOG: salta alla lettera
            for (std::size_t i = 0; i < v.items.size(); ++i)
                if (!v.items[i].label.empty() && std::tolower(static_cast<unsigned char>(v.items[i].label[0])) == std::tolower(static_cast<unsigned char>(ev.ch))) {
                    v.shell.menu.selected = static_cast<int>(i);
                    v.shell.menu.first = std::max(0, static_cast<int>(std::min(i, v.items.size() - std::min<std::size_t>(8, v.items.size()))));
                    break;
                }
            return;
        }
        (void)v.shell.modalKey(ev, [&](int tag, bool) { confirmed(ctx, v, tag); }, nullptr, [&](int, int choice) { menuChosen(v, choice); });
        return;
    }
    if (v.files.active()) { filesKey(ctx, v, ev); return; }
    if (v.csv.active()) { csvKey(ctx, v, ev); return; }
    if (v.asking) { askKey(ctx, v, ev); return; }
    if (v.format.open) { formatKey(ctx, v, ev); return; }
    if (v.editing) { if (v.grab) grabKey(ctx, v, ev); else entryKey(ctx, v, ev); return; }
    if (v.screen == sheetui::Screen::Form) { formKey(ctx, v, ev); return; }
    if (v.screen == sheetui::Screen::Condition) { conditionKey(ctx, v, ev); return; }
    // Un foglio che il record tiene solo per nome (Q12) si rilegge dalla scheda prima di usarlo.
    if (st(ctx).detached && !ev.is(Key::Exit) && !ev.is(Key::F1) && !v.shell.fkeys.inSubmenu()) loadSheet(ctx, v, st(ctx).file);
    gridKey(ctx, v, ev);
}
} // namespace

// ================================================================ App
SpreadsheetApp::SpreadsheetApp() = default;
SpreadsheetApp::~SpreadsheetApp() = default;

void SpreadsheetApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    sheet::State& s = st(ctx);
    v.lastKey = ctx.now();
    if (s.file.empty() && !inStrip(ctx)) s.file = files::TypedStore::fileName(files::FileType::Spreadsheet, sheet::DefaultName);   // 9-1
    showCell(s.top, s.left, s.cursor);
    refreshBar(ctx, v);
    if (s.detached) { loadSheet(ctx, v, s.file); return; }
    std::vector<Ref> missing;                                      // valori lasciati fuori dal record (Q12) o mai calcolati
    if (!s.autoCalc) for (const auto& [k, c] : s.sheet.cells()) if (c.kind == sheet::Kind::Formula && !c.computed) missing.push_back(sheet::refOf(k));
    if (s.autoCalc || !missing.empty()) recalc(ctx, v, std::move(missing), false);
}
void SpreadsheetApp::leave(Context& ctx) {
    if (!v_) return;
    View& v = *v_;
    if (v.screen == sheetui::Screen::Stat) { v.source->store(); v.stat.leave(ctx); v.source.reset(); }
    stopWork(v);
    std::string error;
    if (!saveNow(ctx, v, &error)) ctx.toast(stemOf(st(ctx)) + " non salvato: " + error, 3500);
    v_.reset();
}
void SpreadsheetApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) return;
    v_->lastKey = ctx.now();
    try {
        dispatch(ctx, *v_, ev);
    } catch (...) {
        if (v_) { closeStatIfIdle(ctx, *v_); refreshBar(ctx, *v_); }
        throw;
    }
    if (!v_) return;                                               // EXIT ha chiuso la modalita'
    refreshBar(ctx, *v_);
    if (v_->runner.running()) (void)pump(ctx, *v_);                // i lavori brevi finiscono subito
    if (v_) refreshBar(ctx, *v_);
}
bool SpreadsheetApp::tick(Context& ctx) {
    if (!v_) return false;
    View& v = *v_;
    bool redraw = false;
    if (v.screen == sheetui::Screen::Stat) {
        try { redraw = v.stat.tick(ctx); } catch (...) { closeStatIfIdle(ctx, v); throw; }
        closeStatIfIdle(ctx, v);
        return redraw;
    }
    if (v.runner.running()) {
        redraw = pump(ctx, v);
        refreshBar(ctx, v);
    } else {
        const sheet::State& s = st(ctx);
        if (v.shownTop != s.top || v.shownLeft != s.left) { v.shownTop = s.top; v.shownLeft = s.left; v.shownDirty = true; }
        if (v.shownDirty) {                                        // formati delle condizioni, solo celle visibili (SS-107)
            v.shownDirty = false;
            std::vector<Ref> cells;
            for (Ref r : visibleCells(s)) if (s.sheet.conditions(r)) cells.push_back(r);
            v.shownTask.reset();
            if (cells.empty()) { redraw = !v.shown.empty(); v.shown.clear(); }
            else { ctx.ws.apply(); v.shownTask = std::make_unique<sheet::FormatTask>(s.sheet, std::move(cells), ctx.ws.evalContext()); }
        }
        if (v.shownTask) {
            const step::Clock clock = [&ctx] { return ctx.now(); };
            step::Budget b(20, 25, &clock);
            if (v.shownTask->step(b)) { v.shown = v.shownTask->result(); v.shownTask.reset(); }
            redraw = true;
        }
    }
    return autoSaveTick(ctx, v) || redraw;
}

// ================================================================ disegno
void SpreadsheetApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) { ui::clear(c); return; }
    View& v = *v_;
    if (v.screen == sheetui::Screen::Stat) { v.stat.draw(ctx, c); return; }
    const sheet::State& s = st(ctx);
    ui::clear(c);
    const std::string title = (v.saveFailed ? "! " : "") + stemOf(s);
    ctx.drawStatus(c, title.c_str());
    if (s.sheet.conditions(s.cursor)) drawConditionIcon(c, font::measure(font::Face::Small, title.c_str()).width);          // 9-23
    if (v.screen == sheetui::Screen::Form) {
        drawModeHeader(c, v.formTitle);
        v.form.draw(c, ui::ContentTop + 20, ui::ContentBottom - 4);
    } else if (v.screen == sheetui::Screen::Condition && !v.grab) {
        drawCondition(ctx, v, c);
    } else {
        drawGrid(ctx, v, c);
    }
    if (v.screen != sheetui::Screen::Form) drawBox(ctx, v, c);
    v.shell.fkeys.draw(c, false);
    drawFormat(v, c);
    drawAsk(v, c);
    v.files.draw(c);
    v.csv.draw(c);
    v.shell.drawModals(c);
}

// ================================================================ sonda dei test e del simulatore
std::string SpreadsheetApp::screenName() const {
    if (!v_) return "";
    const View& v = *v_;
    if (v.screen == sheetui::Screen::Stat) return "stat-" + v.stat.screenName();
    if (v.shell.confirm.active()) return "confirm";
    if (v.shell.menu.open) return "menu";
    if (v.files.active()) return v.files.purpose() == TypedFileMenu::Purpose::Open ? "open" : v.files.purpose() == TypedFileMenu::Purpose::New ? "new" : "save";
    if (v.csv.active()) return "csv";
    if (v.asking) return "go";
    if (v.format.open) return "format";
    if (v.grab) return "grab";
    if (v.editing) return "edit";
    if (v.screen == sheetui::Screen::Form) return "form";
    if (v.screen == sheetui::Screen::Condition) return "condition";
    return "grid";
}
SpreadsheetApp::Probe SpreadsheetApp::probe(Context& ctx) const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    const sheet::State& s = st(ctx);
    p.screen = screenName();
    p.box = v.editing ? v.edit.text() : boxText(ctx, v);
    p.selection = sheet::blockName(v.editing && v.grab ? grabbed(v) : selection(v, s));
    p.title = (v.saveFailed ? "! " : "") + stemOf(s);
    p.formTitle = v.formTitle;
    p.editing = v.editing;
    p.pasting = v.pasting;
    p.busy = v.runner.running() || v.shownTask || v.shownDirty;
    p.modal = v.runner.running() && v.modalJob;
    p.writing = v.writer != nullptr;
    p.conditionIcon = s.sheet.conditions(s.cursor) != nullptr;
    const char* labels[6];
    v.shell.fkeys.labels(false, labels);
    for (std::size_t i = 0; i < 6; ++i) p.fkeys[i] = labels[i] ? labels[i] : "";
    if (v.screen == sheetui::Screen::Form) for (const FormField& f : v.form.fields) p.lines.push_back(f.label + "=" + f.text);
    if (v.screen == sheetui::Screen::Condition) for (CondRow r : conditionRows(v)) p.lines.push_back(conditionText(v.cond[static_cast<std::size_t>(v.condIndex)], r, v.condBlock.a));
    return p;
}
SpreadsheetApp::Shown SpreadsheetApp::shown(Context& ctx, int col, int row) const {
    Shown out;
    if (!v_) return out;
    const sheet::State& s = st(ctx);
    const sheet::Format f = shownOf(*v_, s, Ref{col, row});
    out.text = cellText(ctx, s.sheet.cell(Ref{col, row}), CellGlyphs);
    out.ink = f.ink;
    out.area = f.area;
    out.normal = f.normal;
    return out;
}
const StatisticsApp* SpreadsheetApp::statistics() const noexcept { return v_ && v_->screen == sheetui::Screen::Stat ? &v_->stat : nullptr; }
} // namespace fx::app
