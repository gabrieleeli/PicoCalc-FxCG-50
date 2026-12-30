// CAS: equazioni differenziali e numeri complessi (v1.34.0, CA-56 e CA-57; vedi
// cas_internal.hpp). Una soluzione si sostituisce nell'equazione, una radice si eleva a potenza.
#include "cas_internal.hpp"
#include "cas_ode.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {

// ---------------------------------------------------------------- equazioni differenziali
// Prima la strada della v1.34.0 (lineari, separabili, 2° ordine a coefficienti costanti, con i suoi
// risultati), poi i metodi di cas_ode.cpp; con `explaining` si scrivono anche i passaggi.
E Machine::differential(const E& equation, const std::string& x, const std::string& y, const std::vector<E>& initial) {
    trail.clear();
    const std::string y1 = y + "'", y2 = y + "''";
    const auto ode = [&](const E* known) {
        Ode o(*this, x, y);
        o.order = containsVar(equation, y2) ? 2 : 1;
        o.shown = equation;
        o.equation = tidy(substitute(substitute(sub(equation->args[0], equation->args[1]), y2, var("w_2")), y1, var("w_1")));
        const auto saved = notes;
        const E r = o.run(initial, known);
        if (known) { notes = saved; trail = std::move(o.trail); return *known; }
        trail = std::move(o.trail);
        note(o.kind);
        if (initial.empty()) note(o.order == 1 ? "C_1 costante qualsiasi" : "C_1 e C_2 costanti qualsiasi");
        std::stable_partition(notes.begin(), notes.end(), [&](const std::string& s) { return s == o.kind; });
        return r;
    };
    const auto saved = notes;
    E known;
    // un secondo membro a tratti con le condizioni in 0: la trasformata di Laplace
    if (initial.size() > 1 && isNum(initial[0], 0) && (contains(equation, Op::Fn, "piecewise") || contains(equation, Op::Fn, "abs") || contains(equation, Op::Fn, "sign"))) {
        try { const E r = laplaceSolve(equation, x, y, std::vector<E>(initial.begin() + 1, initial.end())); note("con la trasformata di Laplace"); return r; }
        catch (const Refusal&) { notes = saved; trail.clear(); } catch (const Message&) { notes = saved; trail.clear(); }
    }
    try { known = basicDifferential(equation, x, y, initial); }
    catch (const Refusal&) { notes = saved; }
    // una soluzione con floor, sign, im… che l'equazione non ha: meglio il nostro metodo
    for (const char* n : {"floor", "ceil", "sign", "im", "re", "arg", "conj"}) if (known && contains(known, Op::Fn, n) && !contains(equation, Op::Fn, n)) { known = nullptr; notes = saved; }
    if (!known) return ode(nullptr);
    if (explaining) { try { (void)ode(&known); } catch (const Refusal&) { trail.clear(); } catch (const Message&) { trail.clear(); } }
    return known;
}
E Machine::basicDifferential(const E& equation, const std::string& x, const std::string& y, const std::vector<E>& initial) {
    const std::string y1 = y + "'", y2 = y + "''";
    if (equation->op != Op::Rel || equation->text != "=") throw Failure{"Argument ERROR: dsolve vuole un'equazione con " + y1, equation->pos, equation->len};
    const int order = containsVar(equation, y2) ? 2 : containsVar(equation, y1) ? 1 : 0;
    if (!order) throw Failure{"Argument ERROR: nell'equazione manca " + y1, equation->pos, equation->len};
    if (!initial.empty() && initial.size() != static_cast<std::size_t>(order) + 1) throw Failure{order == 1 ? "Argument ERROR: condizione iniziale: x0, y0" : "Argument ERROR: condizioni iniziali: x0, y0, y'0"};
    // per i conti y' e y'' hanno un nome che Giac legge
    const std::string w1 = "w_1", w2 = "w_2";
    const E X = var(x), Y = var(y), f = tidy(substitute(substitute(sub(equation->args[0], equation->args[1]), y2, var(w2)), y1, var(w1)));

    // Che equazione e'? Lo dicono i coefficienti di y, y', y'' (prova con i numeri e poi esatta).
    const auto coefficient = [&](const std::string& v) -> E {
        const E zero_ = substitute(f, v, num(0)), one = simplest(sub(substitute(f, v, num(1)), zero_));
        return verified(f, add({mul({one, var(v)}), zero_})) ? one : nullptr;
    };
    const E a2 = order == 2 ? coefficient(w2) : num(0), a1 = coefficient(w1), a0 = coefficient(y);
    const auto free_ = [&](const E& e) { return e && !containsVar(e, y) && !containsVar(e, w1) && !containsVar(e, w2); };
    const bool linear_ = free_(a2) && free_(a1) && free_(a0);
    std::string kind;
    if (order == 2) {
        if (!linear_ || containsVar(a2, x) || containsVar(a1, x) || containsVar(a0, x)) throw Refusal{"Equazione differenziale non disponibile: del 2\xC2\xB0 ordine servono coefficienti costanti"};
        kind = "2\xC2\xB0 ordine lineare a coefficienti costanti";
    } else if (linear_) kind = "1\xC2\xB0 ordine lineare";
    else {
        // y' = g(x)·h(y)
        E right = ask(G::Solve, {rel("=", f, num(0)), var(w1)});
        if (!right || right->op != Op::List || right->args.size() != 1 || !readable(right->args[0])) throw Refusal{"Equazione differenziale non disponibile"};
        const E g = tidy(right->args[0]);
        // separabile: g(x,y)·g(x0,y0) = g(x,y0)·g(x0,y)
        bool separable = false;
        for (double p : {0.7, 1.3, 2.1}) {
            const E x0 = parse(std::to_string(p).substr(0, 3)), y0 = parse(std::to_string(p + 0.4).substr(0, 3));
            CheckOptions o;
            const E left = mul({g, substitute(substitute(g, x, x0), y, y0)}), mixed = mul({substitute(g, y, y0), substitute(g, x, x0)});
            if (!constantValue(substitute(substitute(g, x, x0), y, y0), env)) continue;
            separable = equalValues(left, mixed, env, o).ok;
            break;
        }
        if (!separable) throw Refusal{"Equazione differenziale non disponibile: si risolvono le lineari e quelle a variabili separabili"};
        kind = "1\xC2\xB0 ordine a variabili separabili";
    }

    // Giac vuole y(x), con nomi suoi: x' = 3x ha x come funzione
    const E gx = var("w_x"), gy = var("w_y"), Yx = fn("w_y", {gx});
    E q = substitute(substitute(equation, y2, fn("diff", {Yx, gx, num(2)})), y1, fn("diff", {Yx, gx}));
    q = substitute(substitute(q, x, gx), y, Yx);
    const E raw = attempt(G::Desolve, {q, gx, gy});           // se non finisce c'e' il nostro metodo
    std::vector<E> found;
    if (raw) for (const E& s : raw->op == Op::List ? raw->args : std::vector<E>{raw}) if (readable(s) && !containsVar(s, "w_y")) found.push_back(substitute(s, "w_x", X));
    if (found.empty()) throw Refusal{"Nessuna forma chiusa trovata"};
    std::vector<E> out;
    std::vector<std::string> notes_ = notes;
    for (E s : found) {
        // costanti c_0, c_1 -> C_1, C_2
        std::vector<std::string> constants;
        std::vector<std::string> names;
        collectVars(s, names);
        for (const auto& n : names) if (n.size() == 3 && n[0] == 'c' && n[1] == '_') constants.push_back(n);
        std::sort(constants.begin(), constants.end());
        for (std::size_t i = 0; i < constants.size(); ++i) s = substitute(s, constants[i], var("C_" + std::to_string(i + 1)));
        s = simplest(s);
        const auto residual = [&](const E& g) {
            const E d1 = ask(G::Diff, {g, X}), d2 = order == 2 ? ask(G::Diff, {d1, X}) : nullptr;
            if (!d1 || (order == 2 && !d2)) return false;
            E l = equation->args[0], r = equation->args[1];
            for (E* e : {&l, &r}) { if (d2) *e = substitute(*e, y2, d2); *e = substitute(*e, y1, d1); *e = substitute(*e, y, g); }
            return verified(l, r, true);
        };
        // ln(e^x−e^C) non da' le soluzioni con C>0: e^C diventa una costante qualsiasi (v1.35.0)
        {
            const std::function<E(const E&)> loose = [&](const E& e) -> E {
                if (e->op == Op::Pow && isConst(e->args[0], "e") && e->args[1]->op == Op::Var && e->args[1]->text == "C_1") return var("C_1");
                if (e->args.empty()) return e;
                std::vector<E> a;
                for (const E& c : e->args) a.push_back(loose(c));
                if (e->op == Op::Mul && a.size() == 2 && isNum(a[0], -1) && a[1]->op == Op::Var && a[1]->text == "C_1") return a[1];
                return std::make_shared<Expr>(e->op, e->text, std::move(a));
            };
            const std::function<bool(const E&)> outside = [&](const E& e) { return e->op == Op::Pow && isConst(e->args[0], "e") && e->args[1]->op == Op::Var ? false : (e->op == Op::Var && e->text == "C_1") || std::any_of(e->args.begin(), e->args.end(), outside); };
            const E wide = outside(s) ? s : loose(s);
            if (!same(wide, s) && residual(wide)) s = wide;
        }
        if (constants.size() != static_cast<std::size_t>(order) || !residual(s)) continue;
        if (initial.empty()) { out.push_back(s); continue; }
        // condizioni iniziali: un sistema nelle costanti
        const E d1 = ask(G::Diff, {s, X});
        std::vector<E> conditions_{rel("=", substitute(s, x, initial[0]), initial[1])};
        if (order == 2) conditions_.push_back(rel("=", substitute(d1, x, initial[0]), initial[2]));
        E particular = s;
        if (order == 1) {
            Roots r;
            try { r = solve(conditions_[0]->args[0], conditions_[0]->args[1], "C_1"); } catch (const Refusal&) { continue; }
            if (r.list.empty() || r.list[0].approximate) continue;
            E c = r.list[0].value;
            std::vector<std::string> k;                 // tan(C) = …: una costante basta
            collectVars(c, k);
            if (r.list[0].family) for (const auto& n : k) c = substitute(c, n, num(0));
            particular = substitute(s, "C_1", c);
        } else {
            const E c = system(conditions_, {"C_1", "C_2"});
            for (const E& v : c->op == Op::And ? c->args : std::vector<E>{c}) particular = substitute(particular, v->args[0]->text, v->args[1]);
            if (containsVar(particular, "C_1") || containsVar(particular, "C_2")) throw Refusal{"Le condizioni iniziali non bastano"};
        }
        particular = simplest(particular);
        const E p1 = ask(G::Diff, {particular, X});
        const auto holds_ = [&](const E& a, const E& b) { return sign(sub(a, b)) == Sign::Zero || verified(a, b); };
        if (!residual(particular) || !holds_(substitute(particular, x, initial[0]), initial[1])) continue;
        if (order == 2 && !holds_(substitute(p1, x, initial[0]), initial[2])) continue;
        out.push_back(particular);
    }
    notes = notes_;
    if (out.empty()) throw Refusal{"Risultato non verificato"};
    note(kind);
    if (initial.empty()) note(order == 1 ? "C_1 costante qualsiasi" : "C_1 e C_2 costanti qualsiasi");
    if (initial.empty() && !linear_) {
        // le soluzioni costanti (h(y)=0) si perdono dividendo: si dicono
        const E still = substitute(f, w1, num(0));
        try {
            const Roots r = solve(still, num(0), y);
            for (const Root& z : r.list) if (!z.family && !containsVar(z.value, x)) note("anche " + human(rel(z.approximate ? Approx : "=", Y, z.value)));
        } catch (const Refusal&) {}
        notes.erase(std::remove_if(notes.begin(), notes.end(), [](const std::string& s) { return s.find("scartata") == 0; }), notes.end());
    }
    std::vector<E> r;
    for (const E& s : out) r.push_back(rel("=", Y, s));
    return logical(Op::Or, r);
}

// ---------------------------------------------------------------- sistemi con disequazioni (v1.35.0, CA-69)
// Una incognita: l'intersezione, con lo studio del segno di region(). Piu' incognite: le equazioni
// devono dare un numero finito di punti, o lasciarne libera una sola.
E Machine::mixedSystem(const std::vector<E>& relations, const std::vector<std::string>& unknowns) {
    std::vector<E> equations, others;
    for (const E& e : relations) {
        if (e->op != Op::Rel && e->op != Op::And && e->op != Op::Or) throw Failure{"Argument ERROR: un sistema \xC3\xA8 fatto di equazioni e disequazioni", e->pos, e->len};
        (e->op == Op::Rel && e->text == "=" ? equations : others).push_back(e);
    }
    std::vector<std::string> names;
    for (const E& e : relations) collectVars(e, names);
    if (unknowns.size() == 1) {
        if (names.size() > 1) throw Refusal{"Sistema di disequazioni con parametri: non disponibile"};
        return inequality(logical(Op::And, relations), unknowns[0]);
    }
    if (equations.empty()) throw Refusal{"Disequazioni in pi\xC3\xB9 incognite: non disponibile (la soluzione \xC3\xA8 una regione del piano)"};
    const E all = system(equations, unknowns);
    const Refusal uncertain{"Risultato non verificato"};
    std::vector<E> kept;
    std::size_t dropped = 0;
    for (const E& branch : all->op == Op::Or ? all->args : std::vector<E>{all}) {
        const std::vector<E> values = branch->op == Op::And ? branch->args : std::vector<E>{branch};
        const E here = [&] { E r = logical(Op::And, others); for (const E& v : values) r = substitute(r, v->args[0]->text, v->args[1]); return r; }();
        std::vector<std::string> left;
        collectVars(here, left);
        if (left.empty()) {
            // il segno esatto di ogni confronto: 1 vero, 0 falso, -1 non si sa
            const std::function<int(const E&)> truth = [&](const E& r) -> int {
                if (r->op == Op::And || r->op == Op::Or) {
                    const int stop = r->op == Op::Or;
                    bool lost = false;
                    for (const E& a : r->args) { const int t = truth(a); if (t == stop) return stop; lost = lost || t < 0; }
                    return lost ? -1 : 1 - stop;
                }
                const Sign s = sign(sub(r->args[0], r->args[1]));
                if (s == Sign::Undefined) return 0;
                if (s == Sign::Unknown) return -1;
                const int q = static_cast<int>(s);
                return r->text == "=" ? q == 0 : r->text == NotEqual ? q != 0 : r->text == "<" ? q < 0 : r->text == ">" ? q > 0 : r->text == LessEqual ? q <= 0 : q >= 0;
            };
            const int t = truth(here);
            if (t < 0) throw uncertain;
            if (t) kept.push_back(branch); else ++dropped;
            continue;
        }
        if (left.size() > 1 || std::find(unknowns.begin(), unknowns.end(), left[0]) == unknowns.end()) throw Refusal{"Sistema non disponibile: restano pi\xC3\xB9 incognite o parametri liberi"};
        try {
            const E where = inequality(here, left[0]);
            std::vector<E> v = values;
            if (where->op == Op::And) v.insert(v.end(), where->args.begin(), where->args.end()); else v.push_back(where);
            kept.push_back(logical(Op::And, v));
            // il valore libero ora e' limitato: la nota «qualsiasi» non vale piu'
            notes.erase(std::remove_if(notes.begin(), notes.end(), [](const std::string& s) { return s.find("qualsiasi: infinite") != std::string::npos; }), notes.end());
            note("infinite soluzioni");
        } catch (const Message& w) { if (w.text.find("Vera") == 0) kept.push_back(branch); else ++dropped; }
    }
    notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const std::string& s) { return s.find(" soluzioni") != std::string::npos && std::isdigit(static_cast<unsigned char>(s[0])); }), notes.end());
    if (kept.empty()) throw Message{"Nessuna soluzione reale", ""};
    if (dropped) note(std::to_string(dropped) + (dropped == 1 ? " soluzione delle equazioni scartata dalle disequazioni" : " soluzioni delle equazioni scartate dalle disequazioni"));
    return logical(Op::Or, kept);
}

// ---------------------------------------------------------------- numeri complessi
E Machine::rectangular(const E& z) {
    std::vector<std::string> names;
    collectVars(z, names);
    const E re = ask(G::Real, {z}), im = ask(G::Imaginary, {z});
    if (!re || !im || !readable(re) || !readable(im)) throw Refusal{"Nessuna forma chiusa trovata"};
    const E a = simplest(re), b = simplest(im);
    if (contains(a, Op::Const, "i") || contains(b, Op::Const, "i")) throw Refusal{"Nessuna forma chiusa trovata"};
    std::vector<E> t;
    if (!isNum(a, 0)) t = a->op == Op::Add ? a->args : std::vector<E>{a};
    if (!isNum(b, 0)) t.push_back(isNum(b, 1) ? constant("i") : tidy(mul({b, constant("i")})));
    const E out = t.empty() ? num(0) : add(t);
    if (!verified(z, out)) throw Refusal{"Risultato non verificato"};
    if (!names.empty()) note("con le lettere reali");
    return out;
}
E Machine::polarForm(const E& z) {
    std::vector<std::string> names;
    collectVars(z, names);
    if (!names.empty()) throw Failure{"Argument ERROR: polar vuole un numero, senza lettere"};
    const E w = rectangular(z);
    if (isNum(w, 0)) return num(0);
    const E a = simplest(ask(G::Real, {w})), b = simplest(ask(G::Imaginary, {w}));
    const E r = simplest(fn("sqrt", {add({mul({a, a}), mul({b, b})})}));
    // angolo in radianti: e^(iθ) lo vuole cosi'
    const auto saved = settings;
    const Env env_ = env;
    settings.angle = port::Settings::Angle::Radian;
    env.angle = AngleUnit::Radian;
    const Sign sa = sign(a), sb = sign(b);
    E t;
    if (sa == Sign::Zero) t = mul({num(sb == Sign::Negative ? -1 : 1), constant("pi"), inv(num(2))});
    else {
        t = simplest(fn("atan", {simplest(mul({b, inv(a)}))}));
        if (sa == Sign::Negative) t = add({t, sb == Sign::Negative ? neg(constant("pi")) : constant("pi")});
    }
    t = simplest(t);
    const E form = isNum(t, 0) ? r : tidy(mul({r, power(constant("e"), tidy(mul({t, constant("i")})))}));
    const bool good = verified(z, form);
    settings = saved;
    env = env_;
    if (!good) throw Refusal{"Risultato non verificato"};
    return form;
}
E Machine::complexRoots(const E& z, int n) {
    std::vector<std::string> names;
    collectVars(z, names);
    if (!names.empty()) throw Failure{"Argument ERROR: croots vuole un numero, senza lettere"};
    const E w = rectangular(z);
    if (isNum(w, 0)) { note("radice nulla"); return list({num(0)}); }
    const E p = polarForm(w);
    E r = p, t = num(0);                               // r·e^(it)
    if (p->op == Op::Pow && isConst(p->args[0], "e")) { r = num(1); t = p->args[1]; }
    else if (p->op == Op::Mul) { std::vector<E> rest; for (const E& f : p->args) { if (f->op == Op::Pow && isConst(f->args[0], "e")) t = f->args[1]; else rest.push_back(f); } r = mul(rest); }
    const E root = n == 1 ? r : simplest(n == 2 ? fn("sqrt", {r}) : fn("root", {num(n), r}));
    std::vector<E> out;
    const auto saved = settings;
    const Env env_ = env;
    settings.angle = port::Settings::Angle::Radian;
    env.angle = AngleUnit::Radian;
    bool good = true;
    for (int k = 0; k < n; ++k) {
        const E angle = tidy(mul({add({t, mul({num(2 * k), constant("pi"), constant("i")})}), inv(num(n))}));
        const E e = tidy(mul({root, power(constant("e"), angle)}));
        // a+bi se seno e coseno sono valori notevoli, altrimenti la forma esponenziale
        E shown = e;
        const auto notes_ = notes;
        try {
            const E flat = rectangular(e);
            if (!contains(flat, Op::Fn, "sin") && !contains(flat, Op::Fn, "cos") && weight(flat) <= weight(e) + 14) shown = flat;
        } catch (const Refusal&) {}
        notes = notes_;
        good = good && verified(w, power(shown, num(n)));
        out.push_back(shown);
    }
    settings = saved;
    env = env_;
    if (!good) throw Refusal{"Risultato non verificato"};
    return list(out);
}

} // namespace fx::cas
