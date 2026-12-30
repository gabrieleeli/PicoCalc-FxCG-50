// CAS, STEPS: determinante, inversa, rango, prodotto di matrici (v1.35.0, CA-73; vedi cas_steps.hpp).
// Controllo: con i numeri. Una riga del determinante vale il determinante di partenza; una matrice
// ridotta ha lo stesso spazio delle righe; [A|B] ha sempre A·M⁻¹ = B.
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace fx::cas {
namespace {
using Rows = std::vector<std::vector<E>>;
using Numbers = std::vector<std::vector<std::complex<double>>>;
Rows rowsOf(const E& m) { Rows r; for (const E& a : m->args) r.push_back(a->args); return r; }
E matrixOf(const Rows& r) { std::vector<E> v; for (const auto& a : r) v.push_back(list(a)); return list(v); }
std::string row(std::size_t i) { return "R" + std::to_string(i + 1); }
// «R2 - (3)·R1», «R2 + R1»
std::string move(std::size_t target, const E& k, std::size_t from) {
    if (isNum(k, 1)) return row(target) + " - " + row(from);
    if (isNum(k, -1)) return row(target) + " + " + row(from);
    std::int64_t n, d;
    if (rational(k, n, d) && n < 0) return row(target) + " + " + human(tidy(neg(k))) + "\xC2\xB7" + row(from);
    if (rational(k, n, d)) return row(target) + " - " + human(k) + "\xC2\xB7" + row(from);
    return row(target) + " - (" + human(k) + ")\xC2\xB7" + row(from);
}
bool zeroE(const E& e) { return isNum(tidy(e), 0); }

struct Reducer {
    Machine& m;
    // I valori con le lettere in un punto; vuota se manca un valore.
    Numbers numbers(const Rows& r, int k, const std::vector<std::string>& names) const {
        Env e = m.env;
        samplePoint(names, k, e);
        Numbers out;
        for (const auto& a : r) { out.emplace_back(); for (const E& q : a) { const Value v = evaluate(q, e); if (!v.ok()) return {}; out.back().push_back(v.z); } }
        return out;
    }
    static std::size_t rank(Numbers a) {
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
    void sameSpace(const Rows& a, const Rows& b) const {
        std::vector<std::string> names;
        collectVars(matrixOf(a), names);
        int good = 0;
        for (int k = 0; k < (names.empty() ? 1 : 20) && good < 3; ++k) {
            const Numbers u = numbers(a, k, names), v = numbers(b, k, names);
            if (u.empty() || v.empty()) continue;
            Numbers both = u;
            both.insert(both.end(), v.begin(), v.end());
            const std::size_t r = rank(u);
            if (rank(v) != r || rank(both) != r) throw NoSteps{};
            ++good;
        }
        if (!good) throw NoSteps{};
    }
};
} // namespace

// La matrice ridotta a scala (e, con `full`, a gradini con i perni uguali a 1): ogni riga di `out` e' una
// matrice con le stesse soluzioni. columns: le colonne in cui si cercano i perni.
std::vector<std::vector<E>> Steps::reduce(std::vector<std::vector<E>> a, std::size_t columns, bool full, std::vector<std::size_t>& pivots) {
    const Rows origin = a;
    const Reducer r{m};
    const auto show = [&](const std::string& rule, const std::string& note = {}) { r.sameSpace(origin, a); put(Link::Equivalent, rule, matrixOf(a), note); };
    std::size_t done = 0;
    for (std::size_t c = 0; c < columns && done < a.size(); ++c) {
        std::size_t p = a.size();
        for (std::size_t i = done; i < a.size(); ++i) {
            if (zeroE(a[i][c])) continue;
            const auto cost = [&](const E& e) { std::vector<std::string> v; collectVars(e, v); return weight(e) + (v.empty() ? 0 : 1000) - (isNum(e, 1) ? 1 : 0); };
            if (p == a.size() || cost(a[i][c]) < cost(a[p][c])) p = i;
        }
        if (p == a.size()) continue;
        std::vector<std::string> letters;
        collectVars(a[p][c], letters);
        if (!letters.empty()) throw NoSteps{};               // un perno con le lettere puo' annullarsi: si discute a parte
        if (p != done) { std::swap(a[p], a[done]); show("Si scambiano " + row(p) + " e " + row(done)); }
        if (full && !isNum(a[done][c], 1)) { const E k = a[done][c]; for (E& e : a[done]) e = m.simplest(mul({e, inv(k)})); show("Il perno diventa 1", row(done) + " diviso " + human(k)); }
        std::string how;
        for (std::size_t i = full ? 0 : done + 1; i < a.size(); ++i) {
            if (i == done || zeroE(a[i][c])) continue;
            const E k = m.simplest(mul({a[i][c], inv(a[done][c])}));
            for (std::size_t j = 0; j < a[i].size(); ++j) a[i][j] = m.simplest(sub(a[i][j], mul({k, a[done][j]})));
            how += (how.empty() ? "" : "; ") + move(i, k, done);
        }
        if (!how.empty()) show("Zeri nella colonna " + std::to_string(c + 1), how);
        pivots.push_back(c);
        ++done;
    }
    return a;
}

void Steps::determinant(const E& matrix, const E& result) {
    const Rows a = rowsOf(matrix);
    const std::size_t n = a.size();
    std::vector<std::string> names;
    collectVars(matrix, names);
    const auto det = [](const Rows& r) { return fn("det", {matrixOf(r)}); };
    start(det(a));
    const auto two = [](const Rows& r) { return sub(mul({r[0][0], r[1][1]}), mul({r[0][1], r[1][0]})); };
    if (n == 1) { equal("Un solo elemento", a[0][0]); checkEqual(result); return; }
    if (n == 2) {
        equal("Matrice 2\xC3\x97" "2: a\xC2\xB7" "d - b\xC2\xB7" "c", two(a));
        if (!same(out.back().line, result)) equal("Si calcola", result);
        checkEqual(result);
        return;
    }
    // la riga (o la colonna) con piu' zeri
    std::size_t line = 0, zeros = 0;
    bool column = false;
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t r = 0, c = 0;
        for (std::size_t j = 0; j < n; ++j) { r += zeroE(a[i][j]); c += zeroE(a[j][i]); }
        if (r > zeros) { zeros = r; line = i; column = false; }
        if (c > zeros) { zeros = c; line = i; column = true; }
    }
    if (n == 3 && zeros < 2) {
        std::vector<E> t;
        for (std::size_t i = 0; i < 3; ++i) t.push_back(mul({a[0][i], a[1][(i + 1) % 3], a[2][(i + 2) % 3]}));
        for (std::size_t i = 0; i < 3; ++i) t.push_back(neg(mul({a[0][(i + 2) % 3], a[1][(i + 1) % 3], a[2][i]})));
        equal("Regola di Sarrus: tre diagonali con il +, tre con il -", add(t));
        if (names.empty()) { std::vector<E> v; for (const E& q : t) v.push_back(m.simplest(q)); if (v.size() > 1) equal("Si calcolano i prodotti", add(v)); }
        if (!same(out.back().line, result)) equal(names.empty() ? "Si somma" : "Si sommano i termini simili", result);
        checkEqual(result);
        return;
    }
    if (!names.empty() || zeros + 1 >= n) {                          // sviluppo di Laplace
        std::vector<E> t, v;
        for (std::size_t j = 0; j < n; ++j) {
            const E& e = column ? a[j][line] : a[line][j];
            if (zeroE(e)) continue;
            Rows minor;
            for (std::size_t p = 0; p < n; ++p) { if (p == (column ? j : line)) continue; minor.emplace_back(); for (std::size_t q = 0; q < n; ++q) if (q != (column ? line : j)) minor.back().push_back(a[p][q]); }
            const E s = (line + j) % 2 ? neg(e) : e;
            t.push_back(isNum(s, 1) ? det(minor) : mul({s, det(minor)}));
            const E d = m.determinant(matrixOf(minor));
            v.push_back(isNum(s, 1) ? d : mul({s, d}));
        }
        if (t.empty()) { equal(std::string("Una ") + (column ? "colonna" : "riga") + " di zeri", num(0)); checkEqual(result); return; }
        equal(std::string("Sviluppo di Laplace secondo la ") + (column ? "colonna " : "riga ") + std::to_string(line + 1), add(t), "elemento per il suo complemento algebrico, con i segni a scacchiera");
        equal(n == 3 ? "Determinanti 2\xC3\x97" "2" : "Si calcolano i minori", add(v));
        if (!same(out.back().line, result)) equal("Si calcola", result);
        checkEqual(result);
        return;
    }
    // riduzione a triangolo: il determinante cambia solo di segno negli scambi
    Rows b = a;
    bool minus = false;
    const auto line_ = [&](const Rows& r) { return minus ? neg(det(r)) : det(r); };
    for (std::size_t c = 0; c + 1 < n; ++c) {
        std::size_t p = n;
        for (std::size_t i = c; i < n; ++i) if (!zeroE(b[i][c]) && (p == n || weight(b[i][c]) < weight(b[p][c]) || (isNum(b[i][c], 1) && !isNum(b[p][c], 1)))) p = i;
        if (p == n) { equal("La colonna " + std::to_string(c + 1) + " \xC3\xA8 nulla sotto la diagonale: il determinante \xC3\xA8 0", num(0)); checkEqual(result); return; }
        if (p != c) { std::swap(b[p], b[c]); minus = !minus; equal("Si scambiano " + row(p) + " e " + row(c) + ": il segno cambia", line_(b)); }
        std::string how;
        for (std::size_t i = c + 1; i < n; ++i) {
            if (zeroE(b[i][c])) continue;
            const E k = m.simplest(mul({b[i][c], inv(b[c][c])}));
            for (std::size_t j = 0; j < n; ++j) b[i][j] = m.simplest(sub(b[i][j], mul({k, b[c][j]})));
            how += (how.empty() ? "" : "; ") + move(i, k, c);
        }
        if (!how.empty()) equal("Zeri sotto la diagonale: il determinante non cambia", line_(b), how);
    }
    std::vector<E> d;
    if (minus) d.push_back(num(-1));
    for (std::size_t i = 0; i < n; ++i) d.push_back(b[i][i]);
    equal("Matrice triangolare: prodotto della diagonale", mul(d));
    if (!same(out.back().line, result)) equal("Si calcola", result);
    checkEqual(result);
}

void Steps::inverse(const E& matrix, const E& result, const std::string& message) {
    const Rows a = rowsOf(matrix);
    const std::size_t n = a.size();
    const E d = m.determinant(matrix);
    if (!result) {
        if (message.find("non ha inversa") == std::string::npos) throw NoSteps{};
        determinant(matrix, d);
        out.push_back({Link::Equivalent, "Determinante nullo: la matrice non ha inversa", nullptr, nullptr, {}});
        return;
    }
    std::vector<std::string> names;
    collectVars(matrix, names);
    const Rows b = rowsOf(result);
    // P·M = det·I, con i numeri
    const auto product = [&](const Rows& p, const E& k) {
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j) {
                std::vector<E> s;
                for (std::size_t q = 0; q < n; ++q) s.push_back(mul({p[i][q], a[q][j]}));
                if (!m.verified(add(s), i == j ? k : num(0), true) && !m.zero(sub(add(s), i == j ? k : num(0)))) throw NoSteps{};
            }
    };
    product(b, num(1));
    start(matrix, "Si cerca l'inversa di");
    if (n == 2 || !names.empty()) {
        out.push_back({Link::Fact, "Determinante", rel("=", fn("det", {matrix}), d), nullptr, "diverso da zero: l'inversa esiste"});
        Rows c(n, std::vector<E>(n));
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j) {
                Rows minor;
                for (std::size_t p = 0; p < n; ++p) { if (p == i) continue; minor.emplace_back(); for (std::size_t q = 0; q < n; ++q) if (q != j) minor.back().push_back(a[p][q]); }
                const E v = n == 1 ? num(1) : n == 2 ? minor[0][0] : m.determinant(matrixOf(minor));
                c[i][j] = (i + j) % 2 ? m.simplest(neg(v)) : v;
            }
        Rows t(n, std::vector<E>(n));
        for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) t[j][i] = c[i][j];
        product(t, d);
        if (n == 2) out.push_back({Link::Fact, "Si scambia la diagonale e si cambia segno agli altri due", matrixOf(t), nullptr, {}});
        else {
            out.push_back({Link::Fact, "Matrice dei complementi algebrici", matrixOf(c), nullptr, "ogni elemento: il determinante che resta togliendo la sua riga e la sua colonna, con i segni a scacchiera"});
            out.push_back({Link::Fact, "Trasposta (matrice aggiunta)", matrixOf(t), nullptr, {}});
        }
        out.push_back({Link::Fact, "Si divide per il determinante", result, nullptr, {}});
        return;
    }
    Rows w = a;                                                      // [M | I]
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) w[i].push_back(num(i == j));
    out.push_back({Link::Equivalent, "Gauss-Jordan: accanto a M si scrive l'identit\xC3\xA0", matrixOf(w), nullptr, "le stesse operazioni trasformano M in I e I nell'inversa"});
    std::vector<std::size_t> pivots;
    w = reduce(w, n, true, pivots);
    if (pivots.size() != n) throw NoSteps{};
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) if (!same(w[i][n + j], b[i][j]) && !m.zero(sub(w[i][n + j], b[i][j]))) throw NoSteps{};
    out.push_back({Link::Equivalent, "A destra c'\xC3\xA8 l'inversa", result, nullptr, {}});
}

void Steps::rank(const E& matrix, const E& result, const std::vector<std::string>& notes) {
    const Rows a = rowsOf(matrix);
    std::int64_t r, one;
    if (!rational(result, r, one)) throw NoSteps{};
    std::vector<std::string> names;
    collectVars(matrix, names);
    start(matrix, "Rango di");
    if (names.empty()) {
        std::vector<std::size_t> pivots;
        (void)reduce(a, a[0].size(), false, pivots);
        if (pivots.size() != static_cast<std::size_t>(r)) throw NoSteps{};
        out.push_back({Link::Equivalent, "Righe non nulle della matrice a scala", result, nullptr, "sono " + std::to_string(r) + ": il rango \xC3\xA8 il loro numero"});
        return;
    }
    if (names.size() > 1) throw NoSteps{};
    // un minore d'ordine massimo, poi i valori in cui si annulla
    const std::size_t n = static_cast<std::size_t>(r);
    E minor, d;
    std::vector<std::size_t> rs(n), cs(n);
    const std::function<bool(std::size_t, std::size_t)> columns = [&](std::size_t k, std::size_t from) -> bool {
        if (k == n) {
            Rows w;
            for (std::size_t i : rs) { w.emplace_back(); for (std::size_t j : cs) w.back().push_back(a[i][j]); }
            const E v = m.determinant(matrixOf(w));
            if (isNum(v, 0) || m.zero(v)) return false;
            minor = matrixOf(w); d = v;
            return true;
        }
        for (std::size_t j = from; j < a[0].size(); ++j) { cs[k] = j; if (columns(k + 1, j + 1)) return true; }
        return false;
    };
    const std::function<bool(std::size_t, std::size_t)> lines = [&](std::size_t k, std::size_t from) -> bool {
        if (k == n) return columns(0, 0);
        for (std::size_t i = from; i < a.size(); ++i) { rs[k] = i; if (lines(k + 1, i + 1)) return true; }
        return false;
    };
    if (!n || !lines(0, 0)) throw NoSteps{};
    out.push_back({Link::Fact, "Un minore di ordine " + std::to_string(r), rel("=", fn("det", {minor}), d), nullptr, containsVar(d, names[0]) ? "dove non si annulla il rango \xC3\xA8 " + std::to_string(r) : "non si annulla mai"});
    if (containsVar(d, names[0])) {
        const auto saved = m.notes;
        const Roots z = m.solve(d, num(0), names[0]);
        m.notes = saved;
        if (z.numeric || z.all || z.region) throw NoSteps{};
        if (z.list.empty()) out.back().note = "non si annulla per nessun valore reale";
        else {
            std::vector<E> v;
            for (const Root& q : z.list) v.push_back(rel("=", var(names[0]), q.value));
            out.push_back({Link::Fact, "Si annulla per", logical(Op::Or, v), nullptr, "qui il rango si guarda a parte"});
        }
        for (const Root& q : z.list) {
            Rows w = a;
            for (auto& l : w) for (E& e : l) e = m.simplest(substitute(e, names[0], q.value));
            const E s = m.rank(matrixOf(w));
            const std::string at = human(rel("=", var(names[0]), q.value));
            // la nota del risultato dice lo stesso?
            const bool less = !isNum(s, static_cast<long long>(r));
            if (less && std::find(notes.begin(), notes.end(), "rango " + text(s) + " per " + at) == notes.end()) throw NoSteps{};
            m.notes = saved;
            out.push_back({Link::Fact, "Per " + at + " il rango \xC3\xA8 " + text(s), matrixOf(w), nullptr, less ? "" : "un altro minore non si annulla"});
        }
    }
    out.push_back({Link::Equivalent, "Rango", result, nullptr, {}});
}

// Somme, prodotti e potenze scritti dall'utente: gli elementi prima di calcolarli.
void Steps::matrixProduct(const E& e, const E& result) {
    if (!isMatrix(result)) throw NoSteps{};
    std::vector<E> factors;
    std::int64_t n, d;
    if (e->op == Op::Pow) {
        if (!rational(tidy(e->args[1]), n, d) || d != 1 || n < 2 || n > 5) throw NoSteps{};
        factors.assign(static_cast<std::size_t>(n), e->args[0]);
    } else if (e->op == Op::Mul || e->op == Op::Add) factors = e->args;
    else throw NoSteps{};
    start(e);
    const auto check = [&](const E& w) {
        const Rows a = rowsOf(w), b = rowsOf(result);
        if (a.size() != b.size() || a[0].size() != b[0].size()) throw NoSteps{};
        for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < a[0].size(); ++j) if (!m.verified(a[i][j], b[i][j]) && !m.zero(sub(a[i][j], b[i][j]))) throw NoSteps{};
    };
    for (E& f : factors) f = containsMatrix(f) ? m.matrices(f) : f;
    if (e->op == Op::Add) {
        Rows w = rowsOf(factors[0]);
        for (std::size_t k = 1; k < factors.size(); ++k) { const Rows o = rowsOf(factors[k]); for (std::size_t i = 0; i < w.size(); ++i) for (std::size_t j = 0; j < w[0].size(); ++j) w[i][j] = add({w[i][j], o[i][j]}); }
        check(matrixOf(w));
        out.push_back({Link::Equal, "Si sommano gli elementi con lo stesso posto", matrixOf(w), nullptr, {}});
        if (!same(out.back().line, result)) out.push_back({Link::Equal, "Si calcola", result, nullptr, {}});
        return;
    }
    if (e->op == Op::Pow) out.push_back({Link::Equal, "Potenza: prodotti ripetuti", mul(factors), nullptr, {}});
    E now = factors[0];
    for (std::size_t k = 1; k < factors.size(); ++k) {
        const std::vector<E> rest(factors.begin() + static_cast<std::ptrdiff_t>(k) + 1, factors.end());
        const auto whole = [&](const E& w) { std::vector<E> v{w}; v.insert(v.end(), rest.begin(), rest.end()); if (rest.empty()) check(w); return mul(v); };
        const E& next = factors[k];
        if (isMatrix(now) && isMatrix(next)) {
            const Rows a = rowsOf(now), b = rowsOf(next);
            Rows w(a.size(), std::vector<E>(b[0].size()));
            for (std::size_t i = 0; i < a.size(); ++i)
                for (std::size_t j = 0; j < b[0].size(); ++j) { std::vector<E> s; for (std::size_t q = 0; q < b.size(); ++q) s.push_back(mul({a[i][q], b[q][j]})); w[i][j] = add(s); }
            const std::string size = std::to_string(a.size()) + "\xC3\x97" + std::to_string(b.size()) + " per " + std::to_string(b.size()) + "\xC3\x97" + std::to_string(b[0].size());
            out.push_back({Link::Equal, "Riga per colonna", whole(matrixOf(w)), nullptr, size + ": l'elemento (i,j) \xC3\xA8 la riga i per la colonna j"});
        } else {
            const E& matrix = isMatrix(now) ? now : next;
            const E& number_ = isMatrix(now) ? next : now;
            if (!isMatrix(matrix)) { now = m.simplest(mul({now, next})); continue; }
            Rows w = rowsOf(matrix);
            for (auto& r : w) for (E& q : r) q = mul({number_, q});
            out.push_back({Link::Equal, "Un numero per una matrice: si moltiplica ogni elemento", whole(matrixOf(w)), nullptr, {}});
        }
        now = m.matrices(mul({now, next}));
        const E line = whole(now);
        if (!same(out.back().line, line)) out.push_back({Link::Equal, "Si calcola", line, nullptr, {}});
    }
    if (!same(now, result)) throw NoSteps{};
}

} // namespace fx::cas
