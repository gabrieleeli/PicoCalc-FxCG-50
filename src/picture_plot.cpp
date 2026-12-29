// Nucleo di Picture Plot (v1.17.0 Base, v1.30.0 parita' del capitolo 15): punti,
// tempo T, salti, AXTRANS, Fade, PLAY. I formati sono in picture_plot_file.cpp.
#include "picture_plot.hpp"
#include "expression.hpp"
#include "graphics_engine.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace fx::pplot {
stats::Fit Drawn::fit() const {
    stats::Fit f;
    f.type = static_cast<stats::Reg>(type < 0 ? 0 : type);
    f.coef = coef;
    f.ncoef = ncoef;
    return f;
}
Drawn Drawn::of(const stats::Fit& f) {
    Drawn d;
    d.type = static_cast<int>(f.type);
    d.coef = f.coef;
    d.ncoef = static_cast<std::uint8_t>(f.ncoef);
    return d;
}

void reset(State& s) { s = State{}; }

// ---------------------------------------------------------------- punti
std::size_t plotLimit(const State& s, std::size_t frames) noexcept {
    return s.kind == Kind::Book ? std::min(frames, MaxFrames) : MaxPoints;
}
std::size_t addPoint(State& s, double x, double y, std::size_t frames) {
    if (s.points.size() >= plotLimit(s, frames)) throw MathError("Too many plots: punti oltre il limite (999, o uno per fotogramma)");
    if (!std::isfinite(x) || !std::isfinite(y)) throw MathError("Math ERROR: coordinate non finite");
    s.points.push_back(Point{x, y, s.set.plotColor});
    pointsChanged(s);
    return s.points.size() - 1;
}
bool undo(State& s, UndoBuffer& u, std::size_t frames) {
    if (u.has) {
        if (s.points.size() >= plotLimit(s, frames)) return false;
        s.points.push_back(u.p);
        u.has = false;
    } else {
        if (s.points.empty()) return false;
        u.p = s.points.back();
        u.has = true;
        s.points.pop_back();
    }
    pointsChanged(s);
    return true;
}
void movePoint(State& s, std::size_t k, double x, double y) {
    if (k >= s.points.size()) return;
    if (!std::isfinite(x) || !std::isfinite(y)) throw MathError("Math ERROR: coordinate non finite");
    s.points[k].x = x;
    s.points[k].y = y;
    pointsChanged(s);
}
void setCoordinate(State& s, std::size_t k, int col, double v) {
    if (k >= s.points.size()) return;
    if (!std::isfinite(v) || std::abs(v) >= 1e100) throw MathError("Math ERROR: valore fuori dall'intervallo");
    (col == 0 ? s.points[k].x : s.points[k].y) = v;
    pointsChanged(s);
}
bool deleteBottom(State& s, int& row) {
    if (s.points.empty()) return false;
    const int last = static_cast<int>(s.points.size()) - 1;
    if (row != last) { row = last; return false; }
    s.points.pop_back();
    row = std::max(0, last - 1);
    pointsChanged(s);
    return true;
}
void deleteAll(State& s) {
    if (s.points.empty()) return;
    s.points.clear();
    pointsChanged(s);
}
void recolorAll(State& s, std::uint8_t color) {
    if (color >= GraphColorCount) return;
    s.set.plotColor = color;
    for (Point& p : s.points) p.color = color;
    s.modified = true;
}
void recolorOne(State& s, std::size_t k, std::uint8_t color) {
    if (k >= s.points.size() || color >= GraphColorCount) return;
    s.points[k].color = color;
    s.modified = true;
}
std::vector<double> column(const State& s, int col) {
    std::vector<double> v;
    v.reserve(s.points.size());
    for (const Point& p : s.points) v.push_back(col == 0 ? p.x : p.y);
    return v;
}
void recallColumn(State& s, int col, const std::vector<double>& values, std::size_t frames) {
    if (values.size() > plotLimit(s, frames)) throw MathError("Too many plots: la lista ha piu' elementi dei punti ammessi");
    for (double v : values) if (!std::isfinite(v) || std::abs(v) >= 1e100) throw MathError("Math ERROR: valore fuori dall'intervallo");
    s.points.resize(values.size(), Point{0, 0, s.set.plotColor});
    for (std::size_t k = 0; k < values.size(); ++k) (col == 0 ? s.points[k].x : s.points[k].y) = values[k];
    pointsChanged(s);
}
std::uint16_t frameForNext(const State& s, std::size_t frames) noexcept {
    if (s.kind != Kind::Book || frames == 0) return 0;
    return static_cast<std::uint16_t>(std::min(s.points.size(), frames - 1));
}
std::uint16_t frameForShown(const State& s, std::size_t frames) noexcept {
    if (s.kind != Kind::Book || frames == 0 || s.points.empty()) return 0;
    return static_cast<std::uint16_t>(std::min(s.points.size() - 1, frames - 1));
}
void pointsChanged(State& s) {
    s.regXY = Drawn{};
    s.regT = Drawn{};
    s.modified = true;
}

// ---------------------------------------------------------------- tempo
std::string validateTime(double start, double step) {
    if (!std::isfinite(start) || !(start > -TimeLimit && start < TimeLimit)) return "Out of Domain: -1E+10 < Start < 1E+10";
    if (!std::isfinite(step) || !(step > 0 && step < TimeLimit)) return "Out of Domain: 0 < Step < 1E+10";
    return {};
}
double timeAt(const State& s, std::size_t k) noexcept { return s.tStart + static_cast<double>(k) * s.tStep; }

// ---------------------------------------------------------------- schermo
void toPlane(const ViewWindow& v, double px, double py, double& x, double& y) noexcept {
    x = v.xmin + px * viewXdot(v);
    y = v.ymax - py * viewYdot(v);
}
void toScreen(const ViewWindow& v, double x, double y, double& px, double& py) noexcept {
    px = (x - v.xmin) / viewXdot(v);
    py = (v.ymax - y) / viewYdot(v);
}
bool jumpZone(int digit, int& px, int& py) noexcept {
    if (digit < 1 || digit > 9) return false;
    const int col = (digit - 1) % 3, rowTop = 2 - (digit - 1) / 3;
    px = (2 * col + 1) * Columns / 6;
    py = (2 * rowTop + 1) * Rows / 6;
    return true;
}

// ---------------------------------------------------------------- AXTRANS
int clampCutout(int c) noexcept { return std::clamp(c, 0, CutoutMax); }
Transform leftTransform(Layout layout, int cutout) noexcept {
    const double k = static_cast<double>(LeftColumns) / Columns;
    switch (layout) {
    case Layout::Cutout: return Transform{1, 1, -static_cast<double>(clampCutout(cutout)), 0};
    case Layout::Proportional: return Transform{k, k, 0, std::floor((Rows - Rows * k) / 2)};
    case Layout::Compressed: break;
    }
    return Transform{k, 1, 0, 0};
}
double niceScale(double span) noexcept {
    if (!(span > 0) || !std::isfinite(span)) return 1;
    const double raw = span / 8;
    const double e = std::pow(10.0, std::floor(std::log10(raw)));
    const double m = raw / e;
    return (m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10) * e;
}
void rightPoint(const State& s, std::size_t k, double& t, double& v) noexcept {
    t = timeAt(s, k);
    v = k < s.points.size() ? (s.ax.plane == Plane::TY ? s.points[k].y : s.points[k].x) : 0;
}
namespace {
void range(double lo, double hi, double& a, double& b) {
    if (!(hi > lo)) { a = lo - 1; b = hi + 1; return; }
    const double m = (hi - lo) * 0.1;
    a = lo - m; b = hi + m;
}
} // namespace
RightWindow rightWindow(const State& s, const ViewWindow& left) {
    RightWindow w;
    double tlo = 0, thi = 0, vlo = 0, vhi = 0;
    for (std::size_t k = 0; k < s.points.size(); ++k) {
        double t, v;
        rightPoint(s, k, t, v);
        if (k == 0) { tlo = thi = t; vlo = vhi = v; }
        tlo = std::min(tlo, t); thi = std::max(thi, t); vlo = std::min(vlo, v); vhi = std::max(vhi, v);
    }
    if (s.points.empty()) { tlo = 0; thi = 1; }
    range(tlo, thi, w.tmin, w.tmax);
    w.tscl = niceScale(w.tmax - w.tmin);
    if (!s.set.axtransManual) {
        const bool ty = s.ax.plane == Plane::TY;
        w.vmin = ty ? left.ymin : left.xmin;
        w.vmax = ty ? left.ymax : left.xmax;
        w.vscl = ty ? left.yscl : left.xscl;
    } else if (s.ax.rightSet) {
        w.vmin = s.ax.right.ymin; w.vmax = s.ax.right.ymax; w.vscl = s.ax.right.yscl;
    } else {
        if (s.points.empty()) { vlo = 0; vhi = 1; }
        range(vlo, vhi, w.vmin, w.vmax);
        w.vscl = niceScale(w.vmax - w.vmin);
    }
    return w;
}

AxesMode axtransAxes(AxesMode a) noexcept { return a == AxesMode::Off ? AxesMode::On : a; }
void applyShared(const State& s, GraphSettings& g, ViewWindow& view) {
    g.sketchLine = s.set.sketchLine;
    g.grid = s.set.grid;
    g.axes = s.set.axes;
    g.label = s.set.label;
    view = s.view;
}
void captureShared(State& s, const GraphSettings& g, const ViewWindow& view) {
    s.set.sketchLine = g.sketchLine;
    s.set.grid = g.grid;
    s.set.axes = g.axes;
    s.set.label = g.label;
    s.view = view;
}

// ---------------------------------------------------------------- Fade, PLAY
int fadeStep(int fade, int direction) noexcept {
    const int f = std::clamp(fade + (direction < 0 ? -5 : 5), 0, 100);
    return f - f % 5;
}
std::uint16_t fadePixel(std::uint16_t c, int fade) noexcept {
    if (fade <= 0) return c;
    return gfx::Canvas::blend(0xFFFF, c, static_cast<std::uint8_t>(std::min(fade, 100) * 255 / 100));
}
std::size_t playLength(std::size_t frames) noexcept { return frames * PlayLoops; }
std::size_t playFrame(std::size_t step, std::size_t frames) noexcept { return frames ? step % frames : 0; }

// ---------------------------------------------------------------- regressioni
void regressionData(const State& s, bool right, std::vector<double>& xs, std::vector<double>& ys) {
    xs.clear(); ys.clear();
    for (std::size_t k = 0; k < s.points.size(); ++k) {
        if (right) { double t, v; rightPoint(s, k, t, v); xs.push_back(t); ys.push_back(v); }
        else { xs.push_back(s.points[k].x); ys.push_back(s.points[k].y); }
    }
}
} // namespace fx::pplot
