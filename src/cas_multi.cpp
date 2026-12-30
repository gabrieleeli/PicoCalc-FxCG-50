// CAS (v1.35.0, CA-83…CA-87): funzioni di piu' variabili. Le derivate parziali sono quelle controllate di
// Machine::derivative; punti critici e moltiplicatori sono sistemi polinomiali le cui soluzioni si
// sostituiscono; un limite si da' solo con una dimostrazione: due cammini diversi, o una maggiorazione
// |f−L| ≤ C·ρ^p in coordinate polari (anche con pesi diversi per le due variabili).
#include "cas_param.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
using Link = Detail::Link;
constexpr double Pi = 3.14159265358979323846;
const Refusal kUnverified{"Risultato non verificato"};
E row(std::vector<E> v) { return list({list(std::move(v))}); }
bool near(double a, double b) { return std::abs(a - b) <= 1e-7 * std::max({1.0, std::abs(a), std::abs(b)}); }
E replaceAll(const E& e, const std::function<E(const E&)>& f) {
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaceAll(c, f));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
std::vector<E> branchesOf(const E& e) { return e->op == Op::Or ? e->args : std::vector<E>{e}; }
std::vector<E> partsOf(const E& e) { return e->op == Op::And ? e->args : std::vector<E>{e}; }
} // namespace

void Machine::told(const std::string& rule, const E& line, const std::string& note, const E& also) { trail.push_back({trail.empty() ? Link::Start : Link::Fact, rule, line ? text(line) : std::string(), also ? text(also) : std::string(), note}); }
void Machine::toldLast(const std::string& rule, const E& line, const std::string& note) { trail.push_back({Link::Equivalent, rule, line ? text(line) : std::string(), {}, note}); }

// {x,y} scritto dall'utente, oppure le lettere della funzione: x, y, z per prime.
std::vector<std::string> Machine::variablesOf(const E& f, const E* given, std::size_t least) {
    std::vector<std::string> v;
    if (given) {
        for (const E& a : (*given)->op == Op::List ? (*given)->args : std::vector<E>{*given}) {
            if (a->op != Op::Var) throw Failure{"Argument ERROR: servono le variabili, come {x,y}", (*given)->pos, (*given)->len};
            if (std::find(v.begin(), v.end(), a->text) == v.end()) v.push_back(a->text);
        }
        return v;
    }
    collectVars(f, v);
    std::vector<std::string> main;
    for (const char* n : {"x", "y", "z"}) if (std::find(v.begin(), v.end(), n) != v.end()) main.push_back(n);
    if (main.empty()) { main = v; std::sort(main.begin(), main.end()); }
    for (const char* n : {"x", "y", "z"}) if (main.size() < least && std::find(main.begin(), main.end(), n) == main.end()) main.push_back(n);
    std::sort(main.begin(), main.end());
    return main;
}
E Machine::partial(const E& f, const std::string& x) {
    const auto saved = notes;
    const E d = containsVar(f, x) ? derivative(f, x, 1) : num(0);
    notes = saved;
    return d;
}

// ---------------------------------------------------------------- gradiente, hessiana, jacobiana, divergenza, rotore
E Machine::gradient(const E& f, const std::vector<std::string>& v) {
    told("Si parte da", f);
    std::vector<E> g;
    for (const auto& x : v) { g.push_back(partial(f, x)); told("Derivata rispetto a " + x, rel("=", fn("diff", {f, var(x)}), g.back()), "le altre lettere sono costanti"); }
    toldLast("Gradiente", row(g));
    return row(g);
}
E Machine::hessian(const E& f, const std::vector<std::string>& v) {
    told("Si parte da", f);
    std::vector<E> g, h;
    for (const auto& x : v) { g.push_back(partial(f, x)); told("Derivata prima rispetto a " + x, rel("=", fn("diff", {f, var(x)}), g.back())); }
    for (std::size_t i = 0; i < v.size(); ++i) {
        std::vector<E> r;
        for (std::size_t j = 0; j < v.size(); ++j) r.push_back(partial(g[i], v[j]));
        h.push_back(list(r));
    }
    for (std::size_t i = 0; i < v.size(); ++i) for (std::size_t j = 0; j < i; ++j) if (!zero(sub(h[i]->args[j], h[j]->args[i]))) throw kUnverified;     // Schwarz
    toldLast("Hessiana: le derivate seconde", list(h), "simmetrica (Schwarz)");
    return list(h);
}
E Machine::jacobian(const std::vector<E>& f, const std::vector<std::string>& v) {
    told("Si parte da", list(f));
    std::vector<E> j;
    for (const E& g : f) { std::vector<E> r; for (const auto& x : v) r.push_back(partial(g, x)); told("Riga: il gradiente di " + human(g), row(r)); j.push_back(list(r)); }
    toldLast("Jacobiana", list(j));
    return list(j);
}
E Machine::divergence(const std::vector<E>& f, const std::vector<std::string>& v) {
    told("Si parte da", list(f));
    std::vector<E> s;
    for (std::size_t i = 0; i < f.size(); ++i) { s.push_back(partial(f[i], v[i])); told("Componente " + std::to_string(i + 1) + " derivata rispetto a " + v[i], rel("=", fn("diff", {f[i], var(v[i])}), s.back())); }
    const E r = simplest(add(s));
    if (!verified(add(s), r)) throw kUnverified;
    toldLast("Si sommano", r);
    return r;
}
E Machine::curl(const std::vector<E>& f, const std::vector<std::string>& v) {
    told("Si parte da", list(f));
    const auto d = [&](std::size_t i, std::size_t j) { const E p = partial(f[i], v[j]); told("Componente " + std::to_string(i + 1) + " derivata rispetto a " + v[j], rel("=", fn("diff", {f[i], var(v[j])}), p)); return p; };
    if (f.size() == 2) { const E r = simplest(sub(d(1, 0), d(0, 1))); note("campo piano: la componente lungo z"); toldLast("Differenza", r); return r; }
    std::vector<E> r;
    for (std::size_t i = 0; i < 3; ++i) { const E a = d((i + 2) % 3, (i + 1) % 3), b = d((i + 1) % 3, (i + 2) % 3); r.push_back(simplest(sub(a, b))); }
    toldLast("Rotore: le tre differenze", row(r));
    return row(r);
}
E Machine::tangentPlane(const E& f, const std::vector<std::string>& v, const std::vector<E>& at) {
    const auto here = [&](const E& e) { E r = e; for (std::size_t i = 0; i < v.size(); ++i) r = substitute(r, v[i], at[i]); return r; };
    const auto lives = [&](const E& e) {
        std::vector<Need> list_;
        needs(here(e), list_);
        return std::none_of(list_.begin(), list_.end(), [&](const Need& n) { const Sign s = sign(n.u); return s == Sign::Undefined || (s == Sign::Zero && n.kind != Need::Kind::NonNegative) || (s == Sign::Negative && n.kind != Need::Kind::NonZero); });
    };
    if (!lives(f)) throw Message{"La funzione non esiste nel punto", ""};
    told("Si parte da", f);
    const E z0 = simplest(here(f));
    if (!readable(z0)) throw Refusal{"Valore nel punto non trovato"};
    std::vector<E> t{z0};
    told("Valore nel punto", rel("=", here(f), z0));
    for (std::size_t i = 0; i < v.size(); ++i) {
        const E d = partial(f, v[i]), k = simplest(here(d));
        std::vector<std::string> left;
        collectVars(k, left);
        if (!lives(d) || !readable(k) || (left.empty() && !constantValue(k, env))) throw Message{"La funzione non \xC3\xA8 derivabile nel punto", ""};
        told("Derivata rispetto a " + v[i] + ", nel punto", rel("=", here(d), k), human(d));
        t.push_back(mul({k, sub(var(v[i]), at[i])}));
    }
    const std::string z = std::find(v.begin(), v.end(), "z") == v.end() ? "z" : "w";
    const E flat = ask(G::Expand, {add(t)}), r = flat && readable(flat) && verified(add(t), tidy(flat)) ? tidy(flat) : simplest(add(t));
    // il piano tocca il grafico: la distanza scende come il quadrato dello spostamento
    std::vector<std::string> names;
    collectVars(here(f), names);
    if (names.empty()) {
        for (int k = 0; k < 6; ++k) {
            double gap[2];
            bool ok = true;
            for (int q = 0; q < 2; ++q) {
                const double h = q ? 0.0005 : 0.001;
                Env e = env;
                for (std::size_t i = 0; i < v.size(); ++i) e.set(v[i], constantValue(at[i], env).value_or(0) + h * std::cos(1.1 * k + 1.7 * static_cast<double>(i)));
                const Value a = evaluate(f, e), b = evaluate(r, e);
                ok = ok && a.ok() && b.ok();
                gap[q] = std::abs(a.real() - b.real());
            }
            if (ok && gap[1] > 0.4 * gap[0] + 1e-9) throw kUnverified;
        }
    }
    toldLast(z + "=f(P)+somma delle derivate per gli spostamenti", rel("=", var(z), r));
    return rel("=", var(z), r);
}

// ---------------------------------------------------------------- limiti in due variabili
namespace {
// Il segno costante di una funzione continua di θ (e di parametri limitati): 1, -1, 0 se si annulla o non si sa.
int steady(const E& d, const Env& base) {
    std::vector<std::string> names;
    collectVars(d, names);
    for (const auto& n : names) if (n != "t") return 0;
    double lo = 1e300, hi = -1e300;
    Env e = base;
    e.angle = AngleUnit::Radian;
    for (int i = 0; i < 1440; ++i) { if (i % 128 == 0) Job::checkpoint(); e.set("t", 2 * Pi * (i + 0.3137) / 1440); const Value v = evaluate(d, e); if (!v.ok()) return 0; lo = std::min(lo, v.real()); hi = std::max(hi, v.real()); }
    const double size = std::max(std::abs(lo), std::abs(hi));
    return lo > 1e-3 * size ? 1 : hi < -1e-3 * size ? -1 : 0;
}
} // namespace

E Machine::limitTwo(const E& f, const std::string& x, const std::string& y, const E& a, const E& b) {
    std::vector<std::string> names;
    collectVars(f, names);
    for (const auto& n : names) if (n != x && n != y) throw Refusal{"Limite in due variabili con parametri: non disponibile"};
    if (!constantValue(a, env) || !constantValue(b, env)) throw Failure{"Argument ERROR: limit2(f,x,y,a,b) vuole un punto"};
    const E U = var("w_u"), V = var("w_v"), T = var("w_t");
    const E g = tidy(substitute(substitute(f, x, tidy(add({a, U}))), y, tidy(add({b, V}))));
    const std::string where = "(" + x + "," + y + ")\xE2\x86\x92(" + human(a) + "," + human(b) + ")";
    told("Limite per " + where, f);
    const auto saved = notes;
    // ---- la funzione esiste ed e' continua nel punto?
    {
        std::vector<Need> list_;
        needs(substitute(substitute(g, "w_u", num(0)), "w_v", num(0)), list_);
        const bool inside = std::all_of(list_.begin(), list_.end(), [&](const Need& n) { const Sign s = sign(n.u); return s == Sign::Positive || (s == Sign::Negative && n.kind == Need::Kind::NonZero); });
        if (inside && !contains(g, Op::Fn, "piecewise") && !contains(g, Op::Fn, "sign") && !contains(g, Op::Fn, "floor") && !contains(g, Op::Fn, "ceil")) {
            const E v = simplest(substitute(substitute(f, x, a), y, b));
            if (readable(v) && constantValue(v, env)) { toldLast("La funzione \xC3\xA8 continua nel punto: basta sostituire", v); return v; }
        }
    }
    // ---- cammini
    struct Path { E u, v; std::string name; };
    const auto along = [&](const Path& p, const std::string& t, E& out) -> int {      // 1 valore, 0 non si sa, -1 non esiste
        const E h = simplest(substitute(substitute(g, "w_u", p.u), "w_v", p.v));
        if (!readable(h)) return 0;
        // la funzione esiste sul cammino?
        int lives = 0;
        for (double q : {0.013, 0.0041, 0.00077}) { Env e = env; e.set(t, q); lives += evaluate(substitute(substitute(g, "w_u", p.u), "w_v", p.v), e).state != Value::State::Undefined; }
        if (!lives) return 0;
        if (!containsVar(h, t)) { out = h; return constantValue(h, env) ? 1 : 0; }
        try { out = limit(h, t, num(0), 1); return 1; } catch (const Refusal&) { return 0; } catch (const Message& w) { return w.text.find("non esiste vicino") != std::string::npos || w.text.find("La funzione") == 0 ? 0 : -1; }
    };
    const auto line = [&](const std::string& from, const E& slope_, const E& power_) { return human(rel("=", tidy(sub(var(from), from == x ? a : b)), tidy(mul({slope_, power(tidy(sub(var(from == x ? y : x), from == x ? b : a)), power_)})))); };
    std::vector<Path> paths{{T, num(0), human(rel("=", var(y), b))}, {num(0), T, human(rel("=", var(x), a))}};
    for (const E& m : {num(1), num(-1), num(2)}) paths.push_back({T, mul({m, T}), line(y, m, num(1))});
    for (int n : {2, 3}) for (const E& m : {num(1), num(-1)}) { paths.push_back({T, mul({m, power(T, num(n))}), line(y, m, num(n))}); paths.push_back({mul({m, power(T, num(n))}), T, line(x, m, num(n))}); }
    // vicino alle curve in cui la funzione non esiste: y = m₀x + x², x³, x⁴
    {
        std::vector<Need> list_;
        needs(g, list_);
        for (const Need& n : list_) {
            if (!isPolynomial(n.u, "w_u") || !isPolynomial(n.u, "w_v")) continue;
            const E on = simplest(substitute(substitute(n.u, "w_u", T), "w_v", mul({var("w_m"), T}))), c = isPolynomial(on, "w_t") ? ask(G::Coefficients, {on, T}) : nullptr;
            if (!c || c->op != Op::List) continue;
            E lead;                                          // il termine di grado piu' basso in t decide le tangenti
            for (const E& q : c->args) if (!isNum(tidy(q), 0)) lead = tidy(q);
            if (!lead || !containsVar(lead, "w_m")) continue;
            try { for (const Root& r : solve(lead, num(0), "w_m").list) if (!r.family && !r.approximate) for (int k : {2, 3, 4}) paths.push_back({T, add({mul({r.value, T}), power(T, num(k))}), human(rel("=", var(y), tidy(add({b, mul({r.value, tidy(sub(var(x), a))}), power(tidy(sub(var(x), a)), num(k))}))))}); } catch (const Refusal&) {}
        }
    }
    E L;
    std::string first;
    for (const Path& p : paths) {
        Job::checkpoint();
        E v;
        const int s = along(p, "w_t", v);
        notes = saved;
        if (s == 0) continue;
        if (s < 0) { told("Lungo " + p.name + " il limite non esiste", nullptr); toldLast("Quindi il limite non esiste", nullptr); throw Message{"Il limite non esiste: lungo " + p.name + " la funzione non ha limite", ""}; }
        const auto show = [&](const E& e) { return isInfinite(e) ? (isMinusInf(e) ? std::string("-\xE2\x88\x9E") : std::string("+\xE2\x88\x9E")) : human(e); };
        if (!L) { L = v; first = p.name; told("Lungo " + p.name, v); continue; }
        const bool same_ = same(L, v) || (!isInfinite(L) && !isInfinite(v) && zero(sub(L, v)));
        if (same_) continue;
        told("Lungo " + p.name, v);
        toldLast("Due cammini, due limiti diversi: il limite non esiste", nullptr);
        throw Message{"Il limite non esiste: " + show(L) + " lungo " + first + ", " + show(v) + " lungo " + p.name, ""};
    }
    if (!L) throw Refusal{"Limite in due variabili: nessun cammino calcolabile"};
    // ---- f dipende solo da una quantita' w che tende a zero (sin(x²+y²)/(x²+y²)): le curve di livello
    // coincidono, e il limite e' quello trovato lungo un cammino
    const auto vanishes = [&](const E& w) { const E v = simplest(substitute(substitute(w, "w_u", num(0)), "w_v", num(0))); return isNum(v, 0); };
    {
        std::vector<E> inner;
        const std::function<void(const E&)> walk = [&](const E& e) {
            if (e->op == Op::Add && containsVar(e, "w_u") && containsVar(e, "w_v") && std::none_of(inner.begin(), inner.end(), [&](const E& o) { return same(o, e); })) inner.push_back(e);
            for (const E& q : e->op == Op::Fn ? e->args : e->op == Op::Pow && isConst(e->args[0], "e") ? std::vector<E>{e->args[1]} : std::vector<E>{})
                if (containsVar(q, "w_u") && containsVar(q, "w_v") && std::none_of(inner.begin(), inner.end(), [&](const E& o) { return same(o, q); })) inner.push_back(q);
            for (const E& c : e->args) walk(c);
        };
        walk(g);
        for (const E& w : inner) {
            if (!isPolynomial(w, "w_u") || !isPolynomial(w, "w_v") || !vanishes(w)) continue;
            const E J = sub(mul({partial(g, "w_u"), partial(w, "w_v")}), mul({partial(g, "w_v"), partial(w, "w_u")}));
            if (!zero(J)) continue;
            notes = saved;
            const E shown = tidy(substitute(substitute(w, "w_u", tidy(sub(var(x), a))), "w_v", tidy(sub(var(y), b))));
            toldLast("Dipende solo da " + human(shown) + ", che tende a 0", L, "\xC3\xA8 un limite in una variabile");
            return L;
        }
    }
    // ---- maggiorazione. Con w→0: sin w = w(1+s), e^w = 1+w(1+s), … e s→0; sin(1/y) e' solo limitata
    const E h0 = isInfinite(L) ? g : tidy(sub(g, L));
    int small = 0, bounded = 0;
    const bool radian = env.angle == AngleUnit::Radian;
    const E tame = replaceAll(h0, [&](const E& e) -> E {
        if (!containsVar(e, "w_u") && !containsVar(e, "w_v")) return e;
        const auto s = [&] { return add({num(1), var("s_" + std::to_string(small++))}); };
        if (e->op == Op::Fn && e->args.size() == 1 && radian) {
            const E& w = e->args[0];
            const bool zero_ = vanishes(w);
            for (const char* n : {"sin", "tan", "atan", "asin", "sinh", "tanh"}) if (zero_ && isFn(e, n)) return mul({w, s()});
            if (zero_ && isFn(e, "cos")) return add({num(1), mul({num(-1), power(w, num(2)), inv(num(2)), s()})});
            if (zero_ && isFn(e, "cosh")) return add({num(1), mul({power(w, num(2)), inv(num(2)), s()})});
            if (!zero_ && (isFn(e, "sin") || isFn(e, "cos") || isFn(e, "atan"))) { const E v = simplest(substitute(substitute(w, "w_u", num(0)), "w_v", num(0))); if (!readable(v) || !constantValue(v, env)) return var("q_" + std::to_string(bounded++)); }
        }
        if (e->op == Op::Pow && isConst(e->args[0], "e") && vanishes(e->args[1])) return add({num(1), mul({e->args[1], s()})});
        if (isFn(e, "ln")) { const E w = tidy(sub(e->args[0], num(1))); return vanishes(w) ? mul({w, s()}) : nullptr; }
        return nullptr;
    });
    E still = tame;                                          // s = 0: la parte principale
    for (int i = 0; i < small; ++i) still = substitute(still, "s_" + std::to_string(i), num(0));
    still = tidy(still);
    const auto radians = settings;
    const Env env_ = env;
    struct Restore { Machine& m; port::Settings s; Env e; ~Restore() { m.settings = s; m.env = e; } } restore{*this, radians, env_};
    settings.angle = port::Settings::Angle::Radian;
    env.angle = AngleUnit::Radian;
    const E R = var("w_r"), O = var("t");
    for (const auto& [p, q] : {std::pair{1, 1}, std::pair{2, 1}, std::pair{1, 2}, std::pair{3, 1}, std::pair{1, 3}, std::pair{3, 2}, std::pair{2, 3}}) {
        Job::checkpoint();
        const std::string coordinates = "x=" + std::string(p == 1 ? "\xCF\x81" : "\xCF\x81^" + std::to_string(p)) + "cos\xCE\xB8, y=" + (q == 1 ? "\xCF\x81" : "\xCF\x81^" + std::to_string(q)) + "sin\xCE\xB8";
        // e = ρ^k · B con B limitata; lead: B per ρ=0. Vero solo se i denominatori non si annullano per nessun θ.
        const auto measure = [&](const E& e, int& k, E& lead) {
            const E polar = substitute(substitute(e, "w_u", mul({power(R, num(p)), fn("cos", {O})})), "w_v", mul({power(R, num(q)), fn("sin", {O})}));
            for (G g_ : {G::Normal, G::Simplify}) {
                E s = attempt(g_, {polar});
                if (!s || !readable(s) || contains(s, Op::Fn, "tan")) continue;
                s = tidy(replaceAll(tidy(s), [&](const E& z) -> E { return isFn(z, "abs") && !contains(z, Op::Var, "t") ? z->args[0] : nullptr; }));      // |ρ| = ρ
                std::vector<std::string> own;
                collectVars(s, own);
                const auto size = [&](double r) {
                    double top = 0;
                    Env w = env;
                    for (const auto& n : own) if (n != "t") w.set(n, 0.83);
                    w.set("w_r", r);
                    for (int i = 0; i < 24; ++i) { w.set("t", 0.1 + 0.2618 * i); const Value v = evaluate(s, w); if (v.ok()) top = std::max(top, std::abs(v.real())); }
                    return top;
                };
                const double u = size(1e-3), w = size(1e-5);
                if (!(u > 0) || !(w > 0)) continue;
                k = static_cast<int>(std::lround(std::log(u / w) / std::log(100.0)));
                E B = attempt(g_, {mul({s, power(R, num(-k))})});
                if (!B || !readable(B) || contains(B, Op::Fn, "tan")) continue;
                B = tidy(B);
                bool good = true;
                std::vector<Need> list_;
                needs(B, list_);
                for (const Need& n : list_) {
                    const int sign_ = steady(tidy(substitute(n.u, "w_r", num(0))), env);
                    good = good && isPolynomial(tidy(n.u), "w_r") && (n.kind == Need::Kind::NonZero ? sign_ != 0 : sign_ > 0);
                }
                for (const char* bad : {"ln", "piecewise", "floor", "ceil", "sign"}) good = good && !contains(B, Op::Fn, bad);
                const std::function<void(const E&)> powers = [&](const E& z) {      // esponenti variabili: solo e^(polinomio in ρ)
                    std::int64_t n, d;
                    if (z->op == Op::Pow && !rational(z->args[1], n, d) && !(isConst(z->args[0], "e") && isPolynomial(z->args[1], "w_r"))) good = false;
                    for (const E& c : z->args) powers(c);
                };
                powers(B);
                if (!good) continue;
                lead = tidy(substitute(B, "w_r", num(0)));
                return true;
            }
            return false;
        };
        int k = 0;
        E lead;
        if (isInfinite(L)) {
            if (small || bounded || !measure(g, k, lead) || k >= 0) continue;
            const int sign_ = steady(lead, env);
            if (sign_ == 0 || (sign_ > 0) == isMinusInf(L)) continue;
            notes = saved;
            toldLast("In coordinate polari cresce come \xCF\x81^" + std::to_string(k) + " per ogni \xCE\xB8", L, coordinates);
            return L;
        }
        // la parte principale va a zero, quella che moltiplica gli s (che vanno a zero) resta limitata
        int order = 99;
        if (!zero(still)) { if (!measure(still, order, lead) || order < 1) continue; }
        if (small) { const E rest = tidy(sub(tame, still)); int o = 0; if (!zero(rest)) { if (!measure(rest, o, lead) || o < 0) continue; } }
        // con i numeri: |f−L| scende davvero
        bool good = true;
        double before = 0;
        for (double r : {1e-1, 1e-2, 1e-3}) {
            double top = 0;
            for (int i = 0; i < 90; ++i) {
                Env e = env_;
                e.set("w_u", std::pow(r, p) * std::cos(0.07 * i + 0.013)); e.set("w_v", std::pow(r, q) * std::sin(0.07 * i + 0.013));
                const Value v = evaluate(h0, e);
                if (v.ok()) top = std::max(top, std::abs(v.real()) - 8 * v.error);
            }
            if (r < 0.05 && top > 0.5 * before + 1e-9) good = false;
            before = top;
        }
        if (!good) continue;
        notes = saved;
        toldLast(order == 99 ? "Limiti notevoli: resta una costante" : "In coordinate polari |f-L|\xE2\x89\xA4" "C\xC2\xB7\xCF\x81^" + std::to_string(order), L, order == 99 ? "sin w~w, e^w-1~w, ln(1+w)~w per w che tende a 0" : coordinates + (small ? "; sin w~w, e^w-1~w" : "") + ": il resto \xC3\xA8 limitato per ogni \xCE\xB8");
        return L;
    }
    throw Refusal{"Limite in due variabili non deciso: sui cammini provati vale " + human(L) + ", ma manca una dimostrazione"};
}

// ---------------------------------------------------------------- punti critici
// Le equazioni p = 0 (una per componente) con i fattori mai nulli tolti; tutte le combinazioni di fattori.
E Machine::polynomialPoints(const std::vector<E>& equations, const std::vector<std::string>& v, E* curve) {
    std::vector<std::vector<E>> choices;
    for (const E& p : equations) {
        const E f = attempt(G::Factor, {p}), t = f && readable(f) && verified(p, tidy(f)) ? tidy(f) : simplest(p);
        std::vector<E> c;
        for (const E& q : t->op == Op::Mul ? t->args : std::vector<E>{t}) {
            E base = q;
            std::int64_t n, d;
            if (q->op == Op::Pow) {
                if (isConst(q->args[0], "e")) continue;
                if (rational(q->args[1], n, d)) { if (n < 0) continue; base = q->args[0]; }
            }
            if (isFn(base, "sqrt")) base = base->args[0];
            if (!contains(base, Op::Var)) { if (isNum(base, 0)) c = {num(0)}; continue; }
            for (const auto& x : v) if (!isPolynomial(base, x)) throw Refusal{"Punti critici: le derivate non sono polinomi (a parte fattori mai nulli)"};
            if (std::none_of(c.begin(), c.end(), [&](const E& o) { return same(o, base); })) c.push_back(base);
        }
        if (c.empty()) return nullptr;                       // un'equazione impossibile: nessun punto
        choices.push_back(c);
    }
    // fattori comuni a tutte le equazioni: una curva intera di soluzioni
    if (curve)
        for (const E& c : std::vector<E>(choices[0])) {
            const bool shared = std::all_of(choices.begin(), choices.end(), [&](const auto& o) { return (o.size() == 1 && isNum(o[0], 0)) || std::any_of(o.begin(), o.end(), [&](const E& q) { return same(q, c) || same(q, simplest(neg(c))); }); });
            if (!shared || isNum(c, 0)) continue;
            *curve = *curve ? mul({*curve, c}) : c;
            for (auto& o : choices) if (!(o.size() == 1 && isNum(o[0], 0))) o.erase(std::remove_if(o.begin(), o.end(), [&](const E& q) { return same(q, c) || same(q, simplest(neg(c))); }), o.end());
        }
    if (std::any_of(choices.begin(), choices.end(), [](const auto& o) { return o.empty(); })) return nullptr;
    std::vector<E> found;
    std::vector<std::size_t> at(choices.size(), 0);
    const auto saved = notes;
    for (int guard = 0; guard < 200; ++guard) {
        std::vector<E> eqs;
        for (std::size_t i = 0; i < choices.size(); ++i) if (!isNum(choices[i][at[i]], 0) && std::none_of(eqs.begin(), eqs.end(), [&](const E& e) { return same(e->args[0], choices[i][at[i]]); })) eqs.push_back(rel("=", choices[i][at[i]], num(0)));
        E s;
        try { if (!eqs.empty()) s = system(eqs, v); } catch (const Message& w) { if (w.text.find("Nessuna") != 0 && w.text.find("Sistema impossibile") != 0) throw Refusal{"Infiniti punti: " + human(logical(Op::And, eqs))}; }
        if (eqs.empty()) throw Refusal{"Infiniti punti"};
        if (s) for (const E& b : branchesOf(s)) {
            if (partsOf(b).size() < v.size()) throw Refusal{"Infiniti punti: " + human(b)};
            if (std::none_of(found.begin(), found.end(), [&](const E& o) { for (std::size_t i = 0; i < v.size(); ++i) { const auto p = constantValue(partsOf(o)[i]->args[1], env), q = constantValue(partsOf(b)[i]->args[1], env); if (!p || !q || !near(*p, *q)) return false; } return true; })) found.push_back(b);
        }
        std::size_t i = 0;
        while (i < at.size() && ++at[i] == choices[i].size()) at[i++] = 0;
        if (i == at.size()) break;
    }
    notes = saved;
    if (found.empty()) return nullptr;
    std::stable_sort(found.begin(), found.end(), [&](const E& a, const E& b) { for (std::size_t i = 0; i < v.size(); ++i) { const double p = constantValue(partsOf(a)[i]->args[1], env).value_or(0), q = constantValue(partsOf(b)[i]->args[1], env).value_or(0); if (!near(p, q)) return p < q; } return false; });
    return logical(Op::Or, found);
}
namespace {
// Segno di una forma quadratica dai minori: 1 definita positiva, -1 negativa, 2 indefinita, 0 non decide.
int definite(Machine& m, const std::vector<std::vector<E>>& h) {
    const auto det = [&](std::size_t n) { std::vector<E> r; for (std::size_t i = 0; i < n; ++i) r.push_back(list(std::vector<E>(h[i].begin(), h[i].begin() + static_cast<std::ptrdiff_t>(n)))); return n == 1 ? h[0][0] : m.determinant(list(r)); };
    std::vector<int> s;
    for (std::size_t n = 1; n <= h.size(); ++n) { const Sign q = m.sign(det(n)); if (q == Sign::Unknown || q == Sign::Undefined) return 0; s.push_back(static_cast<int>(q)); }
    bool positive = true, negative = true;
    for (std::size_t i = 0; i < s.size(); ++i) { positive = positive && s[i] > 0; negative = negative && s[i] == (i % 2 ? 1 : -1); }
    if (positive) return 1;
    if (negative) return -1;
    return s.back() != 0 ? 2 : 0;                             // determinante non nullo e ne' l'una ne' l'altra
}
} // namespace
E Machine::criticalPoints(const E& f, const std::vector<std::string>& v) {
    if (v.size() < 2 || v.size() > 3) throw Failure{"Argument ERROR: critical vuole due o tre variabili"};
    std::vector<std::string> names;
    collectVars(f, names);
    for (const auto& n : names) if (std::find(v.begin(), v.end(), n) == v.end()) throw Refusal{"Punti critici con parametri: non disponibile"};
    const E g = gradient(f, v), H = [&] { const auto t = trail; const E h = hessian(f, v); trail = t; return h; }();
    trail.back().link = Link::Fact;
    std::vector<E> equations = g->args[0]->args;
    std::vector<E> system_;
    for (const E& e : equations) system_.push_back(rel("=", e, num(0)));
    E curve;
    const E points = polynomialPoints(equations, v, &curve);
    if (curve) details.push_back({Link::Item, "Una curva intera di punti critici", text(rel("=", tidy(curve), num(0))), {}, "qui l'hessiana non basta a dire di che tipo sono"});
    if (!points && !curve) throw Message{"Nessun punto critico", ""};
    if (points) told("Gradiente nullo", logical(Op::And, system_), "", points);
    told("Hessiana", H);
    const std::string z = v.size() == 2 ? "z" : "w";
    if (points) for (const E& p : branchesOf(points)) {
        const std::vector<E> c = partsOf(p);
        const auto here = [&](E e) { for (std::size_t i = 0; i < v.size(); ++i) e = substitute(e, v[i], c[i]->args[1]); return e; };
        const bool approximate = contains(p, Op::Dec);
        std::vector<Need> list_;
        needs(here(f), list_);
        if (std::any_of(list_.begin(), list_.end(), [&](const Need& n) { const Sign s = sign(n.u); return s == Sign::Undefined || (s == Sign::Zero && n.kind != Need::Kind::NonNegative) || (s == Sign::Negative && n.kind != Need::Kind::NonZero); })) continue;     // fuori dal dominio
        const E value_ = simplest(here(f));
        std::vector<std::vector<E>> h;
        for (const E& r : H->args) { h.emplace_back(); for (const E& e : r->args) h.back().push_back(simplest(here(e))); }
        const int kind = cas::definite(*this, h);
        std::vector<E> rows;
        for (const auto& r : h) rows.push_back(list(r));
        const E d = determinant(list(rows));
        std::string title = kind == 1 ? "Minimo relativo" : kind == -1 ? "Massimo relativo" : kind == 2 ? "Punto di sella" : "", why = "hessiana: det=" + human(d);
        if (v.size() == 2 && kind && kind != 2) why += ", " + human(h[0][0]) + (kind == 1 ? ">0" : "<0") + " in alto a sinistra";
        // valori vicini: due segni diversi bastano a dire «sella»
        std::vector<double> at;
        for (const E& q : c) at.push_back(constantValue(q->args[1], env).value_or(0));
        const auto f0 = constantValue(value_, env);
        int above = 0, below = 0;
        for (double r : {0.03, 0.01}) for (int i = 0; i < 72; ++i) {
            Env e = env;
            const double t = 2 * Pi * i / 72 + 0.01, s = v.size() == 2 ? 0 : (i % 6 - 2.5) * 0.4;
            e.set(v[0], at[0] + r * std::cos(t) * std::cos(s)); e.set(v[1], at[1] + r * std::sin(t) * std::cos(s));
            if (v.size() == 3) e.set(v[2], at[2] + r * std::sin(s));
            const Value q = evaluate(f, e);
            if (!q.ok() || !f0) continue;
            const double gap = q.real() - *f0;
            if (std::abs(gap) <= 32 * q.error + 1e-13 * (1 + std::abs(*f0))) continue;
            ++(gap > 0 ? above : below);
        }
        if ((kind == 1 && below) || (kind == -1 && above) || (kind == 2 && !(above && below))) throw kUnverified;
        if (!kind) {
            if (above && below) { title = "Punto di sella"; why += ": non decide, ma vicino al punto f prende valori maggiori e minori"; }
            else { title = "Punto critico non classificato"; why += ": non decide; nei punti provati l\xC3\xAC vicino f \xC3\xA8 sempre " + std::string(above ? "maggiore" : "minore") + " o uguale"; }
        }
        std::vector<E> shown = c;
        shown.push_back(rel(approximate || contains(value_, Op::Dec) ? Approx : "=", var(z), value_));
        details.push_back({Link::Item, title, text(logical(Op::And, shown)), {}, why});
        told(title, logical(Op::And, shown), why);
    }
    if (details.empty()) throw Message{"Nessun punto critico", ""};
    if (!points) { toldLast("Punti critici", nullptr, "tutti sulla curva"); throw Message{"Punti critici: tutti quelli della curva " + human(rel("=", tidy(curve), num(0))), ""}; }
    if (curve) note("anche tutti i punti di " + human(rel("=", tidy(curve), num(0))));
    toldLast("Punti critici", points);
    return points;
}

// ---------------------------------------------------------------- moltiplicatori di Lagrange
E Machine::lagrange(const E& f, const E& constraint, const std::vector<std::string>& v) {
    if (v.size() < 2 || v.size() > 3) throw Failure{"Argument ERROR: lagrange vuole due o tre variabili"};
    if (constraint->op == Op::Rel && constraint->text != "=") throw Failure{"Argument ERROR: il vincolo \xC3\xA8 un'equazione", constraint->pos, constraint->len};
    const E g = simplest(constraint->op == Op::Rel ? sub(constraint->args[0], constraint->args[1]) : constraint);
    std::vector<std::string> names;
    collectVars(add({f, g}), names);
    for (const auto& n : names) if (std::find(v.begin(), v.end(), n) == v.end()) throw Refusal{"Moltiplicatori di Lagrange con parametri: non disponibile"};
    told("Funzione", f, "vincolo: " + human(rel("=", g, num(0))));
    std::vector<E> df, dg;
    for (const auto& x : v) { df.push_back(partial(f, x)); dg.push_back(partial(g, x)); }
    told("Gradiente della funzione", row(df));
    told("Gradiente del vincolo", row(dg));
    // ∇f = λ∇g: i due gradienti sono paralleli
    std::vector<E> equations{g};
    for (std::size_t i = 0; i < v.size(); ++i) for (std::size_t j = 0; j < i; ++j) { const E e = simplest(sub(mul({df[j], dg[i]}), mul({df[i], dg[j]}))); if (!isNum(e, 0)) equations.push_back(e); }
    if (equations.size() == 1) throw Message{"La funzione \xC3\xA8 costante sul vincolo", ""};
    {
        std::vector<E> s;
        for (const E& e : equations) s.push_back(rel("=", e, num(0)));
        told("I due gradienti devono essere paralleli: si elimina il moltiplicatore", logical(Op::And, s), "insieme al vincolo");
    }
    const E points = polynomialPoints(equations, v, nullptr);
    if (!points) throw Message{"Nessun punto: il sistema non ha soluzioni reali", ""};
    // vincolo limitato: la parte di grado massimo non si annulla in nessuna direzione
    bool closed = true;
    for (const auto& x : v) closed = closed && isPolynomial(g, x);
    if (closed)
        for (int i = 0; i < 720 && closed; ++i) {
            if (i % 64 == 0) Job::checkpoint();
            double before = 0, sign_ = 0;
            for (double r : {1e3, 1e5}) {
                Env e = env;
                const double t = 2 * Pi * i / 720 + 0.0007, s = v.size() == 2 ? 0 : (i % 19 - 9) / 9.0 * 1.5;
                e.set(v[0], r * std::cos(t) * std::cos(s)); e.set(v[1], r * std::sin(t) * std::cos(s));
                if (v.size() == 3) e.set(v[2], r * std::sin(s));
                const Value q = evaluate(g, e);
                closed = closed && q.ok() && std::abs(q.real()) > 1e2 * std::abs(before) && std::abs(q.real()) > 1 && (sign_ == 0 || (q.real() > 0) == (sign_ > 0));
                before = q.real();
                sign_ = q.real();
            }
        }
    // gli assi e le bisettrici, dove una forma come (x−y)² si annulla
    if (closed) for (const auto& [a, b, c] : {std::tuple{1, 0, 0}, std::tuple{0, 1, 0}, std::tuple{0, 0, 1}, std::tuple{1, 1, 0}, std::tuple{1, -1, 0}, std::tuple{1, 0, 1}, std::tuple{1, 0, -1}, std::tuple{0, 1, 1}, std::tuple{0, 1, -1}}) {
        if (v.size() == 2 && c) continue;
        Env e = env;
        e.set(v[0], a * 1e4); e.set(v[1], b * 1e4);
        if (v.size() == 3) e.set(v[2], c * 1e4);
        const Value q = evaluate(g, e);
        closed = closed && q.ok() && std::abs(q.real()) > 1e6;
    }
    struct Found { E point, value; double at; E lambda; bool singular; };
    std::vector<Found> found;
    for (const E& p : branchesOf(points)) {
        const std::vector<E> c = partsOf(p);
        const auto here = [&](E e) { for (std::size_t i = 0; i < v.size(); ++i) e = substitute(e, v[i], c[i]->args[1]); return e; };
        const E value_ = simplest(here(f));
        const auto w = constantValue(value_, env);
        if (!w) continue;
        // λ da una componente in cui il gradiente del vincolo non e' nullo; poi si controlla in tutte
        E lambda;
        bool singular = true;
        for (std::size_t i = 0; i < v.size(); ++i) { const E q = simplest(here(dg[i])); const auto n = constantValue(q, env); if (!n || std::abs(*n) < 1e-9) continue; singular = false; if (!lambda) lambda = simplest(mul({here(df[i]), inv(q)})); }
        if (!singular) for (std::size_t i = 0; i < v.size(); ++i) { const auto a = constantValue(here(df[i]), env), b = constantValue(mul({lambda, here(dg[i])}), env); if (!a || !b || std::abs(*a - *b) > 1e-6 * (1 + std::abs(*a))) throw kUnverified; }
        found.push_back({p, value_, *w, lambda, singular});
    }
    if (found.empty()) throw Refusal{"Nessun punto in cui la funzione ha un valore"};
    double lo = found[0].at, hi = lo;
    for (const Found& q : found) { lo = std::min(lo, q.at); hi = std::max(hi, q.at); }
    // valori lungo il vincolo: nessuno deve uscire da [lo, hi] se il vincolo e' limitato
    if (closed && v.size() == 2)
        for (int i = -40; i <= 40; ++i) {
            Env e = env;
            const double span = 1 + 2 * std::max(1.0, std::abs(constantValue(partsOf(found[0].point)[0]->args[1], env).value_or(1)));
            e.set(v[0], span * i / 40.0);
            for (double y : findRoots(g, v[1], -50, 50, e, 400)) { e.set(v[1], y); const Value q = evaluate(f, e); if (q.ok() && (q.real() > hi + 1e-6 * (1 + std::abs(hi)) || q.real() < lo - 1e-6 * (1 + std::abs(lo)))) throw kUnverified; }
        }
    const std::string z = v.size() == 2 ? "z" : "w";
    for (const Found& q : found) {
        std::vector<E> shown = partsOf(q.point);
        shown.push_back(rel(contains(q.value, Op::Dec) || contains(q.point, Op::Dec) ? Approx : "=", var(z), q.value));
        const std::string title = !closed ? "Punto stazionario sul vincolo" : near(q.at, hi) && near(q.at, lo) ? "Massimo e minimo" : near(q.at, hi) ? "Massimo assoluto sul vincolo" : near(q.at, lo) ? "Minimo assoluto sul vincolo" : "Punto stazionario sul vincolo";
        details.push_back({Link::Item, title, text(logical(Op::And, shown)), {}, q.singular ? "il gradiente del vincolo qui \xC3\xA8 nullo: il metodo non dice niente, il valore si confronta lo stesso" : "moltiplicatore " + human(q.lambda)});
        told(title, logical(Op::And, shown), details.back().note);
    }
    if (!closed) note("vincolo illimitato: massimo e minimo assoluti possono non esistere");
    toldLast("Punti trovati", points, closed ? "il vincolo \xC3\xA8 chiuso e limitato: massimo e minimo sono tra questi valori" : "");
    return points;
}

// ---------------------------------------------------------------- integrali doppi e tripli
// Il primo gruppo (variabile, estremi) e' l'integrale piu' interno.
E Machine::iterated(const E& f, const std::vector<IntegralRange>& ranges) {
    const std::size_t n = ranges.size();
    std::vector<double> lo(n), hi(n);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) if (i != j && ranges[i].x == ranges[j].x) throw Failure{"Argument ERROR: la stessa variabile due volte"};
        for (std::size_t j = 0; j <= i; ++j) if (containsVar(ranges[i].a, ranges[j].x) || containsVar(ranges[i].b, ranges[j].x)) throw Failure{"Argument ERROR: gli estremi di " + ranges[i].x + " contengono una variabile gi\xC3\xA0 integrata"};
    }
    std::vector<std::string> names;
    collectVars(f, names);
    for (const auto& r : ranges) { collectVars(r.a, names); collectVars(r.b, names); }
    bool numeric = true;
    for (const auto& s : names) if (std::none_of(ranges.begin(), ranges.end(), [&](const IntegralRange& r) { return r.x == s; })) numeric = false;
    E shown = f;
    for (const auto& r : ranges) shown = fn("int", {shown, var(r.x), r.a, r.b});
    told("Si parte da", shown, "si comincia dall'integrale pi\xC3\xB9 interno");
    // con i numeri, dal piu' esterno al piu' interno
    const std::function<std::optional<double>(std::size_t, Env&, int)> quadrature = [&](std::size_t k, Env& e, int nodes) -> std::optional<double> {
        const auto a = constantValue(ranges[k].a, e), b = constantValue(ranges[k].b, e);
        if (!a || !b) return std::nullopt;
        static constexpr double X[4] = {0.1834346424956498, 0.5255324099163290, 0.7966664774136267, 0.9602898564975363}, W[4] = {0.3626837833783620, 0.3137066458778873, 0.2223810344533745, 0.1012285362903763};
        double s = 0;
        const double h = (*b - *a) / nodes;
        for (int i = 0; i < nodes; ++i) for (int q = 0; q < 8; ++q) {
            const double t = *a + h * (i + 0.5 + (q % 2 ? 0.5 : -0.5) * X[q / 2]);
            e.set(ranges[k].x, t);
            double v;
            if (k == 0) { const Value w = evaluate(f, e); if (w.state == Value::State::Undefined || !(w.ok() || w.tiny)) return std::nullopt; v = w.tiny ? 0 : w.real(); }
            else { const auto w = quadrature(k - 1, e, nodes); if (!w) return std::nullopt; v = *w; }
            s += W[q / 2] * v * h / 2;
        }
        if (k + 1 == ranges.size()) Job::checkpoint();
        return s;
    };
    std::optional<double> check;
    if (numeric) { Env e = env; const auto a = quadrature(n - 1, e, n == 2 ? 6 : 2), b = quadrature(n - 1, e, n == 2 ? 9 : 3); if (a && b && std::abs(*a - *b) <= 1e-5 * (1 + std::abs(*b))) check = b; }
    // le variabili esterne stanno tra i loro estremi: segni e valori assoluti ne tengono conto
    struct Scope { Machine& m; std::vector<E> conditions; std::vector<std::string> assumed; ~Scope() { m.conditions = conditions; for (const auto& s : assumed) { try { (void)m.ask(G::Purge, {var(s)}); } catch (...) {} } } } scope{*this, conditions, {}};
    const auto suppose = [&](const std::vector<IntegralRange>& order, std::size_t from) {
        conditions = scope.conditions;
        for (const auto& n : scope.assumed) (void)ask(G::Purge, {var(n)});
        scope.assumed.clear();
        for (std::size_t i = from; i < order.size(); ++i) {
            const auto a = constantValue(order[i].a, env), b = constantValue(order[i].b, env);
            if (!a || !b || *a >= *b) continue;
            const E inside = logical(Op::And, {rel(">", var(order[i].x), order[i].a), rel("<", var(order[i].x), order[i].b)});
            conditions.push_back(inside);
            scope.assumed.push_back(order[i].x);
            (void)ask(G::Assume, {inside});
        }
    };
    const auto saved = notes;
    const auto integrate = [&](const std::vector<IntegralRange>& order, bool tell) -> E {
        E now = f;
        for (std::size_t i = 0; i < order.size(); ++i) {
            const E raw = now;
            suppose(order, i + 1);
            now = definite(raw, order[i].x, order[i].a, order[i].b);
            if (contains(now, Op::Dec)) return nullptr;
            if (tell) told(i + 1 < order.size() ? "Si integra in " + order[i].x : "Ultimo integrale, in " + order[i].x, rel("=", fn("int", {raw, var(order[i].x), order[i].a, order[i].b}), now), i + 1 < order.size() ? "le altre lettere sono costanti" : "");
        }
        return now;
    };
    E result;
    const auto start = trail;
    try { result = integrate(ranges, true); } catch (const Refusal&) {}
    if (!result && n == 2 && !containsVar(ranges[0].a, ranges[1].x) && !containsVar(ranges[0].b, ranges[1].x)) {      // rettangolo: l'altro ordine
        trail = start;
        try { result = integrate({ranges[1], ranges[0]}, true); if (result) trail[1].note = "si scambia l'ordine: gli estremi sono costanti"; } catch (const Refusal&) {}
    }
    notes = saved;
    if (!result) {
        trail.clear();
        if (!check) throw Refusal{"Integrale non trovato"};
        note("nessuna primitiva elementare: valore numerico");
        return dec(*check);
    }
    if (check) { const auto v = constantValue(result, env); if (!v || std::abs(*v - *check) > 2e-5 * (1 + std::abs(*check))) throw kUnverified; }
    else if (numeric && !constantValue(result, env)) throw kUnverified;
    toldLast("Risultato", result);
    return result;
}

} // namespace fx::cas
