// v1.25.0 parti 6-8 (solo Pimoroni Pico Plus 2 W), fase 5: misure delle coniche
// e dei luoghi nella casella OPTN e schermata Formule. Un caso per voce della
// tabella di docs/reports/ANALISI_FONTI_v1.25.0.md (GA-68, GA-74, GA-80, GA-64...
// GA-67, GA-69...GA-71) con l'id nel nome: tipo dal discriminante, equazione
// canonica e generale, centro, vertici, fuochi, direttrici, assi, semiassi,
// eccentricita', asintoti, parametro p, area dell'ellisse; punto e conica
// (interno/sulla conica/esterno, incidenza), retta e conica (secante/tangente/
// esterna, intersezioni), circonferenza e conica (intersezioni); luoghi
// riconosciuti o "equazione non riconosciuta"; scrivere e bloccare (F2 LOCK),
// incollare (F3 PASTE, testi che si aggiornano), @n, F4 TABLE, .pcgeo v3; formule
// con i dati sostituiti e i risultati esatti, indice delle formule.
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
using geo::MType;
using geo::State;

namespace {
#define T(id, cond) ::testutil::report(static_cast<bool>(cond), id, __FILE__, __LINE__, #cond)
bool near(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol * std::max(1.0, std::abs(b)); }
geo::Measurement M(const State& s, MType t, std::vector<Id> ops) { return geo::measure(s, geo::MSpec{t, std::move(ops)}); }
std::string MT(const State& s, MType t, std::vector<Id> ops) { return geo::measureValueText(s, geo::MSpec{t, std::move(ops)}, s.options.numFormat); }
bool offered(const State& s, std::vector<Id> sel, MType t) {
    const auto all = geo::available(s, sel);
    return std::any_of(all.begin(), all.end(), [&](const geo::MSpec& m) { return m.type == t && m.ops == sel; });
}
std::string last(const geo::Formula& f) { return f.lines.empty() ? std::string() : f.lines.back(); }
std::string F(const State& s, MType t, std::vector<Id> ops) { return last(geo::formulaOf(s, geo::MSpec{t, std::move(ops)})); }
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
char errorOf(const std::function<void()>& f, std::string* what = nullptr) {
    try { f(); } catch (const SyntaxError& e) { if (what) *what = e.what(); return 'S'; }
    catch (const MathError& e) { if (what) *what = e.what(); return 'M'; }
    catch (const std::exception& e) { if (what) *what = e.what(); return 'E'; }
    return 'N';
}
bool starts(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }
bool roundTrip(const State& s) {
    std::vector<std::uint8_t> b;
    geo::encode(s, b);
    State back;
    return geo::decode(back, b.data(), b.size()) && back == s;
}
const char* kSq = "\xC2\xB2";

// ---------------------------------------------------------------- GA-74: una conica
void ellipse() {
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), p = geo::addPoint(s, 5, 0);
    const Id el = geo::addConic(s, geo::ConicBy::EllipseFoci, {f1, f2, p});
    const auto all = geo::available(s, {el});
    std::vector<MType> types;
    for (const auto& m : all) types.push_back(m.type);
    T("GA-74 voci dell'ellisse nella casella", types == std::vector<MType>({MType::Equation, MType::GeneralEq, MType::ConicType, MType::Center, MType::Vertices,
                                                                             MType::Foci, MType::Directrices, MType::Axes, MType::SemiAxisA, MType::SemiAxisB,
                                                                             MType::Eccentricity, MType::ConicParam, MType::Area, MType::Label}));
    T("GA-74 equazione canonica", MT(s, MType::Equation, {el}) == std::string("x") + kSq + "/25+y" + kSq + "/9=1");
    T("GA-74 equazione generale con interi", MT(s, MType::GeneralEq, {el}) == std::string("9x") + kSq + "+25y" + kSq + "-225=0");
    T("GA-74 tipo dal discriminante", MT(s, MType::ConicType, {el}) == std::string("Ellisse (B") + kSq + "-4AC<0)" && M(s, MType::ConicType, {el}).count == 0);
    T("GA-74 centro (coppia)", MT(s, MType::Center, {el}) == "(0, 0)" && M(s, MType::Center, {el}).count == 2);
    T("GA-74 vertici", MT(s, MType::Vertices, {el}) == "(-5, 0) (5, 0) (0, -3) (0, 3)");
    T("GA-74 fuochi", MT(s, MType::Foci, {el}) == "(-4, 0) (4, 0)");
    T("GA-74 direttrici x = ±a²/c", MT(s, MType::Directrices, {el}) == "x=-6.25; x=6.25");
    T("GA-74 assi: focale, poi l'altro", MT(s, MType::Axes, {el}) == "y=0; x=0");
    T("GA-74 semiassi a e b", near(M(s, MType::SemiAxisA, {el}).v[0], 5) && near(M(s, MType::SemiAxisB, {el}).v[0], 3));
    T("GA-74 eccentricita' c/a", MT(s, MType::Eccentricity, {el}) == "0.8");
    T("GA-74 parametro p = b²/a", MT(s, MType::ConicParam, {el}) == "1.8");
    T("GA-74 area dell'ellisse πab", near(M(s, MType::Area, {el}).v[0], 15 * 3.14159265358979323846, 1e-12));
    T("GA-74 niente asintoti per l'ellisse", !offered(s, {el}, MType::Asymptotes) && MT(s, MType::Asymptotes, {el}) == "Undefined");
    // la casella segue la figura (legata)
    T("GA-74 P in (6, 0): a = 6", geo::dragPoint(s, p, 6, 0) && near(M(s, MType::SemiAxisA, {el}).v[0], 6) && MT(s, MType::Foci, {el}) == "(-4, 0) (4, 0)");
    // ellisse ruotata e traslata: forma ruotata con l'angolo nell'unita' delle Option
    State r;
    r.options.numFormat = geo::FmtNorm;
    const Id rot = geo::addConicEquation(r, "5x^2-6xy+5y^2=8");
    T("GA-74 ruotata: X²/4+Y²=1, φ=45°", MT(r, MType::Equation, {rot}) == std::string("X") + kSq + "/4+Y" + kSq + "=1, \xCF\x86=45\xC2\xB0");
    T("GA-74 ruotata: generale dei coefficienti scritti", MT(r, MType::GeneralEq, {rot}) == std::string("5x") + kSq + "-6xy+5y" + kSq + "-8=0");
    r.options.angle = 1;
    T("GA-74 ruotata in radianti", has(MT(r, MType::Equation, {rot}), "\xCF\x86=0.7853981634"));
    T("GA-74 ruotata: fuochi sulla bisettrice", MT(r, MType::Foci, {rot}) == "(-1.224744871, -1.224744871) (1.224744871, 1.224744871)");
    T("GA-74 ruotata: assi y=x e y=-x", MT(r, MType::Axes, {rot}) == "y=x; y=-x");
    const Id circ = geo::addConicEquation(r, "x^2+y^2-2x=3");
    T("GA-74 circonferenza come conica: tipo, equazione, un fuoco, niente direttrici",
      MT(r, MType::ConicType, {circ}) == std::string("Circonferenza (B") + kSq + "-4AC<0)" && MT(r, MType::Equation, {circ}) == std::string("(x-1)") + kSq + "+y" + kSq + "=4" &&
      MT(r, MType::Foci, {circ}) == "(1, 0)" && !offered(r, {circ}, MType::Directrices) && near(M(r, MType::Eccentricity, {circ}).v[0], 0));
    // unita' di lunghezza
    s.options.lengthUnit = 1;
    const std::string u = std::string(" ") + geo::lengthUnitName(1);
    T("GA-74 unita' di lunghezza su a, b, p e area", geo::unitText(s, MType::SemiAxisA) == u && geo::unitText(s, MType::ConicParam) == u &&
      geo::unitText(s, MType::Area) == u + kSq && geo::unitText(s, MType::Eccentricity).empty());
}

void hyperbolaAndParabola() {
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), p = geo::addPoint(s, 2, 0);
    const Id hy = geo::addConic(s, geo::ConicBy::HyperbolaFoci, {f1, f2, p});
    T("GA-74 iperbole: canonica", MT(s, MType::Equation, {hy}) == std::string("x") + kSq + "/4-y" + kSq + "/12=1");
    T("GA-74 iperbole: generale", MT(s, MType::GeneralEq, {hy}) == std::string("3x") + kSq + "-y" + kSq + "-12=0");
    T("GA-74 iperbole: tipo", MT(s, MType::ConicType, {hy}) == std::string("Iperbole (B") + kSq + "-4AC>0)");
    T("GA-74 iperbole: vertici e fuochi", MT(s, MType::Vertices, {hy}) == "(-2, 0) (2, 0)" && MT(s, MType::Foci, {hy}) == "(-4, 0) (4, 0)");
    T("GA-74 iperbole: asintoti y = ±√3 x", offered(s, {hy}, MType::Asymptotes) && MT(s, MType::Asymptotes, {hy}) == "y=1.732050808x; y=-1.732050808x");
    T("GA-74 iperbole: direttrici x = ±1, e = 2, p = 6", MT(s, MType::Directrices, {hy}) == "x=-1; x=1" && MT(s, MType::Eccentricity, {hy}) == "2" &&
      MT(s, MType::ConicParam, {hy}) == "6");
    T("GA-74 iperbole: niente area", !offered(s, {hy}, MType::Area) && !M(s, MType::Area, {hy}).ok);
    const Id eq = geo::addConicEquation(s, "xy=1");
    T("GA-74 iperbole equilatera xy = 1", MT(s, MType::Equation, {eq}) == "xy=1" && MT(s, MType::ConicType, {eq}) == std::string("Iperbole equilatera (B") + kSq + "-4AC>0)");
    const Id eq2 = geo::addConicEquation(s, "(x-1)(y+2)=-3");
    T("GA-74 iperbole equilatera traslata", MT(s, MType::Equation, {eq2}) == "(x-1)(y+2)=-3");
    const Id vy = geo::addConicEquation(s, "y^2/9-x^2/16=1");
    T("GA-74 iperbole con l'asse focale verticale", MT(s, MType::Equation, {vy}) == std::string("y") + kSq + "/9-x" + kSq + "/16=1" &&
      MT(s, MType::Foci, {vy}) == "(0, -5) (0, 5)" && MT(s, MType::Asymptotes, {vy}) == "y=-0.75x; y=0.75x");

    // parabola da fuoco (0, 1) e direttrice y = -1: y = x²/4
    State q;
    q.options.numFormat = geo::FmtNorm;
    const Id f = geo::addPoint(q, 0, 1), d1 = geo::addPoint(q, -1, -1), d2 = geo::addPoint(q, 1, -1);
    const Id dir = geo::addLine(q, geo::Kind::Line, d1, d2);
    const Id par = geo::addConic(q, geo::ConicBy::FocusDirectrix, {f, dir});
    std::vector<MType> types;
    for (const auto& m : geo::available(q, {par})) types.push_back(m.type);
    T("GA-74 voci della parabola (niente centro, semiassi, asintoti, area)",
      types == std::vector<MType>({MType::Equation, MType::GeneralEq, MType::ConicType, MType::Vertices, MType::Foci, MType::Directrices, MType::Axes,
                                   MType::Eccentricity, MType::ConicParam, MType::Label}));
    T("GA-74 parabola: y = ax² + bx + c", MT(q, MType::Equation, {par}) == std::string("y=0.25x") + kSq);
    T("GA-74 parabola: generale", MT(q, MType::GeneralEq, {par}) == std::string("x") + kSq + "-4y=0");
    T("GA-74 parabola: tipo", MT(q, MType::ConicType, {par}) == std::string("Parabola (B") + kSq + "-4AC=0)");
    T("GA-74 parabola: vertice, fuoco, direttrice, asse", MT(q, MType::Vertices, {par}) == "(0, 0)" && MT(q, MType::Foci, {par}) == "(0, 1)" &&
      MT(q, MType::Directrices, {par}) == "y=-1" && MT(q, MType::Axes, {par}) == "x=0");
    T("GA-74 parabola: e = 1, p = 2, niente centro", MT(q, MType::Eccentricity, {par}) == "1" && MT(q, MType::ConicParam, {par}) == "2" && !M(q, MType::Center, {par}).ok);
    const Id pt = geo::addConicEquation(q, "y=x^2-4x+3");
    T("GA-74 parabola traslata: la forma scritta", MT(q, MType::Equation, {pt}) == std::string("y=x") + kSq + "-4x+3" && MT(q, MType::Vertices, {pt}) == "(2, -1)");
    const Id ph = geo::addConicEquation(q, "x=-y^2/8+1");
    T("GA-74 parabola con l'asse orizzontale", MT(q, MType::Equation, {ph}) == std::string("x=-0.125y") + kSq + "+1" && MT(q, MType::Foci, {ph}) == "(-1, 0)" &&
      MT(q, MType::Directrices, {ph}) == "x=3");
    // indefinita: tutte le voci, tutte "Undefined"
    T("GA-74 conica indefinita: Undefined", geo::dragPoint(q, f, 0, -1) && !geo::defined(q, par) && MT(q, MType::Equation, {par}) == "Undefined" &&
      MT(q, MType::Foci, {par}) == "Undefined" && offered(q, {par}, MType::Asymptotes) && offered(q, {par}, MType::Area));
    T("GA-74 e torna", geo::dragPoint(q, f, 0, 1) && MT(q, MType::Equation, {par}) == std::string("y=0.25x") + kSq);
}

// ---------------------------------------------------------------- GA-68: punto, retta, circonferenza e conica
void withConic() {
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id el = geo::addConicEquation(s, "x^2/25+y^2/9=1");
    const Id in = geo::addPoint(s, 1, 1), on = geo::addPoint(s, 5, 0), out = geo::addPoint(s, 6, 1);
    T("GA-68 punto e conica: Incidenza e Posizione", offered(s, {in, el}, MType::Incidence) && offered(s, {el, in}, MType::Position) && !offered(s, {in, el}, MType::Power));
    T("GA-68 interno, sulla conica, esterno", MT(s, MType::Position, {in, el}) == "Interno" && MT(s, MType::Position, {el, on}) == "Sulla conica" &&
      MT(s, MType::Position, {out, el}) == "Esterno");
    T("GA-68 incidenza Si'/No", MT(s, MType::Incidence, {on, el}) == "S\xC3\xAC" && MT(s, MType::Incidence, {out, el}) == "No");
    const Id hy = geo::addConicEquation(s, "x^2-y^2=1");
    const Id h0 = geo::addPoint(s, 3, 0), h1 = geo::addPoint(s, 0, 3);
    T("GA-68 iperbole: interno = regione del fuoco", MT(s, MType::Position, {h0, hy}) == "Interno" && MT(s, MType::Position, {h1, hy}) == "Esterno");
    // rette
    const Id a = geo::addPoint(s, -1, 0), b = geo::addPoint(s, 1, 0);
    const Id ax = geo::addLine(s, geo::Kind::Segment, a, b);                     // il segmento vale come la sua retta
    const Id t3 = geo::addLineEquation(s, "y=3"), t4 = geo::addLineEquation(s, "y=4");
    T("GA-68 retta e conica: Posizione e Intersezioni", offered(s, {ax, el}, MType::Position) && offered(s, {el, ax}, MType::Intersections));
    T("GA-68 secante", MT(s, MType::Position, {ax, el}) == "Secante" && MT(s, MType::Intersections, {ax, el}) == "(-5, 0) (5, 0)");
    T("GA-68 tangente", MT(s, MType::Position, {el, t3}) == "Tangente" && MT(s, MType::Intersections, {t3, el}) == "(0, 3)");
    T("GA-68 esterna", MT(s, MType::Position, {t4, el}) == "Esterna" && MT(s, MType::Intersections, {t4, el}) == "Nessuna");
    const Id as = geo::addLineEquation(s, "y=x+1");
    T("GA-68 parallela a un asintoto: un punto", MT(s, MType::Intersections, {as, hy}) == "(-1, 0)" && MT(s, MType::Position, {as, hy}) == "Secante");
    // circonferenza: quattro punti, ordinati sulla circonferenza
    const Id o = geo::addPoint(s, 0, 0), r = geo::addPoint(s, 4, 0);
    const Id c = geo::addCircle(s, o, r);
    T("GA-68 circonferenza e conica: Intersezioni", offered(s, {c, el}, MType::Intersections) && !offered(s, {c, el}, MType::Position));
    T("GA-68 quattro intersezioni", MT(s, MType::Intersections, {c, el}) == "(3.307189139, 2.25) (-3.307189139, 2.25) (-3.307189139, -2.25) (3.307189139, -2.25)");
    const Id same = geo::addConicEquation(s, "x^2+y^2=16");
    T("GA-68 la stessa circonferenza: infinite", MT(s, MType::Intersections, {c, same}) == "Infinite");
    // incidenza bloccata: il punto va sulla conica
    State l = s;
    geo::lock(l, geo::MSpec{MType::Incidence, {out, el}});
    T("GA-68 F2 LOCK dell'incidenza: il punto va sulla conica", MT(l, MType::Incidence, {out, el}) == "S\xC3\xAC" && MT(l, MType::Position, {out, el}) == "Sulla conica" &&
      geo::isLocked(l, geo::MSpec{MType::Incidence, {out, el}}));
}

// ---------------------------------------------------------------- GA-80: luoghi
void loci() {
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id o = geo::addPoint(s, 0, 0), c = geo::addPoint(s, 3, 4), r = geo::addPoint(s, 5, 4);
    const Id circ = geo::addCircle(s, c, r);
    const Id p = geo::addPointOn(s, circ, 5, 4);
    const Id m = geo::construct(s, geo::Construct::Midpoint, {o, p})[0];
    const Id lo = geo::construct(s, geo::Construct::Locus, {p, m})[0];
    std::vector<MType> types;
    for (const auto& x : geo::available(s, {lo})) types.push_back(x.type);
    T("GA-80 voci del luogo", types == std::vector<MType>({MType::Equation, MType::GeneralEq, MType::ConicType, MType::Label}));
    T("GA-80 luogo del punto medio: circonferenza", MT(s, MType::Equation, {lo}) == std::string("(x-1.5)") + kSq + "+(y-2)" + kSq + "=1" &&
      MT(s, MType::GeneralEq, {lo}) == std::string("x") + kSq + "+y" + kSq + "-3x-4y+5.25=0" && MT(s, MType::ConicType, {lo}) == "Circonferenza");
    T("GA-80 il luogo segue la figura", geo::dragPoint(s, o, 2, 0) && MT(s, MType::Equation, {lo}) == std::string("(x-2.5)") + kSq + "+(y-2)" + kSq + "=1");
    T("GA-80 formula del luogo: campioni e tolleranza", has(geo::formulaOf(s, geo::MSpec{MType::Equation, {lo}}).lines[0], "241") &&
      has(geo::formulaOf(s, geo::MSpec{MType::Equation, {lo}}).lines[2], "1E-06") && F(s, MType::Equation, {lo}) == MT(s, MType::Equation, {lo}));
    {   // cancello v1.25.0: il residuo (di solito sotto 1E-09) in notazione scientifica, non "0"
        const std::string r = geo::formulaOf(s, geo::MSpec{MType::Equation, {lo}}).lines[2];
        const std::size_t at = r.find("residuo massimo = ");
        T("cancello: residuo del luogo in notazione scientifica", at != std::string::npos && r.size() > at + 22 && r[at + 19] == '.' &&
          r[at + 21] == 'E' && (r[at + 22] == '-' || r[at + 22] == '+'));
    }
    const Id pasted = geo::addMeasureText(s, geo::MSpec{MType::GeneralEq, {lo}}, 0, 0);
    T("GA-80 equazione del luogo incollata (si aggiorna)", geo::measureText(s, *geo::find(s, pasted)) == MT(s, MType::GeneralEq, {lo}) &&
      geo::dragPoint(s, o, 0, 0) && has(geo::measureText(s, *geo::find(s, pasted)), "-3x-4y+5.25=0"));
    // retta
    State l;
    l.options.numFormat = geo::FmtNorm;
    const Id a = geo::addPoint(l, 1, 2), b0 = geo::addPoint(l, 0, -3), b1 = geo::addPoint(l, 1, -1);
    const Id line = geo::addLine(l, geo::Kind::Line, b0, b1);
    const Id q = geo::addPointOn(l, line, 0, -3);
    const Id mq = geo::construct(l, geo::Construct::Midpoint, {a, q})[0];
    const Id ll = geo::construct(l, geo::Construct::Locus, {q, mq})[0];
    T("GA-80 luogo retta: y = 2x − 1.5", MT(l, MType::Equation, {ll}) == "y=2x-1.5" && MT(l, MType::ConicType, {ll}) == "Retta");
    // parabola dei punti equidistanti da F e da d
    State pb;
    pb.options.numFormat = geo::FmtNorm;
    const Id F0 = geo::addPoint(pb, 0, 1), d0 = geo::addPoint(pb, -1, -1), d1 = geo::addPoint(pb, 1, -1);
    const Id dl = geo::addLine(pb, geo::Kind::Line, d0, d1);
    const Id pm = geo::addPointOn(pb, dl, 0.3, -1);
    const Id perp = geo::construct(pb, geo::Construct::Perpendicular, {dl, pm})[0];
    const Id bis = geo::construct(pb, geo::Construct::PerpBisector, {F0, pm})[0];
    const Id X = geo::construct(pb, geo::Construct::Intersection, {perp, bis})[0];
    const Id lp = geo::construct(pb, geo::Construct::Locus, {pm, X})[0];
    T("GA-80 luogo parabola: y = 0.25x²", MT(pb, MType::Equation, {lp}) == std::string("y=0.25x") + kSq && MT(pb, MType::ConicType, {lp}) == "Parabola" &&
      MT(pb, MType::GeneralEq, {lp}) == std::string("x") + kSq + "-4y=0");
    // non riconosciuto
    State nc;
    nc.options.numFormat = geo::FmtNorm;
    const Id fo = geo::addPoint(nc, 0, 0);
    const Id cub = geo::addFunction(nc, "x^3");
    const Id cp = geo::addPointOn(nc, cub, 1, 1);
    const Id mid = geo::construct(nc, geo::Construct::Midpoint, {fo, cp})[0];
    const Id ln = geo::construct(nc, geo::Construct::Locus, {cp, mid})[0];
    T("GA-80 equazione non riconosciuta", MT(nc, MType::Equation, {ln}) == "Equazione non riconosciuta" && MT(nc, MType::GeneralEq, {ln}) == "Equazione non riconosciuta" &&
      MT(nc, MType::ConicType, {ln}) == "Non riconosciuto");
    T("GA-80 il luogo non va in tabella (testo)", errorOf([&] { geo::addTableColumn(nc, geo::MSpec{MType::Equation, {ln}}); }) == 'M');
}

// ---------------------------------------------------------------- GA-64...GA-67: incollare, @n, tabella, blocchi
void pasteLockTable() {
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), p = geo::addPoint(s, 5, 0);
    const Id el = geo::addConic(s, geo::ConicBy::EllipseFoci, {f1, f2, p});
    const Id mf = geo::addMeasureText(s, geo::MSpec{MType::Foci, {el}}, 0, 0);
    const Id ma = geo::addMeasureText(s, geo::MSpec{MType::SemiAxisA, {el}}, 0, 1);
    const Id mt = geo::addMeasureText(s, geo::MSpec{MType::ConicType, {el}}, 0, 2);
    T("GA-64 incollate: «etichetta: testo» ed «etichetta=valore»", geo::measureText(s, *geo::find(s, mf)) == "Fuochi: (-4, 0) (4, 0)" &&
      geo::measureText(s, *geo::find(s, ma)) == "Semiasse a=5" && geo::measureText(s, *geo::find(s, mt)) == std::string("Tipo conica: Ellisse (B") + kSq + "-4AC<0)");
    T("GA-64 il testo si aggiorna", geo::dragPoint(s, f2, 3, 0) && geo::measureText(s, *geo::find(s, mf)) == "Fuochi: (-4, 0) (3, 0)");
    geo::dragPoint(s, f2, 4, 0);
    T("GA-83 misure delle coniche nel file v3", roundTrip(s) && geo::requiredVersion(s) == 3);
    const Id ex = geo::addExpression(s, 3, 3, "@" + std::to_string(geo::find(s, ma)->seq) + "*2");
    T("GA-65 @n con il semiasse", near(geo::measure(s, geo::MSpec{MType::Expression, {ex}}).v[0], 10));
    std::string what;
    T("GA-66 F4 TABLE: numeriche si'", errorOf([&] { geo::addTableColumn(s, geo::MSpec{MType::Eccentricity, {el}}); }) == 'N' &&
      s.columns.back().name == "Eccentricit\xC3\xA0");
    T("GA-66 F4 TABLE: testi no", errorOf([&] { geo::addTableColumn(s, geo::MSpec{MType::Foci, {el}}); }, &what) == 'M' && starts(what, "Argument ERROR"));
    // GA-67: dichiarate
    T("GA-67 bloccabili: a, b, e, p (e centro, area)", geo::lockable(MType::SemiAxisA) && geo::lockable(MType::SemiAxisB) && geo::lockable(MType::Eccentricity) &&
      geo::lockable(MType::ConicParam) && geo::writable(MType::SemiAxisA));
    T("GA-67 sola lettura: tipo, vertici, fuochi, direttrici, assi, asintoti",
      !geo::lockable(MType::ConicType) && !geo::lockable(MType::Vertices) && !geo::lockable(MType::Foci) && !geo::lockable(MType::Directrices) &&
      !geo::lockable(MType::Axes) && !geo::lockable(MType::Asymptotes) && geo::textType(MType::Foci));
    T("GA-67 F2 LOCK di una misura in sola lettura: Argument ERROR",
      errorOf([&] { (void)geo::prepareLock(s, geo::MSpec{MType::ConicType, {el}}); }, &what) == 'M' && what == "Argument ERROR: misura non bloccabile");
    // scrivere un valore: la figura si sposta con il passo minimo e il valore resta bloccato
    State w = s;
    geo::setValue(w, geo::MSpec{MType::SemiAxisA, {el}}, 6);
    T("GA-67 scrivi a = 6", near(M(w, MType::SemiAxisA, {el}).v[0], 6, 1e-7) && geo::isLocked(w, geo::MSpec{MType::SemiAxisA, {el}}));
    T("GA-67 il blocco tiene quando si muove un fuoco", geo::dragPoint(w, f1, -3, 0) && near(M(w, MType::SemiAxisA, {el}).v[0], 6, 1e-7));
    State e = s;
    geo::setValue(e, geo::MSpec{MType::Eccentricity, {el}}, 0.5);
    T("GA-67 scrivi e = 0.5", near(M(e, MType::Eccentricity, {el}).v[0], 0.5, 1e-7));
    State c = s;
    geo::setValue(c, geo::MSpec{MType::Center, {el}}, 1, 2);
    T("GA-67 scrivi il centro (1, 2)", MT(c, MType::Center, {el}) == "(1, 2)");
    T("GA-67 valori non validi: a <= 0, e < 0", errorOf([&] { geo::setValue(e, geo::MSpec{MType::SemiAxisA, {el}}, 0); }, &what) == 'M' && starts(what, "Math ERROR") &&
      errorOf([&] { geo::setValue(e, geo::MSpec{MType::Eccentricity, {el}}, -1); }) == 'M');
    // la conica scritta: i coefficienti sono variabili del risolutore
    State q;
    q.options.numFormat = geo::FmtNorm;
    const Id ce = geo::addConicEquation(q, "x^2+4y^2=4");
    geo::setValue(q, geo::MSpec{MType::SemiAxisB, {ce}}, 1.5);
    T("GA-67 conica scritta: b = 1.5 cambia i coefficienti", near(M(q, MType::SemiAxisB, {ce}).v[0], 1.5, 1e-7) && geo::find(q, ce)->vars != std::vector<double>({1, 0, 4, 0, 0, -4}));
    T("GA-67 l'area bloccata dell'ellisse", errorOf([&] { geo::lock(q, geo::MSpec{MType::Area, {ce}}); }) == 'N');
    // cancello v1.25.0: dopo una scrittura risolta i testi non mostrano il rumore del risolutore
    // (Norm 1 mostrerebbe 1.2E-09; prima della Jacobiana centrale "φ=0°", "y=-2381252.57x")
    auto clean = [](const std::string& t) { return t.find("E-") == std::string::npos && t.find("\xCF\x86") == std::string::npos && t != "Undefined"; };
    State z;
    z.options.numFormat = geo::FmtNorm;
    const Id ze = geo::addConicEquation(z, "x^2/25+y^2/9=1");
    geo::lock(z, geo::MSpec{MType::SemiAxisA, {ze}});
    geo::setValue(z, geo::MSpec{MType::SemiAxisB, {ze}}, 4);
    T("cancello: b = 4 con a bloccato, testi senza rumore",
      MT(z, MType::Equation, {ze}) == "x\xC2\xB2/25+y\xC2\xB2/16=1" && MT(z, MType::GeneralEq, {ze}) == "16x\xC2\xB2+25y\xC2\xB2-400=0" &&
      MT(z, MType::Axes, {ze}) == "y=0; x=0" && MT(z, MType::Foci, {ze}) == "(-3, 0) (3, 0)" && MT(z, MType::Center, {ze}) == "(0, 0)");
    State zp;
    zp.options.numFormat = geo::FmtNorm;
    const Id zf = geo::addPoint(zp, 0, 1), zd = geo::addLineEquation(zp, "y=-1");
    const Id zpa = geo::addConic(zp, geo::ConicBy::FocusDirectrix, {zf, zd});
    bool ok = true;
    for (double p : {3.0, 10.0, 0.5}) {
        State t = zp;
        geo::setValue(t, geo::MSpec{MType::ConicParam, {zpa}}, p);
        const std::string eq = MT(t, MType::Equation, {zpa});
        ok = ok && near(M(t, MType::ConicParam, {zpa}).v[0], p, 1e-7) && MT(t, MType::Axes, {zpa}) == "x=0" && clean(eq) &&
             eq.find("x+") == std::string::npos && eq.find("x-") == std::string::npos && clean(MT(t, MType::GeneralEq, {zpa})) &&
             clean(MT(t, MType::Vertices, {zpa})) && clean(MT(t, MType::Directrices, {zpa}));
    }
    T("cancello: parabola fuoco + direttrice, p = 3, 10, 0.5: asse x=0, nessun termine in x", ok);
    State zh;
    zh.options.numFormat = geo::FmtNorm;
    const Id zy = geo::addConicEquation(zh, "x^2/16-y^2/9=1");
    geo::setValue(zh, geo::MSpec{MType::Eccentricity, {zy}}, 2);
    T("cancello: iperbole con e = 2, testi senza rumore", near(M(zh, MType::Eccentricity, {zy}).v[0], 2, 1e-7) && clean(MT(zh, MType::Equation, {zy})) &&
      clean(MT(zh, MType::GeneralEq, {zy})) && clean(MT(zh, MType::Asymptotes, {zy})) && clean(MT(zh, MType::Directrices, {zy})) &&
      MT(zh, MType::GeneralEq, {zy}).find("xy") == std::string::npos);
}

// ---------------------------------------------------------------- GA-69...GA-71: Formule
void formulas() {
    State s;
    s.options.numFormat = geo::FmtNorm;
    const Id f1 = geo::addPoint(s, -4, 0), f2 = geo::addPoint(s, 4, 0), p = geo::addPoint(s, 5, 0), ph = geo::addPoint(s, 2, 0);
    const Id el = geo::addConic(s, geo::ConicBy::EllipseFoci, {f1, f2, p});
    const Id hy = geo::addConic(s, geo::ConicBy::HyperbolaFoci, {f1, f2, ph});
    T("GA-69 fuochi: c = √(a² − b²) = 4", has(geo::formulaOf(s, geo::MSpec{MType::Foci, {el}}).lines[1], "= 4") && F(s, MType::Foci, {el}) == "(-4, 0) (4, 0)");
    T("GA-70 eccentricita' esatta 4/5", F(s, MType::Eccentricity, {el}) == "e = 4/5 = 0.8");
    T("GA-70 area esatta 15π", F(s, MType::Area, {el}) == "S = 15\xCF\x80 \xE2\x89\x88 47.1238898");
    T("GA-70 tipo: Δ = B² − 4AC con i coefficienti interi", has(geo::formulaOf(s, geo::MSpec{MType::ConicType, {el}}).lines[1], "= -900"));
    T("GA-70 iperbole: b esatto 2√3 (da c e a)", F(s, MType::SemiAxisB, {hy}) == "b = 2\xE2\x88\x9A" "3 \xE2\x89\x88 3.464101615");
    T("GA-70 iperbole: b/a = √3", has(geo::formulaOf(s, geo::MSpec{MType::Asymptotes, {hy}}).lines[1], "\xE2\x88\x9A" "3"));
    T("GA-70 iperbole: p = b²/a = 6", F(s, MType::ConicParam, {hy}) == "p = 6");
    T("GA-69 direttrici: a²/c", has(geo::formulaOf(s, geo::MSpec{MType::Directrices, {hy}}).lines[1], "= 1"));
    const Id in = geo::addPoint(s, 1, 1);
    const auto pos = geo::formulaOf(s, geo::MSpec{MType::Position, {in, el}});
    T("GA-69 punto e conica: f(P) e f(F)", pos.lines.size() == 3 && has(pos.lines[1], "f(P) = -191") && has(pos.lines[1], "f(F) = -81") && last(pos) == "Interno");
    const Id t3 = geo::addLineEquation(s, "y=3");
    T("GA-69 retta e conica: sostituzione", has(geo::formulaOf(s, geo::MSpec{MType::Position, {t3, el}}).lines[1], "secante") && F(s, MType::Position, {t3, el}) == "Tangente");
    // ogni voce proposta per una conica ha una formula non vuota che termina con un risultato
    bool all = true;
    for (Id id : {el, hy})
        for (const auto& m : geo::available(s, {id})) {
            const geo::Formula f = geo::formulaOf(s, m);
            all = all && !f.title.empty() && f.title != "Formula" && !f.lines.empty() && last(f) != "Undefined";
        }
    T("GA-69 tutte le voci delle coniche hanno una formula", all);
    // indice: tre pagine nuove
    T("GA-71 indice: Parabola, Ellisse e iperbole, Coniche e luoghi", geo::formulaIndex(4).title == "Parabola" && geo::formulaIndex(5).title == "Ellisse e iperbole" &&
      geo::formulaIndex(6).title == "Coniche e luoghi" && geo::formulaIndex(6).lines.size() == 8);
}
} // namespace

int main() {
    const std::pair<const char*, void (*)()> groups[] = {{"ellipse", ellipse}, {"hyperbolaAndParabola", hyperbolaAndParabola}, {"withConic", withConic},
                                                         {"loci", loci}, {"pasteLockTable", pasteLockTable}, {"formulas", formulas}};
    for (const auto& g : groups) {
        try { g.second(); } catch (const std::exception& e) { ::testutil::report(false, g.first, __FILE__, __LINE__, std::string("eccezione: ") + e.what()); }
    }
    return testutil::finish("geometry_conic_measure_test");
}
