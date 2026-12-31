// CAS (v1.33.0): gli esercizi di tools/cas_reference.py (SymPy, mpmath e ricerche numeriche in
// Python). Le risposte si confrontano per valore, mai come testo.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#include <sstream>

using namespace fx;
using namespace fx::cas;

namespace {
struct Exercise { char kind; const char* command; const char* expected; };
const Exercise kExercises[] = {
#include "cas_reference_cases.inc"
};
Result calc(const std::string& input) {
    static const Memory memory;
    static const Options options;
    EvalTask task(input, memory, options);
    step::Budget budget;
    while (!task.step(budget)) {}
    return task.result();
}
std::vector<std::string> split(const std::string& s, char c) {
    std::vector<std::string> v;
    std::stringstream in(s);
    for (std::string t; std::getline(in, t, c);) v.push_back(t);
    return v;
}
bool close(double a, double b, double t = 1e-8) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); }
double at(const E& e, const std::string& x, double v) {
    Env env;
    env.set(x, v);
    const Value r = evaluate(e, env);
    return r.ok() ? r.real() : std::nan("");
}
// Le soluzioni di un risultato «x=a or x=b+kπ» tra lo e hi.
std::vector<double> solutionsOf(const E& e, double lo, double hi) {
    std::vector<double> out;
    const std::function<void(const E&)> walk = [&](const E& r) {
        if (r->op == Op::Or) { for (const E& a : r->args) walk(a); return; }
        std::vector<std::string> k;
        collectVars(r->args[1], k);
        for (int i = k.empty() ? 0 : -60; i <= (k.empty() ? 0 : 60); ++i) {
            const double v = at(r->args[1], k.empty() ? "k" : k[0], i);
            if (v < lo || v > hi) continue;
            if (std::none_of(out.begin(), out.end(), [&](double o) { return close(o, v, 1e-7); })) out.push_back(v);
        }
    };
    walk(e);
    std::sort(out.begin(), out.end());
    return out;
}

std::string judge(const Exercise& x, const Result& r) {
    const std::string expected = x.expected;
    if (r.state == Result::State::Error) return r.message;
    if (x.kind == 'S') {
        const auto parts = split(expected, ';');
        const auto range = split(parts[0], ',');
        std::vector<double> want;
        if (parts.size() > 1) for (const auto& s : split(parts[1], ',')) want.push_back(std::atof(s.c_str()));
        std::vector<double> got;
        if (r.state == Result::State::Value) got = solutionsOf(parse(r.text), std::atof(range[0].c_str()), std::atof(range[1].c_str()));
        else if (r.message != "Nessuna soluzione reale") return r.message;
        if (got.size() != want.size()) return "numero di soluzioni " + std::to_string(got.size()) + " invece di " + std::to_string(want.size());
        for (std::size_t i = 0; i < got.size(); ++i) if (!close(got[i], want[i], 1e-7)) return "soluzione " + std::to_string(got[i]);
        return {};
    }
    if (x.kind == 'R') {
        const bool all = r.message.find("Vera per ogni") == 0 || r.message.find("Ogni x") == 0, none = r.message.find("Nessun") == 0;
        if (r.state != Result::State::Value && !all && !none) return r.message;
        const E e = r.state == Result::State::Value ? parse(r.text) : nullptr;
        for (const auto& p : split(expected, ',')) {
            const std::size_t c = p.find(':');
            Env env;
            env.set("x", std::atof(p.substr(0, c).c_str()));
            const bool inside = e ? holds(e, env).value_or(false) : all;
            if (inside != (p[c + 1] == '1')) return "sbagliato in x=" + p.substr(0, c);
        }
        return {};
    }
    if (x.kind == 'V') {
        const bool all = r.message.find("Vera per ogni") == 0, none = r.message.find("Nessuna soluzione") == 0;
        if (r.state != Result::State::Value && !all && !none) return r.message;
        const E e = r.state == Result::State::Value ? parseStored(r.text) : nullptr;
        for (const auto& p : split(expected, '|')) {
            const std::size_t c = p.find(':');
            Env env;
            for (const auto& a : split(p.substr(0, c), ',')) env.set(a.substr(0, a.find('=')), std::atof(a.substr(a.find('=') + 1).c_str()));
            if ((e ? holds(e, env).value_or(false) : all) != (p[c + 1] == '1')) return "sbagliato in " + p.substr(0, c);
        }
        return {};
    }
    if (x.kind == 'A') {                               // v1.36.0: un parametro; valgono anche le condizioni scritte nelle note
        const bool none = r.message.find("Nessuna soluzione") == 0;
        if (r.state != Result::State::Value && !none) return r.message;
        const E e = r.state == Result::State::Value ? parseStored(r.text) : nullptr;
        struct Rule { E root, when; };                 // root nullo: vale per tutte
        std::vector<Rule> rules;
        const auto condition = [](std::string s) {
            for (const auto& [from, to] : {std::pair<std::string, std::string>{" oppure ", " or "}, {" e ", " and "}, {" o ", " or "}}) for (std::size_t p = 0; (p = s.find(from, p)) != std::string::npos; p += to.size()) s.replace(p, from.size(), to);
            return parse(s);
        };
        for (const std::string& n : r.notes) {
            const std::size_t only = n.find(" solo con ");
            if (only != std::string::npos) rules.push_back({parse(n.substr(2, only - 2)), condition(n.substr(only + 10))});
            else if (n.find("con ") == 0) rules.push_back({nullptr, condition(n.substr(4))});
            else if (n.find("reali per ") == 0) rules.push_back({nullptr, condition(n.substr(10))});
            else return "nota non capita: " + n;
        }
        const auto halves = split(expected, ';');
        const double lo = std::atof(halves[0].c_str()), hi = std::atof(halves[0].substr(halves[0].find(',') + 1).c_str());
        for (const auto& p : split(halves[1], '|')) {
            const std::size_t c = p.find(':');
            Env env;
            env.set(p.substr(0, 1), std::atof(p.substr(2, c - 2).c_str()));
            std::vector<double> want, got;
            for (const auto& s : split(p.substr(c + 1), ',')) want.push_back(std::atof(s.c_str()));
            const std::function<void(const E&)> walk = [&](const E& q) {
                if (q->op == Op::Or) { for (const E& s : q->args) walk(s); return; }
                const Value v = evaluate(q->args[1], env);
                if (!v.ok() || v.real() < lo || v.real() > hi) return;
                for (const Rule& k : rules) if ((!k.root || same(tidy(k.root), tidy(q->args[1]))) && !holds(k.when, env).value_or(false)) return;
                if (std::none_of(got.begin(), got.end(), [&](double o) { return close(o, v.real(), 1e-7); })) got.push_back(v.real());
            };
            if (e) walk(e);
            std::sort(got.begin(), got.end());
            if (got.size() != want.size()) return p.substr(0, c) + ": " + std::to_string(got.size()) + " soluzioni invece di " + std::to_string(want.size());
            for (std::size_t i = 0; i < got.size(); ++i) if (!close(got[i], want[i], 1e-7)) return p.substr(0, c) + ": soluzione " + std::to_string(got[i]);
        }
        return {};
    }
    if (x.kind == 'T') {
        const auto halves = split(expected, '#');
        const double lo = std::atof(halves[0].c_str()), hi = std::atof(halves[0].substr(halves[0].find(',') + 1).c_str());
        for (const auto& part : split(halves[1], '|')) {
            const auto fields = split(part, ';');
            Env env;
            if (!fields.empty() && !fields[0].empty()) env.set(fields[0].substr(0, 1), std::atof(fields[0].substr(2).c_str()));
            struct Mark { char kind; double x, y; bool seen; };
            std::vector<Mark> want;
            for (std::size_t i = 1; i < fields.size(); ++i) want.push_back({fields[i][0], std::atof(fields[i].c_str() + 1), std::atof(fields[i].substr(fields[i].find(',') + 1).c_str()), false});
            for (const Detail& d : r.details) {
                std::string title = d.title;
                const std::size_t colon = title.find(": ");
                if (colon != std::string::npos && title.compare(0, 5, "Segno") != 0) { if (!holds(parse(title.substr(0, colon)), env).value_or(false)) continue; title = title.substr(colon + 2); }
                const char kind = title.find("Massimo") == 0 ? 'M' : title.find("Minimo") == 0 ? 'm' : title.find("Flesso") == 0 ? 'F' : 0;
                if (!kind || d.note.find("in ogni punto") == 0 || title.find("non esiste") != std::string::npos || title.find("estremo") != std::string::npos) continue;
                const E e = parseStored(d.text);
                const bool family = contains(e, Op::Var, "k");
                for (int k = family ? -6 : 0; k <= (family ? 6 : 0); ++k) {
                    Env at = env;
                    at.set("k", k);
                    const double u = evaluate(e->args[0]->args[1], at).real(), w = evaluate(e->args[1]->args[1], at).real();
                    if (u < lo + 0.06 || u > hi - 0.06) continue;
                    bool found = false;
                    for (Mark& m : want) if (m.kind == kind && close(m.x, u, 1e-6) && close(m.y, w, 1e-6)) found = m.seen = true;
                    if (!found) return part.substr(0, part.find(';')) + " " + kind + " in piu' in x=" + std::to_string(u);
                }
            }
            for (const Mark& m : want) if (!m.seen && m.x > lo + 0.06 && m.x < hi - 0.06) return part.substr(0, part.find(';')) + " " + m.kind + " mancante in x=" + std::to_string(m.x);
        }
        return {};
    }
    if (x.kind == 'C') {
        const char* const want[] = {"La serie diverge", "La serie converge, ma non assolutamente", "La serie converge assolutamente"};
        return r.message == want[expected[0] - '0'] ? "" : r.message;
    }
    if (r.state != Result::State::Value && !(x.kind == 'Y' && expected.empty())) return r.message;
    if (x.kind == 'Y' && r.state != Result::State::Value) return {};
    const E got = parseStored(r.text);
    const auto assign = [](const std::string& s) { Env env; for (const auto& a : split(s, ',')) env.set(a.substr(0, a.find('=')), std::atof(a.substr(a.find('=') + 1).c_str())); return env; };
    if (x.kind == 'M') {                               // componenti, riga per riga
        std::vector<E> parts;
        const std::function<void(const E&)> walk = [&](const E& e) { if (e->op == Op::List) for (const E& a : e->args) walk(a); else parts.push_back(e); };
        walk(got);
        for (const auto& p : split(expected, '|')) {
            const std::size_t c = p.find(':');
            const Env env = assign(p.substr(0, c));
            const auto want = split(p.substr(c + 1), ',');
            if (want.size() != parts.size()) return "componenti: " + std::to_string(parts.size());
            for (std::size_t i = 0; i < want.size(); ++i) { const Value v = evaluate(parts[i], env); if (!v.ok() || !close(v.real(), std::atof(want[i].c_str()), 1e-9)) return "componente " + std::to_string(i) + " in " + p.substr(0, c); }
        }
        return {};
    }
    if (x.kind == 'Q') {                               // ogni punto della soluzione numerica sta sulla nostra
        for (const auto& p : split(expected, '|')) {
            const Env env = assign(p);
            const Value l = evaluate(got->args[0], env), q = evaluate(got->args[1], env);
            if (!l.ok() || !q.ok() || !close(l.real(), q.real(), 1e-8)) return "non passa per " + p;
        }
        return {};
    }
    if (x.kind == 'Y') {                               // le soluzioni, tutte e solo quelle
        std::vector<Env> points;
        const std::function<void(const E&, Env&)> put = [&](const E& e, Env& env) { if (e->op == Op::And) { for (const E& a : e->args) put(a, env); return; } env.set(e->args[0]->text, evaluate(e->args[1], Env{}).real()); };
        const E list = got->op == Op::List ? got : nullptr;      // autovalori: un elenco di valori
        if (list) { const std::function<void(const E&)> each = [&](const E& e) { if (e->op == Op::List) for (const E& a : e->args) each(a); else { Env env; env.set("x", evaluate(e, Env{}).real()); points.push_back(env); } }; each(list); }
        else { const std::function<void(const E&)> each = [&](const E& e) { if (e->op == Op::Or) { for (const E& a : e->args) each(a); return; } Env env; put(e, env); points.push_back(env); }; each(got); }
        std::vector<bool> used(points.size(), false);
        for (const auto& p : split(expected, '|')) {
            const Env want = assign(p);
            bool found = false;
            for (std::size_t i = 0; i < points.size(); ++i) { bool all = true; for (const auto& [name, v] : want.values) { const double* u = points[i].find(name); if (!u) u = points[i].values.size() == 1 ? &points[i].values[0].second : nullptr; all = all && u && close(*u, v, 1e-7); } if (all) found = used[i] = true; }
            if (!found) return "manca " + p;
        }
        return std::find(used.begin(), used.end(), false) == used.end() ? "" : "una soluzione in piu'";
    }
    if (x.kind == 'N') return close(evaluate(got, Env{}).real(), std::atof(x.expected)) ? "" : "valore " + std::to_string(evaluate(got, Env{}).real());
    if (x.kind == 'P') {
        const double d = at(got, "x", 1.4) - at(got, "x", 0.3);
        return r.primitive && close(d, std::atof(x.expected)) ? "" : "F(1.4)-F(0.3) = " + std::to_string(d);
    }
    const E want = parse(expected);
    if (x.kind == 'I') {                               // somme: n intero
        for (int n = 1; n < 12; ++n) if (!close(at(got, "n", n), at(want, "n", n))) return "n=" + std::to_string(n);
        return {};
    }
    if (x.kind == 'G') {                               // MCD a meno di una costante
        const double q = at(got, "x", 0.37) / at(want, "x", 0.37);
        for (double v : {1.9, -2.7, 11.3}) if (!close(at(got, "x", v), q * at(want, "x", v))) return "non proporzionali";
        return {};
    }
    const Check c = equalValues(want, got, Env{});
    return c.ok ? "" : "diverso in " + c.where;
}
} // namespace

int main() {
    Engine::open();
    std::map<char, std::pair<int, int>> tally;
    for (const Exercise& x : kExercises) {
        const Result r = calc(x.command);
        const std::string bad = judge(x, r);
        ++tally[x.kind].first;
        if (bad.empty()) ++tally[x.kind].second;
        testutil::report(bad.empty(), x.command, "", 0, "=> " + (r.text.empty() ? "<" + r.message + ">" : r.text) + "  " + bad + "  atteso " + std::string(x.expected).substr(0, 120));
    }
    Engine::close();
    for (const auto& [k, t] : tally) std::printf("  %c: %d su %d\n", k, t.second, t.first);
    return testutil::finish("cas_reference_test");
}
