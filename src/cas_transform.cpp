// CAS (v1.35.0, CA-92…CA-94): trasformata di Laplace, inversa, equazioni differenziali con Laplace,
// trasformata di Fourier. Ogni termine si riconosce con una tabella nostra (Giac da' laplace(√t)=0); il
// risultato si controlla con l'integrale numerico della definizione, per piu' valori.
#include "cas_param.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
const Refusal kUnverified{"Risultato non verificato"};
const char* const kNoLaplace = "Trasformata di Laplace non disponibile per questa funzione";
E I() { return constant("i"); }
std::vector<E> factors(const E& e) { return e->op == Op::Mul ? e->args : std::vector<E>{e}; }
std::vector<E> addends(const E& e) { return e->op == Op::Add ? e->args : std::vector<E>{e}; }
E replaceAll(const E& e, const std::function<E(const E&)>& f) {
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaceAll(c, f));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
E bare(const E& e) { return replaceAll(e, [](const E& n) -> E { return isFn(n, "abs") ? bare(n->args[0]) : nullptr; }); }
bool hasWave(const E& e) { return contains(e, Op::Fn, "sin") || contains(e, Op::Fn, "cos") || contains(e, Op::Fn, "tan"); }
// Semplificare una somma con radici, onde ed esponenziali costa molto e non la accorcia: si lascia com'e'.
bool light(const E& e) { return weight(e) < 70 && !(contains(e, Op::Fn, "sqrt") && hasWave(e)); }
// Γ(n/2), n>0
E gammaHalf(std::int64_t n) { E g = n % 2 ? fn("sqrt", {constant("pi")}) : num(1); for (std::int64_t k = n % 2 ? 1 : 2; k < n; k += 2) g = tidy(mul({g, mul({num(k), inv(num(2))})})); return g; }

// c · t^p · e^(at) · {1, sin bt, cos bt}
struct Term { E c, p, a, b; char wave{'1'}; };

class Transform {
public:
    explicit Transform(Machine& machine) : m(machine) {}
    Machine& m;
    std::vector<E> rates;                                  // s deve superarle tutte

    bool linearIn(const E& u, const std::string& t, E& slope, E& at0) {
        at0 = m.simplest(substitute(u, t, num(0)));
        slope = m.simplest(sub(substitute(u, t, num(1)), at0));
        return Machine::readable(at0) && Machine::readable(slope) && !containsVar(slope, t) && m.zero(sub(u, add({mul({slope, var(t)}), at0})));
    }
    // Scrive f come somma di termini della tabella; falso se non si puo'.
    bool split(const E& f, const std::string& t, std::vector<Term>& out) {
        E g = replaceAll(f, [&](const E& e) -> E {
            if ((isFn(e, "sinh") || isFn(e, "cosh")) && containsVar(e, t)) return mul({inv(num(2)), add({power(constant("e"), e->args[0]), mul({num(isFn(e, "sinh") ? -1 : 1), power(constant("e"), neg(e->args[0]))})})});
            return nullptr;
        });
        if (hasWave(g)) if (const E l = m.attempt(G::TrigLinear, {g}); l && Machine::readable(l) && m.verified(g, tidy(l), true)) g = tidy(l);
        if (const E x = m.attempt(G::Expand, {g}); x && Machine::readable(x) && m.verified(g, tidy(x), true)) g = tidy(x);
        for (const E& term : addends(tidy(g))) {
            Term r{num(1), num(0), num(0), num(0), '1'};
            std::vector<E> c;
            E second;                                      // sin(bt+q): l'altra parte
            for (const E& u : factors(term)) {
                E slope, at0;
                std::int64_t n, d;
                if (!containsVar(u, t)) { c.push_back(u); continue; }
                if (u->op == Op::Var) { r.p = tidy(add({r.p, num(1)})); continue; }
                if (isFn(u, "sqrt") && u->args[0]->op == Op::Var) { r.p = tidy(add({r.p, inv(num(2))})); continue; }
                if (u->op == Op::Pow && u->args[0]->op == Op::Var && rational(u->args[1], n, d) && d <= 2) { r.p = tidy(add({r.p, u->args[1]})); continue; }
                if (u->op == Op::Pow && isFn(u->args[0], "sqrt") && u->args[0]->args[0]->op == Op::Var && rational(u->args[1], n, d) && d == 1) { r.p = tidy(add({r.p, mul({u->args[1], inv(num(2))})})); continue; }
                if (u->op == Op::Pow && !containsVar(u->args[0], t) && linearIn(u->args[1], t, slope, at0)) {
                    const bool e = isConst(u->args[0], "e");
                    if (!e && m.sign(u->args[0]) != Sign::Positive) return false;
                    r.a = tidy(add({r.a, e ? slope : mul({slope, fn("ln", {u->args[0]})})}));
                    if (!isNum(at0, 0)) c.push_back(power(u->args[0], at0));
                    continue;
                }
                if ((isFn(u, "sin") || isFn(u, "cos")) && r.wave == '1' && linearIn(u->args[0], t, slope, at0)) {
                    r.wave = u->text[0]; r.b = slope;
                    if (!isNum(at0, 0)) second = at0;
                    continue;
                }
                return false;
            }
            r.c = c.empty() ? num(1) : tidy(mul(c));
            if (second) {                                  // sin(bt+q) = sin bt cos q + cos bt sin q
                Term o = r;
                o.wave = r.wave == 's' ? 'c' : 's';
                o.c = m.simplest(mul({r.c, fn("sin", {second}), num(r.wave == 's' ? 1 : -1)}));
                r.c = m.simplest(mul({r.c, fn("cos", {second})}));
                if (!isNum(o.c, 0)) out.push_back(o);
            }
            if (!isNum(r.c, 0)) out.push_back(r);
        }
        return true;
    }
    // La trasformata di un termine, senza il fattore c; nullptr se non esiste o non c'e' nella tabella.
    E unit(const Term& q, const std::string& s, std::string& rule) {
        const E S = var(s), z = isNum(q.a, 0) ? S : tidy(sub(S, q.a));
        std::int64_t n, d;
        if (!rational(q.p, n, d)) return nullptr;
        const std::string shift = isNum(q.a, 0) ? "" : "; e^(at) sposta s in s-a";
        if (q.wave == '1') {
            if (d == 2 && n > -2) { rule = "t^p diventa \xCE\x93(p+1)/s^(p+1)" + shift; return mul({gammaHalf(n + 2), power(z, tidy(neg(add({q.p, num(1)}))))}); }
            if (d != 1 || n < 0 || n > 12) return nullptr;
            rule = (n == 0 ? "1 diventa 1/s" : "t^n diventa n!/s^(n+1)") + shift;
            long long f = 1;
            for (std::int64_t k = 2; k <= n; ++k) f *= k;
            return mul({num(f), power(z, num(-(n + 1)))});
        }
        if (d != 1 || n < 0 || n > 6) return nullptr;
        rule = (q.wave == 's' ? "sin(bt) diventa b/(s\xC2\xB2+b\xC2\xB2)" : "cos(bt) diventa s/(s\xC2\xB2+b\xC2\xB2)") + shift + (n ? n == 1 ? "; t\xC2\xB7""f diventa -F\xE2\x80\xB2" : "; t^n\xC2\xB7""f diventa (-1)^n per la derivata n-esima di F" : "");
        E F = mul({q.wave == 's' ? q.b : z, inv(add({power(z, num(2)), power(q.b, num(2))}))});
        for (std::int64_t k = 0; k < n; ++k) F = m.simplest(neg(m.derivative(F, s, 1)));
        return F;
    }
    void rate(const E& a) { for (const E& r : rates) if (same(r, a)) return; rates.push_back(a); }
    // La forma da mostrare: la piu' corta tra somma, frazione unica e scomposta sui razionali.
    E neat(const E& F) {
        E out = tidy(F);
        for (const E& c : {m.simplest(F), m.attempt(G::Factor, {F})}) if (c && Machine::readable(c) && weight(tidy(c)) < weight(out) && m.verified(F, tidy(c), true)) out = tidy(c);
        if (contains(out, Op::Pow, nullptr)) if (const E c = m.attempt(G::Normal, {F}); c && Machine::readable(c) && out->op == Op::Add && tidy(c)->op == Op::Mul && weight(tidy(c)) <= weight(out) + 4 && m.verified(F, tidy(c), true)) out = tidy(c);
        return out;
    }
    // Tutta f su [0,∞) con la tabella; nullptr se un termine non c'e'.
    E table(const E& f, const std::string& t, const std::string& s, bool tell) {
        std::vector<Term> terms;
        if (!split(f, t, terms)) return nullptr;
        std::vector<E> sum;
        const auto kept = rates;
        for (const Term& q : terms) {
            std::string rule;
            const E u = unit(q, s, rule);
            if (!u) {
                rates = kept;
                if (std::int64_t n, d; terms.size() == 1 && q.wave != 's' && rational(q.p, n, d) && n <= -d) throw Message{"La trasformata non esiste: l'integrale diverge in " + t + "=0", ""};
                return nullptr;
            }
            const E F = tidy(mul({q.c, u}));
            rate(q.a);
            sum.push_back(F);
            if (tell) {
                std::vector<E> shown{q.c};
                if (!isNum(q.p, 0)) shown.push_back(power(var(t), q.p));
                if (!isNum(q.a, 0)) shown.push_back(power(constant("e"), tidy(mul({q.a, var(t)}))));
                if (q.wave != '1') shown.push_back(fn(q.wave == 's' ? "sin" : "cos", {tidy(mul({q.b, var(t)}))}));
                m.told("Tabella: " + rule, rel("=", fn("laplace", {tidy(mul(shown)), var(t), var(s)}), F));
            }
        }
        return sum.empty() ? num(0) : add(sum);
    }
};
// ∫ su [c, +∞) di g·e^(−rate·t), rate>0: panelli sempre piu' larghi.
bool tailIntegral(const E& g, const std::string& t, double from, double length, const Env& env, double& out) {
    out = 0;
    double last = from;
    for (double u : {0.02, 0.06, 0.14, 0.28, 0.5, 1.0}) {
        const Quadrature q = integrateNumeric(g, t, last, from + length * u, env);
        if (!q.converged) return false;
        out += q.value;
        last = from + length * u;
    }
    return true;
}
// Valori di prova per le lettere: positivi, tranne l'ultimo giro.
void sample(const std::vector<std::string>& letters, int k, Env& env) { int i = 0; for (const auto& n : letters) env.set(n, (k == 0 ? 0.7 : 1.3) + 0.37 * i++); }
std::vector<std::string> lettersOf(const E& e, std::initializer_list<std::string> except) {
    std::vector<std::string> v;
    collectVars(e, v);
    for (const auto& x : except) v.erase(std::remove(v.begin(), v.end(), x), v.end());
    return v;
}
} // namespace

// ---------------------------------------------------------------- tratti
// f tra a e b (anche infinito) senza valori assoluti, segni e tratti: una formula per ogni intervallo.
std::vector<Segment> Machine::segments(const E& f, const std::string& x, const E& a, const E& b, const char* what) {
    const auto number_ = [&](const E& e) { return isConst(e, "inf") ? HUGE_VAL : isMinusInf(e) ? -HUGE_VAL : constantValue(e, env).value_or(std::nan("")); };
    const double lo = number_(a), hi = number_(b);
    std::vector<Root> cuts;
    const auto put = [&](const Root& s) { if (s.approximate) throw Refusal{std::string(what) + ": confini non esatti"}; if (s.at > lo + 1e-9 && s.at < hi - 1e-9 && std::none_of(cuts.begin(), cuts.end(), [&](const Root& o) { return std::abs(o.at - s.at) < 1e-9; })) cuts.push_back(s); };
    const std::function<void(const E&)> walk = [&](const E& e) {
        const auto roots = [&](const E& u) {
            if (!containsVar(u, x)) return;
            const auto saved = notes;
            const Roots r = solve(u, num(0), x);
            notes = saved;
            if (r.numeric) throw Refusal{std::string(what) + ": confini non esatti"};
            for (const Root& q : r.list) {
                if (!q.family) { std::vector<std::string> v; collectVars(q.value, v); if (!v.empty()) throw Refusal{std::string(what) + ": un confine dipende da " + v[0]}; put(q); continue; }
                if (!std::isfinite(lo) || !std::isfinite(hi)) throw Refusal{std::string(what) + ": infiniti tratti"};
                std::vector<std::string> k;
                collectVars(q.value, k);
                for (int i = -20; i <= 20; ++i) { Root s; s.value = simplest(substitute(q.value, k[0], num(i))); s.at = constantValue(s.value, env).value_or(1e9); put(s); }
            }
        };
        if (isFn(e, "abs") || isFn(e, "sign")) roots(e->args[0]);
        if (isFn(e, "piecewise")) for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) { const std::function<void(const E&)> each = [&](const E& c) { if (c->op == Op::Rel) roots(sub(c->args[0], c->args[1])); else for (const E& q : c->args) each(q); }; each(e->args[i]); }
        for (const E& q : e->args) walk(q);
    };
    walk(f);
    std::sort(cuts.begin(), cuts.end(), [](const Root& p, const Root& q) { return p.at < q.at; });
    std::vector<std::pair<E, double>> ends{{a, lo}};
    for (const Root& c : cuts) ends.emplace_back(c.value, c.at);
    ends.emplace_back(b, hi);
    std::vector<Segment> out;
    for (std::size_t i = 0; i + 1 < ends.size(); ++i) {
        const double l = ends[i].second, h = ends[i + 1].second;
        Env e = env;
        e.set(x, std::isfinite(l) && std::isfinite(h) ? l + 0.4371 * (h - l) : std::isfinite(l) ? l + 0.77 : std::isfinite(h) ? h - 0.77 : 0.4371);
        const std::function<E(const E&)> here = [&](const E& q) -> E {
            if (q->args.empty()) return q;
            if (isFn(q, "piecewise")) {
                for (std::size_t k = 0; k + 1 < q->args.size(); k += 2) { const auto t = holds(q->args[k], e); if (!t) throw kUnverified; if (*t) return here(q->args[k + 1]); }
                if (q->args.size() % 2 == 0) throw Message{"La funzione non esiste in tutto l'intervallo", ""};
                return here(q->args.back());
            }
            if ((isFn(q, "abs") || isFn(q, "sign")) && containsVar(q, x)) {
                const Value v = evaluate(q->args[0], e);
                if (!v.ok()) throw kUnverified;
                if (isFn(q, "sign")) return num(v.real() > 0 ? 1 : -1);
                const E in = here(q->args[0]);
                return v.real() > 0 ? in : neg(in);
            }
            std::vector<E> v;
            for (const E& c : q->args) v.push_back(here(c));
            return std::make_shared<Expr>(q->op, q->text, std::move(v));
        };
        out.push_back({ends[i].first, ends[i + 1].first, l, h, cuts.empty() && !contains(f, Op::Fn, "abs") && !contains(f, Op::Fn, "sign") && !contains(f, Op::Fn, "piecewise") ? f : [&] { const E g = tidy(here(f)); return light(g) ? simplest(g) : g; }()});
    }
    return out;
}

// ---------------------------------------------------------------- Laplace
// L{f} su [0,∞), con la tabella; per tratti con il teorema di traslazione. Lancia se non c'e'.
E Machine::laplaceOf(const E& f, const std::string& t, const std::string& s, std::vector<E>& rates, bool tell) {
    Transform w(*this);
    if (hasWave(f) && env.angle != AngleUnit::Radian) throw Refusal{"Trasformate: serve Angle Rad"};
    const auto parts = segments(f, t, num(0), constant("inf"), "Trasformata");
    E F;
    if (parts.size() == 1) F = w.table(parts[0].g, t, s, tell);
    else {
        std::vector<E> sum;
        for (const Segment& p : parts) {
            if (isNum(p.g, 0)) continue;
            const auto from = [&](const E& c, bool last) -> E {
                const E moved = isNum(c, 0) ? p.g : simplest(substitute(p.g, t, add({var(t), c})));
                Transform own(*this);
                const E G_ = own.table(moved, t, s, false);
                if (!G_) throw Refusal{kNoLaplace};
                if (last) for (const E& r : own.rates) w.rate(r);
                return tidy(mul({power(constant("e"), tidy(neg(mul({c, var(s)})))), G_}));
            };
            const bool endless = !std::isfinite(p.hi);
            E part = from(p.from, endless);
            if (!endless) part = sub(part, from(p.to, false));
            sum.push_back(part);
            if (tell) told("Tratto da " + human(p.from) + (endless ? " in poi" : " a " + human(p.to)) + ": f(t)=" + human(p.g), part, "traslazione: f(t-c) da c in poi diventa e^(-cs)\xC2\xB7" "F(s)");
        }
        F = sum.empty() ? num(0) : add(sum);
    }
    if (!F) {                                               // quello che la tabella non ha: Giac
        const E raw = parts.size() == 1 ? attempt(G::Laplace, {f, var(t), var(s)}) : nullptr;
        if (!raw || !elementary(raw) || contains(raw, Op::Fn, "laplace") || contains(raw, Op::Const, "undef") || contains(raw, Op::Const, "i")) throw Refusal{kNoLaplace};
        for (const auto& n : lettersOf(raw, {s})) if (!containsVar(f, n)) throw Refusal{kNoLaplace};      // la costante di Eulero
        F = raw;
        w.rate(num(0));
        if (tell) told("Per definizione", rel("=", fn("int", {tidy(mul({f, power(constant("e"), neg(mul({var(s), var(t)})))})), var(t), num(0), constant("inf")}), F));
    }
    const E out = w.neat(F);
    // ---- controllo: l'integrale della definizione
    const auto letters = lettersOf(f, {t});
    int good = 0;
    for (int k = 0; k < (letters.empty() ? 1 : 2); ++k) {
        Env e = env;
        sample(letters, k, e);
        double top = 0;
        for (const E& r : w.rates) { const Value v = evaluate(r, e); if (!v.ok()) throw kUnverified; top = std::max(top, v.real()); }
        for (double above : {0.8, 1.7, 3.1}) {
            const double at = top + above;
            e.set(s, at);
            const Value v = evaluate(out, e);
            double sum = 0;
            for (const Segment& p : parts) {
                const E g = tidy(mul({p.g, power(constant("e"), neg(mul({var(s), var(t)})))}));
                double piece;
                if (std::isfinite(p.hi)) { const Quadrature q = integrateNumeric(g, t, p.lo, p.hi, e); if (!q.converged) throw kUnverified; piece = q.value; }
                else if (!tailIntegral(g, t, p.lo, 60 / above, e, piece)) throw kUnverified;
                sum += piece;
            }
            if (!v.ok() || std::abs(v.real() - sum) > 1e-7 * std::max(1.0, std::abs(sum))) throw kUnverified;
            ++good;
        }
    }
    if (good < 3) throw kUnverified;
    rates = w.rates;
    return out;
}
E Machine::laplace(const E& f, const std::string& t, const std::string& s) {
    told("Trasformata di Laplace: integrale da 0 a \xE2\x88\x9E di f(" + t + ")e^(-" + s + t + ")", f);
    std::vector<E> rates;
    const E F = laplaceOf(f, t, s, rates, true);
    // s maggiore della piu' grande
    std::vector<E> open;
    E top;
    for (const E& r : rates) if (!constantValue(r, env)) open.push_back(r); else if (!top || sign(sub(r, top)) == Sign::Positive) top = r;
    std::string where;
    if (top && std::isfinite(segments(f, t, num(0), constant("inf"), "Trasformata").back().hi) == false) where = "per " + s + ">" + human(top);
    for (const E& r : open) where += (where.empty() ? "per " : " e ") + s + ">" + human(r);
    if (!where.empty()) note(where);
    toldLast("Trasformata di Laplace", F, where);
    return F;
}

// L⁻¹ di una frazione propria in s; i termini vanno in trail.
E Machine::inverseRational(const E& R, const std::string& s, const std::string& t, bool tell) {
    const Refusal none{"Trasformata inversa non disponibile per questa funzione"};
    Transform w(*this);
    const E T = var(t);
    E parts = attempt(G::PartFrac, {R, var(s)});
    if (!parts || !readable(parts) || !verified(R, tidy(parts), true)) parts = R;
    parts = tidy(parts);
    if (tell && parts->op == Op::Add && !same(parts, tidy(R))) told("Fratti semplici", parts);
    std::vector<E> sum;
    for (const E& term : addends(parts)) {
        std::vector<E> c, top;
        E base;                                            // il denominatore: base^n
        std::int64_t n = 0, d = 1;
        for (const E& u : factors(term)) {
            if (!containsVar(u, s)) c.push_back(u);
            else if (u->op == Op::Pow && rational(u->args[1], n, d) && n < 0 && !base) base = u->args[0];
            else if (isPolynomial(u, s)) top.push_back(u);
            else throw none;
        }
        if (!base) throw none;
        n = -n;
        const E factor = c.empty() ? num(1) : tidy(mul(c)), above = top.empty() ? num(1) : tidy(mul(top));
        if (isFn(base, "sqrt") && d == 1) { base = base->args[0]; d = 2; if (n % 2 == 0) { n /= 2; d = 1; } }
        E out, slope, at0;
        std::string rule;
        if (w.linearIn(base, s, slope, at0) && !containsVar(above, s)) {      // c/(ps+q)^r
            const E a = simplest(neg(mul({at0, inv(slope)}))), e = power(constant("e"), tidy(mul({a, T})));
            if (d == 1) {
                if (n > 12) throw none;
                long long f = 1;
                for (std::int64_t i = 2; i < n; ++i) f *= i;
                out = mul({factor, above, power(slope, num(-n)), power(T, num(n - 1)), inv(num(f)), e});
                rule = n == 1 ? "1/(s-a) viene da e^(at)" : "n!/(s-a)^(n+1) viene da t^n\xC2\xB7" "e^(at)";
            } else if (d == 2) {
                out = mul({factor, above, power(slope, tidy(neg(mul({num(n), inv(num(2))})))), power(T, tidy(sub(mul({num(n), inv(num(2))}), num(1)))), inv(gammaHalf(n)), e});
                rule = "\xCE\x93(p+1)/s^(p+1) viene da t^p";
            } else throw none;
        } else if (d == 1 && n == 1 && isPolynomial(base, s) && zero(derivative(base, s, 3)) && isPolynomial(above, s) && zero(derivative(above, s, 2))) {
            const E a = simplest(mul({derivative(base, s, 2), inv(num(2))})), b = simplest(substitute(derivative(base, s, 1), s, num(0))), q = simplest(substitute(base, s, num(0)));
            const E A = simplest(derivative(above, s, 1)), B = simplest(substitute(above, s, num(0)));
            const E h = simplest(mul({b, inv(mul({num(2), a}))})), square = simplest(sub(mul({q, inv(a)}), power(h, num(2))));
            const Sign sq = sign(square);
            E beta = simplest(bare(simplest(fn("sqrt", {square}))));
            const bool perfect = !contains(beta, Op::Fn, "sqrt");
            if (sq != Sign::Positive && sq != Sign::Negative && !perfect) throw Refusal{"Trasformata inversa: dipende dal segno di " + human(square)};
            const E e = power(constant("e"), tidy(neg(mul({h, T}))));
            if (sq == Sign::Negative) {                    // due radici reali irrazionali
                const E r = simplest(fn("sqrt", {neg(square)}));
                out = mul({factor, power(constant("e"), tidy(neg(mul({h, T})))), add({mul({simplest(mul({A, inv(a)})), fn("cosh", {tidy(mul({r, T}))})}), mul({simplest(mul({sub(B, mul({A, h})), inv(mul({a, r}))})), fn("sinh", {tidy(mul({r, T}))})})})});
                rule = "due radici reali: s/(s\xC2\xB2-b\xC2\xB2) viene da cosh(bt), b/(s\xC2\xB2-b\xC2\xB2) da sinh(bt)";
            } else {
                if (!constantValue(beta, env)) note("con " + human(rel(NotEqual, beta, num(0))));
                out = mul({factor, e, add({mul({simplest(mul({A, inv(a)})), fn("cos", {tidy(mul({beta, T}))})}), mul({simplest(mul({sub(B, mul({A, h})), inv(mul({a, beta}))})), fn("sin", {tidy(mul({beta, T}))})})})});
                rule = isNum(h, 0) ? "s/(s\xC2\xB2+b\xC2\xB2) viene da cos(bt), b/(s\xC2\xB2+b\xC2\xB2) da sin(bt)" : "si completa il quadrato; s-a al posto di s viene da e^(at)";
            }
        } else {
            const E raw = attempt(G::InverseLaplace, {term, var(s), T});
            if (!raw || !readable(raw) || contains(raw, Op::Fn, "ilaplace") || contains(raw, Op::Fn, "Dirac") || contains(raw, Op::Const, "i") || containsVar(raw, s)) throw none;
            out = bare(tidy(raw));
            rule = "denominatore ripetuto: tabella";
        }
        for (const E& c2 : {simplest(out)}) if (readable(c2) && weight(c2) < weight(tidy(out)) && verified(out, c2)) out = c2;
        out = tidy(out);
        sum.push_back(out);
        if (tell) told("Tabella: " + rule, rel("=", fn("ilaplace", {term, var(s), T}), out));
    }
    const E whole = add(sum);
    // esponenziali diversi: la somma si legge meglio del prodotto
    std::vector<E> kinds;
    for (const E& u : addends(tidy(whole))) { E e = num(0); for (const E& v : factors(u)) if (v->op == Op::Pow && isConst(v->args[0], "e")) e = v->args[1]; if (std::none_of(kinds.begin(), kinds.end(), [&](const E& o) { return same(o, e); })) kinds.push_back(e); }
    if (kinds.size() > 1) return tidy(whole);
    const E short_ = light(tidy(whole)) ? simplest(whole) : tidy(whole);
    return readable(short_) && weight(short_) < weight(tidy(whole)) ? short_ : tidy(whole);
}
// f da F: la parte senza esponenziali e quelle con e^(−cs), che partono da t=c.
E Machine::inverseLaplaceOf(const E& F0, const std::string& s, const std::string& t, bool tell) {
    const Refusal none{"Trasformata inversa non disponibile per questa funzione"};
    Transform w(*this);
    E F = tidy(F0);
    const auto advanced = [&](const E& f) { bool yes = false; const std::function<void(const E&)> look = [&](const E& e) { if (e->op == Op::Pow && isConst(e->args[0], "e") && containsVar(e->args[1], s)) { Env one = env; for (const auto& n : lettersOf(e->args[1], {s})) one.set(n, 1); one.set(s, 50); const Value v = evaluate(e->args[1], one); yes = yes || (v.ok() && v.real() > 0); } for (const E& c : e->args) look(c); }; look(f); return yes; };
    // e^s·e^(−2s) raccolti in una frazione: sviluppata, restano solo i ritardi
    if (advanced(F)) if (const E x = attempt(G::Expand, {F}); x && readable(x) && !advanced(tidy(x)) && verified(F, tidy(x), true)) F = tidy(x);
    struct Delay { E c; double at; E R; };
    std::vector<Delay> delays;
    std::vector<E> exponentials;
    const std::function<void(const E&)> walk = [&](const E& e) {
        if (e->op == Op::Pow && !containsVar(e->args[0], s) && containsVar(e->args[1], s)) { if (std::none_of(exponentials.begin(), exponentials.end(), [&](const E& o) { return same(o, e); })) exponentials.push_back(e); return; }
        for (const E& c : e->args) walk(c);
    };
    walk(F);
    const auto with = [&](const E* one) { return simplest(replaceAll(F, [&](const E& e) -> E { for (const E& x : exponentials) if (same(x, e)) return num(one && same(*one, e) ? 1 : 0); return nullptr; })); };
    const E R0 = exponentials.empty() ? F : with(nullptr);
    std::vector<E> again{R0};
    for (const E& x : exponentials) {
        E slope, at0;
        if (!isConst(x->args[0], "e") || !w.linearIn(x->args[1], s, slope, at0)) throw none;
        const E c = simplest(neg(slope)), R = simplest(mul({sub(with(&x), R0), power(constant("e"), at0)}));
        const auto at = constantValue(c, env);
        if (!at) throw Refusal{"Trasformata inversa: il ritardo dipende da una lettera"};
        if (*at < 0) throw Message{"Non \xC3\xA8 la trasformata di una funzione: contiene e^(" + human(tidy(x->args[1])) + ")", ""};
        delays.push_back({c, *at, R});
        again.push_back(mul({power(constant("e"), tidy(neg(mul({c, var(s)})))), R}));
    }
    if (!exponentials.empty() && !verified(F, add(again), true)) throw none;
    std::sort(delays.begin(), delays.end(), [](const Delay& a, const Delay& b) { return a.at < b.at; });
    const auto proper = [&](const E& R) {
        const E top = tail(R, s);
        if (!top) throw none;
        if (!isNum(top, 0)) throw Message{"Non \xC3\xA8 la trasformata di una funzione: non tende a 0 per " + s + "\xE2\x86\x92\xE2\x88\x9E (servirebbe una delta di Dirac)", ""};
    };
    E now = num(0);
    if (!isNum(R0, 0)) { proper(R0); now = inverseRational(R0, s, t, tell); }
    if (delays.empty()) return now;
    std::vector<E> pieces;
    for (const Delay& d : delays) {
        if (isNum(d.R, 0)) continue;
        proper(d.R);
        const E g = inverseRational(d.R, s, t, tell), moved = tidy(substitute(g, t, tidy(sub(var(t), d.c)))), nicer = light(moved) ? simplest(moved) : moved;
        const E late = readable(nicer) && weight(nicer) < weight(moved) ? nicer : moved;
        if (tell) told("e^(-cs) ritarda di c=" + human(d.c) + ": la parte comincia da l\xC3\xAC", late);
        pieces.push_back(rel("<", var(t), d.c));
        pieces.push_back(now);
        const E sum = tidy(add({now, late})), shorter = light(sum) ? simplest(sum) : sum;
        now = readable(shorter) && weight(shorter) < weight(sum) ? shorter : sum;
    }
    pieces.push_back(now);
    return pieces.size() == 1 ? now : fn("piecewise", pieces);
}
E Machine::inverseLaplace(const E& F, const std::string& s, const std::string& t) {
    told("Trasformata inversa di", F);
    const E f = inverseLaplaceOf(F, s, t, true);
    // ---- controllo: la trasformata di f, con i numeri, e' F (la trasformata individua f)
    const auto parts = segments(f, t, num(0), constant("inf"), "Trasformata");
    const auto letters = lettersOf(F, {s});
    for (int k = 0; k < (letters.empty() ? 1 : 2); ++k) {
        Env e = env;
        sample(letters, k, e);
        double growth = 0;
        for (double x : {19.3, 24.1, 31.7}) { e.set(t, x); const Value v = evaluate(parts.back().g, e); if (v.ok() && v.real() != 0) growth = std::max(growth, std::log(std::abs(v.real())) / x); }
        for (double above : {0.9, 1.8, 3.2}) {
            const double at = growth + above;
            e.set(s, at);
            const Value want = evaluate(F, e);
            double sum = 0;
            for (const Segment& p : parts) {
                const E g = tidy(mul({p.g, power(constant("e"), neg(mul({var(s), var(t)})))}));
                double piece;
                if (std::isfinite(p.hi)) { const Quadrature q = integrateNumeric(g, t, p.lo, p.hi, e); if (!q.converged) throw kUnverified; piece = q.value; }
                else if (!tailIntegral(g, t, p.lo, 60 / above, e, piece)) throw kUnverified;
                sum += piece;
            }
            if (!want.ok() || std::abs(want.real() - sum) > 1e-7 * std::max(1.0, std::abs(sum))) throw kUnverified;
        }
    }
    note("per " + t + ">0");
    toldLast("Trasformata inversa", f);
    return f;
}

// ---------------------------------------------------------------- equazioni con Laplace, condizioni in 0
E Machine::laplaceSolve(const E& equation, const std::string& x, const std::string& y, const std::vector<E>& initial) {
    const std::string y1 = y + "'", y2 = y + "''", s = x == "s" ? "p" : "s";
    if (equation->op != Op::Rel || equation->text != "=") throw Failure{"Argument ERROR: lapsolve vuole un'equazione con " + y1, equation->pos, equation->len};
    const int order = containsVar(equation, y2) ? 2 : containsVar(equation, y1) ? 1 : 0;
    if (!order) throw Failure{"Argument ERROR: nell'equazione manca " + y1, equation->pos, equation->len};
    if (initial.size() != static_cast<std::size_t>(order)) throw Failure{order == 1 ? "Argument ERROR: lapsolve(equazione,y(0))" : "Argument ERROR: lapsolve(equazione,y(0),y'(0))"};
    const E f = tidy(substitute(substitute(sub(equation->args[0], equation->args[1]), y2, var("w_2")), y1, var("w_1")));
    const auto coefficient = [&](const std::string& v) -> E {
        const E zero_ = substitute(f, v, num(0)), one = simplest(sub(substitute(f, v, num(1)), zero_));
        return verified(f, add({mul({one, var(v)}), zero_})) && !containsVar(one, x) && !containsVar(one, y) && !containsVar(one, "w_1") && !containsVar(one, "w_2") ? one : nullptr;
    };
    const E a = order == 2 ? coefficient("w_2") : num(0), b = coefficient("w_1"), c = coefficient(y);
    if (!a || !b || !c) throw Refusal{"Con Laplace: solo equazioni lineari a coefficienti costanti"};
    const E q = tidy(neg(substitute(substitute(substitute(f, "w_2", num(0)), "w_1", num(0)), y, num(0))));
    const E S = var(s), big = var("Y");
    trail.clear();
    told("Si parte da", equation, y + "(0)=" + human(initial[0]) + (order == 2 ? ", " + y + "\xE2\x80\xB2(0)=" + human(initial[1]) : ""));
    std::vector<E> rates;
    const E Q = isNum(q, 0) ? num(0) : laplaceOf(q, x, s, rates, true);
    // a(s²Y − s·y0 − y1) + b(sY − y0) + cY = Q
    const E P = simplest(add({mul({a, S, S}), mul({b, S}), c}));
    const E given = simplest(add({mul({a, S, initial[0]}), order == 2 ? mul({a, initial[1]}) : num(0), mul({b, initial[0]})}));
    told("Si trasforma tutto: y\xE2\x80\xB2 diventa sY-y(0)" + std::string(order == 2 ? ", y\xE2\x80\xB3 diventa s\xC2\xB2Y-s\xC2\xB7y(0)-y\xE2\x80\xB2(0)" : ""), rel("=", isNum(given, 0) ? mul({P, big}) : sub(mul({P, big}), given), Q));
    Transform w(*this);
    E Y = tidy(mul({add({Q, given}), inv(P)}));
    if (const E n = w.neat(Y); weight(n) < weight(Y) && !contains(Y, Op::Fn, "piecewise")) Y = n;
    told("Si ricava Y(" + s + ")", rel("=", big, Y));
    const E out = inverseLaplaceOf(Y, s, x, true);
    // ---- controllo: equazione, condizioni, e continuita' nei cambi di tratto
    const auto parts = segments(out, x, num(0), constant("inf"), "Trasformata");
    const auto letters = lettersOf(add({f, initial[0], initial.back()}), {x, y, "w_1", "w_2"});
    for (int k = 0; k < (letters.empty() ? 1 : 2); ++k) {
        Env e = env;
        sample(letters, k, e);
        const auto value = [&](const E& g, double at) { e.set(x, at); const Value v = evaluate(g, e); if (!v.ok()) throw kUnverified; return v.real(); };
        std::vector<E> d1, d2;
        const auto slope_ = [&](const E& g) { const E r = ask(G::Diff, {g, var(x)}); if (!r || !readable(r)) throw kUnverified; return tidy(r); };      // la prova e' l'equazione stessa
        for (const Segment& p : parts) { d1.push_back(slope_(p.g)); d2.push_back(order == 2 ? slope_(d1.back()) : num(0)); }
        const auto near_ = [](double u, double v) { return std::abs(u - v) <= 1e-8 * (1 + std::abs(u) + std::abs(v)); };
        if (!near_(value(parts[0].g, 0), value(initial[0], 0)) || (order == 2 && !near_(value(d1[0], 0), value(initial[1], 0)))) throw kUnverified;
        for (std::size_t i = 0; i < parts.size(); ++i) {
            const Segment& p = parts[i];
            const double span = std::isfinite(p.hi) ? p.hi - p.lo : 4;
            for (double u : {0.13, 0.41, 0.68, 0.92}) {
                const double at = p.lo + span * u;
                const double v0 = value(p.g, at), v1 = value(d1[i], at), v2 = value(d2[i], at);
                const double left = value(a, at) * v2 + value(b, at) * v1 + value(c, at) * v0, right = value(q, at);
                if (std::abs(left - right) > 1e-7 * (1 + std::abs(right) + std::abs(v0) + std::abs(v1) + std::abs(v2))) throw kUnverified;
            }
            if (i && (!near_(value(parts[i - 1].g, p.lo), value(p.g, p.lo)) || (order == 2 && !near_(value(d1[i - 1], p.lo), value(d1[i], p.lo))))) throw kUnverified;
        }
    }
    note("per " + x + "\xE2\x89\xA5" "0");
    const E solution = rel("=", var(y), out);
    toldLast("Soluzione", solution);
    return solution;
}

// ---------------------------------------------------------------- Fourier: F(ω) = ∫ f(x)·e^(−iωx) dx
E Machine::fourierTransform(const E& f, const std::string& x, const std::string& w) {
    if (hasWave(f) && env.angle != AngleUnit::Radian) throw Refusal{"Trasformate: serve Angle Rad"};
    const Refusal none{"Trasformata di Fourier non disponibile per questa funzione"};
    const Refusal wild{"La funzione non \xC3\xA8 integrabile su tutta la retta: la trasformata non \xC3\xA8 una funzione (servirebbe una delta di Dirac)"};
    told("F(" + w + ")=integrale su tutta la retta di f(" + x + ")e^(-i" + w + x + ")", f);
    Transform tool(*this);
    const E W = var(w), size_ = fn("abs", {W});
    std::vector<E> re, im, positive;                         // positive: lettere che devono essere >0
    E direct;                                                 // forma con i, se piu' corta
    bool slow = false;
    const auto needPositive = [&](const E& u) {              // u>0
        const Sign s = sign(u);
        if (s == Sign::Positive) return;
        if (s != Sign::Unknown) throw wild;
        if (std::none_of(positive.begin(), positive.end(), [&](const E& o) { return same(o, u); })) positive.push_back(u);
    };
    const auto turn = [&](const E& real, const E& imaginary, const E& phase) {        // (real + i·imaginary)·e^(i·phase·ω)
        const E c = isNum(phase, 0) ? num(1) : fn("cos", {tidy(mul({phase, W}))}), s_ = isNum(phase, 0) ? num(0) : fn("sin", {tidy(mul({phase, W}))});
        re.push_back(sub(mul({real, c}), mul({imaginary, s_})));
        im.push_back(add({mul({real, s_}), mul({imaginary, c})}));
    };
    // ---- frazioni con denominatore senza radici reali
    const auto rationalPart = [&]() -> bool {
        E p = attempt(G::PartFrac, {f, var(x)});
        if (!p || !readable(p) || !verified(f, tidy(p), true)) p = f;
        struct Piece { E A, B, h, q; std::int64_t n; E shown; };
        std::vector<Piece> pieces;
        for (const E& term : addends(tidy(p))) {
            std::vector<E> top;
            E base;
            std::int64_t n = 0, d = 1;
            for (const E& u : factors(term)) {
                if (!containsVar(u, x) || isPolynomial(u, x)) top.push_back(u);
                else if (u->op == Op::Pow && rational(u->args[1], n, d) && d == 1 && n < 0 && !base) base = u->args[0];
                else return false;
            }
            const E above = top.empty() ? num(1) : tidy(mul(top));
            if (!base) { if (containsVar(above, x) || !isNum(above, 0)) throw wild; continue; }
            if (!isPolynomial(base, x)) return false;
            if (!zero(derivative(base, x, 3))) throw none;
            const E a = simplest(mul({derivative(base, x, 2), inv(num(2))}));
            if (isNum(a, 0)) throw wild;                     // un polo reale
            if (!zero(derivative(above, x, 2)) || n < -2) throw none;
            const E b = simplest(substitute(derivative(base, x, 1), x, num(0))), c = simplest(substitute(base, x, num(0)));
            const E h = simplest(mul({b, inv(mul({num(2), a}))})), square = simplest(sub(mul({c, inv(a)}), power(h, num(2))));
            const Sign s = sign(square);
            if (s == Sign::Negative || s == Sign::Zero) throw wild;
            const E q = simplest(bare(simplest(fn("sqrt", {square}))));
            if (s == Sign::Unknown) { if (contains(q, Op::Fn, "sqrt")) needPositive(square); else needPositive(q); }
            const E A = simplest(derivative(above, x, 1)), k = power(a, num(n));
            pieces.push_back({simplest(mul({A, k})), simplest(mul({sub(substitute(above, x, num(0)), mul({A, h})), k})), h, q, -n, term});
        }
        if (pieces.empty()) return false;
        for (const Piece& p2 : pieces) {
            const E fall = power(constant("e"), tidy(neg(mul({p2.q, size_})))), pi = constant("pi");
            E real, imaginary;
            if (p2.n == 1) { real = mul({p2.B, pi, inv(p2.q), fall}); imaginary = neg(mul({p2.A, pi, fn("sign", {W}), fall})); }
            else { real = mul({p2.B, pi, add({num(1), mul({p2.q, size_})}), fall, inv(mul({num(2), power(p2.q, num(3))}))}); imaginary = neg(mul({p2.A, pi, W, fall, inv(mul({num(2), p2.q}))})); }
            turn(real, imaginary, p2.h);
            const E value = tidy(add({real, mul({I(), imaginary})}));
            told(p2.n == 1 ? "Tabella: 1/(x\xC2\xB2+q\xC2\xB2) diventa (\xCF\x80/q)e^(-q|" + w + "|)" + (isNum(p2.A, 0) ? "" : ", x/(x\xC2\xB2+q\xC2\xB2) diventa -i\xCF\x80\xC2\xB7segno(" + w + ")e^(-q|" + w + "|)") : "Tabella: 1/(x\xC2\xB2+q\xC2\xB2)\xC2\xB2 diventa \xCF\x80(1+q|" + w + "|)e^(-q|" + w + "|)/(2q\xC2\xB3)",
                 rel("=", fn("ftransf", {p2.shown, var(x), W}), value), isNum(p2.h, 0) ? "" : "centro spostato: fattore e^(i" + w + "\xC2\xB7" + human(p2.h) + ")");
            if (p2.n == 1 && !isNum(p2.A, 0)) note("integrale improprio, " + w + "\xE2\x89\xA0" "0");
        }
        slow = true;
        return true;
    };
    // ---- polinomio per gaussiana
    const auto gaussian = [&]() -> bool {
        const E g = attempt(G::Expand, {f});
        const E sum = g && readable(g) && verified(f, tidy(g), true) ? tidy(g) : tidy(f);
        struct Piece { E c, a, b, shown; std::int64_t n; };
        std::vector<Piece> pieces;
        for (const E& term : addends(sum)) {
            std::vector<E> c;
            Piece p{nullptr, nullptr, nullptr, term, 0};
            for (const E& u : factors(term)) {
                std::int64_t n, d;
                if (!containsVar(u, x)) c.push_back(u);
                else if (u->op == Op::Var) ++p.n;
                else if (u->op == Op::Pow && u->args[0]->op == Op::Var && rational(u->args[1], n, d) && d == 1 && n > 0) p.n += n;
                else if (u->op == Op::Pow && isConst(u->args[0], "e") && isPolynomial(u->args[1], x) && zero(derivative(u->args[1], x, 3)) && !p.a) {
                    p.a = simplest(neg(mul({derivative(u->args[1], x, 2), inv(num(2))})));
                    p.b = simplest(substitute(derivative(u->args[1], x, 1), x, num(0)));
                    c.push_back(power(constant("e"), simplest(substitute(u->args[1], x, num(0)))));
                } else return false;
            }
            if (!p.a || isNum(p.a, 0) || p.n > 6) return false;
            p.c = c.empty() ? num(1) : tidy(mul(c));
            pieces.push_back(p);
        }
        for (const Piece& p : pieces) {
            needPositive(p.a);
            const E k = inv(mul({num(4), p.a})), height = mul({p.c, fn("sqrt", {mul({constant("pi"), inv(p.a)})}), power(constant("e"), tidy(mul({sub(power(p.b, num(2)), power(W, num(2))), k})))});
            const E phase = simplest(mul({neg(p.b), num(2), k}));
            E real = isNum(phase, 0) ? height : mul({height, fn("cos", {tidy(mul({phase, W}))})}), imaginary = isNum(phase, 0) ? num(0) : mul({height, fn("sin", {tidy(mul({phase, W}))})});
            for (std::int64_t i = 0; i < p.n; ++i) {          // x·f diventa i·F′
                const E r = simplest(neg(derivative(imaginary, w, 1))), j = simplest(derivative(real, w, 1));
                real = r; imaginary = j;
            }
            re.push_back(real); im.push_back(imaginary);
            told(std::string("Tabella: e^(-ax\xC2\xB2) diventa \xE2\x88\x9A(\xCF\x80/a)e^(-") + w + "\xC2\xB2/(4a))" + (p.n ? "; x\xC2\xB7""f diventa i\xC2\xB7" "F\xE2\x80\xB2" : ""), rel("=", fn("ftransf", {p.shown, var(x), W}), tidy(add({real, mul({I(), imaginary})}))));
        }
        return true;
    };
    double jump = 0;                                         // dove la trasformata salta
    // ---- sin(ax)/x
    const auto sinc = [&]() -> bool {
        const E a0 = simplest(mul({f, var(x)}));
        std::vector<E> c;
        E a;
        for (const E& u : factors(a0)) { E at0; if (!containsVar(u, x)) c.push_back(u); else if (isFn(u, "sin") && !a && tool.linearIn(u->args[0], x, a, at0) && isNum(at0, 0)) {} else return false; }
        if (!a) return false;
        needPositive(a);
        if (!positive.empty()) throw none;
        const E k = c.empty() ? num(1) : tidy(mul(c));
        re.push_back(fn("piecewise", {rel("<", size_, a), tidy(mul({k, constant("pi")})), num(0)}));
        im.push_back(num(0));
        told("Tabella: sin(ax)/x diventa \xCF\x80 per |" + w + "|<a, 0 fuori", re.back());
        note("per |" + w + "|=" + human(a) + " vale " + human(tidy(mul({k, constant("pi"), inv(num(2))}))));
        slow = true;
        jump = constantValue(a, env).value_or(0);
        return true;
    };
    // ---- tratti con esponenziali: due trasformate di Laplace, in s=iω e s=−iω
    double decay = 0;
    std::vector<E> falls;
    const auto halves = [&]() -> bool {
        E sum = num(0);
        std::vector<E> total;
        for (int side : {1, -1}) {
            const E g = side > 0 ? f : simplest(substitute(f, x, neg(var(x))));
            const auto parts = segments(side > 0 ? f : substitute(f, x, neg(var(x))), x, num(0), constant("inf"), "Trasformata di Fourier");
            const Segment& last = parts.back();
            if (!isNum(last.g, 0)) {
                std::vector<Term> t;
                if (!tool.split(last.g, x, t)) return false;
                for (const Term& q : t) { needPositive(simplest(neg(q.a))); falls.push_back(q.a); }
            }
            std::vector<E> rates;
            const auto keep = trail;
            const auto saved = notes;
            const E L = laplaceOf(g, x, "s", rates, false);
            trail = keep;
            notes = saved;
            if (isNum(L, 0)) { total.push_back(num(0)); continue; }
            const E at = replaceAll(L, [&](const E& e) -> E {      // (iω)^n senza i sotto la potenza
                if (e->op == Op::Var && e->text == "s") return mul({num(side), I(), W});
                std::int64_t n, d;
                if (e->op != Op::Pow || e->args[0]->op != Op::Var || e->args[0]->text != "s" || !rational(e->args[1], n, d) || d != 1) return nullptr;
                const int r = static_cast<int>(((n * side) % 4 + 4) % 4);
                return mul({r % 2 ? mul({num(r == 1 ? 1 : -1), I()}) : num(r == 0 ? 1 : -1), power(W, num(n))});
            });
            told(side > 0 ? "Parte per x>0: trasformata di Laplace in s=i" + w : "Parte per x<0: trasformata di Laplace di f(-x) in s=-i" + w, rel("=", var("F"), L), "f si annulla abbastanza in fretta: il valore \xC3\xA8 ammesso");
            total.push_back(at);
        }
        sum = add(total);
        const E r = ask(G::Real, {sum}), j = ask(G::Imaginary, {sum});
        if (!r || !j || !readable(r) || !readable(j) || contains(r, Op::Const, "i") || contains(j, Op::Const, "i")) return false;
        re.push_back(r); im.push_back(j);
        const E d = attempt(G::Simplify, {sum});
        if (d && readable(d)) direct = tidy(d);
        if (!direct || weight(tidy(sum)) <= weight(direct) + 2) direct = tidy(sum);
        return true;
    };
    if (!rationalPart() && !gaussian() && !sinc()) {
        bool done = false;
        try { done = halves(); } catch (const Refusal& e) { if (e.text != kNoLaplace) throw; }
        if (!done) throw none;
    }
    const auto tidyUp = [&](const std::vector<E>& v) { return tool.neat(simplest(add(v))); };
    const E A = tidyUp(re), B = tidyUp(im);
    // ---- controllo: l'integrale della definizione per piu' ω. Le code lente si smorzano con e^(−(εx)²)
    // per due ε, e si estrapola.
    const auto letters = lettersOf(f, {x});
    std::vector<Segment> parts;
    try { parts = segments(f, x, neg(constant("inf")), constant("inf"), "Trasformata di Fourier"); } catch (const Refusal&) { throw none; }
    for (int k = 0; k < (letters.empty() ? 1 : 2); ++k) {
        Env e = env;
        sample(letters, k, e);
        decay = 0;
        for (const E& r : falls) { const Value v = evaluate(r, e); if (v.ok()) decay = decay == 0 ? -v.real() : std::min(decay, -v.real()); }
        for (double at : {0.63, 1.41, -2.3}) {
            if (jump > 0) at *= jump * (at > 1 ? 1.2 : 1);
            e.set(w, at);
            const Value a = evaluate(A, e), b = evaluate(B, e);
            if (!a.ok() || !b.ok()) throw kUnverified;
            const auto integral_ = [&](bool cosine, double eps) {
                double sum = 0;
                const double far = eps > 0 ? 6 / eps : decay > 0 ? 45 / decay : 14;
                for (const Segment& p : parts) {
                    const double lo = std::max(p.lo, -far), hi = std::min(p.hi, far);
                    if (lo >= hi || isNum(p.g, 0)) continue;
                    // Gauss a 8 nodi su passi corti: la funzione e' regolare nel tratto
                    static constexpr double node[4] = {0.1834346424956498, 0.5255324099163290, 0.7966664774136267, 0.9602898564975363}, load[4] = {0.3626837833783620, 0.3137066458778873, 0.2223810344533745, 0.1012285362903763};
                    const int steps = std::max(2, static_cast<int>((hi - lo) / 1.1));
                    const double h = (hi - lo) / steps / 2;
                    for (int i = 0; i < steps; ++i) for (int j = 0; j < 8; ++j) {
                        if (i % 16 == 0 && j == 0) Job::checkpoint();
                        const double u = lo + h * (2 * i + 1 + (j < 4 ? node[j] : -node[j - 4]));
                        e.set(x, u);
                        const Value v = evaluate(p.g, e);
                        if (v.tiny) continue;
                        if (!v.ok()) throw kUnverified;
                        sum += h * load[j % 4] * v.real() * (cosine ? std::cos(at * u) : -std::sin(at * u)) * (eps > 0 ? std::exp(-eps * eps * u * u) : 1);
                    }
                }
                return sum;
            };
            for (bool cosine : {true, false}) {
                const double got = cosine ? a.real() : b.real();
                const double fine = 0.05 * (jump > 0 ? std::min(1.0, jump) : 1), want = slow ? (4 * integral_(cosine, fine) - integral_(cosine, 2 * fine)) / 3 : integral_(cosine, 0);
                if (std::abs(got - want) > (slow ? 2e-3 : 1e-6) * (1 + std::abs(want))) throw kUnverified;
            }
        }
    }
    E out = isNum(B, 0) ? A : isNum(A, 0) ? tidy(mul({I(), B})) : tidy(add({A, mul({I(), B})}));
    if (direct && !isNum(B, 0) && weight(direct) <= weight(out)) {      // 1/(1+iω), se vale lo stesso
        bool good = true;
        for (double at : {0.63, 1.41, -2.3}) {
            Env e = env;
            e.complexNumbers = true;
            sample(letters, 0, e);
            e.set(w, at);
            const Value u = evaluate(direct, e), v = evaluate(out, e);
            good = good && u.ok() && v.ok() && std::abs(u.z - v.z) <= 1e-9 * (1 + std::abs(v.z));
        }
        if (good) out = direct;
    }
    for (const E& u : positive) note("con " + human(rel(">", u, num(0))));
    if (!isNum(out, 0) && !containsVar(out, "k")) {          // sin(ω)/ω in ω=0
        Env e = env;
        sample(letters, 0, e);
        e.set(w, 0);
        const Value v = evaluate(out, [&] { Env c = e; c.complexNumbers = true; return c; }());
        if (!v.ok() && !contains(out, Op::Fn, "sign")) {
            const auto saved = notes;
            E z;
            try { z = limit(A, w, num(0), 0); } catch (const Message&) {} catch (const Refusal&) {}
            notes = saved;
            if (z && readable(z)) note("in " + w + "=0 vale " + human(z));
        }
    }
    note("F(" + w + ")=\xE2\x88\xAB" "f\xC2\xB7" "e^(-i" + w + x + ")dx");
    toldLast("Trasformata di Fourier", out);
    return out;
}

} // namespace fx::cas
