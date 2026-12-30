// CAS, STEPS: integrali (v1.34.0; vedi cas_steps.hpp). Una regola per riga; ogni riga, derivata,
// deve ridare la funzione (Steps::checkPrimitives), quindi una regola sbagliata non passa.
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
bool anyFn(const E& e, const char* name) { return contains(e, Op::Fn, name); }
E light(const E& e) { TidyOptions o; o.sortTerms = false; return tidy(e, o); }
E replaceSame(const E& e, const E& what, const E& with, int* count = nullptr) {
    if (same(e, what)) { if (count) ++*count; return with; }
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaceSame(c, what, with, count));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
E firstInt(const E& e) {
    if (isFn(e, "int")) return e;
    for (const E& a : e->args) if (const E r = firstInt(a)) return r;
    return nullptr;
}
E I(const E& u, const std::string& v) { return fn("int", {u, var(v)}); }
E lnAbs(const E& u) { return fn("ln", {fn("abs", {u})}); }

struct Integrator {
    Steps& s;
    Machine& m;
    std::vector<std::pair<std::string, E>> changes;             // t = φ(x), nell'ordine
    std::vector<std::string> reported;

    struct Out { std::string rule; E value; std::string note; };

    std::string letter(const E& avoid) const {
        for (const char* c : {"t", "u", "w", "z", "s", "r"}) if (!containsVar(avoid, c) && std::none_of(changes.begin(), changes.end(), [&](const auto& p) { return p.first == c; })) return c;
        throw NoSteps{};
    }
    // Integrali immediati nella variabile v
    E table(const E& u, const std::string& v, std::string& name) const {
        const E x = var(v), one = num(1);
        std::int64_t n, d;
        if (!containsVar(u, v)) { name = "Integrale di una costante"; return mul({u, x}); }
        if (u->op == Op::Var) { name = "Potenza: \xE2\x88\xABx\xE2\x81\xBF dx=x\xE2\x81\xBF\xE2\x81\xBA\xC2\xB9/(n+1)"; return mul({power(x, num(2)), inv(num(2))}); }
        if (u->op == Op::Pow && u->args[0]->op == Op::Var && !containsVar(u->args[1], v)) {
            if (isNum(u->args[1], -1)) { name = "\xE2\x88\xAB" "1/x dx=ln|x|"; return lnAbs(x); }
            name = "Potenza: \xE2\x88\xABx\xE2\x81\xBF dx=x\xE2\x81\xBF\xE2\x81\xBA\xC2\xB9/(n+1)";
            const E k = tidy(add({u->args[1], one}));
            return mul({power(x, k), inv(k)});
        }
        if (isFn(u, "sqrt") && same(u->args[0], x)) { name = "\xE2\x88\x9Ax=x^(1/2): integrale di una potenza"; return mul({num(2), inv(num(3)), x, fn("sqrt", {x})}); }
        if (u->op == Op::Pow && isFn(u->args[0], "sqrt") && same(u->args[0]->args[0], x) && isNum(u->args[1], -1)) { name = "1/\xE2\x88\x9Ax=x^(-1/2): integrale di una potenza"; return mul({num(2), fn("sqrt", {x})}); }
        if (u->op == Op::Pow && same(u->args[1], x) && !containsVar(u->args[0], v)) {
            if (isConst(u->args[0], "e")) { name = "\xE2\x88\xAB" "e^x dx=e^x"; return u; }
            name = "\xE2\x88\xAB" "a^x dx=a^x/ln(a)";
            return mul({u, inv(fn("ln", {u->args[0]}))});
        }
        const auto of = [&](const char* f) { return u->op == Op::Fn && u->text == f && same(u->args[0], x); };
        if (of("sin")) { name = "\xE2\x88\xABsin(x) dx=-cos(x)"; return neg(fn("cos", {x})); }
        if (of("cos")) { name = "\xE2\x88\xAB" "cos(x) dx=sin(x)"; return fn("sin", {x}); }
        if (of("sinh")) { name = "\xE2\x88\xABsinh(x) dx=cosh(x)"; return fn("cosh", {x}); }
        if (of("cosh")) { name = "\xE2\x88\xAB" "cosh(x) dx=sinh(x)"; return fn("sinh", {x}); }
        if (u->op == Op::Pow && isNum(u->args[1], -2) && u->args[0]->op == Op::Fn && same(u->args[0]->args[0], x)) {
            if (u->args[0]->text == "cos") { name = "\xE2\x88\xAB" "1/cos\xC2\xB2(x) dx=tan(x)"; return fn("tan", {x}); }
            if (u->args[0]->text == "sin") { name = "\xE2\x88\xAB" "1/sin\xC2\xB2(x) dx=-cos(x)/sin(x)"; return neg(mul({fn("cos", {x}), inv(fn("sin", {x}))})); }
        }
        // 1/(x²+k²), 1/√(k²−x²)
        if (u->op == Op::Pow && isNum(u->args[1], -1)) {
            const bool root = isFn(u->args[0], "sqrt");
            const E q = root ? u->args[0]->args[0] : u->args[0];
            if (isPolynomial(q, v)) {
                const E c0 = tidy(substitute(q, v, num(0))), quad = m.simplest(sub(q, c0));
                if (!containsVar(c0, v) && m.sign(c0) == Sign::Positive) {
                    const E k = m.simplest(fn("sqrt", {c0}));
                    if (!root && same(quad, power(x, num(2)))) { name = "\xE2\x88\xAB" "1/(x\xC2\xB2+k\xC2\xB2) dx=atan(x/k)/k"; return mul({fn("atan", {mul({x, inv(k)})}), inv(k)}); }
                    if (root && m.zero(add({quad, power(x, num(2))}))) { name = "\xE2\x88\xAB" "1/\xE2\x88\x9A(k\xC2\xB2-x\xC2\xB2) dx=asin(x/k)"; return fn("asin", {mul({x, inv(k)})}); }
                }
            }
        }
        (void)n; (void)d;
        return nullptr;
    }

    Out changed(const E& u, const std::string& v, const E& phi, const E& inside, const std::string& rule) {
        const std::string t = letter(u);
        const E w = replaceSame(inside, phi, var(t));
        if (containsVar(w, v)) throw NoSteps{};
        changes.emplace_back(t, phi);
        const E d = m.simplest(m.ask(G::Diff, {phi, var(v)}));
        return {rule, I(light(w), t), "con " + t + "=" + human(phi) + ", d" + t + (isNum(d, 1) ? "=d" : "=" + human(d) + " d") + v};
    }
    // u = c·h(φ)·φ′ per una φ che si vede nella funzione
    bool substitution(const E& u, const std::string& v, Out& o) {
        std::vector<E> list;
        const auto offer = [&](const E& g) { if (g->op != Op::Var && containsVar(g, v) && std::none_of(list.begin(), list.end(), [&](const E& q) { return same(q, g); })) list.push_back(g); };
        const std::function<void(const E&)> walk = [&](const E& e) {
            if (e->op == Op::Fn && e->args.size() == 1) { offer(e->args[0]); offer(e); }
            if (e->op == Op::Pow) { offer(e->args[0]); offer(e->args[1]); if (isConst(e->args[0], "e")) offer(e); }
            for (const E& a : e->args) walk(a);
        };
        walk(u);
        for (const E& g : list) {
            if (g->op == Op::Num || !Machine::readable(g)) continue;
            const E d = m.ask(G::Diff, {g, var(v)});
            if (!d || isNum(tidy(d), 0)) continue;
            const E quotient = mul({u, inv(d)});
            const std::string t = letter(u);
            for (const E& w : {light(quotient), m.simplest(quotient), m.attempt(G::Normal, {quotient})}) {
                if (!w || !Machine::readable(w)) continue;
                int used = 0;
                E r = replaceSame(tidy(w), tidy(g), var(t), &used);
                if (containsVar(r, v)) {
                    // x² con t = x²+1: si prova a scrivere x² = t−1
                    E a, b;
                    if (g->op == Op::Add && isPolynomial(g, v)) {
                        for (int k = 1; k <= 3 && containsVar(r, v); ++k) {
                            const E xk = k == 1 ? var(v) : power(var(v), num(k)), rest = m.simplest(sub(g, xk));
                            std::int64_t p, q;
                            if (rational(rest, p, q)) r = replaceSame(r, xk, sub(var(t), rest));
                        }
                    }
                }
                if (containsVar(r, v) || (!containsVar(r, t) && g->op != Op::Var && !isPolynomial(u, v) && used == 0 && !containsVar(r, t) && false)) continue;
                // deve essere piu' semplice
                if (weight(light(r)) > weight(u) + 1) continue;
                CheckOptions c;
                if (!equalValues(u, mul({substitute(r, t, g), d}), m.env, c).ok) continue;
                E a, b;
                const bool lin = linearIn(m, g, v, a, b);
                changes.emplace_back(t, g);
                const E dg = m.simplest(d);
                o = {lin ? "Sostituzione lineare" : "Sostituzione: compare la derivata di " + human(g), I(light(r), t), "con " + t + "=" + human(g) + ", d" + t + (isNum(dg, 1) ? "=d" : "=" + human(dg) + " d") + v};
                return true;
            }
        }
        return false;
    }
    // t = √x (x = t², dx = 2t dt) e t = eˣ (dx = dt/t)
    bool inverse(const E& u, const std::string& v, Out& o) {
        for (const bool root : {true, false}) {
            const E phi = root ? fn("sqrt", {var(v)}) : power(constant("e"), var(v));
            if (!contains(u, Op::Fn, "sqrt") && root) continue;
            if (!contains(u, Op::Const, "e") && !root) continue;
            const std::string t = letter(u);
            const E T = var(t);
            E w;
            if (root) w = mul({substitute(replaceSame(u, phi, T), v, power(T, num(2))), num(2), T});
            else {
                const std::function<E(const E&)> put = [&](const E& e) -> E {
                    E a, b;
                    std::int64_t n, d;
                    if (e->op == Op::Pow && isConst(e->args[0], "e") && linearIn(m, e->args[1], v, a, b) && rational(a, n, d) && d == 1) return mul({power(T, a), power(constant("e"), b)});
                    if (e->args.empty()) return e;
                    std::vector<E> c;
                    for (const E& q : e->args) c.push_back(put(q));
                    return std::make_shared<Expr>(e->op, e->text, std::move(c));
                };
                w = mul({put(u), inv(T)});
            }
            if (containsVar(w, v)) continue;
            const E s_ = m.ask(G::Normal, {w});
            if (!s_ || !Machine::readable(s_) || contains(s_, Op::Fn) ) continue;
            changes.emplace_back(t, phi);
            o = {"Sostituzione: " + t + "=" + human(phi), I(tidy(s_), t), root ? v + "=" + t + "\xC2\xB2, d" + v + "=2" + t + " d" + t : "d" + v + "=d" + t + "/" + t};
            return true;
        }
        return false;
    }
    E derive(const E& f, const std::string& v) const { const E d = m.ask(G::Diff, {f, var(v)}); if (!d || !Machine::readable(d)) throw NoSteps{}; return m.simplest(d); }

    bool parts(const E& u, const std::string& v, Out& o) const {
        std::vector<E> f, g;
        for (const E& q : factorsOf(u)) {
            const E& b = q->op == Op::Pow ? q->args[0] : q;
            (b->op == Op::Fn && (b->text == "ln" || b->text == "atan" || b->text == "asin" || b->text == "acos") && !(q->op == Op::Pow && q->args[1]->op == Op::Num && q->args[1]->text[0] == '-') ? f : g).push_back(q);
        }
        E F, G_;                                                 // f e la primitiva di g′
        E dG;
        if (!f.empty()) {
            F = mul(f);
            dG = mul(g);
            E top, bottom;
            fraction(dG, top, bottom);
            const bool root = isFn(bottom, "sqrt") && same(bottom->args[0], var(v)) && !containsVar(top, v);    // ln(x)/√x
            if (!root && (!isPolynomial(top, v) || !(isPolynomial(bottom, v) && factorsOf(bottom).size() <= 2))) return false;
        } else {
            std::vector<E> poly, other;
            for (const E& q : factorsOf(u)) (isPolynomial(q, v) ? poly : other).push_back(q);
            if (poly.empty() || other.size() != 1) return false;
            const E& q = other[0];
            E a, b;
            const bool good = (q->op == Op::Pow && !containsVar(q->args[0], v) && linearIn(m, q->args[1], v, a, b)) || (q->op == Op::Fn && (q->text == "sin" || q->text == "cos" || q->text == "sinh" || q->text == "cosh") && linearIn(m, q->args[0], v, a, b));
            if (!good) return false;
            F = mul(poly);
            dG = q;
        }
        const auto notes = m.notes;
        G_ = m.primitive(dG, v);
        m.notes = notes;
        const E dF = derive(F, v), next = light(mul({dF, G_}));
        o.rule = "Per parti: \xE2\x88\xAB" "f g\xE2\x80\xB2=f g-\xE2\x88\xAB" "f\xE2\x80\xB2g";
        o.note = "con f=" + human(F) + ", g\xE2\x80\xB2=" + human(dG) + ", f\xE2\x80\xB2=" + human(dF) + ", g=" + human(G_);
        // la costante fuori subito: -∫(-2x) = 2∫x
        std::vector<E> c, rest;
        for (const E& q : factorsOf(tidy(m.simplest(next)))) (containsVar(q, v) ? rest : c).push_back(q);
        const E inside = rest.empty() ? num(1) : mul(rest);
        c.push_back(num(-1));
        const E k = tidy(mul(c));
        o.value = add({light(mul({F, G_})), isNum(k, 1) ? I(inside, v) : mul({k, I(inside, v)})});
        return true;
    }
    // e^(ax) sin(bx): due volte per parti, poi l'integrale di partenza passa a primo membro
    bool cyclic(const E& line, const E& node, const E& u, const std::string& v) {
        E ex, wave;
        for (const E& q : factorsOf(u)) {
            if (!containsVar(q, v)) return false;
            if (q->op == Op::Pow && isConst(q->args[0], "e") && !ex) ex = q;
            else if ((isFn(q, "sin") || isFn(q, "cos")) && !wave) wave = q;
            else return false;
        }
        E a, b, c, d;
        if (!ex || !wave || !linearIn(m, ex->args[1], v, a, b) || !linearIn(m, wave->args[0], v, c, d) || m.env.angle != AngleUnit::Radian) return false;
        const bool isSin = wave->text == "sin";
        const E sin_ = fn("sin", wave->args), cos_ = fn("cos", wave->args);
        const E G1 = light(mul({ex, inv(a)}));
        // ∫e·S = e S/a − (±b/a)∫e·C
        const E first = add({light(mul({wave, G1})), mul({light(mul({num(isSin ? -1 : 1), c, inv(a)})), I(mul({ex, isSin ? cos_ : sin_}), v)})});
        const E k = light(mul({num(isSin ? -1 : 1), c, inv(a)}));
        const E second = add({light(mul({wave, G1})), light(mul({k, isSin ? cos_ : sin_, G1})), mul({m.simplest(neg(mul({c, c, inv(mul({a, a}))}))), I(mul({ex, wave}), v)})});
        const E total = m.simplest(add({num(1), mul({c, c, inv(mul({a, a}))})}));
        const auto at = [&](const E& q) { return replaceSame(line, node, q); };
        s.equal("Per parti, con g\xE2\x80\xB2=" + human(ex), at(first), "f=" + human(wave));
        s.equal("Ancora per parti, con lo stesso g\xE2\x80\xB2", at(second), "ricompare l'integrale di partenza");
        const E solved = mul({inv(total), add({light(mul({wave, G1})), light(mul({k, isSin ? cos_ : sin_, G1}))})});
        s.equal("L'integrale di partenza passa a primo membro", at(solved), "si divide per " + human(total));
        return true;
    }
    bool rationalRules(const E& u, const std::string& v, Out& o) {
        E top, bottom;
        const E t = tidy(u);
        fraction(t, top, bottom);
        if (!containsVar(bottom, v) || !isPolynomial(top, v) || !isPolynomial(bottom, v)) return false;
        const auto coefficients = [&](const E& p) { const E c = m.ask(G::Coefficients, {p, var(v)}); if (!c || c->op != Op::List) throw NoSteps{}; return c->args; };
        const auto n = coefficients(top), d = coefficients(bottom);
        const std::size_t dn = containsVar(top, v) ? n.size() - 1 : 0, dd = d.size() - 1;
        if (dn >= dd) {
            const E q = m.ask(G::Quo, {top, bottom, var(v)}), r = m.ask(G::Rem, {top, bottom, var(v)});
            if (!q || !r) throw NoSteps{};
            o = {"Divisione tra polinomi: quoziente e resto", I(add({tidy(q), light(mul({tidy(r), inv(bottom)}))}), v), "resto " + human(tidy(r))};
            if (isNum(tidy(r), 0)) o.value = I(tidy(q), v);
            return true;
        }
        const E slope = derive(bottom, v), ratio = m.simplest(mul({top, inv(slope)}));
        if (!containsVar(ratio, v) && bottom->op != Op::Pow) {
            o = {"Il numeratore \xC3\xA8 la derivata del denominatore: \xE2\x88\xAB" "f\xE2\x80\xB2/f=ln|f|", mul({ratio, lnAbs(bottom)}), "f=" + human(bottom) + ", f\xE2\x80\xB2=" + human(slope)};
            return true;
        }
        const E apart = m.ask(G::PartFrac, {t, var(v)});
        if (apart && Machine::readable(apart) && apart->op == Op::Add && !same(tidy(apart), t)) {
            const E a = tidy(apart);
            const bool factored = same(tidy(m.ask(G::Factor, {bottom})), bottom);
            o = {"Fratti semplici", I(a, v), factored ? "" : "il denominatore \xC3\xA8 " + human(tidy(m.ask(G::Factor, {bottom})))};
            return true;
        }
        if (dd != 2 || bottom->op == Op::Pow) return false;
        // (px+q)/(ax²+bx+c) senza radici reali
        const E a = tidy(d[0]), b = tidy(d[1]), c = tidy(d[2]);
        if (dn == 1) {
            const E p = tidy(n[0]), q = tidy(n[1]);
            const E k = m.simplest(mul({p, inv(mul({num(2), a}))})), rest = m.simplest(sub(q, mul({k, b})));
            const E one = light(mul({slope, inv(bottom)})), two = inv(bottom);
            if (isNum(rest, 0)) return false;
            o = {"Al numeratore si fa comparire la derivata del denominatore", add({mul({k, I(one, v)}), mul({rest, I(two, v)})}), "f\xE2\x80\xB2=" + human(slope)};
            return true;
        }
        const E h = m.simplest(mul({b, inv(mul({num(2), a}))})), w = m.simplest(sub(mul({c, inv(a)}), mul({h, h})));
        if (m.sign(w) != Sign::Positive) return false;
        const E lead = m.simplest(mul({n[0], inv(a)}));
        const E moved = tidy(add({var(v), h})), square = add({power(moved, num(2)), w});
        if (isNum(h, 0)) {
            if (isNum(a, 1)) return false;
            o = {"Si porta fuori il coefficiente di " + v + "\xC2\xB2", mul({lead, I(inv(add({power(var(v), num(2)), w})), v)}), ""};
            return true;
        }
        const E k = m.simplest(fn("sqrt", {w}));
        s_middle = isNum(lead, 1) ? I(inv(square), v) : mul({lead, I(inv(square), v)});
        o = {"\xE2\x88\xAB" "1/((x+h)\xC2\xB2+k\xC2\xB2) dx=atan((x+h)/k)/k", mul({lead, inv(k), fn("atan", {mul({moved, inv(k)})})}), "h=" + human(h) + ", k=" + human(k)};
        return true;
    }
    E s_middle;                                                    // riga intermedia: completamento del quadrato

    Out rule(const E& u0, const std::string& v) {
        const E u = tidy(u0);
        Out o;
        std::string name;
        if (const E r = table(u, v, name)) return {name, r, ""};
        std::vector<E> constants, rest;
        for (const E& q : factorsOf(u)) (containsVar(q, v) ? rest : constants).push_back(q);
        if (!constants.empty() && !rest.empty()) return {"Si porta fuori la costante", mul({mul(constants), I(mul(rest), v)}), ""};
        if (rationalRules(u, v, o)) return o;
        if (u->op == Op::Add) {
            std::vector<E> t;
            for (const E& q : u->args) {
                std::vector<E> c, r;
                for (const E& w : factorsOf(q)) (containsVar(w, v) ? r : c).push_back(w);
                if (r.empty()) { r = {mul(c)}; c.clear(); }
                c.push_back(I(mul(r), v));
                t.push_back(mul(c));
            }
            return {"Linearit\xC3\xA0: somma di integrali, costanti fuori", add(t), ""};
        }
        if (isFn(u, "tan") && same(u->args[0], var(v))) return {"tan=sin/cos: \xE2\x88\xAB" "f\xE2\x80\xB2/f=ln|f| con f=cos", neg(lnAbs(fn("cos", u->args))), ""};
        // potenze di seno e coseno
        const E sin_ = fn("sin", {var(v)}), cos_ = fn("cos", {var(v)});
        const auto exponent = [&](const E& w) -> int { int k = 0; for (const E& q : factorsOf(u)) { std::int64_t n, d; if (same(q, w)) ++k; else if (q->op == Op::Pow && same(q->args[0], w) && rational(q->args[1], n, d) && d == 1 && n > 0 && n < 12) k += static_cast<int>(n); } return k; };
        if (m.env.angle == AngleUnit::Radian) {
            const int p = exponent(sin_), q = exponent(cos_);
            if (p + q >= 2 && same(tidy(mul({power(sin_, num(p)), power(cos_, num(q))})), u)) {
                const std::string t = letter(u);
                if (p % 2 == 1 && p > 1) {
                    changes.emplace_back(t, cos_);
                    return {"Potenza dispari di sin: sin\xC2\xB2=1-cos\xC2\xB2, poi sostituzione", I(light(mul({num(-1), power(sub(num(1), power(var(t), num(2))), num((p - 1) / 2)), power(var(t), num(q))})), t), "con " + t + "=" + human(cos_) + ", d" + t + "=-" + human(sin_) + " d" + v};
                }
                if (q % 2 == 1 && q > 1) {
                    changes.emplace_back(t, sin_);
                    return {"Potenza dispari di cos: cos\xC2\xB2=1-sin\xC2\xB2, poi sostituzione", I(light(mul({power(sub(num(1), power(var(t), num(2))), num((q - 1) / 2)), power(var(t), num(p))})), t), "con " + t + "=" + human(sin_) + ", d" + t + "=" + human(cos_) + " d" + v};
                }
                if (p % 2 == 0 && q % 2 == 0) {
                    const E half = mul({num(2), var(v)}), c2 = fn("cos", {half});
                    if (p == 2 && q == 0) return {"Bisezione: sin\xC2\xB2(x)=(1-cos(2x))/2", I(add({inv(num(2)), neg(mul({c2, inv(num(2))}))}), v), ""};
                    if (p == 0 && q == 2) return {"Bisezione: cos\xC2\xB2(x)=(1+cos(2x))/2", I(add({inv(num(2)), mul({c2, inv(num(2))})}), v), ""};
                    const E r = m.ask(G::TrigLinear, {u});
                    if (r && Machine::readable(r)) return {"Bisezione, finch\xC3\xA9 non restano potenze", I(tidy(r), v), ""};
                }
            }
        }
        if (u->op == Op::Pow && isFn(u->args[0], "tan") && isNum(u->args[1], 2) && same(u->args[0]->args[0], var(v))) return {"tan\xC2\xB2=1/cos\xC2\xB2-1", I(add({power(cos_, num(-2)), num(-1)}), v), ""};
        if (substitution(u, v, o)) return o;
        if (parts(u, v, o)) return o;
        if (inverse(u, v, o)) return o;
        // √(k²−x²): x = k sin t
        if (isFn(u, "sqrt") && m.env.angle == AngleUnit::Radian) {
            const E q = u->args[0], c0 = tidy(substitute(q, v, num(0)));
            if (m.sign(c0) == Sign::Positive && m.zero(add({sub(q, c0), power(var(v), num(2))}))) {
                const E k = m.simplest(fn("sqrt", {c0}));
                const std::string t = letter(u);
                changes.emplace_back(t, tidy(fn("asin", {tidy(mul({var(v), inv(k)}))})));
                return {"Sostituzione goniometrica: " + v + "=" + human(tidy(mul({k, fn("sin", {var(t)})}))), I(light(mul({c0, power(fn("cos", {var(t)}), num(2))})), t), "con " + t + "=" + human(changes.back().second)};
            }
        }
        const E wide = m.ask(G::Expand, {u});
        if (wide && Machine::readable(wide) && !same(tidy(wide), u) && tidy(wide)->op == Op::Add) return {"Si svolge il prodotto", I(tidy(wide), v), ""};
        if (anyFn(u, "sin") || anyFn(u, "cos")) {
            const E r = m.ask(G::TrigLinear, {u});
            if (r && Machine::readable(r) && tidy(r)->op == Op::Add && !same(tidy(r), u)) return {"Prodotto di seni e coseni in somma (Werner)", I(tidy(r), v), ""};
        }
        throw NoSteps{};
    }
    // t non compare piu' sotto un ∫: si torna alla variabile di prima
    E goBack(E line, const std::string& x) {
        for (std::size_t i = changes.size(); i-- > 0;) {
            const std::string& t = changes[i].first;
            if (std::find(reported.begin(), reported.end(), t) != reported.end()) continue;
            bool pending = false;
            const std::function<void(const E&)> look = [&](const E& e) { if (isFn(e, "int") && e->args[1]->text == t) pending = true; for (const E& a : e->args) look(a); };
            look(line);
            if (pending || !containsVar(line, t)) { if (!pending && !containsVar(line, t)) reported.push_back(t); continue; }
            line = light(substitute(line, t, changes[i].second));
            reported.push_back(t);
            std::vector<std::string> names;
            collectVars(changes[i].second, names);
            s.equal("Si torna a " + (names.empty() ? x : names[0]) + ": " + t + "=" + human(changes[i].second), line);
        }
        return line;
    }
    void run(const E& f, const std::string& x, const E& result) {
        E line = I(f, x);
        s.start(line);
        for (int guard = 0;; ++guard) {
            const E node = firstInt(line);
            if (!node) break;
            if (guard > 40) throw NoSteps{};
            const E u = tidy(node->args[0]);
            const std::string v = node->args[1]->text;
            if (cyclic(line, node, u, v)) { line = s.out.back().line; line = goBack(line, x); continue; }
            s_middle = nullptr;
            const Out o = rule(u, v);
            if (s_middle) s.equal("Completamento del quadrato al denominatore", replaceSame(line, node, s_middle));
            line = light(replaceSame(line, node, o.value));
            // somma dentro un prodotto: 2·(∫a+∫b) resta tra parentesi
            s.equal(o.rule, line, o.note);
            // gli integrali immediati tutti insieme
            if (o.value->op == Op::Add || o.value->op == Op::Mul) {
                bool any = false, all = true;
                std::string names;
                const std::function<E(const E&)> put = [&](const E& e) -> E {
                    if (isFn(e, "int")) {
                        std::string name;
                        const E r = table(tidy(e->args[0]), e->args[1]->text, name);
                        if (!r) { all = false; return e; }
                        any = true;
                        if (names.find(name) == std::string::npos) names += (names.empty() ? "" : "; ") + name;
                        return r;
                    }
                    if (e->args.empty()) return e;
                    std::vector<E> a;
                    for (const E& c : e->args) a.push_back(put(c));
                    return std::make_shared<Expr>(e->op, e->text, std::move(a));
                };
                const E next = put(line);
                if (any) { line = next; s.equal("Integrali immediati", light(line), names); line = light(line); }
            }
            line = goBack(line, x);
        }
        if (!same(tidy(line), result)) s.equal("Si semplifica, a meno di una costante", result, "pi\xC3\xB9 una costante C");
        else s.out.back().line = result;
        s.checkPrimitives(f, x, changes);
    }
};
} // namespace

void Steps::integral(const E& f, const std::string& x, const E* a, const E* b, const E& result) {
    const E g = tidy(f);
    if (!a) { Integrator{*this, m, {}, {}, nullptr}.run(g, x, result); return; }
    if (!result || isInfinite(result)) throw NoSteps{};
    // definito: la primitiva, poi F(b)−F(a)
    const auto notes = m.notes;
    const E F = m.primitive(g, x);
    m.notes = notes;
    Integrator{*this, m, {}, {}, nullptr}.run(g, x, F);
    std::vector<Step> all;
    all.push_back({Link::Start, "Si cerca una primitiva, poi si applicano gli estremi", fn("int", {f, var(x), *a, *b}), nullptr, {}});
    out[0].rule = "Primitiva";
    all.insert(all.end(), out.begin(), out.end());
    out.clear();
    const auto end = [&](const E& p, int side) -> E {
        std::vector<Need> n;
        m.needs(substitute(F, x, p), n);
        const bool here = !isInfinite(p) && std::all_of(n.begin(), n.end(), [&](const Need& q) { const Sign z = m.sign(q.u); return z == Sign::Positive || (z == Sign::Negative && q.kind == Need::Kind::NonZero) || (z == Sign::Zero && q.kind == Need::Kind::NonNegative); });
        return here ? substitute(F, x, p) : isInfinite(p) ? fn("limit", {F, var(x), p}) : fn("limit", {F, var(x), p, num(side)});
    };
    const E top = end(*b, -1), bottom = end(*a, 1);
    // la primitiva deve essere continua in mezzo: altrimenti F(b)−F(a) non e' l'integrale
    const E value = sub(top, bottom);
    start(value, "Teorema fondamentale: F(b)-F(a)");
    if (contains(value, Op::Fn, "limit")) { const E plain = light(resolved(value)); out.back().note = "un estremo si raggiunge con un limite"; equal("Limiti agli estremi", plain); }
    equal("Si calcola", result);
    checkEqual(result);
    all.insert(all.end(), out.begin(), out.end());
    out = std::move(all);
}

} // namespace fx::cas
