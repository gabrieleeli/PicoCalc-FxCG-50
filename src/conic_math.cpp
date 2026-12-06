// v1.25.0 — Matematica delle coniche comune a Conic Graphs e Geometry (vedi
// include/conic_math.hpp e docs/reports/ANALISI_FONTI_v1.25.0.md §8).
// Nessuna allocazione: tutti i calcoli usano vettori di dimensione fissa.
#include "conic_math.hpp"

#include <algorithm>
#include <cmath>

namespace fx::conicmath {
namespace {

constexpr double Pi = 3.14159265358979323846, TwoPi = 2 * Pi;

Pt operator+(Pt a, Pt b) noexcept { return {a.x + b.x, a.y + b.y}; }
Pt operator-(Pt a, Pt b) noexcept { return {a.x - b.x, a.y - b.y}; }
Pt operator*(double k, Pt a) noexcept { return {k * a.x, k * a.y}; }
double dot(Pt a, Pt b) noexcept { return a.x * b.x + a.y * b.y; }
double cross(Pt a, Pt b) noexcept { return a.x * b.y - a.y * b.x; }
double norm(Pt a) noexcept { return std::hypot(a.x, a.y); }
Pt rot90(Pt a) noexcept { return {-a.y, a.x}; }
// Direzione unitaria; gli assi paralleli a quelli cartesiani danno 0 e ±1 esatti
// (le coniche "da scuola" hanno cosi' fuochi e vertici senza residui 1e-17).
Pt dirOf(double phi) noexcept {
    double c = std::cos(phi), s = std::sin(phi);
    if (std::abs(c) < 1e-15) { c = 0; s = s > 0 ? 1 : -1; }
    else if (std::abs(s) < 1e-15) { s = 0; c = c > 0 ? 1 : -1; }
    return {c, s};
}
bool finite(Pt p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y); }
bool finite(double v) noexcept { return std::isfinite(v) && std::abs(v) < 1e150; }
double wrap2Pi(double a) noexcept { a = std::fmod(a, TwoPi); if (a < 0) a += TwoPi; if (a >= TwoPi) a -= TwoPi; return a; }
double wrapPi(double a) noexcept { a = std::fmod(a, TwoPi); if (a <= -Pi) a += TwoPi; else if (a > Pi) a -= TwoPi; return a; }
// Asse (definito a meno di π) in (−π/2, π/2].
double wrapAxis(double a) noexcept { a = std::fmod(a, Pi); if (a <= -Pi / 2) a += Pi; else if (a > Pi / 2) a -= Pi; return a; }

// Riferimento locale normalizzato della conica: origine nel centro (vertice),
// assi u, v e unita' s = a (ellisse, iperbole) o p (parabola). In questo
// riferimento la conica e' A x² + C y² + D x + F = 0 con coefficienti O(1):
// ellisse x² + y²/k² − 1, iperbole x² − y²/k² − 1 (k = b/a), parabola y² − 2x.
struct Frame {
    Pt o, u, v;
    double s{1};
    double A{0}, C{0}, D{0}, F{0};
};
Frame frameOf(const Canonical& c) noexcept {
    Frame f;
    f.o = {c.x, c.y};
    f.u = dirOf(c.phi);
    f.v = rot90(f.u);
    if (c.type == Type::Parabola) {
        f.s = c.p;
        f.C = 1; f.D = -2;
    } else {
        f.s = c.a;
        const double k = c.b / c.a;
        f.A = 1;
        f.C = (c.type == Type::Ellipse ? 1 : -1) / (k * k);
        f.F = -1;
    }
    return f;
}
Pt toLocal(const Frame& f, Pt p) noexcept { const Pt d = p - f.o; return {dot(d, f.u) / f.s, dot(d, f.v) / f.s}; }
Pt toGlobal(const Frame& f, Pt q) noexcept { return f.o + (q.x * f.s) * f.u + (q.y * f.s) * f.v; }
Pt dirToLocal(const Frame& f, Pt d) noexcept { return {dot(d, f.u) / f.s, dot(d, f.v) / f.s}; }
double lval(const Frame& f, Pt q) noexcept { return f.A * q.x * q.x + f.C * q.y * q.y + f.D * q.x + f.F; }
Pt lgrad(const Frame& f, Pt q) noexcept { return {2 * f.A * q.x + f.D, 2 * f.C * q.y}; }
// distanza (in unita' locali) al primo ordine: |f| / |grad f|
double ldist(const Frame& f, Pt q) noexcept {
    const double g = norm(lgrad(f, q));
    const double v = std::abs(lval(f, q));
    if (v == 0) return 0;
    return g > 0 ? v / g : HUGE_VAL;
}
// retta locale a' x + b' y + c' = 0 -> globale
Line lineToGlobal(const Frame& f, double a, double b, double c) noexcept {
    Line l;
    l.a = a * f.u.x + b * f.v.x;
    l.b = a * f.u.y + b * f.v.y;
    l.c = -(l.a * f.o.x + l.b * f.o.y) + c * f.s;
    return l;
}
bool validLine(const Line& l) noexcept { return finite(l.a) && finite(l.b) && finite(l.c) && (l.a != 0 || l.b != 0); }
Line normalThrough(Pt p, Pt n) noexcept { return {n.x, n.y, -dot(n, p)}; }

// Intersezioni (locali) della retta q0 + tau dn (|dn| = 1): radici ordinate,
// tangent = radice doppia entro EpsTangent (una sola).
int localLine(const Frame& f, Pt q0, Pt dn, double tau[2], bool& tangent) noexcept {
    tangent = false;
    const double a2 = f.A * dn.x * dn.x + f.C * dn.y * dn.y;
    const double a1 = 2 * f.A * q0.x * dn.x + 2 * f.C * q0.y * dn.y + f.D * dn.x;
    const double a0 = lval(f, q0);
    const double big = std::max(std::abs(f.A), std::abs(f.C));
    if (std::abs(a2) <= 1e-12 * big) {                // parallela a un asintoto o all'asse della parabola
        if (std::abs(a1) <= 1e-14 * std::max({1.0, std::abs(a0), big})) return 0;
        tau[0] = -a0 / a1;
        return std::isfinite(tau[0]) ? 1 : 0;
    }
    const double ts = -a1 / (2 * a2);
    const Pt ps = q0 + ts * dn;
    if (ldist(f, ps) <= EpsTangent * std::max(1.0, norm(ps))) {
        tau[0] = ts;
        tangent = true;
        return std::isfinite(ts) ? 1 : 0;
    }
    const double disc = a1 * a1 - 4 * a2 * a0;
    if (!(disc > 0)) return 0;
    const double sq = std::sqrt(disc);
    const double q = -0.5 * (a1 + (a1 >= 0 ? sq : -sq));
    double r0 = q / a2, r1 = q != 0 ? a0 / q : ts;
    if (r0 > r1) std::swap(r0, r1);
    tau[0] = r0; tau[1] = r1;
    return std::isfinite(r0) && std::isfinite(r1) ? 2 : 0;
}

// ---- autovalori di una matrice simmetrica 6×6 (Jacobi ciclico) --------------------
constexpr int N6 = 6;
void jacobi(double a[N6][N6], double w[N6], double v[N6][N6]) noexcept {
    for (int i = 0; i < N6; ++i) for (int j = 0; j < N6; ++j) v[i][j] = i == j ? 1 : 0;
    for (int sweep = 0; sweep < 80; ++sweep) {
        double off = 0, diag = 0;
        for (int p = 0; p < N6; ++p) {
            diag += a[p][p] * a[p][p];
            for (int q = p + 1; q < N6; ++q) off += a[p][q] * a[p][q];
        }
        if (off <= 1e-34 * diag || off == 0) break;
        for (int p = 0; p < N6; ++p)
            for (int q = p + 1; q < N6; ++q) {
                if (a[p][q] == 0) continue;
                const double theta = (a[q][q] - a[p][p]) / (2 * a[p][q]);
                const double t = (theta >= 0 ? 1.0 : -1.0) / (std::abs(theta) + std::sqrt(theta * theta + 1));
                const double c = 1 / std::sqrt(t * t + 1), s = t * c;
                for (int k = 0; k < N6; ++k) {
                    const double akp = a[k][p], akq = a[k][q];
                    a[k][p] = c * akp - s * akq;
                    a[k][q] = s * akp + c * akq;
                }
                for (int k = 0; k < N6; ++k) {
                    const double apk = a[p][k], aqk = a[q][k];
                    a[p][k] = c * apk - s * aqk;
                    a[q][k] = s * apk + c * aqk;
                }
                for (int k = 0; k < N6; ++k) {
                    const double vkp = v[k][p], vkq = v[k][q];
                    v[k][p] = c * vkp - s * vkq;
                    v[k][q] = s * vkp + c * vkq;
                }
            }
    }
    for (int i = 0; i < N6; ++i) w[i] = a[i][i];
}
// Conica dei minimi quadrati algebrici sui punti normalizzati: autovettore del
// minimo autovalore di sum r rT, r = [x², xy, y², x, y, 1]. lambda[0] <= lambda[1] <= ... (ordinati)
void conicFit(const Pt* q, int n, Quadric& out, double lambda[N6]) noexcept {
    double m[N6][N6] = {};
    for (int i = 0; i < n; ++i) {
        const double r[N6] = {q[i].x * q[i].x, q[i].x * q[i].y, q[i].y * q[i].y, q[i].x, q[i].y, 1};
        for (int a = 0; a < N6; ++a) for (int b = 0; b < N6; ++b) m[a][b] += r[a] * r[b];
    }
    double w[N6], v[N6][N6];
    jacobi(m, w, v);
    int idx[N6] = {0, 1, 2, 3, 4, 5};
    std::sort(idx, idx + N6, [&](int x, int y) { return w[x] < w[y]; });
    for (int i = 0; i < N6; ++i) lambda[i] = w[idx[i]];
    const int k = idx[0];
    out = {v[0][k], v[1][k], v[2][k], v[3][k], v[4][k], v[5][k]};
}
// Da coordinate normalizzate x = (X − mx)/s alla quadrica in X, Y.
Quadric denormalize(const Quadric& q, Pt m, double s) noexcept {
    const double al = 1 / s, a2 = al * al;
    Quadric r;
    r.A = q.A * a2;
    r.B = q.B * a2;
    r.C = q.C * a2;
    r.D = -2 * q.A * a2 * m.x - q.B * a2 * m.y + q.D * al;
    r.E = -q.B * a2 * m.x - 2 * q.C * a2 * m.y + q.E * al;
    r.F = q.A * a2 * m.x * m.x + q.B * a2 * m.x * m.y + q.C * a2 * m.y * m.y - q.D * al * m.x - q.E * al * m.y + q.F;
    return r;
}
double qval(const Quadric& q, Pt p) noexcept { return q.A * p.x * p.x + q.B * p.x * p.y + q.C * p.y * p.y + q.D * p.x + q.E * p.y + q.F; }
Pt qgrad(const Quadric& q, Pt p) noexcept { return {2 * q.A * p.x + q.B * p.y + q.D, q.B * p.x + 2 * q.C * p.y + q.E}; }

double peval(const double* c, int deg, double x) noexcept {
    double r = c[deg];
    for (int i = deg - 1; i >= 0; --i) r = r * x + c[i];
    return r;
}
int trim(const double* c, int deg) noexcept {
    double big = 0;
    for (int i = 0; i <= deg; ++i) big = std::max(big, std::abs(c[i]));
    if (big == 0) return -1;
    while (deg > 0 && std::abs(c[deg]) <= 1e-14 * big) --deg;
    return deg;
}

} // namespace

// ---- forma generale e canonica ------------------------------------------------

double discriminant(const Quadric& q) noexcept { return q.B * q.B - 4 * q.A * q.C; }

Type typeOf(const Quadric& q) noexcept {
    const double n = q.A * q.A + q.B * q.B + q.C * q.C;
    const double d = discriminant(q);
    if (std::abs(d) <= EpsDisc * n) return Type::Parabola;
    return d < 0 ? Type::Ellipse : Type::Hyperbola;
}

bool isCircle(const Canonical& c) noexcept { return c.type == Type::Ellipse && c.a - c.b <= 1e-9 * c.a; }

bool valid(const Canonical& c) noexcept {
    if (!finite(c.x) || !finite(c.y) || !finite(c.phi)) return false;
    switch (c.type) {
    case Type::Parabola: return finite(c.p) && c.p > 0;
    case Type::Ellipse: return finite(c.a) && finite(c.b) && c.b > 0 && c.a >= c.b;
    case Type::Hyperbola: return finite(c.a) && finite(c.b) && c.a > 0 && c.b > 0;
    }
    return false;
}

bool canonical(const Quadric& in, Canonical& out) noexcept {
    const double coef[6] = {in.A, in.B, in.C, in.D, in.E, in.F};
    double big = 0;
    for (double v : coef) { if (!finite(v)) return false; big = std::max(big, std::abs(v)); }
    if (big == 0) return false;
    Quadric q{in.A / big, in.B / big, in.C / big, in.D / big, in.E / big, in.F / big};
    const Type type = typeOf(q);
    const double theta = 0.5 * std::atan2(q.B, q.A - q.C);
    const Pt rot = dirOf(theta);
    const double cs = rot.x, sn = rot.y;
    const double A1 = q.A * cs * cs + q.B * cs * sn + q.C * sn * sn;
    const double C1 = q.A * sn * sn - q.B * cs * sn + q.C * cs * cs;
    const double D1 = q.D * cs + q.E * sn;
    const double E1 = -q.D * sn + q.E * cs;
    const double F1 = q.F;
    auto back = [&](double x, double y) { return Pt{x * cs - y * sn, x * sn + y * cs}; };
    Canonical c;
    c.type = type;
    if (type == Type::Parabola) {
        if (std::abs(A1) <= std::abs(C1)) {                  // C1 y'² + D1 x' + E1 y' + F = 0
            if (std::abs(D1) <= EpsDegenerate || C1 == 0) return false;
            const double y0 = -E1 / (2 * C1);
            const double x0 = (C1 * y0 * y0 - F1) / D1;
            const double kk = -C1 / D1;
            const Pt v = back(x0, y0);
            c.x = v.x; c.y = v.y;
            c.phi = wrapPi(kk > 0 ? theta : theta + Pi);
            c.p = std::abs(D1) / (2 * std::abs(C1));
        } else {                                              // A1 x'² + D1 x' + E1 y' + F = 0
            if (std::abs(E1) <= EpsDegenerate || A1 == 0) return false;
            const double x0 = -D1 / (2 * A1);
            const double y0 = (A1 * x0 * x0 - F1) / E1;
            const double kk = -A1 / E1;
            const Pt v = back(x0, y0);
            c.x = v.x; c.y = v.y;
            c.phi = wrapPi(kk > 0 ? theta + Pi / 2 : theta - Pi / 2);
            c.p = std::abs(E1) / (2 * std::abs(A1));
        }
    } else {
        if (A1 == 0 || C1 == 0) return false;
        const double x0 = -D1 / (2 * A1), y0 = -E1 / (2 * C1);
        const double G = F1 - A1 * x0 * x0 - C1 * y0 * y0;
        const double gs = std::max({1.0, std::abs(F1), std::abs(A1 * x0 * x0), std::abs(C1 * y0 * y0)});
        if (std::abs(G) <= EpsDegenerate * gs) return false;   // rette o un punto
        const Pt ctr = back(x0, y0);
        c.x = ctr.x; c.y = ctr.y;
        if (type == Type::Ellipse) {
            const double a2 = -G / A1, b2 = -G / C1;
            if (!(a2 > 0) || !(b2 > 0)) return false;         // immaginaria
            const double ax = std::sqrt(a2), by = std::sqrt(b2);
            if (ax >= by) { c.a = ax; c.b = by; c.phi = wrapAxis(theta); }
            else { c.a = by; c.b = ax; c.phi = wrapAxis(theta + Pi / 2); }
        } else {
            double a2 = -G / A1, b2 = G / C1, phi = theta;
            if (!(a2 > 0)) { a2 = -G / C1; b2 = G / A1; phi = theta + Pi / 2; }
            if (!(a2 > 0) || !(b2 > 0)) return false;
            c.a = std::sqrt(a2); c.b = std::sqrt(b2); c.phi = wrapAxis(phi);
        }
        if (c.type == Type::Ellipse && c.a - c.b <= 1e-12 * c.a) c.phi = 0;   // circonferenza
    }
    if (!valid(c)) return false;
    out = c;
    return true;
}

Quadric general(const Canonical& c) noexcept {
    const Pt u = dirOf(c.phi), v = rot90(u);
    const Pt o{c.x, c.y};
    double m00, m01, m11, k = -1;
    if (c.type == Type::Parabola) {
        m00 = v.x * v.x; m01 = v.x * v.y; m11 = v.y * v.y;
        k = 0;
    } else {
        const double ia = 1 / (c.a * c.a), ib = (c.type == Type::Ellipse ? 1 : -1) / (c.b * c.b);
        m00 = u.x * u.x * ia + v.x * v.x * ib;
        m01 = u.x * u.y * ia + v.x * v.y * ib;
        m11 = u.y * u.y * ia + v.y * v.y * ib;
    }
    Quadric q;
    q.A = m00;
    q.B = 2 * m01;
    q.C = m11;
    q.D = -2 * (m00 * o.x + m01 * o.y);
    q.E = -2 * (m01 * o.x + m11 * o.y);
    q.F = m00 * o.x * o.x + 2 * m01 * o.x * o.y + m11 * o.y * o.y + k;
    if (c.type == Type::Parabola) {
        q.D -= 2 * c.p * u.x;
        q.E -= 2 * c.p * u.y;
        q.F += 2 * c.p * dot(u, o);
    }
    double* f[6] = {&q.A, &q.B, &q.C, &q.D, &q.E, &q.F};
    double big = 0;
    for (double* x : f) big = std::max(big, std::abs(*x));
    for (double* x : f) if (std::abs(*x) <= 1e-14 * big) *x = 0;   // assi paralleli: B esattamente 0
    return q;
}

double evaluate(const Quadric& q, Pt p) noexcept { return qval(q, p); }

Quadric normalizedQuadric(const Quadric& q) noexcept {
    const double c[6] = {q.A, q.B, q.C, q.D, q.E, q.F};
    for (double k : c)
        if (k != 0) return {q.A / k, q.B / k, q.C / k, q.D / k, q.E / k, q.F / k};
    return q;
}

double scale(const Canonical& c) noexcept { return std::max({1.0, std::abs(c.x), std::abs(c.y), std::abs(c.a), std::abs(c.b), std::abs(c.p)}); }

// ---- costruzioni ---------------------------------------------------------------

bool lineThrough(Pt a, Pt b, Line& out) noexcept {
    const double s = std::max({1.0, std::abs(a.x), std::abs(a.y), std::abs(b.x), std::abs(b.y)});
    if (!finite(a) || !finite(b) || norm(b - a) <= EpsDegenerate * s) return false;
    out = {b.y - a.y, -(b.x - a.x), b.x * a.y - a.x * b.y};
    return true;
}
Pt lineDirection(const Line& l) noexcept {
    const double n = std::hypot(l.a, l.b);
    Pt d{l.b / n, -l.a / n};
    if (d.x < 0 || (d.x == 0 && d.y < 0)) d = -1.0 * d;
    return d;
}
Pt lineFoot(Pt p, const Line& l) noexcept {
    const double k = (l.a * p.x + l.b * p.y + l.c) / (l.a * l.a + l.b * l.b);
    return {p.x - k * l.a, p.y - k * l.b};
}

bool parabolaFocusDirectrix(Pt focus, const Line& d, Canonical& out) noexcept {
    if (!finite(focus) || !validLine(d)) return false;
    const Pt h = lineFoot(focus, d);
    const double dist = norm(focus - h);
    const double s = std::max({1.0, std::abs(focus.x), std::abs(focus.y), std::abs(h.x), std::abs(h.y)});
    if (!(dist > EpsDegenerate * s)) return false;           // fuoco sulla direttrice
    const Pt u = (1 / dist) * (focus - h);
    Canonical c;
    c.type = Type::Parabola;
    const Pt v = 0.5 * (focus + h);
    c.x = v.x; c.y = v.y;
    c.phi = std::atan2(u.y, u.x);
    c.p = dist;
    if (!valid(c)) return false;
    out = c;
    return true;
}

bool parabolaVertexFocus(Pt vertex, Pt focus, Canonical& out) noexcept {
    if (!finite(vertex) || !finite(focus)) return false;
    const double d = norm(focus - vertex);
    const double s = std::max({1.0, std::abs(focus.x), std::abs(focus.y), std::abs(vertex.x), std::abs(vertex.y)});
    if (!(d > EpsDegenerate * s)) return false;
    Canonical c;
    c.type = Type::Parabola;
    c.x = vertex.x; c.y = vertex.y;
    c.phi = std::atan2(focus.y - vertex.y, focus.x - vertex.x);
    c.p = 2 * d;
    if (!valid(c)) return false;
    out = c;
    return true;
}

bool ellipseFoci(Pt f1, Pt f2, Pt p, Canonical& out) noexcept {
    if (!finite(f1) || !finite(f2) || !finite(p)) return false;
    const double s = std::max({1.0, std::abs(f1.x), std::abs(f1.y), std::abs(f2.x), std::abs(f2.y), std::abs(p.x), std::abs(p.y)});
    const double a = (norm(p - f1) + norm(p - f2)) / 2, cc = norm(f2 - f1) / 2;
    const double b = std::sqrt(std::max(0.0, (a - cc) * (a + cc)));
    if (!(b > EpsDegenerate * s)) return false;                // P sul segmento dei fuochi
    Canonical c;
    c.type = Type::Ellipse;
    const Pt m = 0.5 * (f1 + f2);
    c.x = m.x; c.y = m.y;
    c.phi = cc > EpsDegenerate * s ? std::atan2(f2.y - f1.y, f2.x - f1.x) : 0;
    c.a = a; c.b = std::min(a, b);
    if (!valid(c)) return false;
    out = c;
    return true;
}

bool hyperbolaFoci(Pt f1, Pt f2, Pt p, Canonical& out) noexcept {
    if (!finite(f1) || !finite(f2) || !finite(p)) return false;
    const double s = std::max({1.0, std::abs(f1.x), std::abs(f1.y), std::abs(f2.x), std::abs(f2.y), std::abs(p.x), std::abs(p.y)});
    const double a = std::abs(norm(p - f1) - norm(p - f2)) / 2, cc = norm(f2 - f1) / 2;
    if (!(cc > EpsDegenerate * s) || !(a > EpsDegenerate * s)) return false;   // fuochi coincidenti, P sull'asse del segmento
    const double b = std::sqrt(std::max(0.0, (cc - a) * (cc + a)));
    if (!(b > EpsDegenerate * s)) return false;                // P sull'asse focale fuori dai fuochi
    Canonical c;
    c.type = Type::Hyperbola;
    const Pt m = 0.5 * (f1 + f2);
    c.x = m.x; c.y = m.y;
    c.phi = std::atan2(f2.y - f1.y, f2.x - f1.x);
    c.a = a; c.b = b;
    if (!valid(c)) return false;
    out = c;
    return true;
}

bool through5(const Pt p[5], Quadric& out) noexcept {
    Pt m{0, 0};
    double s = 1;
    for (int i = 0; i < 5; ++i) {
        if (!finite(p[i])) return false;
        m = m + 0.2 * p[i];
        s = std::max({s, std::abs(p[i].x), std::abs(p[i].y)});
    }
    for (int i = 0; i < 5; ++i)
        for (int j = i + 1; j < 5; ++j)
            if (norm(p[i] - p[j]) <= EpsDegenerate * s) return false;   // punti coincidenti
    double rms = 0;
    for (int i = 0; i < 5; ++i) rms += dot(p[i] - m, p[i] - m);
    rms = std::sqrt(rms / 5);
    if (!(rms > 0)) return false;
    Pt q[5];
    for (int i = 0; i < 5; ++i) q[i] = (1 / rms) * (p[i] - m);
    Quadric n;
    double lambda[N6];
    conicFit(q, 5, n, lambda);
    if (!(lambda[1] > EpsUnique * lambda[N6 - 1])) return false;   // non unica (quattro punti allineati)
    out = denormalize(n, m, rms);
    return true;
}

// ---- elementi -------------------------------------------------------------------

double focalDistance(const Canonical& c) noexcept {
    switch (c.type) {
    case Type::Ellipse: return std::sqrt(std::max(0.0, (c.a - c.b) * (c.a + c.b)));
    case Type::Hyperbola: return std::hypot(c.a, c.b);
    case Type::Parabola: return c.p / 2;
    }
    return 0;
}
Pt center(const Canonical& c) noexcept { return {c.x, c.y}; }

int foci(const Canonical& c, Pt out[2]) noexcept {
    const Pt o{c.x, c.y}, u = dirOf(c.phi);
    const double f = focalDistance(c);
    if (c.type == Type::Parabola) { out[0] = o + f * u; return 1; }
    if (c.type == Type::Ellipse && f <= 1e-12 * c.a) { out[0] = o; return 1; }
    out[0] = o - f * u;
    out[1] = o + f * u;
    return 2;
}

int vertices(const Canonical& c, Pt out[4]) noexcept {
    const Pt o{c.x, c.y}, u = dirOf(c.phi), v = rot90(u);
    if (c.type == Type::Parabola) { out[0] = o; return 1; }
    out[0] = o - c.a * u;
    out[1] = o + c.a * u;
    if (c.type == Type::Hyperbola) return 2;
    out[2] = o - c.b * v;
    out[3] = o + c.b * v;
    return 4;
}

int directrices(const Canonical& c, Line out[2]) noexcept {
    const Pt o{c.x, c.y}, u = dirOf(c.phi);
    if (c.type == Type::Parabola) { out[0] = normalThrough(o - (c.p / 2) * u, u); return 1; }
    const double f = focalDistance(c);
    if (!(f > 1e-12 * c.a)) return 0;                          // circonferenza
    const double d = c.a * c.a / f;
    out[0] = normalThrough(o - d * u, u);
    out[1] = normalThrough(o + d * u, u);
    return 2;
}

int axes(const Canonical& c, Line out[2]) noexcept {
    const Pt o{c.x, c.y}, u = dirOf(c.phi), v = rot90(u);
    out[0] = normalThrough(o, v);                              // asse focale (direzione u)
    if (c.type == Type::Parabola) return 1;
    out[1] = normalThrough(o, u);
    return 2;
}

int asymptotes(const Canonical& c, Line out[2]) noexcept {
    if (c.type != Type::Hyperbola) return 0;
    const Pt o{c.x, c.y}, u = dirOf(c.phi), v = rot90(u);
    const Pt d1 = c.a * u + c.b * v, d2 = c.a * u - c.b * v;
    out[0] = normalThrough(o, rot90(d1));
    out[1] = normalThrough(o, rot90(d2));
    return 2;
}

double eccentricity(const Canonical& c) noexcept {
    if (c.type == Type::Parabola) return 1;
    return focalDistance(c) / c.a;
}
double semiLatusRectum(const Canonical& c) noexcept { return c.type == Type::Parabola ? c.p : c.b * c.b / c.a; }
bool area(const Canonical& c, double& out) noexcept {
    if (c.type != Type::Ellipse) return false;
    out = Pi * c.a * c.b;
    return true;
}

// ---- parametrizzazione ------------------------------------------------------------

bool periodic(const Canonical& c) noexcept { return c.type != Type::Parabola; }
void range(const Canonical& c, double& t0, double& t1) noexcept {
    if (periodic(c)) { t0 = 0; t1 = TwoPi; }
    else { t0 = -10; t1 = 10; }
}

bool point(const Canonical& c, double t, Pt& out) noexcept {
    if (!std::isfinite(t)) return false;
    const Pt o{c.x, c.y}, u = dirOf(c.phi), v = rot90(u);
    Pt p;
    switch (c.type) {
    case Type::Ellipse: p = o + (c.a * std::cos(t)) * u + (c.b * std::sin(t)) * v; break;
    case Type::Hyperbola: {
        const double cs = std::cos(t);
        if (std::abs(cs) <= 1e-9) return false;
        p = o + (c.a / cs) * u + (c.b * std::sin(t) / cs) * v;
        break;
    }
    case Type::Parabola: p = o + (c.p * t * t / 2) * u + (c.p * t) * v; break;
    }
    if (!finite(p)) return false;
    out = p;
    return true;
}

bool project(const Canonical& c, Pt q, double& t) noexcept {
    if (!finite(q) || !valid(c)) return false;
    double t0, t1;
    range(c, t0, t1);
    if (c.type == Type::Parabola) {
        const Frame f = frameOf(c);
        const Pt l = toLocal(f, q);
        const double T = 2 + std::abs(l.y) + std::sqrt(2 * std::abs(l.x));
        t0 = -T; t1 = T;
    }
    auto d2 = [&](double x) { Pt p; return point(c, x, p) ? dot(p - q, p - q) : HUGE_VAL; };
    constexpr int N = 144;
    double best = HUGE_VAL, bt = t0;
    const double h = (t1 - t0) / N;
    for (int i = 0; i <= N; ++i) {
        const double x = t0 + h * i;
        const double d = d2(x);
        if (d < best) { best = d; bt = x; }
    }
    if (!(best < HUGE_VAL)) return false;
    // sezione aurea sull'intorno del campione migliore
    double lo = bt - h, hi = bt + h;
    if (c.type == Type::Hyperbola) {
        // non attraversare l'asintoto (cos t = 0)
        const double k0 = std::floor((bt - Pi / 2) / Pi) * Pi + Pi / 2;   // asintoto a sinistra
        lo = std::max(lo, k0 + 1e-9);
        hi = std::min(hi, k0 + Pi - 1e-9);
    } else if (c.type == Type::Parabola) {
        lo = std::max(lo, t0); hi = std::min(hi, t1);
    }
    const double g = 0.5 * (std::sqrt(5.0) - 1);
    double x1 = hi - g * (hi - lo), x2 = lo + g * (hi - lo), f1 = d2(x1), f2 = d2(x2);
    for (int i = 0; i < 80; ++i) {
        if (f1 < f2) { hi = x2; x2 = x1; f2 = f1; x1 = hi - g * (hi - lo); f1 = d2(x1); }
        else { lo = x1; x1 = x2; f1 = f2; x2 = lo + g * (hi - lo); f2 = d2(x2); }
    }
    const double r = 0.5 * (lo + hi);
    t = d2(r) <= best ? r : bt;
    if (periodic(c)) t = wrap2Pi(t);
    return true;
}

double distance(const Canonical& c, Pt q) noexcept {
    const Frame f = frameOf(c);
    return ldist(f, toLocal(f, q)) * f.s;
}

// ---- posizioni, tangenti, intersezioni -----------------------------------------------

PointPos position(const Canonical& c, Pt q) noexcept {
    const Frame f = frameOf(c);
    const Pt l = toLocal(f, q);
    if (ldist(f, l) <= EpsTangent * std::max(1.0, norm(l))) return PointPos::On;
    const double v = lval(f, l);
    const bool inside = c.type == Type::Hyperbola ? v > 0 : v < 0;
    return inside ? PointPos::Inside : PointPos::Outside;
}

bool polar(const Canonical& c, Pt p, Line& out) noexcept {
    if (!finite(p)) return false;
    const Frame f = frameOf(c);
    const Pt l = toLocal(f, p);
    // polare locale: (A x0 + D/2) x + C y0 y + (D/2 x0 + F) = 0
    const double a = f.A * l.x + f.D / 2, b = f.C * l.y, cc = f.D / 2 * l.x + f.F;
    if (std::abs(a) + std::abs(b) <= 1e-14 * std::max(1.0, std::abs(cc))) return false;   // centro dell'iperbole
    const Line g = lineToGlobal(f, a, b, cc);
    if (!validLine(g)) return false;
    out = g;
    return true;
}

bool tangentAt(const Canonical& c, Pt p, Line& out) noexcept { return polar(c, p, out); }

namespace {
// Punti di tangenza da P (0, 1, 2), il ramo 0 per primo.
int tangentPoints(const Canonical& c, Pt p, Pt t[2]) noexcept {
    if (!finite(p) || !valid(c)) return 0;
    switch (position(c, p)) {
    case PointPos::Inside: return 0;
    case PointPos::On: t[0] = p; return 1;
    case PointPos::Outside: break;
    }
    const Frame f = frameOf(c);
    const Pt l = toLocal(f, p);
    const double a = f.A * l.x + f.D / 2, b = f.C * l.y, cc = f.D / 2 * l.x + f.F;
    const double nn = a * a + b * b;
    if (!(nn > 1e-28 * std::max(1.0, cc * cc))) return 0;       // centro dell'iperbole
    const Pt q0{-cc * a / nn, -cc * b / nn};
    const double inv = 1 / std::sqrt(nn);
    const Pt dn{-b * inv, a * inv};
    double tau[2];
    bool tangent;
    const int n = localLine(f, q0, dn, tau, tangent);
    if (n == 0) return 0;
    t[0] = toGlobal(f, q0 + tau[0] * dn);
    if (n == 1) return 1;
    t[1] = toGlobal(f, q0 + tau[1] * dn);
    Pt r{c.x, c.y};
    if (c.type == Type::Parabola) r = r + (c.p / 2) * dirOf(c.phi);    // fuoco
    if (cross(p - r, t[0] - r) < cross(p - r, t[1] - r)) std::swap(t[0], t[1]);
    return 2;
}
} // namespace

int tangentCount(const Canonical& c, Pt p) noexcept {
    Pt t[2];
    return tangentPoints(c, p, t);
}

bool tangentPoint(const Canonical& c, Pt p, int branch, Pt& out) noexcept {
    if (branch < 0 || branch > 1) return false;
    Pt t[2];
    const int n = tangentPoints(c, p, t);
    if (branch >= n || !finite(t[branch])) return false;
    out = t[branch];
    return true;
}

bool tangentFrom(const Canonical& c, Pt p, int branch, Line& out) noexcept {
    Pt t;
    if (!tangentPoint(c, p, branch, t)) return false;
    const double s = std::max({scale(c), std::abs(p.x), std::abs(p.y)});
    if (norm(t - p) > EpsTangent * s) return lineThrough(p, t, out);
    return tangentAt(c, t, out);
}

int intersectLine(const Canonical& c, Pt p0, Pt d, double t[2]) noexcept {
    if (!finite(p0) || !finite(d) || !valid(c)) return 0;
    const Frame f = frameOf(c);
    const Pt q0 = toLocal(f, p0), dl = dirToLocal(f, d);
    const double L = norm(dl);
    if (!(L > 0)) return 0;
    const Pt dn = (1 / L) * dl;
    double tau[2];
    bool tangent;
    const int n = localLine(f, q0, dn, tau, tangent);
    for (int i = 0; i < n; ++i) t[i] = tau[i] / L;
    return n;
}

LinePos position(const Canonical& c, const Line& l) noexcept {
    if (!validLine(l) || !valid(c)) return LinePos::External;
    const Frame f = frameOf(c);
    Pt p0 = lineFoot({c.x, c.y}, l);
    const Pt d = lineDirection(l);
    const Pt q0 = toLocal(f, p0), dl = dirToLocal(f, d);
    const double L = norm(dl);
    double tau[2];
    bool tangent;
    const int n = localLine(f, q0, (1 / L) * dl, tau, tangent);
    if (n == 0) return LinePos::External;
    return tangent ? LinePos::Tangent : LinePos::Secant;
}

int realRoots(const double* coef, int degree, double* roots) noexcept {
    const int deg = trim(coef, degree);
    if (deg <= 0) return 0;
    const double* c = coef;
    if (deg == 1) { roots[0] = -c[0] / c[1]; return std::isfinite(roots[0]) ? 1 : 0; }
    if (deg == 2) {
        const double disc = c[1] * c[1] - 4 * c[2] * c[0];
        if (!(disc > 0)) return 0;
        const double sq = std::sqrt(disc);
        const double q = -0.5 * (c[1] + (c[1] >= 0 ? sq : -sq));
        double r0 = q / c[2], r1 = q != 0 ? c[0] / q : r0;
        if (r0 > r1) std::swap(r0, r1);
        roots[0] = r0; roots[1] = r1;
        return 2;
    }
    double crit[4];
    const int nc = criticalPoints(c, deg, crit);
    double bound = 0;
    for (int i = 0; i < deg; ++i) bound = std::max(bound, std::abs(c[i] / c[deg]));
    bound += 1;
    double pts[6];
    int np = 0;
    pts[np++] = -bound;
    for (int i = 0; i < nc; ++i) if (crit[i] > -bound && crit[i] < bound) pts[np++] = crit[i];
    pts[np++] = bound;
    int n = 0;
    for (int i = 0; i + 1 < np; ++i) {
        double lo = pts[i], hi = pts[i + 1];
        double flo = peval(c, deg, lo), fhi = peval(c, deg, hi);
        if (!(flo * fhi < 0)) continue;
        for (int it = 0; it < 200; ++it) {
            const double mid = 0.5 * (lo + hi);
            if (mid == lo || mid == hi) break;
            const double fm = peval(c, deg, mid);
            if (fm == 0) { lo = hi = mid; break; }
            if ((fm < 0) == (flo < 0)) { lo = mid; flo = fm; } else { hi = mid; fhi = fm; }
        }
        roots[n++] = 0.5 * (lo + hi);
    }
    return n;
}

int criticalPoints(const double* coef, int degree, double* roots) noexcept {
    const int deg = trim(coef, degree);
    if (deg <= 1) return 0;
    double d[4];
    for (int i = 1; i <= deg; ++i) d[i - 1] = i * coef[i];
    return realRoots(d, deg - 1, roots);
}

int intersectCircle(const Canonical& c, Pt center, double r, double angle[4]) noexcept {
    if (!finite(center) || !(r > 0) || !finite(r) || !valid(c)) return 0;
    const Frame f = frameOf(c);
    const Pt q = toLocal(f, center);
    const double rr = r / f.s;
    // punto della circonferenza (locale): q + rr (cos θ, sin θ), u = tan(θ/2), moltiplicato per (1+u²)
    const double X[3] = {q.x + rr, 0, q.x - rr}, Y[3] = {q.y, 2 * rr, q.y}, W[3] = {1, 0, 1};
    auto mul = [](const double* a, const double* b, double* out) {
        for (int i = 0; i < 5; ++i) out[i] = 0;
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) out[i + j] += a[i] * b[j];
    };
    double xx[5], yy[5], xw[5], ww[5], p[5];
    mul(X, X, xx); mul(Y, Y, yy); mul(X, W, xw); mul(W, W, ww);
    for (int i = 0; i < 5; ++i) p[i] = f.A * xx[i] + f.C * yy[i] + f.D * xw[i] + f.F * ww[i];
    double big = 0;
    for (double v : p) big = std::max(big, std::abs(v));
    if (!(big > 0) || !std::isfinite(big)) return 0;
    for (double& v : p) v /= big;
    const double tol = EpsTangent * std::max({1.0, norm(q), rr});
    auto onConic = [&](double th) { const Pt l = q + rr * Pt{std::cos(th), std::sin(th)}; return ldist(f, l) <= tol; };
    double th[8];
    int n = 0;
    double rts[4];
    const int nr = realRoots(p, 4, rts);
    for (int i = 0; i < nr; ++i) th[n++] = 2 * std::atan(rts[i]);
    double crit[3];
    const int nc = criticalPoints(p, 4, crit);
    for (int i = 0; i < nc; ++i) {
        const double tc = 2 * std::atan(crit[i]);
        if (!onConic(tc)) continue;
        // tangenza: le radici semplici vicine si fondono nel punto doppio
        int k = 0;
        for (int j = 0; j < n; ++j) if (std::abs(wrapPi(th[j] - tc)) > 1e-3) th[k++] = th[j];
        n = k;
        th[n++] = tc;
    }
    if (onConic(Pi)) {                                         // θ = π (u infinito)
        bool dup = false;
        for (int j = 0; j < n; ++j) dup = dup || std::abs(wrapPi(th[j] - Pi)) <= 1e-3;
        if (!dup) th[n++] = Pi;
    }
    for (int i = 0; i < n; ++i) th[i] = wrap2Pi(th[i] + c.phi);    // angolo globale
    for (int i = 1; i < n; ++i)                                 // al piu' 4 + 3 + 1 angoli: inserzione
        for (int j = i; j > 0 && th[j] < th[j - 1]; --j) std::swap(th[j], th[j - 1]);
    int m = 0;
    for (int i = 0; i < n && m < 4; ++i)
        if (m == 0 || std::abs(th[i] - angle[m - 1]) > 1e-9) angle[m++] = th[i];
    return m;
}

// ---- trasformazioni -----------------------------------------------------------------

bool transform(const Canonical& c, const double m[6], Canonical& out) noexcept {
    for (int i = 0; i < 6; ++i) if (!finite(m[i])) return false;
    const double det = m[0] * m[3] - m[1] * m[2];
    const double n1 = m[0] * m[0] + m[2] * m[2], n2 = m[1] * m[1] + m[3] * m[3];
    if (!(std::abs(det) > 0)) return false;
    if (std::abs(m[0] * m[1] + m[2] * m[3]) > 1e-9 * (n1 + n2) || std::abs(n1 - n2) > 1e-9 * (n1 + n2)) return false;
    const double k = std::sqrt(std::abs(det));
    const Pt u = dirOf(c.phi);
    const Pt u2{m[0] * u.x + m[1] * u.y, m[2] * u.x + m[3] * u.y};
    Canonical r = c;
    r.x = m[0] * c.x + m[1] * c.y + m[4];
    r.y = m[2] * c.x + m[3] * c.y + m[5];
    r.phi = std::atan2(u2.y, u2.x);
    r.a = c.a * k; r.b = c.b * k; r.p = c.p * k;
    if (!valid(r)) return false;
    out = r;
    return true;
}

// ---- riconoscimento -----------------------------------------------------------------

Fit recognize(const Pt* p, std::size_t n, double tol) noexcept {
    Fit fit;
    Pt q[MaxFitPoints];
    std::size_t finiteCount = 0;
    for (std::size_t i = 0; i < n; ++i) finiteCount += finite(p[i]) ? 1 : 0;
    if (finiteCount == 0) return fit;
    const std::size_t stride = (finiteCount + MaxFitPoints - 1) / MaxFitPoints;
    int m = 0;
    std::size_t seen = 0;
    for (std::size_t i = 0; i < n && m < MaxFitPoints; ++i) {
        if (!finite(p[i])) continue;
        if (seen++ % stride == 0) q[m++] = p[i];
    }
    Pt mean{0, 0};
    for (int i = 0; i < m; ++i) mean = mean + (1.0 / m) * q[i];
    double rms = 0, sc = std::max({1.0, std::abs(mean.x), std::abs(mean.y)});
    for (int i = 0; i < m; ++i) rms += dot(q[i] - mean, q[i] - mean);
    rms = std::sqrt(rms / m);
    if (!(rms > EpsDegenerate * sc)) {                         // tutti i campioni coincidono
        fit.kind = FitKind::Point;
        fit.c = mean;
        return fit;
    }
    for (int i = 0; i < m; ++i) q[i] = (1 / rms) * (q[i] - mean);
    // retta (minimi quadrati totali)
    double sxx = 0, sxy = 0, syy = 0;
    for (int i = 0; i < m; ++i) { sxx += q[i].x * q[i].x; sxy += q[i].x * q[i].y; syy += q[i].y * q[i].y; }
    {
        const double th = 0.5 * std::atan2(2 * sxy, sxx - syy);     // direzione della varianza massima
        const Pt d = dirOf(th), nrm = rot90(d);
        double res = 0;
        for (int i = 0; i < m; ++i) res = std::max(res, std::abs(dot(nrm, q[i])));
        fit.residual = res;
        if (res <= tol) {
            fit.kind = FitKind::Line;
            fit.line = {nrm.x, nrm.y, -dot(nrm, mean)};
            return fit;
        }
    }
    if (m < 6) return fit;
    // circonferenza (Kasa): x² + y² + D x + E y + F = 0
    {
        double M[3][4] = {};
        for (int i = 0; i < m; ++i) {
            const double r[3] = {q[i].x, q[i].y, 1}, z = -(q[i].x * q[i].x + q[i].y * q[i].y);
            for (int a = 0; a < 3; ++a) { for (int b = 0; b < 3; ++b) M[a][b] += r[a] * r[b]; M[a][3] += r[a] * z; }
        }
        bool ok = true;
        for (int col = 0; col < 3 && ok; ++col) {
            int piv = col;
            for (int r = col + 1; r < 3; ++r) if (std::abs(M[r][col]) > std::abs(M[piv][col])) piv = r;
            if (!(std::abs(M[piv][col]) > 1e-14 * m)) { ok = false; break; }
            for (int k = 0; k < 4; ++k) std::swap(M[col][k], M[piv][k]);
            for (int r = 0; r < 3; ++r) {
                if (r == col) continue;
                const double f = M[r][col] / M[col][col];
                for (int k = col; k < 4; ++k) M[r][k] -= f * M[col][k];
            }
        }
        if (ok) {
            const double D = M[0][3] / M[0][0], E = M[1][3] / M[1][1], F = M[2][3] / M[2][2];
            const Pt cc{-D / 2, -E / 2};
            const double r2 = dot(cc, cc) - F;
            if (r2 > 0) {
                const double r = std::sqrt(r2);
                double res = 0;
                for (int i = 0; i < m; ++i) res = std::max(res, std::abs(norm(q[i] - cc) - r));
                if (res <= tol) {
                    fit.kind = FitKind::Circle;
                    fit.c = mean + rms * cc;
                    fit.r = r * rms;
                    fit.residual = res;
                    return fit;
                }
                fit.residual = std::min(fit.residual, res);
            }
        }
    }
    // conica generale
    Quadric qn;
    double lambda[N6];
    conicFit(q, m, qn, lambda);
    double res = 0;
    for (int i = 0; i < m; ++i) {
        const double g = norm(qgrad(qn, q[i]));
        const double v = std::abs(qval(qn, q[i]));
        res = std::max(res, v == 0 ? 0 : (g > 0 ? v / g : HUGE_VAL));
    }
    fit.residual = std::min(fit.residual, res);
    if (res <= tol) {
        const Quadric g = denormalize(qn, mean, rms);
        Canonical cn;
        if (canonical(g, cn)) {
            fit.kind = FitKind::Conic;
            fit.q = g;
            fit.canon = cn;
            fit.residual = res;
        }
    }
    return fit;
}

} // namespace fx::conicmath
