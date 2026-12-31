#pragma once
// Interno del CAS (v1.33.0): cio' che cas.cpp, cas_solve.cpp e cas_calculus.cpp condividono.
// Ogni comando di Giac sta nella tabella di cas.cpp (enum G): gli altri file non conoscono
// la sua sintassi.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_verify.hpp"
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace fx::cas {

// Comandi di Giac usati (cas.cpp, kGiac).
enum class G : std::uint8_t {
    Eval, Simplify, Normal, Expand, Factor, FactorInteger, PartFrac, Collect, TrigExpand, TrigLinear, TrigCollect,
    LnExpand, LnCollect, Gcd, Lcm, Quo, Rem, Diff, Integrate, IntegrateBetween, Limit, LimitSide, Taylor, Sum, Product,
    Solve, LinSolve, Determinant, Resultant, Coefficients, Assume, Purge, ExpandLn,
    Inverse, Rank, Desolve, Real, Imaginary,            // v1.34.0
    DeterminantMinors, Groebner, Laplace, InverseLaplace                        // v1.35.0
};

// Esiti che non sono un risultato: chi li lancia ha gia' scritto il messaggio.
struct Message { std::string text; std::string canonical; };          // «diverge», «non esiste…»: e' la risposta
struct Refusal { std::string text; };                                 // «Nessuna forma chiusa trovata»: input invariato
struct Failure { std::string title; int position{-1}, length{0}; };   // Syntax ERROR, Argument ERROR…
struct AskVariable { std::vector<std::string> names; };

// Condizione perche' un'espressione esista: u≠0, u>0, u≥0.
struct Need {
    enum class Kind : std::uint8_t { NonZero, Positive, NonNegative };
    Kind kind;
    E u;
};
enum class Sign : std::int8_t { Negative = -1, Zero = 0, Positive = 1, Undefined = 2, Unknown = 3 };

struct Root {
    E value;
    double at{0};
    bool approximate{false};           // valore ≈
    bool family{false};                // contiene k (intero qualsiasi)
    bool partly{false};                // v1.36.0: con un parametro, vera solo per alcuni valori (noteRoots)
    std::string letter;                // v1.36.0: la lettera della famiglia
};
struct Roots {
    std::vector<Root> list;
    std::vector<E> rejected;           // candidate che non soddisfano l'equazione
    bool all{false};                   // ogni x dove l'equazione esiste
    bool numeric{false};               // trovate anche solo con il metodo numerico: possono mancarne
    std::string restricted;            // v1.35.0: «k≠0», «solo per x>0»: sin(x)/x = 0
    E region;                          // |x|+|x−2| = 2: un intervallo intero di soluzioni
};

struct Segment { E from, to; double lo, hi; E g; };       // v1.35.0: un tratto con la sua formula
struct IntegralRange { std::string x; E a, b; };     // v1.35.0 (CA-87)
// v1.35.0 (CA-80): un autovalore con la base del suo spazio
struct EigenSpace {
    E value;
    double at{0};
    bool approximate{false};
    int algebraic{0};                      // molteplicita'; quella geometrica e' vectors.size()
    std::vector<std::vector<E>> vectors;
    std::vector<E> guards;                 // espressioni con lettere supposte diverse da zero
};
// v1.35.0 (CA-72): f = Q·R, Q periodica (solo seni, coseni e tangenti di x), R senza funzioni periodiche.
struct Wave { E Q, R, T; E rate; };        // rate: R = c·e^(rate·x+b); nullptr se non e' cosi'

class Machine {
public:
    explicit Machine(const Options& options);

    const Options& options;
    Env env;                           // unita' angolare e modo complesso, nessuna variabile
    std::vector<std::string> notes;
    std::vector<E> conditions;         // ipotesi del comando (x>0)

    void note(const std::string& s);
    // Risposta di Giac come espressione; nullptr se non si legge. raw: il testo originale.
    E ask(G command, const std::vector<E>& args, std::string* raw = nullptr);
    // Come ask, per un passaggio di cui si puo' fare a meno: se il motore finisce la pila o la
    // memoria (certe semplificazioni di Giac non finiscono) si riparte e si va avanti senza.
    E attempt(G command, const std::vector<E>& args);
    port::Settings settings;

    // ---- confronti
    bool verified(const E& original, const E& result, bool mayShrink = false);
    Sign sign(const E& constant);                     // segno esatto di un'espressione senza variabili
    bool zero(const E& e);                            // identicamente nulla
    // La piu' semplice tra quelle controllate; nullptr se nessuna passa.
    E best(const E& original, const std::vector<E>& candidates, bool mayShrink = false);
    E simplest(const E& e);                           // semplifica con ogni mezzo sicuro

    // ---- esistenza
    void needs(const E& e, std::vector<Need>& out);
    static E condition(const Need& n);
    void noteLostConditions(const E& original, const E& result);   // «con x≠1»
    // v1.36.0: «con a≠-2», «con a≤1/2»: dove tutte queste condizioni su una sola lettera valgono.
    std::vector<std::pair<std::string, E>> rootRanges;       // lo stesso, soluzione per soluzione
    E lastRange, rootRange;                       // l'intervallo gia' scritto da noteRoots per tutte le soluzioni
    std::vector<std::string> parameterRange(const std::vector<Need>& all, const std::string& name, const char* prefix);
    void noteRoots(const E& lhs, const E& rhs, const std::string& x, const Roots& roots);
    void noteParameters(const E& result, const std::string& except);   // «a≠0»
    bool impliedByAssumptions(const E& c) const;

    // ---- soluzioni (cas_solve.cpp)
    Roots solve(const E& lhs, const E& rhs, const std::string& x);
    E solutionSet(Roots roots, const std::string& x);
    E inequality(const E& relation, const std::string& x);
    E parametricInequality(const E& relation, const std::string& x);     // v1.35.0: i casi vanno in details (cas_param.cpp)
    E parametricLinear(const E& relation, const std::string& x, const E& joined);
    E domain(const E& f, const std::string& x);
    E system(const std::vector<E>& equations, std::vector<std::string> unknowns);
    E mixedSystem(const std::vector<E>& relations, const std::vector<std::string>& unknowns);   // v1.35.0: con disequazioni (cas_more.cpp)
    E numericSolve(const E& lhs, const E& rhs, const std::string& x, const E* from, const E* to);
    static bool elementary(const E& e);               // nessuna funzione speciale, rootof o forma non calcolata
    static bool readable(const E& e);

    // ---- analisi (cas_calculus.cpp)
    E derivative(const E& f, const std::string& x, int order);
    void noteCorners(const E& f, const std::string& x, int order);
    E primitive(const E& f, const std::string& x);
    E definite(const E& f, const std::string& x, const E& a, const E& b);
    E limit(const E& f, const std::string& x, const E& at, int side);
    E taylor(const E& f, const std::string& x, const E& at, int order);
    E sum(const E& f, const std::string& k, const E& a, const E& b, bool product);

    // ---- v1.34.0: matrici con lettere (cas_matrix.cpp), equazioni differenziali e complessi (cas_more.cpp)
    E matrixArgument(const E& e, bool square);        // Argument ERROR o Dimension ERROR se non lo e'
    E matrices(const E& e);                           // somme, prodotti e potenze, nell'ordine scritto
    E determinant(const E& m);
    E inverse(const E& m);
    E transposed(const E& m);
    E rank(const E& m);                               // con i valori del parametro in cui cala, nelle note
    E eigenvalues(const E& m);
    // ---- v1.35.0: cas_linear.cpp
    E rowReduced(const E& matrix, std::vector<std::size_t>& pivots, std::vector<E>& guards);
    void noteGuards(const std::vector<E>& guards);
    E rref(const E& m);
    std::vector<std::vector<E>> nullBasis(const E& m, std::vector<E>& guards);
    void noteRanks(const E& m, bool kernel_);
    E kernel(const E& m);
    E image(const E& m);
    E characteristic(const E& m, const std::string& x);
    std::vector<EigenSpace> eigenSpaces(const E& m, int& missing);      // missing: autovalori complessi non mostrati
    E eigenvectors(const E& m);
    E diagonalized(const E& m);
    std::vector<E> vectorArgument(const E& e);
    E dotProduct(const std::vector<E>& a, const std::vector<E>& b);
    E crossProduct(const std::vector<E>& a, const std::vector<E>& b);
    E vectorNorm(const std::vector<E>& a);
    E vectorAngle(const std::vector<E>& a, const std::vector<E>& b);
    E projection(const std::vector<E>& a, const std::vector<E>& b);
    std::vector<Root> rankDrops(const E& matrix, const std::string& p);
    void parametricSystem(const std::vector<E>& equations, const std::vector<E>& f, const std::vector<std::string>& unknowns, const std::string& p, const E& generic, bool free_);
    // ---- v1.35.0: piu' variabili (cas_multi.cpp). I passaggi vanno in `trail`.
    void told(const std::string& rule, const E& line, const std::string& note = {}, const E& also = nullptr);
    void toldLast(const std::string& rule, const E& line, const std::string& note = {});
    std::vector<std::string> variablesOf(const E& f, const E* given, std::size_t least = 0);
    E partial(const E& f, const std::string& x);
    E gradient(const E& f, const std::vector<std::string>& v);
    E hessian(const E& f, const std::vector<std::string>& v);
    E jacobian(const std::vector<E>& f, const std::vector<std::string>& v);
    E divergence(const std::vector<E>& f, const std::vector<std::string>& v);
    E curl(const std::vector<E>& f, const std::vector<std::string>& v);
    E tangentPlane(const E& f, const std::vector<std::string>& v, const std::vector<E>& at);
    E limitTwo(const E& f, const std::string& x, const std::string& y, const E& a, const E& b);
    E polynomialPoints(const std::vector<E>& equations, const std::vector<std::string>& v, E* curve);
    E criticalPoints(const E& f, const std::vector<std::string>& v);
    E lagrange(const E& f, const E& constraint, const std::vector<std::string>& v);
    E iterated(const E& f, const std::vector<IntegralRange>& ranges);
    // ---- v1.35.0: serie (cas_series.cpp)
    bool alternating(const E& a, const std::string& k, E& b);
    E tail(const E& f, const std::string& k, bool* none = nullptr);
    int character(const E& term, const std::string& k, std::string& why);
    E converges(const E& term, const std::string& k);
    E powerInterval(const E& term, const std::string& k, const std::string& x, bool& all, std::vector<std::string>& remarks);
    E radius(const E& term, const std::string& k, const std::string& x);
    E powerSum(const E& term, const std::string& k, const E& from, const std::string& x);
    E fourierSeries(const E& f, const std::string& x, const E& a, const E& b);
    // ---- v1.35.0: trasformate (cas_transform.cpp)
    std::vector<Segment> segments(const E& f, const std::string& x, const E& a, const E& b, const char* what);
    E laplaceOf(const E& f, const std::string& t, const std::string& s, std::vector<E>& rates, bool tell);
    E laplace(const E& f, const std::string& t, const std::string& s);
    E inverseRational(const E& R, const std::string& s, const std::string& t, bool tell);
    E inverseLaplaceOf(const E& F, const std::string& s, const std::string& t, bool tell);
    E inverseLaplace(const E& F, const std::string& s, const std::string& t);
    E laplaceSolve(const E& equation, const std::string& x, const std::string& y, const std::vector<E>& initial);
    E fourierTransform(const E& f, const std::string& x, const std::string& w);
    E polynomialSystem(const std::vector<E>& relations, const std::vector<std::string>& unknowns);    // v1.35.0 (cas_polysystem.cpp)
    E nonlinear(const std::vector<E>& equations, const std::vector<std::string>& unknowns);
    E differential(const E& equation, const std::string& x, const std::string& y, const std::vector<E>& initial);
    E basicDifferential(const E& equation, const std::string& x, const std::string& y, const std::vector<E>& initial);
    E differentialSystem(const E& first, const E& second, std::string t, const std::vector<E>& initial);   // v1.35.0 (cas_ode.cpp)
    std::vector<Detail> trail;                        // passaggi dell'ultima equazione differenziale
    bool explaining{false};                           // si calcola per steps(…)
    E rectangular(const E& z);                        // a+bi
    E polarForm(const E& z);                          // r·e^(iθ), θ in radianti
    E complexRoots(const E& z, int n);
    // ---- v1.34.0: studio di funzione (cas_study.cpp) e parti che servono anche altrove
    std::vector<Detail> details;                      // STEPS e STUDY: vanno in Result::details
    Plot plot;
    void study(const E& f, const std::string& x);
    void studyWithParameter(const E& f, const std::string& x, const std::string& p);   // v1.35.0 (cas_study_param.cpp)
    void explain(const std::function<void(class Steps&)>& write);   // STEPS (cas_steps.cpp): riempie details, o dice che non ci sono
    static E simplerInput(const E& f);                // forma canonica senza semplificare: x²/x resta con il suo dominio
    E region(const std::vector<Need>& needs, const E* relation, const std::string& x);
    // Periodo di f in x (una funzione di soli seni, coseni e tangenti di x); nullptr se non ce n'e' uno.
    E period(const E& f, const std::string& x);
    std::optional<Wave> wave(const E& f, const std::string& x);        // cas_waves.cpp
    // x→±∞ di Q·R: 1 il limite e' `out`, -1 non esiste (oscilla), 0 non si sa
    int waveLimit(const E& f, const std::string& x, int side, E& out);
    void waveRoots(const E& f, const std::string& x, Roots& out);
    // I valori di una famiglia a+kS dentro [0, T): esatti, in ordine.
    std::vector<Root> members(const Root& family, const E& T);
    bool definedNear(const E& f, const std::string& x, double at, int side);

private:
    enum class LimitState : std::uint8_t { Value, Oscillates, Unknown };
    E primitiveHere(const E& f, const std::string& x);   // nell'unita' angolare di adesso
    LimitState oneSided(const E& f, const std::string& x, const E& at, int side, E& out);
    int limitTrend(const E& f, const std::string& x, const E& at, int side, const E& value);
    E flatRegion(const E& f, const std::string& x, const std::vector<Root>& known);
    std::vector<E> circular(const E& f, const std::string& x);   // equazioni in sin x e cos x (t = sin x, cos x, tan(x/2))
    std::vector<E> candidates(const E& lhs, const E& rhs, const std::string& x);
    int accepts(const E& lhs, const E& rhs, const std::string& x, const E& value);
};

// Punto numerico di un'espressione costante; nessun valore se non e' reale e finita.
std::optional<double> constantValue(const E& e, const Env& env);
bool isPolynomial(const E& e, const std::string& x);
bool isMatrix(const E& e);                                 // un elenco di righe uguali
bool containsMatrix(const E& e);
extern const char* const NotEqual;
extern const char* const LessEqual;
extern const char* const GreaterEqual;
extern const char* const Approx;

} // namespace fx::cas
