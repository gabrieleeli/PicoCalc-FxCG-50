// Nucleo di Spreadsheet: celle, immissione, espressioni e ricalcolo (vedi spreadsheet.hpp).
#include "spreadsheet.hpp"
#include "binding.hpp"
#include "limits.hpp"
#include "mem_pools.hpp"
#include "spreadsheet_internal.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace fx::sheet {
namespace {
bool letter(char c) noexcept { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
bool digit(char c) noexcept { return c >= '0' && c <= '9'; }
// Riferimento intero in s[p] con i $ facoltativi: fine o npos.
std::size_t refAt(const std::string& s, std::size_t p, Ref& r) noexcept {
    if (p < s.size() && s[p] == '$') ++p;
    if (p >= s.size() || !letter(s[p])) return std::string::npos;
    r.col = std::tolower(static_cast<unsigned char>(s[p])) - 'a';
    ++p;
    if (p < s.size() && s[p] == '$') ++p;
    const std::size_t d = p;
    int row = 0;
    while (p < s.size() && digit(s[p]) && p - d < 4) row = row * 10 + (s[p++] - '0');
    if (p == d || p - d > 3 || s[d] == '0') return std::string::npos;
    r.row = row;
    return p;
}
ParseOptions cellOptions() {
    ParseOptions o;
    o.cellReferences = true;
    return o;
}
bool isTest(const ast::Node& n) {
    return n.kind == ast::Kind::Binary && (n.text == "=" || n.text == "n") && n.children.size() == 2 && n.children[0] && n.children[1];
}
bool isMark(const ast::Node& n) { return n.kind == ast::Kind::Token && !n.text.empty() && (n.text[0] == '"' || n.text == "cellmark_error" || n.text == "cellmark_blank"); }
bool isCell(const ast::Node& n) { return n.kind == ast::Kind::Token && (n.text == "cellmark_out" || isCellVariableName(n.text)); }
// Q30: la calcolatrice conta in decimale: 0,1 + 0,2 e' 0,3 e sin 30 e' 0,5. Se il
// numero con 12 cifre significative dista meno di 4 unita' dell'ultimo bit, e' lui.
double decimal(double v) noexcept {
    if (v == 0 || !std::isfinite(v)) return v == 0 ? 0 : v;
    const int e = 11 - static_cast<int>(std::floor(std::log10(std::abs(v))));
    if (e < -22 || e > 22) return v;
    static const double p10[] = {1, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
    const double m = std::nearbyint(e >= 0 ? v * p10[e] : v / p10[-e]);        // al piu' 12 cifre: esatto
    const double r = e >= 0 ? m / p10[e] : m * p10[-e];
    return std::abs(r - v) <= 8.9e-16 * std::abs(v) ? r : v;
}
// ERROR, BLANK e i testi solo in <cella>= o ≠ (SS-99); visita iterativa.
void checkMarks(const ast::Node& root) {
    if (isMark(root)) throw SyntaxError("Syntax ERROR: un testo si confronta solo con una cella", root.pos, root.len);
    std::vector<const ast::Node*> stack{&root};
    while (!stack.empty()) {
        const ast::Node* n = stack.back();
        stack.pop_back();
        if (isTest(*n) && ((isMark(*n->children[0]) && isCell(*n->children[1])) || (isMark(*n->children[1]) && isCell(*n->children[0])))) continue;
        for (const auto& c : n->children) {
            if (!c) continue;
            // Le stringhe delle funzioni del calcolatore (InvNormCD("L",...)) restano argomenti.
            if (isMark(*c) && !(n->kind == ast::Kind::Call && c->text[0] == '"' && n->text != "cellif"))
                throw SyntaxError("Syntax ERROR: ERROR, BLANK e i testi si confrontano solo con una cella", c->pos, c->len);
            stack.push_back(c.get());
        }
    }
}
} // namespace

// ---------------------------------------------------------------- nomi
std::string refName(Ref r) { return std::string(1, static_cast<char>('A' + r.col)) + std::to_string(r.row); }
bool parseRef(const std::string& text, Ref& out) noexcept {
    Ref r;
    if (refAt(text, 0, r) != text.size() || !r.valid()) return false;
    out = r;
    return true;
}
std::string blockName(const Block& b) {
    if (b.single()) return refName(b.a);
    return refName(Ref{b.c0(), b.r0()}) + ":" + refName(Ref{b.c1(), b.r1()});
}
bool parseBlock(const std::string& text, Block& out) noexcept {
    Block b;
    const std::size_t e = refAt(text, 0, b.a);
    if (e == std::string::npos || !b.a.valid()) return false;
    if (e == text.size()) { b.b = b.a; out = b; return true; }
    if (text[e] != ':' || refAt(text, e + 1, b.b) != text.size() || !b.b.valid()) return false;
    out = b;
    return true;
}
const char* errorName(Err e) noexcept {
    static const char* const names[] = {"", "Syntax ERROR", "Math ERROR", CircularError, "Range ERROR", "Argument ERROR",
                                        "Dimension ERROR", "Non-Real ERROR", "Memory ERROR", "Stack ERROR", "ERROR"};
    return names[static_cast<std::size_t>(e) < static_cast<std::size_t>(Err::Count) ? static_cast<std::size_t>(e) : 0];
}
Err errorCode(const std::string& message) noexcept {
    for (int k = 1; k < static_cast<int>(Err::Other); ++k) {
        const char* n = errorName(static_cast<Err>(k));
        if (message.compare(0, std::strlen(n), n) == 0) return static_cast<Err>(k);
    }
    return Err::Other;
}
std::uint16_t packFormat(const Format& f) noexcept {
    return static_cast<std::uint16_t>(f.ink | (f.area << 4) | (f.normal ? 0x100 : 0));
}
bool unpackFormat(std::uint16_t v, Format& out) noexcept {
    const Format f{static_cast<std::uint8_t>(v & 15u), static_cast<std::uint8_t>((v >> 4) & 15u), (v & 0x100u) != 0};
    if (f.ink >= ColorCount || f.area >= ColorCount || (v & 0xFE00u)) return false;
    out = f;
    return true;
}
bool Condition::operator==(const Condition& o) const noexcept {
    return expression == o.expression && op == o.op && kind == o.kind && value == o.value && has1 == o.has1 && has2 == o.has2 && v1 == o.v1 &&
           v2 == o.v2 && expr == o.expr && hasFormat == o.hasFormat && format == o.format;
}
bool isDefault(const CondSet& s) noexcept { return s[0].isDefault() && s[1].isDefault(); }
std::string editText(const Cell& c) {
    if (c.kind != Kind::Number) return c.text;
    char b[40];
    std::snprintf(b, sizeof b, "%.15G", c.value);
    return b;
}
Limits limitsNow() noexcept {
    return limits::ram().graphLayerCache ? Limits{26000, RecordBytes} : Limits{3000, 48u * 1024u};   // con la PSRAM / solo SRAM
}

// ---------------------------------------------------------------- foglio
std::size_t Sheet::cost(const Cell& c) noexcept {
    std::size_t n = 3;                                             // chiave, tipo
    if (!c.format.isDefault()) n += 2;
    if (c.cond) n += 2;
    switch (c.kind) {
    case Kind::Number: return n + (detail::shortInt(c.value) ? 2 : 8);
    case Kind::Text: return n + 2 + c.text.size();
    case Kind::Formula: return n + 2 + c.text.size();
    default: return n;
    }
}
void Sheet::clearAll() noexcept {
    cells_.clear();
    bytes_ = 0;
    conds_.clear();
    condIndex_.clear();
}
const Cell* Sheet::cell(Ref r) const noexcept {
    const auto it = cells_.find(key(r));
    return it == cells_.end() ? nullptr : &it->second;
}
bool Sheet::numberAt(Ref r, double& out) const noexcept {
    const Cell* c = cell(r);
    if (!c || !c->numeric()) return false;
    out = c->value;
    return true;
}
void Sheet::check(const Change& change) const {
    std::size_t cells = cells_.size(), bytes = bytes_;
    auto remove = [&](std::uint32_t k) {
        const auto it = cells_.find(k);
        if (it != cells_.end()) { --cells; bytes -= cost(it->second); }
    };
    for (std::uint32_t k : change.drop) if (!change.put.count(k)) remove(k);
    for (const auto& [k, c] : change.put) {
        remove(k);
        if (!c.plain()) { ++cells; bytes += cost(c); }
    }
    const Limits l = limitsNow();
    if ((cells > l.cells && cells > cells_.size()) || (bytes > l.bytes && bytes > bytes_))
        throw MathError("Memory ERROR: foglio troppo grande per la memoria");
}
void Sheet::apply(Change&& change) {
    check(change);
    // I nodi esistono gia' (li ha allocati chi ha preparato il Change): da qui niente puo' fallire.
    for (std::uint32_t k : change.drop) {
        const auto it = cells_.find(k);
        if (it != cells_.end()) { bytes_ -= cost(it->second); cells_.erase(it); }
    }
    while (!change.put.empty()) {
        auto node = change.put.extract(change.put.begin());
        const auto it = cells_.find(node.key());
        if (it != cells_.end()) { bytes_ -= cost(it->second); cells_.erase(it); }
        if (node.mapped().plain()) continue;
        bytes_ += cost(node.mapped());
        cells_.insert(std::move(node));
    }
}
void Sheet::put(Ref r, Cell c) {
    if (!r.valid()) throw MathError("Range ERROR: cella fuori dal foglio");
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    Change change;
    change.put.emplace(key(r), std::move(c));
    apply(std::move(change));
}
namespace {
Cell withContent(const Cell* old, Cell content) {
    if (old) { content.format = old->format; content.cond = old->cond; }
    return content;
}
Cell formulaCell(std::string text) {
    Cell c;
    c.kind = Kind::Formula;
    c.text = std::move(text);
    c.computed = false;
    return c;
}
} // namespace
void Sheet::setNumber(Ref r, double v) {
    Cell c;
    c.kind = Kind::Number;
    c.value = v == 0 ? 0 : v;
    put(r, withContent(cell(r), std::move(c)));
}
void Sheet::setText(Ref r, const std::string& quoted) {
    Cell c;
    c.kind = Kind::Text;
    c.text = !quoted.empty() && quoted[0] == '"' ? quoted : "\"" + quoted;
    put(r, withContent(cell(r), std::move(c)));
}
void Sheet::setFormula(Ref r, const std::string& text) {
    if (text.size() > MaxInput) throw MathError("Memory ERROR: cella oltre 255 caratteri");
    checkExpression(text.substr(1));
    put(r, withContent(cell(r), formulaCell(text)));
}
void Sheet::setFormulaRaw(Ref r, const std::string& text) { put(r, withContent(cell(r), formulaCell(text))); }
void Sheet::clearContent(Ref r) {
    if (cell(r)) put(r, withContent(cell(r), Cell{}));
}
void Sheet::setFormat(Ref r, const Format& f) {
    Cell c = cell(r) ? *cell(r) : Cell{};
    c.format = f;
    put(r, std::move(c));
}
void Sheet::setConditions(Ref r, const CondSet& s) {
    Cell c = cell(r) ? *cell(r) : Cell{};
    c.cond = intern(s);
    put(r, std::move(c));
}
const CondSet* Sheet::conditionAt(std::uint16_t index) const noexcept {
    return index == 0 || index > conds_.size() ? nullptr : &conds_[index - 1u];
}
const CondSet* Sheet::conditions(Ref r) const noexcept {
    const Cell* c = cell(r);
    return c ? conditionAt(c->cond) : nullptr;
}
std::uint16_t Sheet::intern(const CondSet& s) {
    if (isDefault(s)) return 0;
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const std::string id = detail::conditionBytes(s);
    const auto it = condIndex_.find(id);
    if (it != condIndex_.end()) return it->second;
    if (conds_.size() >= 65000) throw MathError("Memory ERROR: troppe condizioni diverse");
    conds_.push_back(s);
    const auto index = static_cast<std::uint16_t>(conds_.size());
    try { condIndex_.emplace(id, index); } catch (...) { conds_.pop_back(); throw; }
    return index;
}
void Sheet::setResult(std::uint32_t k, double value, Err error) noexcept {
    const auto it = cells_.find(k);
    if (it == cells_.end() || it->second.kind != Kind::Formula) return;
    it->second.value = error == Err::None ? value : 0;
    it->second.error = error;
    it->second.computed = true;
}
void Sheet::restructure(const std::function<bool(Ref& r)>& move, std::map<std::uint32_t, std::string>& texts,
                        const std::map<std::uint32_t, std::uint16_t>& conds) noexcept {
    std::map<std::uint32_t, Cell> next;
    std::size_t bytes = 0;
    while (!cells_.empty()) {
        auto node = cells_.extract(cells_.begin());
        const std::uint32_t old = node.key();
        Ref r = refOf(old);
        if (!move(r)) continue;
        const auto t = texts.find(old);
        if (t != texts.end()) node.mapped().text.swap(t->second);
        const auto c = conds.find(old);
        if (c != conds.end()) node.mapped().cond = c->second;
        node.key() = key(r);
        bytes += cost(node.mapped());
        next.insert(next.end(), std::move(node));                  // righe e colonne spostate restano in ordine
    }
    cells_.swap(next);
    bytes_ = bytes;
}
bool Sheet::operator==(const Sheet& o) const {
    if (cells_.size() != o.cells_.size()) return false;
    for (auto a = cells_.begin(), b = o.cells_.begin(); a != cells_.end(); ++a, ++b) {
        const Cell &x = a->second, &y = b->second;
        if (a->first != b->first || x.kind != y.kind || x.text != y.text || !(x.format == y.format)) return false;
        if (x.kind == Kind::Number && x.value != y.value) return false;
        const CondSet *p = conditionAt(x.cond), *q = o.conditionAt(y.cond);
        if ((p == nullptr) != (q == nullptr) || (p && *p != *q)) return false;
    }
    return true;
}

// ---------------------------------------------------------------- espressioni
void checkExpression(const std::string& expression) { checkMarks(*parseExpression(expression, cellOptions())); }

Evaluator::Evaluator(const Sheet& sheet, const EvalContext& base)
    : sheet_(sheet), base_(base), resolver_(std::make_unique<bind::BindingResolver>(base.names, base.collections)) {
    base_.complexMode = ComplexMode::Real;
    base_.integerBase = 0;
    const Sheet* s = &sheet_;
    // Q4: una cella vuota vale 0 (9-14), un testo e una cella in errore danno errore.
    resolver_->setCells([s](bind::CellRef c, double& out) {
        const Cell* cell = s->cell(Ref{c.col, c.row});
        if (!cell || cell->blank()) { out = 0; return true; }
        if (cell->kind == Kind::Text) throw MathError("Math ERROR: " + refName(Ref{c.col, c.row}) + " contiene un testo");
        if (cell->error != Err::None) throw MathError(std::string(errorName(cell->error)) + ": " + refName(Ref{c.col, c.row}));
        out = cell->value;
        return true;
    });
    resolver_->setRanges([s](bind::CellRef a, bind::CellRef b, std::vector<double>& out) {
        // Solo le celle che ci sono, poi nell'ordine delle colonne (A1, A2, B1, B2).
        std::vector<std::vector<double>> columns(static_cast<std::size_t>(b.col - a.col + 1));
        for (int row = a.row; row <= b.row; ++row) {
            const std::uint32_t last = key(Ref{b.col, row});
            for (auto it = s->cells().lower_bound(key(Ref{a.col, row})); it != s->cells().end() && it->first <= last; ++it) {
                const Cell& cell = it->second;
                if (cell.blank() || cell.kind == Kind::Text) continue;
                if (cell.error != Err::None) throw MathError(std::string(errorName(cell.error)) + ": " + refName(refOf(it->first)));
                columns[it->first % 32u - static_cast<std::uint32_t>(a.col)].push_back(cell.value);
            }
        }
        for (auto& c : columns) out.insert(out.end(), c.begin(), c.end());
    });
    resolver_->setClasses([s](bind::CellRef c, std::string& text) {
        using CellClass = CollectionResolver::CellClass;
        const Cell* cell = s->cell(Ref{c.col, c.row});
        if (!cell || cell->blank()) return CellClass::Blank;
        if (cell->kind == Kind::Text) { text = cell->text.substr(1); return CellClass::Text; }
        return cell->error != Err::None ? CellClass::Error : CellClass::Number;
    });
}
Evaluator::~Evaluator() = default;
double Evaluator::evaluate(const std::string& expression) const {
    const auto tree = parseExpression(expression, cellOptions());
    return decimal(evaluateReal(*tree, resolver_->context(base_)));
}
double Evaluator::evaluate(const std::string& expression, const char* variable, double x) const {
    const auto tree = parseExpression(expression, cellOptions());
    EvalContext ec = resolver_->context(base_);
    ec.bind(variable, x);
    return decimal(evaluateReal(*tree, ec));
}
Cell makeCell(const Sheet& sheet, const std::string& input, const EvalContext& base) {
    Cell c;
    if (input.empty()) return c;
    if (input.size() > MaxInput) throw MathError("Memory ERROR: cella oltre 255 caratteri");
    if (!detail::cleanText(input, false)) throw SyntaxError("Syntax ERROR: carattere non ammesso");       // il file non si rileggerebbe
    if (input[0] == '"') { c.kind = Kind::Text; c.text = input; return c; }
    if (input[0] == '=') {
        checkExpression(input.substr(1));
        return formulaCell(input);
    }
    checkExpression(input);
    const double v = Evaluator(sheet, base).evaluate(input);
    c.kind = Kind::Number;
    c.value = v == 0 ? 0 : v;
    return c;
}
void enter(Sheet& sheet, Ref r, const std::string& input, const EvalContext& base) {
    if (!r.valid()) throw MathError("Range ERROR: cella fuori dal foglio");
    if (input.empty()) { sheet.clearContent(r); return; }
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    Change change;
    Cell c = withContent(sheet.cell(r), makeCell(sheet, input, base));
    change.put.emplace(key(r), std::move(c));
    sheet.apply(std::move(change));
}

// ---------------------------------------------------------------- ricalcolo
Recalc::Recalc(Sheet& sheet, const EvalContext& base, std::vector<Ref> first, std::vector<Ref> only)
    : sheet_(sheet), evaluator_(sheet, base), first_(std::move(first)), only_(std::move(only)), limited_(!only_.empty()) {
    marks_.assign(key(Ref{Columns - 1, Rows}) / 4 + 1, limited_ ? 0xAA : 0);        // limitato: tutte Done
    if (limited_) {
        for (Ref r : only_) if (const Cell* c = sheet_.cell(r); c && c->kind == Kind::Formula && mark(key(r)) == Done) { setMark(key(r), White); ++total_; }
    } else {
        for (const auto& [k, c] : sheet_.cells()) if (c.kind == Kind::Formula) ++total_;
    }
}
void Recalc::setMark(std::uint32_t k, std::uint8_t m) noexcept {
    std::uint8_t& b = marks_[k >> 2];
    const unsigned shift = (k & 3u) * 2;
    b = static_cast<std::uint8_t>((b & ~(3u << shift)) | (static_cast<unsigned>(m) << shift));
}
bool Recalc::nextRoot(std::uint32_t& k) {
    const std::vector<Ref>& list = limited_ ? only_ : first_;
    while (firstIndex_ < list.size()) {
        const Ref r = list[firstIndex_++];
        const Cell* c = r.valid() ? sheet_.cell(r) : nullptr;
        if (c && c->kind == Kind::Formula && mark(key(r)) == White) { k = key(r); return true; }
    }
    if (limited_) return false;
    for (auto it = sheet_.cells().lower_bound(scan_); it != sheet_.cells().end(); ++it) {
        scan_ = it->first + 1;
        if (it->second.kind == Kind::Formula && mark(it->first) == White) { k = it->first; return true; }
    }
    return false;
}
void Recalc::push(std::uint32_t k) {
    setMark(k, Grey);
    Frame f;
    f.key = k;
    f.index = f.low = ++counter_;
    for (const RefToken& t : references(sheet_.cell(refOf(k))->text)) {
        if (t.a.outCol || t.a.outRow || t.b.outCol || t.b.outRow) continue;
        f.refs.push_back(Block{Ref{t.a.col, t.a.row}, Ref{t.b.col, t.b.row}});
    }
    open_.push_back(k);
    index_[k] = f.index;
    stack_.push_back(std::move(f));
}
void Recalc::compute(std::uint32_t k, bool circular) {
    double v = 0;
    Err e = circular ? Err::Circular : Err::None;
    if (!circular) {
        try {
            v = evaluator_.evaluate(sheet_.cell(refOf(k))->text.substr(1));
        } catch (const std::bad_alloc&) {
            throw;
        } catch (const std::exception& x) {
            e = errorCode(x.what());
        }
    }
    sheet_.setResult(k, v, e);
    if (e == Err::Circular) ++circular_;
    setMark(k, Done);
    index_.erase(k);
    ++done_;
}
void Recalc::finish() {
    const Frame f = std::move(stack_.back());
    stack_.pop_back();
    if (!stack_.empty()) stack_.back().low = std::min(stack_.back().low, f.low);
    if (f.low != f.index) return;                                  // fa parte di un ciclo ancora aperto piu' in su
    const bool circular = f.self || open_.back() != f.key;
    for (;;) {
        const std::uint32_t k = open_.back();
        open_.pop_back();
        compute(k, circular);
        if (k == f.key) return;
    }
}
bool Recalc::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    for (;;) {
        if (stack_.empty()) {
            std::uint32_t k = 0;
            if (!nextRoot(k)) return true;
            push(k);
        }
        Frame& f = stack_.back();
        bool child = false;
        while (f.ref < f.refs.size() && !child) {
            const Block& b = f.refs[f.ref];
            if (f.row == 0) { f.row = b.r0(); f.from = key(Ref{b.c0(), f.row}); }
            while (f.row <= b.r1() && !child) {
                const std::uint32_t last = key(Ref{b.c1(), f.row});
                for (auto it = sheet_.cells().lower_bound(f.from); it != sheet_.cells().end() && it->first <= last; ++it) {
                    if (it->second.kind != Kind::Formula) continue;
                    const std::uint8_t m = mark(it->first);
                    if (m == Done) continue;
                    if (m == Grey) {                               // un ciclo con una cella aperta
                        if (it->first == f.key) f.self = true;
                        f.low = std::min(f.low, index_[it->first]);
                        continue;
                    }
                    f.from = it->first + 1;                        // si riprende da qui
                    const std::uint32_t next = it->first;
                    push(next);                                    // f non e' piu' valido
                    child = true;
                    break;
                }
                if (child) break;
                ++f.row;
                f.from = key(Ref{b.c0(), f.row});
                if ((f.row & 63) == 0 && !budget.consume()) return false;
            }
            if (child) break;
            ++f.ref;
            f.row = 0;
        }
        if (child) { if (!budget.consume()) return false; continue; }
        finish();
        if (!budget.consume()) return false;
    }
}
void Recalc::runAll() {
    step::Budget all;
    while (!step(all)) {}
}
void recalculate(Sheet& sheet, const EvalContext& base) { Recalc(sheet, base).runAll(); }

void EditTask::runAll() {
    step::Budget all;
    while (!step(all)) {}
    apply();
}
} // namespace fx::sheet
