// CAS (v1.35.0, CA-88): sistemi di 3 o piu' equazioni polinomiali (e di 2 con piu' equazioni che incognite).
//
// Prima si sostituiscono le incognite di 1° grado, poi una base di Groebner (Giac) da' equazioni che si
// risolvono una alla volta. Ogni soluzione si sostituisce in ogni equazione di partenza, e una ricerca
// numerica da tanti punti cerca quelle che mancano.
#include "cas_internal.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fx::cas {
namespace {
bool near(double a, double b) { return std::abs(a - b) <= 1e-6 * std::max({1.0, std::abs(a), std::abs(b)}); }
const Refusal kNone{"Sistema non lineare: servono equazioni polinomiali o fratte"};
struct Point { std::vector<E> value; std::vector<double> at; bool approximate{false}; };

struct Triangular {
    Machine& m;
    const std::vector<std::string>& unknowns;
    const std::vector<E>& equations;                          // = 0, polinomi
    std::vector<Point> found;
    int budget{160};

    std::size_t indexOf(const std::string& u) const { return static_cast<std::size_t>(std::find(unknowns.begin(), unknowns.end(), u) - unknowns.begin()); }
    std::vector<std::string> openIn(const std::vector<E>& f) const { std::vector<std::string> v; for (const E& p : f) collectVars(p, v); return v; }

    // f: le equazioni rimaste, gia' con i valori trovati; known: valori per indice (nullptr: ancora libera)
    void go(std::vector<E> f, std::vector<E> known, bool grouped) {
        if (--budget < 0) throw Refusal{"Sistema troppo grande"};
        Job::checkpoint();
        std::vector<E> open;
        for (const E& p : f) {
            const E s = m.simplest(p);
            if (!contains(s, Op::Var)) { const Sign z = m.sign(s); if (z != Sign::Zero) { if (z == Sign::Unknown && !m.zero(s)) throw Refusal{"Risultato non verificato"}; if (z != Sign::Unknown) return; } continue; }
            if (std::none_of(open.begin(), open.end(), [&](const E& o) { return same(o, s); })) open.push_back(s);
        }
        std::vector<std::string> left;
        for (std::size_t i = 0; i < unknowns.size(); ++i) if (!known[i]) left.push_back(unknowns[i]);
        if (left.empty()) { finish(known); return; }
        const std::vector<std::string> seen = openIn(open);
        for (const auto& u : left) if (std::find(seen.begin(), seen.end(), u) == seen.end()) throw Message{"Infinite soluzioni", ""};
        // 1: un'equazione con una sola incognita, di grado minimo
        const E* single = nullptr;
        for (const E& p : open) { std::vector<std::string> v; collectVars(p, v); if (v.size() == 1 && (!single || weight(p) < weight(*single))) single = &p; }
        if (single) {
            std::vector<std::string> v;
            collectVars(*single, v);
            const Roots r = m.solve(*single, num(0), v[0]);
            if (r.region || r.all) throw kNone;
            for (const Root& q : r.list) {
                if (q.family) throw kNone;
                if (q.approximate) { rough(open, known, v[0], q.at); continue; }
                std::vector<E> g, k = known;
                for (const E& p : open) if (&p != single) g.push_back(substitute(p, v[0], q.value));
                for (E& w : k) if (w) w = m.simplest(substitute(w, v[0], q.value));
                k[indexOf(v[0])] = q.value;
                go(g, k, false);
            }
            return;
        }
        // 2: un'incognita di 1° grado con coefficiente numerico
        for (std::size_t i = 0; i < open.size(); ++i)
            for (const auto& u : left) {
                if (!containsVar(open[i], u) || !isPolynomial(open[i], u)) continue;
                const E b = m.simplest(substitute(open[i], u, num(0))), a = m.simplest(sub(substitute(open[i], u, num(1)), b));
                if (contains(a, Op::Var) || isNum(a, 0) || !m.verified(open[i], add({mul({a, var(u)}), b}))) continue;
                const E value = m.simplest(mul({num(-1), b, inv(a)}));
                std::vector<E> g, k = known;
                for (std::size_t j = 0; j < open.size(); ++j) if (j != i) g.push_back(substitute(open[j], u, value));
                for (E& w : k) if (w) w = m.simplest(substitute(w, u, value));
                // u resta espressa con le altre: si completa quando quelle hanno un valore
                const std::size_t at = indexOf(u);
                pending.push_back({at, value});
                k[at] = value;
                later(g, k);
                pending.pop_back();
                return;
            }
        // 3: un fattore per volta
        for (std::size_t i = 0; i < open.size(); ++i) {
            const E t = m.attempt(G::Factor, {open[i]});
            if (!t || !Machine::readable(t)) continue;
            std::vector<E> parts;
            for (const E& q : tidy(t)->op == Op::Mul ? tidy(t)->args : std::vector<E>{tidy(t)}) if (contains(q, Op::Var)) { const E base = q->op == Op::Pow ? q->args[0] : q; if (std::none_of(parts.begin(), parts.end(), [&](const E& o) { return same(o, base); })) parts.push_back(base); }
            if (parts.size() < 2) continue;
            for (const E& q : parts) { std::vector<E> g = open; g[i] = q; go(g, known, false); }
            return;
        }
        // 4: base di Groebner
        if (grouped) throw Refusal{"Sistema non lineare: nessuna strada trovata"};
        std::vector<E> vars;
        for (const auto& u : left) vars.push_back(var(u));
        const E b = m.ask(G::Groebner, {list(open), list(vars)});
        if (!b || b->op != Op::List || b->args.empty()) throw Refusal{"Sistema non lineare: nessuna strada trovata"};
        for (const E& p : b->args) if (!Machine::readable(p)) throw Refusal{"Sistema non lineare: nessuna strada trovata"};
        go(b->args, known, true);
    }
    // Dopo una sostituzione di 1° grado: le espressioni si completano alla fine.
    struct Pending { std::size_t at; E value; };
    std::vector<Pending> pending;
    void later(const std::vector<E>& g, const std::vector<E>& k) { go(g, k, false); }
    void finish(const std::vector<E>& known) {
        Point p;
        std::vector<E> v = known;
        for (int pass = 0; pass < 8; ++pass) for (E& e : v) for (std::size_t j = 0; j < unknowns.size(); ++j) if (containsVar(e, unknowns[j]) && !same(e, var(unknowns[j]))) e = m.simplest(substitute(e, unknowns[j], v[j]));
        for (const E& e : v) {
            if (contains(e, Op::Var)) throw Message{"Infinite soluzioni", ""};
            const auto d = constantValue(e, m.env);
            if (!d && !m.settings.complexNumbers) return;
            p.value.push_back(e);
            p.at.push_back(d.value_or(0));
        }
        offer(p);
    }
    void offer(const Point& p) {
        for (const E& q : equations) {
            E e = q;
            for (std::size_t i = 0; i < unknowns.size(); ++i) e = substitute(e, unknowns[i], p.value[i]);
            if (p.approximate) { Env at = m.env; for (std::size_t i = 0; i < unknowns.size(); ++i) at.set(unknowns[i], p.at[i]); const Value v = evaluate(q, at); if (!v.ok() || std::abs(v.z) > 1e-7 * (1 + std::abs(v.z))) return; continue; }
            const Sign s = m.sign(e);
            if (s == Sign::Zero) continue;
            if (s != Sign::Unknown || !m.zero(e)) { if (s == Sign::Unknown) throw Refusal{"Risultato non verificato"}; return; }
        }
        for (const Point& o : found) { bool same_ = true; for (std::size_t i = 0; i < p.at.size(); ++i) same_ = same_ && (m.settings.complexNumbers ? same(o.value[i], p.value[i]) : near(o.at[i], p.at[i])); if (same_) return; }
        found.push_back(p);
    }
    // Un valore ≈: le altre incognite con i numeri, poi Newton sulle equazioni di partenza.
    void rough(const std::vector<E>& open, const std::vector<E>& known, const std::string& u, double at) {
        std::vector<double> start(unknowns.size(), std::nan(""));
        start[indexOf(u)] = at;
        const std::function<void(std::vector<double>)> fill = [&](std::vector<double> v) {
            if (--budget < -400) throw Refusal{"Sistema troppo grande"};
            Env e = m.env;
            std::vector<std::string> left;
            for (std::size_t i = 0; i < unknowns.size(); ++i) if (std::isnan(v[i])) left.push_back(unknowns[i]); else e.set(unknowns[i], v[i]);
            for (std::size_t i = 0; i < unknowns.size(); ++i)          // espressa con quelle gia' note
                if (std::isnan(v[i]) && known[i]) { const Value w = evaluate(known[i], e); if (w.ok()) { v[i] = w.real(); fill(v); return; } }
            if (left.empty()) { if (const auto p = newton(v)) { Point q; q.at = *p; q.approximate = true; for (double w : *p) { const double r = std::round(w); q.value.push_back(std::abs(w - r) < 1e-12 ? num(std::llround(w)) : dec(w)); } offer(q); } return; }
            for (const E& p : open) {
                std::vector<std::string> own;
                collectVars(p, own);
                std::string only;
                int count = 0;
                for (const auto& n : own) if (std::find(left.begin(), left.end(), n) != left.end()) { only = n; ++count; }
                if (count != 1) continue;
                E q = p;
                for (std::size_t i = 0; i < unknowns.size(); ++i) if (!std::isnan(v[i])) { char s[40]; std::snprintf(s, sizeof s, "%.17g", v[i]); q = substitute(q, unknowns[i], std::make_shared<Expr>(Op::Dec, s)); }
                for (double r : findRoots(q, only, -200, 200, m.env, 4000)) { auto w = v; w[indexOf(only)] = r; fill(w); }
                return;
            }
            throw Refusal{"Sistema non lineare: nessuna strada trovata"};
        };
        fill(start);
    }
    // Gauss-Newton su tutte le equazioni; nessun valore se non converge a uno zero.
    std::optional<std::vector<double>> newton(std::vector<double> v) const {
        const std::size_t n = unknowns.size(), rows = equations.size();
        for (int turn = 0; turn < 60; ++turn) {
            Env e = m.env;
            for (std::size_t i = 0; i < n; ++i) e.set(unknowns[i], v[i]);
            std::vector<double> r(rows);
            std::vector<std::vector<double>> J(rows, std::vector<double>(n)), A(n, std::vector<double>(n + 1));
            double size = 0;
            for (std::size_t k = 0; k < rows; ++k) {
                const Value q = evaluate(equations[k], e);
                if (!q.ok()) return std::nullopt;
                r[k] = q.real();
                size = std::max(size, std::abs(r[k]) - 16 * q.error);
                for (std::size_t i = 0; i < n; ++i) {
                    const double h = 1e-6 * std::max(1.0, std::abs(v[i]));
                    Env w = e;
                    w.set(unknowns[i], v[i] + h);
                    const Value a = evaluate(equations[k], w);
                    w.set(unknowns[i], v[i] - h);
                    const Value b = evaluate(equations[k], w);
                    if (!a.ok() || !b.ok()) return std::nullopt;
                    J[k][i] = (a.real() - b.real()) / (2 * h);
                }
            }
            for (std::size_t i = 0; i < n; ++i) { for (std::size_t j = 0; j < n; ++j) for (std::size_t k = 0; k < rows; ++k) A[i][j] += J[k][i] * J[k][j]; A[i][i] += 1e-14; for (std::size_t k = 0; k < rows; ++k) A[i][n] -= J[k][i] * r[k]; }
            for (std::size_t c = 0; c < n; ++c) {
                std::size_t p = c;
                for (std::size_t i = c; i < n; ++i) if (std::abs(A[i][c]) > std::abs(A[p][c])) p = i;
                if (std::abs(A[p][c]) < 1e-300) return std::nullopt;
                std::swap(A[p], A[c]);
                for (std::size_t i = 0; i < n; ++i) if (i != c) { const double k = A[i][c] / A[c][c]; for (std::size_t j = c; j <= n; ++j) A[i][j] -= k * A[c][j]; }
            }
            double step = 0;
            for (std::size_t i = 0; i < n; ++i) { const double d = A[i][n] / A[i][i]; v[i] += d; step = std::max(step, std::abs(d) / (1 + std::abs(v[i]))); if (!std::isfinite(v[i]) || std::abs(v[i]) > 1e8) return std::nullopt; }
            if (step < 1e-14 || (size <= 0 && step < 1e-10)) return size < 1e-8 ? std::optional(v) : std::nullopt;
        }
        return std::nullopt;
    }
};
} // namespace

E Machine::polynomialSystem(const std::vector<E>& relations, const std::vector<std::string>& unknowns) {
    std::vector<E> f;
    std::vector<std::string> names;
    for (const E& q : relations) {
        E p = ask(G::Normal, {sub(q->args[0], q->args[1])});
        if (!p) throw kNone;
        p = tidy(p);
        std::vector<E> top;
        for (const E& t : p->op == Op::Mul ? p->args : std::vector<E>{p}) { std::int64_t n, d; if (!(t->op == Op::Pow && rational(t->args[1], n, d) && n < 0)) top.push_back(t); }
        p = mul(top);
        for (const auto& u : unknowns) if (!isPolynomial(p, u)) throw kNone;
        collectVars(p, names);
        if (!isNum(p, 0)) f.push_back(p);
    }
    for (const auto& n : names) if (std::find(unknowns.begin(), unknowns.end(), n) == unknowns.end()) throw Refusal{"Sistema non lineare con parametri: solo due equazioni in due incognite"};
    if (f.empty()) throw Message{"Infinite soluzioni", ""};
    if (f.size() < unknowns.size()) throw Refusal{"Sistema non lineare con meno equazioni che incognite: non disponibile"};
    const auto saved = notes;
    Triangular t{*this, unknowns, f, {}, 160, {}};
    t.go(f, std::vector<E>(unknowns.size()), false);
    notes = saved;
    // i denominatori: la soluzione deve valere nelle equazioni come sono scritte
    std::vector<Point> good;
    for (const Point& p : t.found) {
        bool ok = true;
        for (const E& q : relations) {
            Env e = env;
            for (std::size_t i = 0; i < unknowns.size(); ++i) e.set(unknowns[i], p.at[i]);
            if (settings.complexNumbers) continue;
            const Value a = evaluate(q->args[0], e), b = evaluate(q->args[1], e);
            ok = ok && a.state != Value::State::Undefined && b.state != Value::State::Undefined && (!a.ok() || !b.ok() || std::abs(a.z - b.z) <= 1e-6 * std::max({1.0, std::abs(a.z), std::abs(b.z)}));
        }
        if (ok) good.push_back(p);
    }
    // ---- ne manca qualcuna? Newton da punti sparsi
    if (!settings.complexNumbers) {
        for (int k = 0; k < 90; ++k) {
            Job::checkpoint();
            std::vector<double> v;
            for (std::size_t i = 0; i < unknowns.size(); ++i) { const double u = std::fmod((k + 1) * (0.6180339887 + 0.1732 * static_cast<double>(i)), 1.0); v.push_back((u - 0.5) * (k % 3 == 0 ? 3 : k % 3 == 1 ? 12 : 40)); }
            const auto p = t.newton(v);
            if (!p) continue;
            bool ok = true;
            for (const E& q : relations) { Env e = env; for (std::size_t i = 0; i < unknowns.size(); ++i) e.set(unknowns[i], (*p)[i]); const Value a = evaluate(q->args[0], e), b = evaluate(q->args[1], e); ok = ok && a.ok() && b.ok() && std::abs(a.z - b.z) <= 1e-7 * std::max({1.0, std::abs(a.z), std::abs(b.z)}); }
            if (ok && std::none_of(good.begin(), good.end(), [&](const Point& o) { for (std::size_t i = 0; i < p->size(); ++i) if (std::abs(o.at[i] - (*p)[i]) > 1e-3 * std::max(1.0, std::abs(o.at[i]))) return false; return true; })) throw Refusal{"Sistema non lineare: soluzioni trovate incomplete"};
        }
    }
    if (good.empty()) throw Message{settings.complexNumbers ? "Nessuna soluzione" : "Nessuna soluzione reale", ""};
    std::stable_sort(good.begin(), good.end(), [](const Point& a, const Point& b) { for (std::size_t i = 0; i < a.at.size(); ++i) if (!near(a.at[i], b.at[i])) return a.at[i] < b.at[i]; return false; });
    std::vector<E> out;
    for (const Point& p : good) { std::vector<E> v; for (std::size_t i = 0; i < unknowns.size(); ++i) v.push_back(rel(contains(p.value[i], Op::Dec) ? Approx : "=", var(unknowns[i]), p.value[i])); out.push_back(logical(Op::And, v)); }
    if (good.size() > 1) note(std::to_string(good.size()) + " soluzioni");
    return logical(Op::Or, out);
}

} // namespace fx::cas
