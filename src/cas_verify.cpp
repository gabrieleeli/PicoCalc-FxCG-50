// Controllo dei risultati del CAS con i numeri (vedi cas_verify.hpp). Non include Giac.
#include "cas_verify.hpp"
#include "cas.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace fx::cas {
namespace {
using C = std::complex<double>;
constexpr double Eps = 2.3e-16, Pi = 3.14159265358979323846, Huge = 1e150;
constexpr double Inf = std::numeric_limits<double>::infinity();

Value undefined() { return Value{Value::State::Undefined, {}, 0}; }
Value unknown(bool tiny = false) { return Value{Value::State::Unknown, {}, 0, tiny}; }
Value make(C z, double error) {
    const double size = std::abs(z);
    if (!std::isfinite(size) || size > Huge || !std::isfinite(error)) return unknown();
    return Value{Value::State::Ok, z, error + Eps * size};
}
double radians(double v, AngleUnit u) { return u == AngleUnit::Radian ? v : u == AngleUnit::Degree ? v * Pi / 180 : v * Pi / 200; }
double unitOf(AngleUnit u) { return radians(1, u); }

struct Evaluator {
    const Env& env;

    // f analitica in z con derivata d: l'errore si propaga con |d|.
    static Value analytic(C value, double derivative, const Value& a) { return make(value, std::abs(derivative) * a.error + 4 * Eps * std::abs(value)); }
    static bool isInteger(double v) { return std::floor(v) == v; }

    Value numeric(const E& e) const {
        char* end = nullptr;
        const double v = std::strtod(e->text.c_str(), &end);
        return make(v, e->op == Op::Dec ? std::abs(v) * 1e-9 : 0);
    }
    // Esponente razionale piccolo scritto come tale (1/3): radice reale di un negativo.
    static bool oddRoot(const E& exponent, std::int64_t& n, std::int64_t& d) { return rational(exponent, n, d) && d % 2 != 0; }

    Value pow(const E& e) const {
        const Value a = eval(e->args[0]), b = eval(e->args[1]);
        if (a.state == Value::State::Undefined || b.state == Value::State::Undefined) return undefined();
        if (!a.ok() || !b.ok()) return unknown();
        const double size = std::abs(a.z);
        const bool realBoth = a.z.imag() == 0 && b.z.imag() == 0;
        std::int64_t n = 0, d = 1;
        const bool exact = rational(e->args[1], n, d);
        if (size <= a.error) {                                    // base nulla o indistinguibile da zero
            if (a.error > 0 && size > 0) return unknown();
            if (size == 0 && b.z.real() > b.error) return make(0, 0);
            if (a.error > 0) return unknown();
            return undefined();                                    // 0^0, 0^-1
        }
        if (realBoth) {
            const double x = a.z.real(), y = b.z.real();
            double v;
            if (x > 0 || isInteger(y)) v = std::pow(x, y);
            else if (exact && d % 2 != 0) v = (n % 2 != 0 ? -1 : 1) * std::pow(-x, y);
            else if (env.complexNumbers) {
                const C z = std::pow(C(x), C(y));
                return make(z, std::abs(z) * (std::abs(y) * a.error / size + std::abs(std::log(size)) * b.error + 8 * Eps));
            }
            else return exact || std::abs(y - std::round(y)) > b.error ? undefined() : unknown();
            if (std::abs(v) < 1e-250) return unknown(true);            // sotto scala: non e' zero
            return make(v, std::abs(v) * (std::abs(y) * a.error / size + std::abs(std::log(std::abs(x))) * b.error + 4 * Eps));
        }
        if (!env.complexNumbers) return undefined();
        const C z = std::pow(a.z, b.z);
        return make(z, std::abs(z) * (std::abs(b.z) * a.error / size + (std::abs(std::log(size)) + 4) * b.error + 8 * Eps));
    }

    Value root(const Value& index, const Value& a, const E& indexNode) const {
        std::int64_t n = 0, d = 1;
        if (!rational(indexNode, n, d) || d != 1 || n == 0) return index.ok() ? unknown() : index;
        const double x = a.z.real();
        if (a.z.imag() != 0) return unknown();
        if (std::abs(x) <= a.error) return a.error == 0 ? (n > 0 ? make(0, 0) : undefined()) : unknown();
        if (x < 0 && n % 2 == 0) return env.complexNumbers ? make(std::pow(C(x), 1.0 / static_cast<double>(n)), std::abs(x) * 1e-15) : undefined();
        const double v = (x < 0 ? -1 : 1) * std::pow(std::abs(x), 1.0 / static_cast<double>(n));
        return analytic(v, v / (static_cast<double>(n) * x), a);
    }

    Value call(const E& e) const {
        const std::string& f = e->text;
        if (f == "piecewise") {
            for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) {
                const auto t = holds(e->args[i], env);
                if (!t) return unknown();
                if (*t) return eval(e->args[i + 1]);
            }
            return e->args.size() % 2 ? eval(e->args.back()) : undefined();
        }
        std::vector<Value> v;
        for (const E& a : e->args) {
            v.push_back(eval(a));
            if (v.back().state == Value::State::Undefined) return undefined();
        }
        for (const Value& a : v) if (!a.ok()) return unknown();
        const Value& a = v[0];
        if (v.size() == 2) {
            const double x = v[0].z.real(), y = v[1].z.real();
            if (f == "root") return root(v[0], v[1], e->args[0]);
            if (f == "log") {                                      // log in base x di y
                if (x <= 0 || x == 1 || y <= 0) return y == 0 || !env.complexNumbers ? undefined() : unknown();
                const double r = std::log(y) / std::log(x);
                return make(r, v[1].error / std::abs(y * std::log(x)) + std::abs(r) * v[0].error / std::abs(x * std::log(x)) + 8 * Eps * std::abs(r));
            }
            if (f == "ncr" || f == "npr") {
                if (!isInteger(x) || !isInteger(y) || y < 0 || y > 400) return unknown();
                double r = 1;
                for (double k = 0; k < y; ++k) r *= (x - k) / (f == "ncr" ? k + 1 : 1);
                return make(r, std::abs(r) * 1e-13);
            }
            return unknown();
        }
        if (v.size() != 1) return unknown();
        const C z = a.z;
        const double x = z.real();
        const bool real = z.imag() == 0;
        const double u = unitOf(env.angle);
        if (f == "abs") return make(std::abs(z), a.error);
        if (f == "re") return make(x, a.error);
        if (f == "im") return make(z.imag(), a.error);
        if (f == "conj") return make(std::conj(z), a.error);
        if (f == "sqrt") {
            if (std::abs(z) <= a.error) return a.error == 0 ? make(0, 0) : unknown();
            if (real && x < 0) return env.complexNumbers ? analytic(C(0, std::sqrt(-x)), 0.5 / std::sqrt(-x), a) : undefined();
            const C r = real ? C(std::sqrt(x)) : std::sqrt(z);
            return analytic(r, 0.5 / std::abs(r), a);
        }
        if (f == "ln" || f == "log") {
            if (std::abs(z) <= a.error) return a.error == 0 ? undefined() : unknown();
            const double scale = f == "ln" ? 1 : 1 / std::log(10.0);
            if (real && x < 0 && !env.complexNumbers) return undefined();
            const C r = (real && x > 0 ? C(std::log(x)) : std::log(z)) * scale;
            return make(r, scale * a.error / std::abs(z) + 4 * Eps * std::abs(r) + Eps);
        }
        if (f == "sin" || f == "cos" || f == "tan") {
            const C w = z * u;
            const double e0 = a.error * u + Eps * std::abs(w);
            const C s = real ? C(std::sin(w.real())) : std::sin(w), c = real ? C(std::cos(w.real())) : std::cos(w);
            const double grow = real ? 1 : std::cosh(w.imag());
            if (f == "sin") return make(s, e0 * grow + Eps);
            if (f == "cos") return make(c, e0 * grow + Eps);
            if (std::abs(c) <= 4 * e0 + 4 * Eps) return e0 < 1e-9 ? undefined() : unknown();
            return make(s / c, e0 / std::norm(c) + 4 * Eps * std::abs(s / c));
        }
        if (f == "asin" || f == "acos") {
            if (real && std::abs(x) > 1) {
                if (std::abs(x) - 1 <= a.error) return unknown();
                if (!env.complexNumbers) return undefined();
            }
            const C r = (real && std::abs(x) <= 1 ? C(f == "asin" ? std::asin(x) : std::acos(x)) : f == "asin" ? std::asin(z) : std::acos(z)) / u;
            const double slopeAt = std::abs(1.0 - z * z);
            return make(r, (slopeAt > 0 ? a.error / std::sqrt(slopeAt) : std::sqrt(2 * a.error)) / u + 4 * Eps * std::abs(r));
        }
        if (f == "atan") { const C r = (real ? C(std::atan(x)) : std::atan(z)) / u; return make(r, a.error / std::max(std::abs(1.0 + z * z), 1e-300) / u + 4 * Eps * std::abs(r)); }
        if (f == "sinh") { const C r = std::sinh(z); return make(r, a.error * std::abs(std::cosh(z)) + 4 * Eps * std::abs(r)); }
        if (f == "cosh") { const C r = std::cosh(z); return make(r, a.error * std::abs(std::sinh(z)) + 4 * Eps * std::abs(r)); }
        if (f == "tanh") { const C r = std::tanh(z); return make(r, a.error + 4 * Eps); }
        if (f == "asinh") { const C r = std::asinh(z); return make(r, a.error / std::sqrt(std::max(std::abs(1.0 + z * z), 1e-300)) + 4 * Eps * std::abs(r)); }
        if (f == "acosh") {
            if (real && x < 1 && !env.complexNumbers) return 1 - x <= a.error ? unknown() : undefined();
            const C r = std::acosh(z);
            return make(r, a.error / std::sqrt(std::max(std::abs(z * z - 1.0), 1e-300)) + 4 * Eps * std::abs(r));
        }
        if (f == "atanh") {
            if (real && std::abs(x) >= 1 && !env.complexNumbers) return std::abs(x) - 1 <= a.error && a.error > 0 ? unknown() : undefined();
            const C r = std::atanh(z);
            return make(r, a.error / std::max(std::abs(1.0 - z * z), 1e-300) + 4 * Eps * std::abs(r));
        }
        if (!real) return unknown();
        if (f == "sign") {
            if (std::abs(x) <= a.error && a.error > 0) return unknown();
            return make(x > 0 ? 1 : x < 0 ? -1 : 0, 0);
        }
        if (f == "floor" || f == "ceil") {
            const double r = f == "floor" ? std::floor(x) : std::ceil(x);
            if (a.error > 0 && std::abs(x - std::round(x)) <= a.error) return unknown();
            return make(r, 0);
        }
        if (f == "factorial") {
            if (!isInteger(x) || a.error > 1e-6) return unknown();
            if (x < 0) return undefined();
            if (x > 100) return unknown();
            const double r = std::round(std::tgamma(x + 1));
            return make(r, r * 1e-14);
        }
        return unknown();
    }

    Value eval(const E& e) const {
        guardStack();
        switch (e->op) {
        case Op::Num: case Op::Dec: return numeric(e);
        case Op::Var: {
            const double* v = env.find(e->text);
            return v ? make(*v, 0) : unknown();
        }
        case Op::Const:
            if (e->text == "pi") return make(Pi, 0);
            if (e->text == "e") return make(std::exp(1.0), 0);
            if (e->text == "i") return env.complexNumbers ? make(C(0, 1), 0) : undefined();
            return undefined();                                    // infiniti e indefinito
        case Op::Add: {
            C s = 0;
            double error = 0;
            bool lost = false, tiny = false, some = false;
            for (const E& a : e->args) {
                const Value v = eval(a);
                if (v.state == Value::State::Undefined) return v;
                if (!v.ok()) { if (v.tiny) tiny = true; else lost = true; continue; }
                some = some || v.z != C(0);
                s += v.z;
                error += v.error + Eps * std::abs(s);
            }
            if (lost) return unknown();
            return tiny && !some ? unknown(true) : make(s, error);
        }
        case Op::Mul: {
            Value r = make(1, 0);
            bool lost = false, tiny = false;
            for (const E& a : e->args) {
                const Value v = eval(a);
                if (v.state == Value::State::Undefined) return v;
                if (v.tiny) { tiny = true; continue; }
                if (!v.ok()) lost = true;
                if (lost) continue;
                r = make(r.z * v.z, std::abs(r.z) * v.error + std::abs(v.z) * r.error + r.error * v.error);
                lost = !r.ok();
            }
            return lost ? unknown() : tiny && std::abs(r.z) < 1e60 ? unknown(true) : tiny ? unknown() : r;
        }
        case Op::Pow: return pow(e);
        case Op::Fn: return call(e);
        default: return unknown();
        }
    }
};
} // namespace

void Env::set(const std::string& name, double v) {
    for (auto& p : values) if (p.first == name) { p.second = v; return; }
    values.emplace_back(name, v);
}
const double* Env::find(const std::string& name) const noexcept {
    for (const auto& p : values) if (p.first == name) return &p.second;
    return nullptr;
}

Value evaluate(const E& e, const Env& env) { return Evaluator{env}.eval(e); }

Match compare(const Value& a, const Value& b) noexcept {
    if (!a.ok() || !b.ok()) return Match::Unknown;
    const double size = std::max(std::abs(a.z), std::abs(b.z)), distance = std::abs(a.z - b.z);
    const double tolerance = 16 * (a.error + b.error) + 1e-14 * size;
    if (distance > tolerance) return Match::Different;
    // Con un errore grande quanto il valore «uguali» non vuol dire niente.
    if (size > 0 && tolerance > 1e-4 * size && tolerance > 1e-9) return Match::Unknown;
    return Match::Same;
}

std::optional<bool> holds(const E& c, const Env& env) {
    if (c->op == Op::And || c->op == Op::Or) {
        const bool stop = c->op == Op::Or;
        bool lost = false;
        for (const E& a : c->args) {
            const auto t = holds(a, env);
            if (!t) { lost = true; continue; }
            if (*t == stop) return stop;
        }
        if (lost) return std::nullopt;
        return !stop;
    }
    if (c->op != Op::Rel) return std::nullopt;
    // Confronti con l'infinito: x<∞ e' sempre vero
    const auto infinite = [](const E& e) { return isMinusInf(e) ? -1 : isConst(e, "inf") ? 1 : 0; };
    const std::string& r = c->text;
    const int ia = infinite(c->args[0]), ib = infinite(c->args[1]);
    double difference, tolerance;
    if (ia || ib) {
        const Value v = evaluate(c->args[ia ? 1 : 0], env);
        if (!(ia && ib) && !v.ok()) return std::nullopt;
        difference = ia - ib; tolerance = 0;
    } else {
        const Value a = evaluate(c->args[0], env), b = evaluate(c->args[1], env);
        if (!a.ok() || !b.ok()) return std::nullopt;
        if (a.z.imag() != 0 || b.z.imag() != 0) {
            const Match m = compare(a, b);
            if (m == Match::Unknown || (r != "=" && r != "\xE2\x89\xA0")) return std::nullopt;
            return (m == Match::Same) == (r == "=");
        }
        difference = a.real() - b.real();
        tolerance = 16 * (a.error + b.error);
    }
    const int s = difference > tolerance ? 1 : difference < -tolerance ? -1 : 0;
    if (r == "=" || r == "\xE2\x89\x88") return s == 0;
    if (r == "\xE2\x89\xA0") return s != 0;
    if (r == "<") return s < 0;
    if (r == ">") return s > 0;
    if (r == "\xE2\x89\xA4") return s <= 0;
    if (r == "\xE2\x89\xA5") return s >= 0;
    return std::nullopt;
}

void samplePoint(const std::vector<std::string>& names, int k, Env& env) {
    // Valori sparsi, senza numeri «belli» che nasconderebbero un errore; ogni variabile ha
    // la sua sequenza. Dopo i primi, numeri pseudocasuali su scale diverse.
    static constexpr double Seeds[] = {0.7364, 1.8171, 2.4142, -0.4271, 3.7129, -1.3187, 0.1237, 5.2311, -2.8713, 7.9119,
                                       1.0871, -0.0913, 0.5117, 12.713, -6.1339, 0.0131, 1.4913, 33.317, -0.8123, 4.4517};
    constexpr int Count = static_cast<int>(sizeof Seeds / sizeof Seeds[0]);
    std::uint32_t h = 2463534242u + static_cast<std::uint32_t>(k) * 2654435761u;
    for (std::size_t i = 0; i < names.size(); ++i) {
        double v;
        if (k < Count) v = Seeds[(static_cast<std::size_t>(k) * (i % 2 ? 7 : 1) + i * 3) % static_cast<std::size_t>(Count)] * (i ? 1 + 0.137 * static_cast<double>(i) : 1);
        else {
            h ^= h << 13; h ^= h >> 17; h ^= h << 5;
            const double u = h / 4294967296.0;
            h ^= h << 13; h ^= h >> 17; h ^= h << 5;
            v = std::pow(10.0, 4 * u - 2) * (h & 1 ? 1 : -1);
        }
        env.set(names[i], v);
    }
}

void fitPoint(const std::vector<E>& conditions, Env& env) {
    if (conditions.empty()) return;
    struct Range { std::string name; double lo, hi; };
    std::vector<Range> ranges;
    const std::function<void(const E&)> walk = [&](const E& c) {
        if (c->op == Op::And) { for (const E& a : c->args) walk(a); return; }
        if (c->op != Op::Rel || c->text == "=" || c->text == "\xE2\x89\xA0") return;
        const bool left = c->args[0]->op == Op::Var;
        const E& v = c->args[left ? 0 : 1];
        if (v->op != Op::Var) return;
        const Value b = evaluate(c->args[left ? 1 : 0], env);
        if (!b.ok() || b.z.imag() != 0) return;
        const bool below = (c->text == "<" || c->text == "\xE2\x89\xA4") == left;
        auto it = std::find_if(ranges.begin(), ranges.end(), [&](const Range& r) { return r.name == v->text; });
        if (it == ranges.end()) { ranges.push_back({v->text, -Inf, Inf}); it = ranges.end() - 1; }
        if (below) it->hi = std::min(it->hi, b.real()); else it->lo = std::max(it->lo, b.real());
    };
    for (const E& c : conditions) walk(c);
    for (const Range& r : ranges) {
        const double* v = env.find(r.name);
        if (!v || (*v > r.lo && *v < r.hi) || !(r.lo < r.hi)) continue;
        const double part = std::abs(*v) * 0.6180339887498949, f = 0.03 + 0.94 * (part - std::floor(part));
        env.set(r.name, std::isinf(r.lo) ? r.hi - 5 * f : std::isinf(r.hi) ? r.lo + 5 * f : r.lo + (r.hi - r.lo) * f);
    }
}

std::vector<Env> borderPoints(const std::vector<E>& all, const std::vector<std::string>& names, const Env& env) {
    std::vector<Env> out;
    if (names.empty() || names.size() > 3) return out;
    const std::string& name = names[0];                   // si muove la prima lettera, le altre hanno tre valori
    std::vector<E> inner;
    const std::function<void(const E&)> walk = [&](const E& e) {
        std::int64_t n, d;
        const bool root = isFn(e, "sqrt") || isFn(e, "abs") || (e->op == Op::Pow && rational(e->args[1], n, d) && d % 2 == 0);
        if (root && containsVar(e->args[0], name) && inner.size() < 6 && std::none_of(inner.begin(), inner.end(), [&](const E& s) { return same(s, e->args[0]); })) inner.push_back(e->args[0]);
        for (const E& c : e->args) walk(c);
    };
    for (const E& e : all) walk(e);
    Env e = env;
    for (int t = 0; t < (names.size() == 1 ? 1 : 3) && !inner.empty(); ++t) {
        if (names.size() > 1) samplePoint(names, 2 * t + 1, e);
        for (const E& u : inner)
            for (double zero : findRoots(u, name, -20.37, 20.11, e, 160))
                for (double step : {-0.61, -0.11, -0.013, 0.013, 0.11, 0.61}) if (out.size() < 90) { e.set(name, zero + step); out.push_back(e); }
    }
    return out;
}
Check equalValues(const E& a, const E& b, const Env& base, const CheckOptions& o) {
    Check out;
    std::vector<std::string> names, extra;
    collectVars(a, names);
    collectVars(b, extra);
    for (const auto& n : extra) if (std::find(names.begin(), names.end(), n) == names.end()) names.push_back(n);
    for (const E& c : o.conditions) collectVars(c, names);
    // le variabili con un valore dato non si muovono
    names.erase(std::remove_if(names.begin(), names.end(), [&](const std::string& n) { return base.find(n) != nullptr; }), names.end());
    const int most = names.empty() ? 1 : 240, wanted = names.empty() ? 1 : o.points;
    Env env = base;
    for (int k = 0; k < most && out.agreed < wanted; ++k) {
        Job::checkpoint();
        samplePoint(names, k, env);
        fitPoint(o.conditions, env);
        bool allowed = true;
        for (const E& c : o.conditions) allowed = allowed && holds(c, env).value_or(false);
        if (!allowed) continue;
        const Value x = evaluate(a, env);
        if (!x.ok()) continue;
        ++out.tried;
        const Value y = evaluate(b, env);
        const Match m = compare(x, y);
        const bool missing = y.state == Value::State::Undefined && !o.mayShrink;
        if (m == Match::Different || missing) {
            for (const auto& n : names) out.where += (out.where.empty() ? "" : ", ") + n + "=" + std::to_string(*env.find(n));
            return out;
        }
        if (m == Match::Same) ++out.agreed;
    }
    out.ok = out.agreed >= wanted || (out.agreed >= 3 && out.agreed == out.tried);
    if (!out.ok) return out;
    for (const Env& at : borderPoints({a, b}, names, base)) {
        Job::checkpoint();
        env = at;
        bool allowed = true;
        for (const E& c : o.conditions) allowed = allowed && holds(c, env).value_or(false);
        if (!allowed) continue;
        const Value x = evaluate(a, env);
        if (!x.ok()) continue;
        const Value y = evaluate(b, env);
        if (compare(x, y) == Match::Different || (y.state == Value::State::Undefined && !o.mayShrink)) {
            out.ok = false;
            out.where = names[0] + "=" + std::to_string(*env.find(names[0]));
            return out;
        }
    }
    return out;
}

Value slope(const E& f, const std::string& x, double at, const Env& base) {
    Job::checkpoint();                                       // AC e' pronto anche tra due comandi di Giac
    Env env = base;
    const auto value = [&](double v, double& out) { env.set(x, v); const Value r = evaluate(f, env); out = r.real(); return r.ok() && r.z.imag() == 0; };
    // Ridders: la stima migliore tra le estrapolazioni
    double table[8][8], best = 0, error = Inf, h = std::max(1e-3, std::abs(at) * 1e-3) * 8;
    for (int i = 0; i < 8; ++i, h /= 1.6) {
        double up, down;
        if (!value(at + h, up) || !value(at - h, down)) { if (i == 7) return undefined(); table[0][i] = std::nan(""); continue; }
        table[0][i] = (up - down) / (2 * h);
        double factor = 1.6 * 1.6;
        for (int j = 1; j <= i; ++j) {
            table[j][i] = (table[j - 1][i] * factor - table[j - 1][i - 1]) / (factor - 1);
            factor *= 1.6 * 1.6;
            const double e = std::max(std::abs(table[j][i] - table[j - 1][i]), std::abs(table[j][i] - table[j - 1][i - 1]));
            if (e < error) { error = e; best = table[j][i]; }
        }
    }
    if (!std::isfinite(error)) return undefined();
    return Value{Value::State::Ok, best, 4 * error + 1e-10 * std::abs(best)};
}

Quadrature integrateNumeric(const E& f, const std::string& x, double a, double b, const Env& base) {
    Quadrature out;
    if (a == b) { out.converged = true; return out; }
    if (a > b) { out = integrateNumeric(f, x, b, a, base); out.value = -out.value; return out; }
    Env env = base;
    const bool lowInf = std::isinf(a), highInf = std::isinf(b);
    int failures = 0;
    // t in (-∞, ∞) -> x e dx/dt; vicino a un estremo finito x = a + delta senza cancellazione
    const auto term = [&](double t) -> double {
        const double s = Pi / 2 * std::sinh(t), ds = Pi / 2 * std::cosh(t);
        double point, weightAt;
        if (lowInf && highInf) { point = std::sinh(s); weightAt = std::cosh(s) * ds; }
        else if (highInf) { const double g = std::exp(s); point = a + g; weightAt = g * ds; }
        else if (lowInf) { const double g = std::exp(s); point = b - g; weightAt = g * ds; }
        else {
            const double g = std::exp(-std::abs(s)), delta = (b - a) * g * g / (1 + g * g);     // distanza dall'estremo vicino
            point = s < 0 ? a + delta : b - delta;
            weightAt = (b - a) / 2 * ds * 4 * g * g / ((1 + g * g) * (1 + g * g));
            if (point <= a || point >= b) return 0;
        }
        if (!std::isfinite(point) || !std::isfinite(weightAt) || weightAt == 0 || std::abs(point) > 1e60) return 0;
        env.set(x, point);
        const Value v = evaluate(f, env);
        if (v.tiny) return 0;
        if (!v.ok() || v.z.imag() != 0) { ++failures; return 0; }
        const double r = v.real() * weightAt;
        return std::isfinite(r) ? r : 0;
    };
    const double top = lowInf || highInf ? 4.5 : 3.6;
    double h = 0.5, sum = term(0), previous = 0;
    for (double t = h; t <= top; t += h) sum += term(t) + term(-t);
    double value = sum * h;
    int count = 1;
    for (int level = 0; level < 7; ++level) {
        Job::checkpoint();
        previous = value;
        for (double t = h / 2; t <= top; t += h) { sum += term(t) + term(-t); ++count; }
        h /= 2;
        value = sum * h;
        out.error = std::abs(value - previous);
        if (level >= 2 && out.error <= 1e-10 * std::max(1.0, std::abs(value))) { out.converged = true; break; }
    }
    out.value = value;
    if (!out.converged && out.error <= 1e-7 * std::max(1.0, std::abs(value))) out.converged = true;
    if (failures > count / 4) out.converged = false;
    // Le code devono essere sparite: altrimenti l'integrale non converge (o troppo piano).
    if (out.converged && h * (std::abs(term(top)) + std::abs(term(-top))) > 1e-6 * std::max(1.0, std::abs(value))) out.converged = false;
    return out;
}

std::optional<double> refineRoot(const E& f, const std::string& x, double x0, const Env& base) {
    Env env = base;
    double v = x0;
    for (int i = 0; i < 60; ++i) {
        env.set(x, v);
        const Value y = evaluate(f, env);
        if (!y.ok()) return std::nullopt;
        if (std::abs(y.z) <= 4 * y.error) return v;
        const Value d = slope(f, x, v, env);
        if (!d.ok() || d.real() == 0) return std::nullopt;
        const double next = v - y.real() / d.real();
        if (!std::isfinite(next)) return std::nullopt;
        if (std::abs(next - v) <= 1e-15 * std::max(1.0, std::abs(v))) return next;
        v = next;
    }
    return std::nullopt;
}

std::vector<double> findRoots(const E& f, const std::string& x, double a, double b, const Env& base, int steps) {
    std::vector<double> roots;
    Env env = base;
    const auto value = [&](double at, double& out) { env.set(x, at); const Value v = evaluate(f, env); out = v.real(); return v.ok() && v.z.imag() == 0; };
    const auto accept = [&](double at) {
        for (double r : roots) if (std::abs(r - at) <= 1e-7 * std::max(1.0, std::abs(at))) return;
        roots.push_back(at);
    };
    double x0 = a, y0 = 0, x1 = 0, y1 = 0;
    bool ok0 = value(a, y0), ok1 = false;
    if (ok0 && y0 == 0) accept(a);
    for (int i = 1; i <= steps; ++i) {
        if (i % 8 == 0) Job::checkpoint();
        const double x2 = a + (b - a) * i / steps;
        double y2 = 0;
        const bool ok2 = value(x2, y2);
        if (ok2 && y2 == 0) accept(x2);
        if (ok0 && ok2 && (y0 < 0) != (y2 < 0) && y0 != 0 && y2 != 0) {
            Job::checkpoint();
            double lo = x0, hi = x2, yl = y0;                      // bisezione: un polo non e' una radice
            for (int k = 0; k < 80; ++k) {
                const double m = lo + (hi - lo) / 2;
                double ym;
                if (!value(m, ym)) break;
                if (ym == 0) { lo = hi = m; break; }
                if ((ym < 0) == (yl < 0)) { lo = m; yl = ym; } else hi = m;
            }
            double yr;
            const double r = lo + (hi - lo) / 2;
            if (value(r, yr) && std::abs(yr) <= 1e-6 * std::max(1.0, std::max(std::abs(y0), std::abs(y2)))) accept(r);
        }
        // un minimo di |f| che tocca zero (radice doppia)
        if (i >= 2 && ok0 && ok1 && ok2 && std::abs(y0) < std::abs(y1) && std::abs(y0) < std::abs(y2) && (y1 < 0) == (y2 < 0)) {
            Job::checkpoint();
            double lo = x1, hi = x2;
            const double g = 0.6180339887498949;
            double p = hi - g * (hi - lo), q = lo + g * (hi - lo), yp, yq;
            if (value(p, yp) && value(q, yq)) {
                for (int k = 0; k < 70; ++k) {
                    if (std::abs(yp) < std::abs(yq)) { hi = q; q = p; yq = yp; p = hi - g * (hi - lo); if (!value(p, yp)) break; }
                    else { lo = p; p = q; yp = yq; q = lo + g * (hi - lo); if (!value(q, yq)) break; }
                }
                double ym;
                const double m = lo + (hi - lo) / 2;
                if (value(m, ym) && std::abs(ym) <= 1e-13 * std::max(1.0, std::max(std::abs(y1), std::abs(y2)))) accept(m);
            }
        }
        x1 = x0; y1 = y0; ok1 = ok0;
        x0 = x2; y0 = y2; ok0 = ok2;
    }
    std::sort(roots.begin(), roots.end());
    return roots;
}

} // namespace fx::cas
