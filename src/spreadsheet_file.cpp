// Nucleo di Spreadsheet: STORE e RECALL, CSV, sezione 0x0103 e file .pcsheet
// (versioni 1 e 2, docs/FILE_FORMATS.md); vedi spreadsheet.hpp.
#include "limits.hpp"
#include "mem_pools.hpp"
#include "mode_codec.hpp"
#include "spreadsheet_internal.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace fx::sheet {
// ---------------------------------------------------------------- STORE e RECALL
Values blockValues(const Sheet& sheet, Block b) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    Values out;
    out.rows = static_cast<std::size_t>(b.rows());
    out.cols = static_cast<std::size_t>(b.columns());
    out.v.reserve(out.rows * out.cols);
    out.ink.reserve(out.rows * out.cols);
    for (int row = b.r0(); row <= b.r1(); ++row)
        for (int col = b.c0(); col <= b.c1(); ++col) {
            double v = 0;
            (void)sheet.numberAt(Ref{col, row}, v);                // vuote, testi ed errori: 0
            const Cell* c = sheet.cell(Ref{col, row});
            out.v.push_back(v);
            out.ink.push_back(c ? c->format.ink : static_cast<std::uint8_t>(Black));
        }
    return out;
}
Change recallChange(const Sheet& sheet, Ref first, const Values& in) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    if (in.rows == 0 || in.cols == 0) throw DimensionError("Dimension ERROR: memoria vuota");
    if (!first.valid() || first.row + static_cast<int>(in.rows) - 1 > Rows || first.col + static_cast<int>(in.cols) - 1 >= Columns)
        throw MathError("Range ERROR: i dati escono dal foglio");
    Change change;
    for (std::size_t r = 0; r < in.rows; ++r)
        for (std::size_t c = 0; c < in.cols; ++c) {
            const Ref at{first.col + static_cast<int>(c), first.row + static_cast<int>(r)};
            const std::size_t i = r * in.cols + c;
            if (i < in.present.size() && !in.present[i]) continue;
            Cell cell;
            cell.kind = Kind::Number;
            cell.value = in.v[i] == 0 ? 0 : in.v[i];
            if (!std::isfinite(cell.value)) throw MathError("Math ERROR: valore non finito nella memoria");
            if (i < in.ink.size()) cell.format.ink = in.ink[i];    // area e stile tornano iniziali (9-36)
            if (const Cell* old = sheet.cell(at)) cell.cond = old->cond;
            change.put.emplace(key(at), std::move(cell));
        }
    return change;
}

// ---------------------------------------------------------------- CSV
CsvLoadTask::CsvLoadTask(std::vector<std::uint8_t> data, const csv::Format& format)
    : data_(std::move(data)), decode_(data_.data(), data_.size(), format, Rows, Columns) {}
std::size_t CsvLoadTask::done() const {
    if (!decoded_) return decode_.done();
    const csv::Table& t = decode_.table();
    const std::size_t n = std::max<std::size_t>(1, t.rows * t.cols);
    return decode_.total() + decode_.total() * next_ / n;
}
bool CsvLoadTask::step(step::Budget& budget) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    if (!decoded_) {
        try {
            if (!decode_.step(budget)) return false;
        } catch (const DimensionError& e) {
            const std::string m = e.what();
            const std::size_t colon = m.find(':');
            throw MathError("Invalid Data Size" + (colon == std::string::npos ? std::string() : m.substr(colon)));
        }
        decoded_ = true;
    }
    const csv::Table& t = decode_.table();
    const std::size_t n = t.rows * t.cols;
    while (next_ < n) {
        const std::size_t r = next_ / t.cols, c = next_ % t.cols;
        ++next_;
        if (!t.has(r, c)) continue;
        if (!(std::abs(t.at(r, c)) < MaxMagnitude))
            throw MathError("Format ERROR: valore oltre 10^100 alla riga " + std::to_string(r + 1 + decode_.headerRows()) + ", colonna " + std::to_string(c + 1));
        out_.setNumber(Ref{static_cast<int>(c), static_cast<int>(r) + 1}, t.at(r, c));
        if (!budget.consume()) return next_ >= n;
    }
    return true;
}
CsvSaveTask::CsvSaveTask(const Sheet& sheet, const csv::Format& format) : sheet_(sheet), format_(format) {
    if (const std::string bad = csv::validate(format); !bad.empty()) throw MathError("Argument ERROR: " + bad);
    for (const auto& [k, c] : sheet.cells()) {
        if (c.blank()) continue;
        const Ref r = refOf(k);
        rows_ = std::max(rows_, r.row);
        cols_ = std::max(cols_, r.col + 1);
    }
    if (rows_ == 0) throw DimensionError("Dimension ERROR: il foglio e' vuoto");
}
bool CsvSaveTask::step(step::Budget& budget) {
    while (row_ < rows_) {
        ++row_;
        for (int col = 0; col < cols_; ++col) {
            if (col) text_ += format_.separator;
            const Cell* c = sheet_.cell(Ref{col, row_});
            if (!c || c->blank()) continue;
            if (c->kind == Kind::Text) {
                text_ += '"';
                for (std::size_t i = 1; i < c->text.size(); ++i) { if (c->text[i] == '"') text_ += '"'; text_ += c->text[i]; }
                text_ += '"';
            } else if (c->numeric()) text_ += csv::numberText(c->value, format_);
        }
        text_ += "\r\n";
        if (!budget.consume()) return row_ >= rows_;
    }
    return true;
}

// ---------------------------------------------------------------- codifica
// Testo leggibile: UTF-8 senza caratteri di controllo (\x01…\x03 solo nella forma relativa).
bool detail::cleanText(const std::string& s, bool relative) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x20 || c == 0x7F) { if (!relative || c < 1 || c > 3) return false; ++i; continue; }
        const std::size_t n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
        if (n == 0 || i + n > s.size()) return false;
        for (std::size_t k = 1; k < n; ++k) if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) return false;
        i += n;
    }
    return true;
}
namespace {
using codec::Reader;
using codec::Writer;
constexpr std::uint8_t KindMask = 0x03, HasFormat = 0x04, HasCond = 0x08, NotComputed = 0x10, Short = 0x20, HasError = 0x40;
constexpr std::size_t MaxFormula = 1024;                           // testo di una formula in un file (le nostre: 255)

using detail::cleanText;
bool finiteValue(double v) { return std::isfinite(v) && std::abs(v) < MaxMagnitude; }

void writeValue(Writer& w, double v) {
    if (detail::shortInt(v)) w.u16(static_cast<std::uint16_t>(static_cast<std::int16_t>(v)));
    else w.f64(v);
}
double readValue(Reader& in, std::uint8_t head) { return (head & Short) ? static_cast<double>(static_cast<std::int16_t>(in.u16())) : in.f64(); }
void writeSheet(Writer& w, const Sheet& s, bool values = true) {
    // Solo le condizioni usate, rinumerate nell'ordine delle celle.
    std::map<std::uint16_t, std::uint16_t> number;
    std::vector<std::uint16_t> used;
    for (const auto& [k, c] : s.cells())
        if (c.cond && number.emplace(c.cond, static_cast<std::uint16_t>(used.size() + 1)).second) used.push_back(c.cond);
    w.u16(static_cast<std::uint16_t>(used.size()));
    for (std::uint16_t i : used) {
        const std::string b = detail::conditionBytes(*s.conditionAt(i));
        w.out.insert(w.out.end(), b.begin(), b.end());
    }
    w.u32(static_cast<std::uint32_t>(s.size()));
    for (const auto& [k, c] : s.cells()) {
        w.u16(static_cast<std::uint16_t>(k));
        const bool formula = c.kind == Kind::Formula, value = formula && c.computed && values, error = value && c.error != Err::None;
        const bool numeric = c.kind == Kind::Number || (value && !error);
        w.u8(static_cast<std::uint8_t>(static_cast<std::uint8_t>(c.kind) | (c.format.isDefault() ? 0 : HasFormat) | (c.cond ? HasCond : 0) |
                                       (formula && !value ? NotComputed : 0) | (numeric && detail::shortInt(c.value) ? Short : 0) | (error ? HasError : 0)));
        if (!c.format.isDefault()) w.u16(packFormat(c.format));
        if (c.cond) w.u16(number[c.cond]);
        if (c.kind == Kind::Text || formula) w.str(c.text);
        if (error) w.u8(static_cast<std::uint8_t>(c.error));
        else if (numeric) writeValue(w, c.value);
    }
}
bool readCondition(Reader& in, Condition& c) {
    const std::uint8_t head = in.u8(), kind = in.u8();
    c.expression = (head & 0x80) != 0; c.has1 = (head & 0x40) != 0; c.has2 = (head & 0x20) != 0; c.hasFormat = (head & 0x10) != 0;
    if ((head & 0x0F) >= static_cast<std::uint8_t>(CondOp::Count) || kind >= static_cast<std::uint8_t>(CondValue::Count)) return false;
    c.op = static_cast<CondOp>(head & 0x0F);
    c.kind = static_cast<CondValue>(kind);
    c.value = in.f64(); c.v1 = in.f64(); c.v2 = in.f64();
    c.expr = in.str(MaxFormula);
    return unpackFormat(in.u16(), c.format) && in.ok && finiteValue(c.value) && finiteValue(c.v1) && finiteValue(c.v2) && cleanText(c.expr, true);
}
bool readSheet(Reader& in, Sheet& out) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const std::uint16_t nc = in.u16();
    if (!in.ok || nc > in.n / 30) return false;                    // ogni insieme occupa piu' di 30 byte
    Sheet s;
    std::vector<std::uint16_t> conds;
    for (std::uint16_t i = 0; i < nc; ++i) {
        CondSet set;
        if (!readCondition(in, set[0]) || !readCondition(in, set[1]) || isDefault(set)) return false;
        conds.push_back(s.intern(set));
    }
    const std::uint32_t n = in.u32();
    if (!in.ok || n > static_cast<std::uint32_t>(Columns * Rows)) return false;
    std::uint32_t previous = 0;
    Change change;
    for (std::uint32_t i = 0; i < n; ++i) {
        const std::uint32_t k = in.u16();
        const std::uint8_t head = in.u8();
        if (!in.ok || !refOf(k).valid() || (i > 0 && k <= previous) || (head & 0x80)) return false;
        previous = k;
        Cell c;
        c.kind = static_cast<Kind>(head & KindMask);
        if ((head & HasFormat) && (!unpackFormat(in.u16(), c.format) || c.format.isDefault())) return false;
        if (head & HasCond) {
            const std::uint16_t j = in.u16();
            if (!in.ok || j == 0 || j > conds.size()) return false;
            c.cond = conds[j - 1u];
        }
        if ((head & (NotComputed | HasError)) && (c.kind != Kind::Formula || (head & NotComputed && head & HasError))) return false;
        const bool number = c.kind == Kind::Number || (c.kind == Kind::Formula && !(head & (NotComputed | HasError)));
        if ((head & Short) && !number) return false;
        switch (c.kind) {
        case Kind::Number: c.value = readValue(in, head); break;
        case Kind::Text:
            c.text = in.str(MaxInput + 1);
            if (c.text.empty() || c.text[0] != '"' || !cleanText(c.text, false)) return false;
            break;
        case Kind::Formula: {
            c.text = in.str(MaxFormula);
            c.computed = (head & NotComputed) == 0;
            if (c.text.empty() || c.text[0] != '=' || !cleanText(c.text, false)) return false;
            if (head & HasError) {
                const std::uint8_t e = in.u8();
                if (e == 0 || e >= static_cast<std::uint8_t>(Err::Count)) return false;
                c.error = static_cast<Err>(e);
            } else if (number) c.value = readValue(in, head);
            break;
        }
        default: if (c.plain()) return false; break;
        }
        // Un solo modo di scrivere un valore: corto quando si puo', mai -0.
        if (!in.ok || !finiteValue(c.value) || (number && detail::shortInt(c.value) != ((head & Short) != 0)) || (c.value == 0 && std::signbit(c.value))) return false;
        change.put.emplace_hint(change.put.end(), k, std::move(c));
    }
    s.load(std::move(change.put));
    out = std::move(s);
    return true;
}
void writeStat(Writer& w, const StatSetup& s) {
    const bool parts = writtenVersion(s) >= 3;
    for (std::size_t i = 0; i < 3; ++i) {
        const stats::StatGraph& g = s.graphs[i];
        w.u8(static_cast<std::uint8_t>(g.type)); w.u8(g.mark); w.u8(g.color); w.u8(g.colorLink);
        w.u8(static_cast<std::uint8_t>((g.on ? 1 : 0) | (g.outliers ? 2 : 0) | (g.hSet ? 4 : 0)));
        w.u8(g.pieDisplay); w.u8(g.pieStore); w.u8(g.stick);
        w.f64(g.hStart); w.f64(g.hWidth);
        if (parts) stats::writeParts(w, g.parts);
        const GraphRanges& r = s.ranges[i];
        for (const std::string* t : {&r.x, &r.y, &r.freq, &r.category, &r.data[0], &r.data[1], &r.data[2]}) w.str(*t);
    }
    for (const std::string* t : {&s.calc.oneX, &s.calc.oneFreq, &s.calc.twoX, &s.calc.twoY, &s.calc.twoFreq}) w.str(*t);
}
bool readRange(Reader& in, std::string& out) {
    Block b;
    out = in.str(16);
    return in.ok && (out.empty() || parseBlock(out, b));
}
bool readStat(Reader& in, StatSetup& out, bool parts) {
    StatSetup s;
    for (std::size_t i = 0; i < 3; ++i) {
        stats::StatGraph& g = s.graphs[i];
        const std::uint8_t type = in.u8();
        g.mark = in.u8(); g.color = in.u8(); g.colorLink = in.u8();
        const std::uint8_t flags = in.u8();
        g.pieDisplay = in.u8(); g.pieStore = in.u8(); g.stick = in.u8();
        g.hStart = in.f64(); g.hWidth = in.f64();
        if (!in.ok || type >= static_cast<std::uint8_t>(stats::GraphType::Count) || g.mark > 3 || g.color > (parts ? stats::kAutoColor : stats::kPaletteColors - 1) || g.colorLink > 3 ||
            flags > 7 || g.pieDisplay > 2 || g.pieStore > 26 || g.stick > 1 || !finiteValue(g.hStart) || !finiteValue(g.hWidth) || !(g.hWidth > 0)) return false;
        g.type = static_cast<stats::GraphType>(type);
        g.on = (flags & 1) != 0; g.outliers = (flags & 2) != 0; g.hSet = (flags & 4) != 0;
        g.parts = stats::graphColors(g.color);
        if (parts && !stats::readParts(in, g.parts)) return false;
        GraphRanges& r = s.ranges[i];
        for (std::string* t : {&r.x, &r.y, &r.freq, &r.category, &r.data[0], &r.data[1], &r.data[2]}) if (!readRange(in, *t)) return false;
    }
    for (std::string* t : {&s.calc.oneX, &s.calc.oneFreq, &s.calc.twoX, &s.calc.twoY, &s.calc.twoFreq}) if (!readRange(in, *t)) return false;
    out = std::move(s);
    return true;
}

// ---- versione 1 (v1.17.0…v1.28.0): solo i testi digitati
// Un numero secondo la v1.17.0: cifre, punto, esponente e segni, letto dal parser.
bool numberV1(const std::string& input, double& v) {
    bool any = false;
    for (char c : input) {
        if (std::isdigit(static_cast<unsigned char>(c))) any = true;
        else if (!(c == '.' || c == 'E' || c == 'e' || c == '-' || c == '+' || c == ' ')) return false;
    }
    if (!any) return false;
    try {
        v = evaluateReal(*parseExpression(input), EvalContext{});
        return finiteValue(v);
    } catch (const std::bad_alloc&) {
        throw;
    } catch (...) {
        return false;
    }
}
bool readSheetV1(Reader& in, Sheet& out) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    const std::uint32_t n = in.u32();
    if (!in.ok || n > static_cast<std::uint32_t>(Columns * Rows)) return false;
    std::map<std::uint32_t, Cell> cells;
    std::uint32_t previous = 0;
    for (std::uint32_t i = 0; i < n; ++i) {
        const std::uint32_t k = in.u16();
        const std::string input = in.str(MaxInput);
        if (!in.ok || !refOf(k).valid() || (i > 0 && k <= previous) || input.empty()) return false;
        previous = k;
        Cell c;
        double v = 0;
        if (input[0] == '=') { c.kind = Kind::Formula; c.text = input; c.computed = false; }
        else if (numberV1(input, v)) { c.kind = Kind::Number; c.value = v == 0 ? 0 : v; }
        else { c.kind = Kind::Text; c.text = input[0] == '"' ? input : "\"" + input; }   // i testi restano testi
        if (c.kind != Kind::Number && !cleanText(c.text, false)) return false;
        cells.emplace_hint(cells.end(), k, std::move(c));
    }
    Sheet s;
    s.load(std::move(cells));
    out = std::move(s);
    return true;
}
constexpr std::uint8_t StateDetached = 0x01, StateUnsaved = 0x02, StateSynced = 0x04, StateFormula = 0x08, StateRight = 0x10, StateManual = 0x20;
} // namespace

void Sheet::load(std::map<std::uint32_t, Cell>&& cells) noexcept {
    cells_.swap(cells);
    bytes_ = 0;
    for (const auto& [k, c] : cells_) bytes_ += cost(c);
}

bool State::operator==(const State& o) const {
    return sheet == o.sheet && cursor == o.cursor && top == o.top && left == o.left && file == o.file && autoCalc == o.autoCalc &&
           showFormula == o.showFormula && moveRight == o.moveRight && stat == o.stat && unsaved == o.unsaved && synced == o.synced &&
           fileCrc == o.fileCrc && detached == o.detached;
}
std::uint8_t writtenVersion(const StatSetup& s) noexcept {
    for (const stats::StatGraph& g : s.graphs) if (g.color >= stats::kPaletteColors || !(g.parts == stats::graphColors(g.color))) return 3;
    return 2;
}
void reset(State& s) { s = State{}; }
void encode(const State& s, std::vector<std::uint8_t>& out) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    Writer w{out};
    w.u8(writtenVersion(s.stat));
    // Q12: un foglio oltre RecordBytes gia' scritto sulla scheda sta nel record solo per nome.
    const bool detached = s.detached || (s.sheet.bytes() > RecordBytes && s.synced && !s.unsaved);
    w.u8(static_cast<std::uint8_t>((detached ? StateDetached : 0) | (s.unsaved ? StateUnsaved : 0) | (s.synced ? StateSynced : 0) |
                                   (s.showFormula ? StateFormula : 0) | (s.moveRight ? StateRight : 0) | (s.autoCalc ? 0 : StateManual)));
    w.u8(static_cast<std::uint8_t>(s.cursor.col)); w.u16(static_cast<std::uint16_t>(s.cursor.row));
    w.u8(static_cast<std::uint8_t>(s.left)); w.u16(static_cast<std::uint16_t>(s.top));
    w.str(s.file);
    w.u32(s.fileCrc);
    writeStat(w, s.stat);
    std::size_t values = 0;
    for (const auto& [k, c] : s.sheet.cells()) if (c.kind == Kind::Formula && c.computed) values += 8;
    writeSheet(w, detached ? Sheet{} : s.sheet, s.sheet.bytes() + values <= RecordBytes);
}
bool decode(State& s, std::uint16_t version, const std::uint8_t* data, std::size_t size) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    Reader in{data, size};
    const std::uint8_t v = in.u8();
    if (!in.ok || v < 1 || v > SectionVersion || (version != 0 && v > version)) return false;
    State t;
    if (v == 1) {
        if (!readSheetV1(in, t.sheet)) return false;
        t.cursor.col = in.u8(); t.cursor.row = in.u16();
        t.left = in.u8(); t.top = in.u16();
        t.file = in.str(64);
        const std::uint8_t ac = in.u8();
        if (ac > 1) return false;
        t.autoCalc = ac == 1;
        t.unsaved = !t.sheet.empty();                              // la v1 non aveva Auto Save: da scrivere alla prima occasione
    } else {
        const std::uint8_t flags = in.u8();
        if (flags & 0xC0) return false;
        t.detached = (flags & StateDetached) != 0; t.unsaved = (flags & StateUnsaved) != 0; t.synced = (flags & StateSynced) != 0;
        t.showFormula = (flags & StateFormula) != 0; t.moveRight = (flags & StateRight) != 0; t.autoCalc = (flags & StateManual) == 0;
        t.cursor.col = in.u8(); t.cursor.row = in.u16();
        t.left = in.u8(); t.top = in.u16();
        t.file = in.str(64);
        t.fileCrc = in.u32();
        if (!in.ok || !readStat(in, t.stat, v >= 3) || !readSheet(in, t.sheet)) return false;
        if (t.detached && (t.file.empty() || !t.sheet.empty())) return false;
    }
    if (!in.end() || !t.cursor.valid() || t.left >= Columns || t.top < 1 || t.top > Rows || !cleanText(t.file, false)) return false;
    s = std::move(t);
    return true;
}
std::vector<std::uint8_t> encodeFile(const Sheet& sheet, const StatSetup& stat) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    std::vector<std::uint8_t> out;
    out.reserve(sheet.bytes() + 256);
    Writer w{out};
    w.u8(writtenVersion(stat));
    writeSheet(w, sheet);
    writeStat(w, stat);
    return out;
}
std::vector<std::uint8_t> encodeFile(const Sheet& sheet) { return encodeFile(sheet, StatSetup{}); }
bool decodeFile(const std::uint8_t* data, std::size_t size, Sheet& out, StatSetup& stat) {
    Reader in{data, size};
    const std::uint8_t v = in.u8();
    Sheet s;
    StatSetup t;
    if (!in.ok || v < 1 || v > SectionVersion) return false;
    if (v == 1 ? !readSheetV1(in, s) : !(readSheet(in, s) && readStat(in, t, v >= 3))) return false;
    if (!in.end()) return false;
    // Il limite delle celle vale per i file; un file gia' oltre i byte si apre lo stesso (Q12).
    if (s.size() > limitsNow().cells) throw MathError("Memory ERROR: foglio troppo grande per la memoria");
    out = std::move(s);
    stat = std::move(t);
    return true;
}
bool decodeFile(const std::uint8_t* data, std::size_t size, Sheet& out) {
    StatSetup stat;
    return decodeFile(data, size, out, stat);
}
std::vector<std::uint8_t> encodeFileV1(const std::vector<std::pair<Ref, std::string>>& cells) {
    std::vector<std::uint8_t> out;
    Writer w{out};
    w.u8(1);
    w.u32(static_cast<std::uint32_t>(cells.size()));
    for (const auto& [r, input] : cells) { w.u16(static_cast<std::uint16_t>(key(r))); w.str(input); }
    return out;
}
} // namespace fx::sheet
