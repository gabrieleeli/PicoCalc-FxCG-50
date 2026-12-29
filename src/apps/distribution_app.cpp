// DISTRIBUTION (v1.32.0, parita' con il capitolo 18 della fx-CG50; solo Pimoroni Pico
// Plus 2 W): tasti e calcoli. Tre schermate come nella guida: scelta della distribuzione,
// parametri con Tail, grafico con la formula. I calcoli girano in step::Task: la
// tastiera resta pronta, AC interrompe, una modifica annulla il calcolo superato; il
// grafico mostrato e i valori del workspace cambiano insieme e solo a calcolo finito.
// Voci DS-01...DS-81 ed estensioni EX-01...EX-07 di docs/reports/ANALISI_FONTI_v1.32.0.md.
#include "distribution_ui.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace fx::app {
using namespace ui::theme;
using namespace distui;
using lang::tr;

namespace distui {
namespace {
#define LE "\xE2\x89\xA4"
#define GE "\xE2\x89\xA5"
constexpr const char* kNext = "\xE2\x96\xB6";
const FKeyPage kEmptyPage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kEmptyMenu{&kEmptyPage, 1, nullptr};
const FKeyPage kSelectPage{{{}, {}, {}, {}, {}, {"PD/CD", ActFunctions}}};
const FKeyMenu kSelectMenu{&kSelectPage, 1, nullptr};
// Tail evidenziato: F1-F4 (le icone le disegna distribution_view.cpp); F4 solo per le discrete.
const FKeyPage kGtPage{{{}, {}, {}, {}, {}, {"G\xE2\x87\x94T", ActGt}}};
const FKeyPage kTailPage[2] = {{{{"X" LE, 1}, {LE "X" LE, 2}, {"X" GE, 3}, {}, {}, {"DETAIL", ActDetail}}},
                               {{{"X" LE, 1}, {LE "X" LE, 2}, {"X" GE, 3}, {"X=", 4}, {}, {"DETAIL", ActDetail}}}};
const FKeyMenu kTailMenu[2] = {{&kTailPage[0], 1, &kGtPage}, {&kTailPage[1], 1, &kGtPage}};
const FKeyPage kValuePage{{{}, {}, {}, {}, {}, {"DETAIL", ActDetail}}};
const FKeyMenu kValueMenu{&kValuePage, 1, &kGtPage};
const FKeyPage kExePage{{{"EXE", ActExe}, {}, {}, {}, {}, {"DETAIL", ActDetail}}};
const FKeyMenu kExeMenu{&kExePage, 1, &kGtPage};
// Grafico: senza OPTN le estensioni (LIMIT, TABLE) e G⇔T; SHIFT F3 V-WIN.
const FKeyPage kGraphShift{{{}, {}, {"V-WIN", ActVWin}, {"Cls", ActCls}, {}, {"G\xE2\x87\x94T", ActGt}}};
const FKeyPage kGraphPage{{{"LIMIT", ActLimit}, {}, {}, {}, {"TABLE", ActTable}, {"G\xE2\x87\x94T", ActGt}}};
const FKeyMenu kGraphMenu{&kGraphPage, 1, &kGraphShift};
const FKeyPage kLimitPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kLimitMenu{&kLimitPage, 1, nullptr};
// OPTN (18-5, 18-8): F1 EDIT o VIEW, F2-F5 Tail, poi PICTURE, Fade I/O, BGV-WIN.
#define OPTN_PAGES(first, point)                                                                                      \
    {{{{first, ActEdit}, {"X" LE, 1}, {LE "X" LE, 2}, {"X" GE, 3}, point, {}}},                                      \
     {{{"PICTURE", ActPicture}, {"FadeI/O", ActFade}, {"BGV-WIN", ActBgv}, {}, {}, {}}}}
const FKeyPage kOptnPages[4][2] = {OPTN_PAGES("EDIT", {}), OPTN_PAGES("VIEW", {}), OPTN_PAGES("EDIT", (FKey{"X=", 4})), OPTN_PAGES("VIEW", (FKey{"X=", 4}))};
const FKeyMenu kOptnMenu[4] = {{kOptnPages[0], 2, &kGraphShift}, {kOptnPages[1], 2, &kGraphShift}, {kOptnPages[2], 2, &kGraphShift}, {kOptnPages[3], 2, &kGraphShift}};
const FKeyPage kTablePage{{{"SET", ActSet}, {"STORE", ActStore}, {}, {}, {}, {"G\xE2\x87\x94T", ActGt}}};
const FKeyMenu kTableMenu{&kTablePage, 1, nullptr};
const FKeyPage kOkPage{{{}, {}, {}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kOkMenu{&kOkPage, 1, nullptr};
const FKeyPage kBackPage{{{"None", ActTail}, {"PICT n", ActTail + 1}, {"OPEN", ActTail + 2}, {}, {}, {"OK", ActOk}}};
const FKeyMenu kBackMenu{&kBackPage, 1, nullptr};
#undef OPTN_PAGES

enum Tag : int { MenuColor = 1, MenuStore, AskStoreList, AskPict };
// Colori nell'ordine della finestra (18-8): Black, Blue, Red, Magenta, Green, Cyan, Yellow.
constexpr std::uint8_t kColorOrder[GraphColorCount] = {4, 0, 1, 3, 2, 5, 6};

int rowCount(const dmode::Set& s, Family f) { return 2 + (s.region == Region::Central ? 2 : 1) + static_cast<int>(dmode::parCount(f)); }
// Valore della riga r dei parametri (r da 1 a Execute - 1).
double& valueAt(dmode::Set& s, int r) {
    const int first = s.region == Region::Central ? 3 : 2;
    if (r >= first) return s.par[static_cast<std::size_t>(r - first)];
    return s.region == Region::Central ? (r == 1 ? s.lower : s.upper) : s.x;
}
void markShown(Context& ctx, Page p) {
    // Striscia di eActivity: riaperta sulla stessa schermata.
    if (!ctx.inStrip(AppId::Distribution)) return;
    const std::uint8_t shown = p == Page::Graph ? 2 : p == Page::Input ? 1 : p == Page::Select ? 0 : st(ctx).shown;
    if (st(ctx).shown != shown) { st(ctx).shown = shown; ctx.markDirty(); }
}

// ---------------------------------------------------------------- calcolo del grafico
enum class Keep { Commit, Preview };
void showPicture(Context& ctx, V& v, dmode::Picture pic, Keep keep, bool inverse) {
    v.pic = std::move(pic);
    if (keep == Keep::Preview) return;
    // Un solo punto scrive i valori: limiti, Tail, parametri e p insieme (Q8).
    dmode::Set s = v.pic.set;
    s.color = set(ctx).color;
    set(ctx) = s;
    ctx.ws.memory.setAnswer(!inverse ? v.pic.p : s.region == Region::Central ? s.lower : s.x);   // EX-07
    ctx.markDirty();
    v.drawn = true;
}
void compute(Context& ctx, V& v, const dmode::Set& s, const double* p, Keep keep, bool wait) {
    const Family f = family(ctx);
    auto task = p ? std::make_unique<dmode::PictureTask>(f, s, *p) : std::make_unique<dmode::PictureTask>(f, s);
    v.pictures.load(ctx);
    if (st(ctx).bgWindow && v.pictures.hasBackground()) task->useWindow(v.pictures.background().view);
    dmode::PictureTask* t = task.get();
    V* self = &v;
    const bool inverse = p != nullptr;
    start(v, std::move(task), [self, t, keep, wait, inverse](Context& c) {
        showPicture(c, *self, t->take(), keep, inverse);
        if (wait) { self->focus = 0; self->optn = false; toPage(c, *self, Page::Graph); }
    }, wait);
    v.preview = keep == Keep::Preview;
}
// Dalla schermata dei parametri: poi si apre il grafico (18-2).
void execute(Context& ctx, V& v) {
    dmode::checkParameters(family(ctx), set(ctx));       // errore subito, senza cambiare schermata (DS-25)
    dmode::checkGraphLimits(family(ctx), set(ctx));
    compute(ctx, v, set(ctx), nullptr, Keep::Commit, true);
}

// ---------------------------------------------------------------- finestra «Enter Value»
bool isProbability(const V& v, Context& ctx) {
    for (const Slot& s : slots(v.pic.set, family(ctx))) if (s.id == v.focus) return s.probability;
    return false;
}
bool editable(const V& v, Context& ctx) { return !isProbability(v, ctx) || dmode::canInverse(family(ctx), v.pic.set.region); }
void openBox(Context& ctx, V& v, char first) {
    cancel(v);
    v.kept = v.pic;
    v.box = true;
    v.boxView = !editable(v, ctx);
    v.optn = false;
    v.boxEditor.clear();
    const std::string value = formNumber(slotValue(v.pic.set, v.pic.p, v.focus));
    if (v.boxView || !first) v.boxEditor.set(value); else v.boxEditor.insert(std::string(1, first));
    v.boxText = v.boxView || !first ? value : std::string();
    barFor(ctx, v);
}
// I valori con quello evidenziato cambiato; p a parte (inversa).
dmode::Set withValue(const V& v, double value) {
    dmode::Set s = v.kept.set;
    if (v.focus >= kPar) s.par[static_cast<std::size_t>(v.focus - kPar)] = value;
    else if (s.region == Region::Central) (v.focus == 0 ? s.lower : s.upper) = value;
    else s.x = value;
    return s;
}
void applyBox(Context& ctx, V& v, double value, Keep keep) {
    if (isProbability(v, ctx)) compute(ctx, v, v.kept.set, &value, keep, false);
    else compute(ctx, v, withValue(v, value), nullptr, keep, false);
}
void previewBox(Context& ctx, V& v) {
    const std::string t = v.boxEditor.text();
    if (t == v.boxText) return;
    v.boxText = t;
    cancel(v);                                            // il calcolo di prima e' superato
    double value = 0;
    try { if (t.empty()) return; value = evalNumber(ctx, t); } catch (const std::bad_alloc&) { throw; } catch (const std::exception&) { return; }
    applyBox(ctx, v, value, Keep::Preview);
}
void closeBox(Context& ctx, V& v, bool restore) {
    if (restore) { cancel(v); v.pic = v.kept; }
    v.box = false;
    barFor(ctx, v);
}
void boxKey(Context& ctx, V& v, const KeyEvent& ev) {
    if (v.boxView) { if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) closeBox(ctx, v, false); return; }
    if (ev.is(Key::Exit)) { closeBox(ctx, v, true); return; }
    if (ev.is(Key::Exe)) {
        const std::string t = v.boxEditor.text();
        if (t.empty()) return;
        const double value = evalNumber(ctx, t);          // Syntax ERROR: la finestra resta aperta
        cancel(v);
        v.pic = v.kept;                                   // se il calcolo fallisce restano i valori di prima
        closeBox(ctx, v, false);
        applyBox(ctx, v, value, Keep::Commit);
        return;
    }
    if (v.boxEditor.key(ev)) previewBox(ctx, v);
}

// ---------------------------------------------------------------- LIMIT (EX-04)
void openLimit(Context& ctx, V& v) {
    if (v.focus >= 2 || isProbability(v, ctx)) v.focus = 0;
    cancel(v);
    v.kept = v.pic;
    v.moving = v.pic.set;
    v.limit = true; v.moveAgain = false; v.repeats = 0;
    v.optn = false;
    barFor(ctx, v);
}
double limitStep(const V& v, Family f) {
    const double dot = (v.pic.window.xmax - v.pic.window.xmin) / (dmode::kColumns - 1);
    if (!dist::continuous(f)) return std::max(1.0, std::ceil(dot * 0.999));
    // Un pixel, arrotondato a 1, 2 o 5 per 10^k: i valori restano leggibili.
    const double e = std::pow(10, std::floor(std::log10(dot)));
    return dot >= 5 * e ? 5 * e : dot >= 2 * e ? 2 * e : e;
}
void moveLimit(Context& ctx, V& v, int direction) {
    const Family f = family(ctx);
    const std::uint32_t now = ctx.now();
    v.repeats = now - v.lastMove < 250 ? v.repeats + 1 : 0;
    v.lastMove = now;
    const double unit = limitStep(v, f), jump = unit * (v.repeats > 12 ? 10 : v.repeats > 5 ? 3 : 1);
    dmode::Set& s = v.moving;
    double& x = s.region == Region::Central ? (v.focus == 0 ? s.lower : s.upper) : s.x;
    if (std::abs(x) >= 9.99e99) x = x < 0 ? v.pic.window.xmin : v.pic.window.xmax;       // infinito: dal bordo
    double next = std::round((x + direction * jump) / unit) * unit;
    if (std::abs(next) < unit * 1e-6) next = 0;
    next = std::clamp(next, std::max(dmode::support(f, s, false), -1e99), std::min(dmode::support(f, s, true), 1e99));
    if (s.region == Region::Central) next = v.focus == 0 ? std::min(next, s.upper) : std::max(next, s.lower);
    x = next;
    // Il calcolo in corso finisce e poi si rifa' con l'ultimo valore: tenendo premuto il disegno segue.
    if (v.task) { v.moveAgain = true; return; }
    compute(ctx, v, s, nullptr, Keep::Preview, false);
}
void closeLimit(Context& ctx, V& v, bool commit) {
    const dmode::Set s = v.moving;
    cancel(v);
    v.limit = false; v.moveAgain = false;
    if (!commit) v.pic = v.kept;
    else compute(ctx, v, s, nullptr, Keep::Commit, false);
    barFor(ctx, v);
}
void limitKey(Context& ctx, V& v, const KeyEvent& ev) {
    if (ev.is(Key::Left)) { moveLimit(ctx, v, -1); return; }
    if (ev.is(Key::Right)) { moveLimit(ctx, v, 1); return; }
    if ((ev.is(Key::Up) || ev.is(Key::Down)) && v.moving.region == Region::Central) { v.focus = 1 - v.focus; v.repeats = 0; return; }
    if (ev.is(Key::Exe) || v.shell.fkeys.key(ev, false) == ActOk) { closeLimit(ctx, v, true); return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) closeLimit(ctx, v, false);
}

// ---------------------------------------------------------------- colore (18-8), SET UP
void openColors(Context& ctx, V& v) {
    std::vector<std::string> items;
    for (int i = 0; i < GraphColorCount; ++i) items.emplace_back(graphColorName(kColorOrder[i]));
    items.push_back(std::string("White  ") + tr("(non attivo)"));
    v.shell.showMenu("Color", std::move(items), MenuColor);
    for (int i = 0; i < GraphColorCount; ++i) if (kColorOrder[i] == set(ctx).color) v.shell.menu.selected = i;
}
void chooseColor(Context& ctx, V& v, int index) {
    if (index < 0 || index >= GraphColorCount) return;     // White non e' attivo
    set(ctx).color = v.pic.set.color = kColorOrder[index];
    ctx.markDirty();
}
void applySetup(Context& ctx, V& v) {
    const auto& f = v.form.fields;
    dmode::State& s = st(ctx);
    ctx.ws.settings.angle = f[0].choice == 0 ? AngleMode::Degrees : f[0].choice == 1 ? AngleMode::Radians : AngleMode::Gradians;
    s.grid = f[1].choice == 0 ? GridMode::On : f[1].choice == 1 ? GridMode::Off : GridMode::Line;
    s.axes = f[2].choice == 0 ? AxesMode::On : f[2].choice == 1 ? AxesMode::Off : AxesMode::Scale;
    s.label = f[3].choice == 0;
    ctx.ws.settings.display.mode = static_cast<DisplayMode>(f[5].choice);
    ctx.ws.apply();
    ctx.markDirty();
}
void leaveSetup(Context& ctx, V& v) {
    applySetup(ctx, v);
    const Page to = v.back;
    toPage(ctx, v, to);
    if (to == Page::Graph) compute(ctx, v, v.pic.set, nullptr, Keep::Preview, false);   // lo sfondo puo' avere una V-Window; Ans non cambia
}
void setupKey(Context& ctx, V& v, const KeyEvent& ev) {
    const int a = v.shell.fkeys.key(ev, false);
    if (v.form.selected == 4) {                            // Background: None, PICT n, OPEN (5-10)
        GraphSettings& g = ctx.ws.graph.settings;
        if (a == ActTail) { g.background = 0; g.backgroundFile.clear(); st(ctx).bgWindow = false; v.pictures.load(ctx); ctx.markDirty(); setupForm(ctx, v); return; }
        if (a == ActTail + 1) { v.shell.ask.open("PICT  [1~20]:", AskPict); return; }
        if (a == ActTail + 2) { v.pictures.openBackground(ctx); return; }
        if (ev.is(Key::Left) || ev.is(Key::Right)) return;
    }
    if (ev.is(Key::Exit) || ev.is(Key::Exe) || a == ActOk) { leaveSetup(ctx, v); return; }
    (void)v.form.key(ctx, ev);
    applySetup(ctx, v);
    barFor(ctx, v);
}
void openSetup(Context& ctx, V& v) {
    if (v.page == Page::Setup) return;
    v.back = v.page;
    v.optn = false;
    v.pictures.load(ctx);
    v.form.selected = 0;
    setupForm(ctx, v);
    toPage(ctx, v, Page::Setup);
}

// ---------------------------------------------------------------- tabella dei valori (EX-05)
void computeTable(Context& ctx, V& v) {
    auto task = std::make_unique<dmode::TableTask>(family(ctx), v.pic.set, v.spec);
    v.table = task.get();
    v.rows.clear();
    v.tableRow = v.tableFirst = 0;
    V* self = &v;
    toPage(ctx, v, Page::Table);
    start(v, std::move(task), [self](Context&) { self->rows = self->table->rows(); self->table = nullptr; }, false);
}
const std::vector<dmode::Row>& tableRows(const V& v) { return v.table ? v.table->rows() : v.rows; }
void storeColumn(Context& ctx, V& v, int column, int list) {
    // Colonna 0..3 (x, punto, P(X<=x), P(X>=x)) in List n; 4 = tutte, in quattro liste di seguito.
    const int count = column == 4 ? 4 : 1;
    if (list + count - 1 > 26) throw MathError("Argument ERROR: servono quattro liste (al piu' da List 23)");
    for (int k = 0; k < count; ++k) {
        std::vector<double> out;
        out.reserve(v.rows.size());
        for (const dmode::Row& r : v.rows) { const double c[] = {r.x, r.point, r.lower, r.upper}; out.push_back(c[column == 4 ? k : column]); }
        ctx.ws.setList(static_cast<std::size_t>(list - 1 + k), out);
    }
    ctx.markDirty();
    ctx.toast(lang::trf("Salvato %s", "List " + std::to_string(list) + (count > 1 ? "-" + std::to_string(list + 3) : std::string())));
}
void tableKey(Context& ctx, V& v, const KeyEvent& ev) {
    const int n = static_cast<int>(tableRows(v).size()), a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == ActGt || ev.is(Key::Exit) || ev.is(Key::AC)) { cancel(v); toPage(ctx, v, Page::Graph); return; }
    if (a == ActSet) {
        cancel(v);
        v.form.fields = {numberField("Start", formNumber(v.spec.start)), numberField("End", formNumber(v.spec.end)), numberField("Step", formNumber(v.spec.step))};
        v.form.selected = 0;
        toPage(ctx, v, Page::TableSet);
        return;
    }
    if (a == ActStore) {
        if (v.table) return;                               // prima si finisce la tabella
        v.shell.showMenu("STORE", {"x", dist::continuous(family(ctx)) ? "f(x)" : "P(X=x)", "P(X" LE "x)", "P(X" GE "x)", tr("Tutte (4 liste)")}, MenuStore);
        v.shell.menu.selected = v.tableCol;
        return;
    }
    if (n == 0) return;
    switch (ev.key) {
    case Key::Up: v.tableRow = v.tableRow > 0 ? v.tableRow - 1 : v.table ? 0 : n - 1; return;
    case Key::Down: v.tableRow = v.tableRow + 1 < n ? v.tableRow + 1 : v.table ? n - 1 : 0; return;
    case Key::Left: v.tableCol = (v.tableCol + 3) % 4; return;
    case Key::Right: v.tableCol = (v.tableCol + 1) % 4; return;
    case Key::PageUp: v.tableRow = std::max(0, v.tableRow - 10); return;
    case Key::PageDown: v.tableRow = std::min(n - 1, v.tableRow + 10); return;
    case Key::Home: v.tableRow = 0; return;
    case Key::End: v.tableRow = n - 1; return;
    default: return;
    }
}
void tableSetKey(Context& ctx, V& v, const KeyEvent& ev) {
    if (v.form.editing()) { (void)v.form.key(ctx, ev); return; }
    const bool ok = v.shell.fkeys.key(ev, false) == ActOk;
    if (ev.is(Key::Exit) || ok) {
        dmode::TableSpec t;
        t.start = v.form.number(ctx, 0); t.end = v.form.number(ctx, 1); t.step = v.form.number(ctx, 2);
        if (!dist::continuous(family(ctx)) && (t.start != std::floor(t.start) || t.step != std::floor(t.step))) throw MathError("Argument ERROR: Start e Step interi");
        (void)dmode::checkTable(t);
        v.spec = t;
        computeTable(ctx, v);
        return;
    }
    (void)v.form.key(ctx, ev);
}

// ---------------------------------------------------------------- schermate
void openInput(Context& ctx, V& v) {
    v.row = 0;
    v.editing = false;
    toPage(ctx, v, Page::Input);
}
void selectKey(Context& ctx, V& v, const KeyEvent& ev) {
    dmode::State& s = st(ctx);
    const int n = static_cast<int>(dmode::kFamilies);
    if (v.shell.fkeys.key(ev, false) == ActFunctions) { openFunctions(ctx, v); return; }
    if (ev.is(Key::Exit)) { ctx.home(); return; }
    if (ev.is(Key::Exe)) { openInput(ctx, v); return; }
    int row = s.row;
    if (ev.is(Key::Up)) row = (row + n - 1) % n;
    else if (ev.is(Key::Down)) row = (row + 1) % n;
    else return;
    s.row = static_cast<std::uint8_t>(row);
    v.drawn = false;                                       // il grafico era dell'altra distribuzione
    ctx.markDirty();
}
void setTail(Context& ctx, V& v, Region r) {
    const Family f = family(ctx);
    if (!dmode::regionAllowed(f, r) || set(ctx).region == r) return;
    set(ctx).region = r;
    v.drawn = false;
    ctx.markDirty();
}
void commitValue(Context& ctx, V& v) {
    const std::string t = v.editor.text();
    if (!t.empty()) {
        const double value = evalNumber(ctx, t);           // un errore lascia la riga in modifica
        double& target = valueAt(set(ctx), v.row);
        if (target != value) { target = value; v.drawn = false; ctx.markDirty(); }
    }
    v.editing = false;
}
void inputKey(Context& ctx, V& v, const KeyEvent& ev) {
    const Family f = family(ctx);
    const int last = rowCount(set(ctx), f) - 1;
    if (v.editing) {
        if (ev.is(Key::Exit)) { v.editing = false; return; }
        if (ev.is(Key::Exe) || ev.is(Key::Down)) { commitValue(ctx, v); v.row = std::min(v.row + 1, last); barFor(ctx, v); return; }   // 18-7
        if (ev.is(Key::Up)) { commitValue(ctx, v); --v.row; barFor(ctx, v); return; }
        (void)v.editor.key(ev);
        return;
    }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == ActGt) { if (v.drawn) toPage(ctx, v, Page::Graph); return; }
    if (a == ActDetail) { v.back = Page::Input; toPage(ctx, v, Page::Detail); return; }
    if (a >= ActTail && a <= ActTail4 && v.row == 0) { setTail(ctx, v, static_cast<Region>(a - 1)); return; }
    if (a == ActExe || ev.is(Key::Exe)) { execute(ctx, v); return; }
    switch (ev.key) {
    case Key::Exit: toPage(ctx, v, Page::Select); return;
    case Key::Up: v.row = (v.row + last) % (last + 1); break;
    case Key::Down: v.row = (v.row + 1) % (last + 1); break;
    case Key::Char: case Key::Del: case Key::AC:
        if (v.row == 0 || v.row == last || ev.ctrl) return;
        v.editor.clear();
        if (ev.key == Key::Char) v.editor.insert(std::string(1, ev.ch));
        v.editing = true;
        return;
    case Key::Right: case Key::Left:                       // ▶: modifica del valore scritto
        if (v.row == 0 || v.row == last) return;
        v.editor.set(formNumber(valueAt(set(ctx), v.row)));
        v.editing = true;
        return;
    default: return;
    }
    barFor(ctx, v);
}
void moveFocus(Context& ctx, V& v, const KeyEvent& ev) {
    const std::vector<Slot> all = slots(v.pic.set, family(ctx));
    const bool par = v.focus >= kPar;
    if (ev.is(Key::Up) || ev.is(Key::Down)) { v.focus = par ? 0 : kPar; return; }       // formula o parametri (EX-03)
    std::vector<int> row;
    for (const Slot& s : all) if ((s.id >= kPar) == par) row.push_back(s.id);
    const auto it = std::find(row.begin(), row.end(), v.focus);
    const int n = static_cast<int>(row.size()), i = static_cast<int>(it - row.begin());
    v.focus = row[static_cast<std::size_t>((i + (ev.is(Key::Left) ? n - 1 : 1)) % n)];
}
void graphKey(Context& ctx, V& v, const KeyEvent& ev) {
    if (v.box) { boxKey(ctx, v, ev); return; }
    if (v.limit) { limitKey(ctx, v, ev); return; }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == FKeyBar::Handled) return;
    if (a >= ActTail && a <= ActTail4) {                   // OPTN F2-F5 (18-8)
        dmode::Set s = v.pic.set;
        s.region = static_cast<Region>(a - 1);
        v.optn = false;
        if (v.focus < kPar) v.focus = 0;
        barFor(ctx, v);
        compute(ctx, v, s, nullptr, Keep::Commit, false);
        return;
    }
    switch (a) {
    case ActEdit: openBox(ctx, v, 0); return;
    case ActLimit: openLimit(ctx, v); return;
    case ActTable: v.spec = dmode::defaultTable(family(ctx), v.pic.set); computeTable(ctx, v); return;
    case ActGt: v.optn = false; v.row = 0; toPage(ctx, v, Page::Input); return;
    case ActVWin: v.back = Page::Graph; toPage(ctx, v, Page::Window); return;
    case ActPicture: v.optn = false; barFor(ctx, v); v.pictures.openPictureMenu(); return;
    case ActFade: v.optn = false; barFor(ctx, v); v.pictures.openFade(ctx); return;
    case ActCls: v.pictures.clearOverlay(); return;        // toglie l'immagine richiamata (5-22)
    case ActBgv: v.optn = false; barFor(ctx, v); v.pictures.openBgvMenu(); return;
    default: break;
    }
    switch (ev.key) {
    case Key::Optn: v.optn = !v.optn; barFor(ctx, v); return;
    case Key::Exit: case Key::AC:
        if (v.optn) { v.optn = false; barFor(ctx, v); return; }
        if (v.task && ev.is(Key::AC)) { cancel(v); return; }   // il grafico mostrato resta quello di prima
        cancel(v);
        v.row = 0;
        toPage(ctx, v, Page::Input);
        return;
    case Key::Left: case Key::Right: case Key::Up: case Key::Down: moveFocus(ctx, v, ev); if (v.optn) barFor(ctx, v); return;
    case Key::Char:
        if (!ev.ctrl && editable(v, ctx)) openBox(ctx, v, ev.ch);
        return;
    default: return;
    }
}
void onAnswer(Context& ctx, V& v, int tag) {
    const double n = evalNumber(ctx, v.shell.ask.text());
    if (tag == AskStoreList) {
        if (n != std::floor(n) || n < 1 || n > 26) throw MathError("Argument ERROR: List da 1 a 26");
        storeColumn(ctx, v, v.shell.menu.selected, static_cast<int>(n));
    } else if (tag == AskPict) {
        if (n != std::floor(n) || n < 1 || n > 20) throw MathError("Argument ERROR: Pict da 1 a 20");
        GraphSettings& g = ctx.ws.graph.settings;
        const GraphSettings old = g;
        g.background = static_cast<std::uint8_t>(n);
        g.backgroundFile.clear();
        v.pictures.load(ctx);
        if (!v.pictures.hasBackground()) { g = old; v.pictures.load(ctx); throw MathError("No File: Pict " + std::to_string(static_cast<int>(n))); }
        g.fade = v.pictures.background().fade;
        ctx.markDirty();
        setupForm(ctx, v);
        v.shell.confirm.open(tr("Usare la V-Window dello sfondo?"), 1);
    }
}
void onMenu(Context& ctx, V& v, int tag, int choice) {
    if (tag == MenuColor) chooseColor(ctx, v, choice);
    else if (tag == MenuStore) { v.shell.menu.selected = choice; v.shell.ask.open("List  [1~26]:", AskStoreList); }
}
} // namespace

std::uint16_t colorOf(const Context& ctx, Family f) { return graphview::lineColor(ctx.ws.distribution.set(f).color); }
std::vector<Slot> slots(const dmode::Set& s, Family f) {
    std::vector<Slot> out;
    if (s.region == Region::Central) { out.push_back({0, false}); out.push_back({1, false}); out.push_back({2, true}); }
    else { out.push_back({0, false}); out.push_back({1, true}); }
    for (int k = 0; k < static_cast<int>(dmode::parCount(f)); ++k) out.push_back({kPar + k, false});
    return out;
}
double slotValue(const dmode::Set& s, double p, int id) {
    if (id >= kPar) return s.par[static_cast<std::size_t>(id - kPar)];
    if (s.region == Region::Central) return id == 0 ? s.lower : id == 1 ? s.upper : p;
    return id == 0 ? s.x : p;
}
void barFor(Context& ctx, V& v) {
    const Family f = family(ctx);
    const int discrete = dist::continuous(f) ? 0 : 1;
    const FKeyMenu* m = &kEmptyMenu;
    switch (v.page) {
    case Page::Select: m = &kSelectMenu; break;
    case Page::Input: m = v.row == 0 ? &kTailMenu[discrete] : v.row == rowCount(set(ctx), f) - 1 ? &kExeMenu : &kValueMenu; break;
    case Page::Graph:
        if (v.box) break;
        if (v.limit) { m = &kLimitMenu; break; }
        m = v.optn ? &kOptnMenu[discrete * 2 + (editable(v, ctx) ? 0 : 1)] : &kGraphMenu;
        break;
    case Page::Table: m = &kTableMenu; break;
    case Page::TableSet: m = &kOkMenu; break;
    case Page::Setup: m = v.form.selected == 4 ? &kBackMenu : &kOkMenu; break;
    default: break;
    }
    v.shell.fkeys.set(m);
}
void toPage(Context& ctx, V& v, Page p) {
    v.page = p;
    markShown(ctx, p);
    barFor(ctx, v);
}
void cancel(V& v) {
    if (v.runner.running()) (void)v.runner.interrupt();
    v.runner.reset();
    v.task.reset();
    v.table = nullptr;
    v.done = nullptr;
    v.preview = false;
}
void start(V& v, std::unique_ptr<step::Task> t, std::function<void(Context&)> done, bool wait) {
    dmode::TableTask* const table = v.table;
    cancel(v);
    v.table = table && static_cast<step::Task*>(table) == t.get() ? table : nullptr;
    v.task = std::move(t);
    v.done = std::move(done);
    v.runner.start(*v.task, step::Runner::Config{200, 20});
    if (wait) { v.before = v.page; v.page = Page::Running; v.shell.fkeys.set(&kEmptyMenu); }
}
void setupForm(Context& ctx, V& v) {
    const dmode::State& s = st(ctx);
    const GraphSettings& g = ctx.ws.graph.settings;
    const AngleMode a = ctx.ws.settings.angle;
    const std::string back = g.background == 0 ? "None" : g.background <= pict::PictMemories ? "PICT " + std::to_string(g.background)
                             : files::stem(g.backgroundFile.substr(g.backgroundFile.rfind('/') + 1));
    v.form.fields = {choiceField("Angle", {"Deg", "Rad", "Gra"}, a == AngleMode::Degrees ? 0 : a == AngleMode::Radians ? 1 : 2),
                     choiceField("Grid", {"On", "Off", "Line"}, s.grid == GridMode::On ? 0 : s.grid == GridMode::Off ? 1 : 2),
                     choiceField("Axes", {"On", "Off", "Scale"}, s.axes == AxesMode::On ? 0 : s.axes == AxesMode::Off ? 1 : 2),
                     choiceField("Label", {"On", "Off"}, s.label ? 0 : 1), choiceField("Background", {back}, 0),
                     choiceField("Display", {"Norm1", "Norm2", "Fix", "Sci", "Eng"}, static_cast<int>(ctx.ws.settings.display.mode))};
    barFor(ctx, v);
}
} // namespace distui

DistributionApp::DistributionApp() = default;
DistributionApp::~DistributionApp() = default;

void DistributionApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    v.pictures.onBackground = [this](Context& c, bool yes) {
        st(c).bgWindow = yes;
        c.markDirty();
        if (v_->page == Page::Setup) setupForm(c, *v_);
    };
    const std::uint8_t shown = ctx.inStrip(AppId::Distribution) ? st(ctx).shown : 0;
    toPage(ctx, v, Page::Select);
    if (shown > 0) {
        // Striscia (EX-06): la schermata lasciata; il grafico si ricalcola.
        openInput(ctx, v);
        if (shown == 2) {
            try { execute(ctx, v); st(ctx).shown = 2; }
            catch (const std::bad_alloc&) { throw; }
            catch (const std::exception& e) { ctx.toast(e.what(), 2500); }
        }
    }
}
void DistributionApp::leave(Context&) { v_.reset(); }
std::string DistributionApp::screenName() const {
    if (!v_) return "closed";
    static const char* const n[] = {"select", "input", "detail", "graph", "window", "setup", "table", "tableset", "functions", "form", "results", "curve", "running"};
    return n[static_cast<int>(v_->page)];
}
bool DistributionApp::tick(Context& ctx) {
    if (!v_) return false;
    View& v = *v_;
    if (v.pictures.tick(ctx)) return true;
    if (!v.task) return false;
    // Errore: si torna alla schermata di prima con i valori di prima.
    const auto stop = [&] {
        const bool wait = v.page == Page::Running;
        cancel(v);
        if (wait) toPage(ctx, v, v.before);
    };
    try {
        if (v.runner.running()) v.runner.tick([&ctx] { return ctx.now(); });
    } catch (const std::bad_alloc&) {
        stop();
        throw;
    } catch (const std::exception&) {
        const bool quiet = v.preview;                      // anteprima: il valore non e' ancora finito
        stop();
        if (quiet) return true;
        throw;
    }
    if (v.runner.state() == step::State::Done) {
        const auto done = std::move(v.done);
        const std::unique_ptr<step::Task> task = std::move(v.task);
        v.done = nullptr;
        v.runner.reset();
        v.preview = false;
        if (done) done(ctx);
        if (v.limit && v.moveAgain) { v.moveAgain = false; compute(ctx, v, v.moving, nullptr, Keep::Preview, false); }
        return true;
    }
    return v.page == Page::Running || v.table != nullptr;   // un grafico a meta' non cambia lo schermo
}
void DistributionApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.page == Page::Running) {
        if (ev.is(Key::AC)) { cancel(v); toPage(ctx, v, v.before); throw MathError("Break: calcolo interrotto (AC)"); }
        return;
    }
    if (v.warning.differs) { if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) v.warning.differs = false; return; }
    if (v.pictures.key(ctx, ev, v.pic.window)) { if (v.page == Page::Setup && !v.pictures.active()) setupForm(ctx, v); return; }
    if (v.shell.menu.open && v.shell.menuTag == MenuColor && ev.key == Key::Char && ev.ch >= '1' && ev.ch <= '7') {
        v.shell.menu.close();                              // cifra a sinistra del colore (18-8)
        chooseColor(ctx, v, ev.ch - '1');
        return;
    }
    if (v.shell.modalOpen()) {
        (void)v.shell.modalKey(ev, [&](int, bool yes) { st(ctx).bgWindow = yes; ctx.markDirty(); }, [&](int tag) { onAnswer(ctx, v, tag); },
                               [&](int tag, int choice) { onMenu(ctx, v, tag, choice); });
        return;
    }
    const bool chapter = v.page == Page::Select || v.page == Page::Input || v.page == Page::Graph;
    const bool free = !v.editing && !v.box && !v.limit;
    if (chapter && free && ctx.shift() && ev.isChar('5')) { openColors(ctx, v); return; }   // FORMAT
    if (ev.is(Key::Setup)) { if (chapter && free) { cancel(v); openSetup(ctx, v); } return; }
    if (functionsKey(ctx, v, ev)) return;
    switch (v.page) {
    case Page::Select: selectKey(ctx, v, ev); return;
    case Page::Input: inputKey(ctx, v, ev); return;
    case Page::Graph: graphKey(ctx, v, ev); return;
    case Page::Detail: case Page::Window:
        if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC) || ev.is(Key::F6)) toPage(ctx, v, v.back);
        return;
    case Page::Setup: setupKey(ctx, v, ev); return;
    case Page::Table: tableKey(ctx, v, ev); return;
    case Page::TableSet: tableSetKey(ctx, v, ev); return;
    default: return;
    }
}
void DistributionApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    drawPage(ctx, *v_, c);
}
DistributionApp::Probe DistributionApp::probe(Context& ctx) const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    p.screen = screenName();
    p.row = v.page == Page::Select ? st(ctx).row : v.page == Page::Table ? v.tableRow : v.page == Page::Setup || v.page == Page::Form ? v.form.selected
            : v.page == Page::Functions ? v.kinds.selected : v.row;
    p.column = v.tableCol;
    p.focus = v.focus;
    p.formula = formulaText(v.pic.set, v.pic.p);
    p.parameters = parameterText(v.pic.set, v.pic.family);
    p.p = v.pic.p; p.x = v.pic.set.x; p.lower = v.pic.set.lower; p.upper = v.pic.set.upper;
    p.bars = v.pic.bars.size(); p.columns = v.pic.curve.size();
    for (const dmode::Bar& b : v.pic.bars) p.filled += b.in ? 1 : 0;
    p.window = v.pic.window;
    p.box = !v.box ? "" : v.boxView ? "view" : "edit";
    p.boxText = v.box ? v.boxEditor.text() : v.editing ? v.editor.text() : std::string();
    p.status = statusTitle(v);
    p.picture = v.pictures.title();
    p.limit = v.limit; p.preview = v.preview || (v.box && !v.boxView) || v.limit; p.computing = v.task != nullptr;
    p.warning = v.warning.differs; p.background = v.pictures.hasBackground();
    const char* labels[6];
    v.shell.fkeys.labels(ctx.shift(), labels);
    for (int i = 0; i < 6; ++i) p.fkeys[static_cast<std::size_t>(i)] = labels[i] ? labels[i] : "";
    if (v.shell.menu.open) p.lines = v.shell.menu.items;
    else if (v.pictures.active()) p.lines = v.pictures.rows();
    else switch (v.page) {
    case Page::Select: for (std::size_t i = 0; i < dmode::kFamilies; ++i) p.lines.emplace_back(dist::familyName(dmode::familyAt(i))); break;
    case Page::Input: p.lines = inputLines(ctx, v); break;
    case Page::Detail: for (const char* l : dmode::details(family(ctx), set(ctx).region)) p.lines.emplace_back(tr(l)); break;
    case Page::Setup: case Page::TableSet: case Page::Form: for (const FormField& f : v.form.fields) p.lines.push_back(f.label + "=" + f.text); break;
    case Page::Functions: p.lines = v.kinds.items; break;
    case Page::Results: for (const auto& r : v.results.rows) p.lines.push_back(r.first + "=" + r.second); break;
    case Page::Table: for (const dmode::Row& r : tableRows(v)) p.lines.push_back(formNumber(r.x) + "|" + formNumber(r.point) + "|" + formNumber(r.lower) + "|" + formNumber(r.upper)); break;
    case Page::Window: {
        const ViewWindow& w = v.pic.window;
        const std::pair<const char*, double> rows[] = {{"Xmin", w.xmin}, {"max", w.xmax}, {"scale", w.xscl}, {"Ymin", w.ymin}, {"max", w.ymax}, {"scale", w.yscl}};
        for (const auto& r : rows) p.lines.push_back(std::string(r.first) + "=" + formNumber(r.second));
        break;
    }
    default: break;
    }
    return p;
}
} // namespace fx::app
