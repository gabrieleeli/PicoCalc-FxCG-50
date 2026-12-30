// CAS (v1.33.0): un caso per voce CA-01…CA-45 e gli esempi X1…X30 di PROGETTO_CAS.md §4.
// Il risultato si confronta prima per valore (stesso valore in piu' punti, o stesso insieme
// di soluzioni) e poi nella forma. Con "-" legge espressioni da stdin.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>

using namespace fx;
using namespace fx::cas;

namespace {
Memory g_memory;
Options g_options;
std::size_t g_stack = 0;
Result calc(const std::string& input, const std::string& variable = {}) {
    EvalTask task(input, g_memory, g_options, {}, variable);
    step::Budget budget;
    while (!task.step(budget)) {}
    g_stack = std::max(g_stack, task.stackPeak());
    return task.result();
}
std::string show(const Result& r) {
    std::string s;
    if (r.state == Result::State::Value) s = r.text + (r.primitive ? " + C" : "") + (r.approx.empty() ? "" : " \xE2\x89\x88 " + r.approx) + (r.decimal ? " (dec)" : "");
    else s = "<" + r.message + ">";
    for (const auto& n : r.notes) s += " | " + n;
    for (const auto& n : r.choices) s += " ?" + n;
    static const char* const kLink[] = {" ", "=", "<=>", "=>", ".", "-", "?"};
    for (const auto& d : r.details) s += "\n    " + std::string(kLink[static_cast<int>(d.link)]) + " " + d.title + ": " + d.text + (d.also.empty() ? "" : "  <=>  " + d.also) + (d.note.empty() ? "" : "  [" + d.note + "]");
    if (!r.plot.function.empty()) {
        s += "\n    plot " + r.plot.function + "  x " + std::to_string(r.plot.xmin) + ".." + std::to_string(r.plot.xmax) + "  y " + std::to_string(r.plot.ymin) + ".." + std::to_string(r.plot.ymax);
        for (const auto& k : r.plot.marks) s += "  " + std::to_string(k.kind) + "(" + std::to_string(k.x) + "," + std::to_string(k.y) + ")";
    }
    return s;
}

bool hasNote(const Result& r, const std::string& n) { return std::find(r.notes.begin(), r.notes.end(), n) != r.notes.end(); }
void fail(const std::string& what, const std::string& input, const Result& r, const std::string& expected) {
    testutil::report(false, what.c_str(), input.c_str(), 0, "\n    ottenuto " + show(r) + "\n    atteso   " + expected);
}
// Forma: il testo canonico e' proprio questo; poi il valore, con un'espressione scritta a mano.
void form(const char* id, const std::string& input, const std::string& expected, const std::string& note = {}) {
    const Result r = calc(input);
    if (r.state != Result::State::Value || r.text != expected || (!note.empty() && !hasNote(r, note))) fail(id, input, r, expected + (note.empty() ? "" : " | " + note));
    else testutil::report(true, id, "", 0);
}
// Valore: stesso valore dell'espressione data in almeno 8 punti (uno se e' una costante).
void value(const char* id, const std::string& input, const std::string& expected) {
    const Result r = calc(input);
    Env env;
    env.angle = g_options.angle;
    env.complexNumbers = g_options.complexNumbers;
    const bool ok = r.state == Result::State::Value && equalValues(parse(expected), parseStored(r.text), env).ok;
    if (!ok) fail(id, input, r, expected);
    else testutil::report(true, id, "", 0);
}
void says(const char* id, const std::string& input, const std::string& message, Result::State state = Result::State::Message, const std::string& note = {}) {
    const Result r = calc(input);
    if (r.state != state || r.message != message || !r.text.empty() || (!note.empty() && !hasNote(r, note))) fail(id, input, r, "<" + message + ">" + note);
    else testutil::report(true, id, "", 0);
}
void error(const char* id, const std::string& input, const std::string& start) {
    const Result r = calc(input);
    if (r.state != Result::State::Error || r.message.compare(0, start.size(), start) != 0) fail(id, input, r, start);
    else testutil::report(true, id, "", 0);
}
constexpr auto Refused = Result::State::Refused;

void examples() {
    // PROGETTO_CAS.md §4.1: prima il valore dell'esempio, poi la forma
    value("X1", "factor(x^4-5x^2+4)", "(x-2)(x-1)(x+1)(x+2)");        form("X1", "factor(x^4-5x^2+4)", "(x-2)*(x-1)*(x+1)*(x+2)");
    value("X2", "factor(x^4+4)", "(x^2-2x+2)(x^2+2x+2)");             form("X2", "factor(x^4+4)", "(x^2-2*x+2)*(x^2+2*x+2)");
    value("X3", "simplify((x^3-1)/(x^2-1))", "(x^2+x+1)/(x+1)");      form("X3", "simplify((x^3-1)/(x^2-1))", "(x^2+x+1)/(x+1)", "con x\xE2\x89\xA0" "1");
    value("X4", "apart((3x+5)/(x^2-x-2))", "11/(3(x-2))-2/(3(x+1))"); form("X4", "apart((3x+5)/(x^2-x-2))", "11/(3*(x-2))-2/(3*(x+1))");
    form("X5", "expand((x-2)^5)", "x^5-10*x^4+40*x^3-80*x^2+80*x-32");
    form("X6", "2^200", "1606938044258990275541962092341162602522202993782792835301376");
    value("X7", "diff(x^2e^(-x))", "x(2-x)e^(-x)");                   form("X7", "diff(x^2e^(-x))", "x*(2-x)*e^(-x)");
    value("X8", "diff(ln((x-1)/(x+1)))", "2/(x^2-1)");                form("X8", "diff(ln((x-1)/(x+1)))", "2/(x^2-1)");
    value("X9", "int(x*e^x,x)", "(x-1)e^x");                          form("X9", "int(x*e^x,x)", "(x-1)*e^x");
    CHECK(calc("int(x*e^x,x)").primitive && !calc("int(x*e^x,x,0,1)").primitive);        // + C
    value("X10", "int(1/(x^2+4),x)", "atan(x/2)/2");                  form("X10", "int(1/(x^2+4),x)", "atan(x/2)/2");
    value("X11", "int((3x+5)/(x^2-x-2),x)", "11/3*ln(abs(x-2))-2/3*ln(abs(x+1))");
    value("X12", "int(sin(x)^2,x)", "x/2-sin(x)cos(x)/2");
    form("X13", "int(ln(x),x,1,e)", "1");
    form("X14", "int(1/x^2,x,1,\xE2\x88\x9E)", "1");
    says("X15", "int(1/x^2,x,-1,1)", "L'integrale diverge");
    form("X16", "limit(sin(3x)/x,x,0)", "3");
    form("X17", "limit((1+2/x)^x,x,\xE2\x88\x9E)", "e^2");
    form("X18", "limit(sqrt(x^2+x)-x,x,\xE2\x88\x9E)", "1/2");
    says("X19", "limit(1/x,x,0)", "Il limite non esiste: -\xE2\x88\x9E da sinistra, +\xE2\x88\x9E da destra");
    form("X20", "taylor(e^x*cos(x),x,0,4)", "1+x-x^3/3-x^4/6");
    form("X21", "solve(x^4-5x^2+4=0)", "x=-2 or x=-1 or x=1 or x=2");
    form("X22", "solve(sqrt(x+3)=x+1)", "x=1", "scartata x=-2");
    form("X23", "solve(4^x-3*2^x+2=0)", "x=0 or x=1");
    form("X24", "solve((x-1)/(x+2)\xE2\x89\xA5" "0)", "x<-2 or x\xE2\x89\xA5" "1");
    form("X25", "system(2x+a=5,x-a=1)", "x=2 and a=1");
    form("X26", "solve(x^2-2x-a=0,x)", "x=sqrt(a+1)+1 or x=1-sqrt(a+1)", "reali per a\xE2\x89\xA5-1");
    form("X27", "solve(x^3-3x+1=0)", "x\xE2\x89\x88-1.879385242 or x\xE2\x89\x88" "0.3472963553 or x\xE2\x89\x88" "1.532088886");
    says("X28", "int(e^(-x^2),x)", "Nessuna primitiva elementare trovata", Refused);
    form("X29", "solve(ln(x-1)+ln(x+1)=ln(3))", "x=2", "scartata x=-2");
    form("X30", "simplify(sqrt(x^2))", "abs(x)");
}

void algebra() {
    // CA-01 interi senza limite, razionali esatti, tetto di 2000 cifre
    form("CA-01", "20!", "2432902008176640000");
    form("CA-01", "2^64+1", "18446744073709551617");
    form("CA-01", "1/3+1/6", "1/2");
    form("CA-01", "123456789012345678901234567890/10", "12345678901234567890123456789");
    CHECK(calc("500!").text.size() == 1135 && calc("2^6000").text.size() == 1807);
    error("CA-01", "2^9000", "Memory ERROR");
    error("CA-01", "1000!", "Memory ERROR");
    // CA-02 forma canonica: ordine, simili, 0 e 1, potenze
    form("CA-02", "3x-x+2x^2", "2*x^2+2*x");
    form("CA-02", "xy+yx", "2*x*y");
    form("CA-02", "x*x*x", "x^3");
    form("CA-02", "(x+1)^2*(x+1)", "(x+1)^3");
    form("CA-02", "x-x+0*y+1*z", "z");
    form("CA-02", "(2x)^3", "8*x^3");
    form("CA-02", "x^2/x", "x", "con x\xE2\x89\xA0" "0");
    // CA-03 radicali
    form("CA-03", "sqrt(12)", "2*sqrt(3)");
    form("CA-03", "1/sqrt(2)", "sqrt(2)/2");
    form("CA-03", "1/(1+sqrt(2))", "sqrt(2)-1");
    form("CA-03", "sqrt(x^2)", "abs(x)");
    form("CA-03", "sqrt(8+2sqrt(15))", "sqrt(5)+sqrt(3)");
    form("CA-03", "(-8)^(1/3)", "-2");
    // CA-04 costanti e indefinito
    form("CA-04", "\xCF\x80+\xCF\x80", "2*pi");
    form("CA-04", "\xE2\x88\x9E+1", "\xE2\x88\x9E");
    for (const char* e : {"0/0", "1/0", "\xE2\x88\x9E-\xE2\x88\x9E", "0*\xE2\x88\x9E", "0^0", "tan(\xCF\x80/2)"}) says("CA-04", e, "Indefinito");
    error("CA-04", "sqrt(-4)", "Non-Real ERROR");
    error("CA-04", "ln(-1)", "Non-Real ERROR");
    error("CA-04", "2+3i", "Non-Real ERROR");
    // CA-05 valori notevoli
    form("CA-05", "sin(\xCF\x80/6)", "1/2");
    form("CA-05", "cos(\xCF\x80/12)", "(sqrt(6)+sqrt(2))/4");
    form("CA-05", "asin(1/2)", "pi/6");
    form("CA-05", "atan(sqrt(3))", "pi/3");
    form("CA-05", "ln(e^3)", "3");
    form("CA-05", "e^(ln(5))", "5");
    form("CA-05", "log(1000)", "3");
    // CA-06 input: lettere, xy, confronti
    form("CA-06", "x^2-5x+6=0", "x^2-5*x+6=0");
    form("CA-06", "aB+Ab", "a*B+A*b");
    form("CA-06", "x<3", "x<3");
    form("CA-06", "sin x cos x", "sin(x)*cos(x)");
    form("CA-06", "2physc", "2*c*h*p*s*y");                              // nessuna costante fisica: solo lettere
    error("CA-06", "solve(x+", "Syntax ERROR");
    error("CA-06", "2+*3", "Syntax ERROR");
    CHECK(calc("2+*3").position == 2);
    // CA-07 un decimale resta esatto e si mostra decimale
    form("CA-07", "0.1+0.2", "3/10");
    CHECK(calc("0.1+0.2").decimal && calc("0.1+0.2").approx == "0.3" && !calc("1/10").decimal);
    form("CA-07", "0.1_6", "1/6");
    form("CA-07", "1.5e3", "1500");
    // CA-10
    form("CA-10", "expand((x+y)^3)", "x^3+y^3+3*x*y^2+3*x^2*y");
    form("CA-10", "expand((x+1)(x-1))", "x^2-1");
    form("CA-10", "expand((a+b)^2/(a+b))", "a+b", "con a+b\xE2\x89\xA0" "0");
    value("CA-10", "expand((x+y+1)^20)", "(x+y+1)^20");
    // CA-11 factor sui razionali, fino al grado 30
    form("CA-11", "factor(x^2-2)", "x^2-2");
    form("CA-11", "factor(2x^2-8)", "2*(x-2)*(x+2)");
    form("CA-11", "factor(6x^3-11x^2+6x-1)", "(x-1)*(2*x-1)*(3*x-1)");
    form("CA-11", "factor(x^2/2-1/8)", "(2*x-1)*(2*x+1)/8");
    value("CA-11", "factor(x^30-1)", "x^30-1");
    CHECK(calc("factor(x^30-1)").text.find("(x-1)*(x+1)*") == 0);
    form("CA-11", "factor(x^30+x^5+1)", "x^30+x^5+1");
    // CA-12 (parte A) piu' variabili
    form("CA-12", "factor(x^3*y-x*y^3)", "x*y*(x-y)*(x+y)");
    form("CA-12", "factor(x^2+2x*y+y^2-1)", "(x+y-1)*(x+y+1)");
    form("CA-12", "factor(a^2+2a*b+b^2)", "(a+b)^2");
    // CA-13
    form("CA-13", "gcd(x^2-1,x^2-2x+1)", "x-1");
    form("CA-13", "lcm(x^2-1,x^2-2x+1)", "(x-1)^2*(x+1)");
    form("CA-13", "gcd(12,18,27)", "3");
    form("CA-13", "lcm(4,6)", "12");
    form("CA-13", "quo(x^3-1,x^2+1)", "x");
    form("CA-13", "rem(x^3-1,x^2+1)", "-x-1");
    // CA-14 condizioni di esistenza
    form("CA-14", "simplify((x^2-1)/(x-1))", "x+1", "con x\xE2\x89\xA0" "1");
    form("CA-14", "simplify((a^2-b^2)/(a-b))", "a+b", "con a-b\xE2\x89\xA0" "0");
    form("CA-14", "simplify(tan(x)cos(x))", "sin(x)", "con x\xE2\x89\xA0\xCF\x80/2+k\xCF\x80, k intero");
    form("CA-14", "simplify(e^(2ln(x)))", "x^2", "con x>0");
    // CA-15
    form("CA-15", "apart(1/(x^4-1))", "1/(4*(x-1))-1/(4*(x+1))-1/(2*(x^2+1))");
    form("CA-15", "together(1/x+1/(x+1))", "(2*x+1)/(x^2+x)");
    // CA-16
    form("CA-16", "collect(a*x+b*x+c,x)", "x*(a+b)+c");
    form("CA-16", "subst(x^2+y,x=3)", "y+9");
    form("CA-16", "subst(x^2+y,x=y,y=x)", "y^2+x");
    says("CA-16", "subst(1/x,x=0)", "Indefinito");
    // CA-17
    form("CA-17", "trigexp(sin(2x))", "2*sin(x)*cos(x)");
    form("CA-17", "trigexp(cos(x+y))", "cos(x)*cos(y)-sin(x)*sin(y)");
    form("CA-17", "trigred(sin(x)^3)", "3*sin(x)/4-sin(3*x)/4");
    form("CA-17", "simplify(sin(x)^2+cos(x)^2)", "1");
    form("CA-17", "simplify(sin(x)/cos(x))", "tan(x)");
    form("CA-17", "simplify(cos(x)^2-sin(x)^2)", "cos(2*x)");
    // CA-18: mai fuori dal dominio
    form("CA-18", "lnexp(ln(x*y))", "ln(abs(x))+ln(abs(y))", "con xy>0");
    form("CA-18", "lnexp(ln(x*y),x>0,y>0)", "ln(x)+ln(y)");
    form("CA-18", "lnexp(ln(x^2))", "2*ln(abs(x))");
    form("CA-18", "simplify(ln(x^2))", "ln(x^2)");
    form("CA-18", "lncol(ln(x)+2ln(y))", "ln(x*y^2)");
    CHECK(!calc("lncol(ln(x)+2ln(y))").notes.empty());                    // vale solo per x, y > 0
    form("CA-18", "simplify(ln(8)/ln(2))", "3");
    // CA-19
    form("CA-19", "factor(360)", "2^3*3^2*5");
    form("CA-19", "factor(-360)", "-2^3*3^2*5");
    form("CA-19", "factor(2^67-1)", "193707721*761838257287");
    form("CA-19", "factor(97)", "97");
    // CA-20
    CHECK(calc("sqrt(2)").approx == "1.414213562" && calc("x+1").approx.empty());
    CHECK(calc("int(1/(1+x^2),x,0,1)").approx == "0.7853981634");
    form("CA-20", "approx(x*sqrt(2))", "1.414213562*x");
}

void memoryCases() {
    // CA-08 variabili e funzioni del CAS
    const auto store = [](const std::string& s) { const Result r = calc(s); if (!r.stored.name.empty()) g_memory.store(r.stored); return r; };
    CHECK(store("3\xE2\x86\x92" "a").stored.name == "a");
    CHECK(store("x^2-1\xE2\x86\x92" "f(x)").stored.parameters == std::vector<std::string>{"x"});
    form("CA-08", "a+1", "4");
    form("CA-08", "f(3)+f(a)", "16");
    form("CA-08", "f(t+1)", "(t+1)^2-1");
    form("CA-08", "solve(f(x)=0)", "x=-1 or x=1");
    form("CA-08", "solve(a^2=4,a)", "a=-2 or a=2");                       // la variabile del comando resta una lettera
    error("CA-08", "f(1,2)", "Argument ERROR");
    error("CA-08", "b+1\xE2\x86\x92" "b", "Circular ERROR");
    (void)store("c+1\xE2\x86\x92" "b");
    error("CA-08", "b\xE2\x86\x92" "c", "Circular ERROR");
    error("CA-08", "2\xE2\x86\x92" "e", "Syntax ERROR");
    (void)store("y/x\xE2\x86\x92" "g(x,y)");
    form("CA-08", "g(y,x)", "x/y");
    g_memory.ans = "x+1";
    form("CA-08", "ans^2", "(x+1)^2");
    CHECK(g_memory.erase("a") && !g_memory.erase("a"));
    form("CA-08", "a+1", "a+1");
    g_memory = Memory{};
    error("CA-08", "ans+1", "Argument ERROR");
    // CA-09 ipotesi
    form("CA-09", "simplify(sqrt(x^2),x>0)", "x");
    form("CA-09", "simplify(sqrt(x^2),x<0)", "-x");
    form("CA-09", "solve(x^2=4,x,x>0)", "x=2");
    form("CA-09", "int(e^(-a*x),x,0,\xE2\x88\x9E,a>0)", "1/a");
    form("CA-09", "simplify(sqrt(x^2))", "abs(x)");                       // l'ipotesi non resta
    // piu' variabili: si chiede
    const Result ask = calc("solve(a*b=c)");
    CHECK(ask.state == Result::State::Ask && ask.choices == (std::vector<std::string>{"a", "b", "c"}));
    CHECK(calc("solve(a*b=c)", "b").text == "b=c/a");
}

void calculus() {
    // CA-21
    form("CA-21", "diff(sin(x)^3,x,2)", "6*sin(x)-9*sin(x)^3");
    form("CA-21", "diff(x^2*y^3,y)", "3*x^2*y^2");
    form("CA-21", "diff(x^x)", "x^x*(ln(x)+1)");
    form("CA-21", "diff(ln(x),x,5)", "24/x^5");
    form("CA-21", "diff(asin(x))", "1/sqrt(1-x^2)");
    form("CA-21", "derivative(x^2,3)", "6");
    // CA-22
    form("CA-22", "diff(abs(x))", "abs(x)/x", "con x\xE2\x89\xA0" "0");
    form("CA-22", "diff(piecewise(x<0,-x,x))", "piecewise(x<0,-1,1)", "con x\xE2\x89\xA0" "0");
    form("CA-22", "diff(piecewise(x<0,x^2,x^3))", "piecewise(x<0,2*x,3*x^2)");
    CHECK(calc("diff(piecewise(x<0,x^2,x^3))").notes.empty());            // derivabile anche in 0
    form("CA-22", "diff(sign(x))", "0", "con x\xE2\x89\xA0" "0");
    says("CA-22", "diff(floor(x))", "Derivata di floor e ceil non disponibile", Refused);
    // CA-23
    form("CA-23", "limit((1-cos(x))/x^2,x,0)", "1/2");
    form("CA-23", "limit((e^x-1-x-x^2/2)/x^3,x,0)", "1/6");
    form("CA-23", "limit(x*sin(1/x),x,0)", "0");
    form("CA-23", "limit(1/x^2,x,0)", "\xE2\x88\x9E");
    form("CA-23", "limit(e^x,x,-\xE2\x88\x9E)", "0");
    form("CA-23", "limit((x^2-a^2)/(x-a),x,a)", "2*a");
    // CA-24
    form("CA-24", "limit(abs(x)/x,x,0,1)", "1");
    form("CA-24", "limit(abs(x)/x,x,0,-1)", "-1");
    says("CA-24", "limit(abs(x)/x,x,0)", "Il limite non esiste: -1 da sinistra, 1 da destra");
    says("CA-24", "limit(floor(x),x,2)", "Il limite non esiste: 1 da sinistra, 2 da destra");
    says("CA-24", "limit(sin(1/x),x,0)", "Il limite non esiste: la funzione oscilla");
    says("CA-24", "limit(sin(x),x,\xE2\x88\x9E)", "Il limite non esiste: la funzione oscilla");
    form("CA-24", "limit(x*ln(x),x,0)", "0", "solo da destra: dall'altro lato la funzione non esiste");
    says("CA-24", "limit(ln(x),x,0,-1)", "La funzione non esiste a sinistra di 0");
    // CA-25
    form("CA-25", "taylor(ln(x),x,1,4)", "x-1-(x-1)^2/2+(x-1)^3/3-(x-1)^4/4");
    form("CA-25", "taylor(1/(1-x),x,0,6)", "1+x+x^2+x^3+x^4+x^5+x^6");
    CHECK(calc("taylor(e^x,x,0,20)").text.find("+x^20/2432902008176640000") != std::string::npos);
    says("CA-25", "taylor(1/x,x,0,3)", "Sviluppo non trovato in questo punto", Refused);
    error("CA-25", "taylor(e^x,x,0,21)", "Argument ERROR");
    // CA-26 CA-27 CA-28
    form("CA-26", "int(x^2)", "x^3/3");
    form("CA-26", "int(1/x)", "ln(abs(x))");
    form("CA-26", "int(sin(3x+1))", "-cos(3*x+1)/3");
    form("CA-26", "int(x^n,x)", "x^(n+1)/(n+1)", "con n\xE2\x89\xA0-1");
    form("CA-27", "int(2x*e^(x^2))", "e^(x^2)");
    form("CA-27", "int(ln(x)/x)", "ln(x)^2/2");
    form("CA-27", "int(1/(x*ln(x)))", "ln(abs(ln(x)))");
    form("CA-28", "int(ln(x))", "x*(ln(x)-1)");
    form("CA-28", "int(x^2*e^x)", "(x^2-2*x+2)*e^x");
    form("CA-28", "int(e^x*sin(x))", "(sin(x)-cos(x))*e^x/2");
    // CA-29 CA-30
    value("CA-29", "int(1/(x^3+1))", "ln(abs(x+1))/3-ln(x^2-x+1)/6+atan((2x-1)/sqrt(3))/sqrt(3)");
    form("CA-29", "int(x^4/(x^2+1))", "x^3/3-x+atan(x)");
    value("CA-29", "int((2x+3)/(x^2+3x+1))", "ln(abs(x^2+3x+1))");
    value("CA-30", "int(sin(x)^2*cos(x)^3)", "sin(x)^3/3-sin(x)^5/5");
    value("CA-30", "int(sqrt(1-x^2))", "x*sqrt(1-x^2)/2+asin(x)/2");
    form("CA-30", "int(1/sqrt(1-x^2))", "asin(x)");
    CHECK(calc("int(1/(2+cos(x)))").state == Result::State::Value);       // Giac: una semplificazione senza fine
    // CA-31 le discontinuita' si cercano prima
    form("CA-31", "int(abs(x),x,-1,2)", "5/2");
    says("CA-31", "int(tan(x),x,0,\xCF\x80)", "L'integrale diverge");
    says("CA-31", "int(1/x,x,-1,2)", "L'integrale diverge");
    form("CA-31", "int(1/(2+cos(x)),x,0,2\xCF\x80)", "2*sqrt(3)*pi/3");     // la primitiva ha un salto: il valore no
    form("CA-31", "int(x^2,x,a,b)", "(b^3-a^3)/3");
    form("CA-31", "integral(x^2,0,3)", "9");
    says("CA-31", "int(ln(x),x,-1,1)", "La funzione non esiste in tutto l'intervallo");
    // CA-32
    form("CA-32", "int(1/sqrt(x),x,0,1)", "2");
    form("CA-32", "int(1/(x^2+1),x,-\xE2\x88\x9E,\xE2\x88\x9E)", "pi");
    form("CA-32", "int(e^(-x^2),x,-\xE2\x88\x9E,\xE2\x88\x9E)", "sqrt(pi)");
    says("CA-32", "int(1/x,x,1,\xE2\x88\x9E)", "L'integrale diverge");
    says("CA-32", "int(sin(x),x,0,\xE2\x88\x9E)", "L'integrale non converge");
    // CA-33
    says("CA-33", "int(sin(x)/x)", "Nessuna primitiva elementare trovata", Refused);
    says("CA-33", "int(sin(x^2))", "Nessuna primitiva elementare trovata", Refused);
    form("CA-33", "int(e^(-x^2),x,0,1)", "0.7468241328", "nessuna primitiva elementare: valore numerico");
    // CA-34
    form("CA-34", "sum(k,k,1,n)", "n*(n+1)/2");
    form("CA-34", "sum(k^2,k,1,n)", "n*(n+1)*(2*n+1)/6");
    form("CA-34", "sum(r^k,k,0,n)", "(r^(n+1)-1)/(r-1)");
    form("CA-34", "sum(1/2^k,k,0,\xE2\x88\x9E)", "2");
    form("CA-34", "sum(1/k^2,k,1,\xE2\x88\x9E)", "pi^2/6");
    form("CA-34", "prod(k,k,1,n)", "n!");
    form("CA-34", "prod(2,k,1,n)", "2^n");
    says("CA-34", "sum(1/k,k,1,\xE2\x88\x9E)", "La serie diverge");
    says("CA-34", "sum((-1)^k,k,0,\xE2\x88\x9E)", "La serie non converge");
}

void equations() {
    // CA-35
    form("CA-35", "solve(2x+3=7)", "x=2");
    form("CA-35", "solve(x^4+x^2-6=0)", "x=-sqrt(2) or x=sqrt(2)");
    form("CA-35", "solve(x^4-5=0)", "x=-5^(1/4) or x=5^(1/4)");
    form("CA-35", "solve(x^3=8)", "x=2");
    says("CA-35", "solve(x^2+1=0)", "Nessuna soluzione reale");
    says("CA-35", "solve(2x=x+x)", "Vera per ogni x");
    says("CA-35", "solve(x/x=1)", "Vera per ogni x", Result::State::Message, "con x\xE2\x89\xA0" "0");
    // CA-36
    form("CA-36", "solve(a*x+b=0,x)", "x=-b/a", "con a\xE2\x89\xA0" "0");
    form("CA-36", "solve(a*x^2+b*x+c=0,x)", "x=(sqrt(b^2-4*a*c)-b)/(2*a) or x=(-b-sqrt(b^2-4*a*c))/(2*a)", "con a\xE2\x89\xA0" "0");
    form("CA-36", "solve(sqrt(x)=a,x)", "x=a^2", "con a\xE2\x89\xA5" "0");
    // CA-37
    form("CA-37", "solve(1/(x-1)=2/(x+1))", "x=3");
    form("CA-37", "solve((x^2-1)/(x-1)=0)", "x=-1", "scartata x=1");
    form("CA-37", "solve(sqrt(2x+3)=x)", "x=3", "scartata x=-1");
    form("CA-37", "solve(abs(x-1)=3)", "x=-2 or x=4");
    says("CA-37", "solve(sqrt(x)=-2)", "Nessuna soluzione reale", Result::State::Message, "scartata x=4");
    form("CA-37", "solve(abs(x)+abs(x-2)=2)", "0\xE2\x89\xA4x and x\xE2\x89\xA4" "2");
    // CA-38
    form("CA-38", "solve(e^(2x)-3e^x+2=0)", "x=0 or x=ln(2)");
    form("CA-38", "solve(2^x=3)", "x=ln(3)/ln(2)");
    form("CA-38", "solve(ln(x)+ln(x-1)=ln(2))", "x=2", "scartata x=-1");
    form("CA-38", "solve(log(x)=2)", "x=100");
    // CA-39
    form("CA-39", "solve(sin(x)=1/2)", "x=pi/6+2*k*pi or x=5*pi/6+2*k*pi", "k intero qualsiasi");
    form("CA-39", "solve(cos(x)=0)", "x=pi/2+k*pi");
    form("CA-39", "solve(sin(2x)=sin(x))", "x=2*k*pi or x=pi/3+2*k*pi/3");
    form("CA-39", "solve(sin(x)+cos(x)=1)", "x=2*k*pi or x=pi/2+2*k*pi");
    says("CA-39", "solve(sin(x)=2)", "Nessuna soluzione reale");
    // CA-40
    form("CA-40", "solve(x^5-x-1=0)", "x\xE2\x89\x88" "1.167303978");
    form("CA-40", "solve((x-1)(x^3-3x+1)=0)", "x\xE2\x89\x88-1.879385242 or x\xE2\x89\x88" "0.3472963553 or x=1 or x\xE2\x89\x88" "1.532088886");
    form("CA-40", "solve(cos(x)=x)", "x\xE2\x89\x88" "0.7390851332", "metodo numerico: possono esserci altre soluzioni");
    form("CA-40", "nsolve(cos(x)=x)", "x\xE2\x89\x88" "0.7390851332");
    // CA-41
    form("CA-41", "system(x+y+z=6,x-y+z=2,2x+y-z=1)", "x=1 and y=2 and z=3");
    form("CA-41", "system(x+y=3,2x+2y=6)", "x=3-y", "y qualsiasi: infinite soluzioni");
    says("CA-41", "system(x+y=3,2x+2y=7)", "Sistema impossibile");
    form("CA-41", "solve({a*x+y=1,x+a*y=1},{x,y})", "x=1/(a+1) and y=1/(a+1)", "con a\xE2\x89\xA0" "1");
    form("CA-41", "system(x=1,y=2,z=3,t=4,u=5,v=6)", "x=1 and y=2 and z=3 and t=4 and u=5 and v=6");
    form("CA-41", "system(x^2+y=1,x-y=0)", "x=(-sqrt(5)-1)/2 and y=-(sqrt(5)+1)/2 or x=(sqrt(5)-1)/2 and y=(sqrt(5)-1)/2");   // v1.34.0: CA-51, prima era un rifiuto
    // CA-42
    form("CA-42", "solve(x^2-4<0)", "-2<x and x<2");
    form("CA-42", "solve(x^2-2>0)", "x<-sqrt(2) or x>sqrt(2)");
    form("CA-42", "solve((x^2-1)/(x^2-4)\xE2\x89\xA4" "0)", "-2<x and x\xE2\x89\xA4-1 or 1\xE2\x89\xA4x and x<2");
    form("CA-42", "solve(abs(x+1)\xE2\x89\xA5" "3)", "x\xE2\x89\xA4-4 or x\xE2\x89\xA5" "2");
    form("CA-42", "solve((x-1)^2\xE2\x89\xA4" "0)", "x=1");
    form("CA-42", "solve(x^3-3x+1>0)", "-1.879385242<x and x<0.3472963553 or x>1.532088886", "estremi \xE2\x89\x88");
    says("CA-42", "solve(x^2+1>0)", "Vera per ogni x reale");
    says("CA-42", "solve(x^2+1<0)", "Nessuna soluzione reale");
    form("CA-42", "solve(a*x>1,x)", "a>0 and x>1/a or a<0 and x<1/a", "nessuna soluzione per a=0");   // v1.35.0 (CA-70): prima era rifiutata
    // CA-43
    form("CA-43", "domain(sqrt(x-1)/(x-2))", "1\xE2\x89\xA4x and x<2 or x>2");
    form("CA-43", "domain(ln(x^2-4))", "x<-2 or x>2");
    form("CA-43", "domain(tan(x))", "x\xE2\x89\xA0pi/2+k*pi");
    form("CA-43", "domain(ln(ln(x)))", "x>1");
    form("CA-43", "domain(sqrt(x)+sqrt(-x))", "x=0");
    says("CA-43", "domain(1/(x^2+1))", "Ogni x reale");
    // Trovato da fuzz_cas: Giac scriveva un'ipotesi dentro la lettera y, che e' una costante.
    says("CA-23", "limit(e^(10/x^3/sqrt(y)),x,0)", "Nessun limite trovato", Result::State::Refused);
    error("CA-45", "2^300000", "Memory ERROR");
    error("CA-45", "3^90000", "Memory ERROR");
    says("CA-42", "solve(sin(atan(x-2)+1)>0,x)", "Soluzioni trovate incomplete: nessuna forma chiusa affidabile", Result::State::Refused);
    // Un ciclo che in Giac non finiva (1/0 nascosto), un vettore vuoto letto oltre la fine.
    says("CA-44", "factor((1/((x+1)-(x+1)))/(e^(x^2)/tan(x^2)))", "Nessuna forma chiusa trovata", Result::State::Refused);
    says("CA-33", "int(sqrt(sin(10/x)),x)", "Nessuna primitiva elementare trovata", Result::State::Refused);
    // gradi e complessi
    g_options.angle = AngleUnit::Degree;
    form("CA-05", "sin(30)", "1/2");
    form("CA-39", "solve(sin(x)=1/2)", "x=30+360*k or x=150+360*k");
    form("CA-21", "diff(sin(x))", "pi*cos(x)/180");
    form("CA-23", "limit(sin(x)/x,x,0)", "pi/180");
    // Trovati da fuzz_cas: nell'originale Giac le derivate delle inverse in gradi finiscono in un
    // crash, grad -> rad usa 180, e varie primitive in gradi sono sbagliate.
    form("CA-21", "diff(atan(x))", "180/(pi*(x^2+1))");
    form("CA-21", "diff(1/atan(x))", "-180/(pi*(x^2+1)*atan(x)^2)");
    form("CA-21", "diff(asin(x))", "180/(pi*sqrt(1-x^2))");
    form("CA-21", "diff(acos(x))", "-180/(pi*sqrt(1-x^2))");
    form("CA-26", "int(1/(x^2+4))", "pi*atan(x/2)/360");
    form("CA-26", "int(sin(2x+30))", "-90*cos(2*x+30)/pi");
    form("CA-28", "int(atan(x))", "(pi*x*atan(x)-90*ln(x^2+1))/pi");
    form("CA-28", "int(asin(x))", "(pi*x*asin(x)+180*sqrt(1-x^2))/pi");
    form("CA-31", "int(1/(1+x^2),x,0,1)", "pi/4");
    form("CA-31", "int(sin(x),x,0,180)", "360/pi");
    form("CA-25", "taylor(sin(x),x,0,3)", "pi*x/180-pi^3*x^3/34992000");
    g_options.angle = AngleUnit::Gradian;
    form("CA-21", "diff(sin(x))", "pi*cos(x)/200");
    form("CA-21", "diff(atan(x))", "200/(pi*(x^2+1))");
    form("CA-28", "int(atan(x))", "(pi*x*atan(x)-100*ln(x^2+1))/pi");
    form("CA-23", "limit(sin(x)/x,x,0)", "pi/200");
    g_options.angle = AngleUnit::Radian;
    g_options.complexNumbers = true;
    form("CA-04", "sqrt(-4)", "2*i");
    form("CA-04", "(1+i)^2", "2*i");
    form("CA-35", "solve(x^2+2x+5=0)", "x=2*i-1 or x=-2*i-1");
    form("CA-29", "int(1/(x^2+1))", "atan(x)");
    g_options.complexNumbers = false;
}

// CA-44 e CA-45: AC in ogni punto e memoria piccola; la sessione non si tocca e il calcolo
// dopo e' giusto.
void interruptions() {
    int breaks = 0;
    for (const char* input : {"factor(x^40-1)", "int((3x+5)/(x^2-x-2),x)", "solve(sqrt(x+3)=x+1)", "solve(x^3-3x+1>0)", "int(1/(2+cos(x)),x,0,2\xCF\x80)", "limit(1/x,x,0)", "sum(1/k^2,k,1,\xE2\x88\x9E)"})
        for (std::size_t at : {1u, 7u, 60u, 400u, 2000u, 9000u}) {
            EvalTask task(input, g_memory, g_options);
            step::Budget budget(at, 0, nullptr);
            if (task.step(budget)) break;
            task.cancelled();
            ++breaks;
            CHECK(task.result().state == Result::State::Broken && task.result().message == "Break" && task.result().text.empty());
            form("CA-44", "factor(x^2-1)", "(x-1)*(x+1)");
        }
    CHECK(breaks > 25);
    port::Config small;
    small.capBytes = 200u * 1024u;
    Engine::close(); Engine::configure(small); Engine::open();
    error("CA-45", "expand((x+y+z+1)^20)", "Memory ERROR");
    form("CA-45", "expand((x+1)^2)", "x^2+2*x+1");
    Engine::close(); Engine::configure(port::Config{}); Engine::open();
    std::uint32_t now = 0;
    EvalTask slow("factor(x^40-1)", g_memory, g_options, [&now] { return now += 3; }, {}, 30);
    const step::Clock clock = [&now] { return now; };
    while (true) { step::Budget b(5, 0, &clock); if (slow.step(b)) break; }
    if (slow.result().state != Result::State::Error) std::printf("  tempo: %s (%u)\n", show(slow.result()).c_str(), now);
    CHECK(slow.result().state == Result::State::Error && slow.result().message.compare(0, 8, "Time Out") == 0);
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        std::string line;
        Engine::open();
        while (std::getline(std::cin, line)) {
            if (line == "#complex") g_options.complexNumbers = true;
            if (line == "#real") g_options.complexNumbers = false;
            if (line == "#deg") g_options.angle = AngleUnit::Degree;
            if (line == "#grad") g_options.angle = AngleUnit::Gradian;
            if (line == "#rad") g_options.angle = AngleUnit::Radian;
            if (line.empty() || line[0] == '#') { std::cout << line << "\n"; continue; }
            const Result r = calc(line);
            if (!r.stored.name.empty()) g_memory.store(r.stored); else if (r.state == Result::State::Value) g_memory.ans = r.text;
            std::cout << line << "  =>  " << show(r) << std::endl;
        }
        std::cerr << "pila " << g_stack << "\n";
        return 0;
    }
    Engine::open();
    examples();
    algebra();
    memoryCases();
    calculus();
    equations();
    interruptions();
    Engine::close();
    std::printf("pila %zu B\n", g_stack);
    return testutil::finish("cas_test");
}
