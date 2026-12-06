// v1.25.0 (solo Pimoroni Pico Plus 2 W): geometria analitica del piano con i
// tasti veri dal firmware simulato (app_rig). Un caso per voce della tabella di
// docs/reports/ANALISI_FONTI_v1.25.0.md (§3, colonna «vf») con l'id nel nome.
// Fase 4: menu a schede (F3 Draw > Analytic, F4 Construct > Triangle e
// Analytic), richieste con gli errori del motore, costruzioni legate, Undo,
// animazione di k. Fase 5: misure nuove nella casella (scrivere, LOCK, PASTE, TABLE),
// F6 FORMULA e l'indice delle formule in Key Help.
#include "app_rig.hpp"
#include "geometry.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;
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
void selectAt(Rig& r, double x, double y) { exeAt(r, x, y); }
// menu F1-F6: scheda (frecce a destra) e voce (cifra 1-9)
void menu(Rig& r, std::uint8_t fkey, int tab, int item) {
    r.key(fkey);
    for (int i = 0; i < tab; ++i) r.key(pk::Right);
    r.type(std::to_string(item));
}
void point(Rig& r, double x, double y) { menu(r, pk::F3, 0, 1); exeAt(r, x, y); r.key(pk::Esc); }
std::vector<geo::Id> ofDef(Rig& r, geo::Def d) { std::vector<geo::Id> v; for (const auto& o : S(r).objects) if (o.def == d) v.push_back(o.id); return v; }
const geo::Object* lastOf(Rig& r, geo::Def d) { const auto v = ofDef(r, d); return v.empty() ? nullptr : geo::find(S(r), v.back()); }
bool near(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol * std::max(1.0, std::abs(b)); }
std::string err(Rig& r) { return r.errorTitle() + ": " + r.errorDetail(); }
std::string toast(Rig& r) { return r.fw.apps().context().toastText(); }
// Digita come sulla calcolatrice: '^' apre l'esponente (editor Math), il carattere
// dopo e' l'esponente e ▶ ne esce; poi EXE.
void enterMath(Rig& r, const std::string& text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        r.type(std::string(1, text[i]));
        if (text[i] == '^' && i + 1 < text.size()) { r.type(std::string(1, text[++i])); r.key(pk::Right); }
    }
    r.key(pk::Enter);
}

// ---------------------------------------------------------------- menu a schede
void tabs(Rig& r) {
    GeometryApp* g = fresh(r);
    r.key(pk::F3);
    r.key(pk::Right);
    r.key(pk::Right);
    T("GA-22 F3: terza scheda Analytic", g->menuTitle() == "Analytic" && g->menuItems().size() == 5 && g->menuItems()[0] == "Point (x,y)"
      && g->menuItems()[1] == "Line Equation" && g->menuItems()[2] == "Line Point-Slope" && g->menuItems()[3] == "Circle Equation" && g->menuItems()[4] == "Circle 3 Points");
    r.key(pk::Left);
    T("GA-22 indietro: Draw Spec", g->menuTitle() == "Draw Spec");
    r.key(pk::Esc);
    r.key(pk::F4);
    T("GA-15 F4: Construct resta la prima scheda (8 voci)", g->menuTitle() == "Construct" && g->menuItems().size() == 8);
    r.key(pk::Right);
    T("GA-15 scheda Triangle", g->menuTitle() == "Triangle" && g->menuItems().size() == 9 && g->menuItems()[0] == "Centroid" && g->menuItems()[2] == "Circumcircle"
      && g->menuItems()[6] == "Altitude" && g->menuItems()[8] == "Euler Line");
    r.key(pk::Right);
    T("GA-15 scheda Analytic", g->menuTitle() == "Analytic" && g->menuItems().size() == 9 && g->menuItems()[0] == "Nine-Point Circ" && g->menuItems()[3] == "Tangents"
      && g->menuItems()[5] == "Common Tangent" && g->menuItems()[8] == "Circle Pencil");
    r.key(pk::Esc);
    T("GA-15 EXIT chiude", scr(r) == "main");
}

// ---------------------------------------------------------------- Draw > Analytic
void drawAnalytic(Rig& r) {
    GeometryApp* g = fresh(r);
    menu(r, pk::F3, 2, 1);
    T("GA-20 Point (x,y) chiede le coordinate", scr(r) == "ask");
    r.enter("3,4");
    const geo::Object* p = lastOf(r, geo::Def::Free);
    T("GA-20 punto libero (3, 4)", p && near(p->g.a[0], 3) && near(p->g.a[1], 4) && !r.error());
    menu(r, pk::F3, 2, 1);
    r.enter("3");
    T("GA-20 una sola coordinata: Syntax ERROR", r.error() && r.errorTitle() == "Syntax ERROR");
    r.closeError();
    const std::size_t n0 = S(r).objects.size();
    menu(r, pk::F3, 2, 2);
    T("GA-17 Line Equation chiede la retta", scr(r) == "ask");
    r.enter("2x+3y=6");
    const geo::Object* l = lastOf(r, geo::Def::LineEq);
    T("GA-17 retta 2x + 3y = 6", !r.error() && l && l->vars == std::vector<double>({2, 3, -6}) && S(r).objects.size() == n0 + 1);
    menu(r, pk::F3, 2, 2);
    r.enter("2x+*3y=1");
    T("GA-21 Syntax ERROR del motore, nulla si crea", r.error() && r.errorTitle() == "Syntax ERROR" && S(r).objects.size() == n0 + 1);
    r.closeError();
    menu(r, pk::F3, 2, 2);
    enterMath(r, "x^2+y=1");
    T("GA-21 una parabola come retta: Math ERROR", r.error() && r.errorTitle() == "Math ERROR" && r.errorDetail().find("retta") != std::string::npos && S(r).objects.size() == n0 + 1);
    r.closeError();
    menu(r, pk::F3, 2, 4);
    T("GA-18 Circle Equation chiede la circonferenza", scr(r) == "ask");
    enterMath(r, "(x-1)^2+(y+2)^2=9");
    const geo::Object* c = lastOf(r, geo::Def::CircleEq);
    T("GA-18 circonferenza (1, −2), 3", !r.error() && c && c->vars == std::vector<double>({1, -2, 3}));
    menu(r, pk::F3, 2, 4);
    enterMath(r, "x^2+y^2+4=0");
    T("GA-21 circonferenza immaginaria: Math ERROR", r.error() && r.errorTitle() == "Math ERROR");
    r.closeError();
    // Line Point-Slope: punto selezionato
    selectAt(r, 3, 4);
    T("GA-16 punto selezionato", g->selection().size() == 1);
    menu(r, pk::F3, 2, 3);
    T("GA-16 chiede m", scr(r) == "ask");
    r.enter("2");
    const geo::Object* ps = lastOf(r, geo::Def::PointSlope);
    T("GA-16 retta per (3, 4) con m = 2", !r.error() && ps && ps->vars[0] == 2 && ps->flag == 0 && geo::find(S(r), ps->parents[0])->vars == std::vector<double>({3, 4}));
    // senza selezione: il punto si sceglie con EXE, V = verticale
    r.key(pk::Break);
    menu(r, pk::F3, 2, 3);
    T("GA-16 senza selezione: strumento del punto", scr(r) == "slope-point");
    exeAt(r, -2, 1);
    T("GA-16 dopo EXE chiede m", scr(r) == "ask");
    r.enter("V");
    ps = lastOf(r, geo::Def::PointSlope);
    T("GA-16 retta verticale per il punto nuovo (−2, 1)", !r.error() && ps && ps->flag == 1 && near(ps->g.a[0], -2) && scr(r) == "main");
    // Circle 3 Points: da coordinate e da tre punti
    menu(r, pk::F3, 2, 5);
    T("GA-19 senza tre punti chiede le coordinate", scr(r) == "ask");
    const std::size_t n1 = S(r).objects.size();
    r.enter("0,0,4,0,0,3");
    const geo::Object* cc = lastOf(r, geo::Def::Circumcircle);
    T("GA-19 tre punti liberi e la circonferenza", !r.error() && cc && S(r).objects.size() == n1 + 4 && near(cc->g.a[0], 2) && near(cc->g.a[1], 1.5) && near(cc->g.a[2], 2.5));
    menu(r, pk::F3, 2, 5);
    r.enter("0,0,1,1,2,2");
    T("GA-19 punti allineati: Math ERROR, nulla resta", r.error() && r.errorTitle() == "Math ERROR" && S(r).objects.size() == n1 + 4);
    r.closeError();
    // Undo
    const std::size_t n2 = S(r).objects.size();
    menu(r, pk::F3, 2, 2);
    r.enter("y=x");
    T("GA-82 retta creata", S(r).objects.size() == n2 + 1);
    menu(r, pk::F2, 0, 1);
    T("GA-82 Undo la toglie", S(r).objects.size() == n2);
    menu(r, pk::F2, 0, 1);
    T("GA-82 Redo la rimette", S(r).objects.size() == n2 + 1);
    // intestazione con il nome della costruzione
    r.key(pk::Break);
    selectAt(r, 4, 4);
    r.fw.draw(board::graphics());
    T("GA-17 intestazione: Retta da equazione", g->headerText().find("Retta da equazione") != std::string::npos);
}

// ---------------------------------------------------------------- Construct > Triangle e Analytic
void constructs(Rig& r) {
    GeometryApp* g = fresh(r);
    point(r, 0, 0);
    point(r, 4, 0);
    point(r, 0, 3);
    const geo::Id b = S(r).objects[1].id;
    selectAt(r, 0, 0);
    selectAt(r, 4, 0);
    selectAt(r, 0, 3);
    T("GA-01 tre punti selezionati", g->selection().size() == 3);
    menu(r, pk::F4, 1, 1);
    const geo::Object* gc = lastOf(r, geo::Def::Centroid);
    T("GA-01 Triangle > Centroid", !r.error() && gc && near(gc->g.a[0], 4.0 / 3) && near(gc->g.a[1], 1) && g->selection().empty());
    selectAt(r, 0, 0); selectAt(r, 4, 0); selectAt(r, 0, 3);
    menu(r, pk::F4, 1, 3);
    T("GA-03 Triangle > Circumcircle", !r.error() && lastOf(r, geo::Def::Circumcircle) && near(lastOf(r, geo::Def::Circumcircle)->g.a[2], 2.5));
    selectAt(r, 0, 0); selectAt(r, 4, 0); selectAt(r, 0, 3);
    menu(r, pk::F4, 1, 5);
    T("GA-05 Triangle > Incircle", !r.error() && lastOf(r, geo::Def::Incircle) && near(lastOf(r, geo::Def::Incircle)->g.a[2], 1));
    selectAt(r, 0, 0); selectAt(r, 4, 0); selectAt(r, 0, 3);
    menu(r, pk::F4, 1, 9);
    T("GA-13 Triangle > Euler Line", !r.error() && lastOf(r, geo::Def::EulerLine));
    selectAt(r, 0, 3); selectAt(r, 0, 0); selectAt(r, 4, 0);
    menu(r, pk::F4, 1, 7);
    const geo::Object* f = lastOf(r, geo::Def::Foot);
    T("GA-07 Altitude: piede e segmento", !r.error() && f && near(f->g.a[0], 0) && near(f->g.a[1], 0) && S(r).objects.back().kind == geo::Kind::Segment);
    selectAt(r, 0, 3); selectAt(r, 0, 0); selectAt(r, 4, 0);
    menu(r, pk::F4, 1, 8);
    T("GA-08 Median: punto medio di AB e segmento", !r.error() && lastOf(r, geo::Def::Midpoint) && near(lastOf(r, geo::Def::Midpoint)->g.a[0], 2));
    menu(r, pk::F4, 1, 1);
    T("GA-01 senza selezione: Argument ERROR", r.error() && r.errorTitle() == "Argument ERROR");
    r.closeError();
    // il baricentro e' legato: si sposta B
    selectAt(r, 4, 0);
    r.type("v");
    for (int i = 0; i < 8; ++i) r.key(pk::Right);
    r.key(pk::Enter);
    gc = lastOf(r, geo::Def::Centroid);
    T("GA-81 il baricentro segue B", gc && near(gc->g.a[0], (0 + geo::find(S(r), b)->vars[0] + 0) / 3) && geo::find(S(r), b)->vars[0] > 4);
    r.key(pk::Break);
    // Analytic: Ratio Point chiede k
    fresh(r);
    point(r, 0, 0);
    point(r, 6, 3);
    selectAt(r, 0, 0); selectAt(r, 6, 3);
    menu(r, pk::F4, 2, 3);
    T("GA-10 Ratio Point chiede k", scr(r) == "ask");
    r.enter("2");
    const geo::Object* rp = lastOf(r, geo::Def::RatioPoint);
    T("GA-10 punto (4, 2)", !r.error() && rp && near(rp->g.a[0], 4) && near(rp->g.a[1], 2));
    selectAt(r, 0, 0); selectAt(r, 6, 3);
    menu(r, pk::F4, 2, 3);
    r.enter("-1");
    T("GA-10 k = −1: Math ERROR", r.error() && r.errorTitle() == "Math ERROR");
    r.closeError();
    r.key(pk::Break);
    menu(r, pk::F4, 2, 3);
    T("GA-10 selezione sbagliata: Argument ERROR prima di chiedere k", r.error() && r.errorTitle() == "Argument ERROR");
    r.closeError();
    // Tangents da un punto esterno
    fresh(r);
    menu(r, pk::F3, 2, 4);
    enterMath(r, "x^2+y^2=9");
    point(r, 5, 0);
    selectAt(r, 0, 3);
    selectAt(r, 5, 0);
    T("GA-23 circonferenza e punto selezionati", g->selection().size() == 2);
    menu(r, pk::F4, 2, 4);
    T("GA-23 due punti di tangenza e due tangenti", !r.error() && ofDef(r, geo::Def::TangentPoint).size() == 2 && ofDef(r, geo::Def::TangentFrom).size() == 2);
    // due circonferenze: asse radicale, tangenti comuni, fascio
    fresh(r);
    menu(r, pk::F3, 2, 4);
    enterMath(r, "x^2+y^2=25");
    menu(r, pk::F3, 2, 4);
    enterMath(r, "(x-8)^2+y^2=25");
    selectAt(r, -5, 0);
    selectAt(r, 13, 0);
    menu(r, pk::F4, 2, 5);
    T("GA-27 Radical Axis x = 4", !r.error() && lastOf(r, geo::Def::RadicalAxis) && near(lastOf(r, geo::Def::RadicalAxis)->g.a[0], 4));
    selectAt(r, -5, 0);
    selectAt(r, 13, 0);
    menu(r, pk::F4, 2, 6);
    T("GA-29 Common Tangent: quattro rette (due definite)", !r.error() && ofDef(r, geo::Def::CommonTangent).size() == 4);
    selectAt(r, -5, 0);
    selectAt(r, 13, 0);
    menu(r, pk::F4, 2, 9);
    T("GA-32 Circle Pencil chiede k", scr(r) == "ask");
    r.enter("1");
    const geo::Object* pc = lastOf(r, geo::Def::PencilCircle);
    T("GA-32 membro k = 1: (4, 0), 3", !r.error() && pc && near(pc->g.a[0], 4) && near(pc->g.a[2], 3));
    // fasci di rette e animazione di k
    fresh(r);
    point(r, 1, 2);
    selectAt(r, 1, 2);
    menu(r, pk::F4, 2, 7);
    r.enter("3");
    const geo::Object* pl = lastOf(r, geo::Def::PencilLine);
    T("GA-30 Line Pencil k = 3", !r.error() && pl && pl->vars[0] == 3);
    const geo::Id plId = pl ? pl->id : geo::NoId;
    selectAt(r, 2, 5);
    T("GA-34 il membro del fascio selezionato", g->selection().size() == 1 && g->selection()[0] == plId);
    menu(r, pk::F6, 0, 1);
    T("GA-34 Add Animation anima k", !r.error() && S(r).animations.size() == 1 && S(r).animations[0].point == plId && S(r).animations[0].path == plId
      && toast(r).find("k") != std::string::npos);
    menu(r, pk::F6, 0, 4);
    T("GA-34 Edit Animation: la riga di k", scr(r) == "animations");
    r.key(pk::Esc);
    menu(r, pk::F6, 0, 5);
    for (int i = 0; i < 200 && scr(r) != "main"; ++i) r.key(pk::Break);
    T("GA-34 Go (once): alla fine k torna 3", !r.error() && lastOf(r, geo::Def::PencilLine)->vars[0] == 3);
    r.key(pk::Break);
    selectAt(r, 2, 5);
    r.key(pk::Backspace);
    T("GA-82 Delete del fascio: l'animazione se ne va", S(r).animations.empty() && ofDef(r, geo::Def::PencilLine).empty());
    r.closeError();
}

// ---------------------------------------------------------------- fase 5: casella e Formule
void redraw(Rig& r) { r.fw.draw(board::graphics()); board::present(); }
void measureBox(Rig& r) {
    GeometryApp* g = fresh(r);
    point(r, 0, 0);
    point(r, 4, 0);
    point(r, 0, 3);
    r.key(pk::Break);
    selectAt(r, 0, 0);
    selectAt(r, 4, 0);
    selectAt(r, 0, 3);
    r.key(pk::F8);
    redraw(r);
    T("GA-49 tre punti: la casella parte dall'angolo", g->boxFocused() && g->boxText().find("Angolo") == 0);
    for (int i = 0; i < 4; ++i) r.key(pk::Right);
    redraw(r);
    T("GA-51 baricentro nella casella", g->boxText() == "Baricentro: (1.33, 1)");
    r.key(pk::F6);
    redraw(r);
    T("GA-69 F6 FORMULA: la schermata Formule", scr(r) == "formula" && g->headerText() == "Formula: Baricentro" && g->boxText() == "G = (4/3, 1) = (1.33, 1)");
    r.key(pk::Esc);
    T("GA-69 EXIT torna alla casella", scr(r) == "box" && g->boxFocused());
    for (int i = 0; i < 6; ++i) r.key(pk::Right);
    redraw(r);
    T("GA-53 tipo del triangolo", g->boxText() == "Tipo: Scaleno rettangolo");
    r.key(pk::F2);
    T("GA-67 F2 LOCK su una misura in sola lettura", r.error() && err(r) == "Argument ERROR: misura non bloccabile");
    r.closeError();
    r.key(pk::F4);
    T("GA-66 F4 TABLE su una misura di solo testo", r.error() && err(r) == "Argument ERROR: misura non numerica");
    r.closeError();
    r.key(pk::F3);
    const geo::Object* pasted = S(r).objects.empty() ? nullptr : &S(r).objects.back();
    T("GA-64 F3 PASTE del tipo", pasted && pasted->kind == geo::Kind::Measure && pasted->flag == static_cast<std::uint8_t>(geo::MType::TriangleType)
      && geo::measureText(S(r), *pasted) == "Tipo: Scaleno rettangolo");
    r.key(pk::Left);
    r.key(pk::Left);
    redraw(r);
    T("GA-52 R circoscritto", g->boxText() == "R circoscr.: 2.50");
    r.type("5");
    T("GA-67 valore scritto", scr(r) == "ask");
    r.key(pk::Enter);
    r.settle();
    redraw(r);
    const auto pts = ofDef(r, geo::Def::Free);
    T("GA-52 R = 5 e bloccato", pts.size() == 3 && geo::isLocked(S(r), geo::MSpec{geo::MType::Circumradius, pts}) && g->boxText().find("R circoscr.: 5  [bloccata]") == 0);
    r.key(pk::F4);
    T("GA-66 F4 TABLE di una misura numerica", !r.error() && S(r).columns.size() == 1);
    r.key(pk::F8);
    T("GA-69 OPTN chiude la casella", !g->boxFocused() && g->boxText().empty());
    r.closeError();
}
void pencilBox(Rig& r) {
    GeometryApp* g = fresh(r);
    const geo::Id p0 = geo::addPoint(S(r), 1, 2);
    const geo::Id pl = geo::construct(S(r), geo::Construct::PencilProper, {p0}, 0, 0, 3)[0];
    geo::addPoint(S(r), 3, 4);
    r.key(pk::Break);
    selectAt(r, 0, -1);                                  // il fascio y = 3x - 1
    r.key(pk::F8);
    for (int i = 0; i < 5; ++i) r.key(pk::Right);
    redraw(r);
    T("GA-33 parametro k nella casella", g->boxText() == "Parametro k: 3");
    r.type("2");
    r.key(pk::Enter);
    r.settle();
    redraw(r);
    T("GA-33 k scritto: 2", near(geo::find(S(r), pl)->vars[0], 2) && g->boxText().find("Parametro k: 2") == 0);
    r.key(pk::Right);
    redraw(r);
    T("GA-36 centro del fascio", g->boxText() == "Centro fascio: (1, 2)");
    r.key(pk::Esc);
    selectAt(r, 3, 4);
    r.key(pk::F8);
    for (int i = 0; i < 2; ++i) r.key(pk::Right);
    redraw(r);
    T("GA-37 k per il punto", g->boxText() == "k per il punto: 1 (y=x+1)");
    r.key(pk::F6);
    redraw(r);
    T("GA-69 Formula del membro per il punto", scr(r) == "formula" && g->boxText() == "k = 1:  y=x+1");
    r.key(pk::Esc);
    r.key(pk::F8);
    r.closeError();
}
void keyHelp(Rig& r) {
    GeometryApp* g = fresh(r);
    menu(r, pk::F1, 0, 4);
    redraw(r);
    T("GA-71 Key Help: le pagine dei tasti restano", scr(r) == "help" && g->headerText() == "Key Help 1/3");
    r.key(pk::F6);
    redraw(r);
    T("GA-71 F6 FORMUL: indice delle formule", scr(r) == "formula-index" && g->headerText() == "Formule 1/7: Punti e rette");
    r.key(pk::Right);
    redraw(r);
    T("GA-71 pagina seguente", g->headerText() == "Formule 2/7: Triangoli");
    r.key(pk::Left);
    r.key(pk::Left);
    redraw(r);
    T("GA-71 pagina precedente (giro)", g->headerText() == "Formule 7/7: Coniche e luoghi");
    r.key(pk::F1);
    redraw(r);
    T("GA-71 F1 KEYS torna ai tasti", scr(r) == "help" && g->headerText() == "Key Help 1/3");
    r.key(pk::Esc);
    T("GA-71 EXIT", scr(r) == "main");
}
} // namespace

int main() {
    board::init();
    auto r = std::make_unique<Rig>();
    const std::pair<const char*, void (*)(Rig&)> groups[] = {{"tabs", tabs}, {"drawAnalytic", drawAnalytic}, {"constructs", constructs},
                                                                {"measureBox", measureBox}, {"pencilBox", pencilBox}, {"keyHelp", keyHelp}};
    for (const auto& gr : groups) {
        try { gr.second(*r); } catch (const std::exception& e) { ::testutil::report(false, gr.first, __FILE__, __LINE__, std::string("eccezione: ") + e.what()); }
        if (r->error()) { ::testutil::report(false, gr.first, __FILE__, __LINE__, "errore rimasto aperto: " + err(*r)); r->closeError(); }
    }
    return testutil::finish("geometry_v125_flow_test");
}
