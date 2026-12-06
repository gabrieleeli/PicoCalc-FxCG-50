#pragma once
// v1.25.0 — Matematica delle coniche comune a Conic Graphs e Geometry.
//
// Nucleo puro (nessuna interfaccia, nessuno stato delle modalita', nessuna
// allocazione): forma generale A x² + B xy + C y² + D x + E y + F = 0 anche
// ruotata e traslata, forma canonica, elementi (fuochi, vertici, direttrici,
// assi, asintoti, eccentricita', semilato retto, area), costruzioni (fuoco e
// direttrice, vertice e fuoco, due fuochi e un punto, cinque punti),
// parametrizzazione, posizioni, tangenti (in un punto e da un punto esterno,
// con la polare), intersezioni con una retta e con una circonferenza,
// trasformazioni di similitudine e riconoscimento di una curva campionata
// (retta, circonferenza, conica) per i luoghi geometrici.
// Formule e tolleranze: docs/reports/ANALISI_FONTI_v1.25.0.md §8.
// Ogni funzione che puo' non avere risultato restituisce false (o 0 punti) e
// lascia l'uscita invariata ("indefinito").
#include <cstddef>
#include <cstdint>

namespace fx::conicmath {

struct Pt { double x{}, y{}; };
// Retta a x + b y + c = 0 con (a, b) != (0, 0).
struct Line { double a{}, b{}, c{}; };
// Quadrica A x² + B xy + C y² + D x + E y + F = 0.
struct Quadric { double A{}, B{}, C{}, D{}, E{}, F{}; };

enum class Type : std::uint8_t { Ellipse = 0, Parabola = 1, Hyperbola = 2 };
// Forma canonica. (x, y): centro (vertice per la parabola); phi: angolo
// dell'asse focale (per la parabola il verso vertice -> fuoco); u = (cos phi,
// sin phi), v = u ruotato di 90°. Ellisse: semiassi a >= b > 0 (a lungo u);
// iperbole: a trasverso (lungo u), b coniugato; parabola: p > 0 distanza
// fuoco-direttrice, Y² = 2 p X nel riferimento (u, v) con origine nel vertice.
struct Canonical {
    Type type{Type::Ellipse};
    double x{}, y{}, phi{}, a{}, b{}, p{};
};

// Tolleranze dichiarate (ANALISI_FONTI_v1.25.0 §8.3).
constexpr double EpsDisc = 1e-9;           // |B²−4AC| <= EpsDisc·(A²+B²+C²): parabola
constexpr double EpsDegenerate = 1e-12;    // det della matrice 3×3, semiassi nulli, fuochi coincidenti
constexpr double EpsTangent = 1e-9;        // distanza (relativa) di una tangenza / di un punto sulla curva
constexpr double EpsUnique = 1e-10;        // conica per 5 punti: secondo autovalore / massimo
constexpr double EpsFit = 1e-6;            // riconoscimento dei luoghi: residuo massimo / scala dei campioni
constexpr int MaxFitPoints = 256;          // campioni usati dal riconoscimento (4 KB di pila)

// ---- forma generale e canonica ------------------------------------------------
double discriminant(const Quadric& q) noexcept;              // B² − 4AC
// Tipo dal discriminante (anche per le coniche degeneri): < 0 ellisse, = 0
// parabola (entro EpsDisc), > 0 iperbole.
Type typeOf(const Quadric& q) noexcept;
bool isCircle(const Canonical& c) noexcept;                   // ellisse con a = b (entro 1e-9·a)
// Forma canonica (rotazione theta = ½·atan2(B, A − C)): false se la conica e'
// degenere (rette, un punto) o immaginaria.
bool canonical(const Quadric& q, Canonical& out) noexcept;
// Forma generale della canonica: ellisse e iperbole con F = −1 nel riferimento
// locale, parabola con il coefficiente di Y² = 1, poi espanse (non normalizzate).
Quadric general(const Canonical& c) noexcept;
bool valid(const Canonical& c) noexcept;
double evaluate(const Quadric& q, Pt p) noexcept;
// Quadrica divisa per il primo coefficiente non nullo (A, B, C, D, E, F): forma da mostrare.
Quadric normalizedQuadric(const Quadric& q) noexcept;
// Scala della conica: max(1, |centro|, a, b, p).
double scale(const Canonical& c) noexcept;

// ---- costruzioni ---------------------------------------------------------------
bool parabolaFocusDirectrix(Pt focus, const Line& directrix, Canonical& out) noexcept;
bool parabolaVertexFocus(Pt vertex, Pt focus, Canonical& out) noexcept;
// Ellisse: a = (|PF1| + |PF2|)/2 > c = |F1F2|/2 (fuochi coincidenti: circonferenza).
bool ellipseFoci(Pt f1, Pt f2, Pt p, Canonical& out) noexcept;
// Iperbole: a = ||PF1| − |PF2||/2 con 0 < a < c.
bool hyperbolaFoci(Pt f1, Pt f2, Pt p, Canonical& out) noexcept;
// Conica per cinque punti: false se non unica (quattro allineati, punti
// coincidenti) o degenere.
bool through5(const Pt p[5], Quadric& out) noexcept;

// ---- elementi -------------------------------------------------------------------
double focalDistance(const Canonical& c) noexcept;            // c (semidistanza focale; p/2 per la parabola)
int foci(const Canonical& c, Pt out[2]) noexcept;             // ellisse/iperbole C ∓ c·u (1 se circonferenza), parabola 1
int vertices(const Canonical& c, Pt out[4]) noexcept;         // C ∓ a·u, C ∓ b·v (ellisse); C ∓ a·u (iperbole); V
Pt center(const Canonical& c) noexcept;                        // centro (vertice per la parabola)
int directrices(const Canonical& c, Line out[2]) noexcept;    // 0 per la circonferenza
int axes(const Canonical& c, Line out[2]) noexcept;           // asse focale, poi l'altro (non per la parabola)
int asymptotes(const Canonical& c, Line out[2]) noexcept;     // solo iperbole: direzioni a·u ± b·v
double eccentricity(const Canonical& c) noexcept;             // c/a, 1 per la parabola
double semiLatusRectum(const Canonical& c) noexcept;          // b²/a; p per la parabola
bool area(const Canonical& c, double& out) noexcept;          // π a b (solo ellisse)

// ---- parametrizzazione ------------------------------------------------------------
// Ellisse: C + a cos t u + b sin t v, t in [0, 2π). Iperbole: C + a sec t u +
// b tan t v, t in [0, 2π) (ramo del fuoco +u per cos t > 0; indefinito per
// |cos t| <= 1e-9). Parabola: V + (p t²/2) u + p t v, t reale.
bool point(const Canonical& c, double t, Pt& out) noexcept;
// Intervallo di t usato per i luoghi e i campioni: [0, 2π] o [−10, 10].
void range(const Canonical& c, double& t0, double& t1) noexcept;
bool periodic(const Canonical& c) noexcept;                    // ellisse e iperbole
// Parametro del punto della conica piu' vicino a q (campionamento + raffinamento).
bool project(const Canonical& c, Pt q, double& t) noexcept;
// Distanza approssimata (al primo ordine) di q dalla conica.
double distance(const Canonical& c, Pt q) noexcept;

// ---- posizioni, tangenti, intersezioni -----------------------------------------------
enum class PointPos : std::uint8_t { Inside, On, Outside };
// Interno = la regione che contiene un fuoco (dentro l'ellisse, dalla parte
// del fuoco della parabola, dentro un ramo dell'iperbole); sulla curva entro EpsTangent·s.
PointPos position(const Canonical& c, Pt q) noexcept;
// Tangente in un punto della conica (polare del punto).
bool tangentAt(const Canonical& c, Pt p, Line& out) noexcept;
// Polare di un punto.
bool polar(const Canonical& c, Pt p, Line& out) noexcept;
// Numero di tangenti da P (0 interno o centro dell'iperbole, 1 sulla curva o
// su un asintoto, 2 esterno).
int tangentCount(const Canonical& c, Pt p) noexcept;
// Punto di tangenza del ramo 0/1: il ramo 0 e' quello in verso antiorario
// rispetto a R -> P, con R il centro (il fuoco per la parabola), come per la
// circonferenza; P sulla curva: solo il ramo 0 (T = P).
bool tangentPoint(const Canonical& c, Pt p, int branch, Pt& out) noexcept;
// Tangente del ramo 0/1 per P.
bool tangentFrom(const Canonical& c, Pt p, int branch, Line& out) noexcept;
// Intersezioni con la retta p0 + t d: parametri t ordinati (0, 1 se tangente, 2).
int intersectLine(const Canonical& c, Pt p0, Pt d, double t[2]) noexcept;
enum class LinePos : std::uint8_t { Secant, Tangent, External };
LinePos position(const Canonical& c, const Line& l) noexcept;
// Intersezioni con la circonferenza (centro, raggio): angoli in [0, 2π) del
// punto sulla circonferenza, ordinati (0...4; le tangenze contano una volta).
int intersectCircle(const Canonical& c, Pt center, double r, double angle[4]) noexcept;

// ---- trasformazioni -----------------------------------------------------------------
// Immagine con la mappa x' = m0 x + m1 y + m4, y' = m2 x + m3 y + m5, che deve
// essere una similitudine (traslazione, rotazione, simmetria, omotetia): false altrimenti.
bool transform(const Canonical& c, const double m[6], Canonical& out) noexcept;

// ---- retta (aiuti) -----------------------------------------------------------------
bool lineThrough(Pt a, Pt b, Line& out) noexcept;
Pt lineDirection(const Line& l) noexcept;                      // unitaria, x crescenti (y crescenti se verticale)
Pt lineFoot(Pt p, const Line& l) noexcept;

// ---- riconoscimento di una curva campionata (luoghi, GA-80) ----------------------------
enum class FitKind : std::uint8_t { None, Point, Line, Circle, Conic };
struct Fit {
    FitKind kind{FitKind::None};
    Line line;                 // FitKind::Line
    Pt c;                      // FitKind::Circle (centro) o FitKind::Point
    double r{0};
    Quadric q;                 // FitKind::Conic
    Canonical canon;           // FitKind::Conic
    double residual{0};        // residuo massimo relativo alla scala dei campioni
};
// Campioni non finiti ignorati. Si prova nell'ordine: un punto, una retta,
// una circonferenza, una conica non degenere; vince la prima con residuo
// massimo <= tol (relativo alla dimensione della nuvola di punti).
Fit recognize(const Pt* p, std::size_t n, double tol = EpsFit) noexcept;

// ---- polinomi (intersezioni con la circonferenza) -----------------------------------------
// Radici reali di c[0] + c[1] x + ... + c[deg] x^deg (deg <= 4), ordinate;
// le radici doppie sui punti critici non sono incluse (vedi criticalPoints).
int realRoots(const double* coef, int deg, double* roots) noexcept;
int criticalPoints(const double* coef, int deg, double* roots) noexcept;

} // namespace fx::conicmath
