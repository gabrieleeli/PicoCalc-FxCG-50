// Nucleo di Geometry, v1.25.0 parti 6 e 7 (solo Pimoroni Pico Plus 2 W): coniche
// e luoghi geometrici come oggetti legati del grafo. La matematica e' quella
// comune a Conic Graphs (fx::conicmath, include/conic_math.hpp); qui ci sono
// solo il collegamento ai genitori, la forma calcolata (Shape) e la cache dei
// campioni del luogo. Definizioni e tolleranze: docs/reports/ANALISI_FONTI_v1.25.0.md
// §7.1 e §8. Un oggetto che non si puo' calcolare e' indefinito e torna appena
// la figura lo permette.
#include "geometry.hpp"
#include "conic_math.hpp"
#include "geometry_internal.hpp"
#include <algorithm>
#include <limits>

namespace fx::geo {
using namespace detail;
namespace cm = fx::conicmath;

// Campioni del luogo (NaN dove il punto dipendente e' indefinito) e curva riconosciuta.
// Rifatta a ogni ricalcolo e mai modificata: le istantanee di Undo la condividono.
struct LocusCache {
    std::vector<cm::Pt> pts;
    cm::Fit fit;
};

bool conicOf(const Object& o, cm::Canonical& c) noexcept {
    if (o.kind != Kind::Conic || !o.g.ok) return false;
    const auto& a = o.g.a;
    if (!(a[5] == 0 || a[5] == 1 || a[5] == 2)) return false;
    cm::Canonical k;
    k.type = static_cast<cm::Type>(static_cast<int>(a[5]));
    k.x = a[0]; k.y = a[1]; k.phi = a[2];
    if (k.type == cm::Type::Parabola) k.p = a[3];
    else { k.a = a[3]; k.b = a[4]; }
    if (!cm::valid(k)) return false;
    c = k;
    return true;
}
std::size_t locusSamples(const Object& o, const cm::Pt*& pts) noexcept {
    pts = nullptr;
    if (o.kind != Kind::Locus || !o.locus) return 0;
    pts = o.locus->pts.data();
    return o.locus->pts.size();
}
bool locusFit(const Object& o, cm::Fit& out) noexcept {
    if (o.kind != Kind::Locus || !o.g.ok || !o.locus) return false;
    out = o.locus->fit;
    return true;
}
bool locusRange(const State& s, Id motor, double& t0, double& t1) noexcept {
    const Object* m = find(s, motor);
    if (!m || m->kind != Kind::Point || m->def != Def::On || m->parents.size() != 1 || m->vars.size() != 1) return false;
    const Object* path = find(s, m->parents[0]);
    if (!path) return false;
    switch (path->kind) {
    case Kind::Segment: case Kind::Vector: case Kind::Arc: t0 = 0; t1 = 1; return true;
    case Kind::Ray: t0 = 0; t1 = 10; return true;
    case Kind::Line: t0 = -10; t1 = 10; return true;
    case Kind::Circle: t0 = 0; t1 = TwoPi; return true;
    case Kind::Function: t0 = MinT; t1 = MaxT; return true;
    case Kind::Conic: {
        cm::Canonical c;
        if (!conicOf(*path, c)) return false;
        cm::range(c, t0, t1);
        return true;
    }
    default: return false;
    }
}

namespace {
bool finitePt(cm::Pt p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x) < 1e150 && std::abs(p.y) < 1e150; }
bool setPt(Shape& g, cm::Pt p) noexcept {
    g.a[0] = p.x; g.a[1] = p.y;
    return finitePt(p);
}
// Retta del nucleo come due punti: il piede di anchor e un passo lungo la direzione
// orientata (D15: x crescenti, y crescenti se verticale), come le rette analitiche.
bool setLineShape(Shape& g, const cm::Line& l, cm::Pt anchor) noexcept {
    if (!std::isfinite(l.a) || !std::isfinite(l.b) || !std::isfinite(l.c) || (l.a == 0 && l.b == 0) || !finitePt(anchor)) return false;
    const cm::Pt p0 = cm::lineFoot(anchor, l), d = cm::lineDirection(l);
    const double len = std::max(1.0, 1e-9 * scaleOf({p0.x, p0.y}));
    g.a[0] = p0.x; g.a[1] = p0.y; g.a[2] = p0.x + len * d.x; g.a[3] = p0.y + len * d.y;
    for (int i = 0; i < 4; ++i) if (!std::isfinite(g.a[i]) || std::abs(g.a[i]) >= 1e150) return false;
    return true;
}
bool ptOf(const State& s, const Object& o, std::size_t i, cm::Pt& p) noexcept {
    const Shape* g = i < o.parents.size() ? shapeOf(s, o.parents[i]) : nullptr;
    if (!g) return false;
    p = {g->a[0], g->a[1]};
    return true;
}
bool lineOf(const State& s, const Object& o, std::size_t i, cm::Line& l) noexcept {
    const Shape* g = i < o.parents.size() ? shapeOf(s, o.parents[i]) : nullptr;
    return g && cm::lineThrough({g->a[0], g->a[1]}, {g->a[2], g->a[3]}, l);
}
bool conicParent(const State& s, const Object& o, std::size_t i, cm::Canonical& c) noexcept {
    const Object* p = i < o.parents.size() ? find(s, o.parents[i]) : nullptr;
    return p && conicOf(*p, c);
}

// ---- luogo (GA-79, GA-80) ------------------------------------------------------------------
// Rimette le forme della catena e il parametro del motore anche con un'eccezione.
struct ChainRestore {
    State& s;
    std::size_t motor;
    double t;
    const std::vector<std::size_t>& chain;
    const std::vector<Shape>& saved;
    ~ChainRestore() {
        s.objects[motor].vars[0] = t;
        for (std::size_t k = 0; k < chain.size(); ++k) s.objects[chain[k]].g = saved[k];
    }
};
bool evalLocus(State& s, Object& o) {
    o.locus.reset();
    if (o.parents.size() != 2) return false;
    const int im = indexOf(s, o.parents[0]), id = indexOf(s, o.parents[1]);
    if (im < 0 || id <= im) return false;
    double t0, t1;
    if (!locusRange(s, o.parents[0], t0, t1)) return false;
    // catena: gli oggetti tra il motore e il punto dipendente che dipendono dal motore e da
    // cui dipende il punto (ordine topologico = ordine del vettore)
    const std::size_t a = static_cast<std::size_t>(im), b = static_cast<std::size_t>(id), n = b - a + 1;
    std::vector<char> down(n, 0), up(n, 0);
    down[0] = 1;
    for (std::size_t i = a + 1; i <= b; ++i)
        for (Id p : s.objects[i].parents) { const int j = indexOf(s, p); if (j >= im && down[static_cast<std::size_t>(j) - a]) { down[i - a] = 1; break; } }
    if (!down[n - 1]) return false;                        // il punto non dipende dal motore
    up[n - 1] = 1;
    for (std::size_t i = b; i > a; --i) {
        if (!up[i - a]) continue;
        for (Id p : s.objects[i].parents) { const int j = indexOf(s, p); if (j >= im) up[static_cast<std::size_t>(j) - a] = 1; }
    }
    std::vector<std::size_t> chain;
    for (std::size_t i = a; i <= b; ++i)
        if (down[i - a] && up[i - a]) {
            if (s.objects[i].kind == Kind::Locus) return false;    // niente luoghi di luoghi
            chain.push_back(i);
        }
    std::vector<Shape> saved;
    saved.reserve(chain.size());
    for (std::size_t i : chain) saved.push_back(s.objects[i].g);
    auto cache = std::make_shared<LocusCache>();
    cache->pts.resize(LocusSamples);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::size_t good = 0;
    {
        ChainRestore restore{s, a, s.objects[a].vars[0], chain, saved};
        for (std::size_t k = 0; k < LocusSamples; ++k) {
            s.objects[a].vars[0] = t0 + (t1 - t0) * static_cast<double>(k) / static_cast<double>(LocusSamples - 1);
            for (std::size_t i : chain) evaluate(s, s.objects[i]);
            const Shape& g = s.objects[b].g;
            if (g.ok && std::isfinite(g.a[0]) && std::isfinite(g.a[1])) {
                cache->pts[k] = {g.a[0], g.a[1]};
                if (good++ == 0) { o.g.a[0] = g.a[0]; o.g.a[1] = g.a[1]; }
            } else cache->pts[k] = {nan, nan};
        }
    }
    if (good < 2) return false;
    cache->fit = cm::recognize(cache->pts.data(), cache->pts.size());
    o.locus = std::move(cache);
    return true;
}
} // namespace

namespace detail {
bool setConic(Shape& g, const cm::Canonical& c) noexcept {
    if (!cm::valid(c)) return false;
    const bool par = c.type == cm::Type::Parabola;
    g.a[0] = c.x; g.a[1] = c.y; g.a[2] = c.phi;
    g.a[3] = par ? c.p : c.a;
    g.a[4] = par ? 0 : c.b;
    g.a[5] = static_cast<double>(static_cast<int>(c.type));
    for (int i = 0; i < 5; ++i) if (!std::isfinite(g.a[i]) || std::abs(g.a[i]) >= 1e150) return false;
    const double size = par ? c.p : c.b;                     // conica schiacciata: indefinita
    return size > EpsCoincident * scaleOf({c.x, c.y, g.a[3]});
}
bool usesConic(const State& s, const Object& o) noexcept {
    if (o.def >= Def::ConicFD) return true;
    if (o.def != Def::TangentFrom && o.def != Def::TangentPoint) return false;
    const Object* p = o.parents.empty() ? nullptr : find(s, o.parents[0]);
    return p && p->kind == Kind::Conic;
}
bool evalConic(State& s, Object& o) {
    Shape& g = o.g;
    cm::Canonical c;
    cm::Pt p[5];
    cm::Line l[2];
    cm::Quadric q;
    switch (o.def) {
    case Def::ConicFD: return ptOf(s, o, 0, p[0]) && lineOf(s, o, 1, l[0]) && cm::parabolaFocusDirectrix(p[0], l[0], c) && setConic(g, c);
    case Def::ConicVF: return ptOf(s, o, 0, p[0]) && ptOf(s, o, 1, p[1]) && cm::parabolaVertexFocus(p[0], p[1], c) && setConic(g, c);
    case Def::EllipseFoci: case Def::HyperbolaFoci:
        if (!ptOf(s, o, 0, p[0]) || !ptOf(s, o, 1, p[1]) || !ptOf(s, o, 2, p[2])) return false;
        return (o.def == Def::EllipseFoci ? cm::ellipseFoci(p[0], p[1], p[2], c) : cm::hyperbolaFoci(p[0], p[1], p[2], c)) && setConic(g, c);
    case Def::Conic5:
        for (std::size_t i = 0; i < 5; ++i) if (!ptOf(s, o, i, p[i])) return false;
        return cm::through5(p, q) && cm::canonical(q, c) && setConic(g, c);
    case Def::ConicEq:
        return o.vars.size() == 6 && cm::canonical({o.vars[0], o.vars[1], o.vars[2], o.vars[3], o.vars[4], o.vars[5]}, c) && setConic(g, c);
    case Def::ConicFocus: return conicParent(s, o, 0, c) && o.flag < cm::foci(c, p) && setPt(g, p[o.flag]);
    case Def::ConicVertex: return conicParent(s, o, 0, c) && o.flag < cm::vertices(c, p) && setPt(g, p[o.flag]);
    case Def::ConicCenter: return conicParent(s, o, 0, c) && c.type != cm::Type::Parabola && setPt(g, cm::center(c));
    case Def::ConicAxis: return conicParent(s, o, 0, c) && o.flag < cm::axes(c, l) && setLineShape(g, l[o.flag], cm::center(c));
    case Def::ConicDirectrix: {
        if (!conicParent(s, o, 0, c) || o.flag >= cm::directrices(c, l)) return false;
        cm::Pt f[2];
        cm::foci(c, f);
        return setLineShape(g, l[o.flag], c.type == cm::Type::Parabola ? f[0] : f[o.flag]);
    }
    case Def::ConicAsymptote: return conicParent(s, o, 0, c) && o.flag < cm::asymptotes(c, l) && setLineShape(g, l[o.flag], cm::center(c));
    case Def::TangentPoint: return conicParent(s, o, 0, c) && ptOf(s, o, 1, p[0]) && cm::tangentPoint(c, p[0], o.flag, p[1]) && setPt(g, p[1]);
    case Def::TangentFrom:
        return conicParent(s, o, 0, c) && ptOf(s, o, 1, p[0]) && cm::tangentPoint(c, p[0], o.flag, p[1]) &&
               cm::tangentFrom(c, p[0], o.flag, l[0]) && setLineShape(g, l[0], p[1]);
    case Def::Locus: return evalLocus(s, o);
    default: return false;
    }
}
int conicIntersections(const State& s, const Object& o1, const Object& o2, V2 out[4]) {
    const bool firstIsConic = o1.kind == Kind::Conic;
    const Object& co = firstIsConic ? o1 : o2;
    const Object& other = firstIsConic ? o2 : o1;
    cm::Canonical c;
    Curve k;
    if (other.kind == Kind::Conic || !conicOf(co, c) || !curveOf(s, other, k)) return 0;
    int m = 0;
    if (k.line) {
        double t[2];
        const int n = cm::intersectLine(c, {k.p.x, k.p.y}, {k.d.x, k.d.y}, t);
        for (int i = 0; i < n; ++i)
            if (t[i] >= k.tmin - EpsParam && t[i] <= k.tmax + EpsParam) out[m++] = k.p + t[i] * k.d;
        return m;
    }
    double ang[4], key[4];
    const int n = cm::intersectCircle(c, {k.c.x, k.c.y}, k.r, ang);
    for (int i = 0; i < n; ++i) {
        if (!onArc(k, ang[i], EpsAngle)) continue;
        out[m] = k.c + k.r * dir(ang[i]);
        key[m++] = arcParam(k, ang[i]);
    }
    for (int i = 1; i < m; ++i)                              // ordine sulla circonferenza o sull'arco
        for (int j = i; j > 0 && key[j] < key[j - 1]; --j) { std::swap(key[j], key[j - 1]); std::swap(out[j], out[j - 1]); }
    return m;
}
bool conicTangent(const State& s, const Object& conic, const Object& point, Shape& g) {
    (void)s;
    cm::Canonical c;
    if (!conicOf(conic, c) || !point.g.ok) return false;
    double t;
    if (point.def == Def::On && !point.parents.empty() && point.parents[0] == conic.id && !point.vars.empty()) t = point.vars[0];
    else if (!cm::project(c, {point.g.a[0], point.g.a[1]}, t)) return false;
    cm::Pt q;
    cm::Line l;
    return cm::point(c, t, q) && cm::tangentAt(c, q, l) && setLineShape(g, l, q);
}
bool conicImage(const Object& src, const Shape& t, Shape& g) {
    cm::Canonical c, img;
    return conicOf(src, c) && cm::transform(c, t.a, img) && setConic(g, img);
}
bool conicPoint(const Object& conic, double t, double& x, double& y) noexcept {
    cm::Canonical c;
    cm::Pt p;
    if (!conicOf(conic, c) || !cm::point(c, t, p)) return false;
    x = p.x; y = p.y;
    return true;
}
bool conicProject(const Object& conic, double x, double y, double& t) noexcept {
    cm::Canonical c;
    return conicOf(conic, c) && cm::project(c, {x, y}, t);
}
double conicDistance(const Object& conic, double x, double y) noexcept {
    cm::Canonical c;
    double t;
    cm::Pt p;
    if (!conicOf(conic, c)) return HUGE_VAL;
    // distanza al primo ordine vicino alla curva (la selezione col puntatore guarda solo li')
    const double d = cm::distance(c, {x, y});
    if (d <= 0.25 * cm::scale(c) || !cm::project(c, {x, y}, t) || !cm::point(c, t, p)) return d;
    return std::hypot(p.x - x, p.y - y);
}
double locusDistance(const Object& locus, double x, double y) noexcept {
    const cm::Pt* p;
    const std::size_t n = locusSamples(locus, p);
    double best = HUGE_VAL;
    for (std::size_t i = 0; i + 1 < n; ++i) {
        if (!finitePt(p[i]) || !finitePt(p[i + 1])) continue;
        const V2 a{p[i].x, p[i].y}, d = V2{p[i + 1].x, p[i + 1].y} - a, q{x, y};
        const double dd = dot(d, d);
        const double t = dd > 0 ? std::clamp(dot(q - a, d) / dd, 0.0, 1.0) : 0;
        best = std::min(best, norm(q - (a + t * d)));
    }
    return best;
}
} // namespace detail
} // namespace fx::geo
