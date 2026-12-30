// CATALOG e aiuto del CAS (vedi cas_help.hpp).
#include "cas_help.hpp"
#include <cstring>

namespace fx::cas {
namespace {
constexpr HelpItem kHelp[] = {
    {"angle", "VECT", "angle(u,v)", "Angolo tra due vettori, nell'unit\xC3\xA0 del SET UP.", "angle({1,0},{1,1})", "pi/4"},
    {"apart", "ALGEB", "apart(f) apart(f,x)", "Fratti semplici di una funzione razionale.", "apart(1/(x^2-1))", "1/(2*(x-1))-1/(2*(x+1))"},
    {"approx", "ALGEB", "approx(f)", "Valore decimale; con le lettere, i coefficienti.", "approx(sqrt(2))", "1.414213562"},
    {"cexpand", "CPLX", "cexpand(z)", "Un numero complesso nella forma a+bi.", "cexpand((1+i)^3)", "-2+2*i"},
    {"charpoly", "MAT", "charpoly(M) charpoly(M,t)", "Polinomio caratteristico det(xI-M).", "charpoly([[1,2][3,4]])", "x^2-5*x-2"},
    {"collect", "ALGEB", "collect(f,x)", "Raccoglie le potenze di una lettera.", "collect(a*x+b*x,x)", "x*(a+b)"},
    {"converge", "SERIES", "converge(a) converge(a,k)", "Carattere della serie di termine a, con il criterio usato.", "converge(1/k^2)", "La serie converge assolutamente"},
    {"critical", "MULT", "critical(f) critical(f,{x,y})", "Punti critici di due o tre variabili: massimi, minimi, selle con l'hessiana.", "critical(x^2+y^2)", "x=0 and y=0"},
    {"croots", "CPLX", "croots(z,n)", "Le n radici n-esime di un numero complesso.", "croots(-4,2)", "{2*i,-2*i}"},
    {"cross", "VECT", "cross(u,v)", "Prodotto vettoriale di due vettori a tre componenti.", "cross({1,2,3},{4,5,6})", "[[-3,6,-3]]"},
    {"curl", "MULT", "curl({P,Q,R}) curl(F,{x,y,z})", "Rotore di un campo.", "curl({y,-x,0})", "[[0,0,-2]]"},
    {"det", "MAT", "det([[a,b][c,d]])", "Determinante, anche con lettere.", "det([[a,b][c,d]])", "a*d-b*c"},
    {"diagonal", "MAT", "diagonal(M)", "Diagonalizza: M=P D P^(-1), oppure dice perch\xC3\xA9 non si pu\xC3\xB2.", "diagonal([[2,1][1,2]])", "P=[[1,1][-1,1]] and D=[[1,0][0,3]]"},
    {"diff", "CALC", "diff(f) diff(f,x) diff(f,x,n)", "Derivata; n \xC3\xA8 l'ordine.", "diff(x^2*sin(x))", "x*(2*sin(x)+x*cos(x))"},
    {"diverg", "MULT", "diverg({P,Q,R}) diverg(F,{x,y,z})", "Divergenza di un campo.", "diverg({x^2,y,z})", "2*x+2"},
    {"domain", "SOLVE", "domain(f)", "Campo di esistenza.", "domain(ln(x-1))", "x>1"},
    {"dot", "VECT", "dot(u,v)", "Prodotto scalare.", "dot({1,2,3},{4,5,6})", "32"},
    {"dsolve", "SOLVE", "dsolve(eq) dsolve(eq,x0,y0,y1) dsolve(eq1,eq2)", "Equazione differenziale: lineare, separabile, omogenea, di Bernoulli, esatta, di Eulero, del 2\xC2\xB0 ordine; con due equazioni un sistema. x0, y0, y1: condizioni iniziali.", "dsolve(y'=2y,0,3)", "y=3*e^(2*x)"},
    {"eigenval", "MAT", "eigenval(M)", "Autovalori di una matrice quadrata.", "eigenval([[2,1][1,2]])", "{1,3}"},
    {"eigenvec", "MAT", "eigenvec(M)", "Autovettori in colonna; le voci danno autovalori e molteplicit\xC3\xA0.", "eigenvec([[2,1][1,2]])", "[[1,1][-1,1]]"},
    {"expand", "ALGEB", "expand(f)", "Svolge prodotti e potenze.", "expand((x+1)^3)", "x^3+3*x^2+3*x+1"},
    {"factor", "ALGEB", "factor(f)", "Scompone un polinomio, anche con pi\xC3\xB9 lettere, o un intero.", "factor(x^4-5x^2+4)", "(x-2)*(x-1)*(x+1)*(x+2)"},
    {"fourier", "SERIES", "fourier(f) fourier(f,x,a,b)", "Serie di Fourier; il periodo va da a a b (da -\xCF\x80 a \xCF\x80).", "fourier(x)", "sum(-2*(-1)^n*sin(n*x)/n,n,1,\xE2\x88\x9E)"},
    {"ftransf", "TRANSF", "ftransf(f) ftransf(f,x,w)", "Trasformata di Fourier: \xE2\x88\xAB""f\xC2\xB7""e^(-iwx)dx su tutta la retta.", "ftransf(e^(-abs(x)))", "2/(w^2+1)"},
    {"gcd", "ALGEB", "gcd(a,b,...)", "Massimo comune divisore di numeri o polinomi.", "gcd(x^2-1,x^2-2x+1)", "x-1"},
    {"gradient", "MULT", "gradient(f) gradient(f,{x,y})", "Gradiente.", "gradient(x^2*y)", "[[2*x*y,x^2]]"},
    {"hessian", "MULT", "hessian(f) hessian(f,{x,y})", "Matrice delle derivate seconde.", "hessian(x^2*y)", "[[2*y,2*x][2*x,0]]"},
    {"ilaplace", "TRANSF", "ilaplace(F) ilaplace(F,s,t)", "Trasformata inversa di Laplace.", "ilaplace(1/(s^2+1))", "sin(t)"},
    {"image", "MAT", "image(M)", "Base dell'immagine, un vettore per colonna.", "image([[1,2][2,4]])", "[[1][2]]"},
    {"int", "CALC", "int(f) int(f,x) int(f,x,a,b)", "Primitiva, o integrale definito tra a e b.", "int(x*e^x)", "(x-1)*e^x"},
    {"int2", "MULT", "int2(f,y,c,d,x,a,b)", "Integrale doppio: prima quello interno, in y da c a d, poi in x.", "int2(x*y,y,0,x,x,0,1)", "1/8"},
    {"int3", "MULT", "int3(f,z,a,b,y,c,d,x,e,g)", "Integrale triplo: dal pi\xC3\xB9 interno.", "int3(x*y*z,z,0,1,y,0,1,x,0,1)", "1/8"},
    {"inverse", "MAT", "inverse(M)", "Matrice inversa, con le condizioni sulle lettere.", "inverse([[1,2][3,4]])", "[[-2,1][3/2,-1/2]]"},
    {"jacobian", "MULT", "jacobian({f,g}) jacobian({f,g},{x,y})", "Matrice jacobiana.", "jacobian({x*y,x+y})", "[[y,x][1,1]]"},
    {"kernel", "MAT", "kernel(M)", "Base del nucleo, un vettore per colonna.", "kernel([[1,2][2,4]])", "[[2][-1]]"},
    {"lagrange", "MULT", "lagrange(f,g=0) lagrange(f,g=0,{x,y})", "Massimi e minimi con un vincolo.", "lagrange(x*y,x+y=4)", "x=2 and y=2"},
    {"laplace", "TRANSF", "laplace(f) laplace(f,t,s)", "Trasformata di Laplace, con i valori di s ammessi.", "laplace(sin(t))", "1/(s^2+1)"},
    {"lapsolve", "TRANSF", "lapsolve(eq,y0) lapsolve(eq,y0,v0)", "Equazione differenziale lineare con le condizioni in 0, con Laplace.", "lapsolve(y''+y=0,0,1)", "y=sin(x)"},
    {"lcm", "ALGEB", "lcm(a,b,...)", "Minimo comune multiplo di numeri o polinomi.", "lcm(4,6)", "12"},
    {"limit", "CALC", "limit(f,x,a) limit(f,x,a,1)", "Limite per x che tende ad a; 1 da destra, -1 da sinistra.", "limit(sin(x)/x,x,0)", "1"},
    {"limit2", "MULT", "limit2(f,x,y,a,b)", "Limite in due variabili, quando si pu\xC3\xB2 decidere.", "limit2(x^2*y/(x^2+y^2),x,y,0,0)", "0"},
    {"lncol", "ALGEB", "lncol(f)", "Riunisce una somma di logaritmi.", "lncol(ln(x)+2ln(y))", "ln(x*y^2)"},
    {"lnexp", "ALGEB", "lnexp(f)", "Sviluppa i logaritmi di prodotti e potenze.", "lnexp(ln(x^2))", "2*ln(abs(x))"},
    {"norm", "VECT", "norm(v)", "Norma di un vettore.", "norm({3,4})", "5"},
    {"nsolve", "SOLVE", "nsolve(eq) nsolve(eq,x0) nsolve(eq,a,b)", "Soluzioni con il metodo numerico: vicino a x0, o tra a e b.", "nsolve(cos(x)=x)", "x\xE2\x89\x88" "0.7390851332"},
    {"polar", "CPLX", "polar(z)", "Forma esponenziale di un numero complesso.", "polar(1+i)", "sqrt(2)*e^(i*pi/4)"},
    {"prod", "CALC", "prod(f,k,a,b)", "Prodotto per k da a a b.", "prod(k,k,1,5)", "120"},
    {"proj", "VECT", "proj(u,v)", "Proiezione di u nella direzione di v.", "proj({3,4},{1,1})", "[[7/2,7/2]]"},
    {"quo", "ALGEB", "quo(a,b)", "Quoziente della divisione tra polinomi.", "quo(x^3-1,x^2+1)", "x"},
    {"radius", "SERIES", "radius(a) radius(a,k,x)", "Raggio e intervallo di convergenza di una serie di potenze.", "radius(x^k/k)", "-1\xE2\x89\xA4x and x<1"},
    {"rank", "MAT", "rank(M)", "Rango; con una lettera dice per quali valori cala.", "rank([[a,1][1,a]])", "2"},
    {"rem", "ALGEB", "rem(a,b)", "Resto della divisione tra polinomi.", "rem(x^3-1,x^2+1)", "-x-1"},
    {"rref", "MAT", "rref(M)", "Matrice ridotta a gradini, con i perni uguali a 1.", "rref([[1,2,3][4,5,6]])", "[[1,0,-1][0,1,2]]"},
    {"simplify", "ALGEB", "simplify(f) simplify(f,x>0)", "Semplifica; in fondo si aggiungono le ipotesi.", "simplify((x^2-1)/(x-1))", "x+1"},
    {"solve", "SOLVE", "solve(eq) solve(eq,x)", "Equazione o disequazione, anche con un parametro; le soluzioni estranee si scartano.", "solve(x^2-5x+6=0)", "x=2 or x=3"},
    {"steps", "STUDY", "steps(comando) steps(eq)", "Il risultato con i passaggi: algebra, analisi, equazioni, matrici, pi\xC3\xB9 variabili, serie, trasformate.", "steps(factor(x^2-9))", "(x-3)*(x+3)"},
    {"study", "STUDY", "study(f) study(f,x)", "Studio di funzione, anche con un parametro: dominio, segno, limiti, asintoti, y\xE2\x80\xB2, massimi e minimi, flessi, grafico.", "study(x^3-3x)", "Studio di funzione"},
    {"subst", "ALGEB", "subst(f,x=v)", "Mette un valore al posto di una lettera.", "subst(x^2+1,x=3)", "10"},
    {"sum", "CALC", "sum(f,k,a,b)", "Somma per k da a a b.", "sum(k,k,1,n)", "n*(n+1)/2"},
    {"system", "SOLVE", "system(eq1,eq2,...)", "Sistema: lineare fino a 6 incognite, non lineare, o di disequazioni.", "system(x+y=5,x*y=6)", "x=2 and y=3 or x=3 and y=2"},
    {"tangent", "MULT", "tangent(f,{a,b}) tangent(f,{x,y},{a,b})", "Piano tangente al grafico.", "tangent(x^2+y^2,{1,2})", "z=2*x+4*y-5"},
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
