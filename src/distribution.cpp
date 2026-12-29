// Nucleo della modalita' Distribution (solo Plus): vedi distribution.hpp.
#include "distribution.hpp"
#include "dist_math.hpp"
#include "expression.hpp"
#include "mode_codec.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace fx::dmode {
static_assert(kKinds == dist::KindCount, "una voce dello stato per funzione");
namespace {
constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kInfinity = 9.99e99;                 // infinito della fx-CG50 in Distribution (18-11)
void need(bool cond, const char* msg) { if (!cond) throw MathError(msg); }
double bound(double v) noexcept { return std::abs(v) >= kInfinity ? (v < 0 ? -kInf : kInf) : v; }
bool whole(double v) noexcept { return v == std::floor(v); }
bool discrete(Family f) noexcept { return !dist::continuous(f); }

// Code in x (discrete: x intero).
distmath::Tails tailsAt(Family f, const Set& s, double x) noexcept {
    const auto& p = s.par;
    switch (f) {
    case Family::Normal: return distmath::normalTails((x - p[1]) / p[0]);
    case Family::T: return distmath::studentTails(x, p[0]);
    case Family::Chi: return distmath::chiTails(x, p[0]);
    case Family::F: return distmath::fTails(x, p[0], p[1]);
    case Family::Binomial: return distmath::binomialTails(x, p[0], p[1]);
    case Family::Poisson: return distmath::poissonTails(x, p[0]);
    case Family::Geometric: return distmath::geometricTails(x, p[0]);
    default: return distmath::hypergeometricTails(x, p[0], p[1], p[2]);
    }
}
// P(X >= x) per una discreta (x arrotondato in su) o una continua.
double upperFrom(Family f, const Set& s, double x) noexcept { return tailsAt(f, s, discrete(f) ? std::ceil(x) - 1 : x).upper; }
double niceStep(double v) noexcept {                   // 1, 2, 5 x 10^k, il primo non sotto v
    if (!(v > 0) || !std::isfinite(v)) return 1;
    const double e = std::pow(10, std::floor(std::log10(v)));
    for (double m : {1.0, 2.0, 5.0}) if (v <= m * e * (1 + 1e-9)) return m * e;
    return 10 * e;
}
} // namespace

const char* regionText(Region r) noexcept {
    static const char* const t[] = {"(X\xE2\x89\xA4)", "(\xE2\x89\xA4X\xE2\x89\xA4)", "(X\xE2\x89\xA5)", "(X=)"};
    return t[static_cast<int>(r) & 3];
}
bool regionAllowed(Family f, Region r) noexcept { return r != Region::Point || discrete(f); }
Family familyAt(std::size_t row) noexcept {
    static constexpr Family order[kFamilies] = {Family::Binomial, Family::Normal, Family::Poisson, Family::Geometric,
                                                Family::Hypergeometric, Family::T, Family::Chi, Family::F};
    return order[row % kFamilies];
}
std::size_t rowOf(Family f) noexcept {
    for (std::size_t i = 0; i < kFamilies; ++i) if (familyAt(i) == f) return i;
    return 0;
}
std::size_t parCount(Family f) noexcept {
    switch (f) {
    case Family::Hypergeometric: return 3;
    case Family::Normal: case Family::F: case Family::Binomial: return 2;
    default: return 1;
    }
}
const char* parLabel(Family f, std::size_t i) noexcept {
    switch (f) {
    case Family::Normal: return i ? "\xCE\xBC" : "\xCF\x83";
    case Family::F: return i ? "d:df" : "n:df";
    case Family::Binomial: return i ? "p" : "Numtrial";
    case Family::Poisson: return "\xCE\xBB";
    case Family::Geometric: return "p";
    case Family::Hypergeometric: return i == 0 ? "n" : i == 1 ? "M" : "N";
    default: return "df";
    }
}
Set defaults(Family f) noexcept {
    Set s;                                            // Tail X<=, x, Lower, Upper = 0 (18-2; le altre distribuzioni V2)
    switch (f) {
    case Family::Normal: s.par = {1, 0, 0}; break;
    case Family::Binomial: s.par = {1, 0, 0}; break;
    case Family::Geometric: s.par = {0.5, 0, 0}; break;
    case Family::Hypergeometric: s.par = {1, 1, 2}; break;
    case Family::F: s.par = {1, 1, 0}; break;
    default: s.par = {1, 0, 0}; break;
    }
    return s;
}

// ---------------------------------------------------------------- dominio e limiti
void checkParameters(Family f, const Set& s) {
    const auto& p = s.par;
    for (std::size_t i = 0; i < parCount(f); ++i) need(std::isfinite(p[i]), "Math ERROR: dato non finito");
    switch (f) {
    case Family::Binomial:
        need(p[0] >= 0 && whole(p[0]), "Argument ERROR: Numtrial intero >=0");
        need(p[1] >= 0 && p[1] <= 1, "Argument ERROR: 0<=p<=1");
        break;
    case Family::Poisson: need(p[0] > 0, "Argument ERROR: \xCE\xBB>0"); break;
    case Family::Geometric: need(p[0] > 0 && p[0] <= 1, "Argument ERROR: 0<p<=1"); break;
    case Family::Hypergeometric:
        need(p[0] >= 0 && p[1] >= 0 && whole(p[0]) && whole(p[1]) && whole(p[2]), "Argument ERROR: n, M, N interi >=0");
        need(p[0] <= p[2] && p[1] <= p[2], "Argument ERROR: n<=N, M<=N");
        break;
    case Family::Normal: need(p[0] > 0, "Argument ERROR: \xCF\x83>0"); break;
    case Family::T: need(p[0] > 0, "Argument ERROR: df>0"); break;
    case Family::Chi: need(p[0] > 0 && whole(p[0]), "Argument ERROR: df intero >0"); break;
    default: need(p[0] > 0 && p[1] > 0 && whole(p[0]) && whole(p[1]), "Argument ERROR: n:df e d:df interi >0"); break;
    }
    need(regionAllowed(f, s.region), "Argument ERROR: Tail (X=) solo per le discrete");
    if (s.region == Region::Central) {
        need(!std::isnan(s.lower) && !std::isnan(s.upper), "Math ERROR: dato non finito");
        need(s.lower <= s.upper, "Argument ERROR: Lower<=Upper");
    } else need(!std::isnan(s.x), "Math ERROR: dato non finito");
}
void checkGraphLimits(Family f, const Set& s) {
    const auto& p = s.par;
    auto open = [](double v) { return (v > 0 && v <= 0.00001) || (v >= 0.99999 && v < 1); };
    switch (f) {
    case Family::Binomial:
        need(p[0] < 100000, "Argument ERROR: grafico con Numtrial < 100000");
        need(!open(p[1]), "Argument ERROR: grafico con 0.00001 < p < 0.99999");
        break;
    case Family::Normal:
        need(p[0] < 1e10, "Argument ERROR: grafico con \xCF\x83 < 1E10");
        need(std::abs(p[1]) < 1e10, "Argument ERROR: grafico con -1E10 < \xCE\xBC < 1E10");
        break;
    case Family::Poisson: need(p[0] < 1000, "Argument ERROR: grafico con \xCE\xBB < 1000"); break;
    case Family::Geometric: need(!open(p[0]), "Argument ERROR: grafico con 0.00001 < p < 0.99999"); break;
    case Family::Hypergeometric:
        need(p[0] < 201, "Argument ERROR: grafico con n < 201");
        need(p[1] < 100000 && p[2] < 100000, "Argument ERROR: grafico con M e N < 100000");
        break;
    case Family::Chi: need(p[0] < 1e16, "Argument ERROR: grafico con df < 1E16"); break;
    case Family::F: need(p[0] < 2000001 && p[1] < 2000001, "Argument ERROR: grafico con n:df e d:df < 2000001"); break;
    default: break;
    }
}
double support(Family f, const Set& s, bool upper) noexcept {
    const auto& p = s.par;
    switch (f) {
    case Family::Binomial: return upper ? p[0] : 0;
    case Family::Poisson: return upper ? kInf : 0;
    case Family::Geometric: return upper ? (p[0] == 1 ? 1 : kInf) : 1;
    case Family::Hypergeometric: return upper ? std::min(p[0], p[1]) : std::max(0.0, p[0] + p[1] - p[2]);
    case Family::Chi: case Family::F: return upper ? kInf : 0;
    default: return upper ? kInf : -kInf;
    }
}
double pointValue(Family f, const Set& s, double x) {
    const auto& p = s.par;
    if (!std::isfinite(x) || std::isnan(x)) return 0;
    if (discrete(f) && (!whole(x) || x < support(f, s, false) || x > support(f, s, true))) return 0;
    switch (f) {
    case Family::Normal: { const double z = (x - p[1]) / p[0]; return std::exp(-0.5 * z * z) / (p[0] * 2.506628274631000502415765284811); }
    case Family::T: return distmath::studentPdf(x, p[0]);
    case Family::Chi: return x > 0 ? distmath::chiPdf(x, p[0]) : 0;
    case Family::F: return x > 0 ? distmath::fPdf(x, p[0], p[1]) : 0;
    case Family::Binomial: return distmath::binomialTerm(x, p[0], p[1], 1 - p[1]);
    case Family::Poisson: return distmath::poissonTerm(x, p[0]);
    case Family::Geometric: return p[0] == 1 ? 1 : p[0] * std::exp((x - 1) * std::log1p(-p[0]));
    default: return distmath::hypergeometricTerm(x, p[0], p[1], p[2]);
    }
}

// ---------------------------------------------------------------- probabilita' e inversa
double probability(Family f, const Set& s) {
    checkParameters(f, s);
    double r = 0;
    switch (s.region) {
    case Region::Left: r = tailsAt(f, s, discrete(f) ? std::floor(bound(s.x)) : bound(s.x)).lower; break;
    case Region::Right: r = upperFrom(f, s, bound(s.x)); break;
    case Region::Point: r = pointValue(f, s, s.x); break;
    case Region::Central: {
        const double lo = bound(s.lower), hi = bound(s.upper);
        if (discrete(f)) {
            const double a = std::ceil(lo), b = std::floor(hi);
            r = a == b ? pointValue(f, s, a) : b < a ? 0 : distmath::between(tailsAt(f, s, a - 1), tailsAt(f, s, b));
        } else r = distmath::between(tailsAt(f, s, lo), tailsAt(f, s, hi));
        break;
    }
    }
    need(std::isfinite(r), "Math ERROR: risultato non finito");
    return r;
}
bool canInverse(Family f, Region r) noexcept {
    return r == Region::Left || r == Region::Right || (r == Region::Central && f == Family::Normal);
}
Set inverse(Family f, const Set& s, double p) {
    checkParameters(f, s);
    need(canInverse(f, s.region), "Argument ERROR: calcolo inverso non previsto con questo Tail");
    Set out = s;
    if (discrete(f)) {
        need(p >= 0 && p <= 1, "Argument ERROR: 0<=p<=1");
        const double lo = support(f, s, false), hi = support(f, s, true);
        double x = 0;
        if (s.region == Region::Left) {
            if (p >= 1) x = hi;
            else x = distmath::discreteQuantile([&](double k) { return tailsAt(f, s, k); }, p, lo, hi);
        } else if (p <= 0) x = hi;
        else if (p >= 1) x = lo;
        else {
            // Il piu' grande x con P(X >= x) >= p: passi raddoppiati, poi bisezione.
            auto reaches = [&](double k) { return distmath::lowerReaches(distmath::swapped(tailsAt(f, s, k - 1)), p); };
            double a = lo, b = lo + 1, step = 1;                    // reaches(a) sempre vero
            while (b <= hi && reaches(b)) { a = b; step *= 2; b += step; }
            if (b > hi) b = hi + 1;
            while (b - a > 1) { const double m = std::floor((a + b) / 2); if (reaches(m)) a = m; else b = m; }
            x = a;
        }
        need(std::isfinite(x), "Math ERROR: nessun x finito con questa probabilita'");
        out.x = x;
        return out;
    }
    need(p > 0 && p < 1, "Argument ERROR: 0<p<1");
    if (s.region == Region::Central) {                              // Normal: intervallo simmetrico rispetto a mu
        const double z = distmath::normalQuantile({0.5 + p / 2, (1 - p) / 2});
        out.lower = s.par[1] - s.par[0] * z;
        out.upper = s.par[1] + s.par[0] * z;
        need(std::isfinite(out.lower) && std::isfinite(out.upper), "Math ERROR: risultato non finito");
        return out;
    }
    const distmath::Tails t = s.region == Region::Left ? distmath::Tails{p, 1 - p} : distmath::Tails{1 - p, p};
    switch (f) {
    case Family::Normal: out.x = s.par[1] + s.par[0] * distmath::normalQuantile(t); break;
    case Family::T: out.x = distmath::studentQuantile(t, s.par[0]); break;
    case Family::Chi: out.x = distmath::chiQuantile(t, s.par[0]); break;
    default: out.x = distmath::fQuantile(t, s.par[0], s.par[1]); break;
    }
    need(std::isfinite(out.x) && std::abs(out.x) < kInfinity, "Math ERROR: risultato non finito");
    return out;
}

// ---------------------------------------------------------------- testi
std::vector<const char*> details(Family f, Region r) {
    std::vector<const char*> out;
    if (r == Region::Central) { out.push_back("Lower: limite inferiore"); out.push_back("Upper: limite superiore"); }
    else out.push_back("x: valore del dato");
    switch (f) {
    case Family::Binomial: out.push_back("Numtrial: numero di prove (n)"); out.push_back("p: probabilita' di successo (0\xE2\x89\xA4p\xE2\x89\xA4" "1)"); break;
    case Family::Poisson: out.push_back("\xCE\xBB: media (\xCE\xBB>0)"); break;
    case Family::Geometric: out.push_back("p: probabilita' di successo (0<p\xE2\x89\xA4" "1)"); break;
    case Family::Hypergeometric:
        out.push_back("n: elementi estratti (0\xE2\x89\xA4n intero)");
        out.push_back("M: successi nella popolazione (0\xE2\x89\xA4M intero)");
        out.push_back("N: elementi della popolazione (n\xE2\x89\xA4N, M\xE2\x89\xA4N)");
        break;
    case Family::Normal: out.push_back("\xCF\x83: deviazione standard della popolazione (\xCF\x83>0)"); out.push_back("\xCE\xBC: media della popolazione"); break;
    case Family::T: out.push_back("df: gradi di liberta' (df>0)"); break;
    case Family::Chi: out.push_back("df: gradi di liberta' (intero positivo)"); break;
    default: out.push_back("n:df: gradi di liberta' del numeratore"); out.push_back("d:df: gradi di liberta' del denominatore"); break;
    }
    return out;
}

// ---------------------------------------------------------------- finestra e grafico
ViewWindow autoWindow(Family f, const Set& s) {
    const auto& p = s.par;
    double a = 0, b = 1, peak = 1;                    // intervallo utile e altezza massima
    if (discrete(f)) {
        const double lo = support(f, s, false), hi = support(f, s, true);
        double mean = 0, var = 0, mode = 0;
        switch (f) {
        case Family::Binomial: mean = p[0] * p[1]; var = mean * (1 - p[1]); mode = std::floor((p[0] + 1) * p[1]); break;
        case Family::Poisson: mean = var = p[0]; mode = std::floor(p[0]); break;
        case Family::Geometric: mean = 1 / p[0]; var = (1 - p[0]) / (p[0] * p[0]); mode = 1; break;
        default:
            mean = p[2] > 0 ? p[0] * p[1] / p[2] : 0;
            var = p[2] > 1 ? mean * (1 - p[1] / p[2]) * (p[2] - p[0]) / (p[2] - 1) : 0;
            mode = std::floor((p[0] + 1) * (p[1] + 1) / (p[2] + 2));
            break;
        }
        const double sd = std::sqrt(var), wide = f == Family::Geometric ? 5 : 4.5;
        a = std::max(f == Family::Geometric ? 0 : lo, std::floor(mean - wide * sd));     // Geometric: con l'origine (18-9)
        b = std::min(hi, std::ceil(mean + wide * sd) + 1);
        if (b - a < 1) b = a + 1;
        peak = pointValue(f, s, std::clamp(mode, lo, std::isfinite(hi) ? hi : mode));
        const double margin = std::max(0.65, 0.05 * (b - a));
        a -= margin; b += margin;
    } else {
        switch (f) {
        case Family::Normal: a = p[1] - 4.4 * p[0]; b = p[1] + 4.4 * p[0]; peak = pointValue(f, s, p[1]); break;
        case Family::T: a = -3.9; b = 3.9; peak = pointValue(f, s, 0); break;
        case Family::Chi: {
            const double sd = std::sqrt(2 * p[0]);
            a = p[0] - 4.5 * sd; b = p[0] + 4.5 * sd + 2;
            peak = p[0] > 2 ? pointValue(f, s, p[0] - 2) : 0.5;     // df = 1: densita' infinita in 0
            break;
        }
        default: {
            const double sd = std::sqrt(2 / p[0] + 2 / p[1]);
            a = 1 - 4.5 * sd; b = 1 + std::min(5.0, 6 * sd);
            peak = p[0] > 2 ? pointValue(f, s, (p[0] - 2) / p[0] * p[1] / (p[1] + 2)) : 1;
            break;
        }
        }
        if ((f == Family::Chi || f == Family::F) && a <= 0) a = -0.12 * b;
    }
    if (!(peak > 0) || !std::isfinite(peak)) peak = 1;
    ViewWindow w;
    w.xmin = a; w.xmax = b;
    w.xscl = niceStep((b - a) / 9);
    if (discrete(f)) w.xscl = std::max(1.0, w.xscl);
    w.ymax = peak * 1.12;
    w.ymin = -0.14 * w.ymax;
    w.ymax += (w.ymax - w.ymin) * kHeaderRows / (281.0 - kHeaderRows);
    w.yscl = niceStep(peak / 4);
    need(std::isfinite(a) && std::isfinite(b) && b > a && (b - a) / kColumns > std::abs(b) * 1e-15 && std::isfinite(w.ymax),
         "Argument ERROR: parametri fuori dal grafico");
    return w;
}
bool PictureTask::step(step::Budget& budget) {
    Picture& o = out_;
    const Family f = o.family;
    if (stage_ == 0) {
        checkParameters(f, o.set);
        checkGraphLimits(f, o.set);
        if (inverse_) o.set = inverse(f, o.set, wanted_);
        stage_ = 1;
        if (!budget.consume()) return false;
    }
    if (stage_ == 1) {
        // Dopo un'inversa p e' quello vero dei limiti trovati (D-7).
        o.p = probability(f, o.set);
        if (!fixed_) o.window = autoWindow(f, o.set);
        const double x = bound(o.set.x);
        switch (o.set.region) {
        case Region::Left: o.lo = -kInf; o.hi = discrete(f) ? std::floor(x) : x; break;
        case Region::Right: o.lo = discrete(f) ? std::ceil(x) : x; o.hi = kInf; break;
        case Region::Point: o.lo = o.hi = x; break;
        case Region::Central: o.lo = bound(o.set.lower); o.hi = bound(o.set.upper); break;
        }
        if (discrete(f)) {
            first_ = std::max(support(f, o.set, false), std::ceil(o.window.xmin));
            const double last = std::min(support(f, o.set, true), std::floor(o.window.xmax));
            stride_ = std::max(1.0, std::ceil((last - first_ + 1) / kColumns));
            total_ = last < first_ ? 0 : static_cast<std::size_t>((last - first_) / stride_) + 1;
        }
        stage_ = 2;
        if (!budget.consume()) return false;
    }
    while (next_ < total_) {
        if (discrete(f)) {
            const double x = first_ + stride_ * static_cast<double>(next_);
            o.bars.push_back({x, pointValue(f, o.set, x), x >= o.lo && x <= o.hi});
        } else {
            const double x = o.window.xmin + (o.window.xmax - o.window.xmin) * static_cast<double>(next_) / (kColumns - 1);
            o.curve.push_back(pointValue(f, o.set, x));
        }
        ++next_;
        if (!budget.consume()) return false;
    }
    // Con molte barre se ne disegna una ogni stride_: quella di X= c'e' sempre.
    if (discrete(f) && o.set.region == Region::Point && stride_ > 1 && whole(o.set.x) && o.set.x >= o.window.xmin && o.set.x <= o.window.xmax)
        o.bars.push_back({o.set.x, o.p, true});
    return true;
}

// ---------------------------------------------------------------- tabella (EX-05)
TableSpec defaultTable(Family f, const Set& s) {
    const ViewWindow w = autoWindow(f, s);
    TableSpec t;
    if (discrete(f)) {
        t.start = std::max(support(f, s, false), std::ceil(w.xmin));
        t.end = std::min(support(f, s, true), std::floor(w.xmax));
        t.step = std::max(1.0, std::ceil((t.end - t.start + 1) / static_cast<double>(kMaxRows)));
    } else {
        t.step = w.xscl / 4;
        t.start = std::ceil(w.xmin / t.step) * t.step;
        if (f == Family::Chi || f == Family::F) t.start = std::max(0.0, t.start);
        t.end = std::floor(w.xmax / t.step) * t.step;
    }
    return t;
}
std::size_t checkTable(const TableSpec& t) {
    need(std::isfinite(t.start) && std::isfinite(t.end) && std::isfinite(t.step), "Math ERROR: dato non finito");
    need(t.step > 0 && t.start <= t.end, "Range ERROR: Start<=End, Step>0");
    const double n = std::floor((t.end - t.start) / t.step * (1 + 1e-12)) + 1;
    need(n <= static_cast<double>(kMaxRows), "Range ERROR: al piu' 999 righe");
    return static_cast<std::size_t>(n);
}
Row tableRow(Family f, const Set& s, double x) {
    return {x, pointValue(f, s, x), tailsAt(f, s, discrete(f) ? std::floor(x) : x).lower, upperFrom(f, s, x)};
}
bool TableTask::step(step::Budget& budget) {
    while (rows_.size() < total_) {
        // Moltiplicazione, non somme successive; le cifre oltre la dodicesima di x si tolgono.
        double x = spec_.start + spec_.step * static_cast<double>(rows_.size());
        if (std::abs(x) < spec_.step * 1e-9) x = 0;
        rows_.push_back(tableRow(family_, set_, x));
        if (!budget.consume()) return rows_.size() == total_;
    }
    return true;
}

// ---------------------------------------------------------------- stato
State::State() { for (std::size_t i = 0; i < kFamilies; ++i) sets[i] = defaults(static_cast<Family>(i)); }
bool State::operator==(const State& o) const noexcept {
    return row == o.row && sets == o.sets && grid == o.grid && axes == o.axes && label == o.label && kind == o.kind && params == o.params &&
           tail == o.tail && listData == o.listData && list1 == o.list1 && list2 == o.list2 && lowerZero == o.lowerZero && bgWindow == o.bgWindow && shown == o.shown && saveRes == o.saveRes &&
           hasResult == o.hasResult && lastResult == o.lastResult;
}
void reset(State& s) { s = State{}; }
std::vector<double> paramsOf(const State& s, std::size_t kind) {
    kind %= kKinds;
    if (!s.params[kind].empty()) return s.params[kind];
    std::vector<double> v;
    for (const dist::ParamSpec& p : dist::paramSpecs(dist::kindAt(kind))) v.push_back(p.def);
    return v;
}
std::string validate(const State& s) {
    if (s.row >= kFamilies || s.shown > 2) return "distribuzione fuori elenco";
    for (std::size_t i = 0; i < kFamilies; ++i) {
        const Set& d = s.sets[i];
        if (!regionAllowed(static_cast<Family>(i), d.region) || static_cast<int>(d.region) > 3) return "Tail non valido";
        if (d.color >= GraphColorCount) return "colore fuori limiti";
        for (double v : {d.x, d.lower, d.upper, d.par[0], d.par[1], d.par[2]}) if (!std::isfinite(v)) return "parametro non finito";
    }
    if (static_cast<int>(s.grid) > 2 || static_cast<int>(s.axes) > 2) return "impostazione fuori limiti";
    if (s.kind >= kKinds) return "funzione fuori elenco";
    for (std::size_t k = 0; k < kKinds; ++k) {
        if (s.params[k].empty()) continue;
        if (s.params[k].size() != dist::paramSpecs(dist::kindAt(k)).size()) return "numero di parametri";
        for (double v : s.params[k]) if (!std::isfinite(v)) return "parametro non finito";
    }
    if (s.tail > 2 || s.list1 >= 26 || s.list2 >= 26 || s.saveRes > 26) return "impostazione fuori limiti";
    if (!std::isfinite(s.lastResult)) return "risultato non finito";
    return {};
}
void encodeV1(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(1);
    w.u8(s.kind); w.u8(s.tail); w.u8(s.listData ? 1 : 0); w.u8(s.list1); w.u8(s.list2); w.u8(s.saveRes);
    w.u8(s.hasResult ? 1 : 0); w.f64(s.lastResult);
    std::uint8_t used = 0; for (const auto& p : s.params) if (!p.empty()) ++used;
    w.u8(used);
    for (std::size_t k = 0; k < kKinds; ++k) {
        if (s.params[k].empty()) continue;
        w.u8(static_cast<std::uint8_t>(k)); w.u8(static_cast<std::uint8_t>(s.params[k].size()));
        for (double v : s.params[k]) w.f64(v);
    }
}
// v2: u8 2; riga, Grid, Axes, Label, L.List = 0, V-Window dello sfondo, schermata della striscia; per ogni distribuzione Tail, colore,
// x, Lower, Upper, tre parametri; poi le 24 funzioni con la codifica della v1.
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(2);
    w.u8(s.row); w.u8(static_cast<std::uint8_t>(s.grid)); w.u8(static_cast<std::uint8_t>(s.axes)); w.u8(s.label ? 1 : 0); w.u8(s.lowerZero ? 1 : 0);
    w.u8(s.bgWindow ? 1 : 0); w.u8(s.shown);
    for (const Set& d : s.sets) {
        w.u8(static_cast<std::uint8_t>(d.region)); w.u8(d.color);
        for (double v : {d.x, d.lower, d.upper, d.par[0], d.par[1], d.par[2]}) w.f64(v);
    }
    encodeV1(s, out);
}
namespace {
bool readFunctions(codec::Reader& r, State& s) {
    if (r.u8() != 1) return false;
    s.kind = r.u8(); s.tail = r.u8();
    const std::uint8_t list = r.u8();
    s.list1 = r.u8(); s.list2 = r.u8(); s.saveRes = r.u8();
    const std::uint8_t has = r.u8();
    s.lastResult = r.f64();
    if (!r.ok || list > 1 || has > 1) return false;
    s.listData = list == 1; s.hasResult = has == 1;
    const std::uint8_t used = r.u8();
    for (std::uint8_t i = 0; i < used && r.ok; ++i) {
        const std::uint8_t k = r.u8(), n = r.u8();
        if (!r.ok || k >= kKinds || !s.params[k].empty() || n == 0 || n > 6) return false;
        for (std::uint8_t j = 0; j < n; ++j) s.params[k].push_back(r.f64());
    }
    return r.end() && validate(s).empty();
}
// Dalla v1 (v1.18.0-v1.31.0): i valori delle funzioni usate passano alla
// distribuzione corrispondente; le 24 funzioni restano com'erano.
void adoptV1(State& s) {
    for (std::size_t i = 0; i < kFamilies; ++i) {
        const Family f = static_cast<Family>(i);
        Set& d = s.sets[i];
        const auto& pd = s.params[i * 3];
        const auto& cd = s.params[i * 3 + 1];
        const std::size_t n = parCount(f);
        if (pd.size() == 1 + n) {
            d.x = pd[0];
            for (std::size_t k = 0; k < n; ++k) d.par[k] = pd[1 + k];
            if (discrete(f)) d.region = Region::Point;
        }
        if (cd.size() == 2 + n) {
            d.lower = cd[0]; d.upper = cd[1];
            for (std::size_t k = 0; k < n; ++k) d.par[k] = cd[2 + k];
            d.region = Region::Central;
        }
    }
    s.row = static_cast<std::uint8_t>(rowOf(static_cast<Family>(s.kind / 3)));
}
} // namespace
bool decode(State& out, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    State s;
    if (size > 0 && data[0] == 1) {
        if (!readFunctions(r, s)) return false;
        adoptV1(s);
    } else {
        if (r.u8() != 2) return false;
        s.row = r.u8();
        const std::uint8_t grid = r.u8(), axes = r.u8(), label = r.u8(), zero = r.u8(), window = r.u8();
        s.shown = r.u8();
        if (!r.ok || grid > 2 || axes > 2 || label > 1 || zero > 1 || window > 1) return false;
        s.bgWindow = window == 1;
        s.grid = static_cast<GridMode>(grid); s.axes = static_cast<AxesMode>(axes); s.label = label == 1; s.lowerZero = zero == 1;
        for (Set& d : s.sets) {
            const std::uint8_t region = r.u8();
            d.color = r.u8();
            if (!r.ok || region > 3) return false;
            d.region = static_cast<Region>(region);
            d.x = r.f64(); d.lower = r.f64(); d.upper = r.f64();
            for (double& v : d.par) v = r.f64();
        }
        if (!r.ok || !readFunctions(r, s)) return false;
    }
    if (!validate(s).empty()) return false;
    out = std::move(s);
    return true;
}
} // namespace fx::dmode
