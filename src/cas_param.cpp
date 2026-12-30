// CAS (v1.35.0, CA-70): disequazioni con un parametro, con i casi (vedi cas_param.hpp).
//
// f(x,p) si riporta a numeratore e denominatore con fattori di grado al piu' 2 in x. I valori critici del
// parametro sono quelli in cui un coefficiente direttivo o un discriminante si annulla o due radici si
// incontrano: tra l'uno e l'altro l'ordine delle radici non cambia, e un punto di prova basta a
// scrivere la risposta. Ogni caso si ricontrolla risolvendo la disequazione con piu' valori del parametro.
#include "cas_param.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
bool near(double a, double b) { return std::abs(a - b) <= 1e-9 * std::max({1.0, std::abs(a), std::abs(b)}); }
E rationalNear(double v) {                                // la frazione piu' semplice entro un per mille
    for (long long d = 1; d <= 4096; ++d) {
        const long long n = std::llround(v * static_cast<double>(d));
        if (std::abs(static_cast<double>(n) / static_cast<double>(d) - v) <= 1e-3 * std::max(1e-3, std::abs(v)) && (n || std::abs(v) < 1e-9)) return tidy(mul({num(n), inv(num(d))}));
    }
    return tidy(mul({num(std::llround(v * 1e6)), inv(num(1000000))}));
}
bool rootBelow(const E& e) {
    std::int64_t n, d;
    if (e->op == Op::Pow && rational(e->args[1], n, d) && n < 0 && contains(e->args[0], Op::Fn, "sqrt")) return true;
    return std::any_of(e->args.begin(), e->args.end(), rootBelow);
}
void endpoints(const E& set, const Env& env, std::vector<double>& out) {
    if (set->op == Op::Rel) { for (const E& a : set->args) if (const auto v = constantValue(a, env)) out.push_back(*v); return; }
    for (const E& a : set->args) endpoints(a, env, out);
}
} // namespace

void Parameter::add(const E& g) {
    const E t = tidy(g);
    if (!containsVar(t, p)) return;
    const auto saved = m.notes;
    const auto conditions = m.conditions;
    m.conditions.clear();
    const Roots r = m.solve(t, num(0), p);
    m.conditions = conditions;
    m.notes = saved;
    if (r.all) return;
    if (r.numeric || r.region) throw Refusal{"Valori del parametro non trovati in modo esatto"};
    for (const Root& q : r.list) {
        if (q.family || q.approximate) throw Refusal{"Valori del parametro non trovati in modo esatto"};
        if (std::none_of(critical.begin(), critical.end(), [&](const Root& o) { return near(o.at, q.at); })) critical.push_back(q);
    }
    std::sort(critical.begin(), critical.end(), [](const Root& a, const Root& b) { return a.at < b.at; });
    if (critical.size() > 8) throw Refusal{"Troppi casi per il parametro " + p};
}
E Parameter::sample(const ParamCase& c, double t) const {
    if (c.point()) return critical[static_cast<std::size_t>(c.lo)].value;
    const double a = c.lo < 0 ? 0 : critical[static_cast<std::size_t>(c.lo)].at, b = c.hi < 0 ? 0 : critical[static_cast<std::size_t>(c.hi)].at;
    if (c.lo < 0 && c.hi < 0) return rationalNear((t - 0.5) * 6);
    if (c.lo < 0) return rationalNear(b - 0.2 - 4 * t);
    if (c.hi < 0) return rationalNear(a + 0.2 + 4 * t);
    const E v = rationalNear(a + (b - a) * t);
    const double w = constantValue(v, m.env).value_or(a);
    return w > a && w < b ? v : dec(a + (b - a) * t);
}
E Parameter::condition(const ParamCase& c) const {
    const E P = var(p);
    if (c.point()) return rel("=", P, critical[static_cast<std::size_t>(c.lo)].value);
    const E low = c.lo < 0 ? nullptr : critical[static_cast<std::size_t>(c.lo)].value, high = c.hi < 0 ? nullptr : critical[static_cast<std::size_t>(c.hi)].value;
    if (low && high) return logical(Op::And, {rel(c.withLo ? LessEqual : "<", low, P), rel(c.withHi ? LessEqual : "<", P, high)});
    if (low) return rel(c.withLo ? GreaterEqual : ">", P, low);
    if (high) return rel(c.withHi ? LessEqual : "<", P, high);
    return nullptr;
}
std::string Parameter::title(const ParamCase& c) const {
    const E e = condition(c);
    if (!e) return "Per ogni " + p;
    if (e->op != Op::And) return "Se " + human(e);
    return "Se " + human(rel(e->args[0]->text, e->args[0]->args[0], e->args[0]->args[1])) + e->args[1]->text + human(e->args[1]->args[1]);     // 1<a≤2
}
bool Parameter::allowed(const ParamCase& c) const {
    std::vector<E> own;
    for (const E& h : m.conditions) { std::vector<std::string> v; collectVars(h, v); if (v.size() == 1 && v[0] == p) own.push_back(h); }
    if (own.empty()) return true;
    for (double t : {0.5, 0.13, 0.87, 0.31, 0.69, 0.02, 0.98}) {
        Env e = m.env;
        e.set(p, constantValue(sample(c, t), m.env).value_or(0));
        if (std::all_of(own.begin(), own.end(), [&](const E& h) { return holds(h, e).value_or(false); })) return true;
    }
    return false;
}
void Parameter::arrange(std::vector<ParamCase>& cases, const std::vector<Root>& critical, std::vector<std::size_t>& order) {
    order.resize(cases.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    if (critical.size() == 1) std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {      // >c, <c, =c
        const auto key = [&](const ParamCase& c) { return c.point() ? 2 : c.hi < 0 ? 0 : 1; };
        return key(cases[a]) < key(cases[b]);
    });
}

void quadraticRoots(Machine& m, const E& a, const E& b, const E& c, E& delta, E out[2]) {
    delta = m.simplest(sub(power(b, num(2)), mul({num(4), a, c})));
    std::vector<E> outside, inside;
    const E f = m.attempt(G::Factor, {delta}), t = f && Machine::readable(f) && m.verified(delta, tidy(f)) ? tidy(f) : delta;
    for (const E& q : t->op == Op::Mul ? t->args : std::vector<E>{t}) {
        std::int64_t n, d;
        if (q->op == Op::Pow && rational(q->args[1], n, d) && d == 1 && n > 1) {
            outside.push_back(power(q->args[0], num(n / 2)));
            if (n % 2) inside.push_back(q->args[0]);
        } else inside.push_back(q);
    }
    E root = tidy(fn("sqrt", {mul(inside)}));
    // √(12k) = 2√(3k): il quadrato del coefficiente esce
    const E in = tidy(mul(inside));
    if (in->op == Op::Mul) {
        std::int64_t n = 1, d = 1;
        std::vector<E> rest;
        bool number_ = true;
        for (const E& q : in->args) { std::int64_t u, w; if (rational(q, u, w)) { number_ = number_ && !__builtin_mul_overflow(n, u, &n) && !__builtin_mul_overflow(d, w, &d); } else rest.push_back(q); }
        if (number_ && !rest.empty() && n != 0) {
            const bool minus = n < 0;
            const E square = tidy(fn("sqrt", {tidy(mul({num(minus ? -n : n), inv(num(d))}))}));      // c·√m
            std::vector<E> out_, in_;
            for (const E& q : square->op == Op::Mul ? square->args : std::vector<E>{square}) (isFn(q, "sqrt") ? in_ : out_).push_back(isFn(q, "sqrt") ? q->args[0] : q);
            if (minus) in_.push_back(num(-1));
            in_.insert(in_.end(), rest.begin(), rest.end());
            root = mul({mul(out_), fn("sqrt", {tidy(mul(in_))})});
        }
    }
    outside.push_back(root);
    const E s = mul(outside), below = inv(mul({num(2), a}));
    for (int k : {0, 1}) {
        const E top = add({neg(b), k ? s : neg(s)}), v = mul({top, below});
        E best_ = tidy(v);
        for (const E& t_ : {m.simplest(v), tidy(mul({m.simplest(top), below})), m.attempt(G::Normal, {v}), tidy(add({m.simplest(mul({neg(b), below})), mul({k ? s : neg(s), below})}))}) {
            if (!t_ || !Machine::readable(t_)) continue;
            const E u = tidy(t_);
            if (contains(u, Op::Fn, "abs") || rootBelow(u) || weight(u) >= weight(best_) || !m.verified(v, u)) continue;
            best_ = u;
        }
        out[k] = best_;
    }
}
E substituted(Machine& m, const E& set, const std::string& name, const E& value) {
    if (set->op == Op::Rel) {
        std::vector<E> a;
        for (const E& s : set->args) a.push_back(containsVar(s, name) ? m.simplest(substitute(s, name, value)) : s);
        return std::make_shared<Expr>(Op::Rel, set->text, std::move(a));
    }
    std::vector<E> a;
    for (const E& s : set->args) a.push_back(substituted(m, s, name, value));
    return std::make_shared<Expr>(set->op, set->text, std::move(a));
}
bool sameSet(Machine& m, const XSet& a, const XSet& b, const std::string& x) {
    std::vector<double> cuts;
    for (const XSet* s : {&a, &b}) if (s->set) endpoints(s->set, m.env, cuts);
    std::sort(cuts.begin(), cuts.end());
    cuts.erase(std::unique(cuts.begin(), cuts.end(), near), cuts.end());
    std::vector<double> points = cuts;
    if (cuts.empty()) points.push_back(0.37);
    else { points.push_back(cuts.front() - 1); points.push_back(cuts.back() + 1); }
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) points.push_back((cuts[i] + cuts[i + 1]) / 2);
    Env e = m.env;
    for (double v : points) {
        e.set(x, v);
        const auto in = [&](const XSet& s) { return s.set ? holds(s.set, e) : std::optional<bool>(s.all); };
        const auto p = in(a), q = in(b);
        if (!p || !q || *p != *q) return false;
    }
    return true;
}

// ---------------------------------------------------------------- disequazioni
namespace {
struct Outcome { XSet x; std::string key; };
std::string keyOf(const XSet& s) { return s.set ? text(s.set) : s.all ? "*" : "-"; }
} // namespace

E Machine::parametricInequality(const E& relation, const std::string& x) {
    const Refusal none{"Disequazione con parametri: servono fattori di 1\xC2\xB0 o 2\xC2\xB0 grado in " + x};
    if (relation->op != Op::Rel || relation->text == "=" || relation->text == NotEqual || relation->text == Approx) throw Refusal{"Disequazione con parametri: una disequazione per volta"};
    std::vector<std::string> names;
    collectVars(relation, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    const std::string op = relation->text;
    const E f = sub(relation->args[0], relation->args[1]);
    const E joined = attempt(G::Factor, {f});
    if (!joined || !readable(joined) || !verified(f, tidy(joined))) throw none;

    if (names.size() > 1) return parametricLinear(relation, x, tidy(joined));
    const std::string p = names[0];

    // ---- fattori in x: dispari (cambiano segno) e pari, al numeratore e al denominatore
    struct Factor { E g, a, b, c, delta; int degree; std::int64_t power; };
    std::vector<Factor> factors;
    std::vector<E> plain;                                  // fattori senza x: hanno il segno loro
    for (const E& t : joined->op == Op::Mul ? tidy(joined)->op == Op::Mul ? tidy(joined)->args : std::vector<E>{tidy(joined)} : std::vector<E>{tidy(joined)}) {
        E base = t;
        std::int64_t n = 1, d = 1;
        if (t->op == Op::Pow) { base = t->args[0]; if (!rational(t->args[1], n, d) || d != 1) throw none; }
        if (!isPolynomial(base, x) || !isPolynomial(base, p)) throw none;
        if (!containsVar(base, x)) { plain.push_back(t); continue; }
        const E list_ = ask(G::Coefficients, {base, var(x)});
        if (!list_ || list_->op != Op::List || list_->args.size() < 2 || list_->args.size() > 3) throw none;
        Factor q;
        q.g = base;
        q.power = n;
        q.degree = static_cast<int>(list_->args.size()) - 1;
        const std::size_t k = list_->args.size();
        q.a = tidy(list_->args[0]);
        q.b = tidy(list_->args[1]);
        q.c = k == 3 ? tidy(list_->args[2]) : num(0);
        if (q.degree == 2) q.delta = simplest(sub(power(q.b, num(2)), mul({num(4), q.a, q.c})));
        factors.push_back(q);
    }
    if (factors.empty() || factors.size() > 5) throw none;

    // ---- valori critici del parametro
    Parameter P(*this, p);
    for (const E& t : plain) P.add(t->op == Op::Pow ? t->args[0] : t);
    for (std::size_t i = 0; i < factors.size(); ++i) {
        P.add(factors[i].a);
        if (factors[i].degree == 2) P.add(factors[i].delta);
        for (std::size_t j = 0; j < i; ++j) {
            const E r = ask(G::Resultant, {factors[i].g, factors[j].g, var(x)});
            if (!r || !readable(r)) throw none;
            P.add(r);
        }
    }

    // ---- le radici come formule, vere dove il coefficiente direttivo non e' nullo e Δ>0
    struct Formula { E value; std::size_t factor; };
    std::vector<Formula> formulas;
    for (std::size_t i = 0; i < factors.size(); ++i) {
        const Factor& q = factors[i];
        if (q.degree == 1) { formulas.push_back({simplest(mul({num(-1), q.b, inv(q.a)})), i}); continue; }
        E delta, two[2];
        quadraticRoots(*this, q.a, q.b, q.c, delta, two);
        for (const E& v : two) formulas.push_back({v, i});
    }

    const auto exact = [&](const E& value) -> XSet {        // la disequazione con il parametro sostituito
        const auto saved = notes;
        const auto conditions_ = conditions;
        conditions.clear();
        XSet out;
        const E r = rel(op, simplest(substitute(relation->args[0], p, value)), simplest(substitute(relation->args[1], p, value)));
        std::vector<Need> list;                            // l'esistenza si guarda sulla relazione di partenza
        needs(substitute(relation, p, value), list);
        try { out.set = region(list, &r, x); } catch (const Message& w) { out.all = w.text.find("Vera") == 0; }
        notes = saved;
        conditions = conditions_;
        return out;
    };
    const auto answerIn = [&](const ParamCase& c) -> XSet {   // la risposta con le formule
        const E at = P.sample(c, 0.5);
        const double v = constantValue(at, env).value_or(std::nan(""));
        Env e = env;
        e.set(p, v);
        struct Place { E value; double at; bool closed; };
        std::vector<Place> places;
        for (const Formula& q : formulas) {
            const Value w = evaluate(q.value, e);
            if (w.state == Value::State::Undefined) continue;  // Δ<0: nessuna radice in questo caso
            if (!w.ok()) throw none;
            const bool bottom = factors[q.factor].power < 0;
            places.push_back({q.value, w.real(), !bottom && (op == LessEqual || op == GreaterEqual)});
        }
        std::sort(places.begin(), places.end(), [](const Place& a, const Place& b) { return a.at < b.at; });
        for (std::size_t i = 0; i + 1 < places.size(); ++i) if (near(places[i].at, places[i + 1].at)) throw none;
        const auto good = [&](double t) { e.set(x, t); const auto h = holds(relation, e); if (!h) throw none; return *h; };
        const std::size_t n = places.size();
        std::vector<bool> in(n + 1);
        for (std::size_t i = 0; i <= n; ++i) in[i] = good(n == 0 ? 0.377 : i == 0 ? places[0].at - 1.03 : i == n ? places[n - 1].at + 1.03 : (places[i - 1].at + places[i].at) / 2 + 0.013 * (places[i].at - places[i - 1].at));
        const E X = var(x);
        XSet out;
        std::vector<E> parts, holes;
        if (std::all_of(in.begin(), in.end(), [](bool b) { return b; })) {
            for (const Place& q : places) if (!q.closed) holes.push_back(rel(NotEqual, X, q.value));
            if (holes.empty()) out.all = true; else out.set = logical(Op::And, holes);
            return out;
        }
        for (std::size_t i = 0; i <= n; ++i) {
            if (!in[i]) { if (i < n && !in[i + 1] && places[i].closed) parts.push_back(rel("=", X, places[i].value)); continue; }
            std::size_t j = i;
            while (j < n && places[j].closed && in[j + 1]) ++j;
            const E low = i ? rel(places[i - 1].closed ? LessEqual : "<", places[i - 1].value, X) : nullptr, high = j < n ? rel(places[j].closed ? LessEqual : "<", X, places[j].value) : nullptr;
            parts.push_back(low && high ? logical(Op::And, {low, high}) : high ? high : rel(places[i - 1].closed ? GreaterEqual : ">", X, places[i - 1].value));
            i = j;
        }
        if (!parts.empty()) out.set = logical(Op::Or, parts);
        return out;
    };

    // ---- tutti i casi, poi l'unione dei vicini uguali
    std::vector<ParamCase> cases;
    std::vector<XSet> answers;
    const auto agrees = [&](const XSet& formula, const E& at, const XSet& there) {      // la formula vale anche nel punto?
        if (!formula.set) return formula.all == there.all && !there.set;
        XSet s;
        s.set = substituted(*this, formula.set, p, at);
        if (!readable(s.set)) return false;
        std::vector<std::string> left;
        collectVars(s.set, left);
        std::vector<double> ends;
        endpoints(s.set, env, ends);
        // due estremi che si toccano (1<x<1, x<1 o x>1): il caso si scrive a parte
        for (std::size_t i = 0; i < ends.size(); ++i) for (std::size_t j = 0; j < i; ++j) if (near(ends[i], ends[j])) return false;
        return !left.empty() && !ends.empty() && sameSet(*this, s, there, x);
    };
    for (std::size_t i = 0; i < P.intervals(); ++i) {
        Job::checkpoint();
        const ParamCase c = P.interval(i);
        const XSet now = answerIn(c);
        // controllo: la disequazione risolta da capo con tre valori del parametro
        for (double t : {0.5, 0.23, 0.81}) {
            const E v = P.sample(c, t);
            if (!agrees(now, v, exact(v))) throw Refusal{"Risultato non verificato"};
        }
        if (i == 0) { cases.push_back(c); answers.push_back(now); continue; }
        const std::size_t k = i - 1;                        // il valore critico tra i due
        const E at = P.critical[k].value;
        const XSet there = exact(at);
        const bool left = agrees(answers.back(), at, there), right = agrees(now, at, there);
        if (left && right && keyOf(answers.back()) == keyOf(now)) { cases.back().hi = c.hi; cases.back().withHi = false; continue; }
        if (left) cases.back().withHi = true;
        if (!left && !right) { cases.push_back(P.at(k)); answers.push_back(there); }
        cases.push_back(c);
        answers.push_back(now);
        if (!left && right) cases.back().withLo = true;
    }
    // ---- la risposta: i casi come voci, e in una riga sola
    std::vector<std::size_t> order;
    Parameter::arrange(cases, P.critical, order);
    std::vector<E> all;
    std::vector<Detail> list;
    std::string empty;
    std::size_t kept = 0;
    const XSet* only = nullptr;
    for (std::size_t i : order) {
        if (!P.allowed(cases[i])) continue;
        ++kept;
        only = &answers[i];
        const E c = P.condition(cases[i]);
        const XSet& s = answers[i];
        list.push_back({Detail::Link::Item, P.title(cases[i]), s.set ? text(s.set) : std::string(), {}, s.set ? "" : s.all ? "vera per ogni " + x + " reale" : "nessuna soluzione"});
        if (s.none()) { empty += (empty.empty() ? "" : ", ") + human(c ? c : rel("=", var(p), var(p))); continue; }
        std::vector<E> v;
        if (c) { if (c->op == Op::And) v = c->args; else v.push_back(c); }
        if (s.set) { if (s.set->op == Op::And) v.insert(v.end(), s.set->args.begin(), s.set->args.end()); else v.push_back(s.set); }
        if (!v.empty()) all.push_back(logical(Op::And, v)); else all.push_back(nullptr);
    }
    if (kept == 1) {                                        // un caso solo: la risposta e' quella
        if (only->set) return only->set;
        throw Message{only->all ? "Vera per ogni " + x + " reale" : "Nessuna soluzione reale", ""};
    }
    details = std::move(list);
    if (!empty.empty()) note("nessuna soluzione per " + empty);
    all.erase(std::remove(all.begin(), all.end(), nullptr), all.end());
    if (all.empty()) throw Message{"Nessuna soluzione reale", ""};
    return logical(Op::Or, all);
}

// Con due o piu' parametri solo A·x + B op 0: conta il segno di A.
E Machine::parametricLinear(const E& relation, const std::string& x, const E&) {
    const Refusal none{"Disequazione con pi\xC3\xB9 parametri: solo di 1\xC2\xB0 grado in " + x};
    const E f = sub(relation->args[0], relation->args[1]);
    if (!isPolynomial(tidy(f), x)) throw none;
    const E list_ = ask(G::Coefficients, {f, var(x)});
    if (!list_ || list_->op != Op::List || list_->args.size() != 2) throw none;
    const E a = simplest(list_->args[0]), b = simplest(list_->args[1]);
    if (!verified(f, add({mul({a, var(x)}), b}))) throw Refusal{"Risultato non verificato"};
    const std::string op = relation->text, mirrored = op == "<" ? ">" : op == ">" ? "<" : op == LessEqual ? GreaterEqual : LessEqual;
    const E r = simplest(mul({num(-1), b, inv(a)})), X = var(x);
    std::vector<E> all;
    const auto put = [&](const E& condition, const E& set, const std::string& otherwise) {
        details.push_back({Detail::Link::Item, "Se " + human(condition), set ? text(set) : std::string(), {}, otherwise});
        std::vector<E> v = condition->op == Op::And ? condition->args : std::vector<E>{condition};
        if (set) v.push_back(set);
        if (set || otherwise.find("vera") == 0) all.push_back(logical(Op::And, v));
    };
    std::vector<std::string> inA;
    collectVars(a, inA);
    if (inA.empty()) {                                      // x > a+b: nessun caso
        const Sign s = sign(a);
        if (s != Sign::Positive && s != Sign::Negative) throw none;
        return rel(s == Sign::Positive ? op : mirrored, X, r);
    }
    put(rel(">", a, num(0)), rel(op, X, r), "");
    put(rel("<", a, num(0)), rel(mirrored, X, r), "");
    const std::string opposite = op == "<" ? GreaterEqual : op == ">" ? LessEqual : op == LessEqual ? ">" : "<";
    std::vector<std::string> inB;
    collectVars(b, inB);
    if (inB.empty()) {
        const Sign s = sign(b);
        const bool yes = op == "<" ? s == Sign::Negative : op == ">" ? s == Sign::Positive : op == LessEqual ? s != Sign::Positive : s != Sign::Negative;
        put(rel("=", a, num(0)), nullptr, yes ? "vera per ogni " + x + " reale" : "nessuna soluzione");
    } else {
        put(logical(Op::And, {rel("=", a, num(0)), rel(op, b, num(0))}), nullptr, "vera per ogni " + x + " reale");
        put(logical(Op::And, {rel("=", a, num(0)), rel(opposite, b, num(0))}), nullptr, "nessuna soluzione");
    }
    // controllo: la verita' in molti punti
    const E whole = logical(Op::Or, all);
    std::vector<std::string> names;
    collectVars(relation, names);
    int seen = 0;
    for (int k = 0; k < 120; ++k) {
        Env e = env;
        samplePoint(names, k, e);
        const auto p = holds(relation, e), q = holds(whole, e);
        if (!p || !q) continue;
        ++seen;
        if (*p != *q) throw Refusal{"Risultato non verificato"};
    }
    if (seen < 20) throw Refusal{"Risultato non verificato"};
    return whole;
}

} // namespace fx::cas
