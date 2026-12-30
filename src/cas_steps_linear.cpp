// CAS, STEPS: riduzione, nucleo, immagine, autovettori, diagonalizzazione, vettori, sistemi con un
// parametro (v1.35.0, CA-95; vedi cas_steps.hpp). I conti sono quelli di cas_linear.cpp, gia' controllati;
// qui ogni riga in piu' passa da un confronto con i numeri.
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
using Rows = std::vector<std::vector<E>>;
Rows rowsOf(const E& m) { Rows r; for (const E& a : m->args) r.push_back(a->args); return r; }
E matrixOf(const Rows& r) { std::vector<E> v; for (const auto& a : r) v.push_back(list(a)); return list(v); }
E column(const std::vector<E>& v) { Rows r; for (const E& e : v) r.push_back({e}); return matrixOf(r); }
std::string numbersText(const std::vector<std::size_t>& v) { std::string s; for (std::size_t i : v) s += (s.empty() ? "" : ", ") + std::to_string(i + 1); return s; }
} // namespace

void Steps::reducedForm(const E& matrix, const E& result) {
    start(matrix, "Si riduce per righe");
    std::vector<std::size_t> pivots;
    const E last = matrixOf(reduce(rowsOf(matrix), matrix->args[0]->args.size(), true, pivots));
    if (!same(last, result)) throw NoSteps{};
    if (out.size() < 2) out.push_back({Link::Equivalent, "\xC3\x88 gi\xC3\xA0 ridotta: ogni perno \xC3\xA8 1 e sta da solo nella sua colonna", result, nullptr, {}});
}
void Steps::nullSpace(const E& matrix, const E& result, const std::string& message) {
    start(matrix, "Si risolve M\xC2\xB7v=0: si riduce M");
    std::vector<std::size_t> pivots, loose;
    const Rows r = reduce(rowsOf(matrix), matrix->args[0]->args.size(), true, pivots);
    for (std::size_t c = 0; c < r[0].size(); ++c) if (std::find(pivots.begin(), pivots.end(), c) == pivots.end()) loose.push_back(c);
    if (!result) {
        if (!loose.empty()) throw NoSteps{};
        out.push_back({Link::Equivalent, "Un perno in ogni colonna: solo il vettore nullo", nullptr, nullptr, message});
        return;
    }
    const Rows b = rowsOf(result);
    if (loose.empty() || b[0].size() != loose.size()) throw NoSteps{};
    out.push_back({Link::Fact, "Colonne senza perno: " + numbersText(loose), nullptr, nullptr, "le loro incognite sono libere: una vale 1 e le altre 0, a turno"});
    for (std::size_t k = 0; k < loose.size(); ++k) {
        std::vector<E> v;
        for (const auto& row : b) v.push_back(row[k]);
        for (std::size_t i = 0; i < r.size(); ++i) { std::vector<E> s; for (std::size_t j = 0; j < v.size(); ++j) s.push_back(mul({r[i][j], v[j]})); if (!m.zero(add(s))) throw NoSteps{}; }
        out.push_back({Link::Fact, "Vettore dalla colonna " + std::to_string(loose[k] + 1), column(v), nullptr, "a meno di un numero"});
    }
    out.push_back({Link::Equivalent, "Base del nucleo, in colonna", result, nullptr, {}});
}
void Steps::columnSpace(const E& matrix, const E& result) {
    start(matrix, "Si riduce a scala");
    if (!result) { for (const auto& r : rowsOf(matrix)) for (const E& e : r) if (!m.zero(e)) throw NoSteps{}; out.push_back({Link::Equivalent, "Nessun perno: la matrice \xC3\xA8 nulla", nullptr, nullptr, "l'immagine contiene solo il vettore nullo"}); return; }
    std::vector<std::size_t> pivots;
    (void)reduce(rowsOf(matrix), matrix->args[0]->args.size(), false, pivots);
    const Rows a = rowsOf(matrix), b = rowsOf(result);
    if (b[0].size() != pivots.size()) throw NoSteps{};
    for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t k = 0; k < pivots.size(); ++k) if (!m.zero(sub(a[i][pivots[k]], b[i][k]))) throw NoSteps{};
    out.push_back({Link::Equivalent, "Colonne con un perno: " + numbersText(pivots), result, nullptr, "le stesse colonne della matrice di partenza sono una base dell'immagine"});
}
void Steps::characteristic(const E& matrix, const std::string& x, const E& result) {
    Rows a = rowsOf(matrix);
    for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < a.size(); ++j) a[i][j] = i == j ? tidy(sub(var(x), a[i][j])) : m.simplest(neg(a[i][j]));
    determinant(matrixOf(a), result);
    out.front().rule = "Determinante di " + x + "I-M";
}
void Steps::eigen(const E& matrix, const E& result, const std::string& message, bool diagonal) {
    const std::string x = containsVar(matrix, "x") ? "t" : "x";
    const std::size_t n = matrix->args.size();
    int missing = 0;
    const auto spaces = m.eigenSpaces(matrix, missing);
    const E p = m.characteristic(matrix, x);
    start(matrix, "Autovalori e autovettori di");
    Rows a = rowsOf(matrix);
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) a[i][j] = i == j ? tidy(sub(var(x), a[i][j])) : m.simplest(neg(a[i][j]));
    out.push_back({Link::Fact, "Polinomio caratteristico", rel("=", fn("det", {matrixOf(a)}), p), nullptr, "det(" + x + "I-M)"});
    std::vector<E> values;
    for (const EigenSpace& s : spaces) values.push_back(rel(s.approximate ? Approx : "=", var(x), s.value));
    if (!values.empty()) out.push_back({Link::Fact, "Autovalori: gli zeri del polinomio", rel("=", p, num(0)), logical(Op::Or, values), missing > 0 ? std::to_string(missing) + " autovalori complessi" : ""});
    if (values.empty()) { out.push_back({Link::Equivalent, message, nullptr, nullptr, "il polinomio non ha zeri reali"}); return; }
    for (const EigenSpace& s : spaces) {
        if (s.approximate) throw NoSteps{};
        Rows b = rowsOf(matrix);
        for (std::size_t i = 0; i < n; ++i) b[i][i] = m.simplest(sub(b[i][i], s.value));
        std::vector<std::size_t> pivots;
        std::vector<E> guards;
        const std::string l = human(s.value);
        out.push_back({Link::Fact, "Per l'autovalore " + l + " si risolve (M-" + (s.value->op == Op::Add || l[0] == '-' ? "(" + l + ")" : l) + "I)v=0", matrixOf(b), nullptr, {}});
        out.push_back({Link::Fact, "Ridotta", m.rowReduced(matrixOf(b), pivots, guards), nullptr, {}});
        Rows v(n);
        for (const auto& w : s.vectors) for (std::size_t i = 0; i < n; ++i) v[i].push_back(w[i]);
        out.push_back({Link::Fact, s.vectors.size() > 1 ? "Autovettori, in colonna" : "Autovettore", matrixOf(v), nullptr, "molteplicit\xC3\xA0 algebrica " + std::to_string(s.algebraic) + ", geometrica " + std::to_string(s.vectors.size())});
    }
    if (!diagonal) { out.push_back({Link::Equivalent, "Autovettori in colonna", result, nullptr, {}}); return; }
    if (!result) { out.push_back({Link::Equivalent, message, nullptr, nullptr, "servono " + std::to_string(n) + " autovettori indipendenti"}); return; }
    out.push_back({Link::Fact, "P: gli autovettori in colonna", result->args[0]->args[1], nullptr, {}});
    out.push_back({Link::Fact, "D: gli autovalori, nello stesso ordine", result->args[1]->args[1], nullptr, {}});
    out.push_back({Link::Equivalent, "M=P\xC2\xB7" "D\xC2\xB7P^(-1)", result, nullptr, "verifica: M\xC2\xB7P=P\xC2\xB7" "D"});
}

// ---------------------------------------------------------------- vettori
void Steps::vectors(const std::string& f, const std::vector<E>& a, const std::vector<E>& b, const E& call, const E& result) {
    start(call);
    const auto dotted = [&](const std::vector<E>& u, const std::vector<E>& v) { std::vector<E> s; for (std::size_t i = 0; i < u.size(); ++i) s.push_back(mul({u[i], v[i]})); return add(s); };
    const auto last = [&](const std::string& rule = "Si calcola") { if (!same(out.back().line, result)) out.push_back({Link::Equal, rule, result, nullptr, {}}); };
    const auto check = [&](const E& x, const E& y) { if (!m.verified(x, y) && !m.zero(sub(x, y))) throw NoSteps{}; };
    if (f == "dot") { const E s = dotted(a, b); check(s, result); out.push_back({Link::Equal, "Componente per componente, poi si somma", s, nullptr, {}}); last(); return; }
    if (f == "norm") { const E s = fn("sqrt", {dotted(a, a)}); check(s, result); out.push_back({Link::Equal, "Radice della somma dei quadrati", s, nullptr, {}}); last(); return; }
    if (f == "cross") {
        std::vector<E> v;
        for (std::size_t i = 0; i < 3; ++i) { v.push_back(sub(mul({a[(i + 1) % 3], b[(i + 2) % 3]}), mul({a[(i + 2) % 3], b[(i + 1) % 3]}))); check(v.back(), result->args[0]->args[i]); }
        out.push_back({Link::Equal, "Minori 2\xC3\x97" "2 delle componenti", list({list(v)}), nullptr, "(a2b3-a3b2, a3b1-a1b3, a1b2-a2b1)"});
        last();
        return;
    }
    if (f == "angle") {
        const E d = m.dotProduct(a, b), p = m.vectorNorm(a), q = m.vectorNorm(b), c = m.simplest(mul({d, inv(mul({p, q}))}));
        out.push_back({Link::Fact, "Prodotto scalare", rel("=", dotted(a, b), d), nullptr, {}});
        out.push_back({Link::Fact, "Norma del primo", rel("=", fn("sqrt", {dotted(a, a)}), p), nullptr, {}});
        out.push_back({Link::Fact, "Norma del secondo", rel("=", fn("sqrt", {dotted(b, b)}), q), nullptr, {}});
        const E s = fn("acos", {mul({d, inv(mul({p, q}))})});
        check(s, result);
        out.push_back({Link::Equal, "Il coseno \xC3\xA8 u\xC2\xB7v/(|u||v|)", s, nullptr, "coseno: " + human(c)});
        last();
        return;
    }
    const E d = m.dotProduct(a, b), q = m.dotProduct(b, b);
    out.push_back({Link::Fact, "Prodotto scalare u\xC2\xB7v", rel("=", dotted(a, b), d), nullptr, {}});
    out.push_back({Link::Fact, "Quadrato della norma di v", rel("=", dotted(b, b), q), nullptr, {}});
    std::vector<E> v;
    for (std::size_t i = 0; i < b.size(); ++i) { v.push_back(mul({d, inv(q), b[i]})); check(v.back(), result->args[0]->args[i]); }
    out.push_back({Link::Equal, "(u\xC2\xB7v)/(v\xC2\xB7v) per v", list({list(v)}), nullptr, {}});
    last();
}

// ---------------------------------------------------------------- sistema lineare con un parametro
void Steps::parametricSystem(const std::vector<E>& equations, const std::vector<std::string>& unknowns, const std::vector<Detail>& cases, const E& result, const std::string& message) {
    if (cases.empty()) throw NoSteps{};
    Rows a;
    for (const E& q : equations) {
        const E f = sub(q->args[0], q->args[1]);
        E rest = f;
        for (const std::string& u : unknowns) rest = substitute(rest, u, num(0));
        a.emplace_back();
        for (const std::string& u : unknowns) { E one = f; for (const std::string& w : unknowns) one = substitute(one, w, num(w == u ? 1 : 0)); a.back().push_back(m.simplest(sub(one, rest))); }
    }
    start(logical(Op::And, equations));
    out.push_back({Link::Fact, "Matrice dei coefficienti", matrixOf(a), nullptr, {}});
    if (a.size() == a[0].size()) {
        const E d = m.determinant(matrixOf(a));
        out.push_back({Link::Fact, "Il suo determinante", rel("=", fn("det", {matrixOf(a)}), d), nullptr, "se non \xC3\xA8 zero la soluzione \xC3\xA8 una sola (Cramer)"});
    } else out.push_back({Link::Fact, "Rouch\xC3\xA9-Capelli: si confrontano i ranghi con e senza i termini noti", nullptr, nullptr, "cambiano solo per i valori qui sotto"});
    for (const Detail& d : cases) out.push_back({Link::Fact, d.title, d.text.empty() ? nullptr : parseStored(d.text), nullptr, d.note});
    out.push_back({Link::Equivalent, result ? "In generale" : message, result, nullptr, "con le eccezioni scritte sopra"});
}

} // namespace fx::cas
