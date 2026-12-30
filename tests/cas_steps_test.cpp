// CAS (v1.34.0): CA-53, passaggi. Ogni esercizio deve avere i passaggi, l'ultima riga deve
// essere il risultato del CAS e ogni riga deve essere vera. Il controllo (cas_steps_judge.hpp) e'
// scritto a parte e non usa ne' Giac ne' i controlli di cas_steps: derivate e limiti si calcolano con i
// numeri, gli integrali con una quadratura, le equazioni sostituendo.
// Con "-" legge comandi da stdin.
#include "cas.hpp"
#include "cas_steps_judge.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>

using namespace fx;
using namespace fx::cas;
using namespace casjudge;
namespace {
#include "cas_steps_cases.inc"
void check(const Case& c, std::map<char, std::pair<int, int>>& tally) {
    const bool relation = c.kind == 'E' || c.kind == 'Q';
    std::string command = c.command;
    if (relation && command.find("solve(") != 0) command = command.size() > 2 && command.compare(command.size() - 2, 2, ",x") == 0 ? "solve(" + command + ")" : "solve(" + command + ",x)";
    const Result direct = calc(command), r = calc("steps(" + std::string(c.command) + ")");
    const std::string bad = judge(c, command, direct, r);
    ++tally[c.kind].first;
    tally[c.kind].second += bad.empty();
    testutil::report(bad.empty(), c.command, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        for (std::string s; std::getline(std::cin, s);) std::cout << s << "  => " << show(calc(s)) << "\n" << std::flush;
        return 0;
    }
    std::map<char, std::pair<int, int>> tally;
    for (const Case& c : kSteps) check(c, tally);
    Engine::close();
    Engine::open();
    // Se una strada non si trova: solo il risultato, e lo si dice
    for (const char* t : {"steps(int(1/sqrt(x^2+4)))", "steps(solve(x*e^x=2))", "steps(diff(floor(x)))"}) {
        const Result r = calc(t);
        CHECK(r.details.empty() && (r.state == Result::State::Refused || (!r.notes.empty() && r.notes.back().find("passaggi non trovati") == 0)));
    }
    // Un comando senza passaggi, un errore di sintassi
    CHECK(calc("steps(taylor(e^x,x,0,3))").state == Result::State::Error);
    CHECK(calc("steps(x^2+)").state == Result::State::Error);
    // La sessione dopo i passaggi e' come prima
    CHECK(calc("factor(x^2-1)").text == "(x-1)*(x+1)" && calc("factor(x^2-1)").details.empty());
    Engine::close();
    int all = 0;
    for (const auto& [k, t] : tally) { std::printf("  %c: %d su %d\n", k, t.second, t.first); all += t.second; }
    CHECK(all >= 200 && tally['F'].second >= 50);          // richiesta: 200 esercizi con passaggi, 50 scomposizioni
    return testutil::finish("cas_steps_test");
}
