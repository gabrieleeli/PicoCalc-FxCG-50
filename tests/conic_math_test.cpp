// v1.25.0 (solo Pimoroni Pico Plus 2 W): matematica comune delle coniche
// (fx::conicmath, include/conic_math.hpp), usata da Conic Graphs e da Geometry.
// Fase 3 delle parti 6 e 7: un caso per voce della tabella di
// docs/reports/ANALISI_FONTI_v1.25.0.md §3.8 (GA-72...GA-80, GA-24, GA-68) con
// l'id nel nome. Esempi da scuola con i valori noti, forme generali ruotate e
// traslate, conica per cinque punti, elementi, tangenti (anche da un punto
// esterno), intersezioni con rette e circonferenze, similitudini,
// riconoscimento dei luoghi campionati e proprieta' con seme fisso.
#include "conic_math.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace cm = fx::conicmath;
using cm::Canonical;
using cm::Line;
using cm::Pt;
using cm::Quadric;
using cm::Type;

namespace {
#define T(id, cond) ::testutil::report(static_cast<bool>(cond), id, __FILE__, __LINE__, #cond)
#define TN(id, a, b, tol) do { const double va_ = (a), vb_ = (b); \
    ::testutil::report(std::abs(va_ - vb_) <= (tol) * std::max(1.0, std::abs(vb_)), id, __FILE__, __LINE__, \
    std::string(#a " ~ " #b " (") + std::to_string(va_) + " vs " + std::to_string(vb_) + ")"); } while (0)
constexpr double Pi = 3.14159265358979323846;
bool near(double a, double b, double tol = 1e-12) { return std::abs(a - b) <= tol * std::max(1.0, std::abs(b)); }
bool near(Pt a, Pt b, double tol = 1e-12) { return near(a.x, b.x, tol) && near(a.y, b.y, tol); }
// Stessa quadrica a meno di un fattore (confronto dopo la normalizzazione sul coefficiente piu' grande).
bool sameQuadric(const Quadric& p, const Quadric& q, double tol = 1e-9) {
    const double a[6] = {p.A, p.B, p.C, p.D, p.E, p.F}, b[6] = {q.A, q.B, q.C, q.D, q.E, q.F};
    int ia = 0, ib = 0;
    for (int i = 1; i < 6; ++i) { if (std::abs(a[i]) > std::abs(a[ia])) ia = i; if (std::abs(b[i]) > std::abs(b[ib])) ib = i; }
    if (a[ia] == 0 || b[ib] == 0) return false;
    for (int i = 0; i < 6; ++i) if (std::abs(a[i] / a[ia] - b[i] / b[ia]) > tol) return false;
    return true;
}
// Stessa retta: coefficienti proporzionali.
bool sameLine(const Line& l, double a, double b, double c, double tol = 1e-9) {
    return sameQuadric({0, 0, 0, l.a, l.b, l.c}, {0, 0, 0, a, b, c}, tol);
}
double lineValue(const Line& l, Pt p) { return (l.a * p.x + l.b * p.y + l.c) / std::hypot(l.a, l.b); }
bool onConic(const Canonical& c, Pt p, double tol = 1e-9) { return cm::distance(c, p) <= tol * cm::scale(c); }
bool sameCanonical(const Canonical& a, const Canonical& b, double tol = 1e-9) {
    if (a.type != b.type) return false;
    return sameQuadric(cm::general(a), cm::general(b), tol);
}
struct Rng { std::uint64_t x{88172645463325252ull}; double next() { x ^= x << 13; x ^= x >> 7; x ^= x << 17; return static_cast<double>(x >> 11) / 9007199254740992.0; } double in(double a, double b) { return a + (b - a) * next(); } };

Canonical canon(const Quadric& q) {
    Canonical c;
    c.a = -1;            // invalido se canonical fallisce
    cm::canonical(q, c);
    return c;
}

// ---------------------------------------------------------------- GA-72/GA-74: equazioni da scuola
void schoolEquations() {
    // x²/25 + y²/9 = 1 -> 9x² + 25y² − 225 = 0: a = 5, b = 3, c = 4, e = 4/5, area 15π
    {
        const Canonical e = canon({9, 0, 25, 0, 0, -225});
        T("GA-74 ellisse 9x²+25y²=225: tipo", e.type == Type::Ellipse && cm::typeOf({9, 0, 25, 0, 0, -225}) == Type::Ellipse);
        T("GA-74 ellisse: centro e semiassi", e.x == 0 && e.y == 0 && near(e.a, 5) && near(e.b, 3) && e.phi == 0);
        Pt f[2];
        T("GA-74 ellisse: fuochi (±4, 0)", cm::foci(e, f) == 2 && near(f[0], {-4, 0}) && near(f[1], {4, 0}));
        Pt v[4];
        T("GA-74 ellisse: vertici", cm::vertices(e, v) == 4 && near(v[0], {-5, 0}) && near(v[1], {5, 0}) && near(v[2], {0, -3}) && near(v[3], {0, 3}));
        TN("GA-74 ellisse: e = 4/5", cm::eccentricity(e), 0.8, 1e-12);
        double area = 0;
        T("GA-74 ellisse: area π a b", cm::area(e, area) && near(area, 15 * Pi));
        Line d[2];
        T("GA-74 ellisse: direttrici x = ±25/4", cm::directrices(e, d) == 2 && sameLine(d[0], 1, 0, 25.0 / 4) && sameLine(d[1], 1, 0, -25.0 / 4));
        Line ax[2];
        T("GA-74 ellisse: assi y = 0, x = 0", cm::axes(e, ax) == 2 && sameLine(ax[0], 0, 1, 0) && sameLine(ax[1], 1, 0, 0));
        Line as[2];
        T("GA-74 ellisse: nessun asintoto", cm::asymptotes(e, as) == 0);
        TN("GA-74 ellisse: semilato retto b²/a", cm::semiLatusRectum(e), 9.0 / 5, 1e-12);
        T("GA-74 ellisse: non e' una circonferenza", !cm::isCircle(e));
    }
    // ellisse verticale x²/9 + y²/25 = 1: asse focale verticale, fuochi (0, ±4)
    {
        const Canonical e = canon({25, 0, 9, 0, 0, -225});
        T("GA-74 ellisse verticale: phi = π/2, a = 5", near(e.phi, Pi / 2) && near(e.a, 5) && near(e.b, 3));
        Pt f[2];
        T("GA-74 ellisse verticale: fuochi (0, ∓4) esatti", cm::foci(e, f) == 2 && f[0].x == 0 && f[1].x == 0 && near(f[0].y, -4) && near(f[1].y, 4));
    }
    // circonferenza x² + y² − 4x + 6y − 12 = 0: centro (2, −3), r = 5
    {
        const Canonical c = canon({1, 0, 1, -4, 6, -12});
        T("GA-74 circonferenza: centro e raggio", c.type == Type::Ellipse && cm::isCircle(c) && near(c.x, 2) && near(c.y, -3) && near(c.a, 5) && near(c.b, 5));
        Pt f[2];
        T("GA-74 circonferenza: un solo fuoco (il centro)", cm::foci(c, f) == 1 && near(f[0], {2, -3}));
        Line d[2];
        T("GA-74 circonferenza: nessuna direttrice, e = 0", cm::directrices(c, d) == 0 && cm::eccentricity(c) == 0);
    }
    // iperbole x²/16 − y²/9 = 1: a = 4, b = 3, c = 5, e = 5/4, asintoti y = ±3/4 x
    {
        const Quadric q{9, 0, -16, 0, 0, -144};
        const Canonical h = canon(q);
        T("GA-74 iperbole: tipo dal discriminante", h.type == Type::Hyperbola && cm::discriminant(q) > 0);
        T("GA-74 iperbole: a, b", near(h.a, 4) && near(h.b, 3) && h.phi == 0);
        Pt f[2];
        T("GA-74 iperbole: fuochi (±5, 0)", cm::foci(h, f) == 2 && near(f[0], {-5, 0}) && near(f[1], {5, 0}));
        Pt v[4];
        T("GA-74 iperbole: vertici (±4, 0)", cm::vertices(h, v) == 2 && near(v[0], {-4, 0}) && near(v[1], {4, 0}));
        TN("GA-74 iperbole: e = 5/4", cm::eccentricity(h), 1.25, 1e-12);
        Line as[2];
        T("GA-74 iperbole: asintoti 3x ∓ 4y = 0", cm::asymptotes(h, as) == 2 && sameLine(as[0], 3, -4, 0) && sameLine(as[1], 3, 4, 0));
        Line d[2];
        T("GA-74 iperbole: direttrici x = ±16/5", cm::directrices(h, d) == 2 && sameLine(d[0], 1, 0, 16.0 / 5) && sameLine(d[1], 1, 0, -16.0 / 5));
        double area = 0;
        T("GA-74 iperbole: area non definita", !cm::area(h, area));
    }
    // iperbole coniugata y²/9 − x²/16 = 1: asse focale verticale
    {
        const Canonical h = canon({-9, 0, 16, 0, 0, -144});
        Pt f[2];
        T("GA-74 iperbole verticale: a = 3, fuochi (0, ±5)", h.type == Type::Hyperbola && near(h.a, 3) && near(h.b, 4) &&
          cm::foci(h, f) == 2 && near(std::abs(f[0].y), 5) && f[0].x == 0 && f[0].y == -f[1].y);
    }
    // parabola y = x²/4 (x² − 4y = 0): vertice O, fuoco (0, 1), direttrice y = −1, p = 2
    {
        const Canonical p = canon({1, 0, 0, 0, -4, 0});
        T("GA-74 parabola y = x²/4: tipo, vertice, p", p.type == Type::Parabola && near(p.x, 0) && near(p.y, 0) && near(p.p, 2) && near(p.phi, Pi / 2));
        Pt f[2];
        T("GA-74 parabola: fuoco (0, 1)", cm::foci(p, f) == 1 && near(f[0], {0, 1}));
        Line d[2];
        T("GA-74 parabola: direttrice y = −1", cm::directrices(p, d) == 1 && sameLine(d[0], 0, 1, 1));
        Line ax[2];
        T("GA-74 parabola: asse x = 0 (uno solo)", cm::axes(p, ax) == 1 && sameLine(ax[0], 1, 0, 0));
        T("GA-74 parabola: e = 1, semilato retto p", cm::eccentricity(p) == 1 && near(cm::semiLatusRectum(p), 2));
        Pt v[4];
        T("GA-74 parabola: un vertice", cm::vertices(p, v) == 1 && near(v[0], {0, 0}));
    }
    // parabola y² = −8x (y² + 8x = 0): verso −x, fuoco (−2, 0)
    {
        const Canonical p = canon({0, 0, 1, 8, 0, 0});
        Pt f[2];
        T("GA-74 parabola y² = −8x: fuoco (−2, 0), p = 4", p.type == Type::Parabola && near(p.p, 4) && cm::foci(p, f) == 1 && near(f[0], {-2, 0}));
    }
    // parabola traslata y = x² − 4x + 3: vertice (2, −1), fuoco (2, −3/4)
    {
        const Canonical p = canon({1, 0, 0, -4, -1, 3});
        Pt f[2];
        T("GA-74 parabola y = x² − 4x + 3: vertice (2, −1)", near(p.x, 2) && near(p.y, -1) && near(p.p, 0.5));
        T("GA-74 parabola y = x² − 4x + 3: fuoco (2, −3/4)", cm::foci(p, f) == 1 && near(f[0], {2, -0.75}));
    }
    // ellisse traslata (x − 1)²/4 + (y + 2)² = 1
    {
        const Canonical e = canon({1, 0, 4, -2, 16, 13});
        T("GA-74 ellisse traslata: centro (1, −2), a = 2, b = 1", near(e.x, 1) && near(e.y, -2) && near(e.a, 2) && near(e.b, 1));
    }
}

// ---------------------------------------------------------------- GA-72: forme ruotate e degeneri
void rotatedAndDegenerate() {
    // iperbole equilatera xy = 1 (B = 1, F = −1): asse focale y = x, a = b = √2, fuochi (±√2, ±√2)
    {
        const Quadric q{0, 1, 0, 0, 0, -1};
        const Canonical h = canon(q);
        T("GA-72 xy = 1: iperbole", h.type == Type::Hyperbola && near(h.a, std::sqrt(2.0)) && near(h.b, std::sqrt(2.0)));
        T("GA-72 xy = 1: asse focale a 45°", near(h.phi, Pi / 4) || near(h.phi, -3 * Pi / 4));
        Pt f[2];
        T("GA-72 xy = 1: fuochi (±√2, ±√2)", cm::foci(h, f) == 2 && near(std::abs(f[0].x), std::sqrt(2.0)) && near(f[0].x, f[0].y) && near(f[1].x, -f[0].x));
        Line as[2];
        T("GA-72 xy = 1: asintoti gli assi cartesiani", cm::asymptotes(h, as) == 2 &&
          ((sameLine(as[0], 1, 0, 0) && sameLine(as[1], 0, 1, 0)) || (sameLine(as[0], 0, 1, 0) && sameLine(as[1], 1, 0, 0))));
        T("GA-72 xy = 1: e = √2", near(cm::eccentricity(h), std::sqrt(2.0)));
        T("GA-72 xy = 1: forma generale equivalente", sameQuadric(cm::general(h), q));
    }
    // ellisse ruotata 5x² − 6xy + 5y² − 8 = 0: semiassi 2 (lungo y = x) e 1
    {
        const Quadric q{5, -6, 5, 0, 0, -8};
        const Canonical e = canon(q);
        T("GA-72 5x² − 6xy + 5y² = 8: ellisse a = 2, b = 1", e.type == Type::Ellipse && near(e.a, 2) && near(e.b, 1));
        T("GA-72 5x² − 6xy + 5y² = 8: asse lungo y = x", near(std::abs(std::cos(e.phi)), std::sqrt(0.5)) && near(std::cos(e.phi) * std::sin(e.phi), 0.5));
        T("GA-72 ellisse ruotata: forma generale equivalente", sameQuadric(cm::general(e), q));
    }
    // parabola ruotata x² + 2xy + y² − 4√2 x + 4√2 y = 0 ... (asse y = −x): verifica di andata e ritorno
    {
        const double r2 = std::sqrt(2.0);
        const Quadric q{1, 2, 1, -4 * r2, 4 * r2, 0};
        const Canonical p = canon(q);
        T("GA-72 parabola ruotata: tipo (B² − 4AC = 0)", p.type == Type::Parabola && cm::discriminant(q) == 0);
        T("GA-72 parabola ruotata: vertice nell'origine", near(p.x, 0, 1e-12) && near(p.y, 0, 1e-12));
        T("GA-72 parabola ruotata: forma generale equivalente", sameQuadric(cm::general(p), q));
        Pt f[1];
        cm::foci(p, f);
        Line d[1];
        cm::directrices(p, d);
        Pt s;
        T("GA-72 parabola ruotata: |PF| = d(P, direttrice)", cm::point(p, 0.7, s) && near(std::hypot(s.x - f[0].x, s.y - f[0].y), std::abs(lineValue(d[0], s)), 1e-12));
    }
    // degeneri e immaginarie: indefinito
    {
        Canonical c;
        c.x = 123;
        T("GA-72 x² − y² = 0 (due rette): indefinito", !cm::canonical({1, 0, -1, 0, 0, 0}, c) && c.x == 123);
        T("GA-72 x² + y² = 0 (un punto): indefinito", !cm::canonical({1, 0, 1, 0, 0, 0}, c));
        T("GA-72 x² + y² + 1 = 0 (immaginaria): indefinito", !cm::canonical({1, 0, 1, 0, 0, 1}, c));
        T("GA-72 x² = 1 (rette parallele): indefinito", !cm::canonical({1, 0, 0, 0, 0, -1}, c));
        T("GA-72 (x + y)² = 0: indefinito", !cm::canonical({1, 2, 1, 0, 0, 0}, c));
        T("GA-72 equazione di primo grado: indefinito", !cm::canonical({0, 0, 0, 1, 1, 0}, c));
        T("GA-72 tutti zero: indefinito", !cm::canonical({0, 0, 0, 0, 0, 0}, c));
        T("GA-72 coefficiente infinito: indefinito", !cm::canonical({HUGE_VAL, 0, 1, 0, 0, -1}, c));
        T("GA-72 coefficiente NaN: indefinito", !cm::canonical({std::nan(""), 0, 1, 0, 0, -1}, c) && c.x == 123);
    }
    // forma da mostrare: divisa per il primo coefficiente non nullo
    {
        const Quadric n = cm::normalizedQuadric({0, 0, 2, 4, 0, -8});
        T("GA-74 forma normalizzata: y² + 2x − 4", n.A == 0 && n.C == 1 && n.D == 2 && n.F == -4);
    }
}

// ---------------------------------------------------------------- GA-72: costruzioni da scuola
void constructions() {
    // parabola da fuoco F(0, 1) e direttrice y = −1: y = x²/4
    {
        Canonical p;
        T("GA-72 parabola da fuoco e direttrice", cm::parabolaFocusDirectrix({0, 1}, {0, 1, 1}, p));
        T("GA-72 fuoco (0,1) direttrice y=−1: x² − 4y = 0", sameQuadric(cm::general(p), {1, 0, 0, 0, -4, 0}));
        T("GA-72 fuoco e direttrice: vertice O, p = 2", near(p.x, 0) && near(p.y, 0) && near(p.p, 2));
        Canonical q;
        q.p = 7;
        T("GA-72 fuoco sulla direttrice: indefinito", !cm::parabolaFocusDirectrix({3, -1}, {0, 1, 1}, q) && q.p == 7);
        T("GA-72 direttrice non valida: indefinito", !cm::parabolaFocusDirectrix({0, 1}, {0, 0, 1}, q));
    }
    // parabola da direttrice obliqua x + y = 0 e fuoco (1, 1): |PF| = d(P, d) su ogni punto
    {
        Canonical p;
        T("GA-72 direttrice obliqua", cm::parabolaFocusDirectrix({1, 1}, {1, 1, 0}, p));
        const Line d{1, 1, 0};
        bool ok = true;
        for (double t = -3; t <= 3; t += 0.25) {
            Pt s;
            ok = ok && cm::point(p, t, s) && near(std::hypot(s.x - 1, s.y - 1), std::abs(lineValue(d, s)), 1e-12);
        }
        T("GA-72 direttrice obliqua: |PF| = d(P, d)", ok);
    }
    // parabola da vertice e fuoco: V(1, 2), F(1, 3): (x − 1)² = 4 (y − 2)
    {
        Canonical p;
        T("GA-72 parabola da vertice e fuoco", cm::parabolaVertexFocus({1, 2}, {1, 3}, p));
        T("GA-72 V(1,2) F(1,3): x² − 2x − 4y + 9 = 0", sameQuadric(cm::general(p), {1, 0, 0, -2, -4, 9}));
        Canonical q;
        T("GA-72 vertice = fuoco: indefinito", !cm::parabolaVertexFocus({1, 2}, {1, 2}, q));
    }
    // ellisse da due fuochi (±4, 0) e un punto (5, 0): x²/25 + y²/9 = 1
    {
        Canonical e;
        T("GA-72 ellisse da due fuochi e un punto", cm::ellipseFoci({-4, 0}, {4, 0}, {5, 0}, e));
        T("GA-72 ellisse: 9x² + 25y² − 225 = 0", sameQuadric(cm::general(e), {9, 0, 25, 0, 0, -225}));
        Canonical c;
        T("GA-72 fuochi coincidenti: circonferenza", cm::ellipseFoci({1, 1}, {1, 1}, {4, 5}, c) && cm::isCircle(c) && near(c.a, 5));
        Canonical z;
        z.a = 9;
        T("GA-72 punto sul segmento dei fuochi: indefinito", !cm::ellipseFoci({-4, 0}, {4, 0}, {1, 0}, z) && z.a == 9);
        T("GA-72 punto coincidente con i fuochi: indefinito", !cm::ellipseFoci({1, 1}, {1, 1}, {1, 1}, z));
        // somma delle distanze costante
        bool ok = true;
        Canonical r;
        cm::ellipseFoci({-1, 2}, {3, -1}, {4, 4}, r);
        const double sum = std::hypot(4 + 1, 4 - 2) + std::hypot(4 - 3, 4 + 1);
        for (double t = 0; t < 6.28; t += 0.3) {
            Pt s;
            ok = ok && cm::point(r, t, s) && near(std::hypot(s.x + 1, s.y - 2) + std::hypot(s.x - 3, s.y + 1), sum, 1e-12);
        }
        T("GA-72 ellisse obliqua: |PF1| + |PF2| = 2a", ok && near(2 * r.a, sum));
    }
    // iperbole da due fuochi (±5, 0) e un punto (4, 0): x²/16 − y²/9 = 1
    {
        Canonical h;
        T("GA-72 iperbole da due fuochi e un punto", cm::hyperbolaFoci({-5, 0}, {5, 0}, {4, 0}, h));
        T("GA-72 iperbole: 9x² − 16y² − 144 = 0", sameQuadric(cm::general(h), {9, 0, -16, 0, 0, -144}));
        Canonical z;
        T("GA-72 punto sull'asse del segmento: indefinito", !cm::hyperbolaFoci({-5, 0}, {5, 0}, {0, 3}, z));
        T("GA-72 punto sull'asse focale fuori dai fuochi: indefinito", !cm::hyperbolaFoci({-5, 0}, {5, 0}, {7, 0}, z));
        T("GA-72 fuochi coincidenti: indefinito", !cm::hyperbolaFoci({1, 0}, {1, 0}, {7, 0}, z));
        bool ok = true;
        Canonical r;
        cm::hyperbolaFoci({-1, 2}, {3, -1}, {4, 4}, r);
        const double diff = std::abs(std::hypot(5.0, 2.0) - std::hypot(1.0, 5.0));
        for (double t = 0.1; t < 6.28; t += 0.3) {
            Pt s;
            if (!cm::point(r, t, s)) continue;
            ok = ok && near(std::abs(std::hypot(s.x + 1, s.y - 2) - std::hypot(s.x - 3, s.y + 1)), diff, 1e-10);
        }
        T("GA-72 iperbole obliqua: ||PF1| − |PF2|| = 2a", ok && near(2 * r.a, diff));
    }
    // conica per cinque punti
    {
        const Pt e5[5] = {{5, 0}, {-5, 0}, {0, 3}, {0, -3}, {4, 1.8}};
        Quadric q;
        T("GA-72 conica per 5 punti dell'ellisse", cm::through5(e5, q) && sameQuadric(q, {9, 0, 25, 0, 0, -225}));
        const Pt h5[5] = {{1, 1}, {2, 0.5}, {-1, -1}, {0.5, 2}, {-4, -0.25}};
        T("GA-72 conica per 5 punti di xy = 1", cm::through5(h5, q) && sameQuadric(q, {0, 1, 0, 0, 0, -1}));
        const Pt p5[5] = {{0, 0}, {2, 1}, {-2, 1}, {4, 4}, {-6, 9}};
        T("GA-72 conica per 5 punti di y = x²/4", cm::through5(p5, q) && sameQuadric(q, {1, 0, 0, 0, -4, 0}));
        Quadric z{7, 7, 7, 7, 7, 7};
        const Pt four[5] = {{0, 0}, {1, 1}, {2, 2}, {3, 3}, {0, 5}};
        T("GA-72 quattro punti allineati: non unica, indefinito", !cm::through5(four, z) && z.A == 7);
        const Pt same[5] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {1, 1}};
        T("GA-72 due punti coincidenti: indefinito", !cm::through5(same, z));
        const Pt nan5[5] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {std::nan(""), 2}};
        T("GA-72 punto non finito: indefinito", !cm::through5(nan5, z));
        // tre allineati: conica degenere (due rette), la quadrica esiste ma la canonica no
        const Pt deg5[5] = {{0, 0}, {1, 0}, {2, 0}, {0, 1}, {1, 2}};
        Canonical c;
        T("GA-72 tre punti allineati: conica degenere (canonica indefinita)", cm::through5(deg5, q) && !cm::canonical(q, c));
    }
}

// ---------------------------------------------------------------- GA-74/GA-77: parametrizzazione
void parametrization() {
    const Canonical e = canon({9, 0, 25, 0, 0, -225});
    Pt p;
    T("GA-77 ellisse: t = 0 -> (5, 0)", cm::point(e, 0, p) && near(p, {5, 0}));
    T("GA-77 ellisse: t = π/2 -> (0, 3)", cm::point(e, Pi / 2, p) && near(p, {0, 3}, 1e-12));
    double t0, t1;
    cm::range(e, t0, t1);
    T("GA-77 ellisse: intervallo [0, 2π], periodica", t0 == 0 && near(t1, 2 * Pi) && cm::periodic(e));
    const Canonical h = canon({9, 0, -16, 0, 0, -144});
    T("GA-77 iperbole: t = 0 -> vertice (4, 0)", cm::point(h, 0, p) && near(p, {4, 0}));
    T("GA-77 iperbole: t = π -> vertice (−4, 0)", cm::point(h, Pi, p) && near(p, {-4, 0}, 1e-12));
    Pt keep{9, 9};
    T("GA-77 iperbole: t = π/2 indefinito", !cm::point(h, Pi / 2, keep) && keep.x == 9);
    const Canonical par = canon({1, 0, 0, 0, -4, 0});
    // u = (0, 1) verso il fuoco, v = u ruotato di 90° = (−1, 0)
    T("GA-77 parabola: t = 1 -> (−2, 1)", cm::point(par, 1, p) && near(p, {-2, 1}));
    cm::range(par, t0, t1);
    T("GA-77 parabola: intervallo [−10, 10], non periodica", t0 == -10 && t1 == 10 && !cm::periodic(par));
    T("GA-77 parametro non finito: indefinito", !cm::point(e, HUGE_VAL, p));
    // project: il punto della curva piu' vicino
    double t = -1;
    T("GA-77 proiezione sull'ellisse di (10, 0): t = 0", cm::project(e, {10, 0}, t) && (near(t, 0, 1e-6) || near(t, 2 * Pi, 1e-6)));
    T("GA-77 proiezione sull'iperbole di (−9, 0.01): ramo sinistro", cm::project(h, {-9, 0.01}, t) && cm::point(h, t, p) && p.x < -3.9);
    T("GA-77 proiezione sulla parabola di (0, −5): vertice", cm::project(par, {0, -5}, t) && near(t, 0, 1e-6));
    T("GA-77 proiezione sulla parabola di (6, 9): (6, 9)", cm::project(par, {6, 9}, t) && cm::point(par, t, p) && near(p, {6, 9}, 1e-7));
    // ogni punto della parametrizzazione sta sulla curva
    bool ok = true;
    for (const Canonical* c : {&e, &h, &par})
        for (double s = -3; s <= 3; s += 0.37) {
            if (!cm::point(*c, s, p)) continue;
            ok = ok && std::abs(cm::evaluate(cm::general(*c), p)) <= 1e-9 * (1 + p.x * p.x + p.y * p.y);
        }
    T("GA-77 i punti della parametrizzazione soddisfano l'equazione", ok);
}

// ---------------------------------------------------------------- GA-68/GA-24/GA-76: posizioni e tangenti
void positionsAndTangents() {
    const Canonical e = canon({9, 0, 25, 0, 0, -225});
    T("GA-68 punto interno all'ellisse", cm::position(e, Pt{1, 1}) == cm::PointPos::Inside);
    T("GA-68 punto sull'ellisse", cm::position(e, Pt{4, 1.8}) == cm::PointPos::On);
    T("GA-68 punto esterno all'ellisse", cm::position(e, Pt{5, 3}) == cm::PointPos::Outside);
    const Canonical h = canon({9, 0, -16, 0, 0, -144});
    T("GA-68 iperbole: il fuoco e' interno", cm::position(h, Pt{5, 0}) == cm::PointPos::Inside);
    T("GA-68 iperbole: il centro e' esterno", cm::position(h, Pt{0, 0}) == cm::PointPos::Outside);
    const Canonical par = canon({1, 0, 0, 0, -4, 0});
    T("GA-68 parabola: il fuoco e' interno, (0, −1) esterno", cm::position(par, Pt{0, 1}) == cm::PointPos::Inside && cm::position(par, Pt{0, -1}) == cm::PointPos::Outside);

    // tangente in un punto: ellisse x²/25 + y²/9 = 1 in (4, 9/5): 4x/25 + (9/5) y/9 = 1 -> 4x + 5y − 25 = 0
    Line l;
    T("GA-76 tangente all'ellisse in (4, 9/5): 4x + 5y − 25 = 0", cm::tangentAt(e, {4, 1.8}, l) && sameLine(l, 4, 5, -25));
    // tangente alla parabola y = x²/4 in (2, 1): y = x − 1
    T("GA-76 tangente alla parabola in (2, 1): x − y − 1 = 0", cm::tangentAt(par, {2, 1}, l) && sameLine(l, 1, -1, -1));
    // tangente all'iperbole in (4, 0): x = 4
    T("GA-76 tangente all'iperbole nel vertice: x = 4", cm::tangentAt(h, {4, 0}, l) && sameLine(l, 1, 0, -4));
    // polare del centro dell'iperbole: indefinita
    Line keep{7, 7, 7};
    T("GA-76 polare del centro dell'iperbole: indefinita", !cm::polar(h, {0, 0}, keep) && keep.a == 7);

    // GA-24 tangenti da un punto esterno: parabola y = x²/4 da (0, −1): y = ±x − 1, punti (±2, 1)
    T("GA-24 parabola da (0, −1): due tangenti", cm::tangentCount(par, {0, -1}) == 2);
    Pt t0, t1;
    T("GA-24 parabola da (0, −1): punti di tangenza (±2, 1)", cm::tangentPoint(par, {0, -1}, 0, t0) && cm::tangentPoint(par, {0, -1}, 1, t1) &&
      near(t0.y, 1, 1e-12) && near(t1.y, 1, 1e-12) && near(std::abs(t0.x), 2, 1e-12) && near(t0.x, -t1.x, 1e-12));
    Line a, b;
    T("GA-24 parabola da (0, −1): y = ±x − 1", cm::tangentFrom(par, {0, -1}, 0, a) && cm::tangentFrom(par, {0, -1}, 1, b) &&
      ((sameLine(a, 1, -1, -1) && sameLine(b, 1, 1, 1)) || (sameLine(a, 1, 1, 1) && sameLine(b, 1, -1, -1))));
    // ramo 0 in verso antiorario rispetto a fuoco -> P: per P = (0, −1) e fuoco (0, 1), F->P punta in basso;
    // cross(P − F, T − F) maggiore per il ramo 0
    {
        const Pt F{0, 1}, P{0, -1};
        const double c0 = (P.x - F.x) * (t0.y - F.y) - (P.y - F.y) * (t0.x - F.x);
        const double c1 = (P.x - F.x) * (t1.y - F.y) - (P.y - F.y) * (t1.x - F.x);
        T("GA-24 ordine dei rami: il ramo 0 e' antiorario (come per la circonferenza)", c0 > c1);
    }
    // ellisse da (5, 3): tangenti x = 5 (T = (5, 0)) e y = 3 (T = (0, 3))
    T("GA-24 ellisse da (5, 3): due tangenti", cm::tangentCount(e, {5, 3}) == 2);
    T("GA-24 ellisse da (5, 3): punti (5, 0) e (0, 3)", cm::tangentPoint(e, {5, 3}, 0, t0) && cm::tangentPoint(e, {5, 3}, 1, t1) &&
      ((near(t0, {5, 0}, 1e-12) && near(t1, {0, 3}, 1e-12)) || (near(t0, {0, 3}, 1e-12) && near(t1, {5, 0}, 1e-12))));
    T("GA-24 ellisse: tangente da (5, 3) per (5, 0) e' x = 5", cm::tangentFrom(e, {5, 3}, near(t0, {5, 0}, 1e-9) ? 0 : 1, a) && sameLine(a, 1, 0, -5));
    // punto interno: nessuna tangente; sulla curva: una (la tangente nel punto)
    Pt keepP{8, 8};
    T("GA-24 punto interno: nessuna tangente (indefinito)", cm::tangentCount(e, {1, 1}) == 0 && !cm::tangentPoint(e, {1, 1}, 0, keepP) && keepP.x == 8);
    T("GA-24 punto sulla curva: una tangente, ramo 1 indefinito", cm::tangentCount(e, {4, 1.8}) == 1 && cm::tangentFrom(e, {4, 1.8}, 0, a) &&
      sameLine(a, 4, 5, -25) && !cm::tangentFrom(e, {4, 1.8}, 1, b));
    // iperbole: dal centro nessuna tangente; da un punto di un asintoto una sola
    T("GA-24 iperbole dal centro: nessuna tangente", cm::tangentCount(h, {0, 0}) == 0);
    T("GA-24 iperbole da un punto dell'asintoto: una tangente", cm::tangentCount(h, {4, 3}) == 1);
    T("GA-24 iperbole da (1, 0): due tangenti", cm::tangentCount(h, {1, 0}) == 2);
    // le tangenti da P toccano la conica in un solo punto (tangenti, non secanti)
    bool ok = true;
    for (const Canonical* c : {&e, &h, &par}) {
        const Pt ps[3] = {{6, 7}, {-3, -8}, {0.5, -9}};
        for (const Pt& p : ps)
            for (int br = 0; br < cm::tangentCount(*c, p); ++br) {
                Line tl;
                ok = ok && cm::tangentFrom(*c, p, br, tl) && cm::position(*c, tl) == cm::LinePos::Tangent && std::abs(lineValue(tl, p)) <= 1e-9 * 10;
            }
    }
    T("GA-24 le tangenti da un punto esterno sono tangenti e passano per il punto", ok);
}

// ---------------------------------------------------------------- GA-76/GA-68: intersezioni
void intersections() {
    const Canonical e = canon({9, 0, 25, 0, 0, -225});
    double t[2];
    // retta y = 0: (±5, 0)
    T("GA-76 ellisse ∩ y = 0: due punti", cm::intersectLine(e, {0, 0}, {1, 0}, t) == 2 && near(t[0], -5) && near(t[1], 5));
    // retta y = 3: tangente in (0, 3)
    T("GA-76 ellisse ∩ y = 3: tangente (un punto)", cm::intersectLine(e, {-7, 3}, {1, 0}, t) == 1 && near(t[0], 7, 1e-9));
    T("GA-76 ellisse ∩ y = 4: nessun punto", cm::intersectLine(e, {0, 4}, {1, 0}, t) == 0);
    T("GA-68 retta y = 3: tangente", cm::position(e, Line{0, 1, -3}) == cm::LinePos::Tangent);
    T("GA-68 retta y = 1: secante", cm::position(e, Line{0, 1, -1}) == cm::LinePos::Secant);
    T("GA-68 retta y = 4: esterna", cm::position(e, Line{0, 1, -4}) == cm::LinePos::External);
    const Canonical h = canon({9, 0, -16, 0, 0, -144});
    // parallela a un asintoto: un solo punto (secante)
    T("GA-76 iperbole ∩ parallela all'asintoto: un punto", cm::intersectLine(h, {0, 1}, {4, 3}, t) == 1);
    T("GA-68 l'asintoto non incontra l'iperbole", cm::position(h, Line{3, -4, 0}) == cm::LinePos::External);
    T("GA-68 iperbole: x = 4 tangente, x = 5 secante, x = 0 esterna", cm::position(h, Line{1, 0, -4}) == cm::LinePos::Tangent &&
      cm::position(h, Line{1, 0, -5}) == cm::LinePos::Secant && cm::position(h, Line{1, 0, 0}) == cm::LinePos::External);
    const Canonical par = canon({1, 0, 0, 0, -4, 0});
    // parallela all'asse: un punto; y = x − 1 tangente; y = 1 secante in (±2, 1)
    T("GA-76 parabola ∩ x = 2 (parallela all'asse): un punto", cm::intersectLine(par, {2, -5}, {0, 1}, t) == 1 && near(t[0], 6));
    T("GA-76 parabola ∩ y = 1: (±2, 1)", cm::intersectLine(par, {0, 1}, {1, 0}, t) == 2 && near(t[0], -2) && near(t[1], 2));
    T("GA-68 parabola: y = x − 1 tangente", cm::position(par, Line{1, -1, -1}) == cm::LinePos::Tangent);
    // conica ∩ circonferenza
    double ang[4];
    // ellisse x²/25 + y²/9 = 1 e circonferenza x² + y² = 16: 4 punti (±5√7/4, ±9/4) ... raggio 4
    {
        const int n = cm::intersectCircle(e, {0, 0}, 4, ang);
        bool ok = n == 4;
        for (int i = 0; ok && i < n; ++i) ok = std::abs(cm::evaluate({9, 0, 25, 0, 0, -225}, {4 * std::cos(ang[i]), 4 * std::sin(ang[i])})) <= 1e-9 * 225;
        for (int i = 0; ok && i + 1 < n; ++i) ok = ang[i] < ang[i + 1] && ang[i] >= 0 && ang[i + 1] < 2 * Pi;
        T("GA-76 ellisse ∩ circonferenza r = 4: quattro punti ordinati", ok);
    }
    T("GA-76 ellisse ∩ circonferenza r = 5: tangente nei vertici (±5, 0)", cm::intersectCircle(e, {0, 0}, 5, ang) == 2 && near(ang[0], 0, 1e-6) && near(ang[1], Pi, 1e-6));
    T("GA-76 ellisse ∩ circonferenza r = 3: tangente in (0, ±3)", cm::intersectCircle(e, {0, 0}, 3, ang) == 2 && near(ang[0], Pi / 2, 1e-6) && near(ang[1], 3 * Pi / 2, 1e-6));
    T("GA-76 ellisse ∩ circonferenza r = 2: nessun punto", cm::intersectCircle(e, {0, 0}, 2, ang) == 0);
    T("GA-76 ellisse ∩ circonferenza r = 6: nessun punto", cm::intersectCircle(e, {0, 0}, 6, ang) == 0);
    // circonferenza che passa per θ = π (u = tan(θ/2) infinito): centro (−1, 0), r = 4 -> (−5, 0)
    {
        const int n = cm::intersectCircle(e, {-1, 0}, 4, ang);
        bool hasPi = false;
        for (int i = 0; i < n; ++i) hasPi = hasPi || near(ang[i], Pi, 1e-9);
        T("GA-76 intersezione nell'angolo π (tangenza interna in (−5, 0))", hasPi);
    }
    // parabola y = x²/4 e circonferenza x² + (y − 3)² = 9: y (y − 2) = 0 -> O (tangenza) e (±2√2, 2)
    {
        const int n = cm::intersectCircle(par, {0, 3}, 3, ang);
        bool ok = n == 3;
        for (int i = 0; ok && i < n; ++i) {
            const Pt p{3 * std::cos(ang[i]), 3 + 3 * std::sin(ang[i])};
            ok = std::abs(p.x * p.x - 4 * p.y) <= 1e-8;
        }
        T("GA-76 parabola ∩ circonferenza: O (tangenza) e (±2√2, 2)", ok);
    }
    // cerchio osculatore nel vertice (centro (0, 2), r = p = 2): un solo punto, O
    T("GA-76 parabola ∩ cerchio osculatore: solo il vertice", cm::intersectCircle(par, {0, 2}, 2, ang) == 1 && near(ang[0], 3 * Pi / 2, 1e-4));
    // iperbole e circonferenza per i fuochi x² + y² = 25: 4 punti (±16/5·..., ±9/5)
    {
        const int n = cm::intersectCircle(h, {0, 0}, 5, ang);
        bool ok = n == 4;
        for (int i = 0; ok && i < n; ++i) ok = near(std::abs(5 * std::sin(ang[i])), 9.0 / 5, 1e-9);
        T("GA-76 iperbole ∩ circonferenza dei fuochi: y = ±9/5", ok);
    }
    T("GA-76 raggio non positivo: indefinito", cm::intersectCircle(e, {0, 0}, 0, ang) == 0 && cm::intersectCircle(e, {0, 0}, -1, ang) == 0);
}

// ---------------------------------------------------------------- GA-78: similitudini
void transforms() {
    const Canonical e = canon({9, 0, 25, 0, 0, -225});
    // traslazione di (2, −1)
    const double tr[6] = {1, 0, 0, 1, 2, -1};
    Canonical r;
    T("GA-78 traslazione dell'ellisse", cm::transform(e, tr, r) && near(r.x, 2) && near(r.y, -1) && near(r.a, 5) && near(r.b, 3));
    // rotazione di 90° attorno all'origine: asse focale verticale
    const double rot[6] = {0, -1, 1, 0, 0, 0};
    T("GA-78 rotazione di 90°: 25x² + 9y² = 225", cm::transform(e, rot, r) && sameQuadric(cm::general(r), {25, 0, 9, 0, 0, -225}));
    // simmetria rispetto a y = x applicata alla parabola y = x²/4 -> x = y²/4
    const Canonical par = canon({1, 0, 0, 0, -4, 0});
    const double sym[6] = {0, 1, 1, 0, 0, 0};
    T("GA-78 simmetria rispetto a y = x: y² − 4x = 0", cm::transform(par, sym, r) && sameQuadric(cm::general(r), {0, 0, 1, -4, 0, 0}));
    // omotetia di rapporto −2 di centro O sull'iperbole: a = 8, b = 6
    const Canonical h = canon({9, 0, -16, 0, 0, -144});
    const double hom[6] = {-2, 0, 0, -2, 0, 0};
    T("GA-78 omotetia k = −2: a = 8, b = 6", cm::transform(h, hom, r) && near(r.a, 8) && near(r.b, 6) && sameQuadric(cm::general(r), {9, 0, -16, 0, 0, -576}));
    // ogni punto immagine sta sull'immagine (rotazione generica + traslazione)
    {
        const double th = 0.7, k = 1.5;
        const double m[6] = {k * std::cos(th), -k * std::sin(th), k * std::sin(th), k * std::cos(th), 3, -2};
        bool ok = true;
        for (const Canonical* c : {&e, &h, &par}) {
            Canonical img;
            ok = ok && cm::transform(*c, m, img);
            for (double s = -2; ok && s <= 2; s += 0.41) {
                Pt p;
                if (!cm::point(*c, s, p)) continue;
                const Pt q{m[0] * p.x + m[1] * p.y + m[4], m[2] * p.x + m[3] * p.y + m[5]};
                ok = onConic(img, q, 1e-10);
            }
        }
        T("GA-78 rotazione e omotetia: le immagini dei punti stanno sull'immagine", ok);
    }
    // una mappa che non e' una similitudine: indefinita
    const double aff[6] = {2, 0, 0, 1, 0, 0};
    Canonical keep = e;
    keep.x = 77;
    T("GA-78 affinita' non simile: indefinita", !cm::transform(e, aff, keep) && keep.x == 77);
    const double sing[6] = {0, 0, 0, 0, 1, 1};
    T("GA-78 mappa singolare: indefinita", !cm::transform(e, sing, keep));
}

// ---------------------------------------------------------------- GA-80: riconoscimento dei luoghi
void recognition() {
    Pt s[400];
    // retta: luogo del punto medio di un segmento con un estremo fisso e l'altro su una retta
    for (int i = 0; i < 400; ++i) { const double x = -5 + i * 0.025; s[i] = {(1 + x) / 2, (2 + 2 * x - 3) / 2}; }
    cm::Fit f = cm::recognize(s, 400);
    T("GA-80 luogo retta riconosciuto", f.kind == cm::FitKind::Line && std::abs(lineValue(f.line, {0.5, -0.5})) <= 1e-9 && std::abs(lineValue(f.line, {1.5, 1.5})) <= 1e-9);
    // circonferenza: punto medio di OP con P sulla circonferenza (3, 4) r = 2 -> centro (1.5, 2), r = 1
    for (int i = 0; i < 400; ++i) { const double t = 2 * Pi * i / 400; s[i] = {(3 + 2 * std::cos(t)) / 2, (4 + 2 * std::sin(t)) / 2}; }
    f = cm::recognize(s, 400);
    T("GA-80 luogo circonferenza: centro (1.5, 2), r = 1", f.kind == cm::FitKind::Circle && near(f.c, {1.5, 2}, 1e-9) && near(f.r, 1, 1e-9));
    // ellisse ruotata campionata su un arco (non tutta la curva)
    {
        const Canonical e = canon({5, -6, 5, 2, -1, -8});
        int n = 0;
        for (int i = 0; i < 300; ++i) { Pt p; if (cm::point(e, 0.2 + 2.5 * i / 300, p)) s[n++] = p; }
        f = cm::recognize(s, n);
        T("GA-80 luogo ellisse (un arco): conica riconosciuta", f.kind == cm::FitKind::Conic && f.canon.type == Type::Ellipse && sameCanonical(f.canon, e, 1e-7));
    }
    // parabola: luogo dei centri delle circonferenze tangenti a una retta e passanti per un punto
    {
        const Canonical p = canon({1, 0, 0, -2, -4, 5});
        int n = 0;
        for (int i = 0; i < 300; ++i) { Pt q; if (cm::point(p, -3 + 6.0 * i / 300, q)) s[n++] = q; }
        f = cm::recognize(s, n);
        T("GA-80 luogo parabola riconosciuto", f.kind == cm::FitKind::Conic && f.canon.type == Type::Parabola && sameCanonical(f.canon, p, 1e-6));
    }
    // iperbole (un ramo)
    {
        const Canonical h = canon({0, 1, 0, 0, 0, -2});
        int n = 0;
        for (int i = 0; i < 300; ++i) { const double x = 0.3 + 6.0 * i / 300; s[n++] = {x, 2 / x}; }
        f = cm::recognize(s, n);
        T("GA-80 luogo iperbole (un ramo) riconosciuto", f.kind == cm::FitKind::Conic && f.canon.type == Type::Hyperbola && sameCanonical(f.canon, h, 1e-6));
    }
    // curva non conica: cubica y = x³ -> non riconosciuta
    for (int i = 0; i < 400; ++i) { const double x = -2 + i * 0.01; s[i] = {x, x * x * x}; }
    f = cm::recognize(s, 400);
    T("GA-80 cubica: equazione non riconosciuta", f.kind == cm::FitKind::None && f.residual > cm::EpsFit);
    // cardioide: non riconosciuta
    for (int i = 0; i < 400; ++i) { const double t = 2 * Pi * i / 400, r = 1 + std::cos(t); s[i] = {r * std::cos(t), r * std::sin(t)}; }
    T("GA-80 cardioide: non riconosciuta", cm::recognize(s, 400).kind == cm::FitKind::None);
    // un punto fermo
    for (int i = 0; i < 50; ++i) s[i] = {2, -3};
    f = cm::recognize(s, 50);
    T("GA-80 luogo ridotto a un punto", f.kind == cm::FitKind::Point && near(f.c, {2, -3}));
    // campioni non finiti ignorati; nessun campione finito: nessuna equazione
    for (int i = 0; i < 400; ++i) { const double t = 2 * Pi * i / 400; s[i] = i % 7 == 0 ? Pt{std::nan(""), 0} : Pt{3 * std::cos(t), 3 * std::sin(t)}; }
    f = cm::recognize(s, 400);
    T("GA-80 campioni non finiti ignorati", f.kind == cm::FitKind::Circle && near(f.r, 3, 1e-9));
    for (int i = 0; i < 10; ++i) s[i] = {HUGE_VAL, 0};
    T("GA-80 nessun campione finito: nessuna equazione", cm::recognize(s, 10).kind == cm::FitKind::None && cm::recognize(s, 0).kind == cm::FitKind::None);
    // rumore oltre la tolleranza dichiarata: non riconosciuto; sotto la tolleranza: riconosciuto
    {
        Rng rng;
        for (int i = 0; i < 400; ++i) { const double t = 2 * Pi * i / 400; s[i] = {2 * std::cos(t) + rng.in(-1e-3, 1e-3), 2 * std::sin(t) + rng.in(-1e-3, 1e-3)}; }
        T("GA-80 rumore 1e-3: non riconosciuto (tolleranza 1e-6)", cm::recognize(s, 400).kind == cm::FitKind::None);
        T("GA-80 rumore 1e-3 con tolleranza 1e-2: circonferenza", cm::recognize(s, 400, 1e-2).kind == cm::FitKind::Circle);
        for (int i = 0; i < 400; ++i) { const double t = 2 * Pi * i / 400; s[i] = {2 * std::cos(t) + rng.in(-1e-9, 1e-9), 2 * std::sin(t) + rng.in(-1e-9, 1e-9)}; }
        T("GA-80 rumore 1e-9: circonferenza", cm::recognize(s, 400).kind == cm::FitKind::Circle);
    }
    // piu' campioni del massimo: sottocampionati (nessuna allocazione)
    {
        static Pt big[2000];
        for (int i = 0; i < 2000; ++i) { const double t = 2 * Pi * i / 2000; big[i] = {1 + 4 * std::cos(t), -2 + std::sin(t)}; }
        f = cm::recognize(big, 2000);
        T("GA-80 2000 campioni (sottocampionati a 256): ellisse", f.kind == cm::FitKind::Conic && near(f.canon.a, 4, 1e-8) && near(f.canon.b, 1, 1e-8));
    }
    // grande scala e lontano dall'origine
    for (int i = 0; i < 300; ++i) { const double t = 2 * Pi * i / 300; s[i] = {1e4 + 50 * std::cos(t), -2e4 + 50 * std::sin(t)}; }
    f = cm::recognize(s, 300);
    T("GA-80 circonferenza lontana dall'origine", f.kind == cm::FitKind::Circle && near(f.c, {1e4, -2e4}, 1e-9) && near(f.r, 50, 1e-9));
}

// ---------------------------------------------------------------- polinomi
void polynomials() {
    double r[4];
    const double p1[5] = {24, -50, 35, -10, 1};       // (x−1)(x−2)(x−3)(x−4)
    T("GA-76 radici di (x−1)(x−2)(x−3)(x−4)", cm::realRoots(p1, 4, r) == 4 && near(r[0], 1, 1e-12) && near(r[1], 2, 1e-12) && near(r[2], 3, 1e-12) && near(r[3], 4, 1e-12));
    const double p2[5] = {1, 0, 1, 0, 1};             // nessuna radice reale
    T("GA-76 x⁴ + x² + 1: nessuna radice", cm::realRoots(p2, 4, r) == 0);
    const double p3[5] = {-2, 0, 1, 0, 0};            // grado effettivo 2
    T("GA-76 grado effettivo 2: ±√2", cm::realRoots(p3, 4, r) == 2 && near(r[0], -std::sqrt(2.0)) && near(r[1], std::sqrt(2.0)));
    const double p4[5] = {1, -2, 1, 0, 0};            // (x−1)²: radice doppia sul punto critico
    double c[3];
    T("GA-76 radice doppia: punto critico in 1", cm::criticalPoints(p4, 2, c) == 1 && near(c[0], 1));
    const double p5[4] = {-6, 11, -6, 1};             // (x−1)(x−2)(x−3)
    T("GA-76 cubica: tre radici", cm::realRoots(p5, 3, r) == 3 && near(r[0], 1, 1e-12) && near(r[2], 3, 1e-12));
    const double p6[2] = {3, 0};
    T("GA-76 costante: nessuna radice", cm::realRoots(p6, 1, r) == 0);
}

// ---------------------------------------------------------------- proprieta' con seme fisso
void properties() {
    Rng rng;
    int fails = 0, fiveFails = 0, tangentFails = 0, interFails = 0;
    for (int it = 0; it < 300; ++it) {
        Canonical c;
        c.type = static_cast<Type>(it % 3);
        c.x = rng.in(-10, 10); c.y = rng.in(-10, 10); c.phi = rng.in(-Pi, Pi);
        c.a = rng.in(0.5, 6); c.b = rng.in(0.3, 6); c.p = rng.in(0.2, 5);
        if (c.type == Type::Ellipse && c.b > c.a) std::swap(c.a, c.b);
        // P1: general -> canonical restituisce la stessa conica
        Canonical back;
        if (!cm::canonical(cm::general(c), back) || !sameCanonical(back, c, 1e-8) || back.type != c.type) ++fails;
        // P2: cinque punti della conica -> la stessa conica
        Pt p5[5];
        int n = 0;
        for (int k = 0; k < 5; ++k) {
            const double t = c.type == Type::Parabola ? -2 + k : 0.3 + 1.2 * k;
            if (cm::point(c, t, p5[n])) ++n;
        }
        Quadric q;
        if (n == 5 && (!cm::through5(p5, q) || !sameQuadric(q, cm::general(c), 1e-6))) ++fiveFails;
        // P3: le tangenti da un punto esterno sono tangenti
        const Pt P{c.x + rng.in(-20, 20), c.y + rng.in(-20, 20)};
        for (int br = 0; br < cm::tangentCount(c, P); ++br) {
            Line l;
            if (!cm::tangentFrom(c, P, br, l) || cm::position(c, l) != cm::LinePos::Tangent) ++tangentFails;
        }
        // P4: i punti di intersezione con una retta stanno sulla conica e sulla retta
        const Pt p0{c.x + rng.in(-3, 3), c.y + rng.in(-3, 3)}, d{rng.in(-1, 1), rng.in(-1, 1)};
        double t[2];
        const int m = cm::intersectLine(c, p0, d, t);
        for (int k = 0; k < m; ++k)
            if (!onConic(c, {p0.x + t[k] * d.x, p0.y + t[k] * d.y}, 1e-8)) ++interFails;
        // P5: intersezioni con una circonferenza sulla conica
        const Pt cc{c.x + rng.in(-4, 4), c.y + rng.in(-4, 4)};
        const double r = rng.in(0.5, 8);
        double ang[4];
        const int mc = cm::intersectCircle(c, cc, r, ang);
        for (int k = 0; k < mc; ++k)
            if (!onConic(c, {cc.x + r * std::cos(ang[k]), cc.y + r * std::sin(ang[k])}, 1e-6)) ++interFails;
    }
    T("GA-72 P1 forma generale -> canonica -> stessa conica (300 casi)", fails == 0);
    T("GA-72 P2 conica per 5 suoi punti = la conica (300 casi)", fiveFails == 0);
    T("GA-24 P3 tangenti da un punto: tangenti (300 casi)", tangentFails == 0);
    T("GA-76 P4/P5 intersezioni sulla conica (300 casi)", interFails == 0);
}

} // namespace

int main() {
    schoolEquations();
    rotatedAndDegenerate();
    constructions();
    parametrization();
    positionsAndTangents();
    intersections();
    transforms();
    recognition();
    polynomials();
    properties();
    return ::testutil::finish("conic_math_test");
}
