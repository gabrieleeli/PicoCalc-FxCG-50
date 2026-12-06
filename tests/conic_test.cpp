// v1.27.0: nucleo di Conic Graphs alla parita' (manuale fx-CG50 5-48/5-49,
// 5-59...5-61, Modify 5-36...5-38; voci CG del nucleo di
// docs/reports/ANALISI_FONTI_v1.27.0.md §5, una voce un caso): i 30 modelli
// RECT/POL/PARAM con lettere e condizioni, la forma canonica confrontata con il
// riferimento Python indipendente (tests/conic_reference.py ->
// conic_reference_cases.inc) e con fx::conicmath, i rami del disegno, G-Solve
// per tipo, le intercette, Modify, COPY verso Graph, la sezione 0x0108 e il
// .pcconic v1/v2.
#include "conic.hpp"
#include "expression.hpp"
#include "mode_codec.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <memory>
#include <string>

#include "conic_reference_cases.inc"

using namespace fx;
using conic::Model;
using conic::Solve;

namespace {
constexpr double Pi = 3.14159265358979323846;
bool near(double a, double b, double rel = 1e-12) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }
std::string thrown(const std::function<void()>& f) {
    try { f(); } catch (const std::exception& e) { return e.what(); }
    return {};
}
conic::State stateOf(Model m, std::initializer_list<std::pair<char, double>> v) {
    conic::State s;
    conic::select(s, m);
    for (const auto& p : v) s.set(p.first, p.second);
    return s;
}
conic::State stateOf(const ConicRefCase& c) {
    conic::State s;
    conic::select(s, static_cast<Model>(c.model));
    for (std::size_t i = 0; i < conic::LetterCount; ++i) s.value[i] = c.values[i];
    return s;
}
double quadricValue(const double q[5], double x, double y) { return q[0] * x * x + q[1] * y * y + q[2] * x + q[3] * y + q[4]; }
// Scala per il residuo della quadrica in un punto (con un minimo per i punti vicini all'origine).
double quadricScale(const double q[5], double x, double y) {
    return std::max({1e-12, std::abs(q[0] * x * x), std::abs(q[1] * y * y), std::abs(q[2] * x), std::abs(q[3] * y), std::abs(q[4])});
}
bool samePoint(const conic::Item& it, double x, double y) { return it.shape == conic::Item::Shape::Point && near(it.x, x, 1e-11) && near(it.y, y, 1e-11); }
// Confronto completo di un caso con il riferimento Python (CG-66).
int compareCase(const ConicRefCase& rc) {
    int bad = 0;
    auto expect = [&](bool ok, const char* what) {
        if (!ok) { ++bad; std::printf("  caso %s (%s): %s\n", conic::formula(static_cast<Model>(rc.model)), "rif", what); }
    };
    const conic::State s = stateOf(rc);
    const Model m = static_cast<Model>(rc.model);
    expect(conic::check(s).empty(), "condizioni");
    // Tipo: il riferimento chiama «circonferenza» anche l'ellisse con A = B (Q11: resta ellisse).
    const int want = rc.curve == 1 && conic::curveOf(m) == conic::Curve::Ellipse ? 2 : rc.curve;
    expect(static_cast<int>(conic::curveOf(m)) == want, "tipo");
    const auto menu = conic::solveMenu(conic::curveOf(m));
    auto has = [&](Solve w) { return std::find(menu.begin(), menu.end(), w) != menu.end(); };
    auto run = [&](Solve w) { return conic::solve(s, rc.scale, w); };
    if (has(Solve::Focus)) {
        const auto r = run(Solve::Focus);
        expect(static_cast<int>(r.items.size()) == std::max(rc.nFocus, 1), "numero dei fuochi");
        for (std::size_t i = 0; i < r.items.size() && static_cast<int>(i) < rc.nFocus; ++i) expect(samePoint(r.items[i], rc.focus[2 * i], rc.focus[2 * i + 1]), "fuoco");
    }
    if (has(Solve::Vertex)) {
        const auto r = run(Solve::Vertex);
        expect(static_cast<int>(r.items.size()) == rc.nVertex, "numero dei vertici");
        for (std::size_t i = 0; i < r.items.size() && static_cast<int>(i) < rc.nVertex; ++i) expect(samePoint(r.items[i], rc.vertex[2 * i], rc.vertex[2 * i + 1]), "vertice");
    }
    if (has(Solve::Center)) { const auto r = run(Solve::Center); expect(samePoint(r.items[0], rc.center[0], rc.center[1]), "centro"); }
    if (has(Solve::Radius)) expect(near(run(Solve::Radius).items[0].value, rc.radius, 1e-11), "raggio");
    if (has(Solve::Length)) expect(near(run(Solve::Length).items[0].value, rc.length, 1e-11), "latus rectum");
    if (has(Solve::Eccentricity)) expect(near(run(Solve::Eccentricity).items[0].value, rc.ecc, 1e-11), "eccentricita'");
    auto sameLine = [&](const conic::Item& it, const double want3[3]) {
        const conic::LineForm f = conic::lineForm(it.line);
        if (want3[0] == 1) return f.vertical && near(f.x, want3[1], 1e-11);
        return !f.vertical && near(f.m, want3[1], 1e-11) && near(f.q, want3[2], 1e-11);
    };
    if (has(Solve::Directrix)) expect(sameLine(run(Solve::Directrix).items[0], rc.directrix), "direttrice");
    if (has(Solve::Symmetry)) expect(sameLine(run(Solve::Symmetry).items[0], rc.symmetry), "asse di simmetria");
    if (has(Solve::Asymptote)) {
        const auto r = run(Solve::Asymptote);
        expect(r.items.size() == 2 && sameLine(r.items[0], rc.asym) && sameLine(r.items[1], rc.asym + 3), "asintoti");
    }
    for (int k = 0; k < 2; ++k) {
        const Solve w = k == 0 ? Solve::XIntercept : Solve::YIntercept;
        const int n = k == 0 ? rc.nXi : rc.nYi;
        const double* z = k == 0 ? rc.xi : rc.yi;
        if (n == 0) { expect(thrown([&] { (void)run(w); }) == "Math ERROR: Not Found", "Not Found"); continue; }
        const auto r = run(w);
        expect(static_cast<int>(r.items.size()) == n, "numero delle intercette");
        for (int i = 0; i < n && i < static_cast<int>(r.items.size()); ++i)
            expect(k == 0 ? samePoint(r.items[static_cast<std::size_t>(i)], z[i], 0) : samePoint(r.items[static_cast<std::size_t>(i)], 0, z[i]), "intercetta");
    }
    // Forma canonica contro la quadrica del riferimento e contro conicmath::canonical.
    conicmath::Canonical c;
    expect(conic::canonicalOf(s, rc.scale, c), "canonica");
    conicmath::Quadric q;
    expect(conic::quadricOf(s, rc.scale, q), "quadrica");
    conicmath::Canonical back;
    expect(conicmath::canonical(q, back) && back.type == c.type, "conicmath::canonical");
    const double sc = conicmath::scale(c);
    expect(std::abs(back.x - c.x) <= 1e-9 * sc && std::abs(back.y - c.y) <= 1e-9 * sc, "centro di conicmath");
    return bad;
}
int compareModel(Model m) {
    int n = 0, bad = 0;
    for (const auto& rc : kConicRef)
        if (rc.model == static_cast<int>(m)) { ++n; bad += compareCase(rc); }
    CHECK(n >= 1);
    return bad;
}
// Un modello: formula, lettere, condizioni e i casi del riferimento.
void modelCase(Model m, const char* text, const char* letters, const char* condA) {
    CHECK_EQ_STR(conic::formula(m), text);
    CHECK_EQ_STR(conic::letters(m), letters);
    if (condA) CHECK_EQ_STR(conic::condition(m, letters[0]), condA);
    CHECK(compareModel(m) == 0);
}

// ---------------------------------------------------------------- CG-01 tipi e liste
void typeLists() {
    CHECK(conic::countOf(conic::Kind::Rect) == 9 && conic::countOf(conic::Kind::Polar) == 15 && conic::countOf(conic::Kind::Param) == 6);
    CHECK(conic::ModelCount == 30);
    int total = 0;
    for (std::size_t k = 0; k < conic::KindCount; ++k) {
        const auto kind = static_cast<conic::Kind>(k);
        for (int i = 0; i < conic::countOf(kind); ++i, ++total) {
            const Model m = conic::modelAt(kind, i);
            CHECK(conic::kindOf(m) == kind && conic::indexOf(m) == i);
            const char* parts[4];
            const int n = conic::formulaParts(m, parts);
            CHECK(n == (kind == conic::Kind::Param ? 4 : 2));
        }
    }
    CHECK(total == 30);
    CHECK(conic::modelAt(conic::Kind::Rect, 1) == Model::R2);      // 5-49: «1(RECT) c» = X=AY²+BY+C
    CHECK(conic::modelAt(conic::Kind::Rect, 4) == Model::R5);      // 5-61: «cccc» = circonferenza
    CHECK(conic::modelAt(conic::Kind::Polar, 4) == Model::L5);     // 5-49: «2(POL) cccc» = R=2Acosθ
    CHECK(conic::modelAt(conic::Kind::Param, 1) == Model::P2);     // 5-38: «3(PARAM) c» = X=H+T, Y=K+AT²
    CHECK_EQ_STR(conic::kindName(conic::Kind::Polar), "POL");
    conic::State s;
    conic::select(s, Model::L12);
    CHECK(s.kind == conic::Kind::Polar && s.row[1] == 11 && s.model() == Model::L12);
    s.kind = conic::Kind::Rect;
    CHECK(s.model() == Model::R1);                                  // ogni tipo ricorda la sua riga
}
// ---------------------------------------------------------------- CG-03...CG-23 modelli
void modelR1() { modelCase(Model::R1, "X=A(Y-K)\xC2\xB2+H", "AKH", "(A\xE2\x89\xA0" "0)"); }
void modelR2() { modelCase(Model::R2, "X=AY\xC2\xB2+BY+C", "ABC", "(A\xE2\x89\xA0" "0)"); }
void modelR3() { modelCase(Model::R3, "Y=A(X-H)\xC2\xB2+K", "AHK", "(A\xE2\x89\xA0" "0)"); }
void modelR4() { modelCase(Model::R4, "Y=AX\xC2\xB2+BX+C", "ABC", "(A\xE2\x89\xA0" "0)"); }
void modelR5() { modelCase(Model::R5, "(X-H)\xC2\xB2+(Y-K)\xC2\xB2=R\xC2\xB2", "HKR", nullptr); CHECK_EQ_STR(conic::condition(Model::R5, 'R'), "(R>0)"); }
void modelR6() {
    modelCase(Model::R6, "AX\xC2\xB2+AY\xC2\xB2+BX+CY+D=0", "ABCD", "(A>0)");
    CHECK_EQ_STR(conic::jointCondition(Model::R6), "((B\xC2\xB2+C\xC2\xB2-4AD)>0)");
    CHECK(conic::jointCondition(Model::R5) == nullptr);
}
void modelR7() { modelCase(Model::R7, "(X-H)\xC2\xB2/A\xC2\xB2+(Y-K)\xC2\xB2/B\xC2\xB2=1", "ABHK", "(A>0)"); CHECK_EQ_STR(conic::condition(Model::R7, 'B'), "(B>0)"); }
void modelR8() { modelCase(Model::R8, "(X-H)\xC2\xB2/A\xC2\xB2-(Y-K)\xC2\xB2/B\xC2\xB2=1", "ABHK", "(A>0)"); }
void modelR9() { modelCase(Model::R9, "(Y-K)\xC2\xB2/A\xC2\xB2-(X-H)\xC2\xB2/B\xC2\xB2=1", "ABKH", "(A>0)"); }
void modelP1() { modelCase(Model::P1, "X=H+AT\xC2\xB2, Y=K+T", "AHK", "(A\xE2\x89\xA0" "0)"); }
void modelP2() { modelCase(Model::P2, "X=H+T, Y=K+AT\xC2\xB2", "AHK", "(A\xE2\x89\xA0" "0)"); }
void modelP3() { modelCase(Model::P3, "X=H+RcosT, Y=K+RsinT", "HKR", nullptr); }
void modelP4() { modelCase(Model::P4, "X=H+AcosT, Y=K+BsinT", "ABHK", "(A>0)"); }
void modelP5() { modelCase(Model::P5, "X=H+A/cosT, Y=K+BtanT", "ABHK", "(A>0)"); }
void modelP6() { modelCase(Model::P6, "X=H+BtanT, Y=K+A/cosT", "ABHK", "(A>0)"); }
void modelPolarParabolas() {
    const char* texts[4] = {"R=EP/(1-Ecos\xCE\xB8)", "R=EP/(1+Ecos\xCE\xB8)", "R=EP/(1-Esin\xCE\xB8)", "R=EP/(1+Esin\xCE\xB8)"};
    for (int i = 0; i < 4; ++i) {
        const Model m = static_cast<Model>(static_cast<int>(Model::L1) + i);
        CHECK_EQ_STR(conic::formula(m), texts[i]);
        CHECK(conic::curveOf(m) == conic::Curve::Parabola);
        CHECK(conic::fixedLetter(m, 'E') && !conic::fixedLetter(m, 'P'));
        CHECK(conic::editableLetters(m) == "P");                         // Q3: riga E=1 fissa
        CHECK_EQ_STR(conic::condition(m, 'P'), "(P\xE2\x89\xA0" "0)");
        CHECK(compareModel(m) == 0);
    }
    // Il valore di E nel banco non conta: E e' 1.
    conic::State s = stateOf(Model::L1, {{'E', 0.3}, {'P', 2}});
    CHECK(near(conic::solve(s, 1, Solve::Eccentricity).items[0].value, 1));
    // Apertura: L1 verso destra, L2 sinistra, L3 alto, L4 basso (le icone della lista).
    conicmath::Canonical c;
    const double dir[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int i = 0; i < 4; ++i) {
        conic::select(s, static_cast<Model>(static_cast<int>(Model::L1) + i));
        CHECK(conic::canonicalOf(s, 1, c) && near(std::cos(c.phi), dir[i][0]) && near(std::sin(c.phi), dir[i][1]));
    }
}
void modelL5() {
    modelCase(Model::L5, "R=2Acos\xCE\xB8", "A", "(A\xE2\x89\xA0" "0)");
    conic::State s = stateOf(Model::L5, {{'A', 2}});                        // r = 4cosθ: centro (2, 0), raggio 2
    CHECK(samePoint(conic::solve(s, 1, Solve::Center).items[0], 2, 0));
    CHECK(near(conic::solve(s, 1, Solve::Radius).items[0].value, 2));
}
void modelL6() { modelCase(Model::L6, "R=2Asin\xCE\xB8", "A", "(A\xE2\x89\xA0" "0)"); }
void modelL7() {
    modelCase(Model::L7, "A\xC2\xB2=B\xC2\xB2+R\xC2\xB2-2BRcos(\xCE\xB8-C)", "ABC", "(A>0)");
    CHECK(conic::condition(Model::L7, 'B') == nullptr && conic::condition(Model::L7, 'C') == nullptr);
    // C nell'unita' di Angle: 90° = π/2 rad.
    conic::State s = stateOf(Model::L7, {{'A', 1}, {'B', 2}, {'C', 90}});
    CHECK(samePoint(conic::solve(s, Pi / 180, Solve::Center).items[0], 0, 2));
}
void modelPolarEllipses() {
    for (int i = 0; i < 4; ++i) {
        const Model m = static_cast<Model>(static_cast<int>(Model::L8) + i);
        CHECK(conic::curveOf(m) == conic::Curve::Ellipse && conic::editableLetters(m) == "EP");
        CHECK_EQ_STR(conic::condition(m, 'E'), "(0<E<1)");
        CHECK(compareModel(m) == 0);
    }
    CHECK_EQ_STR(conic::formula(Model::L9), "R=EP/(1+Ecos\xCE\xB8)");
}
void modelPolarHyperbolas() {
    for (int i = 0; i < 4; ++i) {
        const Model m = static_cast<Model>(static_cast<int>(Model::L12) + i);
        CHECK(conic::curveOf(m) == conic::Curve::Hyperbola);
        CHECK_EQ_STR(conic::condition(m, 'E'), "(E>1)");
        CHECK(compareModel(m) == 0);
    }
    CHECK_EQ_STR(conic::formula(Model::L15), "R=EP/(1+Esin\xCE\xB8)");
}
// ---------------------------------------------------------------- CG-26, CG-27
void valuesSharedByLetter() {
    conic::State s;
    conic::reset(s);
    for (double v : s.value) CHECK(v == 0);                                     // Q2: valori iniziali 0 (5-49)
    conic::select(s, Model::R7);
    s.set('A', 1); s.set('B', 2); s.set('H', 2); s.set('K', 1);
    conic::select(s, Model::R8);                                                // foglio di lavoro: «gli stessi valori»
    CHECK(s.get('A') == 1 && s.get('B') == 2 && s.get('H') == 2 && s.get('K') == 1);
    conic::select(s, Model::P5);
    CHECK(s.get('A') == 1 && conic::check(s).empty());
    CHECK(conic::letterIndex('E') == 4 && conic::letterIndex('Z') == -1);
}
void conditionsEveryModel() {
    for (const auto& rc : kConicRefConditions) {
        conic::State s;
        conic::select(s, static_cast<Model>(rc.model));
        for (std::size_t i = 0; i < conic::LetterCount; ++i) s.value[i] = rc.values[i];
        const std::string e = conic::check(s);
        CHECK((e.empty() ? 0 : 1) == rc.error);
        if (!e.empty()) CHECK(e.rfind("Math ERROR: (", 0) == 0);
    }
    // Il testo dice la condizione violata (Q4).
    CHECK_EQ_STR(conic::check(stateOf(Model::R1, {{'A', 0}})), "Math ERROR: (A\xE2\x89\xA0" "0)");
    CHECK_EQ_STR(conic::check(stateOf(Model::R6, {{'A', 1}, {'B', 0}, {'C', 0}, {'D', 1}})), "Math ERROR: ((B\xC2\xB2+C\xC2\xB2-4AD)>0)");
    CHECK_EQ_STR(conic::check(stateOf(Model::L12, {{'E', 1}, {'P', 1}})), "Math ERROR: (E>1)");
    CHECK(!conic::check(stateOf(Model::R5, {{'R', NAN}})).empty());
    // Ogni modello con le sue condizioni: valori violati -> errore, G-Solve lancia.
    for (std::size_t m = 0; m < conic::ModelCount; ++m) {
        conic::State s;
        conic::select(s, static_cast<Model>(m));
        CHECK(!conic::check(s).empty());                                        // tutti 0: nessun modello valido
        CHECK_THROWS(conic::solve(s, 1, Solve::XIntercept));
        CHECK(conic::branches(s, 1, -10, 10, -10, 10).empty());
    }
}
// ---------------------------------------------------------------- CG-33...CG-39 Modify
void modifyStep() {
    conic::State s = stateOf(Model::P2, {{'A', 2}});                         // 5-38: A=2, H=0, K=0
    std::string err;
    s.step = 1;
    CHECK(conic::modifyStep(s, 'H', -1, err) && s.get('H') == -1);           // H = −1
    CHECK(conic::modifyStep(s, 'K', -1, err) && s.get('K') == -1);           // K = −1
    s.step = 0.1;
    for (int k = 0; k < 3; ++k) CHECK(conic::modifyStep(s, 'K', 1, err));
    CHECK(near(s.get('K'), -0.7));
    s.set('K', 0.2); s.step = 0.1;
    CHECK(conic::modifyStep(s, 'K', -1, err) && conic::modifyStep(s, 'K', -1, err) && s.get('K') == 0);   // niente 2,7E−17
    CHECK(conic::modifySet(s, 'A', -3, err) && s.get('A') == -3);
    CHECK(!conic::modifySet(s, 'B', 1, err));                                // B non e' del modello
}
void modifyStepRules() {
    CHECK(conic::checkStep(0.5).empty());
    CHECK_EQ_STR(conic::checkStep(0), "Math ERROR: Step > 0");
    CHECK(!conic::checkStep(-1).empty() && !conic::checkStep(INFINITY).empty() && !conic::checkStep(NAN).empty());
    conic::State s;
    CHECK(s.step == 1);                                                      // Q14: Step iniziale 1
}
void tooManyVariables() {
    CHECK(conic::modifyCheck(1).empty() && conic::modifyCheck(5).empty());
    CHECK_EQ_STR(conic::modifyCheck(6), "Too Many Variables");
    CHECK_EQ_STR(conic::modifyCheck(0), "Requires one variable expression.");
    // I modelli delle coniche hanno da 1 a 4 variabili modificabili.
    for (std::size_t m = 0; m < conic::ModelCount; ++m) {
        const std::size_t n = conic::editableLetters(static_cast<Model>(m)).size();
        CHECK(n >= 1 && n <= 4 && conic::modifyCheck(n).empty());
    }
}
void modifyRefusesCondition() {
    conic::State s = stateOf(Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}});
    std::string err;
    CHECK(!conic::modifyStep(s, 'A', -1, err) && s.get('A') == 1);           // A da 1 a 0: rifiutato
    CHECK_EQ_STR(err, "Math ERROR: (A\xE2\x89\xA0" "0)");
    s.step = 2;
    CHECK(conic::modifyStep(s, 'A', -1, err) && s.get('A') == -1);           // da 1 a −1: valido
    conic::select(s, Model::L8); s.set('E', 0.9); s.set('P', 1); s.step = 0.1;
    CHECK(!conic::modifyStep(s, 'E', 1, err) && s.get('E') == 0.9);          // (0<E<1)
    CHECK(!conic::modifySet(s, 'P', 0, err));
    conic::select(s, Model::L1);
    CHECK(!conic::modifySet(s, 'E', 2, err));                                // E fisso
}
void graphForms() {
    // Ogni modello copiato in Graph: il testo si legge e i punti stanno sulla curva.
    for (const auto& rc : kConicRef) {
        if (rc.scale != 1) continue;                                         // Graph usa l'unita' corrente (radianti qui)
        const conic::State s = stateOf(rc);
        const conic::GraphCopy g = conic::graphCopy(s, 1);
        const auto b1 = parseExpression(g.expr);
        const auto b2 = g.form == conic::GraphForm::Param ? parseExpression(g.expr2) : nullptr;
        int ok = 0;
        for (int k = 1; k < 40; ++k) {
            const double v = -3 + k * 0.15;
            EvalContext ctx;
            double x = 0, y = 0;
            try {
                switch (g.form) {
                case conic::GraphForm::Y: ctx.bind("x", v); x = v; y = evaluateReal(*b1, ctx); break;
                case conic::GraphForm::X: ctx.bind("y", v); y = v; x = evaluateReal(*b1, ctx); break;
                case conic::GraphForm::Polar: { ctx.bind("theta", v); const double r = evaluateReal(*b1, ctx); x = r * std::cos(v); y = r * std::sin(v); break; }
                case conic::GraphForm::Param: ctx.bind("t", v); x = evaluateReal(*b1, ctx); y = evaluateReal(*b2, ctx); break;
                }
            } catch (const std::exception&) { continue; }
            if (!std::isfinite(x) || !std::isfinite(y)) continue;
            CHECK(std::abs(quadricValue(rc.quadric, x, y)) <= 1e-9 * quadricScale(rc.quadric, x, y));
            ++ok;
        }
        CHECK(ok >= 20);
    }
    CHECK(conic::graphCopy(stateOf(Model::R4, {{'A', 1}, {'B', -2}, {'C', -3}}), 1).form == conic::GraphForm::Y);
    CHECK(conic::graphCopy(stateOf(Model::R2, {{'A', 2}, {'B', 1}, {'C', -1}}), 1).form == conic::GraphForm::X);
    CHECK(conic::graphCopy(stateOf(Model::L5, {{'A', 2}}), 1).form == conic::GraphForm::Polar);
    CHECK(conic::graphCopy(stateOf(Model::R7, {{'A', 3}, {'B', 2}}), 1).form == conic::GraphForm::Param);
    const auto tiny = conic::graphCopy(stateOf(Model::R4, {{'A', 1e-20}, {'B', 0}, {'C', -2.5e30}}), 1);
    CHECK(tiny.expr.find('e') == std::string::npos);                         // niente esponente "e" nel testo
    CHECK_NOTHROW(parseExpression(tiny.expr));
    CHECK_THROWS(conic::graphCopy(stateOf(Model::R1, {{'A', 0}}), 1));
}
// ---------------------------------------------------------------- CG-40 rami
void samplingBranches() {
    for (const auto& rc : kConicRef) {
        const conic::State s = stateOf(rc);
        const auto bs = conic::branches(s, rc.scale, -10, 10, -8, 8);
        const bool hyper = conic::curveOf(static_cast<Model>(rc.model)) == conic::Curve::Hyperbola;
        CHECK(bs.size() == (hyper ? 2u : 1u));
        bool inWindow = false;
        for (std::size_t b = 0; b < bs.size(); ++b) {
            CHECK(bs[b].t1 > bs[b].t0 && near((bs[b].t1 - bs[b].t0) / bs[b].dt, conic::SamplesPerBranch, 1e-9));
            double xs = 0, ys = 0;
            for (int k = 0; k <= conic::SamplesPerBranch; ++k) {
                const double t = bs[b].t0 + k * bs[b].dt;
                double x, y;
                CHECK(conic::point(s, rc.scale, b, t, x, y));
                if (!(std::abs(quadricValue(rc.quadric, x, y)) <= 1e-9 * quadricScale(rc.quadric, x, y)))
                    std::printf("  ramo %d caso %s t=%g (%g, %g): %g su %g\n", static_cast<int>(b), conic::formula(static_cast<Model>(rc.model)), t, x, y, quadricValue(rc.quadric, x, y), quadricScale(rc.quadric, x, y));
                CHECK(std::abs(quadricValue(rc.quadric, x, y)) <= 1e-9 * quadricScale(rc.quadric, x, y));
                inWindow = inWindow || (std::abs(x) <= 10 && std::abs(y) <= 8);
                if (k == 0) { xs = x; ys = y; }
            }
            // Parabole e iperboli: gli estremi del ramo sono fuori dalla finestra (la curva la copre).
            if (conic::curveOf(static_cast<Model>(rc.model)) == conic::Curve::Parabola || hyper) CHECK(std::abs(xs) > 10 || std::abs(ys) > 8);
        }
        (void)inWindow;
    }
}
// E1 (fuzz_conic, fase 4): coefficienti estremi accettati dalle condizioni (A = 1E300,
// p minuscolo) davano un intervallo dei rami infinito e un passo non valido.
void branchesExtremeValues() {
    for (double a : {1e300, -1e300, 1e-300}) {
        for (Model m : {Model::R1, Model::R4, Model::P2}) {
            const conic::State s = stateOf(m, {{'A', a}, {'B', 1}, {'C', 0}, {'H', 1e300}, {'K', -1e300}});
            if (!conic::check(s).empty()) continue;
            for (const auto& b : conic::branches(s, 1, -1e300, 1e300, -1e300, 1e300))
                CHECK(std::isfinite(b.t0) && std::isfinite(b.t1) && b.dt > 0 && std::isfinite(b.dt));
        }
    }
    const conic::State h = stateOf(Model::R8, {{'A', 1e-300}, {'B', 1e-300}});
    for (const auto& b : conic::branches(h, 1, -1e300, 1e300, -1e300, 1e300)) CHECK(std::isfinite(b.t1) && b.dt > 0);
}
void traceValuesPolarParam() {
    // POL: R e θ ricostruiscono il punto con la formula del modello.
    conic::State s = stateOf(Model::L8, {{'E', 0.5}, {'P', -3}});
    const auto bs = conic::branches(s, 1, -10, 10, -10, 10);
    for (int k = 0; k < 400; k += 37) {
        double x, y;
        CHECK(conic::point(s, 1, 0, bs[0].t0 + k * bs[0].dt, x, y));
        const auto tv = conic::traceValues(s, 1, x, y);
        CHECK(near(tv.r * std::cos(tv.theta), x, 1e-9) && near(tv.r * std::sin(tv.theta), y, 1e-9));
        CHECK(near(tv.r, 0.5 * -3 / (1 - 0.5 * std::cos(tv.theta)), 1e-9));
        CHECK(tv.theta >= 0 && tv.theta < 2 * Pi);
    }
    // Gradi: θ e T nell'unita' del Setup.
    s = stateOf(Model::L5, {{'A', 2}});
    auto tv = conic::traceValues(s, Pi / 180, 2, 2);                         // punto (2, 2): θ = 45°, R = 2√2
    CHECK(near(tv.theta, 45, 1e-9) && near(tv.r, 2 * std::sqrt(2.0), 1e-9));
    s = stateOf(Model::P4, {{'A', 4}, {'B', 1}, {'H', 0}, {'K', 1}});
    tv = conic::traceValues(s, Pi / 180, 0, 2);                              // T = 90°
    CHECK(near(tv.t, 90, 1e-9));
    s = stateOf(Model::P5, {{'A', 1}, {'B', 2}});
    tv = conic::traceValues(s, 1, 1 / std::cos(2.5), 2 * std::tan(2.5));
    CHECK(near(tv.t, 2.5, 1e-9));
    s = stateOf(Model::P1, {{'A', 0.5}, {'H', 1}, {'K', 1}});
    CHECK(near(conic::traceValues(s, 1, 1 + 0.5 * 4, 3).t, 2));
}
// ---------------------------------------------------------------- CG-52...CG-66 G-Solve
void solveMenus() {
    using conic::Curve;
    auto names = [](Curve c) {
        std::string s;
        for (Solve w : conic::solveMenu(c)) s += std::string(conic::solveName(w)) + " ";
        return s;
    };
    CHECK_EQ_STR(names(Curve::Parabola), "FOCUS VERTEX LENGTH e DIRECTX SYMMETRY X-ICEPT Y-ICEPT ");
    CHECK_EQ_STR(names(Curve::Circle), "CENTER RADIUS X-ICEPT Y-ICEPT ");
    CHECK_EQ_STR(names(Curve::Ellipse), "FOCUS VERTEX CENTER e X-ICEPT Y-ICEPT ");
    CHECK_EQ_STR(names(Curve::Hyperbola), "FOCUS VERTEX CENTER e ASYMPT X-ICEPT Y-ICEPT ");
    // Voce non del tipo: errore.
    const conic::State s = stateOf(Model::R5, {{'H', 1}, {'K', 1}, {'R', 1}});
    CHECK(thrown([&] { (void)conic::solve(s, 1, Solve::Focus); }).find("Math ERROR: FOCUS") == 0);
    // Il tipo viene dal modello anche per POL e PARAM.
    CHECK(conic::curveOf(Model::L7) == Curve::Circle && conic::curveOf(Model::P6) == Curve::Hyperbola && conic::curveOf(Model::L3) == Curve::Parabola);
}
void solveFocus() {
    const conic::State s = stateOf(Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}});      // 5-60: fuoco (3,25; 2)
    const auto r = conic::solve(s, 1, Solve::Focus);
    CHECK(r.items.size() == 1 && samePoint(r.items[0], 3.25, 2));
    const auto e = conic::solve(stateOf(Model::R7, {{'A', 5}, {'B', 3}}), 1, Solve::Focus);
    CHECK(e.items.size() == 2 && samePoint(e.items[0], -4, 0) && samePoint(e.items[1], 4, 0));   // → il secondo
    const auto c = conic::solve(stateOf(Model::R7, {{'A', 2}, {'B', 2}}), 1, Solve::Focus);
    CHECK(c.items.size() == 2 && samePoint(c.items[0], 0, 0) && samePoint(c.items[1], 0, 0));
}
void solveVertex() {
    const auto h = conic::solve(stateOf(Model::R9, {{'A', 1}, {'B', 2}, {'H', 2}, {'K', 1}}), 1, Solve::Vertex);
    CHECK(h.items.size() == 2 && samePoint(h.items[0], 2, 0) && samePoint(h.items[1], 2, 2));   // foglio di lavoro
    const auto e = conic::solve(stateOf(Model::R7, {{'A', 3}, {'B', 2}, {'H', 1}, {'K', -1}}), 1, Solve::Vertex);
    CHECK(e.items.size() == 4);                                                     // un'ellisse ha quattro vertici
    CHECK(samePoint(e.items[0], -2, -1) && samePoint(e.items[1], 4, -1) && samePoint(e.items[2], 1, -3) && samePoint(e.items[3], 1, 1));
    CHECK(conic::solve(stateOf(Model::R3, {{'A', 1}, {'H', 2}, {'K', -3}}), 1, Solve::Vertex).items.size() == 1);
}
void solveCenter() {
    const auto r = conic::solve(stateOf(Model::R5, {{'H', -2}, {'K', -1}, {'R', 2}}), 1, Solve::Center);   // 5-61
    CHECK(r.items.size() == 1 && samePoint(r.items[0], -2, -1));
    CHECK_THROWS(conic::solve(stateOf(Model::R1, {{'A', 1}}), 1, Solve::Center));
}
void solveRadius() {
    const auto r = conic::solve(stateOf(Model::R6, {{'A', 2}, {'B', 0}, {'C', 0}, {'D', -8}}), 1, Solve::Radius);
    CHECK(r.items[0].shape == conic::Item::Shape::Value && near(r.items[0].value, 2));
}
void solveLength() {
    CHECK(near(conic::solve(stateOf(Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}}), 1, Solve::Length).items[0].value, 1));   // 5-60: L=1
    CHECK(near(conic::solve(stateOf(Model::R4, {{'A', 0.25}}), 1, Solve::Length).items[0].value, 4));
    CHECK(near(conic::solve(stateOf(Model::L1, {{'P', 3}}), 1, Solve::Length).items[0].value, 6));     // 2p, p = |P|
}
void solveEccentricity() {
    CHECK(near(conic::solve(stateOf(Model::R8, {{'A', 3}, {'B', 4}}), 1, Solve::Eccentricity).items[0].value, 5.0 / 3));
    CHECK(near(conic::solve(stateOf(Model::L10, {{'E', 0.6}, {'P', 2}}), 1, Solve::Eccentricity).items[0].value, 0.6));
    CHECK(near(conic::solve(stateOf(Model::L14, {{'E', 3}, {'P', 2}}), 1, Solve::Eccentricity).items[0].value, 3));
}
void solveDirectrix() {
    const auto r = conic::solve(stateOf(Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}}), 1, Solve::Directrix);
    const auto f = conic::lineForm(r.items[0].line);
    CHECK(r.items[0].shape == conic::Item::Shape::Line && f.vertical && near(f.x, 2.75));
    // Coniche polari: il fuoco nell'origine e la direttrice x = −P (L1), y = P (L4).
    const auto l1 = conic::lineForm(conic::solve(stateOf(Model::L1, {{'P', 2}}), 1, Solve::Directrix).items[0].line);
    CHECK(l1.vertical && near(l1.x, -2));
    const auto l4 = conic::lineForm(conic::solve(stateOf(Model::L4, {{'P', 2}}), 1, Solve::Directrix).items[0].line);
    CHECK(!l4.vertical && near(l4.m, 0) && near(l4.q, 2));
    CHECK(samePoint(conic::solve(stateOf(Model::L4, {{'P', 2}}), 1, Solve::Focus).items[0], 0, 0));
}
void solveSymmetry() {
    const auto f = conic::lineForm(conic::solve(stateOf(Model::R3, {{'A', -2}, {'H', -1}, {'K', 4}}), 1, Solve::Symmetry).items[0].line);
    CHECK(f.vertical && near(f.x, -1));
    const auto g = conic::lineForm(conic::solve(stateOf(Model::P1, {{'A', 1}, {'H', 0}, {'K', 5}}), 1, Solve::Symmetry).items[0].line);
    CHECK(!g.vertical && g.m == 0 && near(g.q, 5));
}
void solveAsymptotes() {
    const auto r = conic::solve(stateOf(Model::R8, {{'A', 3}, {'B', 4}, {'H', 1}, {'K', 1}}), 1, Solve::Asymptote);
    CHECK(r.items.size() == 2);
    const auto a = conic::lineForm(r.items[0].line), b = conic::lineForm(r.items[1].line);
    CHECK(near(a.m, 4.0 / 3) && near(a.q, 1 - 4.0 / 3) && near(b.m, -4.0 / 3) && near(b.q, 1 + 4.0 / 3));   // ← → tra i due
}
void solveXIntercepts() {
    const auto r = conic::solve(stateOf(Model::R5, {{'H', 3}, {'K', -1}, {'R', std::sqrt(5.0)}}), 1, Solve::XIntercept);
    CHECK(r.items.size() == 2 && samePoint(r.items[0], 1, 0) && samePoint(r.items[1], 5, 0));
    const auto t = conic::solve(stateOf(Model::R5, {{'H', 2}, {'K', 2}, {'R', 2}}), 1, Solve::XIntercept);
    CHECK(t.items.size() == 1 && samePoint(t.items[0], 2, 0));                       // tangenza: una volta
    CHECK_EQ_STR(thrown([] { (void)conic::solve(stateOf(Model::R5, {{'H', 0}, {'K', 5}, {'R', 1}}), 1, Solve::XIntercept); }), "Math ERROR: Not Found");
}
void solveYIntercepts() {
    const auto r = conic::solve(stateOf(Model::R2, {{'A', 2}, {'B', 1}, {'C', -1}}), 1, Solve::YIntercept);   // 2y² + y − 1 = 0
    CHECK(r.items.size() == 2 && samePoint(r.items[0], 0, -1) && samePoint(r.items[1], 0, 0.5));
    CHECK_EQ_STR(thrown([] { (void)conic::solve(stateOf(Model::R1, {{'A', 1}, {'K', 2}, {'H', 3}}), 1, Solve::YIntercept); }), "Math ERROR: Not Found");
}
void solvePolarParam() {
    // Ellisse polare: un fuoco nell'origine, l'altro simmetrico rispetto al centro.
    const auto f = conic::solve(stateOf(Model::L8, {{'E', 0.5}, {'P', 3}}), 1, Solve::Focus);
    CHECK(f.items.size() == 2 && samePoint(f.items[0], 0, 0) && samePoint(f.items[1], 2, 0));   // centro (1, 0), c = 1
    const auto h = conic::solve(stateOf(Model::L12, {{'E', 2}, {'P', 1}}), 1, Solve::Focus);
    CHECK(h.items.size() == 2 && (samePoint(h.items[0], 0, 0) || samePoint(h.items[1], 0, 0)));
    // PARAM come RECT: P5 e R8 con gli stessi valori danno gli stessi elementi.
    const auto a = conic::solve(stateOf(Model::P5, {{'A', 1}, {'B', 2}, {'H', 0}, {'K', 0}}), 1, Solve::Asymptote);
    const auto b = conic::solve(stateOf(Model::R8, {{'A', 1}, {'B', 2}, {'H', 0}, {'K', 0}}), 1, Solve::Asymptote);
    CHECK(near(conic::lineForm(a.items[0].line).m, conic::lineForm(b.items[0].line).m));
    int polar = 0, param = 0;
    for (const auto& rc : kConicRef) {
        const auto k = conic::kindOf(static_cast<Model>(rc.model));
        if (k == conic::Kind::Polar) { ++polar; CHECK(compareCase(rc) == 0); }
        if (k == conic::Kind::Param) { ++param; CHECK(compareCase(rc) == 0); }
    }
    CHECK(polar >= 15 && param >= 6);
}
void solveAllAgainstReference() {
    int n = 0, bad = 0;
    for (const auto& rc : kConicRef) { ++n; bad += compareCase(rc); }
    CHECK(n == static_cast<int>(sizeof kConicRef / sizeof kConicRef[0]) && bad == 0);
    // Ogni modello ha almeno un caso.
    for (std::size_t m = 0; m < conic::ModelCount; ++m) {
        bool any = false;
        for (const auto& rc : kConicRef) any = any || rc.model == static_cast<int>(m);
        CHECK(any);
    }
}
// ---------------------------------------------------------------- CG-70, CG-71 file e sezione
std::vector<std::uint8_t> v1Bytes(std::uint8_t model, const double v[5]) {
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    w.u8(1); w.u8(model);
    for (int i = 0; i < 5; ++i) w.f64(v[i]);
    return out;
}
void fileV1V2() {
    // .pcconic v1 (v1.17.0): modello 0-5 + A B H K R.
    const double v[5] = {3, 2, 1, -1, 4};
    static const Model kOld[6] = {Model::R1, Model::R3, Model::R5, Model::R7, Model::R8, Model::R9};
    for (std::uint8_t m = 0; m < 6; ++m) {
        const auto b = v1Bytes(m, v);
        conic::State s;
        CHECK(conic::decode(s, b.data(), b.size()) && s.model() == kOld[m]);
        CHECK(s.get('H') == 1 && s.get('K') == -1 && s.get('R') == 4);
        // La gemella della v1.17.0 di R9 ((Y−K)²/B² − (X−H)²/A² = 1): A e B scambiati, stessa curva.
        CHECK(m == 5 ? (s.get('A') == 2 && s.get('B') == 3) : (s.get('A') == 3 && s.get('B') == 2));
    }
    {
        const auto b = v1Bytes(5, v);
        conic::State s;
        CHECK(conic::decode(s, b.data(), b.size()));
        const auto r = conic::solve(s, 1, Solve::Vertex);                             // (Y+1)²/2² − (X−1)²/3² = 1: vertici (1, −1 ∓ 2)
        CHECK(samePoint(r.items[0], 1, -3) && samePoint(r.items[1], 1, 1));
    }
    conic::State bad;
    auto b = v1Bytes(6, v);
    CHECK(!conic::decode(bad, b.data(), b.size()));
    // v2: andata e ritorno di tutto lo stato.
    conic::State s = stateOf(Model::L9, {{'E', 0.5}, {'P', 3}, {'A', -1}});
    s.row[0] = 6; s.row[2] = 5; s.step = 0.25; s.color = 4; s.drawn = true;
    std::vector<std::uint8_t> out;
    conic::encode(s, out);
    CHECK(out.size() == 1 + 1 + 3 + 9 * 8 + 8 + 1 + 1 && out[0] == 2);
    conic::State t;
    CHECK(conic::decode(t, out.data(), out.size()) && t == s);
    // Dati non validi: rifiutati senza toccare lo stato.
    auto broken = out; broken[0] = 3;
    conic::State u = t;
    CHECK(!conic::decode(u, broken.data(), broken.size()) && u == t);
    broken = out; broken[1] = 3;
    CHECK(!conic::decode(u, broken.data(), broken.size()));
    broken = out; broken[2] = 9;                                                       // riga RECT oltre 8
    CHECK(!conic::decode(u, broken.data(), broken.size()));
    broken = out; broken[out.size() - 2] = 7;                                           // colore
    CHECK(!conic::decode(u, broken.data(), broken.size()));
    broken = out; broken.pop_back();
    CHECK(!conic::decode(u, broken.data(), broken.size()));
    conic::State z; conic::reset(z); z.step = 0;
    out.clear(); conic::encode(z, out);
    CHECK(!conic::decode(u, out.data(), out.size()));                                 // Step non valido
}
// La v1.26.0: sezione 0x0108 versione 1 (primo byte 1, modello 0-5 + A B H K R).
bool decodeV126(Workspace& ws, std::uint16_t version, const std::uint8_t* d, std::size_t n) {
    return version <= 1 && n > 0 && d[0] == 1 && conic::decode(ws.conic, d, n);
}
void encodeV126(const Workspace& ws, std::vector<std::uint8_t>& out) {
    const double v[5] = {ws.conic.get('A'), ws.conic.get('B'), ws.conic.get('H'), ws.conic.get('K'), ws.conic.get('R')};
    out = v1Bytes(2, v);
}
void sectionV1V2() {
    const double v[5] = {1, 1, 0, 0, 2};
    const auto b1 = v1Bytes(2, v);
    conic::State s;
    CHECK(conic::decode(s, 1, b1.data(), b1.size()) && s.model() == Model::R5 && s.get('R') == 2);
    CHECK(!conic::decode(s, 2, b1.data(), b1.size()));                               // versione del record e primo byte diversi
    std::vector<std::uint8_t> out;
    conic::encode(s, out);
    conic::State t;
    CHECK(conic::decode(t, 2, out.data(), out.size()) && t == s);
    CHECK(!conic::decode(t, 3, out.data(), out.size()));                             // piu' nuova: non letta (conservata dal record)
    for (std::size_t k = 0; k < out.size(); ++k) { conic::State u; CHECK(!conic::decode(u, 2, out.data(), k)); }   // troncata
    CHECK(conic::SectionVersion == 2 && conic::FileVersion == 2);
    // Record v12: la v1.26.0 conserva la sezione v2 senza leggerla; ritorno senza perdite (CG-71).
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    std::vector<SectionCodec> old(codecs, codecs + count);
    bool found = false;
    for (SectionCodec& c : old)
        if (c.id == 0x0108) { found = c.version == 2; c.version = 1; c.decode = decodeV126; c.encode = encodeV126; }
    CHECK(found);
    auto ws = std::make_unique<Workspace>();
    ws->conic = stateOf(Model::L9, {{'E', 0.5}, {'P', 3}});
    ws->conic.step = 0.5; ws->conic.color = 2; ws->conic.drawn = true;
    const auto rec = serializeWorkspace(*ws);
    auto back = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(rec.data(), rec.size(), *back) && back->conic == ws->conic && back->preservedSections.empty());
    auto v126 = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(rec.data(), rec.size(), *v126, old.data(), old.size()));
    bool kept = false;
    for (const RecordSection& r : v126->preservedSections) kept = kept || (r.id == 0x0108 && r.version == 2);
    CHECK(kept && v126->conic == conic::State{});                                    // la v1.26.0 riparte dai valori iniziali
    const auto again = serializeWorkspace(*v126, old.data(), old.size());
    auto ret = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(again.data(), again.size(), *ret) && ret->conic == ws->conic);
    // Un record della v1.26.0 con la sezione v1: letta e portata alla v2.
    auto plain = std::make_unique<Workspace>();
    conic::select(plain->conic, Model::R5); plain->conic.set('R', 7);
    const auto r126 = serializeWorkspace(*plain, old.data(), old.size());
    auto mig = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(r126.data(), r126.size(), *mig) && mig->conic.model() == Model::R5 && mig->conic.get('R') == 7);
}
} // namespace

int main() {
    typeLists();
    modelR1(); modelR2(); modelR3(); modelR4(); modelR5(); modelR6(); modelR7(); modelR8(); modelR9();
    modelP1(); modelP2(); modelP3(); modelP4(); modelP5(); modelP6();
    modelPolarParabolas(); modelL5(); modelL6(); modelL7(); modelPolarEllipses(); modelPolarHyperbolas();
    valuesSharedByLetter();
    conditionsEveryModel();
    modifyStep();
    modifyStepRules();
    tooManyVariables();
    modifyRefusesCondition();
    graphForms();
    samplingBranches();
    branchesExtremeValues();
    traceValuesPolarParam();
    solveMenus();
    solveFocus();
    solveVertex();
    solveCenter();
    solveRadius();
    solveLength();
    solveEccentricity();
    solveDirectrix();
    solveSymmetry();
    solveAsymptotes();
    solveXIntercepts();
    solveYIntercepts();
    solvePolarParam();
    solveAllAgainstReference();
    fileV1V2();
    sectionV1V2();
    return testutil::finish("conic_test");
}
