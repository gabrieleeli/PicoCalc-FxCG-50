// CAS, STEPS: equazioni, disequazioni e sistemi lineari (v1.34.0; vedi cas_steps.hpp).
//
// Una riga e' una relazione, o piu' relazioni unite da «o». Un passaggio ⇔ deve conservare le
// soluzioni, uno ⇒ puo' aggiungerne (e lo dice); alla fine le estranee si scartano sostituendo
// nell'equazione di partenza. Il controllo confronta la verita' di ogni riga con quella della
// riga prima, nelle soluzioni, nelle candidate scartate e in punti qualsiasi.
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

namespace fx::cas {
namespace {
bool anyFn(const E& e, const char* name) { return contains(e, Op::Fn, name); }
E light(const E& e) { TidyOptions o; o.sortTerms = false; return tidy(e, o); }
const char* flipped(const std::string& r) { return r == "<" ? ">" : r == ">" ? "<" : r == LessEqual ? GreaterEqual : r == GreaterEqual ? LessEqual : r.c_str(); }
E replaceSame(const E& e, const E& what, const E& with) {
    if (same(e, what)) return with;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaceSame(c, what, with));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
// Verita' di una riga in x (k intero qualsiasi: esiste un k); nessun valore se non e' definita.
std::optional<bool> truth(const E& line, const std::string& x, double at, const Env& base) {
    if (line->op == Op::Or) {
        bool lost = false;
        for (const E& a : line->args) { const auto t = truth(a, x, at, base); if (t && *t) return true; if (!t) lost = true; }
        return lost ? std::nullopt : std::optional<bool>(false);
    }
    std::vector<std::string> names;
    collectVars(line, names);
    Env e = base;
    e.set(x, at);
    std::string k;
    for (const auto& n : names) if (n != x && !base.find(n)) k = n;
    if (k.empty()) {
        const auto t = holds(line, e);
        if (t) return t;
        // un lato che non esiste: la riga non e' vera li'
        const std::function<bool(const E&)> broken = [&](const E& r) { if (r->op == Op::Rel) { for (const E& a : r->args) if (evaluate(a, e).state == Value::State::Undefined) return true; return false; } return std::any_of(r->args.begin(), r->args.end(), broken); };
        return broken(line) ? std::optional<bool>(false) : std::nullopt;
    }
    for (int i = -40; i <= 40; ++i) { e.set(k, i); if (holds(line, e).value_or(false)) return true; }
    return false;
}

struct Solver {
    Steps& s;
    Machine& m;
    const std::string x;
    std::vector<std::pair<std::string, E>> changes;     // t = φ(x)
    std::vector<E> pieces;                              // alternative unite da «o»
    bool extraneous{false};                             // e' passato un ⇒
    std::string letter{"k"};

    static bool solved(const E& p, const std::string& v) { return p->op == Op::Rel && (p->text == "=" || p->text == Approx) && p->args[0]->op == Op::Var && p->args[0]->text == v && !containsVar(p->args[1], v); }
    E line() const { return logical(Op::Or, pieces); }
    void show(Link l, const std::string& rule, const std::string& note = {}) { if (pieces.empty()) return; if (l == Link::Implies) extraneous = true; if (!s.out.empty() && l == Link::Equivalent && s.out.back().line && same(s.out.back().line, line())) return; s.put(l, rule, line(), note); }
    // la relazione i-esima diventa `with`
    void replace(std::size_t i, std::vector<E> with) {
        pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(i));
        for (const E& w : with) {
            if (std::any_of(pieces.begin(), pieces.end(), [&](const E& p) { return same(p, w); })) continue;
            pieces.insert(pieces.begin() + static_cast<std::ptrdiff_t>(std::min(i, pieces.size())), w);
            ++i;
        }
    }
    static E eq(const E& a, const E& b) { return rel("=", a, b); }
    std::vector<E> coefficients(const E& p, const std::string& v) const {
        const E c = m.ask(G::Coefficients, {p, var(v)});
        if (!c || c->op != Op::List || c->args.empty()) throw NoSteps{};
        std::vector<E> r;
        for (const E& a : c->args) r.push_back(m.simplest(a));
        return r;
    }
    std::string unknown(const E& p) const { for (auto it = changes.rbegin(); it != changes.rend(); ++it) if (containsVar(p, it->first)) return it->first; return x; }
    std::string freshLetter() const { for (const char* c : {"t", "u", "w"}) if (std::none_of(changes.begin(), changes.end(), [&](const auto& p) { return p.first == c; }) && !containsVar(line(), c) && x != c) return c; throw NoSteps{}; }

    // ---- polinomi in v
    void polynomial(std::size_t i, const E& L, const E& R, const std::string& v) {
        const E P = tidy(m.ask(G::Expand, {sub(L, R)}));
        if (!containsVar(P, v)) {
            const Sign z = m.sign(P);
            if (z == Sign::Unknown) throw NoSteps{};
            pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
        const auto c = coefficients(P, v);
        const std::size_t n = c.size() - 1;
        const E V = var(v);
        if (n == 1) {
            const E a = c[0], b = c[1];
            // piu' alternative di primo grado: insieme
            std::size_t linear_ = 0;
            std::vector<E> next;
            for (const E& p : pieces) {
                const E q = p->op == Op::Rel ? tidy(sub(p->args[0], p->args[1])) : nullptr;
                E a1, b1;
                if (q && !solved(p, v) && linearIn(m, q, v, a1, b1)) { next.push_back(eq(V, m.simplest(mul({neg(b1), inv(a1)})))); ++linear_; } else next.push_back(p);
            }
            if (linear_ > 1) { pieces = next; show(Link::Equivalent, "Si risolvono le equazioni di primo grado"); return; }
            const E right = tidy(neg(b));
            if (!same(L, isNum(a, 1) ? V : tidy(mul({a, V}))) || containsVar(R, v)) {
                replace(i, {eq(isNum(a, 1) ? V : tidy(mul({a, V})), right)});
                show(Link::Equivalent, "Termini con " + v + " a primo membro, gli altri a secondo");
            }
            if (!isNum(a, 1)) {
                std::vector<std::string> names;
                collectVars(a, names);
                replace(i, {eq(V, m.simplest(mul({right, inv(a)})))});
                show(Link::Equivalent, "Si divide per " + human(a), names.empty() ? "" : "serve " + human(a) + NotEqual + "0");
            }
            return;
        }
        const bool pure = n >= 2 && std::all_of(c.begin() + 1, c.end() - 1, [](const E& q) { return isNum(q, 0); });
        if (pure) {                                       // a xⁿ = c
            const E right = m.simplest(neg(mul({c[n], inv(c[0])})));
            const E Vn = power(V, num(static_cast<long long>(n)));
            if (isNum(right, 0)) { replace(i, {eq(V, num(0))}); show(Link::Equivalent, "Una potenza \xC3\xA8 zero solo se la base \xC3\xA8 zero"); return; }
            replace(i, {eq(Vn, right)});
            show(Link::Equivalent, "Equazione " + std::string(n == 2 ? "pura" : "binomia") + ": si isola la potenza");
            const Sign z = m.sign(right);
            if (z == Sign::Unknown || m.settings.complexNumbers) throw NoSteps{};
            if (n % 2 == 0 && z == Sign::Negative) { replace(i, {}); show(Link::Equivalent, "Una potenza pari non \xC3\xA8 mai negativa"); impossible = "una potenza pari non \xC3\xA8 mai negativa"; return; }
            const E root = m.simplest(n == 2 ? fn("sqrt", {right}) : fn("root", {num(static_cast<long long>(n)), right}));
            if (n % 2 == 0) replace(i, {eq(V, tidy(neg(root))), eq(V, root)}); else replace(i, {eq(V, root)});
            show(Link::Equivalent, n % 2 == 0 ? "Radice con i due segni" : "Radice con indice dispari: una sola");
            return;
        }
        if (n == 2) {
            const E a = c[0], b = c[1], d = c[2];
            if (isNum(d, 0)) {
                replace(i, {eq(mul({V, tidy(add({mul({a, V}), b}))}), num(0))});
                show(Link::Equivalent, "Equazione spuria: si raccoglie " + v);
                product(i, v);
                return;
            }
            if (!(same(tidy(L), P) && isNum(R, 0))) {
                // coefficienti interi e il primo positivo
                std::int64_t l = 1, p, q;
                bool fine = true;
                for (const E& w : c) { fine = fine && rational(w, p, q); if (fine) l = l / std::gcd(l, q) * q; fine = fine && l < 1000000; }
                const E factor_ = fine ? num(m.sign(a) == Sign::Negative ? -l : l) : num(1);
                replace(i, {eq(tidy(m.ask(G::Expand, {mul({factor_, P})})), num(0))});
                show(Link::Equivalent, "Si porta tutto a primo membro", isNum(factor_, 1) ? "" : "e si moltiplica per " + human(factor_));
                if (!isNum(factor_, 1)) return;          // si riparte con i coefficienti nuovi
            }
            const E raw = sub(power(b, num(2)), mul({num(4), a, d}));
            const E delta = m.simplest(raw);
            s.fact("Discriminante: \xCE\x94=b\xC2\xB2-4ac", eq(raw, delta), "a=" + human(a) + ", b=" + human(b) + ", c=" + human(d));
            std::vector<std::string> names;
            collectVars(delta, names);
            const Sign z = names.empty() ? m.sign(delta) : Sign::Positive;
            if (z == Sign::Unknown) throw NoSteps{};
            const E two = tidy(mul({num(2), a}));
            if (z == Sign::Zero) { replace(i, {eq(V, m.simplest(mul({neg(b), inv(two)})))}); show(Link::Equivalent, "\xCE\x94=0: una soluzione doppia, -b/(2a)"); return; }
            if (z == Sign::Negative && !m.settings.complexNumbers) { replace(i, {}); impossible = "\xCE\x94<0: nessuna soluzione reale"; show(Link::Equivalent, "\xCE\x94<0: questa equazione non ha soluzioni reali"); return; }
            const E root = fn("sqrt", {delta});
            const auto formula = [&](int sign_) { return mul({add({tidy(neg(b)), sign_ > 0 ? root : neg(root)}), inv(two)}); };
            const E one = m.simplest(formula(-1)), other = m.simplest(formula(1));
            const E rawLine = logical(Op::Or, {eq(V, formula(-1)), eq(V, formula(1))});
            if (pieces.size() == 1) s.put(Link::Equivalent, "Formula risolutiva: (-b\xC2\xB1\xE2\x88\x9A\xCE\x94)/(2a)", rawLine, names.empty() ? "" : "reali se \xCE\x94\xE2\x89\xA5" "0");
            const auto x1 = constantValue(one, m.env), x2 = constantValue(other, m.env);
            if (x1 && x2 && *x1 > *x2) replace(i, {eq(V, other), eq(V, one)}); else replace(i, {eq(V, one), eq(V, other)});
            show(Link::Equivalent, pieces.size() == 2 ? "Si calcola" : "Formula risolutiva: (-b\xC2\xB1\xE2\x88\x9A\xCE\x94)/(2a)");
            return;
        }
        // trinomia: a x²ᵏ + b xᵏ + c
        if (n % 2 == 0) {
            const std::size_t h = n / 2;
            bool trinomial = !isNum(c[h], 0) && !isNum(c[n], 0);
            for (std::size_t j = 1; j < n; ++j) if (j != h && !isNum(c[j], 0)) trinomial = false;
            if (trinomial) {
                if (!(same(tidy(L), P) && isNum(R, 0))) { replace(i, {eq(P, num(0))}); show(Link::Equivalent, "Si porta tutto a primo membro"); }
                const std::string t = freshLetter();
                const E phi = power(V, num(static_cast<long long>(h)));
                changes.emplace_back(t, phi);
                replace(i, {eq(tidy(add({mul({c[0], power(var(t), num(2))}), mul({c[h], var(t)}), c[n]})), num(0))});
                show(Link::Equivalent, "Sostituzione: " + t + "=" + human(phi), h == 2 ? "equazione biquadratica" : "equazione trinomia");
                return;
            }
        }
        // grado piu' alto: si scompone e si annulla il prodotto
        if (!(same(tidy(L), P) && isNum(R, 0))) { replace(i, {eq(P, num(0))}); show(Link::Equivalent, "Si porta tutto a primo membro"); }
        const E F = tidy(m.ask(G::Factor, {P}));
        std::int64_t fn_, fd_;
        std::size_t with = 0;
        for (const E& q : factorsOf(F)) with += rational(q, fn_, fd_) ? 0 : q->op == Op::Pow ? 2 : 1;
        if (!Machine::readable(F) || with < 2) {
            // non si scompone sui razionali: restano i numeri, e lo si dice
            for (const E& q : c) if (!constantValue(q, m.env)) throw NoSteps{};
            const auto notes = m.notes;
            const Roots r = m.solve(P, num(0), v);
            m.notes = notes;
            if (r.numeric || r.all || r.region) throw NoSteps{};
            std::vector<E> z;
            for (const Root& q : r.list) z.push_back(rel(q.approximate ? Approx : "=", V, q.value));
            replace(i, z);
            if (z.empty()) impossible = human(P) + " non ha radici reali (cercate tutte con i numeri)";
            show(Link::Equivalent, z.empty() ? "Il fattore che resta non ha radici reali (cercate con i numeri)" : "Non si scompone sui razionali: radici con il metodo numerico");
            return;
        }
        Steps sub_(m);
        sub_.factor(P, F);
        for (const Step& q : sub_.out) {
            if (q.link == Link::Fact) s.fact(q.rule, q.line, q.note);
            else if (q.link == Link::Equal) { replace(i, {eq(q.line, num(0))}); show(Link::Equivalent, q.rule, q.note); }
        }
        product(i, v);
    }
    // a·b·c = 0
    void product(std::size_t i, const std::string& v) {
        std::vector<E> f;
        for (const E& q : factorsOf(pieces[i]->args[0])) {
            std::int64_t n, d;
            const E b = q->op == Op::Pow && rational(q->args[1], n, d) && n > 0 ? q->args[0] : q;
            if (containsVar(b, v)) f.push_back(eq(b, num(0)));
        }
        if (f.empty()) throw NoSteps{};
        replace(i, f);
        show(Link::Equivalent, "Annullamento del prodotto: un fattore \xC3\xA8 zero");
    }
    std::string impossible;                               // perche' un'alternativa non ha soluzioni

    // ---- fratte
    bool fractional(std::size_t i, const E& L, const E& R, const std::string& v) {
        std::vector<E> bottoms;
        const std::function<void(const E&)> walk = [&](const E& e) {
            std::int64_t n, d;
            if (e->op == Op::Pow && rational(e->args[1], n, d) && n < 0 && containsVar(e->args[0], v)) { if (std::none_of(bottoms.begin(), bottoms.end(), [&](const E& b) { return same(b, e->args[0]); })) bottoms.push_back(e->args[0]); return; }
            if (e->op == Op::Fn) return;
            for (const E& a : e->args) walk(a);
        };
        walk(L); walk(R);
        if (bottoms.empty()) return false;
        E l = num(1);
        for (const E& b : bottoms) {
            if (!isPolynomial(b, v)) return false;
            l = tidy(m.ask(G::Lcm, {l, b}));
        }
        // condizioni: ogni denominatore diverso da zero
        for (const E& b : bottoms) {
            std::vector<E> holes;
            const Roots r = m.solve(b, num(0), v);
            if (r.numeric) throw NoSteps{};
            for (const Root& q : r.list) holes.push_back(rel(NotEqual, var(v), q.value));
            if (!holes.empty()) s.fact("Condizione di esistenza: denominatore diverso da zero", rel(NotEqual, b, num(0)), "", logical(Op::And, holes));
        }
        const E factored = tidy(m.ask(G::Factor, {l}));
        const E l2 = Machine::readable(factored) ? factored : l;
        const auto times = [&](const E& e) { return tidy(m.ask(G::Expand, {m.ask(G::Normal, {mul({e, l})})})); };
        replace(i, {eq(times(L), times(R))});
        show(Link::Implies, "Si moltiplica per il minimo denominatore comune " + human(l2), "vale solo dove i denominatori non sono zero: possono comparire soluzioni estranee, da confrontare con le condizioni");
        return true;
    }
    // ---- irrazionali
    bool irrational(std::size_t i, const E& L, const E& R, const std::string& v) {
        std::vector<E> roots, others;
        const E f = tidy(sub(L, R));
        for (const E& t : termsOf(f)) {
            bool here = false;
            for (const E& q : factorsOf(t)) here = here || ((isFn(q, "sqrt") || isFn(q, "root")) && containsVar(q, v));
            (here ? roots : others).push_back(t);
        }
        if (roots.empty()) return false;
        // si isola la prima radice: c·√A = B
        std::vector<E> c;
        E root;
        for (const E& q : factorsOf(roots[0])) if (!root && (isFn(q, "sqrt") || isFn(q, "root")) && containsVar(q, v)) root = q; else c.push_back(q);
        const E k = mul(c);
        if (containsVar(k, v)) throw NoSteps{};
        std::vector<E> right(roots.begin() + 1, roots.end());
        right.insert(right.end(), others.begin(), others.end());
        const E B = tidy(m.simplest(mul({num(-1), add(right), inv(k)})));
        const bool cube = isFn(root, "root");
        const E A = cube ? root->args[1] : root->args[0];
        std::int64_t n = 2, d = 1;
        if (cube && (!rational(root->args[0], n, d) || d != 1 || n < 2 || n > 5)) throw NoSteps{};
        if (!(same(L, root) && same(R, B))) { replace(i, {eq(root, B)}); show(Link::Equivalent, "Si isola la radice"); }
        if (n % 2 == 0) {
            if (!containsVar(B, v)) {
                const Sign z = m.sign(B);
                if (z == Sign::Negative) { replace(i, {}); impossible = "una radice quadrata non \xC3\xA8 mai negativa"; return true; }
                if (z == Sign::Unknown) throw NoSteps{};
                replace(i, {eq(A, tidy(m.simplest(power(B, num(n)))))});
                show(Link::Equivalent, n == 2 ? "Si elevano i due membri al quadrato" : "Si elevano i due membri alla " + std::to_string(n), "il secondo membro non \xC3\xA8 negativo: nessuna soluzione estranea");
                return true;
            }
            replace(i, {eq(A, tidy(m.ask(G::Expand, {power(B, num(n))})))});
            show(Link::Implies, "Si elevano i due membri al quadrato", "vale solo dove " + human(B) + GreaterEqual + "0: possono comparire soluzioni estranee");
            return true;
        }
        replace(i, {eq(A, tidy(m.ask(G::Expand, {power(B, num(n))})))});
        show(Link::Equivalent, n == 2 ? "Si elevano i due membri al quadrato" : "Si elevano i due membri alla " + std::to_string(n), "esponente dispari: nessuna soluzione estranea");
        return true;
    }
    // ---- valore assoluto
    bool absolute(std::size_t i, const E& L, const E& R, const std::string& v) {
        const E f = tidy(sub(L, R));
        std::vector<E> with, others;
        for (const E& t : termsOf(f)) { bool here = false; for (const E& q : factorsOf(t)) here = here || (isFn(q, "abs") && containsVar(q, v)); (here ? with : others).push_back(t); }
        if (with.empty() || with.size() > 2) return false;
        std::vector<E> c;
        E a;
        for (const E& q : factorsOf(with[0])) if (!a && isFn(q, "abs") && containsVar(q, v)) a = q; else c.push_back(q);
        if (containsVar(mul(c), v)) throw NoSteps{};
        std::vector<E> right(with.begin() + 1, with.end());
        right.insert(right.end(), others.begin(), others.end());
        const E B = tidy(m.simplest(mul({num(-1), add(right), inv(mul(c))})));
        const E A = a->args[0];
        if (!(same(L, a) && same(R, B))) { replace(i, {eq(a, B)}); show(Link::Equivalent, "Si isola il valore assoluto"); }
        if (isFn(B, "abs")) { replace(i, {eq(A, B->args[0]), eq(A, tidy(neg(B->args[0])))}); show(Link::Equivalent, "|A|=|B| vuol dire A=B oppure A=-B"); return true; }
        if (anyFn(B, "abs")) throw NoSteps{};
        if (!containsVar(B, v)) {
            const Sign z = m.sign(B);
            if (z == Sign::Unknown) throw NoSteps{};
            if (z == Sign::Negative) { replace(i, {}); impossible = "un valore assoluto non \xC3\xA8 mai negativo"; return true; }
            if (z == Sign::Zero) { replace(i, {eq(A, num(0))}); show(Link::Equivalent, "|A|=0 vuol dire A=0"); return true; }
            replace(i, {eq(A, tidy(neg(B))), eq(A, B)});
            show(Link::Equivalent, "|A|=k con k>0 vuol dire A=-k oppure A=k");
            return true;
        }
        replace(i, {eq(A, B), eq(A, tidy(m.ask(G::Expand, {neg(B)})))});
        show(Link::Implies, "|A|=B: A=B oppure A=-B", "vale solo dove " + human(B) + GreaterEqual + "0: possono comparire soluzioni estranee");
        return true;
    }
    // x² eˣ − 4 eˣ = eˣ(x²−4), x ln x: un prodotto uguale a zero
    bool gathered(std::size_t i, const E& L, const E& R, const std::string& v) {
        const E f = tidy(sub(L, R));
        const bool product_ = isNum(R, 0) && L->op == Op::Mul;
        E F = product_ ? L : m.attempt(G::Factor, {f});
        if (!F || !Machine::readable(F)) return false;
        F = tidy(F);
        std::vector<E> with;
        for (const E& q : factorsOf(F)) {
            std::int64_t n, d;
            if (!containsVar(q, v)) continue;
            if (q->op == Op::Pow && rational(q->args[1], n, d) && n < 0) return false;
            with.push_back(q);
        }
        // almeno due fattori, tutti piu' semplici di f, e uno senza funzioni
        if (with.size() < 2 || std::none_of(with.begin(), with.end(), [&](const E& q) { return isPolynomial(q, v); })) return false;
        if (!product_) { replace(i, {eq(F, num(0))}); show(Link::Equivalent, "Si porta a primo membro e si raccoglie"); }
        std::vector<E> next;
        bool dropped = false;
        for (const E& q : with) {
            if (q->op == Op::Pow && !containsVar(q->args[0], v) && constantValue(q->args[0], m.env).value_or(0) > 0) { dropped = true; continue; }   // aˣ non e' mai zero
            std::int64_t n, d;
            next.push_back(eq(q->op == Op::Pow && rational(q->args[1], n, d) && n > 0 ? q->args[0] : q, num(0)));
        }
        replace(i, next);
        std::vector<Need> need;
        m.needs(F, need);
        const bool limited = std::any_of(need.begin(), need.end(), [&](const Need& q) { return containsVar(q.u, v); });
        show(limited ? Link::Implies : Link::Equivalent, "Annullamento del prodotto: un fattore \xC3\xA8 zero", std::string(dropped ? "un esponenziale non \xC3\xA8 mai zero" : "") + (limited ? std::string(dropped ? "; " : "") + "vale solo nel campo di esistenza: possono comparire soluzioni estranee" : ""));
        return true;
    }
    // ---- esponenziali
    bool exponential(std::size_t i, const E& L, const E& R, const std::string& v) {
        std::vector<E> powers;
        const std::function<void(const E&)> walk = [&](const E& e) { if (e->op == Op::Pow && containsVar(e->args[1], v) && !containsVar(e->args[0], v)) { powers.push_back(e); return; } for (const E& a : e->args) walk(a); };
        walk(L); walk(R);
        if (powers.empty()) return false;
        const auto lonely = [&](const E& e) { return e->op == Op::Pow && containsVar(e->args[1], v) && !containsVar(e->args[0], v); };
        // stessa base: aᶠ = aᵍ
        if (lonely(L) && lonely(R) && same(L->args[0], R->args[0])) { replace(i, {eq(L->args[1], R->args[1])}); show(Link::Equivalent, "Stessa base: si uguagliano gli esponenti"); return true; }
        if ((lonely(L) && !containsVar(R, v)) || (lonely(R) && !containsVar(L, v))) {
            const E p = lonely(L) ? L : R, c = lonely(L) ? R : L;
            const Sign z = m.sign(c);
            if (z == Sign::Unknown) throw NoSteps{};
            if (z != Sign::Positive) { replace(i, {}); impossible = "un esponenziale \xC3\xA8 sempre positivo"; return true; }
            const E log_ = m.simplest(isConst(p->args[0], "e") ? fn("ln", {c}) : mul({fn("ln", {c}), inv(fn("ln", {p->args[0]}))}));
            std::int64_t n, d;
            replace(i, {eq(p->args[1], log_)});
            show(Link::Equivalent, rational(log_, n, d) && !isConst(p->args[0], "e") ? human(c) + "=" + human(p->args[0]) + "^" + (d == 1 && n >= 0 ? human(log_) : "(" + human(log_) + ")") + ": si uguagliano gli esponenti" : "Si passa ai logaritmi");
            return true;
        }
        // tutto in t = bˣ
        E base = powers[0]->args[0];
        double least = Inf_;
        for (const E& p : powers) { const auto b = constantValue(p->args[0], m.env); if (!b || *b <= 0 || *b == 1) throw NoSteps{}; if (*b > 1 && *b < least) { least = *b; base = p->args[0]; } }
        const std::string t = freshLetter();
        const auto put = [&](const E& e) {
            E r = e;
            for (const E& p : powers) {
                const E ratio = m.simplest(mul({fn("ln", {p->args[0]}), inv(fn("ln", {base}))}));
                std::int64_t n, d;
                if (!rational(ratio, n, d) || d != 1) throw NoSteps{};
                E a, b;
                if (!linearIn(m, tidy(mul({ratio, p->args[1]})), v, a, b)) throw NoSteps{};
                if (!rational(a, n, d) || d != 1) throw NoSteps{};
                r = replaceSame(r, p, light(mul({power(var(t), a), power(base, b)})));
            }
            return tidy(r);
        };
        const E l = put(L), r = put(R);
        if (containsVar(l, v) || containsVar(r, v)) throw NoSteps{};
        changes.emplace_back(t, power(base, var(v)));
        replace(i, {eq(l, r)});
        show(Link::Equivalent, "Sostituzione: " + t + "=" + human(changes.back().second), t + ">0 perch\xC3\xA9 \xC3\xA8 un esponenziale");
        return true;
    }
    static constexpr double Inf_ = std::numeric_limits<double>::infinity();
    // ---- logaritmiche
    bool logarithmic(std::size_t i, const E& L, const E& R, const std::string& v) {
        if (!anyFn(L, "ln") && !anyFn(R, "ln") && !anyFn(L, "log") && !anyFn(R, "log")) return false;
        const auto isLog = [&](const E& e) { return (isFn(e, "ln") || (isFn(e, "log") && e->args.size() == 1)) && containsVar(e, v); };
        std::vector<E> logs;
        const std::function<void(const E&)> walk = [&](const E& e) { if (isLog(e)) { if (std::none_of(logs.begin(), logs.end(), [&](const E& q) { return same(q, e); })) logs.push_back(e); return; } for (const E& a : e->args) walk(a); };
        walk(L); walk(R);
        if (logs.empty()) return false;
        if (!conditioned) {
            for (const E& q : logs) {
                const auto notes = m.notes;
                try { const E r = m.inequality(rel(">", q->args[0], num(0)), v); s.fact("Condizione di esistenza: argomento positivo", rel(">", q->args[0], num(0)), "", same(rel(">", q->args[0], num(0)), r) ? nullptr : r); if (!s.out.back().also) s.out.back().also = r; }
                catch (const Message&) {}
                m.notes = notes;
            }
            conditioned = true;
        }
        const auto exp_ = [&](const E& log_, const E& value) { return isFn(log_, "ln") ? power(constant("e"), value) : power(num(10), value); };
        if (logs.size() == 1) {
            const E q = logs[0];
            const E f = tidy(sub(L, R));
            const std::string t = freshLetter();
            const E g = tidy(replaceSame(f, tidy(q), var(t)));
            if (containsVar(g, v)) throw NoSteps{};
            E a, b;
            if (linearIn(m, g, t, a, b)) {
                const E c = m.simplest(neg(mul({b, inv(a)})));
                if (!(same(L, q) && same(R, c))) { replace(i, {eq(q, c)}); show(Link::Equivalent, "Si isola il logaritmo"); }
                replace(i, {eq(q->args[0], m.simplest(exp_(q, c)))});
                show(Link::Equivalent, isFn(q, "ln") ? "Definizione di logaritmo: ln A=c vuol dire A=e^c" : "Definizione di logaritmo: log A=c vuol dire A=10^c");
                return true;
            }
            changes.emplace_back(t, q);
            replace(i, {eq(g, num(0))});
            show(Link::Equivalent, "Sostituzione: " + t + "=" + human(q));
            return true;
        }
        // piu' logaritmi con coefficienti interi: ln A + ln B = ln(AB)
        std::vector<E> top, bottom, constants;
        const bool natural = isFn(logs[0], "ln");
        for (const E& t : termsOf(tidy(sub(L, R)))) {
            E q;
            std::vector<E> c;
            for (const E& w : factorsOf(t)) if (!q && (isFn(w, "ln") || isFn(w, "log"))) q = w; else c.push_back(w);
            std::int64_t n, d;
            if (!q) { if (containsVar(t, v)) throw NoSteps{}; constants.push_back(neg(t)); continue; }
            if (isFn(q, "ln") != natural || !rational(tidy(mul(c)), n, d) || d != 1) throw NoSteps{};
            (n > 0 ? top : bottom).push_back(n == 1 || n == -1 ? q->args[0] : power(q->args[0], num(n > 0 ? n : -n)));
        }
        const char* name = natural ? "ln" : "log";
        const E A = mul(top), B = mul(bottom);
        if (constants.empty()) {
            if (top.empty() || bottom.empty()) { replace(i, {eq(top.empty() ? B : A, num(1))}); show(Link::Implies, "Somma di logaritmi: logaritmo del prodotto, uguale a 0", "vale solo nel campo di esistenza: possono comparire soluzioni estranee"); return true; }
            replace(i, {eq(fn(name, {A}), fn(name, {B}))});
            show(Link::Implies, "Propriet\xC3\xA0 dei logaritmi: somma e differenza in un logaritmo solo", "vale solo nel campo di esistenza: possono comparire soluzioni estranee");
            replace(i, {eq(A, B)});
            show(Link::Implies, "Logaritmi uguali: argomenti uguali", "nel campo di esistenza");
            return true;
        }
        const E c = m.simplest(add(constants));
        const E whole = bottom.empty() ? A : mul({A, inv(B)});
        replace(i, {eq(fn(name, {whole}), c)});
        show(Link::Implies, "Propriet\xC3\xA0 dei logaritmi: un logaritmo solo", "vale solo nel campo di esistenza: possono comparire soluzioni estranee");
        replace(i, {eq(whole, m.simplest(natural ? power(constant("e"), c) : power(num(10), c)))});
        show(Link::Equivalent, "Definizione di logaritmo");
        return true;
    }
    bool conditioned{false};
    // ---- goniometriche
    E whole() const { return m.env.angle == AngleUnit::Radian ? mul({num(2), constant("pi")}) : num(m.env.angle == AngleUnit::Degree ? 360 : 400); }
    E half() const { return m.env.angle == AngleUnit::Radian ? constant("pi") : num(m.env.angle == AngleUnit::Degree ? 180 : 200); }
    E turns(bool full) const { return m.env.angle == AngleUnit::Radian ? (full ? mul({num(2), var(letter), constant("pi")}) : mul({var(letter), constant("pi")})) : mul({full ? whole() : half(), var(letter)}); }
    bool circular(std::size_t i, const E& L, const E& R, const std::string& v) {
        const E f = tidy(sub(L, R));
        if (!anyFn(f, "sin") && !anyFn(f, "cos") && !anyFn(f, "tan")) return false;
        const auto trig = [&](const E& e) { return (isFn(e, "sin") || isFn(e, "cos") || isFn(e, "tan")) && containsVar(e, v); };
        std::vector<E> waves;
        const std::function<void(const E&)> walk = [&](const E& e) { if (trig(e)) { if (std::none_of(waves.begin(), waves.end(), [&](const E& q) { return same(q, e); })) waves.push_back(e); return; } for (const E& a : e->args) walk(a); };
        walk(f);
        if (waves.empty()) return false;
        for (const char* c : {"k", "n", "h"}) if (!containsVar(f, c)) { letter = c; break; }
        if (trig(L) && !containsVar(R, v)) {              // elementare: sin u = c
            const E u = L->args[0];
            const std::string g = L->text;
            const auto c = constantValue(R, m.env);
            E a, b;
            if (!c || !linearIn(m, u, v, a, b)) throw NoSteps{};
            if (g != "tan" && std::abs(*c) > 1 + 1e-12) { replace(i, {}); impossible = g + " sta sempre tra -1 e 1"; show(Link::Equivalent, "Impossibile: " + g + " sta sempre tra -1 e 1"); return true; }
            const E w = m.simplest(fn("a" + g, {R}));
            std::vector<E> next;
            std::string how;
            if (g == "sin") {
                if (std::abs(std::abs(*c) - 1) < 1e-12) next = {add({w, turns(true)})};
                else if (*c == 0) next = {turns(false)};
                else next = {add({w, turns(true)}), add({m.simplest(sub(half(), w)), turns(true)})};
                how = "sin u=c: u=asin(c)+2k\xCF\x80 oppure u=\xCF\x80-asin(c)+2k\xCF\x80";
            } else if (g == "cos") {
                if (*c == 0) next = {add({w, turns(false)})};
                else if (std::abs(*c - 1) < 1e-12) next = {turns(true)};
                else if (std::abs(*c + 1) < 1e-12) next = {add({w, turns(true)})};
                else next = {add({m.simplest(neg(w)), turns(true)}), add({w, turns(true)})};
                how = "cos u=c: u=\xC2\xB1" "acos(c)+2k\xCF\x80";
            } else { next = {isNum(w, 0) ? turns(false) : add({w, turns(false)})}; how = "tan u=c: u=atan(c)+k\xCF\x80"; }
            std::vector<E> r;
            for (const E& q : next) r.push_back(eq(u, q));
            replace(i, r);
            show(Link::Equivalent, how, letter + " intero qualsiasi");
            if (u->op != Op::Var) {
                const std::size_t count = r.size();
                std::vector<E> z;
                for (const E& q : next) {
                    std::vector<E> terms;
                    for (const E& p : termsOf(q)) terms.push_back(light(mul({p, inv(a)})));
                    if (!isNum(b, 0)) terms.insert(terms.begin(), light(neg(mul({b, inv(a)}))));
                    std::vector<E> fixed, moving;
                    for (const E& p : terms) (containsVar(p, letter) ? moving : fixed).push_back(p);
                    std::vector<E> all;
                    const E start = fixed.empty() ? num(0) : m.simplest(add(fixed));
                    if (!isNum(start, 0)) all.push_back(start);
                    all.insert(all.end(), moving.begin(), moving.end());
                    z.push_back(eq(var(v), add(all)));
                }
                for (std::size_t q = 0; q < count; ++q) pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(i));
                pieces.insert(pieces.begin() + static_cast<std::ptrdiff_t>(i), z.begin(), z.end());
                show(Link::Equivalent, "Si ricava " + v);
            }
            return true;
        }
        if (waves.size() == 1) {                          // un polinomio in sin u
            const E q = waves[0];
            const std::string t = freshLetter();
            const E g = tidy(replaceSame(f, q, var(t)));
            if (containsVar(g, v)) throw NoSteps{};
            E a, b;
            if (linearIn(m, g, t, a, b)) { replace(i, {eq(q, m.simplest(neg(mul({b, inv(a)}))))}); show(Link::Equivalent, "Si isola " + human(q)); return true; }
            if (!isPolynomial(g, t)) throw NoSteps{};
            changes.emplace_back(t, q);
            replace(i, {eq(g, num(0))});
            show(Link::Equivalent, "Sostituzione: " + t + "=" + human(q));
            return true;
        }
        if (waves.size() == 2) {
            const E s_ = isFn(waves[0], "sin") ? waves[0] : waves[1], c_ = isFn(waves[0], "sin") ? waves[1] : waves[0];
            const auto wider = [&] {                          // sin 2x = 2 sin x cos x
                const E wide = m.ask(G::TrigExpand, {f}), flat = wide ? m.ask(G::Expand, {wide}) : nullptr;
                if (expanded || !flat || !Machine::readable(flat) || same(tidy(flat), f)) return false;
                expanded = true;
                replace(i, {eq(tidy(flat), num(0))});
                show(Link::Equivalent, "Formule di duplicazione e di addizione");
                return true;
            };
            if (!isFn(s_, "sin") || !isFn(c_, "cos")) { if (wider()) return true; throw NoSteps{}; }
            const E S = var("w_s"), C = var("w_c");
            const E p = tidy(replaceSame(replaceSame(f, s_, S), c_, C));
            if (containsVar(p, v)) throw NoSteps{};
            if (same(s_->args[0], c_->args[0])) {
                E a, b;
                // a sin u + b cos u = 0
                if (isPolynomial(p, "w_s") && isPolynomial(p, "w_c")) {
                    if (linearIn(m, p, "w_s", a, b) && !containsVar(a, "w_c")) {
                        E c, d;
                        if (linearIn(m, b, "w_c", c, d) && isNum(d, 0)) {
                            replace(i, {eq(fn("tan", s_->args), m.simplest(neg(mul({c, inv(a)}))))});
                            show(Link::Equivalent, "Omogenea: si divide per " + human(c_), "dove " + human(c_) + "=0 l'equazione non vale");
                            return true;
                        }
                    }
                    const auto degreeOf = [&](const char* w) { const E c = m.ask(G::Coefficients, {p, var(w)}); return c && c->op == Op::List ? c->args : std::vector<E>{}; };
                    for (const bool toSin : {true, false}) {         // cos² = 1−sin²
                        const auto k = degreeOf(toSin ? "w_c" : "w_s");
                        if (k.size() != 3 || !isNum(tidy(k[1]), 0)) continue;
                        const E g = tidy(m.ask(G::Expand, {add({mul({k[0], sub(num(1), power(toSin ? S : C, num(2)))}), k[2]})}));
                        if (containsVar(g, toSin ? "w_c" : "w_s")) continue;
                        replace(i, {eq(tidy(substitute(g, toSin ? "w_s" : "w_c", toSin ? s_ : c_)), num(0))});
                        show(Link::Equivalent, toSin ? "cos\xC2\xB2=1-sin\xC2\xB2" : "sin\xC2\xB2=1-cos\xC2\xB2");
                        return true;
                    }
                }
            }
            if (same(s_->args[0], c_->args[0])) {
                const E SC = mul({S, C}), u = s_->args[0];
                const E zero_ = tidy(substitute(substitute(p, "w_s", num(0)), "w_c", num(0)));
                const E a = m.simplest(sub(substitute(substitute(p, "w_s", num(1)), "w_c", num(1)), zero_));
                if (m.verified(p, add({mul({a, SC}), zero_})) && !isNum(zero_, 0)) {
                    replace(i, {eq(fn("sin", {tidy(mul({num(2), u}))}), m.simplest(neg(mul({num(2), zero_, inv(a)}))))});
                    show(Link::Equivalent, "sin(u)cos(u)=sin(2u)/2");
                    return true;
                }
                // a sin u + b cos u = c con a > 0: angolo aggiunto
                E a1, r1, b1, c1;
                if (m.env.angle == AngleUnit::Radian && isPolynomial(p, "w_s") && isPolynomial(p, "w_c") && linearIn(m, p, "w_s", a1, r1) && !containsVar(a1, "w_c") && linearIn(m, r1, "w_c", b1, c1)) {
                    E c0 = neg(c1);
                    if (m.sign(a1) == Sign::Negative) { a1 = tidy(neg(a1)); b1 = tidy(neg(b1)); c0 = neg(c0); }
                    const E A = m.simplest(fn("sqrt", {add({power(a1, num(2)), power(b1, num(2))})})), phi = m.simplest(fn("atan", {mul({b1, inv(a1)})}));
                    replace(i, {eq(fn("sin", {tidy(add({u, phi}))}), m.simplest(mul({c0, inv(A)})))});
                    show(Link::Equivalent, "Angolo aggiunto: a sin u+b cos u=R sin(u+\xCF\x86)", "R=\xE2\x88\x9A(a\xC2\xB2+b\xC2\xB2)=" + human(A) + ", \xCF\x86=atan(b/a)=" + human(phi));
                    return true;
                }
            }
            if (wider()) return true;
            const E F = m.ask(G::Factor, {p});
            if (F && Machine::readable(F) && factorsOf(tidy(F)).size() > 1) {
                const E g = substitute(substitute(tidy(F), "w_s", s_), "w_c", c_);
                replace(i, {eq(g, num(0))});
                show(Link::Equivalent, "Si scompone");
                product(i, v);
                return true;
            }
        }
        throw NoSteps{};
    }
    bool expanded{false};

    // t = φ: le soluzioni in t tornano equazioni in x
    bool back() {
        for (std::size_t c = changes.size(); c-- > 0;) {
            const auto& [t, phi] = changes[c];
            bool any = false, all = true;
            for (const E& p : pieces) if (containsVar(p, t)) { any = true; all = all && solved(p, t); }
            if (!any || !all) continue;
            std::vector<E> next;
            for (const E& p : pieces) next.push_back(containsVar(p, t) ? eq(phi, p->args[1]) : p);
            pieces = next;
            s.put(Link::Equivalent, "Si torna a " + x + ": " + t + "=" + human(phi), line());
            return true;
        }
        return false;
    }
    void run(const E& lhs, const E& rhs) {
        pieces = {eq(lhs, rhs)};
        s.start(line());
        for (int guard = 0; guard < 40; ++guard) {
            std::size_t i = 0;
            while (i < pieces.size() && (solved(pieces[i], x) || std::any_of(changes.begin(), changes.end(), [&](const auto& c) { return solved(pieces[i], c.first); }))) ++i;
            if (i == pieces.size()) { if (back()) continue; return; }
            const E L = pieces[i]->args[0], R = pieces[i]->args[1];
            const std::string v = unknown(pieces[i]);
            if (!containsVar(L, v) && containsVar(R, v) && !containsVar(L, x)) { replace(i, {eq(R, L)}); show(Link::Equivalent, "Si scambiano i membri"); continue; }
            if (isPolynomial(L, v) && isPolynomial(R, v)) { polynomial(i, L, R, v); continue; }
            if (irrationalFirst(L, R, v) && irrational(i, L, R, v)) continue;
            if (fractional(i, L, R, v)) continue;
            if (irrational(i, L, R, v)) continue;
            if (absolute(i, L, R, v)) continue;
            if (gathered(i, L, R, v)) continue;
            if (exponential(i, L, R, v)) continue;
            if (logarithmic(i, L, R, v)) continue;
            if (circular(i, L, R, v)) continue;
            throw NoSteps{};
        }
        throw NoSteps{};
    }
    static bool irrationalFirst(const E& L, const E& R, const std::string& v) { return (isFn(L, "sqrt") && containsVar(L, v)) || (isFn(R, "sqrt") && containsVar(R, v)); }
};
} // namespace

// Le righe una dopo l'altra: ⇔ stessa verita', ⇒ chi era vero resta vero; «Verifica» torna alla prima.
void Steps::checkEquations(const E& lhs, const E& rhs, const std::string& x, const E& result) {
    std::vector<E> lines;
    std::vector<Link> links;
    std::vector<bool> final_;
    for (const Step& q : out) if (q.link == Link::Start || q.link == Link::Equivalent || q.link == Link::Implies) { lines.push_back(q.line); links.push_back(q.link); final_.push_back(q.rule.find("Verifica") == 0); }
    if (result) { lines.push_back(result); links.push_back(Link::Equivalent); final_.push_back(true); }
    // parametri: valori generici
    std::vector<std::string> names;
    collectVars(sub(lhs, rhs), names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    const int rounds = names.empty() ? 1 : 4;
    int judged = 0;
    for (int r = 0; r < rounds; ++r) {
        Env env = m.env;
        if (!names.empty()) samplePoint(names, 2 * r, env);
        std::vector<double> points;
        const auto put = [&](double v) { if (std::isfinite(v) && std::none_of(points.begin(), points.end(), [&](double p) { return p == v; })) points.push_back(v); };
        // prima le soluzioni scritte, poi le radici trovate con i numeri che non sono gia' tra quelle
        for (const bool search : {false, true}) for (const E& l : lines) {
            const std::function<void(const E&)> values = [&](const E& e) {
                if (e->op != Op::Rel) { for (const E& a : e->args) values(a); return; }
                if (e->text == "=" && e->args[0]->op == Op::Var && e->args[0]->text == x) {
                    if (search) return;
                    std::vector<std::string> k;
                    collectVars(e->args[1], k);
                    k.erase(std::remove_if(k.begin(), k.end(), [&](const std::string& n) { return env.find(n); }), k.end());
                    for (int i = k.empty() ? 0 : -3; i <= (k.empty() ? 0 : 3); ++i) { Env at = env; if (!k.empty()) at.set(k[0], i); const Value v = evaluate(e->args[1], at); if (v.ok() && v.z.imag() == 0) put(v.real()); }
                    return;
                }
                if (!search && e->text == Approx && e->args[0]->op == Op::Var && e->args[0]->text == x) { if (const auto v = constantValue(e->args[1], env)) if (const auto z = refineRoot(sub(lhs, rhs), x, *v, env)) put(*z); return; }
                if (search && e->text == "=" && r == 0)
                    for (double z : findRoots(sub(e->args[0], e->args[1]), x, -11.3, 11.7, env, 150))
                        if (std::none_of(points.begin(), points.end(), [&](double p) { return std::abs(p - z) <= 1e-5 * std::max(1.0, std::abs(z)); })) put(z);
            };
            values(l);
        }
        for (int k = 0; k < 12; ++k) { Env at = env; samplePoint({x}, k, at); put(*at.find(x)); }
        for (double p : points) {
            Job::checkpoint();
            std::optional<bool> before = truth(lines[0], x, p, env);
            const std::optional<bool> first = before;
            for (std::size_t i = 1; i < lines.size(); ++i) {
                const auto now = truth(lines[i], x, p, env);
                if (before && now) {
                    ++judged;
                    if (links[i] == Link::Implies ? (*before && !*now) : final_[i] ? (first && *now != *first) : *before != *now) throw NoSteps{};
                }
                if (now) before = now;
            }
        }
    }
    if (judged < 8 && lines.size() > 1) throw NoSteps{};
}

void Steps::equation(const E& lhs, const E& rhs, const std::string& x, const E& result, const std::string& message) {
    if (m.settings.complexNumbers) throw NoSteps{};
    Solver v{*this, m, x, {}, {}, false, "k", {}, false, false};
    v.run(light(lhs), light(rhs));
    // t = φ(x) scritto in chiaro anche nelle righe in t: per il controllo si torna a x
    std::vector<E> shown;
    for (Step& q : out) { shown.push_back(q.line); if (q.line && q.link != Link::Fact) for (auto it = v.changes.rbegin(); it != v.changes.rend(); ++it) q.line = substitute(q.line, it->first, it->second); }
    std::vector<std::string> gone;
    if (result) for (const E& p : v.pieces) {
        std::vector<std::string> k;
        collectVars(p->args[1], k);
        const auto at = constantValue(p->args[1], m.env);
        if (!at) continue;
        const auto keep = truth(result, x, *at, m.env);
        if (keep && !*keep) gone.push_back(human(p));
    } else for (const E& p : v.pieces) gone.push_back(human(p));
    if (!result) {
        if (message.find("Nessuna soluzione") != 0) throw NoSteps{};
        const E truthless = rel("=", num(0), num(1));
        checkEquations(lhs, rhs, x, truthless);
        for (std::size_t i = 0; i < out.size(); ++i) out[i].line = shown[i];
        checkFacts();
        std::string why = v.impossible;
        if (!gone.empty()) { std::string list; for (const auto& g : gone) list += (list.empty() ? "" : ", ") + g; why = "da scartare: " + list + (gone.size() > 1 ? " non soddisfano" : " non soddisfa") + " l'equazione di partenza"; }
        out.push_back({Link::Equivalent, "Nessuna soluzione reale", nullptr, nullptr, why});
        return;
    }
    if (!gone.empty() && !v.extraneous) throw NoSteps{};
    checkEquations(lhs, rhs, x, result);
    for (std::size_t i = 0; i < out.size(); ++i) out[i].line = shown[i];
    checkFacts();
    if (v.extraneous) {
        std::string list;
        for (const auto& g : gone) list += (list.empty() ? "" : ", ") + g;
        out.push_back({Link::Equivalent, "Verifica nell'equazione di partenza", result, nullptr, gone.empty() ? "tutte le soluzioni trovate vanno bene" : "da scartare: " + list});
    } else if (!same(out.back().line, result)) equalOrLast(result);
}
void Steps::equalOrLast(const E& result) {
    // stesse soluzioni scritte in un altro ordine: l'ultima riga e' quella del CAS
    std::set<std::string> a, b;
    for (const E& e : out.back().line->op == Op::Or ? out.back().line->args : std::vector<E>{out.back().line}) a.insert(sortedKey(tidy(e)));
    for (const E& e : result->op == Op::Or ? result->args : std::vector<E>{result}) b.insert(sortedKey(tidy(e)));
    if (a == b && out.back().link == Link::Equivalent) out.back().line = result;
    else out.push_back({Link::Equivalent, "Soluzioni", result, nullptr, {}});
}

// ---------------------------------------------------------------- disequazioni
void Steps::checkInequalities(const E&, const std::string& x, const E& result) {
    std::vector<E> lines;
    for (const Step& q : out) if (q.line && (q.link == Link::Start || q.link == Link::Equivalent)) lines.push_back(q.line);
    if (result) lines.push_back(result);
    int judged = 0;
    std::vector<double> points;
    for (int k = 0; k < 70; ++k) { Env at = m.env; samplePoint({x}, k, at); points.push_back(*at.find(x)); }
    for (const E& l : lines) {                            // anche i confini scritti
        const std::function<void(const E&)> walk = [&](const E& e) { if (e->op == Op::Rel) { for (const E& a : e->args) if (const auto v = constantValue(a, m.env)) for (double d : {0.0, 1e-3, -1e-3}) points.push_back(*v + d); } else for (const E& a : e->args) walk(a); };
        walk(l);
    }
    for (double p : points) {
        std::optional<bool> before;
        for (const E& l : lines) {
            const auto now = truth(l, x, p, m.env);
            if (before && now) { ++judged; if (*before != *now) throw NoSteps{}; }
            if (now) before = now;
        }
    }
    if (judged < 40 && lines.size() > 1) throw NoSteps{};
}

void Steps::inequality(const E& relation, const std::string& x, const E& result, const std::string& message) {
    if (relation->op != Op::Rel || relation->text == NotEqual) throw NoSteps{};
    std::vector<std::string> names;
    collectVars(relation, names);
    if (names.size() != 1) throw NoSteps{};
    const E none = rel("<", num(1), num(0)), every = rel("<", num(0), num(1));
    const E goal = result ? result : message.find("Vera") == 0 ? every : none;
    const auto line = [&](const std::string& rule, const E& e, const std::string& note = {}) { if (out.empty() || !out.back().line || !same(out.back().line, e)) put(Link::Equivalent, rule, e, note); };
    const auto region_ = [&](const E& r) -> E { const auto notes = m.notes; E v; try { v = m.inequality(r, x); } catch (const Message& w) { v = w.text.find("Vera") == 0 ? every : none; } m.notes = notes; return v; };
    const auto finish = [&](const std::string& rule, const std::string& note = {}) {
        checkInequalities(relation, x, goal);
        checkFacts();
        if (result) { if (out.back().link != Link::Equivalent || !same(out.back().line, result)) out.push_back({Link::Equivalent, rule, result, nullptr, note}); }
        else out.push_back({Link::Equivalent, message, nullptr, nullptr, note});
    };
    E L = light(relation->args[0]), R = light(relation->args[1]);
    std::string op = relation->text;
    start(rel(op, L, R));

    // |A| < k, |A| > k
    for (int guard = 0; guard < 6; ++guard) {
        if (!containsVar(L, x) && containsVar(R, x)) { std::swap(L, R); op = flipped(op); line("Si scambiano i membri: il verso cambia", rel(op, L, R)); }
        const bool strict = op == "<" || op == ">", less = op == "<" || op == LessEqual;
        if (!containsVar(R, x)) {
            if (isFn(L, "abs") && isPolynomial(L->args[0], x)) {
                const Sign z = m.sign(R);
                if (z != Sign::Positive) break;
                const E A = L->args[0], minus_ = tidy(neg(R));
                if (less) line("|A|<k vuol dire -k<A<k", logical(Op::And, {rel(op, minus_, A), rel(op, A, R)}));
                else line("|A|>k vuol dire A<-k oppure A>k", logical(Op::Or, {rel(strict ? "<" : LessEqual, A, minus_), rel(op, A, R)}));
                finish("Si risolvono le due disequazioni" + std::string(less ? " e si prende la parte comune" : ""));
                return;
            }
            if (L->op == Op::Pow && containsVar(L->args[1], x) && !containsVar(L->args[0], x)) {
                const auto b = constantValue(L->args[0], m.env);
                const Sign z = m.sign(R);
                if (!b || *b <= 0 || *b == 1 || z == Sign::Unknown) throw NoSteps{};
                if (z != Sign::Positive) { finish("Un esponenziale \xC3\xA8 sempre positivo"); return; }
                const E c = m.simplest(isConst(L->args[0], "e") ? fn("ln", {R}) : mul({fn("ln", {R}), inv(fn("ln", {L->args[0]}))}));
                if (*b < 1) op = flipped(op);
                L = L->args[1]; R = c;
                line(*b > 1 ? "Base maggiore di 1: il verso resta" : "Base minore di 1: il verso cambia", rel(op, L, R));
                continue;
            }
            if (isFn(L, "ln") || (isFn(L, "log") && L->args.size() == 1)) {
                const E A = L->args[0], c = m.simplest(power(isFn(L, "ln") ? constant("e") : num(10), R));
                fact("Condizione di esistenza: argomento positivo", rel(">", A, num(0)), "", region_(rel(">", A, num(0))));
                if (less) line("Il logaritmo cresce: 0<A<e^c, con la condizione di esistenza", logical(Op::And, {rel("<", num(0), A), rel(op, A, c)}));
                else line("Il logaritmo cresce: il verso resta", rel(op, A, c), "la condizione di esistenza \xC3\xA8 gi\xC3\xA0 contenuta");
                finish("Si risolve");
                return;
            }
            if (isFn(L, "sin") || isFn(L, "cos") || isFn(L, "tan")) {
                const E at = region_(rel("=", L, R));
                (void)at;
                const auto notes = m.notes;
                try { const Roots r = m.solve(L, R, x); if (!r.list.empty()) { std::vector<E> v; for (const Root& q : r.list) v.push_back(rel("=", var(x), q.value)); fact("Dove vale l'uguaglianza", rel("=", L, R), "k intero qualsiasi"); out.back().link = Link::Fact; out.back().line = logical(Op::Or, v); points_ = rel("=", L, R); } } catch (const Refusal&) { throw NoSteps{}; }
                m.notes = notes;
                Step boundary = out.back();
                const bool has = boundary.link == Link::Fact;
                if (has) { checkCircle(boundary.line, points_, x); out.pop_back(); }
                checkInequalities(relation, x, goal);
                if (has) { boundary.also = nullptr; boundary.rule = "L'uguaglianza vale per"; out.push_back(boundary); }
                if (result) out.push_back({Link::Equivalent, "Sulla circonferenza goniometrica si prendono gli archi giusti", result, nullptr, "k intero qualsiasi"});
                else out.push_back({Link::Equivalent, message, nullptr, nullptr, {}});
                return;
            }
        }
        if (isFn(L, "abs") && isPolynomial(L->args[0], x) && isPolynomial(R, x)) {
            const E A = L->args[0], minus_ = tidy(neg(R));
            if (less) line("|A|<B vuol dire -B<A e A<B insieme", logical(Op::And, {rel(op, minus_, A), rel(op, A, R)}));
            else line("|A|>B vuol dire A<-B oppure A>B", logical(Op::Or, {rel(strict ? "<" : LessEqual, A, minus_), rel(op, A, R)}));
            finish("Si risolvono" + std::string(less ? " e si prende la parte comune" : " e si uniscono"));
            return;
        }
        // √A < B, √A > B
        if (isFn(L, "sqrt") && containsVar(L, x) && isPolynomial(L->args[0], x) && isPolynomial(R, x)) {
            const E A = L->args[0], B2 = tidy(m.ask(G::Expand, {power(R, num(2))}));
            if (less) line("\xE2\x88\x9A" "A<B: A\xE2\x89\xA5" "0, B" + std::string(strict ? ">" : GreaterEqual) + "0 e A<B\xC2\xB2 insieme", logical(Op::And, {rel(GreaterEqual, A, num(0)), rel(strict ? ">" : GreaterEqual, R, num(0)), rel(op, A, B2)}), "il quadrato conserva il verso solo tra numeri non negativi");
            else line("\xE2\x88\x9A" "A>B: B<0 con A\xE2\x89\xA5" "0, oppure B\xE2\x89\xA5" "0 con A>B\xC2\xB2", logical(Op::Or, {logical(Op::And, {rel("<", R, num(0)), rel(GreaterEqual, A, num(0))}), logical(Op::And, {rel(GreaterEqual, R, num(0)), rel(op, A, B2)})}), "il quadrato conserva il verso solo tra numeri non negativi");
            finish("Si risolvono e si mettono insieme");
            return;
        }
        break;
    }
    // polinomi e fratte: tutto a primo membro, scomposizione, studio dei segni
    const E f = tidy(sub(L, R));
    E top, bottom;
    const E joined = tidy(m.ask(G::Normal, {f}));
    if (!Machine::readable(joined)) throw NoSteps{};
    fraction(joined, top, bottom);
    if (!isPolynomial(top, x) || !isPolynomial(bottom, x)) throw NoSteps{};
    // il segno e il numero davanti non contano se positivi
    E a, b;
    if (!containsVar(bottom, x) && linearIn(m, joined, x, a, b)) {
        const E right = m.simplest(neg(b));
        line("Termini con " + x + " a primo membro, gli altri a secondo", rel(op, isNum(a, 1) ? var(x) : tidy(mul({a, var(x)})), right));
        if (!isNum(a, 1)) {
            const bool negative = m.sign(a) == Sign::Negative;
            line(negative ? "Si divide per " + human(a) + ", negativo: il verso cambia" : "Si divide per " + human(a) + ", positivo: il verso resta", rel(negative ? flipped(op) : op.c_str(), var(x), m.simplest(mul({right, inv(a)}))));
        }
        finish("Soluzioni");
        return;
    }
    E whole = containsVar(bottom, x) ? joined : tidy(m.ask(G::Expand, {f}));
    if (!(isNum(R, 0) && !contains(L, Op::Add, nullptr)) && !(isNum(R, 0) && same(tidy(L), whole)) && !(isNum(R, 0) && L->op == Op::Mul)) line(containsVar(bottom, x) ? "Tutto a primo membro, con un solo denominatore" : "Si porta tutto a primo membro", rel(op, whole, num(0)));
    const E F = tidy(m.ask(G::Factor, {f}));
    if (!Machine::readable(F)) throw NoSteps{};
    E ft, fb;
    fraction(F, ft, fb);
    if (factorsOf(ft).size() + factorsOf(fb).size() > 2 || ft->op == Op::Pow) line("Si scompone", rel(op, F, num(0)));
    int signs = 0;
    std::vector<E> parts = factorsOf(ft);
    const std::size_t above = parts.size();
    if (containsVar(fb, x)) for (const E& q : factorsOf(fb)) parts.push_back(q);
    for (std::size_t at = 0; at < parts.size(); ++at) {
        const E& q = parts[at];
        const bool below = at >= above;
        std::int64_t n = 1, d = 1;
        const E base = q->op == Op::Pow ? q->args[0] : q;
        if (q->op == Op::Pow && (!rational(q->args[1], n, d) || d != 1)) throw NoSteps{};
        if (!containsVar(base, x)) { if (m.sign(q) == Sign::Negative) fact("Il fattore " + human(q) + " \xC3\xA8 negativo: cambia tutti i segni", rel("=", q, q)); continue; }
        const std::string who = below ? "Segno del denominatore" : containsVar(fb, x) ? "Segno del numeratore" : "Segno del fattore";
        if (n % 2 == 0) { fact(who + ": una potenza pari non \xC3\xA8 mai negativa", rel(GreaterEqual, q, num(0)), "", rel(GreaterEqual, power(var(x), num(2)), num(0))); ++signs; continue; }
        const E c = m.ask(G::Coefficients, {base, var(x)});
        if (c && c->op == Op::List && c->args.size() == 3) {
            const E A = m.simplest(c->args[0]), B = m.simplest(c->args[1]), C = m.simplest(c->args[2]);
            const E raw = sub(power(B, num(2)), mul({num(4), A, C})), delta = m.simplest(raw);
            fact("Discriminante di " + human(base), rel("=", raw, delta), m.sign(delta) == Sign::Negative ? std::string("\xCE\x94<0: ha sempre il segno di a, qui ") + (m.sign(A) == Sign::Positive ? "positivo" : "negativo") : "\xCE\x94>0: il segno di a sta all'esterno delle radici");
            if (m.sign(delta) == Sign::Negative) { ++signs; continue; }
        }
        const E where = region_(rel(">", base, num(0)));
        if (where == every || where == none) { ++signs; continue; }
        fact(who, rel(">", base, num(0)), "", where);
        ++signs;
    }
    finish(signs > 1 ? "Tabella dei segni: si prendono gli intervalli con il segno richiesto" : "Si prendono gli intervalli con il segno richiesto", containsVar(fb, x) ? "il denominatore non si annulla mai: i suoi zeri restano esclusi" : "");
}
// Le soluzioni di un'uguaglianza goniometrica, con k qualsiasi: tutte e sole.
void Steps::checkCircle(const E& solutions, const E& equality, const std::string& x) {
    checkInequalities(equality, x, nullptr);
    for (int k = -2; k <= 2; ++k) {
        const std::function<void(const E&)> walk = [&](const E& e) {
            if (e->op != Op::Rel) { for (const E& a : e->args) walk(a); return; }
            Env env = m.env;
            std::vector<std::string> names;
            collectVars(e->args[1], names);
            for (const auto& n : names) env.set(n, k);
            const Value v = evaluate(e->args[1], env);
            if (!v.ok()) throw NoSteps{};
            env.set(x, v.real());
            if (!holds(equality, env).value_or(false)) throw NoSteps{};
        };
        walk(solutions);
    }
}

} // namespace fx::cas
