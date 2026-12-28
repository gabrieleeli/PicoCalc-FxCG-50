// v1.30.0: nucleo di Picture Plot alla parita' del capitolo 15 (solo Pimoroni Pico
// Plus 2 W). Un caso per ogni voce «N» di docs/reports/ANALISI_FONTI_v1.30.0.md; i
// valori attesi vengono da tests/picture_plot_reference.py (Python indipendente).
#include "picture_plot.hpp"
#include "expression.hpp"
#include "graph_engine.hpp"
#include "stat_engine.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace fx;
namespace {
#include "picture_plot_reference_cases.inc"

pplot::State withPoints(const double* xs, const double* ys, int n) {
    pplot::State s;
    for (int k = 0; k < n; ++k) pplot::addPoint(s, xs[k], ys[k], 0);
    return s;
}
bool near(double a, double b, double rel) { return std::abs(a - b) <= rel * (1 + std::abs(b)); }
pict::Image solidImage(std::uint16_t color, int w = pplot::Columns, int h = pplot::Rows) {
    std::vector<std::uint16_t> px(static_cast<std::size_t>(w) * h, color);
    for (int x = 0; x < w; ++x) px[static_cast<std::size_t>(x)] = static_cast<std::uint16_t>(color ^ 0x1F);   // una riga diversa
    pict::Image img;
    CHECK(pict::encode(px.data(), w, w, h, img));
    return img;
}

// X1 (15-13), PP-60: T = Start + k*Step con Start 0 e Step 1 iniziali.
void timeValues() {
    pplot::State s;
    CHECK(s.tStart == 0 && s.tStep == 1);
    for (const RefTime& r : kRefTimes) {
        s.tStart = r.start; s.tStep = r.step;
        for (int k = 0; k < r.n; ++k) CHECK(pplot::timeAt(s, static_cast<std::size_t>(k)) == r.t[k]);
    }
}
// X2 (15-15), PP-58: Start 1, Step 1,5 -> 1; 2,5; 4; 5,5.
void timeSetting() {
    pplot::State s;
    CHECK(pplot::validateTime(1, 1.5).empty());
    s.tStart = 1; s.tStep = 1.5;
    const double expected[] = {1, 2.5, 4, 5.5};
    for (std::size_t k = 0; k < 4; ++k) CHECK(pplot::timeAt(s, k) == expected[k]);
}
// X3 (15-15), PP-59: -1E+10 < Start < 1E+10, 0 < Step < 1E+10.
void timeLimits() {
    for (const RefLimit& r : kRefLimits) CHECK(pplot::validateTime(r.start, r.step).empty() == r.ok);
    CHECK(!pplot::validateTime(std::nan(""), 1).empty() && !pplot::validateTime(0, INFINITY).empty());
    CHECK(pplot::validateTime(0, 0).rfind("Out of Domain", 0) == 0);
}
// X5 (15-8), PP-25: tasti 1-9, centro della zona.
void jumpZones() {
    for (const RefJump& r : kRefJumps) {
        int px = -1, py = -1;
        CHECK(pplot::jumpZone(r.digit, px, py) && px == r.px && py == r.py);
    }
    int px, py;
    CHECK(!pplot::jumpZone(0, px, py) && !pplot::jumpZone(10, px, py));
}
// PP-26: pixel -> coordinate della V-Window (centro del pixel, come Graph) e ritorno.
void pixelToPlane() {
    for (const RefPixel& r : kRefPixels) {
        ViewWindow v;
        v.xmin = r.v[0]; v.xmax = r.v[1]; v.ymin = r.v[2]; v.ymax = r.v[3];
        double x, y, px, py;
        pplot::toPlane(v, r.px, r.py, x, y);
        CHECK(near(x, r.x, 1e-12) && near(y, r.y, 1e-12));
        pplot::toScreen(v, x, y, px, py);
        CHECK(std::abs(px - r.px) < 1e-9 && std::abs(py - r.py) < 1e-9);
        // lo stesso calcolo di graph::Viewport (TRACE, SKETCH)
        const graph::Viewport vp(v);
        CHECK(near(vp.mathX(vp.left() + r.px), x, 1e-12) && near(vp.mathY(vp.top() + r.py), y, 1e-12));
    }
}
// X6, PP-80: regressioni sui punti uguali al riferimento Python.
void regressionReference() {
    for (const RefReg& r : kRefRegs) {
        std::vector<double> xs(r.x, r.x + r.n), ys(r.y, r.y + r.n);
        pplot::State s = withPoints(r.x, r.y, r.n);
        std::vector<double> px, py;
        pplot::regressionData(s, false, px, py);
        CHECK(px == xs && py == ys);
        const stats::Fit f = stats::fit(static_cast<stats::Reg>(r.type), px, py);
        if (r.ncoef > 0) {
            CHECK(static_cast<int>(f.ncoef) == r.ncoef);
            for (int i = 0; i < r.ncoef; ++i)
                ::testutil::report(near(f.coef[static_cast<std::size_t>(i)], r.coef[i], 1e-9), "coefficiente", __FILE__, __LINE__,
                                   std::string(r.name) + " " + std::to_string(i));
        } else {
            double sse = 0;
            for (int k = 0; k < r.n; ++k) { const double d = f.predict(r.x[k]) - r.y[k]; sse += d * d; }
            ::testutil::report(sse <= r.sse + 1e-9 * (1 + r.sse), "residuo", __FILE__, __LINE__, std::string(r.name));
        }
        // La regressione disegnata conserva tipo e coefficienti (formula e valori).
        const pplot::Drawn d = pplot::Drawn::of(f);
        CHECK(d.present() && d.fit().expression() == f.expression());
        CHECK(near(d.fit().predict(1.25), f.predict(1.25), 1e-15));
    }
}
// PP-84: dati non adatti -> l'errore di Statistics.
void regressionErrors() {
    const double x1[] = {2}, y1[] = {3};
    pplot::State one = withPoints(x1, y1, 1);
    std::vector<double> xs, ys;
    pplot::regressionData(one, false, xs, ys);
    CHECK_THROWS(stats::fit(stats::Reg::LinearAx, xs, ys));
    const double x2[] = {-1, 1, 2}, y2[] = {1, 2, 3};
    pplot::State neg = withPoints(x2, y2, 3);
    pplot::regressionData(neg, false, xs, ys);
    CHECK_THROWS(stats::fit(stats::Reg::Log, xs, ys));
}
// PP-85: cambiando i punti la regressione disegnata si toglie.
void regressionFollows() {
    const double x[] = {0, 1, 2}, y[] = {1, 3, 5};
    pplot::State s = withPoints(x, y, 3);
    std::vector<double> xs, ys;
    pplot::regressionData(s, false, xs, ys);
    s.regXY = pplot::Drawn::of(stats::fit(stats::Reg::LinearAx, xs, ys));
    s.regT = s.regXY;
    pplot::recolorAll(s, 1);
    CHECK(s.regXY.present() && s.regT.present());           // il colore non cambia i dati
    pplot::movePoint(s, 1, 1, 4);
    CHECK(!s.regXY.present() && !s.regT.present() && s.modified);
}
// PP-76, Q18: regressione del lato destro su (T, Y) o (T, X).
void regressionTime() {
    const double x[] = {4.7, 3.3, 1.7, 0}, y[] = {-1.4, 0.6, 2, 2.5};
    pplot::State s = withPoints(x, y, 4);
    s.tStart = 1; s.tStep = 1.5;
    std::vector<double> ts, vs;
    pplot::regressionData(s, true, ts, vs);
    CHECK(ts == (std::vector<double>{1, 2.5, 4, 5.5}) && vs == (std::vector<double>{-1.4, 0.6, 2, 2.5}));
    s.ax.plane = pplot::Plane::TX;
    pplot::regressionData(s, true, ts, vs);
    CHECK(vs == (std::vector<double>{4.7, 3.3, 1.7, 0}));
    const stats::Fit f = stats::fit(stats::Reg::LinearAx, ts, vs);
    CHECK_NEAR(f.coef[0], -11.775 / 11.25, 1e-12);            // pendenza della x rispetto a T
}
// X9, PP-31, PP-36, PP-110: 999 punti su un'immagine, uno per fotogramma su un flipbook.
void plotLimit() {
    pplot::State s;
    s.kind = pplot::Kind::Picture;
    CHECK(pplot::plotLimit(s, 0) == 999);
    for (std::size_t k = 0; k < pplot::MaxPoints; ++k) pplot::addPoint(s, 1, 2, 0);
    bool tooMany = false;
    try { pplot::addPoint(s, 1, 2, 0); } catch (const MathError& e) { tooMany = std::string(e.what()).rfind("Too many plots", 0) == 0; }
    CHECK(tooMany && s.points.size() == 999);
    pplot::State b;
    b.kind = pplot::Kind::Book;
    CHECK(pplot::plotLimit(b, 7) == 7 && pplot::plotLimit(b, 99) == 30);
    for (int k = 0; k < 7; ++k) pplot::addPoint(b, k, k, 7);
    CHECK_THROWS_AS(pplot::addPoint(b, 0, 0, 7), MathError);
    CHECK_THROWS_AS(pplot::addPoint(b, NAN, 0, 7), MathError);
}
// PP-26, PP-50: il punto prende Plot Color; tre forme, la croce iniziale.
void plotTypes() {
    pplot::State s;
    CHECK(s.set.plotType == pplot::Shape::Cross && s.set.plotColor == static_cast<std::uint8_t>(GraphColor::Magenta));
    CHECK(s.set.sketchColor == static_cast<std::uint8_t>(GraphColor::Magenta) && !s.set.axtransManual);
    s.set.plotColor = static_cast<std::uint8_t>(GraphColor::Green);
    pplot::addPoint(s, 1, 1, 0);
    CHECK(s.points[0].color == static_cast<std::uint8_t>(GraphColor::Green));
    for (int t = 0; t < 3; ++t) { s.set.plotType = static_cast<pplot::Shape>(t); CHECK(static_cast<int>(s.set.plotType) == t); }
}
// PP-27, Q12: UNDO toglie l'ultimo, un secondo UNDO lo rimette.
void undoRedo() {
    pplot::State s;
    pplot::UndoBuffer u;
    CHECK(!pplot::undo(s, u, 0));
    pplot::addPoint(s, 1, 2, 0);
    pplot::addPoint(s, 3, 4, 0);
    CHECK(pplot::undo(s, u, 0) && s.points.size() == 1 && u.has);
    CHECK(pplot::undo(s, u, 0) && s.points.size() == 2 && s.points[1].x == 3 && !u.has);
    CHECK(pplot::undo(s, u, 0) && s.points.size() == 1);
}
// PP-33: i punti fuori dalla V-Window restano nei dati.
void pointsOutside() {
    pplot::State s;
    pplot::addPoint(s, 100, -200, 0);
    ViewWindow v;
    double px, py;
    pplot::toScreen(v, s.points[0].x, s.points[0].y, px, py);
    CHECK(px > pplot::Columns && py > pplot::Rows && s.points.size() == 1);
}
// PP-34, PP-35, PP-41, Q13: fotogrammi.
void frameOfPlot() {
    pplot::State s;
    s.kind = pplot::Kind::Book;
    CHECK(pplot::frameForNext(s, 5) == 0 && pplot::frameForShown(s, 5) == 0);
    pplot::addPoint(s, 0, 0, 5);
    CHECK(pplot::frameForNext(s, 5) == 1 && pplot::frameForShown(s, 5) == 0);
    for (int k = 0; k < 4; ++k) pplot::addPoint(s, 0, 0, 5);
    CHECK(pplot::frameForNext(s, 5) == 4 && pplot::frameForShown(s, 5) == 4);
    pplot::State p;                                          // immagine singola: sempre il fotogramma 0
    pplot::addPoint(p, 0, 0, 0);
    CHECK(pplot::frameForNext(p, 0) == 0 && pplot::frameForShown(p, 1) == 0);
}
// PP-38, X8: PLAY Auto, tre giri.
void playSchedule() {
    CHECK(pplot::playLength(5) == 15 && pplot::playLength(0) == 0);
    std::vector<std::size_t> seq;
    for (std::size_t i = 0; i < pplot::playLength(3); ++i) seq.push_back(pplot::playFrame(i, 3));
    CHECK(seq == (std::vector<std::size_t>{0, 1, 2, 0, 1, 2, 0, 1, 2}));
}
// PP-45: spostamento di un punto.
void movePlot() {
    pplot::State s;
    pplot::addPoint(s, 1, 1, 0);
    pplot::addPoint(s, 2, 2, 0);
    pplot::movePoint(s, 0, -3, 5);
    CHECK(s.points[0].x == -3 && s.points[0].y == 5 && s.points[1].x == 2);
    pplot::movePoint(s, 9, 0, 0);                            // indice inesistente: niente
    CHECK(s.points.size() == 2);
    CHECK_THROWS(pplot::movePoint(s, 1, INFINITY, 0));
}
// PP-47, PP-48: Plot Color e FORMAT cambiano tutti i punti e il SET UP.
void recolorAll() {
    pplot::State s;
    for (int k = 0; k < 3; ++k) pplot::addPoint(s, k, k, 0);
    pplot::recolorOne(s, 1, 0);
    pplot::recolorAll(s, static_cast<std::uint8_t>(GraphColor::Cyan));
    for (const pplot::Point& p : s.points) CHECK(p.color == static_cast<std::uint8_t>(GraphColor::Cyan));
    CHECK(s.set.plotColor == static_cast<std::uint8_t>(GraphColor::Cyan));
    pplot::recolorAll(s, 99);                                // colore inesistente: niente
    CHECK(s.set.plotColor == static_cast<std::uint8_t>(GraphColor::Cyan));
}
// PP-97: FORMAT in TRACE cambia solo il punto.
void recolorOne() {
    pplot::State s;
    for (int k = 0; k < 3; ++k) pplot::addPoint(s, k, k, 0);
    pplot::recolorOne(s, 2, static_cast<std::uint8_t>(GraphColor::Blue));
    CHECK(s.points[2].color == static_cast<std::uint8_t>(GraphColor::Blue) && s.points[0].color == s.set.plotColor);
    CHECK(s.set.plotColor == static_cast<std::uint8_t>(GraphColor::Magenta));
}
// PP-54: modifica di X o Y in Plot List.
void editCoordinate() {
    pplot::State s;
    pplot::addPoint(s, 4.7, -1.4, 0);
    pplot::setCoordinate(s, 0, 0, 3.3);
    pplot::setCoordinate(s, 0, 1, 0.6);
    CHECK(s.points[0].x == 3.3 && s.points[0].y == 0.6);
    CHECK_THROWS(pplot::setCoordinate(s, 0, 0, 1e100));
    CHECK(pplot::column(s, 0) == std::vector<double>{3.3} && pplot::column(s, 1) == std::vector<double>{0.6});
}
// PP-56: DEL·BTM in due passi da una riga che non e' l'ultima.
void deleteBottom() {
    pplot::State s;
    for (int k = 0; k < 4; ++k) pplot::addPoint(s, k, k, 0);
    int row = 1;
    CHECK(!pplot::deleteBottom(s, row) && row == 3 && s.points.size() == 4);
    CHECK(pplot::deleteBottom(s, row) && row == 2 && s.points.size() == 3);
    CHECK(pplot::deleteBottom(s, row) && row == 1 && s.points.size() == 2);
    pplot::deleteAll(s);
    CHECK(s.points.empty() && !pplot::deleteBottom(s, row));
}
// PP-65, Q15: RECALL di una lista nella colonna X o Y.
void recallColumn() {
    pplot::State s;
    for (int k = 0; k < 3; ++k) pplot::addPoint(s, k, 10 + k, 0);
    pplot::recallColumn(s, 0, {7, 8, 9, 6, 5}, 0);           // piu' lunga: righe nuove con Y = 0
    CHECK(s.points.size() == 5 && s.points[0].x == 7 && s.points[0].y == 10 && s.points[4].x == 5 && s.points[4].y == 0);
    CHECK(s.points[4].color == s.set.plotColor);
    pplot::recallColumn(s, 1, {1, 2}, 0);                    // piu' corta: righe tolte
    CHECK(s.points.size() == 2 && s.points[1].x == 8 && s.points[1].y == 2);
    pplot::State b;
    b.kind = pplot::Kind::Book;
    CHECK_THROWS(pplot::recallColumn(b, 0, {1, 2, 3}, 2));   // oltre i fotogrammi
    CHECK_THROWS(pplot::recallColumn(s, 0, {NAN}, 0));
}
// PP-69, PP-70, PP-71, X10, Q17: finestre del lato destro (riferimento Python).
void axtransWind() {
    for (const RefAx& r : kRefAxes) {
        pplot::State s = withPoints(r.x, r.y, r.n);
        s.ax.plane = static_cast<pplot::Plane>(r.plane);
        s.set.axtransManual = r.manual;
        s.tStart = r.start; s.tStep = r.step;
        ViewWindow left;
        left.xmin = r.left[0]; left.xmax = r.left[1]; left.xscl = r.left[2]; left.ymin = r.left[3]; left.ymax = r.left[4]; left.yscl = r.left[5];
        const pplot::RightWindow w = pplot::rightWindow(s, left);
        const double got[6] = {w.tmin, w.tmax, w.tscl, w.vmin, w.vmax, w.vscl};
        for (int i = 0; i < 6; ++i)
            ::testutil::report(near(got[i], r.w[i], 1e-12), "finestra destra", __FILE__, __LINE__, std::string(r.name) + " " + std::to_string(i));
    }
    // Manual con la V-WIN del lato destro cambiata a mano.
    pplot::State s;
    pplot::addPoint(s, 1, 1, 0);
    s.set.axtransManual = true;
    s.ax.rightSet = true; s.ax.right.ymin = -2; s.ax.right.ymax = 8; s.ax.right.yscl = 2;
    const pplot::RightWindow w = pplot::rightWindow(s, ViewWindow{});
    CHECK(w.vmin == -2 && w.vmax == 8 && w.vscl == 2);
}
void axtransPoints() {
    const double x[] = {4.7, 3.3}, y[] = {-1.4, 0.6};
    pplot::State s = withPoints(x, y, 2);
    double t, v;
    pplot::rightPoint(s, 1, t, v);
    CHECK(t == 1 && v == 0.6);
    s.ax.plane = pplot::Plane::TX;
    pplot::rightPoint(s, 1, t, v);
    CHECK(t == 1 && v == 3.3);
}
// PP-70: l'asse T segue sempre i punti, anche con Manual.
void axtransTWindow() {
    const double x[] = {0, 1, 2}, y[] = {5, 6, 7};
    pplot::State s = withPoints(x, y, 3);
    s.tStart = 10; s.tStep = 5;
    s.set.axtransManual = true; s.ax.rightSet = true; s.ax.right.ymin = 0; s.ax.right.ymax = 1;
    const pplot::RightWindow w = pplot::rightWindow(s, ViewWindow{});
    CHECK(near(w.tmin, 9, 1e-12) && near(w.tmax, 21, 1e-12));
    pplot::State empty;
    const pplot::RightWindow e = pplot::rightWindow(empty, ViewWindow{});
    CHECK(e.tmin < 0 && e.tmax > 1);
}
// PP-72: Grid Off, Label On, Axes On o Scale.
void axtransSettings() {
    CHECK(pplot::axtransAxes(AxesMode::Off) == AxesMode::On);
    CHECK(pplot::axtransAxes(AxesMode::On) == AxesMode::On && pplot::axtransAxes(AxesMode::Scale) == AxesMode::Scale);
}
// PP-73, X10: le tre trasformazioni del lato sinistro (riferimento Python).
void axtransTransforms() {
    for (const RefTransform& r : kRefTransforms) {
        const pplot::Transform t = pplot::leftTransform(static_cast<pplot::Layout>(r.layout), r.cutout);
        CHECK(near(t.kx, r.k[0], 1e-15) && near(t.ky, r.k[1], 1e-15) && t.ox == r.k[2] && t.oy == r.k[3]);
    }
    // Compressa: la colonna 319 dell'immagine finisce nell'ultima colonna della meta' sinistra.
    const pplot::Transform c = pplot::leftTransform(pplot::Layout::Compressed, 0);
    CHECK(static_cast<int>(c.ox + c.kx * (pplot::Columns - 1)) == pplot::LeftColumns - 1);
}
// PP-74: il riquadro del Cutout resta dentro l'immagine.
void cutoutClamp() {
    CHECK(pplot::clampCutout(-5) == 0 && pplot::clampCutout(1000) == pplot::CutoutMax && pplot::clampCutout(40) == 40);
    CHECK(pplot::CutoutMax + pplot::LeftColumns == pplot::Columns);
}
// PP-93, X4: passi del 5 % tra 0 e 100.
void fadeClamp() {
    CHECK(pplot::fadeStep(0, -1) == 0 && pplot::fadeStep(0, 1) == 5 && pplot::fadeStep(100, 1) == 100 && pplot::fadeStep(23, 1) == 25);
    CHECK(pplot::fadeStep(20, -1) == 15);
}
// PP-94: 0 % com'e', 100 % bianco, come lo sfondo di Graph.
void fadePixel() {
    const std::uint16_t c = 0x1234;
    CHECK(pplot::fadePixel(c, 0) == c && pplot::fadePixel(c, 100) == 0xFFFF);
    const std::uint16_t half = pplot::fadePixel(0x0000, 50);
    CHECK(half != 0 && half != 0xFFFF);
}
// PP-105: impostazioni comuni dal file entrando, verso il file salvando.
void sharedSettings() {
    pplot::State s;
    s.set.grid = GridMode::Line; s.set.axes = AxesMode::Scale; s.set.label = true; s.set.sketchLine = LineStyle::Thick;
    s.view.xmin = -1; s.view.xmax = 31;
    GraphSettings g;
    ViewWindow view;
    pplot::applyShared(s, g, view);
    CHECK(g.grid == GridMode::Line && g.axes == AxesMode::Scale && g.label && g.sketchLine == LineStyle::Thick && view == s.view);
    g.grid = GridMode::Off; view.ymax = 9;
    pplot::captureShared(s, g, view);
    CHECK(s.set.grid == GridMode::Off && s.view.ymax == 9);
    // Graph Func, Coord e gli altri non sono nel file (PP-106)
    g.graphFunc = false; g.coord = false;
    pplot::State t;
    pplot::captureShared(t, g, view);
    pplot::applyShared(t, g, view);
    CHECK(!g.graphFunc && !g.coord);
}
pplot::State fullState() {
    pplot::State s;
    s.path = "PICOCALC/PICT/FONTANA.pcpict";
    s.kind = pplot::Kind::Book;
    s.imageCrc = 0xDEADBEEF;
    for (int k = 0; k < 5; ++k) pplot::addPoint(s, 0.5 * k, -1.25 * k, 30);
    pplot::recolorOne(s, 3, 1);
    s.tStart = -2; s.tStep = 0.25; s.fade = 35;
    s.set.axtransManual = true; s.set.plotColor = 5; s.set.plotType = pplot::Shape::Filled; s.set.sketchColor = 2;
    s.set.sketchLine = LineStyle::Dot; s.set.grid = GridMode::On; s.set.axes = AxesMode::Scale; s.set.label = true;
    s.view.xmin = -3; s.view.xmax = 7; s.view.yscl = 0.5;
    std::vector<double> xs, ys;
    pplot::regressionData(s, false, xs, ys);
    s.regXY = pplot::Drawn::of(stats::fit(stats::Reg::Quad, xs, ys));
    pplot::regressionData(s, true, xs, ys);
    s.regT = pplot::Drawn::of(stats::fit(stats::Reg::LinearAx, xs, ys));
    s.ax.plane = pplot::Plane::TX; s.ax.layout = pplot::Layout::Cutout; s.ax.cutout = 48; s.ax.rightSet = true;
    s.ax.right.ymin = -4; s.ax.right.ymax = 4; s.ax.right.yscl = 1;
    s.frame = 4; s.visited = pplot::VisitedAxtrans | pplot::VisitedList; s.modified = true; s.everOpened = true;
    return s;
}
// PP-111: sezione 0x0111 v2.
void sectionV2() {
    const pplot::State s = fullState();
    std::vector<std::uint8_t> b;
    pplot::encode(s, b);
    CHECK(b[0] == 2);
    pplot::State back;
    CHECK(pplot::decode(back, b.data(), b.size()) && back == s);
    pplot::State empty;
    b.clear();
    pplot::encode(empty, b);
    CHECK(pplot::decode(back, b.data(), b.size()) && back == empty);
    // ogni troncamento e ogni versione sconosciuta si rifiuta senza toccare lo stato
    b.clear();
    pplot::encode(s, b);
    pplot::State keep = fullState();
    for (std::size_t n = 0; n < b.size(); ++n) CHECK(!pplot::decode(keep, b.data(), n));
    CHECK(keep == s);
    std::vector<std::uint8_t> bad = b;
    bad[0] = 3;
    CHECK(!pplot::decode(keep, bad.data(), bad.size()));
    bad = b;
    bad.push_back(0);
    CHECK(!pplot::decode(keep, bad.data(), bad.size()));
}
// PP-111: sezione 0x0111 v1 della v1.17.0 (sfondo per nome, finestra, regressione 0..8, nome del file).
std::vector<std::uint8_t> v1Body(const std::string& bg, int reg, bool withFile) {
    std::vector<std::uint8_t> o;
    auto u8 = [&](unsigned v) { o.push_back(static_cast<std::uint8_t>(v)); };
    auto u16 = [&](unsigned v) { u8(v & 0xFF); u8(v >> 8); };
    auto f64 = [&](double d) { std::uint64_t q; std::memcpy(&q, &d, 8); for (int i = 0; i < 8; ++i) u8(static_cast<unsigned>((q >> (8 * i)) & 0xFF)); };
    auto str = [&](const std::string& t) { u16(static_cast<unsigned>(t.size())); for (char c : t) u8(static_cast<unsigned char>(c)); };
    u8(1);
    str(bg);
    f64(0); f64(10); f64(-2); f64(8);
    u8(static_cast<unsigned>(reg + 1));
    u16(3);
    f64(1); f64(3); f64(2); f64(5); f64(3); f64(7);
    if (withFile) str("MELA.pcplot");
    return o;
}
void sectionV1() {
    const auto b = v1Body("PICT01.pcpict", 0, true);
    pplot::State s;
    CHECK(pplot::decode(s, b.data(), b.size()));
    CHECK(s.path == "PICOCALC/PICT/PICT01.pcpict" && s.kind == pplot::Kind::Picture && s.everOpened);
    CHECK(s.points.size() == 3 && s.points[2].x == 3 && s.points[2].y == 7);
    CHECK(s.view.xmin == 0 && s.view.xmax == 10 && s.view.ymin == -2 && s.view.ymax == 8 && s.view.xscl == 1);
    CHECK(s.regXY.type == 0 && near(s.regXY.coef[0], 2, 1e-12) && near(s.regXY.coef[1], 1, 1e-12));
    // riscritta come v2 e riletta
    std::vector<std::uint8_t> v2;
    pplot::encode(s, v2);
    pplot::State t;
    CHECK(pplot::decode(t, v2.data(), v2.size()) && t == s);
    // sfondo vuoto: nessuna immagine, la lista dei file al prossimo ingresso
    const auto none = v1Body("", -1, true);
    CHECK(pplot::decode(t, none.data(), none.size()) && t.path.empty() && t.kind == pplot::Kind::None && !t.everOpened);
}
// PP-08, PP-11, PP-95: compagno .pcplot v2 con tutto (anche Fade e regressioni).
void fileRoundTrip() {
    const pplot::State s = fullState();
    const auto f = pplot::encodeFile(s);
    pplot::State back;
    back.path = s.path;
    CHECK(pplot::decodeFile(f.data(), f.size(), 2, back));
    CHECK(back.points == s.points && back.set == s.set && back.view == s.view && back.fade == 35 && back.regXY == s.regXY &&
          back.regT == s.regT && back.ax == s.ax && back.tStart == -2 && back.tStep == 0.25 && back.imageCrc == s.imageCrc);
    CHECK(back.path == s.path && back.kind == pplot::Kind::Book && !back.modified && back.everOpened);
    for (std::size_t n = 0; n < f.size(); ++n) { pplot::State t; CHECK(!pplot::decodeFile(f.data(), n, 2, t)); }
    CHECK(pplot::companionPath("PICOCALC/PICT/FONTANA.pcpict") == "PICOCALC/PICT/FONTANA.pcplot");
    CHECK(pplot::companionPath("PICOCALC/PICT/GIRO.pcbook") == "PICOCALC/PICT/GIRO.pcplot");
    CHECK(pplot::companionPath("PICOCALC/PICT.D/SENZA") == "PICOCALC/PICT.D/SENZA.pcplot");
}
// E1 (fuzz_modes): un .pcplot v1 con una finestra che la V-Window rifiuta si apre con la
// V-Window iniziale e si riscrive in v2 che si rilegge uguale.
std::vector<std::uint8_t> crashModes() {
    std::ifstream f(std::string(FXAI_SOURCE_ROOT) + "/tests/fixtures/fuzz/fuzz_modes_pictplot_view_1.bin", std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
void fileV1BadWindow() {
    const auto raw = crashModes();
    CHECK(raw.size() > 1 && raw[0] % 16 == 6);
    pplot::State f;
    CHECK(pplot::decodeFile(raw.data() + 1, raw.size() - 1, 2, f));
    CHECK(f.view == ViewWindow{});
    for (std::size_t k = 0; k < f.regXY.ncoef; ++k) CHECK(std::isfinite(f.regXY.coef[k]));
    const auto b = pplot::encodeFile(f);
    pplot::State g;
    CHECK(pplot::decodeFile(b.data(), b.size(), 2, g) && g == f);
}
// PP-14, Q7: .pcplot v1 della v1.17.0.
void fileV1() {
    auto body = v1Body("PICT02.pcpict", 2, false);
    pplot::State s;
    pplot::V1File v1;
    CHECK(pplot::decodeFile(body.data(), body.size(), 1, s, &v1));
    CHECK(v1.background == "PICT02.pcpict" && s.points.size() == 3 && s.regXY.type == 2 && s.view.ymax == 8);
    body.push_back(0);
    CHECK(!pplot::decodeFile(body.data(), body.size(), 1, s, &v1));
}
// PP-34, PP-111: flipbook .pcbook v1.
void bookFormat() {
    pplot::Book b;
    b.width = pplot::Columns; b.height = pplot::Rows;
    for (std::uint16_t k = 0; k < 3; ++k) b.frames.push_back(solidImage(static_cast<std::uint16_t>(0x1000 * (k + 1))));
    const auto bytes = pplot::serializeBook(b);
    pplot::Book back;
    CHECK(pplot::parseBook(bytes.data(), bytes.size(), back).empty());
    CHECK(back.frames.size() == 3 && back.width == pplot::Columns && back.frames[2].rle == b.frames[2].rle);
    auto bad = bytes;
    bad[20] ^= 1;
    CHECK(pplot::parseBook(bad.data(), bad.size(), back).find("CRC") != std::string::npos);
    CHECK(!pplot::parseBook(bytes.data(), 10, back).empty());
    // MAKE (D8): le immagini serializzate diventano un flipbook; dimensioni diverse rifiutate.
    std::vector<std::vector<std::uint8_t>> pics;
    for (const auto& f : b.frames) pics.push_back(pict::serialize(f));
    std::vector<std::uint8_t> made;
    CHECK(pplot::makeBook(pics, made).empty() && made == bytes);
    pics.push_back(pict::serialize(solidImage(0x00F0, 100, 50)));
    CHECK(pplot::makeBook(pics, made).find("dimensione") != std::string::npos);
    std::vector<std::vector<std::uint8_t>> many(31, pict::serialize(b.frames[0]));
    CHECK(!pplot::makeBook(many, made).empty());
    CHECK(!pplot::makeBook({}, made).empty());
}
void bookFrames() {
    pplot::Book b;
    b.width = pplot::Columns; b.height = pplot::Rows;
    for (int k = 0; k < 30; ++k) b.frames.push_back(solidImage(static_cast<std::uint16_t>(k * 0x0841)));
    const auto bytes = pplot::serializeBook(b);
    pplot::Book back;
    CHECK(pplot::parseBook(bytes.data(), bytes.size(), back).empty() && back.frames.size() == pplot::MaxFrames);
}
// D-3: le immagini scritte da tools/pict_tool.py (Python) si leggono con il codice del firmware.
std::vector<std::uint8_t> readFixture(const char* name) {
    std::ifstream f(std::string(FXAI_SOURCE_ROOT) + "/tests/sim/picture_plot_v130/" + name, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
void toolFixtures() {
    for (const char* name : {"FONTANA.pcpict", "GRIGLIA.pcpict"}) {
        const auto data = readFixture(name);
        pict::Image img;
        CHECK(!data.empty() && pict::parse(data.data(), data.size(), img).empty() && img.width == pplot::Columns && img.height == pplot::Rows);
    }
    const auto book = readFixture("PALLA.pcbook");
    pplot::Book b;
    CHECK(pplot::parseBook(book.data(), book.size(), b).empty() && b.frames.size() == 8);
}
// tools/pict_tool.py video: il compagno scritto dallo strumento (tempo T in secondi) e' quello
// che il firmware scrive con FILE > SAVE per un flipbook appena aperto, byte per byte.
std::vector<std::uint8_t> readVideoFixture(const char* name) {
    std::ifstream f(std::string(FXAI_SOURCE_ROOT) + "/tests/fixtures/pictplot/" + name, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
void toolVideoCompanion() {
    const auto book = readVideoFixture("VIDEO.pcbook");
    const auto plot = readVideoFixture("VIDEO.pcplot");
    pplot::Book b;
    CHECK(!book.empty() && pplot::parseBook(book.data(), book.size(), b).empty() && b.frames.size() == 5);
    std::vector<std::uint8_t> payload;
    std::uint16_t version = 0;
    CHECK(files::decodeTypedFile(files::FileType::PicturePlot, plot, payload, &version) == files::Status::Ok && version == 2);
    pplot::State t;
    CHECK(pplot::decodeFile(payload.data(), payload.size(), version, t));
    CHECK(t.kind == pplot::Kind::Book && t.imageCrc == storage::crc32(book.data(), book.size()));
    CHECK(t.tStart == 0 && t.tStep == 0.1 && t.points.empty() && t.fade == 0 && t.view == ViewWindow{});
    CHECK(t.set == pplot::Settings{} && t.ax == pplot::Axtrans{} && !t.regXY.present() && !t.regT.present());
    CHECK(near(pplot::timeAt(t, 4), 0.4, 1e-12));
    pplot::State s;
    s.kind = pplot::Kind::Book;
    s.imageCrc = t.imageCrc;
    s.tStep = 0.1;
    CHECK(files::encodeTypedFile(files::FileType::PicturePlot, pplot::encodeFile(s)) == plot);
}
} // namespace

int main() {
    timeValues(); timeSetting(); timeLimits(); jumpZones(); pixelToPlane();
    regressionReference(); regressionErrors(); regressionFollows(); regressionTime();
    plotLimit(); plotTypes(); undoRedo(); pointsOutside(); frameOfPlot(); playSchedule(); movePlot();
    recolorAll(); recolorOne(); editCoordinate(); deleteBottom(); recallColumn();
    axtransWind(); axtransPoints(); axtransTWindow(); axtransSettings(); axtransTransforms(); cutoutClamp();
    fadeClamp(); fadePixel(); sharedSettings();
    sectionV2(); sectionV1(); fileRoundTrip(); fileV1(); fileV1BadWindow(); bookFormat(); bookFrames(); toolFixtures(); toolVideoCompanion();
    return testutil::finish("picture_plot_test");
}
