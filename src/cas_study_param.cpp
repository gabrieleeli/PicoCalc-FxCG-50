// CAS (v1.35.0, CA-71): studio di una funzione con un parametro, con i casi (vedi cas_param.hpp).
//
// Zeri di f, y' e y" e bordi del dominio si scrivono come formule nel parametro; i valori critici sono
// quelli in cui una formula compare, sparisce o ne incontra un'altra. In ogni caso un valore di prova da'
// l'ordine dei punti; altri otto devono dare lo stesso ordine, e una ricerca numerica non deve
// trovare zeri in piu': altrimenti lo studio non si fa e lo si dice.
#include "cas_param.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
using Link = Detail::Link;
bool near(double a, double b) { return std::abs(a - b) <= 1e-7 * std::max({1.0, std::abs(a), std::abs(b)}); }

struct Facts {                             // cio' che si dice in un caso
    XSet domain, positive, negative, up, down, convex, concave;
    std::vector<E> zeros;
    struct Mark { E x, y; int kind; };      // 1 massimo, 2 minimo, 3 flesso
    std::vector<Mark> marks;
    E limit[2];
    std::string said[2];
};
// Quali zeri hanno una formula: senza quelli di f mancano solo zeri e segno (e^x−kx).
struct Known { bool f{true}, d1{true}, d2{true}; };
enum : unsigned { ZeroF = 1, Zero1 = 2, Zero2 = 4, EdgeOpen = 8, EdgeClosed = 16 };   // EdgeOpen: f non esiste nel punto
struct Formula { E value; unsigned what; };

struct Discussion {
    Machine& m;
    const E f;
    const std::string x, p;
    Parameter P;
    E d1, d2;
    std::vector<Need> needF, need1, need2;
    std::vector<Formula> formulas;
    Known known;
    std::vector<E> grown;                  // fattori polinomiali in x: i risultanti danno gli incontri
    Discussion(Machine& machine, E function, std::string variable, std::string parameter) : m(machine), f(std::move(function)), x(std::move(variable)), p(std::move(parameter)), P(machine, p) {}

    // Gli zeri di g(x) come formule in p; i valori critici vanno in P.
    void roots(const E& g, unsigned what) {
        const Refusal none{"Studio con parametro: zeri senza una formula esatta"};
        if (!containsVar(g, x)) return;
        const E joined = m.attempt(G::Factor, {g});
        const E t = joined && Machine::readable(joined) && m.verified(g, tidy(joined)) ? tidy(joined) : tidy(g);
        for (const E& part : t->op == Op::Mul ? t->args : std::vector<E>{t}) {
            E base = part;
            std::int64_t n, d;
            if (part->op == Op::Pow) {
                if (isConst(part->args[0], "e")) continue;               // e^u non si annulla
                if (rational(part->args[1], n, d)) { if (n < 0) continue; base = part->args[0]; }
            }
            if (isFn(base, "sqrt")) base = base->args[0];               // √u e ln u si annullano con u=0 e u=1
            else if (isFn(base, "root")) base = base->args[1];
            else if (isFn(base, "ln")) base = m.simplest(sub(base->args[0], num(1)));
            if (!containsVar(base, x)) { if (containsVar(base, p)) P.add(base); continue; }
            put(base, what);
        }
    }
    void put(const E& base, unsigned what) {
        const Refusal none{"Studio con parametro: zeri senza una formula esatta"};
        if (isPolynomial(base, x) && isPolynomial(base, p)) {
            const E c = m.ask(G::Coefficients, {base, var(x)});
            if (!c || c->op != Op::List) throw none;
            const std::size_t k = c->args.size();
            if (k == 2 || k == 3) {
                const E a = tidy(c->args[0]), b = tidy(c->args[1]);
                P.add(a);
                grown.push_back(base);
                if (k == 2) { point(m.simplest(mul({num(-1), b, inv(a)})), what); return; }
                E delta, two[2];
                quadraticRoots(m, a, b, c->args[2], delta, two);
                P.add(delta);
                if (containsVar(a, p)) P.add(b);             // con a=0 resta un'equazione di 1° grado
                for (const E& v : two) point(v, what);
                return;
            }
        }
        const auto saved = m.notes;
        const Roots r = m.solve(base, num(0), x);
        m.notes = saved;
        if (r.all || r.region || r.numeric) throw none;
        for (const Root& q : r.list) {
            if (q.family || q.approximate) throw none;
            point(q.value, what);
            std::vector<Need> needs;
            m.needs(q.value, needs);
            for (const Need& w : needs) P.add(w.u);
        }
        if (isPolynomial(base, x) && isPolynomial(base, p)) grown.push_back(base);
    }
    void point(const E& v, unsigned what) {
        if (!Machine::readable(v)) throw Refusal{"Studio con parametro: zeri senza una formula esatta"};
        for (Formula& q : formulas) if (same(q.value, v)) { q.what |= what; return; }
        formulas.push_back({v, what});
    }

    struct Place { E value; double at; unsigned what; };
    // I punti in ordine per un valore del parametro (e gia' contenuto in `env`).
    std::vector<Place> places(const std::vector<Formula>& list, const Env& env) const {
        std::vector<Place> out;
        for (const Formula& q : list) {
            const Value v = evaluate(q.value, env);
            if (v.state == Value::State::Undefined || (v.ok() && v.z.imag() != 0)) continue;
            if (!v.ok()) throw Refusal{"Studio con parametro: punti incerti"};
            // una formula vale solo se li' la funzione si annulla davvero (|x|=k con k<0)
            bool merged = false;
            for (Place& o : out) if (near(o.at, v.real())) { o.what |= q.what; if (weight(q.value) < weight(o.value)) o.value = q.value; merged = true; }
            if (!merged) out.push_back({q.value, v.real(), q.what});
        }
        std::sort(out.begin(), out.end(), [](const Place& a, const Place& b) { return a.at < b.at; });
        return out;
    }
    int signOf(const E& g, Env& env, double t) const {                  // 1, -1, 0 nulla, 2 non esiste
        env.set(x, t);
        const Value v = evaluate(g, env);
        if (v.state == Value::State::Undefined) return 2;
        if (!v.ok() || std::abs(v.real()) <= 8 * v.error) { if (v.ok() && v.z == std::complex<double>{} && v.error == 0) return 0; throw Refusal{"Studio con parametro: segno incerto"}; }
        return v.real() > 0 ? 1 : -1;
    }
    Facts facts(const E& g, const E& g1, const E& g2, const std::vector<Place>& all, Env env, bool values = true) {
        Facts out;
        const std::size_t n = all.size();
        const auto first = [&](Env& at, double t) { if (known.f) return signOf(g, at, t); at.set(x, t); return evaluate(g, at).state == Value::State::Undefined ? 2 : 0; };     // solo se esiste
        const auto third = [&](Env& at, double t) { return known.d2 ? signOf(g2, at, t) : 0; };
        const auto middle = [&](std::size_t i, double t) { return n == 0 ? -0.377 + 2 * t : i == 0 ? all[0].at - 0.3 - 2 * t : i == n ? all[n - 1].at + 0.3 + 2 * t : all[i - 1].at + (all[i].at - all[i - 1].at) * (0.2 + 0.6 * t); };
        std::vector<int> s0(n + 1), s1(n + 1), s2(n + 1);
        for (std::size_t i = 0; i <= n; ++i) {
            s0[i] = first(env, middle(i, 0.41)); s1[i] = s0[i] == 2 ? 2 : signOf(g1, env, middle(i, 0.41)); s2[i] = s0[i] == 2 ? 2 : third(env, middle(i, 0.41));
            for (double t : {0.07, 0.9}) {                              // il segno non cambia nel tratto
                const double w = middle(i, t);
                if (first(env, w) != s0[i] || (s0[i] != 2 && (signOf(g1, env, w) != s1[i] || third(env, w) != s2[i]))) throw Refusal{"Studio con parametro: zeri senza una formula esatta"};
            }
        }
        std::vector<bool> exists(n);
        std::vector<int> value_(n);
        for (std::size_t i = 0; i < n; ++i) {
            const unsigned w = all[i].what;
            exists[i] = !(w & EdgeOpen) && (s0[i] != 2 || s0[i + 1] != 2 || (w & EdgeClosed));
            value_[i] = !exists[i] ? 2 : (w & ZeroF) ? 0 : 3;
            if (value_[i] == 3) {
                env.set(x, all[i].at);
                const Value v = evaluate(g, env);
                if (v.state == Value::State::Undefined) { if (w & EdgeClosed) { const int q = s0[i] != 2 ? s0[i] : s0[i + 1]; value_[i] = q == 2 ? 2 : q; } else { exists[i] = false; value_[i] = 2; } }
                else if (!known.f) value_[i] = 1;
                else if (!v.ok() || std::abs(v.real()) <= 8 * v.error) throw Refusal{"Studio con parametro: segno incerto"};
                else value_[i] = v.real() > 0 ? 1 : -1;
            }
        }
        const E X = var(x);
        const auto build = [&](const std::function<bool(std::size_t)>& in, const std::function<bool(std::size_t)>& on) {
            XSet r;
            bool whole = true;
            for (std::size_t i = 0; i <= n; ++i) whole = whole && in(i);
            if (whole) {
                std::vector<E> holes;
                for (std::size_t i = 0; i < n; ++i) if (!on(i)) holes.push_back(rel(NotEqual, X, all[i].value));
                if (holes.empty()) r.all = true; else r.set = logical(Op::And, holes);
                return r;
            }
            std::vector<E> parts;
            for (std::size_t i = 0; i <= n; ++i) {
                if (!in(i)) { if (i < n && on(i) && !in(i + 1)) parts.push_back(rel("=", X, all[i].value)); continue; }
                std::size_t j = i;
                while (j < n && on(j) && in(j + 1)) ++j;
                const bool a = i && on(i - 1), b = j < n && on(j);
                const E low = i ? rel(a ? LessEqual : "<", all[i - 1].value, X) : nullptr, high = j < n ? rel(b ? LessEqual : "<", X, all[j].value) : nullptr;
                parts.push_back(low && high ? logical(Op::And, {low, high}) : high ? high : rel(a ? GreaterEqual : ">", X, all[i - 1].value));
                i = j;
            }
            if (!parts.empty()) r.set = logical(Op::Or, parts);
            return r;
        };
        const auto within = [&](const std::vector<int>& s, int want) { return [&s, want](std::size_t i) { return s[i] == want; }; };
        // tra due tratti dello stesso segno il punto si riempie se f vi esiste ed e' continua: y'=0 isolata non conta
        const auto filled = [&](const std::vector<int>& s, int want) { return [&s, want, &exists](std::size_t i) { return exists[i] && s[i] == want && s[i + 1] == want; }; };
        out.domain = build([&](std::size_t i) { return s0[i] != 2; }, [&](std::size_t i) { return static_cast<bool>(exists[i]); });
        out.positive = build(within(s0, 1), [&](std::size_t i) { return value_[i] == 1; });
        out.negative = build(within(s0, -1), [&](std::size_t i) { return value_[i] == -1; });
        out.up = build(within(s1, 1), filled(s1, 1));
        out.down = build(within(s1, -1), filled(s1, -1));
        out.convex = build(within(s2, 1), filled(s2, 1));
        out.concave = build(within(s2, -1), filled(s2, -1));
        for (std::size_t i = 0; i < n; ++i) {
            if (!exists[i]) continue;
            if (value_[i] == 0) out.zeros.push_back(all[i].value);
            const int a = s1[i], b = s1[i + 1];
            const int kind = (a == 1 && b == -1) || (a == 1 && b == 2) || (a == 2 && b == -1) ? 1 : (a == -1 && b == 1) || (a == -1 && b == 2) || (a == 2 && b == 1) ? 2 : 0;
            const bool bend = s2[i] * s2[i + 1] == -1 && kind == 0;
            if (!kind && !bend) continue;
            if (!values) { out.marks.push_back({all[i].value, num(0), kind ? kind : 3}); continue; }
            const E y = m.simplest(substitute(g, x, all[i].value));
            if (!Machine::readable(y)) throw Refusal{"Studio con parametro: valore non trovato"};
            // il valore in quel punto, con i numeri
            env.set(x, all[i].at);
            const Value v = evaluate(g, env), w = evaluate(y, env);
            if (v.ok() && w.ok() && !near(v.real(), w.real())) throw Refusal{"Risultato non verificato"};
            out.marks.push_back({all[i].value, y, kind ? kind : 3});
        }
        return out;
    }
    // Dentro un caso Giac sa che k>0: √(k²) = k, e i limiti hanno il loro segno.
    struct Assumed {
        Machine& m;
        const std::string p;
        std::vector<E> saved;
        bool on;
        Assumed(Machine& machine, std::string name, const E& condition) : m(machine), p(std::move(name)), saved(m.conditions), on(condition != nullptr) { if (on) { m.conditions.push_back(condition); (void)m.ask(G::Assume, {condition}); } }
        ~Assumed() { m.conditions = saved; if (on) { try { (void)m.ask(G::Purge, {var(p)}); } catch (...) {} } }
    };
    void limits(Facts& out, const E& g) {
        const auto notes = m.notes;
        for (int s : {0, 1}) {
            try { out.limit[s] = m.limit(g, x, s ? constant("inf") : neg(constant("inf")), 0); }
            catch (const Message& w) { out.said[s] = w.text; }
            catch (const Refusal&) { out.said[s] = "?"; }
        }
        m.notes = notes;
    }

    // ---- due casi vicini dicono lo stesso?
    XSet with(const XSet& s, const E& value) const { XSet r = s; if (r.set) r.set = substituted(m, r.set, p, value); return r; }
    bool alike(const Facts& formula, const E& at, const Facts& there) const {
        const auto setAlike = [&](const XSet& a, const XSet& b) {
            const XSet s = with(a, at);
            if (s.set && !Machine::readable(s.set)) return false;
            return static_cast<bool>(s.set) == static_cast<bool>(b.set) && s.all == b.all && (!s.set || sameSet(m, s, b, x));
        };
        const auto number = [&](const E& e) { return constantValue(substitute(e, p, at), m.env); };
        if (formula.zeros.size() != there.zeros.size() || formula.marks.size() != there.marks.size()) return false;
        for (std::size_t i = 0; i < there.zeros.size(); ++i) { const auto a = number(formula.zeros[i]), b = constantValue(there.zeros[i], m.env); if (!a || !b || !near(*a, *b)) return false; }
        for (std::size_t i = 0; i < there.marks.size(); ++i) {
            const auto a = number(formula.marks[i].x), b = constantValue(there.marks[i].x, m.env), c = number(formula.marks[i].y), d = constantValue(there.marks[i].y, m.env);
            if (formula.marks[i].kind != there.marks[i].kind || !a || !b || !c || !d || !near(*a, *b) || !near(*c, *d)) return false;
        }
        for (int s : {0, 1}) {
            if (static_cast<bool>(formula.limit[s]) != static_cast<bool>(there.limit[s])) return false;
            if (there.limit[s] && !same(isInfinite(formula.limit[s]) ? formula.limit[s] : m.simplest(substitute(formula.limit[s], p, at)), there.limit[s])) return false;
        }
        for (const auto& w : {&Facts::domain, &Facts::positive, &Facts::negative, &Facts::up, &Facts::down, &Facts::convex, &Facts::concave}) if (!setAlike(formula.*w, there.*w)) return false;
        return true;
    }
    static std::string key(const Facts& s, bool values = true) {
        std::string k;
        for (const auto& w : {&Facts::domain, &Facts::positive, &Facts::negative, &Facts::up, &Facts::down, &Facts::convex, &Facts::concave}) k += ((s.*w).set ? text((s.*w).set) : (s.*w).all ? "*" : "-") + ";";
        for (const E& z : s.zeros) k += text(z) + ",";
        for (const auto& q : s.marks) k += std::to_string(q.kind) + text(q.x) + ":" + (values ? text(q.y) : "") + ",";
        for (int i : {0, 1}) k += (s.limit[i] ? text(s.limit[i]) : s.said[i]) + "|";
        return k;
    }

    Facts exactAt(const E& value) {                                    // p in un valore critico: una funzione di x sola
        const E g = m.simplest(substitute(f, p, value));
        Discussion one(m, g, x, "\x01");
        one.known = known;
        const E g1 = m.simplest(substitute(d1, p, value)), g2 = m.simplest(substitute(d2, p, value));
        // l'esistenza e' quella della funzione di partenza, prima di semplificare
        std::vector<Need> needs;
        m.needs(substitute(f, p, value), needs);
        one.collect(needs, g, g1, g2);
        if (one.known.f != known.f || one.known.d2 != known.d2) { one.known.f = one.known.f && known.f; one.known.d2 = one.known.d2 && known.d2; }
        Facts out = one.facts(g, g1, g2, one.places(one.formulas, m.env), m.env);
        limits(out, g);
        return out;
    }
    void collect(const std::vector<Need>& needs, const E& g, const E& g1, const E& g2) {
        for (const Need& n : needs) {
            if (!containsVar(n.u, x)) { if (containsVar(n.u, p)) P.add(n.u); continue; }
            roots(n.u, n.kind == Need::Kind::NonNegative ? EdgeClosed : EdgeOpen);
        }
        // denominatori delle derivate: x^(1/3) in 0
        std::vector<Need> more;
        m.needs(g1, more);
        m.needs(g2, more);
        for (const Need& n : more) if (containsVar(n.u, x)) roots(n.u, 0);
        roots(g1, Zero1);
        known.f = known.f && allowF;
        known.d2 = known.d2 && allow2;
        for (const auto& [e, what, ok] : {std::tuple{&g, ZeroF, &known.f}, std::tuple{&g2, Zero2, &known.d2}}) {
            if (!*ok) continue;
            const auto formulas_ = formulas;
            const auto grown_ = grown;
            const auto critical_ = P.critical;
            try { roots(*e, what); } catch (const Refusal&) { *ok = false; formulas = formulas_; grown = grown_; P.critical = critical_; }
        }
    }

    // Prima con tutti gli zeri; se una formula non li copre tutti (cubica con tre radici) senza quelli
    // di f, poi senza quelli di y".
    void run() {
        for (int turn = 0;; ++turn) {
            allowF = turn == 0 || turn == 2;
            allow2 = turn < 2;
            formulas.clear(); grown.clear(); P.critical.clear(); needF.clear();
            known = Known{};
            try { discuss(); return; } catch (const Refusal&) { m.details.clear(); if (turn == 3) throw; }
        }
    }
    bool allowF{true}, allow2{true};
    void discuss() {
        for (const char* n : {"sin", "cos", "tan", "abs", "sign", "floor", "ceil", "piecewise"}) if (contains(f, Op::Fn, n)) throw Refusal{std::string("Studio con parametro: non per funzioni con ") + n};
        d1 = m.derivative(f, x, 1);
        d2 = m.derivative(d1, x, 1);
        m.notes.clear();
        m.needs(f, needF);
        collect(needF, f, d1, d2);
        for (std::size_t i = 0; i < grown.size(); ++i)
            for (std::size_t j = 0; j < i; ++j) {
                if (same(grown[i], grown[j])) continue;
                const E r = m.ask(G::Resultant, {grown[i], grown[j], var(x)});
                if (r && Machine::readable(r) && !isNum(tidy(r), 0)) P.add(r);
            }
        // incontri tra formule che non vengono da polinomi (ln(k) e 0)
        for (std::size_t i = 0; i < formulas.size() && formulas.size() <= 8; ++i)
            for (std::size_t j = 0; j < i; ++j)
                if (contains(formulas[i].value, Op::Fn, "ln") || contains(formulas[j].value, Op::Fn, "ln")) { try { P.add(sub(formulas[i].value, formulas[j].value)); } catch (const Refusal&) {} }

        std::vector<ParamCase> cases;
        std::vector<Facts> answers;
        for (std::size_t i = 0; i < P.intervals(); ++i) {
            Job::checkpoint();
            const ParamCase c = P.interval(i);
            Env env = m.env;
            env.set(p, constantValue(P.sample(c, 0.5), m.env).value_or(0));
            const std::vector<Place> here = places(formulas, env);
            Facts now;
            {
                const Assumed assumed(m, p, P.condition(c));
                now = facts(f, d1, d2, here, env);
                limits(now, f);
            }
            // altri valori dello stesso caso: stesso ordine, stessi segni, nessuno zero in piu'
            for (double t : {0.07, 0.31, 0.77, 0.96}) {
                Env other = m.env;
                other.set(p, constantValue(P.sample(c, t), m.env).value_or(0));
                const std::vector<Place> there = places(formulas, other);
                bool same_ = there.size() == here.size();
                for (std::size_t k = 0; same_ && k < here.size(); ++k) same_ = same(there[k].value, here[k].value) && there[k].what == here[k].what;
                Facts again;
                if (same_) again = facts(f, d1, d2, there, other, false);
                again.limit[0] = now.limit[0]; again.limit[1] = now.limit[1]; again.said[0] = now.said[0]; again.said[1] = now.said[1];
                if (!same_ || key(again, false) != key(now, false)) throw Refusal{"Studio con parametro: i casi non si separano"};
                double size = 6;
                for (const Place& q : there) size = std::max(size, 2 * std::abs(q.at) + 2);
                for (const auto& [g, sure] : {std::pair{f, known.f}, std::pair{d1, true}, std::pair{d2, known.d2}}) {
                    if (!sure || !containsVar(g, x)) continue;
                    for (double r : findRoots(g, x, -size, size, other, 160)) if (std::none_of(there.begin(), there.end(), [&](const Place& q) { return std::abs(q.at - r) < 1e-4 * std::max(1.0, std::abs(r)); })) throw Refusal{"Studio con parametro: zeri senza una formula esatta"};
                }
            }
            if (i == 0) { cases.push_back(c); answers.push_back(now); continue; }
            const std::size_t k = i - 1;
            const E at = P.critical[k].value;
            const Facts there = exactAt(at);
            const bool left = alike(answers.back(), at, there), right = alike(now, at, there);
            if (left && right && key(answers.back()) == key(now)) { cases.back().hi = c.hi; cases.back().withHi = false; continue; }
            if (left) cases.back().withHi = true;
            if (!left && !right) { cases.push_back(P.at(k)); answers.push_back(there); }
            cases.push_back(c);
            answers.push_back(now);
            if (!left && right) cases.back().withLo = true;
        }

        // ---- le voci
        const auto lost = [&](const std::string& title) { m.details.push_back({Link::Missing, title, {}, {}, "non determinato: zeri senza una formula esatta"}); };
        const auto item = [&](const std::string& title, const E& e, const std::string& note = {}) { m.details.push_back({Link::Item, title, e ? text(e) : std::string(), {}, note}); };
        item("Funzione", rel("=", var("y"), f), "parametro " + p);
        item("Derivata prima", d1);
        item("Derivata seconda", d2);
        std::vector<std::size_t> order;
        Parameter::arrange(cases, P.critical, order);
        for (std::size_t i : order) {
            const ParamCase& c = cases[i];
            if (!P.allowed(c)) continue;
            const Facts& s = answers[i];
            const std::string when = P.title(c), tag = when.compare(0, 3, "Se ") ? "" : when.substr(3) + ": ";
            const auto set = [&](const char* title, const XSet& v, const char* all, const char* none) { item(tag + title, v.set, v.set ? "" : v.all ? all : none); };
            if (!tag.empty()) item(when, nullptr, "");
            set("Dominio", s.domain, "ogni x reale", "vuoto: la funzione non esiste");
            if (s.domain.none()) continue;
            if (s.domain.all) m.details.back().note = "ogni " + x + " reale";
            if (!known.f) lost(tag + "Zeri e segno");
            else if (s.zeros.empty() && s.positive.none() && s.negative.none()) item(tag + "Zeri", nullptr, "f=0 in tutto il dominio");
            else if (s.zeros.empty()) item(tag + "Zeri", nullptr, "nessuno");
            else { std::vector<E> v; for (const E& z : s.zeros) v.push_back(rel("=", var(x), z)); item(tag + "Zeri", logical(Op::Or, v)); }
            if (known.f) set("Segno: f>0", s.positive, "positiva in tutto il dominio", "mai positiva");
            for (int k : {0, 1}) if (s.limit[k]) item(tag + "Limite " + x + "\xE2\x86\x92" + (k ? "+" : "-") + "\xE2\x88\x9E", s.limit[k]);
            const auto growth = [&](const char* title, const XSet& v) {      // tutto il dominio, anche se ha dei buchi
                const bool everywhere = v.all || (v.set && s.domain.set && same(v.set, s.domain.set));
                item(tag + title, everywhere ? nullptr : v.set, everywhere ? s.domain.all ? "sempre" : "in ogni intervallo del dominio" : v.set ? "" : "mai");
            };
            if (s.up.none() && s.down.none()) { item(tag + "Crescente per", nullptr, "mai: \xC3\xA8 costante"); item(tag + "Decrescente per", nullptr, "mai"); item(tag + "Massimi e minimi", nullptr, "funzione costante"); continue; }
            growth("Crescente per", s.up);
            growth("Decrescente per", s.down);
            bool any = false;
            for (const auto& q : s.marks) if (q.kind != 3) { any = true; item(tag + (q.kind == 1 ? "Massimo" : "Minimo"), logical(Op::And, {rel("=", var(x), q.x), rel("=", var("y"), q.y)})); }
            if (!any) item(tag + "Massimi e minimi", nullptr, "nessuno");
            if (!known.d2) { lost(tag + "Concavit\xC3\xA0 e flessi"); continue; }
            growth("Concava verso l'alto per", s.convex);
            growth("Concava verso il basso per", s.concave);
            any = false;
            for (const auto& q : s.marks) if (q.kind == 3) { any = true; item(tag + "Flesso", logical(Op::And, {rel("=", var(x), q.x), rel("=", var("y"), q.y)})); }
            if (!any) item(tag + "Flessi", nullptr, "nessuno");
        }
        if (m.details.size() > MaxDetails) throw Refusal{"Studio con parametro: troppi casi"};
        item("Grafico", nullptr, "serve un valore di " + p);
    }
};
} // namespace

void Machine::studyWithParameter(const E& f, const std::string& x, const std::string& p) {
    const auto saved = notes;
    details.clear();
    try {
        Discussion d(*this, simplerInput(f), x, p);
        d.run();
    } catch (...) { details.clear(); notes = saved; throw; }
    notes = saved;
}

} // namespace fx::cas
