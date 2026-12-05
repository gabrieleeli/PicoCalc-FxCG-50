// v1.25.0 — Geometria analitica del piano: nucleo di calcolo puro (vedi
// include/geometry_analytic.hpp e ANALISI_FONTI_v1.25.0 §4–§6).
#include "geometry_analytic.hpp"

#include "expression.hpp"
#include "math_engine.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace fx::geo::ana {
namespace {

Pt operator+(Pt a, Pt b) noexcept { return {a.x + b.x, a.y + b.y}; }
Pt operator-(Pt a, Pt b) noexcept { return {a.x - b.x, a.y - b.y}; }
Pt operator*(double k, Pt a) noexcept { return {k * a.x, k * a.y}; }
double dot(Pt a, Pt b) noexcept { return a.x * b.x + a.y * b.y; }
double cross(Pt a, Pt b) noexcept { return a.x * b.y - a.y * b.x; }
double norm(Pt a) noexcept { return std::hypot(a.x, a.y); }
Pt rot90(Pt a) noexcept { return {-a.y, a.x}; }
Pt rotate(Pt a, double t) noexcept {
    const double c = std::cos(t), s = std::sin(t);
    return {c * a.x - s * a.y, s * a.x + c * a.y};
}
bool finite(Pt p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y); }
double scale3(Pt a, Pt b, Pt c) noexcept { const Pt p[3] = {a, b, c}; return scale(p, 3); }
double scale2(Pt a, Pt b) noexcept { const Pt p[2] = {a, b}; return scale(p, 2); }
double normal(const Line& l) noexcept { return std::hypot(l.a, l.b); }
// seno e coseno dell'angolo tra le normali (= tra le rette, a meno del segno)
double sinOf(const Line& l1, const Line& l2) noexcept {
    return (l1.a * l2.b - l2.a * l1.b) / (normal(l1) * normal(l2));
}
double cosOf(const Line& l1, const Line& l2) noexcept {
    return (l1.a * l2.a + l1.b * l2.b) / (normal(l1) * normal(l2));
}
// Retta per P con normale n: n·X − n·P = 0.
Line normalThrough(Pt p, Pt n) noexcept { return {n.x, n.y, -dot(n, p)}; }

struct RadiansGuard {
    AngleMode old;
    RadiansGuard() : old(angleMode()) { setAngleMode(AngleMode::Radians); }
    ~RadiansGuard() { setAngleMode(old); }
    RadiansGuard(const RadiansGuard&) = delete;
    RadiansGuard& operator=(const RadiansGuard&) = delete;
};

std::int64_t gcd64(std::int64_t a, std::int64_t b) noexcept {
    a = a < 0 ? -a : a;
    b = b < 0 ? -b : b;
    while (b != 0) { const std::int64_t t = a % b; a = b; b = t; }
    return a;
}

} // namespace

double scale(const Pt* p, int n) noexcept {
    double s = 1;
    for (int i = 0; i < n; ++i) s = std::max({s, std::abs(p[i].x), std::abs(p[i].y)});
    return s;
}
double scale(const Circle& c) noexcept { return std::max({1.0, std::abs(c.x), std::abs(c.y), std::abs(c.r)}); }

// --- Punti e rette ---------------------------------------------------------

double distance(Pt a, Pt b) noexcept { return norm(b - a); }
Pt midpoint(Pt a, Pt b) noexcept { return {(a.x + b.x) / 2, (a.y + b.y) / 2}; }

bool slope(Pt a, Pt b, double& m) noexcept {
    const double dx = b.x - a.x, dy = b.y - a.y;
    if (std::abs(dx) <= EpsVertical * std::abs(dy) || (dx == 0 && dy == 0)) return false;
    m = dy / dx;
    return std::isfinite(m);
}

bool lineThrough(Pt a, Pt b, Line& out) noexcept {
    if (!finite(a) || !finite(b) || distance(a, b) <= EpsDegenerate * scale2(a, b)) return false;
    out = {b.y - a.y, -(b.x - a.x), b.x * a.y - a.x * b.y};
    return true;
}

Line pointSlope(Pt p, double m, bool isVertical) noexcept {
    if (isVertical) return {1, 0, -p.x};
    return {m, -1, p.y - m * p.x};
}

bool valid(const Line& l) noexcept {
    return std::isfinite(l.a) && std::isfinite(l.b) && std::isfinite(l.c) && (l.a != 0 || l.b != 0);
}

bool vertical(const Line& l) noexcept { return std::abs(l.b) <= EpsVertical * std::abs(l.a); }

bool slope(const Line& l, double& m) noexcept {
    if (!valid(l) || vertical(l)) return false;
    m = -l.a / l.b;
    return true;
}

bool explicitForm(const Line& l, double& m, double& q, bool& isVertical) noexcept {
    if (!valid(l)) return false;
    isVertical = vertical(l);
    if (isVertical) { m = 0; q = -l.c / l.a; }
    else { m = -l.a / l.b; q = -l.c / l.b; }
    return std::isfinite(m) && std::isfinite(q);
}

Pt direction(const Line& l) noexcept {
    const double n = normal(l);
    Pt d{l.b / n, -l.a / n};
    if (vertical(l) ? d.y < 0 : d.x < 0) d = -1.0 * d;
    return d;
}

Pt footFromOrigin(const Line& l) noexcept {
    const double n2 = l.a * l.a + l.b * l.b;
    return {-l.c * l.a / n2, -l.c * l.b / n2};
}

void twoPoints(const Line& l, Pt& p0, Pt& p1) noexcept {
    p0 = footFromOrigin(l);
    p1 = p0 + direction(l);
}

bool bisector(Pt a, Pt b, Line& out) noexcept {
    if (!finite(a) || !finite(b) || distance(a, b) <= EpsDegenerate * scale2(a, b)) return false;
    // (x2−x1)x + (y2−y1)y − (x2²−x1²+y2²−y1²)/2, scritto con il punto medio
    // per non perdere cifre: n·X − n·M.
    out = normalThrough(midpoint(a, b), b - a);
    return true;
}

double evaluate(const Line& l, Pt p) noexcept { return l.a * p.x + l.b * p.y + l.c; }
double pointLineDistance(Pt p, const Line& l) noexcept { return std::abs(evaluate(l, p)) / normal(l); }

LinePos position(const Line& l1, const Line& l2, double s) noexcept {
    if (std::abs(sinOf(l1, l2)) <= EpsYes)
        return pointLineDistance(footFromOrigin(l1), l2) <= EpsYes * s ? LinePos::Coincident : LinePos::Parallel;
    return std::abs(cosOf(l1, l2)) <= EpsYes ? LinePos::Perpendicular : LinePos::Incident;
}

bool parallelDistance(const Line& l1, const Line& l2, double& d) noexcept {
    if (!valid(l1) || !valid(l2) || std::abs(sinOf(l1, l2)) > EpsYes) return false;
    d = pointLineDistance(footFromOrigin(l1), l2);
    return std::isfinite(d);
}

bool intersect(const Line& l1, const Line& l2, Pt& out, double eps) noexcept {
    if (!valid(l1) || !valid(l2)) return false;
    const double den = l1.a * l2.b - l2.a * l1.b;
    if (std::abs(den) <= eps * normal(l1) * normal(l2)) return false;
    const Pt p{(l1.b * l2.c - l2.b * l1.c) / den, (l1.c * l2.a - l2.c * l1.a) / den};
    if (!finite(p)) return false;
    out = p;
    return true;
}

Pt foot(Pt p, const Line& l) noexcept {
    const double t = evaluate(l, p) / (l.a * l.a + l.b * l.b);
    return {p.x - t * l.a, p.y - t * l.b};
}

bool foot(Pt p, Pt a, Pt b, Pt& out) noexcept {
    const Pt ab = b - a;
    if (!finite(p) || !finite(a) || !finite(b) || norm(ab) <= EpsDegenerate * scale3(p, a, b)) return false;
    out = a + (dot(p - a, ab) / dot(ab, ab)) * ab;
    return true;
}

bool ratioPoint(Pt a, Pt b, double k, Pt& out) noexcept {
    if (!std::isfinite(k) || std::abs(1 + k) <= EpsDegenerate) return false;
    const Pt p = (1 / (1 + k)) * (a + k * b);
    if (!finite(p)) return false;
    out = p;
    return true;
}

// --- Triangoli e poligoni --------------------------------------------------

double det(Pt a, Pt b, Pt c) noexcept { return cross(b - a, c - a); }

bool triangle(Pt a, Pt b, Pt c) noexcept {
    if (!finite(a) || !finite(b) || !finite(c)) return false;
    const double s = scale3(a, b, c), ab = distance(a, b), ac = distance(a, c), bc = distance(b, c);
    const double e = EpsDegenerate * s;
    if (ab <= e || ac <= e || bc <= e) return false;
    return std::abs(det(a, b, c)) > EpsDegenerate * ab * ac * 2;
}

double triangleArea(Pt a, Pt b, Pt c) noexcept { return std::abs(det(a, b, c)) / 2; }
double trianglePerimeter(Pt a, Pt b, Pt c) noexcept { return distance(a, b) + distance(b, c) + distance(c, a); }

bool centroid(Pt a, Pt b, Pt c, Pt& out) noexcept {
    if (!triangle(a, b, c)) return false;
    out = {(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3};
    return true;
}

bool circumcenter(Pt a, Pt b, Pt c, Pt& out) noexcept {
    if (!triangle(a, b, c)) return false;
    // coordinate relative ad A (stessa formula di §4, piu' stabile)
    const Pt u = b - a, v = c - a;
    const double d = 2 * cross(u, v), uu = dot(u, u), vv = dot(v, v);
    const Pt o{a.x + (v.y * uu - u.y * vv) / d, a.y + (u.x * vv - v.x * uu) / d};
    if (!finite(o)) return false;
    out = o;
    return true;
}

bool incenter(Pt a, Pt b, Pt c, Pt& out) noexcept {
    if (!triangle(a, b, c)) return false;
    const double la = distance(b, c), lb = distance(c, a), lc = distance(a, b), p = la + lb + lc;
    out = {(la * a.x + lb * b.x + lc * c.x) / p, (la * a.y + lb * b.y + lc * c.y) / p};
    return true;
}

bool orthocenter(Pt a, Pt b, Pt c, Pt& out) noexcept {
    Pt o;
    if (!circumcenter(a, b, c, o)) return false;
    out = a + b + c - 2.0 * o;
    return finite(out);
}

bool circumradius(Pt a, Pt b, Pt c, double& r) noexcept {
    if (!triangle(a, b, c)) return false;
    r = distance(a, b) * distance(b, c) * distance(c, a) / (2 * std::abs(det(a, b, c)));
    return std::isfinite(r);
}

bool inradius(Pt a, Pt b, Pt c, double& r) noexcept {
    if (!triangle(a, b, c)) return false;
    r = triangleArea(a, b, c) / (trianglePerimeter(a, b, c) / 2);
    return std::isfinite(r);
}

bool circumcircle(Pt a, Pt b, Pt c, Circle& out) noexcept {
    Pt o;
    double r;
    if (!circumcenter(a, b, c, o) || !circumradius(a, b, c, r)) return false;
    out = {o.x, o.y, r};
    return true;
}

bool incircle(Pt a, Pt b, Pt c, Circle& out) noexcept {
    Pt i;
    double r;
    if (!incenter(a, b, c, i) || !inradius(a, b, c, r)) return false;
    out = {i.x, i.y, r};
    return true;
}

bool eulerLine(Pt a, Pt b, Pt c, Line& out) noexcept {
    Pt g, o;
    if (!centroid(a, b, c, g) || !circumcenter(a, b, c, o)) return false;
    if (distance(g, o) <= EpsDegenerate * scale3(a, b, c)) return false;     // equilatero
    return ana::lineThrough(g, o, out);
}

bool ninePoint(Pt a, Pt b, Pt c, Circle& out) noexcept {
    Pt o, h;
    double r;
    if (!circumcenter(a, b, c, o) || !orthocenter(a, b, c, h) || !circumradius(a, b, c, r)) return false;
    const Pt n = midpoint(o, h);
    out = {n.x, n.y, r / 2};
    return true;
}

bool altitude(Pt a, Pt b, Pt c, Line& out) noexcept {
    if (!triangle(a, b, c)) return false;
    out = normalThrough(a, c - b);
    return true;
}

bool median(Pt a, Pt b, Pt c, Line& out) noexcept {
    if (!triangle(a, b, c)) return false;
    return ana::lineThrough(a, midpoint(b, c), out);
}

bool classify(Pt a, Pt b, Pt c, TriangleKind& out) noexcept {
    if (!triangle(a, b, c)) return false;
    double l[3] = {distance(b, c), distance(c, a), distance(a, b)};
    const double e = EpsYes * scale3(a, b, c);
    const bool e01 = std::abs(l[0] - l[1]) <= e, e12 = std::abs(l[1] - l[2]) <= e, e02 = std::abs(l[0] - l[2]) <= e;
    out.sides = e01 && e12 && e02 ? Sides::Equilateral : (e01 || e12 || e02 ? Sides::Isosceles : Sides::Scalene);
    std::sort(l, l + 3);
    const double v = l[0] * l[0] + l[1] * l[1] - l[2] * l[2];
    out.angles = std::abs(v) <= EpsYes * l[2] * l[2] ? Angles::Right : (v > 0 ? Angles::Acute : Angles::Obtuse);
    return true;
}

const char* sidesName(Sides s) noexcept {
    switch (s) {
    case Sides::Scalene: return "scaleno";
    case Sides::Isosceles: return "isoscele";
    case Sides::Equilateral: return "equilatero";
    }
    return "";
}

const char* anglesName(Angles a) noexcept {
    switch (a) {
    case Angles::Acute: return "acutangolo";
    case Angles::Right: return "rettangolo";
    case Angles::Obtuse: return "ottusangolo";
    }
    return "";
}

bool collinear(Pt a, Pt b, Pt c) noexcept {
    const double s = scale3(a, b, c), ab = distance(a, b), ac = distance(a, c);
    if (ab <= EpsDegenerate * s || ac <= EpsDegenerate * s) return true;
    return std::abs(det(a, b, c)) <= EpsYes * ab * ac;
}

bool concyclic(const Pt p[4]) noexcept {
    static const int triples[4][4] = {{0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 3, 1}, {1, 2, 3, 0}};
    const double s = scale(p, 4);
    for (const auto& t : triples) {
        Pt o;
        if (!circumcenter(p[t[0]], p[t[1]], p[t[2]], o)) continue;
        const double r = distance(o, p[t[0]]);
        return std::abs(distance(o, p[t[3]]) - r) <= EpsYes * s;
    }
    return false;
}

double polygonArea(const Pt* p, int n) noexcept {
    if (n < 3) return 0;
    double sum = 0;
    for (int i = 1; i + 1 < n; ++i) sum += cross(p[i] - p[0], p[i + 1] - p[0]);
    return sum / 2;
}

// --- Circonferenze ---------------------------------------------------------

CircleGen general(const Circle& c) noexcept { return {-2 * c.x, -2 * c.y, c.x * c.x + c.y * c.y - c.r * c.r}; }

bool fromGeneral(const CircleGen& g, Circle& out) noexcept {
    const double x = -g.alpha / 2, y = -g.beta / 2;
    const double s = std::max({1.0, std::abs(x), std::abs(y)});
    const double r2 = x * x + y * y - g.gamma;
    if (!std::isfinite(r2) || r2 <= EpsDegenerate * s * s) return false;
    out = {x, y, std::sqrt(r2)};
    return true;
}

double power(Pt p, const Circle& c) noexcept {
    const Pt d = p - Pt{c.x, c.y};
    return dot(d, d) - c.r * c.r;
}

PointPos position(Pt p, const Circle& c) noexcept {
    const Pt cc{c.x, c.y};
    const double d = distance(p, cc), s = std::max(scale(c), scale(&p, 1));
    if (std::abs(d - c.r) <= EpsYes * s) return PointPos::On;
    return d < c.r ? PointPos::Inside : PointPos::Outside;
}

LineCirclePos position(const Line& l, const Circle& c) noexcept {
    const double d = pointLineDistance({c.x, c.y}, l);
    if (std::abs(d - c.r) <= EpsYes * scale(c)) return LineCirclePos::Tangent;
    return d < c.r ? LineCirclePos::Secant : LineCirclePos::External;
}

int intersect(const Line& l, const Circle& c, Pt out[2]) noexcept {
    if (!valid(l)) return 0;
    const Pt h = foot({c.x, c.y}, l);
    switch (position(l, c)) {
    case LineCirclePos::External: return 0;
    case LineCirclePos::Tangent: out[0] = h; return 1;
    case LineCirclePos::Secant: break;
    }
    const double d = distance(h, {c.x, c.y}), t = std::sqrt(std::max(0.0, c.r * c.r - d * d));
    const Pt u = direction(l);
    out[0] = h - t * u;
    out[1] = h + t * u;
    return 2;
}

CirclesPos position(const Circle& c1, const Circle& c2) noexcept {
    const double d = distance({c1.x, c1.y}, {c2.x, c2.y}), s = std::max(scale(c1), scale(c2));
    const double e = EpsYes * s;
    if (d <= EpsDegenerate * s) return std::abs(c1.r - c2.r) <= e ? CirclesPos::Coincident : CirclesPos::Concentric;
    const double sum = c1.r + c2.r, diff = std::abs(c1.r - c2.r);
    if (std::abs(d - sum) <= e) return CirclesPos::TangentExternal;
    if (d > sum) return CirclesPos::External;
    if (std::abs(d - diff) <= e) return CirclesPos::TangentInternal;
    if (d < diff) return CirclesPos::Internal;
    return CirclesPos::Secant;
}

int intersect(const Circle& c1, const Circle& c2, Pt out[2]) noexcept {
    const CirclesPos pos = position(c1, c2);
    if (pos == CirclesPos::Coincident || pos == CirclesPos::Concentric || pos == CirclesPos::External || pos == CirclesPos::Internal) return 0;
    const Pt p1{c1.x, c1.y}, p2{c2.x, c2.y};
    const double d = distance(p1, p2);
    const Pt u = (1 / d) * (p2 - p1);
    const double a = (d * d + c1.r * c1.r - c2.r * c2.r) / (2 * d);
    const Pt m = p1 + a * u;
    if (pos == CirclesPos::TangentExternal || pos == CirclesPos::TangentInternal) { out[0] = m; return 1; }
    const double h = std::sqrt(std::max(0.0, c1.r * c1.r - a * a));
    out[0] = m - h * rot90(u);
    out[1] = m + h * rot90(u);
    return 2;
}

bool radicalAxis(const Circle& c1, const Circle& c2, Line& out) noexcept {
    const Pt p1{c1.x, c1.y}, p2{c2.x, c2.y};
    if (distance(p1, p2) <= EpsDegenerate * std::max(scale(c1), scale(c2))) return false;
    const Line l{2 * (p1.x - p2.x), 2 * (p1.y - p2.y),
                 -((dot(p1, p1) - c1.r * c1.r) - (dot(p2, p2) - c2.r * c2.r))};
    if (!valid(l)) return false;
    out = l;
    return true;
}

int tangentCount(Pt p, const Circle& c) noexcept {
    switch (position(p, c)) {
    case PointPos::Inside: return 0;
    case PointPos::On: return 1;
    case PointPos::Outside: return 2;
    }
    return 0;
}

bool tangentPoint(Pt p, const Circle& c, int branch, Pt& out) noexcept {
    if (!finite(p) || branch < 0 || branch > 1) return false;
    const Pt cc{c.x, c.y};
    const double d = distance(p, cc);
    switch (position(p, c)) {
    case PointPos::Inside: return false;
    case PointPos::On:
        if (branch != 0) return false;
        out = cc + (c.r / d) * (p - cc);
        return true;
    case PointPos::Outside: break;
    }
    const double alpha = std::acos(std::min(1.0, c.r / d));
    out = cc + (c.r / d) * rotate(p - cc, branch == 0 ? alpha : -alpha);
    return finite(out);
}

bool tangentFrom(Pt p, const Circle& c, int branch, Line& out) noexcept {
    Pt t;
    if (!tangentPoint(p, c, branch, t)) return false;
    out = normalThrough(t, t - Pt{c.x, c.y});
    return valid(out);
}

bool commonTangent(const Circle& c1, const Circle& c2, int which, Line& out) noexcept {
    if (which < 0 || which > 3) return false;
    const Pt p1{c1.x, c1.y}, p2{c2.x, c2.y};
    const double d = distance(p1, p2), s = std::max(scale(c1), scale(c2));
    if (d <= EpsDegenerate * s) return false;                 // concentriche (o coincidenti)
    const double k = which < 2 ? c2.r - c1.r : -(c1.r + c2.r);  // n·(C2 − C1) = σ r2 − r1
    const Pt u = (1 / d) * (p2 - p1);
    Pt n;
    if (std::abs(d - std::abs(k)) <= EpsYes * s) {            // tangenti: una sola retta
        if (which % 2 != 0) return false;
        n = (k < 0 ? -1.0 : 1.0) * u;
    } else if (d < std::abs(k)) {
        return false;
    } else {
        const double c = k / d, sn = std::sqrt(std::max(0.0, 1 - c * c));
        n = c * u + (which % 2 == 0 ? sn : -sn) * rot90(u);
    }
    out = {n.x, n.y, -(dot(n, p1) - c1.r)};
    return valid(out);
}

int commonTangentCount(const Circle& c1, const Circle& c2) noexcept {
    switch (position(c1, c2)) {
    case CirclesPos::Coincident: return -1;
    case CirclesPos::Concentric: case CirclesPos::Internal: return 0;
    case CirclesPos::TangentInternal: return 1;
    case CirclesPos::Secant: return 2;
    case CirclesPos::TangentExternal: return 3;
    case CirclesPos::External: return 4;
    }
    return 0;
}

// --- Fasci -----------------------------------------------------------------

Line pencilLine(Pt p0, double k) noexcept { return {k, -1, p0.y - k * p0.x}; }

Line pencilParallel(const Line& base, double k) noexcept {
    if (vertical(base)) return {1, 0, -k};
    return {-base.a / base.b, -1, k};
}

bool pencilCircle(const Circle& c1, const Circle& c2, double k, Circle& out) noexcept {
    if (!std::isfinite(k) || std::abs(1 + k) <= EpsDegenerate) return false;
    const CircleGen g1 = general(c1), g2 = general(c2);
    const double w = 1 + k;
    return fromGeneral({(g1.alpha + k * g2.alpha) / w, (g1.beta + k * g2.beta) / w, (g1.gamma + k * g2.gamma) / w}, out);
}

bool pencilLineK(Pt p0, Pt p, double& k) noexcept { return slope(p0, p, k); }

bool pencilParallelK(const Line& base, Pt p, double& k) noexcept {
    if (!valid(base) || !finite(p)) return false;
    if (vertical(base)) { k = p.x; return true; }
    k = p.y + (base.a / base.b) * p.x;
    return std::isfinite(k);
}

bool pencilCircleK(const Circle& c1, const Circle& c2, Pt p, double& k) noexcept {
    const double f1 = power(p, c1), f2 = power(p, c2);
    const double s = std::max({scale(c1), scale(c2), scale(&p, 1)});
    if (std::abs(f2) <= EpsDegenerate * s * s) return false;   // P su Γ2 (k infinito) o punto base
    const double v = -f1 / f2;
    if (!std::isfinite(v) || std::abs(1 + v) <= EpsDegenerate) return false;   // P sull'asse radicale
    k = v;
    return true;
}

// --- Numeri razionali ------------------------------------------------------

bool rational(double x, std::int64_t& p, std::int64_t& q, std::int64_t maxQ) noexcept {
    if (!std::isfinite(x) || std::abs(x) > 1e12 || maxQ < 1) return false;
    const double tol = 1e-12 * std::max(1.0, std::abs(x));
    std::int64_t h0 = 0, h1 = 1, k0 = 1, k1 = 0;
    double r = x;
    for (int i = 0; i < 64; ++i) {
        const double a = std::floor(r);
        if (std::abs(a) > 9e15) return false;
        const auto ai = static_cast<std::int64_t>(a);
        if (k1 > 0 && ai > (maxQ - k0) / k1) return false;     // il denominatore supererebbe maxQ
        const std::int64_t h2 = ai * h1 + h0, k2 = ai * k1 + k0;
        h0 = h1; h1 = h2; k0 = k1; k1 = k2;
        if (std::abs(x - static_cast<double>(h1) / static_cast<double>(k1)) <= tol) {
            p = h1;
            q = k1;
            return true;
        }
        const double f = r - a;
        if (f <= 0) return false;
        r = 1 / f;
    }
    return false;
}

bool integerCoefficients(const double* in, int n, std::int64_t* out) noexcept {
    if (n <= 0 || n > 8) return false;
    std::int64_t num[8], den[8], lcm = 1;
    for (int i = 0; i < n; ++i) {
        if (!rational(in[i], num[i], den[i])) return false;
        const std::int64_t g = gcd64(lcm, den[i]);
        lcm = lcm / g * den[i];
        if (lcm > 1000000000LL) return false;
    }
    std::int64_t g = 0;
    for (int i = 0; i < n; ++i) {
        // |num| <= 1e12·q e lcm/q <= 1e9: il prodotto puo' traboccare, si controlla prima
        if (std::abs(static_cast<double>(num[i]) * static_cast<double>(lcm / den[i])) > 9e15) return false;
        const std::int64_t v = num[i] * (lcm / den[i]);
        out[i] = v;
        g = gcd64(g, v);
    }
    if (g == 0) return false;
    int sign = 0;
    for (int i = 0; i < n && sign == 0; ++i) sign = out[i] > 0 ? 1 : (out[i] < 0 ? -1 : 0);
    for (int i = 0; i < n; ++i) {
        out[i] = out[i] / g * sign;
        if (std::abs(out[i]) > 2147483647LL) return false;
    }
    return true;
}

// --- Analizzatore delle equazioni ------------------------------------------

namespace {

std::string normalized(const std::string& text) {
    std::string s;
    s.reserve(text.size() + 8);
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c == 0xC2 && i + 1 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0xB2) { s += "^2"; ++i; }
        else if (c == 0xC2 && i + 1 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0xB3) { s += "^3"; ++i; }
        else s += text[i];
    }
    return s;
}

struct Side {
    ast::NodePtr node;
    double at(double x, double y) const {
        if (!node) return 0;
        EvalContext ctx;
        ctx.bind("x", x).bind("y", y).bind("X", x).bind("Y", y);
        return evaluateReal(*node, ctx);
    }
};

} // namespace

Quadric analyze(const std::string& equation) {
    if (equation.size() > MaxEquation) throw MathError("Argument ERROR: equazione troppo lunga");
    const std::string text = normalized(equation);
    const std::size_t eq = text.find('=');
    if (eq != std::string::npos && text.find('=', eq + 1) != std::string::npos) throw SyntaxError("Syntax ERROR: un solo =");
    Side left, right;
    if (eq == std::string::npos) {
        left.node = parseExpression(text);
    } else {
        const std::string l = text.substr(0, eq), r = text.substr(eq + 1);
        if (l.find_first_not_of(' ') == std::string::npos || r.find_first_not_of(' ') == std::string::npos)
            throw SyntaxError("Syntax ERROR: membro vuoto");
        left.node = parseExpression(l);
        right.node = parseExpression(r);
    }
    RadiansGuard rad;
    auto f = [&](double x, double y) {
        const double v = left.at(x, y) - right.at(x, y);
        if (!std::isfinite(v)) throw MathError("Math ERROR: equazione non valutabile");
        return v;
    };
    Quadric q;
    const double f00 = f(0, 0), fp0 = f(1, 0), fm0 = f(-1, 0), f0p = f(0, 1), f0m = f(0, -1), f11 = f(1, 1);
    q.F = f00;
    q.D = (fp0 - fm0) / 2;
    q.A = (fp0 + fm0) / 2 - f00;
    q.E = (f0p - f0m) / 2;
    q.C = (f0p + f0m) / 2 - f00;
    q.B = f11 - q.A - q.C - q.D - q.E - q.F;
    double* coef[6] = {&q.A, &q.B, &q.C, &q.D, &q.E, &q.F};
    double big = 0;
    for (double* c : coef) big = std::max(big, std::abs(*c));
    // Verifica nei sei punti di prova: l'equazione deve essere di secondo grado.
    static const double probe[6][2] = {{0.37, -1.21}, {2.3, 0.7}, {-1.7, 2.9}, {3.1, -2.6}, {-0.55, -0.83}, {1.9, 3.7}};
    for (const auto& pr : probe) {
        const double x = pr[0], y = pr[1];
        const double v = f(x, y);
        const double poly = q.A * x * x + q.B * x * y + q.C * y * y + q.D * x + q.E * y + q.F;
        if (std::abs(v - poly) > EpsCheck * std::max({1.0, big, std::abs(v)}))
            throw MathError("Math ERROR: equazione non riconosciuta");
    }
    if (big == 0) throw MathError("Math ERROR: equazione non riconosciuta");
    for (double* c : coef)
        if (std::abs(*c) <= EpsCoef * big) *c = 0;
    return q;
}

Line lineEquation(const std::string& equation) {
    const Quadric q = analyze(equation);
    if (q.A != 0 || q.B != 0 || q.C != 0 || (q.D == 0 && q.E == 0)) throw MathError("Math ERROR: non è una retta");
    return {q.D, q.E, q.F};
}

Circle circleEquation(const std::string& equation) {
    const Quadric q = analyze(equation);
    if (q.B != 0 || q.A == 0 || std::abs(q.A - q.C) > EpsCheck * std::max(std::abs(q.A), std::abs(q.C)))
        throw MathError("Math ERROR: non è una circonferenza");
    const CircleGen g{q.D / q.A, q.E / q.A, q.F / q.A};
    Circle c;
    if (fromGeneral(g, c)) return c;
    const double x = -g.alpha / 2, y = -g.beta / 2, s = std::max({1.0, std::abs(x), std::abs(y)});
    if (x * x + y * y - g.gamma < -EpsDegenerate * s * s) throw MathError("Math ERROR: non è una circonferenza");
    throw MathError("Math ERROR: circonferenza degenere");
}

} // namespace fx::geo::ana
