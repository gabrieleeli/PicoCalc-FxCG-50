// CAS (v1.35.0, CA-79…CA-82): algebra lineare del primo anno e vettori (vedi cas_internal.hpp).
//
// La riduzione per righe e' nostra, con i conti esatti; ogni risultato si riprova con i numeri: stesso
// spazio delle righe, M·v = 0, M·v = λv, M·P = P·D. Una base si scrive come matrice con i vettori in
// colonna.
#include "cas_param.hpp"
#include <algorithm>
#include <cmath>
#include <functional>

namespace fx::cas {
namespace {
using Rows = std::vector<std::vector<E>>;
using Numbers = std::vector<std::vector<std::complex<double>>>;
const Refusal kUnverified{"Risultato non verificato"};
Rows rowsOf(const E& m) { Rows r; for (const E& a : m->args) r.push_back(a->args); return r; }
E matrixOf(const Rows& r) { std::vector<E> v; for (const auto& a : r) v.push_back(list(a)); return list(v); }
E columnsOf(const Rows& vectors) {                          // vettori in colonna
    Rows r(vectors[0].size());
    for (const auto& v : vectors) for (std::size_t i = 0; i < v.size(); ++i) r[i].push_back(v[i]);
    return matrixOf(r);
}
Numbers numbersOf(const Rows& m, const Env& env) {
    Numbers n;
    for (const auto& r : m) { n.emplace_back(); for (const E& e : r) { const Value v = evaluate(e, env); if (!v.ok()) return {}; n.back().push_back(v.z); } }
    return n;
}
std::size_t rankOf(Numbers a) {
    double size = 0;
    for (const auto& r : a) for (const auto& v : r) size = std::max(size, std::abs(v));
    std::size_t r = 0;
    for (std::size_t c = 0; !a.empty() && c < a[0].size() && r < a.size(); ++c) {
        std::size_t best = r;
        for (std::size_t i = r; i < a.size(); ++i) if (std::abs(a[i][c]) > std::abs(a[best][c])) best = i;
        if (std::abs(a[best][c]) <= 1e-9 * size) continue;
        std::swap(a[best], a[r]);
        for (std::size_t i = r + 1; i < a.size(); ++i) { const auto k = a[i][c] / a[r][c]; for (std::size_t j = c; j < a[0].size(); ++j) a[i][j] -= k * a[r][j]; }
        ++r;
    }
    return r;
}
// Un vettore con le frazioni tolte e il primo elemento positivo: (−1/2, 1) → (1, −2).
void neat(Machine& m, std::vector<E>& v) {
    // (−1/(a−2), 1) → (−1, a−2): i denominatori con le lettere si moltiplicano
    for (std::size_t i = 0; i < v.size(); ++i) {
        const E e = v[i];
        std::vector<E> below;
        for (const E& f : e->op == Op::Mul ? e->args : std::vector<E>{e}) { std::int64_t n, d; if (f->op == Op::Pow && rational(f->args[1], n, d) && n < 0 && contains(f->args[0], Op::Var)) below.push_back(tidy(power(f->args[0], num(-n)))); }
        if (!below.empty()) for (E& w : v) w = m.simplest(mul({w, mul(below)}));
    }
    std::int64_t l = 1, g = 0;
    std::vector<std::pair<std::int64_t, std::int64_t>> q;
    for (E& e : v) {
        std::int64_t n, d;
        e = m.simplest(e);
        if (!rational(e, n, d) || __builtin_mul_overflow(l / std::gcd(l, d), d, &l) || l > 1000000) return;
        q.emplace_back(n, d);
    }
    for (auto& [n, d] : q) { n *= l / d; g = std::gcd(g, n); }
    if (!g) return;
    const auto first = std::find_if(q.begin(), q.end(), [](const auto& p) { return p.first != 0; });
    if (first->first < 0) g = -g;
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = num(q[i].first / g);
}
} // namespace

// Riduzione a gradini con i perni 1. guards: i perni con le lettere (diversi da zero per ipotesi).
E Machine::rowReduced(const E& matrix, std::vector<std::size_t>& pivots, std::vector<E>& guards) {
    Rows a = rowsOf(matrix);
    for (auto& r : a) for (E& e : r) e = simplest(e);
    const Rows origin = a;
    const std::size_t rows = a.size(), columns = a[0].size();
    std::size_t done = 0;
    const auto isZero = [&](const E& e) { return isNum(e, 0) || (!contains(e, Op::Var) ? sign(e) == Sign::Zero : zero(e)); };
    for (std::size_t c = 0; c < columns && done < rows; ++c) {
        std::size_t p = rows;
        const auto cost = [&](const E& e) { return weight(e) + (contains(e, Op::Var) ? 1000 : 0); };
        for (std::size_t i = done; i < rows; ++i) { Job::checkpoint(); if (!isZero(a[i][c]) && (p == rows || cost(a[i][c]) < cost(a[p][c]))) p = i; }
        if (p == rows) continue;
        std::swap(a[p], a[done]);
        const E k = a[done][c];
        if (contains(k, Op::Var)) guards.push_back(k);
        for (E& e : a[done]) e = simplest(mul({e, inv(k)}));
        for (std::size_t i = 0; i < rows; ++i) {
            if (i == done || isZero(a[i][c])) { if (i != done) a[i][c] = num(0); continue; }
            const E f = a[i][c];
            for (std::size_t j = 0; j < columns; ++j) a[i][j] = j == c ? num(0) : simplest(sub(a[i][j], mul({f, a[done][j]})));
        }
        pivots.push_back(c);
        ++done;
    }
    // stesso spazio delle righe, con i numeri
    std::vector<std::string> names;
    collectVars(matrix, names);
    int good = 0;
    for (int k = 0; k < (names.empty() ? 1 : 24) && good < 3; ++k) {
        Env e = env;
        samplePoint(names, k, e);
        const Numbers u = numbersOf(origin, e), v = numbersOf(a, e);
        if (u.empty() || v.empty()) continue;
        Numbers both = u;
        both.insert(both.end(), v.begin(), v.end());
        if (rankOf(u) != done || rankOf(v) != done || rankOf(both) != done) throw kUnverified;
        ++good;
    }
    if (!good) throw kUnverified;
    return matrixOf(a);
}
void Machine::noteGuards(const std::vector<E>& guards) {
    if (guards.empty()) return;
    std::vector<E> v;
    for (const E& g : guards) v.push_back(inv(g));
    noteParameters(mul(v), "");
}
E Machine::rref(const E& matrix) {
    std::vector<std::size_t> pivots;
    std::vector<E> guards;
    const E r = rowReduced(matrixArgument(matrix, false), pivots, guards);
    noteGuards(guards);
    return r;
}
// Una base delle soluzioni di M·v = 0, dalle colonne libere.
std::vector<std::vector<E>> Machine::nullBasis(const E& matrix, std::vector<E>& guards) {
    std::vector<std::size_t> pivots;
    const Rows r = rowsOf(rowReduced(matrix, pivots, guards)), m = rowsOf(matrix);
    std::vector<std::vector<E>> out;
    for (std::size_t c = 0; c < r[0].size(); ++c) {
        if (std::find(pivots.begin(), pivots.end(), c) != pivots.end()) continue;
        std::vector<E> v(r[0].size(), num(0));
        v[c] = num(1);
        for (std::size_t i = 0; i < pivots.size(); ++i) v[pivots[i]] = simplest(neg(r[i][c]));
        neat(*this, v);
        for (const auto& row : m) {                         // M·v = 0
            std::vector<E> s;
            for (std::size_t j = 0; j < v.size(); ++j) s.push_back(mul({row[j], v[j]}));
            const E t = add(s);
            if (contains(t, Op::Var) ? !zero(t) : sign(t) != Sign::Zero && !zero(t)) throw kUnverified;
        }
        out.push_back(std::move(v));
    }
    return out;
}
// I valori del parametro in cui il rango cala, con la dimensione che ne segue.
void Machine::noteRanks(const E& m, bool kernel_) {
    std::vector<std::string> names;
    collectVars(m, names);
    if (names.size() != 1) { if (!names.empty()) note("per valori generici dei parametri"); return; }
    try {
        for (const Root& q : rankDrops(m, names[0])) {
            Rows a = rowsOf(m);
            for (auto& r : a) for (E& e : r) e = simplest(substitute(e, names[0], q.value));
            const auto saved = notes;
            const E s = rank(matrixOf(a));
            notes = saved;
            std::int64_t r, one;
            if (rational(s, r, one)) note("per " + human(rel("=", var(names[0]), q.value)) + " dimensione " + std::to_string(kernel_ ? static_cast<std::int64_t>(a[0].size()) - r : r));
        }
    } catch (const Refusal&) { note("per valori generici dei parametri"); }
}
E Machine::kernel(const E& matrix) {
    const E m = matrixArgument(matrix, false);
    std::vector<E> guards;
    const auto basis = nullBasis(m, guards);
    noteGuards(guards);
    noteRanks(m, true);
    if (basis.empty()) throw Message{"Il nucleo contiene solo il vettore nullo", ""};
    note("dimensione " + std::to_string(basis.size()) + (basis.size() > 1 ? ": ogni colonna \xC3\xA8 un vettore della base" : ": la colonna \xC3\xA8 la base"));
    return columnsOf(basis);
}
E Machine::image(const E& matrix) {
    const E m = matrixArgument(matrix, false);
    std::vector<std::size_t> pivots;
    std::vector<E> guards;
    (void)rowReduced(m, pivots, guards);
    noteGuards(guards);
    noteRanks(m, false);
    if (pivots.empty()) throw Message{"L'immagine contiene solo il vettore nullo", ""};
    const Rows a = rowsOf(m);
    Rows v;
    for (std::size_t c : pivots) { v.emplace_back(); for (const auto& r : a) v.back().push_back(simplest(r[c])); }
    note("dimensione " + std::to_string(v.size()) + (v.size() > 1 ? ": ogni colonna \xC3\xA8 un vettore della base" : ": la colonna \xC3\xA8 la base"));
    return columnsOf(v);
}
E Machine::characteristic(const E& matrix, const std::string& x) {
    const E m = matrixArgument(matrix, true);
    if (containsVar(m, x)) throw Failure{"Argument ERROR: la matrice contiene gi\xC3\xA0 " + x + ": charpoly(M,t)"};
    Rows a = rowsOf(m);
    for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < a.size(); ++j) a[i][j] = i == j ? sub(var(x), a[i][j]) : neg(a[i][j]);
    const E d = determinant(matrixOf(a));
    // ordinato secondo le potenze di x
    const E c = ask(G::Coefficients, {d, var(x)});
    if (!c || c->op != Op::List || c->args.size() != a.size() + 1) throw Refusal{"Nessuna forma chiusa trovata"};
    std::vector<E> t;
    const std::size_t n = c->args.size();
    for (std::size_t i = 0; i < n; ++i) { const E k = simplest(c->args[i]); if (!isNum(k, 0)) t.push_back(i + 1 < n ? tidy(mul({k, power(var(x), num(static_cast<long long>(n - 1 - i)))})) : k); }
    TidyOptions o;
    o.sortTerms = false;
    const E out = tidy(add(t), o);
    if (!verified(d, out)) throw kUnverified;
    return out;
}

// ---------------------------------------------------------------- autovettori
std::vector<EigenSpace> Machine::eigenSpaces(const E& m, int& missing) {
    std::vector<EigenSpace> out;
    const auto saved = notes;
    const E p = characteristic(m, "l_1");
    const Roots r = solve(p, num(0), "l_1");
    if (r.all || r.region) throw Refusal{"Nessuna forma chiusa trovata"};
    const std::size_t n = m->args.size();
    int total = 0;
    for (const Root& z : r.list) {
        EigenSpace s;
        s.value = z.value;
        s.at = z.at;
        s.approximate = z.approximate;
        // molteplicita' algebrica: quante derivate del polinomio si annullano
        E d = p;
        while (s.algebraic < static_cast<int>(n)) {
            const E here = substitute(d, "l_1", z.value);
            const bool vanishes = z.approximate ? s.algebraic == 0 : contains(z.value, Op::Var) || contains(z.value, Op::Const, "i") ? zero(here) : sign(here) == Sign::Zero;
            if (!vanishes) break;
            ++s.algebraic;
            d = ask(G::Diff, {d, var("l_1")});
            if (!d) throw kUnverified;
        }
        if (!s.algebraic) throw kUnverified;
        total += s.algebraic;
        if (z.approximate) {
            // vettore ≈: eliminazione con i numeri e una colonna libera
            Numbers a = numbersOf(rowsOf(m), env);
            if (a.empty()) throw Refusal{"Nessuna forma chiusa trovata"};
            for (std::size_t i = 0; i < n; ++i) a[i][i] -= z.at;
            std::vector<double> v(n, 0);
            std::vector<std::size_t> pivots;
            std::size_t row = 0;
            for (std::size_t c = 0; c < n && row + 1 < n; ++c) {
                std::size_t best = row;
                for (std::size_t i = row; i < n; ++i) if (std::abs(a[i][c]) > std::abs(a[best][c])) best = i;
                if (std::abs(a[best][c]) < 1e-6) continue;
                std::swap(a[best], a[row]);
                for (std::size_t i = 0; i < n; ++i) if (i != row) { const auto k = a[i][c] / a[row][c]; for (std::size_t j = 0; j < n; ++j) a[i][j] -= k * a[row][j]; }
                pivots.push_back(c);
                ++row;
            }
            std::size_t loose = 0;
            while (std::find(pivots.begin(), pivots.end(), loose) != pivots.end()) ++loose;
            v[loose] = 1;
            for (std::size_t i = 0; i < pivots.size(); ++i) v[pivots[i]] = (-a[i][loose] / a[i][pivots[i]]).real();
            const Numbers b = numbersOf(rowsOf(m), env);
            for (std::size_t i = 0; i < n; ++i) { std::complex<double> q = 0; for (std::size_t j = 0; j < n; ++j) q += b[i][j] * v[j]; if (std::abs(q - z.at * v[i]) > 1e-6 * (1 + std::abs(z.at * v[i]))) throw kUnverified; }
            std::vector<E> w;
            for (double q : v) w.push_back(q == std::floor(q) && std::abs(q) < 1e6 ? num(std::llround(q)) : dec(q));
            s.vectors.push_back(w);
        } else {
            Rows a = rowsOf(m);
            for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) if (i == j) a[i][j] = simplest(sub(a[i][j], z.value));
            s.vectors = nullBasis(matrixOf(a), s.guards);
            if (s.vectors.empty()) throw kUnverified;
        }
        out.push_back(std::move(s));
    }
    notes = saved;
    missing = static_cast<int>(n) - total;
    return out;
}
E Machine::eigenvectors(const E& matrix) {
    const E m = matrixArgument(matrix, true);
    int missing = 0;
    const auto spaces = eigenSpaces(m, missing);
    if (missing > 0) note(std::to_string(missing) + (missing == 1 ? " autovalore complesso" : " autovalori complessi") + ": Complex Mode a+bi li mostra");
    if (spaces.empty()) throw Message{"Nessun autovalore reale", ""};
    std::vector<std::vector<E>> all;
    std::vector<E> guards;
    for (const EigenSpace& s : spaces) {
        const std::size_t g = s.vectors.size();
        details.push_back({Detail::Link::Item, "Autovalore " + std::string(s.approximate ? Approx : "") + human(s.value), text(columnsOf(s.vectors)), {}, "molteplicit\xC3\xA0 algebrica " + std::to_string(s.algebraic) + ", geometrica " + std::to_string(g)});
        all.insert(all.end(), s.vectors.begin(), s.vectors.end());
        guards.insert(guards.end(), s.guards.begin(), s.guards.end());
    }
    noteGuards(guards);
    std::string order;
    for (const EigenSpace& s : spaces) for (std::size_t i = 0; i < s.vectors.size(); ++i) order += (order.empty() ? "" : ", ") + human(s.value);
    note(std::string(all.size() > 1 ? "colonne: autovettori per " : "autovettore per ") + order);
    return columnsOf(all);
}
E Machine::diagonalized(const E& matrix) {
    const E m = matrixArgument(matrix, true);
    int missing = 0;
    const auto spaces = eigenSpaces(m, missing);
    const std::size_t n = m->args.size();
    if (missing > 0) throw Message{"Non diagonalizzabile tra i reali: " + std::to_string(missing) + " autovalori sono complessi", ""};
    std::vector<std::vector<E>> all;
    std::vector<E> values;
    for (const EigenSpace& s : spaces) {
        const int g = static_cast<int>(s.vectors.size());
        if (g < s.algebraic) throw Message{"Non diagonalizzabile: l'autovalore " + human(s.value) + " ha molteplicit\xC3\xA0 algebrica " + std::to_string(s.algebraic) + " e geometrica " + std::to_string(g), ""};
        for (const auto& v : s.vectors) { all.push_back(v); values.push_back(s.value); }
        if (s.approximate) note("valori \xE2\x89\x88");
    }
    if (all.size() != n) throw kUnverified;
    const E P = columnsOf(all);
    Rows d(n, std::vector<E>(n, num(0)));
    for (std::size_t i = 0; i < n; ++i) d[i][i] = values[i];
    const E D = matrixOf(d);
    const bool approximate = std::any_of(spaces.begin(), spaces.end(), [](const EigenSpace& s) { return s.approximate; });
    if (!approximate) {                                      // M·P = P·D e det P ≠ 0
        const Rows l = rowsOf(matrices(mul({m, P}))), r = rowsOf(matrices(mul({P, D})));
        for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) if (!same(l[i][j], r[i][j]) && !zero(sub(l[i][j], r[i][j]))) throw kUnverified;
        const E q = determinant(P);
        if (isNum(q, 0) || zero(q)) throw kUnverified;
    }
    // con un parametro due autovalori possono coincidere: allora si guarda a parte
    std::vector<std::string> names;
    collectVars(m, names);
    if (names.size() == 1) {
        std::vector<E> guards;
        for (const EigenSpace& s : spaces) guards.insert(guards.end(), s.guards.begin(), s.guards.end());
        Parameter p(*this, names[0]);
        try {
            for (std::size_t i = 0; i < spaces.size(); ++i) for (std::size_t j = 0; j < i; ++j) p.add(sub(spaces[i].value, spaces[j].value));
            for (const E& g : guards) p.add(g);
            for (const Root& c : p.critical) {
                Rows a = rowsOf(m);
                for (auto& r : a) for (E& e : r) e = simplest(substitute(e, names[0], c.value));
                const std::string where = human(rel("=", var(names[0]), c.value));
                const auto saved = notes;
                int lost = 0;
                const auto there = eigenSpaces(matrixOf(a), lost);
                notes = saved;
                std::size_t found = 0;
                for (const EigenSpace& s : there) found += s.vectors.size();
                note(found == n ? "per " + where + " diagonalizzabile, con altri autovettori" : "per " + where + " non diagonalizzabile");
            }
        } catch (const Refusal&) { note("per valori generici dei parametri"); }
    } else if (!names.empty()) note("per valori generici dei parametri");
    return logical(Op::And, {rel(approximate ? Approx : "=", var("P"), P), rel(approximate ? Approx : "=", var("D"), D)});
}

// ---------------------------------------------------------------- vettori (CA-82)
std::vector<E> Machine::vectorArgument(const E& e) {
    std::vector<E> v;
    if (e->op == Op::List && !isMatrix(e) && std::none_of(e->args.begin(), e->args.end(), [](const E& a) { return a->op == Op::List || a->op == Op::Rel; })) v = e->args;
    else {
        const E m = isMatrix(e) ? e : containsMatrix(e) ? matrices(e) : nullptr;
        if (m && m->args.size() == 1) v = m->args[0]->args;
        else if (m && m->args[0]->args.size() == 1) for (const E& r : m->args) v.push_back(r->args[0]);
    }
    if (v.empty() || v.size() > 6) throw Failure{"Argument ERROR: serve un vettore [[a,b,c]] o {a,b,c}", e->pos, e->len};
    for (E& a : v) a = simplest(a);
    return v;
}
E Machine::dotProduct(const std::vector<E>& a, const std::vector<E>& b) {
    if (a.size() != b.size()) throw Failure{"Dimension ERROR: vettori di dimensioni diverse"};
    std::vector<E> s;
    for (std::size_t i = 0; i < a.size(); ++i) s.push_back(mul({a[i], b[i]}));
    return simplest(add(s));
}
E Machine::crossProduct(const std::vector<E>& a, const std::vector<E>& b) {
    if (a.size() != 3 || b.size() != 3) throw Failure{"Dimension ERROR: il prodotto vettoriale vuole vettori a tre componenti"};
    std::vector<E> v;
    for (std::size_t i = 0; i < 3; ++i) v.push_back(simplest(sub(mul({a[(i + 1) % 3], b[(i + 2) % 3]}), mul({a[(i + 2) % 3], b[(i + 1) % 3]}))));
    for (const auto& w : {a, b}) { const E d = dotProduct(v, w); if (!isNum(d, 0) && !zero(d)) throw kUnverified; }      // perpendicolare a tutti e due
    return list({list(v)});
}
E Machine::vectorNorm(const std::vector<E>& a) {
    const E q = dotProduct(a, a), r = simplest(fn("sqrt", {q}));
    if (!verified(q, power(r, num(2)))) throw kUnverified;
    return r;
}
E Machine::vectorAngle(const std::vector<E>& a, const std::vector<E>& b) {
    const E p = vectorNorm(a), q = vectorNorm(b);
    if (isNum(p, 0) || isNum(q, 0)) throw Message{"Il vettore nullo non forma angoli", ""};
    const E c = simplest(mul({dotProduct(a, b), inv(mul({p, q}))})), r = simplest(fn("acos", {c}));
    std::vector<std::string> names;
    collectVars(r, names);
    if (names.empty()) {
        const auto v = constantValue(r, env), w = constantValue(c, env);
        Env e = env;
        e.set("w_0", v.value_or(9));
        const Value back = evaluate(fn("cos", {var("w_0")}), e);
        if (!v || !w || !back.ok() || std::abs(back.real() - *w) > 1e-9) throw kUnverified;
    }
    noteParameters(r, "");
    return r;
}
E Machine::projection(const std::vector<E>& a, const std::vector<E>& b) {          // di a lungo b
    const E q = dotProduct(b, b);
    if (isNum(q, 0)) throw Message{"Non si proietta sul vettore nullo", ""};
    const E k = simplest(mul({dotProduct(a, b), inv(q)}));
    std::vector<E> v, rest;
    for (std::size_t i = 0; i < b.size(); ++i) { v.push_back(simplest(mul({k, b[i]}))); rest.push_back(simplest(sub(a[i], v[i]))); }
    const E d = dotProduct(rest, b);                         // il resto e' perpendicolare a b
    if (!isNum(d, 0) && !zero(d)) throw kUnverified;
    noteParameters(inv(q), "");
    return list({list(v)});
}

// ---------------------------------------------------------------- sistemi lineari con un parametro (CA-81)
// I valori del parametro in cui il rango di `matrix` cala: gli zeri comuni dei minori d'ordine massimo.
std::vector<Root> Machine::rankDrops(const E& matrix, const std::string& p) {
    const Rows a = rowsOf(matrix);
    std::size_t generic = 0;
    for (int k = 0; k < 12; ++k) { Env e = env; samplePoint({p}, k, e); const Numbers n = numbersOf(a, e); if (!n.empty()) generic = std::max(generic, rankOf(n)); }
    std::vector<Root> found;
    if (!generic) return found;
    bool first = true, over = false;
    std::vector<std::size_t> rs(generic), cs(generic);
    const auto visit = [&] {
        Job::checkpoint();
        Rows w;
        for (std::size_t i : rs) { w.emplace_back(); for (std::size_t j : cs) w.back().push_back(a[i][j]); }
        const E d = generic == 1 ? w[0][0] : determinant(matrixOf(w));
        if (isNum(d, 0) || zero(d)) return;
        if (!containsVar(d, p)) { found.clear(); over = true; return; }
        if (first) {
            const auto saved = notes;
            const Roots r = solve(d, num(0), p);
            notes = saved;
            if (r.numeric || r.all || r.region) throw Refusal{"Valori del parametro non trovati in modo esatto"};
            found = r.list;
            first = false;
        } else found.erase(std::remove_if(found.begin(), found.end(), [&](const Root& z) { const Sign s = sign(substitute(d, p, z.value)); return s == Sign::Positive || s == Sign::Negative; }), found.end());
        if (found.empty()) over = true;
    };
    const std::function<void(std::size_t, std::size_t)> columns = [&](std::size_t k, std::size_t from) { if (k == generic) { visit(); return; } for (std::size_t j = from; j < a[0].size() && !over; ++j) { cs[k] = j; columns(k + 1, j + 1); } };
    const std::function<void(std::size_t, std::size_t)> lines = [&](std::size_t k, std::size_t from) { if (k == generic) { columns(0, 0); return; } for (std::size_t i = from; i < a.size() && !over; ++i) { rs[k] = i; lines(k + 1, i + 1); } };
    lines(0, 0);
    return found;
}
// `f`: le equazioni come espressioni (= 0), lineari nelle incognite; generic: la risposta per valori
// generici (nullptr: impossibile). I casi vanno in details e nelle note.
void Machine::parametricSystem(const std::vector<E>& equations, const std::vector<E>& f, const std::vector<std::string>& unknowns, const std::string& p, const E& generic, bool free_) {
    Rows whole;
    for (const E& e : f) {
        E origin = e;
        for (const std::string& u : unknowns) origin = substitute(origin, u, num(0));
        std::vector<E> row;
        for (const std::string& u : unknowns) { E one = e; for (const std::string& w : unknowns) one = substitute(one, w, num(w == u ? 1 : 0)); row.push_back(simplest(sub(one, origin))); }
        row.push_back(simplest(neg(origin)));
        whole.push_back(row);
    }
    Rows left = whole;
    for (auto& r : left) r.pop_back();
    std::vector<Root> special = rankDrops(matrixOf(left), p);
    for (const Root& q : rankDrops(matrixOf(whole), p)) if (std::none_of(special.begin(), special.end(), [&](const Root& o) { return std::abs(o.at - q.at) < 1e-9 * std::max(1.0, std::abs(q.at)); })) special.push_back(q);
    if (special.empty()) return;
    std::sort(special.begin(), special.end(), [](const Root& a, const Root& b) { return a.at < b.at; });
    std::vector<Detail> cases;
    std::vector<E> holes;
    for (const Root& q : special) holes.push_back(rel(NotEqual, var(p), q.value));
    cases.push_back({Detail::Link::Item, "Se " + human(logical(Op::And, holes)), generic ? text(generic) : std::string(), {}, generic ? free_ ? "infinite soluzioni" : "una sola soluzione" : "nessuna soluzione"});
    const auto saved = notes;
    for (const Root& q : special) {
        std::vector<E> there;
        for (const E& e : equations) there.push_back(rel("=", substitute(e->args[0], p, q.value), substitute(e->args[1], p, q.value)));
        const std::string where = human(rel("=", var(p), q.value));
        notes.clear();
        E s;
        std::string said;
        try { s = system(there, unknowns); } catch (const Message& w) { said = w.text == "Sistema impossibile" ? "nessuna soluzione" : "infinite soluzioni: ogni valore va bene"; }
        const bool many = std::any_of(notes.begin(), notes.end(), [](const std::string& n) { return n.find("infinite") != std::string::npos; });
        cases.push_back({Detail::Link::Item, "Se " + where, s ? text(s) : std::string(), {}, s ? many ? "infinite soluzioni" : "una sola soluzione" : said});
        notes = saved;
    }
    for (std::size_t i = 0; i < special.size(); ++i) {
        const Detail& d = cases[i + 1];
        const std::string where = human(rel("=", var(p), special[i].value));
        note("per " + where + ": " + (d.text.empty() ? d.note : (d.note == "infinite soluzioni" ? "infinite soluzioni, " : "") + human(parseStored(d.text))));
    }
    details = std::move(cases);
}

} // namespace fx::cas
