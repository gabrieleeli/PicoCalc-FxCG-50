// v1.25.0 (solo Pimoroni Pico Plus 2 W): geometria analitica del piano.
// Un caso per voce della tabella di docs/reports/ANALISI_FONTI_v1.25.0.md (§3,
// colonna «at») con l'id nel nome. Fase 2: nucleo di calcolo fx::geo::ana
// (formule del §4 su esempi da scuola con i valori noti, casi degeneri del §6,
// analizzatore delle equazioni del §5, proprieta' P1–P6 con seme fisso).
// Fase 4: definizioni nuove nel grafo (legate, ricalcolo incrementale =
// completo, indefinito e ritorno), Construct e Draw > Analytic, Undo con
// l'istantanea, Delete a cascata, Transform, animazione di k, .pcgeo v2/v3, limiti.
// Fase 5: misure nuove della casella (GA-25...GA-67) e Formule (GA-69...GA-71).
#include "expression.hpp"
#include "geometry.hpp"
#include "geometry_analytic.hpp"
#include "math_engine.hpp"
#include "step_task.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>

using namespace fx;
namespace ana = fx::geo::ana;
using ana::Circle;
using ana::Line;
using ana::Pt;

namespace {
#define T(id, cond) ::testutil::report(static_cast<bool>(cond), id, __FILE__, __LINE__, #cond)
#define TN(id, a, b, tol) do { const double va_ = (a), vb_ = (b); \
    ::testutil::report(std::abs(va_ - vb_) <= (tol) * std::max(1.0, std::abs(vb_)), id, __FILE__, __LINE__, \
    std::string(#a " ~ " #b " (") + std::to_string(va_) + " vs " + std::to_string(vb_) + ")"); } while (0)
constexpr double Eps = 1e-12;
bool near(double a, double b, double tol = Eps) { return std::abs(a - b) <= tol * std::max(1.0, std::abs(b)); }
bool near(Pt a, Pt b, double tol = Eps) { return near(a.x, b.x, tol) && near(a.y, b.y, tol); }
// Stessa retta: coefficienti proporzionali a (a, b, c).
bool sameLine(const Line& l, double a, double b, double c, double tol = 1e-12) {
    const double n1 = std::max({std::abs(l.a), std::abs(l.b), std::abs(l.c)}), n2 = std::max({std::abs(a), std::abs(b), std::abs(c)});
    // si confronta con il segno del coefficiente piu' grande
    double s1 = 1, s2 = 1;
    if (std::abs(l.a) == n1) s1 = l.a < 0 ? -1 : 1; else if (std::abs(l.b) == n1) s1 = l.b < 0 ? -1 : 1; else s1 = l.c < 0 ? -1 : 1;
    if (std::abs(a) == n2) s2 = a < 0 ? -1 : 1; else if (std::abs(b) == n2) s2 = b < 0 ? -1 : 1; else s2 = c < 0 ? -1 : 1;
    const double k1 = s1 / n1, k2 = s2 / n2;
    return std::abs(l.a * k1 - a * k2) <= tol && std::abs(l.b * k1 - b * k2) <= tol && std::abs(l.c * k1 - c * k2) <= tol;
}
bool onLine(Pt p, const Line& l, double tol = 1e-9) { return ana::pointLineDistance(p, l) <= tol * std::max(1.0, std::max(std::abs(p.x), std::abs(p.y))); }
bool sameCircle(const Circle& c, double x, double y, double r, double tol = 1e-12) { return near(c.x, x, tol) && near(c.y, y, tol) && near(c.r, r, tol); }
// Tipo dell'eccezione: 'S' SyntaxError, 'M' MathError, 'E' altra, 'N' nessuna; what = messaggio.
char errorOf(const std::function<void()>& f, std::string* what = nullptr) {
    try { f(); } catch (const SyntaxError& e) { if (what) *what = e.what(); return 'S'; }
    catch (const MathError& e) { if (what) *what = e.what(); return 'M'; }
    catch (const std::exception& e) { if (what) *what = e.what(); return 'E'; }
    return 'N';
}
bool starts(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }
struct Rng { std::uint64_t x{88172645463325252ull}; double next() { x ^= x << 13; x ^= x >> 7; x ^= x << 17; return static_cast<double>(x >> 11) / 9007199254740992.0; } double in(double a, double b) { return a + (b - a) * next(); } };

// ---------------------------------------------------------------- punti e rette
void pointsAndLines() {
    const Pt a{1, 2}, b{4, 6};
    T("GA-44 distanza AB = 5", near(ana::distance(a, b), 5));
    T("GA-43 punto medio (2.5, 4)", near(ana::midpoint(a, b), Pt{2.5, 4}));
    double m = 0;
    T("GA-45 pendenza 4/3", ana::slope(a, b, m) && near(m, 4.0 / 3));
    T("GA-45 pendenza di una verticale: indefinita", !ana::slope(Pt{2, 1}, Pt{2, 5}, m));
    T("GA-45 pendenza di due punti coincidenti: indefinita", !ana::slope(a, a, m));
    Line l;
    T("GA-46 retta per due punti 4x − 3y + 2 = 0", ana::lineThrough(a, b, l) && sameLine(l, 4, -3, 2));
    T("GA-46 la retta passa per A e B", onLine(a, l) && onLine(b, l));
    double q = 0;
    bool vert = true;
    T("GA-46 forma esplicita y = 4/3 x + 2/3", ana::explicitForm(l, m, q, vert) && !vert && near(m, 4.0 / 3) && near(q, 2.0 / 3));
    T("GA-46 retta per due punti coincidenti: indefinita", !ana::lineThrough(a, Pt{1, 2 + 1e-14}, l));
    Line v;
    T("GA-46 verticale x = 2", ana::lineThrough(Pt{2, 1}, Pt{2, 5}, v) && ana::vertical(v) && ana::explicitForm(v, m, q, vert) && vert && near(q, 2));
    T("GA-46 verticale: nessuna pendenza", !ana::slope(v, m));
    std::int64_t k[3] = {};
    const double c3[3] = {l.a, l.b, l.c};
    T("GA-47 implicita intera 4x − 3y + 2 = 0", ana::integerCoefficients(c3, 3, k) && k[0] == 4 && k[1] == -3 && k[2] == 2);
    const double cv[3] = {v.a, v.b, v.c};
    T("GA-47 implicita intera della verticale x − 2 = 0", ana::integerCoefficients(cv, 3, k) && k[0] == 1 && k[1] == 0 && k[2] == -2);
    {
        Line h;
        T("GA-47 retta per (0, 2) e (3, 0): 2x + 3y − 6 = 0", ana::lineThrough(Pt{0, 2}, Pt{3, 0}, h));
        const double ch[3] = {h.a, h.b, h.c};
        T("GA-47 primo coefficiente positivo", ana::integerCoefficients(ch, 3, k) && k[0] == 2 && k[1] == 3 && k[2] == -6);
    }
    Line bis;
    T("GA-48 asse di AB: 6x + 8y − 47 = 0", ana::bisector(a, b, bis) && sameLine(bis, 6, 8, -47));
    T("GA-48 l'asse passa per il punto medio", onLine(ana::midpoint(a, b), bis));
    T("GA-48 asse di due punti coincidenti: indefinito", !ana::bisector(a, a, bis));
    const Line r{3, 4, -12};
    T("GA-38 distanza punto–retta |3+4−12|/5 = 1", near(ana::pointLineDistance(Pt{1, 1}, r), 1));
    T("GA-38 punto sulla retta: distanza 0", near(ana::pointLineDistance(Pt{4, 0}, r), 0));
    double d = 0;
    T("GA-39 distanza tra parallele 3x+4y−12 = 0 e 6x+8y+1 = 0: 2.5", ana::parallelDistance(r, Line{6, 8, 1}, d) && near(d, 2.5));
    T("GA-39 rette non parallele: distanza indefinita", !ana::parallelDistance(r, Line{4, -3, 0}, d));
    T("GA-40 parallele y = 2x + 1, y = 2x − 3", ana::position(Line{2, -1, 1}, Line{2, -1, -3}, 1) == ana::LinePos::Parallel);
    T("GA-40 coincidenti 2x − y + 1, 4x − 2y + 2", ana::position(Line{2, -1, 1}, Line{4, -2, 2}, 1) == ana::LinePos::Coincident);
    T("GA-40 perpendicolari y = 2x, y = −x/2", ana::position(Line{2, -1, 0}, Line{-0.5, -1, 0}, 1) == ana::LinePos::Perpendicular);
    T("GA-40 incidenti y = x, y = 2x", ana::position(Line{1, -1, 0}, Line{2, -1, 0}, 1) == ana::LinePos::Incident);
    Pt x;
    T("GA-41 intersezione di 2x + y = 5 e x − y = 1: (2, 1)", ana::intersect(Line{2, 1, -5}, Line{1, -1, -1}, x) && near(x, Pt{2, 1}));
    T("GA-41 parallele: nessuna intersezione", !ana::intersect(Line{2, -1, 1}, Line{2, -1, -3}, x));
    T("GA-09 piede di (3, 4) sull'asse x: (3, 0)", near(ana::foot(Pt{3, 4}, Line{0, 1, 0}), Pt{3, 0}));
    T("GA-09 piede di (2, 0) su AB, A(0,0) B(2,2): (1, 1)", ana::foot(Pt{2, 0}, Pt{0, 0}, Pt{2, 2}, x) && near(x, Pt{1, 1}));
    T("GA-09 piede su A = B: indefinito", !ana::foot(Pt{2, 0}, Pt{1, 1}, Pt{1, 1}, x));
    T("GA-10 rapporto k = 2: (4, 2)", ana::ratioPoint(Pt{0, 0}, Pt{6, 3}, 2, x) && near(x, Pt{4, 2}));
    T("GA-10 rapporto k = 1: punto medio", ana::ratioPoint(Pt{0, 0}, Pt{6, 3}, 1, x) && near(x, Pt{3, 1.5}));
    T("GA-10 rapporto k = −2: divisione esterna (12, 6)", ana::ratioPoint(Pt{0, 0}, Pt{6, 3}, -2, x) && near(x, Pt{12, 6}));
    T("GA-10 rapporto k = 0: A", ana::ratioPoint(Pt{1, 1}, Pt{6, 3}, 0, x) && near(x, Pt{1, 1}));
    T("GA-10 rapporto k = −1: indefinito", !ana::ratioPoint(Pt{0, 0}, Pt{6, 3}, -1, x));
    T("GA-10 rapporto k = −1 + 1e−13: indefinito (§6)", !ana::ratioPoint(Pt{0, 0}, Pt{6, 3}, -1 + 1e-13, x));
    {
        double mm = 0;
        const Line ps = ana::pointSlope(Pt{1, 2}, 3, false);
        T("GA-16 retta per (1, 2) con pendenza 3: y = 3x − 1", sameLine(ps, 3, -1, -1) && ana::slope(ps, mm) && near(mm, 3));
        const Line pv = ana::pointSlope(Pt{1, 2}, 0, true);
        T("GA-16 retta verticale per (1, 2): x = 1", ana::vertical(pv) && sameLine(pv, 1, 0, -1));
    }
    {   // D15: direzione con le x crescenti (le y crescenti se verticale), qualunque sia la scrittura
        const Pt d1 = ana::direction(Line{2, -1, 1}), d2 = ana::direction(Line{-2, 1, -1});
        T("GA-17 direzione orientata come le x crescenti", d1.x > 0 && near(d1, d2));
        const Pt d3 = ana::direction(Line{-1, 0, 3});
        T("GA-17 verticale: direzione come le y crescenti", near(d3, Pt{0, 1}));
        Pt p0, p1;
        ana::twoPoints(Line{3, 4, -12}, p0, p1);
        T("GA-17 due punti della retta: piede dall'origine e piede + direzione", near(p0, Pt{1.44, 1.92}) && onLine(p1, Line{3, 4, -12}) && near(ana::distance(p0, p1), 1));
    }
}

// ---------------------------------------------------------------- triangoli
void triangles() {
    const Pt a{0, 0}, b{4, 0}, c{0, 3};
    Pt p;
    double r = 0;
    T("GA-49 area del triangolo 3-4-5: 6", near(ana::triangleArea(a, b, c), 6));
    T("GA-49 determinante con segno (antiorario > 0)", near(ana::det(a, b, c), 12) && near(ana::det(a, c, b), -12));
    T("GA-50 perimetro 12", near(ana::trianglePerimeter(a, b, c), 12));
    T("GA-01 baricentro (4/3, 1)", ana::centroid(a, b, c, p) && near(p, Pt{4.0 / 3, 1}));
    T("GA-02 circocentro (2, 1.5): punto medio dell'ipotenusa", ana::circumcenter(a, b, c, p) && near(p, Pt{2, 1.5}));
    T("GA-52 raggio circoscritto 2.5", ana::circumradius(a, b, c, r) && near(r, 2.5));
    T("GA-04 incentro (1, 1)", ana::incenter(a, b, c, p) && near(p, Pt{1, 1}));
    T("GA-52 raggio inscritto 1", ana::inradius(a, b, c, r) && near(r, 1));
    T("GA-06 ortocentro nel vertice dell'angolo retto", ana::orthocenter(a, b, c, p) && near(p, Pt{0, 0}));
    Circle cc;
    T("GA-03 circonferenza circoscritta (2, 1.5), 2.5", ana::circumcircle(a, b, c, cc) && sameCircle(cc, 2, 1.5, 2.5));
    T("GA-05 circonferenza inscritta (1, 1), 1", ana::incircle(a, b, c, cc) && sameCircle(cc, 1, 1, 1));
    Line l;
    T("GA-13 retta di Eulero 3x − 4y = 0", ana::eulerLine(a, b, c, l) && sameLine(l, 3, -4, 0));
    T("GA-14 nove punti: centro (1, 0.75), raggio 1.25", ana::ninePoint(a, b, c, cc) && sameCircle(cc, 1, 0.75, 1.25));
    T("GA-07 altezza da C: la retta x = 0", ana::altitude(c, a, b, l) && sameLine(l, 1, 0, 0));
    T("GA-08 mediana da A: per (2, 1.5)", ana::median(a, b, c, l) && onLine(Pt{2, 1.5}, l) && onLine(a, l));
    ana::TriangleKind k{};
    T("GA-53 3-4-5: scaleno rettangolo", ana::classify(a, b, c, k) && k.sides == ana::Sides::Scalene && k.angles == ana::Angles::Right);
    const Pt e1{0, 0}, e2{2, 0}, e3{1, std::sqrt(3.0)};
    T("GA-53 equilatero acutangolo", ana::classify(e1, e2, e3, k) && k.sides == ana::Sides::Equilateral && k.angles == ana::Angles::Acute);
    T("GA-13 retta di Eulero di un equilatero: indefinita", !ana::eulerLine(e1, e2, e3, l));
    {
        Pt g, o, i, h;
        T("GA-51 equilatero: i quattro punti notevoli coincidono",
          ana::centroid(e1, e2, e3, g) && ana::circumcenter(e1, e2, e3, o) && ana::incenter(e1, e2, e3, i) && ana::orthocenter(e1, e2, e3, h)
          && near(g, o, 1e-12) && near(g, i, 1e-12) && near(g, h, 1e-12));
    }
    T("GA-53 isoscele ottusangolo (0,0) (4,0) (2,1)", ana::classify(Pt{0, 0}, Pt{4, 0}, Pt{2, 1}, k) && k.sides == ana::Sides::Isosceles && k.angles == ana::Angles::Obtuse);
    T("GA-53 isoscele rettangolo", ana::classify(Pt{0, 0}, Pt{1, 0}, Pt{0, 1}, k) && k.sides == ana::Sides::Isosceles && k.angles == ana::Angles::Right);
    T("GA-53 scaleno acutangolo", ana::classify(Pt{0, 0}, Pt{6, 0}, Pt{2, 4}, k) && k.sides == ana::Sides::Scalene && k.angles == ana::Angles::Acute);
    T("GA-53 nomi", std::string(ana::sidesName(ana::Sides::Isosceles)) == "isoscele" && std::string(ana::anglesName(ana::Angles::Obtuse)) == "ottusangolo");
    // §6: triangolo degenere -> tutti i punti notevoli indefiniti (D3)
    const Pt d1{0, 0}, d2{1, 1}, d3{2, 2};
    T("GA-01 baricentro di un triangolo degenere: indefinito (D3)", !ana::centroid(d1, d2, d3, p));
    T("GA-02 circocentro degenere: indefinito", !ana::circumcenter(d1, d2, d3, p));
    T("GA-04 incentro degenere: indefinito", !ana::incenter(d1, d2, d3, p));
    T("GA-06 ortocentro degenere: indefinito", !ana::orthocenter(d1, d2, d3, p));
    T("GA-52 raggi di un triangolo degenere: indefiniti", !ana::circumradius(d1, d2, d3, r) && !ana::inradius(d1, d2, d3, r));
    T("GA-03 circonferenze di un triangolo degenere: indefinite", !ana::circumcircle(d1, d2, d3, cc) && !ana::incircle(d1, d2, d3, cc) && !ana::ninePoint(d1, d2, d3, cc));
    T("GA-53 tipo di un triangolo degenere: indefinito", !ana::classify(d1, d2, d3, k));
    T("GA-01 due vertici coincidenti: indefinito", !ana::centroid(d1, d1, d3, p));
    T("GA-49 area di un triangolo degenere: 0", near(ana::triangleArea(d1, d2, d3), 0));
    T("GA-01 quasi degenere (|det| appena sopra la soglia) e' definito", ana::centroid(Pt{0, 0}, Pt{1, 0}, Pt{0.5, 1e-9}, p));
    T("GA-54 allineati (0,0) (1,1) (2,2): Sì", ana::collinear(d1, d2, d3));
    T("GA-54 allineati con due punti coincidenti: Sì", ana::collinear(Pt{0, 0}, Pt{0, 0}, Pt{5, 7}));
    T("GA-54 non allineati: No", !ana::collinear(a, b, c));
    T("GA-54 entro la tolleranza 1e−9: Sì", ana::collinear(Pt{0, 0}, Pt{1, 0}, Pt{2, 1e-10}));
    const Pt q4[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    T("GA-55 quattro punti di x² + y² = 1: conciclici", ana::concyclic(q4));
    const Pt n4[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -2}};
    T("GA-55 il quarto fuori: No", !ana::concyclic(n4));
    const Pt l4[4] = {{0, 0}, {1, 1}, {2, 2}, {3, 3}};
    T("GA-55 quattro punti allineati: No", !ana::concyclic(l4));
    const Pt m4[4] = {{0, 0}, {1, 1}, {2, 2}, {0, 1}};
    T("GA-55 tre allineati e un quarto: No", !ana::concyclic(m4));
    const Pt sq[4] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    T("GA-56 area di Gauss del quadrato: 4", near(ana::polygonArea(sq, 4), 4));
    const Pt cw[4] = {{0, 2}, {2, 2}, {2, 0}, {0, 0}};
    T("GA-56 orario: area con segno −4", near(ana::polygonArea(cw, 4), -4));
    const Pt l5[5] = {{0, 0}, {4, 0}, {4, 3}, {2, 5}, {0, 3}};
    T("GA-56 pentagono a L: 12 + 4 = 16", near(ana::polygonArea(l5, 5), 16));
}

// ---------------------------------------------------------------- circonferenze
void circles() {
    const Circle c{2, -1, 3};
    const ana::CircleGen g = ana::general(c);
    T("GA-59 forma generale x² + y² − 4x + 2y − 4 = 0", near(g.alpha, -4) && near(g.beta, 2) && near(g.gamma, -4));
    Circle back;
    T("GA-59 dalla forma generale torna (2, −1), 3", ana::fromGeneral(g, back) && sameCircle(back, 2, -1, 3));
    T("GA-18 x² + y² + 4 = 0: non e' una circonferenza", !ana::fromGeneral({0, 0, 4}, back));
    T("GA-18 x² + y² = 0: degenere", !ana::fromGeneral({0, 0, 0}, back));
    T("GA-61 potenza di (5, 3): 25 − 9 = 16", near(ana::power(Pt{5, 3}, c), 16));
    T("GA-61 potenza di un punto interno < 0", ana::power(Pt{2, 0}, c) < 0);
    T("GA-60 (2, 2) sulla circonferenza", ana::position(Pt{2, 2}, c) == ana::PointPos::On);
    T("GA-60 (2, 0) interno", ana::position(Pt{2, 0}, c) == ana::PointPos::Inside);
    T("GA-60 (5, 3) esterno", ana::position(Pt{5, 3}, c) == ana::PointPos::Outside);
    T("GA-60 entro 1e−9: sulla circonferenza", ana::position(Pt{2, 2 + 1e-10}, c) == ana::PointPos::On);
    const Circle o{0, 0, 5};
    Pt x[2];
    T("GA-62 y = x + 1 secante", ana::position(Line{1, -1, 1}, o) == ana::LineCirclePos::Secant);
    T("GA-63 intersezioni (−4, −3) e (3, 4) nel verso delle x", ana::intersect(Line{1, -1, 1}, o, x) == 2 && near(x[0], Pt{-4, -3}) && near(x[1], Pt{3, 4}));
    T("GA-62 y = 5 tangente", ana::position(Line{0, 1, -5}, o) == ana::LineCirclePos::Tangent);
    T("GA-63 tangente: un punto (0, 5)", ana::intersect(Line{0, 1, -5}, o, x) == 1 && near(x[0], Pt{0, 5}));
    T("GA-62 y = 6 esterna", ana::position(Line{0, 1, -6}, o) == ana::LineCirclePos::External && ana::intersect(Line{0, 1, -6}, o, x) == 0);
    // GA-25 posizioni di due circonferenze
    using CP = ana::CirclesPos;
    T("GA-25 tangenti esterne", ana::position(o, Circle{10, 0, 5}) == CP::TangentExternal);
    T("GA-25 esterne", ana::position(o, Circle{12, 0, 5}) == CP::External);
    T("GA-25 secanti", ana::position(o, Circle{8, 0, 5}) == CP::Secant);
    T("GA-25 tangenti interne", ana::position(o, Circle{3, 0, 2}) == CP::TangentInternal);
    T("GA-25 interne", ana::position(o, Circle{1, 0, 2}) == CP::Internal);
    T("GA-25 concentriche", ana::position(o, Circle{0, 0, 3}) == CP::Concentric);
    T("GA-25 coincidenti", ana::position(o, Circle{0, 0, 5}) == CP::Coincident);
    T("GA-26 distanza dei centri", near(ana::distance(Pt{o.x, o.y}, Pt{8, 6}), 10));
    T("GA-28 intersezioni di due secanti (4, −3), (4, 3)", ana::intersect(o, Circle{8, 0, 5}, x) == 2 && near(x[0], Pt{4, -3}) && near(x[1], Pt{4, 3}));
    T("GA-28 tangenti esterne: un punto (5, 0)", ana::intersect(o, Circle{10, 0, 5}, x) == 1 && near(x[0], Pt{5, 0}));
    T("GA-28 tangenti interne: un punto (5, 0)", ana::intersect(o, Circle{3, 0, 2}, x) == 1 && near(x[0], Pt{5, 0}));
    T("GA-28 esterne, interne, concentriche: nessun punto", ana::intersect(o, Circle{12, 0, 5}, x) == 0 && ana::intersect(o, Circle{1, 0, 2}, x) == 0 && ana::intersect(o, Circle{0, 0, 3}, x) == 0);
    Line l;
    T("GA-27 asse radicale x = 4", ana::radicalAxis(o, Circle{8, 0, 5}, l) && sameLine(l, 1, 0, -4));
    T("GA-27 l'asse radicale passa per le intersezioni", onLine(Pt{4, 3}, l) && onLine(Pt{4, -3}, l));
    T("GA-27 asse radicale di circonferenze esterne: esiste", ana::radicalAxis(o, Circle{12, 0, 5}, l) && near(ana::power(ana::foot(Pt{0, 0}, l), o), ana::power(ana::foot(Pt{0, 0}, l), Circle{12, 0, 5}), 1e-9));
    T("GA-27 concentriche: indefinito", !ana::radicalAxis(o, Circle{0, 0, 3}, l));
    // GA-23 tangenti da un punto
    const Circle t3{0, 0, 3};
    Pt t;
    T("GA-23 da (5, 0): due tangenti", ana::tangentCount(Pt{5, 0}, t3) == 2);
    T("GA-23 punto di tangenza del ramo 0: (1.8, 2.4)", ana::tangentPoint(Pt{5, 0}, t3, 0, t) && near(t, Pt{1.8, 2.4}));
    T("GA-23 punto di tangenza del ramo 1: (1.8, −2.4)", ana::tangentPoint(Pt{5, 0}, t3, 1, t) && near(t, Pt{1.8, -2.4}));
    T("GA-23 tangente 1.8x + 2.4y − 9 = 0", ana::tangentFrom(Pt{5, 0}, t3, 0, l) && sameLine(l, 1.8, 2.4, -9) && onLine(Pt{5, 0}, l));
    T("GA-23 punto sulla circonferenza: una tangente x = 3", ana::tangentCount(Pt{3, 0}, t3) == 1 && ana::tangentFrom(Pt{3, 0}, t3, 0, l) && sameLine(l, 1, 0, -3));
    T("GA-23 punto sulla circonferenza: il ramo 1 e' indefinito", !ana::tangentFrom(Pt{3, 0}, t3, 1, l));
    T("GA-23 punto interno: tangenti indefinite", ana::tangentCount(Pt{1, 0}, t3) == 0 && !ana::tangentFrom(Pt{1, 0}, t3, 0, l) && !ana::tangentPoint(Pt{1, 0}, t3, 1, t));
    // GA-29 tangenti comuni
    const Circle u1{0, 0, 1}, u2{4, 0, 1};
    T("GA-29 esterne: quattro tangenti", ana::commonTangentCount(u1, u2) == 4);
    T("GA-29 esterne: y = −1 e y = 1", ana::commonTangent(u1, u2, 0, l) && sameLine(l, 0, 1, 1) && ana::commonTangent(u1, u2, 1, l) && sameLine(l, 0, 1, -1));
    T("GA-29 interne: per (2, 0)", ana::commonTangent(u1, u2, 2, l) && onLine(Pt{2, 0}, l) && ana::commonTangent(u1, u2, 3, l) && onLine(Pt{2, 0}, l));
    T("GA-29 interne: distanza dai centri = raggi", near(ana::pointLineDistance(Pt{0, 0}, l), 1) && near(ana::pointLineDistance(Pt{4, 0}, l), 1));
    const Circle w2{2, 0, 1};
    T("GA-29 tangenti esterne: tre tangenti, l'interna e' x = 1", ana::commonTangentCount(u1, w2) == 3 && ana::commonTangent(u1, w2, 2, l) && sameLine(l, 1, 0, -1));
    T("GA-29 tangenti esterne: la seconda interna e' indefinita", !ana::commonTangent(u1, w2, 3, l));
    const Circle big{0, 0, 2}, in{1, 0, 1};
    T("GA-29 tangenti interne: una sola tangente x = 2", ana::commonTangentCount(big, in) == 1 && ana::commonTangent(big, in, 0, l) && sameLine(l, 1, 0, -2) && !ana::commonTangent(big, in, 1, l));
    T("GA-29 tangenti interne: nessuna tangente interna", !ana::commonTangent(big, in, 2, l) && !ana::commonTangent(big, in, 3, l));
    T("GA-29 secanti: solo le due esterne", ana::commonTangentCount(o, Circle{8, 0, 5}) == 2 && ana::commonTangent(o, Circle{8, 0, 5}, 0, l) && !ana::commonTangent(o, Circle{8, 0, 5}, 2, l));
    T("GA-29 una dentro l'altra: nessuna", ana::commonTangentCount(o, Circle{1, 0, 2}) == 0 && !ana::commonTangent(o, Circle{1, 0, 2}, 0, l));
    T("GA-29 concentriche: nessuna", !ana::commonTangent(o, Circle{0, 0, 3}, 0, l));
    T("GA-29 coincidenti: infinite (−1), nessuna retta", ana::commonTangentCount(o, o) == -1 && !ana::commonTangent(o, o, 0, l));
}

// ---------------------------------------------------------------- fasci
void pencils() {
    const Line l = ana::pencilLine(Pt{1, 2}, 3);
    T("GA-30 fascio proprio k = 3: y − 2 = 3(x − 1)", sameLine(l, 3, -1, -1) && onLine(Pt{1, 2}, l) && onLine(Pt{2, 5}, l));
    double k = 0;
    T("GA-37 k del membro per (2, 5): 3", ana::pencilLineK(Pt{1, 2}, Pt{2, 5}, k) && near(k, 3));
    T("GA-37 punto sulla verticale per il centro: nessun k", !ana::pencilLineK(Pt{1, 2}, Pt{1, 7}, k));
    T("GA-37 il centro stesso: nessun k", !ana::pencilLineK(Pt{1, 2}, Pt{1, 2}, k));
    const Line base{2, -1, 1};       // y = 2x + 1
    T("GA-31 fascio improprio k = −3: y = 2x − 3", sameLine(ana::pencilParallel(base, -3), 2, -1, -3));
    T("GA-31 k non dipende dalla scrittura della base", sameLine(ana::pencilParallel(Line{-4, 2, -2}, -3), 2, -1, -3));
    T("GA-37 improprio: k per (1, 4) = 2", ana::pencilParallelK(base, Pt{1, 4}, k) && near(k, 2));
    const Line vb{1, 0, -1};         // x = 1
    T("GA-31 base verticale: x = k", sameLine(ana::pencilParallel(vb, 5), 1, 0, -5));
    T("GA-37 base verticale: k = x del punto", ana::pencilParallelK(vb, Pt{7, 3}, k) && near(k, 7));
    const Circle c1{0, 0, 5}, c2{8, 0, 5};
    Circle m;
    T("GA-32 fascio di circonferenze k = 1: (4, 0), 3", ana::pencilCircle(c1, c2, 1, m) && sameCircle(m, 4, 0, 3));
    T("GA-32 il membro passa per i punti base", near(ana::power(Pt{4, 3}, m), 0, 1e-12) && near(ana::power(Pt{4, -3}, m), 0, 1e-12));
    T("GA-32 k = 0: la prima generatrice", ana::pencilCircle(c1, c2, 0, m) && sameCircle(m, 0, 0, 5));
    T("GA-32 k = −1: asse radicale, indefinito", !ana::pencilCircle(c1, c2, -1, m));
    T("GA-32 membro immaginario (r² < 0): indefinito", !ana::pencilCircle(Circle{0, 0, 1}, Circle{10, 0, 1}, 1, m));
    T("GA-37 circonferenze: k per (1, 0) = 1", ana::pencilCircleK(c1, c2, Pt{1, 0}, k) && near(k, 1));
    T("GA-37 punto sull'asse radicale: nessun membro", !ana::pencilCircleK(c1, c2, Pt{4, 7}, k));
    T("GA-37 punto sulla seconda generatrice: nessun k finito", !ana::pencilCircleK(c1, c2, Pt{13, 0}, k));
}

// ---------------------------------------------------------------- razionali
void rationals() {
    std::int64_t p = 0, q = 0;
    T("GA-47 0.75 = 3/4", ana::rational(0.75, p, q) && p == 3 && q == 4);
    T("GA-47 1/3", ana::rational(1.0 / 3, p, q) && p == 1 && q == 3);
    T("GA-47 −2.5 = −5/2", ana::rational(-2.5, p, q) && p == -5 && q == 2);
    T("GA-47 0 = 0/1", ana::rational(0, p, q) && p == 0 && q == 1);
    T("GA-47 7 = 7/1", ana::rational(7, p, q) && p == 7 && q == 1);
    T("GA-47 1/9999", ana::rational(1.0 / 9999, p, q) && p == 1 && q == 9999);
    T("GA-47 1/10001: denominatore oltre 10 000", !ana::rational(1.0 / 10001, p, q));
    T("GA-47 π non e' razionale", !ana::rational(3.14159265358979323846, p, q));
    T("GA-47 √2 non e' razionale", !ana::rational(std::sqrt(2.0), p, q));
    T("GA-47 1e13: fuori intervallo", !ana::rational(1e13, p, q));
    T("GA-47 NaN", !ana::rational(std::nan(""), p, q));
    std::int64_t k[3] = {};
    const double h[3] = {0.5, -1.5, 2};
    T("GA-47 (1/2, −3/2, 2) -> (1, −3, 4)", ana::integerCoefficients(h, 3, k) && k[0] == 1 && k[1] == -3 && k[2] == 4);
    const double n[3] = {-2, -4, 6};
    T("GA-47 (−2, −4, 6) -> (1, 2, −3)", ana::integerCoefficients(n, 3, k) && k[0] == 1 && k[1] == 2 && k[2] == -3);
    const double z[3] = {0, -3, 6};
    T("GA-47 (0, −3, 6) -> (0, 1, −2)", ana::integerCoefficients(z, 3, k) && k[0] == 0 && k[1] == 1 && k[2] == -2);
    const double r2[3] = {std::sqrt(2.0), 1, 0};
    T("GA-47 un dato irrazionale: nessuna forma intera", !ana::integerCoefficients(r2, 3, k));
    const double zero[3] = {0, 0, 0};
    T("GA-47 tutti nulli: nessuna forma intera", !ana::integerCoefficients(zero, 3, k));
}

// ---------------------------------------------------------------- analizzatore
void analyzer() {
    std::string what;
    Line l;
    T("GA-21 2x+3y=6", errorOf([&] { l = ana::lineEquation("2x+3y=6"); }) == 'N' && sameLine(l, 2, 3, -6));
    T("GA-17 y=2x-1 (esplicita)", errorOf([&] { l = ana::lineEquation("y=2x-1"); }) == 'N' && sameLine(l, 2, -1, -1));
    T("GA-17 x=3 (verticale)", errorOf([&] { l = ana::lineEquation("x=3"); }) == 'N' && ana::vertical(l) && sameLine(l, 1, 0, -3));
    T("GA-17 y = −x/2 + 1 con il meno tipografico", errorOf([&] { l = ana::lineEquation("y = \xE2\x88\x92x/2 + 1"); }) == 'N' && sameLine(l, 1, 2, -2));
    T("GA-17 2(x−1)+3(y+2)=0 (parentesi e moltiplicazione implicita)", errorOf([&] { l = ana::lineEquation("2(x-1)+3(y+2)=0"); }) == 'N' && sameLine(l, 2, 3, 4));
    T("GA-17 senza '=': «… = 0»", errorOf([&] { l = ana::lineEquation("3x - 4y + 2"); }) == 'N' && sameLine(l, 3, -4, 2));
    T("GA-17 coefficienti decimali e frazioni", errorOf([&] { l = ana::lineEquation("0.5x+y/4=1/3"); }) == 'N' && sameLine(l, 6, 3, -4));
    T("GA-17 X e Y maiuscole", errorOf([&] { l = ana::lineEquation("Y=2X+1"); }) == 'N' && sameLine(l, 2, -1, 1));
    T("GA-17 y = 5 (orizzontale)", errorOf([&] { l = ana::lineEquation("y=5"); }) == 'N' && sameLine(l, 0, 1, -5));
    Circle c;
    T("GA-18 (x−1)²+(y+2)²=9", errorOf([&] { c = ana::circleEquation("(x-1)\xC2\xB2+(y+2)\xC2\xB2=9"); }) == 'N' && sameCircle(c, 1, -2, 3));
    T("GA-18 x^2+y^2-4x+2y-4=0", errorOf([&] { c = ana::circleEquation("x^2+y^2-4x+2y-4=0"); }) == 'N' && sameCircle(c, 2, -1, 3));
    T("GA-18 2x²+2y²−8=0 (coefficiente comune)", errorOf([&] { c = ana::circleEquation("2x\xC2\xB2+2y\xC2\xB2-8=0"); }) == 'N' && sameCircle(c, 0, 0, 2));
    T("GA-18 X²+Y²=4", errorOf([&] { c = ana::circleEquation("X^2+Y^2=4"); }) == 'N' && sameCircle(c, 0, 0, 2));
    T("GA-18 x² + y² = 2x (membri scambiati)", errorOf([&] { c = ana::circleEquation("x^2+y^2=2x"); }) == 'N' && sameCircle(c, 1, 0, 1));
    T("GA-18 centro lontano (1000, −2000), r = 5", errorOf([&] { c = ana::circleEquation("(x-1000)^2+(y+2000)^2=25"); }) == 'N' && sameCircle(c, 1000, -2000, 5, 1e-9));
    // errori: nulla si crea e il messaggio e' quello del motore
    T("GA-21 due '=': Syntax ERROR", errorOf([] { ana::lineEquation("2x+3y=6=1"); }, &what) == 'S' && starts(what, "Syntax ERROR"));
    T("GA-21 sintassi del motore: Syntax ERROR", errorOf([] { ana::lineEquation("2x+*3y=1"); }, &what) == 'S' && starts(what, "Syntax ERROR"));
    T("GA-21 membro vuoto: Syntax ERROR", errorOf([] { ana::lineEquation("=3"); }, &what) == 'S' && starts(what, "Syntax ERROR"));
    T("GA-21 parentesi chiusa in piu': Syntax ERROR", errorOf([] { ana::circleEquation("(x-1)^2)+y^2=4"); }, &what) == 'S' && starts(what, "Syntax ERROR"));
    T("GA-21 parentesi aperta: chiusa in fondo come sulla fx-CG50", errorOf([] { ana::circleEquation("(x-1)^2+(y-2)^2=(2"); }) == 'N');
    T("GA-21 una conica come retta: Math ERROR non è una retta", errorOf([] { ana::lineEquation("x^2+y=1"); }, &what) == 'M' && what == "Math ERROR: non \xC3\xA8 una retta");
    T("GA-21 0x + 0y = 5: Math ERROR", errorOf([] { ana::lineEquation("0x+0y=5"); }, &what) == 'M' && starts(what, "Math ERROR"));
    T("GA-21 retta come circonferenza: Math ERROR", errorOf([] { ana::circleEquation("2x+3y=6"); }, &what) == 'M' && what == "Math ERROR: non \xC3\xA8 una circonferenza");
    T("GA-21 ellisse: non è una circonferenza", errorOf([] { ana::circleEquation("x^2+2y^2=1"); }, &what) == 'M' && what == "Math ERROR: non \xC3\xA8 una circonferenza");
    T("GA-21 termine xy: non è una circonferenza", errorOf([] { ana::circleEquation("x^2+y^2+xy=1"); }, &what) == 'M');
    T("GA-21 x²+y²+4=0: non è una circonferenza", errorOf([] { ana::circleEquation("x^2+y^2+4=0"); }, &what) == 'M' && what == "Math ERROR: non \xC3\xA8 una circonferenza");
    T("GA-21 x²+y²=0: circonferenza degenere", errorOf([] { ana::circleEquation("x^2+y^2=0"); }, &what) == 'M' && what == "Math ERROR: circonferenza degenere");
    T("GA-21 cubica: equazione non riconosciuta", errorOf([] { ana::lineEquation("x^3+y=1"); }, &what) == 'M' && what == "Math ERROR: equazione non riconosciuta");
    T("GA-21 x³ scritto con l'apice", errorOf([] { ana::lineEquation("x\xC2\xB3+y=1"); }, &what) == 'M' && what == "Math ERROR: equazione non riconosciuta");
    T("GA-21 sin(x)+y=0: non riconosciuta", errorOf([] { ana::lineEquation("sin(x)+y=0"); }, &what) == 'M');
    T("GA-21 1/x = y: Math ERROR (divisione per zero)", errorOf([] { ana::lineEquation("1/x=y"); }, &what) == 'M');
    T("GA-21 √x = y: Math ERROR (non reale)", errorOf([] { ana::lineEquation("\xE2\x88\x9Ax=y"); }, &what) == 'M');
    T("GA-21 1 = 1: Math ERROR", errorOf([] { ana::lineEquation("1=1"); }, &what) == 'M');
    T("GA-21 oltre 128 caratteri: Argument ERROR", errorOf([] { ana::lineEquation(std::string(120, ' ') + "2x+3y=6+0"); }, &what) != 'N' && starts(what, "Argument ERROR"));
    {   // la quadrica intera (fase 3: coniche)
        ana::Quadric q;
        T("GA-21 quadrica 3x² − 2xy + y² + x − 4 = 0", errorOf([&] { q = ana::analyze("3x^2-2xy+y^2+x=4"); }) == 'N'
          && near(q.A, 3) && near(q.B, -2) && near(q.C, 1) && near(q.D, 1) && near(q.E, 0) && near(q.F, -4));
    }
    {   // l'angolo della calcolatrice non cambia e la valutazione e' in radianti
        const auto old = angleMode();
        setAngleMode(AngleMode::Degrees);
        T("GA-21 il modo Deg non tocca l'analizzatore", errorOf([&] { l = ana::lineEquation("y=x+cos(0)"); }) == 'N' && sameLine(l, 1, -1, 1) && angleMode() == AngleMode::Degrees);
        setAngleMode(old);
    }
    {   // andata e ritorno: rette casuali scritte come testo
        Rng rng;
        bool ok = true;
        for (int i = 0; i < 40; ++i) {
            const double a = std::round(rng.in(-9, 9)), b = std::round(rng.in(-9, 9)) + (i % 2 ? 0.5 : 0), c0 = std::round(rng.in(-20, 20));
            if (a == 0 && b == 0) continue;
            const std::string text = std::to_string(a) + "x+(" + std::to_string(b) + ")y+(" + std::to_string(c0) + ")=0";
            Line r;
            ok = ok && errorOf([&] { r = ana::lineEquation(text); }) == 'N' && sameLine(r, a, b, c0, 1e-9);
        }
        T("GA-21 40 rette casuali riconosciute", ok);
    }
}

// ---------------------------------------------------------------- proprieta' (§10, seme fisso)
void properties() {
    Rng rng;
    int tested = 0;
    bool p1 = true, p2 = true, p3 = true, p4 = true, p9 = true;
    for (int i = 0; i < 200; ++i) {
        const Pt a{rng.in(-8, 8), rng.in(-8, 8)}, b{rng.in(-8, 8), rng.in(-8, 8)}, c{rng.in(-8, 8), rng.in(-8, 8)};
        if (std::abs(ana::det(a, b, c)) < 1) continue;
        ++tested;
        Pt g, o, in, h;
        double R = 0, r = 0;
        if (!ana::centroid(a, b, c, g) || !ana::circumcenter(a, b, c, o) || !ana::incenter(a, b, c, in) || !ana::orthocenter(a, b, c, h)
            || !ana::circumradius(a, b, c, R) || !ana::inradius(a, b, c, r)) { p1 = false; continue; }
        Line ma, mb;
        p1 = p1 && ana::median(a, b, c, ma) && ana::median(b, c, a, mb) && onLine(g, ma) && onLine(g, mb);
        p2 = p2 && near(ana::distance(o, a), R, 1e-9) && near(ana::distance(o, b), R, 1e-9) && near(ana::distance(o, c), R, 1e-9);
        Line ab, bc, ca;
        p3 = p3 && ana::lineThrough(a, b, ab) && ana::lineThrough(b, c, bc) && ana::lineThrough(c, a, ca)
             && near(ana::pointLineDistance(in, ab), r, 1e-9) && near(ana::pointLineDistance(in, bc), r, 1e-9) && near(ana::pointLineDistance(in, ca), r, 1e-9);
        p4 = p4 && ana::collinear(g, o, h) && near(ana::distance(h, g), 2 * ana::distance(g, o), 1e-9);
        Circle n;
        Pt f;
        p9 = p9 && ana::ninePoint(a, b, c, n) && near(ana::distance({n.x, n.y}, ana::midpoint(a, b)), n.r, 1e-9)
             && ana::foot(a, b, c, f) && near(ana::distance({n.x, n.y}, f), n.r, 1e-9);
    }
    T("P1 baricentro sulle mediane", p1 && tested > 100);
    T("P2 circocentro equidistante dai vertici", p2);
    T("P3 incentro equidistante dai lati", p3);
    T("P4 G, O, H allineati con HG = 2·GO", p4);
    T("GA-14 nove punti: per i punti medi e i piedi delle altezze", p9);
    bool p5 = true, p6 = true, p7 = true, p8 = true;
    for (int i = 0; i < 200; ++i) {
        const Circle c{rng.in(-5, 5), rng.in(-5, 5), rng.in(0.5, 4)};
        const Pt p{rng.in(-12, 12), rng.in(-12, 12)};
        if (ana::position(p, c) == ana::PointPos::Outside) {
            for (int br = 0; br < 2; ++br) {
                Pt t;
                Line l;
                p5 = p5 && ana::tangentPoint(p, c, br, t) && ana::tangentFrom(p, c, br, l) && onLine(p, l) && onLine(t, l)
                     && near(ana::distance(t, {c.x, c.y}), c.r, 1e-9) && near(ana::pointLineDistance({c.x, c.y}, l), c.r, 1e-9)
                     && std::abs((t.x - c.x) * ana::direction(l).x + (t.y - c.y) * ana::direction(l).y) <= 1e-9 * c.r;
            }
        }
        // P6 potenza = prodotto (con segno) dei segmenti di una secante per P
        const double th = rng.in(0, 3.14159);
        Line s;
        Pt x[2];
        if (ana::lineThrough(p, Pt{p.x + std::cos(th), p.y + std::sin(th)}, s) && ana::intersect(s, c, x) == 2) {
            const double prod = (x[0].x - p.x) * (x[1].x - p.x) + (x[0].y - p.y) * (x[1].y - p.y);
            p6 = p6 && near(prod, ana::power(p, c), 1e-9);
        }
        // tangenti comuni: distanze dai centri uguali ai raggi
        const Circle c2{rng.in(-5, 5), rng.in(-5, 5), rng.in(0.5, 4)};
        for (int w = 0; w < 4; ++w) {
            Line l;
            if (ana::commonTangent(c, c2, w, l))
                p7 = p7 && near(ana::pointLineDistance({c.x, c.y}, l), c.r, 1e-9) && near(ana::pointLineDistance({c2.x, c2.y}, l), c2.r, 1e-9);
        }
        int defined = 0;
        for (int w = 0; w < 4; ++w) { Line l; defined += ana::commonTangent(c, c2, w, l) ? 1 : 0; }
        p7 = p7 && defined == std::max(0, ana::commonTangentCount(c, c2));
        // fascio di circonferenze: ogni membro passa per i punti base
        Pt base[2];
        if (ana::intersect(c, c2, base) == 2) {
            const double k = rng.in(-4, 4);
            Circle m;
            if (ana::pencilCircle(c, c2, k, m))
                p8 = p8 && near(ana::power(base[0], m), 0, 1e-8) && near(ana::power(base[1], m), 0, 1e-8);
            double kk = 0;
            p8 = p8 && (!ana::pencilCircle(c, c2, k, m) || (ana::pencilCircleK(c, c2, Pt{m.x + m.r, m.y}, kk) && near(kk, k, 1e-7)));
        }
    }
    T("P5 tangente perpendicolare al raggio nel punto di tangenza", p5);
    T("P6 potenza = prodotto dei segmenti di una secante", p6);
    T("GA-29 tangenti comuni tangenti a entrambe e nel numero giusto", p7);
    T("GA-32 membri del fascio per i punti base; k per un punto del membro", p8);
}
// ---------------------------------------------------------------- fase 4: grafo
namespace geo = fx::geo;
using geo::Id;
using geo::State;
Pt ptOf(const State& s, Id id) { const geo::Object* o = geo::find(s, id); return o && o->g.ok ? Pt{o->g.a[0], o->g.a[1]} : Pt{NAN, NAN}; }
bool lineOf(const State& s, Id id, Line& l) {
    const geo::Object* o = geo::find(s, id);
    return o && o->g.ok && ana::lineThrough(Pt{o->g.a[0], o->g.a[1]}, Pt{o->g.a[2], o->g.a[3]}, l);
}
bool circleOf(const State& s, Id id, Circle& c) {
    const geo::Object* o = geo::find(s, id);
    if (!o || !o->g.ok || o->kind != geo::Kind::Circle) return false;
    c = {o->g.a[0], o->g.a[1], o->g.a[2]};
    return true;
}
// Ricalcolo incrementale (gia' fatto) uguale a quello completo.
bool sameAsFull(const State& s) {
    State full = s;
    geo::recompute(full);
    for (std::size_t i = 0; i < s.objects.size(); ++i) {
        const auto& a = s.objects[i].g;
        const auto& b = full.objects[i].g;
        if (a.ok != b.ok) return false;
        if (a.ok) for (int k = 0; k < 6; ++k) if (!(a.a[k] == b.a[k])) return false;
    }
    return true;
}
bool roundTrip(const State& s) {
    std::vector<std::uint8_t> b;
    geo::encode(s, b);
    State back;
    if (!geo::decode(back, b.data(), b.size()) || !(back == s)) return false;
    const auto f = geo::encodeFile(s);
    State fs;
    fs.file = s.file;
    return geo::decodeFile(f.data(), f.size(), fs) && fs == s;
}
bool unchangedOnError(State& s, const std::function<void()>& f) {
    const State before = s;
    if (errorOf(f) == 'N') return false;
    return s == before;
}

void triangleConstructs() {
    State s;
    const Id a = geo::addPoint(s, 0, 0), b = geo::addPoint(s, 4, 0), c = geo::addPoint(s, 0, 3);
    const Id g = geo::construct(s, geo::Construct::Centroid, {a, b, c})[0];
    const Id o = geo::construct(s, geo::Construct::Circumcenter, {a, b, c})[0];
    const Id i = geo::construct(s, geo::Construct::Incenter, {a, b, c})[0];
    const Id h = geo::construct(s, geo::Construct::Orthocenter, {a, b, c})[0];
    const Id cc = geo::construct(s, geo::Construct::Circumcircle, {a, b, c})[0];
    const Id ic = geo::construct(s, geo::Construct::Incircle, {a, b, c})[0];
    const Id np = geo::construct(s, geo::Construct::NinePoint, {a, b, c})[0];
    const Id eu = geo::construct(s, geo::Construct::EulerLine, {a, b, c})[0];
    T("GA-01 baricentro legato (4/3, 1), etichetta di punto", near(ptOf(s, g), Pt{4.0 / 3, 1}) && geo::find(s, g)->def == geo::Def::Centroid && geo::find(s, g)->label == "D");
    T("GA-02 circocentro (2, 1.5)", near(ptOf(s, o), Pt{2, 1.5}));
    T("GA-04 incentro (1, 1)", near(ptOf(s, i), Pt{1, 1}));
    T("GA-06 ortocentro (0, 0)", near(ptOf(s, h), Pt{0, 0}));
    Circle k;
    T("GA-03 circoscritta (2, 1.5), 2.5", circleOf(s, cc, k) && sameCircle(k, 2, 1.5, 2.5));
    T("GA-05 inscritta (1, 1), 1", circleOf(s, ic, k) && sameCircle(k, 1, 1, 1));
    T("GA-14 nove punti (1, 0.75), 1.25", circleOf(s, np, k) && sameCircle(k, 1, 0.75, 1.25));
    Line l;
    T("GA-13 retta di Eulero 3x − 4y = 0", lineOf(s, eu, l) && sameLine(l, 3, -4, 0, 1e-9));
    T("GA-13 la retta di Eulero e' una retta", geo::find(s, eu)->kind == geo::Kind::Line);
    // legati: si sposta B, tutto segue (ricalcolo incrementale = completo)
    T("GA-01 spostamento di B", geo::dragPoint(s, b, 6, 0));
    T("GA-01 il baricentro segue (2, 1)", near(ptOf(s, g), Pt{2, 1}) && sameAsFull(s));
    T("GA-03 la circoscritta segue (3, 1.5)", circleOf(s, cc, k) && near(k.x, 3) && near(k.y, 1.5));
    // degenere: indefiniti, poi tornano (§6)
    T("GA-01 C sull'asse x: triangolo degenere", geo::dragPoint(s, c, 3, 0));
    T("GA-01 tutto indefinito", !geo::defined(s, g) && !geo::defined(s, o) && !geo::defined(s, i) && !geo::defined(s, h) && !geo::defined(s, cc)
      && !geo::defined(s, ic) && !geo::defined(s, np) && !geo::defined(s, eu) && sameAsFull(s));
    T("GA-01 C torna su", geo::dragPoint(s, c, 0, 3));
    T("GA-01 tutto torna definito", geo::defined(s, g) && geo::defined(s, o) && geo::defined(s, cc) && geo::defined(s, eu) && near(ptOf(s, g), Pt{2, 1}));
    // un triangolo (poligono di tre vertici) come selezione
    State t;
    const Id p1 = geo::addPoint(t, 0, 0), p2 = geo::addPoint(t, 4, 0), p3 = geo::addPoint(t, 0, 3);
    const Id tri = geo::addPolygon(t, {p1, p2, p3}, true);
    const Id gt = geo::construct(t, geo::Construct::Centroid, {tri})[0];
    T("GA-01 dal triangolo (poligono)", near(ptOf(t, gt), Pt{4.0 / 3, 1}) && geo::find(t, gt)->parents == std::vector<Id>({p1, p2, p3}));
    T("GA-01 un quadrilatero non e' un triangolo", errorOf([&] { geo::construct(t, geo::Construct::Centroid, {p1, p2}); }) == 'M');
    // errori alla creazione: nulla cambia
    State d;
    const Id d1 = geo::addPoint(d, 0, 0), d2 = geo::addPoint(d, 1, 1), d3 = geo::addPoint(d, 2, 2);
    T("GA-01 triangolo degenere alla creazione: Math ERROR, nulla cambia", unchangedOnError(d, [&] { geo::construct(d, geo::Construct::Circumcircle, {d1, d2, d3}); }));
    State e;
    const Id e1 = geo::addPoint(e, 0, 0), e2 = geo::addPoint(e, 2, 0), e3 = geo::addPoint(e, 1, std::sqrt(3.0));
    std::string what;
    T("GA-13 Eulero di un equilatero: Math ERROR", errorOf([&] { geo::construct(e, geo::Construct::EulerLine, {e1, e2, e3}); }, &what) == 'M' && starts(what, "Math ERROR"));
    T("GA-13 nulla e' stato creato", e.objects.size() == 3);
    T("GA-01 punti coincidenti: Math ERROR", errorOf([&] { geo::construct(e, geo::Construct::Centroid, {e1, e1, e2}); }) == 'M');
    // altezza e mediana
    State m;
    const Id ma = geo::addPoint(m, 0, 0), mb = geo::addPoint(m, 4, 0), mc = geo::addPoint(m, 1, 3);
    const Id ab = geo::addLine(m, geo::Kind::Segment, ma, mb);
    const auto alt = geo::construct(m, geo::Construct::Altitude, {mc, ab});
    T("GA-07 altezza da C: piede (1, 0) e segmento C-piede", alt.size() == 2 && near(ptOf(m, alt[0]), Pt{1, 0}) && geo::find(m, alt[1])->kind == geo::Kind::Segment
      && geo::find(m, alt[1])->parents == std::vector<Id>({mc, alt[0]}));
    const auto alt3 = geo::construct(m, geo::Construct::Altitude, {mc, ma, mb});
    T("GA-07 altezza da tre punti (il vertice per primo)", near(ptOf(m, alt3[0]), Pt{1, 0}));
    const auto med = geo::construct(m, geo::Construct::Median, {mc, ab});
    T("GA-08 mediana da C: punto medio (2, 0)", med.size() == 2 && near(ptOf(m, med[0]), Pt{2, 0}));
    const Id mtri = geo::addPolygon(m, {ma, mb, mc}, true);
    const auto med2 = geo::construct(m, geo::Construct::Median, {mtri, ma});
    T("GA-08 mediana dal triangolo e un vertice: punto medio di BC (2.5, 1.5)", near(ptOf(m, med2[0]), Pt{2.5, 1.5}));
    T("GA-07 vertice sul lato: Math ERROR", errorOf([&] { geo::construct(m, geo::Construct::Altitude, {ma, mb, geo::addPoint(m, 2, 0)}); }) == 'M');
    T("GA-07 il piede segue il vertice", geo::dragPoint(m, mc, 3, 2) && near(ptOf(m, alt[0]), Pt{3, 0}) && sameAsFull(m));
}

void analyticConstructs() {
    State s;
    const Id a = geo::addPoint(s, 0, 0), b = geo::addPoint(s, 2, 2), p = geo::addPoint(s, 2, 0);
    const Id ab = geo::addLine(s, geo::Kind::Line, a, b);
    const Id f = geo::construct(s, geo::Construct::Foot, {ab, p})[0];
    T("GA-09 piede di (2, 0) sulla retta y = x: (1, 1)", near(ptOf(s, f), Pt{1, 1}) && geo::find(s, f)->def == geo::Def::Foot);
    const Id f3 = geo::construct(s, geo::Construct::Foot, {p, a, b})[0];
    T("GA-09 piede da tre punti {P, A, B}", near(ptOf(s, f3), Pt{1, 1}));
    T("GA-09 il piede segue la retta", geo::dragPoint(s, b, 2, 0) && near(ptOf(s, f), Pt{2, 0}) && sameAsFull(s));
    State r;
    const Id ra = geo::addPoint(r, 0, 0), rb = geo::addPoint(r, 6, 3);
    const Id seg = geo::addLine(r, geo::Kind::Segment, ra, rb);
    const Id rp = geo::construct(r, geo::Construct::RatioPoint, {seg}, 0, 0, 2)[0];
    T("GA-10 punto nel rapporto k = 2 sul segmento: (4, 2)", near(ptOf(r, rp), Pt{4, 2}) && geo::find(r, rp)->vars == std::vector<double>({2}));
    const Id rp2 = geo::construct(r, geo::Construct::RatioPoint, {ra, rb}, 0, 0, -2)[0];
    T("GA-10 k = −2 da due punti: (12, 6)", near(ptOf(r, rp2), Pt{12, 6}));
    T("GA-10 k = −1: Math ERROR, nulla cambia", unchangedOnError(r, [&] { geo::construct(r, geo::Construct::RatioPoint, {seg}, 0, 0, -1); }));
    // tangenti da un punto
    State t;
    const Id o = geo::addPoint(t, 0, 0), q = geo::addPoint(t, 3, 0);
    const Id circ = geo::addCircle(t, o, q);
    const Id pp = geo::addPoint(t, 5, 0);
    const auto tg = geo::construct(t, geo::Construct::TangentsFrom, {circ, pp});
    T("GA-23 due punti di tangenza e due tangenti", tg.size() == 4 && geo::find(t, tg[0])->kind == geo::Kind::Point && geo::find(t, tg[2])->kind == geo::Kind::Line);
    T("GA-23 T1 (1.8, 2.4), T2 (1.8, −2.4)", near(ptOf(t, tg[0]), Pt{1.8, 2.4}) && near(ptOf(t, tg[1]), Pt{1.8, -2.4}));
    Line l;
    T("GA-23 la tangente passa per P e T1", lineOf(t, tg[2], l) && onLine(Pt{5, 0}, l) && onLine(Pt{1.8, 2.4}, l));
    T("GA-23 P interno: tutto indefinito", geo::dragPoint(t, pp, 1, 0) && !geo::defined(t, tg[0]) && !geo::defined(t, tg[1]) && !geo::defined(t, tg[2]) && !geo::defined(t, tg[3]));
    T("GA-23 P sulla circonferenza: una tangente", geo::dragPoint(t, pp, 0, 3) && geo::defined(t, tg[2]) && !geo::defined(t, tg[3]) && sameAsFull(t));
    T("GA-23 P di nuovo esterno: due tangenti", geo::dragPoint(t, pp, 0, 5) && geo::defined(t, tg[2]) && geo::defined(t, tg[3]));
    const Id inner = geo::addPoint(t, 1, 1);
    T("GA-23 punto interno alla creazione: Math ERROR, nulla cambia", unchangedOnError(t, [&] { geo::construct(t, geo::Construct::TangentsFrom, {circ, inner}); }));
    // due circonferenze
    State c;
    const Id c1 = geo::addCircleEquation(c, "x^2+y^2=25");
    const Id c2 = geo::addCircleEquation(c, "(x-8)^2+y^2=25");
    const Id rad = geo::construct(c, geo::Construct::RadicalAxis, {c1, c2})[0];
    T("GA-27 asse radicale x = 4", lineOf(c, rad, l) && sameLine(l, 1, 0, -4, 1e-9));
    const auto ct = geo::construct(c, geo::Construct::CommonTangents, {c1, c2});
    Circle k1, k2;
    circleOf(c, c1, k1);
    circleOf(c, c2, k2);
    bool tangentAll = ct.size() == 4 && geo::defined(c, ct[0]) && geo::defined(c, ct[1]) && !geo::defined(c, ct[2]) && !geo::defined(c, ct[3]);
    for (int w = 0; w < 2; ++w)
        tangentAll = tangentAll && lineOf(c, ct[static_cast<std::size_t>(w)], l) && near(ana::pointLineDistance({0, 0}, l), 5, 1e-9) && near(ana::pointLineDistance({8, 0}, l), 5, 1e-9);
    T("GA-29 secanti: due tangenti esterne definite, interne indefinite", tangentAll);
    const Id c3 = geo::addCircleEquation(c, "x^2+y^2=4");
    T("GA-27 concentriche: Math ERROR, nulla cambia", unchangedOnError(c, [&] { geo::construct(c, geo::Construct::RadicalAxis, {c1, c3}); }));
    T("GA-29 una dentro l'altra: Math ERROR", unchangedOnError(c, [&] { geo::construct(c, geo::Construct::CommonTangents, {c1, c3}); }));
    T("GA-29 selezione sbagliata: Argument ERROR", errorOf([&] { geo::construct(c, geo::Construct::CommonTangents, {c1}); }) == 'M');
}

void drawAnalytic() {
    State s;
    const Id l = geo::addLineEquation(s, "2x+3y=6");
    Line ln;
    T("GA-17 retta da equazione, legata ai coefficienti", lineOf(s, l, ln) && sameLine(ln, 2, 3, -6, 1e-9) && geo::find(s, l)->def == geo::Def::LineEq
      && geo::find(s, l)->vars == std::vector<double>({2, 3, -6}));
    const auto* o = geo::find(s, l);
    T("GA-17 direzione verso le x crescenti (D15)", o->g.a[2] > o->g.a[0]);
    const Id vtc = geo::addLineEquation(s, "x=3");
    o = geo::find(s, vtc);
    T("GA-17 verticale verso le y crescenti", o->g.a[3] > o->g.a[1] && near(o->g.a[0], 3));
    T("GA-21 Syntax ERROR: nulla si crea", unchangedOnError(s, [&] { geo::addLineEquation(s, "2x+*3y=1"); }));
    T("GA-21 una circonferenza come retta: Math ERROR, nulla si crea", unchangedOnError(s, [&] { geo::addLineEquation(s, "x^2+y^2=1"); }));
    T("GA-21 equazione vuota: Syntax ERROR", errorOf([&] { geo::addLineEquation(s, "  "); }) == 'M');
    const Id c = geo::addCircleEquation(s, "x^2+y^2-4x+2y-4=0");
    Circle k;
    T("GA-18 circonferenza da equazione (2, −1), 3", circleOf(s, c, k) && sameCircle(k, 2, -1, 3) && geo::find(s, c)->vars == std::vector<double>({2, -1, 3}));
    T("GA-18 retta come circonferenza: Math ERROR", unchangedOnError(s, [&] { geo::addCircleEquation(s, "2x+3y=6"); }));
    const Id p = geo::addPoint(s, 1, 2);
    const Id ps = geo::addLineSlope(s, p, 3, false);
    T("GA-16 retta per (1, 2) con m = 3", lineOf(s, ps, ln) && sameLine(ln, 3, -1, -1, 1e-9));
    T("GA-16 legata al punto", geo::dragPoint(s, p, 0, 0) && lineOf(s, ps, ln) && sameLine(ln, 3, -1, 0, 1e-9) && sameAsFull(s));
    const Id pv = geo::addLineSlope(s, p, 0, true);
    T("GA-16 verticale per il punto", lineOf(s, pv, ln) && ana::vertical(ln) && geo::find(s, pv)->flag == 1);
    T("GA-16 senza punto: Argument ERROR", errorOf([&] { geo::addLineSlope(s, l, 1, false); }) == 'M');
    const Id a = geo::addPoint(s, 1, 0), b = geo::addPoint(s, 0, 1), cc = geo::addPoint(s, -1, 0);
    const Id c3 = geo::addCircle3(s, a, b, cc);
    T("GA-19 circonferenza per tre punti selezionati", circleOf(s, c3, k) && sameCircle(k, 0, 0, 1));
    const double xy[6] = {0, 0, 4, 0, 0, 3};
    const std::size_t before = s.objects.size();
    const Id c4 = geo::addCircle3(s, xy);
    T("GA-19 circonferenza da coordinate: tre punti liberi e la circonferenza", circleOf(s, c4, k) && sameCircle(k, 2, 1.5, 2.5) && s.objects.size() == before + 4);
    const double al[6] = {0, 0, 1, 1, 2, 2};
    T("GA-19 punti allineati: Math ERROR, nessun punto resta", unchangedOnError(s, [&] { geo::addCircle3(s, al); }));
    // spostamento di rette e circonferenze da equazione
    T("GA-17 traslazione della retta: c' = c − a dx − b dy", geo::translate(s, {l}, 1, 1) && geo::find(s, l)->vars == std::vector<double>({2, 3, -11}));
    T("GA-18 traslazione della circonferenza", geo::translate(s, {c}, -2, 1) && geo::find(s, c)->vars == std::vector<double>({0, 0, 3}) && sameAsFull(s));
}

void pencilsAndAnimation() {
    State s;
    const Id p0 = geo::addPoint(s, 1, 2);
    const Id pl = geo::construct(s, geo::Construct::PencilProper, {p0}, 0, 0, 3)[0];
    Line l;
    T("GA-30 fascio proprio k = 3: y − 2 = 3(x − 1)", lineOf(s, pl, l) && sameLine(l, 3, -1, -1, 1e-9) && geo::isPencil(geo::find(s, pl)->def));
    const Id base = geo::addLineEquation(s, "y=2x+1");
    const Id pi = geo::construct(s, geo::Construct::PencilImproper, {base}, 0, 0, -3)[0];
    T("GA-31 fascio improprio k = −3: y = 2x − 3", lineOf(s, pi, l) && sameLine(l, 2, -1, -3, 1e-9));
    const Id c1 = geo::addCircleEquation(s, "x^2+y^2=25"), c2 = geo::addCircleEquation(s, "(x-8)^2+y^2=25");
    const Id pc = geo::construct(s, geo::Construct::PencilCircles, {c1, c2}, 0, 0, 1)[0];
    Circle k;
    T("GA-32 fascio di circonferenze k = 1: (4, 0), 3", circleOf(s, pc, k) && sameCircle(k, 4, 0, 3, 1e-9));
    T("GA-32 k = −1: Math ERROR, nulla cambia", unchangedOnError(s, [&] { geo::construct(s, geo::Construct::PencilCircles, {c1, c2}, 0, 0, -1); }));
    T("GA-30 il fascio segue il centro", geo::dragPoint(s, p0, 0, 0) && lineOf(s, pl, l) && sameLine(l, 3, -1, 0, 1e-9) && sameAsFull(s));
    // GA-34 animazione di k
    geo::addAnimation(s, pl, pl, true);
    T("GA-34 animazione di k: t0 = −3, t1 = 3", s.animations.size() == 1 && s.animations[0].point == pl && s.animations[0].path == pl && s.animations[0].t0 == -3 && s.animations[0].t1 == 3);
    geo::setAnimation(s, 0, 5, -2, 2, 1);
    T("GA-34 Edit Animation: k oltre ±10 accettato", errorOf([&] { geo::setAnimation(s, 0, 5, -20, 20, 1); }) == 'N');
    geo::setAnimation(s, 0, 5, -2, 2, 1);
    const State before = s;
    {
        geo::AnimationTask task(s, false, false);
        fx::step::Budget one(1, 0, nullptr);
        task.step(one);
        T("GA-34 primo fotogramma: k = −2", geo::find(s, pl)->vars[0] == -2 && lineOf(s, pl, l) && sameLine(l, -2, -1, 0, 1e-9));
        fx::step::Budget all;
        T("GA-34 fine dell'animazione", task.step(all));
    }
    T("GA-34 alla fine k torna com'era", s == before && geo::find(s, pl)->vars[0] == 3);
    geo::addAnimation(s, pc, pc, false);
    T("GA-34 anche il fascio di circonferenze", s.animations.size() == 2);
    T("GA-34 un punto non e' un fascio: resta la regola di prima", errorOf([&] { geo::addAnimation(s, p0, p0, false); }) == 'M');
    T("GA-34 andata e ritorno nel file (v3)", roundTrip(s));
}

void editsAndFiles() {
    State s;
    const Id a = geo::addPoint(s, 0, 0), b = geo::addPoint(s, 4, 0), c = geo::addPoint(s, 0, 3);
    std::vector<std::uint8_t> v2;
    geo::encode(s, v2);
    T("GA-83 senza oggetti nuovi si scrive la versione 2 (D9)", v2[0] == 2 && geo::requiredVersion(s) == 2 && geo::encodeFile(s)[0] == 2);
    const Id g = geo::construct(s, geo::Construct::Centroid, {a, b, c})[0];
    const Id cc = geo::construct(s, geo::Construct::Circumcircle, {a, b, c})[0];
    const Id le = geo::addLineEquation(s, "y=x+1");
    std::vector<std::uint8_t> v3;
    geo::encode(s, v3);
    T("GA-83 con oggetti nuovi la versione 3", v3[0] == 3 && geo::encodeFile(s)[0] == 3);
    T("GA-83 andata e ritorno (sezione 0x0110 e .pcgeo)", roundTrip(s));
    auto bad = v3;
    bad[0] = 2;
    State t;
    T("GA-83 una versione 2 con valori della 3 e' rifiutata", !geo::decode(t, bad.data(), bad.size()) && t.objects.empty());
    bool cuts = true;
    for (std::size_t cut = 0; cut < v3.size(); cut += 7) { State x; cuts = cuts && !geo::decode(x, v3.data(), cut); }
    T("GA-83 v3 troncata rifiutata", cuts);
    // Undo: l'istantanea della sezione rimette tutto
    State undo;
    T("GA-82 Undo con l'istantanea", geo::decode(undo, v2.data(), v2.size()) && undo.objects.size() == 3);
    // Delete a cascata
    State d = s;
    const std::size_t removed = geo::remove(d, {a});
    T("GA-82 Delete di A: baricentro e circoscritta se ne vanno", removed == 3 && !geo::find(d, g) && !geo::find(d, cc) && geo::find(d, le));
    // Transform: immagini legate
    State tr = s;
    const auto img = geo::transform(tr, geo::TType::Translation, {g, cc, le}, geo::NoId, 1, 2);
    bool images = img.size() == 3;
    for (Id id : img) images = images && geo::defined(tr, id);
    T("GA-82 Transform: baricentro, circoscritta e retta traslati", images && near(ptOf(tr, img[0]), Pt{4.0 / 3 + 1, 3}));
    Circle k;
    T("GA-82 immagine della circoscritta legata", circleOf(tr, img[1], k) && sameCircle(k, 3, 3.5, 2.5, 1e-9) && geo::dragPoint(tr, b, 6, 0) && circleOf(tr, img[1], k) && near(k.x, 4) && sameAsFull(tr));
    // limiti invariati
    State full;
    while (full.objects.size() + 2 < geo::maxObjects()) geo::addPoint(full, static_cast<double>(full.objects.size() % 50), static_cast<double>(full.objects.size() / 50));
    const Id fc1 = geo::addCircleEquation(full, "x^2+y^2=1");
    const Id fc2 = geo::addCircleEquation(full, "(x-5)^2+y^2=1");
    std::string what;
    T("GA-84 limite degli oggetti: Memory ERROR, nulla cambia", unchangedOnError(full, [&] { geo::construct(full, geo::Construct::CommonTangents, {fc1, fc2}); })
      && errorOf([&] { geo::construct(full, geo::Construct::CommonTangents, {fc1, fc2}); }, &what) == 'M' && starts(what, "Memory ERROR"));
}

// ---------------------------------------------------------------- fase 5: misure (GA-25...GA-67)
geo::Measurement M(const State& s, geo::MType t, std::vector<Id> ops) { return geo::measure(s, geo::MSpec{t, std::move(ops)}); }
std::string MT(const State& s, geo::MType t, std::vector<Id> ops) { return geo::measureValueText(s, geo::MSpec{t, std::move(ops)}, s.options.numFormat); }
bool offered(const State& s, std::vector<Id> sel, geo::MType t) {
    const auto all = geo::available(s, sel);
    return std::any_of(all.begin(), all.end(), [&](const geo::MSpec& m) { return m.type == t && m.ops == sel; });
}
void measures() {
    using geo::MType;
    State s;
    s.options.numFormat = geo::FmtNorm;
    // punti e rette
    const Id a = geo::addPoint(s, 1, 2), b = geo::addPoint(s, 4, 6);
    T("GA-44 distanza di due punti", near(M(s, MType::Distance, {a, b}).v[0], 5));
    T("GA-45 pendenza di due punti", offered(s, {a, b}, MType::Slope) && near(M(s, MType::Slope, {a, b}).v[0], 4.0 / 3));
    T("GA-46 equazione esplicita di due punti", offered(s, {a, b}, MType::Equation) && MT(s, MType::Equation, {a, b}) == "y=1.333333333x+0.6666666667");
    T("GA-43 punto medio", offered(s, {a, b}, MType::Midpoint) && MT(s, MType::Midpoint, {a, b}) == "(2.5, 4)" && M(s, MType::Midpoint, {a, b}).count == 2);
    T("GA-47 equazione implicita con interi", MT(s, MType::ImplicitEq, {a, b}) == "4x-3y+2=0");
    T("GA-48 asse del segmento", MT(s, MType::Bisector, {a, b}) == "y=-0.75x+5.875");
    const Id ab = geo::addLine(s, geo::Kind::Segment, a, b);
    T("GA-43 punto medio del segmento", offered(s, {ab}, MType::Midpoint) && MT(s, MType::Midpoint, {ab}) == "(2.5, 4)");
    T("GA-47 implicita del segmento (D13)", MT(s, MType::ImplicitEq, {ab}) == "4x-3y+2=0");
    const Id v1 = geo::addPoint(s, 0, 7), v2 = geo::addPoint(s, 2, 7);
    T("GA-46 retta orizzontale e verticale", MT(s, MType::Equation, {v1, v2}) == "y=0x+7" && MT(s, MType::ImplicitEq, {v1, v2}) == "y-7=0");
    const Id w = geo::addPoint(s, 1, -3);
    T("GA-45 verticale: pendenza indefinita", !M(s, MType::Slope, {a, w}).ok && MT(s, MType::Equation, {a, w}) == "x=1" && MT(s, MType::ImplicitEq, {a, w}) == "x-1=0");
    // due rette (D13: rette intere)
    const Id l1 = geo::addLineEquation(s, "y=2x+1"), l2 = geo::addLineEquation(s, "y=2x-3"), l3 = geo::addLineEquation(s, "y=-x/2+4");
    const Id l4 = geo::addLineEquation(s, "2y=4x+2"), l5 = geo::addLineEquation(s, "y=x");
    T("GA-40 parallele", offered(s, {l1, l2}, MType::Position) && MT(s, MType::Position, {l1, l2}) == "Parallele");
    T("GA-40 perpendicolari", MT(s, MType::Position, {l1, l3}) == "Perpendicolari");
    T("GA-40 coincidenti", MT(s, MType::Position, {l1, l4}) == "Coincidenti");
    T("GA-40 incidenti", MT(s, MType::Position, {l1, l5}) == "Incidenti");
    T("GA-41 intersezione", MT(s, MType::Intersections, {l1, l3}) == "(1.2, 3.4)");
    T("GA-41 parallele: nessuna, coincidenti: infinite", MT(s, MType::Intersections, {l1, l2}) == "Nessuna" && MT(s, MType::Intersections, {l1, l4}) == "Infinite");
    T("GA-39 distanza di rette parallele", near(M(s, MType::LineDistance, {l1, l2}).v[0], 4 / std::sqrt(5.0), 1e-12));
    T("GA-39 non parallele: indefinita", !M(s, MType::LineDistance, {l1, l3}).ok && MT(s, MType::LineDistance, {l1, l3}) == "Undefined");
    const Id p = geo::addPoint(s, 0, 5);
    T("GA-38 distanza punto-retta", offered(s, {p, l1}, MType::LineDistance) && near(M(s, MType::LineDistance, {p, l1}).v[0], 4 / std::sqrt(5.0), 1e-12)
      && near(M(s, MType::LineDistance, {l1, p}).v[0], 4 / std::sqrt(5.0), 1e-12));
    // triangoli
    State t;
    t.options.numFormat = geo::FmtNorm;
    const Id A = geo::addPoint(t, 0, 0), B = geo::addPoint(t, 4, 0), C = geo::addPoint(t, 0, 3);
    T("GA-49 area con tre punti", offered(t, {A, B, C}, MType::Area) && near(M(t, MType::Area, {A, B, C}).v[0], 6));
    T("GA-50 perimetro con tre punti", near(M(t, MType::Perimeter, {A, B, C}).v[0], 12));
    T("GA-51 baricentro", MT(t, MType::Centroid, {A, B, C}) == "(1.333333333, 1)");
    T("GA-51 circocentro", MT(t, MType::Circumcenter, {A, B, C}) == "(2, 1.5)");
    T("GA-51 incentro", MT(t, MType::Incenter, {A, B, C}) == "(1, 1)");
    T("GA-51 ortocentro", MT(t, MType::Orthocenter, {A, B, C}) == "(0, 0)");
    T("GA-52 raggi circoscritto e inscritto", near(M(t, MType::Circumradius, {A, B, C}).v[0], 2.5) && near(M(t, MType::Inradius, {A, B, C}).v[0], 1));
    T("GA-53 tipo", MT(t, MType::TriangleType, {A, B, C}) == "Scaleno rettangolo");
    T("GA-54 non allineati", M(t, MType::Collinear, {A, B, C}).yesNo && MT(t, MType::Collinear, {A, B, C}) == "No");
    const Id tri = geo::addPolygon(t, {A, B, C}, true);
    T("GA-51 poligono di tre vertici", offered(t, {tri}, MType::Centroid) && MT(t, MType::Circumcenter, {tri}) == "(2, 1.5)" && MT(t, MType::TriangleType, {tri}) == "Scaleno rettangolo");
    T("GA-56 area di Gauss coerente con Area", near(M(t, MType::Area, {tri}).v[0], 6) && near(std::abs(ana::polygonArea(std::vector<Pt>{{0, 0}, {4, 0}, {0, 3}}.data(), 3)), 6));
    const Id D = geo::addPoint(t, 8, 0);
    T("GA-54 allineati", MT(t, MType::Collinear, {A, B, D}) == "S\xC3\xAC" && !M(t, MType::Centroid, {A, B, D}).ok);
    T("GA-53 degenere: indefinito", MT(t, MType::TriangleType, {A, B, D}) == "Undefined");
    const Id E = geo::addPoint(t, 4, 3), F = geo::addPoint(t, 5, 5);
    T("GA-55 conciclici (rettangolo)", offered(t, {A, B, E, C}, MType::Concyclic) && MT(t, MType::Concyclic, {A, B, E, C}) == "S\xC3\xAC");
    T("GA-55 non conciclici", MT(t, MType::Concyclic, {A, B, F, C}) == "No");
    // circonferenze
    const Id c = geo::addCircleEquation(s, "(x-1)^2+(y-2)^2=25");
    T("GA-57 centro", offered(s, {c}, MType::Center) && MT(s, MType::Center, {c}) == "(1, 2)");
    T("GA-59 equazione generale", offered(s, {c}, MType::GeneralEq) && MT(s, MType::GeneralEq, {c}) == "x\xC2\xB2+y\xC2\xB2-2x-4y-20=0");
    const Id out = geo::addPoint(s, 7, 10), on = geo::addPoint(s, 4, 6), in = geo::addPoint(s, 1, 3);
    T("GA-60 esterno, sulla circonferenza, interno", MT(s, MType::Position, {out, c}) == "Esterno" && MT(s, MType::Position, {c, on}) == "Sulla circonferenza"
      && MT(s, MType::Position, {in, c}) == "Interno");
    T("GA-61 potenza", offered(s, {out, c}, MType::Power) && near(M(s, MType::Power, {out, c}).v[0], 75) && near(M(s, MType::Power, {in, c}).v[0], -24));
    const Id hs = geo::addLineEquation(s, "y=2"), ht = geo::addLineEquation(s, "y=7"), he = geo::addLineEquation(s, "y=8");
    T("GA-62 secante, tangente, esterna", MT(s, MType::Position, {hs, c}) == "Secante" && MT(s, MType::Position, {c, ht}) == "Tangente" && MT(s, MType::Position, {he, c}) == "Esterna");
    T("GA-63 intersezioni retta-circonferenza", offered(s, {hs, c}, MType::Intersections) && MT(s, MType::Intersections, {hs, c}) == "(-4, 2) (6, 2)"
      && MT(s, MType::Intersections, {ht, c}) == "(1, 7)" && MT(s, MType::Intersections, {he, c}) == "Nessuna");
    const Id k1 = geo::addCircleEquation(s, "x^2+y^2=25"), k2 = geo::addCircleEquation(s, "(x-8)^2+y^2=25"), k3 = geo::addCircleEquation(s, "(x-10)^2+y^2=25");
    const Id k4 = geo::addCircleEquation(s, "x^2+y^2=4");
    T("GA-25 posizione di due circonferenze", MT(s, MType::Position, {k1, k2}) == "Secanti" && MT(s, MType::Position, {k1, k3}) == "Tangenti esterne"
      && MT(s, MType::Position, {k1, k4}) == "Concentriche");
    T("GA-26 distanza dei centri", offered(s, {k1, k2}, MType::CenterDistance) && near(M(s, MType::CenterDistance, {k1, k2}).v[0], 8));
    const std::string xs = MT(s, MType::Intersections, {k1, k2});
    T("GA-28 intersezioni di due circonferenze", xs == "(4, -3) (4, 3)" || xs == "(4, 3) (4, -3)");
    // fasci
    const Id p0 = geo::addPoint(s, 1, 2);
    const Id pl = geo::construct(s, geo::Construct::PencilProper, {p0}, 0, 0, 3)[0];
    const Id pi = geo::construct(s, geo::Construct::PencilImproper, {l1}, 0, 0, -3)[0];
    const Id pc = geo::construct(s, geo::Construct::PencilCircles, {k1, k2}, 0, 0, 1)[0];
    T("GA-33 parametro k", offered(s, {pl}, MType::PencilParam) && near(M(s, MType::PencilParam, {pl}).v[0], 3) && near(M(s, MType::PencilParam, {pc}).v[0], 1));
    T("GA-35 equazione del membro", MT(s, MType::Equation, {pl}) == "y=3x-1" && MT(s, MType::GeneralEq, {pc}) == "x\xC2\xB2+y\xC2\xB2-8x+7=0");
    T("GA-36 centro del fascio", MT(s, MType::PencilCenter, {pl}) == "(1, 2)" && MT(s, MType::PencilCenter, {pi}) == "Improprio (m=2)" && !offered(s, {pc}, MType::PencilCenter));
    const Id q = geo::addPoint(s, 3, 4), q2 = geo::addPoint(s, 2, 0);
    T("GA-37 k per il punto (proprio)", offered(s, {pl, q}, MType::PencilThrough) && near(M(s, MType::PencilThrough, {pl, q}).v[0], 1)
      && MT(s, MType::PencilThrough, {q, pl}) == "1 (y=x+1)");
    T("GA-37 k per il punto (improprio)", MT(s, MType::PencilThrough, {pi, p}) == "5 (y=2x+5)");
    T("GA-37 k per il punto (circonferenze)", near(M(s, MType::PencilThrough, {pc, q2}).v[0], 21.0 / 11, 1e-12));
    // GA-67 scrivere e bloccare
    State e = s;
    std::string what;
    T("GA-67 misura in sola lettura: non bloccabile", errorOf([&] { geo::prepareLock(e, geo::MSpec{MType::Position, {l1, l2}}); }, &what) == 'M' && what == "Argument ERROR: misura non bloccabile");
    T("GA-67 tipi bloccabili", geo::lockable(MType::LineDistance) && geo::lockable(MType::Circumradius) && geo::lockable(MType::Inradius) && geo::lockable(MType::Center)
      && geo::lockable(MType::Power) && geo::lockable(MType::CenterDistance) && geo::lockable(MType::PencilParam) && !geo::lockable(MType::Midpoint) && !geo::lockable(MType::TriangleType));
    geo::setValue(e, geo::MSpec{MType::PencilParam, {pl}}, 2);
    Line ln;
    T("GA-33 k scritto e bloccato", near(geo::find(e, pl)->vars[0], 2, 1e-9) && geo::isLocked(e, geo::MSpec{MType::PencilParam, {pl}}) && lineOf(e, pl, ln) && sameLine(ln, 2, -1, 0, 1e-6));
    geo::setValue(e, geo::MSpec{MType::LineDistance, {p, l1}}, 1);
    T("GA-38 distanza scritta: la figura si adatta", near(M(e, MType::LineDistance, {p, l1}).v[0], 1, 1e-9));
    geo::setValue(e, geo::MSpec{MType::CenterDistance, {k1, k2}}, 10);
    T("GA-26 distanza dei centri 10: tangenti esterne", near(M(e, MType::CenterDistance, {k1, k2}).v[0], 10, 1e-9) && MT(e, MType::Position, {k1, k2}) == "Tangenti esterne");
    geo::setValue(e, geo::MSpec{MType::Center, {c}}, 3, 4);
    T("GA-57 centro scritto (due residui)", MT(e, MType::Center, {c}) == "(3, 4)");
    T("GA-52 raggio non positivo rifiutato", errorOf([&] { geo::setValue(t, geo::MSpec{MType::Circumradius, {A, B, C}}, 0); }) == 'M');
    geo::setValue(t, geo::MSpec{MType::Circumradius, {A, B, C}}, 5);
    T("GA-52 R circoscritto scritto", near(M(t, MType::Circumradius, {A, B, C}).v[0], 5, 1e-9));
    geo::setValue(t, geo::MSpec{MType::Area, {A, B, C}}, 12);
    T("GA-49 area di tre punti bloccata", near(M(t, MType::Area, {A, B, C}).v[0], 12, 1e-9) && near(M(t, MType::Circumradius, {A, B, C}).v[0], 5, 1e-9));
    T("GA-67 blocchi nuovi: file v3", geo::requiredVersion(e) == 3 && roundTrip(e) && roundTrip(t));
    // GA-64 PASTE: testi che si aggiornano, fino a 4 operandi
    State g = s;
    const Id m1 = geo::addMeasureText(g, geo::MSpec{MType::Position, {l1, l3}}, 0, 0);
    const Id m2 = geo::addMeasureText(g, geo::MSpec{MType::GeneralEq, {c}}, 0, 1);
    const Id m3 = geo::addMeasureText(g, geo::MSpec{MType::CenterDistance, {k1, k2}}, 0, 2);
    T("GA-64 incollate: etichetta e testo", geo::measureText(g, *geo::find(g, m1)) == "Posizione: Perpendicolari" && geo::measureText(g, *geo::find(g, m2)) == "x\xC2\xB2+y\xC2\xB2-2x-4y-20=0"
      && geo::measureText(g, *geo::find(g, m3)) == "Dist. centri=8");
    State g4;                                   // (t ha i blocchi di sopra: i punti si sono mossi)
    const Id A4 = geo::addPoint(g4, 0, 0), B4 = geo::addPoint(g4, 4, 0), C4 = geo::addPoint(g4, 0, 3), E4 = geo::addPoint(g4, 4, 3);
    const Id m4 = geo::addMeasureText(g4, geo::MSpec{MType::Concyclic, {A4, B4, E4, C4}}, 0, 0);
    T("GA-64 quattro operandi", geo::find(g4, m4)->parents.size() == 4 && geo::measureText(g4, *geo::find(g4, m4)) == "Conciclici=S\xC3\xAC" && roundTrip(g4) && geo::requiredVersion(g4) == 3);
    geo::dragPoint(g4, E4, 6, 3);
    T("GA-64 il testo si aggiorna", geo::measureText(g4, *geo::find(g4, m4)) == "Conciclici=No");
    geo::remove(g4, {E4});
    T("GA-64 Delete a cascata", !geo::find(g4, m4));
    T("GA-64 Label ed Expression non si incollano", errorOf([&] { geo::addMeasureText(g, geo::MSpec{MType::Label, {a}}, 0, 0); }) == 'M');
    s.options.lengthUnit = 1;
    T("GA-64 unita' di lunghezza", geo::unitText(s, MType::LineDistance).size() > 1 && geo::unitText(s, MType::Power).find("\xC2\xB2") != std::string::npos
      && geo::unitText(s, MType::Position).empty());
    s.options.lengthUnit = 0;
    // GA-65 @n nelle espressioni
    const Id ex = geo::addExpression(g, 3, 3, "@" + std::to_string(geo::find(g, m3)->seq) + "*2");
    T("GA-65 @n con una misura nuova", near(M(g, MType::Expression, {ex}).v[0], 16));
    T("GA-65 la casella dell'espressione mostra il valore", MT(g, MType::Expression, {ex}) == "16");
    const Id ex2 = geo::addExpression(g, 3, 4, "@" + std::to_string(geo::find(g, m1)->seq) + "+1");
    T("GA-65 misura di solo testo in @n: indefinita", !M(g, MType::Expression, {ex2}).ok);
    // GA-66 TABLE
    State tb = s;
    T("GA-66 solo testo: rifiutata", errorOf([&] { geo::addTableColumn(tb, geo::MSpec{MType::Position, {l1, l2}}); }, &what) == 'M' && what == "Argument ERROR: misura non numerica");
    T("GA-66 Si'/No: rifiutata", errorOf([&] { geo::addTableColumn(tb, geo::MSpec{MType::Collinear, {a, b, p}}); }) == 'M');
    geo::addTableColumn(tb, geo::MSpec{MType::Midpoint, {a, b}});
    geo::addTableColumn(tb, geo::MSpec{MType::PencilParam, {pl}});
    T("GA-66 coppia: due colonne, k: una", tb.columns.size() == 3 && tb.columns[0].comp == 0 && tb.columns[1].comp == 1);
    T("GA-66 colonne nuove: file v3", geo::requiredVersion(tb) == 3 && roundTrip(tb));
    // v2 senza oggetti nuovi
    State old;
    const Id o1 = geo::addPoint(old, 0, 0), o2 = geo::addPoint(old, 3, 4);
    geo::addMeasureText(old, geo::MSpec{MType::Distance, {o1, o2}}, 0, 0);
    T("GA-83 misure di prima: resta la versione 2", geo::requiredVersion(old) == 2);
    geo::addMeasureText(old, geo::MSpec{MType::Midpoint, {o1, o2}}, 0, 1);
    T("GA-83 misura nuova incollata: versione 3", geo::requiredVersion(old) == 3 && roundTrip(old));
}

// ---------------------------------------------------------------- fase 5: Formule (GA-69...GA-71)
std::string last(const geo::Formula& f) { return f.lines.empty() ? std::string() : f.lines.back(); }
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
void formulas() {
    using geo::MType;
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id a = geo::addPoint(s, 1, 2), b = geo::addPoint(s, 4, 6), o = geo::addPoint(s, 0, 0), u = geo::addPoint(s, 1, 1);
    geo::Formula f = geo::formulaOf(s, geo::MSpec{MType::Distance, {a, b}});
    T("GA-69 distanza: formula, sostituzione, risultato", f.title == "Distanza tra due punti" && f.lines.size() == 3 && has(f.lines[0], "\xE2\x88\x9A((x\xE2\x82\x82-x\xE2\x82\x81)")
      && has(f.lines[1], "(4-1)") && last(f) == "d = 5");
    T("GA-70 radicale: \xE2\x88\x9A" "2", last(geo::formulaOf(s, geo::MSpec{MType::Distance, {o, u}})) == "d = \xE2\x88\x9A" "2 \xE2\x89\x88 1.414213562");
    T("GA-70 frazione: pendenza 4/3", last(geo::formulaOf(s, geo::MSpec{MType::Slope, {a, b}})) == "m = 4/3 = 1.333333333");
    T("GA-70 punto medio esatto", last(geo::formulaOf(s, geo::MSpec{MType::Midpoint, {a, b}})) == "M = (5/2, 4) = (2.5, 4)");
    const Id A = geo::addPoint(s, 0, 0), B = geo::addPoint(s, 4, 0), C = geo::addPoint(s, 0, 3);
    T("GA-70 area con il determinante", last(geo::formulaOf(s, geo::MSpec{MType::Area, {A, B, C}})) == "S = 6");
    T("GA-70 R = abc/(4S) = 5/2", last(geo::formulaOf(s, geo::MSpec{MType::Circumradius, {A, B, C}})) == "R = 5/2 = 2.5");
    T("GA-70 r = S/p = 1", last(geo::formulaOf(s, geo::MSpec{MType::Inradius, {A, B, C}})) == "r = 1");
    T("GA-70 baricentro esatto", last(geo::formulaOf(s, geo::MSpec{MType::Centroid, {A, B, C}})) == "G = (4/3, 1) = (1.333333333, 1)");
    T("GA-70 circocentro e ortocentro", last(geo::formulaOf(s, geo::MSpec{MType::Circumcenter, {A, B, C}})) == "O = (2, 3/2) = (2, 1.5)"
      && last(geo::formulaOf(s, geo::MSpec{MType::Orthocenter, {A, B, C}})) == "H = (0, 0)");
    const Id c = geo::addCircleEquation(s, "(x-1)^2+(y-2)^2=25");
    T("GA-70 area del cerchio: 25\xCF\x80", has(last(geo::formulaOf(s, geo::MSpec{MType::Area, {c}})), "25\xCF\x80 \xE2\x89\x88 78.53981634"));
    T("GA-69 equazione generale: \xCE\xB1, \xCE\xB2, \xCE\xB3", has(geo::formulaOf(s, geo::MSpec{MType::GeneralEq, {c}}).lines[1], "= -20") && last(geo::formulaOf(s, geo::MSpec{MType::GeneralEq, {c}})) == "x\xC2\xB2+y\xC2\xB2-2x-4y-20=0");
    const Id l1 = geo::addLineEquation(s, "y=2x+1"), p = geo::addPoint(s, 0, 5), out = geo::addPoint(s, 7, 10);
    T("GA-70 distanza punto-retta 4\xE2\x88\x9A" "5/5", has(last(geo::formulaOf(s, geo::MSpec{MType::LineDistance, {p, l1}})), "4\xE2\x88\x9A" "5/5 \xE2\x89\x88 1.788854382"));
    T("GA-70 potenza 75", last(geo::formulaOf(s, geo::MSpec{MType::Power, {out, c}})) == "p = 75");
    const Id l3 = geo::addLineEquation(s, "y=-x/2+4");
    T("GA-70 intersezione con Cramer", last(geo::formulaOf(s, geo::MSpec{MType::Intersections, {l1, l3}})) == "(6/5, 17/5) = (1.2, 3.4)");
    const Id pl = geo::construct(s, geo::Construct::PencilProper, {a}, 0, 0, 3)[0];
    T("GA-69 k per il punto", last(geo::formulaOf(s, geo::MSpec{MType::PencilThrough, {pl, b}})) == "k = 4/3 = 1.333333333:  y=1.333333333x+0.6666666667");
    // dati non razionali: solo il decimale
    const Id r2 = geo::addPoint(s, std::sqrt(2.0), 0);
    T("GA-70 dati irrazionali: decimale", last(geo::formulaOf(s, geo::MSpec{MType::Distance, {o, r2}})) == "d = 1.414213562");
    s.options.numFormat = 2;
    T("GA-70 Number Format nel decimale", last(geo::formulaOf(s, geo::MSpec{MType::Distance, {o, u}})) == "d = \xE2\x88\x9A" "2 \xE2\x89\x88 1.41");
    T("GA-69 indefinita", last(geo::formulaOf(s, geo::MSpec{MType::LineDistance, {l1, l3}})) == "Undefined");
    T("GA-69 Deg/Rad nella direzione", has(last(geo::formulaOf(s, geo::MSpec{MType::Direction, {geo::addLine(s, geo::Kind::Segment, o, u)}})), "45"));
    // GA-71 indice
    bool pages = true;
    for (int i = 0; i < geo::FormulaPages; ++i) pages = pages && !geo::formulaIndex(i).title.empty() && geo::formulaIndex(i).lines.size() == 8;
    // v1.25.0 parti 6-7: tre pagine delle coniche e dei luoghi dopo i Fasci
    T("GA-71 indice delle formule: sette pagine", pages && geo::FormulaPages == 7 && geo::formulaIndex(0).title == "Punti e rette" &&
      geo::formulaIndex(3).title == "Fasci" && geo::formulaIndex(4).title == "Parabola" && geo::formulaIndex(9).title == "Coniche e luoghi");
    // ogni tipo di misura proposto ha una formula che termina con il valore della casella o un risultato
    State all = s;
    bool every = true;
    for (const auto& o2 : all.objects) for (const auto& m : geo::available(all, {o2.id})) every = every && !geo::formulaOf(all, m).lines.empty();
    T("GA-69 una formula per ogni misura proposta", every);
}
} // namespace

int main() {
    const std::pair<const char*, void (*)()> groups[] = {{"pointsAndLines", pointsAndLines}, {"triangles", triangles}, {"circles", circles},
                                                         {"pencils", pencils}, {"rationals", rationals}, {"analyzer", analyzer},
                                                         {"properties", properties}, {"triangleConstructs", triangleConstructs},
                                                         {"analyticConstructs", analyticConstructs}, {"drawAnalytic", drawAnalytic},
                                                         {"pencilsAndAnimation", pencilsAndAnimation}, {"editsAndFiles", editsAndFiles},
                                                         {"measures", measures}, {"formulas", formulas}};
    for (const auto& g : groups) {
        try { g.second(); } catch (const std::exception& e) { ::testutil::report(false, g.first, __FILE__, __LINE__, std::string("eccezione: ") + e.what()); }
    }
    return testutil::finish("geometry_analytic_test");
}
