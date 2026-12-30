// CAS (v1.35.0, CA-72): funzioni miste, prodotto di una parte periodica e di una che non lo e'.
// Zeri, segno e limiti all'infinito di Q·R si ricavano da quelli dei due fattori.
#include "cas_internal.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
bool trigonometric(const E& e) { return contains(e, Op::Fn, "sin") || contains(e, Op::Fn, "cos") || contains(e, Op::Fn, "tan"); }
int infinity(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
bool near(double a, double b) { return std::abs(a - b) <= 1e-7 * std::max({1.0, std::abs(a), std::abs(b)}); }
} // namespace

std::optional<Wave> Machine::wave(const E& f, const std::string& x) {
    if (!trigonometric(f)) return std::nullopt;
    const auto split = [&](const E& g) -> std::optional<Wave> {
        std::vector<E> q, r;
        for (const E& t : g->op == Op::Mul ? g->args : std::vector<E>{g}) (trigonometric(t) && containsVar(t, x) ? q : r).push_back(t);
        if (q.empty()) return std::nullopt;
        Wave w;
        w.Q = mul(q);
        w.R = tidy(mul(r));
        w.T = period(w.Q, x);
        if (!w.T) return std::nullopt;
        // c·e^(ax+b)
        E exponent = num(0);
        for (const E& t : w.R->op == Op::Mul ? w.R->args : std::vector<E>{w.R}) {
            if (!containsVar(t, x)) continue;
            if (t->op != Op::Pow || containsVar(t->args[0], x)) return w;
            exponent = add({exponent, isConst(t->args[0], "e") ? t->args[1] : mul({t->args[1], fn("ln", {t->args[0]})})});
        }
        if (!containsVar(exponent, x) || !isPolynomial(exponent, x)) return w;
        const E b = tidy(substitute(exponent, x, num(0))), a = simplest(sub(substitute(exponent, x, num(1)), b));
        if (verified(exponent, add({mul({a, var(x)}), b}))) w.rate = a;
        return w;
    };
    const E t = tidy(f);
    if (auto w = split(t)) return w;
    for (G g : {G::Factor, G::Simplify}) {
        const E r = attempt(g, {f});
        if (!r || !readable(r) || same(tidy(r), t) || !verified(f, tidy(r))) continue;
        if (auto w = split(tidy(r))) return w;
    }
    return std::nullopt;
}

int Machine::waveLimit(const E& f, const std::string& x, int side, E& out) {
    const auto w = wave(f, x);
    if (!w) return 0;
    std::vector<Need> poles;
    needs(w->Q, poles);
    if (std::any_of(poles.begin(), poles.end(), [&](const Need& n) { return containsVar(n.u, x); })) return 0;   // tan: Q non e' limitata
    const auto T = constantValue(w->T, env);
    if (!T) return 0;
    double lo = std::numeric_limits<double>::infinity(), hi = -lo;
    Env e = env;
    for (int i = 0; i < 64; ++i) {
        e.set(x, *T * (i + 0.137) / 64);
        const Value v = evaluate(w->Q, e);
        if (!v.ok()) return 0;
        lo = std::min(lo, v.real());
        hi = std::max(hi, v.real());
    }
    if (hi - lo < 1e-6) return 0;
    E l;
    if (oneSided(w->R, x, side < 0 ? neg(constant("inf")) : constant("inf"), 0, l) != LimitState::Value) return 0;
    if (isNum(l, 0)) { out = num(0); return 1; }            // una quantita' limitata per una che tende a zero
    if (!infinity(l)) return -1;                            // R → L≠0: f oscilla tra L·min e L·max
    if (lo > 0 || hi < 0) {
        // sempre dello stesso segno, ma si azzera? sin²(x)·e^(-x) no: non ha limite
        const auto saved = notes;
        const Roots zeros = solve(w->Q, num(0), x);
        notes = saved;
        if (zeros.numeric) return 0;
        if (!zeros.list.empty()) return -1;
        out = infinity(l) * (lo > 0 ? 1 : -1) > 0 ? constant("inf") : neg(constant("inf"));
        return 1;
    }
    return -1;
}

// Q·R = 0: le famiglie di Q dove R esiste, e gli zeri di R dove Q esiste.
void Machine::waveRoots(const E& f, const std::string& x, Roots& out) {
    const auto w = wave(f, x);
    if (!w || !containsVar(w->R, x)) return;
    const Roots waves = solve(w->Q, num(0), x);
    if (waves.numeric || waves.all || waves.region || std::none_of(waves.list.begin(), waves.list.end(), [](const Root& r) { return r.family; })) return;
    std::vector<Need> list;
    needs(f, list);
    list.erase(std::remove_if(list.begin(), list.end(), [&](const Need& n) { return !containsVar(n.u, x) || trigonometric(n.u); }), list.end());
    E where;                                                // dove esiste R
    if (!list.empty()) { try { where = region(list, nullptr, x); } catch (const Message& m) { if (m.text.find("Ogni") != 0) return; } }
    const bool holesOnly = where && ((where->op == Op::Rel && where->text == NotEqual) || (where->op == Op::And && std::all_of(where->args.begin(), where->args.end(), [](const E& a) { return a->op == Op::Rel && a->text == NotEqual; })));
    std::string restricted;
    if (where && !holesOnly) restricted = "solo per " + human(where);
    std::vector<Root> found;
    for (const Root& r : waves.list) {
        std::vector<std::string> k;
        collectVars(r.value, k);
        if (!r.family || k.size() != 1) return;
        if (holesOnly)
            for (const E& h : where->op == Op::And ? where->args : std::vector<E>{where}) {
                // il k per cui la famiglia cade sul punto escluso, se c'e'
                const E start = substitute(r.value, k[0], num(0)), step = simplest(sub(substitute(r.value, k[0], num(1)), start)), n = simplest(mul({sub(h->args[1], start), inv(step)}));
                std::int64_t a, b;
                if (rational(n, a, b) && b == 1) restricted += (restricted.empty() ? "" : ", ") + k[0] + NotEqual + std::to_string(a) + (waves.list.size() > 1 ? " in " + human(r.value) : "");
            }
        for (int i = -3; i <= 3; ++i) {                     // controllo: nel dominio la famiglia annulla f
            const E v = simplest(substitute(r.value, k[0], num(i)));
            Env e = env;
            e.set(x, constantValue(v, env).value_or(0));
            if (where && !holds(where, e).value_or(true)) continue;
            if (accepts(f, num(0), x, v) != 1) return;
        }
        found.push_back(r);
    }
    const Roots finite = solve(w->R, num(0), x);
    if (finite.numeric || finite.all || finite.region) return;
    for (const Root& r : finite.list) {
        if (r.family || r.approximate || accepts(f, num(0), x, r.value) != 1) return;
        bool have = false;
        for (const Root& q : found) {
            std::vector<std::string> k;
            collectVars(q.value, k);
            const double a = constantValue(substitute(q.value, k[0], num(0)), env).value_or(0), s = constantValue(substitute(q.value, k[0], num(1)), env).value_or(1) - a;
            have = have || near(a + s * std::round((r.at - a) / s), r.at);
        }
        if (!have) found.push_back(r);
    }
    out.list = found;
    out.restricted = restricted;
}

} // namespace fx::cas
