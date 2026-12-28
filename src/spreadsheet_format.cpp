// Nucleo di Spreadsheet: formattazione condizionale (manuale 9-21…9-26) e
// intervalli di GRAPH e CALC; vedi spreadsheet.hpp.
#include "mem_pools.hpp"
#include "mode_codec.hpp"
#include "spreadsheet_internal.hpp"
#include <algorithm>
#include <cmath>

namespace fx::sheet {
// ---------------------------------------------------------------- condizioni
std::string detail::conditionBytes(const CondSet& s) {
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    for (const Condition& c : s) {
        w.u8(static_cast<std::uint8_t>((c.expression ? 0x80 : 0) | (c.has1 ? 0x40 : 0) | (c.has2 ? 0x20 : 0) | (c.hasFormat ? 0x10 : 0) | static_cast<std::uint8_t>(c.op)));
        w.u8(static_cast<std::uint8_t>(c.kind));
        w.f64(c.value); w.f64(c.v1); w.f64(c.v2);
        w.str(c.expr);
        w.u16(packFormat(c.format));
    }
    return std::string(out.begin(), out.end());
}
void checkCondition(const std::string& expression) {
    if (expression.size() > MaxInput) throw MathError("Memory ERROR: espressione oltre 255 byte");
    if (!expression.empty() && expression[0] == '=') throw SyntaxError("Syntax ERROR: l'espressione non inizia con =", 0, 1);
    if (!detail::cleanText(expression, false)) throw SyntaxError("Syntax ERROR: carattere non ammesso");
    checkExpression(expression);
}
bool holds(const Sheet& sheet, Ref r, const Condition& c, const Evaluator& evaluator) {
    if (c.expression) {
        if (c.expr.empty()) return false;
        try {
            return evaluator.evaluate(fromRelative(c.expr, r)) != 0;
        } catch (const std::bad_alloc&) {
            throw;
        } catch (...) {
            return false;                                          // Q15
        }
    }
    const Cell* cell = sheet.cell(r);
    const bool blank = !cell || cell->blank();
    if (c.op == CondOp::Between || c.op == CondOp::Outside) {
        double v = 0;
        if (!c.has1 || !c.has2 || !sheet.numberAt(r, v)) return false;
        return c.op == CondOp::Between ? v >= c.v1 && v <= c.v2 : v < c.v1 || v > c.v2;
    }
    const bool equality = c.op == CondOp::Equal || c.op == CondOp::NotEqual;
    if (c.kind == CondValue::None || (c.kind != CondValue::Number && !equality)) return false;
    if (c.kind == CondValue::Error) return (!blank && cell->error != Err::None) == (c.op == CondOp::Equal);
    if (c.kind == CondValue::Blank) return blank == (c.op == CondOp::Equal);
    double v = 0;
    if (!sheet.numberAt(r, v)) return false;                       // Q14
    switch (c.op) {
    case CondOp::Equal: return v == c.value;
    case CondOp::NotEqual: return v != c.value;
    case CondOp::Greater: return v > c.value;
    case CondOp::Less: return v < c.value;
    case CondOp::GreaterEq: return v >= c.value;
    default: return v <= c.value;
    }
}
Format shownFormat(const Sheet& sheet, Ref r, const Evaluator& evaluator) {
    if (const CondSet* s = sheet.conditions(r))
        for (const Condition& c : *s) if (c.hasFormat && holds(sheet, r, c, evaluator)) return c.format;
    const Cell* cell = sheet.cell(r);
    return cell ? cell->format : Format{};
}
FormatTask::FormatTask(const Sheet& sheet, std::vector<Ref> cells, const EvalContext& base)
    : sheet_(sheet), evaluator_(sheet, base), cells_(std::move(cells)) {}
bool FormatTask::step(step::Budget& budget) {
    while (next_ < cells_.size()) {
        const Ref r = cells_[next_++];
        result_[key(r)] = shownFormat(sheet_, r, evaluator_);
        if (!budget.consume()) return next_ >= cells_.size();
    }
    return true;
}

// ---------------------------------------------------------------- GRAPH e CALC
bool GraphRanges::operator==(const GraphRanges& o) const noexcept {
    return x == o.x && y == o.y && freq == o.freq && category == o.category && data == o.data;
}
bool CalcRanges::operator==(const CalcRanges& o) const noexcept {
    return oneX == o.oneX && oneFreq == o.oneFreq && twoX == o.twoX && twoY == o.twoY && twoFreq == o.twoFreq;
}
bool StatSetup::operator==(const StatSetup& o) const noexcept { return graphs == o.graphs && ranges == o.ranges && calc == o.calc; }

namespace {
std::string columnRange(const Block& b, int k) {
    return blockName(Block{Ref{b.c0() + k, b.r0()}, Ref{b.c0() + k, b.r1()}});
}
} // namespace
void autoGraphRanges(StatSetup& s, Block b) {
    const int n = b.columns();
    for (GraphRanges& g : s.ranges) {
        g.x = columnRange(b, 0);
        if (n >= 2) g.y = columnRange(b, 1);
        g.freq = n >= 3 ? columnRange(b, 2) : std::string();
        // Pie e Bar: una colonna sono i dati, con due o piu' la prima e' Category (Q19).
        g.category = n >= 2 ? columnRange(b, 0) : std::string();
        const int first = n >= 2 ? 1 : 0;
        for (int k = 0; k < 3; ++k) g.data[static_cast<std::size_t>(k)] = first + k < n ? columnRange(b, first + k) : std::string();
    }
}
void autoCalcRanges(StatSetup& s, Block b) {
    const int n = b.columns();
    s.calc.oneX = s.calc.twoX = columnRange(b, 0);
    s.calc.oneFreq = n >= 2 ? columnRange(b, 1) : std::string();
    if (n >= 2) s.calc.twoY = columnRange(b, 1);
    s.calc.twoFreq = n >= 3 ? columnRange(b, 2) : std::string();
}
void restructureRanges(StatSetup& s, const Structure& st) {
    auto one = [&](std::string& t) {
        if (t.empty()) return;
        t = restructureReferences(t, st);
        if (t.find('?') != std::string::npos) t.clear();
    };
    for (GraphRanges& g : s.ranges) {
        for (std::string* t : {&g.x, &g.y, &g.freq, &g.category}) one(*t);
        for (std::string& t : g.data) one(t);
    }
    for (std::string* t : {&s.calc.oneX, &s.calc.oneFreq, &s.calc.twoX, &s.calc.twoY, &s.calc.twoFreq}) one(*t);
}
std::vector<Ref> blockCells(const Block& b) {
    std::vector<Ref> out;
    out.reserve(b.cells());
    for (int col = b.c0(); col <= b.c1(); ++col)
        for (int row = b.r0(); row <= b.r1(); ++row) out.push_back(Ref{col, row});
    return out;
}
std::vector<Series> collect(const Sheet& sheet, const std::vector<std::string>& ranges) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    std::vector<std::vector<Ref>> cells;
    for (const std::string& t : ranges) {
        Block b;
        if (t.empty()) throw DimensionError("Dimension ERROR: intervallo di celle mancante (SET)");
        if (!parseBlock(t, b)) throw SyntaxError("Syntax ERROR: intervallo di celle non valido (" + t + ")");
        cells.push_back(blockCells(b));
        if (cells.back().size() != cells.front().size()) throw DimensionError("Dimension ERROR: " + ranges.front() + " e " + t + " hanno un numero diverso di celle");
    }
    std::vector<Series> out(ranges.size());
    if (cells.empty()) return out;
    std::vector<double> row(ranges.size());
    for (std::size_t i = 0; i < cells.front().size(); ++i) {
        bool ok = true;
        for (std::size_t k = 0; k < cells.size() && ok; ++k) ok = sheet.numberAt(cells[k][i], row[k]);
        if (!ok) continue;
        for (std::size_t k = 0; k < cells.size(); ++k) {
            const Cell* c = sheet.cell(cells[k][i]);
            out[k].v.push_back(row[k]);
            out[k].cells.push_back(cells[k][i]);
            out[k].ink.push_back(c ? c->format.ink : static_cast<std::uint8_t>(Black));
        }
    }
    if (out.front().v.empty()) throw DimensionError("Dimension ERROR: nessun numero in " + ranges.front());
    return out;
}
} // namespace fx::sheet
