// CAS (v1.35.0): CA-83…CA-87 (piu' variabili) e CA-88 (sistemi polinomiali di 3 o piu' equazioni).
// Prove con i numeri scritte qui: differenze per le derivate, valori vicini per massimi, minimi e selle,
// valori lungo il vincolo, quadrature annidate, cammini per i limiti. Con "-" legge comandi da stdin.
#include "cas_case.hpp"
using namespace cascase;

namespace {
double at(const E& f, const std::vector<std::string>& v, const std::vector<double>& p) { Env e; for (std::size_t i = 0; i < v.size(); ++i) e.set(v[i], p[i]); return value(f, e); }
double partial(const E& f, const std::vector<std::string>& v, std::vector<double> p, std::size_t i) { const double h = 1e-4, x = p[i]; p[i] = x + h; const double a = at(f, v, p); p[i] = x - h; const double b = at(f, v, p); p[i] = x + 2 * h; const double c = at(f, v, p); p[i] = x - 2 * h; const double d = at(f, v, p); return (8 * (a - b) - (c - d)) / (12 * h); }
double second(const E& f, const std::vector<std::string>& v, std::vector<double> p, std::size_t i, std::size_t j) { const double h = 2e-3, x = p[j]; p[j] = x + h; const double a = partial(f, v, p, i); p[j] = x - h; return (a - partial(f, v, p, i)) / (2 * h); }
const std::vector<std::vector<double>> kPoints = {{0.73, 1.31, 0.57}, {1.61, 0.42, 1.18}, {2.2, 0.9, 0.35}};
std::vector<E> fieldOf(const E& e) { std::vector<E> v; if (e->op != Op::List) return {e}; for (const E& a : e->args) { if (a->op == Op::List) v.insert(v.end(), a->args.begin(), a->args.end()); else v.push_back(a); } return v; }
std::string explained(const std::string& command, const Result& direct) {
    const Result r = calc("steps(" + command + ")");
    if (r.text != direct.text || r.message != direct.message) return "steps cambia il risultato: " + show(r);
    if (r.details.size() < 2) return "passaggi mancanti: " + show(r);
    if (!r.text.empty() && r.details.back().text != r.text) return "l'ultima riga non e' il risultato: " + show(r);
    return {};
}
struct D { const char* command; const char* want; std::vector<std::string> v; };
void operators() {
    const D list[] = {
        {"gradient(x^2*y)", "[[2*x*y,x^2]]", {"x", "y"}}, {"gradient(x*y*z)", "[[y*z,x*z,x*y]]", {"x", "y", "z"}}, {"gradient(sin(x*y))", "", {"x", "y"}}, {"gradient(e^(x+y^2))", "", {"x", "y"}}, {"gradient(x^2+k*y,{x,y})", "[[2*x,k]]", {"x", "y"}}, {"gradient(ln(x^2+y^2))", "", {"x", "y"}}, {"gradient(sqrt(x*y))", "", {"x", "y"}},
        {"hessian(x^2*y)", "[[2*y,2*x][2*x,0]]", {"x", "y"}}, {"hessian(x^3+y^3-3x*y)", "[[6*x,-3][-3,6*y]]", {"x", "y"}}, {"hessian(e^(x*y))", "", {"x", "y"}}, {"hessian(x*y*z)", "[[0,z,y][z,0,x][y,x,0]]", {"x", "y", "z"}}, {"hessian(sin(x)+cos(y))", "", {"x", "y"}},
        {"jacobian({x^2*y,x+y})", "[[2*x*y,x^2][1,1]]", {"x", "y"}}, {"jacobian({x*cos(y),x*sin(y)})", "[[cos(y),-x*sin(y)][sin(y),x*cos(y)]]", {"x", "y"}}, {"jacobian({x+y+z,x*y*z})", "", {"x", "y", "z"}}, {"jacobian({x^2,y^2,x*y})", "", {"x", "y"}},
        {"diverg({x^2,y,z})", "2*x+2", {"x", "y", "z"}}, {"diverg({x*y,y*z,z*x})", "y+z+x", {"x", "y", "z"}}, {"diverg({sin(x),cos(y)})", "", {"x", "y"}}, {"diverg({x,-y})", "0", {"x", "y"}},
        {"curl({y,-x,0})", "[[0,0,-2]]", {"x", "y", "z"}}, {"curl({x,y,z})", "[[0,0,0]]", {"x", "y", "z"}}, {"curl({y*z,x*z,x*y})", "[[0,0,0]]", {"x", "y", "z"}}, {"curl({z^2,x^2,y^2})", "[[2*y,2*z,2*x]]", {"x", "y", "z"}}, {"curl({-y,x})", "2", {"x", "y"}}};
    for (const D& c : list) {
        const Result r = calc(c.command);
        std::string bad;
        const E call = parse(c.command), f = call->args[0];
        if (r.state != RS::Value || (*c.want && r.text != c.want)) bad = std::string("atteso ") + c.want;
        else for (const auto& p : kPoints) {
            const std::vector<E> F = fieldOf(f), R = fieldOf(parseStored(r.text));
            const std::size_t n = c.v.size();
            std::vector<double> want;
            const std::string& name = call->text;
            if (name == "gradient") for (std::size_t i = 0; i < n; ++i) want.push_back(partial(f, c.v, p, i));
            if (name == "hessian") for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) want.push_back(second(f, c.v, p, i, j));
            if (name == "jacobian") for (const E& g : F) for (std::size_t j = 0; j < n; ++j) want.push_back(partial(g, c.v, p, j));
            if (name == "diverg") { double s = 0; for (std::size_t i = 0; i < n; ++i) s += partial(F[i], c.v, p, i); want.push_back(s); }
            if (name == "curl" && n == 2) want.push_back(partial(F[1], c.v, p, 0) - partial(F[0], c.v, p, 1));
            if (name == "curl" && n == 3) for (std::size_t i = 0; i < 3; ++i) want.push_back(partial(F[(i + 2) % 3], c.v, p, (i + 1) % 3) - partial(F[(i + 1) % 3], c.v, p, (i + 2) % 3));
            if (want.size() != R.size()) bad = "componenti";
            for (std::size_t i = 0; i < want.size() && bad.empty(); ++i) { Env e; for (std::size_t k = 0; k < n; ++k) e.set(c.v[k], p[k]); if (contains(f, Op::Var, "k")) break; if (!close(value(R[i], e), want[i], 1e-5)) bad = "componente " + std::to_string(i) + ": " + std::to_string(want[i]); }
        }
        if (bad.empty()) bad = explained(c.command, r);
        truth("CA-83", c.command, bad.empty(), bad + "\n    " + show(r));
    }
    struct T { const char* command; const char* f; const char* want; double x, y; };
    for (const T& c : {T{"tangent(x^2+y^2,{1,2})", "x^2+y^2", "z=2*x+4*y-5", 1, 2}, T{"tangent(x*y,{x,y},{3,-1})", "x*y", "z=3*y-x+3", 3, -1}, T{"tangent(sqrt(9-x^2-y^2),{1,2})", "sqrt(9-x^2-y^2)", "", 1, 2}, T{"tangent(e^(x*y),{0,1})", "e^(x*y)", "z=x+1", 0, 1}, T{"tangent(ln(x+y),{1,0})", "ln(x+y)", "z=x+y-1", 1, 0}}) {
        const Result r = calc(c.command);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) ? std::string("atteso ") + c.want : "";
        if (bad.empty()) {
            const E z = parseStored(r.text)->args[1], f = parse(c.f);
            const std::vector<std::string> v{"x", "y"};
            const std::vector<double> p{c.x, c.y};
            if (!close(at(z, v, p), at(f, v, p)) || !close(partial(z, v, p, 0), partial(f, v, p, 0), 1e-6) || !close(partial(z, v, p, 1), partial(f, v, p, 1), 1e-6)) bad = "non tangente";
        }
        if (bad.empty()) bad = explained(c.command, r);
        truth("CA-83", c.command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-83", "tangent(sqrt(x),{x,y},{-1,0})", "La funzione non esiste nel punto");
    says("CA-83", "tangent(abs(x)+y,{0,0})", "La funzione non \xC3\xA8 derivabile nel punto");
    says("CA-83", "curl({x,y,z,1})", "Dimension ERROR", RS::Error);
    says("CA-83", "diverg({x,y,z},{x,y})", "Dimension ERROR", RS::Error);
}

// CA-84. want: il limite, oppure "no" (due cammini), oppure "?" (non deciso)
void twoVariableLimits() {
    struct L { const char* f; const char* point; const char* want; };
    const L list[] = {{"x*y/(x^2+y^2)", "0,0", "no"}, {"x^2*y/(x^2+y^2)", "0,0", "0"}, {"x^2*y/(x^4+y^2)", "0,0", "no"}, {"sin(x^2+y^2)/(x^2+y^2)", "0,0", "1"}, {"1/(x^2+y^2)", "0,0", "\xE2\x88\x9E"}, {"sin(x*y)/x", "0,2", "2"}, {"(x^2-y^2)/(x^2+y^2)", "0,0", "no"}, {"x^2/(x-y)", "0,0", "no"}, {"x*y^3/(x^2+y^4)", "0,0", "0"}, {"x+y", "1,2", "3"},
                      {"x*y/sqrt(x^2+y^2)", "0,0", "0"}, {"(e^(x*y)-1)/(x^2+y^2)", "0,0", "no"}, {"x^3/(x^2+y^2)", "0,0", "0"}, {"(1-cos(x*y))/(x^2*y^2)", "0,0", "1/2"}, {"ln(1+x^2*y)/(x^2+y^2)", "0,0", "0"}, {"x*sin(1/y)", "0,0", "0"}, {"(x^3-y^3)/(x-y)", "0,0", "0"}, {"x*y^2/(x^2+y^4)", "0,0", "no"}, {"(x-1)*(y-2)/((x-1)^2+(y-2)^2)", "1,2", "no"},
                      {"(x-1)^2*(y-2)/((x-1)^2+(y-2)^2)", "1,2", "0"}, {"-1/(x^2+y^2)", "0,0", "-\xE2\x88\x9E"}, {"(x^2+y^2)*ln(x^2+y^2)", "0,0", "0"}, {"x/y", "0,0", "no"}, {"e^(-1/(x^2+y^2))", "0,0", "0"}, {"(x^4+y^4)/(x^2+y^2)", "0,0", "0"}, {"sin(x)*sin(y)/(x*y)", "0,0", "1"}};
    int decided = 0;
    for (const L& c : list) {
        const std::string command = std::string("limit2(") + c.f + ",x,y," + c.point + ")";
        const Result r = calc(command);
        const E f = parse(c.f), p = parse(std::string("{") + c.point + "}");
        const double a = value(p->args[0], Env{}), b = value(p->args[1], Env{});
        std::string bad;
        if (!std::strcmp(c.want, "no")) {
            if (r.message.find("Il limite non esiste") != 0) bad = "atteso che non esista";
        } else if (r.state == RS::Refused) { if (std::strcmp(c.want, "?")) bad = "non deciso"; }
        else if (r.text != c.want) bad = std::string("atteso ") + c.want;
        else {
            ++decided;
            const double want = std::strstr(c.want, "\xE2\x88\x9E") ? (c.want[0] == '-' ? -1e300 : 1e300) : value(parse(c.want), Env{});
            for (int i = 0; i < 60; ++i) for (int q : {1, 2, 3}) {                   // raggi e parabole
                const double t = 1e-4, u = t * std::cos(0.1053 * i), w = q == 1 ? t * std::sin(0.1053 * i) : (i % 2 ? 1 : -1) * (0.2 + 0.05 * i) * std::pow(std::abs(u), q);
                Env e;
                e.set("x", a + u); e.set("y", b + w);
                const Value q_ = evaluate(f, e);
                if (!q_.ok() || q_.error > 1e-3 * (1 + std::abs(q_.real()))) continue;       // (1−cos t)/t²: troppe cifre perse
                const double v = q_.real();
                if (std::abs(want) > 1e200 ? v * (want > 0 ? 1 : -1) < 1e6 : std::abs(v - want) > 0.02) bad = "vicino al punto vale " + std::to_string(v);
            }
        }
        if (bad.empty() && r.state != RS::Refused) bad = explained(command, r);
        truth("CA-84", command, bad.empty(), bad + "\n    " + show(r));
    }
    CHECK(decided >= 14);
    says("CA-84", "limit2(x*y,x,y,a,0)", "Argument ERROR", RS::Error);
}

// I punti di un risultato: x=.. and y=.. or …
std::vector<std::vector<double>> pointsOf(const std::string& text) {
    std::vector<std::vector<double>> out;
    const std::function<void(const E&)> walk = [&](const E& e) { if (e->op == Op::Or) { for (const E& a : e->args) walk(a); return; } std::vector<double> p; const std::function<void(const E&)> put = [&](const E& q) { if (q->op == Op::And) { for (const E& a : q->args) put(a); return; } p.push_back(value(q->args[1], Env{})); }; put(e); out.push_back(p); };
    if (!text.empty()) walk(parseStored(text));
    return out;
}
void critical() {
    struct C { const char* f; std::vector<std::string> v; const char* kinds; };       // m minimo, M massimo, s sella, ? non classificato, nell'ordine dei punti
    const C list[] = {{"x^3+y^3-3x*y", {"x", "y"}, "sm"}, {"x^2+y^2", {"x", "y"}, "m"}, {"x^4+y^4-4x*y", {"x", "y"}, "msm"}, {"x*y*e^(-x^2-y^2)", {"x", "y"}, "MmsmM"}, {"x^2+y^2+z^2-x*y", {"x", "y", "z"}, "m"}, {"x^4+y^4", {"x", "y"}, "?"}, {"x^3-3x*y^2", {"x", "y"}, "s"}, {"-x^2-y^2+4x-6y", {"x", "y"}, "M"}, {"x^2-y^2", {"x", "y"}, "s"},
                      {"x^2+y^2+z^2+x*y*z", {"x", "y", "z"}, "ssmss"}, {"x^3+y^2-3x", {"x", "y"}, "sm"}, {"(x^2+y^2)*e^(-x)", {"x", "y"}, "ms"}, {"x^2*y+y^3-3y", {"x", "y"}, ""}, {"1/x+1/y+x*y", {"x", "y"}, "m"}, {"x^3-12x*y+8y^3", {"x", "y"}, "sm"}, {"ln(x^2+y^2+1)", {"x", "y"}, "m"}};
    for (const C& c : list) {
        const std::string command = std::string("critical(") + c.f + ")";
        const Result r = calc(command);
        const E f = parse(c.f);
        const auto points = pointsOf(r.text);
        std::string bad, kinds;
        if (r.state != RS::Value) bad = r.message;
        for (std::size_t k = 0; k < points.size() && bad.empty(); ++k) {
            const auto& p = points[k];
            for (std::size_t i = 0; i < c.v.size(); ++i) if (std::abs(partial(f, c.v, p, i)) > 1e-6) bad = "gradiente non nullo nel punto " + std::to_string(k + 1);
            const std::string& title = r.details[k].title;
            const char kind = title.find("Minimo") == 0 ? 'm' : title.find("Massimo") == 0 ? 'M' : title.find("Punto di sella") == 0 ? 's' : '?';
            kinds += kind;
            int above = 0, below = 0;
            const double here = at(f, c.v, p);
            for (int i = 0; i < 400; ++i) { std::vector<double> q = p; double n = 0; std::vector<double> d; for (std::size_t j = 0; j < p.size(); ++j) { d.push_back(std::sin(1.7 * i + 2.3 * static_cast<double>(j) * (1 + 0.1 * i))); n += d[j] * d[j]; } for (std::size_t j = 0; j < p.size(); ++j) q[j] += 0.02 * d[j] / std::sqrt(n); const double v = at(f, c.v, q) - here; if (v > 1e-12) ++above; if (v < -1e-12) ++below; }
            if ((kind == 'm' && below) || (kind == 'M' && above) || (kind == 's' && !(above && below))) bad = title + ": valori vicini " + std::to_string(above) + " maggiori, " + std::to_string(below) + " minori";
        }
        if (bad.empty() && *c.kinds && kinds != c.kinds) bad = "tipi " + kinds + ", attesi " + c.kinds;
        if (bad.empty()) bad = explained(command, r);
        truth("CA-85", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-85", "critical(x+y)", "Nessun punto critico");
    says("CA-85", "critical(x^2-2x*y+y^2)", "Punti critici: tutti quelli della curva x-y=0");
    says("CA-85", "critical(sin(x)*sin(y))", "Punti critici: le derivate non sono polinomi", RS::Refused);
    says("CA-85", "critical(a*x^2+y^2,{x,y})", "Punti critici con parametri", RS::Refused);
}
void lagrange() {
    struct G { const char* f; const char* g; std::vector<std::string> v; double low, high; };       // NaN: vincolo illimitato
    const double no = std::nan("");
    const G list[] = {{"x+y", "x^2+y^2=1", {"x", "y"}, -std::sqrt(2.0), std::sqrt(2.0)}, {"x*y", "x+y=4", {"x", "y"}, no, no}, {"x+y+z", "x^2+y^2+z^2=3", {"x", "y", "z"}, -3, 3}, {"x*y", "x^2+y^2=8", {"x", "y"}, -4, 4}, {"x^2+y^2", "x^2/4+y^2=1", {"x", "y"}, 1, 4}, {"x*y*z", "x+y+z=3", {"x", "y", "z"}, no, no}, {"x^2*y", "x^2+y^2=3", {"x", "y"}, -2, 2},
                      {"x^2+y^2", "x+2y=5", {"x", "y"}, no, no}, {"3x+4y", "x^2+y^2=25", {"x", "y"}, -25, 25}, {"x^2-y^2", "x^2+y^2=1", {"x", "y"}, -1, 1}, {"x*y", "x^2+4y^2=8", {"x", "y"}, -2, 2}, {"x+2y+2z", "x^2+y^2+z^2=9", {"x", "y", "z"}, -9, 9}, {"x", "x^2+x*y+y^2=3", {"x", "y"}, -2, 2}, {"x^2+y^2", "x*y=1", {"x", "y"}, no, no}, {"y", "y^2-x^3=0", {"x", "y"}, no, no}};
    for (const G& c : list) {
        const std::string command = std::string("lagrange(") + c.f + "," + c.g + ")";
        const Result r = calc(command);
        const E f = parse(c.f), g = parse(c.g), G_ = sub(g->args[0], g->args[1]);
        std::string bad;
        if (r.state != RS::Value) bad = r.message;
        double lo = 1e300, hi = -1e300;
        for (const auto& p : pointsOf(r.text)) {
            if (std::abs(at(G_, c.v, p)) > 1e-9) bad = "vincolo non soddisfatto";
            std::vector<double> a, b;
            for (std::size_t i = 0; i < c.v.size(); ++i) { a.push_back(partial(f, c.v, p, i)); b.push_back(partial(G_, c.v, p, i)); }
            for (std::size_t i = 0; i < a.size(); ++i) for (std::size_t j = 0; j < i; ++j) if (std::abs(a[i] * b[j] - a[j] * b[i]) > 1e-5) bad = "gradienti non paralleli";
            lo = std::min(lo, at(f, c.v, p)); hi = std::max(hi, at(f, c.v, p));
        }
        const bool closed = std::none_of(r.notes.begin(), r.notes.end(), [](const std::string& n) { return n.find("vincolo illimitato") == 0; });
        if (bad.empty() && closed == std::isnan(c.low)) bad = "vincolo limitato o no?";
        if (bad.empty() && closed && (!close(lo, c.low) || !close(hi, c.high))) bad = "valori " + std::to_string(lo) + ", " + std::to_string(hi);
        if (bad.empty() && closed && (!std::any_of(r.details.begin(), r.details.end(), [](const Detail& d) { return d.title.find("Massimo assoluto") == 0; }) || !std::any_of(r.details.begin(), r.details.end(), [](const Detail& d) { return d.title.find("Minimo assoluto") == 0; }))) bad = "manca massimo o minimo";
        if (bad.empty()) bad = explained(command, r);
        truth("CA-86", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-86", "lagrange(x+y,x^2+y^2=-1)", "Nessun punto");
}

// Gauss-Legendre annidato, scritto qui
double nested(const E& f, const E& call, std::size_t k, Env& e, int nodes) {
    const E x = call->args[1 + 3 * k];
    const double a = value(call->args[2 + 3 * k], e), b = value(call->args[3 + 3 * k], e), h = (b - a) / nodes;
    static const double X[3] = {0, 0.7745966692414834, -0.7745966692414834}, W[3] = {8.0 / 9, 5.0 / 9, 5.0 / 9};
    double s = 0;
    for (int i = 0; i < nodes; ++i) for (int q = 0; q < 3; ++q) { e.set(x->text, a + h * (i + 0.5 + X[q] / 2)); s += W[q] * h / 2 * (k ? nested(f, call, k - 1, e, nodes) : value(f, e)); }
    return s;
}
void integrals() {
    struct I { const char* command; const char* want; };
    const I list[] = {{"int2(x*y,y,0,x,x,0,1)", "1/8"}, {"int2(e^(x+y),y,0,1,x,0,1)", "(e-1)^2"}, {"int2(x*e^(x*y),x,0,1,y,0,1)", "e-2"}, {"int3(x*y*z,z,0,1,y,0,1,x,0,1)", "1/8"}, {"int2(1/(x+y)^2,y,1,2,x,1,2)", "ln(9/8)"}, {"int3(z,z,0,1-x-y,y,0,1-x,x,0,1)", "1/24"}, {"int2(1,y,x^2,x,x,0,1)", "1/6"}, {"int2(x^2+y^2,y,0,2,x,-1,1)", ""}, {"int2(sin(x)*cos(y),y,0,pi/2,x,0,pi)", "2"},
                      {"int2(y,y,0,sqrt(1-x^2),x,-1,1)", "2/3"}, {"int2(r,r,0,2,t,0,2pi)", "4*pi"}, {"int2(x*y^2,x,0,y,y,0,3)", ""}, {"int3(1,z,0,2,y,0,3,x,0,4)", "24"}, {"int3(x+y+z,z,0,1,y,0,1,x,0,1)", "3/2"}, {"int2(e^(y^2),y,x,1,x,0,1)", ""}, {"int2(x/y,y,1,e,x,0,2)", "2"}, {"int2(sqrt(x+y),y,0,1,x,0,1)", ""}, {"int2(cos(x+y),y,0,pi/2,x,0,pi/2)", "0"}};
    for (const I& c : list) {
        const Result r = calc(c.command);
        const E call = parse(c.command);
        Env e;
        const double want = nested(call->args[0], call, call->text == "int2" ? 1 : 2, e, call->text == "int2" ? 60 : 14);
        std::string bad = r.state != RS::Value || (*c.want && r.text != c.want) ? std::string("atteso ") + c.want : close(value(parseStored(r.text), Env{}), want, 1e-5) ? "" : "quadratura " + std::to_string(want);
        if (bad.empty() && !hasNote(r, "valore numerico")) bad = explained(c.command, r);
        truth("CA-87", c.command, bad.empty(), bad + "\n    " + show(r));
    }
    CHECK(hasNote(calc("int2(e^(y^2),y,x,1,x,0,1)"), "valore numerico"));
    form("CA-87", "int2(a*x*y,y,0,1,x,0,1)", "a/4");
    says("CA-87", "int2(x*y,y,0,1,y,0,1)", "Argument ERROR", RS::Error);
    says("CA-87", "int2(x*y,y,0,1)", "Argument ERROR", RS::Error);
    says("CA-87", "int2(x*y,y,0,1,x,0,y)", "Argument ERROR", RS::Error);
}

// CA-88: ogni soluzione in ogni equazione; il numero atteso viene da chi ha scritto l'esercizio (SymPy)
void systems() {
    struct S { const char* equations; int count; const char* want; };
    const S list[] = {{"x+y+z=6,x*y*z=6,x+y=3", 2, "x=1 and y=2 and z=3 or x=2 and y=1 and z=3"}, {"x+y+z=6,x*y+y*z+z*x=11,x*y*z=6", 6, ""}, {"x^2+y^2+z^2=3,x+y+z=3,x*y*z=1", 1, "x=1 and y=1 and z=1"}, {"x*y=2,y*z=6,x*z=3", 2, ""}, {"x^2+y^2=5,x*y=2,x-y=1", 2, ""}, {"x^2+y=z,y^2+z=x,z^2+x=y", 1, "x=0 and y=0 and z=0"}, {"x+y=1,y+z=2,x*z=5", 2, ""}, {"x^3+y=1,y^3+z=1,z^3+x=1", 1, ""},
                      {"x^2-3x+2=0,x^2-1=0", 1, "x=1"}, {"x^2+y^2+z^2=14,x+y+z=6,x-y=-1", 2, ""}, {"x*y+z=5,x+y*z=7,x+y+z=6", 2, ""}, {"x^2=y,y^2=z,z=16", 2, ""}, {"x^2+y^2=1,y^2+z^2=1,x^2+z^2=1", 8, ""}, {"x+y+z+t=10,x*y=2,z*t=12,x+y=3", 4, ""}, {"x^2+y^2=25,x+y=7,x-y=1", 1, "x=4 and y=3"}, {"1/x+1/y+1/z=3,x=y,y=z", 1, "x=1 and y=1 and z=1"}, {"x^2-y*z=1,y^2-x*z=1,z^2-x*y=1", -1, ""}};
    for (const S& c : list) {
        const std::string command = std::string("system(") + c.equations + ")";
        const Result r = calc(command);
        std::string bad;
        if (c.count < 0) { if (r.state == RS::Value) bad = "infinite soluzioni non dette"; }
        else if (r.state != RS::Value || (*c.want && r.text != c.want)) bad = std::string("atteso ") + c.want;
        else {
            const E call = parse(command);
            int seen = 0;
            const std::function<void(const E&)> walk = [&](const E& e) {
                if (e->op == Op::Or) { for (const E& a : e->args) walk(a); return; }
                ++seen;
                Env env;
                const std::function<void(const E&)> put = [&](const E& q) { if (q->op == Op::And) { for (const E& a : q->args) put(a); return; } env.set(q->args[0]->text, value(q->args[1], Env{})); };
                put(e);
                for (const E& q : call->args) if (!close(value(q->args[0], env), value(q->args[1], env), 1e-7)) bad = "equazione non soddisfatta: " + text(q);
            };
            walk(parseStored(r.text));
            if (bad.empty() && seen != c.count) bad = std::to_string(seen) + " soluzioni, attese " + std::to_string(c.count);
        }
        truth("CA-88", command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-88", "system(x^2+y^2+z^2=1,x+y+z=5,x=y)", "Nessuna soluzione reale");
    says("CA-88", "system(x*y*z=1,x+y=2)", "Sistema non lineare con meno equazioni", RS::Refused);
    says("CA-88", "system(e^x+y=1,x+z=2,y=z)", "Sistema non lineare", RS::Refused);
    const Result s = calc("steps(system(x+y+z=6,x*y*z=6,x+y=3))");
    CHECK(s.details.size() > 5 && s.details.back().text == s.text);
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    operators();
    twoVariableLimits();
    critical();
    lagrange();
    integrals();
    systems();
    Engine::close();
    std::printf("  pila %zu B\n", g_stack);
    return testutil::finish("cas_multi_test");
}
