// CAS (v1.35.0, CA-77, CA-78, CA-74): equazioni differenziali con i metodi dei libri. Il tipo lo riconosce
// il nostro codice, che esegue anche il metodo; Giac fa solo integrali e semplificazioni. Ogni passo
// va in `trail`: sono i passaggi di steps(dsolve(…)), cioe' il calcolo vero.
//
// Controllo: una soluzione esplicita si sostituisce nell'equazione; una implicita nasce da un
// integrale primo Φ(x,y), e Φx + Φy·y' deve essere identicamente nulla.
#include "cas_ode.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>

namespace fx::cas {
namespace {
const E C1 = var("C_1"), C2 = var("C_2");
const Refusal kUnverified{"Risultato non verificato"};
E replaceAll(const E& e, const std::function<E(const E&)>& f) {
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaceAll(c, f));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
// |x| → x dove una costante di segno non conta (fattore integrante, costante arbitraria)
E stripAbs(const E& e) { return replaceAll(e, [](const E& n) -> E { return isFn(n, "abs") ? stripAbs(n->args[0]) : nullptr; }); }
// ln((1−sin u)/(1+sin u))/2 = −ln|1/cos u + tan u|, come lo scrivono i libri
E secant(const E& e) {
    return replaceAll(e, [](const E& n) -> E {
        if (n->op != Op::Mul) return nullptr;
        std::vector<E> rest;
        E u;
        std::int64_t a = 1, b = 1;
        for (const E& f : n->args) {
            std::int64_t p, q;
            if (rational(f, p, q)) { a *= p; b *= q; continue; }
            if (isFn(f, "ln") && !u) {
                E top, bottom;
                for (const E& g : f->args[0]->op == Op::Mul ? f->args[0]->args : std::vector<E>{}) { if (g->op == Op::Pow && isNum(g->args[1], -1)) bottom = g->args[0]; else top = g; }
                const auto sine = [](const E& s) -> E { return s && s->op == Op::Add && s->args.size() == 2 ? isFn(s->args[0], "sin") && isNum(s->args[1], 1) ? s->args[0]->args[0] : isFn(s->args[1], "sin") && isNum(s->args[0], 1) ? s->args[1]->args[0] : nullptr : nullptr; };
                const E plus = sine(bottom);
                if (plus && top && top->op == Op::Add && same(tidy(add({top, bottom})), num(2))) { u = plus; continue; }
            }
            rest.push_back(f);
        }
        if (!u || b % 2) return nullptr;
        rest.insert(rest.begin(), tidy(mul({num(-a), inv(num(b / 2))})));
        rest.push_back(fn("ln", {fn("abs", {add({fn("tan", {u}), inv(fn("cos", {u}))})})}));
        return tidy(mul(rest));
    });
}
} // namespace

// ---------------------------------------------------------------- attrezzi
void Ode::fact(const std::string& rule, const E& line, const std::string& note, const E& also) { trail.push_back({Detail::Link::Fact, rule, text(line), also ? text(also) : std::string(), note}); }
void Ode::step(const std::string& rule, const E& line, const std::string& note) {
    const std::string t = text(line);
    if (!trail.empty() && trail.back().text == t) {                // la stessa riga: resta il nome della regola
        if (trail.back().link == Detail::Link::Start && trail.back().note.empty()) trail.back().note = rule + (note.empty() ? "" : "; " + note);
        return;
    }
    trail.push_back({trail.empty() ? Detail::Link::Start : Detail::Link::Equivalent, rule, t, {}, note});
}
E Ode::derivative(const E& f, const std::string& v) const {
    const E d = m.ask(G::Diff, {f, var(v)});
    if (!d || !Machine::readable(d)) throw Refusal{"Derivata non trovata"};
    return d;
}
E Ode::integral(const std::string& rule, const E& f, const std::string& v) {
    if (isNum(tidy(f), 0)) return num(0);
    const auto notes = m.notes;
    E p;
    try { p = m.primitive(f, v); }
    catch (const Refusal&) { throw Refusal{"Equazione differenziale: l'integrale di " + human(f) + " non \xC3\xA8 elementare"}; }
    m.notes = notes;
    const E known = secant(p);
    if (!same(known, p) && m.verified(derivative(known, v), f, true)) p = known;
    if (!rule.empty()) fact(rule, rel("=", fn("int", {tidy(f), var(v)}), p));
    return p;
}
bool Ode::free_(const E& e, const std::string& v) const { return !containsVar(e, v); }
// Senza la lettera v, anche se scritta: x·y/x non dipende da x. nullptr se dipende.
E Ode::without(const E& e, const std::string& v) const {
    const E s = m.simplest(e);
    if (!containsVar(s, v)) return s;
    for (const E& at : {num(1), num(2), inv(num(2))}) {
        const E t = m.simplest(substitute(s, v, at));
        if (Machine::readable(t) && m.verified(s, t, true)) return t;
    }
    return nullptr;
}
// k·C → C dove C compare una volta sola, con un coefficiente numerico
E Ode::absorb(const E& whole, const char* name) const {
    // 2x²(ln|x|+C) → x²(2ln|x|+2C): il numero entra nella somma che contiene la costante
    E e = whole;
    if (e->op == Op::Mul) {
        std::vector<E> numbers, rest;
        std::size_t at = 0;
        bool found = false;
        for (const E& f : e->args) { std::int64_t n, d; if (rational(f, n, d)) { numbers.push_back(f); continue; } if (f->op == Op::Add && containsVar(f, name)) { at = rest.size(); found = true; } rest.push_back(f); }
        if (found && !numbers.empty()) { std::vector<E> t; for (const E& q : rest[at]->args) { std::vector<E> v = numbers; v.push_back(q); t.push_back(tidy(mul(v))); } rest[at] = add(t); e = mul(rest); }
    }
    int seen = 0;
    const std::function<void(const E&)> count = [&](const E& n) { if (n->op == Op::Var && n->text == name) ++seen; for (const E& a : n->args) count(a); };
    count(e);
    if (seen != 1) return whole;
    return replaceAll(e, [&](const E& n) -> E {
        if (n->op != Op::Mul || std::none_of(n->args.begin(), n->args.end(), [&](const E& a) { return a->op == Op::Var && a->text == name; })) return nullptr;
        std::vector<E> rest;
        for (const E& a : n->args) if (!constantValue(a, m.env)) rest.push_back(a);
        return mul(rest);
    });
}
bool Ode::residual(const E& f, const E& solution, int order) const {
    const E d1 = m.ask(G::Diff, {solution, var(x)}), d2 = order == 2 && d1 ? m.ask(G::Diff, {d1, var(x)}) : nullptr;
    if (!d1 || !Machine::readable(d1) || (order == 2 && (!d2 || !Machine::readable(d2)))) return false;
    E l = f;
    if (d2) l = substitute(l, "w_2", d2);
    l = substitute(substitute(l, "w_1", d1), y, solution);
    // l = 0: si confrontano la parte positiva e quella negativa, cosi' l'errore dei conti si vede
    std::vector<E> a, b;
    for (const E& t : l->op == Op::Add ? l->args : std::vector<E>{l}) { const bool minus = t->op == Op::Mul && t->args[0]->op == Op::Num && t->args[0]->text[0] == '-'; (minus ? b : a).push_back(minus ? neg(t) : t); }
    CheckOptions o;
    o.conditions = m.conditions;
    o.mayShrink = true;
    if (equalValues(add(a), add(b), m.env, o).ok) return true;
    const E s = m.attempt(G::Simplify, {l});
    return s && isNum(tidy(s), 0);
}
void Ode::lost(const E& solution, const E& found) {
    if (!residual(equation, solution, 1)) return;
    // x²−y² = C·x con C=0 le contiene gia'
    const E d = substitute(substitute(sub(found->args[0], found->args[1]), "C_1", num(0)), y, solution);
    if (contains(found, Op::Var, "C_1") && m.zero(d)) return;
    m.note("anche " + human(rel("=", var(y), solution)));
}

// ---------------------------------------------------------------- 1° ordine lineare: y'+p·y=q
E Ode::linear(const E& p, const E& q, const std::string& z) {
    const E Z = var(z), D = var(z + "'");
    step("Forma normale " + z + "\xE2\x80\xB2+p(" + x + ")" + z + "=q(" + x + ")", rel("=", tidy(add({D, mul({p, Z})})), q));
    if (isNum(p, 0)) { const E Q = integral("Si integra", q, x); const E s = tidy(add({Q, C1})); step("Soluzione", rel("=", Z, s)); return s; }
    const E A = integral("Integrale di p", p, x);
    const E mu = m.simplest(stripAbs(m.simplest(power(constant("e"), A))));
    fact("Fattore integrante e^(\xE2\x88\xABp): si moltiplica tutto", rel("=", fn("diff", {tidy(mul({mu, Z})), var(x)}), tidy(m.simplest(mul({mu, q})))), "fattore: " + human(mu));
    const E inside = m.simplest(mul({mu, q})), Q = integral("Si integra", inside, x);
    step("Il prodotto \xC3\xA8 una primitiva", rel("=", tidy(mul({mu, Z})), tidy(add({Q, C1}))));
    const E below = m.simplest(inv(mu)), own = m.simplest(mul({Q, below}));
    const E s = tidy(add({mul({C1, below}), own}));
    step("Si divide per il fattore", rel("=", Z, s));
    return s;
}

// ---------------------------------------------------------------- Φ(x,y) = C: la forma da mostrare
// G(y) = A(x) + C: prova a ricavare y; altrimenti toglie i logaritmi o lascia la relazione.
E Ode::fromIntegral(const E& G_, const E& A) {
    const E Y = var(y), phi = tidy(sub(G_, A));
    // Φ e' davvero un integrale primo?
    const E slope_ = add({derivative(phi, x), mul({derivative(phi, y), g})});
    std::vector<E> plus, minus;
    for (const E& t : slope_->op == Op::Add ? slope_->args : std::vector<E>{slope_}) plus.push_back(t);
    const E zero_ = m.attempt(G::Simplify, {slope_});
    if (!(zero_ && isNum(tidy(zero_), 0)) && !m.verified(derivative(phi, x), neg(mul({derivative(phi, y), g})), true)) throw kUnverified;
    const auto holds_ = [&](const E& relation, const E& c) {      // con C = c(x,y) la relazione deve valere sempre
        const E l = substitute(relation->args[0], "C_1", c), r = substitute(relation->args[1], "C_1", c);
        return m.verified(l, r, true);
    };
    const auto notes = m.notes;
    std::vector<E> explicit_;
    try {
        const Roots r = m.solve(G_, add({A, C1}), y);
        if (!r.all && !r.region && !r.numeric && r.list.size() <= 2)
            for (const Root& q : r.list) { if (q.family || q.approximate || contains(q.value, Op::Var, "k")) { explicit_.clear(); break; } explicit_.push_back(q.value); }
    } catch (const Refusal&) {} catch (const Message&) {}
    catch (const port::detail::StopError&) { explicit_.clear(); if (!Job::recover()) throw; }      // certe equazioni finiscono la pila di Giac: resta la forma implicita
    m.notes = notes;
    std::vector<E> kept;
    for (const E& v : explicit_) { const E s = m.simplest(v); if (Machine::readable(s) && residual(equation, s, 1)) kept.push_back(s); }
    // ±√S: y² = S
    if (kept.size() == 2) {
        const E s = m.simplest(power(kept[0], num(2)));
        if (m.zero(add({kept[0], kept[1]})) && Machine::readable(s)) {
            const E f = m.attempt(G::Factor, {s}), shown = absorb(f && Machine::readable(f) && m.verified(s, tidy(f)) ? tidy(f) : s, "C_1"), plain = absorb(s, "C_1");
            E best_ = weight(shown) <= weight(plain) ? shown : plain;
            if (squareOk(best_)) return rel("=", power(Y, num(2)), best_);
            if (squareOk(s)) return rel("=", power(Y, num(2)), s);
        }
    }
    if (kept.size() == 1) {
        const E s = absorb(kept[0], "C_1");
        return rel("=", Y, residual(equation, s, 1) ? s : kept[0]);
    }
    // k·ln|R| = C  →  R = C
    const E joined = m.attempt(G::LnCollect, {phi});
    if (joined && Machine::readable(joined)) {
        const E t = tidy(joined);
        std::vector<E> rest;
        E in;
        for (const E& f : t->op == Op::Mul ? t->args : std::vector<E>{t}) { if (isFn(f, "ln")) in = f->args[0]; else rest.push_back(f); }
        if (in && containsVar(in, y) && constantValue(mul(rest), m.env)) {
            E R_ = m.simplest(stripAbs(in));
            std::int64_t n, d;
            if (R_->op == Op::Pow && rational(R_->args[1], n, d) && n == -1) R_ = R_->args[0];
            E factored = m.attempt(G::Factor, {R_});
            if (factored && !m.conditions.empty()) { const E t = m.attempt(G::Factor, {stripAbs(factored)}); if (t) factored = stripAbs(t); }      // x>0
            if (factored && Machine::readable(factored)) {
                E top, bottom;
                std::vector<E> a, b;
                for (const E& f : tidy(factored)->op == Op::Mul ? tidy(factored)->args : std::vector<E>{tidy(factored)}) { if (f->op == Op::Pow && rational(f->args[1], n, d) && n < 0) b.push_back(tidy(power(f->args[0], num(-n)))); else a.push_back(f); }
                const auto hasY = [&](const std::vector<E>& v) { return std::any_of(v.begin(), v.end(), [&](const E& e) { return containsVar(e, y); }); };
                if (hasY(b) && !hasY(a)) std::swap(a, b);              // R e 1/R valgono lo stesso: C e' qualsiasi
                for (auto* v : {&a, &b}) v->erase(std::remove_if(v->begin(), v->end(), [&](const E& e) { return constantValue(e, m.env).has_value(); }), v->end());
                const bool yBelow = hasY(b);
                const E l = m.simplest(m.ask(G::Expand, {mul(a)})), w = m.simplest(mul(b));
                const E relation = !yBelow ? rel("=", l, tidy(mul({C1, w}))) : rel("=", mul(a), tidy(mul({C1, w})));
                if (holds_(relation, mul({mul(a), inv(mul(b))}))) return relation;                       // con C=0 comprende anche le rette perse
            }
        }
    }
    // la relazione, scritta il piu' corta possibile
    E left = phi;
    for (G c : {G::LnCollect, G::Simplify}) { const E t = m.attempt(c, {phi}); if (t && Machine::readable(t) && weight(tidy(t)) < weight(left) && m.verified(phi, tidy(t), true)) left = tidy(t); }
    if (left->op == Op::Mul) { std::vector<E> v; for (const E& f : left->args) if (!constantValue(f, m.env)) v.push_back(f); if (!v.empty() && v.size() < left->args.size()) { const E t = mul(v); return rel("=", t, C1); } }
    const E relation = rel("=", left, C1), split = rel("=", G_, tidy(add({A, C1})));
    if (!holds_(relation, phi)) return split;
    return weight(relation) <= weight(split) ? relation : split;
}
bool Ode::squareOk(const E& s) const { return residual(equation, fn("sqrt", {s}), 1); }

// ---------------------------------------------------------------- variabili separabili: y' = a(x)·b(y)
E Ode::separable(const E& a, const E& b) {
    step("Variabili separabili: y\xE2\x80\xB2=a(" + x + ")\xC2\xB7" "b(" + y + ")", rel("=", var(y + "'"), mul({a, b})));
    step("Si dividono le variabili", rel("=", fn("int", {m.simplest(inv(b)), var(y)}), fn("int", {a, var(x)})), "dividendo per b(" + y + ") si perdono i valori in cui \xC3\xA8 zero");
    const E G_ = integral("Primo membro", m.simplest(inv(b)), y), A = integral("Secondo membro", a, x);
    step("Una costante sola", rel("=", G_, tidy(add({A, C1}))));
    const auto notes = m.notes;
    std::vector<E> zero;
    try { for (const Root& r : m.solve(b, num(0), y).list) if (!r.family && !containsVar(r.value, x)) zero.push_back(r.value); } catch (const Refusal&) {} catch (const Message&) {}
    m.notes = notes;
    const E s = fromIntegral(G_, A);
    for (const E& z : zero) lost(z, s);
    return s;
}

// ---------------------------------------------------------------- omogenee: y' = φ(y/x)
E Ode::homogeneous(const E& phi) {
    const std::string u = y == "u" ? "v" : "u";
    const E U = var(u), X = var(x);
    const E f = substitute(phi, "w_u", U), D = m.simplest(sub(f, U));
    step("Omogenea: il secondo membro dipende solo da " + y + "/" + x, rel("=", var(y + "'"), substitute(phi, "w_u", mul({var(y), inv(X)}))));
    fact("Si pone " + y + "=" + u + "\xC2\xB7" + x + ", quindi " + y + "\xE2\x80\xB2=" + u + "+" + x + "\xC2\xB7" + u + "\xE2\x80\xB2", rel("=", tidy(add({U, mul({X, var(u + "'")})})), f));
    if (isNum(D, 0)) { step("Resta " + u + "\xE2\x80\xB2=0", rel("=", U, C1)); return rel("=", var(y), mul({C1, X})); }
    step("Variabili separabili", rel("=", fn("int", {m.simplest(inv(D)), U}), fn("int", {inv(X), X})));
    const E H = integral("Primo membro", m.simplest(inv(D)), u), L = integral("Secondo membro", inv(X), x);
    step("Una costante sola", rel("=", H, tidy(add({L, C1}))), "poi si torna a " + u + "=" + y + "/" + x);
    const auto notes = m.notes;
    std::vector<E> zero;
    try { for (const Root& r : m.solve(D, num(0), u).list) if (!r.family) zero.push_back(r.value); } catch (const Refusal&) {} catch (const Message&) {}
    m.notes = notes;
    const E s = fromIntegral(m.simplest(substitute(H, u, mul({var(y), inv(X)}))), L);
    for (const E& z : zero) lost(m.simplest(mul({z, X})), s);
    return s;
}

// ---------------------------------------------------------------- Bernoulli: y' + p·y = q·y^n
E Ode::bernoulli(const E& p, const E& q, const E& n) {
    const std::string z = y == "z" ? "w" : "z";
    const E Y = var(y), k = tidy(sub(num(1), n));                 // z = y^(1-n)
    step("Bernoulli: y\xE2\x80\xB2+p(" + x + ")y=q(" + x + ")y^n, con n=" + human(n), rel("=", tidy(add({var(y + "'"), mul({p, Y})})), tidy(mul({q, power(Y, n)}))));
    fact("Si divide per " + human(power(Y, n)) + " e si pone", rel("=", var(z), power(Y, k)), z + "\xE2\x80\xB2=" + human(tidy(mul({k, power(Y, neg(n))}))) + "\xC2\xB7" + y + "\xE2\x80\xB2; " + (n->text[0] == '-' ? "" : "si perde y=0"));
    const E s = linear(m.simplest(mul({k, p})), m.simplest(mul({k, q})), z);
    std::int64_t a, b;
    if (!rational(k, a, b)) throw Refusal{"Equazione differenziale non disponibile: esponente non razionale"};
    E out;
    if (b == 1 && a == 1) out = rel("=", Y, s);
    else if (b == 1 && a == -1) out = rel("=", Y, inv(s));
    else if (a == 1 || a == -1) out = rel("=", Y, m.simplest(power(s, num(a * b))));
    else if (b == 1 && a % 2) out = rel("=", Y, a > 0 ? fn("root", {num(a), s}) : inv(fn("root", {num(-a), s})));
    else if (b == 1) out = rel("=", power(Y, num(a > 0 ? a : -a)), a > 0 ? s : inv(s));
    else out = rel("=", power(Y, k), s);
    // 1/(C/x²−2x/3) = 3x²/(C−2x³)
    if (const E t = m.simplest(out->args[1]); Machine::readable(t)) {
        E top, bottom;
        std::vector<E> a_, b_;
        for (const E& f : t->op == Op::Mul ? t->args : std::vector<E>{t}) { std::int64_t u, w; if (f->op == Op::Pow && rational(f->args[1], u, w) && u < 0) b_.push_back(f); else a_.push_back(f); }
        if (b_.size() == 1) b_[0] = absorb(b_[0], "C_1");
        a_.insert(a_.end(), b_.begin(), b_.end());
        const E shorter = tidy(mul(a_));
        if (weight(shorter) <= weight(out->args[1]) + 2 && containsVar(shorter, "C_1") && b == 1) { const E old = out; out = rel("=", out->args[0], shorter); if (!residual(equation, out->args[0]->op == Op::Var ? shorter : fn("sqrt", {shorter}), 1)) out = old; }
    }
    // il controllo sulla forma esplicita
    const E root = out->args[0]->op == Op::Var ? out->args[1] : a % 2 == 0 && b == 1 ? (a == 2 || a == -2 ? fn("sqrt", {out->args[1]}) : power(out->args[1], inv(num(a > 0 ? a : -a)))) : power(s, inv(k));
    const auto conditions = m.conditions;
    if (b == 2) m.conditions.push_back(rel(GreaterEqual, s, num(0)));          // √y = z vuole z non negativa
    const bool good = residual(equation, root, 1);
    m.conditions = conditions;
    if (!good) throw kUnverified;
    if (b == 2) m.note("dove " + human(rel(GreaterEqual, s, num(0))));
    if (constantValue(n, m.env).value_or(-1) > 0) lost(num(0), out);
    return out;
}

// ---------------------------------------------------------------- esatte: M dx + N dy = 0
E Ode::exact(const E& M0, const E& N0) {
    E M = M0, N = N0;
    const E X = var(x), Y = var(y);
    const auto form = [&] { return rel("=", tidy(add({M, mul({N, var(y + "'")})})), num(0)); };
    E My = derivative(M, y), Nx = derivative(N, x);
    step("Forma M+N\xC2\xB7y\xE2\x80\xB2=0", form(), "M=" + human(M) + ", N=" + human(N));
    if (!m.zero(sub(My, Nx))) {
        const E d = sub(My, Nx);
        const E onX = without(mul({d, inv(N)}), y), onY = without(mul({num(-1), d, inv(M)}), x);
        if (!onX && !onY) throw Refusal{""};
        const std::string v = onX ? x : y;
        const E k = onX ? onX : onY;
        fact("Non \xC3\xA8 esatta: M in " + y + " e N in " + x + " hanno derivate diverse", rel(NotEqual, m.simplest(My), m.simplest(Nx)), "ma il quoziente " + std::string(onX ? "(M_y-N_x)/N" : "(N_x-M_y)/M") + " dipende solo da " + v);
        const E A = integral("Fattore integrante: esponente", k, v), mu = m.simplest(stripAbs(m.simplest(power(constant("e"), A))));
        M = m.simplest(mul({mu, M}));
        N = m.simplest(mul({mu, N}));
        step("Si moltiplica per il fattore integrante", form(), "fattore: " + human(mu));
        My = derivative(M, y); Nx = derivative(N, x);
        if (!m.zero(sub(My, Nx))) throw kUnverified;
    }
    fact("\xC3\x88 esatta: le due derivate sono uguali", rel("=", fn("diff", {M, Y}), fn("diff", {N, X})), "valgono " + human(m.simplest(My)));
    const E F = integral("Potenziale: si integra M in " + x, M, x), rest = m.simplest(sub(N, derivative(F, y)));
    const E h = without(rest, x);
    if (!h) throw kUnverified;
    fact("La derivata in " + y + " deve dare N: manca una funzione di " + y, rel("=", sub(N, fn("diff", {F, Y})), h));
    const E H = integral(isNum(h, 0) ? "" : "Si integra in " + y, h, y), whole = m.simplest(add({F, H}));
    if (!m.zero(sub(derivative(whole, x), M)) || !m.zero(sub(derivative(whole, y), N))) throw kUnverified;
    if (!m.verified(derivative(whole, x), neg(mul({derivative(whole, y), g})), true)) throw kUnverified;
    // il numero puro si assorbe nella costante
    std::vector<E> t;
    for (const E& a : whole->op == Op::Add ? whole->args : std::vector<E>{whole}) if (!constantValue(a, m.env)) t.push_back(a);
    const E sum_ = add(t), wide = m.attempt(G::Expand, {sum_});
    return rel("=", wide && Machine::readable(wide) && weight(tidy(wide)) <= weight(sum_) + 2 && m.verified(sum_, tidy(wide)) ? tidy(wide) : sum_, C1);
}

// ---------------------------------------------------------------- 2° ordine lineare
namespace { E waves(const E& amplitude, const char* f, const E& arg) { return isNum(amplitude, 1) ? fn(f, {arg}) : tidy(mul({amplitude, fn(f, {arg})})); } }
// Due soluzioni dell'omogenea dalle radici di λ²+bλ+c (coefficienti costanti) o m²+(a−1)m+b (Eulero).
void Ode::basis(const E& b, const E& c, bool euler, E& y1, E& y2) {
    const E L = var(euler ? "m" : "r"), X = var(x), p = tidy(add({power(L, num(2)), mul({b, L}), c}));
    if (euler) fact("Eulero: si cerca y=" + x + "^m", rel("=", p, num(0)), "sostituendo resta un'equazione in m");
    else fact("Omogenea: si cerca y=e^(r" + x + ")", rel("=", p, num(0)), "equazione caratteristica");
    const E delta = m.simplest(sub(power(b, num(2)), mul({num(4), c})));
    const Sign s = m.sign(delta);
    if (s == Sign::Unknown || s == Sign::Undefined) throw Refusal{"Equazione differenziale non disponibile: il segno del discriminante dipende dalle lettere"};
    const E half = m.simplest(mul({num(-1), b, inv(num(2))})), t = euler ? fn("ln", {fn("abs", {X})}) : X;
    const auto power_ = [&](const E& r) { return euler ? tidy(power(X, r)) : isNum(r, 0) ? num(1) : tidy(power(constant("e"), tidy(mul({r, X})))); };
    if (s == Sign::Negative) {
        const E w = m.simplest(mul({fn("sqrt", {neg(delta)}), inv(num(2))})), front = power_(half), arg = tidy(mul({w, t}));
        fact("Radici complesse a\xC2\xB1" "bi", rel("=", tidy(add({power(sub(L, half), num(2)), power(w, num(2))})), num(0)), "a=" + human(half) + ", b=" + human(w));
        y1 = waves(front, "cos", arg); y2 = waves(front, "sin", arg);
    } else if (s == Sign::Zero) {
        fact("Una radice doppia", rel("=", L, half));
        y1 = power_(half); y2 = tidy(mul({t, y1}));
    } else {
        const E w = m.simplest(mul({fn("sqrt", {delta}), inv(num(2))})), r1 = m.simplest(sub(half, w)), r2 = m.simplest(add({half, w}));
        fact("Due radici reali", logical(Op::Or, {rel("=", L, r1), rel("=", L, r2)}));
        y1 = power_(euler ? r2 : r1); y2 = power_(euler ? r1 : r2);
    }
    std::int64_t n, d;
    if (euler && !(rational(half, n, d) && d == 1 && s != Sign::Positive) && !(contains(y1, Op::Var) && isPolynomial(y1, x)) && !(rational(m.simplest(add({half, m.simplest(mul({fn("sqrt", {delta}), inv(num(2))}))})), n, d) && d == 1)) m.note("per " + x + ">0");
}
// y₁, y₂ note: y = C₁y₁ + C₂y₂ + y_p con la variazione delle costanti.
E Ode::variation(const E& y1, const E& y2, const E& q, const E* particular) {
    const E whole = tidy(add({mul({C1, y1}), mul({C2, y2})}));
    step("Soluzione dell'omogenea", rel("=", var(y), whole));
    if (isNum(q, 0)) return whole;
    if (particular) {
        step("Soluzione particolare, della stessa forma del termine noto", rel("=", var(y), *particular));
        const E s = tidy(add({whole, *particular}));
        step("Soluzione generale: omogenea pi\xC3\xB9 particolare", rel("=", var(y), s));
        return s;
    }
    const E W = m.simplest(sub(mul({y1, derivative(y2, x)}), mul({derivative(y1, x), y2})));
    fact("Variazione delle costanti: wronskiano y\xE2\x82\x81y\xE2\x82\x82\xE2\x80\xB2-y\xE2\x82\x81\xE2\x80\xB2y\xE2\x82\x82", rel("=", tidy(sub(mul({y1, fn("diff", {y2, var(x)})}), mul({fn("diff", {y1, var(x)}), y2}))), W), "il termine noto \xC3\xA8 " + human(q));
    const E u1 = integral("Prima costante: -\xE2\x88\xAB" "y\xE2\x82\x82q/W", m.simplest(mul({num(-1), y2, q, inv(W)})), x), u2 = integral("Seconda costante: \xE2\x88\xABy\xE2\x82\x81q/W", m.simplest(mul({y1, q, inv(W)})), x);
    const E raw = add({mul({u1, y1}), mul({u2, y2})});
    E own = m.simplest(raw);
    for (G c : {G::Expand, G::Normal}) { const E t = m.attempt(c, {raw}); if (t && Machine::readable(t) && weight(tidy(t)) < weight(own) && m.verified(raw, tidy(t), true)) own = tidy(t); }
    if (const E t = secant(own); !same(t, own) && m.verified(own, t, true)) own = t;
    step("Soluzione particolare", rel("=", var(y), own));
    const E s = tidy(add({whole, own}));
    step("Soluzione generale: omogenea pi\xC3\xB9 particolare", rel("=", var(y), s));
    return s;
}

// ---------------------------------------------------------------- condizioni iniziali
E Ode::initial(const E& solution, const std::vector<E>& at) {
    const E Y = var(y);
    if (order == 1) {
        const E l = substitute(substitute(solution->args[0], x, at[0]), y, at[1]), r = substitute(substitute(solution->args[1], x, at[0]), y, at[1]);
        const auto notes = m.notes;
        Roots c;
        try { c = m.solve(l, r, "C_1"); } catch (const Message&) {}
        m.notes = notes;
        if (c.all || c.list.empty()) throw Refusal{"Nessuna costante soddisfa la condizione iniziale"};
        E implicit;
        for (const Root& k : c.list) {                             // (2−C)² = 1 ne da' due: una sola va bene
            if (k.approximate || k.family) continue;
            const E particular = rel("=", m.simplest(substitute(solution->args[0], "C_1", k.value)), m.simplest(substitute(solution->args[1], "C_1", k.value)));
            std::vector<E> explicit_;
            if (particular->args[0]->op == Op::Var) explicit_.push_back(particular->args[1]);
            else try { for (const Root& q : m.solve(particular->args[0], particular->args[1], y).list) if (!q.family && !q.approximate) explicit_.push_back(m.simplest(q.value)); } catch (const Refusal&) {} catch (const Message&) {}
            m.notes = notes;
            for (const E& s : explicit_) {
                const E there = sub(substitute(s, x, at[0]), at[1]);
                if ((m.sign(there) == Sign::Zero || m.zero(there)) && residual(equation, s, 1)) { fact("Condizione iniziale", rel("=", l, r), "", rel("=", C1, k.value)); return rel("=", Y, s); }
            }
            if (particular->args[0]->op != Op::Var && !implicit) implicit = particular;
        }
        if (!implicit) throw kUnverified;
        fact("Condizione iniziale", rel("=", l, r), "", rel("=", C1, c.list[0].value));
        return implicit;
    }
    const E s = solution->args[1], d = derivative(s, x);
    const std::vector<E> conditions{rel("=", m.simplest(substitute(s, x, at[0])), at[1]), rel("=", m.simplest(substitute(d, x, at[0])), at[2])};
    const auto notes = m.notes;
    E c;
    try { c = m.system(conditions, {"C_1", "C_2"}); } catch (const Message&) { throw Refusal{"Le condizioni iniziali non determinano le costanti"}; }
    m.notes = notes;
    fact("Condizioni iniziali", logical(Op::And, conditions), "", c);
    E out = s;
    for (const E& v : c->op == Op::And ? c->args : std::vector<E>{c}) out = substitute(out, v->args[0]->text, v->args[1]);
    if (containsVar(out, "C_1") || containsVar(out, "C_2")) throw Refusal{"Le condizioni iniziali non bastano"};
    out = m.simplest(out);
    const E d1 = derivative(out, x);
    const auto same_ = [&](const E& a, const E& b) { return m.sign(sub(a, b)) == Sign::Zero || m.verified(a, b); };
    if (!residual(equation, out, 2) || !same_(substitute(out, x, at[0]), at[1]) || !same_(substitute(d1, x, at[0]), at[2])) throw kUnverified;
    return rel("=", Y, out);
}

// ---------------------------------------------------------------- riconoscimento
// f(x, y, w_1, w_2) = 0. known: la soluzione gia' trovata (e controllata) dal percorso della v1.34.0.
E Ode::run(const std::vector<E>& at, const E* known) {
    const auto coefficient = [&](const std::string& v) -> E {
        const E zero_ = substitute(equation, v, num(0)), one = m.simplest(sub(substitute(equation, v, num(1)), zero_));
        return m.verified(equation, add({mul({one, var(v)}), zero_})) ? one : nullptr;
    };
    const auto plain = [&](const E& e) { return e && !containsVar(e, y) && !containsVar(e, "w_1") && !containsVar(e, "w_2"); };
    step("Si parte da", shown);
    E solution;
    const E a1 = coefficient("w_1"), a0 = coefficient(y);
    if (order == 2) {
        const E a2 = coefficient("w_2");
        if (!plain(a2) || !plain(a1) || !plain(a0)) throw Refusal{"Equazione differenziale non disponibile: del 2\xC2\xB0 ordine servono equazioni lineari"};
        const E q = m.simplest(neg(mul({substitute(substitute(substitute(equation, "w_2", num(0)), "w_1", num(0)), y, num(0)), inv(a2)})));
        const E b = m.simplest(mul({a1, inv(a2)})), c = m.simplest(mul({a0, inv(a2)}));
        E y1, y2;
        if (!containsVar(b, x) && !containsVar(c, x)) {
            kind = "2\xC2\xB0 ordine lineare a coefficienti costanti";
            basis(b, c, false, y1, y2);
            E own;
            if (known && !isNum(q, 0)) {                      // la particolare della soluzione gia' nota
                own = m.simplest(substitute(substitute((*known)->args[1], "C_1", num(0)), "C_2", num(0)));
                if (!residual(equation, own, 2)) own = nullptr;
            }
            solution = rel("=", var(y), variation(y1, y2, q, own ? &own : nullptr));
        } else {
            const E e1 = without(mul({b, var(x)}), x), e0 = without(mul({c, power(var(x), num(2))}), x);
            if (!e1 || !e0) throw Refusal{"Equazione differenziale non disponibile: del 2\xC2\xB0 ordine servono coefficienti costanti o un'equazione di Eulero"};
            kind = "2\xC2\xB0 ordine, equazione di Eulero";
            basis(m.simplest(sub(e1, num(1))), e0, true, y1, y2);
            solution = rel("=", var(y), variation(y1, y2, q, nullptr));
        }
        if (!residual(equation, solution->args[1], 2)) throw kUnverified;
    } else {
        const E right = m.ask(G::Solve, {rel("=", equation, num(0)), var("w_1")});
        if (!right || right->op != Op::List || right->args.size() != 1 || !Machine::readable(right->args[0])) throw Refusal{"Equazione differenziale non disponibile: non si ricava " + y + "\xE2\x80\xB2"};
        g = m.simplest(right->args[0]);
        if (plain(a1) && plain(a0)) {
            kind = "1\xC2\xB0 ordine lineare";
            const E q = m.simplest(neg(mul({substitute(substitute(equation, "w_1", num(0)), y, num(0)), inv(a1)})));
            solution = rel("=", var(y), linear(m.simplest(mul({a0, inv(a1)})), q, y));
            if (!residual(equation, solution->args[1], 1)) throw kUnverified;
        } else {
            solution = nonlinear();
        }
        step("Soluzione generale", solution);
    }
    general = solution;
    if (!at.empty()) { solution = initial(solution, at); step("Soluzione", solution); }
    if (known) finish(*known, at.empty());
    return solution;
}
E Ode::nonlinear() {
    const E X = var(x), Y = var(y);
    // separabile: g(x,y)·g(x0,y0) = g(x,y0)·g(x0,y)
    for (const auto& [u, v] : {std::pair{num(1), num(1)}, std::pair{num(2), num(1)}, std::pair{num(1), num(2)}, std::pair{num(2), num(3)}}) {
        const E base = m.simplest(substitute(substitute(g, x, u), y, v));
        if (!Machine::readable(base) || !constantValue(base, m.env) || isNum(base, 0)) continue;
        const E a = m.simplest(substitute(g, y, v)), b = m.simplest(mul({substitute(g, x, u), inv(base)}));
        if (!Machine::readable(a) || !Machine::readable(b)) continue;
        if (!m.verified(g, mul({a, b}), true)) break;
        kind = "1\xC2\xB0 ordine a variabili separabili";
        return separable(a, b);
    }
    // omogenea; con un |x| (radici) si studia per x>0
    E phi = without(substitute(g, y, mul({var("w_u"), X})), x);
    if (!phi && contains(g, Op::Fn, "sqrt")) {
        m.conditions.push_back(rel(">", X, num(0)));
        const E t = stripAbs(m.simplest(substitute(g, y, mul({var("w_u"), X})))), u = without(t, x);
        const E pulled = u ? u : m.simplest(substitute(substitute(g, y, mul({var("w_u"), X})), x, num(1)));
        if (Machine::readable(pulled) && m.verified(substitute(pulled, "w_u", mul({Y, inv(X)})), g, true)) { phi = pulled; m.note("per " + x + ">0"); }
        else m.conditions.pop_back();
    }
    if (phi) {
        const std::size_t mark = trail.size();
        const auto notes = m.notes;
        try { kind = "1\xC2\xB0 ordine omogenea"; return homogeneous(phi); }
        catch (const Refusal&) { trail.resize(mark); m.notes = notes; }
    }
    // Bernoulli: h = g/y = −p + q·y^(n−1); y·h''/h' = n−2
    {
        const E h = m.simplest(mul({g, inv(Y)})), h1 = m.simplest(derivative(h, y)), h2 = derivative(h1, y);
        if (!isNum(h1, 0)) {
            const E ratio = without(mul({Y, h2, inv(h1)}), y), r = ratio ? without(ratio, x) : nullptr;
            std::int64_t a, b;
            if (r && rational(r, a, b)) {
                const E n = tidy(add({r, num(2)})), q = without(mul({h1, inv(sub(n, num(1))), power(Y, sub(num(2), n))}), y);
                const E p = q ? without(sub(mul({q, power(Y, sub(n, num(1)))}), h), y) : nullptr;
                if (p && m.verified(g, sub(mul({q, power(Y, n)}), mul({p, Y})), true)) {
                    const std::size_t mark = trail.size();
                    const auto notes = m.notes;
                    try { kind = "1\xC2\xB0 ordine di Bernoulli"; return bernoulli(p, q, n); }
                    catch (const Refusal&) { trail.resize(mark); m.notes = notes; }
                }
            }
        }
    }
    // esatta, o con un fattore integrante di una sola variabile
    const E zero_ = substitute(equation, "w_1", num(0)), N = m.simplest(sub(substitute(equation, "w_1", num(1)), zero_));
    if (m.verified(equation, add({mul({N, var("w_1")}), zero_}))) {
        const std::size_t mark = trail.size();
        try { kind = "1\xC2\xB0 ordine esatta"; return exact(m.simplest(zero_), N); }
        catch (const Refusal& r) { trail.resize(mark); if (!r.text.empty()) throw; }
    }
    throw Refusal{"Equazione differenziale non disponibile: non \xC3\xA8 lineare, separabile, omogenea, di Bernoulli o esatta"};
}
// L'ultima riga e' la soluzione della calcolatrice: stessa famiglia, anche se la costante ha un altro nome.
void Ode::finish(const E& result, bool generalOnly) {
    if (trail.empty() || trail.back().text == text(result)) return;
    if (generalOnly && general->args[0]->op == Op::Var && result->op == Op::Rel && result->args[0]->op == Op::Var) {
        // per piu' valori di C₁ (e C₂) la nostra soluzione deve essere una di quelle di `result`
        const E a = general->args[1], b = result->args[1];
        int good = 0;
        for (double c : {0.7, -1.3, 2.1}) {
            Env e = m.env;
            e.set("C_1", c); e.set("C_2", 0.4 - c);
            std::vector<std::string> names;
            collectVars(a, names);
            for (const auto& n : names) if (n != x && n != "C_1" && n != "C_2") e.set(n, 1.37);
            const auto own = [&](double t) { Env w = e; w.set(x, t); return evaluate(a, w); };
            if (order == 1) {
                const Value y0 = own(0.61);
                if (!y0.ok()) continue;
                Env w = e;
                w.values.erase(std::remove_if(w.values.begin(), w.values.end(), [](const auto& p) { return p.first == "C_1"; }), w.values.end());
                w.set(x, 0.61);
                bool found = false;
                for (double k : findRoots(sub(b, std::make_shared<Expr>(Op::Dec, [&] { char s[40]; std::snprintf(s, sizeof s, "%.17g", y0.real()); return std::string(s); }())), "C_1", -60, 60, w, 600)) {
                    bool all = true;
                    for (double t : {0.93, 1.71, 0.33}) { Env q = w; q.set("C_1", k); q.set(x, t); const Value u = own(t), v = evaluate(b, q); if (u.ok() && v.ok() && std::abs(u.real() - v.real()) > 1e-6 * (1 + std::abs(u.real()))) all = false; }
                    found = found || all;
                }
                if (!found) { trail.clear(); return; }
            }
            ++good;
        }
        if (!good) { trail.clear(); return; }
    }
    trail.push_back({Detail::Link::Equivalent, general->args[0]->op == Op::Var && generalOnly ? "Si scrive in forma pi\xC3\xB9 breve" : "Soluzione", text(result), {}, generalOnly ? "la costante \xC3\xA8 arbitraria: pu\xC3\xB2 cambiare nome" : ""});
}

// ---------------------------------------------------------------- sistemi 2x2 a coefficienti costanti
namespace {
// (2/3, -4/3) → (1, -2)
void neat(Machine& m, E v[2]) {
    std::int64_t n[2], d[2];
    v[0] = m.simplest(v[0]); v[1] = m.simplest(v[1]);
    if (!rational(v[0], n[0], d[0]) || !rational(v[1], n[1], d[1])) return;
    const std::int64_t l = d[0] / std::gcd(d[0], d[1]) * d[1];
    std::int64_t a = n[0] * (l / d[0]), b = n[1] * (l / d[1]);
    const std::int64_t g = std::gcd(a, b);
    if (!g) return;
    a /= g; b /= g;
    if (a < 0 || (a == 0 && b < 0)) { a = -a; b = -b; }
    v[0] = num(a); v[1] = num(b);
}
} // namespace
E Machine::differentialSystem(const E& first, const E& second, std::string t, const std::vector<E>& initial) {
    std::vector<std::string> names, u;
    for (const E& e : {first, second}) {
        if (e->op != Op::Rel || e->text != "=") throw Failure{"Argument ERROR: servono due equazioni con le derivate", e->pos, e->len};
        collectVars(e, names);
    }
    for (const auto& n : names) if (n.back() == '\'') { if (n.size() > 1 && n[n.size() - 2] == '\'') throw Refusal{"Sistema differenziale non disponibile: solo del 1\xC2\xB0 ordine"}; u.push_back(n.substr(0, n.size() - 1)); }
    if (u.size() != 2) throw Failure{"Argument ERROR: servono due derivate, come x'=x+y e y'=x-y", first->pos, first->len};
    if (u[0] > u[1]) std::swap(u[0], u[1]);
    if (t.empty()) t = std::find(names.begin(), names.end(), "t") != names.end() || u[0] == "x" || u[1] == "x" ? "t" : "x";
    if (!initial.empty() && initial.size() != 3) throw Failure{"Argument ERROR: condizioni iniziali: " + t + "0, " + u[0] + "0, " + u[1] + "0"};
    const Refusal none{"Sistema differenziale non disponibile: servono due equazioni lineari a coefficienti costanti"};
    // le derivate in funzione del resto
    E f[2] = {sub(first->args[0], first->args[1]), sub(second->args[0], second->args[1])};
    for (E& e : f) for (int k : {0, 1}) e = substitute(e, u[static_cast<std::size_t>(k)] + "'", var("w_" + std::to_string(k)));
    const E solved = ask(G::LinSolve, {list({rel("=", f[0], num(0)), rel("=", f[1], num(0))}), list({var("w_0"), var("w_1")})});
    if (!solved || solved->op != Op::List || solved->args.size() != 2) throw none;
    E A[2][2], q[2];
    for (std::size_t i = 0; i < 2; ++i) {
        const E r = solved->args[i];
        if (!readable(r) || containsVar(r, "w_0") || containsVar(r, "w_1")) throw none;
        q[i] = simplest(substitute(substitute(r, u[0], num(0)), u[1], num(0)));
        for (std::size_t j = 0; j < 2; ++j) { A[i][j] = simplest(sub(substitute(substitute(r, u[j], num(1)), u[1 - j], num(0)), q[i])); if (contains(A[i][j], Op::Var)) throw none; }
        if (!verified(r, add({mul({A[i][0], var(u[0])}), mul({A[i][1], var(u[1])}), q[i]}))) throw none;
    }
    const E T = var(t), L = var("r");
    Ode log(*this, t, u[0]);
    log.step("Si parte da", logical(Op::And, {first, second}));
    const E M = list({list({A[0][0], A[0][1]}), list({A[1][0], A[1][1]})});
    log.fact("Matrice dei coefficienti", M);
    const E trace = simplest(add({A[0][0], A[1][1]})), det = simplest(sub(mul({A[0][0], A[1][1]}), mul({A[0][1], A[1][0]})));
    const E p = tidy(add({power(L, num(2)), mul({neg(trace), L}), det})), delta = simplest(sub(power(trace, num(2)), mul({num(4), det})));
    log.fact("Autovalori: det(rI-A)=0", rel("=", p, num(0)));
    const Sign s = sign(delta);
    if (s == Sign::Unknown || s == Sign::Undefined) throw none;
    const E half = simplest(mul({trace, inv(num(2))})), root = simplest(mul({fn("sqrt", {s == Sign::Negative ? neg(delta) : delta}), inv(num(2))}));
    const auto expo = [&](const E& r) { return isNum(r, 0) ? num(1) : tidy(power(constant("e"), tidy(mul({r, T})))); };
    E S[2][2];                                              // S[i][k]: componente i della soluzione k
    const auto vectorOf = [&](const E& r, E v[2]) {         // (A−rI)v = 0
        const E a = simplest(sub(A[0][0], r)), d = simplest(sub(A[1][1], r));
        if (!isNum(A[0][1], 0)) { v[0] = A[0][1]; v[1] = neg(a); }
        else if (!isNum(A[1][0], 0)) { v[0] = neg(d); v[1] = A[1][0]; if (isNum(simplest(d), 0)) { v[0] = num(0); v[1] = num(1); } }
        else { const bool one = isNum(a, 0); v[0] = num(one); v[1] = num(!one); }
        neat(*this, v);
    };
    const auto column = [&](const E v[2]) { return list({list({v[0]}), list({v[1]})}); };
    if (s == Sign::Positive) {
        const E r[2] = {simplest(sub(half, root)), simplest(add({half, root}))};
        log.fact("Due autovalori reali", logical(Op::Or, {rel("=", L, r[0]), rel("=", L, r[1])}));
        for (std::size_t k = 0; k < 2; ++k) { E v[2]; vectorOf(r[k], v); log.fact("Autovettore per r=" + human(r[k]), column(v)); for (std::size_t i = 0; i < 2; ++i) S[i][k] = tidy(mul({v[i], expo(r[k])})); }
    } else if (s == Sign::Zero) {
        log.fact("Un autovalore doppio", rel("=", L, half));
        const E front = expo(half);
        if (isNum(A[0][1], 0) && isNum(A[1][0], 0)) { S[0][0] = S[1][1] = front; S[0][1] = S[1][0] = num(0); }
        else {
            // (A−rI)w = v: con w = (0,1) o (1,0)
            const bool up = !isNum(A[0][1], 0);
            const E w[2] = {num(up ? 0 : 1), num(up ? 1 : 0)};
            const E v[2] = {simplest(up ? A[0][1] : sub(A[0][0], half)), simplest(up ? sub(A[1][1], half) : A[1][0])};
            log.fact("Un solo autovettore: serve un vettore generalizzato w, con (A-rI)w=v", column(v), "w=(" + human(w[0]) + ", " + human(w[1]) + ")");
            for (std::size_t i = 0; i < 2; ++i) { S[i][0] = tidy(mul({v[i], front})); S[i][1] = tidy(mul({add({mul({v[i], T}), w[i]}), front})); }
        }
    } else {
        log.fact("Autovalori complessi a\xC2\xB1" "bi", rel("=", tidy(add({power(sub(L, half), num(2)), power(root, num(2))})), num(0)), "a=" + human(half) + ", b=" + human(root));
        const E front = expo(half), c = fn("cos", {tidy(mul({root, T}))}), z = fn("sin", {tidy(mul({root, T}))});
        const E re[2] = {A[0][1], simplest(sub(half, A[0][0]))}, im[2] = {num(0), root};
        for (std::size_t i = 0; i < 2; ++i) { S[i][0] = tidy(mul({front, tidy(sub(mul({re[i], c}), mul({im[i], z})))})); S[i][1] = tidy(mul({front, tidy(add({mul({re[i], z}), mul({im[i], c})}))})); }
    }
    E y[2];
    for (std::size_t i = 0; i < 2; ++i) y[i] = tidy(add({mul({C1, S[i][0]}), mul({C2, S[i][1]})}));
    const auto pair = [&](const E& a, const E& b) { return logical(Op::And, {rel("=", var(u[0]), a), rel("=", var(u[1]), b)}); };
    if (!isNum(q[0], 0) || !isNum(q[1], 0)) {
        log.step("Soluzione del sistema omogeneo", pair(y[0], y[1]));
        const E W = simplest(sub(mul({S[0][0], S[1][1]}), mul({S[0][1], S[1][0]})));
        const E c1 = log.integral("Variazione delle costanti: C\xE2\x82\x81(" + t + ")", simplest(mul({sub(mul({q[0], S[1][1]}), mul({q[1], S[0][1]})), inv(W)})), t);
        const E c2 = log.integral("C\xE2\x82\x82(" + t + ")", simplest(mul({sub(mul({q[1], S[0][0]}), mul({q[0], S[1][0]})), inv(W)})), t);
        for (std::size_t i = 0; i < 2; ++i) y[i] = tidy(add({y[i], simplest(add({mul({c1, S[i][0]}), mul({c2, S[i][1]})}))}));
    }
    const auto good = [&](const E v[2]) {
        for (const E& e : {first, second}) {
            E l = e->args[0], r = e->args[1];
            for (E* w : {&l, &r}) { for (std::size_t i = 0; i < 2; ++i) *w = substitute(*w, u[i] + "'", log.derivative(v[i], t)); *w = substitute(*w, u[0], var("s_0")); *w = substitute(*w, u[1], v[1]); *w = substitute(*w, "s_0", v[0]); }
            if (!verified(l, r, true) && !zero(sub(l, r))) return false;
        }
        return true;
    };
    if (!good(y)) throw kUnverified;
    log.step("Soluzione generale", pair(y[0], y[1]));
    const std::vector<std::string> saved = notes;
    if (!initial.empty()) {
        const std::vector<E> conditions{rel("=", simplest(substitute(y[0], t, initial[0])), initial[1]), rel("=", simplest(substitute(y[1], t, initial[0])), initial[2])};
        E c;
        try { c = system(conditions, {"C_1", "C_2"}); } catch (const Message&) { throw Refusal{"Le condizioni iniziali non determinano le costanti"}; }
        notes = saved;
        log.fact("Condizioni iniziali", logical(Op::And, conditions), "", c);
        for (std::size_t i = 0; i < 2; ++i) {
            for (const E& v : c->op == Op::And ? c->args : std::vector<E>{c}) y[i] = substitute(y[i], v->args[0]->text, v->args[1]);
            y[i] = simplest(y[i]);
            const E there = sub(substitute(y[i], t, initial[0]), initial[i + 1]);
            if (containsVar(y[i], "C_1") || containsVar(y[i], "C_2") || (sign(there) != Sign::Zero && !zero(there))) throw kUnverified;
        }
        if (!good(y)) throw kUnverified;
        log.step("Soluzione", pair(y[0], y[1]));
    } else note("C_1 e C_2 costanti qualsiasi");
    trail = std::move(log.trail);
    return pair(y[0], y[1]);
}

} // namespace fx::cas
