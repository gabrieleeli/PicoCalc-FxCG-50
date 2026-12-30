// CAS (v1.35.0): CA-77, CA-78, CA-93: equazioni differenziali. La forma attesa e, a parte, una prova con
// i numeri scritta qui: la derivata si fa con le differenze, una soluzione implicita si segue con la
// sua curva di livello. Per i passaggi: ogni integrale scritto si deriva, ogni radice si sostituisce.
// Con "-" legge comandi da stdin.
#include "cas_case.hpp"
using namespace cascase;

namespace {
struct Q { const char* command; const char* want; const char* note; const char* rule; };   // want "": solo i controlli
const Q kFirst[] = {
    // omogenee
    {"dsolve(y'=(x^2+y^2)/(x*y))", "y^2=x^2*(2*ln(abs(x))+C_1)", "omogenea", "Si pone y=u"}, {"dsolve(y'=(x+y)/(x-y))", "2*atan(y/x)-ln(x^2+y^2)=C_1", "omogenea", ""}, {"dsolve(y'=(x^2+y^2)/(2x*y))", "x^2-y^2=C_1*x", "omogenea", ""},
    {"dsolve(y'=y/x+e^(y/x))", "y=-x*ln(C_1-ln(abs(x)))", "omogenea", ""}, {"dsolve(x*y'=y+sqrt(x^2+y^2))", "", "per x>0", ""}, {"dsolve(y'=(y^2-x^2)/(2x*y))", "", "omogenea", ""}, {"dsolve(y'=(x+2y)/x)", "", "", ""}, {"dsolve(y'=y^2/(x*y-x^2))", "", "omogenea", ""}, {"dsolve(y'=(2x+y)/(x+2y))", "", "", ""}, {"dsolve(y'=(x-y)/(x+y))", "", "", ""},
    // Bernoulli
    {"dsolve(y'+y=x*y^2)", "y=1/(C_1*e^x+x+1)", "anche y=0", "Bernoulli"}, {"dsolve(y'-y/x=y^3)", "", "Bernoulli", "Fattore integrante"}, {"dsolve(y'+2y/x=x^2*y^2)", "y=1/(x^2*(C_1-x))", "Bernoulli", ""}, {"dsolve(y'=y+x*sqrt(y))", "y=(x-C_1*e^(x/2)+2)^2", "dove", ""}, {"dsolve(y'+y=e^x*y^2)", "", "Bernoulli", ""}, {"dsolve(y'-y=x*y^3)", "", "Bernoulli", ""},
    {"dsolve(x*y'+y=y^2*ln(x))", "", "Bernoulli", ""}, {"dsolve(y'+y=x/y)", "", "Bernoulli", ""},
    // esatte
    {"dsolve(2x*y+1+(x^2+2y)*y'=0)", "x^2*y+y^2+x=C_1", "esatta", "\xC3\x88 esatta"}, {"dsolve((2x+y)+(x+3y^2)*y'=0)", "y^3+x^2+x*y=C_1", "esatta", ""}, {"dsolve(y^2+1+(2x*y-1)*y'=0)", "x*y^2+x-y=C_1", "esatta", ""}, {"dsolve(y+(2x-y*e^y)*y'=0)", "", "esatta", "fattore integrante"},
    {"dsolve(e^y+(x*e^y+2y)*y'=0)", "x*e^y+y^2=C_1", "esatta", ""}, {"dsolve(cos(y)-(x*sin(y)-1)*y'=0)", "", "esatta", ""}, {"dsolve(3x^2*y+(x^3+1+y)*y'=0)", "", "", ""}, {"dsolve(2x+y^2+2x*y*y'=0)", "", "", ""}, {"dsolve((y*cos(x)+1)+(sin(x)+2y)*y'=0)", "", "esatta", ""},
    // come nella v1.34.0
    {"dsolve(y'=2y)", "y=C_1*e^(2*x)", "lineare", "Fattore integrante"}, {"dsolve(y'+y=x)", "", "lineare", "Fattore integrante"}, {"dsolve(y'+y/x=x^2)", "", "lineare", ""}, {"dsolve(y'=x*y^2)", "", "separabili", "Si dividono le variabili"}, {"dsolve(y'=e^(x-y))", "", "separabili", ""}, {"dsolve(y'=y*(1-y))", "", "separabili", ""}, {"dsolve(y'=cos(x))", "", "lineare", ""},
    {"dsolve(y'=(1+y^2)*x)", "", "separabili", ""}, {"dsolve(y'+2x*y=x)", "", "lineare", ""}, {"dsolve(y'=x/(y^2+1))", "", "separabili", ""}, {"dsolve(y'=(y^2+1)/(x^2+1))", "", "", ""}};
const Q kSecond[] = {
    {"dsolve(x^2*y''+x*y'-y=0)", "y=C_1*x+C_2/x", "Eulero", "Eulero: si cerca y=x^m"}, {"dsolve(x^2*y''-3x*y'+4y=0)", "y=C_1*x^2+C_2*x^2*ln(abs(x))", "Eulero", "Una radice doppia"}, {"dsolve(x^2*y''+x*y'+y=0)", "y=C_1*cos(ln(abs(x)))+C_2*sin(ln(abs(x)))", "Eulero", "Radici complesse"}, {"dsolve(x^2*y''-2y=x^3)", "y=C_1*x^2+x^3/4+C_2/x", "Eulero", "Variazione delle costanti"},
    {"dsolve(x^2*y''+4x*y'+2y=1/x)", "", "Eulero", ""}, {"dsolve(x^2*y''-x*y'+y=ln(x))", "", "Eulero", ""}, {"dsolve(2x^2*y''+3x*y'-y=0)", "", "per x>0", ""},
    {"dsolve(y''+y=tan(x))", "y=C_1*cos(x)+C_2*sin(x)-cos(x)*ln(abs(tan(x)+1/cos(x)))", "", "Variazione delle costanti"}, {"dsolve(y''+y=1/cos(x))", "", "", "wronskiano"}, {"dsolve(y''-2y'+y=e^x/x)", "", "", ""}, {"dsolve(y''+4y=1/sin(2x))", "", "", ""}, {"dsolve(y''-y=1/(1+e^x))", "", "", ""}, {"dsolve(y''+2y'+y=e^(-x)*ln(x))", "", "", ""},
    {"dsolve(y''+3y'+2y=x)", "", "costanti", "equazione caratteristica"}, {"dsolve(y''+y=0)", "", "costanti", ""}, {"dsolve(y''-4y'+4y=0)", "", "costanti", "Una radice doppia"}, {"dsolve(y''+2y'+5y=0)", "", "costanti", "Radici complesse"}, {"dsolve(y''-y=e^x)", "", "costanti", ""}, {"dsolve(y''+4y=sin(2x))", "", "costanti", ""}, {"dsolve(y''=x)", "", "", ""}};
struct I { const char* command; const char* equation; const char* want; double x0, y0, d0; };   // condizioni iniziali
const I kInitial[] = {
    {"dsolve(y'=(y^2-x^2)/(2x*y),1,2)", "y'=(y^2-x^2)/(2x*y)", "y=sqrt(5*x-x^2)", 1, 2, 0}, {"dsolve(y'+y=x*y^2,0,1)", "y'+y=x*y^2", "y=1/(x+1)", 0, 1, 0}, {"dsolve(y'=(x^2+y^2)/(x*y),1,1)", "y'=(x^2+y^2)/(x*y)", "", 1, 1, 0}, {"dsolve(y'=y+x*sqrt(y),0,1)", "y'=y+x*sqrt(y)", "", 0, 1, 0},
    {"dsolve(y'=2y,0,3)", "y'=2y", "y=3*e^(2*x)", 0, 3, 0}, {"dsolve(y'=y^2,0,1)", "y'=y^2", "y=1/(1-x)", 0, 1, 0}, {"dsolve(y'+y/x=x^2,1,0)", "y'+y/x=x^2", "", 1, 0, 0},
    {"dsolve(x^2*y''-2x*y'+2y=x,1,0,1)", "x^2*y''-2x*y'+2y=x", "", 1, 0, 1}, {"dsolve(y''+y=tan(x),0,1,0)", "y''+y=tan(x)", "", 0, 1, 0}, {"dsolve(y''+4y=0,0,1,2)", "y''+4y=0", "y=cos(2*x)+sin(2*x)", 0, 1, 2}, {"dsolve(x^2*y''+x*y'+y=0,1,2,3)", "x^2*y''+x*y'+y=0", "y=2*cos(ln(abs(x)))+3*sin(ln(abs(x)))", 1, 2, 3},
    {"dsolve(y''-3y'+2y=x,0,0,0)", "y''-3y'+2y=x", "", 0, 0, 0}};

// f(x, y, y', y'') del testo, con i numeri
double left(const E& equation, double x, double y, double d1, double d2, double* size = nullptr) {
    Env e;
    e.set("x", x); e.set("y", y); e.set("y'", d1); e.set("y''", d2);
    const double a = value(equation->args[0], e), b = value(equation->args[1], e);
    if (size) *size = 1 + std::abs(a) + std::abs(b) + std::abs(d1) + std::abs(d2);
    return a - b;
}
// y' dall'equazione: e' di 1° grado in y'
double slopeOf(const E& equation, double x, double y) { const double a = left(equation, x, y, 0, 0), b = left(equation, x, y, 1, 0); return -a / (b - a); }
// Un ramo esplicito y = s(x) con le costanti date soddisfa l'equazione?
std::string checkExplicit(const E& equation, const E& s, Env e, int order, int& judged) {
    const auto at = [&](double x) { Env w = e; w.set("x", x); return value(s, w); };
    for (double x : {0.4, 0.83, 1.31, 2.2, 3.1}) {
        const double h = 1e-3, y = at(x), a = at(x + h), b = at(x - h), c = at(x + 2 * h), d = at(x - 2 * h);
        if (std::isnan(y) || std::isnan(a) || std::isnan(b) || std::isnan(c) || std::isnan(d) || std::abs(y) > 1e4) continue;
        const double d1 = (8 * (a - b) - (c - d)) / (12 * h), d2 = (-c + 16 * a - 30 * y + 16 * b - d) / (12 * h * h);
        if (std::abs(d1) > 1e4 || std::abs(d2) > 1e5) continue;
        double size = 1;
        const double r = left(equation, x, y, d1, d2, &size);
        if (std::isnan(r)) continue;
        if (std::abs(r) > 1e-4 * size) return "in x=" + std::to_string(x) + " resta " + std::to_string(r);
        ++judged;
    }
    (void)order;
    return {};
}
// F(x,y) = G(x,y,C): per un punto a caso si trova C, si va avanti lungo la curva e si guarda la pendenza.
std::string checkImplicit(const E& equation, const E& relation, int& judged) {
    const E f = sub(relation->args[0], relation->args[1]);
    for (const auto& [x, y] : {std::pair{0.8, 1.7}, std::pair{1.4, 0.6}, std::pair{2.1, 2.9}, std::pair{0.6, 0.35}, std::pair{1.7, -1.1}, std::pair{0.3, 0.9}, std::pair{0.2, 1.4}, std::pair{1.1, 1.05}, std::pair{2.7, 0.8}, std::pair{0.5, 2.2}}) {
        Env e;
        e.set("x", x); e.set("y", y);
        const auto c = [&](double k) { Env w = e; w.set("C_1", k); return value(f, w); };
        const double c0 = c(0), c1 = c(1);
        if (std::isnan(c0) || std::isnan(c1) || c0 == c1) continue;
        double k = -c0 / (c1 - c0);                       // la costante entra in modo lineare…
        if (std::abs(c(k)) > 1e-7 * (1 + std::abs(c0))) {  // …o quasi: secante
            Env w = e;
            const auto r = findRoots(f, "C_1", -80, 80, w, 1600);
            if (r.empty()) continue;
            k = r[0];
        }
        const double h = 1e-5;
        const auto F = [&](double u, double v) { Env w; w.set("x", u); w.set("y", v); w.set("C_1", k); return value(f, w); };
        const double fx = (F(x + h, y) - F(x - h, y)) / (2 * h), fy = (F(x, y + h) - F(x, y - h)) / (2 * h), want = slopeOf(equation, x, y), got = -fx / fy;
        if (std::isnan(fx) || std::isnan(fy) || std::isnan(want) || std::abs(fy) < 1e-7) continue;
        if (!close(got, want, 1e-5)) return "in (" + std::to_string(x) + "," + std::to_string(y) + ") pendenza " + std::to_string(got) + " e non " + std::to_string(want);
        ++judged;
    }
    return {};
}
std::string checkSolution(const E& equation, const Result& r, int order) {
    if (r.state != RS::Value) return r.message;
    const E result = parseStored(r.text);
    int judged = 0;
    const std::function<std::string(const E&)> each = [&](const E& s) -> std::string {
        if (s->op == Op::Or) { for (const E& a : s->args) if (const std::string b = each(a); !b.empty()) return b; return {}; }
        if (s->args[0]->op == Op::Var && s->args[0]->text == "y") {
            // «dove …≥0»: √y = z chiede z non negativa, cioe' C grande
            for (double c : hasNote(r, "dove ") ? std::vector<double>{5.5, 9} : std::vector<double>{0.7, -1.3, 2.4, 5.5}) { Env e; e.set("C_1", c); e.set("C_2", 0.9 - c / 2); if (const std::string b = checkExplicit(equation, s->args[1], e, order, judged); !b.empty()) return b; }
            return {};
        }
        return checkImplicit(equation, s, judged);
    };
    const std::string bad = each(result);
    return !bad.empty() ? bad : judged < 2 ? "troppo pochi punti: " + std::to_string(judged) : "";
}
// I passaggi: integrali derivati, equazioni caratteristiche con le loro radici, ultima riga = risultato.
std::string checkSteps(const std::string& command, const Result& direct, const char* rule) {
    const Result r = calc("steps(" + command + ")");
    if (r.text != direct.text) return "steps cambia il risultato: " + show(r);
    if (r.details.size() < 3) return "passaggi mancanti: " + show(r);
    if (*rule && std::none_of(r.details.begin(), r.details.end(), [&](const Detail& d) { return (d.title + d.note).find(rule) != std::string::npos; })) return std::string("manca la regola «") + rule + "»" + show(r);
    if (r.details.back().text != r.text) return "l'ultima riga non e' il risultato: " + show(r);
    E characteristic;
    for (const Detail& d : r.details) {
        if (d.text.empty()) continue;
        const E e = parseStored(d.text);
        const std::string where = d.title + ": " + d.text;
        if (d.title.find("si cerca") != std::string::npos) characteristic = e->args[0];
        if (characteristic && d.title.find("radic") != std::string::npos && d.title.find("compless") == std::string::npos) {
            const std::function<bool(const E&)> root = [&](const E& q) -> bool { if (q->op == Op::Or) return std::all_of(q->args.begin(), q->args.end(), root); Env w; w.set(q->args[0]->text, value(q->args[1], Env{})); return std::abs(value(characteristic, w)) < 1e-9; };
            if (!root(e)) return where;
        }
        if (e->op != Op::Rel || !isFn(e->args[0], "int") || isFn(e->args[1], "int")) continue;
        const E f = e->args[0]->args[0], p = e->args[1];
        const std::string v = e->args[0]->args[1]->text;
        int seen = 0;
        for (double x : {0.37, 0.83, 1.41, 2.3}) {
            const double h = 1e-4;
            Env a, b, c;
            for (Env* w : {&a, &b, &c}) { w->set("y", 0.77); w->set("x", 0.77); }     // l'altra variabile sta ferma
            a.set(v, x); b.set(v, x + h); c.set(v, x - h);
            const double want = value(f, a), got = (value(p, b) - value(p, c)) / (2 * h);
            if (std::isnan(want) || std::isnan(got)) continue;
            if (!close(want, got, 1e-5)) return where + " in " + std::to_string(x);
            ++seen;
        }
        if (!seen) return where + ": nessun punto";
    }
    return {};
}
E equationOf(const std::string& command) { return parse(command)->args[0]; }

void single() {
    int steps = 0, total = 0;
    for (const auto& [list, count, order] : {std::tuple{kFirst, std::size(kFirst), 1}, std::tuple{kSecond, std::size(kSecond), 2}})
        for (std::size_t i = 0; i < count; ++i) {
            const Q& q = list[i];
            const Result r = calc(q.command);
            std::string bad = checkSolution(equationOf(q.command), r, order);
            if (bad.empty() && *q.want && r.text != q.want) bad = std::string("atteso ") + q.want;
            if (bad.empty() && *q.note && !hasNote(r, q.note)) bad = std::string("manca la nota ") + q.note;
            if (bad.empty()) bad = checkSteps(q.command, r, q.rule);
            steps += bad.empty();
            ++total;
            truth("CA-77", q.command, bad.empty(), bad + "\n    " + show(r));
        }
    std::printf("  equazioni con i passaggi: %d su %d\n", steps, total);
    for (const I& q : kInitial) {
        const Result r = calc(q.command);
        const E equation = parse(q.equation);
        const int order = contains(equation, Op::Var, "y''") ? 2 : 1;
        std::string bad = checkSolution(equation, r, order);
        if (bad.empty() && *q.want && r.text != q.want) bad = std::string("atteso ") + q.want;
        if (bad.empty()) {
            const E s = parseStored(r.text);
            if (s->args[0]->op != Op::Var || contains(s, Op::Var, "C_1")) bad = "non esplicita";
            else {
                const auto at = [&](double x) { Env e; e.set("x", x); return value(s->args[1], e); };
                const double h = 1e-5;
                if (!close(at(q.x0), q.y0, 1e-9)) bad = "y(x0)";
                else if (order == 2 && !close((at(q.x0 + h) - at(q.x0 - h)) / (2 * h), q.d0, 1e-6)) bad = "y'(x0)";
            }
        }
        if (bad.empty()) bad = checkSteps(q.command, r, "Condizion");
        truth("CA-77 iniziali", q.command, bad.empty(), bad + "\n    " + show(r));
    }
    // soluzioni perse, casi senza strada
    CHECK(hasNote(calc("dsolve(y'=y*(1-y))"), "anche y=0") || calc("dsolve(y'=y*(1-y))").text.find("or") != std::string::npos);
    CHECK(!hasNote(calc("dsolve(y'=(x^2+y^2)/(2x*y))"), "anche"));          // x²−y²=C·x con C=0 le comprende
    says("CA-77", "dsolve(y'=x+y^2)", "Equazione differenziale non disponibile", RS::Refused);
    says("CA-77", "dsolve(y''+x*y=0)", "Equazione differenziale non disponibile", RS::Refused);
    says("CA-77", "dsolve(y''=y^2)", "Equazione differenziale non disponibile", RS::Refused);
    says("CA-77", "dsolve(y'=sin(x*y))", "Equazione differenziale non disponibile", RS::Refused);
    CHECK(calc("dsolve(y'+y=x*y^2,0)").state == RS::Error && calc("dsolve(y+x=1)").state == RS::Error);
}

struct Sys { const char* command; const char* want; const char* rule; };
const Sys kSystems[] = {
    {"dsolve(x'=x+2y,y'=2x+y)", "x=C_1*e^(-t)+C_2*e^(3*t) and y=C_2*e^(3*t)-C_1*e^(-t)", "Due autovalori reali"}, {"dsolve(x'=-y,y'=x)", "", "Autovalori complessi"}, {"dsolve(x'=2x+y,y'=-x+4y)", "", "vettore generalizzato"}, {"dsolve(x'=3x,y'=3y)", "x=C_1*e^(3*t) and y=C_2*e^(3*t)", ""},
    {"dsolve(x'=x+y+e^t,y'=4x+y)", "", "Variazione delle costanti"}, {"dsolve(x'=y,y'=-x+t)", "", "Variazione"}, {"dsolve(x'=2x-y,y'=x+2y)", "", ""}, {"dsolve(x'=-3x+y,y'=x-3y)", "", ""}, {"dsolve(x'=y,y'=-2x-3y)", "", ""}, {"dsolve(x'=4x-y,y'=x+2y)", "", ""}, {"dsolve(x'-y=0,y'+x=1)", "", ""}, {"dsolve(x'=x,y'=x+y)", "", ""},
    {"dsolve(x'=5x,y'=2y)", "", ""}, {"dsolve(x'+y'=x,x'-y'=y)", "", ""}, {"dsolve(x'=0*x+y,y'=0*x)", "", ""}, {"dsolve(x'=x-2y,y'=x-y)", "", ""}, {"dsolve(x'=y,y'=-x,0,1,0)", "x=cos(t) and y=-sin(t)", "Condizioni iniziali"}, {"dsolve(x'=x+2y,y'=2x+y,0,1,3)", "", "Condizioni iniziali"}, {"dsolve(x'=x+y+e^t,y'=4x+y,0,0,0)", "", ""}};
void systems() {
    for (const Sys& q : kSystems) {
        const Result r = calc(q.command);
        std::string bad;
        if (r.state != RS::Value || (*q.want && r.text != q.want)) bad = std::string("atteso ") + q.want;
        else {
            const E result = parseStored(r.text), call = parse(q.command);
            int judged = 0;
            for (double c : {0.7, -1.9}) for (double t : {-0.4, 0.3, 1.1}) {
                const auto at = [&](std::size_t k, double u) { Env e; e.set("t", u); e.set("C_1", c); e.set("C_2", 1.1 + c); return value(result->args[k]->args[1], e); };
                const double h = 1e-4;
                Env e;
                e.set("t", t); e.set("x", at(0, t)); e.set("y", at(1, t)); e.set("x'", (at(0, t + h) - at(0, t - h)) / (2 * h)); e.set("y'", (at(1, t + h) - at(1, t - h)) / (2 * h));
                for (std::size_t k : {0u, 1u}) { const double a = value(call->args[k]->args[0], e), b = value(call->args[k]->args[1], e); if (!close(a, b, 1e-5)) bad = "equazione " + std::to_string(k + 1) + ": " + std::to_string(a) + " e " + std::to_string(b); ++judged; }
            }
            if (!judged) bad = "nessun punto";
            if (call->args.size() == 5 && bad.empty()) { Env e; e.set("t", value(call->args[2], Env{})); for (std::size_t k : {0u, 1u}) if (!close(value(result->args[k]->args[1], e), value(call->args[3 + k], Env{}), 1e-9)) bad = "condizioni iniziali"; if (contains(result, Op::Var, "C_1")) bad = "resta C_1"; }
            if (bad.empty()) bad = checkSteps(q.command, r, q.rule);
        }
        truth("CA-78", q.command, bad.empty(), bad + "\n    " + show(r));
    }
    says("CA-78", "dsolve(x'=x*y,y'=x)", "Sistema differenziale non disponibile", RS::Refused);
    says("CA-78", "dsolve(x'=t*x,y'=x)", "Sistema differenziale non disponibile", RS::Refused);
    form("CA-78", "dsolve(y'=2y-z,z'=y+2z,0,1,0)", "y=cos(x)*e^(2*x) and z=sin(x)*e^(2*x)");       // altre lettere: la variabile e' x
    CHECK(calc("dsolve(x'=x+y,x=1)").state == RS::Error);
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    single();
    systems();
    Engine::close();
    std::printf("  pila %zu B\n", g_stack);
    return testutil::finish("cas_ode_test");
}
