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
    // v1.36.0 (R-49, R-51): numeri attaccati e priorita' della guida 3.60, 2-3. log25 era log(2,5), ln2.5 un errore
    form("CA-67", "log100", "2");
    form("CA-67", "log25", "log(25)");
    form("CA-67", "log2(8)", "3");
    form("CA-67", "ln2.5-ln(5/2)", "0");
    form("CA-67", "x2.5-5x/2", "0");
    form("CA-67", "Asin(x)-A*sin(x)", "0");
    form("CA-67", "ln3^2", "ln(9)");
    form("CA-67", "sin2(x+1)-(x+1)*sin(2)", "0");
    form("CA-67", "sin2(x)^(2)-sin(2x^2)", "0");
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
    says("R-41", "solve(floor(x)=2,x)", "Nessuna forma chiusa trovata: le soluzioni riempiono un intervallo", RS::Refused);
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

// ---------------------------------------------------------------- CA-70
// La risposta, con i casi, vale quanto la disequazione in una griglia di (x, parametri); ogni voce da sola
// vale la disequazione dove vale la sua condizione.
void parameters() {
    struct P { const char* input; const char* want; int cases; };
    const P list[] = {
        {"solve(a*x>1,x)", "a>0 and x>1/a or a<0 and x<1/a", 3}, {"solve(x^2-a" LE "0,x)", "", 3}, {"solve(x^2-2x+a>0,x)", "", 3}, {"solve(a*x^2-2x+1>0,x)", "", 5},
        {"solve((x-a)*(x-1)<0,x)", "a>1 and 1<x and x<a or a<1 and a<x and x<1", 3}, {"solve((x-a)/(x+1)" GE "0,x)", "", 3}, {"solve(a*x+b>0,x)", "a>0 and x>-b/a or a<0 and x<-b/a or a=0 and b>0", 4},
        {"solve(a*x>1,x,a>0)", "x>1/a", 0}, {"solve(x^2-2a*x+a^2-1<0,x)", "a-1<x and x<a+1", 0}, {"solve(1/(x-a)>0,x)", "x>a", 0}, {"solve(a*x^2+a*x+1>0,x)", "", 4}, {"solve(x>a+1,x)", "x>a+1", 0},
        {"solve(a*(x-1)" GE "0,x)", "a>0 and x" GE "1 or a<0 and x" LE "1 or a=0", 3}, {"solve((a-1)*x^2+2a*x+a<0,x)", "", 0}, {"solve(a^2*x" LE "a,x)", "", 3}, {"solve(x^2+k*x+k>0,x)", "", 5}, {"solve(m*x-m" LE "2x,x)", "", 3},
        {"solve((x^2-1)*(x-a)>0,x)", "", 5}, {"solve(a/x<1,x)", "", 3}, {"solve(x^2-(a+1)*x+a<0,x)", "a>1 and 1<x and x<a or a<1 and a<x and x<1", 3}, {"solve(2a*x-3<x+a,x)", "", 3}, {"solve(a*x^2>1,x)", "", 2}};
    for (const P& p : list) {
        const Result r = calc(p.input);
        if (r.state != RS::Value || (*p.want && r.text != p.want) || (p.cases && static_cast<int>(r.details.size()) != p.cases)) { fail("CA-70", p.input, r, std::string(p.want) + ", casi " + std::to_string(p.cases)); continue; }
        const E call = parse(p.input), relation = call->args[0], set = parseStored(r.text);
        std::vector<std::string> names;
        collectVars(relation, names);
        std::vector<E> conditions(call->args.begin() + 2, call->args.end());
        std::string bad;
        int seen = 0;
        for (int i = 0; i < 6000 && bad.empty(); ++i) {
            Env env;
            // meta' dei punti su valori interi e mezzi: cadono sui valori critici e sugli estremi
            for (std::size_t k = 0; k < names.size(); ++k) { const double u = std::fmod((i + 1) * (0.6180339887 + 0.137 * static_cast<double>(k)), 1.0); env.set(names[k], i % 2 ? std::round((u - 0.5) * 24) / 2 : (u - 0.5) * 11); }
            if (std::any_of(conditions.begin(), conditions.end(), [&](const E& c) { return !holds(c, env).value_or(false); })) continue;
            const auto want = holds(relation, env);
            const bool lives = evaluate(relation->args[0], env).state != Value::State::Undefined && evaluate(relation->args[1], env).state != Value::State::Undefined;
            if (!want && lives) continue;
            const bool in = holds(set, env).value_or(false);
            ++seen;
            const auto where = [&] { std::string s; for (const auto& n : names) s += " " + n + "=" + std::to_string(*env.find(n)); return s; };
            if (in != (lives && *want)) bad = "sbagliata in" + where();
            for (const Detail& d : r.details) {
                // «Se a>0», «Se 1<a≤2», «Se a=0 e b>0»
                std::string condition = d.title.substr(3);
                for (std::size_t at; (at = condition.find(" e ")) != std::string::npos;) condition.replace(at, 3, " and ");
                for (std::size_t at; (at = condition.find("\xE2\x88\x9A")) != std::string::npos;) condition.replace(at, 3, "sqrt");
                if (!holds(parse(condition), env).value_or(false)) continue;
                const bool own = d.text.empty() ? d.note.find("vera") == 0 : holds(parseStored(d.text), env).value_or(false);
                if (own != (lives && *want)) bad = "voce «" + d.title + "» sbagliata in" + where();
            }
        }
        truth("CA-70", p.input, bad.empty() && seen > 1000, "\n    " + show(r) + "\n    " + bad);
    }
    says("CA-70", "solve(x^2+a^2+1>0,x)", "Vera per ogni x reale");
    says("CA-70", "solve(x^2+a^2<0,x)", "Nessuna soluzione reale");
    says("CA-70", "solve(e^x>a,x)", "Disequazione con parametri", RS::Refused);
    says("CA-70", "solve(a*x^2+b*x>0,x)", "Disequazione con pi\xC3\xB9 parametri", RS::Refused);
    CHECK(hasNote(calc("solve(a*x>1,x)"), "nessuna soluzione per a=0"));
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    names();
    systems();
    parameters();
    Engine::close();
    return testutil::finish("cas_c_test");
}
