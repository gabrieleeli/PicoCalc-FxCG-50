#pragma once
// CAS (v1.35.0): giudice dei passaggi di matrici, semplificazioni, campi di esistenza e sistemi (CA-73,
// CA-75, CA-76). Scritto a parte da cas_steps_*: determinanti con l'eliminazione, ranghi, valori di
// verita' in molti punti. Lo usano cas_steps_test e fuzz_cas.
#include "cas_steps_judge.hpp"
#include <complex>

namespace casjudge {
using Grid = std::vector<std::vector<double>>;
inline bool isGrid(const E& e) { return e->op == Op::List && !e->args.empty() && e->args[0]->op == Op::List; }
inline Env envOf(const Vars& v) { Env e; for (const auto& [k, x] : v) e.set(k, x); return e; }
inline double determinant(Grid a) {
    double d = 1;
    const std::size_t n = a.size();
    for (std::size_t c = 0; c < n; ++c) {
        std::size_t p = c;
        for (std::size_t i = c; i < n; ++i) if (std::abs(a[i][c]) > std::abs(a[p][c])) p = i;
        if (a[p][c] == 0) return 0;
        if (p != c) { std::swap(a[p], a[c]); d = -d; }
        d *= a[c][c];
        for (std::size_t i = c + 1; i < n; ++i) { const double k = a[i][c] / a[c][c]; for (std::size_t j = c; j < n; ++j) a[i][j] -= k * a[c][j]; }
    }
    return d;
}
inline Grid gridOf(const E& m, const Vars& v);
// Il valore di una riga con dentro dei det(…).
inline double valueWithDet(const E& e, const Vars& v) {
    return plain(replaced(e, [&](const E& n) -> E { return isFn(n, "det") ? number(determinant(gridOf(n->args[0], v))) : nullptr; }), v);
}
inline Grid gridOf(const E& m, const Vars& v) { Grid g; for (const E& r : m->args) { g.emplace_back(); for (const E& q : r->args) g.back().push_back(valueWithDet(q, v)); } return g; }
inline int rankOf(Grid a) {
    double size = 0;
    for (const auto& r : a) for (double x : r) size = std::max(size, std::abs(x));
    std::size_t r = 0;
    for (std::size_t c = 0; !a.empty() && c < a[0].size() && r < a.size(); ++c) {
        std::size_t p = r;
        for (std::size_t i = r; i < a.size(); ++i) if (std::abs(a[i][c]) > std::abs(a[p][c])) p = i;
        if (std::abs(a[p][c]) <= 1e-9 * size) continue;
        std::swap(a[p], a[r]);
        for (std::size_t i = r + 1; i < a.size(); ++i) { const double k = a[i][c] / a[r][c]; for (std::size_t j = 0; j < a[0].size(); ++j) a[i][j] -= k * a[r][j]; }
        ++r;
    }
    return static_cast<int>(r);
}
inline Grid times(const Grid& a, const Grid& b) { Grid c(a.size(), std::vector<double>(b[0].size())); for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < b[0].size(); ++j) for (std::size_t k = 0; k < b.size(); ++k) c[i][j] += a[i][k] * b[k][j]; return c; }
inline bool sameGrid(const Grid& a, const Grid& b, double t = 1e-8) { if (a.size() != b.size() || a[0].size() != b[0].size()) return false; for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < a[0].size(); ++j) if (!close(a[i][j], b[i][j], t)) return false; return true; }
// Un'espressione tra matrici, calcolata da capo.
inline Grid matrixValue(const E& e, const Vars& v) {
    if (isGrid(e)) return gridOf(e, v);
    Grid out;
    double k = 1;
    if (e->op == Op::Pow) { const Grid a = matrixValue(e->args[0], v); out = a; for (int i = 1; i < static_cast<int>(plain(e->args[1], v)); ++i) out = times(out, a); return out; }
    for (const E& a : e->args) {
        if (!contains(a, Op::List)) { k *= plain(a, v); continue; }
        const Grid g = matrixValue(a, v);
        if (out.empty()) out = g;
        else if (e->op == Op::Add) for (std::size_t i = 0; i < g.size(); ++i) for (std::size_t j = 0; j < g[0].size(); ++j) out[i][j] += g[i][j];
        else out = times(out, g);
    }
    for (auto& r : out) for (double& x : r) x *= k;
    return out;
}
// Vero se x sta nell'insieme, con k intero qualsiasi (≠: per nessun k).
inline std::optional<bool> member(const E& set, const Env& env) {
    if (!contains(set, Op::Var, "k")) return holds(set, env);
    const bool excluded = contains(set, Op::Rel, "\xE2\x89\xA0");
    for (int k = -25; k <= 25; ++k) { Env e = env; e.set("k", k); const auto t = holds(set, e); if (excluded ? t && !*t : t && *t) return !excluded; }
    return excluded;
}

// kind: M determinante e prodotti, N inversa, R rango, V semplificazione, C campo di esistenza, Z sistemi
inline std::string judgeMore(char kind, const std::string& command, const Result& direct, const Result& r) {
    if (r.state != direct.state || r.text != direct.text || r.message != direct.message) return "il risultato cambia con i passaggi: " + direct.text + direct.message;
    if (r.details.size() < 2 || r.details[0].link != Link::Start) return "passaggi mancanti";
    if (const std::string bad = missingGlyph(r); !bad.empty()) return bad;
    for (const Detail& d : r.details) if (d.title.empty()) return "riga senza regola";
    const E call = parse(command), first = kind == 'M' && call->op != Op::Fn ? call : call->args[0], result = r.text.empty() ? nullptr : parseStored(r.text);
    std::vector<std::string> names;
    collectVars(call, names);
    if (result && !r.details.back().text.empty() && kind != 'R' && !same(parseStored(r.details.back().text), result) && r.details.back().text != r.text) return "l'ultima riga non e' il risultato";
    int judged = 0;
    for (double s : {0.7364, 2.4142, -1.3187, 3.7129, -0.4271}) {
        Vars v;
        double w = s;
        for (const auto& n : names) { v[n] = w; w = w * 0.71 + 0.533; }
        const Env env = envOf(v);
        for (const Detail& d : r.details) {
            if (d.text.empty()) continue;
            const E line = parseStored(d.text);
            const std::string where = d.title + ": " + d.text;
            if (kind == 'M' && isFn(call, "det")) { const double a = determinant(gridOf(first, v)), b = valueWithDet(line, v); if (!close(a, b, 1e-8)) return where + " vale " + std::to_string(b) + " e non " + std::to_string(a); ++judged; }
            else if (kind == 'M') { if (!sameGrid(matrixValue(first, v), matrixValue(line, v))) return where; ++judged; }
            else if (kind == 'N') {
                const Grid a = gridOf(first, v);
                const std::size_t n = a.size();
                if (line->op == Op::Rel) { if (!close(valueWithDet(line->args[0], v), valueWithDet(line->args[1], v), 1e-8)) return where; ++judged; continue; }
                if (isFn(line, "det") || !isGrid(line)) { if (!close(determinant(a), valueWithDet(line, v), 1e-8)) return where; ++judged; continue; }
                const Grid g = gridOf(line, v);
                if (g[0].size() == 2 * n) {                                    // [A|B]: A·M⁻¹ = B, cioe' B·M = A
                    Grid left(n), right(n);
                    for (std::size_t i = 0; i < n; ++i) { left[i].assign(g[i].begin(), g[i].begin() + static_cast<std::ptrdiff_t>(n)); right[i].assign(g[i].begin() + static_cast<std::ptrdiff_t>(n), g[i].end()); }
                    if (!sameGrid(times(right, a), left, 1e-7)) return where;
                    ++judged;
                } else if (d.title.find("aggiunta") != std::string::npos || d.title.find("Si scambia la diagonale") == 0 || &d == &r.details.back()) {
                    const double k = &d == &r.details.back() ? 1 : determinant(a);
                    Grid want(n, std::vector<double>(n));
                    for (std::size_t i = 0; i < n; ++i) want[i][i] = k;
                    if (!sameGrid(times(g, a), want, 1e-7)) return where;
                    ++judged;
                }
            } else if (kind == 'R') {
                if (line->op == Op::Rel && contains(line, Op::Fn, "det")) { if (!close(valueWithDet(line->args[0], v), valueWithDet(line->args[1], v), 1e-8)) return where; ++judged; continue; }
                if (d.link != Link::Equivalent || !isGrid(line)) { if (isGrid(line) && d.title.find("il rango") != std::string::npos) { if (rankOf(gridOf(line, v)) != std::atoi(d.title.substr(d.title.rfind(' ') + 1).c_str())) return where; ++judged; } continue; }
                Grid a = gridOf(first, v), b = gridOf(line, v), both = a;
                both.insert(both.end(), b.begin(), b.end());
                if (rankOf(a) != rankOf(b) || rankOf(both) != rankOf(a)) return where;
                ++judged;
            } else if (kind == 'V') {
                const double a = plain(first, v), b = plain(line, v);
                if (std::isnan(a)) continue;
                if (!std::isnan(b) && !close(a, b, 1e-8)) return where + " vale " + std::to_string(b) + " e non " + std::to_string(a);
                ++judged;
            }
        }
        if (kind == 'R' && result && !close(rankOf(gridOf(first, v)), plain(result, v), 1e-9)) return "rango";
        (void)env;
    }
    if (kind == 'C' || (kind == 'Z' && names.size() == 1)) {
        const std::string x = names.empty() ? "x" : names[0];
        std::vector<E> relations;
        for (const Detail& d : r.details) if (d.link == Link::Fact) relations.push_back(parseStored(d.text));
        for (int i = 0; i < 700; ++i) {
            Env env;
            const double p = i < 61 ? (i - 30) * 0.5 : -14.0173 + 0.0401 * i;
            env.set(x, p);
            bool all = true, sure = true;
            for (const Detail& d : r.details) {
                if (d.link != Link::Fact) continue;
                const auto a = holds(parseStored(d.text), env);
                if (!a) { sure = false; continue; }
                all = all && *a;
                if (!d.also.empty()) { const auto b = member(parseStored(d.also), env); if (b && *a != *b) return d.title + ": " + d.text + " <=> " + d.also + " in " + std::to_string(p); }
            }
            if (!sure) continue;
            const bool want = kind == 'C' ? evaluate(first, env).state != Value::State::Undefined : [&] { bool t = true; for (const E& q : call->args) t = t && holds(q, env).value_or(false); return t; }();
            if (all != want && std::abs(p - std::round(2 * p) / 2) > 1e-9) return "le condizioni non sono quelle della funzione in " + std::to_string(p);
            const auto got = result ? member(result, env) : std::optional<bool>(r.message.find("Ogni") == 0 || r.message.find("Vera") == 0);
            if (got && *got != all) return "il risultato non e' l'intersezione in " + std::to_string(p);
            ++judged;
        }
    }
    if (kind == 'Z' && names.size() > 1) {
        if (!result) return {};
        std::vector<E> branches;                                               // «a o b o c» si rilegge annidato
        const std::function<void(const E&)> flat = [&](const E& e) { if (e->op == Op::Or) for (const E& a : e->args) flat(a); else branches.push_back(e); };
        flat(result);
        for (const E& s : branches) {
            Env env;
            for (const E& q : s->op == Op::And ? s->args : std::vector<E>{s}) env.set(q->args[0]->text, evaluate(q->args[1], env).real());
            for (const Detail& d : r.details) {
                if (d.text.empty()) continue;
                const std::function<bool(const E&)> ok = [&](const E& q) -> bool {
                    if (q->op == Op::Or) return std::any_of(q->args.begin(), q->args.end(), ok);
                    if (q->op == Op::And) return std::all_of(q->args.begin(), q->args.end(), ok);
                    return close(evaluate(q->args[0], env).real(), evaluate(q->args[1], env).real(), 1e-6);
                };
                // t: le radici di t²−st+p sono i valori delle incognite
                const E line = parseStored(d.text);
                std::vector<std::string> own;
                collectVars(line, own);
                if (std::any_of(own.begin(), own.end(), [&](const std::string& n) { return !env.find(n); })) { for (const auto& n : names) { Env w = env; w.set(own[0], *env.find(n)); const Env keep = env; env = w; const bool good = ok(line); env = keep; if (!good) return d.title; } continue; }
                if (!ok(line)) return d.title + ": " + d.text;
                if (!d.also.empty() && !ok(parseStored(d.also))) return d.title + ": " + d.also;
                ++judged;
            }
        }
    }
    return judged ? "" : "nessuna riga controllata";
}
} // namespace casjudge
