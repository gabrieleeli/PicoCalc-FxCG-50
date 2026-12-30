// CAS, STEPS: semplificazione, campo di esistenza, sistemi non lineari e di disequazioni (v1.35.0,
// CA-75 e CA-76; vedi cas_steps.hpp).
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
E light(const E& e) { TidyOptions o; o.sortTerms = false; return tidy(e, o); }
E replaceAll(const E& e, const std::function<E(const E&)>& f) {       // f da' nullptr per «non e' questo»
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    bool changed = false;
    for (const E& c : e->args) { a.push_back(replaceAll(c, f)); changed = changed || a.back() != c; }
    return changed ? std::make_shared<Expr>(e->op, e->text, std::move(a)) : e;
}
bool anyFn(const E& e, const char* name) { return contains(e, Op::Fn, name); }
bool trig(const E& e) { return anyFn(e, "sin") || anyFn(e, "cos") || anyFn(e, "tan"); }
// c·sin(u)² (o cos): il coefficiente e l'argomento
bool square(const E& t, const char* name, E& c, E& u) {
    std::vector<E> rest;
    bool found = false;
    for (const E& f : factorsOf(t)) {
        if (!found && f->op == Op::Pow && isNum(f->args[1], 2) && isFn(f->args[0], name)) { u = f->args[0]->args[0]; found = true; } else rest.push_back(f);
    }
    c = tidy(mul(rest));
    return found;
}
// Una somma con c·sin²u + c·cos²u, oppure c - c·sin²u; nullptr se non c'e'.
E pythagoras(const E& e, std::string& rule) {
    return replaceAll(e, [&](const E& s) -> E {
        if (s->op != Op::Add || !rule.empty()) return nullptr;
        const auto& t = s->args;
        for (std::size_t i = 0; i < t.size(); ++i)
            for (std::size_t j = 0; j < t.size(); ++j) {
                if (i == j) continue;
                E a, u, b, w;
                std::vector<E> rest;
                for (std::size_t k = 0; k < t.size(); ++k) if (k != i && k != j) rest.push_back(t[k]);
                if (square(t[i], "sin", a, u) && square(t[j], "cos", b, w) && same(a, b) && same(u, w)) { rule = "sin\xC2\xB2+cos\xC2\xB2=1"; rest.push_back(a); return add(rest); }
                for (const auto& [from, to, name] : {std::tuple{"sin", "cos", "1-sin\xC2\xB2=cos\xC2\xB2"}, std::tuple{"cos", "sin", "1-cos\xC2\xB2=sin\xC2\xB2"}})
                    if (square(t[i], from, a, u) && !trig(t[j]) && same(tidy(neg(a)), tidy(t[j]))) { rule = name; rest.push_back(mul({tidy(t[j]), power(fn(to, {u}), num(2))})); return add(rest); }
            }
        return nullptr;
    });
}
} // namespace

// ---------------------------------------------------------------- simplify
void Steps::simplification(const E& e, const E& result) {
    start(e);
    const auto already = [&] { out.resize(1); out.push_back({Link::Equivalent, "\xC3\x88 gi\xC3\xA0 nella forma pi\xC3\xB9 breve", nullptr, nullptr, {}}); checkEqual(result); };
    if (same(e, result)) { already(); return; }
    E now = e;
    bool named = false;
    // una riga nuova solo se la regola ha cambiato qualcosa; poi i conti che ne seguono
    const auto line = [&](const std::string& rule, const E& next, const std::string& note = {}) {
        if (!next || !Machine::readable(next) || same(next, now) || same(next, out.back().line)) return false;
        equal(rule, next, note);
        now = next;
        named = true;
        return true;
    };
    const auto settle = [&](const char* rule = "Si semplifica") { const E t = light(now); if (!same(t, now)) { equal(rule, t); now = t; } };
    // √(u²) = |u|
    line("Radice di un quadrato: \xE2\x88\x9A(u\xC2\xB2)=|u|", replaceAll(now, [&](const E& s) -> E { return isFn(s, "sqrt") && s->args[0]->op == Op::Pow && isNum(s->args[0]->args[1], 2) ? fn("abs", {s->args[0]->args[0]}) : nullptr; }));
    // radici di numeri: √12 = 2√3
    if (!contains(e, Op::Var) && anyFn(e, "sqrt")) line("Si portano fuori i quadrati", replaceAll(e, [&](const E& s) -> E { return isFn(s, "sqrt") && s->args[0]->op == Op::Num ? tidy(s) : nullptr; }));
    settle(contains(e, Op::Var) ? "Si riordina" : "Si sommano i termini simili");
    if (anyFn(now, "tan")) line("tan=sin/cos", replaceAll(now, [&](const E& s) -> E { return isFn(s, "tan") ? mul({fn("sin", {s->args[0]}), inv(fn("cos", {s->args[0]}))}) : nullptr; }));
    settle();
    // e^(ln u) = u, ln(e^u) = u: lo fa la forma canonica
    if (anyFn(now, "ln")) line("ln(e^u)=u, e^(ln u)=u", replaceAll(now, [&](const E& s) -> E { return s->op == Op::Pow && isConst(s->args[0], "e") && isFn(s->args[1], "ln") ? s->args[1]->args[0] : nullptr; }));
    if (anyFn(now, "ln") && now->op == Op::Add) {
        const E c = m.attempt(G::LnCollect, {now});
        if (c && Machine::readable(c)) line("Propriet\xC3\xA0 dei logaritmi: ln a+ln b=ln(ab), n ln a=ln(a^n)", light(c));
    }
    for (int k = 0; k < 4 && trig(now); ++k) {
        std::string rule;
        const E next = pythagoras(now, rule);
        if (rule.empty() || !line(rule, next)) break;
        settle();
    }
    if (trig(now) && now->op == Op::Add) {
        const E c = m.attempt(G::Factor, {now});                      // sin^4+sin²cos² = sin²(sin²+cos²)
        if (c && Machine::readable(c) && tidy(c)->op == Op::Mul && contains(tidy(c), Op::Add)) {
            std::string rule;
            const E t = tidy(c), next = pythagoras(t, rule);
            if (!rule.empty() && line("Raccoglimento a fattor comune", t)) { line(rule, next); settle(); }
        }
    }
    if (trig(now)) {
        // sin(2x), cos(2x) accanto a funzioni di x: si sviluppano
        std::vector<E> inner;
        const std::function<void(const E&)> walk = [&](const E& s) { if (isFn(s, "sin") || isFn(s, "cos")) { if (std::none_of(inner.begin(), inner.end(), [&](const E& o) { return same(o, s->args[0]); })) inner.push_back(s->args[0]); } for (const E& a : s->args) walk(a); };
        walk(now);
        const auto doubled = [&](const E& u) { return std::any_of(inner.begin(), inner.end(), [&](const E& o) { return same(tidy(mul({num(2), o})), tidy(u)); }); };
        E c = replaceAll(now, [&](const E& s) -> E {
            if (isFn(s, "sin") && doubled(s->args[0])) { const E h = tidy(mul({s->args[0], inv(num(2))})); return mul({num(2), fn("sin", {h}), fn("cos", {h})}); }
            if (isFn(s, "cos") && doubled(s->args[0])) { const E h = tidy(mul({s->args[0], inv(num(2))})); return sub(power(fn("cos", {h}), num(2)), power(fn("sin", {h}), num(2))); }
            return nullptr;
        });
        if (line("Formule di duplicazione", c)) settle();
        for (int k = 0; k < 4; ++k) { std::string rule; const E next = pythagoras(now, rule); if (rule.empty() || !line(rule, next)) break; settle(); }
    }
    // fratte: denominatore comune, scomposizione, semplificazione
    E top, bottom;
    const auto divided = [&](const E& s) { std::vector<Need> n; m.needs(s, n); return std::any_of(n.begin(), n.end(), [](const Need& q) { return q.kind == Need::Kind::NonZero; }); };
    const bool powers = contains(now, Op::Fn, "sqrt") || contains(now, Op::Fn, "root");
    if (divided(now) && !powers) {
        if (now->op == Op::Add) {
            const E j = m.attempt(G::Normal, {now}), f = m.attempt(G::Factor, {now});
            E t, b;
            if (f && Machine::readable(f)) { fraction(tidy(f), t, b); if (!isNum(b, 1)) {
                // ogni termine portato al denominatore comune
                std::vector<E> pieces;
                for (const E& q : termsOf(now)) { const E n = m.attempt(G::Normal, {mul({q, b})}); if (!n || !Machine::readable(n)) { pieces.clear(); break; } pieces.push_back(m.simplest(n)); }
                if (!pieces.empty()) line("Denominatore comune: " + human(b), mul({add(pieces), inv(b)}));
            } }
            if (j && Machine::readable(j)) { E u, w; fraction(tidy(j), u, w); if (!isNum(b, 1)) line("Si sommano i numeratori", mul({m.simplest(u), inv(isNum(w, 1) ? num(1) : tidy(w))})); }
        }
        fraction(light(now), top, bottom);
        const E ft = m.attempt(G::Factor, {top}), fb = m.attempt(G::Factor, {bottom});
        if (ft && fb && Machine::readable(ft) && Machine::readable(fb) && !isNum(tidy(bottom), 1)) {
            const E t = tidy(ft), b = tidy(fb);
            const std::vector<E> above = factorsOf(t), below = factorsOf(b);
            if (above.size() > 1 || below.size() > 1 || t->op == Op::Pow || b->op == Op::Pow) line("Si scompongono numeratore e denominatore", mul({t, inv(b)}));
            // il fattore comune, con la sua condizione
            std::vector<std::string> common;
            const auto base = [](const E& q) { return q->op == Op::Pow && q->args[1]->op == Op::Num ? q->args[0] : q; };
            for (const E& p : above) for (const E& q : below) { std::int64_t n, d; if (!rational(p, n, d) && same(base(p), base(q))) common.push_back(human(base(p))); }
            if (!common.empty()) { std::string s; for (const auto& c : common) s += (s.empty() ? "" : ", ") + c; line("Si semplifica per " + s, tidy(mul({t, inv(b)})), "con " + s + (common.size() > 1 ? " diversi" : " diverso") + " da zero"); }
        }
    } else if (!powers && (now->op == Op::Add || now->op == Op::Mul)) {
        const E w = m.attempt(G::Expand, {now});
        if (w && Machine::readable(w)) line("Si svolgono i prodotti e si sommano i termini simili", tidy(w));
    }
    if (powers) {
        const E n = m.attempt(G::Normal, {now});
        fraction(light(now), top, bottom);
        if (anyFn(bottom, "sqrt") && n && Machine::readable(n)) line("Si razionalizza il denominatore", tidy(n));
    }
    if (!named && same(tidy(e), result)) { already(); return; }
    if (!same(out.back().line, result)) { if (!named) throw NoSteps{}; equal("Si scrive in forma pi\xC3\xB9 breve", result); }
    if (!named) throw NoSteps{};
    checkEqual(result);
}

// ---------------------------------------------------------------- domain
namespace {
struct Reason { std::string title; E condition; };
// Le condizioni di esistenza con il motivo; le stesse di Machine::needs, che il controllo finale confronta.
void reasons(const E& e, const std::string& x, std::vector<Reason>& out) {
    const auto put = [&](const std::string& t, const E& c) { if (!contains(c, Op::Var, x.c_str())) return; for (const Reason& r : out) if (same(r.condition, c)) return; out.push_back({t, c}); };
    std::int64_t n, d;
    if (e->op == Op::Pow) {
        const E& b = e->args[0];
        if (rational(e->args[1], n, d)) {
            if (d % 2 == 0) put(n < 0 ? "Radice al denominatore: radicando positivo" : "Radice di indice pari: radicando non negativo", rel(n < 0 ? ">" : GreaterEqual, b, num(0)));
            else if (n < 0) put(isFn(b, "sqrt") ? "Radice al denominatore: radicando positivo" : "Denominatore diverso da zero", isFn(b, "sqrt") ? rel(">", b->args[0], num(0)) : rel(NotEqual, b, num(0)));
        } else if (!isConst(b, "e") && contains(b, Op::Var)) put("Base di un esponente variabile: positiva", rel(">", b, num(0)));
    }
    if (e->op == Op::Fn) {
        const std::string& f = e->text;
        const auto& a = e->args;
        if (f == "sqrt") put("Radice quadrata: radicando non negativo", rel(GreaterEqual, a[0], num(0)));
        if (f == "root" && rational(a[0], n, d) && n % 2 == 0) put("Radice di indice pari: radicando non negativo", rel(GreaterEqual, a[1], num(0)));
        if (f == "ln" || (f == "log" && a.size() == 1)) put("Logaritmo: argomento positivo", rel(">", a[0], num(0)));
        if (f == "log" && a.size() == 2) { put("Logaritmo: argomento positivo", rel(">", a[1], num(0))); put("Base del logaritmo: positiva", rel(">", a[0], num(0))); put("Base del logaritmo: diversa da 1", rel(NotEqual, a[0], num(1))); }
        if (f == "tan") put("Tangente: il coseno non deve annullarsi", rel(NotEqual, fn("cos", {a[0]}), num(0)));
        if (f == "asin" || f == "acos") put("Arcoseno e arcocoseno: argomento tra -1 e 1", logical(Op::And, {rel(LessEqual, num(-1), a[0]), rel(LessEqual, a[0], num(1))}));
        if (f == "acosh") put("Coseno iperbolico inverso: argomento almeno 1", rel(GreaterEqual, a[0], num(1)));
        if (f == "atanh") put("Tangente iperbolica inversa: argomento tra -1 e 1", logical(Op::And, {rel("<", num(-1), a[0]), rel("<", a[0], num(1))}));
        if (f == "piecewise" || f == "floor" || f == "ceil") throw NoSteps{};
    }
    for (const E& a : e->args) reasons(a, x, out);
}
} // namespace
void Steps::domain(const E& f, const std::string& x, const E& result, const std::string& message) {
    start(f, "Campo di esistenza di");
    std::vector<Reason> list;
    reasons(f, x, list);
    const bool all = !result && message.find("Ogni") == 0;
    if (!result && !all && message.find("Nessun") != 0) throw NoSteps{};
    if (list.empty()) {
        if (!all) throw NoSteps{};
        out.push_back({Link::Equivalent, "Nessuna condizione: " + x + " qualsiasi", nullptr, nullptr, "niente denominatori, radici di indice pari o logaritmi"});
        return;
    }
    const E none = rel("<", num(1), num(0)), every = rel("<", num(0), num(1));
    std::vector<E> conditions;
    for (const Reason& r : list) {
        conditions.push_back(r.condition);
        const auto notes = m.notes;
        E set;
        std::string plain;
        try { set = m.region({}, &r.condition, x); } catch (const Message& w) { plain = w.text.find("Vera") == 0 ? "sempre vera" : "mai vera"; }
        catch (const Refusal&) {
            const E u = sub(r.condition->args[0], r.condition->args[1]);
            const Roots z = m.solve(u, num(0), x);             // cos(x)≠0: una famiglia
            if (r.condition->text != NotEqual || z.numeric || z.list.empty()) throw NoSteps{};
            std::vector<E> v;
            for (const Root& q : z.list) v.push_back(rel(NotEqual, var(x), q.value));
            set = logical(Op::And, v);
        }
        std::string note = plain;
        for (const auto& s : m.notes) if (s.find("intero") != std::string::npos) note = s;
        m.notes = notes;
        out.push_back({Link::Fact, r.title, r.condition, set && !same(set, r.condition) ? set : nullptr, note});
    }
    // l'intersezione delle condizioni e' il risultato: valori in molti punti
    const E whole = logical(Op::And, conditions);
    int judged = 0;
    for (int k = 0; k < 160; ++k) {
        Env e = m.env;
        samplePoint({x}, k, e);
        const auto truth = [&](const E& c) -> std::optional<bool> {
            if (!contains(c, Op::Var, "k")) return holds(c, e);
            for (int i = -30; i <= 30; ++i) { Env w = e; w.set("k", i); if (!holds(c, w).value_or(true)) return false; }
            return true;
        };
        const auto want = truth(whole), got = result ? truth(result) : std::optional<bool>(all);
        bool lives = true;
        for (const E& c : conditions) for (const E& q : c->op == Op::And ? c->args : std::vector<E>{c}) for (const E& s : q->args) lives = lives && evaluate(s, e).state != Value::State::Undefined;
        if (!got || (lives && !want)) continue;
        ++judged;
        if (*got != (lives && *want)) throw NoSteps{};
        for (const Step& s : out) if (s.link == Link::Fact && s.also) { const auto a = truth(s.line), b = truth(s.also); if (a && b && *a != *b) throw NoSteps{}; }
    }
    if (judged < 20) throw NoSteps{};
    (void)none; (void)every;
    out.push_back({Link::Equivalent, list.size() > 1 ? "Devono valere tutte: si prende la parte comune" : result ? "Soluzione" : message, result, nullptr, result ? "" : list.size() > 1 ? message : ""});
}

// ---------------------------------------------------------------- sistemi di disequazioni in una incognita
void Steps::inequalitySystem(const std::vector<E>& relations, const std::string& x, const E& result, const std::string& message) {
    start(logical(Op::And, relations));
    for (const E& r : relations) {
        const auto notes = m.notes;
        E set;
        std::string plain;
        try { set = m.inequality(r, x); } catch (const Message& w) { plain = w.text.find("Vera") == 0 ? "vera per ogni " + x : "nessuna soluzione"; }
        std::string note = plain;
        for (const auto& s : m.notes) if (s.find("intero") != std::string::npos) note = s;
        m.notes = notes;
        out.push_back({Link::Fact, r->op == Op::Rel && r->text == "=" ? "Si risolve l'equazione" : "Si risolve la disequazione", r, set, note});
    }
    // ogni riga e il risultato, in molti punti e sui confini
    std::vector<double> points;
    for (int k = 0; k < 90; ++k) { Env e = m.env; samplePoint({x}, k, e); points.push_back(*e.find(x)); }
    const std::function<void(const E&)> ends = [&](const E& e) { if (e->op == Op::Rel) { for (const E& a : e->args) if (const auto v = constantValue(a, m.env)) for (double d : {0.0, 1e-3, -1e-3}) points.push_back(*v + d); } else for (const E& a : e->args) ends(a); };
    for (const Step& s : out) if (s.also) ends(s.also);
    int judged = 0;
    for (double v : points) {
        Env e = m.env;
        e.set(x, v);
        const auto truth = [&](const E& c) -> std::optional<bool> {
            if (!contains(c, Op::Var, "k")) return holds(c, e);
            for (int i = -30; i <= 30; ++i) { Env w = e; w.set("k", i); if (holds(c, w).value_or(false)) return true; }
            return false;
        };
        bool all = true, sure = true;
        for (const Step& s : out) {
            if (s.link != Link::Fact) continue;
            const auto a = holds(s.line, e);
            const auto b = s.also ? truth(s.also) : std::optional<bool>(s.note.find("vera") == 0);
            if (!a) { sure = false; continue; }
            if (b && *a != *b) throw NoSteps{};
            all = all && *a;
        }
        if (!sure) continue;
        const auto got = result ? truth(result) : std::optional<bool>(message.find("Vera") == 0);
        if (!got) continue;
        ++judged;
        if (*got != all) throw NoSteps{};
    }
    if (judged < 40) throw NoSteps{};
    out.push_back({Link::Equivalent, "Devono valere insieme: si prende la parte comune", result, nullptr, result ? "" : message});
}

// ---------------------------------------------------------------- sistemi non lineari
void Steps::nonlinearSystem(const std::vector<E>& equations, const std::vector<std::string>& unknowns, const E& result, const std::string& message) {
    if (unknowns.size() < 2) throw NoSteps{};
    std::vector<std::string> names;
    for (const E& q : equations) collectVars(q, names);
    if (names.size() > unknowns.size()) throw NoSteps{};
    if (!result && message.find("Nessuna soluzione") != 0) throw NoSteps{};
    // le soluzioni finali: ogni riga deve valere per tutte
    std::vector<Env> solutions;
    if (result)
        for (const E& s : result->op == Op::Or ? result->args : std::vector<E>{result}) {
            Env e = m.env;
            for (const E& q : s->op == Op::And ? s->args : std::vector<E>{s}) e.set(q->args[0]->text, evaluate(q->args[1], e).real());
            solutions.push_back(e);
        }
    const auto valid = [&](const std::vector<E>& line) {
        for (const Env& e : solutions) {
            const std::function<bool(const E&)> ok = [&](const E& r) -> bool {
                if (r->op == Op::Or) return std::any_of(r->args.begin(), r->args.end(), ok);
                if (r->op == Op::And) return std::all_of(r->args.begin(), r->args.end(), ok);
                const Value a = evaluate(r->args[0], e), b = evaluate(r->args[1], e);
                return a.ok() && b.ok() && std::abs(a.z - b.z) <= 1e-6 * std::max({1.0, std::abs(a.z), std::abs(b.z)});
            };
            for (const E& r : line) if (!ok(r)) throw NoSteps{};
        }
    };
    const auto put_ = [&](const std::string& rule, const std::vector<E>& line, const std::string& note = {}) { valid(line); put(Link::Equivalent, rule, logical(Op::And, line), note); };
    start(logical(Op::And, equations));
    std::vector<E> f;                                    // tutte = 0
    for (const E& q : equations) f.push_back(m.simplest(sub(q->args[0], q->args[1])));
    for (const E& p : f) for (const auto& u : unknowns) if (!isPolynomial(p, u)) throw NoSteps{};
    std::vector<E> known;                                // y = 5 - x
    std::vector<std::string> left = unknowns;
    const auto zero = [](const E& p) { return rel("=", p, num(0)); };
    const auto lines = [&](const std::vector<E>& open) { std::vector<E> v = known; for (const E& p : open) v.push_back(zero(p)); return v; };

    // somma e prodotto: x+y=s, xy=p
    if (f.size() == 2 && unknowns.size() == 2) {
        const E X = var(unknowns[0]), Y = var(unknowns[1]);
        for (int k : {0, 1}) {
            const E s = m.simplest(neg(sub(f[static_cast<std::size_t>(k)], add({X, Y})))), p = m.simplest(neg(sub(f[static_cast<std::size_t>(1 - k)], mul({X, Y}))));
            if (contains(s, Op::Var) || contains(p, Op::Var)) continue;
            const E t = var(containsVar(X, "t") || containsVar(Y, "t") ? "z" : "t"), q = tidy(add({power(t, num(2)), mul({neg(s), t}), p}));
            out.push_back({Link::Fact, "Somma " + human(s) + " e prodotto " + human(p) + ": " + unknowns[0] + " e " + unknowns[1] + " sono le radici di", zero(q), nullptr, "t\xC2\xB2-st+p=0"});
            const auto notes = m.notes;
            const Roots r = m.solve(q, num(0), t->text);
            m.notes = notes;
            for (const Env& e : solutions) for (const auto& u : unknowns) if (std::none_of(r.list.begin(), r.list.end(), [&](const Root& w) { return std::abs(w.at - *e.find(u)) < 1e-7 * std::max(1.0, std::abs(w.at)); })) throw NoSteps{};
            if (!result) { if (!r.list.empty()) throw NoSteps{}; out.push_back({Link::Equivalent, message, nullptr, nullptr, "il discriminante \xC3\xA8 negativo"}); return; }
            std::vector<E> v;
            for (const Root& w : r.list) v.push_back(rel(w.approximate ? Approx : "=", t, w.value));
            out.push_back({Link::Fact, "Le radici", logical(Op::Or, v), nullptr, {}});
            out.push_back({Link::Equivalent, "Le due scelte possibili", result, nullptr, {}});
            return;
        }
        // due circonferenze: la differenza e' lineare
        const auto linear = [&](const E& p) { for (const auto& u : unknowns) { E a, b; if (containsVar(p, u) && !linearIn(m, p, u, a, b)) return false; } for (std::size_t i = 0; i < 2; ++i) { E a, b; if (containsVar(p, unknowns[i]) && (!linearIn(m, p, unknowns[i], a, b) || contains(a, Op::Var))) return false; } return true; };
        if (!linear(f[0]) && !linear(f[1])) {
            const E d = m.simplest(sub(f[0], f[1]));
            if (linear(d) && contains(d, Op::Var)) { f[1] = d; put_("Si sottraggono le due equazioni: i quadrati spariscono", lines(f)); }
        }
    }
    // sostituzione: un'incognita di 1° grado con coefficiente numerico, poi le altre
    while (left.size() > 1) {
        std::size_t at = f.size();
        std::string who;
        E value;
        for (std::size_t i = 0; i < f.size(); ++i)
            for (const auto& u : left) {
                E a, b;
                if (!containsVar(f[i], u) || !linearIn(m, f[i], u, a, b) || contains(a, Op::Var)) continue;
                const E v = m.simplest(mul({num(-1), b, inv(a)}));
                if (at < f.size() && weight(v) >= weight(value)) continue;
                at = i; who = u; value = v;
            }
        if (at == f.size()) break;
        known.push_back(rel("=", var(who), value));
        f.erase(f.begin() + static_cast<std::ptrdiff_t>(at));
        left.erase(std::remove(left.begin(), left.end(), who), left.end());
        put_("Si ricava " + who, lines(f));
        bool any = false;
        for (E& p : f) if (containsVar(p, who)) { p = m.simplest(substitute(p, who, value)); any = true; }
        for (std::size_t i = 0; i + 1 < known.size(); ++i) known[i] = rel("=", known[i]->args[0], m.simplest(substitute(known[i]->args[1], who, value)));
        f.erase(std::remove_if(f.begin(), f.end(), [](const E& p) { return isNum(p, 0); }), f.end());
        for (const E& p : f) if (!contains(p, Op::Var)) { if (result) throw NoSteps{}; put_("Si sostituisce " + who, lines(f), "un'uguaglianza falsa"); out.push_back({Link::Equivalent, message, nullptr, nullptr, {}}); return; }
        if (any) put_("Si sostituisce " + who + " nelle altre", lines(f));
    }
    std::string last = left.empty() ? "" : left[0];
    if (left.size() == 2 && f.size() == 2) {              // eliminazione con il risultante
        const E r = m.ask(G::Resultant, {f[0], f[1], var(left[1])});
        if (!r || !Machine::readable(r) || !containsVar(r, left[0])) throw NoSteps{};
        const E p = m.ask(G::Factor, {r});
        put_("Si elimina " + left[1], {zero(p && Machine::readable(p) ? tidy(p) : m.simplest(r))}, "risultante delle due equazioni: ogni soluzione del sistema la soddisfa");
        out.back().link = Link::Implies;
    } else if (left.size() != 1 || f.empty()) throw NoSteps{};
    const E final_ = left.size() == 2 ? out.back().line->args[0] : f[0];
    const auto notes = m.notes;
    const Roots r = m.solve(final_, num(0), last);
    m.notes = notes;
    if (r.all || r.region) throw NoSteps{};
    if (r.list.empty()) { if (result) throw NoSteps{}; out.push_back({Link::Equivalent, message, nullptr, nullptr, "l'equazione in " + last + " non ha soluzioni reali"}); return; }
    std::vector<E> v;
    for (const Root& w : r.list) v.push_back(rel(w.approximate ? Approx : "=", var(last), w.value));
    for (const Env& e : solutions) if (std::none_of(r.list.begin(), r.list.end(), [&](const Root& w) { return std::abs(w.at - *e.find(last)) < 1e-6 * std::max(1.0, std::abs(w.at)); })) throw NoSteps{};
    out.push_back({Link::Fact, "Si risolve in " + last, zero(final_), logical(Op::Or, v), {}});
    if (left.size() == 1 && f.size() == 1 && !result) throw NoSteps{};
    if (!result) { out.push_back({Link::Equivalent, message, nullptr, nullptr, "le altre incognite non sono reali"}); return; }
    out.push_back({Link::Equivalent, "Le altre incognite, per sostituzione", result, nullptr, left.size() == 2 || solutions.size() < r.list.size() ? "si tengono solo le terne che soddisfano ogni equazione" : ""});
    if (unknowns.size() == 2 && !out.back().note.empty()) out.back().note = "si tengono solo le coppie che soddisfano le due equazioni";
}

} // namespace fx::cas
