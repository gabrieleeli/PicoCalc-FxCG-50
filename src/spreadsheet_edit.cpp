// Nucleo di Spreadsheet: riferimenti nei testi e modifiche a passi (CUT, COPY,
// PASTE, FILL, SEQ, SORT, INSERT, DELETE, CLEAR, FORMAT); vedi spreadsheet.hpp.
#include "limits.hpp"
#include "mem_pools.hpp"
#include "spreadsheet_internal.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

namespace fx::sheet {
namespace {
// Estremo in s[p] (il testo e' gia' passato dal lexer): fine.
std::size_t readEndpoint(const std::string& s, std::size_t p, Endpoint& e) {
    if (p < s.size() && s[p] == '$') { e.absCol = true; ++p; }
    if (p < s.size()) {
        if (s[p] == '?') e.outCol = true;
        else e.col = std::tolower(static_cast<unsigned char>(s[p])) - 'a';
        ++p;
    }
    if (p < s.size() && s[p] == '$') { e.absRow = true; ++p; }
    if (p < s.size() && s[p] == '?') { e.outRow = true; return p + 1; }
    int row = 0;
    while (p < s.size() && s[p] >= '0' && s[p] <= '9') row = row * 10 + (s[p++] - '0');
    e.row = row;
    return p;
}
void clampOut(Endpoint& e) {
    if (e.col < 0 || e.col >= Columns) e.outCol = true;
    if (e.row < 1 || e.row > Rows) e.outRow = true;
}
bool sameText(const Endpoint& a, const Endpoint& b) {
    return a.col == b.col && a.row == b.row && a.absCol == b.absCol && a.absRow == b.absRow && a.outCol == b.outCol && a.outRow == b.outRow;
}
std::string checkedLength(std::string text) {
    if (text.size() > MaxInput) throw MathError("Memory ERROR: la formula spostata supera 255 caratteri");
    return text;
}
Cell movedText(const Cell& c, std::string text) {
    Cell out = c;
    out.text = checkedLength(std::move(text));
    out.computed = false;
    out.error = Err::None;
    out.value = 0;
    return out;
}
// Le condizioni con l'espressione scritta per la cella `from` e riscritta da `fn` per la cella `to`.
template <class F> CondSet mapConditions(const CondSet& s, Ref from, Ref to, F&& fn, bool& changed) {
    CondSet out = s;
    for (Condition& c : out) {
        if (c.expr.empty()) continue;
        const std::string rel = toRelative(fn(fromRelative(c.expr, from)), to);
        if (rel != c.expr) { c.expr = rel; changed = true; }
    }
    return out;
}
} // namespace

// ---------------------------------------------------------------- riferimenti
std::vector<RefToken> references(const std::string& text) {
    std::vector<RefToken> out;
    const std::size_t from = !text.empty() && text[0] == '=' ? 1 : 0;
    if (!text.empty() && text[0] == '"') return out;               // un testo non ha riferimenti
    std::vector<CellToken> tokens;
    try {
        tokens = cellTokens(from ? text.substr(1) : text);
    } catch (const std::bad_alloc&) {
        throw;
    } catch (...) {
        return out;                                                // testo illeggibile (file v1): resta com'e'
    }
    for (const CellToken& t : tokens) {
        RefToken r;
        r.pos = t.pos + from;
        r.len = t.len;
        r.range = t.range;
        const std::size_t e = readEndpoint(text, r.pos, r.a);
        if (t.range) (void)readEndpoint(text, e + 1, r.b);
        else r.b = r.a;
        out.push_back(r);
    }
    return out;
}
std::string endpointText(const Endpoint& e) {
    std::string s;
    if (e.absCol) s += '$';
    s += e.outCol ? '?' : static_cast<char>('A' + e.col);
    if (e.absRow) s += '$';
    s += e.outRow ? std::string("?") : std::to_string(e.row);
    return s;
}
std::string mapReferences(const std::string& text, const std::function<void(RefToken&)>& fn, bool* changed) {
    std::string out;
    std::size_t at = 0;
    if (changed) *changed = false;
    for (RefToken t : references(text)) {
        const RefToken before = t;
        fn(t);
        const bool same = sameText(t.a, before.a) && (!t.range || sameText(t.b, before.b));
        if (same) continue;                                        // le maiuscole e gli spazi restano come scritti
        if (changed) *changed = true;
        out.append(text, at, t.pos - at);
        out += endpointText(t.a);
        if (t.range) { out += ':'; out += endpointText(t.b); }
        at = t.pos + t.len;
    }
    out.append(text, at, std::string::npos);
    return out;
}
std::string shiftReferences(const std::string& text, int dCol, int dRow) {
    if (dCol == 0 && dRow == 0) return text;
    return mapReferences(text, [&](RefToken& t) {
        for (Endpoint* e : {&t.a, &t.b}) {
            if (!e->absCol && !e->outCol) e->col += dCol;
            if (!e->absRow && !e->outRow) e->row += dRow;
            clampOut(*e);
        }
    });
}
std::string moveReferences(const std::string& text, const Block& from, int dCol, int dRow) {
    return mapReferences(text, [&](RefToken& t) {
        for (const Endpoint* e : {&t.a, &t.b}) if (e->outCol || e->outRow || !from.contains(Ref{e->col, e->row})) return;
        for (Endpoint* e : {&t.a, &t.b}) { e->col += dCol; e->row += dRow; clampOut(*e); }
    });
}
namespace {
// Un indice (riga 1…999 o colonna 1…26) dopo INSERT o DELETE: regole R1…R8.
struct Axis { int max; int at; int count; bool insert; };
void moveSingle(int& i, bool& out, const Axis& x) {
    if (out) return;
    if (x.insert) { if (i >= x.at) i += x.count; if (i > x.max) out = true; return; }           // R1, R3
    if (i >= x.at + x.count) i -= x.count;                                                       // R4
    else if (i >= x.at) out = true;                                                              // R5
}
void moveRange(int& a, bool& outA, int& b, bool& outB, const Axis& x) {
    if (outA || outB) { moveSingle(a, outA, x); moveSingle(b, outB, x); return; }
    int& lo = a <= b ? a : b;
    int& hi = a <= b ? b : a;
    if (x.insert) {                                                                              // R2, R3
        if (lo >= x.at) lo += x.count;
        if (hi >= x.at) hi = std::min(hi + x.count, x.max);
        if (lo > x.max) outA = outB = true;
        return;
    }
    const int end = x.at + x.count;                                                              // R6, R7
    if (lo >= x.at && hi < end) { outA = outB = true; return; }
    if (lo >= end) lo -= x.count; else if (lo >= x.at) lo = x.at;
    if (hi >= end) hi -= x.count; else if (hi >= x.at) hi = x.at - 1;
}
void restructureToken(RefToken& t, const Structure& s) {
    const Axis x{s.rows ? Rows : Columns, s.at, s.count, s.insert};
    if (s.rows) {
        if (!t.range) { moveSingle(t.a.row, t.a.outRow, x); return; }
        moveRange(t.a.row, t.a.outRow, t.b.row, t.b.outRow, x);
        return;
    }
    int a = t.a.col + 1, b = t.b.col + 1;
    if (!t.range) moveSingle(a, t.a.outCol, x);
    else moveRange(a, t.a.outCol, b, t.b.outCol, x);
    t.a.col = a - 1; t.b.col = b - 1;
}
} // namespace
std::string restructureReferences(const std::string& text, const Structure& s) {
    return mapReferences(text, [&](RefToken& t) { restructureToken(t, s); });
}
// Forma relativa di un riferimento: \x01 colonna \x03 riga \x02, con "$n" assoluto,
// "n" spostamento dalla cella, "?" fuori dal foglio. Uguale per tutte le celle a
// cui si applica la stessa condizione (Q13).
std::string toRelative(const std::string& text, Ref cell) {
    std::string out;
    std::size_t at = 0;
    auto field = [](bool abs, bool gone, int value, int base) {
        return gone ? std::string(abs ? "$?" : "?") : (abs ? "$" + std::to_string(value) : std::to_string(value - base));
    };
    auto one = [&](const Endpoint& e) {
        return "\x01" + field(e.absCol, e.outCol, e.col, cell.col) + "\x03" + field(e.absRow, e.outRow, e.row, cell.row) + "\x02";
    };
    for (const RefToken& t : references(text)) {
        out.append(text, at, t.pos - at);
        out += one(t.a);
        if (t.range) out += ":" + one(t.b);
        at = t.pos + t.len;
    }
    out.append(text, at, std::string::npos);
    return out;
}
std::string fromRelative(const std::string& s, Ref cell) {
    std::string out;
    std::size_t i = 0;
    auto field = [&](char stop, int base, bool& abs, bool& gone) {
        abs = gone = false;
        if (i < s.size() && s[i] == '$') { abs = true; ++i; }
        if (i < s.size() && s[i] == '?') { gone = true; ++i; }
        const std::size_t from = i;
        while (i < s.size() && s[i] != stop && i - from < 6) ++i;
        const int v = gone ? 0 : std::atoi(s.substr(from, i - from).c_str());
        if (i < s.size() && s[i] == stop) ++i;
        return abs ? v : v + base;
    };
    while (i < s.size()) {
        if (s[i] != '\x01') { out += s[i++]; continue; }
        ++i;
        Endpoint e;
        e.col = field('\x03', cell.col, e.absCol, e.outCol);
        e.row = field('\x02', cell.row, e.absRow, e.outRow);
        clampOut(e);
        out += endpointText(e);
    }
    return out;
}

// ---------------------------------------------------------------- CUT, COPY, PASTE
void copyBlock(const Sheet& sheet, Block b, bool cut, Clipboard& out) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    Clipboard c;
    c.valid = true;
    c.cut = cut;
    c.source = b;
    if (!cut) {
        std::map<std::uint16_t, std::uint16_t> seen;
        for (int row = b.r0(); row <= b.r1(); ++row) {
            const std::uint32_t last = key(Ref{b.c1(), row});
            for (auto it = sheet.cells().lower_bound(key(Ref{b.c0(), row})); it != sheet.cells().end() && it->first <= last; ++it) {
                Cell cell = it->second;
                if (cell.cond) {
                    auto s = seen.find(cell.cond);
                    if (s == seen.end()) {
                        c.conditions.push_back(*sheet.conditionAt(cell.cond));
                        s = seen.emplace(cell.cond, static_cast<std::uint16_t>(c.conditions.size())).first;
                    }
                    cell.cond = s->second;
                }
                const Ref r = refOf(it->first);
                c.items.push_back({Ref{r.col - b.c0(), r.row - b.r0()}, std::move(cell)});
            }
        }
    }
    out = std::move(c);
}
PasteTask::PasteTask(Sheet& sheet, const Clipboard& clip, Ref at) : EditTask(sheet), cut_(clip.cut) {
    if (!clip.valid) throw MathError("Argument ERROR: niente da incollare (EDIT, CUT o COPY)");
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    source_ = Block{Ref{clip.source.c0(), clip.source.r0()}, Ref{clip.source.c1(), clip.source.r1()}};
    target_ = Block{at, Ref{at.col + source_.columns() - 1, at.row + source_.rows() - 1}};
    if (!at.valid() || !target_.b.valid()) throw MathError("Range ERROR: il blocco esce dal foglio");
    Clipboard now;
    const Clipboard* from = &clip;
    if (cut_) { copyBlock(sheet, source_, false, now); from = &now; }       // CUT: il contenuto al momento di PASTE
    for (const auto& [rel, cell] : from->items) items_.push_back({Ref{at.col + rel.col, at.row + rel.row}, cell});
    conditions_ = from->conditions;
    // Prima si svuotano l'origine (CUT) e la destinazione: la cella copiata sostituisce tutto (SS-92).
    auto clear = [&](const Block& b) {
        for (int row = b.r0(); row <= b.r1(); ++row) {
            const std::uint32_t last = key(Ref{b.c1(), row});
            for (auto it = sheet.cells().lower_bound(key(Ref{b.c0(), row})); it != sheet.cells().end() && it->first <= last; ++it) change_.drop.push_back(it->first);
        }
    };
    if (cut_) clear(source_);
    clear(target_);
    std::sort(change_.drop.begin(), change_.drop.end());
    change_.drop.erase(std::unique(change_.drop.begin(), change_.drop.end()), change_.drop.end());
}
bool PasteTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const int dc = target_.a.col - source_.a.col, dr = target_.a.row - source_.a.row;
    while (next_ < items_.size()) {
        auto& [at, cell] = items_[next_++];
        Cell c = std::move(cell);
        if (c.kind == Kind::Formula) {
            c = movedText(c, cut_ ? moveReferences(c.text, source_, dc, dr) : shiftReferences(c.text, dc, dr));
            change_.formulas.push_back(at);
        }
        if (c.cond) {
            CondSet s = conditions_[c.cond - 1u];
            if (cut_) {                                            // la condizione si sposta come una formula tagliata
                bool changed = false;
                s = mapConditions(s, Ref{at.col - dc, at.row - dr}, at, [&](const std::string& t) { return moveReferences(t, source_, dc, dr); }, changed);
            }
            c.cond = sheet_.intern(s);
        }
        change_.put.insert_or_assign(key(at), std::move(c));
        if (!budget.consume()) return false;
    }
    return true;
}

// ---------------------------------------------------------------- FILL
FillTask::FillTask(Sheet& sheet, Block block, std::string input, const EvalContext& base)
    : EditTask(sheet), block_(block), input_(std::move(input)), base_(base) {
    (void)makeCell(sheet, input_, base_);                          // errori dell'immissione subito
}
bool FillTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const auto w = static_cast<std::size_t>(block_.columns());
    const std::size_t n = block_.cells();
    while (next_ < n) {
        const int dc = static_cast<int>(next_ % w), dr = static_cast<int>(next_ / w);
        const Ref at{block_.c0() + dc, block_.r0() + dr};
        ++next_;
        Cell c = makeCell(sheet_, checkedLength(shiftReferences(input_, dc, dr)), base_);
        if (c.kind == Kind::Formula) change_.formulas.push_back(at);
        if (const Cell* old = sheet_.cell(at)) { c.format = old->format; c.cond = old->cond; }
        change_.put.emplace(key(at), std::move(c));
        if (!budget.consume()) return next_ >= n;
    }
    return true;
}

// ---------------------------------------------------------------- SEQ
SequenceTask::SequenceTask(Sheet& sheet, const Sequence& s, const EvalContext& base) : EditTask(sheet), s_(s), evaluator_(sheet, base) {
    if (!std::isalpha(static_cast<unsigned char>(s.variable))) throw MathError("Argument ERROR: Var e' una lettera");
    name_ = std::string(1, static_cast<char>(std::tolower(static_cast<unsigned char>(s.variable))));
    checkExpression(s.expression);
    if (!s.first.valid()) throw MathError("Range ERROR: 1st Cell fuori dal foglio");
    if (s.step == 0 || (s.end - s.start) * s.step < 0) throw MathError("Argument ERROR: Incre non porta da Start a End");
    // Fino a End compreso, con il margine dell'arrotondamento di Start + k·Incre (Q9-10 dell'esempio X2).
    const double steps = std::floor((s.end - s.start) / s.step + 1e-9);
    const int room = s.right ? Columns - s.first.col : Rows - s.first.row + 1;
    if (!(steps + 1 <= room)) throw MathError("Range ERROR: la successione esce dal foglio");
    count_ = static_cast<std::size_t>(steps) + 1;
}
bool SequenceTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    while (next_ < count_) {
        const double x = s_.start + static_cast<double>(next_) * s_.step;
        const int k = static_cast<int>(next_++);
        const Ref at{s_.first.col + (s_.right ? k : 0), s_.first.row + (s_.right ? 0 : k)};
        Cell c;
        c.kind = Kind::Number;
        c.value = evaluator_.evaluate(s_.expression, name_.c_str(), x);
        if (c.value == 0) c.value = 0;
        if (const Cell* old = sheet_.cell(at)) { c.format = old->format; c.cond = old->cond; }
        change_.put.emplace(key(at), std::move(c));
        if (!budget.consume()) return next_ >= count_;
    }
    return true;
}

// ---------------------------------------------------------------- SORT
SortTask::SortTask(Sheet& sheet, Block line, bool descending) : EditTask(sheet), line_(line), descending_(descending) {
    if (line.columns() > 1 && line.rows() > 1) throw SyntaxError("Syntax ERROR: SORT ordina una sola riga o una sola colonna");
    for (Ref r : blockCells(line)) {
        const Cell* c = sheet.cell(r);
        if (!c || c->blank()) continue;                            // Q26: in fondo
        if (c->kind != Kind::Number) throw SyntaxError("Syntax ERROR: SORT ordina solo costanti (" + refName(r) + ")");
        values_.push_back(c->value);
    }
    std::stable_sort(values_.begin(), values_.end());
    if (descending_) std::reverse(values_.begin(), values_.end());
}
bool SortTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const bool row = line_.rows() == 1;
    const std::size_t n = line_.cells();
    while (next_ < n) {
        const int k = static_cast<int>(next_);
        const Ref at{line_.c0() + (row ? k : 0), line_.r0() + (row ? 0 : k)};
        Cell c;
        if (next_ < values_.size()) { c.kind = Kind::Number; c.value = values_[next_]; }
        if (const Cell* old = sheet_.cell(at)) { c.format = old->format; c.cond = old->cond; }
        ++next_;
        change_.put.emplace(key(at), std::move(c));
        if (!budget.consume()) return next_ >= n;
    }
    return true;
}

// ---------------------------------------------------------------- INSERT, DELETE
StructureTask::StructureTask(Sheet& sheet, const Structure& s) : EditTask(sheet), s_(s) {
    const int max = s.rows ? Rows : Columns;
    if (s.at < 1 || s.at > max || s.count < 1 || s.count > max) throw MathError("Range ERROR: righe o colonne fuori dal foglio");
    total_ = sheet.size() + 1;
    if (!s.insert) return;
    // Celle con dati che uscirebbero da A1:Z999 (SS-77); quelle solo formattate si perdono.
    for (const auto& [k, c] : sheet.cells()) {
        const Ref r = refOf(k);
        const int i = s.rows ? r.row : r.col + 1;
        if (i >= s.at && i + s.count > max && !c.blank()) throw MathError("Range ERROR: dei dati uscirebbero dal foglio (" + refName(r) + ")");
    }
}
bool StructureTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const auto& cells = sheet_.cells();
    for (auto it = cells.lower_bound(scan_); it != cells.end();) {
        const std::uint32_t k = it->first;
        const Cell& c = it->second;
        const Ref r = refOf(k);
        const int i = s_.rows ? r.row : r.col + 1;
        const bool gone = !s_.insert && i >= s_.at && i < s_.at + s_.count;
        if (!gone && c.kind == Kind::Formula) {
            bool changed = false;
            std::string text = mapReferences(c.text, [&](RefToken& t) { restructureToken(t, s_); }, &changed);
            if (changed) { change_.formulas.push_back(r); texts_.emplace(k, checkedLength(std::move(text))); }
        }
        if (!gone && c.cond) {
            Ref to = r;
            (s_.rows ? to.row : to.col) += s_.insert ? (i >= s_.at ? s_.count : 0) : (i >= s_.at + s_.count ? -s_.count : 0);
            bool changed = false;
            const CondSet s = mapConditions(*sheet_.conditionAt(c.cond), r, to, [&](const std::string& t) { return restructureReferences(t, s_); }, changed);
            if (changed) conds_.emplace(k, sheet_.intern(s));
        }
        ++done_;
        scan_ = k + 1;
        ++it;
        if (!budget.consume()) return it == cells.end();
    }
    return true;
}
void StructureTask::apply() {
    const Structure s = s_;
    sheet_.restructure([s](Ref& r) {
        int i = s.rows ? r.row : r.col + 1;
        if (s.insert) { if (i >= s.at) i += s.count; if (i > (s.rows ? Rows : Columns)) return false; }
        else {
            if (i >= s.at && i < s.at + s.count) return false;
            if (i >= s.at + s.count) i -= s.count;
        }
        if (s.rows) r.row = i; else r.col = i - 1;
        return true;
    }, texts_, conds_);
}

// ---------------------------------------------------------------- CLEAR, FORMAT, condizioni
BlockTask::BlockTask(Sheet& sheet, Block block, const BlockEdit& edit) : EditTask(sheet), block_(block), edit_(edit) {}
bool BlockTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const auto w = static_cast<std::size_t>(block_.columns());
    const std::size_t n = block_.cells();
    while (next_ < n) {
        const Ref at{block_.c0() + static_cast<int>(next_ % w), block_.r0() + static_cast<int>(next_ / w)};
        ++next_;
        const Cell* old = sheet_.cell(at);
        const bool adds = edit_.setFormat || edit_.conditions;
        if (old || adds) {
            Cell c = old ? *old : Cell{};
            if (edit_.content) { Cell e; e.format = c.format; e.cond = c.cond; c = std::move(e); }
            if (edit_.format) { c.format = Format{}; c.cond = 0; }
            if (edit_.setFormat) c.format = edit_.newFormat;
            if (edit_.conditions) {
                const auto m = merged_.find(c.cond);
                if (m != merged_.end()) c.cond = m->second;
                else {
                    CondSet s;
                    if (const CondSet* p = sheet_.conditionAt(c.cond)) s = *p;
                    for (std::size_t k = 0; k < 2; ++k) if (edit_.conditions & (1u << k)) s[k] = edit_.newConditions[k];
                    const std::uint16_t made = sheet_.intern(s);
                    merged_.emplace(c.cond, made);
                    c.cond = made;
                }
            }
            change_.put.emplace(key(at), std::move(c));
        }
        if (!budget.consume()) return next_ >= n;
    }
    return true;
}
} // namespace fx::sheet
