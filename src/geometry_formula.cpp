// Nucleo di Geometry (v1.25.0, GA-69...GA-71): la schermata Formule della casella di
// misura (formula generale, dati sostituiti, risultato esatto o decimale) e l'indice
// delle formule di Key Help. Nucleo puro: nessuna dipendenza dall'interfaccia.
#include "exact.hpp"
#include "geometry.hpp"
#include "geometry_analytic.hpp"
#include "geometry_internal.hpp"
#include <algorithm>
#include <cstdio>

namespace fx::geo {
using namespace detail;

namespace {
// ---- numeri con la forma esatta -------------------------------------------------------
// Un dato e' esatto se e' razionale con denominatore <= 10000 (ana::rational); le
// operazioni restano esatte finche' il motore exact le rappresenta, poi solo decimali.
struct Q {
    double d{0};
    bool ex{false};
    exact::Value v;
};
Q num(double x) {
    Q q;
    q.d = x;
    std::int64_t p, d;
    exact::Rational r;
    if (std::isfinite(x) && ana::rational(x, p, d) && exact::Rational::make(p, d, r)) { q.ex = true; q.v = exact::Value::fromRational(r); }
    return q;
}
template <class F> Q op(const Q& a, const Q& b, double d, F f) {
    Q r;
    r.d = d;
    r.ex = a.ex && b.ex && std::isfinite(d) && f(a.v, b.v, r.v);
    return r;
}
Q operator+(const Q& a, const Q& b) { return op(a, b, a.d + b.d, [](const exact::Value& x, const exact::Value& y, exact::Value& o) { return exact::add(x, y, o); }); }
Q operator-(const Q& a, const Q& b) { return op(a, b, a.d - b.d, [](const exact::Value& x, const exact::Value& y, exact::Value& o) { return exact::sub(x, y, o); }); }
Q operator*(const Q& a, const Q& b) { return op(a, b, a.d * b.d, [](const exact::Value& x, const exact::Value& y, exact::Value& o) { return exact::mul(x, y, o); }); }
Q operator/(const Q& a, const Q& b) {
    const double d = b.d == 0 ? std::nan("") : a.d / b.d;
    return op(a, b, d, [](const exact::Value& x, const exact::Value& y, exact::Value& o) { return exact::div(x, y, o); });
}
Q sq(const Q& a) { return a * a; }
Q root(const Q& a) {
    Q r;
    r.d = a.d >= 0 ? std::sqrt(a.d) : std::nan("");
    r.ex = a.ex && a.d >= 0 && exact::sqrt(a.v, r.v);
    return r;
}
Q absQ(const Q& a) { return a.d < 0 ? num(0) - a : a; }
Q piTimes(const Q& a) {
    Q r;
    r.d = Pi * a.d;
    exact::Rational k;
    if (a.ex && a.v.rational(k)) { r.v = exact::Value::piTimes(k); r.ex = true; }
    return r;
}
Q half(const Q& a) { return a / num(2); }

class Builder {
public:
    Builder(const State& s, const char* title) : s_(s), fmt_(s.options.numFormat) { f_.title = title; }
    const State& state() const noexcept { return s_; }
    std::uint8_t fmt() const noexcept { return fmt_; }
    void line(std::string x) { f_.lines.push_back(std::move(x)); }
    std::string n(double x) const { return formatNumber(x, fmt_); }                 // dato nel Number Format
    std::string p(double x) const { return x < 0 ? "(" + n(x) + ")" : n(x); }       // tra parentesi se negativo
    std::string pt(ana::Pt q) const { return pointText(q.x, q.y, fmt_); }
    // Risultato: la forma esatta e, se diversa, il decimale ("√26 ≈ 5.0990", "1/2 = 0.5").
    std::string r(const Q& q) const {
        if (!std::isfinite(q.d)) return "Undefined";
        const std::string dec = n(q.d);
        if (!q.ex || !exact::fitsRelaxed(q.v)) return dec;
        const std::string e = exact::toText(q.v, false);
        if (e == dec) return e;
        return e + (q.v.isRational() ? " = " : " ≈ ") + dec;
    }
    std::string rpt(const Q& x, const Q& y) const {
        if (!std::isfinite(x.d) || !std::isfinite(y.d)) return "Undefined";
        auto one = [&](const Q& q) { return q.ex && exact::fitsRelaxed(q.v) ? exact::toText(q.v, false) : n(q.d); };
        const std::string e = "(" + one(x) + ", " + one(y) + ")", dec = pointText(x.d, y.d, fmt_);
        return e == dec ? e : e + " = " + dec;
    }
    std::string angle(double rad) const { return n(fromRadians(s_.options, rad)) + (s_.options.angle == 0 ? "°" : ""); }
    Formula done(std::string result) {
        f_.lines.push_back(std::move(result));
        return std::move(f_);
    }
    Formula undefined() { return done("Undefined"); }

private:
    const State& s_;
    std::uint8_t fmt_;
    Formula f_;
};

// Coefficienti della retta con interi primi tra loro se possibile (come Eq. implicita).
ana::Line niceLine(ana::Line l) {
    const double first = std::abs(l.a) > 1e-12 * std::max(std::abs(l.a), std::abs(l.b)) ? l.a : l.b;
    if (first == 0) return l;
    double k[3] = {l.a / first, l.b / first, l.c / first};
    std::int64_t n[3];
    if (ana::integerCoefficients(k, 3, n)) for (int i = 0; i < 3; ++i) k[i] = static_cast<double>(n[i]);
    return {k[0], k[1], k[2]};
}
// Due punti di una linea (i suoi estremi o due punti della retta) o due punti selezionati.
bool linePoints(const State& s, const std::vector<Id>& ops, ana::Pt& a, ana::Pt& b) {
    if (opTwoPoints(s, ops, a, b)) return true;
    const Object* x = ops.size() == 1 ? find(s, ops[0]) : nullptr;
    if (!x || !x->g.ok || !isLineLike(x->kind)) return false;
    a = {x->g.a[0], x->g.a[1]};
    b = {x->g.a[2], x->g.a[3]};
    return true;
}
const char* const kSub1 = "₁";   // ₁
const char* const kSub2 = "₂";   // ₂
const char* const kSq = "²";         // ²
const char* const kRoot = "√";   // √

// ---- formule per famiglia ---------------------------------------------------------------
Formula distance(Builder& b, ana::Pt a, ana::Pt c, const char* name) {
    b.line(std::string(name) + " = " + kRoot + "((x" + kSub2 + "-x" + kSub1 + ")" + kSq + "+(y" + kSub2 + "-y" + kSub1 + ")" + kSq + ")");
    b.line(std::string(name) + " = " + kRoot + "((" + b.n(c.x) + "-" + b.p(a.x) + ")" + kSq + "+(" + b.n(c.y) + "-" + b.p(a.y) + ")" + kSq + ")");
    return b.done(std::string(name) + " = " + b.r(root(sq(num(c.x) - num(a.x)) + sq(num(c.y) - num(a.y)))));
}
// Area con il determinante (tre punti) o con la formula di Gauss.
Formula polygonArea(Builder& b, const std::vector<ana::Pt>& v) {
    Q sum = num(0);
    for (std::size_t i = 0; i < v.size(); ++i) {
        const ana::Pt& p = v[i];
        const ana::Pt& q = v[(i + 1) % v.size()];
        sum = sum + num(p.x) * num(q.y) - num(q.x) * num(p.y);
    }
    if (v.size() == 3) {
        b.line("S = ½|(x₂-x₁)(y₃-y₁)-(x₃-x₁)(y₂-y₁)|");
        b.line("S = ½|(" + b.n(v[1].x) + "-" + b.p(v[0].x) + ")(" + b.n(v[2].y) + "-" + b.p(v[0].y) + ")-(" + b.n(v[2].x) + "-" +
               b.p(v[0].x) + ")(" + b.n(v[1].y) + "-" + b.p(v[0].y) + ")|");
    } else {
        b.line("S = ½|Σ(xₖy'ₖ-x'ₖyₖ)|  (Gauss, ' = seguente)");
        b.line("Σ = " + b.n(sum.d));
    }
    return b.done("S = " + b.r(half(absQ(sum))));
}
Formula triangleFormula(Builder& b, MType t, const ana::Pt v[3]) {
    const Q xa = num(v[0].x), ya = num(v[0].y), xb = num(v[1].x), yb = num(v[1].y), xc = num(v[2].x), yc = num(v[2].y);
    const Q a2 = sq(xc - xb) + sq(yc - yb), b2 = sq(xa - xc) + sq(ya - yc), c2 = sq(xb - xa) + sq(yb - ya);
    const Q det = (xb - xa) * (yc - ya) - (xc - xa) * (yb - ya);
    const Q area = half(absQ(det));
    const Q D = num(2) * (xa * (yb - yc) + xb * (yc - ya) + xc * (ya - yb));
    const Q ka = sq(xa) + sq(ya), kb = sq(xb) + sq(yb), kc = sq(xc) + sq(yc);
    const Q ox = (ka * (yb - yc) + kb * (yc - ya) + kc * (ya - yb)) / D, oy = (ka * (xc - xb) + kb * (xa - xc) + kc * (xb - xa)) / D;
    auto sides = [&] { b.line("a = |BC| = " + b.r(root(a2)) + ",  b = |CA| = " + b.r(root(b2)) + ",  c = |AB| = " + b.r(root(c2))); };
    if (!ana::triangle(v[0], v[1], v[2])) { b.line("Triangolo degenere"); return b.undefined(); }
    switch (t) {
    case MType::Centroid:
        b.line("G = ((xA+xB+xC)/3, (yA+yB+yC)/3)");
        b.line("G = ((" + b.n(v[0].x) + "+" + b.p(v[1].x) + "+" + b.p(v[2].x) + ")/3, (" + b.n(v[0].y) + "+" + b.p(v[1].y) + "+" + b.p(v[2].y) + ")/3)");
        return b.done("G = " + b.rpt((xa + xb + xc) / num(3), (ya + yb + yc) / num(3)));
    case MType::Circumcenter:
        b.line("O: |OA| = |OB| = |OC|  (assi dei lati)");
        b.line("D = 2[xA(yB-yC)+xB(yC-yA)+xC(yA-yB)] = " + b.r(D));
        return b.done("O = " + b.rpt(ox, oy));
    case MType::Incenter: {
        sides();
        b.line("I = (a·A + b·B + c·C)/(a+b+c)");
        const Q a = root(a2), bb = root(b2), c = root(c2), per = a + bb + c;
        return b.done("I = " + b.rpt((a * xa + bb * xb + c * xc) / per, (a * ya + bb * yb + c * yc) / per));
    }
    case MType::Orthocenter:
        b.line("H = A + B + C - 2O");
        b.line("O = " + b.rpt(ox, oy));
        return b.done("H = " + b.rpt(xa + xb + xc - num(2) * ox, ya + yb + yc - num(2) * oy));
    case MType::Circumradius:
        b.line("R = abc/(4S)");
        sides();
        b.line("S = " + b.r(area));
        return b.done("R = " + b.r(root(a2 * b2 * c2 / (num(16) * sq(area)))));
    case MType::Inradius: {
        b.line("r = S/p,  p = (a+b+c)/2");
        sides();
        const Q p = half(root(a2) + root(b2) + root(c2));
        b.line("S = " + b.r(area) + ",  p = " + b.r(p));
        return b.done("r = " + b.r(area / p));
    }
    case MType::TriangleType: {
        b.line(std::string("a") + kSq + " = " + b.r(a2) + ",  b" + kSq + " = " + b.r(b2) + ",  c" + kSq + " = " + b.r(c2));
        b.line(std::string("lati uguali?  lato maggiore") + kSq + " vs somma degli altri due" + kSq);
        return b.done(measureValueText(b.state(), MSpec{t, {}}, b.fmt()));
    }
    default: return b.undefined();
    }
}
Formula lineFormula(Builder& b, MType t, const std::vector<Id>& ops) {
    const State& s = b.state();
    ana::Pt a, c;
    if (!linePoints(s, ops, a, c)) return b.undefined();
    const Q dx = num(c.x) - num(a.x), dy = num(c.y) - num(a.y);
    const std::string sub = "(" + b.n(c.y) + "-" + b.p(a.y) + ")/(" + b.n(c.x) + "-" + b.p(a.x) + ")";
    switch (t) {
    case MType::Slope:
        b.line(std::string("m = (y") + kSub2 + "-y" + kSub1 + ")/(x" + kSub2 + "-x" + kSub1 + ")");
        b.line("m = " + sub);
        if (dx.d == 0 || std::abs(dx.d) <= 1e-15 * std::abs(dy.d)) return b.done("x" + std::string(kSub2) + " = x" + kSub1 + ": Undefined");
        return b.done("m = " + b.r(dy / dx));
    case MType::Direction:
        b.line(std::string("θ = atan2(y") + kSub2 + "-y" + kSub1 + ", x" + kSub2 + "-x" + kSub1 + ")");
        b.line("θ = atan2(" + b.n(dy.d) + ", " + b.n(dx.d) + ")");
        return b.done("θ = " + b.angle(std::atan2(dy.d, dx.d)));
    case MType::Components:
        b.line(std::string("v = (x") + kSub2 + "-x" + kSub1 + ", y" + kSub2 + "-y" + kSub1 + ")");
        return b.done("v = " + b.rpt(dx, dy));
    case MType::Midpoint:
        b.line(std::string("M = ((x") + kSub1 + "+x" + kSub2 + ")/2, (y" + kSub1 + "+y" + kSub2 + ")/2)");
        b.line("M = ((" + b.n(a.x) + "+" + b.p(c.x) + ")/2, (" + b.n(a.y) + "+" + b.p(c.y) + ")/2)");
        return b.done("M = " + b.rpt(half(num(a.x) + num(c.x)), half(num(a.y) + num(c.y))));
    case MType::Equation: {
        b.line(std::string("y - y") + kSub1 + " = m(x - x" + kSub1 + "),  m = (y" + kSub2 + "-y" + kSub1 + ")/(x" + kSub2 + "-x" + kSub1 + ")");
        if (std::abs(dx.d) <= 1e-15 * std::abs(dy.d)) b.line("x" + std::string(kSub2) + " = x" + kSub1 + ": retta verticale x = " + b.n(a.x));
        else b.line("m = " + b.r(dy / dx) + ",  q = y" + kSub1 + " - m·x" + kSub1 + " = " + b.r(num(a.y) - dy / dx * num(a.x)));
        return b.done(measureValueText(s, MSpec{t, ops}, b.fmt()));
    }
    case MType::ImplicitEq:
        b.line(std::string("(y") + kSub2 + "-y" + kSub1 + ")(x-x" + kSub1 + ") - (x" + kSub2 + "-x" + kSub1 + ")(y-y" + kSub1 + ") = 0");
        b.line("(" + b.n(c.y) + "-" + b.p(a.y) + ")(x-" + b.p(a.x) + ") - (" + b.n(c.x) + "-" + b.p(a.x) + ")(y-" + b.p(a.y) + ") = 0");
        return b.done(measureValueText(s, MSpec{t, ops}, b.fmt()));
    case MType::Bisector: {
        b.line(std::string("(x-x") + kSub1 + ")" + kSq + "+(y-y" + kSub1 + ")" + kSq + " = (x-x" + kSub2 + ")" + kSq + "+(y-y" + kSub2 + ")" + kSq);
        ana::Line l;
        if (!ana::bisector(a, c, l)) return b.undefined();
        b.line(linearText(l.a, l.b, l.c, b.fmt()));
        return b.done(measureValueText(s, MSpec{t, ops}, b.fmt()));
    }
    default: return b.undefined();
    }
}
Formula circleFormula(Builder& b, MType t, const ana::Circle& c, const Object& o) {
    const Q r2 = num(c.r * c.r), xc = num(c.x), yc = num(c.y);
    switch (t) {
    case MType::Radius: b.line("r = |CP|"); return b.done("r = " + b.r(root(r2)));
    case MType::Center: b.line("C = (xC, yC) = (-α/2, -β/2)"); return b.done("C = " + b.rpt(xc, yc));
    case MType::Circumference:
        if (o.kind == Kind::Arc) { b.line("l = |α|·r"); return b.done("l = " + b.n(std::abs(o.g.a[4]) * c.r)); }
        b.line("C = 2πr");
        b.line("C = 2π·" + b.n(c.r));
        return b.done("C = " + b.r(piTimes(num(2) * root(r2))));
    case MType::Area:
        b.line(std::string("A = πr") + kSq);
        b.line("A = π·" + b.p(c.r) + kSq);
        return b.done("A = " + b.r(piTimes(r2)));
    case MType::Equation:
        b.line(std::string("(x-xC)") + kSq + "+(y-yC)" + kSq + " = r" + kSq);
        b.line("C = " + b.rpt(xc, yc) + ",  r" + kSq + " = " + b.r(r2));
        return b.done(measureValueText(b.state(), MSpec{t, {o.id}}, b.fmt()));
    case MType::GeneralEq:
        b.line(std::string("x") + kSq + "+y" + kSq + "+αx+βy+γ = 0");
        b.line("α = -2xC = " + b.r(num(-2) * xc) + ",  β = -2yC = " + b.r(num(-2) * yc) + ",  γ = xC" + kSq +
               "+yC" + kSq + "-r" + kSq + " = " + b.r(sq(xc) + sq(yc) - r2));
        return b.done(measureValueText(b.state(), MSpec{t, {o.id}}, b.fmt()));
    default: return b.undefined();
    }
}
// ---- coniche e luoghi (v1.25.0 parti 6-8: GA-68, GA-74, GA-80) -----------------------------
namespace cm = fx::conicmath;
// Valore del primo membro dell'equazione generale (coefficienti come nella casella).
double quadricAt(const double k[6], ana::Pt p) { return k[0] * p.x * p.x + k[1] * p.x * p.y + k[2] * p.y * p.y + k[3] * p.x + k[4] * p.y + k[5]; }
Formula conicFormula(Builder& b, MType t, const Object& o, const std::string& value) {
    const State& s = b.state();
    cm::Canonical c;
    cm::Quadric q;
    if (!conicOf(o, c) || !opQuadric(s, o.id, q)) return b.undefined();
    c = shownConic(c);                                       // come nella casella (EpsAxis)
    const bool par = c.type == cm::Type::Parabola, hyp = c.type == cm::Type::Hyperbola;
    // a, b, c esatti se uno dei modi di ottenerli lo e' (b = √(a² ∓ c²), c = √(a² ± b²))
    const Q a = num(c.a), a2 = sq(a), c0 = num(cm::focalDistance(c));
    Q bb = num(c.b);
    if (!bb.ex && !par) { const Q alt = root(hyp ? sq(c0) - a2 : a2 - sq(c0)); if (alt.ex) bb = alt; }
    const Q b2 = sq(bb);
    Q cf = par ? half(num(c.p)) : root(hyp ? a2 + b2 : a2 - b2);               // semidistanza focale
    if (!cf.ex && c0.ex) cf = c0;
    const double phi = par ? wrapPi(c.phi) : wrapPi(2 * c.phi) / 2;
    auto data = [&] {
        if (par) b.line("V = " + b.pt({c.x, c.y}) + ",  p = " + b.n(c.p) + ",  asse: \xCF\x86 = " + b.angle(phi));
        else b.line("C = " + b.pt({c.x, c.y}) + ",  a = " + b.r(a) + ",  b = " + b.r(bb) + ",  \xCF\x86 = " + b.angle(phi));
    };
    switch (t) {
    case MType::Equation:
        if (par) b.line("Y\xC2\xB2 = 2pX  (X lungo l'asse dal vertice);  y = ax\xC2\xB2+bx+c con a = \xC2\xB1" "1/(2p)");
        else b.line(std::string("X\xC2\xB2/a\xC2\xB2 ") + (hyp ? "-" : "+") + " Y\xC2\xB2/b\xC2\xB2 = 1  (X, Y lungo gli assi dal centro)");
        data();
        return b.done(value);
    case MType::GeneralEq:
        b.line("Ax\xC2\xB2 + Bxy + Cy\xC2\xB2 + Dx + Ey + F = 0");
        if (o.def == Def::ConicEq) b.line("coefficienti dell'equazione scritta");
        else { b.line("forma canonica ruotata di \xCF\x86 e traslata, sviluppata"); data(); }
        return b.done(value);
    case MType::ConicType: {
        double k[6];
        if (!niceQuadric(q, k)) return b.undefined();
        b.line("\xCE\x94 = B\xC2\xB2 - 4AC  (< 0 ellisse, = 0 parabola, > 0 iperbole)");
        const Q A = num(k[0]), B = num(k[1]), C = num(k[2]);
        b.line("\xCE\x94 = " + b.p(k[1]) + "\xC2\xB2 - 4\xC2\xB7" + b.p(k[0]) + "\xC2\xB7" + b.p(k[2]) + " = " + b.r(sq(B) - num(4) * A * C));
        return b.done(value);
    }
    case MType::Center: {
        ana::Pt f[4];
        const int n = cm::foci(c, f);
        b.line("C = centro di simmetria = (F\xE2\x82\x81 + F\xE2\x82\x82)/2");
        if (n == 2) b.line("F\xE2\x82\x81 = " + b.pt(f[0]) + ",  F\xE2\x82\x82 = " + b.pt(f[1]));
        return b.done("C = " + b.rpt(num(c.x), num(c.y)));
    }
    case MType::Vertices:
        b.line(par ? "V: sull'asse, a met\xC3\xA0 tra fuoco e direttrice" : hyp ? "V = C \xC2\xB1 a\xC2\xB7u  (u lungo l'asse focale)" : "V = C \xC2\xB1 a\xC2\xB7u,  C \xC2\xB1 b\xC2\xB7v  (u lungo l'asse focale)");
        data();
        return b.done(value);
    case MType::Foci:
        if (par) { b.line("F = V + (p/2)\xC2\xB7u"); b.line("p/2 = " + b.r(cf)); }
        else {
            b.line(std::string("c = \xE2\x88\x9A(a\xC2\xB2 ") + (hyp ? "+" : "-") + " b\xC2\xB2),  F = C \xC2\xB1 c\xC2\xB7u");
            b.line("c = \xE2\x88\x9A(" + b.r(a2) + (hyp ? " + " : " - ") + b.r(b2) + ") = " + b.r(cf));
        }
        return b.done(value);
    case MType::Directrices:
        if (par) { b.line("d: X = -p/2  (perpendicolare all'asse, opposta al fuoco)"); b.line("p/2 = " + b.r(cf)); }
        else { b.line("d: X = \xC2\xB1" "a\xC2\xB2/c  (perpendicolari all'asse focale)"); b.line("a\xC2\xB2/c = " + b.r(a2 / cf)); }
        return b.done(value);
    case MType::Axes:
        b.line(par ? "asse: per V e F" : "asse focale per C con direzione \xCF\x86;  l'altro perpendicolare");
        data();
        return b.done(value);
    case MType::SemiAxisA:
        b.line(hyp ? "||PF\xE2\x82\x81| - |PF\xE2\x82\x82|| = 2a  (semiasse trasverso)" : "|PF\xE2\x82\x81| + |PF\xE2\x82\x82| = 2a  (semiasse maggiore)");
        return b.done("a = " + b.r(a));
    case MType::SemiAxisB:
        b.line(hyp ? "b = \xE2\x88\x9A(c\xC2\xB2 - a\xC2\xB2)" : "b = \xE2\x88\x9A(a\xC2\xB2 - c\xC2\xB2)");
        b.line(hyp ? "b = \xE2\x88\x9A(" + b.r(sq(cf)) + " - " + b.r(a2) + ")" : "b = \xE2\x88\x9A(" + b.r(a2) + " - " + b.r(sq(cf)) + ")");
        return b.done("b = " + b.r(bb));
    case MType::Eccentricity:
        if (par) { b.line("e = |PF|/d(P, d) = 1"); return b.done("e = 1"); }
        b.line("e = c/a  (ellisse < 1, iperbole > 1)");
        b.line("e = " + b.r(cf) + "/" + b.r(a));
        return b.done("e = " + b.r(cf / a));
    case MType::Asymptotes:
        b.line("Y = \xC2\xB1(b/a)X  (assi: y - y\xE2\x82\x80 = \xC2\xB1(b/a)(x - x\xE2\x82\x80))");
        b.line("b/a = " + b.r(bb / a));
        return b.done(value);
    case MType::ConicParam:
        if (par) { b.line("p = distanza fuoco-direttrice = 2|VF|"); return b.done("p = " + b.r(num(c.p))); }
        b.line("p = b\xC2\xB2/a  (semilato retto)");
        b.line("p = " + b.r(b2) + "/" + b.r(a));
        return b.done("p = " + b.r(b2 / a));
    case MType::Area:
        b.line("S = \xCF\x80" "ab");
        b.line("S = \xCF\x80\xC2\xB7" + b.r(a) + "\xC2\xB7" + b.r(bb));
        return b.done("S = " + b.r(piTimes(a * bb)));
    default: return b.undefined();
    }
}
Formula locusFormula(Builder& b, const Object& o, const std::string& value) {
    cm::Fit f;
    if (!locusFit(o, f)) return b.undefined();
    b.line("luogo: " + std::to_string(LocusSamples) + " campioni del punto dipendente");
    b.line("regressione: retta, circonferenza, conica (minimi quadrati)");
    char res[24];                                   // formatNumber mostrerebbe 0 per i residui sotto 1E-9
    std::snprintf(res, sizeof res, "%.1E", f.residual);
    b.line(std::string("residuo massimo = ") + res + "  (tolleranza 1E-06)");
    Formula out = b.done(value);
    out.title = "Luogo: " + out.title;
    return out;
}
const char* titleOf(MType t) {
    switch (t) {
    case MType::Coordinates: return "Coordinate del punto";
    case MType::Distance: return "Distanza tra due punti";
    case MType::Slope: return "Pendenza";
    case MType::Direction: return "Direzione";
    case MType::Equation: return "Equazione";
    case MType::Components: return "Componenti del vettore";
    case MType::Radius: return "Raggio";
    case MType::Circumference: return "Lunghezza della circonferenza";
    case MType::Area: return "Area";
    case MType::Perimeter: return "Perimetro";
    case MType::Angle: return "Angolo tra due direzioni";
    case MType::Supplementary: return "Angolo supplementare";
    case MType::Incidence: return "Incidenza";
    case MType::Tangency: return "Tangenza";
    case MType::Congruence: return "Congruenza";
    case MType::RotationAngle: return "Angolo di rotazione";
    case MType::DilationScale: return "Fattore di omotetia";
    case MType::Label: return "Etichetta";
    case MType::Expression: return "Espressione";
    case MType::LineDistance: return "Distanza punto-retta / rette parallele";
    case MType::Position: return "Posizione reciproca";
    case MType::Intersections: return "Punti di intersezione";
    case MType::Midpoint: return "Punto medio";
    case MType::ImplicitEq: return "Equazione implicita";
    case MType::Bisector: return "Asse del segmento";
    case MType::Centroid: return "Baricentro";
    case MType::Circumcenter: return "Circocentro";
    case MType::Incenter: return "Incentro";
    case MType::Orthocenter: return "Ortocentro";
    case MType::Circumradius: return "Raggio della circoscritta";
    case MType::Inradius: return "Raggio dell'inscritta";
    case MType::TriangleType: return "Tipo di triangolo";
    case MType::Collinear: return "Punti allineati";
    case MType::Concyclic: return "Punti conciclici";
    case MType::Center: return "Centro";
    case MType::GeneralEq: return "Equazione generale";
    case MType::Power: return "Potenza di un punto";
    case MType::CenterDistance: return "Distanza dei centri";
    case MType::PencilParam: return "Parametro del fascio";
    case MType::PencilCenter: return "Centro del fascio";
    case MType::PencilThrough: return "Membro del fascio per un punto";
    case MType::ConicType: return "Tipo di conica";
    case MType::Vertices: return "Vertici";
    case MType::Foci: return "Fuochi";
    case MType::Directrices: return "Direttrici";
    case MType::Axes: return "Assi di simmetria";
    case MType::SemiAxisA: return "Semiasse a";
    case MType::SemiAxisB: return "Semiasse b";
    case MType::Eccentricity: return "Eccentricit\xC3\xA0";
    case MType::Asymptotes: return "Asintoti";
    case MType::ConicParam: return "Parametro p";
    default: return "Formula";
    }
}
std::string lineName(const Builder& b, const ana::Line& l) { return linearText(l.a, l.b, l.c, b.fmt()); }
} // namespace

Formula formulaOf(const State& s, const MSpec& m) {
    Builder b(s, titleOf(m.type));
    const Measurement meas = measure(s, m);
    const std::string value = measureValueText(s, m, s.options.numFormat);
    const auto& ops = m.ops;
    ana::Pt p, q, t[3];
    ana::Line l1, l2;
    ana::Circle c1, c2;
    const Object* first = ops.empty() ? nullptr : find(s, ops[0]);
    if (!first) return b.undefined();
    auto pointAnd = [&](auto&& other) {
        if (ops.size() != 2) return false;
        for (std::size_t i = 0; i < 2; ++i) if (opPoint(s, ops[i], p) && other(ops[1 - i])) return true;
        return false;
    };
    auto lineCircle = [&] { return (opLine(s, ops[0], l1) && opCircle(s, ops[1], c1, false)) || (opLine(s, ops[1], l1) && opCircle(s, ops[0], c1, false)); };
    auto twoCircles = [&] { return ops.size() == 2 && opCircle(s, ops[0], c1, false) && opCircle(s, ops[1], c2, false); };
    auto twoLines = [&] { return ops.size() == 2 && opLine(s, ops[0], l1) && opLine(s, ops[1], l2); };
    if (!meas.ok && m.type != MType::Slope) return b.undefined();
    // v1.25.0 parti 6-8: una conica o un luogo da solo
    if (ops.size() == 1 && first->kind == Kind::Locus && m.type != MType::Label) return locusFormula(b, *first, value);
    if (ops.size() == 1 && first->kind == Kind::Conic && m.type != MType::Label) return conicFormula(b, m.type, *first, value);
    cm::Canonical k1;
    cm::Quadric qk;
    double kq[6]{};
    auto withConic = [&](auto&& other) {
        if (ops.size() != 2) return false;
        for (std::size_t i = 0; i < 2; ++i)
            if (opConic(s, ops[i], k1) && opQuadric(s, ops[i], qk) && niceQuadric(qk, kq) && other(ops[1 - i])) return true;
        return false;
    };
    auto conicText = [&] { return quadricText(qk, b.fmt()); };
    switch (m.type) {
    case MType::Coordinates:
        b.line("P = (x, y)");
        return b.done("P = " + b.rpt(num(meas.v[0]), num(meas.v[1])));
    case MType::Distance:
        if (opTwoPoints(s, ops, p, q)) return distance(b, p, q, "d");
        return b.undefined();
    case MType::Slope: case MType::Direction: case MType::Components: case MType::Midpoint: case MType::ImplicitEq: case MType::Bisector:
        return lineFormula(b, m.type, ops);
    case MType::Equation:
        if (first->kind == Kind::Function && ops.size() == 1) { b.line("y = f(x)"); return b.done(value); }
        if (opCircle(s, ops[0], c1, true) && ops.size() == 1) return circleFormula(b, m.type, c1, *first);
        return lineFormula(b, m.type, ops);
    case MType::Radius: case MType::Circumference: case MType::Center: case MType::GeneralEq:
        if (!opCircle(s, ops[0], c1, true)) return b.undefined();
        return circleFormula(b, m.type, c1, *first);
    case MType::Area: case MType::Perimeter: {
        if (ops.size() == 1 && first->kind == Kind::Circle && opCircle(s, ops[0], c1, false)) {
            if (m.type == MType::Area) return circleFormula(b, m.type, c1, *first);
            return circleFormula(b, MType::Circumference, c1, *first);
        }
        std::vector<ana::Pt> v;
        if (ops.size() == 1 && first->kind == Kind::Polygon) {
            for (Id id : first->parents) { if (!opPoint(s, id, p)) return b.undefined(); v.push_back(p); }
        } else if (ops.size() == 3 && opTriangle(s, ops, t)) {
            v.assign(t, t + 3);
        } else {
            // lati che formano un percorso chiuso: solo il risultato
            b.line(m.type == MType::Area ? "S = ½|Σ(xₖy'ₖ-x'ₖyₖ)|  (Gauss, ' = seguente)" : "2p = somma dei lati");
            return b.done(value);
        }
        if (m.type == MType::Area) return polygonArea(b, v);
        b.line("2p = somma dei lati");
        Q sum = num(0);
        std::string parts;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const ana::Pt& u = v[i];
            const ana::Pt& w = v[(i + 1) % v.size()];
            const Q side = root(sq(num(w.x) - num(u.x)) + sq(num(w.y) - num(u.y)));
            sum = sum + side;
            if (i < 4) parts += (i ? " + " : "") + b.r(side);
            else if (i == 4) parts += " + ...";
        }
        b.line("2p = " + parts);
        return b.done("2p = " + b.r(sum));
    }
    case MType::Angle: case MType::Supplementary:
        b.line("cos θ = (u·v)/(|u||v|)");
        if (m.type == MType::Supplementary) b.line(std::string("θ' = ") + (s.options.angle == 0 ? "180°" : "π") + " - θ");
        return b.done(mtypeName(m.type) + std::string(" = ") + value);
    case MType::Incidence:
        b.line("P sulla curva: d(P, curva) = 0");
        return b.done(value);
    case MType::Tangency:
        b.line("retta: d(C, retta) = r;  circonferenze: |C₁C₂| = r₁ ± r₂");
        return b.done(value);
    case MType::Congruence:
        b.line("|AB| = |CD|");
        return b.done(value);
    case MType::RotationAngle: case MType::DilationScale:
        b.line("parametro della trasformazione");
        return b.done(value);
    case MType::Label:
        b.line("Nessuna formula");
        return b.done(value);
    case MType::Expression:
        b.line(first->text);
        return b.done("= " + b.n(meas.v[0]));
    case MType::LineDistance: {
        if (pointAnd([&](Id id) { return opLine(s, id, l1); })) {
            const ana::Line l = niceLine(l1);
            b.line(std::string("d = |ax₀+by₀+c|/") + kRoot + "(a" + kSq + "+b" + kSq + ")");
            b.line("d = |" + b.n(l.a) + "·" + b.p(p.x) + "+" + b.p(l.b) + "·" + b.p(p.y) + "+" + b.p(l.c) + "|/" + kRoot + "(" + b.p(l.a) + kSq + "+" +
                   b.p(l.b) + kSq + ")");
            const Q a = num(l.a), bb = num(l.b), c = num(l.c);
            return b.done("d = " + b.r(absQ(a * num(p.x) + bb * num(p.y) + c) / root(sq(a) + sq(bb))));
        }
        if (!twoLines()) return b.undefined();
        const ana::Line u = niceLine(l1);
        // la seconda retta con gli stessi a, b
        const double f = std::abs(l2.a) > std::abs(l2.b) ? u.a / l2.a : u.b / l2.b;
        const double c2v = l2.c * f;
        b.line(std::string("d = |c₂-c₁|/") + kRoot + "(a" + kSq + "+b" + kSq + ")");
        b.line(lineName(b, u) + ",  " + lineName(b, ana::Line{u.a, u.b, c2v}));
        const Q a = num(u.a), bb = num(u.b);
        return b.done("d = " + b.r(absQ(num(c2v) - num(u.c)) / root(sq(a) + sq(bb))));
    }
    case MType::Position: {
        if (twoLines()) {
            b.line(lineName(b, niceLine(l1)) + ",  " + lineName(b, niceLine(l2)));
            const ana::Line u = niceLine(l1), w = niceLine(l2);
            b.line("a₁b₂-a₂b₁ = " + b.n(u.a * w.b - w.a * u.b) + ",  a₁a₂+b₁b₂ = " +
                   b.n(u.a * w.a + u.b * w.b));
        } else if (pointAnd([&](Id id) { return opCircle(s, id, c1, false); })) {
            b.line("|PC| vs r");
            b.line("|PC| = " + b.r(root(sq(num(p.x) - num(c1.x)) + sq(num(p.y) - num(c1.y)))) + ",  r = " + b.r(root(num(c1.r * c1.r))));
        } else if (lineCircle()) {
            const ana::Line l = niceLine(l1);
            b.line("d(C, retta) = |axC+byC+c|/" + std::string(kRoot) + "(a" + kSq + "+b" + kSq + ") vs r");
            const Q a = num(l.a), bb = num(l.b);
            b.line("d = " + b.r(absQ(a * num(c1.x) + bb * num(c1.y) + num(l.c)) / root(sq(a) + sq(bb))) + ",  r = " + b.r(root(num(c1.r * c1.r))));
        } else if (withConic([&](Id id) { return opPoint(s, id, p); })) {           // GA-68
            ana::Pt f[2];
            const int nf = cm::foci(k1, f);
            b.line("f(x, y) = " + conicText());
            b.line("f(P) = " + b.n(quadricAt(kq, p)) + (nf > 0 ? ",  f(F) = " + b.n(quadricAt(kq, f[0])) + "  (stesso segno: interno)" : std::string()));
        } else if (withConic([&](Id id) { return opLine(s, id, l1); })) {
            b.line("{ " + lineName(b, niceLine(l1)) + " ;  " + conicText() + " }");
            b.line("sostituzione: 2\xC2\xB0 grado, \xCE\x94 > 0 secante, = 0 tangente, < 0 esterna");
        } else if (twoCircles()) {
            b.line("d = |C₁C₂| vs r₁+r₂ e |r₁-r₂|");
            b.line("d = " + b.n(std::hypot(c2.x - c1.x, c2.y - c1.y)) + ",  r₁+r₂ = " + b.n(c1.r + c2.r) + ",  |r₁-r₂| = " +
                   b.n(std::abs(c1.r - c2.r)));
        } else return b.undefined();
        return b.done(value);
    }
    case MType::Intersections: {
        if (twoLines()) {
            const ana::Line u = niceLine(l1), w = niceLine(l2);
            b.line("{ " + lineName(b, u) + " ;  " + lineName(b, w) + " }");
            const Q a1 = num(u.a), b1 = num(u.b), k1 = num(u.c), a2 = num(w.a), b2 = num(w.b), k2 = num(w.c), den = a1 * b2 - a2 * b1;
            b.line("x = (b₁c₂-b₂c₁)/(a₁b₂-a₂b₁),  y = (c₁a₂-c₂a₁)/(a₁b₂-a₂b₁)");
            if (den.d != 0 && value != "Infinite" && value != "Nessuna") return b.done(b.rpt((b1 * k2 - b2 * k1) / den, (k1 * a2 - k2 * a1) / den));
        } else if (lineCircle()) {
            b.line("{ " + lineName(b, niceLine(l1)) + " ;  " + circleGeneralText(c1.x, c1.y, c1.r, b.fmt()) + " }");
            b.line("sostituzione: equazione di 2° grado, Δ ≥ 0");
        } else if (twoCircles()) {
            b.line("{ " + circleGeneralText(c1.x, c1.y, c1.r, b.fmt()) + " ;  " + circleGeneralText(c2.x, c2.y, c2.r, b.fmt()) + " }");
            b.line("sottrazione: asse radicale, poi retta-circonferenza");
        } else if (withConic([&](Id id) { return opLine(s, id, l1); })) {          // GA-68
            b.line("{ " + lineName(b, niceLine(l1)) + " ;  " + conicText() + " }");
            b.line("sostituzione: equazione di 2\xC2\xB0 grado");
        } else if (withConic([&](Id id) { return opCircle(s, id, c1, false); })) {
            b.line("{ " + circleGeneralText(c1.x, c1.y, c1.r, b.fmt()) + " ;  " + conicText() + " }");
            b.line("x = xC + r cos \xCE\xB8, y = yC + r sin \xCE\xB8: equazione di 4\xC2\xB0 grado in tan(\xCE\xB8/2)");
        } else return b.undefined();
        return b.done(value);
    }
    case MType::Centroid: case MType::Circumcenter: case MType::Incenter: case MType::Orthocenter: case MType::Circumradius: case MType::Inradius:
        if (!opTriangle(s, ops, t)) return b.undefined();
        return triangleFormula(b, m.type, t);
    case MType::TriangleType: {
        if (!opTriangle(s, ops, t)) return b.undefined();
        Formula f = triangleFormula(b, m.type, t);
        f.lines.back() = value;
        return f;
    }
    case MType::Collinear: {
        if (!opTriangle(s, ops, t)) return b.undefined();
        b.line("det = (x₂-x₁)(y₃-y₁)-(x₃-x₁)(y₂-y₁) = 0 ?");
        const Q det = (num(t[1].x) - num(t[0].x)) * (num(t[2].y) - num(t[0].y)) - (num(t[2].x) - num(t[0].x)) * (num(t[1].y) - num(t[0].y));
        b.line("det = " + b.r(det));
        return b.done(value);
    }
    case MType::Concyclic: {
        ana::Pt f[4];
        for (std::size_t i = 0; i < 4; ++i) if (!opPoint(s, ops[i], f[i])) return b.undefined();
        b.line("il quarto punto sulla circonferenza per gli altri tre?");
        ana::Circle c;
        if (ana::circumcircle(f[0], f[1], f[2], c)) {
            b.line(circleGeneralText(c.x, c.y, c.r, b.fmt()));
            b.line("|DC| - r = " + b.n(ana::distance(f[3], {c.x, c.y}) - c.r));
        }
        return b.done(value);
    }
    case MType::Power: {
        if (!pointAnd([&](Id id) { return opCircle(s, id, c1, false); })) return b.undefined();
        b.line(std::string("p = (x₀-xC)") + kSq + "+(y₀-yC)" + kSq + "-r" + kSq);
        const Q r2 = num(c1.r * c1.r);
        b.line("p = (" + b.n(p.x) + "-" + b.p(c1.x) + ")" + kSq + "+(" + b.n(p.y) + "-" + b.p(c1.y) + ")" + kSq + "-" + b.r(r2));
        return b.done("p = " + b.r(sq(num(p.x) - num(c1.x)) + sq(num(p.y) - num(c1.y)) - r2));
    }
    case MType::CenterDistance:
        if (!twoCircles()) return b.undefined();
        return distance(b, {c1.x, c1.y}, {c2.x, c2.y}, "d");
    case MType::PencilParam: case MType::PencilCenter: case MType::PencilThrough: {
        PencilData pd;
        Id pencil = ops[0];
        if (m.type == MType::PencilThrough && ops.size() == 2 && !opPencil(s, pencil, pd)) pencil = ops[1];
        if (!opPencil(s, pencil, pd)) return b.undefined();
        if (pd.def == Def::PencilLine) b.line("y - y₀ = k(x - x₀),  P₀ = " + b.pt(pd.p0));
        else if (pd.def == Def::PencilParallel) {
            double mm, qq;
            bool vert;
            (void)ana::explicitForm(pd.base, mm, qq, vert);
            b.line(vert ? std::string("x = k") : "y = " + b.n(mm) + "x + k");
        } else b.line("f₁ + k·f₂ = 0  (k = -1: asse radicale)");
        if (m.type == MType::PencilParam) {
            std::string eq;
            b.line("k = " + b.n(pd.k));
            return b.done(pencilMemberText(pd, pd.k, b.fmt(), eq) ? eq : std::string("Undefined"));
        }
        if (m.type == MType::PencilCenter) return b.done(value);
        if (!opPoint(s, ops[pencil == ops[0] ? 1 : 0], p)) return b.undefined();
        Q k;
        if (pd.def == Def::PencilLine) {
            b.line("k = (yₚ-y₀)/(xₚ-x₀) = (" + b.n(p.y) + "-" + b.p(pd.p0.y) + ")/(" + b.n(p.x) + "-" + b.p(pd.p0.x) + ")");
            k = (num(p.y) - num(pd.p0.y)) / (num(p.x) - num(pd.p0.x));
        } else if (pd.def == Def::PencilParallel) {
            double mm, qq;
            bool vert;
            (void)ana::explicitForm(pd.base, mm, qq, vert);
            if (vert) { b.line("k = xₚ = " + b.n(p.x)); k = num(p.x); }
            else { b.line("k = yₚ - m·xₚ = " + b.n(p.y) + " - " + b.p(mm) + "·" + b.p(p.x)); k = num(p.y) - num(mm) * num(p.x); }
        } else {
            const double f1 = ana::power(p, pd.c1), f2 = ana::power(p, pd.c2);
            b.line("k = -f₁(P)/f₂(P) = -(" + b.n(f1) + ")/(" + b.n(f2) + ")");
            k = (num(0) - num(f1)) / num(f2);
        }
        return b.done("k = " + b.r(k) + ":  " + meas.text);
    }
    default: return b.undefined();
    }
}

Formula formulaIndex(int page) {
    static const char* const kPages[FormulaPages][9] = {
        {"Punti e rette", "d = √((x₂-x₁)²+(y₂-y₁)²)",
         "M = ((x₁+x₂)/2, (y₁+y₂)/2)", "m = (y₂-y₁)/(x₂-x₁)",
         "y - y₁ = m(x - x₁);  ax + by + c = 0, m = -a/b", "parallele: m₁ = m₂;  perpendicolari: m₁·m₂ = -1",
         "d(P, r) = |ax₀+by₀+c|/√(a²+b²)", "parallele: d = |c₂-c₁|/√(a²+b²)",
         "rapporto k: P = (A + kB)/(1 + k)"},
        {"Triangoli", "S = ½|(x₂-x₁)(y₃-y₁)-(x₃-x₁)(y₂-y₁)|",
         "Gauss: S = ½|Σ(xₖy'ₖ-x'ₖyₖ)|",
         "baricentro: G = (A + B + C)/3", "circocentro: |OA| = |OB| = |OC|", "incentro: I = (aA + bB + cC)/(a + b + c)",
         "ortocentro: H = A + B + C - 2O", "R = abc/(4S),  r = S/p", "Eulero: G, O, H;  nove punti: (O + H)/2, R/2"},
        {"Circonferenze", "(x-xC)²+(y-yC)² = r²", "x²+y²+αx+βy+γ = 0",
         "C = (-α/2, -β/2),  r = √(α²/4+β²/4-γ)", "potenza: p = |PC|² - r²",
         "retta: d(C, r) < r secante, = r tangente, > r esterna", "due circonferenze: d vs r₁+r₂ e |r₁-r₂|",
         "asse radicale: f₁ - f₂ = 0", "C = 2πr,  A = πr²"},
        {"Fasci", "proprio: y - y₀ = k(x - x₀)", "improprio: y = mx + k  (x = k)", "circonferenze: f₁ + k·f₂ = 0",
         "k = -1: asse radicale", "k per P: f₁(P) + k·f₂(P) = 0", "tangenti da P: T = C + r·rot(±α)(P-C)/|PC|",
         "tangenti comuni: d(C₁, t) = r₁, d(C₂, t) = r₂", "cos θ = (u·v)/(|u||v|)"},
        // v1.25.0 parti 6-7
        {"Parabola", "y = ax² + bx + c  (asse verticale)", "V = (-b/(2a), -Δ/(4a)),  Δ = b² - 4ac",
         "F = (-b/(2a), (1-Δ)/(4a))", "direttrice: y = -(1+Δ)/(4a)", "fuoco e direttrice: |PF| = d(P, d)",
         "p = d(F, d) = 1/(2|a|)", "Y² = 2pX  (X lungo l'asse dal vertice)", "e = 1"},
        {"Ellisse e iperbole", "ellisse: x²/a² + y²/b² = 1,  c² = a² - b²", "iperbole: x²/a² - y²/b² = 1,  c² = a² + b²",
         "fuochi (±c, 0);  vertici (±a, 0), (0, ±b)", "e = c/a  (ellisse < 1, iperbole > 1)",
         "direttrici: x = ±a²/c;  asintoti: y = ±(b/a)x", "ellisse: |PF₁| + |PF₂| = 2a",
         "iperbole: ||PF₁| - |PF₂|| = 2a;  xy = k equilatera", "S = πab;  p = b²/a"},
        {"Coniche e luoghi", "Ax² + Bxy + Cy² + Dx + Ey + F = 0", "B² - 4AC < 0 ellisse, = 0 parabola, > 0 iperbole",
         "rotazione degli assi: tan 2θ = B/(A - C)", "per 5 punti (mai 4 allineati): una sola conica",
         "tangente in P₀: la polare di P₀", "retta-conica: Δ > 0 secante, = 0 tangente, < 0 esterna",
         "luogo: 241 campioni del punto dipendente", "riconosciuto se il residuo è ≤ 1E-06"},
    };
    Formula f;
    const int pg = std::clamp(page, 0, FormulaPages - 1);
    f.title = kPages[pg][0];
    for (int i = 1; i < 9; ++i) f.lines.emplace_back(kPages[pg][i]);
    return f;
}
} // namespace fx::geo
