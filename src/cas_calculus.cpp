// CAS: derivate, integrali, limiti, sviluppi, somme e prodotti (vedi cas_internal.hpp).
//
// Anche qui Giac propone: la derivata di una primitiva deve ridare la funzione, un integrale
// definito deve coincidere con la quadratura, i punti singolari si cercano prima, un limite
// si calcola dai due lati e si confronta con i valori della funzione.
#include "cas_internal.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
constexpr double Inf = std::numeric_limits<double>::infinity();
int infinity(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
// v1.36.0 (R-39): Giac risponde anche «∞!» o «1/∞!». Il fattoriale di ∞ e' ∞, un numero diviso ∞ e' 0; il
// resto rimane com'e' e il chiamante lo rifiuta.
E foldInfinity(const E& e, const Env& env) {
    if (e->args.empty() || infinity(e)) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(foldInfinity(c, env));
    if (e->op == Op::Fn && (e->text == "factorial" || e->text == "!") && infinity(a[0]) > 0) return a[0];
    if (e->op == Op::Pow && infinity(a[0]) > 0) if (const auto p = constantValue(a[1], env)) return *p > 0 ? a[0] : *p < 0 ? num(0) : num(1);
    if (e->op == Op::Mul) {
        int sign_ = 1, far = 0;
        bool nil = false, known = true;
        for (const E& c : a) {
            if (const int i = infinity(c)) { sign_ *= i; ++far; continue; }
            const auto v = constantValue(c, env);
            if (!v) { known = false; break; }
            if (*v == 0) nil = true;
            if (*v < 0) sign_ = -sign_;
        }
        if (known && far && !nil) return sign_ > 0 ? constant("inf") : neg(constant("inf"));
        if (known && !far && nil) return num(0);
    }
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
// Le funzioni circolari in un'altra unita': sin(u) in gradi = sin(πu/180) in radianti,
// atan(u) in gradi = atan(u)·180/π. back: dai radianti ai gradi.
E angles(const E& e, AngleUnit unit, bool back) {
    if (e->args.empty()) return e;
    const E half = num(unit == AngleUnit::Gradian ? 200 : 180), pi = constant("pi");
    const auto scaled = [&](const E& u, bool grow) { return grow ? mul({u, half, inv(pi)}) : mul({u, pi, inv(half)}); };
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(angles(c, unit, back));
    const std::string& n = e->text;
    if (e->op == Op::Fn && (n == "sin" || n == "cos" || n == "tan")) {
        if (a[0]->op != Op::Add) return fn(n, {scaled(a[0], back)});
        std::vector<E> terms;                             // π/180·x + π/6 -> x + 30, termine per termine
        for (const E& t : a[0]->args) terms.push_back(scaled(t, back));
        return fn(n, {add(std::move(terms))});
    }
    if (e->op == Op::Fn && (n == "asin" || n == "acos" || n == "atan")) return scaled(fn(n, std::move(a)), !back);
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
bool close(double a, double b, double t) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); }
} // namespace

// ---------------------------------------------------------------- derivate
E Machine::derivative(const E& f, const std::string& x, int order) {
    if (containsVar(f, x) && (contains(f, Op::Fn, "floor") || contains(f, Op::Fn, "ceil"))) throw Refusal{"Derivata di floor e ceil non disponibile"};
    E current = f;
    for (int i = 0; i < order; ++i) {
        const E raw = ask(G::Diff, {current, var(x)});
        if (!raw || !readable(raw)) throw Refusal{"Nessuna forma chiusa trovata"};
        // La derivata si controlla con quella numerica della funzione, nei punti dove esiste.
        const E next = i + 1 == order ? simplest(raw) : tidy(raw);
        std::vector<std::string> names;
        collectVars(f, names);
        if (std::find(names.begin(), names.end(), x) == names.end()) names.push_back(x);
        int good = 0;
        Env at = env;
        for (int k = 0; k < 60 && good < 4; ++k) {
            Job::checkpoint();
            samplePoint(names, k, at);
            const double p = *at.find(x);
            const Value numeric = slope(current, x, p, at);
            const Value exact = evaluate(next, at);
            if (!numeric.ok() || !exact.ok() || std::abs(exact.z.imag()) > 0 || numeric.error > 1e-3 * (1 + std::abs(numeric.real()))) continue;
            if (std::abs(numeric.real() - exact.real()) > 50 * numeric.error + 16 * exact.error + 1e-6 * (1 + std::abs(exact.real()))) throw Refusal{"Risultato non verificato"};
            ++good;
        }
        if (good < 2 && !settings.complexNumbers && containsVar(current, x)) throw Refusal{"Risultato non verificato"};
        current = next;
    }
    noteLostConditions(current, f);                     // dove f esiste e la derivata no
    noteCorners(f, x, order);
    return current;
}

// Punti in cui una funzione a tratti (o un segno) non e' derivabile: rapporti incrementali
// diversi dai due lati, o un salto.
void Machine::noteCorners(const E& f, const std::string& x, int order) {
    std::vector<E> edges;
    const std::function<void(const E&)> walk = [&](const E& e) {
        if (isFn(e, "sign") && containsVar(e->args[0], x)) edges.push_back(e->args[0]);
        if (isFn(e, "piecewise"))
            for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) {
                const std::function<void(const E&)> relations = [&](const E& c) {
                    if (c->op == Op::Rel) edges.push_back(sub(c->args[0], c->args[1]));
                    else for (const E& a : c->args) relations(a);
                };
                relations(e->args[i]);
            }
        for (const E& a : e->args) walk(a);
    };
    walk(f);
    for (const E& edge : edges) {
        std::vector<std::string> names;
        collectVars(edge, names);
        if (names.size() != 1 || names[0] != x) { if (containsVar(edge, x)) note("esclusi i punti di confine tra i tratti"); continue; }
        Roots r;
        try { r = solve(edge, num(0), x); } catch (const Refusal&) { note("esclusi i punti di confine tra i tratti"); continue; }
        for (const Root& s : r.list) {
            std::vector<std::string> others;
            collectVars(f, others);
            if (s.family || others.size() > 1) { note("esclusi i punti di confine tra i tratti"); continue; }
            // per l'ordine n: la derivata n-1 deve essere continua e avere la stessa pendenza dai due lati
            bool smooth = order == 1;
            if (smooth) {
                Env e = env;
                const auto at = [&](double v) { e.set(x, v); const Value y = evaluate(f, e); return y.ok() ? y.real() : std::nan(""); };
                const double h = 1e-4 * std::max(1.0, std::abs(s.at)), middle = at(s.at);
                const double up = (at(s.at + h) - middle) / h, up2 = (at(s.at + h / 2) - middle) / (h / 2), down = (middle - at(s.at - h)) / h, down2 = (middle - at(s.at - h / 2)) / (h / 2);
                const double right = 2 * up2 - up, left = 2 * down2 - down;
                const double wide = std::abs(at(s.at + h) - at(s.at - h)), narrow = std::abs(at(s.at + h / 2) - at(s.at - h / 2));
                const bool jump = wide > 1e-6 && narrow > 0.8 * wide;
                smooth = !jump && std::abs(right - left) <= 1e-3 * (1 + std::abs(right));
            }
            if (!smooth) note("con " + human(rel(NotEqual, var(x), s.value)));
        }
    }
}

// ---------------------------------------------------------------- primitive
namespace {
struct RadianScope {
    port::Settings& s; Env& e; port::Settings::Angle a; AngleUnit u;
    RadianScope(port::Settings& settings, Env& env) : s(settings), e(env), a(settings.angle), u(env.angle) { s.angle = port::Settings::Angle::Radian; e.angle = AngleUnit::Radian; }
    ~RadianScope() { s.angle = a; e.angle = u; }
};
} // namespace

E Machine::primitive(const E& f, const std::string& x) {
    try {
        return primitiveHere(f, x);
    } catch (const Refusal&) {
        if (env.angle == AngleUnit::Radian) throw;
    }
    // In gradi Giac sbaglia diverse primitive (il controllo le scarta): si integra in radianti
    // e si torna indietro, poi la primitiva si deriva in gradi.
    const AngleUnit unit = env.angle;
    E p;
    {
        RadianScope radians(settings, env);
        p = primitiveHere(tidy(angles(f, unit, false)), x);
    }
    const E back = simplest(tidy(angles(p, unit, true)));
    CheckOptions o;
    o.conditions = conditions;
    if (!equalValues(f, derivative(back, x, 1), env, o).ok) throw Refusal{"Risultato non verificato"};
    return back;
}

E Machine::primitiveHere(const E& f, const std::string& x) {
    const E d = var(x);
    // Con i complessi Giac scrive arctan come differenza di logaritmi: una funzione reale si
    // integra tra i reali.
    struct Restore { port::Settings& s; Env& e; bool complexNumbers; ~Restore() { s.complexNumbers = e.complexNumbers = complexNumbers; } } restore{settings, env, settings.complexNumbers};
    if (!contains(f, Op::Const, "i")) settings.complexNumbers = env.complexNumbers = false;
    std::vector<E> tries{f};
    // Se la prima non riesce: fratti semplici, prodotti di seni e coseni in somme, sviluppo.
    for (int turn = 0; turn < 4; ++turn) {
        E g = f;
        if (turn == 1) g = ask(G::PartFrac, {f, d});
        if (turn == 2) g = contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") ? ask(G::TrigLinear, {f}) : nullptr;
        if (turn == 3) g = ask(G::Expand, {f});
        if (!g || (turn && same(tidy(g), tidy(f)))) continue;
        const E raw = ask(G::Integrate, {g, d});
        if (!raw || !elementary(raw) || (!settings.complexNumbers && contains(raw, Op::Const, "i"))) continue;
        // ln u -> ln|u| dove serve: la derivata e' la stessa, l'insieme e' quello di f
        const E t = tidy(raw);
        const auto withAbsolute = [&](bool inner) {
            const std::function<E(const E&)> walk = [&, inner](const E& e) -> E {
                if (e->args.empty()) return e;
                std::vector<E> a;
                for (const E& c : e->args) a.push_back(!inner && isFn(e, "ln") ? c : walk(c));
                if (isFn(e, "ln") && !isFn(a[0], "abs") && containsVar(a[0], x)) return fn("ln", {fn("abs", {a[0]})});
                return std::make_shared<Expr>(e->op, e->text, std::move(a));
            };
            return contains(t, Op::Fn, "ln") && !settings.complexNumbers ? walk(t) : t;
        };
        const E outer = withAbsolute(false), absolute = withAbsolute(true);
        // La primitiva deve esistere dove esiste f: ln(ln x) non basta per 1/(x ln x), ln|ln x| si'.
        const auto covers = [&](const E& c) {
            std::vector<std::string> names;
            collectVars(f, names);
            Env e = env;
            for (int k = 0; k < 40; ++k) {
                samplePoint(names, k, e);
                bool allowed = true;
                for (const E& h : conditions) allowed = allowed && holds(h, e).value_or(false);
                if (allowed && evaluate(f, e).ok() && evaluate(c, e).state == Value::State::Undefined) return false;
            }
            return true;
        };
        const std::vector<E> order = covers(t) ? std::vector<E>{t, outer, absolute} : covers(outer) ? std::vector<E>{outer, absolute, t} : std::vector<E>{absolute, outer, t};
        for (const E& candidate : order) {
            const E back = ask(G::Diff, {candidate, d});
            if (!back || !readable(back)) continue;
            CheckOptions o;
            o.conditions = conditions;
            if (!equalValues(f, back, env, o).ok) continue;
            // Una forma piu' corta con la stessa derivata
            E shorter = candidate;
            for (const E& s : {attempt(G::Simplify, {candidate}), attempt(G::Factor, {candidate})}) {
                if (!s || !elementary(s)) continue;
                const E form = tidy(s);
                if (weight(form) + 1 < weight(shorter) && equalValues(candidate, form, env, o).ok) shorter = form;
            }
            return shorter;
        }
    }
    throw Refusal{"Nessuna primitiva elementare trovata"};
}

// ---------------------------------------------------------------- limiti
bool Machine::definedNear(const E& f, const std::string& x, double at, int side) {
    Env e = env;
    int defined = 0, missing = 0;
    for (double h = 1e-3 * std::max(1.0, std::abs(at)); h > 1e-8; h /= 7.3) {
        e.set(x, at + side * h);
        const Value v = evaluate(f, e);
        if (v.ok()) ++defined;
        else if (v.state == Value::State::Undefined) ++missing;
        else return true;                                // fuori scala: esiste
    }
    return defined > missing;
}

// 1: i valori vicino al punto vanno verso `value`; 0: non si sa; -1: vanno altrove.
int Machine::limitTrend(const E& f, const std::string& x, const E& at, int side, const E& value) {
    std::vector<std::string> names;
    collectVars(f, names);
    collectVars(value, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    Env e = env;
    if (!names.empty())
        for (int k = 0; k < 60; ++k) {                 // il primo punto che rispetta le ipotesi
            samplePoint(names, k, e);
            if (std::all_of(conditions.begin(), conditions.end(), [&](const E& h) { return holds(h, e).value_or(false); })) break;
        }
    const int far = infinity(at), big = infinity(value);
    const double p = far ? 0 : constantValue(substitute(at, x, num(0)), e).value_or(std::nan(""));
    if (std::isnan(p)) return 0;
    const Value target = big ? Value{Value::State::Ok, 0.0, 0} : evaluate(value, e);
    if (!target.ok() || std::abs(target.z.imag()) > 0) return 0;
    std::vector<double> v, errors;
    double h = far ? 10 : 0.1 * std::max(1.0, std::abs(p));
    for (int k = 0; k < 14; ++k, h *= far ? 4 : 0.25) {
        e.set(x, far ? far * h : p + side * h);
        const Value y = evaluate(f, e);
        if (!y.ok() || y.z.imag() != 0) continue;
        if (y.error > 1e-3 * (1 + std::abs(y.real()))) break;
        v.push_back(y.real());
        errors.push_back(y.error);
    }
    if (v.size() < 5) return 0;
    const double last = v.back(), before = v[v.size() - 2], first = v[v.size() - 4];
    if (big) {
        if (big * last > 1e6 && big * last > big * first) return 1;
        const double moved = std::abs(last - before);
        if (big * last < 0 && big * last < big * first) return -1;
        return moved < 1e-9 * (1 + std::abs(last)) && std::abs(last) < 1e3 ? -1 : 0;   // fermo su un numero finito
    }
    const double l = target.real(), gap = std::abs(last - l), moved = std::abs(last - before) + errors.back();
    if (gap <= 1e-4 * (1 + std::abs(l)) || (gap < 0.7 * std::abs(first - l) && gap <= 1e-1 * (1 + std::abs(l)))) return 1;
    if (std::abs(before - first) > 0 && moved < 1e-6 * (1 + std::abs(last)) && gap > 1e-3 * (1 + std::abs(l))) return -1;
    if (std::abs(last) > 1e6 && std::abs(last) > std::abs(first)) return -1;
    return moved < 1e-9 * (1 + std::abs(last)) && gap > 1e-3 * (1 + std::abs(l)) ? -1 : 0;
}

Machine::LimitState Machine::oneSided(const E& f, const std::string& x, const E& at, int side, E& out) {
    // Gradi e gradi centesimali: Giac calcola i limiti in radianti, sin(u) = sin(πu/180).
    const bool radians = env.angle == AngleUnit::Radian || !(contains(f, Op::Fn) || contains(at, Op::Fn));
    const E g = radians ? f : angles(f, env.angle, false), point = radians ? at : angles(at, env.angle, false);
    const port::Settings saved = settings;
    if (!radians) settings.angle = port::Settings::Angle::Radian;
    std::string raw;
    E answer = side ? ask(G::LimitSide, {g, var(x), point, num(side)}, &raw) : ask(G::Limit, {g, var(x), point}, &raw);
    settings = saved;
    if (answer && !infinity(answer) && contains(answer, Op::Const, "inf")) {
        answer = foldInfinity(answer, env);
        if (!infinity(answer) && contains(answer, Op::Const, "inf")) return LimitState::Unknown;
    }
    if (!radians && answer) for (const char* n : {"sin", "cos", "tan", "asin", "acos", "atan"}) if (contains(answer, Op::Fn, n)) return LimitState::Unknown;
    if (raw.find("bounded_function") != std::string::npos) {
        // Oscilla davvero? I valori non si avvicinano a niente.
        std::vector<double> v;
        Env e = env;
        const int far = infinity(at);
        const double p = far ? 0 : constantValue(at, env).value_or(0);
        for (int k = 1; k <= 40; ++k) {
            const double h = far ? 100 + 41.3 * k : 1e-3 / (1 + 0.4113 * k);
            e.set(x, far ? far * h : p + (side ? side : 1) * h);
            const Value y = evaluate(f, e);
            if (y.ok()) v.push_back(y.real());
        }
        if (v.size() < 20) return LimitState::Unknown;
        const auto [lo, hi] = std::minmax_element(v.begin() + static_cast<std::ptrdiff_t>(v.size() / 2), v.end());
        return *hi - *lo > 0.2 ? LimitState::Oscillates : LimitState::Unknown;
    }
    if (!answer || (!infinity(answer) && !elementary(answer))) return LimitState::Unknown;
    if (!settings.complexNumbers && contains(answer, Op::Const, "i")) return LimitState::Unknown;
    out = infinity(answer) ? answer : simplest(answer);
    return limitTrend(f, x, at, side ? side : 1, out) < 0 ? LimitState::Unknown : LimitState::Value;
}

E Machine::limit(const E& f, const std::string& x, const E& at, int side) {
    const auto show = [&](const E& v) { return isConst(v, "inf") ? std::string("+\xE2\x88\x9E") : text(v); };
    const Refusal none{"Nessun limite trovato"};
    if (containsVar(at, x)) throw Failure{"Argument ERROR: il punto non puo' contenere " + x, at->pos, at->len};
    if (infinity(at)) {
        std::vector<std::string> names_;
        collectVars(f, names_);
        if (names_.size() == 1 && names_[0] == x) {      // √(x) per x→−∞, x^x per x→−∞
            int yes = 0, no = 0;
            for (double far : {1.70037e3, 2.300041e4, 3.10000713e5, 4.70000037e6, 5.900000171e7}) { Env e = env; e.set(x, infinity(at) * far); if (evaluate(f, e).state == Value::State::Undefined) ++no; else ++yes; }
            if (no > yes) throw Message{std::string("La funzione non esiste vicino a ") + (infinity(at) < 0 ? "-\xE2\x88\x9E" : "+\xE2\x88\x9E"), ""};
        }
        E v;
        // v1.35.0: e^(-x)·sin(x)² per x→−∞ si azzera in ogni giro, anche se Giac dice ∞
        const int w = waveLimit(f, x, infinity(at), v);
        const LimitState s = w ? w > 0 ? LimitState::Value : LimitState::Oscillates : oneSided(f, x, at, 0, v);
        if (s == LimitState::Oscillates) throw Message{"Il limite non esiste: la funzione oscilla", ""};
        if (s == LimitState::Unknown) throw none;
        return v;
    }
    const auto p = constantValue(at, env);
    std::vector<std::string> names;
    collectVars(f, names);
    collectVars(at, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    const bool numeric = p && names.empty();
    if (side) {
        if (numeric && !definedNear(f, x, *p, side)) throw Message{std::string("La funzione non esiste a ") + (side < 0 ? "sinistra" : "destra") + " di " + text(at), ""};
        E v;
        const LimitState s = oneSided(f, x, at, side, v);
        if (s == LimitState::Oscillates) throw Message{"Il limite non esiste: la funzione oscilla", ""};
        if (s == LimitState::Unknown) throw none;
        return v;
    }
    const bool left = !numeric || definedNear(f, x, *p, -1), right = !numeric || definedNear(f, x, *p, 1);
    if (!left && !right) throw Message{"La funzione non esiste vicino a " + text(at), ""};
    E a, b;
    const LimitState s = left ? oneSided(f, x, at, -1, a) : LimitState::Value, t = right ? oneSided(f, x, at, 1, b) : LimitState::Value;
    if (s == LimitState::Oscillates || t == LimitState::Oscillates) throw Message{"Il limite non esiste: la funzione oscilla", ""};
    if (s == LimitState::Unknown || t == LimitState::Unknown) throw none;
    if (!left || !right) {
        note(std::string("solo da ") + (left ? "sinistra" : "destra") + ": dall'altro lato la funzione non esiste");
        return left ? a : b;
    }
    if (same(a, b) || (!infinity(a) && !infinity(b) && equalValues(a, b, env).ok)) return weight(a) <= weight(b) ? a : b;
    throw Message{"Il limite non esiste: " + show(a) + " da sinistra, " + show(b) + " da destra", ""};
}

// ---------------------------------------------------------------- integrali definiti
E Machine::definite(const E& f, const std::string& x, const E& a, const E& b) {
    guardStack();
    std::vector<std::string> names;
    collectVars(f, names);
    collectVars(a, names);
    collectVars(b, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    if (containsVar(a, x) || containsVar(b, x)) throw Failure{"Argument ERROR: gli estremi non possono contenere " + x};
    const E X = var(x);

    if (!names.empty()) {
        // Con parametri: solo primitiva, confrontata con la quadratura per piu' valori.
        const E F = primitive(f, x);
        const E v = simplest(sub(infinity(b) ? limit(F, x, b, 0) : substitute(F, x, b), infinity(a) ? limit(F, x, a, 0) : substitute(F, x, a)));
        Env e = env;
        int good = 0;
        for (int k = 0; k < 40 && good < 3; ++k) {
            samplePoint(names, k, e);
            fitPoint(conditions, e);
            const double lo = infinity(a) ? infinity(a) * Inf : constantValue(a, e).value_or(std::nan("")), hi = infinity(b) ? infinity(b) * Inf : constantValue(b, e).value_or(std::nan(""));
            const auto value = constantValue(v, e);
            bool allowed = !std::isnan(lo) && !std::isnan(hi) && value;
            for (const E& h : conditions) allowed = allowed && holds(h, e).value_or(false);
            if (!allowed) continue;
            const Quadrature q = integrateNumeric(f, x, lo, hi, e);
            if (!q.converged) continue;
            if (!close(q.value, *value, 1e-5)) throw Refusal{"Risultato non verificato"};
            ++good;
        }
        if (good < 2) throw Refusal{"Risultato non verificato"};
        std::vector<Need> list;
        needs(f, list);
        if (!list.empty()) note("se la funzione \xC3\xA8 continua nell'intervallo");
        return v;
    }

    const double lo = infinity(a) ? infinity(a) * Inf : constantValue(a, env).value_or(std::nan("")), hi = infinity(b) ? infinity(b) * Inf : constantValue(b, env).value_or(std::nan(""));
    if (std::isnan(lo) || std::isnan(hi)) throw Failure{"Argument ERROR: estremi non validi"};
    if (lo == hi) return num(0);
    if (lo > hi) return simplest(neg(definite(f, x, b, a)));

    // ---- punti singolari dentro l'intervallo e agli estremi, PRIMA di integrare
    std::vector<Need> list;
    needs(f, list);
    struct Point { E value; double at; };
    std::vector<Point> cuts;
    const auto cut = [&](const E& v, double at) {
        if (at < lo - 1e-12 || at > hi + 1e-12) return;
        for (const Point& p : cuts) if (close(p.at, at, 1e-9)) return;
        cuts.push_back({v, at});
    };
    const std::size_t noteCount = notes.size();
    // v1.36.0 (R-40): anche dove un valore assoluto, un segno o un tratto cambia. Li' la primitiva puo'
    // saltare e la quadratura non converge: senza dividere, ∫|sin x| da 0 a 2π dava 0.
    std::size_t kinks = 0;
    const std::size_t improper = list.size();
    const std::function<void(const E&)> bends = [&](const E& e) {
        if (isFn(e, "abs") || isFn(e, "sign")) list.push_back({Need::Kind::NonZero, e->args[0]});
        if (isFn(e, "floor") || isFn(e, "ceil")) list.push_back({Need::Kind::NonZero, fn("sin", {mul({env.angle == AngleUnit::Radian ? constant("pi") : num(env.angle == AngleUnit::Degree ? 180 : 200), e->args[0]})})});   // zero negli interi
       
        if (isFn(e, "piecewise")) for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) {
            const std::function<void(const E&)> relations = [&](const E& c) { if (c->op == Op::Rel) list.push_back({Need::Kind::NonZero, sub(c->args[0], c->args[1])}); else for (const E& r : c->args) relations(r); };
            relations(e->args[i]);
        }
        for (const E& c : e->args) bends(c);
    };
    bends(f);
    for (std::size_t which = 0; which < list.size(); ++which) {
        const Need& n = list[which];
        if (which == improper) kinks = cuts.size();
        if (!containsVar(n.u, x)) continue;
        Roots r;
        try { r = solve(n.u, num(0), x); } catch (const Refusal&) { r.numeric = true; }
        for (const Root& s : r.list) {
            if (!s.family) { cut(s.value, s.at); continue; }
            std::vector<std::string> k;
            collectVars(s.value, k);
            if (std::isinf(lo) || std::isinf(hi) || k.empty()) throw Refusal{"Infiniti punti singolari: nessuna forma chiusa trovata"};
            const E zero_ = simplest(substitute(s.value, k[0], num(0))), one = simplest(substitute(s.value, k[0], num(1)));
            const double start = constantValue(zero_, env).value_or(0), step = constantValue(one, env).value_or(1) - start;
            const auto from = static_cast<long long>(std::ceil((lo - start) / step - 1e-9)), to = static_cast<long long>(std::floor((hi - start) / step + 1e-9));
            if (to - from > 40) throw Refusal{"Troppi punti singolari nell'intervallo"};
            for (long long i = from; i <= to; ++i) { const E v = simplest(substitute(s.value, k[0], num(i))); cut(v, start + step * static_cast<double>(i)); }
        }
        if (!std::isinf(lo) && !std::isinf(hi))
            for (double q : findRoots(n.u, x, lo, hi, env, 300)) cut(dec(q), q);
    }
    const bool any = list.size() > improper ? kinks > 0 : !cuts.empty();   // punti dove f non esiste, non solo spigoli
    notes.resize(noteCount);
    std::sort(cuts.begin(), cuts.end(), [](const Point& p, const Point& q) { return p.at < q.at; });
    std::vector<Point> limits{{a, lo}};
    for (const Point& p : cuts) if (!close(p.at, lo, 1e-9) && !close(p.at, hi, 1e-9)) limits.push_back(p);
    limits.push_back({b, hi});
    const auto singular = [&](double at) { return std::isinf(at) || std::any_of(cuts.begin(), cuts.end(), [&](const Point& p) { return close(p.at, at, 1e-9); }); };

    // f esiste in tutto l'intervallo?
    Env e = env;
    for (std::size_t i = 0; i + 1 < limits.size(); ++i) {
        const double p = std::isinf(limits[i].at) ? std::min(-10.0, limits[i + 1].at - 10) : limits[i].at, q = std::isinf(limits[i + 1].at) ? std::max(10.0, limits[i].at + 10) : limits[i + 1].at;
        int missing = 0;
        for (int k = 1; k < 8; ++k) { e.set(x, p + (q - p) * (k / 8.0 + 0.003)); missing += evaluate(f, e).state == Value::State::Undefined; }
        if (missing > 2) throw Message{"La funzione non esiste in tutto l'intervallo", ""};
    }

    // ---- la primitiva, a tratti tra un punto singolare e l'altro
    E F;
    try { F = primitive(f, x); } catch (const Refusal&) {}
    double numeric = 0;
    bool converged = true;
    std::vector<E> pieces;
    bool exact = F != nullptr;
    for (std::size_t i = 0; i + 1 < limits.size(); ++i) {
        const Quadrature q = integrateNumeric(f, x, limits[i].at, limits[i + 1].at, env);
        converged = converged && q.converged;
        numeric += q.value;
        if (!exact) continue;
        E ends[2];
        for (int s = 0; s < 2; ++s) {
            const Point& p = limits[i + static_cast<std::size_t>(s)];
            const E inside = simplest(isInfinite(p.value) ? F : substitute(F, x, p.value));
            const auto value = singular(p.at) ? std::nullopt : constantValue(inside, env);
            if (value) { ends[s] = inside; continue; }
            E v;
            const LimitState state = oneSided(F, x, p.value, std::isinf(p.at) ? 0 : s ? -1 : 1, v);
            if (state == LimitState::Oscillates) throw Message{"L'integrale non converge", ""};
            if (state != LimitState::Value) { exact = false; break; }
            if (infinity(v)) throw Message{"L'integrale diverge", ""};
            ends[s] = v;
        }
        if (!exact) break;
        const E piece = simplest(sub(ends[1], ends[0]));
        const auto v = constantValue(piece, env);
        // senza convergenza il confronto e' piu' largo, ma c'e' sempre
        if (!v || !(q.converged ? close(*v, q.value, 1e-6) : std::abs(*v - q.value) <= 1e-2 * (1 + std::abs(*v)) + 4 * q.error)) { exact = false; continue; }
        pieces.push_back(piece);
    }
    if (exact) {
        if (any && !converged) note("integrale improprio");
        return simplest(add(pieces));
    }
    // ---- il valore di Giac, se la quadratura lo conferma (∫ e^-x² tra infiniti = √π)
    if (converged && cuts.empty()) {
        const E direct = ask(G::IntegrateBetween, {f, X, a, b});
        if (direct && elementary(direct)) {
            const E v = simplest(direct);
            const auto value = constantValue(v, env);
            if (value && close(*value, numeric, 1e-7)) return v;
        }
    }
    if (!converged) throw Refusal{"Nessuna primitiva elementare trovata"};
    note("nessuna primitiva elementare: valore numerico");
    return dec(numeric);
}

// ---------------------------------------------------------------- sviluppi
E Machine::taylor(const E& f, const std::string& x, const E& at, int order) {
    if (order < 0 || order > 20) throw Failure{"Argument ERROR: ordine da 0 a 20"};
    E t;
    if (env.angle == AngleUnit::Radian) t = ask(G::Taylor, {f, var(x), at, num(order)});
    else {                                                // i coefficienti contengono π/180, il centro resta in gradi
        const AngleUnit unit = env.angle;
        RadianScope radians(settings, env);
        t = ask(G::Taylor, {tidy(angles(f, unit, false)), var(x), angles(at, unit, false), num(order)});
        TidyOptions keep;
        keep.sortTerms = false;
        if (t) t = angles(tidy(t, keep), unit, true);
    }
    const Refusal none{"Sviluppo non trovato in questo punto"};
    if (!t || !elementary(t)) throw none;
    TidyOptions o;
    o.sortTerms = false;
    const E p = tidy(t, o);
    if (!isPolynomial(p, x)) throw none;
    // |f(x0+h) - P| deve scendere come h^(n+1)
    std::vector<std::string> names;
    collectVars(f, names);
    collectVars(at, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    int good = 0;
    for (int k = 0; k < (names.empty() ? 1 : 8); ++k) {
        Env e = env;
        samplePoint(names, k, e);
        const auto c = constantValue(at, e);
        if (!c) continue;
        double gap = -1;
        int checks = 0;
        for (double h : {0.4, 0.2, 0.1, 0.05, 0.025}) {
            e.set(x, *c + h);
            const Value u = evaluate(f, e), v = evaluate(p, e);
            if (!u.ok() || !v.ok()) { gap = -1; continue; }
            const double d = std::abs(u.z - v.z), noise = 32 * (u.error + v.error) + 1e-15;
            if (d <= noise) { ++checks; gap = noise; continue; }
            if (gap >= 0) {
                if (d > gap * std::pow(0.5, order + 1) * 3 + noise) { if (h < 0.15) throw Refusal{"Risultato non verificato"}; }
                else ++checks;
            }
            gap = d;
        }
        if (checks >= 2) ++good;
    }
    if (!good) throw Refusal{"Risultato non verificato"};
    return p;
}

// ---------------------------------------------------------------- somme e prodotti
E Machine::sum(const E& f, const std::string& k, const E& a, const E& b, bool product) {
    const Refusal none{product ? "Nessuna forma chiusa trovata per il prodotto" : "Nessuna forma chiusa trovata per la somma"};
    if (containsVar(a, k) || containsVar(b, k)) throw Failure{"Argument ERROR: gli estremi non possono contenere " + k};
    const auto from = constantValue(a, env), to = constantValue(b, env);
    if (from && std::floor(*from) != *from) throw Failure{"Argument ERROR: estremi interi", a->pos, a->len};
    if (to && std::floor(*to) != *to) throw Failure{"Argument ERROR: estremi interi", b->pos, b->len};
    if (from && to && *to < *from) return num(product ? 1 : 0);
    if (from && to && *to - *from > 2000) throw Failure{"Memory ERROR: troppi termini"};
    std::string raw;
    const E answer = ask(product ? G::Product : G::Sum, {f, var(k), a, b}, &raw);
    // Somma diretta con gli estremi in un punto: i parametri interi valgono 1…8.
    std::vector<std::string> names;
    collectVars(a, names);
    collectVars(b, names);
    std::vector<std::string> others;
    collectVars(f, others);
    others.erase(std::remove(others.begin(), others.end(), k), others.end());
    const auto partial = [&](double lo, double hi, Env e) -> std::optional<double> {
        double s = product ? 1 : 0, last = 1;
        for (double i = lo; i <= hi; ++i) {
            e.set(k, i);
            const Value v = evaluate(f, e);
            if (!v.ok()) {                             // fuori scala dopo termini ormai nulli (1/2^k, 1/k!)
                if (v.state == Value::State::Unknown && i - lo > 20 && std::abs(last - (product ? 1 : 0)) < 1e-18) return s;
                return std::nullopt;
            }
            last = v.real();
            if (product) s *= last; else s += last;
        }
        return s;
    };
    if (infinity(b) > 0) {
        if (!from) throw none;
        if (others.size() == 1 && !product) { const auto keep = trail; const E v = powerSum(f, k, a, others[0]); if (explaining) toldLast("Somma", v); else trail = keep; return v; }      // v1.35.0
        if (!others.empty()) throw none;
        const auto s1 = partial(*from, *from + 401, env), s2 = partial(*from, *from + 802, env), s3 = partial(*from, *from + 1605, env);
        // il termine non tende a zero (a uno per un prodotto): non converge
        E term;
        const LimitState state = oneSided(f, k, constant("inf"), 0, term);
        bool vanishes = state == LimitState::Value && isNum(term, product ? 1 : 0);
        if (state != LimitState::Value && s3) {        // i termini: spariscono, restano, non si sa
            double top = 0;
            Env e = env;
            for (int i = 0; i < 12; ++i) { e.set(k, *from + 1500 + 97 * i); const Value t = evaluate(f, e); if (t.ok()) top = std::max(top, std::abs(t.real() - (product ? 1 : 0))); }
            if (top > 1e-2) throw Message{product ? "Il prodotto non converge" : "La serie non converge", ""};
            vanishes = top < 1e-9;
        } else if (state == LimitState::Value && !vanishes) throw Message{product ? "Il prodotto non converge" : "La serie non converge", ""};
        if (answer && infinity(answer)) {
            if (s1 && s2 && s3 && std::abs(*s3 - *s2) > 0.4 * std::abs(*s2 - *s1)) throw Message{product ? "Il prodotto diverge" : "La serie diverge", ""};
            throw none;
        }
        if (!answer || !elementary(answer)) {
            if (vanishes && s1 && s2 && s3 && close(*s3, *s2, 1e-10) && close(*s2, *s1, 1e-9)) { note("nessuna forma chiusa: valore numerico"); return dec(*s3); }
            throw none;
        }
        const E v = simplest(answer);
        const auto exact = constantValue(v, env);
        if (!exact || !s1 || !s3 || !(std::abs(*exact - *s3) < 1e-9 * (1 + std::abs(*exact)) || (std::abs(*exact - *s3) < 0.7 * std::abs(*exact - *s1) && close(*exact, *s3, 1e-2)))) throw Refusal{"Risultato non verificato"};
        return v;
    }
    if (!answer || !elementary(answer) || containsVar(answer, k)) throw none;
    int good = 0;
    const E v = simplest(answer);
    E compact = v;
    if (const E g = ask(G::Factor, {answer}); g && elementary(g) && weight(tidy(g)) < weight(compact)) compact = tidy(g);
    for (int t = 0; t < 24 && good < 6; ++t) {
        Env e = env;
        samplePoint(others, t, e);
        for (std::size_t i = 0; i < names.size(); ++i) e.set(names[i], static_cast<double>(1 + (t + 3 * static_cast<int>(i)) % 9));
        const auto lo = constantValue(a, e), hi = constantValue(b, e);
        if (!lo || !hi || *hi < *lo || *hi - *lo > 3000 || std::floor(*lo) != *lo || std::floor(*hi) != *hi) continue;
        const auto direct = partial(*lo, *hi, e);
        const Value exact = evaluate(compact, e);
        if (!direct || !exact.ok()) { if (names.empty() && others.empty()) break; continue; }
        if (std::abs(*direct - exact.real()) > 1e-9 * (1 + std::abs(*direct)) + 16 * exact.error) throw Refusal{"Risultato non verificato"};
        ++good;
        if (names.empty() && others.empty()) return compact;
    }
    if (good < (names.empty() && others.empty() ? 1 : 3)) throw Refusal{"Risultato non verificato"};
    // v1.36.0 (R-37): Σq^k = (q^(n+1)-1)/(q-1) solo con q≠1
    std::vector<Need> all;
    needs(compact, all);
    for (const Need& u : all) {
        std::vector<std::string> in;
        collectVars(u.u, in);
        if (u.kind == Need::Kind::NonZero && in.size() == 1 && std::find(others.begin(), others.end(), in[0]) != others.end()) for (const auto& s : parameterRange({u}, in[0], "con ")) note(s);
    }
    return compact;
}

} // namespace fx::cas
