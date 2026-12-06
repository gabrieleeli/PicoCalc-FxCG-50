#pragma once
// Parti interne del nucleo di Geometry (v1.19.0), condivise da src/geometry*.cpp:
// vettori del piano, accesso alle forme dei genitori, intersezioni, aggiunta
// degli oggetti con i limiti. Non e' un'interfaccia: usare geometry.hpp.
#include "geometry.hpp"
#include "conic_math.hpp"
#include "geometry_analytic.hpp"
#include <cmath>
#include <string>
#include <vector>

namespace fx::geo::detail {
constexpr double Pi = 3.14159265358979323846, TwoPi = 2 * Pi;

struct V2 { double x{0}, y{0}; };
inline V2 operator+(V2 a, V2 b) noexcept { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) noexcept { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(double k, V2 a) noexcept { return {k * a.x, k * a.y}; }
inline double dot(V2 a, V2 b) noexcept { return a.x * b.x + a.y * b.y; }
inline double cross(V2 a, V2 b) noexcept { return a.x * b.y - a.y * b.x; }
inline double norm(V2 a) noexcept { return std::hypot(a.x, a.y); }
inline V2 rot90(V2 a) noexcept { return {-a.y, a.x}; }
inline V2 rotate(V2 a, double ang) noexcept { const double c = std::cos(ang), s = std::sin(ang); return {c * a.x - s * a.y, s * a.x + c * a.y}; }
inline V2 dir(double ang) noexcept { return {std::cos(ang), std::sin(ang)}; }
inline double angleOf(V2 a) noexcept { return std::atan2(a.y, a.x); }
// (-pi, pi] e [0, 2 pi)
inline double wrapPi(double a) noexcept { a = std::fmod(a, TwoPi); if (a <= -Pi) a += TwoPi; else if (a > Pi) a -= TwoPi; return a; }
inline double wrap2Pi(double a) noexcept { a = std::fmod(a, TwoPi); if (a < 0) a += TwoPi; if (a >= TwoPi) a -= TwoPi; return a; }
inline double scaleOf(std::initializer_list<double> v) noexcept { double s = 1; for (double x : v) s = std::max(s, std::abs(x)); return s; }

inline V2 pointOf(const Shape& g) noexcept { return {g.a[0], g.a[1]}; }
inline V2 startOf(const Shape& g) noexcept { return {g.a[0], g.a[1]}; }
inline V2 endOf(const Shape& g) noexcept { return {g.a[2], g.a[3]}; }

// Forma definita di un oggetto (nullptr se manca o e' indefinita).
const Shape* shapeOf(const State& s, Id id) noexcept;
const Object* objectOf(const State& s, Id id) noexcept;

// Curva per le intersezioni e le proiezioni: retta P + t d con t nell'intervallo,
// oppure circonferenza/arco (centro, raggio, a0, ampiezza; full = circonferenza).
struct Curve {
    bool line{true};
    V2 p, d;
    double tmin{-HUGE_VAL}, tmax{HUGE_VAL};
    V2 c;
    double r{0}, a0{0}, sweep{TwoPi};
    bool full{true};
};
bool curveOf(const State& s, const Object& o, Curve& out) noexcept;
// Intersezioni delle due curve (al piu' 2), ordinate per parametro sulla prima.
int intersect(const Curve& c1, const Curve& c2, V2 out[2]) noexcept;
bool onArc(const Curve& c, double angle, double eps) noexcept;      // angolo dentro l'ampiezza
double arcParam(const Curve& c, double angle) noexcept;              // posizione nell'arco (per ordinare)

// Aggiunge un oggetto (id nuovo, limiti, geometria calcolata) e restituisce il suo id.
Id append(State& s, Object o);
void checkRoom(const State& s, std::size_t more);                    // Memory ERROR se non ci stanno
[[noreturn]] void fail(const std::string& message);                  // MathError
void evaluate(State& s, Object& o);                                   // ricalcola la forma di un oggetto
double toRadians(const Options& o, double v) noexcept;               // unita' delle Option -> radianti
double fromRadians(const Options& o, double v) noexcept;
// Variabili libere di un oggetto (oggetto, indice) che il risolutore puo' muovere.
bool solverVar(const Object& o, std::size_t k) noexcept;
// Indice di un oggetto (che deve esistere).
inline std::size_t at(const State& s, Id id) { return static_cast<std::size_t>(indexOf(s, id)); }
void removeReferences(State& s, const std::vector<char>& gone);      // blocchi, animazioni, tabella
bool decodeObjects(State& t, const std::uint8_t* data, std::size_t size, bool withFile);

// ---- v1.25.0: misure analitiche e Formule (geometry_measure.cpp) -----------------------
// Testi: "2x-3y+6=0" (coefficienti interi se i dati sono razionali), "y=2x+1" o "x=3",
// "x²+y²-2x+4y-4=0", "(1, 2)"; i numeri nel Number Format fmt.
std::string linearText(double a, double b, double c, std::uint8_t fmt);
std::string explicitText(double a, double b, double c, std::uint8_t fmt, double tol = 1e-12);    // termini sotto tol (relativa): zero
std::string circleGeneralText(double xc, double yc, double r, std::uint8_t fmt);
std::string pointText(double x, double y, std::uint8_t fmt);
// Operandi come oggetti analitici (false se indefiniti o di un altro tipo). Le linee
// sono le rette intere che le contengono (D13); arcs: anche gli archi (la loro circonferenza).
bool opPoint(const State& s, Id id, ana::Pt& p);
bool opLine(const State& s, Id id, ana::Line& l);
bool opCircle(const State& s, Id id, ana::Circle& c, bool arcs);
bool opTwoPoints(const State& s, const std::vector<Id>& ops, ana::Pt& a, ana::Pt& b);   // due punti o un segmento/vettore
bool opTriangle(const State& s, const std::vector<Id>& ops, ana::Pt t[3]);              // tre punti o un poligono di 3 vertici
struct PencilData {
    Def def{Def::PencilLine};
    double k{0};
    ana::Pt p0;                 // fascio proprio
    ana::Line base;             // fascio improprio
    ana::Circle c1, c2;         // fascio di circonferenze
};
bool opPencil(const State& s, Id id, PencilData& p);
bool pencilMemberText(const PencilData& p, double k, std::uint8_t fmt, std::string& text);
bool pencilThrough(const PencilData& p, ana::Pt q, double& k);
const char* positionName(ana::LinePos x) noexcept;
const char* positionName(ana::PointPos x) noexcept;
const char* positionName(ana::LineCirclePos x) noexcept;
const char* positionName(ana::CirclesPos x) noexcept;
// ---- v1.25.0 parti 6-7: coniche e luoghi nel grafo (geometry_conic.cpp) -------------------
// Forma della conica (Shape, vedi geometry.hpp) dalla canonica: false se non valida o fuori scala.
bool setConic(Shape& g, const conicmath::Canonical& c) noexcept;
// Definizioni calcolate da evalConic: 52-64 e TangentPoint/TangentFrom con una conica.
bool usesConic(const State& s, const Object& o) noexcept;
bool evalConic(State& s, Object& o);
// Intersezioni di una conica con una linea (ordinate lungo la linea, al piu' 2) o con una
// circonferenza/arco (ordinate sulla circonferenza, al piu' 4). Due coniche: 0.
int conicIntersections(const State& s, const Object& a, const Object& b, V2 out[4]);
// Tangente alla conica nel punto P (Def::Tangent): nel punto della conica piu' vicino a P
// (P gia' legato alla conica: il suo parametro).
bool conicTangent(const State& s, const Object& conic, const Object& point, Shape& g);
bool conicImage(const Object& src, const Shape& t, Shape& g);     // ImageCurve di una conica
bool conicPoint(const Object& conic, double t, double& x, double& y) noexcept;
bool conicProject(const Object& conic, double x, double y, double& t) noexcept;
double conicDistance(const Object& conic, double x, double y) noexcept;
double locusDistance(const Object& locus, double x, double y) noexcept;   // ai segmenti tra i campioni
// ---- v1.25.0 parti 6-8: misure delle coniche e dei luoghi (geometry_measure.cpp) ----------
bool opConic(const State& s, Id id, conicmath::Canonical& c);
// Coefficienti A..F: quelli scritti (Conic Equation) o quelli della forma canonica; con
// l'asse entro EpsAxis da un asse cartesiano B vale zero (come nell'equazione canonica).
bool opQuadric(const State& s, Id id, conicmath::Quadric& q);
// "Ellisse", "Circonferenza", "Parabola", "Iperbole", "Iperbole equilatera".
const char* conicTypeName(const conicmath::Canonical& c) noexcept;
// Tolleranze dichiarate dei testi delle coniche: il risolutore dei blocchi (Jacobiana per
// differenze) lascia rumore dell'ordine di 1E-08 nei dati che non dovrebbero cambiare.
// Un asse entro EpsAxis radianti da un asse cartesiano conta come parallelo; coefficienti,
// spostamenti del centro e termini sotto EpsShow (relativa) valgono zero.
constexpr double EpsAxis = 1e-6;
constexpr double EpsShow = 1e-7;
// La conica come la mostrano i testi (equazioni, elementi, Formule): phi esatto se l'asse e'
// entro EpsAxis da un asse cartesiano; altrimenti invariata. Non usata nei calcoli.
conicmath::Canonical shownConic(conicmath::Canonical c) noexcept;
// "4x²+9y²-36=0" (interi primi tra loro se i coefficienti sono razionali, altrimenti il
// primo coefficiente vale 1).
std::string quadricText(const conicmath::Quadric& q, std::uint8_t fmt, double tol = EpsShow);
bool niceQuadric(const conicmath::Quadric& q, double k[6], double tol = EpsShow);    // i coefficienti di quadricText
// Equazione canonica: assi paralleli agli assi cartesiani "(x-1)²/9+(y-2)²/4=1",
// "y=ax²+bx+c", "xy=k"; ruotata "X²/9+Y²/4=1, φ=30°" (X, Y lungo gli assi dal centro).
std::string conicCanonicalText(const Options& o, const conicmath::Canonical& c, std::uint8_t fmt, double tol = EpsShow);
std::string linesText(const conicmath::Line* l, int n, std::uint8_t fmt);    // "x=-4; x=4" (termini sotto EpsShow: zero)
std::string pointsText(const conicmath::Pt* p, int n, std::uint8_t fmt);     // "(-3, 0) (3, 0)"
// Luogo riconosciuto (GA-80): equazione (canonica o generale) e tipo; altrimenti
// "Equazione non riconosciuta" / "Non riconosciuto". I termini sotto LocusTol (relativa alla
// scala: rumore della regressione) valgono zero.
constexpr double LocusTol = 1e-9;
std::string locusEquationText(const Options& o, const conicmath::Fit& f, bool general, std::uint8_t fmt);
std::string locusTypeText(const conicmath::Fit& f);
const char* positionName(conicmath::LinePos x) noexcept;     // Secante, Tangente, Esterna
const char* positionName(conicmath::PointPos x) noexcept;    // Interno, Sulla conica, Esterno
} // namespace fx::geo::detail
