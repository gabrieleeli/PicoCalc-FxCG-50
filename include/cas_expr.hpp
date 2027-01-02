#pragma once
// Espressioni del CAS (v1.33.0, solo Pimoroni Pico Plus 2 W): l'albero su cui lavorano la
// conversione da e verso Giac, la forma mostrata e il controllo dei risultati. Somme e
// prodotti hanno quanti termini servono (nessuna ricorsione lunga su un polinomio).
//
//   testo dell'utente -> parser unico (ParseOptions::symbolic) -> Expr -> testo di Giac
//   risposta di Giac  -> parser unico (engine)                 -> Expr -> forma canonica
//
// Il testo canonico (text) si rilegge con parse(): e' cio' che si salva.
#include "expression.hpp"
#include "expression_ast.hpp"
#include <complex>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace fx::cas {

// v1.36.0 (R-45): la pila del CAS e' di 48 KB. Giac la guarda a ogni allocazione; le nostre funzioni che
// scendono in un albero la guardano da qui. Fuori da un calcolo stackFloor e' 0 e non si controlla niente.
extern std::uintptr_t stackFloor;
[[noreturn]] void outOfStack();              // «Stack ERROR», come se l'avesse deciso Giac
inline void guardStack() { if (reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0)) < stackFloor) outOfStack(); }

enum class Op : std::uint8_t {
    Num,    // intero, text = cifre con il segno (nessun limite a 64 bit)
    Dec,    // valore approssimato, text = decimale
    Var,    // variabile, text = nome
    Const,  // "pi" "e" "i" "inf" "undef" "uinf" (infinito senza segno di Giac)
    Add, Mul, Pow,
    Fn,     // funzione o comando, text = nome
    Rel,    // confronto, text = "=" "≠" "<" ">" "≤" "≥" "≈"
    And, Or,
    List
};

struct Expr;
using E = std::shared_ptr<const Expr>;
struct Expr {
    Op op{Op::Num};
    std::string text;
    std::vector<E> args;
    std::uint16_t pos{0}, len{0};      // intervallo nel testo dell'utente (errori)
    Expr(Op o, std::string t, std::vector<E> a = {}) : op(o), text(std::move(t)), args(std::move(a)) {}
};

// ---- costruttori
E num(long long v);
E number(const std::string& digits);
E dec(double v);                       // 10 cifre significative, come la calcolatrice
E var(const std::string& name);
E constant(const char* name);
E fn(const std::string& name, std::vector<E> args);
E add(std::vector<E> args);
E mul(std::vector<E> args);
E power(E base, E exponent);
E neg(E a);
E inv(E a);
E sub(E a, E b);
E rel(const std::string& op, E a, E b);
E logical(Op op, std::vector<E> args); // And, Or: con un solo elemento resta quello
E list(std::vector<E> args);

// ---- domande
bool isNum(const E& e, long long v);
bool isConst(const E& e, const char* name);
bool isFn(const E& e, const char* name);
bool isMinusInf(const E& e);
bool matrix(const E& e);               // elenco di righe della stessa lunghezza: [[a,b][c,d]]
bool isInfinite(const E& e);           // ∞, −∞ o infinito senza segno
bool contains(const E& e, Op op, const char* text = nullptr);
bool containsVar(const E& e, const std::string& name);
void collectVars(const E& e, std::vector<std::string>& out);   // in ordine di comparsa, senza ripetizioni
E substitute(const E& e, const std::string& name, const E& value);
std::size_t weight(const E& e);        // grandezza: sceglie la forma piu' corta
bool same(const E& a, const E& b);     // stesso testo canonico
// Razionale a 64 bit: false se non lo e' (o non ci sta).
bool rational(const E& e, std::int64_t& n, std::int64_t& d);

// ---- lettura
struct Names {                          // cio' che il parser riconosce in un testo dell'utente
    std::vector<std::string> functions; // funzioni definite con → f(x)
};
// Lancia SyntaxError / MathError come il parser. decimal: il testo aveva un numero decimale
// (che resta esatto: 0.5 = 1/2).
E parse(const std::string& text, const Names& names = {}, bool* decimal = nullptr);
// Un testo canonico salvato (Ans, definizioni, cronologia): puo' essere piu' lungo di un input.
E parseStored(const std::string& text);
// Per il disegno e COPY: come parse/parseStored, ma 0.1 resta 0.1 (non per calcolare).
E parseShown(const std::string& text, const Names& names = {});
E fromAst(const ast::Node& node, bool* decimal = nullptr);
// Una risposta di Giac; nullptr se non si puo' leggere (errori, testi, forme sconosciute).
E fromGiac(const std::string& reply);
bool isCommandName(const std::string& word);     // factor, solve... (per l'editor)

// ---- scrittura
std::string text(const E& e);                    // testo canonico, si rilegge con parse()
std::string giac(const E& e);                    // testo per Giac
std::string human(const E& e);                   // testo per le note: x≠π/2+kπ
std::string linear(const std::string& canonical);   // 3*x^2 -> 3x^2, come lo si scrive (si rilegge)
std::string linear(const E& e);
std::string sortedKey(const E& e);               // uguale per due scritture con i termini in ordine diverso
ast::NodePtr tree(const E& e, const std::string& variable = {});   // albero dell'editor 2D; variable: quella di ∫ f e d/dx f

// ---- forma canonica (CA-02, CA-03): solo passaggi sicuri, sempre lo stesso valore dove
// l'espressione di partenza esiste. Il chiamante la controlla comunque con i numeri.
struct TidyOptions {
    bool sortTerms{true};               // termini per grado decrescente
    bool foldPowers{true};              // 2^3 = 8 (no per la scomposizione di un intero)
};
E tidy(const E& e, const TidyOptions& options = {});

} // namespace fx::cas
