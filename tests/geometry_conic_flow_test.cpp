// v1.25.0 parti 6 e 7 (solo Pimoroni Pico Plus 2 W): coniche e luoghi con i
// tasti veri dal firmware simulato (app_rig). Un caso per voce della tabella
// di docs/reports/ANALISI_FONTI_v1.25.0.md §3.8 con l'id nel nome. Fase 4:
// schede F3 Draw > Conic e F4 Construct > Conic, equazione con gli errori del
// motore, conica dai punti scelti con EXE o dalla selezione, elementi legati,
// tangente col puntatore, luogo, Undo e disegno. Fase 5: casella OPTN della conica,
// del punto con la conica e del luogo, F2/F3/F4, scrivere un valore, F6 FORMULA.
#include "app_rig.hpp"
#include "conic_math.hpp"
#include "geometry.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;
namespace cm = fx::conicmath;
using testrig::Rig;

namespace {
#define T(id, cond) ::testutil::report(static_cast<bool>(cond), id, __FILE__, __LINE__, #cond)
geo::State& S(Rig& r) { return r.ws().geometry; }
GeometryApp* openGeo(Rig& r) { r.home(); r.type("h"); return r.active<GeometryApp>(); }
GeometryApp* fresh(Rig& r) {
    r.closeError();
    r.home();
    S(r) = geo::State{};
    return openGeo(r);
}
std::string scr(Rig& r) { GeometryApp* g = r.active<GeometryApp>(); return g ? g->screenName() : "-"; }
double niceStep(double scale) {
    const double raw = 6.0 / scale;
    const double p = std::pow(10.0, std::floor(std::log10(raw)));
    for (double m : {1.0, 2.0, 2.5, 5.0, 10.0}) if (m * p >= raw) return m * p;
    return 10 * p;
}
void moveTo(Rig& r, double x, double y) {
    GeometryApp* g = r.active<GeometryApp>();
    if (!g) return;
    const double st = niceStep(S(r).view.scale);
    const long nx = std::lround((x - g->pointerX()) / st), ny = std::lround((y - g->pointerY()) / st);
    for (long i = 0; i < std::abs(nx) && i < 2000; ++i) r.key(nx > 0 ? pk::Right : pk::Left);
    for (long i = 0; i < std::abs(ny) && i < 2000; ++i) r.key(ny > 0 ? pk::Up : pk::Down);
}
void exeAt(Rig& r, double x, double y) { moveTo(r, x, y); r.key(pk::Enter); }
void menu(Rig& r, std::uint8_t fkey, int tab, int item) {
    r.key(fkey);
    for (int i = 0; i < tab; ++i) r.key(pk::Right);
    r.type(std::to_string(item));
}
std::vector<geo::Id> ofDef(Rig& r, geo::Def d) { std::vector<geo::Id> v; for (const auto& o : S(r).objects) if (o.def == d) v.push_back(o.id); return v; }
const geo::Object* lastOf(Rig& r, geo::Def d) { const auto v = ofDef(r, d); return v.empty() ? nullptr : geo::find(S(r), v.back()); }
bool near(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol * std::max(1.0, std::abs(b)); }
std::string err(Rig& r) { return r.errorTitle() + ": " + r.errorDetail(); }
void enterMath(Rig& r, const std::string& text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        r.type(std::string(1, text[i]));
        if (text[i] == '^' && i + 1 < text.size()) { r.type(std::string(1, text[++i])); r.key(pk::Right); }
    }
    r.key(pk::Enter);
}
bool conicIs(const geo::Object* o, cm::Type type, double a, double b) {
    cm::Canonical c;
    return o && geo::conicOf(*o, c) && c.type == type && near(c.a, a, 1e-7) && near(c.b, b, 1e-7);
}
void redraw(Rig& r) { r.fw.draw(board::graphics()); board::present(); }

// ---------------------------------------------------------------- schede
void tabs(Rig& r) {
    GeometryApp* g = fresh(r);
    r.key(pk::F3);
    for (int i = 0; i < 3; ++i) r.key(pk::Right);
    T("GA-72 F3: quarta scheda Conic", g->menuTitle() == "Conic" && g->menuItems().size() == 6 && g->menuItems()[0] == "Parab Foc+Dir" && g->menuItems()[5] == "Conic Equation");
    r.key(pk::Esc);
    r.key(pk::F4);
    for (int i = 0; i < 3; ++i) r.key(pk::Right);
    T("GA-75 F4: quarta scheda Conic", g->menuTitle() == "Conic" && g->menuItems().size() == 7 && g->menuItems()[0] == "Foci" && g->menuItems()[6] == "Locus");
    r.key(pk::Esc);
    r.closeError();
}

// ---------------------------------------------------------------- Draw > Conic
void drawConic(Rig& r) {
    GeometryApp* g = fresh(r);
    menu(r, pk::F3, 3, 6);
    T("GA-72 Conic Equation chiede la conica", scr(r) == "ask");
    enterMath(r, "9x^2+25y^2=225");
    const geo::Object* e = lastOf(r, geo::Def::ConicEq);
    T("GA-72 ellisse da equazione (a = 5, b = 3)", !r.error() && conicIs(e, cm::Type::Ellipse, 5, 3) && e->kind == geo::Kind::Conic);
    const std::size_t n0 = S(r).objects.size();
    menu(r, pk::F3, 3, 6);
    enterMath(r, "x^2-y^2=0");
    T("GA-72 coppia di rette: Math ERROR, nulla si crea", r.error() && r.errorTitle() == "Math ERROR" && S(r).objects.size() == n0);
    r.closeError();
    menu(r, pk::F3, 3, 6);
    enterMath(r, "x^2+=1");
    T("GA-72 Syntax ERROR del motore", r.error() && r.errorTitle() == "Syntax ERROR" && S(r).objects.size() == n0);
    r.closeError();
    menu(r, pk::F3, 3, 6);
    enterMath(r, "xy=4");
    T("GA-72 iperbole ruotata xy = 4", !r.error() && conicIs(lastOf(r, geo::Def::ConicEq), cm::Type::Hyperbola, std::sqrt(8.0), std::sqrt(8.0)));
    // dai punti scelti con EXE
    r.key(pk::Break);
    menu(r, pk::F3, 3, 4);
    T("GA-72 Hyperbola 2 Foci senza selezione: strumento dei punti", scr(r) == "conic-points");
    redraw(r);
    T("GA-72 riga del puntatore: primo fuoco", g->headerText().find("Hyperbola: primo fuoco") != std::string::npos);
    exeAt(r, -5, 6);
    exeAt(r, 5, 6);
    redraw(r);
    T("GA-72 poi il punto della curva", g->headerText().find("punto della curva") != std::string::npos);
    exeAt(r, 4, 6);
    const geo::Object* h = lastOf(r, geo::Def::HyperbolaFoci);
    T("GA-72 iperbole dai fuochi (±5, 6) e dal punto (4, 6)", !r.error() && conicIs(h, cm::Type::Hyperbola, 4, 3));
    const geo::Id hid = h ? h->id : geo::NoId;          // Undo e Redo sostituiscono lo stato: niente puntatori
    // Undo e Redo
    const std::size_t n1 = S(r).objects.size();
    menu(r, pk::F2, 0, 1);
    T("GA-82 Undo toglie l'iperbole e i suoi punti", S(r).objects.size() == n1 - 4);
    menu(r, pk::F2, 0, 1);
    T("GA-82 Redo la rimette", S(r).objects.size() == n1 && geo::defined(S(r), hid));
    // dalla selezione: fuoco e direttrice
    fresh(r);
    menu(r, pk::F3, 2, 2);
    r.enter("y=-1");
    menu(r, pk::F3, 0, 1);
    exeAt(r, 0, 1);
    r.key(pk::Esc);
    r.key(pk::Break);
    exeAt(r, 0, 1);
    exeAt(r, 3, -1);
    T("GA-72 selezione: il fuoco e la direttrice", r.active<GeometryApp>()->selection().size() == 2);
    menu(r, pk::F3, 3, 1);
    const geo::Object* p = lastOf(r, geo::Def::ConicFD);
    cm::Canonical c;
    T("GA-72 parabola da fuoco e direttrice: x² = 4y", !r.error() && p && geo::conicOf(*p, c) && c.type == cm::Type::Parabola && near(c.p, 2) && near(c.y, 0));
    menu(r, pk::F3, 3, 1);
    T("GA-72 senza selezione: Argument ERROR", r.error() && r.errorTitle() == "Argument ERROR");
    r.closeError();
    redraw(r);
    T("GA-72 il disegno della parabola non da' errori", !r.error());
}

// ---------------------------------------------------------------- Construct > Conic, tangente, intersezione
void constructConic(Rig& r) {
    GeometryApp* g = fresh(r);
    menu(r, pk::F3, 3, 6);
    enterMath(r, "9x^2+25y^2=225");
    const geo::Id el = lastOf(r, geo::Def::ConicEq)->id;
    r.key(pk::Break);
    exeAt(r, 5, 0);
    T("GA-75 EXE sulla conica la seleziona", g->selection() == std::vector<geo::Id>({el}));
    menu(r, pk::F4, 3, 1);
    T("GA-75 Foci: due punti legati (±4, 0)", !r.error() && ofDef(r, geo::Def::ConicFocus).size() == 2 && near(geo::find(S(r), ofDef(r, geo::Def::ConicFocus)[1])->g.a[0], 4));
    exeAt(r, 0, 3);
    menu(r, pk::F4, 3, 5);
    T("GA-75 Directrices: due rette", !r.error() && ofDef(r, geo::Def::ConicDirectrix).size() == 2);
    exeAt(r, 0, -3);
    menu(r, pk::F4, 3, 6);
    T("GA-75 Asymptotes di un'ellisse: Math ERROR", r.error() && r.errorTitle() == "Math ERROR");
    r.closeError();
    r.key(pk::Break);
    // tangente col puntatore (Construct > Tangent, poi EXE sulla curva)
    exeAt(r, -5, 0);
    menu(r, pk::F4, 0, 7);
    exeAt(r, -5, 0);
    const geo::Object* t = lastOf(r, geo::Def::Tangent);
    T("GA-76 tangente nel vertice (−5, 0): x = −5", !r.error() && t && near(t->g.a[0], -5, 1e-6) && near(t->g.a[2], -5, 1e-6));
    r.key(pk::Break);
    // tangenti da un punto esterno (Construct > Analytic > Tangents)
    menu(r, pk::F3, 0, 1);
    exeAt(r, 5, 3);
    r.key(pk::Esc);
    r.key(pk::Break);
    exeAt(r, 5, 3);
    exeAt(r, 0, -3);
    menu(r, pk::F4, 2, 4);
    T("GA-24 tangenti da (5, 3) all'ellisse", !r.error() && ofDef(r, geo::Def::TangentFrom).size() == 2);
    r.key(pk::Break);
    // intersezione con una retta
    menu(r, pk::F3, 2, 2);
    r.enter("y=x");
    exeAt(r, 3, 2.5);                                    // sull'ellisse (3, 2.4), lontano dagli altri oggetti
    exeAt(r, 1, 1);
    menu(r, pk::F4, 0, 4);
    const auto ix = ofDef(r, geo::Def::Intersection);
    T("GA-76 ellisse ∩ y = x: due punti", !r.error() && ix.size() == 2 && geo::defined(S(r), ix[0]) && geo::defined(S(r), ix[1]));
    redraw(r);
    T("GA-75 il disegno non da' errori", !r.error());
}

// ---------------------------------------------------------------- luogo
void locus(Rig& r) {
    GeometryApp* g = fresh(r);
    geo::State& s = S(r);
    const geo::Id o = geo::addPoint(s, 0, 0), c = geo::addPoint(s, 3, 4), q = geo::addPoint(s, 5, 4);
    const geo::Id circ = geo::addCircle(s, c, q);
    const geo::Id p = geo::addPointOn(s, circ, 3, 6);
    const geo::Id m = geo::construct(s, geo::Construct::Midpoint, {o, p})[0];
    redraw(r);
    exeAt(r, 3, 6);
    exeAt(r, 1.5, 3);
    T("GA-79 selezione: il motore e il punto", g->selection() == std::vector<geo::Id>({p, m}));
    const std::size_t n0 = S(r).objects.size();
    menu(r, pk::F4, 3, 7);
    const geo::Object* L = lastOf(r, geo::Def::Locus);
    cm::Fit fit;
    T("GA-79 Locus: luogo legato", !r.error() && L && L->kind == geo::Kind::Locus && S(r).objects.size() == n0 + 1);
    T("GA-80 riconosciuto: circonferenza (1.5, 2), r = 1", L && geo::locusFit(*L, fit) && fit.kind == cm::FitKind::Circle && near(fit.c.x, 1.5) && near(fit.r, 1));
    redraw(r);
    T("GA-79 il disegno del luogo non da' errori", !r.error());
    r.key(pk::Break);
    exeAt(r, 0.5, 2);                                    // sul luogo, lontano dalla circonferenza
    r.key(pk::F8);
    redraw(r);
    T("GA-80 casella del luogo: equazione riconosciuta", g->selection().size() == 1 && g->boxText() == "Equazione: (x-1.50)\xC2\xB2+(y-2)\xC2\xB2=1");
    r.key(pk::F8);
    r.key(pk::Break);
    menu(r, pk::F2, 0, 1);
    T("GA-82 Undo toglie il luogo", S(r).objects.size() == n0);
    menu(r, pk::F2, 0, 1);
    // selezione sbagliata
    r.key(pk::Break);
    exeAt(r, 0, 0);
    exeAt(r, 1.5, 3);
    menu(r, pk::F4, 3, 7);
    T("GA-79 motore libero: Argument ERROR", r.error() && r.errorTitle() == "Argument ERROR");
    r.closeError();
    // Delete del motore: il luogo se ne va con lui
    r.key(pk::Break);
    exeAt(r, 3, 6);
    r.key(pk::Backspace);
    T("GA-82 DEL del motore: luogo cancellato a cascata", !r.error() && ofDef(r, geo::Def::Locus).empty() && !geo::find(S(r), p));
    r.closeError();
}

// ---------------------------------------------------------------- fase 5: casella OPTN e Formule
void conicBox(Rig& r) {
    GeometryApp* g = fresh(r);
    menu(r, pk::F3, 3, 6);
    enterMath(r, "9x^2+25y^2=225");
    const geo::Id el = lastOf(r, geo::Def::ConicEq)->id;
    r.key(pk::Break);
    exeAt(r, 5, 0);
    r.key(pk::F8);
    redraw(r);
    T("GA-74 la casella della conica parte dall'equazione canonica", g->boxFocused() && g->boxText() == "Equazione: x\xC2\xB2/25+y\xC2\xB2/9=1");
    r.key(pk::Right);
    r.key(pk::Right);
    redraw(r);
    T("GA-74 tipo dal discriminante", g->boxText() == "Tipo conica: Ellisse (B\xC2\xB2-4AC<0)");
    r.key(pk::F2);
    T("GA-67 F2 LOCK del tipo: Argument ERROR", r.error() && err(r) == "Argument ERROR: misura non bloccabile");
    r.closeError();
    r.key(pk::F4);
    T("GA-66 F4 TABLE del tipo: Argument ERROR", r.error() && err(r) == "Argument ERROR: misura non numerica");
    r.closeError();
    r.key(pk::F6);
    redraw(r);
    T("GA-69 F6 FORMULA del tipo", scr(r) == "formula" && g->headerText() == "Formula: Tipo di conica" && g->boxText() == "Ellisse (B\xC2\xB2-4AC<0)");
    r.key(pk::Esc);
    for (int i = 0; i < 3; ++i) r.key(pk::Right);
    redraw(r);
    T("GA-74 fuochi nella casella", g->boxText() == "Fuochi: (-4, 0) (4, 0)");
    r.key(pk::F3);
    const geo::Object* pasted = &S(r).objects.back();
    T("GA-64 F3 PASTE dei fuochi", pasted->kind == geo::Kind::Measure && geo::measureText(S(r), *pasted) == "Fuochi: (-4, 0) (4, 0)");
    for (int i = 0; i < 3; ++i) r.key(pk::Right);
    redraw(r);
    T("GA-74 semiasse a", g->boxText() == "Semiasse a: 5");
    r.type("6");
    T("GA-67 valore scritto", scr(r) == "ask");
    r.key(pk::Enter);
    r.settle();
    redraw(r);
    T("GA-67 a = 6 e bloccato (coefficienti della conica scritta)", geo::isLocked(S(r), geo::MSpec{geo::MType::SemiAxisA, {el}}) && g->boxText().find("Semiasse a: 6  [bloccata]") == 0);
    T("GA-64 il testo incollato si aggiorna", geo::measureText(S(r), *geo::find(S(r), pasted->id)) != "Fuochi: (-4, 0) (4, 0)");
    r.key(pk::F4);
    T("GA-66 F4 TABLE del semiasse", !r.error() && S(r).columns.size() == 1);
    r.key(pk::F8);
    // punto e conica
    menu(r, pk::F3, 0, 1);
    exeAt(r, 1, 1);
    r.key(pk::Esc);
    r.key(pk::Break);
    exeAt(r, 1, 1);
    exeAt(r, 6, 0);
    r.key(pk::F8);
    r.key(pk::Right);
    redraw(r);
    T("GA-68 punto e conica: posizione", g->selection().size() == 2 && g->boxText() == "Posizione: Interno");
    r.key(pk::F6);
    redraw(r);
    T("GA-69 formula della posizione", scr(r) == "formula" && g->boxText() == "Interno");
    r.key(pk::Esc);
    r.key(pk::F8);
    r.closeError();
}

// ---------------------------------------------------------------- tempo del fotogramma
// VINCOLI della v1.25.0: il disegno delle coniche e dei luoghi deve stare nel tempo di un
// fotogramma. Sul PC si misura r.fw.draw (Geometry intera: assi, oggetti, barra) con
// 20 coniche e 10 luoghi contro la stessa scena con 20 circonferenze (disegnate allo stesso
// modo dalla v1.19.0, fino a 1440 lati: tempo gia' accettato sul dispositivo) e il ricalcolo
// dei 10 luoghi trascinando il punto da cui dipendono. I numeri sono stampati e riportati in
// docs/reports/SVILUPPO_v1.25.0.md; la misura sul dispositivo e' nel collaudo (HW-4xx).
double msPerFrame(Rig& r, int frames) {
    using Clock = std::chrono::steady_clock;
    r.fw.draw(board::graphics());                      // primo disegno fuori dalla misura
    const auto t0 = Clock::now();
    for (int i = 0; i < frames; ++i) r.fw.draw(board::graphics());
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count() / frames;
}
void frameTime(Rig& r) {
    const int frames = 20;
    fresh(r);
    const double empty = msPerFrame(r, frames);
    // 20 circonferenze di raggio 0.5 ... 40 (le grandi a 1440 lati)
    for (int i = 0; i < 20; ++i) {
        const double rad = 0.5 * std::pow(80.0, i / 19.0);
        geo::addCircle(S(r), geo::addPoint(S(r), 0.3 * i - 3, 0), geo::addPoint(S(r), 0.3 * i - 3 + rad, 0));
    }
    const double circles = msPerFrame(r, frames);
    fresh(r);
    // 20 coniche: ellissi fino a a = 40 (1440 lati), iperboli e parabole con il centro lontano
    // (rami lunghi: fino a 2 x 1440 lati) e ruotate
    const char* eqs[] = {"x^2/4+y^2=1", "x^2/25+y^2/9=1", "x^2/400+y^2/100=1", "x^2/1600+y^2/900=1", "5x^2-6xy+5y^2=8",
                         "x^2/16-y^2/9=1", "y^2/4-x^2=1", "xy=1", "(x-30)^2/4-(y-20)^2=1", "x^2-y^2=100",
                         "y=x^2-4x+3", "x=y^2/8", "y=(x-50)^2/100", "x^2+2xy+y^2-8x+8y=0", "y=-x^2/40",
                         "x^2/9+y^2/4=1", "(x+40)^2/9-y^2/16=1", "y=x^2/1000", "x^2/2+y^2/8=1", "2xy=-9"};
    int defined = 0;
    for (const char* e : eqs) defined += geo::defined(S(r), geo::addConicEquation(S(r), e)) ? 1 : 0;
    T("frame: 20 coniche definite", defined == 20);
    const double conics = msPerFrame(r, frames);
    // 10 luoghi del punto medio di O_i e P, P sulla circonferenza di centro C
    const geo::Id c = geo::addPoint(S(r), 1, 1), q = geo::addPoint(S(r), 4, 1);
    const geo::Id circ = geo::addCircle(S(r), c, q);
    const geo::Id p = geo::addPointOn(S(r), circ, 4, 1);
    int loci = 0;
    for (int i = 0; i < 10; ++i) {
        const geo::Id o = geo::addPoint(S(r), i - 5, -3);
        const geo::Id m = geo::construct(S(r), geo::Construct::Midpoint, {o, p})[0];
        const geo::Id lo = geo::construct(S(r), geo::Construct::Locus, {p, m})[0];
        const cm::Pt* pts;
        loci += geo::locusSamples(*geo::find(S(r), lo), pts) == geo::LocusSamples ? 1 : 0;
    }
    T("frame: 10 luoghi da 241 campioni", loci == 10);
    const double all = msPerFrame(r, frames);
    using Clock = std::chrono::steady_clock;
    const auto t0 = Clock::now();
    const int drags = 10;
    bool dragged = true;
    for (int i = 0; i < drags; ++i) dragged = geo::dragPoint(S(r), c, 1 + 0.01 * i, 1) && dragged;
    const double drag = std::chrono::duration<double, std::milli>(Clock::now() - t0).count() / drags;
    T("frame: il trascinamento ricalcola i luoghi", dragged);
    std::printf("tempo del fotogramma (PC, ms): vuoto %.3f, 20 circonferenze %.3f, 20 coniche %.3f, "
                "20 coniche + 10 luoghi %.3f; ricalcolo dei 10 luoghi per passo di trascinamento %.3f\n",
                empty, circles, conics, all, drag);
}
} // namespace

int main() {
    board::init();
    auto r = std::make_unique<Rig>();
    const std::pair<const char*, void (*)(Rig&)> groups[] = {{"tabs", tabs}, {"drawConic", drawConic}, {"constructConic", constructConic}, {"locus", locus},
                                                             {"conicBox", conicBox}, {"frameTime", frameTime}};
    for (const auto& gr : groups) {
        try { gr.second(*r); } catch (const std::exception& e) { ::testutil::report(false, gr.first, __FILE__, __LINE__, std::string("eccezione: ") + e.what()); }
        if (r->error()) { ::testutil::report(false, gr.first, __FILE__, __LINE__, "errore rimasto aperto: " + err(*r)); r->closeError(); }
    }
    return testutil::finish("geometry_conic_flow_test");
}
