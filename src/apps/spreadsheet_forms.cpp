// SPREADSHEET (v1.29.0): moduli (SEQ, FILL, STORE, RECALL, SET UP, CSV SET),
// file .pcsheet con Auto Save, CSV e dati di GRAPH e CALC. Vedi
// spreadsheet_ui.hpp; regole di Auto Save A1…A8 in ANALISI_FONTI_v1.29.0 §5.4.
#include "csv_io.hpp"
#include "expression.hpp"
#include "spreadsheet_ui.hpp"
#include "storage.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace fx::app::sheetui {
using namespace ui::theme;
namespace {
constexpr files::FileType Type = files::FileType::Spreadsheet;
constexpr std::uint32_t IdleMs = 30000, RetryMs = 60000;            // A2: riposo e distanza tra due scritture

[[noreturn]] void storageError(files::Status s) { throw MathError(std::string("Storage ERROR: ") + files::statusMessage(s)); }
files::FileSystem& storageOf(Context& ctx) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: archivio dei file non disponibile (microSD assente)");
    return *fs;
}
// Tavolozza di Statistics (Blue, Red, Magenta, Green, Cyan, Yellow, Black) e colori delle celle.
std::uint8_t toPalette(std::uint8_t cell) { static const std::uint8_t map[] = {6, 0, 1, 2, 3, 4, 5, 6}; return map[cell & 7]; }
std::uint8_t fromPalette(std::uint8_t p) {
    static const std::uint8_t map[] = {sheet::Blue, sheet::Red, sheet::Magenta, sheet::Green, sheet::Cyan, sheet::Yellow, sheet::Black};
    return p < 7 ? map[p] : static_cast<std::uint8_t>(sheet::Black);
}
} // namespace

// ================================================================ GRAPH e CALC: dati delle celle
void CellSource::load() {
    plus_ = stats::PlusState{};
    plus_.graphs = s_.stat.graphs;
    title_ = stemOf(s_);
}
void CellSource::store() {
    auto graphs = plus_.graphs;
    for (std::size_t k = 0; k < 3; ++k) {                          // gli indici sono i posti di StatSource: non si salvano
        const stats::StatGraph d = stats::defaultGraph(k);
        graphs[k].xList = d.xList; graphs[k].yList = d.yList; graphs[k].freq = d.freq; graphs[k].pieData = d.pieData; graphs[k].bar = d.bar;
    }
    if (graphs == s_.stat.graphs) return;
    s_.stat.graphs = graphs;
    changed_();
}
std::string& CellSource::text(int i) {
    if (i >= OneX) {
        std::string* const calc[] = {&s_.stat.calc.oneX, &s_.stat.calc.oneFreq, &s_.stat.calc.twoX, &s_.stat.calc.twoY, &s_.stat.calc.twoFreq};
        return *calc[std::min(i - OneX, 4)];
    }
    sheet::GraphRanges& g = s_.stat.ranges[static_cast<std::size_t>(i / GraphSlots)];
    switch (i % GraphSlots) {
    case X: return g.x;
    case Y: return g.y;
    case Freq: return g.freq;
    case Category: return g.category;
    default: return g.data[static_cast<std::size_t>(i % GraphSlots - Data1)];
    }
}
std::string CellSource::range(int i) const { return const_cast<CellSource*>(this)->text(i); }
void CellSource::setRange(int i, const std::string& t) {
    Block b;
    if (!t.empty() && !sheet::parseBlock(t, b)) throw SyntaxError("Syntax ERROR: serve un intervallo di celle (A1:A5)");
    const std::string now = t.empty() ? std::string() : sheet::blockName(b);
    if (text(i) == now) return;
    text(i) = now;
    changed_();
}
void CellSource::read(const std::vector<int>& slots) {
    std::vector<std::string> ranges;
    for (int i : slots) ranges.push_back(range(i));
    std::vector<sheet::Series> data = sheet::collect(s_.sheet, ranges);
    for (std::size_t k = 0; k < slots.size(); ++k) {
        lists_[static_cast<std::size_t>(slots[k])] = std::move(data[k].v);
        cells_[static_cast<std::size_t>(slots[k])] = std::move(data[k].cells);
    }
}
void CellSource::refreshGraph(int g) {
    const stats::GraphType t = plus_.graphs[static_cast<std::size_t>(g)].type;
    std::vector<int> slots;
    auto optional = [&](int s) { if (!range(slot(g, s)).empty()) slots.push_back(slot(g, s)); };
    if (t == stats::GraphType::Pie || t == stats::GraphType::Bar) {
        slots.push_back(slot(g, Data1));
        if (t == stats::GraphType::Bar) { optional(Data2); optional(Data3); }
    } else {
        slots.push_back(slot(g, X));
        if (stats::graphNeedsY(t)) slots.push_back(slot(g, Y));
        optional(Freq);
    }
    read(slots);
    if (t != stats::GraphType::Pie && t != stats::GraphType::Bar) return;
    // Category: le celle di fianco ai dati rimasti (le righe saltate non contano, Q18).
    std::vector<Ref>& labels = cells_[static_cast<std::size_t>(slot(g, Category))];
    labels.clear();
    Block data, names;
    if (!sheet::parseBlock(range(slot(g, Category)), names) || !sheet::parseBlock(range(slot(g, Data1)), data)) return;
    if (names.cells() != data.cells()) throw DimensionError("Dimension ERROR: Category e Data hanno un numero diverso di celle");
    const std::vector<Ref> all = sheet::blockCells(names);
    for (Ref r : cells_[static_cast<std::size_t>(slot(g, Data1))])
        labels.push_back(all[static_cast<std::size_t>((r.col - data.c0()) * data.rows() + r.row - data.r0())]);
}
void CellSource::refreshCalc(bool two) {
    std::vector<int> slots = two ? std::vector<int>{TwoX, TwoY} : std::vector<int>{OneX};
    if (!range(two ? TwoFreq : OneFreq).empty()) slots.push_back(two ? TwoFreq : OneFreq);
    read(slots);
}
std::uint16_t CellSource::ink(int i, std::size_t k) const {
    const auto& cells = cells_[static_cast<std::size_t>(i)];
    const sheet::Cell* c = k < cells.size() ? s_.sheet.cell(cells[k]) : nullptr;
    return colorOf(c ? c->format.ink : static_cast<int>(sheet::Black));
}
std::string CellSource::category(int g, std::size_t k) const {
    const auto& cells = cells_[static_cast<std::size_t>(slot(g, Category))];
    const sheet::Cell* c = k < cells.size() ? s_.sheet.cell(cells[k]) : nullptr;
    return cellText(ctx_, c, 24);
}
void CellSource::recolor(int i, std::size_t k, int color) {
    const auto& cells = cells_[static_cast<std::size_t>(i)];
    if (k >= cells.size()) return;
    const sheet::Cell* c = s_.sheet.cell(cells[k]);
    sheet::Format f = c ? c->format : sheet::Format{};
    f.ink = static_cast<std::uint8_t>(color & 7);
    s_.sheet.setFormat(cells[k], f);
    changed_();
}

// ================================================================ moduli
namespace {
std::vector<std::string> letters(bool variables) {
    std::vector<std::string> out;
    for (char ch = 'A'; ch <= 'Z'; ++ch) out.push_back(std::string(1, ch));
    if (variables) { out.emplace_back("r"); out.emplace_back("\xCE\xB8"); }
    return out;
}
// SET UP (1-37): le voci del foglio e quelle condivise che servono ai grafici (SS-125).
std::vector<SetupItem> setupItems() {
    std::vector<std::string> resid{"None"};
    for (int i = 1; i <= 26; ++i) resid.push_back("List " + std::to_string(i));
    auto& sheetOf = st;
    return {
        {"Auto Calc", {"On", "Off"}, [](const Context& c) { return c.ws.sheet.autoCalc ? 0 : 1; }, [&sheetOf](Context& c, int k) { sheetOf(c).autoCalc = k == 0; }},
        {"Show Cell", {"Val", "Form"}, [](const Context& c) { return c.ws.sheet.showFormula ? 1 : 0; }, [&sheetOf](Context& c, int k) { sheetOf(c).showFormula = k == 1; }},
        {"Move", {"Low", "Right"}, [](const Context& c) { return c.ws.sheet.moveRight ? 1 : 0; }, [&sheetOf](Context& c, int k) { sheetOf(c).moveRight = k == 1; }},
        {"Stat Wind", {"Auto", "Manual"}, [](const Context& c) { return c.ws.statistics.statWindManual ? 1 : 0; }, [](Context& c, int k) { c.ws.statistics.statWindManual = k == 1; }},
        {"Resid List", resid, [](const Context& c) { return static_cast<int>(c.ws.statistics.residList); }, [](Context& c, int k) { c.ws.statistics.residList = static_cast<std::uint8_t>(k); }},
        {"Q1Q3 Type", {"Std", "OnData"}, [](const Context& c) { return static_cast<int>(c.ws.statistics.quartiles); }, [](Context& c, int k) { c.ws.statistics.quartiles = static_cast<stats::QuartileRule>(k); }},
        {"Angle", {"Deg", "Rad", "Gra"}, [](const Context& c) { return c.ws.settings.angle == AngleMode::Degrees ? 0 : c.ws.settings.angle == AngleMode::Radians ? 1 : 2; },
         [](Context& c, int k) { c.ws.settings.angle = k == 0 ? AngleMode::Degrees : k == 1 ? AngleMode::Radians : AngleMode::Gradians; }},
        {"Display", {"Norm1", "Norm2", "Fix", "Sci", "Eng"}, [](const Context& c) { return static_cast<int>(c.ws.settings.display.mode); },
         [](Context& c, int k) { c.ws.settings.display.mode = static_cast<DisplayMode>(k); }},
    };
}
} // namespace
void openForm(Context& ctx, View& v, FormKind kind) {
    const sheet::State& s = st(ctx);
    const Block b = selection(v, s);
    const std::string cell = sheet::refName(b.a), range = sheet::blockName(b);
    std::vector<FormField> f;
    const char* title = "";
    auto letter = [&](const char* label, bool variables = false) { f.push_back(choiceField(label, letters(variables), 0)); };
    v.form = Form{};
    switch (kind) {
    case FormKind::Seq:                                            // 9-9
        title = "Sequence";
        f = {textField("Expr", ""), textField("Var", "X"), textField("Start", ""), textField("End", ""), textField("Incre", "1"), textField("1st Cell", cell)};
        break;
    case FormKind::Fill: {                                         // 9-16: la formula della prima cella
        title = "Fill";
        const sheet::Cell* c = s.sheet.cell(b.a);
        f = {textField("Formula", c ? sheet::editText(*c) : std::string()), textField("Cell Range", range)};
        break;
    }
    case FormKind::StoreVar: title = "Store In Variable"; f = {textField("Cell Value", cell)}; letter("Var", true); break;
    case FormKind::StoreList: title = "Store In List Memory"; f = {textField("Cell Range", range), textField("List[1~26]", "1")}; break;
    case FormKind::StoreFile: title = "Store In List File"; f = {textField("Cell Range", range), textField("File[1~6]", "1")}; break;
    case FormKind::StoreMat: title = "Store In Matrix Memory"; f = {textField("Cell Range", range)}; letter("Mat Name"); break;
    case FormKind::StoreVct: title = "Store In Vector Memory"; f = {textField("Cell Range", range)}; letter("Vct Name"); break;
    case FormKind::RecallList: title = "Recall From List Memory"; f = {textField("List[1~26]", "1"), textField("1st Cell", cell)}; break;
    case FormKind::RecallFile: title = "Recall From List File"; f = {textField("File[1~6]", "1"), textField("1st Cell", cell)}; break;
    case FormKind::RecallMat: title = "Recall From Mat Mem"; letter("Mat Name"); f.push_back(textField("1st Cell", cell)); break;
    case FormKind::RecallVct: title = "Recall From Vct Mem"; letter("Vct Name"); f.push_back(textField("1st Cell", cell)); break;
    case FormKind::Setup: title = "SET UP (Spreadsheet)"; fillSetup(ctx, setupItems(), v.form); break;
    case FormKind::CsvSet:                                         // 3-20
        title = "CSV Format";
        f = {choiceField("CSV Separator", {",", ";"}, ctx.ws.settings.csvSeparator == ';' ? 1 : 0),
             choiceField("CSV Decimal", {".", ","}, ctx.ws.settings.csvDecimal == ',' ? 1 : 0)};
        break;
    default: return;
    }
    if (kind != FormKind::Setup) v.form.fields = std::move(f);
    v.formKind = kind;
    v.formTitle = title;
    v.screen = Screen::Form;
}
namespace {
const std::string& textOf(const View& v, std::size_t i) { return v.form.fields.at(i).text; }
double numberOf(Context& ctx, const View& v, std::size_t i) {       // anche con riferimenti di cella
    if (textOf(v, i).empty()) throw SyntaxError("Syntax ERROR: " + v.form.fields[i].label + " mancante");
    sheet::checkExpression(textOf(v, i));
    return sheet::Evaluator(st(ctx).sheet, ctx.ws.evalContext()).evaluate(textOf(v, i));
}
int indexOf(Context& ctx, const View& v, std::size_t i, int max) {
    const double n = numberOf(ctx, v, i);
    if (n != std::floor(n) || n < 1 || n > max) throw MathError("Argument ERROR: " + v.form.fields[i].label);
    return static_cast<int>(n) - 1;
}
Block rangeOf(const View& v, std::size_t i) {
    Block b;
    std::string t;
    for (char ch : textOf(v, i)) if (ch != ' ') t += ch;
    if (!sheet::parseBlock(t, b)) throw SyntaxError("Syntax ERROR: " + v.form.fields[i].label + " non valido");
    return Block{Ref{b.c0(), b.r0()}, Ref{b.c1(), b.r1()}};
}
Ref cellOf(const View& v, std::size_t i) {
    const Block b = rangeOf(v, i);
    if (!b.single()) throw SyntaxError("Syntax ERROR: " + v.form.fields[i].label + ": una cella sola");
    return b.a;
}
void line(const Block& b) { if (b.rows() > 1 && b.columns() > 1) throw DimensionError("Dimension ERROR: una sola riga o una sola colonna"); }
CalcValue matrixOf(const sheet::Values& x, ValueType type) {
    CalcValue m = CalcValue::matrix(x.rows, x.cols, type);
    m.re = x.v;
    return m;
}
sheet::Values valuesOf(const CalcValue& m, const char* name) {
    if (m.empty()) throw MathError(std::string("Memory ERROR: ") + name + " non definita");
    if (m.complex() && std::any_of(m.im.begin(), m.im.end(), [](double d) { return d != 0; })) throw MathError("Non-Real ERROR: elementi complessi");
    sheet::Values x;
    x.rows = m.rows;
    x.cols = m.cols;
    x.v = m.re;
    return x;
}
void recalled(Context& ctx, View& v, Ref first, const sheet::Values& x) {
    sheet::Change change = sheet::recallChange(st(ctx).sheet, first, x);
    stopWork(v);
    st(ctx).sheet.apply(std::move(change));
    changed(ctx, v, {});
}
void runForm(Context& ctx, View& v) {
    if (afterRecalc(v, [&ctx, &v] { runForm(ctx, v); })) return;
    sheet::State& s = st(ctx);
    ctx.ws.apply();
    auto close = [&] { v.screen = Screen::Grid; v.formKind = FormKind::None; clearSelection(v); };
    switch (v.formKind) {
    case FormKind::Seq: {
        sheet::Sequence q;
        q.expression = textOf(v, 0);
        if (q.expression.empty()) throw SyntaxError("Syntax ERROR: Expr mancante");
        if (textOf(v, 1).size() != 1) throw MathError("Argument ERROR: Var e' una lettera");
        q.variable = textOf(v, 1)[0];
        q.start = numberOf(ctx, v, 2);
        q.end = numberOf(ctx, v, 3);
        q.step = numberOf(ctx, v, 4);
        q.first = cellOf(v, 5);
        q.right = s.moveRight;
        stopWork(v);
        edit(ctx, v, std::make_unique<sheet::SequenceTask>(s.sheet, q, ctx.ws.evalContext()), "SEQ", false, [close] { close(); });
        return;
    }
    case FormKind::Fill: {
        const Block b = rangeOf(v, 1);
        stopWork(v);
        edit(ctx, v, std::make_unique<sheet::FillTask>(s.sheet, b, textOf(v, 0), ctx.ws.evalContext()), "FILL", false, [close] { close(); });
        return;
    }
    case FormKind::StoreVar: {
        const Ref r = cellOf(v, 0);
        double x = 0;
        if (!s.sheet.numberAt(r, x)) throw MathError("Argument ERROR: " + sheet::refName(r) + " non contiene un numero");   // 9-35
        const int k = v.form.fields[1].choice;
        ctx.ws.memory.store(k < 26 ? static_cast<char>('A' + k) : k == 26 ? CalculatorMemory::RSlot : CalculatorMemory::ThetaSlot, x);
        break;
    }
    case FormKind::StoreList: {
        const Block b = rangeOf(v, 0);
        const int k = indexOf(ctx, v, 1, 26);
        line(b);
        sheet::Values x = sheet::blockValues(s.sheet, b);
        for (std::uint8_t& c : x.ink) c = toPalette(c);
        ctx.ws.storeListColumns(ctx.ws.settings.listFile, static_cast<std::size_t>(k), {std::move(x.v)}, {std::move(x.ink)});
        break;
    }
    case FormKind::StoreFile: {                                    // 9-34: una colonna per lista, da List 1
        const Block b = rangeOf(v, 0);
        const int file = indexOf(ctx, v, 1, 6);
        const sheet::Values x = sheet::blockValues(s.sheet, b);
        std::vector<std::vector<double>> columns(x.cols);
        std::vector<std::vector<std::uint8_t>> colors(x.cols);
        for (std::size_t i = 0; i < x.v.size(); ++i) { columns[i % x.cols].push_back(x.v[i]); colors[i % x.cols].push_back(toPalette(x.ink[i])); }
        ctx.ws.storeListColumns(static_cast<std::size_t>(file), 0, std::move(columns), std::move(colors));
        break;
    }
    case FormKind::StoreMat: ctx.ws.storeMatrix(static_cast<std::size_t>(v.form.fields[1].choice), matrixOf(sheet::blockValues(s.sheet, rangeOf(v, 0)), ValueType::Matrix)); break;
    case FormKind::StoreVct: {
        const Block b = rangeOf(v, 0);
        line(b);
        ctx.ws.storeVector(static_cast<std::size_t>(v.form.fields[1].choice), matrixOf(sheet::blockValues(s.sheet, b), ValueType::Vector));
        break;
    }
    case FormKind::RecallList: {
        const auto k = static_cast<std::size_t>(indexOf(ctx, v, 0, 26));
        const Ref first = cellOf(v, 1);
        const std::size_t file = ctx.ws.settings.listFile;
        sheet::Values x;
        x.v = ctx.ws.listsOfFile(file)[k];
        for (std::size_t i = 0; i < x.v.size(); ++i) x.ink.push_back(fromPalette(ctx.ws.listDataColor(file, k, i)));
        x.rows = s.moveRight ? 1 : x.v.size();
        x.cols = s.moveRight ? x.v.size() : 1;
        if (x.v.empty()) throw DimensionError("Dimension ERROR: List " + std::to_string(k + 1) + " vuota");
        recalled(ctx, v, first, x);
        close();
        return;
    }
    case FormKind::RecallFile: {
        const auto file = static_cast<std::size_t>(indexOf(ctx, v, 0, 6));
        const Ref first = cellOf(v, 1);
        const auto& lists = ctx.ws.listsOfFile(file);
        sheet::Values x;
        for (std::size_t k = 0; k < lists.size(); ++k) if (!lists[k].empty()) { x.cols = k + 1; x.rows = std::max(x.rows, lists[k].size()); }
        if (x.cols == 0) throw DimensionError("Dimension ERROR: File " + std::to_string(file + 1) + " vuoto");
        for (std::size_t r = 0; r < x.rows; ++r)
            for (std::size_t k = 0; k < x.cols; ++k) {
                const bool has = r < lists[k].size();              // oltre la fine di una lista le celle non cambiano
                x.present.push_back(has ? 1 : 0);
                x.v.push_back(has ? lists[k][r] : 0);
                x.ink.push_back(has ? fromPalette(ctx.ws.listDataColor(file, k, r)) : static_cast<std::uint8_t>(sheet::Black));
            }
        recalled(ctx, v, first, x);
        close();
        return;
    }
    case FormKind::RecallMat: recalled(ctx, v, cellOf(v, 1), valuesOf(ctx.ws.matrices.mat[static_cast<std::size_t>(v.form.fields[0].choice)], "la matrice")); close(); return;
    case FormKind::RecallVct: recalled(ctx, v, cellOf(v, 1), valuesOf(ctx.ws.matrices.vct[static_cast<std::size_t>(v.form.fields[0].choice)], "il vettore")); close(); return;
    default: return;
    }
    ctx.markDirty();                                               // STORE: cambiano le memorie, non il foglio
    ctx.toast("Salvato");
    close();
}
void closeSettings(Context& ctx, View& v) {
    if (v.formKind == FormKind::CsvSet) {
        const csv::Format f{v.form.fields[0].choice == 1 ? ';' : ',', v.form.fields[1].choice == 1 ? ',' : '.'};
        if (const std::string bad = csv::validate(f); !bad.empty()) throw MathError("Argument ERROR: " + bad);
        ctx.ws.settings.csvSeparator = f.separator;
        ctx.ws.settings.csvDecimal = f.decimal;
        ctx.markDirty();
    } else {
        const bool wasAuto = st(ctx).autoCalc;
        const AngleMode angle = ctx.ws.settings.angle;
        applySetup(ctx, setupItems(), v.form);
        ctx.ws.apply();
        ctx.markDirty();
        v.shownDirty = true;
        // Auto Calc appena acceso, o un'unita' d'angolo nuova: i valori si aggiornano.
        if (st(ctx).autoCalc && (!wasAuto || angle != ctx.ws.settings.angle)) recalc(ctx, v, {}, false);
    }
    v.screen = Screen::Grid;
    v.formKind = FormKind::None;
}
} // namespace
void formKey(Context& ctx, View& v, const KeyEvent& ev) {
    const bool settings = v.formKind == FormKind::Setup || v.formKind == FormKind::CsvSet;
    if (v.form.editing()) {
        if (ev.is(Key::F6)) { KeyEvent exe; exe.key = Key::Exe; (void)v.form.key(ctx, exe); runForm(ctx, v); return; }   // F6 conferma ed esegue
        (void)v.form.key(ctx, ev);
        return;
    }
    if (settings) {
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) { closeSettings(ctx, v); return; }
        (void)v.form.key(ctx, ev);
        return;
    }
    FormField& f = v.form.fields[static_cast<std::size_t>(v.form.selected)];
    if (ev.is(Key::Exit)) { v.screen = Screen::Grid; v.formKind = FormKind::None; return; }
    if (ev.is(Key::F6) || ev.is(Key::Exe)) { runForm(ctx, v); return; }
    if (f.type == FormField::Type::Choice && ev.key == Key::Char && !ev.ctrl) {                      // Var, Mat, Vct: la lettera digitata
        const std::string t(1, ev.ch == 'r' ? 'r' : static_cast<char>(std::toupper(static_cast<unsigned char>(ev.ch))));
        for (std::size_t i = 0; i < f.choices.size(); ++i)
            if (f.choices[i] == t || (t == "r" && f.choices.size() == 26 && f.choices[i] == "R")) { f.choice = static_cast<int>(i); f.text = f.choices[i]; }
        return;
    }
    if (f.type != FormField::Type::Choice && ev.is(Key::Right)) { KeyEvent exe; exe.key = Key::Exe; (void)v.form.key(ctx, exe); return; }   // modifica il testo che c'e'
    (void)v.form.key(ctx, ev);
}

// ================================================================ file .pcsheet e Auto Save
namespace {
std::string pathOf(const std::string& file) { return files::TypedStore::path(Type, file); }
// Nome del file su cui scrivere (A6): quello del foglio se sulla scheda non c'e' o e'
// l'ultima versione scritta o letta, altrimenti il primo nome libero.
files::Status targetFile(files::FileSystem& fs, const sheet::State& s, std::string& file) {
    file = s.file;
    std::uint32_t crc = 0;
    files::Status found = files::typedPayloadCrc(fs, pathOf(file), crc);
    if (found == files::Status::NotFound) return files::Status::Ok;
    if (found == files::Status::Ok && s.synced && crc == s.fileCrc) return files::Status::Ok;
    if (found != files::Status::Ok && found != files::Status::Corrupt) return found;
    files::TypedStore store(fs);
    std::vector<std::uint8_t> payload;
    if (store.open(Type, file, payload) == files::Status::Ok) {
        sheet::Sheet other;
        if (sheet::decodeFile(payload.data(), payload.size(), other) && other == s.sheet) return files::Status::Ok;     // le stesse celle
    }
    const std::string stem = TypedFileMenu::stem(s.file);
    const std::size_t max = files::fileType(Type).maxNameLength;
    for (int k = 2; k < 1000; ++k) {
        const std::string n = std::to_string(k);
        const std::string name = files::TypedStore::fileName(Type, stem.substr(0, max - n.size()) + n);
        files::Entry e;
        const files::Status st = fs.stat(pathOf(name), e);
        if (st == files::Status::NotFound) { file = name; return files::Status::Ok; }
        if (st != files::Status::Ok) return st;
    }
    return files::Status::Exists;
}
files::Status beginWrite(Context& ctx, View& v) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) return files::Status::NoCard;
    sheet::State& s = st(ctx);
    files::Status status = fs->status();
    if (status != files::Status::Ok) return status;
    if ((status = fs->makeDirs(files::fileType(Type).folder)) != files::Status::Ok) return status;
    std::string file;
    if ((status = targetFile(*fs, s, file)) != files::Status::Ok) return status;
    std::vector<std::uint8_t> payload = sheet::encodeFile(s.sheet, s.stat);
    if (payload.size() > files::fileType(Type).maxBytes) return files::Status::TooLarge;
    v.writerCrc = storage::crc32(payload.data(), payload.size());
    v.writerFile = file;
    v.writerRevision = v.revision;
    v.writer = std::make_unique<files::AtomicWrite>(*fs, pathOf(file), files::encodeTypedFile(Type, payload));
    return files::Status::Ok;
}
files::Status endWrite(Context& ctx, View& v) {
    sheet::State& s = st(ctx);
    const files::Status status = v.writer->status();
    v.writer.reset();
    if (status != files::Status::Ok) return status;
    if (v.writerFile != s.file) {
        ctx.toast("Salvato come " + TypedFileMenu::stem(v.writerFile) + " (" + stemOf(s) + " e' diverso)", 3500);
        s.file = v.writerFile;
    }
    s.fileCrc = v.writerCrc;
    s.synced = true;
    if (v.writerRevision == v.revision) s.unsaved = false;          // altrimenti e' cambiato mentre si scriveva
    v.saveFailed = false;
    ctx.markDirty();
    return files::Status::Ok;
}
std::string shortReason(files::Status s) {                          // l'avviso sta su una riga (47 caratteri)
    switch (s) {
    case files::Status::NoCard: return "SD assente";
    case files::Status::Full: return "SD piena";
    case files::Status::IoError: return "SD protetta o estratta";
    default: return files::statusMessage(s);
    }
}
void failed(Context& ctx, View& v, files::Status s) {               // A4: avviso una volta, il foglio resta nel record
    if (!v.saveFailed) ctx.toast(stemOf(st(ctx)) + " non salvato: " + shortReason(s), 3500);
    v.saveFailed = true;
}
} // namespace
void finishWriter(Context& ctx, View& v) {
    if (!v.writer) return;
    step::Budget all;
    while (!v.writer->step(all)) {}
    (void)endWrite(ctx, v);
}
bool saveNow(Context& ctx, View& v, std::string* error) {
    if (inStrip(ctx) || st(ctx).detached) return true;              // A8; un foglio solo per nome e' gia' nel suo file
    finishWriter(ctx, v);
    if (!st(ctx).unsaved) return true;
    files::Status s = beginWrite(ctx, v);
    if (s == files::Status::Ok) {
        step::Budget all;
        while (!v.writer->step(all)) {}
        s = endWrite(ctx, v);
    }
    v.lastTry = ctx.now();
    v.tried = true;
    if (s == files::Status::Ok) return true;
    v.saveFailed = true;
    if (error) *error = shortReason(s);
    return false;
}
bool autoSaveTick(Context& ctx, View& v) {
    if (v.writer) {
        step::Budget one(1, 0, nullptr);
        if (!v.writer->step(one)) return false;
        const files::Status s = endWrite(ctx, v);
        if (s != files::Status::Ok) failed(ctx, v, s);
        return true;
    }
    if (!st(ctx).unsaved || inStrip(ctx) || v.runner.running()) return false;
    const std::uint32_t now = ctx.now();
    if (now - v.lastKey < IdleMs || (v.tried && now - v.lastTry < RetryMs)) return false;
    v.lastTry = now;
    v.tried = true;
    const files::Status s = beginWrite(ctx, v);
    if (s == files::Status::Ok) return false;
    failed(ctx, v, s);
    return true;
}
void newSheet(Context& ctx, View& v, const std::string& file) {     // foglio vuoto con questo nome
    stopWork(v);
    v.recalcAgain = false;
    sheet::State& s = st(ctx);
    s.sheet.clearAll();
    s.stat = sheet::StatSetup{};
    s.cursor = Ref{0, 1};
    s.top = 1;
    s.left = 0;
    s.file = file;
    s.unsaved = s.synced = s.detached = false;
    s.fileCrc = 0;
    clearSelection(v);
    v.pasting = false;
    v.clip = sheet::Clipboard{};
    v.statFilled = v.saveFailed = v.tried = false;
    v.circular = 0;
    ++v.revision;
    ctx.markDirty();
}
void loadSheet(Context& ctx, View& v, const std::string& file) {
    const std::vector<std::uint8_t> payload = v.files.load(ctx, file);
    sheet::Sheet cells;
    sheet::StatSetup stat;
    if (!sheet::decodeFile(payload.data(), payload.size(), cells, stat)) throw MathError("Data ERROR: " + file + " danneggiato");
    sheet::State& s = st(ctx);
    const sheet::State old = [&] { sheet::State o; o.cursor = s.cursor; o.top = s.top; o.left = s.left; return o; }();
    const bool again = s.detached && s.file == file;                // riletto per nome: il cursore resta
    const std::string own = s.file;
    newSheet(ctx, v, inStrip(ctx) ? own : file);
    if (again) { s.cursor = old.cursor; s.top = old.top; s.left = old.left; }
    s.sheet = std::move(cells);
    s.stat = std::move(stat);
    if (!inStrip(ctx)) { s.synced = true; s.fileCrc = storage::crc32(payload.data(), payload.size()); }
    if (s.autoCalc) recalc(ctx, v, {}, false);                     // 9-5: Auto Calc all'apertura
}
namespace {
void replaceSheet(Context& ctx, View& v, const std::string& file, bool fresh) {
    if (fresh) {
        files::FileSystem* fs = userFiles(ctx);
        if (fs && files::TypedStore(*fs).exists(Type, file)) { loadSheet(ctx, v, file); return; }                       // 9-3: NEW di un file che c'e' lo apre
        newSheet(ctx, v, file);
        st(ctx).unsaved = true;                                    // il file nasce alla prima scrittura, anche vuoto
        std::string error;
        (void)saveNow(ctx, v, &error);
        return;
    }
    loadSheet(ctx, v, file);
}
// NEW e OPEN (A5): prima si salva il foglio aperto; se non si riesce, conferma.
void requestSheet(Context& ctx, View& v, const std::string& file, bool fresh) {
    std::string error;
    if (!saveNow(ctx, v, &error)) {
        v.pendingFile = file;
        v.pendingNew = fresh;
        v.shell.confirm.open(stemOf(st(ctx)) + " non salvato: perderlo?", ConfirmUnsaved);
        return;
    }
    replaceSheet(ctx, v, file, fresh);
}
} // namespace
void fileConfirmed(Context& ctx, View& v, int tag) {
    if (tag == ConfirmUnsaved) { replaceSheet(ctx, v, v.pendingFile, v.pendingNew); return; }
    if (tag != ConfirmDelFile) return;
    finishWriter(ctx, v);
    v.files.remove(ctx, v.pendingFile);
    if (v.pendingFile == st(ctx).file && !inStrip(ctx)) newSheet(ctx, v, files::TypedStore::fileName(Type, sheet::DefaultName));   // 9-4
    v.files.openList(ctx);
}
void fileAction(Context& ctx, View& v, int a) {
    const sheet::State& s = st(ctx);
    switch (a) {
    case ActNew: v.files.openNew(); return;
    case ActOpen: (void)saveNow(ctx, v); v.files.openList(ctx); return;                                                 // l'elenco mostra anche il foglio aperto
    case ActSaveAs: finishWriter(ctx, v); v.files.openSaveAs(ctx, stemOf(s)); return;
    case ActRecalc: recalc(ctx, v, {}, true, true); return;        // 9-5: con qualsiasi Auto Calc
    case ActCsvSet: openForm(ctx, v, FormKind::CsvSet); return;
    case ActCsvLoad: case ActCsvSave: {
        std::vector<std::string> names;
        const files::Status st = csv::list(storageOf(ctx), names);
        if (st != files::Status::Ok) storageError(st);
        v.csvSaving = a == ActCsvSave;
        if (v.csvSaving) { v.csv.setExisting(names); v.csv.openName("CSV SAVE\xC2\xB7" "AS", stemOf(s)); }
        else v.csv.openList("CSV LOAD", std::move(names));
        return;
    }
    default: return;
    }
}
void filesKey(Context& ctx, View& v, const KeyEvent& ev) {
    const TypedFileMenu::Purpose purpose = v.files.purpose();
    if (purpose == TypedFileMenu::Purpose::Open && ev.is(Key::F1)) {                                                   // 9-4: DELETE dalla lista
        const std::string file = v.files.selectedFile();
        if (file.empty()) return;
        v.pendingFile = file;
        v.shell.confirm.open("Eliminare " + file + "?", ConfirmDelFile);
        return;
    }
    if (v.files.key(ev) != 1) return;
    const std::string file = v.files.file();
    if (purpose != TypedFileMenu::Purpose::SaveAs) { requestSheet(ctx, v, file, purpose == TypedFileMenu::Purpose::New); return; }
    sheet::State& s = st(ctx);
    const std::vector<std::uint8_t> payload = sheet::encodeFile(s.sheet, s.stat);
    v.files.save(ctx, file, payload);
    if (!inStrip(ctx)) {                                           // da una striscia si esporta una copia (A8)
        s.file = file;
        s.synced = true;
        s.unsaved = false;
        s.fileCrc = storage::crc32(payload.data(), payload.size());
        v.saveFailed = false;
        ctx.markDirty();
    }
    ctx.toast("Salvato " + file);
}
namespace {
void saveCsv(Context& ctx, View& v, const std::string& name) {      // 9-4: i valori mostrati, senza ricalcolare
    if (afterRecalc(v, [&ctx, &v, name] { saveCsv(ctx, v, name); })) return;
    auto task = std::make_unique<sheet::CsvSaveTask>(st(ctx).sheet, csv::formatOf(ctx.ws));
    const sheet::CsvSaveTask* t = task.get();
    run(ctx, v, std::move(task), "CSV", [&ctx, t, name] {
        const files::Status s = csv::save(storageOf(ctx), name, t->text());
        if (s != files::Status::Ok) storageError(s);
        ctx.toast("Salvato " + name + ".csv");
    });
}
void loadCsv(Context& ctx, View& v, const std::string& name) {
    std::vector<std::uint8_t> bytes;
    const files::Status s = csv::load(storageOf(ctx), name, bytes);
    if (s != files::Status::Ok) storageError(s);
    auto task = std::make_unique<sheet::CsvLoadTask>(std::move(bytes), csv::formatOf(ctx.ws));
    sheet::CsvLoadTask* t = task.get();
    run(ctx, v, std::move(task), "CSV", [&ctx, &v, t] {            // 9-4: sostituisce tutto il foglio
        sheet::State& s = st(ctx);
        s.sheet = t->take();
        s.cursor = Ref{0, 1};
        s.top = 1;
        s.left = 0;
        clearSelection(v);
        v.circular = 0;
        changed(ctx, v, {});
    });
}
} // namespace
void csvKey(Context& ctx, View& v, const KeyEvent& ev) {
    if (v.csv.key(ev) != 1) return;
    const std::string name = v.csv.name();
    ctx.ws.apply();
    if (v.csvSaving) saveCsv(ctx, v, name);
    else loadCsv(ctx, v, name);
}
} // namespace fx::app::sheetui
