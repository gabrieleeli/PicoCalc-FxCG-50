#pragma once
// v1.25.0 — Geometria analitica del piano: nucleo di calcolo puro.
//
// Strutture semplici (punti, rette in forma implicita, circonferenze) senza
// State, senza interfaccia e senza allocazioni (salvo l'analizzatore delle
// equazioni, che usa il motore unico parseExpression/evaluateReal). Le
// definizioni nuove di geometry.cpp, le misure della casella e la scheda
// Formule chiamano queste funzioni. Formule e tolleranze: ANALISI_FONTI_v1.25.0
// §4–§6. Ogni funzione che puo' non avere risultato restituisce false
// ("indefinito") e lascia l'uscita invariata.
#include "conic_math.hpp"
#include <cstdint>
#include <string>

namespace fx::geo::ana {

// Punto e retta a x + b y + c = 0 ((a, b) != (0, 0)): gli stessi tipi del
// modulo comune delle coniche (v1.25.0, fase 3), cosi' nessuna conversione.
using Pt = conicmath::Pt;
using Line = conicmath::Line;
// Circonferenza di centro (x, y) e raggio r > 0.
struct Circle { double x{}, y{}, r{}; };
// Forma generale x² + y² + alpha x + beta y + gamma = 0.
struct CircleGen { double alpha{}, beta{}, gamma{}; };
// Quadrica A x² + B xy + C y² + D x + E y + F = 0 (analizzatore, §5).
using Quadric = conicmath::Quadric;

// Tolleranze dichiarate (§6).
constexpr double EpsDegenerate = 1e-12;    // triangoli degeneri, punti coincidenti, k = -1, concentriche
constexpr double EpsYes = 1e-9;            // posizioni, tipo, allineati, conciclici, tangenze (= EpsYesNo)
constexpr double EpsVertical = 1e-15;      // retta verticale: |dx| <= EpsVertical·|dy| (come Equation)
constexpr double EpsCoef = 1e-12;          // coefficienti nulli dell'analizzatore (relativi al massimo)
constexpr double EpsCheck = 1e-9;          // verifica dell'analizzatore nei punti di prova
constexpr std::int64_t MaxDenominator = 10000;   // dati "razionali" per forme intere e valori esatti
constexpr std::size_t MaxEquation = 128;   // lunghezza massima di un'equazione (come f(x))

// Scala s = max(1, |coordinate|) dei dati in gioco (§6).
double scale(const Pt* p, int n) noexcept;
double scale(const Circle& c) noexcept;

// --- Punti e rette ---------------------------------------------------------
double distance(Pt a, Pt b) noexcept;
Pt midpoint(Pt a, Pt b) noexcept;
// Pendenza di AB: false se verticale (|dx| <= EpsVertical·|dy|) o A = B.
bool slope(Pt a, Pt b, double& m) noexcept;
// Retta per due punti: false se coincidenti (|AB| <= EpsDegenerate·s).
// (y2−y1)x − (x2−x1)y + x2y1 − x1y2 = 0.
bool lineThrough(Pt a, Pt b, Line& out) noexcept;
// Retta per P di pendenza m (vertical: x = xP).
Line pointSlope(Pt p, double m, bool vertical) noexcept;
bool valid(const Line& l) noexcept;
// Pendenza della retta (false se verticale).
bool slope(const Line& l, double& m) noexcept;
bool vertical(const Line& l) noexcept;
// Forma esplicita: y = m x + q, oppure x = k se verticale.
bool explicitForm(const Line& l, double& m, double& q, bool& isVertical) noexcept;
// Direzione unitaria orientata come le x crescenti (le y crescenti se
// verticale: D15) e piede della perpendicolare dall'origine.
Pt direction(const Line& l) noexcept;
Pt footFromOrigin(const Line& l) noexcept;
// Due punti della retta (piede dall'origine e piede + direzione unitaria).
void twoPoints(const Line& l, Pt& p0, Pt& p1) noexcept;
// Asse del segmento AB: (x2−x1)x + (y2−y1)y − (x2²−x1²+y2²−y1²)/2 = 0.
bool bisector(Pt a, Pt b, Line& out) noexcept;
double pointLineDistance(Pt p, const Line& l) noexcept;
// Valore con segno a x + b y + c (non normalizzato).
double evaluate(const Line& l, Pt p) noexcept;

enum class LinePos : std::uint8_t { Coincident, Parallel, Perpendicular, Incident };
// Posizione di due rette (D13): parallele se |sin θ| <= EpsYes, coincidenti
// se anche la distanza e' <= EpsYes·s, perpendicolari se |cos θ| <= EpsYes.
LinePos position(const Line& l1, const Line& l2, double s) noexcept;
// Distanza tra due rette parallele (false se non parallele, |sin θ| > EpsYes).
bool parallelDistance(const Line& l1, const Line& l2, double& d) noexcept;
// Intersezione (Cramer): false se parallele (|sin θ| <= eps).
bool intersect(const Line& l1, const Line& l2, Pt& out, double eps = EpsYes) noexcept;
// Piede della perpendicolare da P alla retta.
Pt foot(Pt p, const Line& l) noexcept;
// Piede da P sulla retta AB: false se A = B (|AB| <= EpsDegenerate·s).
bool foot(Pt p, Pt a, Pt b, Pt& out) noexcept;
// Punto che divide AB nel rapporto AP/PB = k (D6): P = (A + kB)/(1 + k);
// false se |1 + k| <= EpsDegenerate.
bool ratioPoint(Pt a, Pt b, double k, Pt& out) noexcept;

// --- Triangoli e poligoni --------------------------------------------------
// Doppia area con segno: (x2−x1)(y3−y1) − (x3−x1)(y2−y1).
double det(Pt a, Pt b, Pt c) noexcept;
// Triangolo non degenere: lati non nulli e |det| > EpsDegenerate·|AB|·|AC|·2.
bool triangle(Pt a, Pt b, Pt c) noexcept;
double triangleArea(Pt a, Pt b, Pt c) noexcept;            // |det|/2 (anche se degenere: 0)
double trianglePerimeter(Pt a, Pt b, Pt c) noexcept;
bool centroid(Pt a, Pt b, Pt c, Pt& out) noexcept;          // indefinito se degenere (D3)
bool circumcenter(Pt a, Pt b, Pt c, Pt& out) noexcept;
bool incenter(Pt a, Pt b, Pt c, Pt& out) noexcept;
bool orthocenter(Pt a, Pt b, Pt c, Pt& out) noexcept;
bool circumradius(Pt a, Pt b, Pt c, double& r) noexcept;    // abc/(4S)
bool inradius(Pt a, Pt b, Pt c, double& r) noexcept;        // S/p
bool circumcircle(Pt a, Pt b, Pt c, Circle& out) noexcept;
bool incircle(Pt a, Pt b, Pt c, Circle& out) noexcept;
// Retta di Eulero per G e O: indefinita se degenere o equilatero (|GO| <= EpsDegenerate·s).
bool eulerLine(Pt a, Pt b, Pt c, Line& out) noexcept;
// Circonferenza dei nove punti: centro (O + H)/2, raggio R/2.
bool ninePoint(Pt a, Pt b, Pt c, Circle& out) noexcept;
// Altezza dal vertice A (retta per A perpendicolare a BC) e mediana da A.
bool altitude(Pt a, Pt b, Pt c, Line& out) noexcept;
bool median(Pt a, Pt b, Pt c, Line& out) noexcept;

enum class Sides : std::uint8_t { Scalene, Isosceles, Equilateral };
enum class Angles : std::uint8_t { Acute, Right, Obtuse };
struct TriangleKind { Sides sides{}; Angles angles{}; };
// Tipo del triangolo (lati uguali entro EpsYes·s, angolo retto entro EpsYes·c²).
bool classify(Pt a, Pt b, Pt c, TriangleKind& out) noexcept;
const char* sidesName(Sides s) noexcept;     // "scaleno", "isoscele", "equilatero"
const char* anglesName(Angles a) noexcept;   // "acutangolo", "rettangolo", "ottusangolo"

// Allineati: |det| <= EpsYes·|AB|·|AC| (un lato nullo: allineati).
bool collinear(Pt a, Pt b, Pt c) noexcept;
// Conciclici: un terno non allineato e il quarto sulla sua circonferenza
// (entro EpsYes·s); se tutti i terni sono allineati: No.
bool concyclic(const Pt p[4]) noexcept;
// Area con segno di un poligono (formula di Gauss).
double polygonArea(const Pt* p, int n) noexcept;

// --- Circonferenze ---------------------------------------------------------
CircleGen general(const Circle& c) noexcept;
// Da forma generale: false se r² <= EpsDegenerate·s² (degenere o immaginaria).
bool fromGeneral(const CircleGen& g, Circle& out) noexcept;
// Potenza: |PC|² − r².
double power(Pt p, const Circle& c) noexcept;

enum class PointPos : std::uint8_t { Inside, On, Outside };
PointPos position(Pt p, const Circle& c) noexcept;
enum class LineCirclePos : std::uint8_t { Secant, Tangent, External };
LineCirclePos position(const Line& l, const Circle& c) noexcept;
// Intersezioni retta–circonferenza (0, 1 se tangente, 2 ordinate lungo la direzione).
int intersect(const Line& l, const Circle& c, Pt out[2]) noexcept;
enum class CirclesPos : std::uint8_t { Coincident, Concentric, External, TangentExternal, Secant, TangentInternal, Internal };
CirclesPos position(const Circle& c1, const Circle& c2) noexcept;
// Intersezioni di due circonferenze (0, 1 tangenti, 2).
int intersect(const Circle& c1, const Circle& c2, Pt out[2]) noexcept;
// Asse radicale: 2(C1 − C2)·P = (|C1|² − r1²) − (|C2|² − r2²); false se concentriche.
bool radicalAxis(const Circle& c1, const Circle& c2, Line& out) noexcept;
// Numero di tangenti da P (0 interno, 1 sulla circonferenza, 2 esterno).
int tangentCount(Pt p, const Circle& c) noexcept;
// Punto di tangenza del ramo 0/1 (T = C + r·rot(±α)(P − C)/|P − C|): false
// se P e' interno o se P e' sulla circonferenza e il ramo e' 1.
bool tangentPoint(Pt p, const Circle& c, int branch, Pt& out) noexcept;
// Tangente del ramo 0/1 per P (per T, perpendicolare a CT).
bool tangentFrom(Pt p, const Circle& c, int branch, Line& out) noexcept;
// Tangente comune: which 0–1 esterne, 2–3 interne. Indefinita se non esiste
// (concentriche, una dentro l'altra, interne di due secanti) o se coincide
// con la precedente (circonferenze tangenti: la seconda e' indefinita).
bool commonTangent(const Circle& c1, const Circle& c2, int which, Line& out) noexcept;
// Numero di tangenti comuni distinte (0–4; coincidenti: -1 infinite).
int commonTangentCount(const Circle& c1, const Circle& c2) noexcept;

// --- Fasci -----------------------------------------------------------------
// Fascio proprio di centro P0: y − y0 = k(x − x0).
Line pencilLine(Pt p0, double k) noexcept;
// Fascio improprio parallelo alla base (D7): y = m x + k, oppure x = k se
// la base e' verticale.
Line pencilParallel(const Line& base, double k) noexcept;
// Fascio di circonferenze: (1 + k)(x² + y²) + (α1 + kα2)x + (β1 + kβ2)y + γ1 + kγ2 = 0;
// false se |1 + k| <= EpsDegenerate (asse radicale) o r² <= EpsDegenerate·s².
bool pencilCircle(const Circle& c1, const Circle& c2, double k, Circle& out) noexcept;
// k del membro per un punto (false se nessun membro con k finito vi passa).
bool pencilLineK(Pt p0, Pt p, double& k) noexcept;
bool pencilParallelK(const Line& base, Pt p, double& k) noexcept;
bool pencilCircleK(const Circle& c1, const Circle& c2, Pt p, double& k) noexcept;

// --- Numeri razionali per le forme intere ----------------------------------
// p/q con 0 < q <= maxQ che ricostruisce x entro 1e-12·max(1, |x|).
bool rational(double x, std::int64_t& p, std::int64_t& q, std::int64_t maxQ = MaxDenominator) noexcept;
// Coefficienti interi primi tra loro, con il primo non nullo positivo, se
// tutti i dati sono razionali (denominatori <= MaxDenominator) e i risultati
// stanno in 32 bit; altrimenti false.
bool integerCoefficients(const double* in, int n, std::int64_t* out) noexcept;

// --- Analizzatore delle equazioni (§5) -------------------------------------
// "2x + 3y = 6", "y = 2x - 1", "x² + y² - 4x = 0", "(x-1)^2+(y+2)^2=9"...
// Errori di sintassi: SyntaxError del motore ("Syntax ERROR: ..."); equazione
// non di secondo grado o valutazione impossibile: MathError ("Math ERROR: ...").
Quadric analyze(const std::string& equation);
// Retta (A = B = C = 0, (D, E) != 0), altrimenti "Math ERROR: non è una retta".
Line lineEquation(const std::string& equation);
// Circonferenza (B = 0, A = C != 0, r² > 0), altrimenti "Math ERROR: non è una
// circonferenza" / "Math ERROR: circonferenza degenere".
Circle circleEquation(const std::string& equation);

} // namespace fx::geo::ana
