// CAS (v1.34.0): CA-53, passaggi. Ogni esercizio deve avere i passaggi, l'ultima riga deve
// essere il risultato del CAS e ogni riga deve essere vera. Il controllo qui sotto e' scritto a
// parte e non usa ne' Giac ne' i controlli di cas_steps: derivate e limiti si calcolano con i
// numeri, gli integrali con una quadratura, le equazioni sostituendo.
// Con "-" legge comandi da stdin.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "font_renderer.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>

using namespace fx;
using namespace fx::cas;
using Link = Detail::Link;

namespace {
Result calc(const std::string& input) {
    static const Memory memory;
    static const Options options;
    EvalTask task(input, memory, options);
    step::Budget budget;
    while (!task.step(budget)) {}
    return task.result();
}
std::string show(const Result& r) {
    std::string s = r.text.empty() ? "<" + r.message + ">" : r.text;
    for (const auto& n : r.notes) s += " | " + n;
    for (const auto& d : r.details) s += "\n      " + std::string(d.link == Link::Start ? " " : d.link == Link::Fact ? "." : d.link == Link::Implies ? "=>" : "=") + " " + d.title + ": " + d.text + (d.also.empty() ? "" : " <=> " + d.also) + (d.note.empty() ? "" : " [" + d.note + "]");
    return s;
}

using Vars = std::map<std::string, double>;
constexpr double Nan = std::numeric_limits<double>::quiet_NaN(), Inf = std::numeric_limits<double>::infinity();
E replaced(const E& e, const std::function<E(const E&)>& f) {
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaced(c, f));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
double plain(const E& e, const Vars& v) {
    Env env;
    for (const auto& [k, x] : v) env.set(k, x);
    const Value r = evaluate(e, env);
    return r.ok() && std::abs(r.z.imag()) <= r.error ? r.real() : r.tiny ? 0 : Nan;
}
double infinite(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
E number(double v) { char b[48]; std::snprintf(b, sizeof b, "%.17g", v); return std::make_shared<Expr>(Op::Dec, b); }
// Il valore di un'espressione con diff e limit ancora scritti: calcolati qui, con i numeri.
double value(const E& e, const Vars& v) {
    bool lost = false;
    const E r = replaced(e, [&](const E& n) -> E {
        if (n->op != Op::Fn || (n->text != "diff" && n->text != "limit")) return nullptr;
        const std::string x = n->args[1]->text;
        const auto f = [&](double t) { Vars w = v; w[x] = t; return value(n->args[0], w); };
        double out = Nan;
        if (n->text == "diff") {
            const double p = v.at(x), h = 2e-3 * std::max(1.0, std::abs(p));
            const auto d = [&](double k) { return (f(p + k) - f(p - k)) / (2 * k); };
            const double a = d(h), b = d(h / 2), c = d(h / 4), ab = (4 * b - a) / 3, bc = (4 * c - b) / 3;
            out = (16 * bc - ab) / 15;
        } else {
            const double far = infinite(n->args[2]);
            const double p = far ? 0 : plain(n->args[2], v), side = n->args.size() > 3 ? plain(n->args[3], v) : 1;
            double best = Nan, gap = Inf, before = Nan;
            for (int k = 1; k <= 22; ++k) {
                const double h = std::pow(2.0, -k), y = f(far ? far / h * 4 : p + side * h);
                if (k > 7 && !std::isnan(y) && !std::isnan(before) && std::abs(y - before) < gap) { gap = std::abs(y - before); best = 2 * y - before; }
                before = y;
            }
            out = best;
            if (std::isnan(best) || std::abs(before) > 1e5) out = before;
        }
        if (std::isnan(out)) lost = true;
        return number(std::isnan(out) ? 0 : out);
    });
    return lost ? Nan : plain(r, v);
}
bool close(double a, double b, double t) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); }

// t = φ scritto nella nota («con t=3x+1, dt=3 dx») o nel titolo («Sostituzione: t=x^2»).
void changesOf(const Detail& d, std::vector<std::pair<std::string, E>>& out) {
    std::string s;
    if (d.note.find("con ") == 0 && d.note.find("=") == 5 && d.title.find("Per parti") != 0) s = d.note.substr(4);
    else if (d.title.find("Sostituzione: ") == 0 && d.title.find("=") == 15) s = d.title.substr(14);
    if (s.empty()) return;
    const std::string t = s.substr(0, 1);
    s = s.substr(2, s.find(", d") == std::string::npos ? std::string::npos : s.find(", d") - 2);
    for (std::size_t i; (i = s.find("\xE2\x88\x9A(")) != std::string::npos;) s.replace(i, 4, "sqrt(");
    for (const auto& c : out) if (c.first == t) return;
    try { out.emplace_back(t, parse(s)); } catch (const std::exception&) { std::fprintf(stderr, "  sostituzione non letta: [%s]\n", s.c_str()); }
}
E back(E e, const std::vector<std::pair<std::string, E>>& changes) { for (auto it = changes.rbegin(); it != changes.rend(); ++it) e = substitute(e, it->first, it->second); return e; }

// Ogni carattere dei titoli e delle note esiste nel font piccolo dello schermo.
std::string missingGlyph(const Result& r) {
    for (const Detail& d : r.details)
        for (const std::string& s : {d.title, d.note})
            for (std::size_t i = 0; i < s.size();) {
                const unsigned char c = static_cast<unsigned char>(s[i]);
                const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
                std::uint32_t u = n == 1 ? c : c & (0xFFu >> (n + 1));
                for (int k = 1; k < n; ++k) u = u << 6 | (static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0x3F);
                if (!font::hasGlyph(font::Face::Small, u)) return "carattere senza glifo in: " + s;
                i += static_cast<std::size_t>(n);
            }
    return {};
}
struct Case { char kind; const char* command; const char* method; };
#include "cas_steps_cases.inc"

// Righe di espressioni: ognuna vale quanto la prima (di ogni tratto che comincia con «Si parte da»).
std::string sameValues(const Result& r, const std::string& x, double tolerance) {
    E first;
    for (const Detail& d : r.details) {
        if (d.link != Link::Start && d.link != Link::Equal) continue;
        const E e = parseStored(d.text);
        if (d.link == Link::Start) { first = e; continue; }
        int seen = 0;
        std::vector<std::string> names;
        collectVars(first, names); collectVars(e, names);
        for (int k = 0; k < 14 && seen < 4; ++k) {
            Env s;
            samplePoint(names, k, s);
            Vars v;
            for (const auto& [n, y] : s.values) v[n] = y;
            v[x] = v.count(x) ? v[x] : 0.7;
            const E inf = parseStored(d.text);
            if (infinite(inf)) { const double a = value(first, v); if (std::isnan(a) || a * infinite(inf) < 50) return d.title + ": " + d.text; ++seen; break; }
            const double a = value(first, v), b = value(e, v);
            if (std::isnan(a) || std::isnan(b)) continue;
            if (!close(a, b, tolerance)) return d.title + ": " + d.text + " vale " + std::to_string(b) + ", non " + std::to_string(a);
            ++seen;
        }
        if (!seen && !contains(e, Op::Const, "inf")) return "riga non controllata: " + d.text;
    }
    return {};
}
// Righe di una primitiva: L(x1) − L(x0) = ∫ f, con gli ∫ ancora scritti calcolati per quadratura.
std::string samePrimitives(const Result& r, const E& f, const std::string& x, bool definite) {
    std::vector<std::pair<std::string, E>> changes;
    std::string bad;
    int checked = 0;
    E total;                                              // integrale definito: le righe con i numeri
    bool primitive = !definite;
    for (const Detail& d : r.details) {
        changesOf(d, changes);
        if (d.link == Link::Start && definite) { primitive = d.title == "Primitiva"; if (!primitive) continue; }
        if (!primitive || (d.link != Link::Start && d.link != Link::Equal)) continue;
        const E e = parseStored(d.text);
        for (const auto& [x0, x1] : {std::pair{0.31, 0.87}, std::pair{1.23, 1.71}}) {
            Env env;
            const Quadrature want = integrateNumeric(f, x, x0, x1, env);
            if (!want.converged) continue;
            const auto at = [&](double p, bool end) {
                bool lost = false;
                const E plain_ = replaced(e, [&](const E& n) -> E {
                    if (!isFn(n, "int")) return nullptr;
                    if (!end) return num(0);
                    const std::string t = n->args[1]->text;
                    double a = x0, b = x1;
                    if (t != x) {
                        E phi;
                        for (const auto& c : changes) if (c.first == t) phi = back(c.second, changes);
                        if (!phi) { lost = true; return num(0); }
                        a = plain(phi, {{x, x0}}); b = plain(phi, {{x, x1}});
                    }
                    const Quadrature q = integrateNumeric(n->args[0], t, a, b, Env{});
                    lost = lost || !q.converged;
                    return number(q.value);
                });
                return lost ? Nan : plain(back(plain_, changes), {{x, p}});
            };
            const double got = at(x1, true) - at(x0, false);
            if (std::isnan(got)) continue;
            ++checked;
            if (!close(got, want.value, 1e-6)) bad = d.title + ": " + d.text + " da' " + std::to_string(got) + ", non " + std::to_string(want.value);
            if (!bad.empty()) return bad;
        }
    }
    return checked ? "" : "nessuna riga controllata";
}
// Una relazione in x, con k intero qualsiasi.
std::optional<bool> truth(const E& line, const std::string& x, double p) {
    // un valore ≈ ha dieci cifre
    if (line->op == Op::Rel && line->text == "\xE2\x89\x88") return std::abs(p - plain(line->args[1], {})) <= 1e-9 * std::max(1.0, std::abs(p));
    std::vector<std::string> names;
    collectVars(line, names);
    names.erase(std::remove(names.begin(), names.end(), x), names.end());
    Env e;
    e.set(x, p);
    if (names.empty() || line->op == Op::Or) {
        if (line->op != Op::Or) return holds(line, e);
        bool lost = false;
        for (const E& a : line->args) { const auto t = truth(a, x, p); if (t && *t) return true; lost = lost || !t; }
        return lost ? std::nullopt : std::optional<bool>(false);
    }
    for (int k = -40; k <= 40; ++k) { e.set(names[0], k); if (holds(line, e).value_or(false)) return true; }
    return false;
}
std::string sameSolutions(const Result& r, const std::string& x, bool inequality) {
    std::vector<std::pair<std::string, E>> changes;
    std::vector<std::pair<const Detail*, E>> lines;
    for (const Detail& d : r.details) { changesOf(d, changes); if (d.link != Link::Fact && !d.text.empty()) lines.emplace_back(&d, back(parseStored(d.text), changes)); }
    if (r.state == Result::State::Value) lines.emplace_back(nullptr, parseStored(r.text));
    std::vector<double> points;
    for (int k = 0; k < 60; ++k) { Env e; samplePoint({x}, k, e); points.push_back(*e.find(x)); }
    for (const auto& l : lines) {
        const std::function<void(const E&)> walk = [&](const E& e) {
            if (e->op != Op::Rel) { for (const E& a : e->args) walk(a); return; }
            if (e->text == "\xE2\x89\x88") {                    // x≈-2.2143: la radice vera li' vicino
                const E& first = lines[0].second;
                if (const auto z = refineRoot(sub(first->args[0], first->args[1]), x, plain(e->args[1], {}), Env{})) points.push_back(*z);
                return;
            }
            for (const E& side : e->args) {
                std::vector<std::string> k;
                collectVars(side, k);
                if (std::find(k.begin(), k.end(), x) != k.end() || k.size() > 1) continue;
                for (int i = k.empty() ? 0 : -2; i <= (k.empty() ? 0 : 2); ++i) { const double v = plain(side, k.empty() ? Vars{} : Vars{{k[0], static_cast<double>(i)}}); if (!std::isnan(v)) { points.push_back(v); if (inequality) { points.push_back(v + 1e-3); points.push_back(v - 1e-3); } } }
            }
        };
        walk(l.second);
    }
    // le soluzioni finali valgono in ogni riga; fuori, una riga ⇔ prima di ogni ⇒ e' falsa come la prima
    bool wider = false;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const Detail* d = lines[i].first;
        wider = wider || (d && d->link == Link::Implies);
        const bool last = !d || d->title.find("Verifica") == 0;
        for (double p : points) {
            const auto a = truth(lines[0].second, x, p), b = truth(lines[i].second, x, p);
            if (!a || !b || *a == *b) continue;
            if (wider && !last && !*a) continue;             // una candidata estranea, gia' annunciata
            return (d ? d->title + ": " + d->text : r.text) + " in " + x + "=" + std::to_string(p);
        }
    }
    if (wider && std::none_of(r.details.begin(), r.details.end(), [](const Detail& d) { return d.link == Link::Implies && (d.note.find("estranee") != std::string::npos || d.note.find("campo di esistenza") != std::string::npos); })) return "un passaggio che puo' aggiungere soluzioni non lo dice";
    return {};
}
std::string judge(const Case& c, const std::string& command, const Result& direct, const Result& r) {
    if (r.state == Result::State::Error) return r.message;
    if (r.details.empty()) return "nessun passaggio";
    if (r.text != direct.text || r.message != direct.message || r.approx != direct.approx || r.primitive != direct.primitive) return "risultato diverso da quello senza passaggi: " + direct.text + direct.message;
    if (r.state == Result::State::Value && r.details.back().text != r.text) return "l'ultima riga non e' il risultato";
    if (r.details[0].link != Link::Start) return "la prima riga non e' la partenza";
    if (*c.method && std::none_of(r.details.begin(), r.details.end(), [&](const Detail& d) { return d.title.find(c.method) == 0; })) return std::string("manca il metodo «") + c.method + "\xC2\xBB";
    for (const Detail& d : r.details) {                       // i calcoli a parte
        if (d.link != Link::Fact || d.text.empty() || !d.also.empty()) continue;
        const E e = parseStored(d.text);
        std::vector<std::string> names;
        collectVars(e, names);
        if (names.empty() && !holds(e, Env{}).value_or(std::abs(plain(sub(e->args[0], e->args[1]), {})) < 1e-9)) return "falso: " + d.text;
    }
    if (const std::string g = missingGlyph(r); !g.empty()) return g;
    const E call = parse(command);
    const std::string x = c.kind == 'S' ? "x" : contains(call, Op::Var, "x") ? (call->op == Op::Fn && call->args.size() > 1 && call->args[1]->op == Op::Var ? call->args[1]->text : "x") : "x";
    switch (c.kind) {
    case 'F': return sameValues(r, x, 1e-8);
    case 'D': return sameValues(r, x, 2e-5);
    case 'L': return sameValues(r, x, 2e-2);
    case 'I': return samePrimitives(r, call->args[0], x, call->args.size() > 2);
    case 'E': case 'Q': {
        std::vector<std::string> names;
        collectVars(call, names);
        if (names.size() > 1) return {};                      // con parametri: solo forma (il nucleo le prova con valori generici)
        return sameSolutions(r, x, c.kind == 'Q');
    }
    case 'S': {
        if (r.state != Result::State::Value) return {};
        const E s = parseStored(r.text);
        for (double free_ : {0.7, -2.3}) {
            Env env;
            for (const char* v : {"x", "y", "z"}) env.set(v, free_);
            const std::function<void(const E&)> assign = [&](const E& q) { if (q->op == Op::And) { for (const E& a : q->args) assign(a); return; } env.set(q->args[0]->text, evaluate(q->args[1], env).real()); };
            for (int pass = 0; pass < 2; ++pass) assign(s);
            for (const Detail& d : r.details) if (d.link != Link::Fact && !d.text.empty() && !holds(parseStored(d.text), env).value_or(false)) return d.title + ": " + d.text;
        }
        return {};
    }
    default: return "tipo sconosciuto";
    }
}
void check(const Case& c, std::map<char, std::pair<int, int>>& tally) {
    const bool relation = c.kind == 'E' || c.kind == 'Q';
    std::string command = c.command;
    if (relation && command.find("solve(") != 0) command = command.size() > 2 && command.compare(command.size() - 2, 2, ",x") == 0 ? "solve(" + command + ")" : "solve(" + command + ",x)";
    const Result direct = calc(command), r = calc("steps(" + std::string(c.command) + ")");
    const std::string bad = judge(c, command, direct, r);
    ++tally[c.kind].first;
    tally[c.kind].second += bad.empty();
    testutil::report(bad.empty(), c.command, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        for (std::string s; std::getline(std::cin, s);) std::cout << s << "  => " << show(calc(s)) << "\n" << std::flush;
        return 0;
    }
    std::map<char, std::pair<int, int>> tally;
    for (const Case& c : kSteps) check(c, tally);
    Engine::close();
    Engine::open();
    // Se una strada non si trova: solo il risultato, e lo si dice
    for (const char* t : {"steps(int(1/sqrt(x^2+4)))", "steps(solve(x*e^x=2))", "steps(diff(floor(x)))"}) {
        const Result r = calc(t);
        CHECK(r.details.empty() && (r.state == Result::State::Refused || (!r.notes.empty() && r.notes.back().find("passaggi non trovati") == 0)));
    }
    // Un comando senza passaggi, un errore di sintassi
    CHECK(calc("steps(taylor(e^x,x,0,3))").state == Result::State::Error);
    CHECK(calc("steps(x^2+)").state == Result::State::Error);
    // La sessione dopo i passaggi e' come prima
    CHECK(calc("factor(x^2-1)").text == "(x-1)*(x+1)" && calc("factor(x^2-1)").details.empty());
    Engine::close();
    int all = 0;
    for (const auto& [k, t] : tally) { std::printf("  %c: %d su %d\n", k, t.second, t.first); all += t.second; }
    CHECK(all >= 200 && tally['F'].second >= 50);          // richiesta: 200 esercizi con passaggi, 50 scomposizioni
    return testutil::finish("cas_steps_test");
}
