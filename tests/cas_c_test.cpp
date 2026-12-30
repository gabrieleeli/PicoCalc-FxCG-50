// CAS (v1.35.0): CA-67 (nomi sconosciuti), CA-69 (sistemi con disequazioni). Il risultato si
// confronta con la verita' delle relazioni di partenza in molti punti, calcolata qui.
// Con "-" legge comandi da stdin.
#include "cas_case.hpp"
using namespace cascase;

namespace {
#define LE "\xE2\x89\xA4"
#define GE "\xE2\x89\xA5"
#define NE "\xE2\x89\xA0"

// ---------------------------------------------------------------- CA-67
void names() {
    struct Bad { const char* input; const char* word; const char* near; };
    const Bad bad[] = {{"simplfy(x^2)", "simplfy", "simplify("}, {"laplac(sin(x))", "laplac", ""}, {"Integrate(x)", "Integrate", "int("}, {"abc(x+1)", "abc", ""}, {"2abc(x)", "abc", ""},
                       {"sen(x)", "sen", "sin("}, {"lim(1/x,x,0)", "lim", "limit("}, {"arctan(x)", "arctan", "atan("}, {"simpl(x)", "simpl", "simplify("}, {"facto(x^2-1)", "facto", "factor("},
                       {"solv(x=1)", "solv", "solve("}, {"x+qwerty(3)", "qwerty", "un prodotto si scrive con *"}, {"derivata(x^2)", "derivata", "diff("}, {"int(sinus(x))", "sinus", "sin("}, {"sinabc(x)", "abc", ""}};
    for (const Bad& b : bad) {
        const Result r = calc(b.input);
        const std::string input = b.input;
        const bool ok = r.state == RS::Error && r.message.find(std::string("Syntax ERROR: ") + b.word + "( sconosciuto") == 0 && r.message.find(b.near) != std::string::npos &&
                        r.position == static_cast<int>(input.find(b.word)) && r.length == static_cast<int>(std::strlen(b.word));
        if (!ok) fail("CA-67", b.input, r, std::string(b.word) + " a " + std::to_string(r.position) + ", " + b.near); else testutil::report(true, "CA-67", "", 0);
    }
    form("CA-67", "xy", "x*y");
    form("CA-67", "a(x+1)", "a*(x+1)");
    form("CA-67", "xy(x+1)", "x*y*(x+1)");
    form("CA-67", "abcd", "a*b*c*d");
    form("CA-67", "abc*(x+1)", "a*b*c*(x+1)");
    form("CA-67", "xsin(x)", "x*sin(x)");
    form("CA-67", "xysqrt(x)", "x*y*sqrt(x)");
    form("CA-67", "Solve(x=1)", "x=1");                                  // come lo scrive l'editor
    form("CA-67", "2pi(x)", "2*pi*x");
    g_memory.store(Definition{"f", {"x"}, "x^2"});                       // f(x) dell'utente, anche dopo altre lettere
    form("CA-67", "f(3)", "9");
    form("CA-67", "abf(3)", "9*a*b");
    g_memory = Memory{};
}

// ---------------------------------------------------------------- CA-69
bool inside(const E& set, const Env& env) {                               // con k intero
    if (!contains(set, Op::Var, "k")) return holds(set, env).value_or(false);
    for (int k = -30; k <= 30; ++k) { Env e = env; e.set("k", k); if (holds(set, e).value_or(false)) return true; }
    return false;
}
void systems() {
    struct S { const char* input; const char* want; };
    const S list[] = {
        {"system(x^2-4>0,x-3<0)", "x<-2 or 2<x and x<3"}, {"system(x>1,x<5)", "1<x and x<5"}, {"system(x" GE "0,x^2" LE "9)", "0" LE "x and x" LE "3"}, {"system(x^2-5x+6=0,x>2)", "x=3"},
        {"system((x-1)/(x+2)>0,x^2<16)", "-4<x and x<-2 or 1<x and x<4"}, {"system(x^2>1,x^2<9,x" NE "2)", ""}, {"system(-2<x<3,x^2>1)", "-2<x and x<-1 or 1<x and x<3"}, {"system(sqrt(x+1)>1,x<8)", "0<x and x<8"},
        {"system(ln(x)>0,x^2-6x+8<0)", "2<x and x<4"}, {"system(e^x>1,x" LE "2,x^2-1" GE "0)", "1" LE "x and x" LE "2"}, {"system(abs(x-1)<3,x>0)", "0<x and x<4"}, {"system(x^3-x=0,x" GE "0)", "x=0 or x=1"},
        {"system(x^2" LE "4,x^2" GE "4)", "x=-2 or x=2"}, {"solve({x>1,x<4},x)", "1<x and x<4"}, {"system(x<1 or x>3,x>0,x<5)", "0<x and x<1 or 3<x and x<5"}, {"system(sin(x)>0,cos(x)>0)", "2*k*pi<x and x<pi/2+2*k*pi"}};
    for (const S& s : list) {
        const Result r = calc(s.input);
        if (r.state != RS::Value || (*s.want && r.text != s.want)) { fail("CA-69", s.input, r, s.want); continue; }
        const E set = parseStored(r.text), call = parse(s.input);
        std::vector<E> relations;
        const std::function<void(const E&)> take = [&](const E& e) { if (e->op == Op::Rel || e->op == Op::Or) relations.push_back(e); else for (const E& a : e->args) take(a); };
        take(call);
        bool ok = true;
        double where = 0;
        for (int i = 0; i < 900 && ok; ++i) {
            const double x = i < 41 ? (i - 20) * 0.5 : -11.0371 + 0.0253 * i;     // anche i punti interi, estremi compresi
            Env env;
            env.set("x", x);
            bool all = true, sure = true;
            for (const E& q : relations) {
                const auto t = holds(q, env);
                bool lives = true;
                for (const E& side : q->args) if (side->op != Op::Rel) lives = lives && evaluate(side, env).state != Value::State::Undefined;
                if (!t && lives) sure = false;
                all = all && lives && t.value_or(false);
            }
            if (sure && all != inside(set, env)) { ok = false; where = x; }
        }
        truth("CA-69", s.input, ok, "\n    " + show(r) + "\n    sbagliato in x=" + std::to_string(where));
    }
    says("CA-69", "system(x>3,x<1)", "Nessuna soluzione reale");
    says("CA-69", "system(x^2" GE "0,x^2+1>0)", "Vera per ogni x reale");
    says("CA-69", "system(x^2-1=0,x>5)", "Nessuna soluzione reale");
    // due incognite: le equazioni danno i punti, le disequazioni scelgono
    form("CA-69", "system(x+y=5,x*y=6,x>y)", "x=3 and y=2", "1 soluzione delle equazioni scartata");
    form("CA-69", "system(x+y=3,x-y=1,x>0)", "x=2 and y=1");
    form("CA-69", "system(x^2+y^2=25,x+y=7,x<y,x>0)", "x=3 and y=4");
    says("CA-69", "system(x+y=3,x-y=1,x<0)", "Nessuna soluzione reale");
    {
        const Result r = calc("system(x+y=4,x>0,y>0)");                     // una retta e due semipiani: un segmento
        bool ok = r.state == RS::Value;
        const E e = ok ? parseStored(r.text) : nullptr;
        for (int i = -20; i <= 60 && ok; ++i) { Env env; const double y = i * 0.1 + 0.003; env.set("y", y); env.set("x", 4 - y); ok = holds(e, env).value_or(false) == (y > 0 && y < 4); }
        truth("CA-69", "system(x+y=4,x>0,y>0)", ok && hasNote(r, "infinite soluzioni") && !hasNote(r, "qualsiasi"), show(r));
    }
    says("CA-69", "system(x+y>1,x-y<2)", "Disequazioni in pi\xC3\xB9 incognite", RS::Refused);
    says("CA-69", "system(a*x>1,x>0,x)", "Sistema di disequazioni con parametri", RS::Refused);
    says("CA-69", "system(x+1,x>0)", "Argument ERROR: un sistema \xC3\xA8 fatto di equazioni e disequazioni", RS::Error);
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    names();
    systems();
    Engine::close();
    return testutil::finish("cas_c_test");
}
