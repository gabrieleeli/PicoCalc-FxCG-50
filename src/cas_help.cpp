// CATALOG e aiuto del CAS (vedi cas_help.hpp).
#include "cas_help.hpp"
#include <cstring>

namespace fx::cas {
namespace {
constexpr HelpItem kHelp[] = {
    {"apart", "ALGEB", "apart(f) apart(f,x)", "Fratti semplici di una funzione razionale.", "apart(1/(x^2-1))", "1/(2*(x-1))-1/(2*(x+1))"},
    {"approx", "ALGEB", "approx(f)", "Valore decimale; con le lettere, i coefficienti.", "approx(sqrt(2))", "1.414213562"},
    {"cexpand", "CPLX", "cexpand(z)", "Un numero complesso nella forma a+bi.", "cexpand((1+i)^3)", "-2+2*i"},
    {"collect", "ALGEB", "collect(f,x)", "Raccoglie le potenze di una lettera.", "collect(a*x+b*x,x)", "x*(a+b)"},
    {"croots", "CPLX", "croots(z,n)", "Le n radici n-esime di un numero complesso.", "croots(-4,2)", "{2*i,-2*i}"},
    {"det", "MAT", "det([[a,b][c,d]])", "Determinante, anche con lettere.", "det([[a,b][c,d]])", "a*d-b*c"},
    {"diff", "CALC", "diff(f) diff(f,x) diff(f,x,n)", "Derivata; n \xC3\xA8 l'ordine.", "diff(x^2*sin(x))", "x*(2*sin(x)+x*cos(x))"},
    {"domain", "SOLVE", "domain(f)", "Campo di esistenza.", "domain(ln(x-1))", "x>1"},
    {"dsolve", "SOLVE", "dsolve(eq) dsolve(eq,x0,y0) dsolve(eq,x0,y0,y1)", "Equazione differenziale in y(x): del 1\xC2\xB0 ordine lineare o a variabili separabili, del 2\xC2\xB0 lineare a coefficienti costanti. x0, y0 e y1: condizioni iniziali.", "dsolve(y'=2y,0,3)", "y=3*e^(2*x)"},
    {"eigenval", "MAT", "eigenval(M)", "Autovalori di una matrice quadrata.", "eigenval([[2,1][1,2]])", "{1,3}"},
    {"expand", "ALGEB", "expand(f)", "Svolge prodotti e potenze.", "expand((x+1)^3)", "x^3+3*x^2+3*x+1"},
    {"factor", "ALGEB", "factor(f)", "Scompone un polinomio, anche con pi\xC3\xB9 lettere, o un intero.", "factor(x^4-5x^2+4)", "(x-2)*(x-1)*(x+1)*(x+2)"},
    {"gcd", "ALGEB", "gcd(a,b,...)", "Massimo comune divisore di numeri o polinomi.", "gcd(x^2-1,x^2-2x+1)", "x-1"},
    {"int", "CALC", "int(f) int(f,x) int(f,x,a,b)", "Primitiva, o integrale definito tra a e b.", "int(x*e^x)", "(x-1)*e^x"},
    {"inverse", "MAT", "inverse(M)", "Matrice inversa, con le condizioni sulle lettere.", "inverse([[1,2][3,4]])", "[[-2,1][3/2,-1/2]]"},
    {"lcm", "ALGEB", "lcm(a,b,...)", "Minimo comune multiplo di numeri o polinomi.", "lcm(4,6)", "12"},
    {"limit", "CALC", "limit(f,x,a) limit(f,x,a,1)", "Limite per x che tende ad a; 1 da destra, -1 da sinistra.", "limit(sin(x)/x,x,0)", "1"},
    {"lncol", "ALGEB", "lncol(f)", "Riunisce una somma di logaritmi.", "lncol(ln(x)+2ln(y))", "ln(x*y^2)"},
    {"lnexp", "ALGEB", "lnexp(f)", "Sviluppa i logaritmi di prodotti e potenze.", "lnexp(ln(x^2))", "2*ln(abs(x))"},
    {"nsolve", "SOLVE", "nsolve(eq) nsolve(eq,x0) nsolve(eq,a,b)", "Soluzioni con il metodo numerico: vicino a x0, o tra a e b.", "nsolve(cos(x)=x)", "x\xE2\x89\x88" "0.7390851332"},
    {"polar", "CPLX", "polar(z)", "Forma esponenziale di un numero complesso.", "polar(1+i)", "sqrt(2)*e^(i*pi/4)"},
    {"prod", "CALC", "prod(f,k,a,b)", "Prodotto per k da a a b.", "prod(k,k,1,5)", "120"},
    {"quo", "ALGEB", "quo(a,b)", "Quoziente della divisione tra polinomi.", "quo(x^3-1,x^2+1)", "x"},
    {"rank", "MAT", "rank(M)", "Rango; con una lettera dice per quali valori cala.", "rank([[a,1][1,a]])", "2"},
    {"rem", "ALGEB", "rem(a,b)", "Resto della divisione tra polinomi.", "rem(x^3-1,x^2+1)", "-x-1"},
    {"simplify", "ALGEB", "simplify(f) simplify(f,x>0)", "Semplifica; in fondo si aggiungono le ipotesi.", "simplify((x^2-1)/(x-1))", "x+1"},
    {"solve", "SOLVE", "solve(eq) solve(eq,x)", "Equazione o disequazione; le soluzioni estranee si scartano.", "solve(x^2-5x+6=0)", "x=2 or x=3"},
    {"steps", "STUDY", "steps(comando) steps(eq)", "Il risultato con i passaggi: factor, diff, int, limit, solve, system.", "steps(factor(x^2-9))", "(x-3)*(x+3)"},
    {"study", "STUDY", "study(f) study(f,x)", "Studio di funzione: dominio, segno, limiti, asintoti, y\xE2\x80\xB2, massimi e minimi, flessi, grafico.", "study(x^3-3x)", "Studio di funzione"},
    {"subst", "ALGEB", "subst(f,x=v)", "Mette un valore al posto di una lettera.", "subst(x^2+1,x=3)", "10"},
    {"sum", "CALC", "sum(f,k,a,b)", "Somma per k da a a b.", "sum(k,k,1,n)", "n*(n+1)/2"},
    {"system", "SOLVE", "system(eq1,eq2,...)", "Sistema: lineare fino a 6 incognite, o due equazioni non lineari.", "system(x+y=5,x*y=6)", "x=2 and y=3 or x=3 and y=2"},
    {"taylor", "CALC", "taylor(f,x,a,n)", "Sviluppo di Taylor in a fino all'ordine n.", "taylor(e^x,x,0,3)", "1+x+x^2/2+x^3/6"},
    {"together", "ALGEB", "together(f)", "Una sola frazione.", "together(1/x+1/(x+1))", "(2*x+1)/(x^2+x)"},
    {"transpose", "MAT", "transpose(M)", "Scambia righe e colonne.", "transpose([[1,2,3][4,5,6]])", "[[1,4][2,5][3,6]]"},
    {"trigexp", "ALGEB", "trigexp(f)", "Sviluppa seni e coseni di somme e multipli.", "trigexp(sin(2x))", "2*sin(x)*cos(x)"},
    {"trigred", "ALGEB", "trigred(f)", "Riduce potenze e prodotti di seni e coseni.", "trigred(sin(x)^2)", "1/2-cos(2*x)/2"}};
} // namespace

const HelpItem* helpItems(std::size_t& count) noexcept { count = sizeof kHelp / sizeof kHelp[0]; return kHelp; }
const HelpItem* helpFor(const char* name) noexcept {
    for (const HelpItem& h : kHelp) if (!std::strcmp(h.name, name)) return &h;
    return nullptr;
}
} // namespace fx::cas
