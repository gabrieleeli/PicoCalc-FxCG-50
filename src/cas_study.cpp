// CAS: studio di funzione (v1.34.0, CA-54; vedi cas_internal.hpp).
//
// Ogni voce usa i calcoli gia' controllati della modalita' (domain, solve, limit, diff,
// disequazioni) e in piu' un controllo suo con i valori della funzione. Una voce che non si
// riesce a determinare si scrive con il motivo: non si salta mai in silenzio.
#include "cas_internal.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fx::cas {
namespace {
constexpr double Inf = std::numeric_limits<double>::infinity();
using Link = Detail::Link;
int infinity(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
bool near(double a, double b) { return std::abs(a - b) <= 1e-7 * std::max({1.0, std::abs(a), std::abs(b)}); }

struct Point {                             // un punto da esaminare: esatto o ≈
    E value;                               // con +kT se la funzione e' periodica
    E base;                                // senza +kT
    double at{0};
    bool approximate{false};
    E image;                               // f li'; nullptr se f non esiste
    double y{0};
};
struct Study {
    Machine& m;
    const E f;
    const std::string x;
    E T;                                   // periodo (nullptr: nessuno)
    double turn{0};
    // v1.35.0 (CA-72): f(x+T) = e^(rate·T)·f(x), con T il periodo della parte che oscilla: e^(-x)·sin(x).
    // Zeri, massimi e flessi si ripetono con T; i valori no.
    E rate;
    E spanLow, spanHigh;                   // l'intervallo delle ricerche numeriche, quando non c'e' un'altra strada
    double from{0}, to{0};
    std::string span() const { return "\xE2\x89\x88, cercato solo tra " + human(spanLow) + " e " + human(spanHigh); }
    // Il fattore periodico, con il segno dell'altro: ha gli stessi zeri e lo stesso segno di g.
    E core(const E& g) const {
        if (!rate || !containsVar(g, x)) return g;
        const auto w = m.wave(g, x);
        if (!w || !w->rate) return g;
        const Value r = value(w->R, 0.377);
        return r.ok() && r.real() < 0 ? tidy(neg(w->Q)) : w->Q;
    }
    E shift;                               // f(x+T) = f(x)+shift: zero (nullptr) se f e' periodica, altrimenti lo e' solo y'
    std::string letter{"k"};
    Study(Machine& machine, E function, std::string variable) : m(machine), f(std::move(function)), x(std::move(variable)) {}
    E d1, d2;
    std::vector<Need> needF, need1, need2;
    std::vector<Point> zeros;
    std::vector<double> levels;            // limiti finiti e infiniti: per dire «assoluto»
    bool limitsComplete{true};

    void item(const std::string& title, const E& e, const std::string& note = {}) { m.details.push_back({Link::Item, title, e ? text(e) : std::string(), {}, note}); }
    void say(const std::string& title, const std::string& note) { item(title, nullptr, note); }
    void missing(const std::string& title, const std::string& why) { m.details.push_back({Link::Missing, title, {}, {}, "non determinato: " + why}); }
    std::string takeNotes() {
        std::string s;
        for (const auto& n : m.notes) if (n.find("scartata") != 0) s += (s.empty() ? "" : "; ") + n;
        m.notes.clear();
        return s;
    }
    // Un pezzo dello studio: qualunque cosa succeda, o una voce o «non determinato».
    template <class F> bool guarded(const std::string& title, F&& body) {
        m.notes.clear();
        try { body(); m.notes.clear(); return true; }
        catch (const Refusal& r) { std::string s = r.text; if (!s.empty()) s[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0]))); missing(title, s); }
        catch (const Message& r) { missing(title, r.text); }
        catch (const Failure& r) { missing(title, r.title); }
        catch (const port::detail::StopError&) { if (!Job::recover()) throw; missing(title, "calcolo troppo grande"); }
        m.notes.clear();
        return false;
    }

    Value value(const E& e, double at) const { Env v = m.env; v.set(x, at); return evaluate(e, v); }
    // Le condizioni (senza piu' x) valgono? 1 si', 0 no, -1 non si sa
    int lives(const std::vector<Need>& list) const {
        int out = 1;
        for (const Need& n : list) {
            const Sign s = m.sign(n.u);
            if (s == Sign::Unknown) { out = -1; continue; }
            if (s == Sign::Undefined || (s == Sign::Zero && n.kind != Need::Kind::NonNegative) || (s == Sign::Negative && n.kind != Need::Kind::NonZero)) return 0;
        }
        return out;
    }
    bool slopeAt(const Point& p) const {               // y' esiste nel punto
        if (p.approximate) return value(d1, p.at).ok();
        std::vector<Need> list;
        for (const Need& n : need1) list.push_back({n.kind, substitute(n.u, x, p.base)});
        return lives(list) == 1;
    }
    // Il valore di f in un punto trovato: esatto quando il punto lo e' (in √(4−x²) il double di 2
    // non basta a dire se f esiste).
    void settle(Point& p) const {
        const Value v = value(f, p.at);
        if (!p.approximate) {
            const E g = substitute(f, x, p.base);
            std::vector<Need> list;
            m.needs(g, list);
            const int exists = lives(list);
            if (exists == 0) return;
            if (exists < 0 && !v.ok()) throw Refusal{"Non si sa se la funzione esiste in " + human(p.base)};
            const E y = m.sign(g) == Sign::Zero ? num(0) : m.simplest(g);
            if (Machine::readable(y)) if (const auto w = constantValue(y, m.env)) { p.image = y; p.y = *w; return; }
        }
        if (v.state == Value::State::Undefined) return;
        if (!v.ok()) throw Refusal{"Valore incerto in " + human(p.base)};
        p.image = dec(v.real());
        p.y = v.real();
    }
    // k volte step, con k prima di π: 2kπ
    E turns(const E& step) const {
        std::vector<E> t, rest;
        for (const E& p : step->op == Op::Mul ? step->args : std::vector<E>{step}) { std::int64_t a, b; (rational(p, a, b) ? t : rest).push_back(p); }
        if (t.size() == 1 && isNum(t[0], 1)) t.clear();
        t.push_back(var(letter));
        t.insert(t.end(), rest.begin(), rest.end());
        return mul(t);
    }
    E plusTurns(const E& start, const E& step) const {
        std::vector<E> s = isNum(start, 0) ? std::vector<E>{} : start->op == Op::Add ? start->args : std::vector<E>{start};
        s.push_back(turns(step));
        return add(s);
    }
    E family(const E& start) const { return T ? plusTurns(start, T) : start; }
    void addPoint(std::vector<Point>& out, const Root& r, bool inFamily = false) const {
        if (r.family && !T && spanLow) {                 // sin(x)/x: i punti della famiglia nell'intervallo, per il grafico
            std::vector<std::string> k;
            collectVars(r.value, k);
            const double a = constantValue(substitute(r.value, k[0], num(0)), m.env).value_or(0), s = constantValue(substitute(r.value, k[0], num(1)), m.env).value_or(1) - a;
            for (double i = std::ceil((from - a) / s - 1e-9); a + i * s <= to + 1e-9; i += 1) {
                Root q;
                q.value = m.simplest(substitute(r.value, k[0], num(static_cast<long long>(i))));
                q.at = a + i * s;
                if (std::abs(q.at) < 1e-12) q.at = 0;
                Point p{q.value, q.value, q.at, false, nullptr, 0};
                settle(p);
                out.push_back(p);
            }
            return;
        }
        if (r.family) {
            if (!T) throw Refusal{"Soluzioni periodiche di una funzione non periodica"};
            for (const Root& q : m.members(r, T)) { Root s = q; s.family = false; addPoint(out, s, true); }
            return;
        }
        double at = r.at;
        if (T && !shift) { at -= turn * std::floor(at / turn + 1e-9); if (std::abs(at) < 1e-12 || near(at, turn)) at = 0; }
        for (const Point& p : out) if (near(p.at, at)) return;
        E base = r.value;
        if (T && !shift && !near(at, r.at)) base = m.simplest(add({base, mul({num(std::llround((at - r.at) / turn)), T})}));
        Point p{!T || (shift && !inFamily) ? base : family(base), base, at, r.approximate, nullptr, 0};
        settle(p);
        out.push_back(p);
    }
    static void sort(std::vector<Point>& v) { std::sort(v.begin(), v.end(), [](const Point& a, const Point& b) { return a.at < b.at; }); }
    std::vector<Point> rootsOf(const E& h, bool* numeric = nullptr) {
        std::vector<Point> out;
        const E g = core(h);
        if (spanLow && numeric) { if (const auto w = m.wave(g, x); !w || !w->rate) { *numeric = true; return rootsBetween(g); } }
        const Roots r = m.solve(g, num(0), x);
        if (r.region) return out;                       // zero in un tratto intero: contano i suoi confini (borders)
        for (const Root& s : r.list) addPoint(out, s);
        if (numeric) *numeric = *numeric || r.numeric;
        sort(out);
        return out;
    }
    // Gli zeri di g nell'intervallo dichiarato, con i numeri.
    std::vector<Point> rootsBetween(const E& g) {
        std::vector<Point> out;
        for (double r : findRoots(g, x, from, to, m.env, 1200)) {
            Root q;
            q.at = std::abs(r) < 1e-9 ? 0 : r;
            q.value = q.at == 0 ? num(0) : dec(r);
            q.approximate = q.at != 0;
            addPoint(out, q);
        }
        sort(out);
        return out;
    }
    E where(const Point& p) const { return rel(p.approximate ? Approx : "=", var(x), p.value); }
    E pointAndImage(const Point& p) const {
        E y = p.image;
        if (shift && !same(p.value, p.base)) y = plusTurns(y, shift);
        if (rate && !same(p.value, p.base) && !isNum(y, 0)) y = tidy(mul({y, power(constant("e"), tidy(mul({rate, turns(T)})))}));
        return logical(Op::And, {where(p), rel(p.approximate || contains(y, Op::Dec) ? Approx : "=", var("y"), y)});
    }

    // ---- v1.35.0 (CA-68): la funzione aperta nei suoi tratti: |x−1| e' 1−x prima di 1 e x−1 dopo.
    // Vale solo con un numero finito di confini esatti; altrimenti resta lo studio della v1.34.0.
    struct Piece { E g, d, d2; bool flat{false}; };       // funzione, derivate; flat: costante
    std::vector<Piece> pieces;             // cuts.size()+1 tratti
    std::vector<Point> cuts;
    std::vector<bool> smooth;              // nel confine i la derivata esiste
    bool split_{false};
    E between(std::size_t i, bool closeLow = false, bool closeHigh = false) const {      // il tratto i come relazione su x
        const E X = var(x);
        const E low = i ? rel(closeLow ? GreaterEqual : ">", X, cuts[i - 1].value) : nullptr, high = i < cuts.size() ? rel(closeHigh ? LessEqual : "<", X, cuts[i].value) : nullptr;
        if (low && high) return logical(Op::And, {rel(closeLow ? LessEqual : "<", cuts[i - 1].value, X), high});
        return low ? low : high;
    }
    double insideOf(std::size_t i, double t) const {      // un punto del tratto i, 0<t<1
        const double a = i ? cuts[i - 1].at : cuts[0].at - 40 * t * t * t - 0.4 * t, b = i < cuts.size() ? cuts[i].at : cuts.back().at + 40 * t * t * t + 0.4 * t;
        return i == 0 ? a : i == cuts.size() ? b : a + (b - a) * t;
    }
    // piecewise(x<1,A,x>1,B): nei confini in cui la derivata manca non vale nessun tratto.
    E joined(E Piece::*what, bool strict) const {
        std::vector<E> a;
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            if (!strict && i + 1 == pieces.size()) { a.push_back(pieces[i].*what); break; }
            a.push_back(strict ? between(i, i && smooth[i - 1], i < cuts.size() && smooth[i]) : rel("<", var(x), cuts[i].value));
            a.push_back(pieces[i].*what);
        }
        return fn("piecewise", a);
    }
    E withCuts() const {                   // f: tratti e valori nei confini
        std::vector<E> a;
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            a.push_back(between(i)); a.push_back(pieces[i].g);
            if (i < cuts.size() && cuts[i].image) { a.push_back(rel("=", var(x), cuts[i].value)); a.push_back(cuts[i].image); }
        }
        return fn("piecewise", a);
    }
    E shown(E Piece::*what) const { return std::all_of(pieces.begin(), pieces.end(), [&](const Piece& p) { return same(p.*what, pieces[0].*what); }) ? pieces[0].*what : joined(what, false); }
    void open() {
        if (T || !(contains(f, Op::Fn, "abs") || contains(f, Op::Fn, "sign") || contains(f, Op::Fn, "piecewise")) || contains(f, Op::Fn, "floor") || contains(f, Op::Fn, "ceil")) return;
        const auto saved = m.notes;
        try {
            std::vector<E> units;
            const std::function<void(const E&)> walk = [&](const E& e) {
                if ((isFn(e, "abs") || isFn(e, "sign")) && containsVar(e->args[0], x)) units.push_back(e->args[0]);
                if (isFn(e, "piecewise"))
                    for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) {
                        const std::function<void(const E&)> relations = [&](const E& c) { if (c->op == Op::Rel) units.push_back(sub(c->args[0], c->args[1])); else for (const E& a : c->args) relations(a); };
                        relations(e->args[i]);
                    }
                for (const E& a : e->args) walk(a);
            };
            walk(f);
            std::vector<Point> found;
            for (const E& u : units) {
                if (!containsVar(u, x)) continue;
                const Roots r = m.solve(u, num(0), x);
                if (r.all || r.region || r.numeric) { m.notes = saved; return; }
                for (const Root& q : r.list) { if (q.family || q.approximate) { m.notes = saved; return; } addPoint(found, q); }
            }
            sort(found);
            if (found.empty() || found.size() > 8) { m.notes = saved; return; }
            cuts = found;
            for (std::size_t i = 0; i <= cuts.size(); ++i) {
                double v = insideOf(i, 0.4371);                       // un punto del tratto dove gli argomenti esistono
                for (double t : {0.4371, 0.2113, 0.1019, 0.0517, 0.0211}) {
                    v = insideOf(i, t);
                    if (std::all_of(units.begin(), units.end(), [&](const E& u) { return value(u, v).ok(); })) break;
                }
                const std::function<E(const E&)> here = [&](const E& e) -> E {
                    if (e->args.empty() || !containsVar(e, x)) return e;
                    if (isFn(e, "piecewise")) {
                        Env at = m.env;
                        at.set(x, v);
                        for (std::size_t k = 0; k + 1 < e->args.size(); k += 2) { const auto t = holds(e->args[k], at); if (!t) throw Refusal{""}; if (*t) return here(e->args[k + 1]); }
                        if (e->args.size() % 2 == 0) throw Refusal{""};
                        return here(e->args.back());
                    }
                    if (isFn(e, "abs") || isFn(e, "sign")) {
                        const Value u = value(e->args[0], v);
                        if (!u.ok() || std::abs(u.real()) <= 8 * u.error) throw Refusal{""};
                        if (isFn(e, "sign")) return num(u.real() > 0 ? 1 : -1);
                        const E in = here(e->args[0]);
                        return u.real() > 0 ? in : neg(in);
                    }
                    std::vector<E> a;
                    for (const E& c : e->args) a.push_back(here(c));
                    return std::make_shared<Expr>(e->op, e->text, std::move(a));
                };
                Piece p;
                p.g = m.simplest(here(f));
                for (int k = 1; k < 9; ++k) {                       // gli stessi valori della funzione, nel suo tratto
                    const double w = insideOf(i, k * 0.1113);
                    const Value a = value(f, w), b = value(p.g, w);
                    if (compare(a, b) == Match::Different || a.state != b.state) throw Refusal{""};
                }
                pieces.push_back(p);
            }
            // |x|·|x| = x²: due tratti con la stessa formula, e la funzione che vale li' in mezzo, sono uno
            for (std::size_t i = cuts.size(); i-- > 0;) {
                if (!same(pieces[i].g, pieces[i + 1].g)) continue;
                const auto here = constantValue(m.simplest(substitute(pieces[i].g, x, cuts[i].base)), m.env);
                if (!cuts[i].image || !here || !near(*here, cuts[i].y)) continue;
                cuts.erase(cuts.begin() + static_cast<std::ptrdiff_t>(i));
                pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(i));
            }
            split_ = !cuts.empty();
        } catch (const Refusal&) {} catch (const Failure&) {} catch (const Message&) {}
        if (!split_) { cuts.clear(); pieces.clear(); }
        m.notes = saved;
    }
    // In qualche confine f non vale come il tratto di destra (che la formula scritta gli darebbe).
    bool jumpsInCuts() const {
        for (std::size_t i = 0; i < cuts.size(); ++i) {
            const auto right = constantValue(m.simplest(substitute(pieces[i + 1].g, x, cuts[i].base)), m.env);
            if (!cuts[i].image || !right || !near(*right, cuts[i].y)) return true;
        }
        return false;
    }
    // Derivata di ogni tratto; nei confini si guarda se le due parti si incollano.
    void derivePieces(E Piece::*from, E Piece::*to) {
        for (Piece& p : pieces) { p.*to = m.derivative(p.*from, x, 1); if (to == &Piece::d) p.flat = isNum(tidy(p.d), 0); }
        smooth.assign(cuts.size(), false);
        for (std::size_t i = 0; i < cuts.size(); ++i) {
            if (!cuts[i].image) continue;
            const E a = substitute(pieces[i].*from, x, cuts[i].base), b = substitute(pieces[i + 1].*from, x, cuts[i].base), c = substitute(pieces[i].*to, x, cuts[i].base), d = substitute(pieces[i + 1].*to, x, cuts[i].base);
            const bool glued = to == &Piece::d ? m.sign(sub(a, cuts[i].image)) == Sign::Zero && m.sign(sub(b, cuts[i].image)) == Sign::Zero : m.sign(sub(a, b)) == Sign::Zero;
            smooth[i] = glued && m.sign(sub(c, d)) == Sign::Zero;
        }
        m.notes.clear();
        for (std::size_t i = 0; i < cuts.size(); ++i) if (!smooth[i]) m.note("con " + human(rel(NotEqual, var(x), cuts[i].value)));
    }
    // Gli zeri di una derivata, tratto per tratto (nei tratti in cui e' nulla non ce ne sono da elencare).
    std::vector<Point> rootsInPieces(E Piece::*what, bool& numeric) {
        std::vector<Point> out;
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            if (!containsVar(pieces[i].*what, x)) continue;
            for (const Point& p : rootsOf(pieces[i].*what, &numeric))
                if ((i == 0 || p.at > cuts[i - 1].at) && (i == cuts.size() || p.at < cuts[i].at)) out.push_back(p);
        }
        sort(out);
        return out;
    }
    // Costante, con il valore: anche il confine, se la funzione ci arriva con lo stesso valore.
    struct Flat { std::size_t piece; E where, value; double y; bool low, high; };
    std::vector<Flat> flats;
    void constants() {
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            if (!pieces[i].flat || !value(f, insideOf(i, 0.41)).ok()) continue;
            const auto y = constantValue(pieces[i].g, m.env);
            if (!y) continue;
            const bool low = i && cuts[i - 1].image && near(cuts[i - 1].y, *y), high = i < cuts.size() && cuts[i].image && near(cuts[i].y, *y);
            guarded("Costante per", [&] {
                const E range = between(i, low, high);
                E where_ = range;
                try { where_ = m.region(needF, &range, x); } catch (const Message&) {}
                flats.push_back({i, where_, pieces[i].g, *y, low, high});
                item("Costante per", where_, "y=" + human(pieces[i].g));
            });
        }
    }

    // ---- insieme dei valori in cui una condizione vale, unita al dominio di f
    void set(const std::string& title, const E& relation, const std::vector<std::vector<Need>>& needs, const char* always, const char* never) {
        guarded(title, [&] {
            std::vector<Need> all;
            for (const auto& l : needs) all.insert(all.end(), l.begin(), l.end());
            E r;
            std::string plain;
            // e^(-x)·sin(x) > 0 dove lo e' sin(x)
            const E about = rate ? rel(relation->text, core(relation->args[0]), num(0)) : relation;
            if (rate) all.erase(std::remove_if(all.begin(), all.end(), [&](const Need& n) { return containsVar(n.u, x) && !contains(n.u, Op::Fn, "sin") && !contains(n.u, Op::Fn, "cos") && !contains(n.u, Op::Fn, "tan"); }), all.end());
            if (spanLow) { mixedSet(title, relation, all); return; }
            const auto whole = [&] { try { r = m.region(all, &about, x); } catch (const Message& w) { plain = w.text.find("Vera") == 0 ? always : never; } };
            if (!split_) whole();
            else try { whole(); } catch (const Refusal&) {
                m.notes.clear();
                if (relation->args[0] == f) {                      // con i valori nei confini
                    const E written = rel(relation->text, withCuts(), num(0));
                    try { r = m.region(needF, &written, x); } catch (const Message& w) { plain = w.text.find("Vera") == 0 ? always : never; }
                } else {
                    r = byPieces(relation);
                    if (!r) plain = never;
                }
            }
            if (r) {
                // controllo con i valori: dentro vale, fuori no
                for (int k = 0; k < 60; ++k) {
                    Env e = m.env;
                    samplePoint({x}, k, e);
                    if (!evaluate(f, e).ok()) continue;
                    const auto in = holds(r, e), want = holds(relation, e);
                    if (contains(r, Op::Var, letter.c_str()) && T) break;
                    if (in && want && *in != *want) throw Refusal{"Risultato non verificato"};
                }
                std::string n = takeNotes();
                if (r->op == Op::And && r->args[0]->text == NotEqual && title.find("Segno") == std::string::npos) n = "in ogni intervallo, separatamente" + (n.empty() ? "" : "; " + n);
                if (r->op == Op::Rel && r->text == NotEqual && title.find("Segno") == std::string::npos) n = "in ogni intervallo, separatamente" + (n.empty() ? "" : "; " + n);
                item(title, r, n);
            } else say(title, plain);
        });
    }

    // Q·R con R qualsiasi: il segno esatto dove i due fattori concordano; altrimenti un'indagine numerica
    // nell'intervallo dichiarato.
    void mixedSet(const std::string& title, const E& relation, const std::vector<Need>& all) {
        const E& g = relation->args[0];
        const bool positive = relation->text == ">";
        try { if (const E r = waveSign(g, positive, all)) { item(title, r, takeNotes()); return; } } catch (const Refusal&) {}
        m.notes.clear();
        // confini: zeri di g, bordi del dominio e punti in cui g manca
        struct Cut { double at; E value; };
        std::vector<Cut> cuts_{{from, spanLow}, {to, spanHigh}};
        const auto put = [&](double v, const E& e) { if (v > from && v < to && std::none_of(cuts_.begin(), cuts_.end(), [&](const Cut& c) { return near(c.at, v); })) cuts_.push_back({v, e}); };
        for (const Need& n : all) {
            if (!containsVar(n.u, x)) continue;
            const Roots r = m.solve(n.u, num(0), x);
            for (const Root& q : r.list) {
                if (!q.family) { put(q.at, q.value); continue; }
                Root moved = q;                                    // i valori della famiglia nell'intervallo
                std::vector<std::string> k;
                collectVars(q.value, k);
                const double a = constantValue(substitute(q.value, k[0], num(0)), m.env).value_or(0), s = constantValue(substitute(q.value, k[0], num(1)), m.env).value_or(1) - a;
                for (double i = std::ceil((from - a) / s); a + i * s < to; i += 1) put(a + i * s, m.simplest(substitute(moved.value, k[0], num(static_cast<long long>(i)))));
            }
        }
        for (const Point& p : borders) put(p.at, p.base);
        for (const Point& p : rootsBetween(g)) put(p.at, p.base);
        std::sort(cuts_.begin(), cuts_.end(), [](const Cut& a, const Cut& b) { return a.at < b.at; });
        std::vector<E> parts;
        bool rough = false;
        for (std::size_t i = 0; i + 1 < cuts_.size(); ++i) {
            int yes = 0, no = 0;
            for (int k = 1; k <= 9; ++k) {
                const Value v = value(g, cuts_[i].at + (cuts_[i + 1].at - cuts_[i].at) * (k / 10.0 + 0.0031));
                if (v.state == Value::State::Undefined) { ++no; continue; }
                if (!v.ok() || std::abs(v.real()) <= 8 * v.error) continue;
                ++((v.real() > 0) == positive ? yes : no);
            }
            if (yes && no) throw Refusal{"Segno incerto vicino a " + human(cuts_[i].value)};
            if (!yes) continue;
            rough = true;
            parts.push_back(logical(Op::And, {rel("<", cuts_[i].value, var(x)), rel("<", var(x), cuts_[i + 1].value)}));
        }
        if (parts.empty()) { say(title, "mai (" + span() + ")"); return; }
        item(title, logical(Op::Or, parts), rough ? span() : "");
    }
    // nullptr: g non e' un prodotto di quel tipo
    E waveSign(const E& g, bool positive, const std::vector<Need>& all) {
        const auto w = m.wave(g, x);
        if (!w) return nullptr;
        std::vector<Need> waves, plain;
        for (const Need& n : all) if (containsVar(n.u, x)) (contains(n.u, Op::Fn, "sin") || contains(n.u, Op::Fn, "cos") || contains(n.u, Op::Fn, "tan") ? waves : plain).push_back(n);
        std::vector<E> parts;
        for (int s : {1, -1}) {                                    // R>0 e poi R<0
            E segment, arcs;
            const E a = rel(s > 0 ? ">" : "<", w->R, num(0)), b = rel((s > 0) == positive ? ">" : "<", w->Q, num(0));
            if (containsVar(w->R, x)) { try { segment = m.region(plain, &a, x); } catch (const Message& e) { if (e.text.find("Vera") != 0) continue; } }
            else if ((m.sign(w->R) == Sign::Positive) != (s > 0)) continue;
            try { arcs = m.region(waves, &b, x); } catch (const Message& e) { if (e.text.find("Vera") != 0) continue; }
            if (!segment && !arcs) return nullptr;
            for (const E& p : !segment ? std::vector<E>{nullptr} : segment->op == Op::Or ? segment->args : std::vector<E>{segment})
                for (const E& q : !arcs ? std::vector<E>{nullptr} : arcs->op == Op::Or ? arcs->args : std::vector<E>{arcs}) {
                    std::vector<E> v;
                    for (const E& e : {p, q}) if (e) { if (e->op == Op::And) v.insert(v.end(), e->args.begin(), e->args.end()); else v.push_back(e); }
                    parts.push_back(logical(Op::And, v));
                }
        }
        if (parts.empty()) return nullptr;
        const E out = logical(Op::Or, parts);
        // con k tra −8 e 8 l'insieme deve dare il segno di g
        for (int i = 0; i < 240; ++i) {
            if (i % 16 == 0) Job::checkpoint();
            const double v = from + (to - from) * (i + 0.377) / 240;
            const Value y = value(g, v);
            if (!y.ok() || std::abs(y.real()) <= 1e-9) continue;
            bool in = false;
            for (int k = -40; k <= 40 && !in; ++k) { Env e = m.env; e.set(x, v); e.set("k", k); e.set("n", k); in = holds(out, e).value_or(false); }
            if (in != ((y.real() > 0) == positive)) throw Refusal{"Risultato non verificato"};
        }
        return out;
    }

    // La stessa relazione (g > 0 o g < 0) in ogni tratto, poi l'unione; nullptr: mai vera.
    E byPieces(const E& relation) {
        std::vector<E> parts;
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            const E g = isFn(relation->args[0], "piecewise") ? relation->args[0]->args[2 * i + 1] : pieces[i].g;
            if (!containsVar(g, x)) {
                const Sign s = m.sign(g);
                if ((relation->text == ">") == (s == Sign::Positive) && s != Sign::Zero) parts.push_back(between(i));
                continue;
            }
            std::vector<Need> needs;
            m.needs(g, needs);
            needs.insert(needs.end(), needF.begin(), needF.end());
            const E both = logical(Op::And, {rel(relation->text, g, num(0)), between(i)});
            try { const E r = m.region(needs, &both, x); if (r->op == Op::Or) parts.insert(parts.end(), r->args.begin(), r->args.end()); else parts.push_back(r); } catch (const Message&) {}
        }
        return parts.empty() ? nullptr : logical(Op::Or, parts);
    }

    void domain() {
        m.needs(f, needF);
        guarded("Dominio", [&] {
            E r;
            try { r = m.domain(f, x); } catch (const Message& w) {
                if (w.text.find("Nessun") == 0) throw Refusal{"La funzione non esiste per nessun valore reale"};
                say("Dominio", "ogni " + x + " reale");
                return;
            }
            item("Dominio", r, takeNotes());
        });
    }
    void symmetry() {
        guarded("Simmetrie", [&] {
            const E mirrored = substitute(f, x, neg(var(x)));
            const auto compareWith = [&](const E& g) -> int {              // 1 si', 0 no (un punto lo smentisce), -1 non si sa
                CheckOptions o;
                o.points = 12;
                const Check a = equalValues(f, g, m.env, o);
                if (!a.where.empty()) return 0;
                return a.ok && equalValues(g, f, m.env, o).ok ? 1 : -1;
            };
            const int even = compareWith(mirrored), odd = even == 1 ? 0 : compareWith(neg(mirrored));
            const std::string turns = T && !shift && !rate ? "periodica, periodo " + human(T) : std::string();
            const auto with = [&](const std::string& s) { return turns.empty() ? s : s + "; " + turns; };
            if (even == 1) say("Simmetrie", with("pari: f(-" + x + ")=f(" + x + "), asse y"));
            else if (odd == 1) say("Simmetrie", with("dispari: f(-" + x + ")=-f(" + x + "), origine"));
            else if (even == 0 && odd == 0) say("Simmetrie", with("n\xC3\xA9 pari n\xC3\xA9 dispari"));
            else throw Refusal{"Troppo pochi valori per decidere"};
        });
    }
    void axes() {
        guarded("Intersezione con l'asse y", [&] {
            const E at0 = substitute(f, x, num(0));
            const Value v = value(f, 0);
            // x^(3-3x): il double di 0^3 esiste, ma il dominio dichiarato e' x>0
            std::vector<Need> list;
            for (const Need& n : needF) list.push_back({n.kind, substitute(n.u, x, num(0))});
            if (v.state == Value::State::Undefined || lives(list) == 0) { say("Intersezione con l'asse y", "nessuna: 0 non \xC3\xA8 nel dominio"); return; }
            const E y = m.simplest(at0);
            if (!Machine::readable(y) || !constantValue(y, m.env)) throw Refusal{"f(0) non trovata"};
            item("Intersezione con l'asse y", rel("=", var("y"), y));
        });
        guarded("Zeri", [&] {
            Roots r;
            if (!spanLow) r = m.solve(f, num(0), x);
            else {
                try { r = m.solve(f, num(0), x); } catch (const Refusal&) { r.numeric = true; }
                if (r.numeric) {                          // con i numeri, nello stesso intervallo delle altre voci
                    std::vector<E> v;
                    zeros = rootsBetween(f);
                    zeros.erase(std::remove_if(zeros.begin(), zeros.end(), [](const Point& p) { return !p.image; }), zeros.end());
                    for (const Point& p : zeros) v.push_back(where(p));
                    if (v.empty()) say("Zeri", "nessuno (" + span() + ")"); else item("Zeri", logical(Op::Or, v), span());
                    return;
                }
            }
            if (split_ && r.numeric && !r.region) {      // tratto per tratto, senza ricerca numerica
                bool rough = false;
                Roots exact;
                for (std::size_t i = 0; i < pieces.size() && !rough; ++i) {
                    if (!containsVar(pieces[i].g, x)) { rough = m.sign(pieces[i].g) == Sign::Zero; continue; }
                    const Roots q = m.solve(pieces[i].g, num(0), x);
                    rough = q.numeric || q.all || q.region;
                    for (const Root& z : q.list) { rough = rough || z.family; if ((i == 0 || z.at > cuts[i - 1].at + 1e-9) && (i == cuts.size() || z.at < cuts[i].at - 1e-9)) exact.list.push_back(z); }
                    if (i < cuts.size() && cuts[i].image && isNum(cuts[i].image, 0)) { Root z; z.value = cuts[i].value; z.at = cuts[i].at; exact.list.push_back(z); }
                }
                if (!rough) r = exact;
                m.notes.clear();
            }
            if (r.all) { say("Zeri", "f=0 in tutto il dominio"); return; }
            if (r.region) { item("Zeri", r.region, takeNotes()); return; }
            for (const Root& s : r.list) addPoint(zeros, s);
            if (spanLow) zeros.erase(std::remove_if(zeros.begin(), zeros.end(), [](const Point& p) { return !p.image; }), zeros.end());
            sort(zeros);
            E set_;
            try { set_ = m.solutionSet(r, x); } catch (const Message&) {
                if (r.numeric) throw Refusal{"Nessuna soluzione trovata"};
                say("Zeri", "nessuno");
                return;
            }
            item("Zeri", set_, takeNotes());
        });
        set("Segno: f>0", rel(">", f, num(0)), {needF}, "positiva in tutto il dominio", "mai positiva");
        set("Segno: f<0", rel("<", f, num(0)), {needF}, "negativa in tutto il dominio", "mai negativa");
    }

    // ---- limiti e asintoti
    std::vector<E> edges;                  // confini tra i tratti di piecewise e sign
    std::vector<Point> borders;            // punti fuori dal dominio, estremi e salti
    void collectBorders() {
        std::vector<E> units;
        for (const Need& n : needF) units.push_back(n.u);
        const std::function<void(const E&)> walk = [&](const E& e) {          // salti dentro il dominio
            if (isFn(e, "sign")) { units.push_back(e->args[0]); edges.push_back(e->args[0]); }
            if (isFn(e, "piecewise"))
                for (std::size_t i = 0; i + 1 < e->args.size(); i += 2) {
                    const std::function<void(const E&)> relations = [&](const E& c) {
                        if (c->op == Op::Rel) { units.push_back(sub(c->args[0], c->args[1])); edges.push_back(units.back()); }
                        else for (const E& a : c->args) relations(a);
                    };
                    relations(e->args[i]);
                }
            for (const E& a : e->args) walk(a);
        };
        walk(f);
        if (contains(f, Op::Fn, "floor") || contains(f, Op::Fn, "ceil")) throw Refusal{"Funzione con infiniti salti"};
        for (const E& u : units) {
            if (!containsVar(u, x)) continue;
            for (const Point& p : rootsOf(u)) if (std::none_of(borders.begin(), borders.end(), [&](const Point& q) { return near(p.at, q.at); })) borders.push_back(p);
        }
        sort(borders);
        m.notes.clear();
    }
    static std::string arrow(const std::string& x, const std::string& to, int side) { return x + "\xE2\x86\x92" + to + (side < 0 ? " da sinistra" : side > 0 ? " da destra" : ""); }
    void limits() {
        std::vector<E> vertical;
        std::vector<std::string> removable, jumps;
        bool verticalKnown = guarded("Limiti ai bordi del dominio", [&] { collectBorders(); });
        if (!verticalKnown) limitsComplete = false;
        for (const Point& p : borders) {
            E side[2];
            bool have[2] = {false, false};
            for (int s : {-1, 1}) {
                if (!m.definedNear(f, x, p.at, s)) continue;
                const std::string title = "Limite " + arrow(x, human(p.approximate ? p.base : p.value), s);
                bool swings = false;
                if (!guarded(title, [&] {
                        E v;
                        try { v = p.approximate ? nullptr : m.limit(f, x, p.base, s); }
                        catch (const Message& w) { if (w.text.find("oscilla") == std::string::npos) throw; swings = true; say(title, "non esiste: la funzione oscilla"); return; }
                        if (!v) throw Refusal{"Il punto \xC3\xA8 noto solo in modo approssimato"};
                        side[s > 0] = v;
                        have[s > 0] = true;
                    })) { limitsComplete = verticalKnown = false; continue; }
                if (swings) { limitsComplete = false; continue; }
                const E& v = side[s > 0];
                const auto lv = infinity(v) ? std::optional<double>(infinity(v) * Inf) : constantValue(v, m.env);
                if (lv) levels.push_back(*lv); else limitsComplete = false;
                if (p.image && lv && near(p.y, *lv)) continue;                // continua: f(p) dice gia' tutto
                if (!(spanLow && infinity(v) && borders.size() > 4)) item(title, v);      // tan(x)/x: una voce per ogni polo sarebbero troppe
                if (infinity(v)) {
                    if (std::none_of(vertical.begin(), vertical.end(), [&](const E& o) { return same(o, p.value); })) { vertical.push_back(p.value); m.plot.vertical.push_back(p.at); }
                }
            }
            if (have[0] && have[1] && !infinity(side[0]) && !infinity(side[1])) {
                const auto a = constantValue(side[0], m.env), b = constantValue(side[1], m.env);
                if (a && b && near(*a, *b) && (!p.image || !near(p.y, *a))) removable.push_back(human(where(p)));
                else if (a && b && !near(*a, *b)) jumps.push_back(human(where(p)));
            }
        }
        const auto joined = [](const std::vector<std::string>& v) { std::string s; for (const auto& t : v) s += (s.empty() ? "" : ", ") + t; return s; };
        if (!removable.empty()) say("Discontinuit\xC3\xA0 eliminabile", joined(removable));
        if (!jumps.empty()) say("Discontinuit\xC3\xA0 con salto", joined(jumps));
        if (verticalKnown || !vertical.empty()) {
            if (vertical.empty()) say("Asintoti verticali", "nessuno");
            else {
                std::vector<E> v;
                for (const E& p : vertical) v.push_back(rel("=", var(x), p));
                item("Asintoti verticali", logical(Op::Or, v), T ? letter + " intero qualsiasi" : spanLow && vertical.size() > 2 ? "cercati solo tra " + human(spanLow) + " e " + human(spanHigh) : verticalKnown ? "" : "possono mancarne");
            }
        } else missing("Asintoti verticali", "servono i limiti ai bordi del dominio");
        for (int s : {-1, 1}) atInfinity(s);
    }
    bool d0() { return m.zero(m.ask(G::Diff, {f, var(x)})); }
    void atInfinity(int s) {
        const std::string to = s < 0 ? "-\xE2\x88\x9E" : "+\xE2\x88\x9E", title = "Limite " + arrow(x, to, 0), name = "Asintoto per " + arrow(x, to, 0);
        // la funzione arriva fin li'?
        int yes = 0, no = 0;
        for (double v : {1.70037e3, 2.300041e4, 3.10000713e5, 4.70000037e6, 5.900000171e7}) { const Value y = value(f, s * v); if (y.state == Value::State::Undefined) ++no; else ++yes; }
        if (no > yes) { say(title, "la funzione non esiste per " + arrow(x, to, 0)); return; }
        if (T && !shift && !rate) {
            const bool constant_ = d0();
            say(title, constant_ ? "la funzione \xC3\xA8 costante" : "non esiste: funzione periodica");
            say(name, constant_ ? "la funzione stessa" : "nessun asintoto orizzontale");
            return;
        }
        const E point = s < 0 ? neg(constant("inf")) : constant("inf");
        E l;
        std::string oscillates;
        if (!guarded(title, [&] { try { l = m.limit(f, x, point, 0); } catch (const Message& w) { oscillates = w.text; } })) { limitsComplete = false; missing(name, "serve il limite"); return; }
        if (!l) {
            say(title, "non esiste: la funzione oscilla");
            // quanto oscilla? Se l'ampiezza cresce, nessun massimo o minimo e' assoluto
            if (rate) {
                const Sign grows = m.sign(rate);
                const E q = core(f);
                double lo = 0, hi = 0;
                for (int k = 0; k < 64; ++k) { const Value v = value(q, turn * (k + 0.137) / 64); if (v.ok()) { lo = std::min(lo, v.real()); hi = std::max(hi, v.real()); } }
                if (grows == (s > 0 ? Sign::Positive : Sign::Negative)) { if (hi > 1e-6) levels.push_back(Inf); if (lo < -1e-6) levels.push_back(-Inf); }
                else limitsComplete = false;
            }
            else if (!T) limitsComplete = false;
            say(name, "nessun asintoto orizzontale");
            return;
        }
        item(title, l);
        if (!infinity(l)) {
            const auto v = constantValue(l, m.env);
            if (v) levels.push_back(*v); else limitsComplete = false;
            item(name, rel("=", var("y"), l), "orizzontale");
            if (v) m.plot.lines.push_back({0, *v});
            return;
        }
        levels.push_back(infinity(l) * Inf);
        guarded(name, [&] {
            const E slope_ = m.limit(m.simplest(mul({f, inv(var(x))})), x, point, 0);
            if (infinity(slope_) || isNum(slope_, 0)) { say(name, "nessuno"); return; }
            E q;
            try { q = m.limit(tidy(sub(f, mul({slope_, var(x)}))), x, point, 0); } catch (const Message&) { say(name, "nessuno"); return; }
            if (infinity(q)) { say(name, "nessuno"); return; }
            const auto a = constantValue(slope_, m.env), b = constantValue(q, m.env);
            if (!a || !b) throw Refusal{"Coefficienti non trovati"};
            item(name, rel("=", var("y"), tidy(add({mul({slope_, var(x)}), q}))), "obliquo");
            if (std::none_of(m.plot.lines.begin(), m.plot.lines.end(), [&](const Plot::Line& o) { return near(o.m, *a) && near(o.q, *b); })) m.plot.lines.push_back({*a, *b});
        });
    }

    // ---- derivate
    // I punti in cui g manca (o ha uno spigolo) mentre f esiste.
    std::vector<Point> gaps(const std::vector<Need>& needs) {
        std::vector<Point> out;
        for (const Need& n : needs) {
            if (!containsVar(n.u, x)) continue;
            for (const Point& p : rootsOf(n.u)) if (p.image && std::none_of(out.begin(), out.end(), [&](const Point& q) { return near(p.at, q.at); })) out.push_back(p);
        }
        for (const Point& p : borders) if (p.image && std::none_of(out.begin(), out.end(), [&](const Point& q) { return near(p.at, q.at); })) out.push_back(p);
        return out;
    }
    // Segno di g accanto a p (side): lo stesso a tre distanze, altrimenti 2.
    int signNear(const E& g, const Point& p, int side, double room) const {
        int s = 2;
        for (double k : {0.3, 0.03, 0.003}) {
            const Value v = value(g, p.at + side * room * k);
            if (v.state == Value::State::Undefined) return 3;                 // li' non esiste
            const int now = v.ok() && v.z == std::complex<double>{} && v.error == 0 ? 0 : !v.ok() || std::abs(v.real()) <= 8 * v.error ? 2 : v.real() > 0 ? 1 : -1;
            if (now == 2 || (s != 2 && now != s)) return 2;
            s = now;
        }
        return s;
    }
    double roomAt(const std::vector<Point>& all, const Point& p) const {
        double room = std::max(1.0, std::abs(p.at)) * 0.5;
        const auto shrink = [&](double other) { const double g = std::abs(other - p.at); if (g > 1e-9) room = std::min(room, g / 2); };
        for (const Point& q : all) for (int k : {-1, 0, 1}) shrink(q.at + (T ? k * turn : 0));
        for (const Point& q : borders) for (int k : {-1, 0, 1}) shrink(q.at + (T ? k * turn : 0));
        return room;
    }
    bool continuousAt(const Point& p, double room) const {
        const double here = p.y;
        for (int s : {-1, 1}) {
            const Value a = value(f, p.at + s * room * 1e-3), b = value(f, p.at + s * room * 1e-6);
            if (!a.ok() || !b.ok()) continue;
            const double far = std::abs(a.real() - here), close_ = std::abs(b.real() - here);
            if (close_ > 1e-3 && close_ > 0.5 * far) return false;
        }
        return true;
    }
    void first() {
        if (!guarded("Derivata prima", [&] {
                if (split_) {
                    try { derivePieces(&Piece::g, &Piece::d); }
                    catch (const Refusal&) { split_ = false; }
                }
                d1 = split_ ? joined(&Piece::d, true) : m.derivative(f, x, 1);
                item("Derivata prima", split_ ? shown(&Piece::d) : d1, takeNotes());
            }) || !d1) {
            missing("Crescenza e decrescenza", "serve la derivata prima");
            missing("Massimi e minimi", "serve la derivata prima");
            return;
        }
        m.needs(d1, need1);
        if (split_) { for (std::size_t i = 0; i < cuts.size(); ++i) if (!smooth[i]) need1.push_back({Need::Kind::NonZero, sub(var(x), cuts[i].value)}); }
        else for (const E& u : edges)                         // tra due tratti con pendenze diverse y' non esiste
            guarded("", [&] {
                for (const Point& p : rootsOf(u)) {
                    const Value a = value(d1, p.at - 1e-7), b = value(d1, p.at + 1e-7);
                    if (!a.ok() || !b.ok() || std::abs(a.real() - b.real()) > 1e-3 * (1 + std::abs(a.real()))) { need1.push_back({Need::Kind::NonZero, u}); break; }
                }
            });
        if (split_) constants();
        set("Crescente per", rel(">", d1, num(0)), {needF, need1}, "tutto il dominio (in ogni suo intervallo)", "mai");
        set("Decrescente per", rel("<", d1, num(0)), {needF, need1}, "tutto il dominio (in ogni suo intervallo)", "mai");
        guarded("Massimi e minimi", [&] {
            bool numeric = false;
            if (isNum(tidy(d1), 0) && !contains(f, Op::Fn, "sign") && !contains(f, Op::Fn, "piecewise")) { say("Massimi e minimi", "funzione costante a tratti"); return; }
            std::vector<Point> all;
            for (const Point& p : split_ ? rootsInPieces(&Piece::d, numeric) : rootsOf(d1, &numeric)) if (p.image) all.push_back(p);
            for (const Point& p : gaps(need1)) if (std::none_of(all.begin(), all.end(), [&](const Point& q) { return near(p.at, q.at); })) all.push_back(p);
            sort(all);
            m.notes.clear();
            struct Found { Point p; int kind; bool edge; double y; E flat; };
            std::vector<Found> found;
            for (const Flat& c : flats) {
                // il tratto intero: che cosa fa la funzione subito fuori?
                int above = 0, below = 0, sides = 0;
                for (int s : {-1, 1}) {
                    const bool end = s < 0 ? c.piece == 0 : c.piece == cuts.size();
                    if (end) continue;
                    const Point& edge = cuts[s < 0 ? c.piece - 1 : c.piece];
                    const Value v = value(f, edge.at + s * roomAt(cuts, edge) * 0.003);
                    const double beyond = !(s < 0 ? c.low : c.high) && edge.image ? edge.y : v.ok() ? v.real() : c.y;     // un salto nel confine stesso
                    if (v.state == Value::State::Undefined && !edge.image) continue;
                    ++sides;
                    if (near(beyond, c.y)) continue;
                    ++(beyond > c.y ? above : below);
                }
                Point p;
                p.at = c.piece ? cuts[c.piece - 1].at : cuts[0].at;
                if (c.piece && !c.low) p.at = insideOf(c.piece, 0.5);
                if (!c.piece && !c.high) p.at = insideOf(0, 0.5);
                p.y = c.y;
                p.image = c.value;
                if (sides && above == sides) found.push_back({p, 2, false, c.y, c.where});
                else if (sides && below == sides) found.push_back({p, 1, false, c.y, c.where});
            }
            const auto inFlat = [&](const Point& p) { return std::any_of(flats.begin(), flats.end(), [&](const Flat& c) { return (c.low && near(cuts[c.piece - 1].at, p.at)) || (c.high && near(cuts[c.piece].at, p.at)); }); };
            for (const Point& p : all) {
                if (inFlat(p)) continue;
                const double room = roomAt(all, p);
                const int left = signNear(d1, p, -1, room), right = signNear(d1, p, 1, room);
                if (left == 2 || right == 2) throw Refusal{"Segno di y\xE2\x80\xB2 incerto vicino a " + human(where(p))};
                if (left == 3 && right == 3) continue;                       // punto isolato
                const double here = p.y;
                int above = 0, below = 0, sides = 0;                         // confronto diretto dei valori
                for (int s : {-1, 1}) {
                    if ((s < 0 ? left : right) == 3) continue;
                    ++sides;
                    const Value v = value(f, p.at + s * room * 0.03);
                    if (v.ok() && v.real() > here) ++above;
                    if (v.ok() && v.real() < here) ++below;
                }
                const int kind = below == sides ? 1 : above == sides ? 2 : 0;
                // la derivata dice lo stesso? (vale se f e' continua nel punto)
                const bool rises = (left == 3 || left > 0) && (right == 3 || right < 0), falls = (left == 3 || left < 0) && (right == 3 || right > 0);
                if (continuousAt(p, room) && kind != (rises ? 1 : falls ? 2 : 0)) throw Refusal{"Risultato non verificato"};
                if (kind) found.push_back({p, kind, left == 3 || right == 3, here, nullptr});
            }
            const std::string note_ = numeric ? spanLow ? span() : "metodo numerico: possono mancarne" : "";
            for (int kind : {1, 2}) {
                const char* name_ = kind == 1 ? "Massimo" : "Minimo";
                double best = kind == 1 ? -Inf : Inf;
                for (const Found& e : found) best = kind == 1 ? std::max(best, e.y) : std::min(best, e.y);
                double level = kind == 1 ? -Inf : Inf;
                for (double l : levels) level = kind == 1 ? std::max(level, l) : std::min(level, l);
                bool any = false;
                for (const Found& e : found) {
                    if (e.kind != kind) continue;
                    any = true;
                    const bool top = near(e.y, best) && (kind == 1 ? best >= level - 1e-9 : best <= level + 1e-9);
                    std::string title = name_;
                    if (limitsComplete && !numeric) title += top ? " assoluto" : " relativo";
                    if (e.flat) {
                        std::vector<E> v = e.flat->op == Op::And ? e.flat->args : std::vector<E>{e.flat};
                        v.push_back(rel("=", var("y"), e.p.image));
                        item(title, logical(Op::And, v), "in ogni punto del tratto");
                        m.plot.marks.push_back({e.p.at, e.y, static_cast<std::uint8_t>(kind)});
                        continue;
                    }
                    if (e.edge) title += " (estremo del dominio)";
                    else if (!slopeAt(e.p)) title += " (y\xE2\x80\xB2 non esiste)";
                    item(title, pointAndImage(e.p), note_);
                    m.plot.marks.push_back({e.p.at, e.y, static_cast<std::uint8_t>(kind)});
                }
                if (!any) say(kind == 1 ? "Massimi" : "Minimi", numeric ? "nessuno trovato (metodo numerico)" : "nessuno");
            }
        });
    }
    // f continua, y' no: punto angoloso, cuspide, flesso a tangente verticale (che sta tra i flessi).
    void corners() {
        guarded("Punti di non derivabilit\xC3\xA0", [&] {
            for (const Point& p : gaps(need1)) {
                if (p.approximate || slopeAt(p)) continue;
                if (!m.definedNear(f, x, p.at, -1) || !m.definedNear(f, x, p.at, 1) || !continuousAt(p, roomAt(borders, p))) continue;
                E side[2];
                bool known = true;
                std::size_t k = 0;
                while (split_ && k < cuts.size() && cuts[k].at < p.at - 1e-9) ++k;
                const bool cut = split_ && k < cuts.size() && near(cuts[k].at, p.at);
                for (int s : {-1, 1}) {
                    const E g = !split_ ? d1 : pieces[cut && s > 0 ? k + 1 : k].d;
                    try { side[s > 0] = containsVar(g, x) ? m.limit(g, x, p.base, s) : g; } catch (const Message&) {} catch (const Refusal&) {}
                    if (side[s > 0]) continue;
                    // x^(-1/3) a sinistra di 0: i valori crescono senza fermarsi, sempre con lo stesso segno
                    double before = 0;
                    int sign_ = 0;
                    bool grows = true;
                    for (double h : {1e-2, 1e-4, 1e-6, 1e-8, 1e-10}) {
                        const Value v = value(g, p.at + s * h);
                        grows = grows && v.ok() && std::abs(v.real()) > 1.5 * before && (!sign_ || (v.real() > 0) == (sign_ > 0));
                        if (!grows) break;
                        before = std::abs(v.real());
                        sign_ = v.real() > 0 ? 1 : -1;
                    }
                    if (grows && before > 100) side[s > 0] = sign_ > 0 ? constant("inf") : neg(constant("inf")); else known = false;
                }
                if (!known) { missing("Tipo del punto " + human(where(p)), "limiti della derivata non trovati"); continue; }
                const int a = infinity(side[0]), b = infinity(side[1]);
                if (a && a == b) continue;
                if (!a && !b && m.sign(sub(side[0], side[1])) == Sign::Zero) continue;
                const auto shown = [&](const E& v) { return infinity(v) > 0 ? std::string("+\xE2\x88\x9E") : human(v); };
                item(a && b ? "Cuspide" : "Punto angoloso", pointAndImage(p), "y\xE2\x80\xB2\xE2\x86\x92" + shown(side[0]) + " da sinistra, " + shown(side[1]) + " da destra");
            }
        });
    }
    void second() {
        if (!d1) { missing("Derivata seconda", "serve la derivata prima"); missing("Concavit\xC3\xA0 e flessi", "serve la derivata seconda"); return; }
        if (!guarded("Derivata seconda", [&] {
                if (split_) {
                    const std::vector<bool> first_ = smooth;
                    derivePieces(&Piece::d, &Piece::d2);
                    for (std::size_t i = 0; i < smooth.size(); ++i) smooth[i] = smooth[i] && first_[i];
                    d2 = joined(&Piece::d2, true);
                    m.notes.clear();
                    for (std::size_t i = 0; i < cuts.size(); ++i) if (!smooth[i]) m.note("con " + human(rel(NotEqual, var(x), cuts[i].value)));
                    item("Derivata seconda", shown(&Piece::d2), takeNotes());
                } else {
                    d2 = m.derivative(d1, x, 1);
                    item("Derivata seconda", d2, takeNotes());
                }
            }) || !d2) { missing("Concavit\xC3\xA0 e flessi", "serve la derivata seconda"); return; }
        m.needs(d2, need2);
        set("Concava verso l'alto per", rel(">", d2, num(0)), {needF, need1, need2}, "tutto il dominio (in ogni suo intervallo)", "mai");
        set("Concava verso il basso per", rel("<", d2, num(0)), {needF, need1, need2}, "tutto il dominio (in ogni suo intervallo)", "mai");
        guarded("Flessi", [&] {
            if (isNum(tidy(d2), 0) || (split_ && std::all_of(pieces.begin(), pieces.end(), [](const Piece& p) { return isNum(tidy(p.d2), 0); }))) { say("Flessi", "nessuno"); return; }
            bool numeric = false;
            std::vector<Point> all;
            for (const Point& p : split_ ? rootsInPieces(&Piece::d2, numeric) : rootsOf(d2, &numeric)) if (p.image) all.push_back(p);
            if (split_) for (const Point& p : cuts) if (p.image) all.push_back(p);
            for (const Point& p : gaps(need2)) if (std::none_of(all.begin(), all.end(), [&](const Point& q) { return near(p.at, q.at); })) all.push_back(p);
            sort(all);
            m.notes.clear();
            bool any = false;
            for (const Point& p : all) {
                const double room = roomAt(all, p);
                const int left = signNear(d2, p, -1, room), right = signNear(d2, p, 1, room);
                if (left == 2 || right == 2) throw Refusal{"Segno di y\xE2\x80\xB3 incerto vicino a " + human(where(p))};
                if (left == 3 || right == 3 || left * right >= 0 || !continuousAt(p, room)) continue;
                const Value s = value(d1, p.at);
                std::string kind = "Flesso";
                if (slopeAt(p) && s.ok() && std::abs(s.real()) <= 32 * s.error + 1e-12) kind += " a tangente orizzontale";
                else if (!slopeAt(p)) {
                    // y' tende allo stesso infinito dai due lati, o e' uno spigolo (non un flesso)
                    const Value a = value(d1, p.at - room * 1e-7), b = value(d1, p.at + room * 1e-7);
                    if (!a.ok() || !b.ok() || (a.real() > 0) != (b.real() > 0) || std::abs(a.real()) < 50 || std::abs(b.real()) < 50) continue;
                    kind += " a tangente verticale";
                }
                any = true;
                item(kind, pointAndImage(p), numeric ? spanLow ? span() : "metodo numerico: possono mancarne" : "");
                m.plot.marks.push_back({p.at, p.y, 3});
            }
            if (!any) say("Flessi", numeric ? "nessuno trovato (metodo numerico)" : "nessuno");
        });
    }

    // ---- finestra del grafico: tutti i punti notevoli, senza farsi tirare dai poli
    void window() {
        Plot& p = m.plot;
        for (const Point& z : zeros) p.marks.push_back({z.at, 0, 0});
        double lo = Inf, hi = -Inf;
        const auto take = [&](double v) { if (std::abs(v) < 1e6) { lo = std::min(lo, v); hi = std::max(hi, v); } };
        for (const auto& k : p.marks) take(k.x);
        for (double v : p.vertical) take(v);
        for (const Point& b : borders) take(b.at);
        if (T) {
            lo = -turn; hi = turn;
            p.marks.erase(std::remove_if(p.marks.begin(), p.marks.end(), [&](const Plot::Mark& k) { return k.x < lo || k.x > hi; }), p.marks.end());
        }
        else if (lo > hi) { lo = -5; hi = 5; }
        else { const double pad = std::max(2.0, (hi - lo) * 0.8); lo -= pad; hi += pad; if (lo > 0 && lo < 0.5 * hi) lo = -0.1 * hi; if (hi < 0 && hi > 0.5 * lo) hi = -0.1 * lo; }
        std::vector<double> y;
        for (int i = 0; i <= 240; ++i) { if (i % 64 == 0) Job::checkpoint(); const Value v = value(f, lo + (hi - lo) * i / 240); if (v.ok()) y.push_back(v.real()); }
        double bottom = Inf, top = -Inf;
        for (const auto& k : p.marks) { bottom = std::min(bottom, k.y); top = std::max(top, k.y); }
        for (const auto& l : p.lines) if (l.m == 0) { bottom = std::min(bottom, l.q); top = std::max(top, l.q); }
        std::sort(y.begin(), y.end());
        if (!y.empty()) {                                                    // i quattro quinti centrali dei valori
            const double a = y[y.size() / 10], b = y[y.size() - 1 - y.size() / 10], span = top - bottom > 0 ? std::max(0.5, top - bottom) : std::max(1.0, std::min(b - a, 1e6));
            if (bottom > top) { bottom = a; top = b; }
            bottom = std::max(std::min(bottom, a), bottom - 2 * span);
            top = std::min(std::max(top, b), top + 2 * span);
        }
        if (!(bottom < top)) { const double c = std::isfinite(bottom) ? bottom : 0; bottom = c - 3; top = c + 3; }
        const double pad = (top - bottom) * 0.15;
        p.xmin = lo; p.xmax = hi; p.ymin = std::min(bottom - pad, 0.0 - pad * 0.3); p.ymax = std::max(top + pad, pad * 0.3);
        if (T && p.marks.size() < MaxMarks / 3) {                             // la finestra e' di due giri
            const std::size_t n = p.marks.size(), v = p.vertical.size();
            const double rise = shift ? constantValue(shift, m.env).value_or(0) : 0;
            if (rise != 0) { p.ymin -= std::abs(rise); p.ymax += std::abs(rise); }
            for (std::size_t i = 0; i < n; ++i) {
                const double y = rate ? value(f, p.marks[i].x - turn).real() : p.marks[i].y - rise;
                p.marks.push_back({p.marks[i].x - turn, y, p.marks[i].kind});
                p.ymin = std::min(p.ymin, y); p.ymax = std::max(p.ymax, y);
            }
            for (std::size_t i = 0; i < v; ++i) p.vertical.push_back(p.vertical[i] - turn);
        }
        if (p.marks.size() > MaxMarks) p.marks.resize(MaxMarks);
        if (p.vertical.size() > MaxMarks) p.vertical.resize(MaxMarks);
    }
    // Il testo per Graph, se il suo parser lo legge con gli stessi valori.
    void graph() {
        std::string t = graphText(f, x, m.env);
        if (t.empty() && isFn(f, "piecewise")) {         // un tratto per riga, ciascuno con il suo intervallo: «x^2,[-3,0]»
            for (std::size_t i = 0; i < f->args.size(); i += 2) {
                const bool last = i + 1 == f->args.size();
                const std::string body = graphText(f->args[last ? i : i + 1], x, m.env);
                std::vector<double> cuts{-1e6, 1e6};
                for (const Point& b : borders) cuts.push_back(b.at);
                std::sort(cuts.begin(), cuts.end());
                for (std::size_t k = 0; k + 1 < cuts.size() && !body.empty(); ++k) {
                    Env e = m.env;
                    e.set(x, cuts[k] + (cuts[k + 1] - cuts[k]) * 0.4371);
                    bool here = last || holds(f->args[i], e).value_or(false);
                    for (std::size_t j = 0; j < i; j += 2) here = here && !holds(f->args[j], e).value_or(true);
                    char b[80];
                    std::snprintf(b, sizeof b, ",[%.10g,%.10g]", cuts[k], cuts[k + 1]);
                    if (here) t += (t.empty() ? "" : "\n") + body + b;
                }
                if (body.empty()) { t.clear(); break; }
            }
        }
        if (t.empty()) { m.plot = Plot{}; missing("Grafico", "Graph non sa disegnare questa funzione"); return; }
        window();
        m.plot.function = t;
    }

    // Funzioni miste. e^(ax)·Q: tutto esatto, con i punti che si ripetono; Q·R e il resto: segno esatto se
    // si puo', le altre voci con i numeri in quattro giri o piu', scritti in ogni voce.
    void mixed() {
        const auto saved = m.notes;
        if (const auto w = m.wave(f, x); w && w->rate) {
            const E factor_ = power(constant("e"), tidy(mul({w->rate, w->T})));
            const E g = m.attempt(G::Diff, {f, var(x)}), h = g ? m.attempt(G::Diff, {g, var(x)}) : nullptr;
            const auto repeats = [&](const E& e) { const auto u = e && Machine::readable(e) ? m.wave(e, x) : std::nullopt; return u && u->rate && equalValues(mul({factor_, e}), substitute(e, x, add({var(x), w->T})), m.env).ok; };
            if (repeats(f) && repeats(g) && repeats(h)) { T = w->T; rate = w->rate; m.notes = saved; return; }
        }
        m.notes = saved;
        // seni e coseni di ax+b soltanto: allora un passo fisso basta a non perdere giri
        double longest = 0, shortest = Inf;
        E turnOf;
        bool plain = true;
        const std::function<void(const E&)> walk = [&](const E& e) {
            if (e->op == Op::Fn && (e->text == "sin" || e->text == "cos" || e->text == "tan") && containsVar(e, x)) {
                const E t = m.period(e, x);
                const auto v = t ? constantValue(t, m.env) : std::nullopt;
                if (!v) { plain = false; return; }
                if (*v > longest) { longest = *v; turnOf = t; }
                shortest = std::min(shortest, *v);
                return;
            }
            for (const E& a : e->args) walk(a);
        };
        walk(f);
        const double least = m.env.angle == AngleUnit::Radian ? 12.5 : m.env.angle == AngleUnit::Degree ? 720 : 800;
        const long long n = longest > 0 ? std::max(2LL, std::llround(std::ceil(least / longest - 1e-9))) : 0;
        m.notes = saved;
        if (!plain || !turnOf || static_cast<double>(n) * longest / shortest > 60) return;
        spanHigh = m.simplest(mul({num(n), turnOf}));
        spanLow = m.simplest(neg(spanHigh));
        to = *constantValue(spanHigh, m.env);
        from = -to;
        m.notes = saved;
    }

    void run() {
        item("Funzione", rel("=", var("y"), f));
        T = m.period(f, x);
        if (!T && (contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") || contains(f, Op::Fn, "tan"))) {
            // x+sin x: y' e' periodica, f cresce di una costante a ogni giro
            const E g = m.attempt(G::Diff, {f, var(x)}), P = g && Machine::readable(g) ? m.period(tidy(g), x) : nullptr;
            const E step = P ? m.simplest(sub(substitute(f, x, add({var(x), P})), f)) : nullptr;
            if (step && !containsVar(step, x) && m.verified(add({f, step}), substitute(f, x, add({var(x), P})))) { T = P; shift = step; }
        }
        if (!T && !shift && (contains(f, Op::Fn, "sin") || contains(f, Op::Fn, "cos") || contains(f, Op::Fn, "tan"))) mixed();
        if (T) { turn = *constantValue(T, m.env); if (x == "k") letter = "n"; }
        domain();
        if (m.details.back().link == Link::Missing && m.details.back().note.find("nessun valore reale") != std::string::npos) return;
        symmetry();
        open();
        if (split_ && (contains(f, Op::Fn, "abs") || contains(f, Op::Fn, "sign"))) item("Tratto per tratto", joined(&Piece::g, false), jumpsInCuts() ? "nei punti di confine vale la formula di partenza" : "");
        axes();
        limits();
        first();
        corners();
        second();
        graph();
        m.notes.clear();
    }
};
} // namespace

std::string graphText(const E& f, const std::string& x, const Env& base) {
    const E g = x == "x" ? f : substitute(f, x, var("x"));
    const std::string t = linear(g);
    Env env = base;
    env.complexNumbers = false;
    int same_ = 0;
    try {
        const ast::NodePtr parsed = parseExpression(t);
        for (int k = 0; k < 40; ++k) {
            samplePoint({"x"}, k, env);
            const Value want = evaluate(g, env);
            if (!want.ok() || want.z.imag() != 0) continue;
            EvalContext c;
            c.bind("x", *env.find("x"));
            const double got = evaluateReal(*parsed, c);
            if (std::abs(got - want.real()) > 1e-8 * (1 + std::abs(got)) + 16 * want.error) return {};
            if (++same_ == 8) break;
        }
    } catch (const std::bad_alloc&) { throw; }
    catch (const std::exception&) { return {}; }
    return same_ >= 3 ? t : std::string();
}

void Machine::study(const E& f, const std::string& x) {
    std::vector<std::string> names;
    collectVars(f, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    if (names.size() > 1) throw Failure{"Argument ERROR: study: al massimo un parametro (ci sono " + names[0] + ", " + names[1] + ")"};
    if (settings.complexNumbers) settings.complexNumbers = env.complexNumbers = false;
    if (!names.empty()) { studyWithParameter(f, x, names[0]); return; }
    if (settings.complexNumbers) settings.complexNumbers = env.complexNumbers = false;   // lo studio e' tra i reali
    details.clear();
    plot = Plot{};
    const auto saved = notes;
    Study s(*this, simplerInput(f), x);
    s.run();
    notes = saved;
}
E Machine::simplerInput(const E& f) { return tidy(f); }

} // namespace fx::cas
