// CAS (v1.35.0): CA-89 (carattere di una serie), CA-90 (serie di potenze e somme), CA-91 (Fourier).
// Prove scritte qui: somme parziali, termini fuori dall'intervallo, quadrature dei coefficienti.
#include "cas_case.hpp"
using namespace cascase;

namespace {
double at(const E& f, const char* v, double x) { Env e; e.set(v, x); return value(f, e); }
std::string explained(const std::string& command, const Result& direct) {
    const Result r = calc("steps(" + command + ")");
    if (r.text != direct.text || r.message != direct.message) return "steps cambia il risultato: " + show(r);
    if (r.details.size() < 2) return "passaggi mancanti: " + show(r);
    if (!r.text.empty() && r.details.back().text != r.text) return "l'ultima riga non e' il risultato: " + show(r);
    return {};
}
void character() {
    struct C { const char* term; int kind; const char* rule; };     // 2 assolutamente, 1 non assolutamente, 0 diverge
    for (const C& c : {C{"1/k^2", 2, "confronto con 1/k^2"}, C{"1/k", 0, "armonica"}, C{"(-1)^k/k", 1, "Leibniz"}, C{"k/2^k", 2, "rapporto"}, C{"k!/k^k", 2, "rapporto: limite 1/e"}, C{"1/(k*ln(k))", 0, "integrale"}, C{"1/(k*ln(k)^2)", 2, "integrale"}, C{"(k+1)/k", 0, "termine generale tende a 1"},
             C{"(1/3)^k", 2, "geometrica di ragione 1/3"}, C{"(-2)^k/3^k", 2, "geometrica di ragione -2/3"}, C{"sin(k)/k^2", 2, "confronto"}, C{"(k/(2k+1))^k", 2, "limite 1/2"}, C{"1/sqrt(k)", 0, "1/k^(1/2)"}, C{"(-1)^k/k^2", 2, "confronto"}, C{"2^k/k!", 2, "rapporto: limite 0"}, C{"(-1)^k", 0, "termine generale"},
             C{"k^2/(k^3+1)", 0, "armonica"}, C{"(-3)^k/(3^k*k)", 1, "Leibniz"}, C{"cos(k*pi)/sqrt(k)", 1, "Leibniz"}, C{"sin(k)", 0, "non ha limite"}, C{"sin(1/k)", 0, "armonica"}, C{"1/k!", 2, "rapporto"}, C{"k!", 0, "il termine generale tende a +\xE2\x88\x9E"}, C{"(-1)^k*k/(k+1)", 0, "termine generale"}, C{"(-1)^k*ln(k)/k", 1, "Leibniz"},
             C{"3^k/k^2", 0, "termine generale"}, C{"1/(k^2-4)", 2, "confronto"}, C{"1/ln(k)", 0, "armonica"}, C{"atan(k)/k^2", 2, "confronto"}, C{"0", 2, "zero"}}) {
        const std::string command = std::string("converge(") + c.term + ")";
        const char* const want[] = {"La serie diverge", "La serie converge, ma non assolutamente", "La serie converge assolutamente"};
        const Result r = calc(command);
        std::string bad;
        if (r.state != RS::Message || r.message != want[c.kind]) bad = std::string("atteso ") + want[c.kind];
        else if (!hasNote(r, c.rule)) bad = std::string("criterio atteso: ") + c.rule;
        // la somma scritta, contro le somme parziali (media di due di seguito per i segni alterni)
        for (const std::string& n : r.notes) if (const auto p = n.find("somma per k da "); bad.empty() && p == 0) {
            const int from = n[std::strlen("somma per k da ")] - '0';
            const E term = parse(c.term), s = parse(n.substr(n.find(": ") + 2));
            double sum = 0, last = 0;
            const int top = 200000;
            for (int i = from; i <= top; ++i) { last = at(term, "k", i); if (!std::isfinite(last)) break; sum += last; if (i > 60 && last == 0) break; }
            if (!close(sum, value(s, Env{}), 1e-5)) bad = "somma parziale " + std::to_string(sum);
        }
        if (bad.empty()) bad = explained(command, r);
        truth("CA-89", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-89", "converge(sin(k)/k)", "Carattere della serie non determinato", RS::Refused);
    says("CA-89", "converge(a/k)", "Serie con parametri", RS::Refused);
    says("CA-89", "converge(sqrt(-k))", "I termini non esistono");
    form("CA-89", "steps(sum(x^k,k,0,\xE2\x88\x9E))", "1/(1-x)");
}
void powers() {
    struct P { const char* command; const char* set; double lo, hi; bool a, b; };
    for (const P& c : {P{"x^k/k", "-1\xE2\x89\xA4x and x<1", -1, 1, true, false}, P{"x^k/k^2", "-1\xE2\x89\xA4x and x\xE2\x89\xA4""1", -1, 1, true, true}, P{"(x-2)^k/(3^k*k)", "-1\xE2\x89\xA4x and x<5", -1, 5, true, false}, P{"(-1)^k*x^(2k+1)/(2k+1)", "-1\xE2\x89\xA4x and x\xE2\x89\xA4""1", -1, 1, true, true}, P{"k*x^k", "-1<x and x<1", -1, 1, false, false}, P{"2^k*x^(2k)", "-sqrt(2)/2<x and x<sqrt(2)/2", -std::sqrt(0.5), std::sqrt(0.5), false, false}, P{"(2x-1)^k/k", "0\xE2\x89\xA4x and x<1", 0, 1, true, false}, P{"(k!)^2/(2k)!*x^k", "-4<x and x<4", -4, 4, false, false}, P{"x^k/ln(k)", "-1\xE2\x89\xA4x and x<1", -1, 1, true, false}, P{"(-1)^k*(x+1)^k/k", "-2<x and x\xE2\x89\xA4""0", -2, 0, false, true}, P{"x^k/sqrt(k)", "-1\xE2\x89\xA4x and x<1", -1, 1, true, false}, P{"(x+3)^k/(k^2+1)", "-4\xE2\x89\xA4x and x\xE2\x89\xA4-2", -4, -2, true, true}}) {
        const std::string command = std::string("radius(") + c.command + ")";
        const Result r = calc(command);
        std::string bad = r.state != RS::Value || r.text != c.set ? std::string("atteso ") + c.set : "";
        // con i numeri: i termini vanno a zero appena dentro e crescono appena fuori
        const E f = parse(c.command);
        for (int side : {0, 1}) for (int out : {0, 1}) {
            const double R = (c.hi - c.lo) / 2, x = (side ? c.hi : c.lo) + (side == out ? 1 : -1) * 0.1 * R;
            Env e;
            e.set("x", x);
            e.set("k", 40); const double a = std::abs(value(f, e));
            e.set("k", 80); const double b = std::abs(value(f, e));
            if (std::isfinite(a) && std::isfinite(b) && (out ? b <= a : b >= a)) bad = "termini in x=" + std::to_string(x);
        }
        if (bad.empty()) bad = explained(command, r);
        truth("CA-90", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-90", "radius(x^k/k!)", "Converge per ogni x reale: raggio \xE2\x88\x9E");
    form("CA-90", "radius(k!*x^k)", "x=0", "raggio 0");
    says("CA-90", "radius(sin(k*x)/k)", "Non \xC3\xA8 una serie di potenze", RS::Refused);
    says("CA-90", "radius(1/k)", "Argument ERROR", RS::Error);
    struct S { const char* term; int from; const char* want; const char* where; double lo, hi; };
    for (const S& c : {S{"x^k/k", 1, "-ln(1-x)", "per -1\xE2\x89\xA4x e x<1", -0.9, 0.9}, S{"x^k", 0, "1/(1-x)", "per -1<x e x<1", -0.9, 0.9}, S{"k*x^k", 1, "", "per -1<x e x<1", -0.9, 0.9}, S{"x^k/k!", 0, "e^x", "per ogni x reale", -3, 3}, S{"(-1)^k*x^(2k+1)/(2k+1)!", 0, "sin(x)", "per ogni x", -3, 3}, S{"(-1)^k*x^(2k)/(2k)!", 0, "cos(x)", "per ogni x", -3, 3},
             S{"(-1)^k*x^(2k+1)/(2k+1)", 0, "atan(x)", "per -1\xE2\x89\xA4x e x\xE2\x89\xA4""1", -0.9, 0.9}, S{"(-1)^(k+1)*x^k/k", 1, "ln(x+1)", "per -1<x e x\xE2\x89\xA4""1", -0.9, 0.9}, S{"x^k/(k+1)!", 0, "(e^x-1)/x", "in x=0 la somma \xC3\xA8 1", -3, 3}, S{"x^k/(k*(k+1))", 1, "", "in x=1 la somma \xC3\xA8 1", -0.9, 0.9}, S{"k^2*x^k", 1, "", "per -1<x e x<1", -0.9, 0.9}, S{"(x/2)^k", 0, "", "per -2<x e x<2", -1.8, 1.8}}) {
        const std::string command = std::string("sum(") + c.term + ",k," + std::to_string(c.from) + ",\xE2\x88\x9E)";
        const Result r = calc(command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) ? std::string("atteso ") + c.want : !hasNote(r, c.where) ? std::string("nota attesa ") + c.where : "";
        const E term = parse(c.term), s = bad.empty() ? parseStored(r.text) : nullptr;
        for (int i = 0; bad.empty() && i < 9; ++i) {
            const double x = c.lo + (c.hi - c.lo) * (i + 0.37) / 9;
            Env e;
            e.set("x", x);
            double sum = 0;
            for (int k = c.from; k < 700; ++k) { e.set("k", k); const double t = value(term, e); if (!std::isfinite(t)) break; sum += t; }
            if (!close(sum, value(s, e))) bad = "in x=" + std::to_string(x) + " la somma parziale vale " + std::to_string(sum);
        }
        if (bad.empty()) bad = explained(command, r);
        truth("CA-90", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-90", "sum(x^k/k^2,k,1,\xE2\x88\x9E)", "Nessuna forma chiusa", RS::Refused);
}
// Simpson su 4000 intervalli per tratto; i punti di salto stanno sui nodi.
double coefficient(const E& f, double a, double b, int n, bool cosine) {
    const double T = b - a, w = 2 * M_PI / T;
    double s = 0;
    const int parts = 4, steps = 2000;
    for (int p = 0; p < parts; ++p) {
        const double lo = a + T * p / parts, h = T / parts / steps;
        for (int i = 0; i <= steps; ++i) { const double x = lo + h * std::min(std::max(i + 0.0, 1e-9), steps - 1e-9), v = value(f, [&] { Env e; e.set("x", x); return e; }()); s += (i == 0 || i == steps ? 1 : i % 2 ? 4 : 2) * h / 3 * v * (cosine ? std::cos(n * w * x) : std::sin(n * w * x)); }
    }
    return 2 / T * s;
}
void fourier() {
    struct F { const char* f; const char* args; double a, b; const char* want; };
    const double P = M_PI;
    for (const F& c : {F{"x", "", -P, P, "sum(-2*(-1)^n*sin(n*x)/n,n,1,\xE2\x88\x9E)"}, F{"abs(x)", ",x,-pi,pi", -P, P, "pi/2+sum(2*((-1)^n-1)*cos(n*x)/(pi*n^2),n,1,\xE2\x88\x9E)"}, F{"sign(x)", ",x,-pi,pi", -P, P, ""}, F{"x^2", ",x,-pi,pi", -P, P, "pi^2/3+sum(4*(-1)^n*cos(n*x)/n^2,n,1,\xE2\x88\x9E)"}, F{"x", ",x,0,1", 0, 1, "1/2+sum(-sin(2*pi*n*x)/(pi*n),n,1,\xE2\x88\x9E)"},
             F{"sin(x)^2", ",x,-pi,pi", -P, P, "1/2-cos(2*x)/2"}, F{"abs(sin(x))", ",x,-pi,pi", -P, P, ""}, F{"cos(3x)+sin(8x)", ",x,-pi,pi", -P, P, "cos(3*x)+sin(8*x)"}, F{"piecewise(x<0,0,sin(x))", ",x,-pi,pi", -P, P, ""}, F{"piecewise(x<0,0,x)", ",x,-pi,pi", -P, P, ""}, F{"x^3", ",x,-pi,pi", -P, P, ""}, F{"x*sin(x)", ",x,-pi,pi", -P, P, ""}, F{"abs(x)", ",x,-2,2", -2, 2, ""}, F{"e^x", ",x,-pi,pi", -P, P, ""}, F{"1", ",x,-pi,pi", -P, P, "1"}, F{"x*(pi-x)", ",x,0,pi", 0, P, ""}, F{"abs(cos(x))", ",x,-pi,pi", -P, P, ""}, F{"piecewise(x<1,1,0)", ",x,0,2", 0, 2, ""}}) {
        const std::string command = std::string("fourier(") + c.f + c.args + ")";
        const Result r = calc(command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) || r.details.size() != 3 ? std::string("atteso ") + c.want : "";
        const E f = parse(c.f);
        if (bad.empty() && !close(value(parseStored(r.details[0].text), Env{}), coefficient(f, c.a, c.b, 0, true), 1e-6)) bad = "a0";
        for (int n = 1; n <= 9 && bad.empty(); ++n) for (int i : {1, 2}) {
            const std::string name = std::string(i == 1 ? "a" : "b") + std::to_string(n) + "=";
            const double want = coefficient(f, c.a, c.b, n, i == 1);
            double got = at(parseStored(r.details[static_cast<std::size_t>(i)].text), "n", n);
            for (const std::string& s : r.notes) if (const auto p = s.find(name); p != std::string::npos) { std::string v = s.substr(p + name.size()); if (const auto q = v.find(','); q != std::string::npos) v.resize(q); got = value(parse(v), Env{}); }
            if (r.details[static_cast<std::size_t>(i)].title.find("n\xE2\x89\xA5") != std::string::npos && n == 1 && !std::isfinite(got)) continue;
            if (!close(got, want, 1e-6)) bad = name + " vale " + std::to_string(want) + ", non " + std::to_string(got);
        }
        if (bad.empty()) bad = explained(command, r);
        truth("CA-91", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-91", "fourier(1/x,x,-pi,pi)", "", RS::Refused);
    says("CA-91", "fourier(x,x,1,0)", "Argument ERROR", RS::Error);
    says("CA-91", "fourier(a*x,x,-pi,pi)", "Serie di Fourier con parametri", RS::Refused);
    says("CA-91", "fourier(ln(x),x,1,2)", "Nessuna primitiva", RS::Refused);
    g_options.angle = AngleUnit::Degree;
    says("CA-91", "fourier(x)", "Serie di Fourier: serve Angle Rad", RS::Refused);
    g_options.angle = AngleUnit::Radian;
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    character();
    powers();
    fourier();
    Engine::close();
    std::printf("  pila %zu B\n", g_stack);
    return testutil::finish("cas_series_test");
}
