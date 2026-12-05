// Nucleo di Recursion (v1.17.0, Base; v1.24.0 parita'): vedi recursion.hpp.
#include "recursion.hpp"
#include "limits.hpp"
#include "mem_pools.hpp"
#include "mode_codec.hpp"
#include "number_format.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace fx::rec {
namespace {
// Nomi legati dei termini: indice = successione * 3 + k (k 0 = xn, 1 = xn+1, 2 = xn+2).
constexpr const char* kTermNames[9] = {"rec_an", "rec_an1", "rec_an2", "rec_bn", "rec_bn1", "rec_bn2", "rec_cn", "rec_cn1", "rec_cn2"};
int termIndex(const std::string& name) noexcept {
    for (int i = 0; i < 9; ++i) if (name == kTermNames[i]) return i;
    return -1;
}
// Fine del nome che comincia in i (lettere, cifre, '_').
std::size_t nameEnd(const std::string& f, std::size_t i) {
    while (i < f.size() && (std::isalnum(static_cast<unsigned char>(f[i])) || f[i] == '_')) ++i;
    return i;
}
// Ogni nome rec_... della formula. Prima di "rec_" puo' esserci una cifra o una
// lettera (2rec_an, Krec_an: moltiplicazione implicita): il lexer non ha nomi
// che finiscono in "rec" seguiti da '_'.
template <typename F> void eachRecName(const std::string& f, F&& fn) {
    for (std::size_t i = 0; (i = f.find("rec_", i)) != std::string::npos;) {
        const std::size_t e = nameEnd(f, i + 4);
        fn(f.substr(i, e - i));
        i = e;
    }
}
const char* typeLabel(Type t) noexcept { return t == Type::An ? "an=" : t == Type::An1 ? "an+1=" : "an+2="; }
std::string what(const std::exception& e) { return e.what(); }
} // namespace

const char* seqName(int s) noexcept { return s == 0 ? "a" : s == 1 ? "b" : "c"; }
std::string termName(Type t, int s) {
    return std::string(seqName(s)) + (t == Type::An ? "n" : t == Type::An1 ? "n+1" : "n+2");
}

// ---------------------------------------------------------------- formule
unsigned usedSequences(const std::string& formula) {
    unsigned bits = 0;
    eachRecName(formula, [&](const std::string& n) { const int k = termIndex(n); if (k >= 0) bits |= 1u << (k / 3); });
    return bits;
}
std::string checkFormula(Type t, const std::string& formula) {
    if (formula.size() > limits::kFunctionMemoryLength) return "Memory ERROR: formula troppo lunga";
    try {
        (void)parseExpression(formula);
    } catch (const SyntaxError& e) {
        return what(e);
    } catch (const MathError& e) {
        return what(e);
    }
    std::string bad;
    eachRecName(formula, [&](const std::string& n) {
        if (!bad.empty()) return;
        const int k = termIndex(n);
        bool ok = true;
        if (n == "rec_n") ok = true;
        else if (k < 0) ok = true;                                    // a0, R Start...: variabili di VARS
        else if (t == Type::An) ok = false;                           // an = f(n)
        else if (t == Type::An1) ok = k % 3 == 0;                     // an, bn, cn
        else ok = k % 3 != 2;                                         // an, an+1, bn, bn+1, cn, cn+1
        if (!ok) bad = std::string(seqName(k / 3)) + (k % 3 == 0 ? "n" : k % 3 == 1 ? "n+1" : "n+2");
    });
    if (!bad.empty()) return std::string("Syntax ERROR: ") + bad + " non si usa in " + typeLabel(t);
    return {};
}
std::string shown(const std::string& f) {
    std::string out;
    for (std::size_t i = 0; i < f.size();) {
        if (f.compare(i, 4, "rec_") == 0) {
            const std::size_t e = nameEnd(f, i + 4);
            const std::string n = f.substr(i, e - i);
            const int k = termIndex(n);
            if (n == "rec_n") { out += 'n'; i = e; continue; }
            if (k >= 0) { out += std::string(seqName(k / 3)) + (k % 3 == 0 ? "n" : k % 3 == 1 ? "n+1" : "n+2"); i = e; continue; }
        }
        out += f[i++];
    }
    return out;
}

// ---------------------------------------------------------------- tabella
std::string validate(const Setup& s) {
    if (s.origin < 0 || s.origin > 1) return "Range ERROR: origine a0 o a1";
    if (s.start < s.origin || s.end > MaxN || s.start >= s.end)
        return std::string("Range ERROR: ") + (s.origin ? "1" : "0") + " <= Start < End <= 999";
    unsigned defined = 0;
    for (int k = 0; k < Seqs; ++k) if (!s.f[static_cast<std::size_t>(k)].empty()) defined |= 1u << k;
    if (!defined) return "Math ERROR: nessuna formula";
    for (int k = 0; k < Seqs; ++k) {
        const std::string& f = s.f[static_cast<std::size_t>(k)];
        if (f.empty()) continue;
        const std::string e = checkFormula(s.type, f);
        if (!e.empty()) return e;
        const unsigned missing = usedSequences(f) & ~defined;
        for (int m = 0; m < Seqs; ++m)
            if (missing & (1u << m)) return std::string("Math ERROR: ") + seqName(m) + "n non definita (formula " + termName(s.type, k) + ")";
        if (s.type != Type::An)
            for (int j = 0; j < (s.type == Type::An2 ? 2 : 1); ++j)
                if (!std::isfinite(s.init[static_cast<std::size_t>(initIndex(k, s.origin, j))])) return "Math ERROR: termini iniziali";
    }
    return {};
}
bool Terms::resolve(const std::string& lowerName, double& out) const {
    if (lowerName == "rec_n") { out = n; return true; }
    const int k = termIndex(lowerName);
    if (k >= 0 && k % 3 < 2) { out = k % 3 == 0 ? a[k / 3] : a1[k / 3]; return true; }
    return base_ && base_->resolve(lowerName, out);
}
Table::Table(Setup setup, EvalContext base) : setup_(std::move(setup)), base_(base), terms_(base.names), n_(setup_.origin) {
    const std::string e = validate(setup_);
    if (!e.empty()) {
        if (e.rfind("Syntax", 0) == 0) throw SyntaxError(e, 0);
        throw MathError(e);
    }
    for (int k = 0; k < Seqs; ++k)
        if (!setup_.f[static_cast<std::size_t>(k)].empty()) f_[static_cast<std::size_t>(k)] = parseExpression(setup_.f[static_cast<std::size_t>(k)]);
    base_.names = &terms_;
    base_.complexMode = ComplexMode::Real;
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);          // fino a 1 000 righe (48 KB)
    rows_.reserve(static_cast<std::size_t>(setup_.end - setup_.start + 1));
}
bool Table::step(step::Budget& budget) {
    const int o = setup_.origin;
    while (n_ <= setup_.end) {
        double v[Seqs] = {0, 0, 0};
        for (int s = 0; s < Seqs; ++s) {
            if (!f_[static_cast<std::size_t>(s)]) continue;
            double x;
            if (setup_.type == Type::An1 && n_ == o) x = setup_.init[static_cast<std::size_t>(initIndex(s, o, 0))];
            else if (setup_.type == Type::An2 && n_ <= o + 1) x = setup_.init[static_cast<std::size_t>(initIndex(s, o, n_ - o))];
            else {
                // an: f(n); an+1: f(n-1, termini n-1); an+2: f(n-2, termini n-2 e n-1).
                if (setup_.type == Type::An) terms_.n = n_;
                else if (setup_.type == Type::An1) { terms_.n = n_ - 1; for (int k = 0; k < Seqs; ++k) terms_.a[k] = cur_[k]; }
                else { terms_.n = n_ - 2; for (int k = 0; k < Seqs; ++k) { terms_.a[k] = prev_[k]; terms_.a1[k] = cur_[k]; } }
                try {
                    x = evaluateReal(*f_[static_cast<std::size_t>(s)], base_);
                } catch (const MathError& e) {
                    throw MathError(std::string(e.what()) + " (n=" + std::to_string(n_) + ")");
                }
            }
            if (!std::isfinite(x) || std::abs(x) >= MaxMagnitude) throw MathError("Math ERROR: termine oltre 1E100 (n=" + std::to_string(n_) + ")");
            v[s] = x;
        }
        for (int k = 0; k < Seqs; ++k) { prev_[k] = cur_[k]; cur_[k] = v[k]; }
        if (n_ >= setup_.start) {
            Row r{};
            for (int k = 0; k < Seqs; ++k) { sum_[k] += v[k]; r.v[k] = v[k]; r.sum[k] = sum_[k]; }
            mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
            rows_.push_back(r);
        }
        ++n_;
        if (!budget.consume()) break;
    }
    return n_ > setup_.end;
}
void Table::runAll() { step::Budget b; while (!step(b)) {} }
std::vector<Row> table(const Setup& setup, const EvalContext& base) { Table t(setup, base); t.runAll(); return t.takeRows(); }

// ---------------------------------------------------------------- WEB
std::string webCheck(const Setup& s, int seq) {
    const std::string& f = s.f[static_cast<std::size_t>(seq)];
    if (s.type != Type::An1 || f.empty()) return "Math ERROR: WEB richiede an+1=f(an)";
    bool n = false;
    eachRecName(f, [&](const std::string& name) { n = n || name == "rec_n"; });
    if (n || usedSequences(f) != (1u << seq)) return "Math ERROR: WEB richiede an+1=f(an)";
    return {};
}
WebFunction::WebFunction(const std::string& formula, int seq, EvalContext base) : f_(parseExpression(formula)), seq_(seq), base_(base) {
    base_.complexMode = ComplexMode::Real;
}
bool WebFunction::eval(double x, double& y) const {
    Terms t(base_.names);
    t.a[seq_] = x;
    EvalContext c = base_;
    c.names = &t;
    try {
        y = evaluateReal(*f_, c);
    } catch (const MathError&) {
        return false;
    }
    return std::isfinite(y) && std::abs(y) <= MaxMagnitude;
}
bool webVertex(const WebFunction& f, double x0, int k, std::vector<double>& xs, std::vector<double>& ys) {
    xs.assign(1, x0); ys.assign(1, 0.0);
    double x = x0, y = 0;
    for (int line = 0; line < k; ++line) {
        if (line % 2 == 0) {                                          // verticale fino a y = f(x)
            if (!f.eval(x, y)) return false;
            xs.push_back(x); ys.push_back(y);
        } else {                                                      // orizzontale fino a y = x
            x = y;
            xs.push_back(x); ys.push_back(y);
        }
    }
    return true;
}
Judge::Judge(const WebFunction& f, double x0) : f_(f), x_(x0) { hist_[0] = x0; count_ = 1; }
bool Judge::step(step::Budget& budget) {
    // Lo stesso algoritmo di tests/recursion_reference.py (verdict).
    while (!done_ && k_ < WebSteps) {
        double y = 0;
        ++k_;
        if (!f_.eval(x_, y) || std::abs(y) > MaxMagnitude) { j_ = {Verdict::Diverge, 0, 0}; done_ = true; break; }
        if (std::abs(y - x_) <= 1e-10 * std::max(1.0, std::abs(x_))) {
            if (++streak_ >= WebStreak) { j_ = {Verdict::Converge, 1, y}; done_ = true; break; }
        } else streak_ = 0;
        x_ = y;
        hist_[(head_ + count_) % hist_.size()] = x_;
        if (count_ < hist_.size()) ++count_;
        else head_ = (head_ + 1) % hist_.size();
        if (!budget.consume()) break;
    }
    if (!done_ && k_ >= WebSteps) conclude();
    return done_;
}
void Judge::conclude() {
    auto at = [this](std::size_t i) { return hist_[(head_ + i) % hist_.size()]; };
    j_ = {Verdict::Undetermined, 0, 0};
    for (int p = 2; p <= WebMaxPeriod; ++p) {
        if (count_ < static_cast<std::size_t>(WebWindow + p)) continue;
        bool ok = true;
        for (std::size_t k = count_ - WebWindow; k < count_ && ok; ++k)
            ok = std::abs(at(k) - at(k - static_cast<std::size_t>(p))) <= 1e-9 * std::max(1.0, std::abs(at(k)));
        if (ok) { j_ = {Verdict::Cycle, p, 0}; break; }
    }
    done_ = true;
}
void Judge::runAll() { step::Budget b; while (!step(b)) {} }
Judgement judge(const WebFunction& f, double x0) { Judge j(f, x0); j.runAll(); return j.result(); }
std::string verdictText(const Judgement& j, DisplayFormat format) {
    switch (j.verdict) {
    case Verdict::Converge: return "converge a " + formatReal(j.limit, format);
    case Verdict::Diverge: return "diverge";
    case Verdict::Cycle: return "ciclo di periodo " + std::to_string(j.period);
    case Verdict::Undetermined: break;
    }
    return "indeterminato (1000 passi)";
}

// ---------------------------------------------------------------- VARS › Result
Setup setupOf(const State& st, const std::string& an1, double start, double end, const std::array<double, 9>& init) {
    Setup s;
    s.type = st.type;
    s.origin = st.origin;
    s.start = static_cast<int>(start);
    s.end = static_cast<int>(end);
    s.f = st.f[static_cast<std::size_t>(typeIndex(st.type))];
    if (st.type == Type::An1) s.f[0] = an1;
    s.init = init;
    return s;
}
void resultMatrix(const State& st, const Setup& s, const EvalContext& base, CalcValue& out) {
    if (!st.table) throw MathError("Memory ERROR: nessuna tabella di Recursion (TABLE)");
    const std::vector<Row> rows = table(s, base);
    const auto& sel = st.select[static_cast<std::size_t>(typeIndex(s.type))];
    int cols[Seqs], nc = 0;
    for (int k = 0; k < Seqs; ++k) if (!s.f[static_cast<std::size_t>(k)].empty() && sel[static_cast<std::size_t>(k)]) cols[nc++] = k;
    if (nc == 0) throw MathError("Math ERROR: nessuna successione selezionata");
    const std::size_t width = 1 + static_cast<std::size_t>(nc) * (st.sigma ? 2 : 1);
    if (rows.empty() || rows.size() * width > limits::kMatrixElements) throw DimensionError("Dimension ERROR: tabella troppo grande per una matrice");
    out = CalcValue::matrix(rows.size(), width);
    for (std::size_t r = 0; r < rows.size(); ++r) {
        std::size_t c = r * width;
        out.set(c++, {static_cast<double>(s.start) + static_cast<double>(r), 0});
        for (int k = 0; k < nc; ++k) out.set(c++, {rows[r].v[cols[k]], 0});
        if (st.sigma) for (int k = 0; k < nc; ++k) out.set(c++, {rows[r].sum[cols[k]], 0});
    }
}

// ---------------------------------------------------------------- sezione 0x0107 e .pcrecur
void reset(State& s) { s = State{}; }
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(2);
    w.u8(static_cast<std::uint8_t>(s.type));
    w.u8(s.origin);
    for (int t = 0; t < Types; ++t)
        for (int k = 0; k < Seqs; ++k) w.str(t == 0 && k == 0 ? std::string() : s.f[static_cast<std::size_t>(t)][static_cast<std::size_t>(k)]);
    for (int t = 0; t < Types; ++t)
        for (int k = 0; k < Seqs; ++k) {
            const auto tt = static_cast<std::size_t>(t), kk = static_cast<std::size_t>(k);
            w.u8(s.select[tt][kk] ? 1 : 0);
            w.u8(static_cast<std::uint8_t>(s.look[tt][kk].style));
            w.u8(s.look[tt][kk].color);
        }
    w.u8(s.sigma ? 1 : 0);
    w.u8(s.table ? 1 : 0);
    w.u8(s.dual ? 1 : 0);
}
bool decode(State& s, std::uint16_t version, const std::uint8_t* data, std::size_t size) {
    if (version > SectionVersion) return false;
    codec::Reader r{data, size};
    const std::uint8_t inner = r.u8();
    State t;
    if (inner == 1) {                                                 // v1.17.0: tipo, an+2 di an, Σ
        const std::uint8_t type = r.u8();
        std::string an2 = r.str(255);
        const std::uint8_t sigma = r.u8();
        if (!r.end() || type > 1 || sigma > 1) return false;
        t.type = static_cast<Type>(type);
        t.f[static_cast<std::size_t>(Type::An2)][0] = std::move(an2);
        t.sigma = sigma == 1;
        s = std::move(t);
        return true;
    }
    if (inner != 2) return false;
    const std::uint8_t type = r.u8(), origin = r.u8();
    for (int tt = 0; tt < Types; ++tt)
        for (int k = 0; k < Seqs; ++k) t.f[static_cast<std::size_t>(tt)][static_cast<std::size_t>(k)] = r.str(limits::kFunctionMemoryLength);
    bool ok = type <= 2 && origin <= 1;
    for (int tt = 0; tt < Types; ++tt)
        for (int k = 0; k < Seqs; ++k) {
            const auto a = static_cast<std::size_t>(tt), b = static_cast<std::size_t>(k);
            const std::uint8_t sel = r.u8(), style = r.u8(), color = r.u8();
            ok = ok && sel <= 1 && style < LineStyleCount && color < GraphColorCount;
            t.select[a][b] = sel == 1;
            t.look[a][b] = Look{static_cast<LineStyle>(style % LineStyleCount), static_cast<std::uint8_t>(color % GraphColorCount)};
        }
    const std::uint8_t sigma = r.u8(), table = r.u8(), dual = r.u8();
    if (!r.end() || !ok || sigma > 1 || table > 1 || dual > 1) return false;
    t.type = static_cast<Type>(type);
    t.origin = origin;
    t.f[0][0].clear();                                                // an+1 di an: modeVars.recFormula
    t.sigma = sigma == 1;
    t.table = table == 1;
    t.dual = dual == 1;
    s = std::move(t);
    return true;
}
std::vector<std::uint8_t> encodeFile(const FileData& f) {
    std::vector<std::uint8_t> sec, out;
    encode(f.state, sec);
    codec::Writer w{out};
    w.blob(sec);
    w.str(f.an1);
    w.f64(f.start); w.f64(f.end);
    for (double d : f.init) w.f64(d);
    for (double d : f.nstart) w.f64(d);
    return out;
}
bool decodeFile(const std::uint8_t* data, std::size_t size, FileData& out) {
    codec::Reader r{data, size};
    const auto sec = r.blob(64 * 1024);
    FileData f;
    f.an1 = r.str(limits::kFunctionMemoryLength);
    f.start = r.f64(); f.end = r.f64();
    if (!sec.empty() && sec[0] == 1) {                                // v1.17.0: a0 e a1
        f.init[0] = r.f64(); f.init[1] = r.f64();
    } else {
        for (double& d : f.init) d = r.f64();
        for (double& d : f.nstart) d = r.f64();
    }
    const bool range = f.start == std::floor(f.start) && f.end == std::floor(f.end) && f.start >= 0 && f.end <= MaxN && f.start <= f.end;
    bool finite = true;
    for (double d : f.init) finite = finite && std::isfinite(d);
    for (double d : f.nstart) finite = finite && std::isfinite(d);
    if (!r.end() || sec.empty() || !decode(f.state, SectionVersion, sec.data(), sec.size()) || !range || !finite) return false;
    out = std::move(f);
    return true;
}
} // namespace fx::rec
