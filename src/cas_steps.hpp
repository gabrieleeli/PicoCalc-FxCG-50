#pragma once
// Interno di STEPS (v1.34.0, CA-53): i passaggi li scrive il nostro codice; Giac serve solo per
// il risultato finale e per calcoli intermedi. Ogni riga ha un legame con quella prima e un
// controllo che non dipende dalla regola che l'ha scritta (Steps::check…). Una riga falsa o una
// strada non trovata lanciano NoSteps: si mostra solo il risultato, e lo si dice.
#include "cas_internal.hpp"

namespace fx::cas {

struct NoSteps {};
using Link = Detail::Link;
struct Step {
    Link link{Link::Equal};
    std::string rule;
    E line, also;                          // also: solo per Fact, «line ⇔ also»
    std::string note;
};

class Steps {
public:
    explicit Steps(Machine& machine) : m(machine) {}
    Machine& m;
    std::vector<Step> out;

    void start(const E& e, const std::string& rule = "Si parte da") { out.push_back({Link::Start, rule, e, nullptr, {}}); }
    void put(Link link, const std::string& rule, const E& line, const std::string& note = {}, const E& also = nullptr) {
        if (link == Link::Equal && !out.empty() && out.back().line && link == out.back().link && same(out.back().line, line)) return;   // niente righe uguali
        out.push_back({link, rule, line, also, note});
        if (out.size() > MaxDetails - 4) throw NoSteps{};
        Job::checkpoint();
    }
    void equal(const std::string& rule, const E& line, const std::string& note = {}) { put(Link::Equal, rule, line, note); }
    void fact(const std::string& rule, const E& line, const std::string& note = {}, const E& also = nullptr) { put(Link::Fact, rule, line, note, also); }

    // ---- gli argomenti: riempiono `out`; result e' la risposta del CAS (gia' controllata)
    void factor(const E& e, const E& result);
    void derivative(const E& f, const std::string& x, int order, const E& result);
    void integral(const E& f, const std::string& x, const E* a, const E* b, const E& result);     // result nullo: «diverge»
    void limit(const E& f, const std::string& x, const E& at, int side, const E& result, const std::string& message);
    void equation(const E& lhs, const E& rhs, const std::string& x, const E& result, const std::string& message);
    void system(const std::vector<E>& equations, const std::vector<std::string>& unknowns, const E& result, const std::string& message);
    void inequality(const E& relation, const std::string& x, const E& result, const std::string& message);

    // ---- v1.35.0: matrici (cas_steps_matrix.cpp)
    void determinant(const E& matrix, const E& result);
    void inverse(const E& matrix, const E& result, const std::string& message);
    void rank(const E& matrix, const E& result, const std::vector<std::string>& notes);
    void matrixProduct(const E& e, const E& result);
    std::vector<std::vector<E>> reduce(std::vector<std::vector<E>> a, std::size_t columns, bool full, std::vector<std::size_t>& pivots);

    // ---- v1.35.0: cas_steps_more.cpp
    void simplification(const E& e, const E& result);
    void domain(const E& f, const std::string& x, const E& result, const std::string& message);
    void inequalitySystem(const std::vector<E>& relations, const std::string& x, const E& result, const std::string& message);
    void nonlinearSystem(const std::vector<E>& equations, const std::vector<std::string>& unknowns, const E& result, const std::string& message);

    // ---- v1.35.0: cas_steps_linear.cpp
    void reducedForm(const E& matrix, const E& result);
    void nullSpace(const E& matrix, const E& result, const std::string& message);
    void columnSpace(const E& matrix, const E& result);
    void characteristic(const E& matrix, const std::string& x, const E& result);
    void eigen(const E& matrix, const E& result, const std::string& message, bool diagonal);
    void vectors(const std::string& f, const std::vector<E>& a, const std::vector<E>& b, const E& call, const E& result);
    void parametricSystem(const std::vector<E>& equations, const std::vector<std::string>& unknowns, const std::vector<Detail>& cases, const E& result, const std::string& message);

    // ---- controlli: lanciano NoSteps se una riga non e' vera
    void checkEqual(const E& result);                                                // espressioni con lo stesso valore
    void checkPrimitives(const E& f, const std::string& x, const std::vector<std::pair<std::string, E>>& changes);   // t = φ(x)
    void checkEquations(const E& lhs, const E& rhs, const std::string& x, const E& result);
    void checkInequalities(const E& relation, const std::string& x, const E& result);
    void checkFacts();
    void checkCircle(const E& solutions, const E& equality, const std::string& x);
    void equalOrLast(const E& result);
    E points_;

    // d/dx, ∫ e lim ancora scritti in una riga, calcolati: per confrontare due righe.
    E resolved(const E& line);
};

// Un prodotto come elenco di fattori, una somma come elenco di termini.
std::vector<E> factorsOf(const E& e);
std::vector<E> termsOf(const E& e);
// e = a·x + b con a e b senza x.
bool linearIn(Machine& m, const E& e, const std::string& x, E& a, E& b);
// Numeratore e denominatore di un prodotto con potenze negative.
void fraction(const E& e, E& top, E& bottom);

} // namespace fx::cas
