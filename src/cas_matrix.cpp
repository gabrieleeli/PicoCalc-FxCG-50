// CAS: matrici con lettere e sistemi non lineari di due equazioni (v1.34.0, CA-55 e CA-51;
// vedi cas_internal.hpp).
//
// Una matrice e' un elenco di righe. I conti tra matrici li fa questo file, nell'ordine in cui
// sono scritti: la forma canonica riordina i fattori e con le matrici sarebbe sbagliato.
#include "cas_internal.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
using Rows = std::vector<std::vector<E>>;
constexpr std::size_t MaxSide = 6;
bool near(double a, double b) { return std::abs(a - b) <= 1e-7 * std::max({1.0, std::abs(a), std::abs(b)}); }
Rows rowsOf(const E& m) { Rows r; for (const E& a : m->args) r.push_back(a->args); return r; }
E matrixOf(const Rows& r) { std::vector<E> v; for (const auto& a : r) v.push_back(list(a)); return list(v); }
// Valori della matrice con le lettere in un punto; vuota se un elemento non ha valore.
using Numbers = std::vector<std::vector<std::complex<double>>>;
Numbers numbersOf(const Rows& m, const Env& env) {
    Numbers n;
    for (const auto& r : m) { n.emplace_back(); for (const E& e : r) { const Value v = evaluate(e, env); if (!v.ok()) return {}; n.back().push_back(v.z); } }
    return n;
}
std::complex<double> determinantOf(Numbers a) {
    std::complex<double> d = 1;
    const std::size_t n = a.size();
    for (std::size_t c = 0; c < n; ++c) {
        std::size_t best = c;
        for (std::size_t i = c; i < n; ++i) if (std::abs(a[i][c]) > std::abs(a[best][c])) best = i;
        if (std::abs(a[best][c]) == 0) return 0;
        if (best != c) { std::swap(a[best], a[c]); d = -d; }
        d *= a[c][c];
        for (std::size_t i = c + 1; i < n; ++i) { const auto k = a[i][c] / a[c][c]; for (std::size_t j = c; j < n; ++j) a[i][j] -= k * a[c][j]; }
    }
    return d;
}
std::size_t rankOf(Numbers a) {
    double size = 0;
    for (const auto& r : a) for (const auto& v : r) size = std::max(size, std::abs(v));
    std::size_t r = 0;
    for (std::size_t c = 0; !a.empty() && c < a[0].size() && r < a.size(); ++c) {
        std::size_t best = r;
        for (std::size_t i = r; i < a.size(); ++i) if (std::abs(a[i][c]) > std::abs(a[best][c])) best = i;
        if (std::abs(a[best][c]) <= 1e-10 * size) continue;
        std::swap(a[best], a[r]);
        for (std::size_t i = r + 1; i < a.size(); ++i) { const auto k = a[i][c] / a[r][c]; for (std::size_t j = c; j < a[0].size(); ++j) a[i][j] -= k * a[r][j]; }
        ++r;
    }
    return r;
}
[[noreturn]] void dimension(const char* what) { throw Failure{std::string("Dimension ERROR: ") + what}; }
} // namespace

bool isMatrix(const E& e) {
    return e->op == Op::List && !e->args.empty() && std::all_of(e->args.begin(), e->args.end(), [&](const E& r) { return r->op == Op::List && !r->args.empty() && r->args.size() == e->args[0]->args.size() && std::none_of(r->args.begin(), r->args.end(), [](const E& q) { return q->op == Op::List || q->op == Op::Rel; }); });
}
bool containsMatrix(const E& e) { return isMatrix(e) || std::any_of(e->args.begin(), e->args.end(), containsMatrix); }

E Machine::matrixArgument(const E& e, bool square) {
    const E m = isMatrix(e) ? e : containsMatrix(e) ? matrices(e) : nullptr;
    if (!m || !isMatrix(m)) throw Failure{"Argument ERROR: serve una matrice [[a,b][c,d]]", e->pos, e->len};
    if (m->args.size() > MaxSide || m->args[0]->args.size() > MaxSide) dimension("al massimo 6 righe e 6 colonne");
    if (square && m->args.size() != m->args[0]->args.size()) dimension("serve una matrice quadrata");
    return m;
}

// Somme, prodotti e potenze: ogni elemento semplificato e controllato (simplest).
E Machine::matrices(const E& e) {
    guardStack();
    if (!containsMatrix(e)) return e;
    if (isMatrix(e)) { Rows r = rowsOf(e); for (auto& a : r) for (E& q : a) q = simplest(q); return matrixOf(r); }
    if (e->op == Op::Rel || e->op == Op::List || e->op == Op::And || e->op == Op::Or) {
        std::vector<E> v;
        for (const E& a : e->args) v.push_back(matrices(a));
        return std::make_shared<Expr>(e->op, e->text, std::move(v));
    }
    const auto product = [&](const E& a, const E& b) -> E {
        const bool ma = isMatrix(a), mb = isMatrix(b);
        if (!ma && !mb) return mul({a, b});
        if (ma != mb) { Rows r = rowsOf(ma ? a : b); const E& k = ma ? b : a; for (auto& w : r) for (E& q : w) q = simplest(mul({k, q})); return matrixOf(r); }
        const Rows x = rowsOf(a), y = rowsOf(b);
        if (x[0].size() != y.size()) dimension("colonne della prima diverse dalle righe della seconda");
        Rows r(x.size(), std::vector<E>(y[0].size()));
        for (std::size_t i = 0; i < x.size(); ++i)
            for (std::size_t j = 0; j < y[0].size(); ++j) {
                std::vector<E> s;
                for (std::size_t k = 0; k < y.size(); ++k) s.push_back(mul({x[i][k], y[k][j]}));
                r[i][j] = simplest(add(s));
            }
        return matrixOf(r);
    };
    if (e->op == Op::Add) {
        E sum_;
        for (const E& a : e->args) {
            const E m = matrices(a);
            if (!isMatrix(m)) throw Failure{"Argument ERROR: somma di una matrice e di un numero", a->pos, a->len};
            if (!sum_) { sum_ = m; continue; }
            Rows r = rowsOf(sum_);
            const Rows o = rowsOf(m);
            if (r.size() != o.size() || r[0].size() != o[0].size()) dimension("matrici di dimensioni diverse");
            for (std::size_t i = 0; i < r.size(); ++i) for (std::size_t j = 0; j < r[0].size(); ++j) r[i][j] = simplest(add({r[i][j], o[i][j]}));
            sum_ = matrixOf(r);
        }
        return sum_;
    }
    if (e->op == Op::Mul) { E p; for (const E& a : e->args) { const E m = matrices(a); p = p ? product(p, m) : m; } return p; }
    if (e->op == Op::Pow) {
        std::int64_t n, d;
        const E b = matrices(e->args[0]);
        if (!isMatrix(b) || !rational(tidy(e->args[1]), n, d) || d != 1 || n < -20 || n > 20) throw Failure{"Argument ERROR: potenza di matrice con esponente intero", e->pos, e->len};
        const E base = n < 0 ? inverse(b) : matrixArgument(b, true);
        E p;
        for (std::int64_t i = 0; i < (n < 0 ? -n : n); ++i) p = p ? product(p, base) : base;
        if (p) return p;
        Rows r(base->args.size(), std::vector<E>(base->args.size(), num(0)));
        for (std::size_t i = 0; i < r.size(); ++i) r[i][i] = num(1);
        return matrixOf(r);
    }
    throw Failure{"Argument ERROR: operazione non disponibile tra matrici", e->pos, e->len};
}

E Machine::determinant(const E& matrix) {
    const E m = matrixArgument(matrix, true);
    if (m->args.size() == 1) return simplest(m->args[0]->args[0]);
    std::vector<std::string> names;
    collectVars(m, names);
    // Giac sbaglia il segno di certe matrici a blocchi ([[a,0,1][0,a,0][1,0,a]]): allora i minori
    for (G method : {G::Determinant, G::DeterminantMinors}) {
        const E d = ask(method, {m});
        if (!d || !readable(d)) continue;
        const E out = simplest(d);
        // il determinante con i numeri, in piu' punti: eliminazione scritta qui
        int good = 0;
        bool wrong = false;
        const int most = names.empty() ? 1 : 40;
        for (int k = 0; k < most && good < 5 && !wrong; ++k) {
            Env e = env;
            samplePoint(names, k, e);
            const Numbers n = numbersOf(rowsOf(m), e);
            const Value v = evaluate(out, e);
            if (n.empty() || !v.ok()) continue;
            double size = 1;
            for (const auto& r : n) { double s = 0; for (const auto& q : r) s += std::abs(q); size *= std::max(s, 1e-30); }
            wrong = std::abs(determinantOf(n) - v.z) > 1e-9 * size + 16 * v.error;
            ++good;
        }
        if (good && !wrong) return out;
    }
    throw Refusal{"Risultato non verificato"};
}
E Machine::inverse(const E& matrix) {
    const E m = matrixArgument(matrix, true);
    const E d = determinant(m);
    if (isNum(tidy(d), 0) || (tidy(d)->args.empty() ? false : zero(d))) throw Message{"La matrice non ha inversa: il determinante \xC3\xA8 0", ""};
    const E r = ask(G::Inverse, {m});
    if (!r || !isMatrix(r)) throw Refusal{"Nessuna forma chiusa trovata"};
    const E out = matrices(r);
    // M·M⁻¹ = I
    const Rows a = rowsOf(m), b = rowsOf(out);
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = 0; j < a.size(); ++j) {
            std::vector<E> s;
            for (std::size_t k = 0; k < a.size(); ++k) s.push_back(mul({a[i][k], b[k][j]}));
            CheckOptions o;
            o.points = 4;
            const E sum_ = add(s), want = num(i == j ? 1 : 0);
            if (!equalValues(sum_, want, env, o).ok && !zero(sub(sum_, want))) throw Refusal{"Risultato non verificato"};
        }
    noteParameters(inv(d), "");
    return out;
}
E Machine::transposed(const E& matrix) {
    const Rows a = rowsOf(matrixArgument(matrix, false));
    Rows r(a[0].size(), std::vector<E>(a.size()));
    for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < a[0].size(); ++j) r[j][i] = simplest(a[i][j]);
    return matrixOf(r);
}
E Machine::rank(const E& matrix) {
    const E m = matrixArgument(matrix, false);
    const Rows a = rowsOf(m);
    std::vector<std::string> names;
    collectVars(m, names);
    // un punto generico (il rango piu' alto tra alcuni)
    std::size_t generic = 0;
    bool seen = false;
    for (int k = 0; k < (names.empty() ? 1 : 12); ++k) { Env e = env; samplePoint(names, k, e); const Numbers n = numbersOf(a, e); if (n.empty()) continue; seen = true; generic = std::max(generic, rankOf(n)); }
    if (!seen) throw Refusal{"Rango non trovato"};
    // con numeri il rango numerico si controlla con un minore esatto diverso da zero e, se manca, con Giac
    if (names.empty()) {
        const E r = ask(G::Rank, {m});
        if (!r || !isNum(r, static_cast<long long>(generic))) throw Refusal{"Risultato non verificato"};
        return r;
    }
    if (names.size() > 1) { note("per valori generici dei parametri"); return num(static_cast<long long>(generic)); }
    // valori del parametro in cui tutti i minori di ordine massimo si annullano
    const std::string& p = names[0];
    const std::size_t rows = a.size(), columns = a[0].size();
    E common;
    const std::function<void(std::size_t, std::size_t, std::vector<std::size_t>&, std::vector<std::vector<std::size_t>>&)> choose = [&](std::size_t from, std::size_t n, std::vector<std::size_t>& now, std::vector<std::vector<std::size_t>>& out) {
        if (now.size() == generic) { out.push_back(now); return; }
        for (std::size_t i = from; i < n; ++i) { now.push_back(i); choose(i + 1, n, now, out); now.pop_back(); }
    };
    std::vector<std::vector<std::size_t>> rs, cs;
    std::vector<std::size_t> scratch;
    choose(0, rows, scratch, rs);
    choose(0, columns, scratch, cs);
    std::vector<Root> special;
    bool first = true, numeric = false;
    for (const auto& r : rs)
        for (const auto& c : cs) {
            Job::checkpoint();
            Rows w;
            for (std::size_t i : r) { w.emplace_back(); for (std::size_t j : c) w.back().push_back(a[i][j]); }
            const E d = determinant(matrixOf(w));
            if (isNum(d, 0) || zero(d)) continue;
            if (first) {
                if (!containsVar(d, p)) return num(static_cast<long long>(generic));       // un minore che non si annulla mai
                const Roots q = solve(d, num(0), p);
                if (q.all || q.region || std::any_of(q.list.begin(), q.list.end(), [](const Root& z) { return z.family; })) { note("per valori generici dei parametri"); return num(static_cast<long long>(generic)); }
                special = q.list;
                numeric = q.numeric;
                first = false;
            } else {
                special.erase(std::remove_if(special.begin(), special.end(), [&](const Root& z) {
                    const Sign s = z.approximate ? Sign::Unknown : sign(substitute(d, p, z.value));
                    if (s == Sign::Positive || s == Sign::Negative) return true;
                    if (s == Sign::Zero) return false;
                    Env e = env; e.set(p, z.at);
                    const Value v = evaluate(d, e);
                    return v.ok() && std::abs(v.z) > 1e-6;
                }), special.end());
            }
            if (!first && special.empty()) return num(static_cast<long long>(generic));
        }
    for (const Root& z : special) {
        Env e = env;
        e.set(p, z.at);
        const Numbers n = numbersOf(a, e);
        if (n.empty()) continue;
        note("rango " + std::to_string(rankOf(n)) + " per " + human(rel(z.approximate ? Approx : "=", var(p), z.value)));
    }
    if (numeric) note("metodo numerico: possono esserci altri valori");
    return num(static_cast<long long>(generic));
}
E Machine::eigenvalues(const E& matrix) {
    const E m = matrixArgument(matrix, true);
    Rows a = rowsOf(m);
    const E x = var("l_1");
    for (std::size_t i = 0; i < a.size(); ++i) a[i][i] = sub(a[i][i], x);
    const E p = determinant(matrixOf(a));
    const Roots r = solve(p, num(0), "l_1");
    if (r.numeric || r.all || r.region) throw Refusal{"Nessuna forma chiusa trovata"};
    std::vector<E> v;
    int total = 0;
    for (const Root& z : r.list) {
        // molteplicita': quante derivate del polinomio si annullano
        int k = 0;
        E d = p;
        const E at = z.value;
        while (k < 6) {
            const Sign s = z.approximate ? (k ? Sign::Positive : Sign::Zero) : (contains(at, Op::Var) || contains(at, Op::Const, "i")) ? (zero(substitute(d, "l_1", at)) ? Sign::Zero : Sign::Positive) : sign(substitute(d, "l_1", at));
            if (s != Sign::Zero) break;
            ++k;
            const E next = ask(G::Diff, {d, x});
            if (!next) break;
            d = next;
        }
        if (k == 0) throw Refusal{"Risultato non verificato"};
        total += k;
        v.push_back(z.value);
        if (k > 1) note(human(z.value) + ": molteplicit\xC3\xA0 " + std::to_string(k));
        if (z.approximate) note("valori \xE2\x89\x88");
    }
    const int left = static_cast<int>(a.size()) - total;
    if (left > 0) note(std::to_string(left) + (left == 1 ? " autovalore complesso" : " autovalori complessi") + ": Complex Mode a+bi li mostra");
    if (v.empty()) throw Message{"Nessun autovalore reale", ""};
    return list(v);
}

// ---------------------------------------------------------------- sistemi non lineari 2x2
E Machine::nonlinear(const std::vector<E>& equations, const std::vector<std::string>& unknowns) {
    const Refusal none{"Sistema non lineare: servono due equazioni polinomiali o fratte in due incognite"};
    if (unknowns.size() == 1 || equations.size() != 2 || unknowns.size() != 2) return polynomialSystem(equations, unknowns);     // v1.35.0
    const std::string &x = unknowns[0], &y = unknowns[1];
    const auto polynomial = [&](const E& q) {
        // il numeratore: i punti in cui un denominatore si annulla si scartano sostituendo
        E p = ask(G::Normal, {sub(q->args[0], q->args[1])});
        if (!p) throw none;
        p = tidy(p);
        std::vector<E> top;
        for (const E& f : p->op == Op::Mul ? p->args : std::vector<E>{p}) { std::int64_t n, d; if (!(f->op == Op::Pow && rational(f->args[1], n, d) && n < 0)) top.push_back(f); }
        p = mul(top);
        if (!isPolynomial(p, x) || !isPolynomial(p, y)) throw none;
        return p;
    };
    const E P = polynomial(equations[0]), Q = polynomial(equations[1]);
    std::vector<std::string> names;
    collectVars(add({P, Q}), names);
    names.erase(std::remove_if(names.begin(), names.end(), [&](const std::string& n) { return n == x || n == y; }), names.end());
    const bool numeric = names.empty();
    const E R = ask(G::Resultant, {P, Q, var(y)});
    if (!R || !readable(R)) throw Refusal{"Nessuna forma chiusa trovata"};
    if (zero(R)) {
        if (!containsVar(P, y) && !containsVar(Q, y)) throw none;
        throw Message{"Infinite soluzioni: le due equazioni hanno un fattore comune", ""};
    }
    if (!containsVar(R, x)) throw Message{settings.complexNumbers ? "Nessuna soluzione" : "Nessuna soluzione reale", ""};
    const Roots xs = solve(R, num(0), x);
    struct Pair { E x, y; double ax, ay; bool approximate; };
    std::vector<Pair> pairs;
    const auto offer = [&](const Root& a, const E& f) {
        const E fy = tidy(substitute(f, x, a.value));
        if (!containsVar(fy, y)) return false;
        Roots ys;
        try { ys = solve(simplest(fy), num(0), y); } catch (const Refusal&) { throw Refusal{"Nessuna forma chiusa trovata"}; }
        for (const Root& b : ys.list) {
            bool good = true, approximate = a.approximate || b.approximate;
            for (const E& q : equations) {
                E l = substitute(substitute(q->args[0], x, a.value), y, b.value), r = substitute(substitute(q->args[1], x, a.value), y, b.value);
                if (!numeric) { good = good && equalValues(l, r, env).ok; continue; }
                Env e = env;
                e.set(x, a.at); e.set(y, b.at);
                if (settings.complexNumbers) { good = good && sign(sub(l, r)) == Sign::Zero; continue; }
                const Value u = evaluate(q->args[0], e), w = evaluate(q->args[1], e);
                if (!u.ok() || !w.ok() || std::abs(u.z - w.z) > 1e-6 * std::max({1.0, std::abs(u.z), std::abs(w.z)})) { good = false; break; }
                // esatta solo se la differenza e' proprio zero
                if (!approximate) { const Sign s = sign(sub(l, r)); if (s == Sign::Positive || s == Sign::Negative) { good = false; break; } if (s != Sign::Zero) approximate = true; }
            }
            if (!good) continue;
            if (std::any_of(pairs.begin(), pairs.end(), [&](const Pair& p) { return numeric && !settings.complexNumbers ? near(p.ax, a.at) && near(p.ay, b.at) : same(p.x, a.value) && same(p.y, b.value); })) continue;
            pairs.push_back({approximate && !a.approximate ? a.value : a.value, b.value, a.at, b.at, approximate});
        }
        return true;
    };
    for (const Root& a : xs.list) {
        Job::checkpoint();
        if (a.approximate) {
            // con x≈ l'altra equazione vale solo a meno di qualche cifra: si cerca y in tutte e due
            Env e = env;
            e.set(x, a.at);
            std::vector<double> ys;
            for (const E& f : {P, Q}) {
                const E fy = tidy(substitute(f, x, a.value));
                if (!containsVar(fy, y)) continue;
                for (const Root& b : solve(fy, num(0), y).list) ys.push_back(b.at);
                break;
            }
            for (double b : ys) {
                // Newton in due variabili sulla coppia, poi la verifica nelle equazioni di partenza
                double u = a.at, w = b;
                bool ok = true;
                for (int i = 0; i < 40 && ok; ++i) {
                    Env at = env; at.set(x, u); at.set(y, w);
                    const Value p = evaluate(P, at), q = evaluate(Q, at);
                    const Value px = slope(P, x, u, at), qx = slope(Q, x, u, at), py = slope(P, y, w, at), qy = slope(Q, y, w, at);
                    ok = p.ok() && q.ok() && px.ok() && py.ok() && qx.ok() && qy.ok();
                    if (!ok) break;
                    const double det = px.real() * qy.real() - py.real() * qx.real();
                    if (det == 0) { ok = false; break; }
                    const double du = (p.real() * qy.real() - q.real() * py.real()) / det, dw = (px.real() * q.real() - qx.real() * p.real()) / det;
                    u -= du; w -= dw;
                    if (std::abs(du) + std::abs(dw) < 1e-14 * (1 + std::abs(u) + std::abs(w))) break;
                }
                if (!ok || std::abs(u - a.at) > 1e-4 * (1 + std::abs(u)) || std::abs(w - b) > 1e-3 * (1 + std::abs(w))) continue;
                Env at = env; at.set(x, u); at.set(y, w);
                bool good = true;
                for (const E& q : equations) { const Value l = evaluate(q->args[0], at), r = evaluate(q->args[1], at); good = good && l.ok() && r.ok() && std::abs(l.z - r.z) <= 1e-8 * std::max({1.0, std::abs(l.z), std::abs(r.z)}); }
                if (good && std::none_of(pairs.begin(), pairs.end(), [&](const Pair& p) { return near(p.ax, u) && near(p.ay, w); })) pairs.push_back({dec(u), dec(w), u, w, true});
            }
            continue;
        }
        if (offer(a, P) || offer(a, Q)) continue;
        // y e' sparita da tutte e due: con x²y=1 e x=0 resta −1=0, che non e' una soluzione (v1.35.0)
        const auto vanishes = [&](const E& f) { const E v = simplest(substitute(f, x, a.value)); return isNum(v, 0) || (contains(v, Op::Var) ? zero(v) : sign(v) == Sign::Zero); };
        if (vanishes(P) && vanishes(Q)) throw Message{"Infinite soluzioni", ""};
    }
    if (pairs.empty()) throw Message{settings.complexNumbers ? "Nessuna soluzione" : "Nessuna soluzione reale", ""};
    std::stable_sort(pairs.begin(), pairs.end(), [](const Pair& a, const Pair& b) { return near(a.ax, b.ax) ? a.ay < b.ay : a.ax < b.ax; });
    std::vector<E> out;
    for (const Pair& p : pairs) out.push_back(logical(Op::And, {rel(contains(p.x, Op::Dec) ? Approx : "=", var(x), p.x), rel(contains(p.y, Op::Dec) ? Approx : "=", var(y), p.y)}));
    if (!settings.complexNumbers && !numeric) note("dove le radici sono reali");
    if (pairs.size() > 1) note(std::to_string(pairs.size()) + " soluzioni");
    const E answer = logical(Op::Or, out);
    if (!numeric) noteParameters(answer, "");
    return answer;
}

} // namespace fx::cas
