#pragma once
#include "exact.hpp"
#include "expression_ast.hpp"
#include "memory.hpp"
#include "value.hpp"
#include <complex>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace fx {

// Dove si e' verificato un errore: un intervallo di byte del testo analizzato
// (posizione < 0: sconosciuta). Il parser lo indica per gli errori di sintassi;
// per gli errori della valutazione e' l'intervallo della sotto-espressione che
// non riesce (EvalInfo).
struct ErrorLocation {
    int position{-1};
    int length{0};
    bool known() const noexcept { return position >= 0; }
};

// Casio-style error classes. All are std::runtime_error/std::domain_error
// subclasses so existing callers that catch std::exception keep working.
struct SyntaxError : std::runtime_error {
    using std::runtime_error::runtime_error;
    SyntaxError(const std::string& what, int position, int length = 0) : std::runtime_error(what), where{position, length} {}
    ErrorLocation where;
};
struct MathError : std::domain_error {
    using std::domain_error::domain_error;
    MathError(const std::string& what, int position, int length = 0) : std::domain_error(what), where{position, length} {}
    ErrorLocation where;
};
struct NonRealError : MathError { using MathError::MathError; };
// fx-CG50 "Dimension ERROR": dimensioni di matrici, vettori o liste non adatte all'operazione.
struct DimensionError : MathError { using MathError::MathError; };
// fx-CG50 "Invalid Type" / "Input value must be a matrix...": tipo di valore sbagliato per l'operazione.
struct TypeError : MathError { using MathError::MathError; };

// v1.36.0 (R-03): AC durante un calcolo lungo (manuale 2-28, 2-34, 2-35). Non e' un MathError: chi
// campiona una funzione e salta i punti fuori dominio non deve scambiarlo per un punto da saltare.
struct BreakError : std::runtime_error { BreakError() : std::runtime_error("Break: calcolo interrotto (AC)") {} };
// Chi guida i tasti (Firmware) dice al motore come sapere se AC e' premuto; il motore lo chiede
// ogni 32 valutazioni di Σ, Π, ∫, d/dx, Solve, SolveN, FMin, FMax e Seq. nullptr: mai.
using BreakAsk = bool (*)(void* owner);
void setBreakAsk(BreakAsk ask, void* owner) noexcept;
void pollBreak();                                             // lancia BreakError

enum class ComplexMode : std::uint8_t { Real = 0, Rectangular = 1, Polar = 2 };

// Variables bound by the caller (graph X, polar theta, parametric T, surface Y).
struct Binding { const char* name{}; double value{}; };

// Read-only access to variables owned by other applications (V-Window,
// Table range, ...). The workspace implements it; names are lower-case and
// listed by systemVariableNames().
class NameResolver {
public:
    virtual ~NameResolver() = default;
    virtual bool resolve(const std::string& lowerName, double& out) const = 0;
};

// Graph functions referenced from an expression (fx-CG50 VARS > GRAPH):
// "@Y1" = Y1(x), "@Y1(@Y2)" = composite Y1(Y2(x)), "@Y1(A=2)" = Y1 with the
// coefficient A replaced by 2. The canonical text marks a reference with '@'
// (typed letters "Y1" still mean Y*1, as on the calculator). Kinds: Y (Y= and
// Y inequalities), R (r=), XT/YT (parametric), X (X= and X inequalities),
// index 1..20. The GRAPH/TABLE engine implements the resolver; elsewhere a
// reference is a Math ERROR.
class FunctionResolver {
public:
    virtual ~FunctionResolver() = default;
    // lowerName without '@' ("y3", "xt2"). Returns the parsed body and the name
    // of the variable bound by the positional argument ("x", "theta", "t", "y"),
    // or nullptr when the function is not defined.
    virtual const ast::Node* function(const std::string& lowerName, const char*& variable) const = 0;
};
constexpr int MaxFunctionReferenceDepth = 5;       // fx-CG50: a composite function has at most 5 functions
// True for a valid reference word without the '@' marker ("y1", "xt20", ...).
bool isFunctionReferenceName(const std::string& lowerName) noexcept;

// Matrici, vettori e liste del chiamante (li fornisce il workspace: Mat A-Z,
// Vct A-Z, List 1-26 e le memorie delle risposte MatAns, VctAns, ListAns).
// Senza risolutore un riferimento e' un Math ERROR.
class CollectionResolver {
public:
    virtual ~CollectionResolver() = default;
    enum class Memory : std::uint8_t { Mat = 0, Vct = 1, List = 2, Equation = 3 };
    static constexpr int Answer = -1;            // indice di MatAns / VctAns / ListAns
    // Memory::Equation (v1.12.0, VARS › EQUATION della fx-CG50): matrici dei
    // risultati e dei coefficienti di EQUATION, in sola lettura.
    enum EquationMatrix : int { SimRes = 0, SimCoef = 1, PlyRes = 2, PlyCoef = 3 };
    static constexpr int Slots = 26;             // A..Z, List 1..26 (indice 0..25)
    // Copia il valore memorizzato; false quando la memoria non e' definita ("None").
    virtual bool collection(Memory memory, int index, CalcValue& out) const = 0;
    // v1.12.0: indice 0..25 della lista con il sottonome indicato (List "QTY"),
    // -1 se nessuna lista ha quel nome.
    virtual int listByName(const std::string& subName) const { (void)subName; return -1; }
    // v1.13.0: matrici di VARS calcolate da un'altra modalita' (TABLE Result,
    // nome "tbl_result"; VARS › EQUATION passa da collection(Memory::Equation)).
    virtual bool special(const std::string& lowerName, CalcValue& out) const { (void)lowerName; (void)out; return false; }
#if FXAI_MODE_SPREADSHEET
    // v1.29.0 (Plus): celle di Spreadsheet per i comandi CellMin(...CellProd( e per
    // i confronti <cella>=ERROR, =BLANK, =<testo>. cellRange aggiunge a `out` i
    // numeri dell'intervallo ("range_a1_b5" o "cell_a1"): vuote e testi non
    // contano, una cella in errore lancia il suo errore. false: niente celle qui.
    enum class CellClass : std::uint8_t { Blank = 0, Number, Text, Error };
    virtual bool cellRange(const std::string& lowerName, std::vector<double>& out) const { (void)lowerName; (void)out; return false; }
    // Stato di una cella e testo mostrato (solo per Text).
    virtual bool cellClass(const std::string& lowerName, CellClass& kind, std::string& text) const { (void)lowerName; (void)kind; (void)text; return false; }
#endif
};
// True per i nomi delle matrici di VARS di special() ("tbl_result").
bool isSpecialCollectionName(const std::string& lowerName) noexcept;

// v1.12.0: servizi che il valutatore chiede al chiamante per alcune funzioni
// di Run-Matrix: PxlTest( (stato di un pixel della schermata del grafico) e
// la function memory f1-f20 (testo dell'espressione memorizzata).
class ServiceResolver {
public:
    virtual ~ServiceResolver() = default;
    // 1 se il pixel (riga 1..282, colonna 1..320) della schermata del grafico e' acceso.
    virtual int pixelTest(int row, int column) const { (void)row; (void)column; return 0; }
    // Testo della function memory n (1..20), vuoto se non definita.
    virtual std::string functionMemory(int n) const { (void)n; return {}; }
#if FXAI_MODE_FINANCIAL
    // v1.28.0 (Plus): SET UP di Financial per le funzioni di OPTN › FINANCE
    // (Payment, Date Mode, Periods/YR.) e salvataggio di argomenti e risultato
    // di Cmpd_… nelle variabili n, I%, PV, PMT, FV, P/Y, C/Y (manuale 8-49).
    struct FinanceSetup { bool begin{false}, days360{false}, semi{false}; };
    virtual FinanceSetup financeSetup() const { return {}; }
    virtual void storeTvm(const double values[7]) const { (void)values; }
#endif
};

// Facts about one evaluation that the caller may want to show.
struct EvalInfo {
    bool numerical{};      // an iterative numerical method (integral, d/dx, SOLVE) produced the value
    bool moreSolutions{};  // v1.36.0: SolveN si e' fermato alla decima soluzione (guida 3.60, 2-28)
    ErrorLocation error;   // sotto-espressione in valutazione quando e' stato lanciato un errore
};

struct EvalContext {
    static constexpr std::size_t MaxBindings = 4;
    const CalculatorMemory* memory{};
    Binding bindings[MaxBindings]{};
    std::uint8_t bindingCount{};
    ComplexMode complexMode{ComplexMode::Real};
    const NameResolver* names{};
    const FunctionResolver* functions{};
    const CollectionResolver* collections{};
    EvalInfo* info{};
    // Modalita' Base-N intera della fx-CG50 (v1.11.0): 0 = calcolo normale,
    // 2/8/10/16 = interi a 32 bit in complemento a due (+ − × ÷ interi, And,
    // Or, Xor, Xnor bit a bit, Not, Neg; fuori intervallo: Math ERROR). Va
    // usata con complexMode Real e con un albero di parseExpression(testo, base).
    std::uint8_t integerBase{0};
    // v1.12.0: SET UP Display per Rnd (0 Norm1, 1 Norm2, 2 Fix, 3 Sci, 4 Eng; cifre di Fix/Sci).
    std::uint8_t displayMode{0};
    std::uint8_t displayDigits{0};
    // v1.36.0 (R-10): Complex Mode Real con un numero immaginario nell'espressione (manuale 2-35, *1):
    // si calcola con i complessi, ma una funzione di argomenti reali che non da' un reale resta un
    // Non-Real ERROR (ln 2i vale, ln 2i + ln(-2) no).
    bool realArguments{false};
    const ServiceResolver* services{};
    EvalContext& bind(const char* name, double value);
};

// Nomi VARS › EQUATION (v1.12.0): "SimRes", "SimCoef", "PlyRes", "PlyCoef"
// (con queste maiuscole, come li inserisce il menu VARS) -> indice
// CollectionResolver::EquationMatrix, -1 per gli altri testi.
int equationMatrixIndex(const std::string& name) noexcept;
const char* equationMatrixName(int index) noexcept;

// Shared variable names resolved through EvalContext::names
// ("xmin", "xmax", "xdot", ..., "tblstart", "list1".."list6"); nullptr-terminated.
const char* const* systemVariableNames() noexcept;

// Overflow della fx-CG50: un risultato con |x| >= 10^100 e' un Math ERROR (manuale 2-4).
constexpr double MaxMagnitude = 1e100;
// Argomenti al massimo di una funzione (Amt_BAL( ne ha 7).
#if FXAI_MODE_FINANCIAL
// v1.28.0 (Plus): Bond_PRC( e Bond_YLD( ne hanno 9 (manuale 8-50).
constexpr std::size_t MaxCallArguments = 9;
#else
constexpr std::size_t MaxCallArguments = 8;
#endif

// Limits that keep parsing and evaluation within the 32 KB stack of the RP2350.
// Longer input raises "Memory ERROR", deeper nesting "Stack ERROR".
constexpr std::size_t MaxExpressionTokens = 320;   // lexer tokens per expression
constexpr int MaxExpressionNesting = 32;           // parentheses, signs, exponents, arguments

// Trasforma il testo lineare nell'AST canonico (nodi Binary/Unary/Call/Group/
// Token, piu' le matrici e le liste letterali). Matrici, vettori e liste sono
// valori di prima classe della stessa grammatica:
//   [[1,2][3,4]]  {1,2,3}  Mat A  Vct B  List 1  Mat Ans  Mat A[1,2]  List 1[3]
// Ogni nodo registra il suo intervallo nel testo (ast::Node::pos/len) e se
// contiene collezioni (ast::FlagCollection). Lancia SyntaxError con la
// posizione del token che non si puo' usare, o MathError per i limiti sopra.
ast::NodePtr parseExpression(const std::string& expression);
// Base-N (v1.11.0): i numeri senza prefisso sono interi a 32 bit nella base
// indicata (2, 8, 10, 16; in 16 una parola di sole cifre A-F e' un numero);
// prefissi 0d, 0x, 0b, 0o per un singolo numero; Hex/Bin/Oct in complemento
// a due (FFFFFFFF = -1). integerBase 0 equivale a parseExpression(testo).
//
// Sintassi aggiunta nella v1.11.0 anche nel calcolo normale: simboli
// ingegneristici postfissi "#k" "#M" "#G" "#T" "#m" "#u" (µ) "#n" "#p" "#f"
// (2#k = 2000), frazioni lineari "2⌟3" e "1⌟2⌟3", Xnor e Neg(.
ast::NodePtr parseExpression(const std::string& expression, unsigned integerBase);
//
// Sintassi aggiunta nella v1.12.0 (stesso lexer, stesso parser):
//   "testo"              stringa (List "QTY", InvNormCD("L",...), Str)
//   List "QTY"           lista per sottonome
//   10[cm]▶[in]          conversione metrica (OPTN › CONVERT)
//   2∠30                 complesso in forma polare
//   30ʳ  50ᵍ             angolo in radianti / gradi centesimali
//   2°20′30″             gradi, minuti, secondi
//   #P #E                simboli ingegneristici 10^15 e 10^18
//   v_a ... v_z          variabile A-Z scritta esplicitamente (Base-N Hex)
//   r_var  theta         le variabili r e θ
//   Ran# 3               sequenza n di Ran#
// e le funzioni della libreria (calc_library.hpp): solve_n, f_min, f_max,
// ran_list, ran_samp, prob_p..prob_t, num_rnd, distribuzioni, x_hat, y_hat,
// s_dev, stat_var, funzioni TVM, pxl_test, f_1..f_20 (function memory).

// v1.15.0 (F8): opzioni dello stesso lexer e dello stesso parser.
//  * cellReferences: A1..Z999 (anche $A$1) diventano la variabile "cell_a1"
//    (risolta da NameResolver) e A1:B5 l'intervallo "range_a1_b5" (una lista
//    da CollectionResolver::special), come nelle formule di Spreadsheet.
//  * boundNames: nomi scelti dal chiamante (le variabili di un programma,
//    sensibili alle maiuscole) restano una parola sola: "raggio" diventa la
//    variabile "var_raggio", risolta da NameResolver (bind::BindingResolver).
#if FXAI_MODE_CAS
//  * symbolic (v1.33.0, Plus): testo del CAS. Vale solo l'elenco di nomi dato: ogni altra
//    lettera e' una variabile (maiuscole e minuscole diverse) e xy = x*y; f(x) e' una
//    chiamata se f e' tra le funzioni dell'utente. In piu': ∞ ("inf") e il confronto ≈.
//    engine: risposte del motore, dove una parola intera sconosciuta e' un nome (n_0) o una
//    funzione (rootof). Il numero di token arriva a maxTokens; l'annidamento resta quello.
struct SymbolicNames {
    // maxArgs 0: una costante. attached (v1.35.0): un nome solo davanti a «(», altrove lettere.
    struct Name { const char* name; std::uint8_t minArgs, maxArgs; bool attached{false}; };
    struct Alias { const char* word; const char* name; };               // «grad» -> gradient, per i messaggi
    const Name* names{nullptr};
    std::size_t count{0};
    const std::vector<std::string>* functions{nullptr};
    bool engine{false};
    std::size_t maxTokens{320};
    const Alias* aliases{nullptr};
    std::size_t aliasCount{0};
    const char* alias(const std::string& word) const noexcept;
    const char* similar(const std::string& word) const noexcept;        // il nome piu' vicino, nullptr se non c'e'
    const Name* find(const std::string& word) const noexcept;
    bool isFunction(const std::string& word) const;
};
#endif
struct ParseOptions {
    unsigned integerBase{0};
    bool cellReferences{false};
    const std::vector<std::string>* boundNames{nullptr};
    // v1.36.0 (R-12): Input/Output Line: 2^3^2 = (2^3)^2 = 64 (manuale 2-16). In Math l'esponente
    // sta in alto, quindi 2^(3^2) = 512, ed e' anche la lettura di ogni altro testo.
    bool leftPower{false};
#if FXAI_MODE_CAS
    const SymbolicNames* symbolic{nullptr};
#endif
};
ast::NodePtr parseExpression(const std::string& expression, const ParseOptions& options);
bool isCellVariableName(const std::string& lowerName) noexcept;   // "cell_b12"
bool isCellRangeName(const std::string& lowerName) noexcept;      // "range_a1_b5"
#if FXAI_MODE_SPREADSHEET
// v1.29.0 (Plus), sempre con cellReferences: una lettera seguita da 1-999 e' un
// riferimento anche attaccata ad altro ("sinA1", "2A1", "A1B2"); "?" al posto
// della colonna o della riga e' un riferimento uscito dal foglio ("cellmark_out",
// Range ERROR quando si valuta); ERROR e BLANK si confrontano con una cella
// (= o ≠), come i testi "..."; CellIf( CellMin( CellMax( CellMean( CellMedian(
// CellSum( CellProd( sono i comandi di 9-19.
// Posizioni dei riferimenti nel testo, dallo stesso lexer (per COPY, CUT, FILL,
// INSERT, DELETE). Lancia SyntaxError se il testo non e' leggibile.
struct CellToken { std::size_t pos{0}, len{0}; bool range{false}; };
std::vector<CellToken> cellTokens(const std::string& text);
#endif

// Valore di una frazione come e' stata scritta con Simplify Manual (v1.12.0):
// le operazioni tra interi e frazioni non riducono il risultato (somma e
// differenza sul minimo comune multiplo dei denominatori, prodotto e
// quoziente sui prodotti, potenze intere termine per termine). False quando
// l'espressione contiene altro (decimali, funzioni, variabili...).
bool evaluateUnreducedFraction(const ast::Node& parsed, std::int64_t& numerator, std::int64_t& denominator);

// Stack bytes one evaluation may use before it stops with "Stack ERROR". This
// is a safety net behind the parser limits; the firmware sets it at build time
// (FXAI_EVAL_STACK_BUDGET) and tests may lower it.
void setEvalStackBudget(std::size_t bytes) noexcept;
std::size_t evalStackBudget() noexcept;

// Evaluates a parsed AST. evaluateReal() throws NonRealError when a real
// result does not exist; evaluateComplex() uses principal branches.
double evaluateReal(const ast::Node& parsed, const EvalContext& context);
Complex evaluateComplex(const ast::Node& parsed, const EvalContext& context);
// Vero se l'espressione ha un numero immaginario: i oppure un Ans complesso (R-10).
bool hasImaginary(const ast::Node& parsed, const EvalContext& context) noexcept;
// Evaluates according to context.complexMode.
Complex evaluateValue(const ast::Node& parsed, const EvalContext& context);
// Valuta un'espressione il cui risultato puo' essere un numero, una lista, una
// matrice o un vettore (context.complexMode sceglie elementi reali o complessi).
// I valutatori scalari accettano le stesse espressioni quando il risultato e'
// un numero (Det, DotP, Norm, Mat A[1,2]...) e altrimenti lanciano TypeError.
// Dimensioni e tipi incompatibili lanciano DimensionError / TypeError.
CalcValue evaluateAny(const ast::Node& parsed, const EvalContext& context);

// Exact evaluation of the same AST with rationals, surds (a√b/c ± d√e/f) and
// rational multiples of π (see exact.hpp). Returns false when any step has no
// exact form (transcendental functions, numerical calculus, random numbers,
// variables holding approximate values...); it never throws and never
// approximates. decimalInput is set when the expression contains a plain
// decimal literal or a value that came from one (fx-CG50: such results are
// shown as decimals, S<->D converts them).
bool evaluateExact(const ast::Node& parsed, const EvalContext& context, exact::Value& out, bool* decimalInput = nullptr);
// Valutazione esatta di un'espressione con risultato lista, matrice o vettore:
// un valore esatto per elemento (per righe, stessa forma di evaluateAny()).
// Tutto o niente: false quando un elemento non ha forma esatta. Le matrici
// memorizzate partecipano solo con elementi interi (un double intero e' esatto).
struct ExactCollection {
    ValueType type{ValueType::Scalar};
    std::uint16_t rows{0}, cols{0};
    std::vector<exact::Value> elements;
    bool decimal{false};               // l'espressione conteneva un numero decimale
};
bool evaluateExactAny(const ast::Node& parsed, const EvalContext& context, ExactCollection& out);

// Parsed-once expression for graphs, tables and solvers.
class CompiledExpression {
public:
    CompiledExpression() = default;
    explicit CompiledExpression(const std::string& text, const char* variable = "x");
    bool empty() const noexcept { return !root_; }
    const std::string& text() const noexcept { return text_; }
    // Throws on math errors; use tryEval() in sampling loops.
    double operator()(double v, const CalculatorMemory* memory = nullptr) const;
    bool tryEval(double v, double& out, const CalculatorMemory* memory = nullptr) const noexcept;
    double eval2(double a, const char* nameB, double b, const CalculatorMemory* memory = nullptr) const;
private:
    ast::NodePtr root_;
    std::string text_;
    const char* variable_{"x"};
};

// Backwards-compatible helpers (bind x, and y where given).
double evaluate(const std::string& expression, double x = 0.0);
double evaluate(const ast::Node& expression, double x = 0.0);  // editor tree or parsed tree
double evaluate(const std::string& expression, double x, double y);
double evaluate(const std::string& expression, const CalculatorMemory& memory, double x = 0.0, double y = 0.0);
double compose(const std::string& outer, const std::string& inner, double x);
// Numerical inverse on a caller-selected branch [xMin,xMax].
double inverseValue(const std::string& expression, double y, double xMin, double xMax, unsigned iterations = 100);

// Numerical analysis on compiled expressions (used by GRAPH G-Solve, EQUATION, etc.).
double integrateAdaptive(const CompiledExpression& f, double a, double b, double tolerance = 1e-10,
                         const CalculatorMemory* memory = nullptr);
double differentiate(const CompiledExpression& f, double x, const CalculatorMemory* memory = nullptr);
// The same numerical methods (adaptive Gauss-Kronrod G7/K15, Ridders) on any
// callable; the callable throws (MathError) where the function is undefined.
double integrateFunction(const std::function<double(double)>& f, double a, double b, double tolerance = 1e-10);
double differentiateFunction(const std::function<double(double)>& f, double x);

// Rewrites a linear expression token by token with the parser's own lexer:
// every identifier (lower case: "x", "a", "sin", "theta") is passed to `map`,
// which returns its replacement or an empty string to keep it. Used by GRAPH
// to copy a Modify expression with its coefficient values and to swap x and y
// when converting Y= <-> X=. Throws SyntaxError like the parser.
std::string rewriteIdentifiers(const std::string& expression, const std::function<std::string(const std::string&)>& map);

// True for function, constant and special names known to the parser
// (lower-case input). The editor uses it to merge typed letters into words.
bool isReservedWord(const std::string& lowerName);
// v1.36.0 (R-51): una lettera variabile attaccata a una funzione, distinta dalle maiuscole: "Asin" e' A x sin
// (arcoseno e' "asin"), "cosH" e' cos x H (coseno iperbolico e' "cosh").
bool variableBesideFunction(const std::string& word);
bool isFunctionWord(const std::string& word);          // il nome di una funzione (sin, log, nCr, norm_cd, f_1), non di una costante
#if FXAI_SERVICE_PHYSCONST
// v1.22.1 (Plus): true per i nomi del parser che NON sono costanti della tabella
// (physical_constants.hpp): funzioni (anche rootN, f_1..f_20), operatori a
// parola, ans/preans/theta/r_var, variabili di sistema, List 1-26, Str 1-20,
// v_a..v_z, tbl_result e riferimenti y1..x20. Una costante non deve mai esserlo.
bool isNonConstantName(const std::string& lowerName);
#endif

// Seeds the RNG used by rand()/randint() (the firmware seeds it from the uptime counter).
void seedRandom(std::uint32_t seed) noexcept;
} // namespace fx
