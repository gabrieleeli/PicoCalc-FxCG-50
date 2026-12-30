// CAS (v1.35.0, CA-89…CA-91): carattere di una serie con il criterio usato, raggio e intervallo delle
// serie di potenze, somma con l'intervallo, serie di Fourier. I passaggi vanno in `trail`.
#include "cas_param.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
using Link = Detail::Link;
const Refusal kUnverified{"Risultato non verificato"};
int infinity(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
std::string shown(const E& e) { return infinity(e) > 0 ? "+\xE2\x88\x9E" : human(e); }
E replaceAll(const E& e, const std::function<E(const E&)>& f) {
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaceAll(c, f));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
E bare(const E& e) { return replaceAll(e, [](const E& n) -> E { return isFn(n, "abs") ? bare(n->args[0]) : nullptr; }); }
} // namespace

// a_k = segno · b_k: le potenze di basi negative con esponente intero in k lasciano b_k con la base
// positiva. Vero se i segni si alternano; se il segno e' sempre lo stesso b_k basta da solo.
bool Machine::alternating(const E& a, const std::string& k, E& b) {
    bool found = false;
    // c^(pk+q) = (c^p)^k · c^q: la base irrazionale (√2/2)^(2k) diventa (1/2)^k
    const E even = replaceAll(tidy(a), [&](const E& e) -> E {
        if (e->op != Op::Pow || containsVar(e->args[0], k) || !containsVar(e->args[1], k)) return nullptr;
        const E at0 = simplest(substitute(e->args[1], k, num(0))), step = simplest(sub(substitute(e->args[1], k, tidy(add({var(k), num(1)}))), e->args[1]));
        std::int64_t p, q;
        if (!rational(step, p, q) || q != 1 || std::abs(p) < 2 || std::abs(p) > 6) return nullptr;
        return mul({power(simplest(power(e->args[0], num(p))), var(k)), power(e->args[0], at0)});
    });
    b = replaceAll(even, [&](const E& e) -> E {
        if (e->op == Op::Pow && !containsVar(e->args[0], k) && containsVar(e->args[1], k) && sign(e->args[0]) == Sign::Negative) {
            const E step = simplest(sub(substitute(e->args[1], k, tidy(add({var(k), num(1)}))), e->args[1]));
            std::int64_t p, q;
            if (!rational(step, p, q) || q != 1) return nullptr;
            found = true;
            const E base = simplest(neg(e->args[0]));
            return isNum(base, 1) ? num(1) : power(base, e->args[1]);
        }
        if (isFn(e, "cos") && env.angle == AngleUnit::Radian && same(tidy(e->args[0]), tidy(mul({var(k), constant("pi")})))) { found = true; return num(1); }
        return nullptr;
    });
    if (!found && same(even, tidy(a))) { b = a; return false; }
    b = simplest(b);
    // davvero solo un segno: |a_k| = |b_k|, e i segni si alternano o restano fermi
    int swaps = 0, keeps = 0;
    double last = 0;
    for (int i = 12; i < 20; ++i) {
        Env e = env;
        e.set(k, i);
        const Value u = evaluate(a, e), v = evaluate(b, e);
        if (!u.ok() || !v.ok() || std::abs(std::abs(u.real()) - std::abs(v.real())) > 1e-9 * std::abs(u.real())) { b = a; return false; }
        const double r = v.real() == 0 ? 0 : u.real() / v.real();
        if (last != 0) ++(r * last < 0 ? swaps : keeps);
        last = r;
    }
    if (swaps && keeps) { b = a; return false; }
    return swaps > 0;
}
// Il limite per k→∞, senza messaggi: nullptr se non c'e' o non si sa (none: non c'e').
E Machine::tail(const E& f, const std::string& k, bool* none) {
    const auto saved = notes;
    E v;
    if (none) *none = false;
    try { v = containsVar(f, k) ? limit(f, k, constant("inf"), 0) : simplest(f); }
    catch (const Message&) { if (none) *none = true; }
    catch (const Refusal&) {}
    notes = saved;
    if (v && !infinity(v) && (contains(v, Op::Const, "inf") || contains(v, Op::Const, "uinf") || !constantValue(v, env))) return nullptr;   // «1/∞!» non e' un limite
    return v;
}

// 1 converge assolutamente, 2 converge ma non assolutamente, -1 diverge; lancia Refusal se nessun criterio
// decide. why: il criterio con il suo limite.
int Machine::character(const E& term, const std::string& k, std::string& why) {
    const E a = tidy(term), K = var(k), next = tidy(add({K, num(1)}));
    std::vector<std::string> names;
    collectVars(a, names);
    for (const auto& n : names) if (n != k) throw Refusal{"Serie con parametri: radius per una serie di potenze"};
    const auto at = [&](const E& f, double x) { Env e = env; e.set(k, x); return evaluate(f, e); };
    int lives = 0;
    for (int i = 40; i < 60; ++i) lives += at(a, i).state != Value::State::Undefined;
    if (lives < 20) throw Message{"I termini non esistono per ogni k", ""};
    if (isNum(a, 0)) { why = "tutti i termini sono zero"; return 1; }
    E b;
    const bool alternate = alternating(a, k, b);
    // ---- termine generale
    bool none = false;
    const E t = tail(b, k, &none);
    if (t) told("Termine generale", rel("=", fn("limit", {b, K, constant("inf")}), t), alternate ? "in valore assoluto" : "");
    if (none || (t && !isNum(t, 0))) {
        why = none ? "il termine generale non ha limite" : std::string("il termine generale ") + (alternate ? "in valore assoluto " : "") + "tende a " + shown(t) + ", non a 0";
        // con i numeri: i termini non scendono verso zero
        const auto top = [&](int from) { double m = 0; for (int i = from; i < from + 40; ++i) { const Value v = at(b, i); if (v.ok()) m = std::max(m, std::abs(v.real())); else if (v.state == Value::State::Unknown && !v.tiny) m = HUGE_VAL; } return m; };
        const double early = top(300), late = top(30000);
        const double goal = t && !infinity(t) ? std::abs(constantValue(t, env).value_or(HUGE_VAL)) : 0;
        if (late < 1e-9 || (goal > 0 ? std::abs(late - goal) > 0.2 * goal : std::isfinite(late) && late < 0.9 * early)) throw kUnverified;
        return -1;
    }
    // ---- rapporto
    const E ratio = attempt(G::Simplify, {mul({substitute(b, k, next), inv(b)})});
    if (ratio && readable(ratio)) {
        const E q = tidy(ratio);
        if (!containsVar(q, k)) {
            const Sign s = sign(sub(fn("abs", {q}), num(1)));
            const std::string r = human(alternate ? tidy(neg(q)) : q);
            if (s == Sign::Negative || s == Sign::Positive || s == Sign::Zero) { why = "serie geometrica di ragione " + r; told("Serie geometrica: il rapporto tra due termini \xC3\xA8 sempre lo stesso", rel("=", mul({substitute(b, k, next), inv(b)}), q)); return s == Sign::Negative ? 1 : -1; }
        }
        const E L = tail(simplest(fn("abs", {q})), k);
        if (L) {
            told("Criterio del rapporto", rel("=", fn("limit", {fn("abs", {q}), K, constant("inf")}), L), isNum(L, 1) ? "vale 1: non decide" : "");
            const Sign s = infinity(L) > 0 ? Sign::Positive : sign(sub(L, num(1)));
            if (s == Sign::Negative) { why = "criterio del rapporto: limite " + shown(L) + "<1"; return 1; }
            if (s == Sign::Positive) { why = "criterio del rapporto: limite " + shown(L) + ">1"; return -1; }
        }
    }
    // ---- radice: per termini che sono potenze di esponente k
    if (contains(b, Op::Pow)) {
        const E r = attempt(G::Simplify, {power(constant("e"), mul({fn("ln", {fn("abs", {b})}), inv(K)}))});
        const E L = r && readable(r) ? tail(tidy(r), k) : nullptr;
        if (L) {
            const Sign s = infinity(L) > 0 ? Sign::Positive : sign(sub(L, num(1)));
            told("Criterio della radice k-esima", rel("=", fn("limit", {tidy(r), K, constant("inf")}), L), s == Sign::Zero ? "vale 1: non decide" : "");
            if (s == Sign::Negative) { why = "criterio della radice: limite " + shown(L) + "<1"; return 1; }
            if (s == Sign::Positive) { why = "criterio della radice: limite " + shown(L) + ">1"; return -1; }
        }
    }
    // ---- confronto asintotico con c/k^p: p = −lim ln|b|/ln k
    int sizes = 0;                                            // carattere di Σ|b_k|
    std::string compare_;
    // un seno o un coseno limitato: |b_k| ≤ la stessa cosa con 1 al loro posto
    const E bounded = replaceAll(b, [&](const E& e) -> E { return (isFn(e, "sin") || isFn(e, "cos")) && containsVar(e, k) && !tail(e, k) ? num(1) : nullptr; });
    const bool majorant = !same(bounded, b);
    const E positive = simplest(majorant ? bounded : b);
    const E slope_ = tail(simplest(mul({fn("ln", {fn("abs", {positive})}), inv(fn("ln", {K}))})), k);
    if (slope_ && !infinity(slope_)) {
        const E p = simplest(neg(slope_));
        const Sign s = sign(sub(p, num(1)));
        const E c = s == Sign::Zero ? tail(simplest(mul({K, fn("abs", {positive})})), k) : tail(simplest(mul({power(K, p), fn("abs", {positive})})), k);
        if (s == Sign::Positive) { sizes = 1; compare_ = "confronto con 1/k^" + (p->op == Op::Num ? human(p) : "(" + human(p) + ")") + ", che converge (esponente maggiore di 1)"; }
        else if (sign(p) != Sign::Positive && s == Sign::Negative && !majorant) { sizes = -1; compare_ = "confronto con la serie armonica 1/k, che diverge: k per il termine tende a \xE2\x88\x9E"; }
        else if (s == Sign::Negative && !majorant) { sizes = -1; compare_ = "confronto con 1/k^" + (p->op == Op::Num ? human(p) : "(" + human(p) + ")") + ", che diverge (esponente non maggiore di 1)"; }
        else if (s == Sign::Zero && c && !isNum(c, 0) && !majorant) { sizes = -1; compare_ = "confronto con la serie armonica 1/k, che diverge"; }
        if (sizes) told(majorant ? "Confronto: seni e coseni valgono al pi\xC3\xB9 1" : "Confronto asintotico con c/k^p", c && !infinity(c) ? rel("=", fn("limit", {mul({s == Sign::Zero ? K : power(K, p), fn("abs", {positive})}), K, constant("inf")}), c) : rel("=", var("p"), p), "p=" + human(p));
    } else if (slope_ && infinity(slope_) < 0) { sizes = 1; compare_ = "i termini scendono pi\xC3\xB9 in fretta di ogni potenza di k"; }
    // ---- integrale: 1/(k ln k)
    if (!sizes && !majorant) {
        const E size_ = simplest(fn("abs", {b}));
        double from = 0;
        bool falls = true;
        for (int i = 3; i < 400; i = i * 5 / 4 + 1) { const Value u = at(size_, i), v = at(size_, i + 1); if (!u.ok() || !v.ok() || v.real() > u.real()) { from = i + 1; falls = i < 60; } }
        const auto saved = notes;
        try {
            const E F = primitive(bare(size_), k), L = falls ? tail(F, k) : nullptr;
            const Value start = at(F, std::max(3.0, from));
            if (L && start.ok()) {
                sizes = infinity(L) ? -1 : 1;
                compare_ = std::string("criterio dell'integrale: la primitiva ") + (infinity(L) ? "tende a \xE2\x88\x9E" : "ha limite finito");
                told("Criterio dell'integrale: la funzione \xC3\xA8 positiva e decrescente", rel("=", fn("int", {bare(size_), K}), F), "per k\xE2\x86\x92\xE2\x88\x9E la primitiva tende a " + shown(L));
            }
        } catch (const Refusal&) {} catch (const Message&) {}
        notes = saved;
    }
    if (sizes == 1) { why = compare_; return 1; }
    // segno costante da un certo punto in poi?
    int plus = 0, minus = 0;
    for (int i = 50; i < 250; ++i) { const Value v = at(b, i); if (v.ok()) ++(v.real() > 0 ? plus : minus); }
    if (sizes == -1 && !alternate) { if (plus && minus) throw Refusal{"Carattere della serie non determinato"}; why = compare_; return -1; }
    // ---- Leibniz: segni alterni, |b_k| decrescente verso zero
    if (alternate && t && isNum(t, 0)) {
        const E size_ = simplest(bare(b));
        bool falls = false;
        const auto saved = notes;
        try {
            const E d = derivative(size_, k, 1), relation = rel("<", (plus ? d : neg(d)), num(0));
            const E where = inequality(relation, k);
            for (const E& p : where->op == Op::Or ? where->args : std::vector<E>{where}) falls = falls || (p->op == Op::Rel && (p->text == ">" || p->text == GreaterEqual || (p->text == NotEqual && where->op != Op::And)));
            if (where->op == Op::And) falls = falls || std::all_of(where->args.begin(), where->args.end(), [](const E& q) { return q->text == NotEqual; });
        } catch (const Message& w) { falls = w.text.find("Vera") == 0; } catch (const Refusal&) {}
        notes = saved;
        for (int i = 200; falls && i < 400; ++i) { const Value u = at(size_, i), v = at(size_, i + 1); if (u.ok() && v.ok() && std::abs(v.real()) > std::abs(u.real()) * (1 + 1e-12)) falls = false; }
        if (falls) {
            told("Criterio di Leibniz: segni alterni, valori assoluti che decrescono verso 0", size_, sizes == -1 ? "in valore assoluto invece diverge: " + compare_ : "");
            why = "criterio di Leibniz" + (sizes == -1 ? "; in valore assoluto diverge (" + compare_ + ")" : std::string());
            return sizes == -1 ? 2 : 3;
        }
    }
    throw Refusal{"Carattere della serie non determinato: nessun criterio decide"};
}
E Machine::converges(const E& term, const std::string& k) {
    told("Serie di termine generale", term);
    std::string why;
    const int c = character(term, k, why);
    // con le somme parziali: 200, 400, 800 termini
    double s[3] = {0, 0, 0}, sum_ = 0;
    bool ok = true;
    Env e = env;
    for (int i = 1, q = 0; i <= 800 && ok; ++i) { if (i % 64 == 0) Job::checkpoint(); e.set(k, i + 2); const Value v = evaluate(term, e); if (v.ok()) sum_ += v.real(); else if (!v.tiny && i > 1 && v.state == Value::State::Undefined) ok = false; if (i == 200 << q) s[q++] = sum_; }
    if (ok && std::isfinite(sum_) && c > 0 && std::abs(s[2] - s[1]) > 1.05 * std::abs(s[1] - s[0]) + 1e-6 * (1 + std::abs(s[2])) + 0.05) throw kUnverified;
    note(why);
    if (c > 0) {
        const auto saved = notes;
        try {                                                 // la somma, se ha una forma chiusa
            const Value first = [&] { Env w = env; w.set(k, 0); return evaluate(term, w); }();
            const E from = num(first.ok() ? 0 : 1), v = sum(term, k, from, constant("inf"), false);
            notes = saved;
            if (elementary(v)) note("somma per k da " + text(from) + ": " + human(v));
        } catch (const Message&) { notes = saved; } catch (const Refusal&) { notes = saved; } catch (const Failure&) { notes = saved; }
    }
    const char* const said[] = {"La serie diverge", "", "La serie converge assolutamente", "La serie converge, ma non assolutamente", "La serie converge"};
    toldLast(said[c + 1], nullptr, why);
    throw Message{said[c + 1], ""};
}

// ---------------------------------------------------------------- serie di potenze
// Σ a_k(x): il limite del rapporto e' |u(x)|·V; la serie converge dove vale meno di 1, e agli estremi si
// guarda la serie numerica. all: per ogni x. Restituisce l'insieme (nullptr con all).
E Machine::powerInterval(const E& term, const std::string& k, const std::string& x, bool& all, std::vector<std::string>& remarks) {
    const Refusal none{"Non \xC3\xA8 una serie di potenze riconosciuta"};
    const E K = var(k), next = tidy(add({K, num(1)}));
    all = false;
    if (!containsVar(term, x)) throw none;
    const E raw = attempt(G::Simplify, {mul({substitute(term, k, next), inv(term)})});
    if (!raw || !readable(raw)) throw none;
    const E r = tidy(raw), u = simplest(substitute(r, k, num(3)));
    // r(x,k) = u(x)·v(k)
    E v;
    for (const E& x0 : {inv(num(2)), num(3), num(5)}) {
        const E a = simplest(substitute(r, x, x0)), b = simplest(substitute(u, x, x0));
        if (!readable(a) || !readable(b) || isNum(b, 0) || !constantValue(b, env)) continue;
        v = simplest(mul({a, inv(b)}));
        break;
    }
    if (!v || containsVar(v, x) || !verified(r, mul({u, v}), true)) throw none;
    const E V = tail(simplest(fn("abs", {v})), k);
    if (!V) throw Refusal{"Raggio di convergenza non trovato"};
    const E size_ = infinity(V) ? V : simplest(mul({fn("abs", {u}), V}));
    told("Criterio del rapporto", rel("=", fn("limit", {fn("abs", {r}), K, constant("inf")}), infinity(V) ? V : size_), "la serie converge dove vale meno di 1");
    // centro: dove u(x) si annulla
    const Roots c = solve(u, num(0), x);
    if (isNum(V, 0)) { all = true; return nullptr; }
    if (c.list.size() != 1 || c.list[0].approximate || c.numeric) throw none;
    if (infinity(V)) { remarks.push_back("raggio 0"); return rel("=", var(x), c.list[0].value); }
    const auto saved = notes;
    E inside;
    try { inside = inequality(rel("<", size_, num(1)), x); } catch (const Message& m) { notes = saved; if (m.text.find("Vera") == 0) { all = true; return nullptr; } throw none; }
    notes = saved;
    if (inside->op != Op::And || inside->args.size() != 2) throw none;
    const E lo = inside->args[0]->args[0], hi = inside->args[1]->args[1];
    const E R = simplest(mul({sub(hi, lo), inv(num(2))})), center = simplest(mul({add({hi, lo}), inv(num(2))}));
    if (!zero(sub(center, c.list[0].value))) throw kUnverified;
    remarks.push_back("raggio " + human(R) + ", centro " + human(center));
    told("Raggio di convergenza", rel("=", var("R"), R), "centro " + human(center));
    bool in[2] = {false, false};
    for (int side : {0, 1}) {
        const E at = side ? hi : lo, here = simplest(substitute(term, x, at));
        std::string why;
        const auto keep = trail;
        int kind;
        try { kind = character(here, k, why); } catch (const Refusal&) { throw Refusal{"Carattere della serie in " + x + "=" + human(at) + " non determinato"}; }
        trail = keep;
        notes = saved;
        in[side] = kind > 0;
        told("Estremo " + x + "=" + human(at), here, std::string(kind > 0 ? kind == 1 ? "converge assolutamente: " : "converge: " : "diverge: ") + why);
        remarks.push_back("in " + x + "=" + human(at) + (kind > 0 ? " converge: " : " diverge: ") + why);
    }
    return logical(Op::And, {rel(in[0] ? LessEqual : "<", lo, var(x)), rel(in[1] ? LessEqual : "<", var(x), hi)});
}
E Machine::radius(const E& term, const std::string& k, const std::string& x) {
    told("Serie di potenze di termine generale", term);
    bool all = false;
    std::vector<std::string> remarks;
    const E set = powerInterval(term, k, x, all, remarks);
    for (const auto& r : remarks) note(r);
    if (all) { toldLast("Converge per ogni " + x + " reale", nullptr, "raggio \xE2\x88\x9E"); throw Message{"Converge per ogni " + x + " reale: raggio \xE2\x88\x9E", ""}; }
    toldLast(set->op == Op::Rel ? "Converge solo nel centro" : "Intervallo di convergenza", set);
    return set;
}
// Σ per k da `from` a ∞ con una lettera: la forma chiusa, vera solo nell'intervallo di convergenza.
E Machine::powerSum(const E& term, const std::string& k, const E& from, const std::string& x) {
    const Refusal none{"Nessuna forma chiusa trovata per la somma"};
    const auto start = constantValue(from, env);
    if (!start) throw none;
    bool all = false;
    std::vector<std::string> remarks;
    const E set = powerInterval(term, k, x, all, remarks);
    const E raw = ask(G::Sum, {term, var(k), from, constant("inf")});
    if (!raw || !elementary(raw)) { note(all ? "converge per ogni " + x : "converge per " + human(set)); throw none; }
    // Giac scrive ln|1−x|, sin|x|/|x|: nell'intervallo si toglie il valore assoluto, se i valori restano
    const auto partial = [&](double v, double& out) {
        Env e = env;
        e.set(x, v);
        double s = 0, last = 1;
        for (int i = 0; i < 900; ++i) { if (i % 64 == 0) Job::checkpoint(); e.set(k, *start + i); const Value t = evaluate(term, e); if (!t.ok()) { if (i > 15 && std::abs(last) < 1e-12) break; if (t.tiny) continue; return false; } last = t.real(); s += last; if (i > 40 && std::abs(last) < 1e-18) break; }
        out = s;
        return std::abs(last) < 1e-12;
    };
    const double lo = all ? -4 : constantValue(set->args[0]->args[0], env).value_or(0), hi = all ? 4 : constantValue(set->args[1]->args[1], env).value_or(0);
    const auto agrees = [&](const E& f) {
        int good = 0;
        for (int i = 1; i < 16; ++i) {
            const double v = lo + (hi - lo) * (0.07 + 0.86 * (i + 0.137) / 16);
            double s;
            if (!partial(v, s)) continue;
            Env e = env;
            e.set(x, v);
            const Value w = evaluate(f, e);
            if (!w.ok() || std::abs(w.real() - s) > 1e-8 * (1 + std::abs(s)) + 64 * w.error) return false;
            ++good;
        }
        return good >= 8;
    };
    // |u| secondo il segno di u al centro, e i denominatori negativi con il segno davanti: 1/(1−x)
    Env mid = env;
    mid.set(x, lo + (hi - lo) * 0.5371);
    const std::function<E(const E&)> open = [&](const E& q) -> E {
        if (q->args.empty()) return q;
        std::vector<E> v;
        for (const E& c : q->args) v.push_back(open(c));
        const auto flipped = [&](const E& u) { std::vector<E> t; for (auto it = u->args.rbegin(); it != u->args.rend(); ++it) t.push_back(tidy(neg(*it))); return add(t); };
        if (isFn(q, "abs")) { const Value w = evaluate(v[0], mid); if (w.ok()) return w.real() >= 0 ? v[0] : v[0]->op == Op::Add ? flipped(v[0]) : neg(v[0]); }
        std::int64_t p, d;
        if (q->op == Op::Pow && v[0]->op == Op::Add && rational(v[1], p, d) && d == 1 && p < 0) { const Value w = evaluate(v[0], mid); if (w.ok() && w.real() < 0) { const E r = power(flipped(v[0]), v[1]); return p % 2 ? neg(r) : r; } }
        return std::make_shared<Expr>(q->op, q->text, std::move(v));
    };
    E best_;
    for (const E& c : {open(raw), raw, bare(raw)}) for (const E& f : {tidy(c), simplest(c), attempt(G::Factor, {c}) ? tidy(attempt(G::Factor, {c})) : tidy(c)}) {
        if (!readable(f) || (best_ && (weight(f) >= weight(best_) || (contains(f, Op::Fn, "abs") && !contains(best_, Op::Fn, "abs")))) || !agrees(f)) continue;
        best_ = f;
    }
    if (!best_) throw kUnverified;
    // agli estremi compresi la formula vale per continuita' (Abel): deve esistere
    if (!all && set->op == Op::And) for (int side : {0, 1}) {
        const E& r = set->args[static_cast<std::size_t>(side)];
        if (r->text != LessEqual) continue;
        const auto saved = notes;
        E v;
        try { v = limit(best_, x, r->args[side ? 1 : 0], side ? -1 : 1); } catch (const Message&) {} catch (const Refusal&) {}
        notes = saved;
        if (!v || infinity(v)) throw kUnverified;
        if (!constantValue(substitute(best_, x, r->args[side ? 1 : 0]), env)) note("in " + x + "=" + human(r->args[side ? 1 : 0]) + " la somma \xC3\xA8 " + human(v));
    }
    {   // il centro, dove la formula puo' avere uno zero al denominatore
        const E at = all ? num(0) : set->op == Op::And ? simplest(mul({add({set->args[0]->args[0], set->args[1]->args[1]}), inv(num(2))})) : num(0);
        double s;
        if (!constantValue(substitute(best_, x, at), env)) {
            const auto saved = notes;
            E v;
            try { v = limit(best_, x, at, 0); } catch (const Message&) {} catch (const Refusal&) {}
            notes = saved;
            const auto w = v ? constantValue(v, env) : std::nullopt;
            s = 0;                                           // nel centro restano solo i primi termini
            for (int i = 0; i < 4; ++i) s += constantValue(substitute(simplest(substitute(term, k, simplest(add({from, num(i)})))), x, at), env).value_or(HUGE_VAL);
            if (!w || std::abs(*w - s) > 1e-9 * (1 + std::abs(s))) throw kUnverified;
            note("in " + x + "=" + human(at) + " la somma \xC3\xA8 " + human(v));
        }
    }
    note(all ? "per ogni " + x + " reale" : "per " + human(set));
    return best_;
}

// ---------------------------------------------------------------- serie di Fourier
E Machine::fourierSeries(const E& f, const std::string& x, const E& a, const E& b) {
    if (env.angle != AngleUnit::Radian) throw Refusal{"Serie di Fourier: serve Angle Rad"};
    const auto lo = constantValue(a, env), hi = constantValue(b, env);
    if (!lo || !hi || *lo >= *hi) throw Failure{"Argument ERROR: fourier(f,x,a,b) vuole un intervallo, il periodo"};
    std::vector<std::string> names;
    collectVars(f, names);
    for (const auto& n : names) if (n != x) throw Refusal{"Serie di Fourier con parametri: non disponibile"};
    const std::string n = x == "n" ? "m" : "n";
    const E N = var(n), X = var(x), T = simplest(sub(b, a)), w = simplest(mul({num(2), constant("pi"), inv(T)})), front = simplest(mul({num(2), inv(T)}));
    told("Funzione su un periodo", f, "da " + human(a) + " a " + human(b) + ", periodo " + human(T) + ", pulsazione " + human(w));
    // ---- tratti: valori assoluti, segni e tratti si aprono nei loro confini
    const auto parts = segments(f, x, a, b, "Serie di Fourier");
    // cos(nπ) = (−1)^n, sin(nπ) = 0, e i loro multipli interi
    const auto whole = [&](const E& e) {
        return simplest(replaceAll(e, [&](const E& q) -> E {
            if (!isFn(q, "sin") && !isFn(q, "cos")) return nullptr;
            // argomento π(αn+β) con α e β interi
            const E m = tidy(mul({q->args[0], inv(constant("pi"))})), beta = simplest(substitute(m, n, num(0))), alpha = simplest(sub(substitute(m, n, num(1)), beta));
            std::int64_t p, d, c, h;
            if (!rational(alpha, p, d) || d != 1 || !rational(beta, c, h) || h != 1 || !zero(sub(m, add({mul({alpha, N}), beta})))) return nullptr;
            if (isFn(q, "sin")) return num(0);
            return p % 2 ? c % 2 ? neg(power(num(-1), N)) : power(num(-1), N) : num(c % 2 ? -1 : 1);
        }));
    };
    const auto quadrature = [&](const E& g) {               // Σ dei tratti, con i numeri; g contiene gia' n
        double s = 0;
        for (const Segment& p : parts) { const Quadrature q = integrateNumeric(substitute(g, "w_f", p.g), x, constantValue(p.from, env).value_or(0), constantValue(p.to, env).value_or(0), env); if (!q.converged) throw kUnverified; s += q.value; }
        return s;
    };
    const auto agree = [&](const E& p, const E& q) {         // uguali per n intero
        for (int i = 1; i <= 14; ++i) { Env e = env; e.set(n, i); const Value u = evaluate(p, e), v = evaluate(q, e); if (u.ok() && (!v.ok() || std::abs(u.real() - v.real()) > 1e-9 * (1 + std::abs(u.real())))) return false; }
        return true;
    };
    const auto coefficient = [&](const E& wave) -> E {      // (2/T) ∫ f·wave
        std::vector<E> s;
        for (const Segment& p : parts) {
            if (isNum(p.g, 0)) continue;
            const E F = primitive(simplest(mul({p.g, wave})), x);
            s.push_back(sub(substitute(F, x, p.to), substitute(F, x, p.from)));
        }
        if (s.empty()) return num(0);
        // (−1)^n come una lettera: i conti restano razionali e si raccolgono
        const E r0 = whole(mul({front, add(s)})), sign_ = power(num(-1), N);
        const E m = attempt(G::Simplify, {replaceAll(r0, [&](const E& q) -> E { return same(q, sign_) ? var("w_s") : nullptr; })});
        const E r1 = m && readable(m) ? tidy(substitute(tidy(m), "w_s", sign_)) : r0, r = isNum(r1, 0) || (weight(r1) < weight(r0) && agree(r0, r1)) ? r1 : r0;
        const E mg = attempt(G::Factor, {replaceAll(r, [&](const E& q) -> E { return same(q, sign_) ? var("w_s") : nullptr; })}), g = mg ? substitute(tidy(mg), "w_s", sign_) : nullptr;
        return g && readable(g) && weight(tidy(g)) < weight(r) && agree(r, tidy(g)) ? tidy(g) : r;
    };
    const auto saved = notes;
    const E a0 = coefficient(num(1)), an = coefficient(fn("cos", {tidy(mul({N, w, X}))})), bn = coefficient(fn("sin", {tidy(mul({N, w, X}))}));
    notes = saved;
    // ---- controllo: i coefficienti da 0 a 6 con la quadratura; dove la formula ha un denominatore nullo il
    // coefficiente si calcola a parte (f = sin x: n = 1)
    const double scale = constantValue(front, env).value_or(0);
    const auto same_ = [](double p, double q) { return std::abs(p - q) <= 1e-7 * std::max(1.0, std::abs(q)); };
    const double c0 = scale * quadrature(var("w_f"));
    const auto v0 = constantValue(a0, env);
    if (!v0 || !same_(*v0, c0)) throw kUnverified;
    std::vector<E> special;                                  // termini a parte
    std::string exceptions;
    struct Wave { E c; const char* name; };
    const Wave waves[2] = {{an, "cos"}, {bn, "sin"}};
    const auto value = [&](const E& c, int i) { Env e = env; e.set(n, i); return evaluate(c, e); };
    int first = 1;                                           // la somma comincia dopo i coefficienti senza formula
    for (int i = 1; i <= 12; ++i) if (!value(an, i).ok() || !value(bn, i).ok()) first = i + 1;
    if (first > 4) throw Refusal{"Serie di Fourier: troppi coefficienti a parte"};
    for (int i = 1; i <= 12; ++i) for (const Wave& v : waves) {
        const E wave = fn(v.name, {tidy(mul({num(i), w, X}))});
        const double want = scale * quadrature(mul({var("w_f"), wave}));
        const Value got = value(v.c, i);
        const bool fits = got.ok() && same_(got.real(), want);
        if (fits && i >= first) continue;
        const E own = coefficient(wave);
        const auto o = constantValue(own, env);
        if (!o || !same_(*o, want)) throw kUnverified;
        if (!fits) exceptions += (exceptions.empty() ? "" : ", ") + std::string(*v.name == 'c' ? "a" : "b") + std::to_string(i) + "=" + human(own);
        const E extra = i < first ? own : simplest(sub(own, substitute(v.c, n, num(i))));
        if (!isNum(extra, 0)) special.push_back(tidy(mul({extra, wave})));
    }
    const E half = simplest(mul({a0, inv(num(2))}));
    const auto item = [&](const std::string& title, const E& e, const std::string& rule) { details.push_back({Link::Item, title, text(e), {}, rule}); told(title, e, rule); };
    std::string integral_ = "2/T per l'integrale di f";
    item("a0", a0, integral_);
    item(first > 1 ? "an per n\xE2\x89\xA5" + std::to_string(first) : "an", an, integral_ + "\xC2\xB7" "cos(" + human(tidy(mul({N, w, X}))) + ")" + (isNum(an, 0) && isNum(a0, 0) && exceptions.empty() ? ": funzione dispari" : ""));
    item(first > 1 ? "bn per n\xE2\x89\xA5" + std::to_string(first) : "bn", bn, integral_ + "\xC2\xB7sin(" + human(tidy(mul({N, w, X}))) + ")" + (isNum(bn, 0) && exceptions.empty() ? ": funzione pari" : ""));
    if (!exceptions.empty()) note("a parte: " + exceptions);
    std::vector<E> t;
    if (!isNum(half, 0)) t.push_back(half);
    t.insert(t.end(), special.begin(), special.end());
    std::vector<E> body;
    if (!isNum(an, 0)) body.push_back(tidy(mul({an, fn("cos", {tidy(mul({N, w, X}))})})));
    if (!isNum(bn, 0)) body.push_back(tidy(mul({bn, fn("sin", {tidy(mul({N, w, X}))})})));
    if (!body.empty()) t.push_back(fn("sum", {add(body), N, num(first), constant("inf")}));
    const E out = t.empty() ? num(0) : add(t);
    // ---- la somma parziale si avvicina a f nei punti di continuita'
    {
        for (double q : {0.231, 0.617, 0.883}) {
            const double at = *lo + (*hi - *lo) * q;
            bool near_ = false;
            for (const Segment& p : parts) for (const E& end : {p.from, p.to}) near_ = near_ || std::abs(constantValue(end, env).value_or(1e9) - at) < 0.04 * (*hi - *lo);
            Env e = env;
            e.set(x, at);
            const Value want = evaluate(f, e);
            if (near_ || !want.ok()) continue;
            double s = 0;
            for (std::size_t i = 0; i + (body.empty() ? 0 : 1) < t.size(); ++i) s += evaluate(t[i], e).real();
            for (int i = first; i <= 400 && !body.empty(); ++i) { if (i % 32 == 0) Job::checkpoint(); e.set(n, i); const Value v = evaluate(add(body), e); if (!v.ok()) throw kUnverified; s += v.real(); }
            if (std::abs(s - want.real()) > 0.03 * (1 + std::abs(want.real())) * (1 + std::abs(*v0))) throw kUnverified;
        }
    }
    note("dove f \xC3\xA8 continua la somma \xC3\xA8 f; in un salto, la media dei due valori");
    toldLast("Serie di Fourier", out);
    return out;
}

} // namespace fx::cas
