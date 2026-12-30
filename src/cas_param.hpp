#pragma once
// Interno del CAS (v1.35.0): discussione secondo un parametro. I valori critici dividono la retta del
// parametro in intervalli e punti; in un intervallo la risposta ha una sola forma, e due vicini con la
// stessa forma si uniscono.
#include "cas_internal.hpp"
#include <numeric>

namespace fx::cas {

struct ParamCase {
    int lo{-1}, hi{-1};                    // indici dei valori critici; -1: infinito da quel lato
    bool withLo{false}, withHi{false};
    bool point() const noexcept { return lo >= 0 && lo == hi; }
};
class Parameter {
public:
    Parameter(Machine& machine, std::string name) : m(machine), p(std::move(name)) {}
    Machine& m;
    const std::string p;
    std::vector<Root> critical;            // in ordine

    // Gli zeri di g(p): lancia Refusal se non sono in numero finito ed esatti.
    void add(const E& g);
    std::size_t intervals() const noexcept { return critical.size() + 1; }
    ParamCase interval(std::size_t i) const { return {static_cast<int>(i) - 1, i < critical.size() ? static_cast<int>(i) : -1, false, false}; }
    ParamCase at(std::size_t i) const { return {static_cast<int>(i), static_cast<int>(i), true, true}; }
    // Un valore del parametro nel caso, 0<t<1: un razionale semplice.
    E sample(const ParamCase& c, double t) const;
    E condition(const ParamCase& c) const;   // p>0, 1<p and p≤2, p=0; nullptr: ogni valore
    std::string title(const ParamCase& c) const;   // «Se a>0»
    bool allowed(const ParamCase& c) const;        // compatibile con le ipotesi del comando (a>0)
    // I casi in ordine di lettura: >0, <0, =0 con un solo valore critico, altrimenti crescenti.
    static void arrange(std::vector<ParamCase>& cases, const std::vector<Root>& critical, std::vector<std::size_t>& order);
};
// x>1/a con a=2: ogni estremo semplificato.
E substituted(Machine& m, const E& set, const std::string& name, const E& value);
// Le due radici di a·x²+b·x+c come formule, senza radici sotto la linea di frazione e senza |q|: √(q²r)
// si scrive q√r, e i due segni coprono tutti i casi. delta: il discriminante.
void quadraticRoots(Machine& m, const E& a, const E& b, const E& c, E& delta, E out[2]);
// I due insiemi di x (relazioni; nullptr: vuoto o tutto, secondo `all`) sono lo stesso?
struct XSet { E set; bool all{false}; bool none() const noexcept { return !set && !all; } };
bool sameSet(Machine& m, const XSet& a, const XSet& b, const std::string& x);

} // namespace fx::cas
