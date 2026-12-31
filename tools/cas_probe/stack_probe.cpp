// Quanta pila si usa oltre il controllo (v1.36.0). Il CAS guarda la pila a ogni allocazione e a ogni
// domanda «devo fermarmi?»; fra un controllo e l'altro, e mentre l'eccezione risale, si scende ancora.
// Per sapere quanto, il limite si sposta: con ogni valore di riserva R il controllo scatta in un punto
// diverso di ogni calcolo, e lo sfondamento e' (pila usata) - (StackBytes - R). Il massimo su tutti i
// valori di R e tutti i comandi e' cio' che la riserva vera deve coprire.
//
//   tools/cas_probe/stack_probe.sh        compila per ARM a 32 bit (Thumb-2, -Os) e prova con qemu-arm
//   stack_probe <R> <resto> <modulo>      un solo valore di R, una parte dei comandi
#include "cas.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace fx::cas { extern std::size_t stackProbe; }
using namespace fx::cas;

struct Exercise { char kind; const char* command; const char* expected; };
const Exercise kExercises[] = {
#include "cas_reference_cases.inc"
};
const char* const kMore[] = {
    "dsolve(y''+4y'+4y=e^(-2x))", "dsolve(x^2*y''+x*y'-y=ln(x))", "dsolve(y''+y=1/cos(x))", "steps(dsolve(y''-3y'+2y=e^x,0,1,0))", "steps(int(x^2*e^x*sin(x),x))", "int(1/(x^4+x^2+1),x)",
    "study(x*e^(-x^2)+ln(x^2+1))", "study((x^3-3x)/(x^2-1))", "factor(x^12-1)", "expand((x+y+z)^8)", "simplify((((x+1)/(x-1)+1)/((x+1)/(x-1)-1)+1)/(x+1))", "solve(((((x+1)^2+1)^2+1)^2-26)=0,x)",
    "limit((sin(tan(x))-tan(sin(x)))/x^7,x,0)", "taylor(e^(sin(x)*cos(x)),x,0,12)", "eigenvec([[2,1,0,0][1,2,1,0][0,1,2,1][0,0,1,2]])", "inverse([[a,1,2][1,a,3][2,3,a]])", "det([[a,b,c,d][b,c,d,a][c,d,a,b][d,a,b,c]])",
    "√(1+√(1+√(1+√(1+√(1+√(1+x))))))", "diff(√(1+√(1+√(1+√(1+√(1+√(1+x)))))),x)", "((((((((((x+1)^2+1)^2+1)+1)*2+1)*2+1)*2+1)*2+1)*2+1)*2+1)", "system(x+y+z=6,x*y+y*z+x*z=11,x*y*z=6)"};

int main(int argc, char** argv) {
    const std::size_t R = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : StackReserve;
    const int rest = argc > 2 ? std::atoi(argv[2]) : 0, modulus = argc > 3 ? std::atoi(argv[3]) : 1;
    Engine::open();
    std::size_t worst = 0, deepest = 0;
    int stopped = 0, count = 0, index = 0;
    std::string who, deep;
    const auto run = [&](const char* command) {
        if (index++ % modulus != rest) return;
        stackProbe = R;
        static const Memory memory;
        static const Options options;
        EvalTask task(command, memory, options);
        fx::step::Budget budget;
        while (!task.step(budget)) {}
        ++count;
        const std::size_t peak = task.stackPeak(), limit = StackBytes - R;
        if (peak > deepest) { deepest = peak; deep = command; }
        if (peak > limit) { ++stopped; if (peak - limit > worst) { worst = peak - limit; who = command; } }
    };
    for (const Exercise& x : kExercises) run(x.command);
    for (const char* c : kMore) run(c);
    Engine::close();
    std::printf("R=%u calcoli=%d fermati=%d oltre=%u (%s) massimo=%u (%s)\n", static_cast<unsigned>(R), count, stopped, static_cast<unsigned>(worst), who.c_str(), static_cast<unsigned>(deepest), deep.c_str());
}
