#pragma once
// Controllo dei risultati del CAS con i numeri (v1.33.0, solo Pimoroni Pico Plus 2 W;
// PROGETTO_CAS.md §5.6). Un valutatore proprio, che non usa Giac: ogni valore porta con se'
// una stima del suo errore, cosi' due numeri si confrontano senza tolleranze scelte a caso
// e un punto mal condizionato e' «non conclusivo» invece che un falso allarme.
#include "cas_expr.hpp"
#include "cas_state.hpp"
#include <functional>
#include <limits>
#include <optional>

namespace fx::cas {

struct Value {
    enum class State : std::uint8_t { Ok, Undefined, Unknown };   // Unknown: fuori scala o funzione non nota
    State state{State::Undefined};
    std::complex<double> z{};
    double error{0};                                              // errore assoluto stimato
    bool tiny{false};                                             // Unknown perche' piu' piccolo di 1E-250 (e^-1000)
    bool ok() const noexcept { return state == State::Ok; }
    double real() const noexcept { return z.real(); }
};

struct Env {
    std::vector<std::pair<std::string, double>> values;
    AngleUnit angle{AngleUnit::Radian};
    bool complexNumbers{false};                                   // no: √−1 e ln(−1) non esistono
    void set(const std::string& name, double v);
    const double* find(const std::string& name) const noexcept;
};

Value evaluate(const E& e, const Env& env);
// Vero/falso di una condizione (=, <, …, e, o); nessun valore se non e' definita o conclusiva.
std::optional<bool> holds(const E& condition, const Env& env);

enum class Match : std::uint8_t { Same, Different, Unknown };
Match compare(const Value& a, const Value& b) noexcept;

// a e b hanno lo stesso valore: in almeno `points` punti dove a esiste e valgono le
// condizioni, e in nessuno sono diversi. mayShrink: b puo' non esistere dove a esiste.
struct Check { bool ok{false}; int agreed{0}, tried{0}; std::string where; };
struct CheckOptions { int points{8}; bool mayShrink{false}; std::vector<E> conditions; };
Check equalValues(const E& a, const E& b, const Env& base, const CheckOptions& options = {});
// Punti di prova per le variabili di `names`: il k-esimo.
void samplePoint(const std::vector<std::string>& names, int k, Env& env);
// v1.36.0 (R-38): punti ai lati degli zeri di cio' che sta sotto una radice o in un valore assoluto. La
// forma cambia li', e i punti sparsi possono non cadere mai nel tratto giusto: √((√(4a+1)-1)²/4) per -1/4<a<0.
std::vector<Env> borderPoints(const std::vector<E>& expressions, const std::vector<std::string>& names, const Env& env);
// v1.35.0: con ipotesi come 0<x e x<1 porta i valori fuori dall'intervallo dentro di esso.
void fitPoint(const std::vector<E>& conditions, Env& env);

// Derivata numerica (differenze centrali estrapolate); Undefined se f non e' definita vicino.
Value slope(const E& f, const std::string& x, double at, const Env& env);

// ∫ di f tra a e b (anche infiniti) con la quadratura doppia esponenziale: sopporta
// singolarita' integrabili agli estremi. converged: due livelli successivi concordano.
struct Quadrature { bool converged{false}; double value{0}, error{0}; };
Quadrature integrateNumeric(const E& f, const std::string& x, double a, double b, const Env& env);

// Radici reali di f tra a e b (cambi di segno e minimi che toccano zero), in ordine.
// complete: falso se la ricerca puo' averne perse.
std::vector<double> findRoots(const E& f, const std::string& x, double a, double b, const Env& env, int steps = 400);
// Affina una radice vicino a x0; nessun valore se non converge.
std::optional<double> refineRoot(const E& f, const std::string& x, double x0, const Env& env);

} // namespace fx::cas
