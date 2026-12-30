// CAS, STEPS: controlli delle righe, derivate e limiti (v1.34.0; vedi cas_steps.hpp).
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
int infinity(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
bool anyFn(const E& e, const char* name) { return contains(e, Op::Fn, name); }
E replaceAll(const E& e, const std::function<E(const E&)>& f) {       // f da' nullptr per «non e' questo»
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    bool changed = false;
    for (const E& c : e->args) { a.push_back(replaceAll(c, f)); changed = changed || a.back() != c; }
    return changed ? std::make_shared<Expr>(e->op, e->text, std::move(a)) : e;
}
E firstNode(const E& e, const char* name) {                            // il primo da sinistra, dal piu' esterno
    if (isFn(e, name)) return e;
    for (const E& a : e->args) if (const E r = firstNode(a, name)) return r;
    return nullptr;
}
E light(const E& e) { TidyOptions o; o.sortTerms = false; return tidy(e, o); }
} // namespace

std::vector<E> factorsOf(const E& e) { return e->op == Op::Mul ? e->args : std::vector<E>{e}; }
std::vector<E> termsOf(const E& e) { return e->op == Op::Add ? e->args : std::vector<E>{e}; }

void fraction(const E& e, E& top, E& bottom) {
    std::vector<E> a, b;
    for (const E& f : factorsOf(e)) {
        std::int64_t n, d;
        if (rational(f, n, d)) { a.push_back(num(n)); if (d != 1) b.push_back(num(d)); continue; }
        if (f->op == Op::Pow && rational(f->args[1], n, d) && n < 0) { b.push_back(tidy(power(f->args[0], n == -1 && d == 1 ? num(1) : tidy(neg(f->args[1]))))); continue; }
        a.push_back(f);
    }
    if (a.size() > 1) a.erase(std::remove_if(a.begin(), a.end(), [](const E& v) { return isNum(v, 1); }), a.end());
    top = mul(a);
    bottom = mul(b);
}
bool linearIn(Machine& m, const E& e, const std::string& x, E& a, E& b) {
    if (!containsVar(e, x) || !isPolynomial(e, x)) return false;
    b = tidy(substitute(e, x, num(0)));
    a = m.simplest(sub(substitute(e, x, num(1)), b));
    return !containsVar(a, x) && !isNum(a, 0) && m.verified(e, add({mul({a, var(x)}), b}));
}

// ---------------------------------------------------------------- controlli
E Steps::resolved(const E& line) {
    return replaceAll(line, [&](const E& e) -> E {
        if (isFn(e, "diff")) {
            const E u = resolved(e->args[0]), d = m.ask(G::Diff, {u, e->args[1]});
            if (!d || !Machine::readable(d)) throw NoSteps{};
            return d;
        }
        if (isFn(e, "det")) return m.determinant(e->args[0]);
        if (isFn(e, "limit")) {
            std::int64_t s = 0, d;
            if (e->args.size() > 3 && !rational(e->args[3], s, d)) throw NoSteps{};
            const auto notes = m.notes;
            const E v = m.limit(resolved(e->args[0]), e->args[1]->text, e->args[2], static_cast<int>(s));
            m.notes = notes;
            return v;
        }
        return nullptr;
    });
}
void Steps::checkEqual(const E& result) {
    for (const Step& s : out) {
        if (s.link != Link::Start && s.link != Link::Equal) continue;
        E r = resolved(s.line);
        if (infinity(result)) {
            // e^∞, −∞·2…: il segno dell'infinito
            const auto value = [&](const E& big) {
                const std::function<E(const E&)> put = [&](const E& e) -> E { return isConst(e, "inf") ? big : nullptr; };
                return constantValue(replaceAll(r, put), m.env);
            };
            const E t = tidy(r);
            if (infinity(t) == infinity(result)) continue;
            const auto a = value(num(1000)), b = value(num(100000));
            if (!a || !b || infinity(result) * *b <= infinity(result) * *a || infinity(result) * *b < 50) throw NoSteps{};
            continue;
        }
        if (contains(r, Op::Const, "inf")) {             // e^(−∞) = 0
            const auto want = constantValue(result, m.env);
            const std::function<E(const E&)> put = [&](const E& e) -> E { return isConst(e, "inf") ? num(500) : nullptr; };
            const Value v = evaluate(replaceAll(r, put), m.env);
            if (!want || !((v.ok() && std::abs(v.real() - *want) < 1e-2) || (v.tiny && *want == 0))) throw NoSteps{};
            continue;
        }
        CheckOptions o;
        o.conditions = m.conditions;
        o.mayShrink = true;
        if (equalValues(result, r, m.env, o).ok) continue;
        std::vector<std::string> names;
        collectVars(r, names);
        if (names.empty() && m.sign(sub(result, r)) == Sign::Zero) continue;      // numeri: la differenza e' proprio zero
        // una riga puo' valere in piu' punti del risultato, mai avere un valore diverso
        if (!m.verified(r, result, true)) throw NoSteps{};
    }
}

// Ogni riga di una primitiva, derivata, ridà la funzione: gli ∫ ancora scritti si derivano con
// la loro definizione, la nuova variabile con la regola della catena. Niente integrali di Giac.
void Steps::checkPrimitives(const E& f, const std::string& x, const std::vector<std::pair<std::string, E>>& changes) {
    const auto back = [&](E e) { for (auto it = changes.rbegin(); it != changes.rend(); ++it) e = substitute(e, it->first, it->second); return e; };
    for (const Step& s : out) {
        if (s.link != Link::Start && s.link != Link::Equal) continue;
        std::vector<E> nodes;
        const E L = replaceAll(s.line, [&](const E& e) -> E {
            if (!isFn(e, "int")) return nullptr;
            for (std::size_t i = 0; i < nodes.size(); ++i) if (same(nodes[i], e)) return var("q_" + std::to_string(i));
            nodes.push_back(e);
            return var("q_" + std::to_string(nodes.size() - 1));
        });
        const E plain = back(L);
        std::vector<E> total;
        const auto derive = [&](const E& e, const std::string& v) { const E d = m.ask(G::Diff, {e, var(v)}); if (!d || !Machine::readable(d)) throw NoSteps{}; return d; };
        total.push_back(derive(plain, x));
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            const std::string v = nodes[i]->args[1]->text;
            E inside = back(nodes[i]->args[0]);
            if (v != x) {
                const auto it = std::find_if(changes.begin(), changes.end(), [&](const auto& c) { return c.first == v; });
                if (it == changes.end()) throw NoSteps{};
                inside = mul({inside, derive(back(it->second), x)});
            }
            total.push_back(mul({derive(plain, "q_" + std::to_string(i)), inside}));
        }
        const E d = add(total);
        for (std::size_t i = 0; i < nodes.size(); ++i) if (containsVar(d, "q_" + std::to_string(i))) throw NoSteps{};
        CheckOptions o;
        o.conditions = m.conditions;
        o.mayShrink = true;
        if (!equalValues(f, d, m.env, o).ok) throw NoSteps{};
    }
}
void Steps::checkFacts() {
    for (const Step& s : out) {
        if (s.link != Link::Fact || !s.line) continue;
        if (s.also) {                                    // line ⇔ also, nella stessa variabile
            std::vector<std::string> names;
            collectVars(s.line, names);
            if (names.size() != 1) throw NoSteps{};
            int seen = 0;
            for (int k = 0; k < 90; ++k) {
                Env e = m.env;
                samplePoint(names, k, e);
                // i lati devono esistere: fuori dal dominio la riga non dice niente
                const auto a = holds(s.line, e), b = holds(s.also, e);
                if (!a || !b) continue;
                ++seen;
                if (*a != *b) throw NoSteps{};
            }
            if (seen < 5) throw NoSteps{};
            continue;
        }
        if (s.line->op != Op::Rel || s.line->text != "=") throw NoSteps{};
        const E l = resolved(s.line->args[0]), r = resolved(s.line->args[1]);
        if (l->op == Op::Var) continue;                  // una definizione: t=x², Δ e p si scrivono con i numeri
        if (infinity(r)) { if (infinity(tidy(l)) != infinity(r)) throw NoSteps{}; continue; }
        std::vector<std::string> names;
        collectVars(s.line, names);
        if (names.empty() ? m.sign(sub(l, r)) != Sign::Zero : !m.verified(l, r, true)) throw NoSteps{};
    }
}

// ---------------------------------------------------------------- derivate
namespace {
struct Rule { std::string text; E value; };
struct Deriver {
    Machine& m;
    const std::string x;
    E D(const E& u) const { return fn("diff", {u, var(x)}); }
    // f'(u)·u': senza il fattore 1 quando u = x
    E chain(const E& outer, const E& u) const { return u->op == Op::Var ? outer : mul({outer, D(u)}); }
    Rule rule(const E& u) const {
        if (!containsVar(u, x)) return {"Derivata di una costante: 0", num(0)};
        if (u->op == Op::Var) return {"Derivata di " + x + ": 1", num(1)};
        if (u->op == Op::Add) { std::vector<E> v; for (const E& t : u->args) v.push_back(D(t)); return {"Derivata di una somma: (f+g)\xE2\x80\xB2=f\xE2\x80\xB2+g\xE2\x80\xB2", add(v)}; }
        if (u->op == Op::Mul) {
            std::vector<E> constants, rest;
            for (const E& f : u->args) (containsVar(f, x) ? rest : constants).push_back(f);
            if (!constants.empty()) return {"Costante per una funzione: (k f)\xE2\x80\xB2=k f\xE2\x80\xB2", mul({mul(constants), D(mul(rest))})};
            E top, bottom;
            fraction(u, top, bottom);
            if (containsVar(bottom, x)) {
                if (!containsVar(top, x)) return {"Reciproco: (1/g)\xE2\x80\xB2=-g\xE2\x80\xB2/g\xC2\xB2", mul({num(-1), top, D(bottom), power(bottom, num(-2))})};
                return {"Quoziente: (f/g)\xE2\x80\xB2=(f\xE2\x80\xB2g-f g\xE2\x80\xB2)/g\xC2\xB2", mul({sub(mul({D(top), bottom}), mul({top, D(bottom)})), power(bottom, num(-2))})};
            }
            const E f = rest[0], g = mul(std::vector<E>(rest.begin() + 1, rest.end()));
            return {"Prodotto: (f g)\xE2\x80\xB2=f\xE2\x80\xB2g+f g\xE2\x80\xB2", add({mul({D(f), g}), mul({f, D(g)})})};
        }
        if (u->op == Op::Pow) {
            const E& b = u->args[0];
            const E& n = u->args[1];
            if (!containsVar(n, x)) {
                const E less = tidy(sub(n, num(1)));
                const E outer = mul({n, power(b, less)});
                if (b->op == Op::Var) return {"Potenza: (x\xE2\x81\xBF)\xE2\x80\xB2=n x\xE2\x81\xBF\xE2\x81\xBB\xC2\xB9", outer};
                if (isNum(n, -1)) return {"Reciproco: (1/g)\xE2\x80\xB2=-g\xE2\x80\xB2/g\xC2\xB2", mul({num(-1), D(b), power(b, num(-2))})};
                return {"Potenza di una funzione: (f\xE2\x81\xBF)\xE2\x80\xB2=n f\xE2\x81\xBF\xE2\x81\xBB\xC2\xB9 f\xE2\x80\xB2", mul({outer, D(b)})};
            }
            if (isConst(b, "e")) return {n->op == Op::Var ? "Esponenziale: (e^x)\xE2\x80\xB2=e^x" : "Esponenziale: (e^f)\xE2\x80\xB2=e^f f\xE2\x80\xB2", chain(u, n)};
            if (!containsVar(b, x)) return {"Esponenziale: (a^f)\xE2\x80\xB2=a^f ln(a) f\xE2\x80\xB2", chain(mul({u, fn("ln", {b})}), n)};
            return {"Potenza con base ed esponente variabili: f^g=e^(g ln f)", mul({u, D(mul({n, fn("ln", {b})}))})};
        }
        if (u->op == Op::Fn && u->args.size() == 1) {
            const E& g = u->args[0];
            const E g2 = power(g, num(2));
            const bool here = g->op == Op::Var;
            const std::string f = u->text, tail = here ? "" : ", per la derivata di dentro";
            if (f == "sin") return {"(sin)\xE2\x80\xB2=cos" + tail, chain(fn("cos", {g}), g)};
            if (f == "cos") return {"(cos)\xE2\x80\xB2=-sin" + tail, chain(neg(fn("sin", {g})), g)};
            if (f == "tan") return {"(tan)\xE2\x80\xB2=1/cos\xC2\xB2" + tail, chain(power(fn("cos", {g}), num(-2)), g)};
            if (f == "ln") return {"(ln)\xE2\x80\xB2=1/x" + tail, chain(inv(g), g)};
            if (f == "log") return {"(log)\xE2\x80\xB2=1/(x ln 10)" + tail, chain(inv(mul({g, fn("ln", {num(10)})})), g)};
            if (f == "sqrt") return {"(\xE2\x88\x9A)\xE2\x80\xB2=1/(2\xE2\x88\x9A)" + tail, chain(inv(mul({num(2), u})), g)};
            if (f == "asin") return {"(asin)\xE2\x80\xB2=1/\xE2\x88\x9A(1-x\xC2\xB2)" + tail, chain(inv(fn("sqrt", {sub(num(1), g2)})), g)};
            if (f == "acos") return {"(acos)\xE2\x80\xB2=-1/\xE2\x88\x9A(1-x\xC2\xB2)" + tail, chain(neg(inv(fn("sqrt", {sub(num(1), g2)}))), g)};
            if (f == "atan") return {"(atan)\xE2\x80\xB2=1/(1+x\xC2\xB2)" + tail, chain(inv(add({num(1), g2})), g)};
            if (f == "abs") return {"(|x|)\xE2\x80\xB2=|x|/x" + tail, chain(mul({u, inv(g)}), g)};
            if (f == "sinh") return {"(sinh)\xE2\x80\xB2=cosh" + tail, chain(fn("cosh", {g}), g)};
            if (f == "cosh") return {"(cosh)\xE2\x80\xB2=sinh" + tail, chain(fn("sinh", {g}), g)};
            if (f == "tanh") return {"(tanh)\xE2\x80\xB2=1/cosh\xC2\xB2" + tail, chain(power(fn("cosh", {g}), num(-2)), g)};
        }
        throw NoSteps{};
    }
    // Una regola per volta, a tutte le derivate ancora scritte che la usano; le costanti e x insieme.
    bool next(const E& line, std::string& text_, E& out) const {
        const E first = firstNode(line, "diff");
        if (!first) return false;
        const Rule r = rule(first->args[0]);
        const bool easy = r.text.find("costante: 0") != std::string::npos || r.text.find(": 1") != std::string::npos;
        text_ = easy ? "Derivate delle costanti e di " + x : r.text;
        const std::function<E(const E&)> put = [&](const E& e) -> E {
            if (!isFn(e, "diff")) return nullptr;
            const Rule q = rule(e->args[0]);
            const bool simple = q.text.find("costante: 0") != std::string::npos || q.text.find(": 1") != std::string::npos;
            return (easy ? simple : q.text == r.text) ? q.value : e;
        };
        out = light(replaceAll(line, put));
        return true;
    }
};
} // namespace

void Steps::derivative(const E& f, const std::string& x, int order, const E& result) {
    if (order < 1 || order > 4) throw NoSteps{};
    if (m.env.angle != AngleUnit::Radian && (anyFn(f, "sin") || anyFn(f, "cos") || anyFn(f, "tan") || anyFn(f, "asin") || anyFn(f, "acos") || anyFn(f, "atan"))) throw NoSteps{};
    const Deriver d{m, x};
    E g = tidy(f);
    std::vector<Step> all;
    for (int k = 1; k <= order; ++k) {
        out.clear();
        E line = d.D(g);
        start(line, order > 1 ? "Derivata di ordine " + std::to_string(k) : "Si parte da");
        std::string text_;
        for (int guard = 0;; ++guard) {
            E n;
            if (!d.next(line, text_, n)) break;
            if (guard > 60) throw NoSteps{};
            equal(text_, n);
            line = n;
        }
        const E end = k == order ? result : m.simplest(line);
        if (!same(line, end)) equal("Si semplifica", end);
        checkEqual(end);
        all.insert(all.end(), out.begin(), out.end());
        g = end;
    }
    out = std::move(all);
}

// ---------------------------------------------------------------- limiti
namespace {
struct Limiter {
    Steps& s;
    Machine& m;
    const std::string x;
    const E at;
    const int side;

    E L(const E& u) const { return side ? fn("limit", {u, var(x), at, num(side)}) : fn("limit", {u, var(x), at}); }
    E value(const E& u) const {                                          // limite calcolato (nullptr: non esiste o non si sa)
        const auto notes = m.notes;
        E v;
        try { v = containsVar(u, x) ? m.limit(u, x, at, side) : u; } catch (const Message&) {} catch (const Refusal&) {}
        m.notes = notes;
        return v;
    }
    bool zero(const E& v) const { return v && isNum(v, 0); }
    std::string toward(const E& v) const { return isConst(v, "inf") ? "+\xE2\x88\x9E" : human(v); }

    struct Out { std::string rule; E value; std::string note; bool done{false}; };
    // sin(u)/u e gli altri limiti notevoli, con u → 0 (o e: (1+1/w)^w con w → ∞)
    bool notable(const E& f, Out& o) const {
        std::vector<E> inner;
        const std::function<void(const E&)> walk = [&](const E& e) {
            if (e->op == Op::Fn && e->args.size() == 1 && containsVar(e->args[0], x)) inner.push_back(e->args[0]);
            if (e->op == Op::Pow && isConst(e->args[0], "e") && containsVar(e->args[1], x)) inner.push_back(e->args[1]);
            for (const E& a : e->args) walk(a);
        };
        walk(f);
        for (E u : inner) {
            struct Known { const char* name; E form, limit; };
            std::vector<Known> list;
            const E one = num(1);
            if (anyFn(f, "ln")) { const E w = tidy(sub(u, one)); if (zero(value(w))) list.push_back({"ln(1+t)/t\xE2\x86\x92" "1", mul({fn("ln", {u}), inv(w)}), one}); u = zero(value(u)) ? u : w; }
            if (!zero(value(u))) continue;
            if (m.env.angle == AngleUnit::Radian) {
                list.push_back({"sin(t)/t\xE2\x86\x92" "1", mul({fn("sin", {u}), inv(u)}), one});
                list.push_back({"(1-cos(t))/t\xC2\xB2\xE2\x86\x92" "1/2", mul({sub(one, fn("cos", {u})), power(u, num(-2))}), inv(num(2))});
                list.push_back({"tan(t)/t\xE2\x86\x92" "1", mul({fn("tan", {u}), inv(u)}), one});
                list.push_back({"asin(t)/t\xE2\x86\x92" "1", mul({fn("asin", {u}), inv(u)}), one});
                list.push_back({"atan(t)/t\xE2\x86\x92" "1", mul({fn("atan", {u}), inv(u)}), one});
            }
            list.push_back({"(e^t-1)/t\xE2\x86\x92" "1", mul({sub(power(constant("e"), u), one), inv(u)}), one});
            for (const Known& k : list) {
                const E r = m.simplest(mul({f, inv(k.form)}));
                if (containsVar(r, x) || !Machine::readable(r) || !m.verified(f, mul({r, k.form}), true)) continue;
                o.rule = std::string("Limite notevole: ") + k.name;
                o.note = "con t=" + human(u) + ", che tende a 0";
                if (!isNum(r, 1) || !same(light(k.form), light(f))) s.equal("Si scrive con il limite notevole", isNum(r, 1) ? L(k.form) : mul({r, L(k.form)}));
                o.value = light(mul({r, k.limit}));
                return true;
            }
        }
        return false;
    }
    bool continuous(const E& f) const {
        if (infinity(at) || contains(f, Op::Fn, "piecewise") || contains(f, Op::Fn, "sign") || contains(f, Op::Fn, "floor") || contains(f, Op::Fn, "ceil")) return false;
        std::vector<Need> n;
        m.needs(substitute(f, x, at), n);
        return std::all_of(n.begin(), n.end(), [&](const Need& q) { const Sign z = m.sign(q.u); return z == Sign::Positive || (z == Sign::Negative && q.kind == Need::Kind::NonZero); });
    }
    // Un passo su lim f: la riga nuova al posto del nodo (con altri limiti dentro, o il valore)
    Out step(const E& f, int depth) const {
        Out o;
        if (!containsVar(f, x)) return {"Limite di una costante", f, "", true};
        if (continuous(f)) {
            const E raw = substitute(f, x, at), v = m.simplest(raw);
            const std::string shown = human(raw);
            return {"Sostituzione diretta: la funzione \xC3\xA8 continua in " + human(at), v, shown == human(v) || shown.size() < 4 ? "" : shown, true};
        }
        if (anyFn(f, "abs") && !infinity(at)) {
            // vicino al punto l'argomento ha un segno solo: |u| = u oppure |u| = −u
            const auto p = constantValue(at, m.env);
            std::string how;
            const std::function<E(const E&)> open_ = [&](const E& e) -> E {
                if (!isFn(e, "abs") || !containsVar(e, x) || !p) return nullptr;
                int sign_ = 0;
                for (int k : side ? std::vector<int>{side} : std::vector<int>{-1, 1})
                    for (double h : {1e-3, 1e-5, 1e-7}) {
                        Env v = m.env;
                        v.set(x, *p + k * h * std::max(1.0, std::abs(*p)));
                        const Value y = evaluate(e->args[0], v);
                        const int now = !y.ok() ? 0 : y.real() > 8 * y.error ? 1 : y.real() < -8 * y.error ? -1 : 0;
                        if (!now || (sign_ && now != sign_)) return nullptr;
                        sign_ = now;
                    }
                how = human(e) + "=" + human(sign_ > 0 ? e->args[0] : tidy(neg(e->args[0])));
                return sign_ > 0 ? e->args[0] : tidy(neg(e->args[0]));
            };
            const E g = replaceAll(f, open_);
            if (!how.empty()) return {"Vicino al punto il valore assoluto si apre", L(m.simplest(g)), how};
        }
        if (notable(f, o)) return o;
        const E t = light(f);
        E top, bottom;
        fraction(t, top, bottom);
        // potenza con base ed esponente variabili
        if (f->op == Op::Pow && containsVar(f->args[1], x) && !isConst(f->args[0], "e")) {
            if (containsVar(f->args[0], x)) return {"f^g=e^(g ln f)", power(constant("e"), L(mul({f->args[1], fn("ln", {f->args[0]})}))), "forma indeterminata con base ed esponente variabili"};
        }
        if (f->op == Op::Pow && isConst(f->args[0], "e")) return {"L'esponenziale \xC3\xA8 continua: si calcola l'esponente", power(constant("e"), L(f->args[1])), ""};
        const bool rationalTop = isPolynomial(top, x), rationalBottom = isPolynomial(bottom, x);
        if (infinity(at) && rationalTop && rationalBottom && containsVar(f, x)) {
            const auto degree = [&](const E& p) { const E c = m.ask(G::Coefficients, {p, var(x)}); if (!c || c->op != Op::List) throw NoSteps{}; return static_cast<int>(c->args.size()) - 1; };
            if (!containsVar(top, x)) return {"Una costante divisa per un infinito tende a 0", num(0), "", true};
            if (!containsVar(bottom, x) && top->op != Op::Add) {
                const E v = value(f);
                if (!v) throw NoSteps{};
                return {"La potenza tende a " + toward(v), v, "", true};
            }
            const int n = degree(top), d = containsVar(bottom, x) ? degree(bottom) : 0;
            const auto divided = [&](const E& p, int k) { if (!k) return p; std::vector<E> v; for (const E& q : termsOf(tidy(m.ask(G::Expand, {p})))) v.push_back(light(mul({q, power(var(x), num(-k))}))); return add(v); };
            const E a = divided(top, n), b = d ? divided(bottom, d) : bottom;
            const E inside = d ? mul({a, inv(b)}) : isNum(bottom, 1) ? a : mul({a, inv(bottom)});
            const E lead = n == d ? inside : mul({power(var(x), num(n - d)), inside});
            s.equal(d ? "Si raccoglie la potenza di grado massimo sopra e sotto" : "Si raccoglie la potenza di grado massimo", L(lead), d ? "forma \xE2\x88\x9E/\xE2\x88\x9E" : "");
            const E v = value(f);
            if (!v) throw NoSteps{};
            return {"I termini con " + x + " al denominatore tendono a 0", v, "", true};
        }
        if (f->op == Op::Add) {
            // ∞−∞ con radici: il coniugato
            bool roots = false, opposite = false;
            int plus_ = 0, minus_ = 0;
            for (const E& a : f->args) { const E v = value(a); if (!v) continue; plus_ += infinity(v) > 0; minus_ += infinity(v) < 0; roots = roots || anyFn(a, "sqrt"); }
            opposite = plus_ && minus_;
            if (opposite && roots && f->args.size() >= 2) {
                std::vector<E> a, b;
                for (const E& q : f->args) (anyFn(q, "sqrt") && a.empty() ? a : b).push_back(q);
                const E A = add(a), B = tidy(neg(add(b)));
                const E numerator = m.simplest(sub(power(A, num(2)), power(B, num(2))));
                if (isNum(numerator, 0)) return {"Si semplifica", num(0), "", true};
                return {"Razionalizzazione: si moltiplica e si divide per " + human(tidy(add({A, B}))), L(mul({numerator, inv(add({A, B}))})), "forma \xE2\x88\x9E-\xE2\x88\x9E"};
            }
            if (!opposite) {
                std::vector<E> v;
                bool all = true;
                for (const E& a : f->args) { all = all && value(a); v.push_back(containsVar(a, x) ? L(a) : a); }
                if (all) return {"Limite di una somma", add(v), ""};
            }
            const E one = m.attempt(G::Normal, {f});
            if (one && Machine::readable(one) && one->op != Op::Add && !same(tidy(one), tidy(f))) return {"Un solo denominatore", L(tidy(one)), opposite ? "forma \xE2\x88\x9E-\xE2\x88\x9E" : ""};
            // ln x − x = x (ln x / x − 1)
            throw NoSteps{};
        }
        if (containsVar(bottom, x)) {
            const E a = value(top), b = value(bottom);
            const bool small = zero(a) && zero(b), big = a && b && infinity(a) && infinity(b);
            if (small && rationalTop && rationalBottom) {
                const E p = m.ask(G::Factor, {top}), q = m.ask(G::Factor, {bottom});
                const E common = m.ask(G::Normal, {f});      // senza il fattore comune, anche se la forma non e' piu' corta
                const E reduced = common && Machine::readable(common) ? tidy(common) : m.simplest(f);
                if (!p || !q || same(tidy(mul({p, inv(q)})), tidy(f))) return {"Si semplifica", L(reduced), "forma 0/0"};
                s.equal("Si scompongono numeratore e denominatore", L(mul({tidy(p), inv(tidy(q))})), "forma 0/0");
                return {"Si semplifica il fattore che si annulla", L(reduced), ""};
            }
            if (small && (anyFn(top, "sqrt") || anyFn(bottom, "sqrt"))) {
                // (√A − B)/(x−a): il coniugato
                const bool above = anyFn(top, "sqrt");
                const E r = above ? top : bottom;
                if (r->op == Op::Add && r->args.size() >= 2) {
                    std::vector<E> p, q;
                    for (const E& c : r->args) (anyFn(c, "sqrt") && p.empty() ? p : q).push_back(c);
                    const E A = add(p), B = tidy(neg(add(q))), plus_ = tidy(add({A, B}));
                    const E square = m.simplest(sub(power(A, num(2)), power(B, num(2))));
                    const E next = above ? mul({square, inv(mul({bottom, plus_}))}) : mul({top, plus_, inv(square)});
                    s.equal("Razionalizzazione: si moltiplica e si divide per " + human(plus_), L(next), "forma 0/0");
                    E n2, d2;
                    const E shorter = m.simplest(above ? mul({square, inv(bottom)}) : mul({top, inv(square)}));
                    return {"Si semplifica il fattore che si annulla", L(above ? light(mul({shorter, inv(plus_)})) : light(mul({shorter, plus_}))), ""};
                }
            }
            if (big && infinity(at) && (anyFn(f, "sqrt"))) {
                // √(ax²+bx+c) = |x|·√(a+b/x+c/x²): si raccoglie la potenza di grado massimo
                const int sign_ = infinity(at);
                double most[2] = {0, 0};
                const auto degree = [&](const E& p) { const E c = m.ask(G::Coefficients, {p, var(x)}); if (!c || c->op != Op::List) throw NoSteps{}; return static_cast<int>(c->args.size()) - 1; };
                struct Part { std::vector<std::pair<E, int>> t; };          // termine e suo grado
                const auto split_ = [&](const E& whole, double& top_) {
                    Part p;
                    for (const E& q : termsOf(tidy(whole))) {
                        int k = 0;
                        for (const E& g : factorsOf(q)) {
                            if (!containsVar(g, x)) continue;
                            if (isPolynomial(g, x)) k += degree(g);
                            else if (isFn(g, "sqrt") && isPolynomial(g->args[0], x) && degree(g->args[0]) % 2 == 0) k += degree(g->args[0]) / 2;
                            else throw NoSteps{};
                        }
                        top_ = std::max(top_, static_cast<double>(k));
                        p.t.emplace_back(q, k);
                    }
                    return p;
                };
                const Part a_ = split_(top, most[0]), b_ = split_(bottom, most[1]);
                const auto divided = [&](const Part& p, int k) {
                    std::vector<E> v;
                    for (const auto& [q, unused] : p.t) {
                        std::vector<E> g;
                        int left = k;
                        for (const E& w : factorsOf(q)) {
                            if (!isFn(w, "sqrt") || !containsVar(w, x)) { g.push_back(w); continue; }
                            const int j = degree(w->args[0]);
                            std::vector<E> inside;
                            for (const E& c : termsOf(w->args[0])) inside.push_back(light(mul({c, power(var(x), num(-j))})));
                            if (sign_ < 0 && (j / 2) % 2) g.push_back(num(-1));
                            g.push_back(fn("sqrt", {add(inside)}));
                            left -= j / 2;
                        }
                        if (left) g.push_back(power(var(x), num(-left)));
                        v.push_back(light(mul(g)));
                    }
                    return add(v);
                };
                const int n = static_cast<int>(most[0]), d = static_cast<int>(most[1]);
                const E inside = mul({divided(a_, n), inv(divided(b_, d))});
                s.equal(sign_ > 0 ? "Si raccoglie la potenza di grado massimo (x>0: \xE2\x88\x9A(x\xC2\xB2)=x)" : "Si raccoglie la potenza di grado massimo (x<0: \xE2\x88\x9A(x\xC2\xB2)=-x)", L(n == d ? inside : mul({power(var(x), num(n - d)), inside})), "forma \xE2\x88\x9E/\xE2\x88\x9E");
                const E v = value(f);
                if (!v) throw NoSteps{};
                return {"I termini con " + x + " al denominatore tendono a 0", v, "", true};
            }
            if ((small || big) && depth < 6) {
                const E n = m.ask(G::Diff, {top, var(x)}), d = m.ask(G::Diff, {bottom, var(x)});
                if (!n || !d || !Machine::readable(n) || !Machine::readable(d)) throw NoSteps{};
                const E q = light(mul({m.simplest(n), inv(m.simplest(d))}));
                return {"De l'Hospital: si derivano numeratore e denominatore", L(q), small ? "forma 0/0" : "forma \xE2\x88\x9E/\xE2\x88\x9E"};
            }
            if (a && b && zero(b) && !zero(a)) {
                const E v = value(f);
                if (!v || !infinity(v)) throw NoSteps{};
                return {"Il numeratore tende a " + toward(a) + ", il denominatore a 0: il quoziente a " + toward(v), v, "", true};
            }
            if (a && b && !infinity(a) && infinity(b)) return {"Numeratore limitato, denominatore infinito", num(0), "", true};
            if (a && b && infinity(a) && !infinity(b) && !zero(b)) { const E v = value(f); if (!v) throw NoSteps{}; return {"Numeratore infinito, denominatore finito", v, "", true}; }
            if (a && b && !infinity(a) && !infinity(b) && !zero(b)) return {"Limite di un quoziente", mul({L(top), inv(L(bottom))}), ""};
            if (a && b && infinity(a) && zero(b)) { const E v = value(f); if (!v) throw NoSteps{}; return {"Numeratore infinito, denominatore che tende a 0", v, "", true}; }
            throw NoSteps{};
        }
        if (t->op == Op::Mul) {
            std::vector<E> constants, rest;
            for (const E& a : t->args) (containsVar(a, x) ? rest : constants).push_back(a);
            if (!constants.empty()) return {"Si porta fuori la costante", mul({mul(constants), L(mul(rest))}), ""};
            // 0·∞: un fattore passa al denominatore (il logaritmo e l'esponenziale restano sopra)
            std::vector<E> small, big, other;
            for (const E& a : rest) { const E v = value(a); if (!v) throw NoSteps{}; (zero(v) ? small : infinity(v) ? big : other).push_back(a); }
            if (!small.empty() && !big.empty()) {
                const E z = mul(small), w = mul(big);
                const bool keepBig = anyFn(w, "ln");
                std::vector<E> v = other;
                v.push_back(keepBig ? w : z);
                E lower = light(inv(keepBig ? z : w));
                if (contains(z, Op::Const, "e") && z->op == Op::Pow) { v.back() = w; lower = light(inv(z)); }
                const E upper = mul(v);
                if (depth > 6) throw NoSteps{};
                s.equal("Si scrive come quoziente", L(mul({upper, power(lower, num(-1))})), "forma 0\xC2\xB7\xE2\x88\x9E");
                const E n = m.ask(G::Diff, {upper, var(x)}), d = m.ask(G::Diff, {lower, var(x)});
                if (!n || !d || !Machine::readable(n) || !Machine::readable(d)) throw NoSteps{};
                return {"De l'Hospital: si derivano numeratore e denominatore", L(m.simplest(mul({n, inv(d)}))), "(" + human(m.simplest(n)) + ")/(" + human(m.simplest(d)) + ")"};
            }
            if (small.empty() || big.empty()) {
                const E v = value(t);
                if (!v) throw NoSteps{};
                return {"Limite di un prodotto", v, "", true};
            }
        }
        if (t->op == Op::Fn && t->args.size() == 1) {
            const E inner = value(t->args[0]);
            const E v = value(t);
            if (!inner || !v) throw NoSteps{};
            return {"L'argomento tende a " + toward(inner), v, "", true};
        }
        if (t->op == Op::Pow || t->op == Op::Var) { const E v = value(t); if (!v) throw NoSteps{}; return {"Limite di una potenza", v, "", true}; }
        throw NoSteps{};
    }
    void run(const E& f, const E& result) {
        E line = L(f);
        s.start(line);
        for (int guard = 0; guard < 14; ++guard) {
            const E node = firstNode(line, "limit");
            if (!node) break;
            const std::size_t before = s.out.size();
            const Out o = step(node->args[0], guard);
            // le righe scritte dentro step() riguardano solo il nodo: si rimettono nella riga
            for (std::size_t i = before; i < s.out.size(); ++i) { const E part = s.out[i].line; bool once = false; s.out[i].line = replaceAll(line, [&](const E& e) -> E { if (!once && same(e, node)) { once = true; return part; } return nullptr; }); }
            bool once = false;
            line = replaceAll(line, [&](const E& e) -> E { if (!once && same(e, node)) { once = true; return o.value; } return nullptr; });
            // valori tutti trovati: i conti con gli infiniti li chiude il risultato
            s.equal(o.rule, line, o.note);
        }
        if (firstNode(line, "limit")) throw NoSteps{};
        if (!same(tidy(line), tidy(result))) s.equal("Si calcola", result);
        else s.out.back().line = result;
    }
};
} // namespace

void Steps::limit(const E& f, const std::string& x, const E& at, int side, const E& result, const std::string& message) {
    const E g = tidy(f);
    if (result) {
        Limiter{*this, m, x, at, side}.run(g, result);
        checkEqual(result);
        return;
    }
    // «non esiste»: i due lati, ciascuno con i suoi passaggi
    if (side || infinity(at) || message.find("da sinistra") == std::string::npos) throw NoSteps{};
    std::vector<Step> all;
    all.push_back({Link::Start, "Si studiano i due lati", fn("limit", {f, var(x), at}), nullptr, {}});
    for (int k : {-1, 1}) {
        const auto notes = m.notes;
        const E v = m.limit(g, x, at, k);
        m.notes = notes;
        out.clear();
        Limiter{*this, m, x, at, k}.run(g, v);
        checkEqual(v);
        out[0].rule = k < 0 ? "Da sinistra" : "Da destra";
        all.insert(all.end(), out.begin(), out.end());
    }
    out = std::move(all);
}

// ---------------------------------------------------------------- comando
// Il risultato e' gia' quello del CAS; qui si aggiungono i passaggi, o si dice che non ci sono.
void Machine::explain(const std::function<void(Steps&)>& write) {
    const auto saved = notes;
    const auto settings_ = settings;
    const Env env_ = env;
    Steps s(*this);
    bool found = false;
    try {
        write(s);
        found = s.out.size() > 1;
    } catch (const NoSteps&) {} catch (const Refusal&) {} catch (const Message&) {} catch (const Failure&) {}
    catch (const port::detail::StopError&) { if (!Job::recover()) throw; }
    notes = saved;
    settings = settings_;
    env = env_;
    details.clear();
    if (!found) { note("passaggi non trovati: c'\xC3\xA8 solo il risultato"); return; }
    for (const Step& q : s.out) details.push_back({q.link, q.rule, q.line ? text(q.line) : std::string(), q.also ? text(q.also) : std::string(), q.note});
    // il testo si deve rileggere: altrimenti niente passaggi
    for (const Detail& d : details) if (!d.text.empty()) try { (void)parseStored(d.text); } catch (const std::exception&) { details.clear(); note("passaggi non trovati: c'\xC3\xA8 solo il risultato"); return; }
}

} // namespace fx::cas
