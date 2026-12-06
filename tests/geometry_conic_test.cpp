// v1.25.0 parti 6 e 7 (solo Pimoroni Pico Plus 2 W): coniche e luoghi come
// oggetti legati di Geometry. Un caso per voce della tabella di
// docs/reports/ANALISI_FONTI_v1.25.0.md §3.8 (GA-72...GA-80, GA-24, GA-68) con
// l'id nel nome. Fase 4: definizioni 52-64 nel grafo (legate ai genitori,
// ricalcolo incrementale = completo, indefinite e di nuovo definite), Draw >
// Conic, Construct > Conic e Locus, tangenti e intersezioni con le coniche,
// punto legato e animazione, Transform, Delete a cascata, Undo con
// l'istantanea, spostamento della conica da equazione, .pcgeo v3, limiti.
#include "conic_math.hpp"
#include "expression.hpp"
#include "geometry.hpp"
#include "math_engine.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>

using namespace fx;
namespace cm = fx::conicmath;
using geo::Id;
using geo::State;

namespace {
#define T(id, cond) ::testutil::report(static_cast<bool>(cond), id, __FILE__, __LINE__, #cond)
constexpr double Pi = 3.14159265358979323846;
bool near(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol * std::max(1.0, std::abs(b)); }
struct P { double x, y; };
bool near(P a, P b, double tol = 1e-9) { return near(a.x, b.x, tol) && near(a.y, b.y, tol); }
P ptOf(const State& s, Id id) { const geo::Object* o = geo::find(s, id); return o && o->g.ok ? P{o->g.a[0], o->g.a[1]} : P{NAN, NAN}; }
// Retta (a, b, c) dell'oggetto linea, confrontata a meno di un fattore.
bool sameLine(const State& s, Id id, double a, double b, double c, double tol = 1e-9) {
    const geo::Object* o = geo::find(s, id);
    if (!o || !o->g.ok) return false;
    const double x0 = o->g.a[0], y0 = o->g.a[1], x1 = o->g.a[2], y1 = o->g.a[3];
    const double la = y1 - y0, lb = x0 - x1, lc = x1 * y0 - x0 * y1;
    const double n1 = std::hypot(la, lb), n2 = std::hypot(a, b);
    const double s1 = std::abs(la) >= std::abs(lb) ? (la < 0 ? -1 : 1) : (lb < 0 ? -1 : 1);
    const double s2 = std::abs(a) >= std::abs(b) ? (a < 0 ? -1 : 1) : (b < 0 ? -1 : 1);
    return std::abs(s1 * la / n1 - s2 * a / n2) <= tol && std::abs(s1 * lb / n1 - s2 * b / n2) <= tol &&
           std::abs(s1 * lc / n1 - s2 * c / n2) <= tol * std::max(1.0, std::abs(c / n2));
}
bool canon(const State& s, Id id, cm::Canonical& c) { const geo::Object* o = geo::find(s, id); return o && geo::conicOf(*o, c); }
bool sameConic(const State& s, Id id, const cm::Quadric& q, double tol = 1e-8) {
    cm::Canonical c, k;
    if (!canon(s, id, c) || !cm::canonical(q, k) || c.type != k.type) return false;
    const cm::Quadric a = cm::general(c), b = cm::general(k);
    const double va[6] = {a.A, a.B, a.C, a.D, a.E, a.F}, vb[6] = {b.A, b.B, b.C, b.D, b.E, b.F};
    int ia = 0, ib = 0;
    for (int i = 1; i < 6; ++i) { if (std::abs(va[i]) > std::abs(va[ia])) ia = i; if (std::abs(vb[i]) > std::abs(vb[ib])) ib = i; }
    for (int i = 0; i < 6; ++i) if (std::abs(va[i] / va[ia] - vb[i] / vb[ia]) > tol) return false;
    return true;
}
char errorOf(const std::function<void()>& f, std::string* what = nullptr) {
    try { f(); } catch (const SyntaxError& e) { if (what) *what = e.what(); return 'S'; }
    catch (const MathError& e) { if (what) *what = e.what(); return 'M'; }
    catch (const std::exception& e) { if (what) *what = e.what(); return 'E'; }
    return 'N';
}
bool starts(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }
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
    if (!geo::decode(back, b.data(), b.size()) || !(back == s) || !sameAsFull(back)) return false;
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

// ---------------------------------------------------------------- GA-72: Draw > Conic
void drawConic() {
    State s;
    const Id f = geo::addPoint(s, 0, 1), d1 = geo::addPoint(s, -1, -1), d2 = geo::addPoint(s, 1, -1);
    const Id dir = geo::addLine(s, geo::Kind::Line, d1, d2);
    const Id par = geo::addConic(s, geo::ConicBy::FocusDirectrix, {dir, f});      // l'ordine della selezione e' indifferente
    T("GA-72 parabola da fuoco (0,1) e direttrice y=-1: y = x²/4", sameConic(s, par, {1, 0, 0, 0, -4, 0}) && geo::find(s, par)->kind == geo::Kind::Conic);
    T("GA-72 genitori: fuoco, direttrice", geo::find(s, par)->parents == std::vector<Id>({f, dir}) && geo::find(s, par)->def == geo::Def::ConicFD);
    T("GA-72 legata: il fuoco sale a (0, 3)", geo::dragPoint(s, f, 0, 3) && sameConic(s, par, {1, 0, 0, 0, -8, 8}) && sameAsFull(s));
    T("GA-72 fuoco sulla direttrice: indefinita", geo::dragPoint(s, f, 0, -1) && !geo::defined(s, par) && sameAsFull(s));
    T("GA-72 e torna", geo::dragPoint(s, f, 0, 1) && sameConic(s, par, {1, 0, 0, 0, -4, 0}));
    {
        State e = s;
        const Id g = geo::addPoint(e, 5, -1);
        std::string what;
        T("GA-72 fuoco sulla direttrice: Math ERROR, nulla cambia", errorOf([&] { geo::addConic(e, geo::ConicBy::FocusDirectrix, {g, dir}); }, &what) == 'M' && starts(what, "Math ERROR") &&
          unchangedOnError(e, [&] { geo::addConic(e, geo::ConicBy::FocusDirectrix, {g, dir}); }));
        T("GA-72 selezione sbagliata: Argument ERROR", errorOf([&] { geo::addConic(e, geo::ConicBy::FocusDirectrix, {g, f}); }, &what) == 'M' && starts(what, "Argument ERROR"));
    }
    // vertice e fuoco
    const Id v = geo::addPoint(s, 1, 2), vf = geo::addPoint(s, 1, 3);
    const Id p2 = geo::addConic(s, geo::ConicBy::VertexFocus, {v, vf});
    T("GA-72 parabola da vertice (1,2) e fuoco (1,3)", sameConic(s, p2, {1, 0, 0, -2, -4, 9}));
    // ellisse e iperbole da due fuochi e un punto
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), pe = geo::addPoint(s, 5, 0), ph = geo::addPoint(s, 2, 0);
    const Id el = geo::addConic(s, geo::ConicBy::EllipseFoci, {f1, f2, pe});
    const Id hy = geo::addConic(s, geo::ConicBy::HyperbolaFoci, {f1, f2, ph});
    T("GA-72 ellisse x²/25 + y²/9 = 1", sameConic(s, el, {9, 0, 25, 0, 0, -225}));
    T("GA-72 iperbole x²/4 − y²/12 = 1", sameConic(s, hy, {12, 0, -4, 0, 0, -48}));
    T("GA-72 il punto P sul segmento dei fuochi: ellisse indefinita", geo::dragPoint(s, pe, 1, 0) && !geo::defined(s, el) && geo::defined(s, hy));
    T("GA-72 P di nuovo fuori: definita", geo::dragPoint(s, pe, 5, 0) && geo::defined(s, el) && sameAsFull(s));
    // cinque punti
    State q;
    const Id a = geo::addPoint(q, 5, 0), b = geo::addPoint(q, -5, 0), c = geo::addPoint(q, 0, 3), dd = geo::addPoint(q, 0, -3), e = geo::addPoint(q, 4, 1.8);
    const Id c5 = geo::addConic(q, geo::ConicBy::FivePoints, {a, b, c, dd, e});
    T("GA-72 conica per cinque punti", sameConic(q, c5, {9, 0, 25, 0, 0, -225}));
    T("GA-72 il tipo cambia con i punti", geo::dragPoint(q, e, 1, 4) && geo::defined(q, c5));
    {
        cm::Canonical k;
        T("GA-74 tipo dal discriminante: (1,4) da' un'iperbole", canon(q, c5, k) && k.type == cm::Type::Hyperbola && sameAsFull(q));
    }
    T("GA-72 quattro punti allineati: indefinita", geo::dragPoint(q, e, 0, 6) && geo::dragPoint(q, c, 0, 1) && !geo::defined(q, c5));
    std::string what;
    T("GA-72 cinque punti con due uguali: Math ERROR", errorOf([&] { geo::addConic(q, geo::ConicBy::FivePoints, {a, b, c, dd, dd}); }, &what) == 'M' && starts(what, "Math ERROR"));
    // equazione
    State eq;
    const Id ce = geo::addConicEquation(eq, "x^2/16-y^2/9=1");
    T("GA-72 conica da equazione canonica", sameConic(eq, ce, {9, 0, -16, 0, 0, -144}) && geo::find(eq, ce)->def == geo::Def::ConicEq && geo::find(eq, ce)->vars.size() == 6);
    const Id cr = geo::addConicEquation(eq, "5x^2-6xy+5y^2=8");
    T("GA-72 conica ruotata", sameConic(eq, cr, {5, -6, 5, 0, 0, -8}));
    const Id ct = geo::addConicEquation(eq, "y=x^2-4x+3");
    T("GA-72 parabola traslata", sameConic(eq, ct, {1, 0, 0, -4, -1, 3}));
    T("GA-72 xy = 1", geo::defined(eq, geo::addConicEquation(eq, "xy=1")));
    const std::size_t before = eq.objects.size();
    T("GA-72 equazione degenere: Math ERROR", errorOf([&] { geo::addConicEquation(eq, "x^2-y^2=0"); }, &what) == 'M' && starts(what, "Math ERROR"));
    T("GA-72 equazione immaginaria: Math ERROR", errorOf([&] { geo::addConicEquation(eq, "x^2+y^2+1=0"); }) == 'M');
    T("GA-72 equazione di primo grado: Math ERROR", errorOf([&] { geo::addConicEquation(eq, "2x+3y=6"); }) == 'M');
    T("GA-72 equazione sbagliata: Syntax ERROR", errorOf([&] { geo::addConicEquation(eq, "x^2+=1"); }) == 'S');
    T("GA-72 equazione vuota: Syntax ERROR", errorOf([&] { geo::addConicEquation(eq, " "); }, &what) != 'N' && starts(what, "Syntax ERROR"));
    T("GA-72 dopo gli errori nulla e' stato creato", eq.objects.size() == before);
    // spostamento della conica da equazione (MOVE): l'equazione segue
    T("GA-72 MOVE della conica da equazione", geo::translate(eq, {ce}, 2, -1) && sameConic(eq, ce, {9, 0, -16, -36, -32, -124}) && sameAsFull(eq));
}

// ---------------------------------------------------------------- GA-75: elementi legati
void elements() {
    State s;
    const Id el = geo::addConicEquation(s, "x^2/25+y^2/9=1");
    const auto foci = geo::construct(s, geo::Construct::ConicFoci, {el});
    const auto vert = geo::construct(s, geo::Construct::ConicVertices, {el});
    const auto ctr = geo::construct(s, geo::Construct::ConicCenter, {el});
    const auto axes = geo::construct(s, geo::Construct::ConicAxes, {el});
    const auto dirs = geo::construct(s, geo::Construct::ConicDirectrices, {el});
    T("GA-75 ellisse: 2 fuochi (±4, 0), punti con etichetta", foci.size() == 2 && near(ptOf(s, foci[0]), P{-4, 0}) && near(ptOf(s, foci[1]), P{4, 0}) && geo::find(s, foci[0])->label == "A");
    T("GA-75 ellisse: 4 vertici", vert.size() == 4 && near(ptOf(s, vert[1]), P{5, 0}) && near(ptOf(s, vert[3]), P{0, 3}));
    T("GA-75 ellisse: centro", ctr.size() == 1 && near(ptOf(s, ctr[0]), P{0, 0}));
    T("GA-75 ellisse: assi y = 0 e x = 0", axes.size() == 2 && sameLine(s, axes[0], 0, 1, 0) && sameLine(s, axes[1], 1, 0, 0) && geo::find(s, axes[0])->kind == geo::Kind::Line);
    T("GA-75 ellisse: direttrici x = ±25/4", dirs.size() == 2 && sameLine(s, dirs[0], 1, 0, 25.0 / 4) && sameLine(s, dirs[1], 1, 0, -25.0 / 4));
    std::string what;
    T("GA-75 asintoti dell'ellisse: Math ERROR", errorOf([&] { geo::construct(s, geo::Construct::ConicAsymptotes, {el}); }, &what) == 'M' && starts(what, "Math ERROR"));
    T("GA-75 selezione non conica: Argument ERROR", errorOf([&] { geo::construct(s, geo::Construct::ConicFoci, {foci[0]}); }, &what) == 'M' && starts(what, "Argument ERROR"));
    // la conica cambia: gli elementi seguono (MOVE della conica da equazione)
    T("GA-75 la conica si sposta, i fuochi la seguono", geo::translate(s, {el}, 1, 1) && near(ptOf(s, foci[1]), P{5, 1}) && sameLine(s, dirs[0], 1, 0, 25.0 / 4 - 1) && sameAsFull(s));
    // iperbole: asintoti; parabola: un fuoco, nessun centro
    State h;
    const Id hy = geo::addConicEquation(h, "x^2/16-y^2/9=1");
    const auto as = geo::construct(h, geo::Construct::ConicAsymptotes, {hy});
    T("GA-75 iperbole: asintoti 3x ∓ 4y = 0", as.size() == 2 && sameLine(h, as[0], 3, -4, 0) && sameLine(h, as[1], 3, 4, 0));
    T("GA-75 iperbole: due vertici", geo::construct(h, geo::Construct::ConicVertices, {hy}).size() == 2);
    const Id pa = geo::addConicEquation(h, "x^2=4y");
    const auto pf = geo::construct(h, geo::Construct::ConicFoci, {pa});
    const auto pd = geo::construct(h, geo::Construct::ConicDirectrices, {pa});
    T("GA-75 parabola: un fuoco (0, 1), direttrice y = −1, un asse", pf.size() == 1 && near(ptOf(h, pf[0]), P{0, 1}) && pd.size() == 1 && sameLine(h, pd[0], 0, 1, 1) &&
      geo::construct(h, geo::Construct::ConicAxes, {pa}).size() == 1);
    T("GA-75 la parabola non ha centro: Math ERROR", errorOf([&] { geo::construct(h, geo::Construct::ConicCenter, {pa}); }) == 'M');
    const Id ci = geo::addConicEquation(h, "x^2+y^2=4");
    T("GA-75 la circonferenza non ha direttrici: Math ERROR", errorOf([&] { geo::construct(h, geo::Construct::ConicDirectrices, {ci}); }) == 'M');
    // conica per cinque punti che cambia tipo: gli elementi non piu' calcolabili sono indefiniti
    State q;
    const Id a = geo::addPoint(q, 5, 0), b = geo::addPoint(q, -5, 0), c = geo::addPoint(q, 0, 3), d = geo::addPoint(q, 0, -3), e = geo::addPoint(q, 4, 1.8);
    const Id c5 = geo::addConic(q, geo::ConicBy::FivePoints, {a, b, c, d, e});
    const auto v4 = geo::construct(q, geo::Construct::ConicVertices, {c5});
    T("GA-75 ellisse per 5 punti: 4 vertici", v4.size() == 4);
    T("GA-75 diventa iperbole: i vertici sull'asse coniugato sono indefiniti", geo::dragPoint(q, e, 1, 4) && geo::defined(q, v4[0]) && !geo::defined(q, v4[2]) && !geo::defined(q, v4[3]) && sameAsFull(q));
    T("GA-75 torna ellisse: di nuovo definiti", geo::dragPoint(q, e, 4, 1.8) && geo::defined(q, v4[2]) && geo::defined(q, v4[3]));
}

// ---------------------------------------------------------------- GA-76/GA-24: tangenti e intersezioni
void tangentsAndIntersections() {
    State s;
    const Id el = geo::addConicEquation(s, "x^2/25+y^2/9=1");
    const Id p = geo::addPoint(s, 4, 1.8);
    const auto tg = geo::construct(s, geo::Construct::Tangent, {el, p});
    T("GA-76 tangente all'ellisse in (4, 9/5): 4x + 5y − 25 = 0 (punto legato creato)", tg.size() == 2 && sameLine(s, tg.back(), 4, 5, -25, 1e-7) &&
      geo::find(s, tg[0])->def == geo::Def::On);
    const Id ext = geo::addPoint(s, 5, 3);
    const auto tf = geo::construct(s, geo::Construct::TangentsFrom, {el, ext});
    T("GA-24 tangenti da (5, 3): due punti e due rette", tf.size() == 4 && geo::find(s, tf[0])->def == geo::Def::TangentPoint && geo::find(s, tf[2])->def == geo::Def::TangentFrom);
    const P t0 = ptOf(s, tf[0]), t1 = ptOf(s, tf[1]);
    T("GA-24 punti di tangenza (5, 0) e (0, 3)", (near(t0, P{5, 0}) && near(t1, P{0, 3})) || (near(t0, P{0, 3}) && near(t1, P{5, 0})));
    T("GA-24 rette x = 5 e y = 3", (sameLine(s, tf[2], 1, 0, -5) && sameLine(s, tf[3], 0, 1, -3)) || (sameLine(s, tf[2], 0, 1, -3) && sameLine(s, tf[3], 1, 0, -5)));
    T("GA-24 il punto entra nell'ellisse: tangenti indefinite", geo::dragPoint(s, ext, 1, 1) && !geo::defined(s, tf[2]) && !geo::defined(s, tf[3]) && sameAsFull(s));
    T("GA-24 e torna fuori", geo::dragPoint(s, ext, 5, 3) && geo::defined(s, tf[2]) && geo::defined(s, tf[3]));
    const Id in = geo::addPoint(s, 0.5, 0.5);
    std::string what;
    T("GA-24 punto interno alla creazione: Math ERROR, nulla cambia", unchangedOnError(s, [&] { geo::construct(s, geo::Construct::TangentsFrom, {el, in}); }));
    // intersezioni conica-retta
    const Id a = geo::addPoint(s, -6, 0), b = geo::addPoint(s, 6, 0);
    const Id ax = geo::addLine(s, geo::Kind::Line, a, b);
    const auto ix = geo::construct(s, geo::Construct::Intersection, {el, ax});
    T("GA-76 ellisse ∩ asse x: (−5, 0) e (5, 0) lungo la retta", ix.size() == 2 && near(ptOf(s, ix[0]), P{-5, 0}) && near(ptOf(s, ix[1]), P{5, 0}));
    T("GA-76 la retta sale a y = 3: tangente, un punto", geo::dragPoint(s, a, -6, 3) && geo::dragPoint(s, b, 6, 3) && geo::defined(s, ix[0]) && !geo::defined(s, ix[1]) && near(ptOf(s, ix[0]), P{0, 3}, 1e-6));
    T("GA-76 y = 4: nessun punto", geo::dragPoint(s, a, -6, 4) && geo::dragPoint(s, b, 6, 4) && !geo::defined(s, ix[0]) && sameAsFull(s));
    // segmento: solo i punti sul segmento
    State g;
    const Id e2 = geo::addConicEquation(g, "x^2/25+y^2/9=1");
    const Id sa = geo::addPoint(g, 0, 0), sb = geo::addPoint(g, 10, 0);
    const Id seg = geo::addLine(g, geo::Kind::Segment, sa, sb);
    const auto is = geo::construct(g, geo::Construct::Intersection, {seg, e2});
    T("GA-76 segmento da O: un solo punto (5, 0)", is.size() == 2 && geo::defined(g, is[0]) && near(ptOf(g, is[0]), P{5, 0}) && !geo::defined(g, is[1]));
    // conica-circonferenza: quattro punti
    const Id cc = geo::addCircleEquation(g, "x^2+y^2=16");
    const auto i4 = geo::construct(g, geo::Construct::Intersection, {e2, cc});
    bool on = i4.size() == 4;
    for (Id id : i4) { const P q = ptOf(g, id); on = on && near(q.x * q.x + q.y * q.y, 16, 1e-9) && near(9 * q.x * q.x + 25 * q.y * q.y, 225, 1e-9); }
    T("GA-76 ellisse ∩ circonferenza r = 4: quattro punti", on);
    const Id e3 = geo::addConicEquation(g, "x^2-y^2=1");
    std::string why;
    T("GA-76 due coniche: Argument ERROR", errorOf([&] { geo::construct(g, geo::Construct::Intersection, {e2, e3}); }, &why) == 'M' && starts(why, "Argument ERROR"));
    // file: Intersection con flag 0-3
    T("GA-83 intersezioni e tangenti con coniche: andata e ritorno", roundTrip(s) && roundTrip(g));
}

// ---------------------------------------------------------------- GA-77: punto legato, animazione, Trace
void pointOnConic() {
    State s;
    const Id el = geo::addConicEquation(s, "x^2/25+y^2/9=1");
    const Id p = geo::addPointOn(s, el, 7, 0);
    T("GA-77 punto sulla conica: proiettato su (5, 0)", geo::find(s, p)->def == geo::Def::On && near(ptOf(s, p), P{5, 0}, 1e-6));
    double t, x, y;
    T("GA-77 proiezione e punto della curva", geo::project(s, el, 0, 10, t, x, y) && near(x, 0, 1e-6) && near(y, 3, 1e-9));
    T("GA-77 la selezione col puntatore trova la conica", geo::hitTest(s, 0.02, 3.01, 0.1) == el && geo::hitCurve(s, -5.01, 0, 0.1) == el);
    geo::addAnimation(s, p, el, true);
    geo::setTrace(s, {p});
    T("GA-77 animazione sulla conica (t in [0, 1] = un giro)", s.animations.size() == 1 && s.animations[0].t0 == 0 && s.animations[0].t1 == 1);
    double px, py;
    T("GA-77 percorso: t = 0.25 -> (0, 3)", geo::pathPoint(s, s.animations[0], 0.25, px, py) && near(px, 0, 1e-9) && near(py, 3));
    const State before = s;
    {
        geo::AnimationTask task(s, false, false);
        step::Budget budget;
        while (!task.step(budget)) {}
        bool onCurve = task.traces().size() == 1 && task.traces()[0].size() == 2 * s.animations[0].steps;
        for (std::size_t i = 0; onCurve && i + 1 < task.traces()[0].size(); i += 2) {
            const double tx = task.traces()[0][i], ty = task.traces()[0][i + 1];
            onCurve = near(tx * tx / 25 + ty * ty / 9, 1, 1e-9);
        }
        T("GA-77 Trace: ogni fotogramma sta sull'ellisse", onCurve);
    }
    T("GA-77 dopo l'animazione tutto torna com'era", s == before);
    // parabola: parametro reale
    State q;
    const Id pa = geo::addConicEquation(q, "y=x^2/4");
    const Id pp = geo::addPointOn(q, pa, 2, 1);
    geo::addAnimation(q, pp, pa, true);
    T("GA-77 parabola: t0 = −3, t1 = 3", q.animations[0].t0 == -3 && q.animations[0].t1 == 3 && near(ptOf(q, pp), P{2, 1}, 1e-6));
    T("GA-83 punto legato e animazione: andata e ritorno", roundTrip(s) && roundTrip(q));
}

// ---------------------------------------------------------------- GA-78: Transform
void transforms() {
    State s;
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), p = geo::addPoint(s, 5, 0);
    const Id el = geo::addConic(s, geo::ConicBy::EllipseFoci, {f1, f2, p});
    const auto tr = geo::transform(s, geo::TType::Translation, {el}, geo::NoId, 1, 2);
    const Id img = tr.back();
    T("GA-78 traslazione: immagine legata", geo::find(s, img)->kind == geo::Kind::Conic && geo::find(s, img)->def == geo::Def::ImageCurve && sameConic(s, img, {9, 0, 25, -18, -100, -116}));
    T("GA-78 l'originale cambia, l'immagine segue", geo::dragPoint(s, p, 6, 0) && sameAsFull(s));
    {
        cm::Canonical c;
        T("GA-78 a = 6 nell'immagine", canon(s, img, c) && near(c.a, 6) && near(c.x, 1) && near(c.y, 2));
    }
    const Id o = geo::addPoint(s, 0, 0);
    const auto rot = geo::transform(s, geo::TType::Rotation, {el}, o, 90);
    cm::Canonical c;
    T("GA-78 rotazione di 90°: asse focale verticale", canon(s, rot.back(), c) && near(std::abs(std::sin(c.phi)), 1));
    const auto hom = geo::transform(s, geo::TType::Dilation, {el}, o, -2);
    T("GA-78 omotetia k = −2: a = 12", canon(s, hom.back(), c) && near(c.a, 12));
    const Id a = geo::addPoint(s, 0, -1), b = geo::addPoint(s, 1, 0);
    const Id axis = geo::addLine(s, geo::Kind::Line, a, b);
    const Id par = geo::addConicEquation(s, "y=x^2/4");
    const auto refl = geo::transform(s, geo::TType::Reflection, {par}, axis);
    T("GA-78 simmetria assiale della parabola (y = x − 1): definita", geo::defined(s, refl.back()) && canon(s, refl.back(), c) && c.type == cm::Type::Parabola);
    const auto sym = geo::transform(s, geo::TType::Symmetry, {par}, o);
    T("GA-78 simmetria centrale: y = −x²/4", sameConic(s, sym.back(), {1, 0, 0, 0, 4, 0}));
    T("GA-83 Transform delle coniche: andata e ritorno", roundTrip(s));
}

// ---------------------------------------------------------------- GA-79/GA-80: luoghi
void loci() {
    // luogo del punto medio di OP con P sulla circonferenza (3, 4) r = 2: circonferenza (1.5, 2) r = 1
    State s;
    const Id o = geo::addPoint(s, 0, 0), c = geo::addPoint(s, 3, 4), r = geo::addPoint(s, 5, 4);
    const Id circ = geo::addCircle(s, c, r);
    const Id p = geo::addPointOn(s, circ, 5, 4);
    const Id m = geo::construct(s, geo::Construct::Midpoint, {o, p})[0];
    const Id lo = geo::construct(s, geo::Construct::Locus, {p, m})[0];
    const geo::Object* L = geo::find(s, lo);
    T("GA-79 luogo: oggetto legato al motore e al punto", L && L->kind == geo::Kind::Locus && L->def == geo::Def::Locus && L->parents == std::vector<Id>({p, m}));
    const cm::Pt* pts;
    const std::size_t n = geo::locusSamples(*L, pts);
    bool onCircle = n == geo::LocusSamples;
    for (std::size_t i = 0; onCircle && i < n; ++i) onCircle = near(std::hypot(pts[i].x - 1.5, pts[i].y - 2), 1, 1e-9);
    T("GA-79 i campioni stanno sulla circonferenza (1.5, 2), r = 1", onCircle);
    cm::Fit fit;
    T("GA-80 riconosciuto: circonferenza centro (1.5, 2), r = 1", geo::locusFit(*L, fit) && fit.kind == cm::FitKind::Circle && near(fit.c.x, 1.5) && near(fit.c.y, 2) && near(fit.r, 1));
    T("GA-79 il motore non si e' mosso", near(ptOf(s, p), P{5, 4}) && sameAsFull(s));
    // la figura cambia: il luogo si aggiorna (ricalcolo incrementale)
    T("GA-79 O si sposta in (2, 0): centro (2.5, 2)", geo::dragPoint(s, o, 2, 0) && geo::locusFit(*geo::find(s, lo), fit) && fit.kind == cm::FitKind::Circle && near(fit.c.x, 2.5) && sameAsFull(s));
    T("GA-79 l'ordine della selezione e' indifferente", geo::construct(s, geo::Construct::Locus, {m, p}).size() == 1);
    // (due luoghi uguali: vince l'ultimo, come per le curve)
    T("GA-79 selezione col puntatore sul luogo", geo::hitTest(s, 2.5, 3.0, 0.05) != geo::NoId && geo::find(s, geo::hitTest(s, 2.5, 3.0, 0.05))->kind == geo::Kind::Locus);
    std::string what;
    T("GA-79 punto non dipendente: Argument ERROR", errorOf([&] { geo::construct(s, geo::Construct::Locus, {p, c}); }, &what) == 'M' && starts(what, "Argument ERROR"));
    T("GA-79 motore libero: Argument ERROR", errorOf([&] { geo::construct(s, geo::Construct::Locus, {o, m}); }) == 'M');
    T("GA-83 luogo: andata e ritorno (cache ricostruita)", roundTrip(s));
    // Undo con l'istantanea (la cache e' condivisa ma non modificata)
    const State snap = s;
    geo::dragPoint(s, o, -2, 0);
    T("GA-79 l'istantanea non cambia con il ricalcolo", geo::locusFit(*geo::find(snap, lo), fit) && near(fit.c.x, 2.5));
    // Delete a cascata: cancellare il motore toglie il luogo
    State d = s;
    geo::remove(d, {p});
    T("GA-79 Delete del motore: il luogo se ne va", !geo::find(d, lo) && !geo::find(d, m));

    // luogo retta: punto medio tra un punto fisso e un punto su una retta
    State l;
    const Id a = geo::addPoint(l, 1, 2), b0 = geo::addPoint(l, 0, -3), b1 = geo::addPoint(l, 1, -1);
    const Id line = geo::addLine(l, geo::Kind::Line, b0, b1);
    const Id q = geo::addPointOn(l, line, 0, -3);
    const Id mq = geo::construct(l, geo::Construct::Midpoint, {a, q})[0];
    const Id ll = geo::construct(l, geo::Construct::Locus, {q, mq})[0];
    T("GA-80 luogo retta riconosciuto: y = 2x − 3/2", geo::locusFit(*geo::find(l, ll), fit) && fit.kind == cm::FitKind::Line &&
      std::abs(fit.line.a * 0.5 + fit.line.b * (-0.5) + fit.line.c) <= 1e-9 * std::hypot(fit.line.a, fit.line.b));
    // luogo parabola: centri delle circonferenze per F tangenti a una retta = punto equidistante.
    // Costruzione: P sulla retta d, perpendicolare a d in P, asse di FP: intersezione X.
    State pb;
    const Id F = geo::addPoint(pb, 0, 1), d0 = geo::addPoint(pb, -1, -1), d1 = geo::addPoint(pb, 1, -1);
    const Id dl = geo::addLine(pb, geo::Kind::Line, d0, d1);
    const Id pm = geo::addPointOn(pb, dl, 0.3, -1);
    const Id perp = geo::construct(pb, geo::Construct::Perpendicular, {dl, pm})[0];
    const Id bis = geo::construct(pb, geo::Construct::PerpBisector, {F, pm})[0];
    const Id X = geo::construct(pb, geo::Construct::Intersection, {perp, bis})[0];
    const Id lp = geo::construct(pb, geo::Construct::Locus, {pm, X})[0];
    cm::Canonical k;
    T("GA-80 luogo parabola riconosciuto: x² = 4y", geo::locusFit(*geo::find(pb, lp), fit) && fit.kind == cm::FitKind::Conic && fit.canon.type == cm::Type::Parabola &&
      cm::canonical({1, 0, 0, 0, -4, 0}, k) && near(fit.canon.p, k.p, 1e-6) && near(fit.canon.y, 0, 1e-6));
    // curva non conica: punto medio di O e di P sulla cubica y = x³ -> (x/2, x³/2), non riconosciuta
    State nc;
    const Id fo = geo::addPoint(nc, 0, 0);
    const Id cub = geo::addFunction(nc, "x^3");
    const Id cp = geo::addPointOn(nc, cub, 1, 1);
    const Id mid = geo::construct(nc, geo::Construct::Midpoint, {fo, cp})[0];
    const Id ln = geo::construct(nc, geo::Construct::Locus, {cp, mid})[0];
    T("GA-80 luogo della cubica: definito, equazione non riconosciuta", geo::defined(nc, ln) && geo::locusFit(*geo::find(nc, ln), fit) && fit.kind == cm::FitKind::None);
    // luogo di un luogo: non disponibile (il motore sta su un percorso, non su un luogo)
    T("GA-79 un punto non si lega a un luogo", errorOf([&] { geo::addPointOn(nc, ln, 0, 0); }) == 'M');
}

// ---------------------------------------------------------------- file, Undo, Delete, limiti
void filesAndLimits() {
    State s;
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), p = geo::addPoint(s, 5, 0);
    std::vector<std::uint8_t> v2;
    geo::encode(s, v2);
    T("GA-83 senza coniche: versione 2", v2[0] == 2);
    const Id el = geo::addConic(s, geo::ConicBy::EllipseFoci, {f1, f2, p});
    const Id eq = geo::addConicEquation(s, "x^2-4y=0");
    std::vector<std::uint8_t> v3;
    geo::encode(s, v3);
    T("GA-83 con le coniche: versione 3", v3[0] == 3 && geo::requiredVersion(s) == 3);
    T("GA-83 andata e ritorno", roundTrip(s));
    auto bad = v3;
    bad[0] = 2;
    State t;
    T("GA-83 una v2 con le coniche e' rifiutata", !geo::decode(t, bad.data(), bad.size()));
    bool cuts = true;
    for (std::size_t cut = 0; cut < v3.size(); cut += 5) { State x; cuts = cuts && !geo::decode(x, v3.data(), cut); }
    T("GA-83 v3 troncata rifiutata", cuts);
    T("GA-82 Delete a cascata: i fuochi tolgono l'ellisse", [&] { State d = s; geo::remove(d, {f1}); return !geo::find(d, el) && geo::find(d, eq); }());
    // limiti: una conica o un luogo contano un oggetto
    State full;
    while (full.objects.size() + 1 < geo::maxObjects()) geo::addPoint(full, static_cast<double>(full.objects.size() % 50), static_cast<double>(full.objects.size() / 50));
    T("GA-84 una conica entra nell'ultimo posto", geo::defined(full, geo::addConicEquation(full, "x^2+2y^2=1")));
    std::string what;
    T("GA-84 oltre il limite: Memory ERROR, nulla cambia", unchangedOnError(full, [&] { geo::addConicEquation(full, "x^2+3y^2=1"); }) &&
      errorOf([&] { geo::addConicEquation(full, "x^2+3y^2=1"); }, &what) == 'M' && starts(what, "Memory ERROR"));
}
} // namespace

int main() {
    const std::pair<const char*, void (*)()> groups[] = {{"drawConic", drawConic}, {"elements", elements}, {"tangentsAndIntersections", tangentsAndIntersections},
                                                         {"pointOnConic", pointOnConic}, {"transforms", transforms}, {"loci", loci},
                                                         {"filesAndLimits", filesAndLimits}};
    for (const auto& g : groups) {
        try { g.second(); } catch (const std::exception& e) { ::testutil::report(false, g.first, __FILE__, __LINE__, std::string("eccezione: ") + e.what()); }
    }
    return testutil::finish("geometry_conic_test");
}
