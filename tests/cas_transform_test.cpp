// CAS (v1.35.0): CA-92 (Laplace e inversa), CA-93 (equazioni con Laplace), CA-94 (Fourier).
// Prove scritte qui: Simpson della definizione, Runge-Kutta per le equazioni.
#include "cas_case.hpp"
using namespace cascase;

namespace {
std::string explained(const std::string& command, const Result& direct) {
    const Result r = calc("steps(" + command + ")");
    if (r.text != direct.text || r.message != direct.message) return "steps cambia il risultato: " + show(r);
    if (r.details.size() < 3) return "passaggi mancanti: " + show(r);
    if (!r.text.empty() && r.details.back().text != r.text) return "l'ultima riga non e' il risultato: " + show(r);
    return {};
}
// Regola del punto medio su panelli che finiscono nei multipli di 1/4: i salti stanno li'. u = t² vicino a 0 (radici).
double area(const std::function<double(double)>& f, double a, double b, int perUnit) {
    double s = 0;
    const int n = static_cast<int>(std::lround((b - a) * perUnit)) * 2;
    const double h = (b - a) / n, g = h / std::sqrt(3.0) / 2;
    for (int i = 0; i < n; ++i) { const double m = a + (i + 0.5) * h; s += h / 2 * (f(m - g) + f(m + g)); }
    return s;
}
double onLine(const E& f, const char* v, double x, double a = 0.8) { Env e; e.set(v, x); e.set("a", a); return value(f, e); }
double laplaceOf(const E& f, double s) {
    return area([&](double u) { return 2 * u * onLine(f, "t", u * u) * std::exp(-s * u * u); }, 0, 0.5, 400) + area([&](double t) { return onLine(f, "t", t) * std::exp(-s * t); }, 0.25, 40, 200);
}
void laplace() {
    struct L { const char* f; const char* want; const char* where; double from; };
    for (const L& c : {L{"sin(t)", "1/(s^2+1)", "per s>0", 0}, L{"cos(2t)", "s/(s^2+4)", "per s>0", 0}, L{"t^3*e^(2t)", "6/(s-2)^4", "per s>2", 2}, L{"e^(-t)*cos(3t)", "(s+1)/((s+1)^2+9)", "per s>-1", -1}, L{"t*sin(t)", "2*s/(s^2+1)^2", "per s>0", 0}, L{"sqrt(t)", "sqrt(pi)/(2*s^(3/2))", "per s>0", 0}, L{"1/sqrt(t)", "sqrt(pi)/sqrt(s)", "per s>0", 0}, L{"sin(t)^2", "", "per s>0", 0},
             L{"sinh(t)", "1/(s^2-1)", "per s>1", 1}, L{"piecewise(t<1,t,0)", "", "", 0}, L{"piecewise(t<2,0,1)", "e^(-2*s)/s", "per s>0", 0}, L{"abs(t-1)", "", "per s>0", 0}, L{"sin(t)/t", "", "per s>0", 0}, L{"sin(t+pi/3)", "", "per s>0", 0}, L{"2^t", "1/(s-ln(2))", "per s>ln(2)", 0.7}, L{"5", "5/s", "per s>0", 0}, L{"t^2+3t-1", "", "per s>0", 0}, L{"t*e^(-t)*sin(2t)", "", "per s>-1", -1}, L{"piecewise(t<1,0,t<3,2,t)", "", "per s>0", 0}, L{"0", "0", "", 0}, L{"cosh(2t)*t", "", "per s>2", 2}}) {
        const std::string command = std::string("laplace(") + c.f + ")";
        const Result r = calc(command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) ? std::string("atteso ") + c.want : *c.where && !hasNote(r, c.where) ? std::string("nota attesa ") + c.where : "";
        if (bad.empty()) for (double s : {0.9, 1.6, 2.7}) { const double want = laplaceOf(parse(c.f), c.from + s), got = onLine(parseStored(r.text), "s", c.from + s); if (!close(got, want, 1e-6)) bad = "s=" + std::to_string(c.from + s) + ": l'integrale vale " + std::to_string(want) + ", non " + std::to_string(got); }
        if (bad.empty() && std::strcmp(c.f, "0")) bad = explained(command, r);
        truth("CA-92", command, bad.empty(), bad + "\n    " + show(r));
    }
    form("CA-92", "laplace(sin(x))", "1/(s^2+1)");
    form("CA-92", "laplace(sin(a*t),t)", "a/(s^2+a^2)", "per s>0");
    form("CA-92", "laplace(e^(a*t),t)", "1/(s-a)", "per s>a");
    form("CA-92", "laplace(sin(x),x,p)", "1/(p^2+1)");
    says("CA-92", "laplace(1/t)", "La trasformata non esiste");
    says("CA-92", "laplace(e^(t^2))", "Trasformata di Laplace non disponibile", RS::Refused);
    says("CA-92", "laplace(ln(t))", "Trasformata di Laplace non disponibile", RS::Refused);
    says("CA-92", "laplace(abs(sin(t)))", "Trasformata: infiniti tratti", RS::Refused);
    says("CA-92", "laplace(s*t,t)", "Argument ERROR", RS::Error);
    g_options.angle = AngleUnit::Degree;
    says("CA-92", "laplace(sin(t))", "Trasformate: serve Angle Rad", RS::Refused);
    g_options.angle = AngleUnit::Radian;
}
void inverse() {
    struct I { const char* F; const char* want; double from; };
    for (const I& c : {I{"1/(s^2+1)", "sin(t)", 0}, I{"s/(s^2+9)", "cos(3*t)", 0}, I{"1/(s^2*(s+1))", "t+e^(-t)-1", 0}, I{"(s+3)/(s^2+2s+5)", "(cos(2*t)+sin(2*t))*e^(-t)", 0}, I{"e^(-2s)/s", "piecewise(t<2,0,1)", 0}, I{"e^(-s)/(s^2+1)", "piecewise(t<1,0,sin(t-1))", 0}, I{"1/(s^2+1)^2", "(sin(t)-t*cos(t))/2", 0}, I{"1/sqrt(s)", "1/(sqrt(pi)*sqrt(t))", 0}, I{"1/(s^3+1)", "", 0.5}, I{"1/(s^2-2)", "sqrt(2)*sinh(sqrt(2)*t)/2", 1.42}, I{"(1-e^(-s))/s^2", "piecewise(t<1,t,1)", 0}, I{"1/(s-3)^4", "t^3*e^(3*t)/6", 3}, I{"(2s+1)/(s^2+s-6)", "", 2}, I{"(e^(-s)-e^(-2s))/s", "piecewise(t<1,0,t<2,1,0)", 0}, I{"1/(s^2+2s-1)", "", 0.42}, I{"4/s^3+1/s", "", 0}}) {
        const std::string command = std::string("ilaplace(") + c.F + ")";
        const Result r = calc(command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) || !hasNote(r, "per t>0") ? std::string("atteso ") + c.want : "";
        if (bad.empty()) for (double s : {0.9, 1.6, 2.7}) { const double got = laplaceOf(parseStored(r.text), c.from + s), want = onLine(parse(c.F), "s", c.from + s); if (!close(got, want, 1e-6)) bad = "s=" + std::to_string(c.from + s) + ": la trasformata vale " + std::to_string(got) + ", non " + std::to_string(want); }
        if (bad.empty()) bad = explained(command, r);
        truth("CA-92", command, bad.empty(), bad + "\n    " + show(r));
    }
    form("CA-92", "ilaplace(1/(s^2+a^2),s)", "sin(a*t)/a", "con a\xE2\x89\xA0" "0");
    says("CA-92", "ilaplace(s)", "Non \xC3\xA8 la trasformata di una funzione");
    says("CA-92", "ilaplace(s/(s+1))", "Non \xC3\xA8 la trasformata di una funzione");
    says("CA-92", "ilaplace(e^(s)/s)", "Non \xC3\xA8 la trasformata di una funzione");
    says("CA-92", "ilaplace(1/(s^4+1))", "Trasformata inversa non disponibile", RS::Refused);
    says("CA-92", "ilaplace(ln(s)/s)", "Trasformata inversa non disponibile", RS::Refused);
    says("CA-92", "ilaplace(1/(s^2+a),s)", "Trasformata inversa: dipende dal segno di a", RS::Refused);
}
void equations() {
    // a·y″+b·y′+c·y = q: Runge-Kutta con passo 1/2000, i salti di q nei nodi
    struct Q { const char* command; double a, b, c; const char* q; double y0, y1; const char* want; };
    for (const Q& c : {Q{"lapsolve(y''+y=0,0,1)", 1, 0, 1, "0", 0, 1, "y=sin(x)"}, Q{"lapsolve(y'+2y=e^(-x),1)", 0, 1, 2, "e^(-t)", 1, 0, "y=e^(-x)"}, Q{"lapsolve(y''+3y'+2y=e^(-t),0,0)", 1, 3, 2, "e^(-t)", 0, 0, "y=t*e^(-t)-e^(-t)+e^(-2*t)"}, Q{"lapsolve(y''+4y=sin(2t),0,0)", 1, 0, 4, "sin(2t)", 0, 0, ""}, Q{"lapsolve(y''+y=piecewise(t<1,0,1),0,0)", 1, 0, 1, "piecewise(t<1,0,1)", 0, 0, "y=piecewise(t<1,0,1-cos(t-1))"}, Q{"lapsolve(y'+y=piecewise(t<1,1,0),0)", 0, 1, 1, "piecewise(t<1,1,0)", 0, 0, ""},
             Q{"lapsolve(y''-2y'+y=t,1,0)", 1, -2, 1, "t", 1, 0, ""}, Q{"lapsolve(2y''+8y=t,0,3)", 2, 0, 8, "t", 0, 3, ""}, Q{"lapsolve(y''+2y'+5y=1,0,0)", 1, 2, 5, "1", 0, 0, ""}, Q{"lapsolve(y'=t^2,4)", 0, 1, 0, "t^2", 4, 0, ""}, Q{"lapsolve(y''-y=e^t,1,1)", 1, 0, -1, "e^t", 1, 1, ""}, Q{"lapsolve(y''+y=abs(t-1),0,0)", 1, 0, 1, "abs(t-1)", 0, 0, ""}, Q{"dsolve(y''+y=piecewise(x<1,0,1),0,0,0)", 1, 0, 1, "piecewise(t<1,0,1)", 0, 0, "y=piecewise(x<1,0,1-cos(x-1))"}, Q{"dsolve(y'+y=abs(x-1),0,1)", 0, 1, 1, "abs(t-1)", 1, 0, ""}, Q{"lapsolve(y''+4y'+4y=piecewise(t<1,t,t<2,2-t,0),0,1)", 1, 4, 4, "piecewise(t<1,t,t<2,2-t,0)", 0, 1, ""}, Q{"lapsolve(x''+x=sin(t),2,0)", 1, 0, 1, "sin(t)", 2, 0, ""}}) {
        const Result r = calc(c.command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) ? std::string("atteso ") + c.want : "";
        if (bad.empty()) {
            const E y = parseStored(r.text)->args[1], q = parse(c.q);
            const auto at = [&](double t) { Env e; e.set("x", t); e.set("t", t); return value(y, e); };
            const auto Q_ = [&](double t) { return onLine(q, "t", t); };
            const double h = 1 / 2000.0;
            double t = 0, u = c.y0, v = c.y1;
            const auto slope = [&](double s, double p, double w, double& dp, double& dw) { if (c.a != 0) { dp = w; dw = (Q_(s) - c.b * w - c.c * p) / c.a; } else { dp = (Q_(s) - c.c * p) / c.b; dw = 0; } };
            for (int i = 1; i <= 6000 && bad.empty(); ++i) {
                double k1, l1, k2, l2, k3, l3, k4, l4;
                const double in = 1e-12;                    // q ai due lati del nodo
                slope(t + in, u, v, k1, l1); slope(t + h / 2, u + h / 2 * k1, v + h / 2 * l1, k2, l2); slope(t + h / 2, u + h / 2 * k2, v + h / 2 * l2, k3, l3); slope(t + h - in, u + h * k3, v + h * l3, k4, l4);
                u += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4); v += h / 6 * (l1 + 2 * l2 + 2 * l3 + l4); t = i * h;
                if (i % 700 == 0 && !close(at(t), u, 1e-7)) bad = "in t=" + std::to_string(t) + " Runge-Kutta da' " + std::to_string(u) + ", non " + std::to_string(at(t));
            }
        }
        if (bad.empty()) bad = explained(c.command, r);
        truth("CA-93", c.command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-93", "lapsolve(y''+y=tan(t),0,0)", "Trasformata di Laplace non disponibile", RS::Refused);
    says("CA-93", "lapsolve(x*y'+y=1,1)", "Con Laplace: solo equazioni lineari", RS::Refused);
    says("CA-93", "lapsolve(y''+y=0,1)", "Argument ERROR", RS::Error);
    says("CA-93", "lapsolve(x+1,1)", "Argument ERROR", RS::Error);
}
void fourier() {
    // slow: code che scendono piano, smorzate con e^(−(εx)²) e una tolleranza piu' larga
    struct F { const char* f; const char* want; bool slow; const char* note; };
    for (const F& c : {F{"e^(-x^2)", "sqrt(pi)*e^(-w^2/4)", false, ""}, F{"e^(-abs(x))", "2/(w^2+1)", false, ""}, F{"1/(x^2+1)", "pi*e^(-abs(w))", true, ""}, F{"x*e^(-x^2)", "", false, ""}, F{"piecewise(x<0,0,e^(-x))", "1/(i*w+1)", false, ""}, F{"piecewise(abs(x)<1,1,0)", "2*sin(w)/w", false, "in w=0 vale 2"}, F{"piecewise(abs(x)<1,1-abs(x),0)", "", false, "in w=0 vale 1"}, F{"sin(x)/x", "piecewise(abs(w)<1,pi,0)", true, "vale \xCF\x80/2"}, F{"x/(x^2+1)", "", true, "integrale improprio"}, F{"1/(x^2+1)^2", "", true, ""}, F{"1/(x^2+2x+5)", "", true, ""}, F{"e^(-(x-1)^2)", "", false, ""},
             F{"e^(-abs(x))*cos(3x)", "", false, ""}, F{"x*e^(-abs(x))", "", false, ""}, F{"piecewise(x<0,0,x*e^(-2x))", "", false, ""}, F{"sign(x)*e^(-abs(x))", "", false, ""}, F{"x^2*e^(-x^2/2)", "", false, ""}, F{"piecewise(x<0,0,x<2,1,0)", "", false, "in w=0 vale 2"}}) {
        const std::string command = std::string("ftransf(") + c.f + ")";
        const Result r = calc(command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) || !hasNote(r, "F(w)=") || (*c.note && !hasNote(r, c.note)) ? std::string("atteso ") + c.want + " " + c.note : "";
        const E f = parse(c.f);
        if (bad.empty()) for (double w : {0.55, 1.75, -2.6}) {
            Env e;
            e.complexNumbers = true;
            e.set("w", w);
            const Value got = evaluate(parseStored(r.text), e);
            const auto part = [&](bool cosine, double eps) { return area([&](double x) { return onLine(f, "x", x) * (cosine ? std::cos(w * x) : -std::sin(w * x)) * std::exp(-eps * eps * x * x); }, eps > 0 ? -6 / eps : -40, eps > 0 ? 6 / eps : 40, 40); };
            const auto want = [&](bool cosine) { return c.slow ? (4 * part(cosine, 0.05) - part(cosine, 0.1)) / 3 : part(cosine, 0); };
            const double re = want(true), im = want(false), t = c.slow ? 3e-3 : 1e-5;
            if (!got.ok() || std::abs(got.z.real() - re) > t * (1 + std::abs(re)) || std::abs(got.z.imag() - im) > t * (1 + std::abs(im))) bad = "w=" + std::to_string(w) + ": l'integrale vale " + std::to_string(re) + " + " + std::to_string(im) + "i";
        }
        if (bad.empty()) bad = explained(command, r);
        truth("CA-94", command, bad.empty(), bad + "\n    " + show(r));
    }
    form("CA-94", "ftransf(e^(-a*abs(x)),x)", "2*a/(a^2+w^2)", "con a>0");
    form("CA-94", "ftransf(e^(-a*x^2),x)", "sqrt(pi/a)*e^(-w^2/(4*a))", "con a>0");
    form("CA-94", "ftransf(1/(x^2+a^2),x)", "pi*e^(-a*abs(w))/a", "con a>0");
    for (const char* f : {"1", "sin(x)", "x^2", "e^x", "piecewise(x<0,0,1)", "1/x"}) says("CA-94", std::string("ftransf(") + f + ")", "La funzione non \xC3\xA8 integrabile", RS::Refused);
    says("CA-94", "ftransf(ln(x))", "Trasformata di Fourier non disponibile", RS::Refused);
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    laplace();
    inverse();
    equations();
    fourier();
    Engine::close();
    std::printf("  pila %zu B\n", g_stack);
    return testutil::finish("cas_transform_test");
}
