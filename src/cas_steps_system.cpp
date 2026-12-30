// CAS, STEPS: sistemi lineari con il metodo di eliminazione (v1.34.0; vedi cas_steps.hpp).
// Controllo: le righe di ogni passaggio generano lo stesso spazio di quelle di partenza (stesso
// rango, da sole e insieme), quindi il sistema ha le stesse soluzioni.
#include "cas_steps.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
using Row = std::vector<E>;                        // coefficienti e termine noto
std::size_t rankOf(std::vector<std::vector<double>> a) {
    std::size_t r = 0;
    const std::size_t columns = a.empty() ? 0 : a[0].size();
    for (std::size_t c = 0; c < columns && r < a.size(); ++c) {
        std::size_t best = r;
        for (std::size_t i = r; i < a.size(); ++i) if (std::abs(a[i][c]) > std::abs(a[best][c])) best = i;
        double size = 0;
        for (const auto& row : a) for (double v : row) size = std::max(size, std::abs(v));
        if (std::abs(a[best][c]) <= 1e-9 * std::max(size, 1e-30)) continue;
        std::swap(a[best], a[r]);
        for (std::size_t i = r + 1; i < a.size(); ++i) { const double k = a[i][c] / a[r][c]; for (std::size_t j = c; j < columns; ++j) a[i][j] -= k * a[r][j]; }
        ++r;
    }
    return r;
}
} // namespace

void Steps::system(const std::vector<E>& equations, const std::vector<std::string>& unknowns, const E& result, const std::string& message) {
    const std::size_t n = unknowns.size();
    if (n < 2 || n > 4 || equations.size() > 5) throw NoSteps{};
    std::vector<Row> rows;
    std::vector<std::string> names;
    for (const E& q : equations) {
        const E f = sub(q->args[0], q->args[1]);
        E rest = f;
        for (const std::string& u : unknowns) rest = substitute(rest, u, num(0));
        Row r;
        std::vector<E> whole;
        for (const std::string& u : unknowns) {
            E one = f;
            for (const std::string& w : unknowns) one = substitute(one, w, num(w == u ? 1 : 0));
            r.push_back(m.simplest(sub(one, rest)));
            whole.push_back(mul({r.back(), var(u)}));
        }
        whole.push_back(rest);
        if (!m.verified(f, add(whole))) throw NoSteps{};
        r.push_back(m.simplest(neg(rest)));
        collectVars(list(r), names);
        rows.push_back(r);
    }
    if (!names.empty()) throw NoSteps{};               // parametri: il risultato ha le sue condizioni
    const auto numbers = [&](const std::vector<Row>& a) { std::vector<std::vector<double>> v; for (const Row& r : a) { v.emplace_back(); for (const E& e : r) { const auto d = constantValue(e, m.env); if (!d) throw NoSteps{}; v.back().push_back(*d); } } return v; };
    const auto first = numbers(rows);
    const auto equationOf = [&](const Row& r) {
        std::vector<E> t;
        for (std::size_t j = 0; j < n; ++j) if (!isNum(r[j], 0)) t.push_back(isNum(r[j], 1) ? var(unknowns[j]) : tidy(mul({r[j], var(unknowns[j])})));
        TidyOptions o;
        o.sortTerms = false;
        return rel("=", tidy(add(t), o), r[n]);
    };
    const auto show = [&](const std::string& rule, const std::string& note = {}) {
        const auto now = numbers(rows);
        auto both = first;
        both.insert(both.end(), now.begin(), now.end());
        if (rankOf(now) != rankOf(first) || rankOf(both) != rankOf(first)) throw NoSteps{};
        std::vector<E> v;
        for (const Row& r : rows) v.push_back(equationOf(r));
        const E line = logical(Op::And, v);
        if (!same(out.back().line, line)) put(Link::Equivalent, rule, line, note);
    };
    start(logical(Op::And, equations));
    show("Si ordinano le incognite a primo membro");
    const auto zero = [&](const E& e) { return isNum(tidy(e), 0); };
    std::size_t done = 0;
    std::vector<std::size_t> pivot;
    for (std::size_t c = 0; c < n && done < rows.size(); ++c) {
        std::size_t p = rows.size();
        for (std::size_t i = done; i < rows.size(); ++i) {
            if (zero(rows[i][c])) continue;
            if (p == rows.size() || (weight(rows[i][c]) < weight(rows[p][c])) || (isNum(rows[i][c], 1) && !isNum(rows[p][c], 1))) p = i;
        }
        if (p == rows.size()) continue;
        if (p != done) { std::swap(rows[p], rows[done]); show("Si scambiano due equazioni"); }
        bool any = false;
        std::string how;
        for (std::size_t i = done + 1; i < rows.size(); ++i) {
            if (zero(rows[i][c])) continue;
            const E k = m.simplest(mul({rows[i][c], inv(rows[done][c])}));
            for (std::size_t j = 0; j <= n; ++j) rows[i][j] = m.simplest(sub(rows[i][j], mul({k, rows[done][j]})));
            how += (how.empty() ? "" : "; ") + std::string("equazione ") + std::to_string(i + 1) + " meno " + (isNum(k, 1) ? "" : "(" + human(k) + ")\xC2\xB7") + "equazione " + std::to_string(done + 1);
            any = true;
        }
        if (any) show("Si elimina " + unknowns[c], how);
        pivot.push_back(c);
        ++done;
    }
    // righe senza incognite: 0=0 si toglie, 0=c e' impossibile
    for (std::size_t i = rows.size(); i-- > done;) {
        if (zero(rows[i][n])) { rows.erase(rows.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
        if (message.find("impossibile") == std::string::npos) throw NoSteps{};
        out.push_back({Link::Equivalent, message, nullptr, nullptr, "resta 0=" + human(rows[i][n]) + ", che \xC3\xA8 falsa"});
        return;
    }
    show("L'equazione 0=0 si toglie");
    // all'indietro
    for (std::size_t i = done; i-- > 0;) {
        const std::size_t c = pivot[i];
        const E k = rows[i][c];
        if (!isNum(k, 1)) { for (E& e : rows[i]) e = m.simplest(mul({e, inv(k)})); show("Si ricava " + unknowns[c], "si divide per " + human(k)); }
        bool any = false;
        for (std::size_t q = 0; q < i; ++q) {
            if (zero(rows[q][c])) continue;
            const E w = rows[q][c];
            for (std::size_t j = 0; j <= n; ++j) rows[q][j] = m.simplest(sub(rows[q][j], mul({w, rows[i][j]})));
            any = true;
        }
        if (any) show("Si sostituisce " + unknowns[c] + " nelle altre");
    }
    if (!result) throw NoSteps{};
    // il risultato soddisfa le equazioni di partenza, incognite libere comprese
    std::vector<std::pair<std::string, E>> values;
    for (const E& q : result->op == Op::And ? result->args : std::vector<E>{result}) values.emplace_back(q->args[0]->text, q->args[1]);
    for (const E& q : equations) {
        E d = sub(q->args[0], q->args[1]);
        for (const auto& [u, v] : values) d = substitute(d, u, v);
        if (!m.zero(d)) throw NoSteps{};
    }
    if (values.size() != done) throw NoSteps{};
    if (!same(out.back().line, result)) put(Link::Equivalent, "Soluzione", result, done < n ? "infinite soluzioni: le altre incognite sono libere" : "");
}

} // namespace fx::cas
