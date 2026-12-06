// Nucleo di Geometry (v1.19.0): Draw, Draw Spec, Construct, Transform,
// cancellazione, Clr Constraint, ordine di disegno e spostamenti. Ogni
// operazione ha la garanzia forte: con un errore lo stato resta quello di prima.
#include "geometry.hpp"
#include "conic_math.hpp"
#include "expression.hpp"
#include "geometry_analytic.hpp"
#include "geometry_internal.hpp"
#include <algorithm>
#include <cctype>

namespace fx::geo {
using namespace detail;

namespace {
// Transazione: con un'eccezione toglie gli oggetti aggiunti e rimette i contatori.
struct Txn {
    State& s;
    std::size_t size;
    Id nextId;
    std::uint16_t fig, label, seq;
    bool done{false};
    explicit Txn(State& st) : s(st), size(st.objects.size()), nextId(st.nextId), fig(st.nextFigure), label(st.nextLabel), seq(st.nextSeq) {}
    ~Txn() {
        if (done) return;
        s.objects.resize(size);
        s.nextId = nextId; s.nextFigure = fig; s.nextLabel = label; s.nextSeq = seq;
    }
    void commit() noexcept { done = true; }
};
const Object& obj(const State& s, Id id) {
    const Object* o = find(s, id);
    if (!o) fail("Argument ERROR: oggetto inesistente");
    return *o;
}
Kind kindOf(const State& s, Id id) { return obj(s, id).kind; }
bool isPoint(const State& s, Id id) { const Object* o = find(s, id); return o && o->kind == Kind::Point; }
Object point(Def def, std::vector<Id> parents, std::vector<double> vars) {
    Object o;
    o.kind = Kind::Point;
    o.def = def;
    o.parents = std::move(parents);
    o.vars = std::move(vars);
    return o;
}
Id addLabeledPoint(State& s, Object o, std::uint16_t figure) {
    o.label = nextPointLabel(s);
    o.figure = figure;
    return append(s, std::move(o));
}
// La figura nuova di un comando di disegno; i punti senza figura ne entrano a far parte.
std::uint16_t newFigure(State& s, const std::vector<Id>& points) {
    const std::uint16_t f = s.nextFigure++;
    if (s.nextFigure == 0) s.nextFigure = 1;
    for (Id p : points) if (Object* o = find(s, p)) if (o->figure == 0) o->figure = f;
    return f;
}
void requireDistinct(const State& s, Id a, Id b) {
    if (a == b) fail("Math ERROR: punti coincidenti");
    const Shape* ga = shapeOf(s, a);
    const Shape* gb = shapeOf(s, b);
    if (ga && gb && norm(pointOf(*ga) - pointOf(*gb)) <= EpsCoincident * scaleOf({ga->a[0], ga->a[1], gb->a[0], gb->a[1]}))
        fail("Math ERROR: punti coincidenti");
}
Id addShape(State& s, Kind kind, Def def, std::vector<Id> parents, std::uint8_t flag, std::uint16_t figure) {
    Object o;
    o.kind = kind;
    o.def = def;
    o.parents = std::move(parents);
    o.flag = flag;
    o.figure = figure;
    return append(s, std::move(o));
}
} // namespace

// ---- Draw -----------------------------------------------------------------------------
Id addPoint(State& s, double x, double y) {
    Txn t(s);
    const Id id = addLabeledPoint(s, point(Def::Free, {}, {x, y}), 0);
    t.commit();
    return id;
}
Id addPointOn(State& s, Id curve, double x, double y) {
    Txn t(s);
    if (!isCurve(kindOf(s, curve))) fail("Argument ERROR: selezionare una linea o una curva");
    double tt, px, py;
    if (!project(s, curve, x, y, tt, px, py)) fail("Math ERROR: curva indefinita");
    const Id id = addLabeledPoint(s, point(Def::On, {curve}, {tt}), 0);
    t.commit();
    return id;
}
Id addLine(State& s, Kind kind, Id a, Id b) {
    if (!isLineLike(kind)) fail("Argument ERROR: tipo di linea");
    if (!isPoint(s, a) || !isPoint(s, b)) fail("Argument ERROR: due punti");
    requireDistinct(s, a, b);
    Txn t(s);
    const Id id = addShape(s, kind, Def::TwoPoints, {a, b}, 0, newFigure(s, {a, b}));
    t.commit();
    return id;
}
Id addCircle(State& s, Id center, Id through) {
    if (!isPoint(s, center) || !isPoint(s, through)) fail("Argument ERROR: centro e punto della circonferenza");
    requireDistinct(s, center, through);
    Txn t(s);
    const Id id = addShape(s, Kind::Circle, Def::CircleCP, {center, through}, 0, newFigure(s, {center, through}));
    t.commit();
    return id;
}
Id addArc(State& s, Id center, Id start, double ex, double ey) {
    if (!isPoint(s, center) || !isPoint(s, start)) fail("Argument ERROR: centro, inizio e fine dell'arco");
    requireDistinct(s, center, start);
    const Shape* c = shapeOf(s, center);
    if (!c) fail("Math ERROR: centro indefinito");
    Txn t(s);
    const std::uint16_t f = newFigure(s, {center, start});
    const Id end = addLabeledPoint(s, point(Def::ArcEnd, {center, start}, {angleOf(V2{ex, ey} - pointOf(*c))}), f);
    const Id id = addShape(s, Kind::Arc, Def::ArcCSE, {center, start, end}, 0, f);
    t.commit();
    return id;
}
Id addSemicircle(State& s, Id a, Id b) {
    if (!isPoint(s, a) || !isPoint(s, b)) fail("Argument ERROR: estremi del diametro");
    requireDistinct(s, a, b);
    Txn t(s);
    const Id id = addShape(s, Kind::Arc, Def::Semicircle, {a, b}, 0, newFigure(s, {a, b}));
    t.commit();
    return id;
}
Id addArc3(State& s, Id a, Id m, Id b) {
    if (!isPoint(s, a) || !isPoint(s, m) || !isPoint(s, b)) fail("Argument ERROR: tre punti");
    requireDistinct(s, a, m); requireDistinct(s, m, b); requireDistinct(s, a, b);
    Txn t(s);
    const Id id = addShape(s, Kind::Arc, Def::Arc3, {a, m, b}, 0, newFigure(s, {a, m, b}));
    if (!defined(s, id)) fail("Math ERROR: punti allineati");
    t.commit();
    return id;
}
Id addPolygon(State& s, const std::vector<Id>& v, bool closed) {
    const std::size_t n = v.size();
    if (n < (closed ? 3u : 2u)) fail(closed ? "Argument ERROR: almeno 3 vertici" : "Argument ERROR: almeno 2 vertici");
    if (n > MaxVertices) fail("Argument ERROR: al piu' 50 vertici");
    for (Id p : v) if (!isPoint(s, p)) fail("Argument ERROR: vertici");
    const std::size_t sides = closed ? n : n - 1;
    for (std::size_t i = 0; i < sides; ++i) requireDistinct(s, v[i], v[(i + 1) % n]);
    checkRoom(s, sides + (closed ? 1 : 0));
    Txn t(s);
    const std::uint16_t f = newFigure(s, v);
    Id last = NoId;
    for (std::size_t i = 0; i < sides; ++i) last = addShape(s, Kind::Segment, Def::TwoPoints, {v[i], v[(i + 1) % n]}, 0, f);
    if (closed) last = addShape(s, Kind::Polygon, Def::PolygonV, v, 0, f);
    t.commit();
    return last;
}
Id addSpec(State& s, Spec spec, Box box, Box fitBox, int n) {
    if (spec == Spec::Ngon && (n < MinNgon || n > MaxNgon)) fail("Argument ERROR: da 3 a 12 lati");
    double l = std::min(box.x0, box.x1), r = std::max(box.x0, box.x1), b = std::min(box.y0, box.y1), tp = std::max(box.y0, box.y1);
    const double fw = std::abs(fitBox.x1 - fitBox.x0), fh = std::abs(fitBox.y1 - fitBox.y0);
    // Riquadro troppo piccolo (D17): la figura piu' grande che sta nella finestra.
    if (r - l < 0.02 * fw || tp - b < 0.02 * fh || !(r > l) || !(tp > b)) {
        const double cx = (fitBox.x0 + fitBox.x1) / 2, cy = (fitBox.y0 + fitBox.y1) / 2;
        l = cx - 0.4 * fw; r = cx + 0.4 * fw; b = cy - 0.4 * fh; tp = cy + 0.4 * fh;
        if (!(r > l) || !(tp > b)) fail("Argument ERROR: riquadro vuoto");
    }
    const double w = r - l, h = tp - b;
    checkRoom(s, spec == Spec::Ngon ? 2u * static_cast<std::size_t>(n) + 2 : 9u);
    Txn t(s);
    const std::uint16_t f = newFigure(s, {});
    std::vector<Id> v;
    auto freePt = [&](double x, double y) { return addLabeledPoint(s, point(Def::Free, {}, {x, y}), f); };
    switch (spec) {
    case Spec::Triangle:
        v = {freePt(l, b), freePt(r, b), freePt(l + 0.25 * w, tp)};
        break;
    case Spec::Isosceles: {
        const Id a = freePt(l, b), bb = freePt(r, b);
        v = {a, bb, addLabeledPoint(s, point(Def::IsoApex, {a, bb}, {h}), f)};
        break;
    }
    case Spec::Rectangle: {
        const Id a = freePt(l, b), bb = freePt(r, b);
        Object c = point(Def::RectVertex, {a, bb}, {h});
        const Id cc = addLabeledPoint(s, std::move(c), f);
        Object d = point(Def::RectVertex, {a, bb, cc}, {});
        d.flag2 = 1;
        v = {a, bb, cc, addLabeledPoint(s, std::move(d), f)};
        break;
    }
    case Spec::Square: {
        const double side = std::min(w, h);
        const Id a = freePt(l, b), bb = freePt(l + side, b);
        Object c = point(Def::SquareVertex, {a, bb}, {});
        Object d = point(Def::SquareVertex, {a, bb}, {});
        d.flag2 = 1;
        const Id cc = addLabeledPoint(s, std::move(c), f);
        v = {a, bb, cc, addLabeledPoint(s, std::move(d), f)};
        break;
    }
    case Spec::Ngon: {
        const double rad = std::min(w, h) / 2;
        const Id o = freePt((l + r) / 2, (b + tp) / 2);
        const Id v1 = freePt((l + r) / 2, (b + tp) / 2 + rad);
        v.push_back(v1);
        for (int k = 1; k < n; ++k) {
            Object p = point(Def::NgonVertex, {o, v1}, {});
            p.flag = static_cast<std::uint8_t>(n);
            p.flag2 = static_cast<std::uint8_t>(k);
            v.push_back(addLabeledPoint(s, std::move(p), f));
        }
        break;
    }
    }
    for (std::size_t i = 0; i < v.size(); ++i) addShape(s, Kind::Segment, Def::TwoPoints, {v[i], v[(i + 1) % v.size()]}, 0, f);
    const Id poly = addShape(s, Kind::Polygon, Def::PolygonV, v, 0, f);
    t.commit();
    return poly;
}
Id addFunction(State& s, const std::string& expression) {
    if (expression.empty()) fail("Syntax ERROR: funzione vuota");
    if (expression.size() > MaxFormula) fail("Argument ERROR: funzione troppo lunga");
    (void)parseExpression(expression);                 // Syntax ERROR con la posizione
    Txn t(s);
    Object o;
    o.kind = Kind::Function;
    o.def = Def::FunctionX;
    o.text = expression;
    o.showLabel = false;
    o.figure = newFigure(s, {});
    const Id id = append(s, std::move(o));
    t.commit();
    return id;
}
void setFunction(State& s, Id f, const std::string& expression) {
    Object* o = find(s, f);
    if (!o || o->kind != Kind::Function) fail("Argument ERROR: selezionare una funzione");
    if (expression.empty() || expression.size() > MaxFormula) fail("Argument ERROR: funzione");
    (void)parseExpression(expression);
    o->text = expression;
    recompute(s, {f});
}
Id addText(State& s, double x, double y, const std::string& text) {
    if (text.empty()) fail("Argument ERROR: testo vuoto");
    if (text.size() > MaxText) fail("Argument ERROR: al piu' 31 caratteri");
    Txn t(s);
    Object o;
    o.kind = Kind::Text;
    o.def = Def::TextAt;
    o.vars = {x, y};
    o.text = text;
    const Id id = append(s, std::move(o));
    t.commit();
    return id;
}
Id addMeasureText(State& s, const MSpec& m, double x, double y) {
    if (m.type == MType::Label || m.type == MType::Expression || m.type >= MType::Count || m.ops.empty() || m.ops.size() > MaxMeasureOps)
        fail("Argument ERROR: misura da incollare");
    std::vector<Id> parents = m.ops;
    Txn t(s);
    Object o;
    o.kind = Kind::Measure;
    o.def = Def::MeasureAt;
    o.flag = static_cast<std::uint8_t>(m.type);
    o.parents = std::move(parents);
    o.vars = {x, y};
    o.label = mtypeName(m.type);
    if (o.label.size() > MaxLabel) o.label.resize(MaxLabel);
    o.seq = s.nextSeq++;
    // i genitori devono avere un id minore: l'oggetto e' sempre l'ultimo
    const Id id = append(s, std::move(o));
    t.commit();
    return id;
}
namespace {
// "@3", "@3X", "@3Y" nel testo dell'espressione -> le misure incollate con quel numero.
std::vector<Id> expressionParents(const State& s, const std::string& f) {
    std::vector<Id> out;
    for (std::size_t i = 0; i < f.size(); ++i) {
        if (f[i] != '@') continue;
        std::size_t j = i + 1;
        unsigned n = 0;
        while (j < f.size() && std::isdigit(static_cast<unsigned char>(f[j])) && n < 100000) n = n * 10 + static_cast<unsigned>(f[j++] - '0');
        if (j == i + 1) fail("Syntax ERROR: @ senza numero");
        Id found = NoId;
        for (const auto& o : s.objects) if (o.kind == Kind::Measure && o.seq == n) found = o.id;
        if (found == NoId) fail("Argument ERROR: misura @" + std::to_string(n) + " inesistente");
        if (std::find(out.begin(), out.end(), found) == out.end()) out.push_back(found);
    }
    std::sort(out.begin(), out.end());
    if (out.size() > MaxColumns) fail("Argument ERROR: troppe misure");
    return out;
}
} // namespace
Id addExpression(State& s, double x, double y, const std::string& formula) {
    if (formula.empty() || formula.size() > MaxFormula) fail("Argument ERROR: espressione");
    Txn t(s);
    Object o;
    o.kind = Kind::Expression;
    o.def = Def::ExpressionAt;
    o.parents = expressionParents(s, formula);
    o.vars = {x, y};
    o.text = formula;
    o.label = "Expr";
    const Id id = append(s, std::move(o));
    t.commit();
    return id;
}

// ---- Draw > Analytic (v1.25.0) ---------------------------------------------------------
namespace {
Id addAnalytic(State& s, Kind kind, Def def, std::vector<Id> parents, std::vector<double> vars, std::uint8_t flag, const char* undefined) {
    Txn t(s);
    Object o;
    o.kind = kind;
    o.def = def;
    o.parents = std::move(parents);
    o.vars = std::move(vars);
    o.flag = flag;
    o.figure = newFigure(s, o.parents);
    const Id id = append(s, std::move(o));
    if (!defined(s, id)) fail(undefined);
    t.commit();
    return id;
}
void checkEquation(const std::string& equation) {
    if (equation.find_first_not_of(' ') == std::string::npos) fail("Syntax ERROR: equazione vuota");
}
} // namespace
Id addLineEquation(State& s, const std::string& equation) {
    checkEquation(equation);
    const ana::Line l = ana::lineEquation(equation);        // Syntax ERROR / Math ERROR: nulla si crea
    return addAnalytic(s, Kind::Line, Def::LineEq, {}, {l.a, l.b, l.c}, 0, "Math ERROR: retta indefinita");
}
Id addCircleEquation(State& s, const std::string& equation) {
    checkEquation(equation);
    const ana::Circle c = ana::circleEquation(equation);
    return addAnalytic(s, Kind::Circle, Def::CircleEq, {}, {c.x, c.y, c.r}, 0, "Math ERROR: circonferenza indefinita");
}
Id addLineSlope(State& s, Id p, double m, bool vertical) {
    if (!isPoint(s, p)) fail("Argument ERROR: selezionare un punto");
    if (!std::isfinite(m) || std::abs(m) >= 1e150) fail("Math ERROR: pendenza");
    if (!defined(s, p)) fail("Math ERROR: punto indefinito");
    return addAnalytic(s, Kind::Line, Def::PointSlope, {p}, {vertical ? 0.0 : m}, vertical ? 1 : 0, "Math ERROR: retta indefinita");
}
Id addCircle3(State& s, Id a, Id b, Id c) {
    if (!isPoint(s, a) || !isPoint(s, b) || !isPoint(s, c)) fail("Argument ERROR: tre punti");
    requireDistinct(s, a, b); requireDistinct(s, b, c); requireDistinct(s, a, c);
    return addAnalytic(s, Kind::Circle, Def::Circumcircle, {a, b, c}, {}, 0, "Math ERROR: punti allineati");
}
Id addCircle3(State& s, const double xy[6]) {
    for (int i = 0; i < 6; ++i) if (!std::isfinite(xy[i]) || std::abs(xy[i]) >= 1e150) fail("Math ERROR: coordinate");
    checkRoom(s, 4);
    Txn t(s);
    const Id a = addLabeledPoint(s, point(Def::Free, {}, {xy[0], xy[1]}), 0);
    const Id b = addLabeledPoint(s, point(Def::Free, {}, {xy[2], xy[3]}), 0);
    const Id c = addLabeledPoint(s, point(Def::Free, {}, {xy[4], xy[5]}), 0);
    const Id id = addCircle3(s, a, b, c);
    t.commit();
    return id;
}

// ---- Draw > Conic (v1.25.0, GA-72) ------------------------------------------------------
Id addConic(State& s, ConicBy by, const std::vector<Id>& sel) {
    for (Id id : sel) (void)obj(s, id);
    std::vector<Id> parents;
    Def def = Def::ConicFD;
    const char* undefined = "Math ERROR: conica indefinita";
    auto points = [&](std::size_t n, const char* what) {
        if (sel.size() != n) fail(what);
        for (Id id : sel) if (!isPoint(s, id)) fail(what);
        for (std::size_t i = 0; i < n; ++i) for (std::size_t j = i + 1; j < n; ++j) if (sel[i] == sel[j]) fail("Math ERROR: punti coincidenti");
        parents = sel;
    };
    switch (by) {
    case ConicBy::FocusDirectrix: {
        if (sel.size() != 2) fail("Argument ERROR: selezionare il fuoco e la direttrice");
        const bool firstPoint = isPoint(s, sel[0]);
        const Id f = firstPoint ? sel[0] : sel[1], d = firstPoint ? sel[1] : sel[0];
        if (!isPoint(s, f) || !isLineLike(kindOf(s, d))) fail("Argument ERROR: selezionare il fuoco e la direttrice");
        parents = {f, d};
        def = Def::ConicFD;
        undefined = "Math ERROR: il fuoco e' sulla direttrice";
        break;
    }
    case ConicBy::VertexFocus:
        points(2, "Argument ERROR: selezionare il vertice e il fuoco");
        requireDistinct(s, sel[0], sel[1]);
        def = Def::ConicVF;
        break;
    case ConicBy::EllipseFoci:
        points(3, "Argument ERROR: selezionare i due fuochi e un punto");
        def = Def::EllipseFoci;
        undefined = "Math ERROR: il punto e' sul segmento dei fuochi";
        break;
    case ConicBy::HyperbolaFoci:
        points(3, "Argument ERROR: selezionare i due fuochi e un punto");
        requireDistinct(s, sel[0], sel[1]);
        def = Def::HyperbolaFoci;
        undefined = "Math ERROR: iperbole indefinita (punto sull'asse o sulla retta dei fuochi)";
        break;
    case ConicBy::FivePoints:
        points(5, "Argument ERROR: selezionare cinque punti");
        def = Def::Conic5;
        undefined = "Math ERROR: conica degenere o non unica (punti allineati)";
        break;
    }
    // parents con id crescenti? no: l'ordine dei genitori ha un significato (fuoco, vertice...)
    return addAnalytic(s, Kind::Conic, def, parents, {}, 0, undefined);
}
Id addConicEquation(State& s, const std::string& equation) {
    checkEquation(equation);
    const ana::Quadric q = ana::analyze(equation);            // Syntax ERROR / Math ERROR: nulla si crea
    if (q.A == 0 && q.B == 0 && q.C == 0) fail("Math ERROR: equazione di primo grado (non e' una conica)");
    conicmath::Canonical c;
    if (!conicmath::canonical(q, c)) fail("Math ERROR: conica degenere o immaginaria");
    return addAnalytic(s, Kind::Conic, Def::ConicEq, {}, {q.A, q.B, q.C, q.D, q.E, q.F}, 0, "Math ERROR: conica indefinita");
}

// ---- Construct ------------------------------------------------------------------------
namespace {
// Vertici di un triangolo: tre punti (nell'ordine di selezione) o un poligono di tre vertici.
bool triangleOf(const State& s, const std::vector<Id>& sel, Id v[3]) {
    if (sel.size() == 3 && isPoint(s, sel[0]) && isPoint(s, sel[1]) && isPoint(s, sel[2])) { v[0] = sel[0]; v[1] = sel[1]; v[2] = sel[2]; return true; }
    if (sel.size() == 1) {
        const Object& o = obj(s, sel[0]);
        if (o.kind == Kind::Polygon && o.parents.size() == 3) { v[0] = o.parents[0]; v[1] = o.parents[1]; v[2] = o.parents[2]; return true; }
    }
    return false;
}
ana::Pt anaPoint(const State& s, Id id) {
    const Shape* g = shapeOf(s, id);
    if (!g) fail("Math ERROR: punto indefinito");
    return {g->a[0], g->a[1]};
}
void requireTriangle(const State& s, Id a, Id b, Id c) {
    if (!ana::triangle(anaPoint(s, a), anaPoint(s, b), anaPoint(s, c))) fail("Math ERROR: triangolo degenere");
}
} // namespace
std::vector<Id> construct(State& s, Construct c, const std::vector<Id>& sel, double x, double y, double k) {
    for (Id id : sel) (void)obj(s, id);
    auto count = [&](bool (*pred)(Kind)) { std::size_t n = 0; for (Id id : sel) n += pred(kindOf(s, id)); return n; };
    auto pick = [&](bool (*pred)(Kind), std::size_t k = 0) { for (Id id : sel) if (pred(kindOf(s, id)) && k-- == 0) return id; return NoId; };
    auto isPt = [](Kind k) { return k == Kind::Point; };
    auto isLn = [](Kind k) { return isLineLike(k); };
    auto isSeg = [](Kind k) { return k == Kind::Segment || k == Kind::Vector; };
    auto isCut = [](Kind k) { return isLineLike(k) || k == Kind::Circle || k == Kind::Arc || k == Kind::Conic; };
    auto isTan = [](Kind k) { return k == Kind::Circle || k == Kind::Arc || k == Kind::Function || k == Kind::Conic; };
    Txn t(s);
    std::vector<Id> out;
    switch (c) {
    case Construct::PerpBisector: case Construct::Midpoint: {
        std::vector<Id> parents;
        if (sel.size() == 1 && count(isSeg) == 1) parents = {sel[0]};
        else if (sel.size() == 2 && count(isPt) == 2) { requireDistinct(s, sel[0], sel[1]); parents = {std::min(sel[0], sel[1]), std::max(sel[0], sel[1])}; }
        else fail("Argument ERROR: selezionare un segmento (o un lato) oppure due punti");
        if (c == Construct::Midpoint) out.push_back(addLabeledPoint(s, point(Def::Midpoint, parents, {}), 0));
        else out.push_back(addShape(s, Kind::Line, Def::PerpBisector, parents, 0, 0));
        break;
    }
    case Construct::Perpendicular: case Construct::Parallel: {
        if (sel.size() != 2 || count(isLn) != 1 || count(isPt) != 1) fail("Argument ERROR: selezionare una linea e un punto");
        out.push_back(addShape(s, Kind::Line, c == Construct::Parallel ? Def::Parallel : Def::Perpendicular, {pick(isLn), pick(isPt)}, 0, 0));
        break;
    }
    case Construct::Intersection: {
        if (sel.size() != 2 || count(isCut) != 2) fail("Argument ERROR: selezionare due linee, circonferenze, archi o coniche");
        const Id a = std::min(sel[0], sel[1]), b = std::max(sel[0], sel[1]);
        const bool twoLines = isLineLike(kindOf(s, a)) && isLineLike(kindOf(s, b));
        // v1.25.0: conica e linea 2 punti, conica e circonferenza/arco 4; due coniche no
        const bool ca = kindOf(s, a) == Kind::Conic, cb = kindOf(s, b) == Kind::Conic;
        if (ca && cb) fail("Argument ERROR: intersezione di due coniche non disponibile");
        const bool four = (ca && !isLineLike(kindOf(s, b))) || (cb && !isLineLike(kindOf(s, a)));
        bool any = false;
        for (std::uint8_t k = 0; k < (twoLines ? 1 : four ? 4 : 2); ++k) {
            Object p = point(Def::Intersection, {a, b}, {});
            p.flag = k;
            const Id id = addLabeledPoint(s, std::move(p), 0);
            out.push_back(id);
            any = any || defined(s, id);
        }
        if (!any) fail("Math ERROR: nessuna intersezione");
        break;
    }
    case Construct::AngleBisector: {
        if (sel.size() != 2 || count(isLn) != 2) fail("Argument ERROR: selezionare due linee");
        for (std::uint8_t k = 0; k < 2; ++k) out.push_back(addShape(s, Kind::Line, Def::AngleBisector, {sel[0] < sel[1] ? sel[0] : sel[1], sel[0] < sel[1] ? sel[1] : sel[0]}, k, 0));
        if (!defined(s, out[0])) fail("Math ERROR: le linee non si incontrano");
        break;
    }
    case Construct::Tangent: {
        const Id cu = pick(isTan);
        if (cu == NoId || sel.size() > 2 || count(isTan) != 1 || (sel.size() == 2 && count(isPt) != 1)) fail("Argument ERROR: selezionare una circonferenza, un arco, una funzione o una conica");
        Id p = pick(isPt);
        if (p != NoId) {
            // il punto scelto deve stare sulla curva: se e' gia' legato a lei lo si usa
            const Object& po = obj(s, p);
            if (!(po.def == Def::On && po.parents[0] == cu)) {
                const Shape* g = shapeOf(s, p);
                if (!g) fail("Math ERROR: punto indefinito");
                x = g->a[0]; y = g->a[1];
                p = NoId;
            }
        }
        if (p == NoId) { p = addPointOn(s, cu, x, y); out.push_back(p); }
        out.push_back(addShape(s, Kind::Line, Def::Tangent, {cu, p}, 0, 0));
        if (!defined(s, out.back())) fail("Math ERROR: tangente non definita in questo punto");
        break;
    }
    case Construct::AttachedAngle: {
        if (sel.size() != 2 || count(isLn) != 2) fail("Argument ERROR: selezionare due lati");
        Object m;
        m.kind = Kind::Measure;
        m.def = Def::MeasureAt;
        m.flag = static_cast<std::uint8_t>(MType::Angle);
        m.flag2 = 1;
        m.parents = sel;
        m.vars = {x, y};
        m.label = mtypeName(MType::Angle);
        m.seq = s.nextSeq++;
        out.push_back(append(s, std::move(m)));
        break;
    }
    // ---- v1.25.0: scheda Triangle ----
    case Construct::Centroid: case Construct::Circumcenter: case Construct::Incenter: case Construct::Orthocenter:
    case Construct::Circumcircle: case Construct::Incircle: case Construct::NinePoint: case Construct::EulerLine: {
        Id v[3];
        if (!triangleOf(s, sel, v)) fail("Argument ERROR: selezionare tre punti o un triangolo");
        requireDistinct(s, v[0], v[1]); requireDistinct(s, v[1], v[2]); requireDistinct(s, v[0], v[2]);
        requireTriangle(s, v[0], v[1], v[2]);
        const std::vector<Id> pv{v[0], v[1], v[2]};
        switch (c) {
        case Construct::Centroid: out.push_back(addLabeledPoint(s, point(Def::Centroid, pv, {}), 0)); break;
        case Construct::Circumcenter: out.push_back(addLabeledPoint(s, point(Def::Circumcenter, pv, {}), 0)); break;
        case Construct::Incenter: out.push_back(addLabeledPoint(s, point(Def::Incenter, pv, {}), 0)); break;
        case Construct::Orthocenter: out.push_back(addLabeledPoint(s, point(Def::Orthocenter, pv, {}), 0)); break;
        case Construct::Circumcircle: out.push_back(addShape(s, Kind::Circle, Def::Circumcircle, pv, 0, 0)); break;
        case Construct::Incircle: out.push_back(addShape(s, Kind::Circle, Def::Incircle, pv, 0, 0)); break;
        case Construct::NinePoint: out.push_back(addShape(s, Kind::Circle, Def::NinePoint, pv, 0, 0)); break;
        default: out.push_back(addShape(s, Kind::Line, Def::EulerLine, pv, 0, 0)); break;
        }
        if (!defined(s, out.back())) fail(c == Construct::EulerLine ? "Math ERROR: retta di Eulero indefinita (triangolo equilatero)" : "Math ERROR: triangolo degenere");
        break;
    }
    case Construct::Altitude: case Construct::Median: {
        // il vertice P e il lato opposto: {P, lato}, {P, B, C} o {triangolo, P}
        Id p = NoId, side = NoId, b = NoId, cc = NoId;
        if (sel.size() == 2 && count(isPt) == 1 && count(isLn) == 1) { p = pick(isPt); side = pick(isLn); }
        else if (sel.size() == 3 && count(isPt) == 3) { p = sel[0]; b = sel[1]; cc = sel[2]; }
        else if (sel.size() == 2 && count(isPt) == 1 && kindOf(s, sel[0] == pick(isPt) ? sel[1] : sel[0]) == Kind::Polygon) {
            p = pick(isPt);
            const Object& poly = obj(s, sel[0] == p ? sel[1] : sel[0]);
            if (poly.parents.size() != 3) fail("Argument ERROR: il poligono deve essere un triangolo");
            for (Id q : poly.parents) if (q != p) (b == NoId ? b : cc) = q;
            if (cc == NoId || std::find(poly.parents.begin(), poly.parents.end(), p) == poly.parents.end()) fail("Argument ERROR: selezionare un vertice del triangolo");
        } else fail("Argument ERROR: selezionare il vertice e il lato opposto, o tre punti (il vertice per primo)");
        if (side != NoId) {
            const Object& so = obj(s, side);
            if (so.def != Def::TwoPoints && c == Construct::Median) fail("Argument ERROR: il lato deve essere un segmento");
            const Shape* g = shapeOf(s, side);
            if (!g) fail("Math ERROR: lato indefinito");
            if (!ana::triangle(anaPoint(s, p), {g->a[0], g->a[1]}, {g->a[2], g->a[3]})) fail("Math ERROR: triangolo degenere");
        } else {
            requireDistinct(s, b, cc);
            requireTriangle(s, p, b, cc);
        }
        Id q;
        if (c == Construct::Altitude) {
            q = addLabeledPoint(s, side != NoId ? point(Def::Foot, {side, p}, {}) : point(Def::Foot, {p, b, cc}, {}), 0);
        } else {
            if (side != NoId && !isSeg(kindOf(s, side))) fail("Argument ERROR: il lato deve essere un segmento");
            q = addLabeledPoint(s, side != NoId ? point(Def::Midpoint, {side}, {}) : point(Def::Midpoint, {std::min(b, cc), std::max(b, cc)}, {}), 0);
        }
        out.push_back(q);
        out.push_back(addShape(s, Kind::Segment, Def::TwoPoints, {p, q}, 0, 0));
        if (!defined(s, q) || !defined(s, out.back())) fail("Math ERROR: triangolo degenere");
        break;
    }
    // ---- v1.25.0: scheda Analytic ----
    case Construct::Foot: {
        Object f;
        if (sel.size() == 2 && count(isPt) == 1 && count(isLn) == 1) f = point(Def::Foot, {pick(isLn), pick(isPt)}, {});
        else if (sel.size() == 3 && count(isPt) == 3) { requireDistinct(s, sel[1], sel[2]); f = point(Def::Foot, {sel[0], sel[1], sel[2]}, {}); }
        else fail("Argument ERROR: selezionare una linea e un punto");
        out.push_back(addLabeledPoint(s, std::move(f), 0));
        if (!defined(s, out.back())) fail("Math ERROR: piede indefinito");
        break;
    }
    case Construct::RatioPoint: {
        std::vector<Id> parents;
        if (sel.size() == 1 && count(isSeg) == 1) parents = {sel[0]};
        else if (sel.size() == 2 && count(isPt) == 2) { requireDistinct(s, sel[0], sel[1]); parents = {sel[0], sel[1]}; }
        else fail("Argument ERROR: selezionare un segmento oppure due punti");
        if (!std::isfinite(k) || std::abs(k) >= 1e150) fail("Math ERROR: valore di k");
        if (std::abs(1 + k) <= ana::EpsDegenerate) fail("Math ERROR: k = -1 (nessun punto)");
        out.push_back(addLabeledPoint(s, point(Def::RatioPoint, parents, {k}), 0));
        if (!defined(s, out.back())) fail("Math ERROR: punto indefinito");
        break;
    }
    case Construct::TangentsFrom: {
        auto isCirc = [](Kind kk) { return kk == Kind::Circle || kk == Kind::Conic; };     // v1.25.0: anche una conica (GA-24)
        if (sel.size() != 2 || count(isCirc) != 1 || count(isPt) != 1) fail("Argument ERROR: selezionare una circonferenza (o una conica) e un punto");
        const Id ci = pick(isCirc), p = pick(isPt);
        bool any = false;
        for (std::uint8_t br = 0; br < 2; ++br) {
            Object tp = point(Def::TangentPoint, {ci, p}, {});
            tp.flag = br;
            out.push_back(addLabeledPoint(s, std::move(tp), 0));
        }
        for (std::uint8_t br = 0; br < 2; ++br) {
            out.push_back(addShape(s, Kind::Line, Def::TangentFrom, {ci, p}, br, 0));
            any = any || defined(s, out.back());
        }
        if (!any) fail(kindOf(s, ci) == Kind::Conic ? "Math ERROR: nessuna tangente da questo punto" : "Math ERROR: il punto e' interno alla circonferenza");
        break;
    }
    case Construct::RadicalAxis: case Construct::CommonTangents: case Construct::PencilCircles: {
        auto isCirc = [](Kind kk) { return kk == Kind::Circle; };
        if (sel.size() != 2 || count(isCirc) != 2) fail("Argument ERROR: selezionare due circonferenze");
        if (c == Construct::RadicalAxis) {
            out.push_back(addShape(s, Kind::Line, Def::RadicalAxis, {sel[0], sel[1]}, 0, 0));
            if (!defined(s, out.back())) fail("Math ERROR: circonferenze concentriche");
        } else if (c == Construct::CommonTangents) {
            bool any = false;
            for (std::uint8_t w = 0; w < 4; ++w) {
                out.push_back(addShape(s, Kind::Line, Def::CommonTangent, {sel[0], sel[1]}, w, 0));
                any = any || defined(s, out.back());
            }
            if (!any) fail("Math ERROR: nessuna tangente comune");
        } else {
            if (!std::isfinite(k) || std::abs(k) >= 1e150) fail("Math ERROR: valore di k");
            Object o;
            o.kind = Kind::Circle;
            o.def = Def::PencilCircle;
            o.parents = {sel[0], sel[1]};
            o.vars = {k};
            out.push_back(append(s, std::move(o)));
            if (!defined(s, out.back())) fail(std::abs(1 + k) <= ana::EpsDegenerate ? "Math ERROR: k = -1 (asse radicale)" : "Math ERROR: membro del fascio indefinito");
        }
        break;
    }
    case Construct::PencilProper: case Construct::PencilImproper: {
        if (!std::isfinite(k) || std::abs(k) >= 1e150) fail("Math ERROR: valore di k");
        Object o;
        o.kind = Kind::Line;
        o.vars = {k};
        if (c == Construct::PencilProper) {
            if (sel.size() != 1 || count(isPt) != 1) fail("Argument ERROR: selezionare il centro del fascio");
            o.def = Def::PencilLine;
        } else {
            if (sel.size() != 1 || count(isLn) != 1) fail("Argument ERROR: selezionare la retta base");
            o.def = Def::PencilParallel;
        }
        o.parents = {sel[0]};
        out.push_back(append(s, std::move(o)));
        if (!defined(s, out.back())) fail("Math ERROR: retta del fascio indefinita");
        break;
    }
    // ---- v1.25.0 parti 6-7: elementi legati della conica (GA-75) e luogo (GA-79)
    case Construct::ConicFoci: case Construct::ConicVertices: case Construct::ConicCenter:
    case Construct::ConicAxes: case Construct::ConicDirectrices: case Construct::ConicAsymptotes: {
        if (sel.size() != 1 || kindOf(s, sel[0]) != Kind::Conic) fail("Argument ERROR: selezionare una conica");
        conicmath::Canonical cn;
        if (!conicOf(obj(s, sel[0]), cn)) fail("Math ERROR: conica indefinita");
        conicmath::Pt pts[4];
        conicmath::Line lines[2];
        int n = 0;
        Def def = Def::ConicFocus;
        bool points = true;
        switch (c) {
        case Construct::ConicFoci: n = conicmath::foci(cn, pts); def = Def::ConicFocus; break;
        case Construct::ConicVertices: n = conicmath::vertices(cn, pts); def = Def::ConicVertex; break;
        case Construct::ConicCenter:
            if (cn.type == conicmath::Type::Parabola) fail("Math ERROR: la parabola non ha centro");
            n = 1; def = Def::ConicCenter; break;
        case Construct::ConicAxes: n = conicmath::axes(cn, lines); def = Def::ConicAxis; points = false; break;
        case Construct::ConicDirectrices:
            n = conicmath::directrices(cn, lines); def = Def::ConicDirectrix; points = false;
            if (n == 0) fail("Math ERROR: la circonferenza non ha direttrici");
            break;
        default:
            n = conicmath::asymptotes(cn, lines); def = Def::ConicAsymptote; points = false;
            if (n == 0) fail("Math ERROR: solo l'iperbole ha asintoti");
            break;
        }
        for (int k = 0; k < n; ++k) {
            if (points) {
                Object p = point(def, {sel[0]}, {});
                p.flag = static_cast<std::uint8_t>(k);
                out.push_back(addLabeledPoint(s, std::move(p), 0));
            } else out.push_back(addShape(s, Kind::Line, def, {sel[0]}, static_cast<std::uint8_t>(k), 0));
        }
        break;
    }
    case Construct::Locus: {
        if (sel.size() != 2 || count(isPt) != 2) fail("Argument ERROR: selezionare il punto motore (su un percorso) e il punto del luogo");
        Id m = sel[0], d = sel[1];
        if (obj(s, m).def != Def::On && obj(s, d).def == Def::On && isAncestor(s, d, m)) std::swap(m, d);   // ordine indifferente
        if (obj(s, m).def != Def::On) fail("Argument ERROR: il punto motore deve stare su un percorso (Point on Object)");
        if (m == d || !isAncestor(s, m, d)) fail("Argument ERROR: il punto del luogo non dipende dal punto motore");
        for (Id id : descendants(s, {m}))
            if (kindOf(s, id) == Kind::Locus && isAncestor(s, id, d)) fail("Argument ERROR: luogo di un luogo non disponibile");
        out.push_back(addShape(s, Kind::Locus, Def::Locus, {m, d}, 0, 0));
        if (!defined(s, out.back())) fail("Math ERROR: luogo indefinito");
        break;
    }
    }
    t.commit();
    return out;
}

// ---- Transform ------------------------------------------------------------------------
namespace {
bool pointBased(Def d) { return d == Def::TwoPoints || d == Def::CircleCP || d == Def::ArcCSE || d == Def::Semicircle || d == Def::Arc3 || d == Def::PolygonV; }
} // namespace
std::vector<Id> transform(State& s, TType tt, const std::vector<Id>& sel, Id ref, double p0, double p1) {
    for (Id id : sel) (void)obj(s, id);
    Object tr;
    tr.kind = Kind::Transform;
    tr.showLabel = false;
    switch (tt) {
    case TType::Reflection:
        if (ref == NoId || !isLineLike(kindOf(s, ref))) fail("Argument ERROR: selezionare l'asse (segmento, retta, semiretta o lato)");
        tr.def = Def::Reflect; tr.parents = {ref}; break;
    case TType::Translation:
        if (!std::isfinite(p0) || !std::isfinite(p1)) fail("Math ERROR: valori della traslazione");
        tr.def = Def::Translate; tr.vars = {p0, p1}; break;
    case TType::TransVec:
        if (ref == NoId || kindOf(s, ref) != Kind::Vector) fail("Argument ERROR: selezionare un vettore");
        tr.def = Def::TranslateVec; tr.parents = {ref}; break;
    case TType::Rotation:
        if (ref == NoId || kindOf(s, ref) != Kind::Point) fail("Argument ERROR: selezionare il centro di rotazione");
        if (!std::isfinite(p0)) fail("Math ERROR: angolo");
        tr.def = Def::Rotate; tr.parents = {ref}; tr.vars = {toRadians(s.options, p0)}; break;
    case TType::Dilation:
        if (ref == NoId || kindOf(s, ref) != Kind::Point) fail("Argument ERROR: selezionare il centro della dilatazione");
        if (!(std::abs(p0) >= MinDilation && std::abs(p0) <= MaxDilation)) fail("Argument ERROR: fattore con 0.1 <= |k| <= 10");
        tr.def = Def::Dilate; tr.parents = {ref}; tr.vars = {p0}; break;
    case TType::Symmetry:
        if (ref == NoId || kindOf(s, ref) != Kind::Point) fail("Argument ERROR: selezionare il centro");
        tr.def = Def::Symmetry; tr.parents = {ref}; break;
    }
    // Oggetti da trasformare: la selezione, le figure dei poligoni scelti e i vertici delle figure.
    std::vector<char> mark(s.objects.size(), 0);
    bool onlyFunctions = !sel.empty();
    for (Id id : sel) {
        const Object& o = obj(s, id);
        if (o.kind == Kind::Function) continue;
        if (o.kind == Kind::Text || o.kind == Kind::Measure || o.kind == Kind::Expression || o.kind == Kind::Transform || o.kind == Kind::Locus) continue;
        onlyFunctions = false;
        mark[at(s, id)] = 1;
        if (o.kind == Kind::Polygon && o.figure != 0)
            for (std::size_t i = 0; i < s.objects.size(); ++i)
                if (s.objects[i].figure == o.figure && (isLineLike(s.objects[i].kind) || s.objects[i].kind == Kind::Point)) mark[i] = 1;
    }
    if (onlyFunctions && !sel.empty()) fail("Argument ERROR: f(x) non trasformabile");
    for (std::size_t i = 0; i < s.objects.size(); ++i) {
        if (!mark[i] || !pointBased(s.objects[i].def)) continue;
        for (Id p : s.objects[i].parents) mark[at(s, p)] = 1;
    }
    if (std::find(mark.begin(), mark.end(), 1) == mark.end()) fail("Argument ERROR: selezionare le figure da trasformare");
    std::size_t need = 1;
    for (char m : mark) need += m != 0;
    checkRoom(s, need);
    Txn t(s);
    const Id tid = append(s, std::move(tr));
    if (!defined(s, tid)) fail("Math ERROR: trasformazione indefinita");
    const std::uint16_t f = newFigure(s, {});
    std::vector<std::pair<Id, Id>> img;
    auto imageOf = [&](Id id) { for (auto& p : img) if (p.first == id) return p.second; return NoId; };
    std::vector<Id> out;
    const std::size_t n = mark.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!mark[i]) continue;
        const Object src = s.objects[i];                 // copia: append puo' riallocare
        Object o;
        o.kind = src.kind;
        o.style = src.style;
        o.figure = f;
        if (!src.label.empty()) { o.label = src.label + "'"; if (o.label.size() > MaxLabel) o.label.resize(MaxLabel); }
        o.showLabel = src.showLabel;
        if (src.kind == Kind::Point) {
            o.def = Def::Image;
            o.parents = {src.id, tid};
        } else if (pointBased(src.def)) {
            bool all = true;
            for (Id p : src.parents) all = all && imageOf(p) != NoId;
            if (!all) continue;
            o.def = src.def;
            for (Id p : src.parents) o.parents.push_back(imageOf(p));
            o.flag = src.flag;
            if (tt == TType::Reflection && (src.def == Def::ArcCSE || src.def == Def::Semicircle)) o.flag ^= 1;
        } else if (isLineLike(src.kind) || src.kind == Kind::Circle || src.kind == Kind::Arc || src.kind == Kind::Conic) {   // v1.25.0: coniche (GA-78)
            o.def = Def::ImageCurve;
            o.parents = {src.id, tid};
        } else continue;
        const Id id = append(s, std::move(o));
        img.emplace_back(src.id, id);
        out.push_back(id);
    }
    t.commit();
    return out;
}

// ---- Edit -----------------------------------------------------------------------------
namespace detail {
void removeReferences(State& s, const std::vector<char>& gone) {
    (void)gone;
    auto missing = [&](Id id) { return indexOf(s, id) < 0; };
    auto specGone = [&](const MSpec& m) { for (Id id : m.ops) if (missing(id)) return true; return false; };
    s.locks.erase(std::remove_if(s.locks.begin(), s.locks.end(), [&](const Lock& l) { return specGone(l.m); }), s.locks.end());
    s.animations.erase(std::remove_if(s.animations.begin(), s.animations.end(), [&](const Animation& a) { return missing(a.point) || missing(a.path); }), s.animations.end());
    s.traced.erase(std::remove_if(s.traced.begin(), s.traced.end(), missing), s.traced.end());
    const std::size_t cols = s.columns.size();
    std::vector<char> keep(cols, 1);
    bool changed = false;
    for (std::size_t c = 0; c < cols; ++c) if (specGone(s.columns[c].m)) { keep[c] = 0; changed = true; }
    if (changed) {
        std::vector<TableColumn> nc;
        std::vector<double> nt;
        for (std::size_t c = 0; c < cols; ++c) if (keep[c]) nc.push_back(s.columns[c]);
        for (std::size_t r = 0; r < s.tableRows; ++r)
            for (std::size_t c = 0; c < cols; ++c) if (keep[c]) nt.push_back(s.table[r * cols + c]);
        s.columns = std::move(nc);
        s.table = std::move(nt);
        if (s.columns.empty()) { s.table.clear(); s.tableRows = 0; }
    }
}
} // namespace detail
std::size_t remove(State& s, const std::vector<Id>& ids) {
    const auto gone = descendants(s, ids);
    if (gone.empty()) return 0;
    std::vector<char> mark(s.objects.size(), 0);
    for (Id id : gone) mark[at(s, id)] = 1;
    // trasformazioni rimaste senza immagini
    for (std::size_t i = 0; i < s.objects.size(); ++i) {
        if (mark[i] || s.objects[i].kind != Kind::Transform) continue;
        bool used = false;
        for (std::size_t j = i + 1; j < s.objects.size() && !used; ++j)
            if (!mark[j]) for (Id p : s.objects[j].parents) used = used || p == s.objects[i].id;
        if (!used) mark[i] = 1;
    }
    std::size_t removed = 0;
    std::vector<Object> keep;
    keep.reserve(s.objects.size());
    for (std::size_t i = 0; i < s.objects.size(); ++i) {
        if (mark[i]) ++removed; else keep.push_back(std::move(s.objects[i]));
    }
    s.objects = std::move(keep);
    removeReferences(s, mark);
    // le espressioni citano le misure come genitori: sono gia' tra i discendenti
    return removed;
}
std::vector<Id> figureOf(const State& s, const std::vector<Id>& ids) {
    std::vector<Id> out;
    for (Id id : ids) {
        const Object* o = find(s, id);
        if (!o) continue;
        if (o->figure == 0) { out.push_back(id); continue; }
        for (const auto& x : s.objects) if (x.figure == o->figure && x.kind != Kind::Transform) out.push_back(x.id);
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}
void clearConstraints(State& s) {
    s.locks.clear();
    for (auto& o : s.objects) {
        if (o.kind != Kind::Point || !o.g.ok) continue;
        if (o.def == Def::RectVertex || o.def == Def::SquareVertex || o.def == Def::IsoApex || o.def == Def::NgonVertex) {
            o.def = Def::Free;
            o.parents.clear();
            o.vars = {o.g.a[0], o.g.a[1]};
            o.flag = o.flag2 = 0;
        }
    }
    recompute(s);
}
void toFront(State& s, const std::vector<Id>& ids) {
    std::int16_t top = 0;
    for (const auto& o : s.objects) top = std::max(top, o.z);
    if (top < 32000) ++top;
    for (Id id : ids) if (Object* o = find(s, id)) o->z = top;
}
void toBack(State& s, const std::vector<Id>& ids) {
    std::int16_t low = 0;
    for (const auto& o : s.objects) low = std::min(low, o.z);
    if (low > -32000) --low;
    for (Id id : ids) if (Object* o = find(s, id)) o->z = low;
}
void textsToFront(State& s) {
    std::vector<Id> t;
    for (const auto& o : s.objects) if (o.kind == Kind::Text || o.kind == Kind::Measure || o.kind == Kind::Expression) t.push_back(o.id);
    toFront(s, t);
}

// ---- spostamenti -----------------------------------------------------------------------
namespace {
bool coordinateLocked(const State& s, Id p) {
    for (const auto& l : s.locks) if (l.m.type == MType::Coordinates && l.m.ops.size() == 1 && l.m.ops[0] == p) return true;
    return false;
}
// v1.25.0: rette e circonferenze analitiche selezionate si spostano con i loro genitori
bool followsParents(Def d) {
    switch (d) {
    case Def::EulerLine: case Def::RadicalAxis: case Def::CommonTangent: case Def::TangentFrom: case Def::PointSlope:
    case Def::PencilLine: case Def::PencilParallel: case Def::Circumcircle: case Def::Incircle: case Def::NinePoint: case Def::PencilCircle:
        return true;
    default: return false;
    }
}
bool freePoint(const State& s, Id p) { const Object* o = find(s, p); return o && o->kind == Kind::Point && o->def == Def::Free && !coordinateLocked(s, p); }
std::vector<std::vector<double>> snapshotVars(const State& s) {
    std::vector<std::vector<double>> v;
    v.reserve(s.objects.size());
    for (const auto& o : s.objects) v.push_back(o.vars);
    return v;
}
void restoreVars(State& s, const std::vector<std::vector<double>>& v) {
    for (std::size_t i = 0; i < s.objects.size() && i < v.size(); ++i) s.objects[i].vars = v[i];
    recompute(s);
}
bool afterMove(State& s, const std::vector<Id>& moved, const std::vector<std::vector<double>>& before) {
    recompute(s, moved);
    if (s.locks.empty() || solve(s, moved)) return true;
    restoreVars(s, before);
    return false;
}
} // namespace
bool movable(const State& s, Id p) noexcept {
    const Object* o = find(s, p);
    if (!o) return false;
    if (o->kind == Kind::Text || o->kind == Kind::Measure || o->kind == Kind::Expression) return true;
    if (o->kind != Kind::Point) return false;
    switch (o->def) {
    case Def::Free: return !coordinateLocked(s, p);
    case Def::On: case Def::IsoApex: case Def::ArcEnd: return true;
    case Def::RectVertex: return true;
    case Def::SquareVertex: return freePoint(s, o->parents[1]);
    case Def::NgonVertex: return freePoint(s, o->parents[1]);
    default: return false;
    }
}
bool dragPoint(State& s, Id p, double x, double y) {
    if (!movable(s, p) || !std::isfinite(x) || !std::isfinite(y)) return false;
    Object& o = s.objects[at(s, p)];
    const auto before = snapshotVars(s);
    const V2 q{x, y};
    std::vector<Id> changed{p};
    if (o.kind != Kind::Point) { o.vars = {x, y}; recompute(s, changed); return true; }   // testi
    auto pt = [&](std::size_t i) { const Shape* g = shapeOf(s, o.parents[i]); return g ? pointOf(*g) : V2{NAN, NAN}; };
    switch (o.def) {
    case Def::Free: o.vars = {x, y}; break;
    case Def::On: {
        double t, px, py;
        if (!project(s, o.parents[0], x, y, t, px, py)) return false;
        o.vars[0] = t;
        break;
    }
    case Def::IsoApex: {
        const V2 a = pt(0), b = pt(1), d = b - a;
        if (!(norm(d) > 0)) return false;
        o.vars[0] = dot(q - 0.5 * (a + b), rot90(d)) / norm(d);
        break;
    }
    case Def::ArcEnd: o.vars[0] = angleOf(q - pt(0)); break;
    case Def::RectVertex: {
        const V2 a = pt(0), b = pt(1), d = b - a;
        if (!(norm(d) > 0)) return false;
        const double w = dot(q - (o.flag2 == 0 ? b : a), rot90(d)) / norm(d);
        if (o.flag2 == 0) o.vars[0] = w;
        else { Object& c = s.objects[at(s, o.parents[2])]; c.vars[0] = w; changed = {c.id}; }
        break;
    }
    case Def::SquareVertex: {
        const V2 a = pt(0);
        const V2 rel = q - a;
        // C = B + R90(B - A) -> B - A = (I + R90)^-1 (C - A); D = A + R90(B - A) -> B - A = R(-90)(D - A)
        const V2 ba = o.flag2 == 0 ? V2{0.5 * (rel.x + rel.y), 0.5 * (rel.y - rel.x)} : V2{rel.y, -rel.x};
        Object& b = s.objects[at(s, o.parents[1])];
        b.vars = {a.x + ba.x, a.y + ba.y};
        changed = {b.id};
        break;
    }
    case Def::NgonVertex: {
        const V2 c = pt(0);
        const V2 v1 = c + rotate(q - c, -TwoPi * o.flag2 / o.flag);
        Object& b = s.objects[at(s, o.parents[1])];
        b.vars = {v1.x, v1.y};
        changed = {b.id};
        break;
    }
    default: return false;
    }
    return afterMove(s, changed, before);
}
std::vector<Id> freePoints(const State& s, const std::vector<Id>& sel) {
    std::vector<char> mark(s.objects.size(), 0);
    std::vector<Id> stack(sel.begin(), sel.end());
    std::vector<Id> out;
    while (!stack.empty()) {
        const Id id = stack.back();
        stack.pop_back();
        const int i = indexOf(s, id);
        if (i < 0 || mark[static_cast<std::size_t>(i)]) continue;
        mark[static_cast<std::size_t>(i)] = 1;
        const Object& o = s.objects[static_cast<std::size_t>(i)];
        if (o.kind == Kind::Point) {
            if (o.def == Def::Free) { if (!coordinateLocked(s, id)) out.push_back(id); }
            else if (o.def == Def::RectVertex || o.def == Def::SquareVertex || o.def == Def::IsoApex || o.def == Def::NgonVertex || o.def == Def::ArcEnd)
                for (Id p : o.parents) stack.push_back(p);
        } else if (pointBased(o.def) || followsParents(o.def)) {
            for (Id p : o.parents) stack.push_back(p);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}
bool translate(State& s, const std::vector<Id>& sel, double dx, double dy) {
    if (!std::isfinite(dx) || !std::isfinite(dy)) return false;
    // un solo vertice vincolato: lungo il suo grado di liberta'
    if (sel.size() == 1) {
        const Object* o = find(s, sel[0]);
        if (o && o->kind == Kind::Point && o->def != Def::Free) {
            const Shape* g = shapeOf(s, sel[0]);
            return g && dragPoint(s, sel[0], g->a[0] + dx, g->a[1] + dy);
        }
    }
    const auto before = snapshotVars(s);
    std::vector<Id> moved = freePoints(s, sel);
    for (Id id : sel) {
        Object* o = find(s, id);
        if (o && (o->kind == Kind::Text || o->kind == Kind::Measure || o->kind == Kind::Expression)) { o->vars[0] += dx; o->vars[1] += dy; moved.push_back(id); }
        // v1.25.0: retta e circonferenza da equazione (c' = c - a dx - b dy; centro + (dx, dy))
        else if (o && o->def == Def::LineEq) { o->vars[2] -= o->vars[0] * dx + o->vars[1] * dy; moved.push_back(id); }
        else if (o && o->def == Def::CircleEq) { o->vars[0] += dx; o->vars[1] += dy; moved.push_back(id); }
        else if (o && o->def == Def::ConicEq) {                // v1.25.0: x -> x - dx, y -> y - dy
            auto& v = o->vars;
            const double A = v[0], B = v[1], C = v[2], D = v[3], E = v[4];
            v[3] = D - 2 * A * dx - B * dy;
            v[4] = E - B * dx - 2 * C * dy;
            v[5] += A * dx * dx + B * dx * dy + C * dy * dy - D * dx - E * dy;
            moved.push_back(id);
        }
    }
    if (moved.empty()) return false;
    for (Id id : moved) {
        Object& o = s.objects[at(s, id)];
        if (o.kind == Kind::Point) { o.vars[0] += dx; o.vars[1] += dy; }
    }
    return afterMove(s, moved, before);
}
} // namespace fx::geo
