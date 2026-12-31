// Nucleo di Geometry (v1.19.0): casella di misura (tipi secondo la selezione,
// valori, testi), blocchi e risolutore di Gauss-Newton (ANALISI_FONTI §4.3).
#include "geometry.hpp"
#include "expression.hpp"
#include "geometry_analytic.hpp"
#include "geometry_internal.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>

namespace fx::geo {
using namespace detail;

const char* mtypeName(MType t) noexcept {
    switch (t) {
    case MType::Coordinates: return "Coordinate";
    case MType::Distance: return "Lunghezza";
    case MType::Slope: return "Pendenza";
    case MType::Direction: return "Direzione";
    case MType::Equation: return "Equazione";
    case MType::Components: return "Vettore";
    case MType::Radius: return "Raggio";
    case MType::Circumference: return "Circonferenza";
    case MType::Area: return "Area";
    case MType::Perimeter: return "Perimetro";
    case MType::Angle: return "Angolo";
    case MType::Supplementary: return "Supplementare";
    case MType::Incidence: return "Incidenza";
    case MType::Tangency: return "Tangenza";
    case MType::Congruence: return "Congruenza";
    case MType::RotationAngle: return "Ang. rotazione";
    case MType::DilationScale: return "Fattore";
    case MType::Label: return "Etichetta";
    case MType::Expression: return "Espressione";
    case MType::LineDistance: return "Distanza";
    case MType::Position: return "Posizione";
    case MType::Intersections: return "Intersezioni";
    case MType::Midpoint: return "Punto medio";
    case MType::ImplicitEq: return "Eq. implicita";
    case MType::Bisector: return "Asse";
    case MType::Centroid: return "Baricentro";
    case MType::Circumcenter: return "Circocentro";
    case MType::Incenter: return "Incentro";
    case MType::Orthocenter: return "Ortocentro";
    case MType::Circumradius: return "R circoscr.";
    case MType::Inradius: return "r inscritta";
    case MType::TriangleType: return "Tipo";
    case MType::Collinear: return "Allineati";
    case MType::Concyclic: return "Conciclici";
    case MType::Center: return "Centro";
    case MType::GeneralEq: return "Eq. generale";
    case MType::Power: return "Potenza";
    case MType::CenterDistance: return "Dist. centri";
    case MType::PencilParam: return "Parametro k";
    case MType::PencilCenter: return "Centro fascio";
    case MType::PencilThrough: return "k per il punto";
    case MType::ConicType: return "Tipo conica";
    case MType::Vertices: return "Vertici";
    case MType::Foci: return "Fuochi";
    case MType::Directrices: return "Direttrici";
    case MType::Axes: return "Assi";
    case MType::SemiAxisA: return "Semiasse a";
    case MType::SemiAxisB: return "Semiasse b";
    case MType::Eccentricity: return "Eccentricit\xC3\xA0";
    case MType::Asymptotes: return "Asintoti";
    case MType::ConicParam: return "Parametro p";
    default: return "?";
    }
}
bool lockable(MType t) noexcept {
    switch (t) {
    case MType::Coordinates: case MType::Distance: case MType::Slope: case MType::Direction: case MType::Components: case MType::Radius:
    case MType::Circumference: case MType::Area: case MType::Angle: case MType::Supplementary: case MType::Incidence: case MType::Tangency:
    case MType::Congruence: case MType::LineDistance: case MType::Circumradius: case MType::Inradius: case MType::Center:
    case MType::Power: case MType::CenterDistance: case MType::PencilParam:
    case MType::SemiAxisA: case MType::SemiAxisB: case MType::Eccentricity: case MType::ConicParam: return true;
    default: return false;
    }
}
bool yesNoType(MType t) noexcept {
    return t == MType::Incidence || t == MType::Tangency || t == MType::Congruence || t == MType::Collinear || t == MType::Concyclic;
}
bool textType(MType t) noexcept {
    switch (t) {
    case MType::Equation: case MType::Label: case MType::Expression: case MType::Position: case MType::Intersections:
    case MType::ImplicitEq: case MType::Bisector: case MType::TriangleType: case MType::GeneralEq:
    case MType::ConicType: case MType::Vertices: case MType::Foci: case MType::Directrices: case MType::Axes: case MType::Asymptotes: return true;
    default: return false;
    }
}
bool pairType(MType t) noexcept {
    switch (t) {
    case MType::Coordinates: case MType::Components: case MType::Midpoint: case MType::Centroid: case MType::Circumcenter:
    case MType::Incenter: case MType::Orthocenter: case MType::Center: case MType::PencilCenter: return true;
    default: return false;
    }
}
bool writable(MType t) noexcept {
    return (lockable(t) && !yesNoType(t)) || t == MType::RotationAngle || t == MType::DilationScale;
}
std::string unitText(const State& s, MType t) {
    if (s.options.lengthUnit == 0) return {};
    const std::string u = std::string(" ") + lengthUnitName(s.options.lengthUnit);
    switch (t) {
    case MType::Distance: case MType::Radius: case MType::Circumference: case MType::Perimeter: case MType::LineDistance:
    case MType::Circumradius: case MType::Inradius: case MType::CenterDistance:
    case MType::SemiAxisA: case MType::SemiAxisB: case MType::ConicParam: return u;
    case MType::Area: case MType::Power: return u + "\xC2\xB2";
    default: return {};
    }
}

namespace detail {
// ---- testi delle equazioni (v1.25.0: casella e Formule) -------------------------------
namespace {
double tiny(double a, double b, double c) { return 1e-12 * std::max({std::abs(a), std::abs(b), std::abs(c)}); }
// "+3", "-x", "+2y": termine con il segno (primo termine senza "+")
void term(std::string& out, double k, const char* var, std::uint8_t fmt, double eps) {
    if (std::abs(k) <= eps) return;
    const bool one = var[0] && std::abs(std::abs(k) - 1) <= 1e-12;
    const std::string mag = formatNumber(std::abs(k), fmt);
    if (mag == "0") return;                                   // |k| <= 1E-09: niente "-0"
    if (k < 0) out += "-";
    else if (!out.empty()) out += "+";
    if (!one) out += mag;
    out += var;
}
} // namespace
std::string linearText(double a, double b, double c, std::uint8_t fmt) {
    // coefficienti interi primi tra loro se i dati sono razionali, altrimenti il primo
    // coefficiente non nullo vale 1
    const double first = std::abs(a) > tiny(a, b, 0) ? a : b;
    if (first == 0 || !std::isfinite(first)) return "Undefined";
    double k[3] = {a / first, b / first, c / first};
    std::int64_t n[3];
    if (ana::integerCoefficients(k, 3, n)) for (int i = 0; i < 3; ++i) k[i] = static_cast<double>(n[i]);
    std::string out;
    const double eps = tiny(k[0], k[1], k[2]);
    term(out, k[0], "x", fmt, eps);
    term(out, k[1], "y", fmt, eps);
    term(out, k[2], "", fmt, eps);
    return out + "=0";
}
std::string explicitText(double a, double b, double c, std::uint8_t fmt, double tol) {
    double m, q;
    bool isVertical;
    if (!ana::explicitForm(ana::Line{a, b, c}, m, q, isVertical)) return "Undefined";
    if (isVertical) return "x=" + formatNumber(std::abs(q) <= tol ? 0.0 : q, fmt);
    std::string out;
    const double eps = tol * std::max({1.0, std::abs(m), std::abs(q)});
    term(out, m, "x", fmt, eps);
    term(out, q, "", fmt, eps);
    return "y=" + (out.empty() ? std::string("0") : out);
}
std::string circleGeneralText(double xc, double yc, double r, std::uint8_t fmt) {
    const ana::CircleGen g = ana::general(ana::Circle{xc, yc, r});
    std::string out = "x\xC2\xB2+y\xC2\xB2";
    const double eps = 1e-12 * std::max({1.0, std::abs(g.alpha), std::abs(g.beta), std::abs(g.gamma)});
    term(out, g.alpha, "x", fmt, eps);
    term(out, g.beta, "y", fmt, eps);
    term(out, g.gamma, "", fmt, eps);
    return out + "=0";
}
std::string pointText(double x, double y, std::uint8_t fmt) { return "(" + formatNumber(x, fmt) + ", " + formatNumber(y, fmt) + ")"; }

// ---- dati analitici degli operandi -----------------------------------------------------
bool opPoint(const State& s, Id id, ana::Pt& p) {
    const Object* x = find(s, id);
    if (!x || x->kind != Kind::Point || !x->g.ok) return false;
    p = {x->g.a[0], x->g.a[1]};
    return true;
}
bool opLine(const State& s, Id id, ana::Line& l) {
    const Object* x = find(s, id);
    if (!x || !x->g.ok || !isLineLike(x->kind)) return false;
    if (x->def == Def::LineEq && x->vars.size() == 3) { l = {x->vars[0], x->vars[1], x->vars[2]}; return ana::valid(l); }
    return ana::lineThrough({x->g.a[0], x->g.a[1]}, {x->g.a[2], x->g.a[3]}, l);
}
bool opCircle(const State& s, Id id, ana::Circle& c, bool arcs) {
    const Object* x = find(s, id);
    if (!x || !x->g.ok || !(x->kind == Kind::Circle || (arcs && x->kind == Kind::Arc))) return false;
    c = {x->g.a[0], x->g.a[1], x->g.a[2]};
    return c.r > 0;
}
bool opTwoPoints(const State& s, const std::vector<Id>& ops, ana::Pt& a, ana::Pt& b) {
    if (ops.size() == 2) return opPoint(s, ops[0], a) && opPoint(s, ops[1], b);
    const Object* x = ops.size() == 1 ? find(s, ops[0]) : nullptr;
    if (!x || !x->g.ok || !(x->kind == Kind::Segment || x->kind == Kind::Vector)) return false;
    a = {x->g.a[0], x->g.a[1]};
    b = {x->g.a[2], x->g.a[3]};
    return true;
}
bool opTriangle(const State& s, const std::vector<Id>& ops, ana::Pt t[3]) {
    if (ops.size() == 3) return opPoint(s, ops[0], t[0]) && opPoint(s, ops[1], t[1]) && opPoint(s, ops[2], t[2]);
    const Object* x = ops.size() == 1 ? find(s, ops[0]) : nullptr;
    if (!x || x->kind != Kind::Polygon || x->parents.size() != 3) return false;
    for (int i = 0; i < 3; ++i) if (!opPoint(s, x->parents[static_cast<std::size_t>(i)], t[i])) return false;
    return true;
}
bool opPencil(const State& s, Id id, PencilData& p) {
    const Object* x = find(s, id);
    if (!x || !isPencil(x->def) || x->vars.empty()) return false;
    p.def = x->def;
    p.k = x->vars[0];
    if (x->def == Def::PencilLine) return opPoint(s, x->parents[0], p.p0);
    if (x->def == Def::PencilParallel) return opLine(s, x->parents[0], p.base);
    return opCircle(s, x->parents[0], p.c1, false) && opCircle(s, x->parents[1], p.c2, false);
}
bool pencilMemberText(const PencilData& p, double k, std::uint8_t fmt, std::string& text) {
    if (p.def == Def::PencilCircle) {
        ana::Circle c;
        if (!ana::pencilCircle(p.c1, p.c2, k, c)) return false;
        text = circleGeneralText(c.x, c.y, c.r, fmt);
        return true;
    }
    const ana::Line l = p.def == Def::PencilLine ? ana::pencilLine(p.p0, k) : ana::pencilParallel(p.base, k);
    if (!ana::valid(l)) return false;
    text = explicitText(l.a, l.b, l.c, fmt);
    return true;
}
bool pencilThrough(const PencilData& p, ana::Pt q, double& k) {
    if (p.def == Def::PencilLine) return ana::pencilLineK(p.p0, q, k);
    if (p.def == Def::PencilParallel) return ana::pencilParallelK(p.base, q, k);
    return ana::pencilCircleK(p.c1, p.c2, q, k);
}
const char* positionName(ana::LinePos x) noexcept {
    switch (x) {
    case ana::LinePos::Coincident: return "Coincidenti";
    case ana::LinePos::Parallel: return "Parallele";
    case ana::LinePos::Perpendicular: return "Perpendicolari";
    case ana::LinePos::Incident: return "Incidenti";
    }
    return "";
}
const char* positionName(ana::PointPos x) noexcept {
    switch (x) {
    case ana::PointPos::Inside: return "Interno";
    case ana::PointPos::On: return "Sulla circonferenza";
    case ana::PointPos::Outside: return "Esterno";
    }
    return "";
}
const char* positionName(ana::LineCirclePos x) noexcept {
    switch (x) {
    case ana::LineCirclePos::Secant: return "Secante";
    case ana::LineCirclePos::Tangent: return "Tangente";
    case ana::LineCirclePos::External: return "Esterna";
    }
    return "";
}
const char* positionName(ana::CirclesPos x) noexcept {
    switch (x) {
    case ana::CirclesPos::Coincident: return "Coincidenti";
    case ana::CirclesPos::Concentric: return "Concentriche";
    case ana::CirclesPos::External: return "Esterne";
    case ana::CirclesPos::TangentExternal: return "Tangenti esterne";
    case ana::CirclesPos::Secant: return "Secanti";
    case ana::CirclesPos::TangentInternal: return "Tangenti interne";
    case ana::CirclesPos::Internal: return "Interne";
    }
    return "";
}

// ---- coniche e luoghi (v1.25.0 parti 6-8: GA-68, GA-74, GA-80) ------------------------------
namespace cm = fx::conicmath;
bool opConic(const State& s, Id id, cm::Canonical& c) {
    const Object* x = find(s, id);
    return x && conicOf(*x, c);
}
bool opQuadric(const State& s, Id id, cm::Quadric& q) {
    const Object* x = find(s, id);
    cm::Canonical c;
    if (!x || !conicOf(*x, c)) return false;
    const cm::Canonical sc = shownConic(c);
    if (x->def == Def::ConicEq && x->vars.size() == 6) {
        q = {x->vars[0], sc.phi == c.phi ? x->vars[1] : 0.0, x->vars[2], x->vars[3], x->vars[4], x->vars[5]};
        return true;
    }
    q = cm::general(sc);
    return true;
}
cm::Canonical shownConic(cm::Canonical c) noexcept {
    const double sp = std::sin(c.phi), cp = std::cos(c.phi);
    if (std::abs(sp) <= EpsAxis && sp != 0) c.phi = cp > 0 ? 0.0 : Pi;
    else if (std::abs(cp) <= EpsAxis && std::abs(c.phi) != Pi / 2) c.phi = sp > 0 ? Pi / 2 : -Pi / 2;
    return c;
}
namespace {
bool equilateral(const cm::Canonical& c) noexcept { return c.type == cm::Type::Hyperbola && std::abs(c.a - c.b) <= 1e-9 * c.a; }
// "x²", "(x-1)²", "(y+2)²"; "x", "(x-1)" senza il quadrato
std::string shifted(const char* v, double c, double scale, std::uint8_t fmt, bool square, double tol = 1e-12) {
    std::string t = v;
    if (std::abs(c) > tol * scale) t = "(" + t + (c > 0 ? "-" : "+") + formatNumber(std::abs(c), fmt) + ")";
    return square ? t + "\xC2\xB2" : t;
}
std::string over(const std::string& t, double d, std::uint8_t fmt) {
    return std::abs(d - 1) <= 1e-12 ? t : t + "/" + formatNumber(d, fmt);
}
std::string angleText(const Options& o, double rad, std::uint8_t fmt) {
    return formatNumber(fromRadians(o, rad), fmt) + (o.angle == 0 ? "\xC2\xB0" : "");
}
} // namespace
const char* conicTypeName(const cm::Canonical& c) noexcept {
    switch (c.type) {
    case cm::Type::Ellipse: return cm::isCircle(c) ? "Circonferenza" : "Ellisse";
    case cm::Type::Parabola: return "Parabola";
    case cm::Type::Hyperbola: return equilateral(c) ? "Iperbole equilatera" : "Iperbole";
    }
    return "";
}
bool niceQuadric(const cm::Quadric& q, double k[6], double tol) {
    k[0] = q.A; k[1] = q.B; k[2] = q.C; k[3] = q.D; k[4] = q.E; k[5] = q.F;
    double big = 0;
    for (int i = 0; i < 6; ++i) { if (!std::isfinite(k[i])) return false; big = std::max(big, std::abs(k[i])); }
    if (big == 0) return false;
    double first = 0;
    for (int i = 0; i < 6; ++i) {
        if (std::abs(k[i]) <= tol * big) k[i] = 0;
        if (first == 0) first = k[i];
    }
    for (int i = 0; i < 6; ++i) k[i] /= first;
    std::int64_t n[6];
    if (ana::integerCoefficients(k, 6, n)) for (int i = 0; i < 6; ++i) k[i] = static_cast<double>(n[i]);
    return true;
}
} // namespace detail
bool equationOf(const State& s, Id id, double k[6]) {
    using namespace detail;
    const Object* o = find(s, id);
    if (!o || !o->g.ok) return false;
    cm::Quadric q;
    Curve c;
    cm::Fit f;
    const auto round = [&](double x, double y, double r) { q = {1, 0, 1, -2 * x, -2 * y, x * x + y * y - r * r}; };
    double tol = EpsShow;
    if (o->kind == Kind::Conic) { if (!opQuadric(s, id, q)) return false; }
    else if (o->kind == Kind::Locus) {
        if (!locusFit(*o, f)) return false;
        tol = LocusTol;
        if (f.kind == cm::FitKind::Line) q = {0, 0, 0, f.line.a, f.line.b, f.line.c};
        else if (f.kind == cm::FitKind::Circle) round(f.c.x, f.c.y, f.r);
        else if (f.kind == cm::FitKind::Conic) q = f.q;
        else return false;
    } else if (!curveOf(s, *o, c)) return false;
    else if (c.line) q = {0, 0, 0, c.d.y, -c.d.x, c.d.x * c.p.y - c.d.y * c.p.x};
    else round(c.c.x, c.c.y, c.r);
    return niceQuadric(q, k, tol);
}
namespace detail {
std::string quadricText(const cm::Quadric& q, std::uint8_t fmt, double tol) {
    double k[6];
    if (!niceQuadric(q, k, tol)) return "Undefined";
    static const char* const kVar[6] = {"x\xC2\xB2", "xy", "y\xC2\xB2", "x", "y", ""};
    double top = 0;
    for (double v : k) top = std::max(top, std::abs(v));
    std::string out;
    for (int i = 0; i < 6; ++i) term(out, k[i], kVar[i], fmt, 1e-12 * top);
    return out + "=0";
}
std::string conicCanonicalText(const Options& o, const cm::Canonical& c, std::uint8_t fmt, double tol) {
    if (!cm::valid(c)) return "Undefined";
    const double sc = cm::scale(c), sp = std::sin(c.phi), cp = std::cos(c.phi);
    const bool alongX = std::abs(sp) <= EpsAxis, alongY = std::abs(cp) <= EpsAxis;
    auto X = [&](bool sq) { return shifted("x", c.x, sc, fmt, sq, tol); };
    auto Y = [&](bool sq) { return shifted("y", c.y, sc, fmt, sq, tol); };
    const double a2 = c.a * c.a, b2 = c.b * c.b;
    switch (c.type) {
    case cm::Type::Ellipse:
        if (cm::isCircle(c)) return X(true) + "+" + Y(true) + "=" + formatNumber(a2, fmt);
        if (alongX) return over(X(true), a2, fmt) + "+" + over(Y(true), b2, fmt) + "=1";
        if (alongY) return over(X(true), b2, fmt) + "+" + over(Y(true), a2, fmt) + "=1";
        return over("X\xC2\xB2", a2, fmt) + "+" + over("Y\xC2\xB2", b2, fmt) + "=1, \xCF\x86=" + angleText(o, wrapPi(2 * c.phi) / 2, fmt);
    case cm::Type::Hyperbola:
        if (alongX) return over(X(true), a2, fmt) + "-" + over(Y(true), b2, fmt) + "=1";
        if (alongY) return over(Y(true), a2, fmt) + "-" + over(X(true), b2, fmt) + "=1";
        if (equilateral(c) && std::abs(std::cos(2 * c.phi)) <= EpsAxis)
            return X(false) + Y(false) + "=" + formatNumber((std::sin(2 * c.phi) > 0 ? 0.5 : -0.5) * a2, fmt);
        return over("X\xC2\xB2", a2, fmt) + "-" + over("Y\xC2\xB2", b2, fmt) + "=1, \xCF\x86=" + angleText(o, wrapPi(2 * c.phi) / 2, fmt);
    case cm::Type::Parabola: {
        if (alongX || alongY) {
            // asse verticale: y = a x² + b x + c; orizzontale: x = a y² + b y + c
            const double k = (alongY ? sp : cp) > 0 ? 1 / (2 * c.p) : -1 / (2 * c.p);
            const double h = alongY ? c.x : c.y, v = alongY ? c.y : c.x;
            std::string out;
            const double b = -2 * k * h, cc = k * h * h + v;
            const double eps = tol * std::max({std::abs(k), std::abs(b), std::abs(cc)});
            term(out, k, alongY ? "x\xC2\xB2" : "y\xC2\xB2", fmt, eps);
            term(out, b, alongY ? "x" : "y", fmt, eps);
            term(out, cc, "", fmt, eps);
            return (alongY ? "y=" : "x=") + out;
        }
        return "Y\xC2\xB2=" + formatNumber(2 * c.p, fmt) + "X, \xCF\x86=" + angleText(o, wrapPi(c.phi), fmt);
    }
    }
    return "Undefined";
}
std::string linesText(const cm::Line* l, int n, std::uint8_t fmt) {
    std::string out;
    for (int i = 0; i < n; ++i) out += (i ? "; " : "") + explicitText(l[i].a, l[i].b, l[i].c, fmt, EpsShow);
    return n > 0 ? out : std::string("Nessuna");
}
std::string pointsText(const cm::Pt* p, int n, std::uint8_t fmt) {
    std::string out;
    for (int i = 0; i < n; ++i) out += (i ? " " : "") + pointText(p[i].x, p[i].y, fmt);
    return n > 0 ? out : std::string("Nessuno");
}
std::string locusEquationText(const Options& o, const cm::Fit& f, bool general, std::uint8_t fmt) {
    switch (f.kind) {
    case cm::FitKind::Point: return "Punto " + pointText(f.c.x, f.c.y, fmt);
    case cm::FitKind::Line: return general ? linearText(f.line.a, f.line.b, f.line.c, fmt) : explicitText(f.line.a, f.line.b, f.line.c, fmt);
    case cm::FitKind::Circle: {
        if (general) return circleGeneralText(f.c.x, f.c.y, f.r, fmt);
        const double sc = scaleOf({f.c.x, f.c.y, f.r});
        return shifted("x", f.c.x, sc, fmt, true, LocusTol) + "+" + shifted("y", f.c.y, sc, fmt, true, LocusTol) + "=" + formatNumber(f.r * f.r, fmt);
    }
    case cm::FitKind::Conic: return general ? quadricText(f.q, fmt, LocusTol) : conicCanonicalText(o, f.canon, fmt, LocusTol);
    default: return "Equazione non riconosciuta";
    }
}
std::string locusTypeText(const cm::Fit& f) {
    switch (f.kind) {
    case cm::FitKind::Point: return "Punto";
    case cm::FitKind::Line: return "Retta";
    case cm::FitKind::Circle: return "Circonferenza";
    case cm::FitKind::Conic: return conicTypeName(f.canon);
    default: return "Non riconosciuto";
    }
}
const char* positionName(cm::LinePos x) noexcept {
    switch (x) {
    case cm::LinePos::Secant: return "Secante";
    case cm::LinePos::Tangent: return "Tangente";
    case cm::LinePos::External: return "Esterna";
    }
    return "";
}
const char* positionName(cm::PointPos x) noexcept {
    switch (x) {
    case cm::PointPos::Inside: return "Interno";
    case cm::PointPos::On: return "Sulla conica";
    case cm::PointPos::Outside: return "Esterno";
    }
    return "";
}
} // namespace detail

namespace {
const Object* o(const State& s, Id id) { return find(s, id); }
Kind k(const State& s, Id id) { const Object* x = find(s, id); return x ? x->kind : Kind::Count; }
bool isRoundK(Kind x) { return x == Kind::Circle || x == Kind::Arc; }
bool isSegK(Kind x) { return x == Kind::Segment || x == Kind::Vector; }
// Vertici di segmenti che formano un percorso chiuso (Area/Perimetro di "3 lati selezionati").
bool loop(const State& s, const std::vector<Id>& segs, std::vector<V2>& out) {
    if (segs.size() < 3) return false;
    std::vector<std::pair<Id, Id>> e;
    for (Id id : segs) {
        const Object* x = o(s, id);
        if (!x || x->kind != Kind::Segment || x->def != Def::TwoPoints) return false;
        e.emplace_back(x->parents[0], x->parents[1]);
    }
    std::vector<char> used(e.size(), 0);
    std::vector<Id> chain{e[0].first, e[0].second};
    used[0] = 1;
    for (std::size_t step = 1; step < e.size(); ++step) {
        bool found = false;
        for (std::size_t i = 0; i < e.size() && !found; ++i) {
            if (used[i]) continue;
            if (e[i].first == chain.back()) { chain.push_back(e[i].second); used[i] = 1; found = true; }
            else if (e[i].second == chain.back()) { chain.push_back(e[i].first); used[i] = 1; found = true; }
        }
        if (!found) return false;
    }
    if (chain.back() != chain.front()) return false;
    chain.pop_back();
    for (Id v : chain) { const Shape* g = shapeOf(s, v); if (!g) return false; out.push_back(pointOf(*g)); }
    return true;
}
bool polyVertices(const State& s, const Object& p, std::vector<V2>& out) {
    for (Id v : p.parents) { const Shape* g = shapeOf(s, v); if (!g) return false; out.push_back(pointOf(*g)); }
    return true;
}
double area(const std::vector<V2>& v) {
    double a = 0;
    for (std::size_t i = 0; i < v.size(); ++i) a += cross(v[i], v[(i + 1) % v.size()]);
    return std::abs(a) / 2;
}
// v1.36.0 (guida 3.60, 14-45): lati non vicini che si tagliano; l'area di Gauss puo' non essere quella vera.
bool selfCrossing(const std::vector<V2>& v) {
    const std::size_t n = v.size();
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = i + 2; j < n; ++j) {
            if (i == 0 && j == n - 1) continue;                    // lati vicini
            const V2 a = v[i], b = v[i + 1], c = v[j], d = v[(j + 1) % n];
            if (cross(b - a, c - a) * cross(b - a, d - a) < 0 && cross(d - c, a - c) * cross(d - c, b - c) < 0) return true;
        }
    return false;
}
double perimeter(const std::vector<V2>& v) {
    double p = 0;
    for (std::size_t i = 0; i < v.size(); ++i) p += norm(v[(i + 1) % v.size()] - v[i]);
    return p;
}
// Due vettori dei lati di un angolo: dal vertice comune se i segmenti ne hanno uno.
bool sideVectors(const State& s, Id l1, Id l2, V2& u, V2& v) {
    const Object* a = o(s, l1);
    const Object* b = o(s, l2);
    if (!a || !b || !a->g.ok || !b->g.ok) return false;
    const V2 a0 = startOf(a->g), a1 = endOf(a->g), b0 = startOf(b->g), b1 = endOf(b->g);
    u = a1 - a0;
    v = b1 - b0;
    if (a->def == Def::TwoPoints && b->def == Def::TwoPoints) {
        // lati con un vertice comune: i due vettori partono da quel vertice
        const Id pa0 = a->parents[0], pa1 = a->parents[1], pb0 = b->parents[0], pb1 = b->parents[1];
        if (pa0 == pb1) v = b0 - b1;
        else if (pa1 == pb0) u = a0 - a1;
        else if (pa1 == pb1) { u = a0 - a1; v = b0 - b1; }
    }
    return norm(u) > 0 && norm(v) > 0;
}
double angleBetween(V2 u, V2 v) { return std::atan2(std::abs(cross(u, v)), dot(u, v)); }
bool lineOf(const State& s, Id id, V2& p, V2& d) {
    const Object* x = o(s, id);
    if (!x || !x->g.ok || !isLineLike(x->kind)) return false;
    p = startOf(x->g);
    d = endOf(x->g) - p;
    return true;
}
bool roundOf(const State& s, Id id, V2& c, double& r) {
    const Object* x = o(s, id);
    if (!x || !x->g.ok || !isRoundK(x->kind)) return false;
    c = {x->g.a[0], x->g.a[1]};
    r = x->g.a[2];
    return true;
}
// Distanza con segno di un punto da una curva (incidenza).
bool signedDistance(const State& s, Id point, Id curve, double& d) {
    const Shape* p = shapeOf(s, point);
    const Object* c = o(s, curve);
    if (!p || !c || !c->g.ok) return false;
    const V2 q = pointOf(*p);
    V2 a, dv, cc;
    double r;
    if (lineOf(s, curve, a, dv)) { d = cross(dv, q - a) / norm(dv); return true; }
    if (roundOf(s, curve, cc, r)) { d = norm(q - cc) - r; return true; }
    if (c->kind == Kind::Function) { double y; if (!evalFunction(s, *c, q.x, y)) return false; d = q.y - y; return true; }
    cm::Canonical k;
    if (conicOf(*c, k)) {                                  // v1.25.0 (GA-68): negativa dentro la conica
        d = cm::distance(k, {q.x, q.y});
        if (cm::position(k, cm::Pt{q.x, q.y}) == cm::PointPos::Inside) d = -d;
        return std::isfinite(d);
    }
    return false;
}
// Trasformazione di cui `image` e' l'immagine di `src` (RotationAngle, DilationScale).
const Object* transformBetween(const State& s, Id src, Id image, Def def) {
    const Object* im = o(s, image);
    if (!im || im->def != Def::Image || im->parents[0] != src) return nullptr;
    const Object* t = o(s, im->parents[1]);
    return t && t->def == def ? t : nullptr;
}
bool tangentPair(const State& s, Id a, Id b, double aux, double& r) {
    V2 p, d, c1, c2;
    double r1, r2;
    if (lineOf(s, a, p, d) && roundOf(s, b, c1, r1)) { r = std::abs(cross(d, c1 - p)) / norm(d) - r1; return true; }
    if (lineOf(s, b, p, d) && roundOf(s, a, c1, r1)) { r = std::abs(cross(d, c1 - p)) / norm(d) - r1; return true; }
    if (roundOf(s, a, c1, r1) && roundOf(s, b, c2, r2)) {
        const double dd = norm(c2 - c1);
        r = aux == 0 ? dd - (r1 + r2) : dd - std::abs(r1 - r2);
        return true;
    }
    return false;
}
double tangencyAux(const State& s, Id a, Id b) {
    V2 c1, c2;
    double r1, r2;
    if (roundOf(s, a, c1, r1) && roundOf(s, b, c2, r2)) {
        const double dd = norm(c2 - c1);
        return std::abs(dd - (r1 + r2)) <= std::abs(dd - std::abs(r1 - r2)) ? 0 : 1;
    }
    return 0;
}
double scaleOfOps(const State& s, const std::vector<Id>& ops) {
    double sc = 1;
    for (Id id : ops) if (const Object* x = o(s, id)) if (x->g.ok) for (int i = 0; i < 5; ++i) sc = std::max(sc, std::abs(x->g.a[i]));
    return sc;
}
// Direzione di una linea o di due punti (v1.25.0: Slope ed Equation con due punti).
bool dirOf(const State& s, const std::vector<Id>& ops, V2& p, V2& d) {
    if (ops.size() == 2) {
        ana::Pt a, b;
        if (!opPoint(s, ops[0], a) || !opPoint(s, ops[1], b)) return false;
        p = {a.x, a.y};
        d = {b.x - a.x, b.y - a.y};
        return norm(d) > 0;
    }
    return !ops.empty() && lineOf(s, ops[0], p, d);
}
// v1.25.0 (GA-25...GA-63): misure della geometria analitica del piano.
bool analytic(const State& s, const MSpec& m, double v[2], int& n, bool& yes, std::string& text) {
    const auto& ops = m.ops;
    const std::uint8_t fmt = s.options.numFormat;
    ana::Pt p, q, t[3];
    ana::Line l1, l2;
    ana::Circle c1, c2;
    cm::Canonical k1;
    auto pair = [&](ana::Pt x) { v[0] = x.x; v[1] = x.y; n = 2; return true; };
    auto lineConic = [&] { return ops.size() == 2 && ((opLine(s, ops[0], l1) && opConic(s, ops[1], k1)) || (opLine(s, ops[1], l1) && opConic(s, ops[0], k1))); };
    auto circleConic = [&] {
        return ops.size() == 2 && ((opCircle(s, ops[0], c1, false) && opConic(s, ops[1], k1)) || (opCircle(s, ops[1], c1, false) && opConic(s, ops[0], k1)));
    };
    const Object* only = ops.size() == 1 ? find(s, ops[0]) : nullptr;
    const bool locus = only && only->kind == Kind::Locus;
    // (punto, altro) in un ordine qualunque: i = indice del punto
    auto pointAnd = [&](auto&& other) {
        if (ops.size() != 2) return false;
        for (std::size_t i = 0; i < 2; ++i) if (opPoint(s, ops[i], p) && other(ops[1 - i])) return true;
        return false;
    };
    switch (m.type) {
    case MType::LineDistance:
        if (pointAnd([&](Id id) { return opLine(s, id, l1); })) { v[0] = ana::pointLineDistance(p, l1); return std::isfinite(v[0]); }
        return ops.size() == 2 && opLine(s, ops[0], l1) && opLine(s, ops[1], l2) && ana::parallelDistance(l1, l2, v[0]);
    case MType::Position: {
        n = 0;
        if (ops.size() != 2) return false;
        if (opLine(s, ops[0], l1) && opLine(s, ops[1], l2)) text = positionName(ana::position(l1, l2, scaleOfOps(s, ops)));
        else if (pointAnd([&](Id id) { return opCircle(s, id, c1, false); })) text = positionName(ana::position(p, c1));
        else if ((opLine(s, ops[0], l1) && opCircle(s, ops[1], c1, false)) || (opLine(s, ops[1], l1) && opCircle(s, ops[0], c1, false)))
            text = positionName(ana::position(l1, c1));
        else if (opCircle(s, ops[0], c1, false) && opCircle(s, ops[1], c2, false)) text = positionName(ana::position(c1, c2));
        else if (pointAnd([&](Id id) { return opConic(s, id, k1); })) text = positionName(cm::position(k1, p));      // GA-68
        else if (lineConic()) text = positionName(cm::position(k1, l1));
        else return false;
        return true;
    }
    case MType::Intersections: {
        n = 0;
        if (ops.size() != 2) return false;
        ana::Pt x[4];
        int cnt = 0;
        if (opLine(s, ops[0], l1) && opLine(s, ops[1], l2)) {
            const ana::LinePos lp = ana::position(l1, l2, scaleOfOps(s, ops));
            if (lp == ana::LinePos::Coincident) { text = "Infinite"; return true; }
            if (lp != ana::LinePos::Parallel && ana::intersect(l1, l2, x[0])) cnt = 1;
        } else if ((opLine(s, ops[0], l1) && opCircle(s, ops[1], c1, false)) || (opLine(s, ops[1], l1) && opCircle(s, ops[0], c1, false))) {
            cnt = ana::intersect(l1, c1, x);
        } else if (opCircle(s, ops[0], c1, false) && opCircle(s, ops[1], c2, false)) {
            if (ana::position(c1, c2) == ana::CirclesPos::Coincident) { text = "Infinite"; return true; }
            cnt = ana::intersect(c1, c2, x);
        } else if (lineConic()) {                                                    // GA-68: lungo la retta
            const ana::Pt p0 = cm::lineFoot({k1.x, k1.y}, l1), d = cm::lineDirection(l1);
            double t[2];
            cnt = cm::intersectLine(k1, p0, d, t);
            for (int i = 0; i < cnt; ++i) x[i] = {p0.x + t[i] * d.x, p0.y + t[i] * d.y};
        } else if (circleConic()) {                                                  // sulla circonferenza
            if (cm::isCircle(k1) && ana::distance({k1.x, k1.y}, {c1.x, c1.y}) <= ana::EpsYes * scaleOfOps(s, ops) &&
                std::abs(k1.a - c1.r) <= ana::EpsYes * scaleOfOps(s, ops)) { text = "Infinite"; return true; }
            double ang[4];
            cnt = cm::intersectCircle(k1, {c1.x, c1.y}, c1.r, ang);
            for (int i = 0; i < cnt; ++i) x[i] = {c1.x + c1.r * std::cos(ang[i]), c1.y + c1.r * std::sin(ang[i])};
        } else return false;
        text = cnt == 0 ? "Nessuna" : pointsText(x, cnt, fmt);
        return true;
    }
    case MType::Midpoint:
        return opTwoPoints(s, ops, p, q) && pair(ana::midpoint(p, q));
    case MType::ImplicitEq:
        n = 0;
        if (ops.size() == 1 && opLine(s, ops[0], l1)) { text = linearText(l1.a, l1.b, l1.c, fmt); return true; }
        if (!opTwoPoints(s, ops, p, q) || !ana::lineThrough(p, q, l1)) return false;
        text = linearText(l1.a, l1.b, l1.c, fmt);
        return true;
    case MType::Bisector:
        n = 0;
        if (!opTwoPoints(s, ops, p, q) || !ana::bisector(p, q, l1)) return false;
        text = explicitText(l1.a, l1.b, l1.c, fmt);
        return true;
    case MType::Centroid: case MType::Circumcenter: case MType::Incenter: case MType::Orthocenter: {
        if (!opTriangle(s, ops, t)) return false;
        bool ok = false;
        if (m.type == MType::Centroid) ok = ana::centroid(t[0], t[1], t[2], p);
        else if (m.type == MType::Circumcenter) ok = ana::circumcenter(t[0], t[1], t[2], p);
        else if (m.type == MType::Incenter) ok = ana::incenter(t[0], t[1], t[2], p);
        else ok = ana::orthocenter(t[0], t[1], t[2], p);
        return ok && pair(p);
    }
    case MType::Circumradius:
        return opTriangle(s, ops, t) && ana::circumradius(t[0], t[1], t[2], v[0]);
    case MType::Inradius:
        return opTriangle(s, ops, t) && ana::inradius(t[0], t[1], t[2], v[0]);
    case MType::TriangleType: {
        n = 0;
        ana::TriangleKind tk;
        if (!opTriangle(s, ops, t) || !ana::classify(t[0], t[1], t[2], tk)) return false;
        text = std::string(ana::sidesName(tk.sides)) + " " + ana::anglesName(tk.angles);
        text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
        return true;
    }
    case MType::Collinear:
        if (ops.size() != 3 || !opTriangle(s, ops, t)) return false;
        n = 0;
        v[0] = ana::det(t[0], t[1], t[2]);
        yes = ana::collinear(t[0], t[1], t[2]);
        return true;
    case MType::Concyclic: {
        ana::Pt f[4];
        if (ops.size() != 4) return false;
        for (std::size_t i = 0; i < 4; ++i) if (!opPoint(s, ops[i], f[i])) return false;
        n = 0;
        yes = ana::concyclic(f);
        return true;
    }
    case MType::Center:
        if (ops.size() == 1 && opConic(s, ops[0], k1)) return k1.type != cm::Type::Parabola && pair(cm::center(k1));
        return ops.size() == 1 && opCircle(s, ops[0], c1, true) && pair(ana::Pt{c1.x, c1.y});
    case MType::GeneralEq: {
        n = 0;
        cm::Quadric qq;
        cm::Fit fit;
        if (locus) { if (!locusFit(*only, fit)) return false; text = locusEquationText(s.options, fit, true, fmt); return true; }
        if (ops.size() == 1 && opQuadric(s, ops[0], qq)) { text = quadricText(qq, fmt); return true; }
        if (ops.size() != 1 || !opCircle(s, ops[0], c1, true)) return false;
        text = circleGeneralText(c1.x, c1.y, c1.r, fmt);
        return true;
    }
    case MType::Power:
        if (!pointAnd([&](Id id) { return opCircle(s, id, c1, false); })) return false;
        v[0] = ana::power(p, c1);
        return std::isfinite(v[0]);
    case MType::CenterDistance:
        if (ops.size() != 2 || !opCircle(s, ops[0], c1, false) || !opCircle(s, ops[1], c2, false)) return false;
        v[0] = ana::distance({c1.x, c1.y}, {c2.x, c2.y});
        return std::isfinite(v[0]);
    case MType::PencilParam: {
        PencilData pd;
        if (ops.size() != 1 || !opPencil(s, ops[0], pd)) return false;
        v[0] = pd.k;
        return true;
    }
    case MType::PencilCenter: {
        PencilData pd;
        if (ops.size() != 1 || !opPencil(s, ops[0], pd) || pd.def == Def::PencilCircle) return false;
        if (pd.def == Def::PencilLine) return pair(pd.p0);
        n = 0;
        double mm, qq;
        bool vert;
        if (!ana::explicitForm(pd.base, mm, qq, vert)) return false;
        text = vert ? std::string("Improprio (verticali)") : "Improprio (m=" + formatNumber(mm, fmt) + ")";
        return true;
    }
    case MType::PencilThrough: {
        PencilData pd;
        if (!pointAnd([&](Id id) { return opPencil(s, id, pd); })) return false;
        return pencilThrough(pd, p, v[0]) && pencilMemberText(pd, v[0], fmt, text);
    }
    // ---- v1.25.0 parti 6-7 (GA-74, GA-80): una conica o un luogo
    case MType::ConicType: {
        n = 0;
        cm::Fit fit;
        if (locus) { if (!locusFit(*only, fit)) return false; text = locusTypeText(fit); return true; }
        cm::Quadric qq;
        if (!only || !opConic(s, ops[0], k1) || !opQuadric(s, ops[0], qq)) return false;
        v[0] = cm::discriminant(cm::normalizedQuadric(qq));
        text = std::string(conicTypeName(k1)) + (k1.type == cm::Type::Ellipse ? " (B\xC2\xB2-4AC<0)" : k1.type == cm::Type::Parabola ? " (B\xC2\xB2-4AC=0)" : " (B\xC2\xB2-4AC>0)");
        return true;
    }
    case MType::Vertices: case MType::Foci: {
        n = 0;
        ana::Pt f[4];
        if (!only || !opConic(s, ops[0], k1)) return false;
        k1 = shownConic(k1);
        const int cnt = m.type == MType::Vertices ? cm::vertices(k1, f) : cm::foci(k1, f);
        text = pointsText(f, cnt, fmt);
        return cnt > 0;
    }
    case MType::Directrices: case MType::Axes: case MType::Asymptotes: {
        n = 0;
        ana::Line ln[2];
        if (!only || !opConic(s, ops[0], k1)) return false;
        k1 = shownConic(k1);
        const int cnt = m.type == MType::Directrices ? cm::directrices(k1, ln) : m.type == MType::Axes ? cm::axes(k1, ln) : cm::asymptotes(k1, ln);
        text = linesText(ln, cnt, fmt);
        return cnt > 0;
    }
    case MType::SemiAxisA: case MType::SemiAxisB:
        if (!only || !opConic(s, ops[0], k1) || k1.type == cm::Type::Parabola) return false;
        v[0] = m.type == MType::SemiAxisA ? k1.a : k1.b;
        return true;
    case MType::Eccentricity:
        if (!only || !opConic(s, ops[0], k1)) return false;
        v[0] = cm::eccentricity(k1);
        return std::isfinite(v[0]);
    case MType::ConicParam:
        if (!only || !opConic(s, ops[0], k1)) return false;
        v[0] = cm::semiLatusRectum(k1);
        return std::isfinite(v[0]);
    default: return false;
    }
}
// Valore canonico di una misura (angoli in radianti): false se indefinita.
bool raw(const State& s, const MSpec& m, double v[2], int& n, bool& yes, std::string& text) {
    text.clear();
    n = 1;
    yes = false;
    const auto& ops = m.ops;
    auto sh = [&](std::size_t i) { return i < ops.size() ? shapeOf(s, ops[i]) : nullptr; };
    switch (m.type) {
    case MType::Coordinates: {
        const Shape* g = sh(0);
        if (!g || k(s, ops[0]) != Kind::Point) return false;
        v[0] = g->a[0]; v[1] = g->a[1]; n = 2;
        return true;
    }
    case MType::Distance: {
        if (ops.size() == 2) {
            const Shape* a = sh(0);
            const Shape* b = sh(1);
            if (!a || !b) return false;
            v[0] = norm(pointOf(*b) - pointOf(*a));
            return true;
        }
        V2 p, d;
        if (!lineOf(s, ops[0], p, d) || !isSegK(k(s, ops[0]))) return false;
        v[0] = norm(d);
        return true;
    }
    case MType::Slope: case MType::Direction: case MType::Components: {
        V2 p, d;
        if (!dirOf(s, ops, p, d)) return false;
        if (m.type == MType::Components) { v[0] = d.x; v[1] = d.y; n = 2; return true; }
        if (m.type == MType::Direction) { v[0] = angleOf(d); return true; }
        if (std::abs(d.x) <= 1e-15 * std::abs(d.y)) return false;     // verticale: pendenza indefinita
        v[0] = d.y / d.x;
        return true;
    }
    case MType::Radius: case MType::Circumference: {
        V2 c;
        double r;
        if (!roundOf(s, ops[0], c, r)) return false;
        const Object* x = o(s, ops[0]);
        v[0] = m.type == MType::Radius ? r : (x->kind == Kind::Circle ? TwoPi * r : std::abs(x->g.a[4]) * r);
        return true;
    }
    case MType::Area: case MType::Perimeter: {
        std::vector<V2> pts;
        if (ops.size() == 1) {
            const Object* x = o(s, ops[0]);
            if (!x || !x->g.ok) return false;
            if (x->kind == Kind::Circle) { v[0] = m.type == MType::Area ? Pi * x->g.a[2] * x->g.a[2] : TwoPi * x->g.a[2]; return true; }
            cm::Canonical c;                                      // v1.25.0 (GA-74): area dell'ellisse
            if (x->kind == Kind::Conic) return m.type == MType::Area && conicOf(*x, c) && cm::area(c, v[0]);
            if (x->kind != Kind::Polygon || !polyVertices(s, *x, pts)) return false;
        } else if (ops.size() == 3 && k(s, ops[0]) == Kind::Point) {
            ana::Pt t[3];                                         // v1.25.0 (GA-49, GA-50): tre punti
            if (!opTriangle(s, ops, t)) return false;
            for (const auto& q : t) pts.push_back(V2{q.x, q.y});
        } else if (!loop(s, ops, pts)) return false;
        v[0] = m.type == MType::Area ? area(pts) : perimeter(pts);
        return true;
    }
    case MType::Angle: case MType::Supplementary: {
        double a;
        if (ops.size() == 3) {
            const Shape* p0 = sh(0);
            const Shape* p1 = sh(1);
            const Shape* p2 = sh(2);
            if (!p0 || !p1 || !p2) return false;
            const V2 u = pointOf(*p0) - pointOf(*p1), w = pointOf(*p2) - pointOf(*p1);
            if (!(norm(u) > 0) || !(norm(w) > 0)) return false;
            a = angleBetween(u, w);
        } else {
            V2 u, w;
            if (ops.size() != 2 || !sideVectors(s, ops[0], ops[1], u, w)) return false;
            a = angleBetween(u, w);
        }
        v[0] = m.type == MType::Angle ? a : Pi - a;
        return true;
    }
    case MType::Incidence: {
        if (ops.size() != 2) return false;
        const bool firstPoint = k(s, ops[0]) == Kind::Point;
        double d;
        if (!signedDistance(s, firstPoint ? ops[0] : ops[1], firstPoint ? ops[1] : ops[0], d)) return false;
        v[0] = d; n = 0;
        yes = std::abs(d) <= EpsYesNo * scaleOfOps(s, ops);
        return true;
    }
    case MType::Tangency: {
        double r;
        if (ops.size() != 2 || !tangentPair(s, ops[0], ops[1], tangencyAux(s, ops[0], ops[1]), r)) return false;
        v[0] = r; n = 0;
        yes = std::abs(r) <= EpsYesNo * scaleOfOps(s, ops);
        return true;
    }
    case MType::Congruence: {
        V2 p, d1, d2;
        if (ops.size() != 2 || !lineOf(s, ops[0], p, d1) || !lineOf(s, ops[1], p, d2)) return false;
        v[0] = norm(d1) - norm(d2); n = 0;
        yes = std::abs(v[0]) <= EpsYesNo * scaleOfOps(s, ops);
        return true;
    }
    case MType::RotationAngle: case MType::DilationScale: {
        if (ops.size() != 2) return false;
        const Def d = m.type == MType::RotationAngle ? Def::Rotate : Def::Dilate;
        const Object* t = transformBetween(s, ops[0], ops[1], d);
        if (!t) t = transformBetween(s, ops[1], ops[0], d);
        if (!t) return false;
        v[0] = t->vars[0];
        return true;
    }
    case MType::Equation: case MType::Label: case MType::Expression:
        n = 0;
        return true;
    default: return analytic(s, m, v, n, yes, text);
    }
}
bool isAngle(MType t) { return t == MType::Angle || t == MType::Supplementary || t == MType::Direction || t == MType::RotationAngle; }
} // namespace

std::vector<MSpec> available(const State& s, const std::vector<Id>& sel) {
    std::vector<MSpec> out;
    auto add = [&](MType t, std::vector<Id> ops) { out.push_back(MSpec{t, std::move(ops)}); };
    std::vector<Id> pts, lines, rounds, polys, funcs, others;
    for (Id id : sel) {
        switch (k(s, id)) {
        case Kind::Point: pts.push_back(id); break;
        case Kind::Segment: case Kind::Line: case Kind::Ray: case Kind::Vector: lines.push_back(id); break;
        case Kind::Circle: case Kind::Arc: rounds.push_back(id); break;
        case Kind::Polygon: polys.push_back(id); break;
        case Kind::Function: funcs.push_back(id); break;
        default: others.push_back(id); break;
        }
    }
    const std::size_t n = sel.size();
    if (n == 1) {
        const Id id = sel[0];
        switch (k(s, id)) {
        case Kind::Point: add(MType::Coordinates, {id}); break;
        case Kind::Segment: add(MType::Distance, {id}); add(MType::Slope, {id}); add(MType::Direction, {id}); add(MType::Equation, {id}); break;
        case Kind::Vector: add(MType::Distance, {id}); add(MType::Components, {id}); add(MType::Slope, {id}); add(MType::Direction, {id}); add(MType::Equation, {id}); break;
        case Kind::Line: case Kind::Ray: add(MType::Slope, {id}); add(MType::Direction, {id}); add(MType::Equation, {id}); break;
        case Kind::Circle: add(MType::Radius, {id}); add(MType::Circumference, {id}); add(MType::Area, {id}); add(MType::Equation, {id}); break;
        case Kind::Arc: add(MType::Radius, {id}); add(MType::Circumference, {id}); add(MType::Equation, {id}); break;
        case Kind::Polygon: add(MType::Area, {id}); add(MType::Perimeter, {id}); break;
        case Kind::Function: add(MType::Equation, {id}); break;
        case Kind::Expression: add(MType::Expression, {id}); break;
        case Kind::Conic: {
            // v1.25.0 (GA-74): le voci che hanno senso per il tipo attuale (tutte se indefinita)
            cm::Canonical c;
            const bool def = conicOf(*o(s, id), c);
            const bool par = def && c.type == cm::Type::Parabola;
            for (MType t : {MType::Equation, MType::GeneralEq, MType::ConicType}) add(t, {id});
            if (!par) add(MType::Center, {id});
            add(MType::Vertices, {id});
            add(MType::Foci, {id});
            if (!def || !cm::isCircle(c)) add(MType::Directrices, {id});
            add(MType::Axes, {id});
            if (!par) { add(MType::SemiAxisA, {id}); add(MType::SemiAxisB, {id}); }
            add(MType::Eccentricity, {id});
            if (!def || c.type == cm::Type::Hyperbola) add(MType::Asymptotes, {id});
            add(MType::ConicParam, {id});
            if (!def || c.type == cm::Type::Ellipse) add(MType::Area, {id});
            break;
        }
        case Kind::Locus: for (MType t : {MType::Equation, MType::GeneralEq, MType::ConicType}) add(t, {id}); break;   // GA-80
        default: break;
        }
        if (k(s, id) != Kind::Function && k(s, id) != Kind::Expression && k(s, id) != Kind::Transform && k(s, id) != Kind::Count) add(MType::Label, {id});
        // v1.25.0: in coda, per non spostare le voci di prima
        const Object* x = o(s, id);
        switch (k(s, id)) {
        case Kind::Segment: add(MType::Midpoint, {id}); add(MType::ImplicitEq, {id}); add(MType::Bisector, {id}); break;
        case Kind::Vector: case Kind::Line: case Kind::Ray: add(MType::ImplicitEq, {id}); break;
        case Kind::Circle: case Kind::Arc: add(MType::Center, {id}); add(MType::GeneralEq, {id}); break;
        case Kind::Polygon:
            if (x->parents.size() == 3)
                for (MType t : {MType::Centroid, MType::Circumcenter, MType::Incenter, MType::Orthocenter, MType::Circumradius, MType::Inradius, MType::TriangleType})
                    add(t, {id});
            break;
        default: break;
        }
        if (x && isPencil(x->def)) {
            add(MType::PencilParam, {id});
            if (x->def != Def::PencilCircle) add(MType::PencilCenter, {id});
        }
        return out;
    }
    if (n == pts.size()) {
        if (n == 2) {
            add(MType::Distance, sel);
            for (Def d : {Def::Rotate, Def::Dilate})
                if (transformBetween(s, sel[0], sel[1], d) || transformBetween(s, sel[1], sel[0], d))
                    add(d == Def::Rotate ? MType::RotationAngle : MType::DilationScale, sel);
            for (MType t : {MType::Slope, MType::Equation, MType::Midpoint, MType::ImplicitEq, MType::Bisector}) add(t, sel);
        } else if (n == 3) {
            add(MType::Angle, sel);
            for (MType t : {MType::Area, MType::Perimeter, MType::Collinear, MType::Centroid, MType::Circumcenter, MType::Incenter, MType::Orthocenter,
                            MType::Circumradius, MType::Inradius, MType::TriangleType})
                add(t, sel);
        } else if (n == 4) add(MType::Concyclic, sel);
        return out;
    }
    auto isCircle = [&](Id id) { return k(s, id) == Kind::Circle; };
    auto isPencilOp = [&](Id id) { const Object* x = o(s, id); return x && isPencil(x->def); };
    if (n == 2 && lines.size() == 2) {
        add(MType::Angle, sel);
        add(MType::Supplementary, sel);
        if (isSegK(k(s, sel[0])) && isSegK(k(s, sel[1]))) add(MType::Congruence, sel);
        for (MType t : {MType::Position, MType::Intersections, MType::LineDistance}) add(t, sel);
        return out;
    }
    // v1.25.0 (GA-68): punto, linea o circonferenza con una conica
    if (n == 2 && others.size() == 1 && k(s, others[0]) == Kind::Conic) {
        if (pts.size() == 1) { add(MType::Incidence, sel); add(MType::Position, sel); }
        else if (lines.size() == 1) { add(MType::Position, sel); add(MType::Intersections, sel); }
        else if (rounds.size() == 1 && isCircle(rounds[0])) add(MType::Intersections, sel);
        return out;
    }
    if (n == 2 && pts.size() == 1 && (lines.size() + rounds.size() + funcs.size()) == 1) {
        add(MType::Incidence, sel);
        const Id other = sel[0] == pts[0] ? sel[1] : sel[0];
        if (!lines.empty()) add(MType::LineDistance, sel);
        if (isCircle(other)) { add(MType::Position, sel); add(MType::Power, sel); }
        if (isPencilOp(other)) add(MType::PencilThrough, sel);
        return out;
    }
    if (n == 2 && ((lines.size() == 1 && rounds.size() == 1) || rounds.size() == 2)) {
        add(MType::Tangency, sel);
        const bool circles = (lines.size() == 1 && isCircle(rounds[0])) || (rounds.size() == 2 && isCircle(rounds[0]) && isCircle(rounds[1]));
        if (circles) { add(MType::Position, sel); add(MType::Intersections, sel); }
        if (circles && rounds.size() == 2) add(MType::CenterDistance, sel);
        return out;
    }
    if (n >= 3 && lines.size() == n) {
        std::vector<V2> v;
        if (loop(s, sel, v)) { add(MType::Area, sel); add(MType::Perimeter, sel); }
    }
    return out;
}

Measurement measure(const State& s, const MSpec& m) {
    Measurement r;
    double v[2]{};
    int n = 0;
    bool yes = false;
    std::string text;
    r.ok = raw(s, m, v, n, yes, text);
    if (!r.ok) return r;
    r.count = n;
    r.yesNo = yesNoType(m.type);
    r.yes = yes;
    if (m.type >= MType::LineDistance) r.text = text;          // v1.25.0: testi delle misure analitiche
    r.v[0] = isAngle(m.type) && m.type != MType::DilationScale ? fromRadians(s.options, v[0]) : v[0];
    r.v[1] = v[1];
    const Object* first = m.ops.empty() ? nullptr : find(s, m.ops[0]);
    if (m.type == MType::Label) {
        if (!first) { r.ok = false; return r; }
        r.text = first->label;
    } else if (m.type == MType::Expression) {
        if (!first) { r.ok = false; return r; }
        r.text = first->text;
        // valore: @n sostituiti dai valori delle misure incollate
        std::string expr;
        const std::string& f = first->text;
        for (std::size_t i = 0; i < f.size(); ++i) {
            if (f[i] != '@') { expr += f[i]; continue; }
            std::size_t j = i + 1;
            unsigned num = 0;
            while (j < f.size() && std::isdigit(static_cast<unsigned char>(f[j]))) num = num * 10 + static_cast<unsigned>(f[j++] - '0');
            int comp = 0;
            if (j < f.size() && (f[j] == 'X' || f[j] == 'Y')) { comp = f[j] == 'X' ? 1 : 2; ++j; }
            const Object* mo = nullptr;
            for (Id p : first->parents) if (const Object* x = find(s, p)) if (x->seq == num) mo = x;
            if (!mo) { r.ok = false; return r; }
            const Measurement mv = measure(s, MSpec{static_cast<MType>(mo->flag), mo->parents});
            if (!mv.ok || mv.count == 0) { r.ok = false; return r; }
            char b[40];
            std::snprintf(b, sizeof b, "(%.17g)", comp == 2 && mv.count == 2 ? mv.v[1] : mv.v[0]);
            expr += b;
            i = j - 1;
        }
        try {
            r.v[0] = evaluateReal(*parseExpression(expr), EvalContext{});
            r.count = std::isfinite(r.v[0]) ? 1 : 0;
            r.ok = r.count == 1;
        } catch (const std::bad_alloc&) {
            throw;
        } catch (const std::exception&) {
            r.ok = false;
        }
    } else if (m.type == MType::Equation) {
        if (!first || !first->g.ok) { r.ok = false; return r; }
        const std::uint8_t fmt = s.options.numFormat;
        auto num = [&](double x) { return formatNumber(x, fmt); };
        auto signed_ = [&](double x) { return std::string(x < 0 ? "-" : "+") + num(std::abs(x)); };
        const auto& a = first->g.a;
        V2 p0, d0;
        if (m.ops.size() == 2 && dirOf(s, m.ops, p0, d0)) {
            // v1.25.0 (GA-46): retta per due punti, nella stessa forma della retta
            const double mm = d0.y / d0.x;
            if (std::abs(d0.x) <= 1e-15 * std::abs(d0.y)) r.text = "x=" + num(p0.x);
            else r.text = "y=" + num(mm) + "x" + signed_(p0.y - mm * p0.x);
        } else if (m.ops.size() == 2) {
            r.ok = false;
        } else if (isLineLike(first->kind)) {
            const double dx = a[2] - a[0], dy = a[3] - a[1];
            if (std::abs(dx) <= 1e-15 * std::abs(dy)) r.text = "x=" + num(a[0]);
            else { const double mm = dy / dx; r.text = "y=" + num(mm) + "x" + signed_(a[1] - mm * a[0]); }
        } else if (isRoundK(first->kind)) {
            auto square = [&](const char* v, double c) { return c == 0 ? std::string(v) + "\xC2\xB2" : "(" + std::string(v) + signed_(-c) + ")\xC2\xB2"; };
            r.text = square("x", a[0]) + "+" + square("y", a[1]) + "=" + num(a[2] * a[2]);
        } else if (first->kind == Kind::Function) {
            r.text = "y=" + first->text;
        } else if (first->kind == Kind::Conic) {               // v1.25.0 (GA-74): forma canonica
            cm::Canonical c;
            if (!conicOf(*first, c)) { r.ok = false; return r; }
            r.text = conicCanonicalText(s.options, c, fmt);
        } else if (first->kind == Kind::Locus) {               // v1.25.0 (GA-80): luogo riconosciuto
            cm::Fit f;
            if (!locusFit(*first, f)) { r.ok = false; return r; }
            r.text = locusEquationText(s.options, f, false, fmt);
        } else r.ok = false;
    }
    return r;
}

std::string formatNumber(double v, std::uint8_t fmt) {
    if (!std::isfinite(v)) return "Undefined";
    if (std::abs(v) < 1e-300) v = 0;
    char b[48];
    const double rv = std::round(v);
    // interi senza decimali (a meno dell'arrotondamento dei calcoli: 1e-9 relativo)
    if (std::abs(v) < 1e10 && std::abs(v - rv) <= 1e-9 * std::max(1.0, std::abs(v))) { std::snprintf(b, sizeof b, "%.0f", rv == 0 ? 0.0 : rv); return b; }
    if (fmt <= 9) {
        std::snprintf(b, sizeof b, "%.*f", static_cast<int>(fmt), v);
        std::string out = b;
        if (out == "-0" || out.find_first_not_of("-0.") == std::string::npos) { if (out[0] == '-') out.erase(0, 1); }
        return out;
    }
    if (fmt >= FmtSci1 && fmt < FmtNorm) { std::snprintf(b, sizeof b, "%.*E", static_cast<int>(fmt - FmtSci1), v); return b; }
    std::snprintf(b, sizeof b, "%.10G", v);
    return b;
}
namespace {
bool crossedArea(const State& s, const MSpec& m) {
    if (m.type != MType::Area || m.ops.empty()) return false;
    std::vector<V2> pts;
    if (m.ops.size() == 1) {
        const Object* x = o(s, m.ops[0]);
        return x && x->kind == Kind::Polygon && polyVertices(s, *x, pts) && selfCrossing(pts);
    }
    return k(s, m.ops[0]) != Kind::Point && loop(s, m.ops, pts) && selfCrossing(pts);
}
} // namespace
std::string measureValueText(const State& s, const MSpec& m, std::uint8_t fmt) {
    const Measurement r = measure(s, m);
    if (!r.ok) return "Undefined";
    if (r.yesNo) return r.yes ? "S\xC3\xAC" : "No";
    if ((textType(m.type) && m.type != MType::Expression) || r.count == 0) return r.text;   // l'espressione mostra il valore
    if (m.type == MType::PencilThrough) return formatNumber(r.v[0], fmt) + " (" + r.text + ")";
    if (r.count == 2) return "(" + formatNumber(r.v[0], fmt) + ", " + formatNumber(r.v[1], fmt) + ")";
    std::string t = formatNumber(r.v[0], fmt);
    if (isAngle(m.type) && s.options.angle == 0) t += "\xC2\xB0";
    if (crossedArea(s, m)) t = "**" + t;                           // v1.36.0 (14-45)
    return t;
}
namespace {
// v1.36.0 (14-54): un'espressione di sole aree mostra i nomi delle figure, "ΔABC+ΔDEF=8".
std::string areaNames(const State& s, const Object& p) {
    std::string out;
    for (std::size_t i = 0; i < p.text.size();) {
        if (p.text[i] != '@') { out += p.text[i++]; continue; }
        std::size_t j = i + 1;
        unsigned n = 0;
        while (j < p.text.size() && std::isdigit(static_cast<unsigned char>(p.text[j])) && n < 100000) n = n * 10 + static_cast<unsigned>(p.text[j++] - '0');
        const Object* ref = nullptr;
        for (Id id : p.parents) if (const Object* q = o(s, id)) if (q->kind == Kind::Measure && q->seq == n) ref = q;
        if (!ref || static_cast<MType>(ref->flag) != MType::Area || ref->parents.size() != 1) return p.text;
        const std::string name = shortName(s, ref->parents[0]);
        if (name.empty()) return p.text;
        const Object* fig = o(s, ref->parents[0]);
        out += (fig && fig->kind == Kind::Polygon && fig->parents.size() == 3 ? "\xCE\x94" : "") + name;
        i = j;
    }
    return out;
}
} // namespace
std::string measureText(const State& s, const Object& p) {
    if (p.kind == Kind::Text) return p.text;
    const std::uint8_t fmt = p.fmt == 0xFF ? s.options.numFormat : p.fmt;
    if (p.kind == Kind::Expression) {
        const Measurement r = measure(s, MSpec{MType::Expression, {p.id}});
        return areaNames(s, p) + "=" + (r.ok ? formatNumber(r.v[0], fmt) : std::string("Undefined"));
    }
    if (p.kind != Kind::Measure) return p.label;
    const MType t = static_cast<MType>(p.flag);
    const std::string value = measureValueText(s, MSpec{t, p.parents}, fmt);
    // v1.25.0: le equazioni da sole, posizione/tipo/intersezioni come "etichetta: testo"
    if (t == MType::ImplicitEq || t == MType::Bisector || t == MType::GeneralEq) return value;
    if (textType(t) && t != MType::Equation) return p.label + ": " + value;
    return p.label + "=" + value + unitText(s, t);
}

// ---- blocchi ----------------------------------------------------------------------------
std::size_t residualCount(const Lock& l) noexcept { return pairType(l.m.type) ? 2 : 1; }
double residual(const State& s, const Lock& l, std::size_t i) noexcept {
    double v[2]{};
    int n = 0;
    bool yes = false;
    std::string text;
    try {
        if (l.m.type == MType::Tangency) {
            double r;
            if (l.m.ops.size() != 2 || !tangentPair(s, l.m.ops[0], l.m.ops[1], l.aux, r)) return 0;
            return r;
        }
        if (!raw(s, l.m, v, n, yes, text)) return 0;    // indefinita: il blocco non agisce
    } catch (...) {
        return 0;
    }
    switch (l.m.type) {
    case MType::Slope: {
        V2 p, d;
        if (!dirOf(s, l.m.ops, p, d)) return 0;
        return (d.x * l.v[0] - d.y) / (std::sqrt(1 + l.v[0] * l.v[0]) * norm(d));
    }
    case MType::Direction: return wrapPi(v[0] - l.v[0]);
    case MType::Incidence: case MType::Congruence: return v[0];
    default: return v[i] - l.v[i];
    }
}
bool isLocked(const State& s, const MSpec& m) noexcept {
    for (const auto& l : s.locks) if (l.m == m) return true;
    return false;
}
namespace {
std::vector<std::vector<double>> snapVars(const State& s) {
    std::vector<std::vector<double>> v;
    v.reserve(s.objects.size());
    for (const auto& x : s.objects) v.push_back(x.vars);
    return v;
}
void restoreVars(State& s, const std::vector<std::vector<double>>& v) {
    for (std::size_t i = 0; i < s.objects.size() && i < v.size(); ++i) s.objects[i].vars = v[i];
    recompute(s);
}
void checkSpec(const State& s, const MSpec& m) {
    if (m.ops.empty()) fail("Argument ERROR: misura senza oggetti");
    for (Id id : m.ops) if (!find(s, id)) fail("Argument ERROR: oggetto inesistente");
    bool ok = false;
    for (const auto& a : available(s, m.ops)) ok = ok || a == m;
    if (!ok) fail("Argument ERROR: misura non disponibile per la selezione");
}
// Aggiunge (o sostituisce) il blocco e risolve; con un errore tutto torna com'era.
void applyLock(State& s, const Lock& l) {
    const auto vars = snapVars(s);
    const auto locks = s.locks;
    putLock(s, l);
    if (!solve(s, {})) {
        s.locks = locks;
        restoreVars(s, vars);
        fail("Math ERROR: vincoli incompatibili");
    }
}
} // namespace
void setValue(State& s, const MSpec& m, double v0, double v1, const std::string& text) {
    checkSpec(s, m);
    Object& first = s.objects[at(s, m.ops[0])];
    switch (m.type) {
    case MType::Label:
        if (text.size() > MaxLabel) fail("Argument ERROR: al piu' 14 caratteri");
        first.label = text;
        first.showLabel = !text.empty();
        return;
    case MType::Expression: {
        if (text.empty() || text.size() > MaxFormula) fail("Argument ERROR: espressione");
        // stessa verifica dei riferimenti @n di addExpression
        const double x = first.vars[0], y = first.vars[1];
        State t = s;
        const Id id = addExpression(t, x, y, text);
        Object& o = s.objects[at(s, m.ops[0])];
        const Object* made = find(t, id);
        if (!made) fail("Argument ERROR: espressione");
        o.text = text;
        o.parents = made->parents;
        recompute(s, {o.id});
        return;
    }
    case MType::RotationAngle: case MType::DilationScale: {
        const Def d = m.type == MType::RotationAngle ? Def::Rotate : Def::Dilate;
        const Object* t = transformBetween(s, m.ops[0], m.ops[1], d);
        if (!t) t = transformBetween(s, m.ops[1], m.ops[0], d);
        if (!t) fail("Argument ERROR: misura non disponibile");
        if (!std::isfinite(v0)) fail("Math ERROR: valore");
        const double val = d == Def::Rotate ? toRadians(s.options, v0) : v0;
        if (d == Def::Dilate && !(std::abs(val) >= MinDilation && std::abs(val) <= MaxDilation)) fail("Argument ERROR: fattore con 0.1 <= |k| <= 10");
        // il parametro cambia le immagini: i blocchi vanno risolti di nuovo (trovato da fuzz_geometry)
        const auto vars = snapVars(s);
        Object& tm = s.objects[at(s, t->id)];
        tm.vars[0] = val;
        recompute(s, {tm.id});
        if (!solve(s, {})) {
            restoreVars(s, vars);
            fail("Math ERROR: vincoli incompatibili");
        }
        return;
    }
    default: break;
    }
    if (!lockable(m.type)) fail("Argument ERROR: misura non modificabile");
    if (m.type == MType::Incidence || m.type == MType::Tangency || m.type == MType::Congruence) { lock(s, m); return; }
    applyLock(s, prepareValue(s, m, v0, v1));
}
Lock prepareValue(const State& s, const MSpec& m, double v0, double v1) {
    checkSpec(s, m);
    if (!lockable(m.type) || m.type == MType::Incidence || m.type == MType::Tangency || m.type == MType::Congruence) fail("Argument ERROR: misura non modificabile");
    if (!std::isfinite(v0) || !std::isfinite(v1) || std::abs(v0) >= 1e100 || std::abs(v1) >= 1e100) fail("Math ERROR: valore");
    Lock l;
    l.m = m;
    l.v[0] = isAngle(m.type) ? toRadians(s.options, v0) : v0;
    l.v[1] = v1;
    if ((m.type == MType::Distance || m.type == MType::Radius || m.type == MType::Circumference || m.type == MType::Area) && !(l.v[0] > 0))
        fail("Math ERROR: valore non positivo");
    if ((m.type == MType::Angle || m.type == MType::Supplementary) && !(l.v[0] >= 0 && l.v[0] <= Pi)) fail("Math ERROR: angolo da 0 a 180");
    if ((m.type == MType::Circumradius || m.type == MType::Inradius) && !(l.v[0] > 0)) fail("Math ERROR: valore non positivo");
    if ((m.type == MType::LineDistance || m.type == MType::CenterDistance || m.type == MType::Eccentricity) && !(l.v[0] >= 0)) fail("Math ERROR: valore negativo");
    if ((m.type == MType::SemiAxisA || m.type == MType::SemiAxisB || m.type == MType::ConicParam) && !(l.v[0] > 0)) fail("Math ERROR: valore non positivo");
    if (s.locks.size() >= MaxLocks && !isLocked(s, m)) fail("Memory ERROR: oltre 64 blocchi");
    return l;
}
double resizeFirst(State& s, const MSpec& m, double value) {
    if ((m.type != MType::Distance && m.type != MType::Circumference) || m.ops.size() != 1) return 1;
    for (const Lock& l : s.locks)
        switch (l.m.type) {
        case MType::Slope: case MType::Direction: case MType::Angle: case MType::Supplementary:
        case MType::Incidence: case MType::Tangency: case MType::Congruence: break;       // non dipendono dalla scala
        default: return 1;
        }
    for (const Object& x : s.objects)
        if (x.kind == Kind::Function || x.def == Def::LineEq || x.def == Def::CircleEq || x.def == Def::ConicEq || x.def == Def::PencilParallel || x.def == Def::PencilCircle) return 1;
    const Measurement now = measure(s, m);
    if (!now.ok || now.count != 1 || !(now.v[0] > 0) || !(value > 0)) return 1;
    const double f = value / now.v[0], scale = s.view.scale / f;
    if (!std::isfinite(f) || std::abs(f - 1) < 1e-12 || !(scale >= MinScale && scale <= MaxScale)) return 1;
    std::vector<std::pair<Id, V2>> on;                               // punti legati: dove devono finire
    for (const Object& x : s.objects) if (x.def == Def::On && x.g.ok) on.emplace_back(x.id, f * pointOf(x.g));
    for (Object& x : s.objects) {
        // coordinate e lunghezze: gli altri parametri (angoli, rapporti, pendenze) non cambiano
        const bool position = x.kind == Kind::Text || x.kind == Kind::Measure || x.kind == Kind::Expression;
        if (position || x.def == Def::Free || x.def == Def::Translate || x.def == Def::RectVertex || x.def == Def::IsoApex)
            for (double& w : x.vars) w *= f;
    }
    s.view.cx *= f;
    s.view.cy *= f;
    s.view.scale = scale;
    recompute(s);
    // il parametro di una retta con la direzione unitaria (bisettrice, tangente...) e' una lunghezza
    for (const auto& [id, p] : on) {
        Object* x = find(s, id);
        double t, px, py;
        if (!x || (x->g.ok && norm(pointOf(x->g) - p) * s.view.scale < 1e-9) || !project(s, x->parents[0], p.x, p.y, t, px, py)) continue;
        x->vars[0] = t;
        recompute(s, {id});
    }
    return f;
}
Lock prepareLock(const State& s, const MSpec& m) {
    checkSpec(s, m);
    if (!lockable(m.type)) fail("Argument ERROR: misura non bloccabile");
    if (s.locks.size() >= MaxLocks && !isLocked(s, m)) fail("Memory ERROR: oltre 64 blocchi");
    Lock l;
    l.m = m;
    double v[2]{};
    int n = 0;
    bool yes = false;
    std::string text;
    if (!raw(s, m, v, n, yes, text)) fail("Math ERROR: misura indefinita");
    l.v[0] = v[0];
    l.v[1] = v[1];
    if (m.type == MType::Incidence || m.type == MType::Congruence) l.v[0] = l.v[1] = 0;
    if (m.type == MType::Tangency) { l.v[0] = 0; l.aux = tangencyAux(s, m.ops[0], m.ops[1]); }
    return l;
}
void putLock(State& s, const Lock& l) {
    s.locks.erase(std::remove_if(s.locks.begin(), s.locks.end(), [&](const Lock& x) { return x.m == l.m; }), s.locks.end());
    // coordinate di un punto libero: il punto va subito al valore
    if (l.m.type == MType::Coordinates) {
        Object* p = find(s, l.m.ops[0]);
        if (p && p->def == Def::Free) { p->vars = {l.v[0], l.v[1]}; recompute(s, {p->id}); }
    }
    s.locks.push_back(l);
}
void lock(State& s, const MSpec& m) { applyLock(s, prepareLock(s, m)); }
void unlock(State& s, const MSpec& m) {
    s.locks.erase(std::remove_if(s.locks.begin(), s.locks.end(), [&](const Lock& x) { return x.m == m; }), s.locks.end());
}

// ---- risolutore ------------------------------------------------------------------------
SolveTask::SolveTask(State& s, std::vector<Id> pinned) : s_(s) {
    // scalari liberi antenati degli operandi dei blocchi
    std::vector<char> anc(s.objects.size(), 0);
    for (const auto& l : s.locks) for (Id id : l.m.ops) { const int i = indexOf(s, id); if (i >= 0) anc[static_cast<std::size_t>(i)] = 1; }
    for (std::size_t i = s.objects.size(); i-- > 0;) {
        if (!anc[i]) continue;
        for (Id p : s.objects[i].parents) { const int j = indexOf(s, p); if (j >= 0) anc[static_cast<std::size_t>(j)] = 1; }
    }
    auto locked = [&](Id id) {
        for (const auto& l : s.locks) if (l.m.type == MType::Coordinates && l.m.ops[0] == id && find(s, id)->def == Def::Free) return true;
        return false;
    };
    for (std::size_t i = 0; i < s.objects.size(); ++i) {
        if (!anc[i]) continue;
        const Object& o = s.objects[i];
        if (o.def == Def::Free && locked(o.id)) continue;
        const bool pin = std::find(pinned.begin(), pinned.end(), o.id) != pinned.end();
        for (std::size_t k = 0; k < o.vars.size(); ++k)
            if (solverVar(o, k)) { vars_.push_back(Var{i, k, pin ? 1e4 : 1.0}); start_.push_back(o.vars[k]); }
    }
}
void SolveTask::setVar(std::size_t j, double v) {
    Object& o = s_.objects[vars_[j].obj];
    o.vars[vars_[j].k] = v;
    recompute(s_, {o.id});
}
double SolveTask::eval(std::vector<double>& r) {
    r.clear();
    double worst = 0;
    for (const auto& l : s_.locks) {
        const double sc = std::max({1.0, std::abs(l.v[0]), std::abs(l.v[1])});
        for (std::size_t i = 0; i < residualCount(l); ++i) {
            const double x = residual(s_, l, i) / sc;
            r.push_back(std::isfinite(x) ? x : 1e30);
            worst = std::max(worst, std::abs(r.back()));
        }
    }
    return worst;
}
bool SolveTask::step(step::Budget& budget) {
    if (ok_ || failed_) return true;
    const std::size_t n = vars_.size();
    std::vector<double> r, rj;
    for (;;) {
        const double worst = eval(r);
        budget.consume(1);
        if (worst <= EpsSolve) { ok_ = true; return true; }
        if (n == 0 || iter_ >= 60) { failed_ = true; cancelled(); return true; }
        ++iter_;
        const std::size_t m = r.size();
        // Jacobiana per differenze centrali (v1.25.0): errore ~1E-12 invece di ~1E-07 delle
        // differenze in avanti, che lasciava rumore nei dati che non devono cambiare (l'asse di
        // una conica scritta per semiasse ruotava di 1E-07 rad); le derivate delle dipendenze
        // pari (B, inclinazione della direttrice) sono zero esatto.
        std::vector<double> J(m * n), rm;
        for (std::size_t j = 0; j < n; ++j) {
            const double x = s_.objects[vars_[j].obj].vars[vars_[j].k];
            const double h = 1e-6 * std::max(1.0, std::abs(x));
            setVar(j, x + h);
            eval(rj);
            setVar(j, x - h);
            eval(rm);
            setVar(j, x);
            for (std::size_t i = 0; i < m; ++i) J[i * n + j] = (rj[i] - rm[i]) / (2 * h);
        }
        budget.consume(3 * n);
        // (J W^-1 J^T + mu I) y = r
        std::vector<double> A(m * m, 0.0);
        double tr = 0;
        for (std::size_t a = 0; a < m; ++a)
            for (std::size_t b = 0; b < m; ++b) {
                double sum = 0;
                for (std::size_t j = 0; j < n; ++j) sum += J[a * n + j] * J[b * n + j] / vars_[j].weight;
                A[a * m + b] = sum;
            }
        for (std::size_t a = 0; a < m; ++a) tr += A[a * m + a];
        const double mu = 1e-12 * tr + 1e-300;
        for (std::size_t a = 0; a < m; ++a) A[a * m + a] += mu;
        std::vector<double> y = r;
        for (std::size_t c = 0; c < m; ++c) {              // Gauss con pivot parziale
            std::size_t piv = c;
            for (std::size_t a = c + 1; a < m; ++a) if (std::abs(A[a * m + c]) > std::abs(A[piv * m + c])) piv = a;
            if (std::abs(A[piv * m + c]) < 1e-300) { failed_ = true; cancelled(); return true; }
            if (piv != c) { for (std::size_t b = 0; b < m; ++b) std::swap(A[c * m + b], A[piv * m + b]); std::swap(y[c], y[piv]); }
            for (std::size_t a = c + 1; a < m; ++a) {
                const double f = A[a * m + c] / A[c * m + c];
                if (f == 0) continue;
                for (std::size_t b = c; b < m; ++b) A[a * m + b] -= f * A[c * m + b];
                y[a] -= f * y[c];
            }
        }
        for (std::size_t c = m; c-- > 0;) {
            double sum = y[c];
            for (std::size_t b = c + 1; b < m; ++b) sum -= A[c * m + b] * y[b];
            y[c] = sum / A[c * m + c];
        }
        std::vector<double> dx(n, 0.0), x0(n);
        for (std::size_t j = 0; j < n; ++j) {
            x0[j] = s_.objects[vars_[j].obj].vars[vars_[j].k];
            double sum = 0;
            for (std::size_t a = 0; a < m; ++a) sum += J[a * n + j] * y[a];
            dx[j] = -sum / vars_[j].weight;
        }
        // ricerca lineare sulla somma dei quadrati
        double f0 = 0;
        for (double v : r) f0 += v * v;
        double alpha = 1;
        bool better = false;
        for (int ls = 0; ls < 12 && !better; ++ls, alpha /= 2) {
            for (std::size_t j = 0; j < n; ++j) s_.objects[vars_[j].obj].vars[vars_[j].k] = x0[j] + alpha * dx[j];
            recompute(s_);
            eval(rj);
            double f1 = 0;
            for (double v : rj) f1 += v * v;
            budget.consume(1);
            better = f1 < f0;
        }
        if (!better) {
            for (std::size_t j = 0; j < n; ++j) s_.objects[vars_[j].obj].vars[vars_[j].k] = x0[j];
            recompute(s_);
            failed_ = true;
            cancelled();
            return true;
        }
        if (budget.exhausted()) return false;
    }
}
void SolveTask::cancelled() {
    for (std::size_t j = 0; j < vars_.size(); ++j) s_.objects[vars_[j].obj].vars[vars_[j].k] = start_[j];
    recompute(s_);
}
bool solve(State& s, const std::vector<Id>& pinned) {
    if (s.locks.empty()) return true;
    SolveTask t(s, pinned);
    step::Budget b;
    while (!t.step(b)) {}
    return t.ok();
}
} // namespace fx::geo
