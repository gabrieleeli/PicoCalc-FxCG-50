// CAS (v1.34.0): CA-12 (caso generale), CA-51, CA-52, CA-55, CA-56, CA-57. Per ogni voce la
// forma attesa e, a parte, una prova con i numeri scritta qui: si rifa' il prodotto, si
// sostituisce la soluzione, si moltiplica per l'inversa, si deriva con le differenze.
// Con "-" legge espressioni da stdin (#complex, #deg).
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_help.hpp"
#include "font_renderer.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>

using namespace fx;
using namespace fx::cas;
using RS = Result::State;

namespace {
// Ogni carattere delle note esiste nel font piccolo dello schermo.
std::string missingGlyph(const Result& r) {
    for (const std::string& s : r.notes)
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
Memory g_memory;
Options g_options;
Result calc(const std::string& input) {
    EvalTask task(input, g_memory, g_options);
    step::Budget budget;
    while (!task.step(budget)) {}
    if (const std::string bad = missingGlyph(task.result()); !bad.empty()) testutil::report(false, input.c_str(), "", 0, bad);
    return task.result();
}
std::string show(const Result& r) { std::string s = r.state == RS::Value ? r.text + (r.approx.empty() ? "" : " \xE2\x89\x88 " + r.approx) : "<" + r.message + ">"; for (const auto& n : r.notes) s += " | " + n; return s; }
bool hasNote(const Result& r, const std::string& n) { return std::any_of(r.notes.begin(), r.notes.end(), [&](const std::string& s) { return s.find(n) != std::string::npos; }); }
void fail(const char* id, const std::string& input, const Result& r, const std::string& want) { testutil::report(false, id, input.c_str(), 0, "\n    ottenuto " + show(r) + "\n    atteso   " + want); }
Result form(const char* id, const std::string& input, const std::string& want, const std::string& note = {}) {
    const Result r = calc(input);
    if (r.state != RS::Value || r.text != want || (!note.empty() && !hasNote(r, note))) fail(id, input, r, want + (note.empty() ? "" : " | " + note)); else testutil::report(true, id, "", 0);
    return r;
}
void says(const char* id, const std::string& input, const std::string& message, RS state = RS::Message) {
    const Result r = calc(input);
    if (r.state != state || r.message.find(message) != 0) fail(id, input, r, "<" + message + ">"); else testutil::report(true, id, "", 0);
}
void truth(const char* id, const std::string& input, bool ok, const std::string& what) { testutil::report(ok, id, input.c_str(), 0, ok ? "" : what); }
std::complex<double> value(const E& e, const Env& env) { const Value v = evaluate(e, env); return v.ok() ? v.z : std::complex<double>(std::nan(""), 0); }
bool close(std::complex<double> a, std::complex<double> b, double t = 1e-8) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); }

// CA-12: polinomi a caso in piu' lettere, prodotti di fattori noti; il risultato, svolto con i
// numeri, deve ridare il polinomio e avere almeno tanti fattori quanti se ne sono messi.
void factoring() {
    form("CA-12", "factor(x^3+y^3+z^3-3x*y*z)", "(x+y+z)*(x^2-x*y-x*z+y^2-y*z+z^2)");
    form("CA-12", "factor(x^4+x^2*y^2+y^4)", "(x^2-x*y+y^2)*(x^2+x*y+y^2)");
    form("CA-12", "factor((x+y)^5-x^5-y^5)", "5*x*y*(x+y)*(x^2+x*y+y^2)");
    form("CA-12", "factor(x^2*y^2+3x*y*z+2z^2)", "(x*y+z)*(x*y+2*z)");
    form("CA-12", "factor(x^2/4-y^2/9)", "(3*x-2*y)*(3*x+2*y)/36");
    form("CA-12", "factor(x^2+y^2+1)", "x^2+y^2+1");
    std::uint32_t seed = 20261230;
    const auto next = [&](int lo, int hi) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return lo + static_cast<int>(seed % static_cast<std::uint32_t>(hi - lo + 1)); };
    const char* const names[] = {"x", "y", "z", "a", "b"};
    int good = 0, wanted = 0;
    for (int t = 0; t < 60; ++t) {
        const int letters = 2 + t % 3, factors = 2 + t % 2;
        std::string product;
        for (int f = 0; f < factors; ++f) {
            std::string s;
            const int terms = 2 + next(0, 1);
            for (int k = 0; k < terms; ++k) {
                int c = 0;
                while (!c) c = next(-4, 4);
                s += (c > 0 && k ? "+" : "") + std::to_string(c);
                for (int l = 0; l < letters; ++l) { const int e = k == l ? 1 + next(0, 1) : next(0, 3) == 0 ? 1 : 0; if (e) s += std::string("*") + names[l] + (e > 1 ? "^2" : ""); }
            }
            product += (f ? "*(" : "(") + s + ")";
        }
        const Result wide = calc("expand(" + product + ")");
        if (wide.text == "0" || wide.text.size() > 330) continue;      // oltre i 320 simboli dell'editor
        if (wide.state != RS::Value) { fail("CA-12", product, wide, "sviluppo"); continue; }
        const Result r = calc("factor(" + wide.text + ")");
        bool ok = r.state == RS::Value;
        std::size_t parts = 0;
        if (ok) {
            const E e = parseStored(r.text), p = parse(product);
            for (const E& f : e->op == Op::Mul ? e->args : std::vector<E>{e}) { std::int64_t n, d; parts += rational(f, n, d) ? 0 : f->op == Op::Pow ? 2 : 1; }
            for (int k = 0; k < 6; ++k) { Env env; int i = 0; for (const char* n : names) env.set(n, 0.37 + 0.81 * k - 0.53 * i++); ok = ok && close(value(e, env), value(p, env)); }
            ok = ok && parts >= static_cast<std::size_t>(factors);
        }
        ++wanted; good += ok;
        if (!ok) fail("CA-12", "factor(" + wide.text + ")", r, product);
    }
    std::printf("  CA-12: %d prodotti a caso su %d\n", good, wanted);
    testutil::report(good == wanted && wanted >= 25, "CA-12: prodotti a caso", "", 0);
}

// CA-51: ogni coppia nelle due equazioni di partenza; il numero di soluzioni
void systems() {
    struct S { const char* a; const char* b; int count; const char* want; };
    const S list[] = {
        {"x+y=5", "x*y=6", 2, "x=2 and y=3 or x=3 and y=2"}, {"x^2+y^2=25", "x+y=7", 2, "x=3 and y=4 or x=4 and y=3"}, {"x^2+y^2=1", "y=x^2", 2, ""},
        {"x^2-y^2=3", "x*y=2", 2, "x=-2 and y=-1 or x=2 and y=1"}, {"x^2+y^2=4", "(x-1)^2+y^2=4", 2, "x=1/2 and y=-sqrt(15)/2 or x=1/2 and y=sqrt(15)/2"},
        {"1/x+1/y=1", "x+y=4", 1, "x=2 and y=2"}, {"x^3+y=1", "y^3+x=1", 5, ""}, {"y=x^2-4x+3", "y=x-1", 2, "x=1 and y=0 or x=4 and y=3"},
        {"x^2+y^2=10", "x^2-y^2=8", 4, "x=-3 and y=-1 or x=-3 and y=1 or x=3 and y=-1 or x=3 and y=1"}, {"x^2+x*y=6", "y^2+x*y=3", 2, "x=-2 and y=-1 or x=2 and y=1"},
        {"x^2/9+y^2/4=1", "y=x", 2, ""}, {"x*y=4", "y=x^2-3", 1, ""}};
    for (const S& s : list) {
        const std::string input = "system(" + std::string(s.a) + "," + s.b + ")";
        const Result r = calc(input);
        if (r.state != RS::Value || (*s.want && r.text != s.want)) { fail("CA-51", input, r, s.want); continue; }
        const E e = parseStored(r.text);
        int count = 0;
        bool ok = true;
        const std::function<void(const E&)> walk = [&](const E& q) {
            if (q->op == Op::Or) { for (const E& a : q->args) walk(a); return; }
            ++count;
            Env env;
            for (const E& p : q->args) env.set(p->args[0]->text, value(p->args[1], env).real());
            for (const char* t : {s.a, s.b}) { const E w = parse(t); ok = ok && close(value(w->args[0], env), value(w->args[1], env), 1e-7); }
        };
        walk(e);
        truth("CA-51", input, ok && count == s.count, "\n    " + show(r) + "\n    soluzioni attese " + std::to_string(s.count));
    }
    says("CA-51", "system(x*y=1,x+y=0)", "Nessuna soluzione reale");
    says("CA-51", "system(x^2+y^2=1,x+y=5)", "Nessuna soluzione reale");
    says("CA-51", "system(x^2-y^2=0,x-y=0)", "Infinite soluzioni");
    says("CA-51", "system(e^x+y=1,x*y=2)", "Sistema non lineare", RS::Refused);
    form("CA-51", "system(x+y=s,x*y=p,x,y)", "x=(s-sqrt(s^2-4*p))/2 and y=(s+sqrt(s^2-4*p))/2 or x=(s+sqrt(s^2-4*p))/2 and y=(s-sqrt(s^2-4*p))/2", "reali per");
    form("CA-51", "system(2x+a=5,x-a=1)", "x=2 and a=1");          // i lineari come prima
}

// CA-52: la disequazione, provata in molti punti
void inequalities() {
    struct D { const char* input; const char* want; };
    const D list[] = {
        {"sqrt(x+3)>x-3", "-3\xE2\x89\xA4x and x<6"}, {"sqrt(x^2-4)<x+1", "x\xE2\x89\xA5" "2"}, {"sqrt(x)+sqrt(x+5)<5", "0\xE2\x89\xA4x and x<4"}, {"root(3,x-1)>2", "x>9"}, {"sqrt(2-x)\xE2\x89\xA5" "x", ""},
        {"e^(2x)-3e^x+2>0", "x<0 or x>ln(2)"}, {"2^x<5", "x<ln(5)/ln(2)"}, {"4^x-2^x-2\xE2\x89\xA4" "0", "x\xE2\x89\xA4" "1"}, {"(1/3)^x\xE2\x89\xA5" "9", "x\xE2\x89\xA4-2"}, {"x*e^x>0", "x>0"},
        {"ln(x)+ln(x-1)>ln(6)", "x>3"}, {"ln(x^2-1)<0", "-sqrt(2)<x and x<-1 or 1<x and x<sqrt(2)"}, {"ln(x)^2-ln(x)-2<0", "1/e<x and x<e^2"}, {"1/ln(x)>1", "1<x and x<e"}, {"log(x)>2", "x>100"}, {"x*ln(x)>0", "x>1"},
        {"sin(x)>1/2", "pi/6+2*k*pi<x and x<5*pi/6+2*k*pi"}, {"cos(x)>0", "-pi/2+2*k*pi<x and x<pi/2+2*k*pi"}, {"tan(x)\xE2\x89\xA4" "1", ""}, {"cos(x)^2<1/4", "pi/3+k*pi<x and x<2*pi/3+k*pi"},
        {"sin(2x)>sin(x)", ""}, {"2sin(x)^2-3sin(x)+1\xE2\x89\xA5" "0", ""}, {"sin(x)+cos(x)>1", "2*k*pi<x and x<pi/2+2*k*pi"}, {"abs(sin(x))<1/2", "-pi/6+k*pi<x and x<pi/6+k*pi"}, {"sqrt(3)*tan(x)-1>0", "pi/6+k*pi<x and x<pi/2+k*pi"},
        {"2cos(2x)+sin(x)>0", ""}};
    for (const D& d : list) {
        const std::string input = "solve(" + std::string(d.input) + ")";
        const Result r = calc(input);
        if (r.state != RS::Value || (*d.want && r.text != d.want)) { fail("CA-52", input, r, d.want); continue; }
        const E set = parseStored(r.text), relation = parse(d.input);
        bool ok = true;
        double where = 0;
        for (int i = 0; i < 700 && ok; ++i) {
            const double x = -12.0173 + 0.0351 * i + (i % 7 == 0 ? 90 : 0);
            Env env;
            env.set("x", x);
            const auto want = holds(relation, env);
            bool in = false;
            for (int k = -40; k <= 40 && !in; ++k) { env.set("k", k); in = holds(set, env).value_or(false); }
            const E& l = relation->args[0];
            const bool exists = evaluate(l, env).ok() && evaluate(relation->args[1], env).ok();
            ok = exists ? (!want || *want == in) : (evaluate(l, env).state != Value::State::Undefined || !in);
            where = x;
        }
        truth("CA-52", input, ok, "\n    " + show(r) + "\n    sbagliata in x=" + std::to_string(where));
    }
    says("CA-52", "solve(sin(x)>2)", "Nessuna soluzione reale");
    says("CA-52", "solve(e^x>-1)", "Vera per ogni x reale");
    says("CA-52", "solve(sqrt(x)<-1)", "Nessuna soluzione reale");
    says("CA-52", "solve(x*sin(x)>0)", "Nessuna forma chiusa trovata", RS::Refused);
}

// CA-55
void matrices() {
    form("CA-55", "[[1,2][3,4]]*[[a,b][c,d]]", "[[a+2*c,b+2*d][3*a+4*c,3*b+4*d]]");
    form("CA-55", "[[a,b][c,d]]*[[1,2][3,4]]", "[[a+3*b,2*a+4*b][c+3*d,2*c+4*d]]");      // l'ordine conta
    form("CA-55", "[[1,2][3,4]]-2*[[1,0][0,1]]", "[[-1,2][3,2]]");
    form("CA-55", "[[a,1][1,a]]^2", "[[a^2+1,2*a][2*a,a^2+1]]");
    form("CA-55", "[[a,b][c,d]]^0", "[[1,0][0,1]]");
    form("CA-55", "det([[a,b][c,d]])", "a*d-b*c");
    form("CA-55", "det([[1,2,3][4,5,6][7,8,10]])", "-3");
    form("CA-55", "det([[a,1,1][1,a,1][1,1,a]])", "a^3-3*a+2");
    form("CA-55", "inverse([[1,2][3,4]])", "[[-2,1][3/2,-1/2]]");
    form("CA-55", "inverse([[a,1][1,a]])", "[[a/(a^2-1),-1/(a^2-1)][-1/(a^2-1),a/(a^2-1)]]", "con a\xE2\x89\xA0" "1");
    form("CA-55", "transpose([[1,2,3][4,5,x]])", "[[1,4][2,5][3,x]]");
    says("CA-55", "inverse([[1,2][2,4]])", "La matrice non ha inversa");
    form("CA-55", "rank([[1,2][2,4]])", "1");
    form("CA-55", "rank([[a,1][1,a]])", "2", "rango 1 per a=-1");
    CHECK(hasNote(calc("rank([[a,1][1,a]])"), "rango 1 per a=1"));
    form("CA-55", "rank([[1,a,2][2,4,4]])", "2", "rango 1 per a=2");
    form("CA-55", "rank([[1,1,a][1,a,1][a,1,1]])", "3", "rango 1 per a=1");
    CHECK(hasNote(calc("rank([[1,1,a][1,a,1][a,1,1]])"), "rango 2 per a=-2"));
    CHECK(calc("rank([[1,a][0,1]])").notes.empty());                       // il determinante non si annulla mai
    form("CA-55", "eigenval([[2,1][1,2]])", "{1,3}");
    form("CA-55", "eigenval([[a,1][1,a]])", "{a-1,a+1}");
    form("CA-55", "eigenval([[2,0,0][0,2,0][0,0,3]])", "{2,3}", "molteplicit\xC3\xA0 2");
    says("CA-55", "eigenval([[0,-1][1,0]])", "Nessun autovalore reale");
    // inversa di una matrice 4x4: il prodotto con i numeri e' l'identita'
    {
        const std::string m = "[[2,1,0,x][1,3,1,0][0,1,4,1][x,0,1,5]]";
        const Result r = calc("inverse(" + m + ")");
        bool ok = r.state == RS::Value;
        if (ok) {
            const E a = parse(m), b = parseStored(r.text);
            for (double x : {0.3, -1.7}) {
                Env env; env.set("x", x);
                for (std::size_t i = 0; i < 4; ++i) for (std::size_t j = 0; j < 4; ++j) { std::complex<double> s = 0; for (std::size_t k = 0; k < 4; ++k) s += value(a->args[i]->args[k], env) * value(b->args[k]->args[j], env); ok = ok && std::abs(s - (i == j ? 1.0 : 0.0)) < 1e-9; }
            }
        }
        truth("CA-55", "inverse 4x4", ok, show(r));
    }
    // variabili che sono matrici
    const Result stored = calc("[[1,2][3,4]]\xE2\x86\x92" "M");
    CHECK(stored.stored.name == "M" && stored.stored.text == "[[1,2][3,4]]");
    g_memory.store(stored.stored);
    form("CA-55", "M^2", "[[7,10][15,22]]");
    form("CA-55", "det(M)", "-2");
    form("CA-55", "M*M^(-1)", "[[1,0][0,1]]");
    g_memory = Memory{};
    for (const char* bad : {"[[1,2][3,4]]*[[1,2,3]]", "[[1,2][3,4]]+[[1,2]]", "det([[1,2,3][4,5,6]])"}) CHECK(calc(bad).state == RS::Error && calc(bad).message.find("Dimension ERROR") == 0);
    CHECK(calc("[[1,2][3]]").state == RS::Error && calc("det(3)").state == RS::Error && calc("[[1,2][3,4]]+1").state == RS::Error);
}

// CA-56: la soluzione, derivata con le differenze, soddisfa l'equazione per piu' costanti
void differential() {
    struct Q { const char* equation; const char* want; const char* note; int order; };
    const Q list[] = {
        {"y'+y=x", "y=C_1*e^(-x)+x-1", "1\xC2\xB0 ordine lineare", 1}, {"y'=x*y", "y=C_1*e^(x^2/2)", "lineare", 1}, {"y'=y^2", "", "variabili separabili", 1}, {"y'=(1+y^2)*x", "", "variabili separabili", 1},
        {"x*y'+y=1", "", "lineare", 1}, {"y'=2x", "", "lineare", 1}, {"y'+2y=e^x", "", "lineare", 1}, {"y'=x/y", "", "variabili separabili", 1},
        {"y''+y=0", "y=C_1*cos(x)+C_2*sin(x)", "coefficienti costanti", 2}, {"y''-3y'+2y=e^x", "", "coefficienti costanti", 2}, {"y''+2y'+5y=sin(x)", "", "coefficienti costanti", 2}, {"y''-2y'+y=0", "", "coefficienti costanti", 2}, {"y''-4y=x^2", "", "coefficienti costanti", 2}};
    for (const Q& q : list) {
        const std::string input = "dsolve(" + std::string(q.equation) + ")";
        const Result r = calc(input);
        if (r.state != RS::Value || (*q.want && r.text != q.want) || !hasNote(r, q.note)) { fail("CA-56", input, r, std::string(q.want) + " | " + q.note); continue; }
        const E s = parseStored(r.text), e = parse(q.equation);
        bool ok = true;
        int seen = 0;
        for (const E& one : s->op == Op::Or ? s->args : std::vector<E>{s})
            for (double c1 : {0.8, 2.3, -1.9}) for (double c2 : {-0.6, 1.4}) for (double x : {0.31, 0.77}) {
                const auto y = [&](double t) { Env env; env.set("x", t); env.set("C_1", c1); env.set("C_2", c2); return value(one->args[1], env).real(); };
                const double h = 1e-3, d1 = (8 * (y(x + h) - y(x - h)) - (y(x + 2 * h) - y(x - 2 * h))) / (12 * h), d2 = (-y(x + 2 * h) + 16 * y(x + h) - 30 * y(x) + 16 * y(x - h) - y(x - 2 * h)) / (12 * h * h);
                Env env; env.set("x", x); env.set("y", y(x)); env.set("y'", d1); env.set("y''", d2);
                if (std::isnan(d1) || std::abs(d1) > 1e3) continue;
                ++seen;
                ok = ok && close(value(e->args[0], env), value(e->args[1], env), 1e-5);
            }
        truth("CA-56", input, ok && seen >= 2, show(r));
        CHECK(r.text.find("C_1") != std::string::npos && (q.order == 1 || r.text.find("C_2") != std::string::npos));
    }
    form("CA-56", "dsolve(y'=2y,0,3)", "y=3*e^(2*x)");                       // y(0)=3
    form("CA-56", "dsolve(y''+4y=0,0,1,2)", "y=cos(2*x)+sin(2*x)");          // y(0)=1, y'(0)=2
    form("CA-56", "dsolve(y'=y^2,0,1)", "y=1/(1-x)");
    form("CA-56", "dsolve(x'=3x,t,x)", "x=C_1*e^(3*t)");                     // altre lettere
    CHECK(hasNote(calc("dsolve(y'=y^2)"), "anche y=0"));                     // la soluzione costante che si perde dividendo
    says("CA-56", "dsolve(y''+x*y=0)", "Equazione differenziale non disponibile", RS::Refused);
    says("CA-56", "dsolve(y'=x+y^2)", "Equazione differenziale non disponibile", RS::Refused);
    CHECK(calc("dsolve(y=x)").state == RS::Error && calc("dsolve(y'=y,1)").state == RS::Error);
}

// CA-57
void complexNumbers() {
    form("CA-57", "cexpand((1+2i)/(3-i))", "1/10+7*i/10");
    form("CA-57", "cexpand((1+i)^3)", "-2+2*i");
    form("CA-57", "cexpand((a+b*i)^2)", "a^2-b^2+2*i*a*b", "lettere reali");
    form("CA-57", "cexpand(e^(i*\xCF\x80/3))", "1/2+sqrt(3)*i/2");
    form("CA-57", "polar(1+i)", "sqrt(2)*e^(i*pi/4)");
    form("CA-57", "polar(-2)", "2*e^(i*pi)");
    form("CA-57", "polar(-1-sqrt(3)*i)", "2*e^(-2*i*pi/3)");
    form("CA-57", "polar(-3i)", "3*e^(-i*pi/2)");
    form("CA-57", "croots(1,3)", "{1,-1/2+sqrt(3)*i/2,-1/2-sqrt(3)*i/2}");
    form("CA-57", "croots(-4,2)", "{2*i,-2*i}");
    for (const auto& [z, n] : {std::pair{"8", 3}, std::pair{"-1", 4}, std::pair{"1+i", 2}, std::pair{"2-3i", 5}, std::pair{"i", 6}, std::pair{"-16", 4}}) {
        const std::string input = "croots(" + std::string(z) + "," + std::to_string(n) + ")";
        const Result r = calc(input);
        bool ok = r.state == RS::Value;
        if (ok) {
            Env env; env.complexNumbers = true;
            const E l = parseStored(r.text);
            const auto w = value(parse(z), env);
            ok = l->args.size() == static_cast<std::size_t>(n);
            for (std::size_t i = 0; i < l->args.size(); ++i) { ok = ok && close(std::pow(value(l->args[i], env), n), w); for (std::size_t j = 0; j < i; ++j) ok = ok && std::abs(value(l->args[i], env) - value(l->args[j], env)) > 1e-3; }
        }
        truth("CA-57", input, ok, show(r));
    }
    // in Real gli altri comandi restano reali
    CHECK(calc("2+3i").state == RS::Error && calc("polar(x+i)").state == RS::Error && calc("croots(1,0)").state == RS::Error);
    g_options.complexNumbers = true;
    const Result e = calc("eigenval([[0,-1][1,0]])");
    CHECK(e.state == RS::Value && e.text.find('i') != std::string::npos);
    form("CA-57", "solve(x^2+2x+5=0)", "x=2*i-1 or x=-2*i-1");
    g_options.complexNumbers = false;
}
// CA-60: ogni comando ha la sua voce e ogni esempio da' il risultato scritto accanto
void help() {
    std::size_t n = 0;
    const HelpItem* list = helpItems(n);
    for (std::size_t i = 0; i < commandCount(); ++i) CHECK(helpFor(commandName(i)) != nullptr);
    CHECK(n == commandCount());
    for (std::size_t i = 0; i < n; ++i) {
        const HelpItem& h = list[i];
        if (i) CHECK(std::strcmp(list[i - 1].name, h.name) < 0);
        CHECK(isCommandName(h.name) && std::string(h.example).find(std::string(h.name) + "(") == 0 && std::strlen(h.text) > 5 && std::string(h.syntax).find(h.name) == 0);
        const Result r = calc(h.example);
        const std::string got = r.state == RS::Value ? r.text : r.message;
        if (got != h.result) fail("CA-60", h.example, r, h.result);
    }
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        for (std::string s; std::getline(std::cin, s);) { if (s == "#complex") { g_options.complexNumbers = !g_options.complexNumbers; continue; } std::cout << s << "  => " << show(calc(s)) << "\n" << std::flush; }
        return 0;
    }
    factoring(); systems(); inequalities(); matrices(); differential(); complexNumbers(); help();
    Engine::close();
    return testutil::finish("cas_b_test");
}
