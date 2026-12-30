// v1.33.0 (solo Pico Plus 2 W): CAS. Primo byte: 0-1 testo qualsiasi, 2-6 espressioni e comandi
// costruiti dai byte (quasi sempre leggibili), 7 sezione 0x0118, 8-9 tasti dentro la modalita'
// con il firmware vero. Il secondo byte dice quante domande di Giac lasciar passare prima di
// AC (0: nessun AC) e le opzioni.
// v1.34.0, primo byte da 200 in su: 200-229 esercizi di scuola con i passaggi (ogni riga passa il
// giudice di cas_steps_test), 230-239 studi di funzione (controllo di cas_study_test), 240-249
// matrici, sistemi e numeri complessi, 250-255 i collegamenti (importFunction, Mat A-Z).
// v1.35.0, primo byte da 160 a 199: comandi universitari (`university`), ciascuno con un giudice
// scritto qui: derivate numeriche, quadrature, somme parziali, Runge-Kutta, sostituzioni.
// Invarianti: niente crash; un risultato si rilegge uguale; un comando che conserva il valore
// lo conserva in punti a caso; una soluzione soddisfa la sua equazione; derivate e primitive
// coincidono con la derivata numerica; dopo un arresto il motore da' ancora 2+2=4; la sessione si rilegge.
#include "app_rig.hpp"
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_steps_judge.hpp"
#include "cas_study_audit.hpp"
#include "cas_verify.hpp"
#include "expression.hpp"
#include "math_renderer.hpp"
#include "memory.hpp"
#include "storage.hpp"
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
using namespace fx;
namespace {
using RS = cas::Result::State;
[[noreturn]] void fail(const char* what, const std::string& a = {}, const std::string& b = {}, const std::string& c = {}) {
    std::fprintf(stderr, "%s\n  ingresso: %s\n  risultato: %s\n  %s\n", what, a.c_str(), b.c_str(), c.c_str());
    std::abort();
}
struct Bytes {
    const std::uint8_t* p; std::size_t n, i{0};
    std::uint8_t u8() { return i < n ? p[i++] : 0; }
    bool end() const { return i >= n; }
};
std::string expression(Bytes& b, int depth) {
    static const char* const leaf[] = {"x", "x", "x", "y", "a", "1", "2", "3", "5", "7", "10", "pi", "e", "0", "x^2", "x^3", "(x+1)", "(x-2)", "1/2", "0.5", "12", "-1"};
    const std::uint8_t k = b.u8();
    if (depth <= 0 || b.end() || k < 90) return leaf[k % (sizeof leaf / sizeof leaf[0])];
    const auto s = [&] { return expression(b, depth - 1); };
    switch (k % 16) {
    case 0: case 1: return "(" + s() + ")+(" + s() + ")";
    case 2: return "(" + s() + ")-(" + s() + ")";
    case 3: case 4: return "(" + s() + ")*(" + s() + ")";
    case 5: case 6: return "(" + s() + ")/(" + s() + ")";
    case 7: { const std::uint8_t e = b.u8(); return "(" + s() + ")^" + std::to_string(e % 6); }
    case 8: return "sqrt(" + s() + ")";
    case 9: return "sin(" + s() + ")";
    case 10: return "cos(" + s() + ")";
    case 11: return "ln(" + s() + ")";
    case 12: return "e^(" + s() + ")";
    case 13: return "abs(" + s() + ")";
    case 14: return "tan(" + s() + ")";
    default: return "atan(" + s() + ")";
    }
}
struct Outcome { cas::Result result; bool stopped{false}; };
Outcome calculate(const std::string& text, const cas::Memory& memory, const cas::Options& options, std::size_t stopAfter, const std::string& variable = {}) {
    cas::EvalTask task(text, memory, options, {}, variable);
    Outcome out;
    const std::size_t limit = stopAfter ? stopAfter : 60000;                  // un calcolo troppo lungo si ferma come con AC
    step::Budget budget(limit, 0, nullptr);
    if (!task.step(budget)) { task.cancelled(); out.stopped = true; }
    out.result = task.result();
    if (out.stopped && out.result.state != RS::Broken) fail("DOPO AC NON E' Break", text, out.result.text);
    return out;
}
cas::Options optionsOf(std::uint8_t o) {
    cas::Options r;
    r.angle = o % 8 == 1 ? cas::AngleUnit::Degree : o % 8 == 2 ? cas::AngleUnit::Gradian : cas::AngleUnit::Radian;
    r.complexNumbers = (o & 8) != 0;
    return r;
}
void readable(const std::string& input, const cas::Result& r) {
    if (r.state != RS::Value) {
        if (r.state != RS::Ask && r.state != RS::Broken && r.message.empty()) fail("SENZA MESSAGGIO", input);
        return;
    }
    try {
        const cas::E e = cas::parseStored(r.text);
        const std::string again = cas::text(e);
        if (cas::text(cas::parseStored(again)) != again) fail("NON SI RILEGGE UGUALE", input, r.text, again);
        (void)cas::human(e);
        const ast::NodePtr t = cas::tree(cas::parseShown(r.text));
        (void)math::measure(*t);
    } catch (const MathError& x) { fail("RISULTATO ILLEGGIBILE", input, r.text, x.what()); }
    for (const char* bad : {"undef", "rootof", "\"", "GIAC", "giac"}) if (r.text.find(bad) != std::string::npos) fail("PAROLA DI GIAC", input, r.text, bad);
}
// Solo reali: con i numeri complessi le radici cambiano ramo.
void sameValue(const std::string& f, const cas::Result& r, const cas::Options& o) {
    cas::Env env; env.angle = o.angle;
    const cas::E a = cas::parse(f), b = cas::parseStored(r.text);
    std::vector<std::string> names;
    cas::collectVars(a, names);
    for (int k = 0; k < 24; ++k) {
        cas::samplePoint(names, k, env);
        const cas::Value x = cas::evaluate(a, env), y = cas::evaluate(b, env);
        if (x.ok() && y.ok() && cas::compare(x, y) == cas::Match::Different) fail("VALORE DIVERSO", f, r.text, std::to_string(x.real()) + " " + std::to_string(y.real()));
    }
}
void solutions(const cas::E& e, const cas::E& f, const std::string& x, cas::Env env, const std::string& input) {
    if (e->op == cas::Op::Or) { for (const auto& a : e->args) solutions(a, f, x, env, input); return; }
    if (e->op != cas::Op::Rel || e->text != "=" || e->args[0]->text != x) return;
    std::vector<std::string> names;
    cas::collectVars(f, names); cas::collectVars(e->args[1], names);
    for (int k = 0; k < 6; ++k) {
        cas::samplePoint(names, k, env);
        for (const auto& n : names) if (n[0] == 'k') env.set(n, k - 2);
        const cas::Value v = cas::evaluate(e->args[1], env);
        if (!v.ok()) continue;
        env.set(x, v.real());
        const cas::Value y = cas::evaluate(f, env);
        const cas::Value slope = cas::slope(f, x, v.real(), env);
        // l'errore della soluzione arrotondata si ingrandisce con la pendenza
        const double room = 1e-6 + 64 * y.error + (slope.ok() ? std::abs(slope.real()) : 1e6) * (std::abs(v.real()) + 1) * 1e-9;
        if (y.ok() && std::abs(y.real()) > room) fail("SOLUZIONE FALSA", input, cas::text(e), std::to_string(v.real()) + " -> " + std::to_string(y.real()));
    }
}
void alive(const std::string& after) {
    const Outcome o = calculate("factor(12)", {}, {}, 0);
    if (o.result.state != RS::Value || o.result.text != "2^2*3") fail("MOTORE ROTTO DOPO", after, o.result.text, o.result.message);
}
void calculations(Bytes& b, bool raw) {
    const std::uint8_t stop = b.u8();
    const cas::Options options = optionsOf(b.u8());
    const std::size_t stopAfter = stop & 1 ? static_cast<std::size_t>(stop) * 7 : 0;
    std::string text, f;
    enum { None, Value, Slope, Primitive, Zero } check = None;
    if (raw) {
        text.assign(reinterpret_cast<const char*>(b.p + b.i), std::min<std::size_t>(b.n - b.i, 200));
        if (text.find('\0') != std::string::npos) return;
    } else {
        const std::uint8_t c = b.u8() % 24;
        f = expression(b, 3);
        if (c < 12) {
            static const char* const keep[] = {"", "simplify", "factor", "expand", "apart", "together", "collect", "trigexp", "trigred", "lnexp", "lncol", "simplify"};
            text = c ? std::string(keep[c]) + "(" + f + (c == 4 || c == 6 ? ",x)" : ")") : f;
            check = Value;
        } else if (c < 14) { text = "diff(" + f + ",x)"; check = Slope; }
        else if (c < 16) { text = "int(" + f + ",x)"; check = Primitive; }
        else if (c < 19) { text = "solve(" + f + "=0,x)"; check = Zero; }
        else if (c == 19) text = "solve(" + f + ">0,x)";
        else if (c == 20) text = "limit(" + f + ",x,0)";
        else if (c == 21) text = "int(" + f + ",x,0,1)";
        else if (c == 22) text = "taylor(" + f + ",x,0,4)";
        else text = "domain(" + f + ",x)";
    }
    if (std::getenv("FXAI_FUZZ_SHOW")) std::fprintf(stderr, "[%s] stop %zu opzioni %d %d\n", text.c_str(), stopAfter, static_cast<int>(options.angle), options.complexNumbers);
    Outcome o = calculate(text, {}, options, stopAfter);
    if (o.result.state == RS::Ask) {
        if (o.result.choices.size() < 2) fail("VARIABILE? CON MENO DI DUE", text);
        o = calculate(text, {}, options, stopAfter, o.result.choices[b.u8() % o.result.choices.size()]);
        if (o.result.state == RS::Ask) fail("VARIABILE? DUE VOLTE", text);
    }
    readable(text, o.result);
    if (o.result.state == RS::Value && !options.complexNumbers) {
        cas::Env env; env.angle = options.angle;
        const cas::E e = cas::parseStored(o.result.text);
        if (check == Value && e->op != cas::Op::Rel) sameValue(f, o.result, options);
        // «valida se ...», «reali per ...»: la soluzione vale solo per certe lettere
        const bool limited = !o.result.notes.empty();
        if (check == Zero && !limited) solutions(e, cas::parse(f), "x", env, text);
        if (check == Slope || check == Primitive) {
            const cas::E g = cas::parse(f);
            std::vector<std::string> names; cas::collectVars(g, names); cas::collectVars(e, names);
            int agree = 0, differ = 0;                                       // vicino ai poli di tan(tan(x)) la derivata numerica sbaglia: decide la maggioranza
            for (int k = 0; k < 24; ++k) {
                cas::samplePoint(names, k, env);
                const double* x = env.find("x");
                const bool back = check == Primitive;
                const cas::Value want = cas::slope(back ? e : g, "x", x ? *x : 0, env), got = cas::evaluate(back ? g : e, env);
                if (!want.ok() || !got.ok()) continue;
                if (std::abs(want.real() - got.real()) > 1e-3 * (1 + std::abs(want.real())) + 64 * (want.error + got.error)) ++differ; else ++agree;
            }
            if (differ > 3 && differ > agree) fail(check == Primitive ? "PRIMITIVA FALSA" : "DERIVATA FALSA", text, o.result.text, std::to_string(agree) + " punti uguali, " + std::to_string(differ) + " diversi");
        }
    }
    if (o.stopped || o.result.state == RS::Error) alive(text);
}
// ---- v1.34.0
int small(Bytes& b, int span) { return static_cast<int>(b.u8()) % (2 * span + 1) - span; }
std::string polynomial(const std::vector<long long>& c, const char* x = "x") {      // c[i] x^i
    std::string s;
    for (std::size_t i = c.size(); i-- > 0;) if (c[i]) s += (c[i] > 0 && !s.empty() ? "+" : "") + std::to_string(c[i]) + (i ? "*" + std::string(x) + "^" + std::to_string(i) : "");
    return s.empty() ? "0" : s;
}
std::vector<long long> timesFactor(const std::vector<long long>& p, long long a, long long q) {
    std::vector<long long> r(p.size() + 1, 0);
    for (std::size_t i = 0; i < p.size(); ++i) { r[i + 1] += a * p[i]; r[i] += q * p[i]; }
    return r;
}
std::vector<long long> product(Bytes& b, int factors) {
    std::vector<long long> p{1 + b.u8() % 3};
    for (int i = 0; i < factors; ++i) p = timesFactor(p, 1 + b.u8() % 3, small(b, 5));
    return p;
}
std::string linearText(Bytes& b) { return polynomial({small(b, 5), 1 + b.u8() % 4}); }
std::string school(Bytes& b, bool inside = false) {
    const auto p = [&](int n) { return "(" + polynomial(product(b, n)) + ")"; };
    switch (b.u8() % (inside ? 5 : 16)) {
    case 0: return p(1);
    case 1: return p(2);
    case 2: return "x";
    case 3: return "(x^2+" + std::to_string(1 + b.u8() % 6) + ")";
    case 4: return p(3);
    case 5: return p(1) + "/" + p(1);
    case 6: return p(1) + "/" + p(2);
    case 7: return "(" + std::to_string(1 + b.u8() % 5) + "/" + p(2) + ")";
    case 8: return "sqrt(" + linearText(b) + ")";
    case 9: return "e^(" + linearText(b) + ")";
    case 10: return "ln(" + linearText(b) + ")";
    case 11: return "sin(" + linearText(b) + ")";
    case 12: return "x*" + std::string(b.u8() % 2 ? "e^(x)" : "sin(x)");
    case 13: return "(" + p(2) + ")*e^(" + (b.u8() % 2 ? "x" : "-x") + ")";
    case 14: return "cos(x)^2+" + std::to_string(small(b, 3));
    default: return "sqrt(x^2+" + std::to_string(1 + b.u8() % 6) + ")";
    }
}
// Un esercizio: i passaggi, il risultato senza passaggi e il giudice.
void exercise(Bytes& b) {
    const std::uint8_t stop = b.u8(), kind = b.u8() % 12;
    const std::size_t stopAfter = stop % 8 == 1 ? static_cast<std::size_t>(stop) * 40 : 0;
    std::string command;
    casjudge::Case c{'F', "", ""};
    if (kind < 3) {
        std::string f = polynomial(product(b, 2 + b.u8() % 3));
        if (kind == 2) { const int m = 1 + b.u8() % 4, n = small(b, 4); f = "x^2*" + std::to_string(m * m) + "+" + std::to_string(2 * m * n) + "*x*y+" + std::to_string(n * n) + "*y^2" + (b.u8() % 2 ? "-a^2" : ""); }
        command = "factor(" + f + ")";
    } else if (kind < 5) { command = "diff(" + school(b) + (b.u8() % 3 ? "" : "*" + school(b)) + ",x)"; c.kind = 'D'; }
    else if (kind < 7) { command = "int(" + school(b) + ",x)"; c.kind = 'I'; }
    else if (kind == 7) { command = "limit(" + school(b) + "/" + school(b) + ",x," + (b.u8() % 3 ? std::to_string(small(b, 3)) : "inf") + ")"; c.kind = 'L'; }
    else if (kind < 10) { command = "solve(" + school(b) + "=" + (b.u8() % 2 ? "0" : school(b, true)) + ",x)"; c.kind = 'E'; }
    else { command = "solve(" + school(b) + (b.u8() % 2 ? ">" : "<") + (b.u8() % 2 ? "0" : school(b, true)) + ",x)"; c.kind = 'Q'; }
    if (std::getenv("FXAI_FUZZ_SHOW")) std::fprintf(stderr, "[steps(%s)] stop %zu\n", command.c_str(), stopAfter);
    const cas::Options options;
    const Outcome o = calculate("steps(" + command + ")", {}, options, stopAfter);
    readable(command, o.result);
    for (const cas::Detail& d : o.result.details) if (!d.text.empty()) try { (void)cas::tree(cas::parseShown(d.text)); } catch (const MathError& x) { fail("PASSAGGIO ILLEGGIBILE", command, d.text, x.what()); }
    if (o.stopped) { alive(command); return; }
    const Outcome plain = calculate(command, {}, options, 0);
    if (plain.stopped || o.result.state == RS::Error) return;
    if (o.result.details.empty()) {                       // niente passaggi: il risultato, e lo si dice
        const auto& n = o.result.notes;
        if (o.result.state == RS::Value && (n.empty() || n.back().find("passaggi non trovati") != 0)) fail("SENZA PASSAGGI E SENZA AVVISO", command, o.result.text);
        if (o.result.state == RS::Value && plain.result.state == RS::Value && o.result.text != plain.result.text) fail("RISULTATO DIVERSO", command, o.result.text, plain.result.text);
        return;
    }
    const std::string bad = casjudge::judge(c, command, plain.result, o.result);
    // le righe che il giudice non sa provare (nessun punto buono) non sono errori
    if (!bad.empty() && bad.find("riga non controllata") != 0 && bad != "nessuna riga controllata") fail("PASSAGGIO FALSO", command, casjudge::show(o.result), bad);
}
void studyOf(Bytes& b) {
    const std::uint8_t stop = b.u8();
    const std::string f = school(b) + (b.u8() % 4 ? "" : "*" + school(b, true));
    if (std::getenv("FXAI_FUZZ_SHOW")) std::fprintf(stderr, "[study(%s)]\n", f.c_str());
    const Outcome o = calculate("study(" + f + ")", {}, {}, stop % 8 == 1 ? static_cast<std::size_t>(stop) * 60 : 0);
    readable(f, o.result);
    if (o.stopped) { alive(f); return; }
    if (o.result.details.empty()) return;
    const std::string bad = casaudit::audit(f, o.result);
    if (!bad.empty()) fail("STUDIO FALSO", f, casaudit::show(o.result), bad);
}
cas::Value number(const cas::E& e, const cas::Env& env) { return cas::evaluate(e, env); }
void algebra(Bytes& b) {
    const std::uint8_t stop = b.u8(), kind = b.u8() % 8;
    const std::size_t n = 2 + b.u8() % 2;
    static const char* const entry[] = {"a", "b", "x", "a+1", "1/2", "sqrt(2)", "0"};
    std::string m = "[";
    for (std::size_t i = 0; i < n; ++i) { m += "["; for (std::size_t k = 0; k < n; ++k) { const std::uint8_t v = b.u8(); m += (k ? "," : "") + (v < 200 || kind > 2 ? std::to_string(v % 11 - 5) : std::string(entry[v % 7])); } m += "]"; }
    m += "]";
    std::string command, first, second;
    switch (kind) {
    case 0: case 1: command = "inverse(" + m + ")"; break;
    case 2: command = "det(" + m + ")"; break;
    case 3: command = "eigenval(" + m + ")"; break;
    case 4: first = "(" + std::to_string(small(b, 4)) + "+(" + std::to_string(small(b, 4)) + ")*i)"; second = std::to_string(2 + b.u8() % 4); command = "croots(" + first + "," + second + ")"; break;
    case 5: first = "(" + std::to_string(small(b, 4)) + "+(" + std::to_string(small(b, 4)) + ")*i)^" + std::to_string(1 + b.u8() % 4) + "/(" + std::to_string(1 + b.u8() % 5) + "+i)"; command = (b.u8() % 2 ? "cexpand(" : "polar(") + first + ")"; break;
    default: {
        static const char* const curves[] = {"x+y", "x*y", "x^2+y^2", "x-y", "x^2-y", "y-x^3", "x^2-y^2", "2*x+3*y"};
        first = std::string(curves[b.u8() % 8]) + "=" + std::to_string(small(b, 12)); second = std::string(curves[b.u8() % 8]) + "=" + std::to_string(small(b, 12));
        command = "system(" + first + "," + second + ")";
    }
    }
    if (std::getenv("FXAI_FUZZ_SHOW")) std::fprintf(stderr, "[%s]\n", command.c_str());
    cas::Options options;
    options.complexNumbers = kind == 4 || kind == 5;
    const Outcome o = calculate(command, {}, options, stop % 8 == 1 ? static_cast<std::size_t>(stop) * 5 : 0);
    readable(command, o.result);
    if (o.stopped) { alive(command); return; }
    if (o.result.state != RS::Value) return;
    const cas::E e = cas::parseStored(o.result.text);
    cas::Env env;
    env.complexNumbers = options.complexNumbers;
    for (const char* v : {"a", "b", "x"}) env.set(v, v[0] == 'a' ? 1.371 : v[0] == 'b' ? -0.734 : 2.193);
    const cas::E source = cas::parse(m);
    const auto at = [&](std::size_t i, std::size_t k) { return number(source->args[i]->args[k], env).z; };
    const auto wrong = [&](const char* what) { fail(what, command, o.result.text); };
    if (kind < 2) {
        for (std::size_t i = 0; i < n; ++i) for (std::size_t k = 0; k < n; ++k) {
            std::complex<double> sum = 0;
            for (std::size_t j = 0; j < n; ++j) { const cas::Value v = number(e->args[j]->args[k], env); if (!v.ok()) return; sum += at(i, j) * v.z; }
            if (std::abs(sum - (i == k ? 1.0 : 0.0)) > 1e-6) wrong("INVERSA FALSA");
        }
        CalcValue out; std::string why;                     // e verso Run-Matrix: numeri o un motivo
        if (!cas::exportMatrix(o.result.text, out, why) && why.empty()) wrong("EXPORT SENZA MOTIVO");
    } else if (kind == 2 || kind == 3) {
        const auto determinant = [&](std::complex<double> l) {
            const auto g = [&](std::size_t i, std::size_t k) { return at(i, k) - (i == k ? l : 0.0); };
            if (n == 2) return g(0, 0) * g(1, 1) - g(0, 1) * g(1, 0);
            return g(0, 0) * (g(1, 1) * g(2, 2) - g(1, 2) * g(2, 1)) - g(0, 1) * (g(1, 0) * g(2, 2) - g(1, 2) * g(2, 0)) + g(0, 2) * (g(1, 0) * g(2, 1) - g(1, 1) * g(2, 0));
        };
        if (kind == 2) { const cas::Value v = number(e, env); if (v.ok() && std::abs(v.z - determinant(0)) > 1e-6 * (1 + std::abs(v.z))) wrong("DETERMINANTE FALSO"); }
        else for (const cas::E& l : e->op == cas::Op::List ? e->args : std::vector<cas::E>{e}) { const cas::Value v = number(l, env); if (v.ok() && std::abs(determinant(v.z)) > 1e-4) wrong("AUTOVALORE FALSO"); }
    } else if (kind == 4) {
        const std::complex<double> z = number(cas::parse(first), env).z;
        const int k = second[0] - '0';
        const auto& roots = e->op == cas::Op::List ? e->args : std::vector<cas::E>{e};
        for (const cas::E& r : roots) { const cas::Value v = number(r, env); if (v.ok() && std::abs(std::pow(v.z, k) - z) > 1e-6 * (1 + std::abs(z))) wrong("RADICE COMPLESSA FALSA"); }
    } else if (kind == 5) {
        const cas::Value v = number(e, env), w = number(cas::parse(first), env);
        if (v.ok() && w.ok() && std::abs(v.z - w.z) > 1e-7 * (1 + std::abs(w.z))) wrong("NUMERO COMPLESSO DIVERSO");
    } else {
        const auto one = [&](const cas::E& s) {
            if (s->op != cas::Op::And || s->args.size() != 2 || s->args[0]->args.size() != 2 || s->args[1]->args.size() != 2) return;
            cas::Env p;
            for (const cas::E& q : s->args) { if (q->op != cas::Op::Rel || q->args[0]->op != cas::Op::Var) return; const cas::Value v = number(q->args[1], p); if (!v.ok()) return; p.set(q->args[0]->text, v.real()); }
            for (const std::string& t : {first, second}) { const cas::E q = cas::parse(t); const double l = number(q->args[0], p).real(), r = number(q->args[1], p).real(); if (std::abs(l - r) > 1e-6 * (1 + std::abs(r))) wrong("SOLUZIONE DEL SISTEMA FALSA"); }
        };
        if (e->op == cas::Op::Or) for (const cas::E& s : e->args) one(s); else one(e);
    }
}
// ---- v1.35.0
double at2(const cas::E& f, double x, double y) { cas::Env v; v.set("x", x); v.set("y", y); const cas::Value r = cas::evaluate(f, v); return r.ok() ? r.real() : std::nan(""); }
double midpoint(const std::function<double(double)>& f, double a, double b, int n) { double s = 0; const double h = (b - a) / n; for (int i = 0; i < n; ++i) s += h * f(a + (i + 0.5) * h); return s; }
std::string smooth(Bytes& b) {                              // f(x,y) definita ovunque
    static const char* const part[] = {"x", "y", "x*y", "x^2", "y^2", "x^2*y", "x*y^2", "x^3", "y^3", "sin(x)", "cos(y)", "e^(x)", "e^(-y)", "x^4", "y^4"};
    std::string s = std::to_string(1 + b.u8() % 3) + "*" + part[b.u8() % 15];
    for (int i = 1 + b.u8() % 3; i > 0; --i) { const int c = small(b, 4); if (c) s += (c > 0 ? "+" : "") + std::to_string(c) + "*" + part[b.u8() % 15]; }
    return s;
}
std::string signal(Bytes& b) {                              // f(t) con la trasformata in tabella
    static const char* const part[] = {"1", "t", "t^2", "sin(t)", "cos(2*t)", "e^(-t)", "e^(-2*t)*sin(t)", "t*e^(-t)", "t*cos(t)", "piecewise(t<1,1,0)", "piecewise(t<2,t,0)", "abs(t-1)", "sqrt(t)"};
    std::string s = std::to_string(1 + b.u8() % 4) + "*" + part[b.u8() % 13];
    if (b.u8() % 2) s += (b.u8() % 2 ? "+" : "-") + std::string(part[b.u8() % 13]);
    return s;
}
void university(Bytes& b) {
    const std::uint8_t stop = b.u8(), kind = b.u8() % 14;
    std::string command, f, g;
    const auto matrixText = [&](std::size_t n, std::size_t m, int span) { std::string t = "["; for (std::size_t i = 0; i < n; ++i) { t += "["; for (std::size_t k = 0; k < m; ++k) t += (k ? "," : "") + std::to_string(small(b, span)); t += "]"; } return t + "]"; };
    const auto vector = [&] { return "{" + std::to_string(small(b, 6)) + "," + std::to_string(small(b, 6)) + "," + std::to_string(small(b, 6)) + "}"; };
    static const char* const linear_[] = {"rref(", "kernel(", "image(", "charpoly(", "eigenvec(", "diagonal(", "steps(det(", "steps(rank("};
    int y0 = small(b, 3), v0 = small(b, 3), p = small(b, 4), q = small(b, 5);
    switch (kind) {
    case 0: { const std::size_t n = 2 + b.u8() % 2; const std::uint8_t w = b.u8() % 8; f = matrixText(n, w < 3 ? 2 + b.u8() % 3 : n, 3); command = linear_[w] + f + (w > 5 ? "))" : ")"); break; }
    case 1: { static const char* const names[] = {"dot(", "cross(", "angle(", "proj("}; f = vector(); g = vector(); command = names[b.u8() % 4] + f + "," + g + ")"; break; }
    case 2: f = smooth(b); command = (b.u8() % 2 ? "gradient(" : "hessian(") + f + ",{x,y})"; break;
    case 3: f = smooth(b); command = "critical(" + f + ",{x,y})"; break;
    case 4: f = smooth(b); command = "int2(" + f + ",y,0," + (b.u8() % 2 ? "x" : "1") + ",x,0," + std::to_string(1 + b.u8() % 2) + ")"; break;
    case 5: f = signal(b); command = "laplace(" + f + ",t)"; break;
    case 6: { g = "(s" + std::string(q % 3 ? "+1" : "") + ")"; f = std::to_string(1 + b.u8() % 5) + (b.u8() % 2 ? "" : "*s"); command = f + "/((s^2+" + std::to_string(1 + b.u8() % 9) + ")*" + g + ")"; f = command; command = "ilaplace(" + f + ")"; break; }
    case 7: f = signal(b); command = "lapsolve(y''+" + std::to_string(p < 0 ? -p : p) + "*y'+" + std::to_string(1 + (q < 0 ? -q : q)) + "*y=" + f + "," + std::to_string(y0) + "," + std::to_string(v0) + ")"; break;
    case 8: { static const char* const right[] = {"x*y", "x-y", "y^2*x", "(x^2+y^2)/(x*y)", "y/x+x", "e^(x-y)", "x*y^2-y", "sin(x)-y", "y^2-1", "-x/y"}; f = right[b.u8() % 10]; if (y0 <= 0) y0 = 1 - y0; command = "dsolve(y'=" + f + ",1," + std::to_string(y0) + ")"; break; }
    case 9: { static const char* const right[] = {"tan(x)", "e^x", "x^2", "sin(x)", "1/cos(x)", "x*e^(-x)", "0"}; f = right[b.u8() % 7]; command = "dsolve(y''+" + std::to_string(p) + "*y'+" + std::to_string(q) + "*y=" + f + ",0," + std::to_string(y0) + "," + std::to_string(v0) + ")"; break; }
    case 10: { static const char* const terms[] = {"1/k^2", "1/k", "(-1)^k/k", "k/2^k", "1/(k^2+k)", "(-1)^k/sqrt(k)", "k^2/3^k", "1/k!", "3^k/k!", "(k+1)/(2*k+1)", "ln(k)/k^2", "1/(k+3)", "(-1)^k*k/(k^2+1)", "2^k/k^3"}; f = terms[b.u8() % 14]; command = "converge(" + std::to_string(1 + b.u8() % 4) + "*" + f + ")"; break; }
    case 11: { static const char* const terms[] = {"x^k/k", "x^k", "k*x^k", "x^k/k!", "(-1)^k*x^k/k", "x^k/(k+1)", "k^2*x^k", "x^(2*k)/k", "(x/2)^k", "x^(2*k+1)/(2*k+1)"}; f = terms[b.u8() % 10]; command = "sum(" + f + ",k,1,\xE2\x88\x9E)"; break; }
    case 12: { static const char* const waves[] = {"x", "abs(x)", "x^2", "sign(x)", "piecewise(x<0,0,1)", "piecewise(x<0,0,x)", "x*abs(x)", "e^x", "sin(x)^2", "piecewise(x<1,1,-1)"}; f = waves[b.u8() % 10]; command = "fourier(" + f + (b.u8() % 2 ? ",x,-pi,pi)" : ",x,-2,2)"); break; }
    default: { static const char* const eq[] = {"x+y+z", "x*y*z", "x+y", "x*y", "y*z", "x-z", "x^2+y^2", "x^2+y^2+z^2", "x-y", "z-x*y"}; for (int i = 0; i < 3; ++i) f += (i ? "," : "") + std::string(eq[b.u8() % 10]) + "=" + std::to_string(small(b, 6)); command = "system(" + f + ")"; }
    }
    if (std::getenv("FXAI_FUZZ_SHOW")) std::fprintf(stderr, "[%s]\n", command.c_str());
    const bool stepsToo = stop % 4 == 2 && command.find("steps(") != 0;
    const std::size_t stopAfter = stop % 8 == 1 ? static_cast<std::size_t>(stop) * 30 : 0;
    const Outcome o = calculate(stepsToo ? "steps(" + command + ")" : command, {}, {}, stopAfter);
    readable(command, o.result);
    if (o.stopped) { alive(command); return; }
    if (stepsToo) for (const cas::Detail& d : o.result.details) if (!d.text.empty()) try { (void)cas::tree(cas::parseShown(d.text)); } catch (const MathError& x) { fail("PASSAGGIO ILLEGGIBILE", command, d.text, x.what()); }
    const auto wrong = [&](const std::string& what) { fail("RISULTATO FALSO", command, o.result.text + " " + o.result.message, what); };
    if (kind == 10) {                                       // le somme parziali tra 2000 e 4000 termini
        if (o.result.state != RS::Message) return;
        const cas::E t = cas::parse(f);
        double s = 0, block = 0, size = 0, last = 0;
        for (int k = 1; k <= 4000; ++k) { cas::Env v; v.set("k", k); const cas::Value r = cas::evaluate(t, v); if (!r.ok()) { if (r.state == cas::Value::State::Unknown) { if (last > 1e100) block = size = HUGE_VAL; break; } continue; }          // 2^k/k^3 esce dai double: cresceva
            last = std::abs(r.real()); if (k > 2000) { block += r.real(); size += std::abs(r.real()); } s += r.real(); }
        const bool diverges = o.result.message == "La serie diverge";
        if (!diverges && (!std::isfinite(s) || std::abs(block) > 0.1)) wrong("il blocco 2000-4000 vale " + std::to_string(block));
        if (diverges && std::abs(block) < 0.1 && size < 0.1) wrong("il blocco 2000-4000 vale solo " + std::to_string(block));
        if (o.result.message == "La serie converge assolutamente" && size > 0.1) wrong("in valore assoluto il blocco vale " + std::to_string(size));
        return;
    }
    if (o.result.state != RS::Value) return;
    const cas::E e = cas::parseStored(o.result.text);
    const auto one = [&](const cas::E& u) { const cas::Value v = cas::evaluate(u, {}); return v.ok() ? v.z.real() : std::nan(""); };
    const auto far = [](double u, double v, double t) { return std::isfinite(u) && std::isfinite(v) && std::abs(u - v) > t * (1 + std::abs(u) + std::abs(v)); };
    if (kind == 0 && command.find("rref(") == 0) {          // stesse soluzioni: ogni riga di A e' combinazione di quelle di R
        const cas::E A = cas::parse(f);
        const std::size_t n = A->args.size(), m = A->args[0]->args.size();
        std::vector<std::size_t> pivot;
        for (std::size_t i = 0; i < n; ++i) for (std::size_t k = 0; k < m; ++k) if (std::abs(one(e->args[i]->args[k])) > 1e-9) { if (std::abs(one(e->args[i]->args[k]) - 1) > 1e-9) wrong("il primo della riga non e' 1"); pivot.push_back(k); break; }
        for (std::size_t r = 0; r < n; ++r) for (std::size_t k = 0; k < m; ++k) { double s = 0; for (std::size_t i = 0; i < pivot.size(); ++i) s += one(A->args[r]->args[pivot[i]]) * one(e->args[i]->args[k]); if (far(s, one(A->args[r]->args[k]), 1e-9)) wrong("righe diverse"); }
    } else if (kind == 0 && command.find("kernel(") == 0) {
        const cas::E A = cas::parse(f);
        for (const cas::E& v : e->args) { if (v->op != cas::Op::List || v->args.size() != A->args[0]->args.size()) return; for (const cas::E& row : A->args) { double s = 0; for (std::size_t k = 0; k < v->args.size(); ++k) s += one(row->args[k]) * one(v->args[k]); if (std::abs(s) > 1e-9) wrong("A*v non e' zero"); } }
    } else if (kind == 1) {
        const cas::E u = cas::parse(f), v = cas::parse(g);
        double a[3], c[3], d = 0, vv = 0, uu = 0;
        for (std::size_t i = 0; i < 3; ++i) { a[i] = one(u->args[i]); c[i] = one(v->args[i]); d += a[i] * c[i]; uu += a[i] * a[i]; vv += c[i] * c[i]; }
        if (command[0] == 'd' && far(one(e), d, 1e-12)) wrong("prodotto scalare");
        if (command[0] == 'a' && far(std::cos(one(e)) * std::sqrt(uu * vv), d, 1e-9)) wrong("angolo");
        if (command[0] == 'c' || command[0] == 'p') for (std::size_t i = 0; i < 3; ++i) if (far(one(e->args[0]->args[i]), command[0] == 'c' ? a[(i + 1) % 3] * c[(i + 2) % 3] - a[(i + 2) % 3] * c[(i + 1) % 3] : c[i] * d / vv, 1e-9)) wrong("componente " + std::to_string(i));
    } else if (kind == 2) {
        const cas::E F = cas::parse(f);
        for (const auto& [x, y] : {std::pair{0.7, -0.4}, std::pair{-1.3, 0.9}}) {
            const double h = 1e-3;
            if (command[0] == 'g') {
                if (far(at2(e->args[0]->args[0], x, y), (at2(F, x + h, y) - at2(F, x - h, y)) / (2 * h), 1e-4) || far(at2(e->args[0]->args[1], x, y), (at2(F, x, y + h) - at2(F, x, y - h)) / (2 * h), 1e-4)) wrong("derivata");
            } else if (far(at2(e->args[0]->args[0], x, y), (at2(F, x + h, y) - 2 * at2(F, x, y) + at2(F, x - h, y)) / (h * h), 1e-4) || far(at2(e->args[0]->args[1], x, y), (at2(F, x + h, y + h) - at2(F, x + h, y - h) - at2(F, x - h, y + h) + at2(F, x - h, y - h)) / (4 * h * h), 1e-4)) wrong("derivata seconda");
        }
    } else if (kind == 3 || kind == 13) {                   // le condizioni valgono in ogni punto
        const std::function<void(const cas::E&)> branch = [&](const cas::E& s) {
            if (s->op == cas::Op::Or) { for (const cas::E& u : s->args) branch(u); return; }
            cas::Env v;
            std::function<bool(const cas::E&)> put = [&](const cas::E& u) { if (u->op == cas::Op::And) { for (const cas::E& w : u->args) if (!put(w)) return false; return true; } if (u->op != cas::Op::Rel || u->args[0]->op != cas::Op::Var) return false; const cas::Value w = cas::evaluate(u->args[1], v); if (!w.ok()) return false; v.set(u->args[0]->text, w.real()); return true; };
            if (!put(s) || !v.find("x") || !v.find("y")) return;
            if (kind == 3) { const cas::E F = cas::parse(f); const double x = *v.find("x"), y = *v.find("y"), h = 1e-4, m = 1 + std::abs(at2(F, x, y)); if (std::abs(at2(F, x + h, y) - at2(F, x - h, y)) / (2 * h) > 1e-4 * m || std::abs(at2(F, x, y + h) - at2(F, x, y - h)) / (2 * h) > 1e-4 * m) wrong("il gradiente non e' zero"); return; }
            const cas::E all = cas::parse(command);
            for (const cas::E& q2 : all->args) { const cas::Value l = cas::evaluate(q2->args[0], v), r = cas::evaluate(q2->args[1], v); if (l.ok() && r.ok() && far(l.real(), r.real(), 1e-6)) wrong("equazione non soddisfatta"); }
        };
        branch(e);
    } else if (kind == 4) {
        const cas::E F = cas::parse(f), all = cas::parse(command);
        const double top = one(all->args[6]);
        const bool slanted = all->args[3]->op == cas::Op::Var;
        const double want = midpoint([&](double x) { return midpoint([&](double y) { return at2(F, x, y); }, 0, slanted ? x : 1, 120); }, 0, top, 120);
        if (far(one(e), want, 2e-3)) wrong("quadratura " + std::to_string(want));
    } else if (kind == 5 || kind == 6) {
        const cas::E time = kind == 5 ? cas::parse(f) : e, F = kind == 5 ? e : cas::parse(f);
        for (double s : {1.3, 2.4}) {
            const double want = midpoint([&](double u) { cas::Env v; v.set("t", u * u); const cas::Value r = cas::evaluate(time, v); return 2 * u * (r.ok() ? r.real() : 0) * std::exp(-s * u * u); }, 0, 6, 6000);
            cas::Env v; v.set("s", s);
            const cas::Value got = cas::evaluate(F, v);
            if (got.ok() && far(got.real(), want, 1e-3)) wrong("integrale in s=" + std::to_string(s) + ": " + std::to_string(want));
        }
    } else if (kind >= 7 && kind <= 9) {                    // Runge-Kutta
        if (e->op != cas::Op::Rel || e->args[0]->op != cas::Op::Var) return;
        const cas::E rhs = cas::parse(f);
        const bool second = kind != 8;
        const double from = kind == 8 ? 1 : 0, B2 = kind == 7 ? std::abs(p) : p, C2 = kind == 7 ? 1 + std::abs(q) : q;
        double x = from, u = y0, w = v0;
        const double h = 1e-3;
        const auto slope_ = [&](double x_, double y_, double d_) { cas::Env v; v.set("x", x_); v.set("t", x_); v.set("y", y_); const cas::Value r = cas::evaluate(rhs, v); return r.ok() ? second ? r.real() - B2 * d_ - C2 * y_ : r.real() : std::nan(""); };
        for (int i = 1; i <= 400; ++i) {
            const auto dy = [&](double x_, double y_, double d_) { return second ? d_ : slope_(x_, y_, 0); };
            const auto dw = [&](double x_, double y_, double d_) { return second ? slope_(x_, y_, d_) : 0; };
            const double k1 = dy(x, u, w), l1 = dw(x, u, w), k2 = dy(x + h / 2, u + h / 2 * k1, w + h / 2 * l1), l2 = dw(x + h / 2, u + h / 2 * k1, w + h / 2 * l1), k3 = dy(x + h / 2, u + h / 2 * k2, w + h / 2 * l2), l3 = dw(x + h / 2, u + h / 2 * k2, w + h / 2 * l2), k4 = dy(x + h, u + h * k3, w + h * l3), l4 = dw(x + h, u + h * k3, w + h * l3);
            u += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4); w += h / 6 * (l1 + 2 * l2 + 2 * l3 + l4); x = from + i * h;
            if (!std::isfinite(u) || std::abs(u) > 50) return;                  // vicino a un asintoto non si giudica
        }
        cas::Env v; v.set("x", x); v.set("t", x);
        const cas::Value got = cas::evaluate(e->args[1], v);
        if (got.ok() && far(got.real(), u, 1e-4)) wrong("Runge-Kutta in " + std::to_string(x) + ": " + std::to_string(u));
    } else if (kind == 11) {
        const cas::E t = cas::parse(f);
        for (double x : {0.31, -0.44}) {
            double s = 0;
            for (int k = 1; k < 200; ++k) { cas::Env v; v.set("k", k); v.set("x", x); const cas::Value r = cas::evaluate(t, v); if (!r.ok()) break; s += r.real(); }
            cas::Env v; v.set("x", x);
            const cas::Value got = cas::evaluate(e, v);
            if (got.ok() && far(got.real(), s, 1e-8)) wrong("somma parziale " + std::to_string(s));
        }
    }
}
// CA-61, CA-62, CA-65: cio' che arriva nel CAS vale quanto la calcolatrice; CA-64 andata e ritorno.
void links(Bytes& b) {
    CalculatorMemory memory;
    memory.store('A', small(b, 9) / 4.0); memory.store('B', small(b, 9));
    const std::uint8_t kind = b.u8() % 3;
    if (kind == 2) {
        double k[6];
        for (double& v : k) { const std::uint8_t t = b.u8(); v = t % 3 ? t % 23 - 11 : (t - 128) / (1.0 + b.u8()); }
        const std::string text = cas::curveText(k);
        const cas::E e = cas::parse(text);
        for (int i = 0; i < 6; ++i) {                      // proporzionale alla curva data
            const auto f = [&](double x, double y) { return k[0] * x * x + k[1] * x * y + k[2] * y * y + k[3] * x + k[4] * y + k[5]; };
            const auto g = [&](double x, double y) { cas::Env v; v.set("x", x); v.set("y", y); return cas::evaluate(e->args[0], v).real(); };
            const double x = 0.7 * i - 1.3, y = 1.1 - 0.9 * i;
            const double l = f(x, y) * g(3.1, -2.7), r = g(x, y) * f(3.1, -2.7);
            if (std::abs(l - r) > 1e-6 * (1 + std::abs(l) + std::abs(r))) fail("CURVA DIVERSA", text);
        }
        return;
    }
    const std::string f = kind ? std::string(reinterpret_cast<const char*>(b.p + b.i), std::min<std::size_t>(b.n - b.i, 120)) : school(b) + "+A*x-B";
    if (f.find('\0') != std::string::npos) return;
    const cas::Imported in = cas::importFunction(f, "x", memory);
    if (in.text.empty()) { if (in.why.empty()) fail("IMPORT SENZA MOTIVO", f); return; }
    (void)cas::parse(in.text);
}
void sectionBytes(Bytes& b) {
    cas::State s;
    s.file = "prima";
    const cas::State before = s;
    if (!cas::decode(s, b.p + b.i, b.n - b.i)) { if (!(s == before)) fail("DECODE A META'"); return; }
    std::vector<std::uint8_t> one, two;
    cas::encode(s, one);
    cas::State t;
    if (!cas::decode(t, one.data(), one.size())) fail("NON SI RILEGGE LA SEZIONE");
    cas::encode(t, two);
    if (one != two) fail("SEZIONE DIVERSA");
}
const std::uint8_t kKeys[] = {'x', 'x', 'y', 'a', '1', '2', '3', '0', '+', '-', '*', '/', '^', '=', '(', ')', ',', '.', '<',
    pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F6, pckey::F7, pckey::F8, pckey::F9, pckey::F10, pckey::Insert,
    pckey::Up, pckey::Down, pckey::Up, pckey::Down, pckey::Left, pckey::Right, pckey::Home, pckey::End,
    pckey::Enter, pckey::Enter, pckey::Enter, pckey::Enter, pckey::Esc, pckey::Esc, pckey::Backspace, pckey::Del, pckey::Break, 0xE0, 0xE1, 0xE2, 0xE3};
void keys(Bytes& b) {
    { storage::RecordStore rs(board::storageFlash()); (void)rs.eraseAll(); }
    files::RamFileSystem fs;
    board::host::setFileSystem(&fs);
    {
        testrig::Rig r;
        r.ws().memory.store('A', 2.5);
        r.home(); r.type("p"); r.settle(20);
        bool card = true;
        while (!b.end()) {
            const std::uint8_t k = kKeys[b.u8() % sizeof(kKeys)];
            if (k == 0xE0) { r.home(); r.type("p"); }
            else if (k == 0xE1) { card = !card; fs.setPresent(card); }
            else if (k == 0xE2) r.settle(200);
            else if (k == 0xE3) { r.raw(testrig::press(pckey::ModCtrl, 1)); r.raw(testrig::press(b.u8() % 2 ? 'v' : 'c')); r.raw(testrig::press(pckey::ModCtrl, 3)); }
            else if (k >= 0x80 || k < 0x20) r.key(k);
            else r.raw(testrig::press(k));
        }
        r.settle(300);
        r.key(pckey::Break);
        for (const cas::Entry& e : r.ws().cas.history) readable(e.input, e.result);
        fs.setPresent(true);
        const auto rec = serializeWorkspace(r.ws());
        Workspace back;
        if (rec.empty() || !deserializeWorkspace(rec.data(), rec.size(), back)) fail("RECORD");
        r.home();
        if (cas::Engine::isOpen()) fail("MOTORE APERTO FUORI DALLA MODALITA'");
    }
    board::host::setFileSystem(nullptr);
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 4) return 0;
    Bytes b{d + 1, n - 1};
    if (d[0] >= 160 && d[0] < 200) { university(b); return 0; }                 // v1.35.0
    if (d[0] >= 200) {                                                          // v1.34.0
        if (d[0] < 230) exercise(b); else if (d[0] < 240) studyOf(b); else if (d[0] < 250) algebra(b); else links(b);
        return 0;
    }
    switch (d[0] % 10) {
    case 0: case 1: calculations(b, true); break;
    case 7: sectionBytes(b); break;
    case 8: case 9: {
        static const bool coreOnly = std::getenv("FXAI_FUZZ_CAS_CORE") != nullptr;   // solo calcoli: i tasti disegnano e sono lenti
        if (coreOnly) calculations(b, false);
        else if (n <= 200) { cas::Engine::close(); keys(b); }
        break;
    }
    default: calculations(b, false); break;
    }
    return 0;
}
