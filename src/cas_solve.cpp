// CAS: equazioni, disequazioni, campo di esistenza, sistemi (vedi cas_internal.hpp).
//
// Giac propone le soluzioni; qui si decide: ogni soluzione si sostituisce nell'equazione di
// partenza (dominio compreso), quelle scartate si dicono, una ricerca numerica cerca quelle
// mancanti. Le disequazioni e i domini sono uno studio del segno nostro.
#include "cas_internal.hpp"
#include "solvers.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace fx::cas {

const char* const NotEqual = "\xE2\x89\xA0";
const char* const LessEqual = "\xE2\x89\xA4";
const char* const GreaterEqual = "\xE2\x89\xA5";
const char* const Approx = "\xE2\x89\x88";

namespace {
constexpr double Inf = std::numeric_limits<double>::infinity();
constexpr std::complex<double> C0{};

bool near(double a, double b) { return std::abs(a - b) <= 1e-7 * std::max({1.0, std::abs(a), std::abs(b)}); }

// Il parametro intero che Giac chiama n_0, n_1...
void integerParameters(const E& e, std::vector<std::string>& out) {
    std::vector<std::string> names;
    collectVars(e, names);
    for (const auto& n : names) if (n.size() > 2 && n[0] == 'n' && n[1] == '_') out.push_back(n);
}
std::string freeLetter(const E& a, const E& b) {
    for (const char* c : {"k", "n", "m", "j", "h"}) if (!containsVar(a, c) && !containsVar(b, c)) return c;
    return "k_1";
}
} // namespace

std::optional<double> constantValue(const E& e, const Env& env) {
    const Value v = evaluate(e, env);
    if (!v.ok() || std::abs(v.z.imag()) > v.error) return std::nullopt;
    return v.real();
}

bool isPolynomial(const E& e, const std::string& x) {
    if (!containsVar(e, x)) return true;
    switch (e->op) {
    case Op::Var: return true;
    case Op::Add: case Op::Mul: return std::all_of(e->args.begin(), e->args.end(), [&](const E& a) { return isPolynomial(a, x); });
    case Op::Pow: {
        std::int64_t n, d;
        return isPolynomial(e->args[0], x) && rational(e->args[1], n, d) && d == 1 && n >= 0;
    }
    default: return false;
    }
}

bool Machine::readable(const E& e) {
    if (e->op == Op::Fn) {
        static const char* const known[] = {"sin", "cos", "tan", "asin", "acos", "atan", "sinh", "cosh", "tanh", "asinh", "acosh", "atanh", "sqrt", "root",
                                            "abs", "ln", "log", "sign", "floor", "ceil", "factorial", "ncr", "npr", "re", "im", "arg", "conj", "piecewise"};
        if (std::none_of(std::begin(known), std::end(known), [&](const char* k) { return e->text == k; })) return false;
    }
    if (isConst(e, "undef") || isConst(e, "uinf")) return false;
    return std::all_of(e->args.begin(), e->args.end(), [](const E& a) { return readable(a); });
}
bool Machine::elementary(const E& e) { return readable(e) && !contains(e, Op::Dec); }

// ---------------------------------------------------------------- una soluzione vale?
// 1: si'; 0: no; 2: solo per certi valori dei parametri; -1: non si sa.
int Machine::accepts(const E& lhs, const E& rhs, const std::string& x, const E& value) {
    std::vector<std::string> names;
    const E l = substitute(lhs, x, value), r = substitute(rhs, x, value);
    collectVars(l, names);
    collectVars(r, names);
    if (names.empty()) {
        // Esistenza: il segno esatto di ogni condizione, anche quando vale proprio zero.
        std::vector<Need> list;
        needs(l, list);
        needs(r, list);
        bool sure = true;
        for (const Need& n : list) {
            const Sign s = sign(n.u);
            if (s == Sign::Undefined) return 0;
            if (s == Sign::Unknown) { sure = false; continue; }
            if (n.kind == Need::Kind::NonZero && s == Sign::Zero) return 0;
            if (n.kind == Need::Kind::Positive && s != Sign::Positive) return 0;
            if (n.kind == Need::Kind::NonNegative && s == Sign::Negative) return 0;
        }
        const Value a = evaluate(l, env), b = evaluate(r, env);
        const Match m = compare(a, b);
        if (m == Match::Different) return 0;
        if (m == Match::Same && sure) return 1;
        const Sign s = sign(sub(l, r));
        return s == Sign::Zero ? 1 : s == Sign::Unknown ? -1 : 0;
    }
    int good = 0, bad = 0;
    Env at = env;
    // √(k−k): con i numeri non si decide, semplificata vale zero (v1.35.0)
    const E l2 = tidy(l), r2 = tidy(r);
    // v1.36.0: prima i punti accanto agli zeri delle radici (R-38), poi quelli sparsi; con un'ipotesi (a>0)
    // solo quelli che la rispettano
    const std::vector<Env> border = borderPoints({l, r, value}, names, env);
    const int first = -static_cast<int>(border.size());
    for (int k = first, spread = 0; k < 80 && spread < 16; ++k) {
        Job::checkpoint();
        if (k < 0) at = border[static_cast<std::size_t>(k - first)]; else samplePoint(names, k, at);
        if (std::any_of(conditions.begin(), conditions.end(), [&](const E& c) { return !holds(c, at).value_or(true); })) continue;
        const Value v = evaluate(value, at);
        if (!v.ok()) continue;                         // la soluzione stessa non e' reale li'
        if (k >= 0) ++spread;
        Value a = evaluate(l, at), b = evaluate(r, at);
        if (a.state == Value::State::Undefined || b.state == Value::State::Undefined) { ++bad; continue; }
        if (!a.ok()) a = evaluate(l2, at);
        if (!b.ok()) b = evaluate(r2, at);
        const Match m = compare(a, b);
        if (m == Match::Same) ++good;
        else if (m == Match::Different) ++bad;
    }
    if (good == 0) return bad ? 0 : -1;
    return bad ? 2 : 1;
}

// Soluzioni dell'equazione resa razionale: denominatori via, radici e valori assoluti
// eliminati, logaritmi riuniti. Contengono tutte quelle vere e le estranee da nominare.
std::vector<E> Machine::candidates(const E& lhs, const E& rhs, const std::string& x) {
    std::vector<E> out;
    E f = tidy(sub(lhs, rhs));
    if (contains(f, Op::Fn, "piecewise")) {              // ogni tratto per conto suo: accepts() sceglie
        const std::function<E(const E&, std::size_t)> branch = [&](const E& e, std::size_t k) -> E {
            if (isFn(e, "piecewise")) { const std::size_t n = e->args.size(), i = std::min(2 * k + 1, n - 1); return branch(e->args[i], k); }
            if (e->args.empty()) return e;
            std::vector<E> a;
            for (const E& c : e->args) a.push_back(branch(c, k));
            return std::make_shared<Expr>(e->op, e->text, std::move(a));
        };
        for (std::size_t k = 0; k < 6; ++k) {
            const E g = tidy(branch(f, k));
            if (!containsVar(g, x)) continue;
            const E s = ask(G::Solve, {rel("=", g, num(0)), var(x)});
            if (s && s->op == Op::List) for (const E& v : s->args) if (elementary(v) && !containsVar(v, x)) out.push_back(tidy(v));
        }
        return out;
    }
    const auto add_ = [&](const E& list_) {
        if (!list_ || list_->op != Op::List) return;
        for (const E& s : list_->args) if (elementary(s) && !containsVar(s, x)) out.push_back(tidy(s));
    };
    if (contains(f, Op::Fn, "ln") || contains(f, Op::Fn, "log")) {
        // ln Q + c = 0 -> Q = e^-c
        const E joined = ask(G::LnCollect, {f});
        if (!joined) return out;
        std::vector<E> terms = joined->op == Op::Add ? joined->args : std::vector<E>{joined};
        E q;
        std::vector<E> rest;
        for (const E& t : terms) {
            if (isFn(t, "ln") && containsVar(t, x) && !q) q = t->args[0];
            else rest.push_back(neg(t));
        }
        if (!q || contains(q, Op::Fn, "ln")) return out;
        const E right = add(rest);
        if (containsVar(right, x)) return out;
        const E value = tidy(power(constant("e"), tidy(right)));
        f = sub(q, value);
    }
    // f per i denominatori scritti: non semplifica (x²−1)/(x−1), la radice 1 resta candidata
    std::vector<E> factors{f};
    const std::function<void(const E&)> denominators = [&](const E& e) {
        if (e->op == Op::Pow) {
            std::int64_t n, d;
            if (rational(e->args[1], n, d) && n < 0 && containsVar(e->args[0], x) && factors.size() < 5) factors.push_back(power(e->args[0], num(-n)));
        }
        if (e->op == Op::Fn) return;
        for (const E& a : e->args) denominators(a);
    };
    denominators(f);
    // radici e valori assoluti -> incognite ausiliarie
    struct Extra { std::string name; E equation; std::string key; };
    std::vector<Extra> extras;
    const std::function<E(const E&)> replace = [&](const E& e) -> E {
        if (!containsVar(e, x)) return e;
        const bool root = isFn(e, "sqrt"), absolute = isFn(e, "abs");
        std::vector<E> args;
        for (const E& a : e->args) args.push_back(replace(a));
        if (root || absolute) {
            const std::string key = text(e);
            for (const Extra& k : extras) if (k.key == key) return var(k.name);
            const std::string name = "w_" + std::to_string(extras.size());
            extras.push_back({name, root ? sub(power(var(name), num(2)), args[0]) : sub(power(var(name), num(2)), power(args[0], num(2))), key});
            return var(name);
        }
        return args.empty() ? e : std::make_shared<Expr>(e->op, e->text, std::move(args));
    };
    E p = replace(mul(factors));
    if (extras.size() > 3) return out;
    p = ask(G::Normal, {p});
    for (std::size_t i = extras.size(); p && i-- > 0;) {
        if (!containsVar(p, extras[i].name)) continue;
        p = ask(G::Resultant, {p, extras[i].equation, var(extras[i].name)});
    }
    if (!p || !isPolynomial(p, x) || !containsVar(p, x)) return out;
    add_(ask(G::Solve, {rel("=", p, num(0)), var(x)}));
    return out;
}

// f = 0 con dentro solo seni, coseni e tangenti di multipli di x: si riporta a un polinomio in
// sin x, in cos x o in tan(x/2). Giac spesso non lo fa. Le famiglie usano n_0.
std::vector<E> Machine::circular(const E& f, const std::string& x) {
    std::vector<E> out;
    const E wide = attempt(G::TrigExpand, {f}), S = var("w_s"), C = var("w_c"), t = var("w_t");
    if (!wide) return out;
    bool pure = true;
    const std::function<E(const E&)> replace = [&](const E& e) -> E {
        if (!containsVar(e, x)) return e;
        if (e->op == Op::Fn && (e->text == "sin" || e->text == "cos" || e->text == "tan") && same(e->args[0], var(x))) return e->text == "sin" ? S : e->text == "cos" ? C : mul({S, inv(C)});
        if (e->op == Op::Var || (e->op == Op::Fn && !isFn(e, "sqrt"))) { pure = false; return e; }
        std::vector<E> a;
        for (const E& c : e->args) a.push_back(replace(c));
        return std::make_shared<Expr>(e->op, e->text, std::move(a));
    };
    E p = replace(wide);
    if (!pure || contains(p, Op::Fn, "sqrt")) return out;
    p = attempt(G::Normal, {p});
    if (!p) return out;
    // il numeratore: via i denominatori
    std::vector<E> top{p};
    const std::function<void(const E&)> bottoms = [&](const E& e) {
        std::int64_t n, d;
        if (e->op == Op::Pow && rational(e->args[1], n, d) && n < 0 && (containsVar(e->args[0], "w_s") || containsVar(e->args[0], "w_c")) && top.size() < 5) top.push_back(power(e->args[0], num(-n)));
        for (const E& a : e->args) bottoms(a);
    };
    bottoms(p);
    p = attempt(G::Normal, {mul(top)});
    if (!p || !isPolynomial(p, "w_s") || !isPolynomial(p, "w_c")) return out;
    const E circle = sub(add({power(S, num(2)), power(C, num(2))}), num(1)), whole = env.angle == AngleUnit::Radian ? mul({num(2), constant("pi")}) : num(env.angle == AngleUnit::Degree ? 360 : 400);
    const E turns = mul({whole, var("n_0")}), half = simplest(mul({whole, inv(num(2))}));
    const auto values = [&](const E& q, const E& v) {
        std::vector<E> r;
        if (!containsVar(q, v->text)) return r;
        const E s = attempt(G::Solve, {rel("=", q, num(0)), v});
        if (s && s->op == Op::List) for (const E& a : s->args) if (elementary(a) && constantValue(a, env)) r.push_back(tidy(a));
        return r;
    };
    const auto put = [&](const E& start) { out.push_back(add({start, turns})); };
    const auto sines = [&](const E& q) { for (const E& v : values(q, S)) if (std::abs(*constantValue(v, env)) <= 1 + 1e-12) { const E a = fn("asin", {v}); put(a); put(sub(half, a)); } };
    const auto cosines = [&](const E& q) { for (const E& v : values(q, C)) if (std::abs(*constantValue(v, env)) <= 1 + 1e-12) { const E a = fn("acos", {v}); put(a); put(neg(a)); } };
    const E inS = attempt(G::Rem, {p, circle, C}), inC = attempt(G::Rem, {p, circle, S});
    if (inS && !containsVar(tidy(inS), "w_c")) { sines(inS); return out; }
    if (inC && !containsVar(tidy(inC), "w_s")) { cosines(inC); return out; }
    const E bottom = add({num(1), power(t, num(2))});
    const E q = attempt(G::Normal, {substitute(substitute(p, "w_s", mul({num(2), t, inv(bottom)})), "w_c", mul({sub(num(1), power(t, num(2))), inv(bottom)}))});
    if (!q) return out;
    E numerator = q;
    std::vector<E> f_{q};
    const std::function<void(const E&)> denominators = [&](const E& e) {
        std::int64_t n, d;
        if (e->op == Op::Pow && rational(e->args[1], n, d) && n < 0 && containsVar(e->args[0], "w_t") && f_.size() < 4) f_.push_back(power(e->args[0], num(-n)));
        for (const E& a : e->args) denominators(a);
    };
    denominators(q);
    numerator = attempt(G::Normal, {mul(f_)});
    if (!numerator || !isPolynomial(numerator, "w_t")) return out;
    put(half);                                          // tan(x/2) non arriva a x = π
    for (const E& v : values(numerator, t)) put(mul({num(2), fn("atan", {v})}));
    return out;
}

Roots Machine::solve(const E& lhs, const E& rhs, const std::string& x) {
    guardStack();
    Roots out;
    const E f = sub(lhs, rhs);
    std::vector<std::string> names;
    collectVars(f, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    const bool numeric = names.empty();                // nessun parametro: si puo' anche cercare
    if (!containsVar(f, x)) { out.all = zero(f); return out; }
    if (zero(f)) { out.all = true; return out; }

    const auto known = [&](const E& v, double at, bool hasValue) {
        for (const Root& r : out.list) {
            if (r.family) continue;
            if (hasValue && numeric ? near(r.at, at) : same(r.value, v) || (!numeric && equalValues(r.value, v, env).ok)) return true;
        }
        return false;
    };
    const auto reject = [&](const E& v) {
        for (const E& r : out.rejected) if (same(r, v)) return;
        // Solo valori che si leggono e sono numeri reali
        if (weight(v) > 12 || !constantValue(v, env)) return;
        out.rejected.push_back(v);
    };
    bool undecided = false;                            // una candidata su cui non si decide: mai «nessuna soluzione»
    const auto consider = [&](E v) {
        v = tidy(v);
        std::vector<std::string> ks;
        integerParameters(v, ks);
        if (ks.size() == 1) {
            // a + b k: i valori per k = -2..2 devono valere tutti
            const std::string letter = freeLetter(lhs, rhs);
            const E at0 = simplest(substitute(v, ks[0], num(0))), at1 = simplest(substitute(v, ks[0], num(1)));
            E step = simplest(sub(at1, at0)), start = at0;
            const auto s = constantValue(step, env), a = constantValue(start, env);
            if (s && *s < 0) step = simplest(neg(step));
            if (s && a && *s != 0) {                   // partenza nel primo giro
                const double period = std::abs(*s), turns = std::floor(*a / period + 1e-9);
                if (std::abs(turns) < 1e15 && turns != 0) start = simplest(sub(start, mul({num(static_cast<long long>(turns)), step})));
            }
            for (int k = -2; k <= 2; ++k)
                if (accepts(lhs, rhs, x, tidy(add({start, mul({num(k), step})}))) != 1) return;
            // kπ, 2kπ/3: k prima di π
            std::vector<E> turn;
            for (const E& p : step->op == Op::Mul ? step->args : std::vector<E>{step}) {
                std::int64_t n_, d_;
                if (rational(p, n_, d_)) turn.push_back(p);
            }
            turn.push_back(var(letter));
            for (const E& p : step->op == Op::Mul ? step->args : std::vector<E>{step}) {
                std::int64_t n_, d_;
                if (!rational(p, n_, d_)) turn.push_back(p);
            }
            std::vector<E> sum_ = isNum(start, 0) ? std::vector<E>{} : start->op == Op::Add ? start->args : std::vector<E>{start};
            sum_.push_back(mul(turn));
            const E family = add(sum_);
            for (const Root& r : out.list)
                if (r.family && (same(r.value, family) || (s && a && near(r.at, constantValue(start, env).value_or(1e300)) && [&] {
                        Env e1 = env; e1.set(letter, 1);
                        const Value o = evaluate(r.value, e1), w = evaluate(family, e1);
                        return o.ok() && w.ok() && near(o.real(), w.real());
                    }()))) return;
            Root r;
            r.value = family;
            r.family = true;
            r.letter = letter;
            r.at = constantValue(start, env).value_or(0);
            out.list.push_back(r);
            return;
        }
        if (!ks.empty() || containsVar(v, x) || !elementary(v)) return;
        if (!settings.complexNumbers && contains(v, Op::Const, "i")) return;
        // con parametri e radici la formula resta quella di sempre: (−b±√(b²−4ac))/(2a)
        E shorter = !numeric && contains(v, Op::Fn, "sqrt") ? v : simplest(v);
        const int ok = accepts(lhs, rhs, x, shorter);
        if (ok == 0) { reject(shorter); return; }
        if (ok < 0) { undecided = true; return; }
        const auto at = constantValue(shorter, env);
        if (known(shorter, at.value_or(0), at.has_value())) return;
        Root r;
        r.value = shorter;
        r.at = at.value_or(0);
        r.partly = ok == 2;
        out.list.push_back(r);
    };

    std::string raw;
    const E answer = ask(G::Solve, {rel("=", lhs, rhs), var(x)}, &raw);
    bool special = !answer;                            // qualcosa che non sappiamo scrivere
    if (answer && answer->op == Op::List)
        for (const E& s : answer->args) {
            if (!elementary(s)) { special = true; continue; }
            consider(s);
        }
    const bool polynomial = isPolynomial(tidy(f), x);
    if (!polynomial) for (const E& s : candidates(lhs, rhs, x)) consider(s);
    if (!polynomial && numeric && (contains(f, Op::Fn, "sign") || contains(f, Op::Fn, "piecewise"))) {
        const auto rejected = out.rejected;                // sign(x−1) = 0 in 1; un confine che non va non e' una soluzione estranea
        const std::function<void(const E&)> borders = [&](const E& e) {
            const auto roots = [&](const E& u) { if (!containsVar(u, x) || contains(u, Op::Fn, "sign") || contains(u, Op::Fn, "piecewise")) return; const auto saved = notes; try { for (const Root& r : solve(u, num(0), x).list) if (!r.family && !r.approximate) consider(r.value); } catch (const Refusal&) {} notes = saved; };
            if (isFn(e, "sign")) roots(e->args[0]);
            if (isFn(e, "piecewise")) for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) { const std::function<void(const E&)> each = [&](const E& c) { if (c->op == Op::Rel) roots(sub(c->args[0], c->args[1])); else for (const E& a : c->args) each(a); }; each(e->args[i]); }
            for (const E& a : e->args) borders(a);
        };
        borders(f);
        out.rejected = rejected;
    }
    if (!polynomial && numeric && (contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") || contains(f, Op::Fn, "tan")) &&
        std::none_of(out.list.begin(), out.list.end(), [](const Root& r) { return r.family; })) {
        Roots mixed;                                   // v1.35.0: sin(x)/x, e^(-x)·cos(x)
        waveRoots(f, x, mixed);
        if (!mixed.list.empty()) { out.list = mixed.list; out.restricted = mixed.restricted; out.rejected.clear(); special = false; }
    }
    if (!polynomial && numeric && (contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") || contains(f, Op::Fn, "tan")) &&
        std::none_of(out.list.begin(), out.list.end(), [](const Root& r) { return r.family; }))
        for (const E& s : circular(f, x)) {
            const std::size_t before = out.list.size();
            consider(s);
            if (out.list.size() > before) special = false;       // la ricerca numerica qui sotto controlla che ci siano tutte
        }
    // |sin x| = 1/2: ogni valore assoluto aperto con i due segni
    if (!polynomial && numeric && contains(f, Op::Fn, "abs") && (contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") || contains(f, Op::Fn, "tan")) &&
        std::none_of(out.list.begin(), out.list.end(), [](const Root& r) { return r.family; })) {
        for (int sign_ : {1, -1}) {
            const std::function<E(const E&)> open_ = [&](const E& e) -> E {
                std::vector<E> a;
                for (const E& c : e->args) a.push_back(open_(c));
                if (isFn(e, "abs") && containsVar(e, x)) return sign_ > 0 ? a[0] : neg(a[0]);
                return e->args.empty() ? e : std::make_shared<Expr>(e->op, e->text, std::move(a));
            };
            const std::vector<std::string> saved = notes;
            try {
                for (const Root& r : solve(tidy(open_(f)), num(0), x).list) {
                    const std::size_t before = out.list.size();
                    std::vector<std::string> k;
                    collectVars(r.value, k);
                    consider(r.family && !k.empty() ? substitute(r.value, k[0], var("n_0")) : r.value);
                    if (out.list.size() > before) special = false;
                }
            } catch (const Refusal&) {}
            notes = saved;
        }
    }
    if (!numeric) noteRoots(lhs, rhs, x, out);

    if (settings.complexNumbers) {
        if (!special) return out;
        // radici senza forma chiusa di un polinomio: tutte, anche complesse, con i numeri
        const E list_ = polynomial && numeric ? ask(G::Coefficients, {f, var(x)}) : nullptr;
        std::vector<double> c;
        if (list_ && list_->op == Op::List)
            for (const E& a : list_->args) { const auto v = constantValue(a, env); if (!v) { c.clear(); break; } c.push_back(*v); }
        if (c.size() < 2 || c.size() > 60) throw Refusal{"Nessuna forma chiusa trovata"};
        for (const Complex& z : polynomialRoots(c)) {
            bool have = false;
            for (const Root& r : out.list) { const Value v = evaluate(r.value, env); have = have || (v.ok() && std::abs(v.z - z) < 1e-6 * std::max(1.0, std::abs(z))); }
            if (have) continue;
            Root r;
            r.approximate = true;
            r.at = z.real();
            r.value = std::abs(z.imag()) < 1e-12 ? dec(z.real()) : add({dec(z.real()), mul({dec(z.imag()), constant("i")})});
            out.list.push_back(r);
        }
        return out;
    }
    if (!numeric) {
        if ((special || undecided) && out.list.empty()) throw Refusal{"Nessuna forma chiusa trovata"};
        if (special) note("possono esserci altre soluzioni senza forma chiusa");
        return out;
    }

    // ---- radici che mancano: polinomi con tutte le radici, il resto con una ricerca
    std::vector<double> found;
    bool complete = false, waves = false;
    if (polynomial) {
        const E list_ = ask(G::Coefficients, {f, var(x)});
        std::vector<double> c;
        if (list_ && list_->op == Op::List)
            for (const E& a : list_->args) { const auto v = constantValue(a, env); if (!v) { c.clear(); break; } c.push_back(*v); }
        if (c.size() > 1 && c.size() <= 60) {
            complete = true;
            for (const Complex& z : polynomialRoots(c))
                if (std::abs(z.imag()) <= 1e-7 * std::max(1.0, std::abs(z.real()))) {
                    const auto r = refineRoot(f, x, z.real(), env);
                    if (r) found.push_back(*r);
                    else if (z.imag() == 0) found.push_back(z.real());
                }
        }
    }
    if (!complete) {
        // con seni e coseni le radici possono essere infinite: solo vicino all'origine
        waves = contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") || contains(f, Op::Fn, "tan");
        const double turn = env.angle == AngleUnit::Radian ? 12 : env.angle == AngleUnit::Degree ? 720 : 800;
        std::vector<std::tuple<double, double, int>> ranges{{-turn, turn, 480}, {0.0, 0.05, 100}};
        if (!waves) ranges.push_back({-1000.0, 1000.0, 400});
        for (const auto& [a, b, n] : ranges)
            for (double r : findRoots(f, x, a, b, env, n)) found.push_back(r);

        // v1.36.0 (R-41): floor(x)=2 vale in un tratto intero. I punti della ricerca non sono «le soluzioni».
        if (contains(f, Op::Fn, "floor") || contains(f, Op::Fn, "ceil")) {
            Env e = env;
            const auto nil = [&](double v) { e.set(x, v); const Value y = evaluate(f, e); return y.ok() && std::abs(y.real()) <= 16 * y.error; };
            for (double r : found) for (double h : {1e-4, -1e-4}) if (nil(r + h) && nil(r + 2 * h) && nil(r + 3 * h)) throw Refusal{"Nessuna forma chiusa trovata: le soluzioni riempiono un intervallo"};
        }
    }
    // Una radice gia' in elenco (anche in una famiglia) o fuori dal dominio non conta.
    const auto inFamily = [&](double r) {
        for (const Root& s : out.list) {
            if (!s.family) continue;
            std::vector<std::string> k;
            collectVars(s.value, k);
            if (k.empty()) continue;
            Env at = env;
            at.set(k[0], 0);
            const double a = evaluate(s.value, at).real();
            at.set(k[0], 1);
            const double step = evaluate(s.value, at).real() - a, turns = std::round((r - a) / step);
            const double member = a + turns * step;
            if (near(member, r)) return true;
            // una radice multipla (1+sin x)²: la ricerca la trova con poche cifre, e in mezzo f e' nulla
            if (std::abs(member - r) > 1e-2) continue;
            at.set(x, member + (r - member) / 2);
            const Value middle = evaluate(f, at);
            if (middle.ok() && std::abs(middle.z) <= 1e-10) return true;
        }
        return false;
    };
    // x sin x = 0: lo zero e' gia' in kπ
    if (out.restricted.empty()) out.list.erase(std::remove_if(out.list.begin(), out.list.end(), [&](const Root& s) { return !s.family && !s.approximate && inFamily(s.at); }), out.list.end());
    const bool families = std::any_of(out.list.begin(), out.list.end(), [](const Root& r) { return r.family; });
    std::vector<double> missing;
    // Uno zero multiplo esatto: le radici calcolate gli stanno intorno a meno di ε^(1/m), e non sono altre
    // soluzioni (v1.35.0: (x−1)³ dava anche 1.0000005).
    if (complete) {
        for (const Root& s : out.list) {
            if (s.family || s.approximate) continue;
            int multiplicity = 0;
            E d = f;
            while (multiplicity < 12) { if (sign(substitute(d, x, s.value)) != Sign::Zero) break; ++multiplicity; d = ask(G::Diff, {d, var(x)}); if (!d) break; }
            if (multiplicity < 2) continue;
            const double radius = 4 * std::pow(1e-14, 1.0 / multiplicity) * std::max(1.0, std::abs(s.at));
            int around = 0;
            for (double r : found) around += std::abs(r - s.at) <= radius;
            if (around <= multiplicity) found.erase(std::remove_if(found.begin(), found.end(), [&](double r) { return std::abs(r - s.at) <= radius; }), found.end());
        }
    }
    for (double r : found) {
        if (inFamily(r)) continue;
        bool have = false;
        for (const Root& s : out.list) have = have || (!s.family && near(s.at, r));
        for (double m : missing) have = have || near(m, r);
        if (have) continue;
        Env at = env;
        at.set(x, r);
        const Value a = evaluate(lhs, at), b = evaluate(rhs, at);
        if (a.ok() && b.ok() && std::abs(a.z - b.z) <= 1e-7 * std::max({1.0, std::abs(a.z), std::abs(b.z)})) missing.push_back(r);
    }
    if (families && !missing.empty()) throw Refusal{"Soluzioni trovate incomplete: nessuna forma chiusa affidabile"};
    if (!polynomial && (missing.size() > 24 || (missing.size() > 3 && !waves && (contains(f, Op::Fn, "abs") || contains(f, Op::Fn, "sign") || contains(f, Op::Fn, "piecewise")))) && (out.region = flatRegion(f, x, out.list))) return out;
    if (!polynomial && missing.size() > 24) throw Refusal{"Troppe soluzioni: usare nsolve con un intervallo"};
    bool skipped = false;
    for (double r : missing) {
        Root s;
        s.value = dec(r);
        s.at = r;
        s.approximate = true;
        bool jump = false;
        // 0, un razionale semplice o una frazione di π trovati con i numeri: se soddisfano
        // l'equazione in modo esatto sono la soluzione esatta
        const double half = env.angle == AngleUnit::Radian ? std::acos(-1.0) : 0;
        for (int d = 1; d <= 12 && s.approximate; ++d)
            for (const double unit : {1.0, half}) {
                if (unit == 0 || !s.approximate) continue;
                const double k = std::round(r / unit * d);
                if (std::abs(k) > 1e6 || std::abs(k * unit / d - r) > 1e-7 * std::max(1.0, std::abs(r)) || (k == 0 && unit != 1.0)) continue;
                const E v = tidy(mul({num(static_cast<long long>(k)), inv(num(d)), unit == 1.0 ? num(1) : constant("pi")}));
                const int ok = accepts(lhs, rhs, x, v);
                if (ok == 1) { s.value = v; s.at = k * unit / d; s.approximate = false; }
                else if (ok == 0) {
                    // (x²−1)/(x−1) = 2: il cambio di segno e' proprio nel punto che l'equazione
                    // esclude (o in un salto), quindi non e' una radice
                    const double point = k * unit / d, h = 1e-5 * std::max(1.0, std::abs(point));
                    Env side = env;
                    const auto at = [&](double v_) { side.set(x, v_); const Value y = evaluate(f, side); return y.ok() ? y.real() : std::nan(""); };
                    const double a_ = at(point - h), b_ = at(point + h);
                    const double zero_ = point - h * (a_ + b_) / (b_ - a_);              // dove la retta tra i due valori fa zero
                    if (std::abs(point - r) < 1e-12 || (((a_ < 0 && b_ > 0) || (a_ > 0 && b_ < 0)) && std::abs(zero_ - point) < 1e-8 * std::max(1.0, std::abs(point)))) jump = true;
                }
            }
        if (jump) { skipped = true; continue; }
        out.list.push_back(s);
    }
    if (!missing.empty() && !complete && !(skipped && missing.size() == 1)) out.numeric = true;
    if (!missing.empty() && waves) note(env.angle == AngleUnit::Radian ? "cercate solo tra -12 e 12" : "cercate solo in due giri");
    if (special && !complete) out.numeric = true;
    std::stable_sort(out.list.begin(), out.list.end(), [](const Root& a, const Root& b) { return a.at < b.at; });
    return out;
}

// f vale zero in interi intervalli (|x|+|x−2| = 2): i confini sono gli zeri degli argomenti
// dei valori assoluti. nullptr se non e' questo il caso.
E Machine::flatRegion(const E& f, const std::string& x, const std::vector<Root>& known) {
    std::vector<E> edges;
    const std::function<void(const E&)> walk = [&](const E& e) {
        if ((isFn(e, "abs") || isFn(e, "sign")) && containsVar(e->args[0], x)) edges.push_back(e->args[0]);
        if (isFn(e, "piecewise"))
            for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) {
                const std::function<void(const E&)> relations = [&](const E& c) {
                    if (c->op == Op::Rel) edges.push_back(sub(c->args[0], c->args[1]));
                    else for (const E& a : c->args) relations(a);
                };
                relations(e->args[i]);
            }
        for (const E& a : e->args) walk(a);
    };
    walk(f);
    struct Edge { E value; double at; };
    std::vector<Edge> points;
    for (const E& e : edges) {
        const Roots r = solve(e, num(0), x);
        if (r.numeric) return nullptr;
        for (const Root& s : r.list) {
            if (s.family || s.approximate) return nullptr;
            if (std::none_of(points.begin(), points.end(), [&](const Edge& p) { return near(p.at, s.at); })) points.push_back({s.value, s.at});
        }
    }
    if (points.empty()) return nullptr;
    std::sort(points.begin(), points.end(), [](const Edge& a, const Edge& b) { return a.at < b.at; });
    Env e = env;
    const auto flat = [&](double v) { e.set(x, v); const Value y = evaluate(f, e); return y.ok() && std::abs(y.real()) <= 32 * y.error + 1e-13; };
    // v1.35.0: gli estremi solo se f vi e' nulla davvero, e con le radici isolate degli altri tratti
    std::vector<int> on;
    for (const Edge& p : points) {
        const E v = substitute(f, x, p.value);
        std::vector<Need> list;
        needs(v, list);
        const bool lives = std::none_of(list.begin(), list.end(), [&](const Need& n) { const Sign s = sign(n.u); return s == Sign::Undefined || (s == Sign::Zero && n.kind != Need::Kind::NonNegative) || (s == Sign::Negative && n.kind != Need::Kind::NonZero); });
        const Sign s = lives ? sign(v) : Sign::Undefined;
        if (s == Sign::Unknown) return nullptr;
        on.push_back(s == Sign::Zero);
    }
    struct Part { double at; E set; };
    std::vector<Part> parts;
    const std::size_t n = points.size();
    std::vector<bool> level(n + 1);
    for (std::size_t i = 0; i <= n; ++i) {
        const double a = i ? points[i - 1].at : points[0].at - 50, b = i < n ? points[i].at : points[n - 1].at + 50;
        int yes = 0;
        for (int k = 1; k <= 7; ++k) yes += flat(a + (b - a) * (k / 8.0 + 0.0123));
        level[i] = yes == 7;
        if (level[i]) continue;
        for (double r : findRoots(f, x, a + (b - a) * 1e-6, b - (b - a) * 1e-6, env, 200)) {
            const auto it = std::find_if(known.begin(), known.end(), [&](const Root& s) { return !s.family && !s.approximate && near(s.at, r); });
            if (it == known.end()) return nullptr;
            parts.push_back({r, rel("=", var(x), it->value)});
        }
        for (const Root& s : known) if (!s.family && !s.approximate && (i == 0 || s.at > points[i - 1].at + 1e-9) && (i == n || s.at < points[i].at - 1e-9) && std::none_of(parts.begin(), parts.end(), [&](const Part& p) { return near(p.at, s.at); })) parts.push_back({s.at, rel("=", var(x), s.value)});
    }
    if (std::none_of(level.begin(), level.end(), [](bool v) { return v; })) return nullptr;
    for (std::size_t i = 0; i < n; ++i) if (on[i] && !level[i] && !level[i + 1]) parts.push_back({points[i].at, rel("=", var(x), points[i].value)});
    for (std::size_t i = 0; i <= n; ++i) {
        if (!level[i]) continue;
        std::size_t j = i;
        while (j < n && on[j] && level[j + 1]) ++j;
        const E low = i ? rel(on[i - 1] ? LessEqual : "<", points[i - 1].value, var(x)) : nullptr, high = j < n ? rel(on[j] ? LessEqual : "<", var(x), points[j].value) : nullptr;
        if (!low && !high) return nullptr;
        parts.push_back({i ? points[i - 1].at : -std::numeric_limits<double>::infinity(), low && high ? logical(Op::And, {low, high}) : low ? rel(on[i - 1] ? GreaterEqual : ">", var(x), points[i - 1].value) : high});
        i = j;
    }
    std::stable_sort(parts.begin(), parts.end(), [](const Part& a, const Part& b) { return a.at < b.at; });
    std::vector<E> sets;
    for (const Part& p : parts) sets.push_back(p.set);
    return logical(Op::Or, std::move(sets));
}

E Machine::solutionSet(Roots roots, const std::string& x) {
    for (const E& r : roots.rejected) {
        // una candidata scartata che coincide con una soluzione non si nomina
        const auto v = constantValue(r, env);
        bool listed = false;
        for (const Root& s : roots.list) listed = listed || (v && !s.family && near(s.at, *v));
        if (!listed) note("scartata " + x + "=" + human(r));
    }
    if (roots.list.empty()) {
        if (roots.numeric) throw Refusal{"Nessuna soluzione trovata"};
        throw Message{settings.complexNumbers ? "Nessuna soluzione" : "Nessuna soluzione reale", ""};
    }
    if (roots.numeric) note("metodo numerico: possono esserci altre soluzioni");
    std::vector<E> v;
    bool family = false;
    for (const Root& r : roots.list) {
        v.push_back(rel(r.approximate ? Approx : "=", var(x), r.value));
        family = family || r.family;
    }
    if (family) {
        std::vector<std::string> names;
        for (const Root& r : roots.list) if (r.family) { if (!r.letter.empty()) names.push_back(r.letter); else collectVars(r.value, names); break; }   // sin(x)=a: k, non a
        if (!names.empty()) note(names[0] + " intero qualsiasi" + (roots.restricted.empty() ? "" : ", " + roots.restricted));
    }
    const E out = logical(Op::Or, std::move(v));
    // v1.36.0 (R-37): una condizione che riguarda solo alcune soluzioni si scrive accanto a quelle:
    // x=0 o x=±√a, «x=√(a) solo con a≥0» (0 va sempre bene)
    if (roots.list.size() > 1 && !family) {
        std::vector<std::vector<std::string>> each;
        const std::vector<std::string> before = notes;
        for (const Root& r : roots.list) {
            notes.clear();
            const auto told = std::find_if(rootRanges.begin(), rootRanges.end(), [&](const auto& p) { return p.first == text(r.value); });
            rootRange = told == rootRanges.end() ? nullptr : told->second;
            noteParameters(rel("=", var(x), r.value), x);
            each.push_back(notes);
        }
        rootRange = nullptr;
        notes = before;
        if (std::all_of(each.begin(), each.end(), [&](const auto& s) { return s == each[0]; })) for (const std::string& s : each[0]) note(s);
        else
            for (std::size_t i = 0; i < each.size(); ++i)
                for (std::string s : each[i]) {
                    if (s.compare(0, 10, "reali per ") == 0) s = "con " + s.substr(10);
                    note(human(rel("=", var(x), roots.list[i].value)) + " solo " + s);
                }
        return out;
    }
    noteParameters(out, x);
    return out;
}

// ---------------------------------------------------------------- disequazioni e domini
namespace {
// Un punto in cui qualcosa cambia: le funzioni g che li' valgono zero.
struct Critical { E value; double at; bool approximate; std::vector<std::size_t> zeros; };
struct Interval { double from, to; int fromIndex, toIndex; };
} // namespace

E Machine::period(const E& f, const std::string& x) {
    // x solo dentro sin, cos, tan con un argomento lineare ax+b
    std::vector<E> turns;
    bool plain = true;
    const E full = env.angle == AngleUnit::Radian ? mul({num(2), constant("pi")}) : num(env.angle == AngleUnit::Degree ? 360 : 400);
    const std::function<void(const E&)> walk = [&](const E& e) {
        if (!plain || !containsVar(e, x)) return;
        if (e->op == Op::Var) { plain = false; return; }
        if (e->op == Op::Fn && (e->text == "sin" || e->text == "cos" || e->text == "tan")) {
            const E& u = e->args[0];
            const E b = tidy(substitute(u, x, num(0))), a = tidy(sub(simplest(substitute(u, x, num(1))), b));
            if (isPolynomial(u, x) && !containsVar(a, x) && constantValue(a, env).value_or(0) != 0 && zero(sub(u, add({mul({a, var(x)}), b})))) {
                turns.push_back(simplest(mul({e->text == "tan" ? simplest(mul({full, inv(num(2))})) : full, inv(fn("abs", {a}))})));
                return;
            }
            plain = false;
            return;
        }
        for (const E& a : e->args) walk(a);
    };
    walk(f);
    if (!plain || turns.empty()) return nullptr;
    // minimo comune multiplo: i rapporti devono essere razionali
    E T = turns[0];
    for (std::size_t i = 1; i < turns.size(); ++i) {
        std::int64_t n, d;
        if (!rational(simplest(mul({T, inv(turns[i])})), n, d) || n > 1000 || d > 1000) return nullptr;
        T = simplest(mul({T, num(d)}));                 // T/t = n/d: d·T = n·t
    }
    const auto repeats = [&](const E& t) { CheckOptions o; o.points = 12; return equalValues(f, substitute(f, x, add({var(x), t})), env, o).ok; };
    if (!repeats(T)) return nullptr;
    for (int k : {2, 2, 2, 3, 3}) {                      // sin² ha meta' periodo
        const E t = simplest(mul({T, inv(num(k))}));
        if (repeats(t)) T = t;
    }
    return T;
}

std::vector<Root> Machine::members(const Root& family, const E& T) {
    std::vector<std::string> k;
    collectVars(family.value, k);
    std::vector<Root> out;
    if (k.empty()) return out;
    const E start = simplest(substitute(family.value, k[0], num(0))), step = simplest(sub(substitute(family.value, k[0], num(1)), start));
    const auto a = constantValue(start, env), s = constantValue(step, env), t = constantValue(T, env);
    if (!a || !s || !t || *s <= 0 || *t / *s > 200) return out;
    for (double i = std::ceil(-*a / *s - 1e-9); *a + i * *s < *t * (1 - 1e-9); i += 1) {
        Root r;
        r.value = simplest(add({start, mul({num(static_cast<long long>(i)), step})}));
        r.at = constantValue(r.value, env).value_or(*a + i * *s);
        if (std::abs(r.at) < 1e-12) r.at = 0;
        out.push_back(r);
    }
    return out;
}

// L'insieme degli x reali dove le condizioni di esistenza valgono e, se c'e', la relazione
// (con and/or) e' vera. Studio del segno: zeri esatti di ogni g, poi un valore per intervallo
// e il segno esatto in ogni punto.
E Machine::region(const std::vector<Need>& list, const E* relation, const std::string& x) {
    std::vector<E> g;
    const auto indexOf = [&](const E& e) {
        const E t = tidy(e);
        for (std::size_t i = 0; i < g.size(); ++i) if (same(g[i], t)) return i;
        g.push_back(t);
        return g.size() - 1;
    };
    struct Condition { std::size_t g; Need::Kind kind; };
    std::vector<Condition> needed;
    for (const Need& n : list) needed.push_back({indexOf(n.u), n.kind});
    // la relazione come albero di indici
    struct Node { Op op; std::size_t g; std::string rel; std::vector<Node> args; };
    const std::function<Node(const E&)> build = [&](const E& e) -> Node {
        if (e->op == Op::And || e->op == Op::Or) {
            Node n{e->op, 0, {}, {}};
            for (const E& a : e->args) n.args.push_back(build(a));
            return n;
        }
        if (e->op != Op::Rel) throw Failure{"Argument ERROR: serve un confronto (<, >, \xE2\x89\xA4, \xE2\x89\xA5)", e->pos, e->len};
        return {Op::Rel, indexOf(sub(e->args[0], e->args[1])), e->text, {}};
    };
    Node root{Op::Rel, 0, {}, {}};
    if (relation) root = build(*relation);

    std::vector<Critical> points;
    bool approximate = false, searched = false;        // searched: qualche zero viene dalla ricerca numerica
    std::vector<E> periodic;                           // x ≠ a + kπ: solo per un dominio
    for (std::size_t i = 0; i < g.size(); ++i) {
        std::vector<std::string> names;
        collectVars(g[i], names);
        names.erase(std::remove(names.begin(), names.end(), x), names.end());
        if (!names.empty()) throw Refusal{"Disequazione con parametri: non disponibile"};
        if (contains(g[i], Op::Fn, "floor") || contains(g[i], Op::Fn, "ceil")) throw Refusal{"Nessuna forma chiusa trovata"};
        if (!containsVar(g[i], x)) continue;
        // i confini tra i tratti: punti in cui il segno puo' cambiare senza uno zero
        const std::function<void(const E&)> edges = [&](const E& e) {
            if (isFn(e, "piecewise"))
                for (std::size_t k = 0; k + 1 < e->args.size(); k += 2) {
                    const std::function<void(const E&)> relations = [&](const E& c) {
                        if (c->op != Op::Rel) { for (const E& a : c->args) relations(a); return; }
                        for (const Root& s : solve(c->args[0], c->args[1], x).list) {
                            if (s.family) throw Refusal{"Nessuna forma chiusa trovata: soluzioni periodiche"};
                            if (std::none_of(points.begin(), points.end(), [&](const Critical& p) { return near(p.at, s.at); })) points.push_back({s.value, s.at, s.approximate, {}});
                        }
                    };
                    relations(e->args[k]);
                }
            for (const E& a : e->args) edges(a);
        };
        edges(g[i]);
        const Roots r = solve(g[i], num(0), x);
        if (r.all) continue;                             // zero in un tratto intero: i confini ci sono gia'
        for (const Root& s : r.list) {
            if (s.family) { periodic.push_back(s.value); continue; }
            bool merged = false;
            for (Critical& p : points)
                if (near(p.at, s.at)) {
                    p.zeros.push_back(i);
                    if (p.approximate && !s.approximate) { p.value = s.value; p.approximate = false; }
                    merged = true;
                }
            if (!merged) points.push_back({s.value, s.at, s.approximate, {i}});
        }
        if (r.numeric) searched = true;
    }
    E T;                                               // periodo: lo studio del segno si fa su un giro solo
    if (!periodic.empty() && (relation || !points.empty() || std::any_of(needed.begin(), needed.end(), [](const Condition& c) { return c.kind != Need::Kind::NonZero; }))) {
        std::vector<E> all;
        for (const E& e : g) if (containsVar(e, x)) all.push_back(e);
        T = points.empty() && !searched ? period(add(all), x) : nullptr;
        // ogni funzione, non solo la loro somma, deve ripetersi
        for (const E& e : all) if (T) { CheckOptions o; if (!equalValues(e, substitute(e, x, add({var(x), T})), env, o).ok) T = nullptr; }
        if (!T) throw Refusal{"Nessuna forma chiusa trovata: soluzioni periodiche"};
        for (std::size_t i = 0; i < g.size(); ++i) {
            if (!containsVar(g[i], x)) continue;
            const Roots r = solve(g[i], num(0), x);
            for (const Root& s : r.list)
                for (const Root& q : members(s, T)) {
                    bool merged = false;
                    for (Critical& c : points) if (near(c.at, q.at)) { c.zeros.push_back(i); merged = true; }
                    if (!merged) points.push_back({q.value, q.at, false, {i}});
                }
        }
        if (points.empty() || points.size() > 24) throw Refusal{"Nessuna forma chiusa trovata: soluzioni periodiche"};
    } else if (!periodic.empty()) {
        // Solo «x diverso da una famiglia»: ogni altra condizione vale dappertutto.
        std::vector<E> v;
        for (const E& p : periodic) {
            const E r = rel(NotEqual, var(x), p);
            if (std::none_of(v.begin(), v.end(), [&](const E& o) { return same(o, r); })) v.push_back(r);
        }
        note("k intero qualsiasi");
        return logical(Op::And, std::move(v));
    }
    std::sort(points.begin(), points.end(), [](const Critical& a, const Critical& b) { return a.at < b.at; });

    // Verita' da un vettore di segni
    using Signs = std::vector<Sign>;
    const std::function<int(const Node&, const Signs&)> truth = [&](const Node& n, const Signs& s) -> int {   // 1, 0, -1 non si sa
        if (n.op == Op::And || n.op == Op::Or) {
            const int stop = n.op == Op::Or ? 1 : 0;
            int lost = 0;
            for (const Node& a : n.args) { const int t = truth(a, s); if (t == stop) return stop; if (t < 0) lost = 1; }
            return lost ? -1 : 1 - stop;
        }
        const Sign v = s[n.g];
        if (v == Sign::Undefined) return 0;
        if (v == Sign::Unknown) return -1;
        const int q = static_cast<int>(v);
        if (n.rel == "=" || n.rel == Approx) return q == 0;
        if (n.rel == NotEqual) return q != 0;
        if (n.rel == "<") return q < 0;
        if (n.rel == ">") return q > 0;
        if (n.rel == LessEqual) return q <= 0;
        return q >= 0;
    };
    const auto holdsAt = [&](const Signs& s) -> int {
        for (const Condition& c : needed) {
            const Sign v = s[c.g];
            if (v == Sign::Unknown) return -1;
            if (v == Sign::Undefined || (c.kind != Need::Kind::NonNegative && v == Sign::Zero)) return 0;
            if (c.kind != Need::Kind::NonZero && v == Sign::Negative) return 0;
        }
        return relation ? truth(root, s) : 1;
    };
    const auto signsAt = [&](double v) {
        Env at = env;
        at.set(x, v);
        Signs s;
        for (const E& e : g) {
            const Value y = evaluate(e, at);
            s.push_back(y.ok() && y.z == C0 && y.error == 0 ? Sign::Zero : y.state == Value::State::Undefined ? Sign::Undefined : !y.ok() || std::abs(y.real()) <= 8 * y.error ? Sign::Unknown : y.real() > 0 ? Sign::Positive : Sign::Negative);
        }
        return s;
    };
    const auto fail = [] { throw Refusal{"Nessuna forma chiusa trovata"}; };
    std::size_t n = points.size();
    std::vector<int> inside(n + 1), on(n);
    double turn = T ? *constantValue(T, env) : 0;
    for (std::size_t i = 0; i <= n; ++i) {
        // su un giro: prima del primo punto c'e' il tratto dopo l'ultimo
        const double a = i ? points[i - 1].at : T ? points[n - 1].at - turn : -Inf, b = i < n ? points[i].at : T ? points[0].at + turn : Inf;
        // piu' punti per intervallo: il segno non deve cambiare, o manca uno zero
        int value = -1;
        for (int k = 1; k <= 9; ++k) {
            double v;
            if (std::isinf(a) && std::isinf(b)) v = (k - 5) * 1.37 * std::pow(3.0, std::abs(k - 5)) + 0.193;
            else if (std::isinf(a)) v = b - 0.0137 * std::pow(5.0, k - 1);
            else if (std::isinf(b)) v = a + 0.0137 * std::pow(5.0, k - 1);
            else v = a + (b - a) * (k / 10.0 + 0.0031);
            const int t = holdsAt(signsAt(v));
            if (t < 0) continue;
            if (value >= 0 && t != value) fail();
            value = t;
        }
        if (value < 0) fail();
        inside[i] = value;
    }
    for (std::size_t i = 0; i < n; ++i) {
        Signs s(g.size(), Sign::Unknown);
        for (std::size_t j = 0; j < g.size(); ++j) {
            if (std::find(points[i].zeros.begin(), points[i].zeros.end(), j) != points[i].zeros.end()) { s[j] = Sign::Zero; continue; }
            s[j] = points[i].approximate ? signsAt(points[i].at)[j] : sign(substitute(g[j], x, points[i].value));
        }
        on[i] = holdsAt(s);
        if (on[i] < 0) fail();
    }

    // Intervalli massimali
    const E X = var(x);
    if (T) {
        // lo stesso disegno due (o tre) volte in un giro: il periodo vero e' piu' corto
        for (std::size_t d : {2u, 2u, 3u}) {
            const std::size_t part = n / d;
            bool again = n % d == 0 && part > 0;
            for (std::size_t i = 0; again && i < n; ++i) {
                const std::size_t j = (i + part) % n;
                const double there = points[j].at + (i + part >= n ? turn : 0);
                again = near(there, points[i].at + turn / static_cast<double>(d)) && on[i] == on[j] && inside[i] == inside[j];
            }
            if (!again) continue;
            n = part;
            turn /= static_cast<double>(d);
            T = simplest(mul({T, inv(num(static_cast<long long>(d)))}));
        }
        const std::string letter = freeLetter(add(g), relation ? *relation : num(0));
        const auto shifted = [&](const E& v, int turns) {
            const E at = turns ? simplest(add({v, mul({num(turns), T})})) : v;
            std::vector<E> period_, rest;
            for (const E& p : T->op == Op::Mul ? T->args : std::vector<E>{T}) { std::int64_t a_, b_; (rational(p, a_, b_) ? period_ : rest).push_back(p); }
            period_.push_back(var(letter));
            period_.insert(period_.end(), rest.begin(), rest.end());
            std::vector<E> s = isNum(at, 0) ? std::vector<E>{} : at->op == Op::Add ? at->args : std::vector<E>{at};
            s.push_back(mul(period_));
            return add(s);
        };
        // tratto i (tra il punto i-1 e il punto i, in cerchio) e punto i
        const auto arc = [&](std::size_t i) { return inside[i % n] == 1; };
        const auto at = [&](std::size_t i) { return on[i % n] == 1; };
        bool all = true, none = true;
        for (std::size_t i = 0; i < n; ++i) { all = all && arc(i) && at(i); none = none && !arc(i) && !at(i); }
        if (all) throw Message{relation ? "Vera per ogni " + x + " reale" : "Ogni " + x + " reale", ""};
        if (none) throw Message{relation ? "Nessuna soluzione reale" : "Nessun valore reale", ""};
        note(letter + " intero qualsiasi");
        std::vector<E> parts;
        bool arcs = true;
        for (std::size_t i = 0; i < n; ++i) arcs = arcs && arc(i);
        if (arcs) {                                    // tutto tranne dei punti
            for (std::size_t i = 0; i < n; ++i) if (!at(i)) parts.push_back(rel(NotEqual, X, shifted(points[i].value, 0)));
            return logical(Op::And, std::move(parts));
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (at(i) && !arc(i) && !arc(i + 1)) { parts.push_back(rel("=", X, shifted(points[i].value, 0))); continue; }
            if (!arc(i + 1) || (at(i) && arc(i))) continue;             // un tratto comincia nel punto i
            std::size_t j = i + 1;
            while (at(j) && arc(j + 1)) ++j;
            const int back = j >= n && points[i].at > turn / 2 ? 1 : 0;     // -π/2 < x < π/2 invece di 3π/2 < x < 5π/2
            parts.push_back(logical(Op::And, {rel(at(i) ? LessEqual : "<", shifted(points[i].value, -back), X), rel(at(j) ? LessEqual : "<", X, shifted(points[j % n].value, static_cast<int>(j / n) - back))}));
        }
        return logical(Op::Or, std::move(parts));
    }
    const bool everywhere = std::all_of(inside.begin(), inside.end(), [](int v) { return v == 1; });
    if (everywhere) {
        std::vector<E> holes;
        for (std::size_t i = 0; i < n; ++i) if (!on[i]) { holes.push_back(rel(NotEqual, X, points[i].value)); if (points[i].approximate) approximate = true; }
        if (holes.empty()) throw Message{relation ? "Vera per ogni " + x + " reale" : "Ogni " + x + " reale", ""};
        return logical(Op::And, std::move(holes));
    }
    std::vector<E> parts;
    const auto bound = [&](std::size_t i) { if (points[i].approximate) approximate = true; return points[i].value; };
    for (std::size_t i = 0; i <= n;) {
        if (!inside[i]) {
            if (i < n && on[i] && !inside[i + 1]) parts.push_back(rel(points[i].approximate ? Approx : "=", X, bound(i)));   // punto isolato
            ++i;
            continue;
        }
        std::size_t j = i;
        while (j < n && on[j] && inside[j + 1]) ++j;
        E low, high;
        if (i > 0) low = rel(on[i - 1] ? LessEqual : "<", bound(i - 1), X);
        if (j < n) high = rel(on[j] ? LessEqual : "<", X, bound(j));
        if (low && high) parts.push_back(logical(Op::And, {low, high}));
        else if (high) parts.push_back(high);
        else parts.push_back(rel(on[i - 1] ? GreaterEqual : ">", X, bound(i - 1)));
        i = j + 1;
    }
    if (parts.empty()) throw Message{relation ? "Nessuna soluzione reale" : "Nessun valore reale", ""};
    if (approximate) note("estremi \xE2\x89\x88");
    return logical(Op::Or, std::move(parts));
}

E Machine::inequality(const E& relation, const std::string& x) {
    if (settings.complexNumbers) note("disequazione risolta tra i numeri reali");
    std::vector<Need> list;
    const std::function<void(const E&)> walk = [&](const E& e) {
        if (e->op == Op::Rel) { needs(e->args[0], list); needs(e->args[1], list); }
        else for (const E& a : e->args) walk(a);
    };
    walk(relation);
    std::vector<std::string> names;                    // v1.35.0: con un parametro, i casi
    collectVars(relation, names);
    if (std::any_of(names.begin(), names.end(), [&](const std::string& n) { return n != x; })) {
        if (!containsVar(relation, x)) throw Refusal{"Nella disequazione manca " + x};
        return parametricInequality(relation, x);
    }
    return region(list, &relation, x);
}

E Machine::domain(const E& f, const std::string& x) {
    std::vector<Need> list;
    needs(f, list);
    const auto saved = notes;
    try { return region(list, nullptr, x); }
    catch (const Refusal&) {
        // v1.35.0: tan(x)/x: «x diverso da una famiglia» a parte, il resto per conto suo
        notes = saved;
        std::vector<Need> rest;
        std::vector<E> holes;
        for (const Need& n : list) {
            if (n.kind == Need::Kind::NonZero && containsVar(n.u, x) && period(n.u, x)) {
                const Roots r = solve(n.u, num(0), x);
                if (r.numeric || r.all || r.region) throw;
                for (const Root& q : r.list) if (std::none_of(holes.begin(), holes.end(), [&](const E& h) { return same(h->args[1], q.value); })) holes.push_back(rel(NotEqual, var(x), q.value));
            } else rest.push_back(n);
        }
        if (holes.empty()) throw;
        E where;
        try { where = region(rest, nullptr, x); } catch (const Message& w) { if (w.text.find("Ogni") != 0) throw; }
        std::vector<E> all = !where ? std::vector<E>{} : where->op == Op::And ? where->args : std::vector<E>{where};
        all.insert(all.end(), holes.begin(), holes.end());
        note("k intero qualsiasi");
        return logical(Op::And, all);
    }
}

// ---------------------------------------------------------------- nsolve
E Machine::numericSolve(const E& lhs, const E& rhs, const std::string& x, const E* from, const E* to) {
    const E f = sub(lhs, rhs);
    std::vector<std::string> names;
    collectVars(f, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    if (!names.empty()) throw Failure{"Argument ERROR: nsolve vuole una sola incognita, senza parametri"};
    std::vector<double> r;
    if (from && to) {
        const auto a = constantValue(*from, env), b = constantValue(*to, env);
        if (!a || !b || *a >= *b) throw Failure{"Argument ERROR: intervallo non valido"};
        r = findRoots(f, x, *a, *b, env, 1000);
    } else if (from) {
        const auto a = constantValue(*from, env);
        if (!a) throw Failure{"Argument ERROR: valore iniziale non valido"};
        if (const auto v = refineRoot(f, x, *a, env)) r.push_back(*v);
        else {
            for (double w : {1.0, 10.0, 100.0}) {
                r = findRoots(f, x, *a - w, *a + w, env, 400);
                if (!r.empty()) break;
            }
            if (r.size() > 1) { std::sort(r.begin(), r.end(), [&](double p, double q) { return std::abs(p - *a) < std::abs(q - *a); }); r.resize(1); }
        }
    } else {
        for (const auto& [a, b] : {std::pair{-10.0, 10.0}, std::pair{-1000.0, 1000.0}}) {
            r = findRoots(f, x, a, b, env, 1000);
            if (!r.empty()) break;
        }
    }
    std::vector<E> v;
    for (double at : r) {
        Env e = env;
        e.set(x, at);
        const Value a = evaluate(lhs, e), b = evaluate(rhs, e);
        if (a.ok() && b.ok() && std::abs(a.z - b.z) <= 1e-7 * std::max({1.0, std::abs(a.z), std::abs(b.z)})) v.push_back(rel(Approx, var(x), dec(at)));
    }
    if (v.empty()) throw Refusal{"Nessuna soluzione trovata"};
    if (v.size() > 40) throw Refusal{"Troppe soluzioni: usare un intervallo piu' stretto"};
    note("metodo numerico: possono esserci altre soluzioni");
    return logical(Op::Or, std::move(v));
}

// ---------------------------------------------------------------- sistemi lineari
E Machine::system(const std::vector<E>& equations, std::vector<std::string> unknowns) {
    const std::size_t n = unknowns.size(), m = equations.size();
    if (n > 6 || m > 6) throw Failure{"Argument ERROR: al massimo 6 equazioni e 6 incognite"};
    std::vector<E> f;
    for (const E& e : equations) {
        if (e->op != Op::Rel || e->text != "=") throw Failure{"Argument ERROR: un sistema e' fatto di equazioni (=)", e->pos, e->len};
        f.push_back(sub(e->args[0], e->args[1]));
    }
    std::vector<std::string> parameters;
    for (const E& e : f) collectVars(e, parameters);
    parameters.erase(std::remove_if(parameters.begin(), parameters.end(), [&](const std::string& p) { return std::find(unknowns.begin(), unknowns.end(), p) != unknowns.end(); }), parameters.end());

    // Coefficienti presi dalle equazioni, con i parametri in un punto generico: e' lineare?
    // quante soluzioni ha? (rango, senza Giac)
    struct Curved {};
    Env at = env;
    std::vector<std::vector<double>> rows;
    const auto value = [&](const E& e, const std::vector<double>& p) {
        for (std::size_t j = 0; j < n; ++j) at.set(unknowns[j], p[j]);
        const Value v = evaluate(e, at);
        if (!v.ok() || v.z.imag() != 0) throw Curved{};
        return v.real();
    };
    samplePoint(parameters, 2, at);
    try {
    for (const E& e : f) {
        const double c = value(e, std::vector<double>(n, 0));
        std::vector<double> row;
        for (std::size_t j = 0; j < n; ++j) { std::vector<double> p(n, 0); p[j] = 1; row.push_back(value(e, p) - c); }
        row.push_back(-c);
        for (int t = 0; t < 4; ++t) {
            std::vector<double> p;
            double expected = c;
            for (std::size_t j = 0; j < n; ++j) { p.push_back(1.7 * std::sin(3.1 * static_cast<double>(j + 1) * (t + 1)) - 0.3 * t); expected += row[j] * p.back(); }
            if (std::abs(value(e, p) - expected) > 1e-8 * (1 + std::abs(expected) + std::abs(c))) throw Curved{};
        }
        rows.push_back(std::move(row));
    }
    } catch (const Curved&) { return nonlinear(equations, unknowns); }     // v1.34.0
    const auto rank = [&](std::size_t columns) {
        auto a = rows;
        std::size_t r = 0;
        for (std::size_t c = 0; c < columns && r < a.size(); ++c) {
            std::size_t best = r;
            for (std::size_t i = r; i < a.size(); ++i) if (std::abs(a[i][c]) > std::abs(a[best][c])) best = i;
            if (std::abs(a[best][c]) < 1e-9) continue;
            std::swap(a[best], a[r]);
            for (std::size_t i = r + 1; i < a.size(); ++i) {
                const double k = a[i][c] / a[r][c];
                for (std::size_t j = c; j < columns; ++j) a[i][j] -= k * a[r][j];
            }
            ++r;
        }
        return r;
    };
    const std::size_t r = rank(n), full = rank(n + 1);
    if (r < full) {
        if (!parameters.empty()) note("per valori generici dei parametri");
        if (parameters.size() == 1) { try { parametricSystem(equations, f, unknowns, parameters[0], nullptr, false); } catch (const Refusal&) {} }
        throw Message{"Sistema impossibile", ""};
    }
    std::vector<E> eqs, vars;
    for (const E& e : equations) eqs.push_back(e);
    for (const std::string& u : unknowns) vars.push_back(var(u));
    const E answer = ask(G::LinSolve, {list(eqs), list(vars)});
    if (!answer || answer->op != Op::List || answer->args.size() != n) throw Refusal{"Nessuna forma chiusa trovata"};
    std::vector<E> values;
    for (const E& a : answer->args) { if (!elementary(a)) throw Refusal{"Nessuna forma chiusa trovata"}; values.push_back(simplest(a)); }
    // Ogni equazione, con le soluzioni al posto delle incognite, e' un'identita'.
    std::size_t open = 0;
    for (std::size_t j = 0; j < n; ++j) if (values[j]->op == Op::Var && values[j]->text == unknowns[j]) ++open;
    if (open != n - r) throw Refusal{"Risultato non verificato"};
    for (std::size_t i = 0; i < m; ++i) {
        E l = equations[i]->args[0], q = equations[i]->args[1];
        for (std::size_t j = 0; j < n; ++j) { l = substitute(l, unknowns[j], var("s_" + std::to_string(j))); q = substitute(q, unknowns[j], var("s_" + std::to_string(j))); }
        for (std::size_t j = 0; j < n; ++j) { l = substitute(l, "s_" + std::to_string(j), values[j]); q = substitute(q, "s_" + std::to_string(j), values[j]); }
        CheckOptions o;
        o.points = 6;
        if (!equalValues(l, q, env, o).ok) throw Refusal{"Risultato non verificato"};
    }
    std::vector<E> out;
    std::string loose;
    for (std::size_t j = 0; j < n; ++j) {
        if (values[j]->op == Op::Var && values[j]->text == unknowns[j]) { loose += (loose.empty() ? "" : ", ") + unknowns[j]; continue; }
        out.push_back(rel("=", var(unknowns[j]), values[j]));
    }
    if (!loose.empty()) note(loose + (loose.size() > 1 ? " qualsiasi: infinite soluzioni" : " qualsiasi: infinite soluzioni"));
    if (!parameters.empty() && open == 0 && m == n) {
        // determinante dei coefficienti diverso da zero
        std::vector<E> matrix;
        for (const E& e : f) {
            E origin = e;
            for (const std::string& u : unknowns) origin = substitute(origin, u, num(0));
            std::vector<E> row;
            for (std::size_t j = 0; j < n; ++j) {
                E one = e;
                for (std::size_t k = 0; k < n; ++k) one = substitute(one, unknowns[k], num(k == j ? 1 : 0));
                row.push_back(simplest(sub(one, origin)));
            }
            matrix.push_back(list(row));
        }
        const E det = ask(G::Determinant, {list(matrix)});
        if (!det) throw Refusal{"Nessuna forma chiusa trovata"};
        noteParameters(inv(det), "");
    } else if (!parameters.empty()) note("per valori generici dei parametri");
    if (out.empty()) throw Message{"Infinite soluzioni", ""};
    const E answer_ = logical(Op::And, std::move(out));
    if (parameters.size() == 1) { try { parametricSystem(equations, f, unknowns, parameters[0], answer_, open > 0); } catch (const Refusal&) {} }
    return answer_;
}

} // namespace fx::cas
