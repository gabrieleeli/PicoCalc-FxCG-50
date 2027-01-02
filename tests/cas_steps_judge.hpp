#pragma once
// CAS (v1.34.0): giudice dei passaggi, scritto a parte da cas_steps: derivate e limiti con i
// numeri, integrali con una quadratura, equazioni sostituendo. Lo usano cas_steps_test e fuzz_cas.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_verify.hpp"
#include "font_renderer.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <utility>

namespace casjudge {
using namespace fx;
using namespace fx::cas;
using Link = Detail::Link;
inline Result calc(const std::string& input) {
    static const Memory memory;
    static const Options options;
    EvalTask task(input, memory, options);
    step::Budget budget;
    while (!task.step(budget)) {}
    return task.result();
}
inline std::string show(const Result& r) {
    std::string s = r.text.empty() ? "<" + r.message + ">" : r.text;
    for (const auto& n : r.notes) s += " | " + n;
    for (const auto& d : r.details) s += "\n      " + std::string(d.link == Link::Start ? " " : d.link == Link::Fact ? "." : d.link == Link::Implies ? "=>" : "=") + " " + d.title + ": " + d.text + (d.also.empty() ? "" : " <=> " + d.also) + (d.note.empty() ? "" : " [" + d.note + "]");
    return s;
}

using Vars = std::map<std::string, double>;
constexpr double Nan = std::numeric_limits<double>::quiet_NaN(), Inf = std::numeric_limits<double>::infinity();
inline E replaced(const E& e, const std::function<E(const E&)>& f) {
    if (const E r = f(e)) return r;
    if (e->args.empty()) return e;
    std::vector<E> a;
    for (const E& c : e->args) a.push_back(replaced(c, f));
    return std::make_shared<Expr>(e->op, e->text, std::move(a));
}
inline double plain(const E& e, const Vars& v) {
    Env env;
    for (const auto& [k, x] : v) env.set(k, x);
    const Value r = evaluate(e, env);
    return r.ok() && std::abs(r.z.imag()) <= r.error ? r.real() : r.tiny ? 0 : Nan;
}
inline double infinite(const E& e) { return isConst(e, "inf") ? 1 : isMinusInf(e) ? -1 : 0; }
inline E number(double v) { char b[48]; std::snprintf(b, sizeof b, "%.17g", v); return std::make_shared<Expr>(Op::Dec, b); }
inline bool diverges = false;                         // lo mette value(): un limite che cresce senza fermarsi
inline double drift = 0;                              // lo mette value(): ±1 se i passi non calano e vanno tutti da una parte (ln(x) in 0)
// Il valore di un'espressione con diff e limit ancora scritti: calcolati qui, con i numeri.
inline double value(const E& e, const Vars& v) {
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
            double best = Nan, gap = Inf, before = Nan, last = Nan, growth = 0, move = Nan, earlier = Nan;       // last: prima che e^x esca dai double
            for (int k = 1; k <= 22; ++k) {
                const double h = std::pow(2.0, -k), y = f(far ? far / h * 4 : p + side * h);
                if (k > 7 && !std::isnan(y) && !std::isnan(before) && std::abs(y - before) < gap) { gap = std::abs(y - before); best = 2 * y - before; }
                earlier = move; move = std::abs(y - before);
                if (k > 12) drift = move > 0 && move >= 0.97 * earlier && (k == 13 || drift * (y - before) > 0) ? (y > before ? 1 : -1) : 0;
                before = y;
                if (std::isfinite(y)) { growth = std::abs(y / last); last = y; }
            }
            out = best;
            if (std::isnan(best) || std::abs(before) > 1e5) out = before;
            if (std::isnan(before) && std::abs(last) > 1e5) out = last;
            diverges = diverges || (std::abs(last) > 1e5 && growth > 1.5);                    // cresce ancora: limite infinito
            if (std::abs(last) > 1e2 && growth > 1.2) out = last;                              // va all'infinito, piano: ln(x)/√x in 0
            else if (std::abs(out) <= 1e5 && gap > 1e-3 * std::max(1.0, std::abs(out))) out = Nan;      // come 1/ln(x): cosi' lento che i numeri non decidono
            // ln(3x-1)/ln(2x+5): i passi calano come 1/k², e a quello che manca contribuiscono tutti (trovato da fuzz_cas, v1.36.0)
            else if (far && move > 0.8 * earlier && 22 * move > 1e-3 * std::max(1.0, std::abs(out))) out = Nan;
        }
        if (std::isnan(out)) lost = true;
        return number(std::isnan(out) ? 0 : out);
    });
    return lost ? Nan : plain(r, v);
}
inline bool close(double a, double b, double t) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); }

// t = φ scritto nella nota («con t=3x+1, dt=3 dx») o nel titolo («Sostituzione: t=x^2»).
inline void changesOf(const Detail& d, std::vector<std::pair<std::string, E>>& out) {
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
inline E back(E e, const std::vector<std::pair<std::string, E>>& changes) { for (auto it = changes.rbegin(); it != changes.rend(); ++it) e = substitute(e, it->first, it->second); return e; }

// Ogni carattere dei titoli e delle note esiste nel font piccolo dello schermo.
inline std::string missingGlyph(const Result& r) {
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

// Righe di espressioni: ognuna vale quanto la prima (di ogni tratto che comincia con «Si parte da»).
inline std::string sameValues(const Result& r, const std::string& x, double tolerance) {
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
            if (infinite(inf)) {
                drift = 0;
                const double a = value(first, v);
                // ln(3x)/√(4x+5) in 0 arriva solo a -7 (trovato da fuzz_cas, v1.36.0): contano i passi, uguali e nello stesso verso
                if ((std::isnan(a) || a * infinite(inf) < 50) && drift * infinite(inf) <= 0) return d.title + ": " + d.text;
                ++seen; break;
            }
            diverges = false;
            const double a = value(first, v);
            const bool far = std::exchange(diverges, false);
            const double b = value(e, v);
            if (std::isnan(a) || std::isnan(b)) continue;
            if (a * b > 0 && std::min(std::abs(a), std::abs(b)) > 1e5 && far && diverges) { ++seen; continue; }       // due limiti infiniti dello stesso segno
            if (!close(a, b, tolerance)) return d.title + ": " + d.text + " vale " + std::to_string(b) + ", non " + std::to_string(a);
            ++seen;
        }
        if (!seen && !contains(e, Op::Const, "inf")) return "riga non controllata: " + d.text;
    }
    return {};
}
// Righe di una primitiva: L(x1) − L(x0) = ∫ f, con gli ∫ ancora scritti calcolati per quadratura.
inline std::string samePrimitives(const Result& r, const E& f, const std::string& x, bool definite) {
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
inline std::optional<bool> truth(const E& line, const std::string& x, double p) {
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
inline std::string sameSolutions(const Result& r, const std::string& x, bool inequality) {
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
inline std::string judge(const Case& c, const std::string& command, const Result& direct, const Result& r) {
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
} // namespace casjudge
