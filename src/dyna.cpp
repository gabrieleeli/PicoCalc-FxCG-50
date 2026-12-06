// Nucleo di Dyna Graph (v1.26.0): vedi dyna.hpp e docs/reports/ANALISI_FONTI_v1.26.0.md.
#include "dyna.hpp"
#include "expression.hpp"
#include "limits.hpp"
#include "mode_codec.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace fx::dyna {
namespace {
// Testi lineari dei tipi BUILT-IN (gli stessi di TOOL › BUILT-IN di Graph, 5-38).
constexpr const char* kBuiltinText[BuiltinCount] = {"Ax+B", "A(x-B)^(2)+C", "Ax^(2)+Bx+C", "Ax^(3)+Bx^(2)+Cx+D",
                                                     "A sin(Bx+C)", "A cos(Bx+C)", "A tan(Bx+C)"};
constexpr const char* kBuiltinLabel[BuiltinCount] = {"Y=Ax+B", "Y=A(x-B)\xC2\xB2+C", "Y=Ax\xC2\xB2+Bx+C", "Y=Ax\xC2\xB3+Bx\xC2\xB2+Cx+D",
                                                      "Y=Asin(Bx+C)", "Y=Acos(Bx+C)", "Y=Atan(Bx+C)"};
constexpr std::uint32_t kAllLines = (1u << Lines) - 1u;
// Marca dei .pcdyna v2: il quarto byte di un v1 (lunghezza u32 della sezione) e' sempre 0.
constexpr std::uint8_t kFileMark[4] = {0x02, 0x00, 0xFF, 0xFF};

bool letter(char c) noexcept { return c >= 'A' && c <= 'Z'; }
bool finite3(double a, double b, double c) noexcept { return std::isfinite(a) && std::isfinite(b) && std::isfinite(c); }
bool validView(const ViewWindow& v) noexcept {
    for (double d : {v.xmin, v.xmax, v.xscl, v.ymin, v.ymax, v.yscl, v.tmin, v.tmax, v.tstep})
        if (!std::isfinite(d)) return false;
    return validateView(v).empty();
}
void writeView(codec::Writer& w, const ViewWindow& v) {
    for (double d : {v.xmin, v.xmax, v.xscl, v.ymin, v.ymax, v.yscl, v.tmin, v.tmax, v.tstep}) w.f64(d);
}
ViewWindow readView(codec::Reader& r) {
    ViewWindow v;
    for (double* d : {&v.xmin, &v.xmax, &v.xscl, &v.ymin, &v.ymax, &v.yscl, &v.tmin, &v.tmax, &v.tstep}) *d = r.f64();
    return v;
}
void writeMemory(codec::Writer& w, const Memory& m) {
    w.u8(static_cast<std::uint8_t>(m.line));
    w.u8(static_cast<std::uint8_t>(m.type));
    w.str(m.expr.substr(0, MaxText));
    w.str(m.expr2.substr(0, MaxText));
    w.u8(m.color);
    w.u8(static_cast<std::uint8_t>(m.style));
    w.u8(static_cast<std::uint8_t>(m.variable));
    const std::size_t n = std::min<std::size_t>(m.coefficients.size(), 26);
    w.u8(static_cast<std::uint8_t>(n));
    for (std::size_t i = 0; i < n; ++i) { w.u8(static_cast<std::uint8_t>(m.coefficients[i].name)); w.f64(m.coefficients[i].value); }
    w.f64(m.start); w.f64(m.end); w.f64(m.pitch);
    w.u8(static_cast<std::uint8_t>(m.speed));
    w.u8(m.stop ? 1 : 0);
    w.u8(m.locus ? 1 : 0);
    w.u8(static_cast<std::uint8_t>(m.drawSpeed));
    writeView(w, m.view);
}
bool readMemory(codec::Reader& r, Memory& out) {
    Memory m;
    m.line = r.u8();
    const std::uint8_t type = r.u8();
    m.expr = r.str(MaxText);
    m.expr2 = r.str(MaxText);
    m.color = r.u8();
    const std::uint8_t style = r.u8();
    m.variable = static_cast<char>(r.u8());
    const std::uint8_t n = r.u8();
    if (!r.ok || n > 26 || type >= GraphTypeCount || style >= LineStyleCount) return false;
    for (std::uint8_t i = 0; i < n; ++i) {
        Coefficient c;
        c.name = static_cast<char>(r.u8());
        c.value = r.f64();
        m.coefficients.push_back(c);
    }
    m.start = r.f64(); m.end = r.f64(); m.pitch = r.f64();
    const std::uint8_t speed = r.u8(), stop = r.u8(), locus = r.u8(), drawSpeed = r.u8();
    m.view = readView(r);
    if (!r.ok || speed >= SpeedCount || stop > 1 || locus > 1 || drawSpeed > 1) return false;
    m.type = static_cast<GraphType>(type);
    m.style = static_cast<LineStyle>(style);
    m.speed = static_cast<Speed>(speed);
    m.stop = stop == 1; m.locus = locus == 1;
    m.drawSpeed = static_cast<DrawSpeed>(drawSpeed);
    if (!validate(m).empty()) return false;
    out = std::move(m);
    return true;
}
// Lettere A-Z dei nomi di variabile di un testo (per la chiave delle condizioni).
std::uint64_t mix(std::uint64_t h, const void* data, std::size_t n) noexcept {
    const auto* p = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}
std::uint64_t mixD(std::uint64_t h, double d) noexcept { return mix(h, &d, sizeof d); }
} // namespace

std::uint32_t frameDelayMs(Speed s) noexcept {
    switch (s) {
    case Speed::Slow: return 600;
    case Speed::Fast: return 150;
    case Speed::StopGo: return 0;
    case Speed::Normal: break;
    }
    return 300;
}
const char* speedName(Speed s) noexcept {
    switch (s) {
    case Speed::Slow: return "Slow";
    case Speed::Fast: return "Fast";
    case Speed::StopGo: return "Stop&Go";
    case Speed::Normal: break;
    }
    return "Normal";
}
const char* builtinText(int i) noexcept { return i >= 0 && i < BuiltinCount ? kBuiltinText[i] : ""; }
const char* builtinLabel(int i) noexcept { return i >= 0 && i < BuiltinCount ? kBuiltinLabel[i] : ""; }

// ---------------------------------------------------------------- stato e sezione
void reset(State& s) { s = State{}; }

void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(2);
    w.u8(static_cast<std::uint8_t>(s.variable));
    w.u8(s.loop ? 0 : 1);
    w.u8(static_cast<std::uint8_t>(s.speed));
    w.u8(s.locus ? 1 : 0);
    w.u8(static_cast<std::uint8_t>(s.drawSpeed));
    w.u32(s.select & kAllLines);
    w.u8(s.line);
    w.str(s.legacy.substr(0, MaxText));
    w.u8(s.memoryUsed ? 1 : 0);
    if (s.memoryUsed) writeMemory(w, s.memory);
}
bool decode(State& s, std::uint16_t version, const std::uint8_t* data, std::size_t size) {
    if (version > SectionVersion) return false;
    return decode(s, data, size);
}
bool decode(State& s, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    const std::uint8_t format = r.u8();
    State t;
    if (format == 1) {
        // v1.17.0: testo, lettera, ciclo, velocita' (0..2). La funzione diventa `legacy`.
        t.legacy = r.str(MaxText);
        t.variable = static_cast<char>(r.u8());
        const std::uint8_t loop = r.u8(), speed = r.u8();
        if (!r.end() || loop > 1 || speed > 2 || !letter(t.variable) || t.legacy.empty()) return false;
        t.loop = loop == 1;
        t.speed = static_cast<Speed>(speed);
        s = std::move(t);
        return true;
    }
    if (format != 2) return false;
    t.variable = static_cast<char>(r.u8());
    const std::uint8_t stop = r.u8(), speed = r.u8(), locus = r.u8(), drawSpeed = r.u8();
    t.select = r.u32();
    t.line = r.u8();
    t.legacy = r.str(MaxText);
    const std::uint8_t used = r.u8();
    if (!r.ok || !letter(t.variable) || stop > 1 || speed >= SpeedCount || locus > 1 || drawSpeed > 1 || (t.select & ~kAllLines) ||
        t.line >= Lines || used > 1)
        return false;
    t.loop = stop == 0;
    t.speed = static_cast<Speed>(speed);
    t.locus = locus == 1;
    t.drawSpeed = static_cast<DrawSpeed>(drawSpeed);
    t.memoryUsed = used == 1;
    if (t.memoryUsed && !readMemory(r, t.memory)) return false;
    if (!r.end()) return false;
    s = std::move(t);
    return true;
}

// ---------------------------------------------------------------- lista
bool selected(const State& s, int line) noexcept { return line >= 0 && line < Lines && (s.select >> line) & 1u; }
void setSelected(State& s, int line, bool on) noexcept {
    if (line < 0 || line >= Lines) return;
    if (on) s.select |= 1u << line;
    else s.select &= ~(1u << line);
}
std::string coefficientsOf(const GraphFunction& f) {
    const char* var = graphVariable(f.type);
    std::string letters;
    for (const std::string* text : {&f.expr, &f.expr2}) {
        if (text->empty() || (text == &f.expr2 && f.type != GraphType::Param)) continue;
        const graph::FunctionText ft = graph::splitFunctionText(*text);
        const ast::NodePtr body = parseExpression(ft.body);
        letters += graph::GraphEngine::coefficients(*body, var);
    }
    std::string out;
    for (char c : letters) {
        const char u = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (letter(u) && out.find(u) == std::string::npos) out.push_back(u);
    }
    std::sort(out.begin(), out.end());
    return out;
}
int check(const State& s, const std::array<GraphFunction, MaxGraphFunctions>& functions) {
    int line = -1, count = 0;
    for (int i = 0; i < Lines; ++i)
        if (selected(s, i) && !functions[static_cast<std::size_t>(i)].empty()) { ++count; if (line < 0) line = i; }
    if (count == 0) throw MathError("No item is selected");
    if (count > 1) throw MathError("Too Many Functions");
    const GraphFunction& f = functions[static_cast<std::size_t>(line)];
    if (!drawable(f.type)) throw MathError("Invalid graph type");
    if (!f.defined()) throw MathError("No item is selected");
    const std::string c = coefficientsOf(f);
    if (c.empty() || c.find(s.variable) == std::string::npos) throw MathError("No Variable");
    return line;
}
bool adoptLegacy(State& s, std::array<GraphFunction, MaxGraphFunctions>& functions) {
    if (s.legacy.empty()) return false;
    int target = Lines - 1;
    for (int i = 0; i < Lines; ++i) if (functions[static_cast<std::size_t>(i)].empty()) { target = i; break; }
    GraphFunction f = emptyGraphFunction(static_cast<std::size_t>(target));
    f.expr = s.legacy;
    f.type = GraphType::Y;
    functions[static_cast<std::size_t>(target)] = std::move(f);
    s.select = 1u << target;
    s.line = static_cast<std::uint8_t>(target);
    s.legacy.clear();
    return true;
}

// ---------------------------------------------------------------- intervallo e ordine
std::vector<double> frameValues(double start, double end, double pitch) {
    if (!finite3(start, end, pitch) || pitch == 0 || (end - start) / pitch < 0)
        throw MathError("Argument ERROR: Start, End e Pitch non validi");
    const double count = std::floor((end - start) / pitch + 1e-9) + 1;
    if (!(count <= static_cast<double>(MaxFrames))) throw MathError("Range ERROR: oltre 100 grafici (Pitch troppo piccolo)");
    std::vector<double> v;
    v.reserve(static_cast<std::size_t>(count));
    for (int k = 0; k < static_cast<int>(count); ++k) v.push_back(start + k * pitch);
    return v;
}
bool Sequence::advance() noexcept {
    if (finished()) return false;
    if (n_ > 1) {
        if (dir_ > 0 && cur_ + 1 >= n_) dir_ = -1;
        else if (dir_ < 0 && cur_ == 0) dir_ = 1;
        cur_ = dir_ > 0 ? cur_ + 1 : cur_ - 1;
    }
    ++draws_;
    return true;
}
void Sequence::next() noexcept { if (cur_ + 1 < n_) { ++cur_; dir_ = 1; } }
void Sequence::previous() noexcept { if (cur_ > 0) { --cur_; dir_ = -1; } }

// ---------------------------------------------------------------- fotogrammi
graph::Plot framePlot(const graph::GraphEngine& engine, const GraphFunction& f, char variable, double value) {
    const graph::FunctionText ft = graph::splitFunctionText(f.expr);
    graph::Plot p = engine.makePlot(ft.body, f.type, f.color, f.style);
    if (f.type == GraphType::Param) p.body2 = parseExpression(graph::splitFunctionText(f.expr2).body);
    p.function = -1;
    p.bindName[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(variable)));
    p.bindName[1] = 0;
    p.bindValue = value;
    return p;
}
namespace {
// Y=Draw Speed High (5-44): la Y= come curva (x, f(x)) con x da Xmin a Xmax a passi di 2·Xdot.
graph::Viewport highViewport(const graph::Viewport& vp) {
    ViewWindow v = vp.view();
    v.tmin = v.xmin; v.tmax = v.xmax; v.tstep = 2 * vp.xdot();
    return graph::Viewport(v, vp.left(), vp.top(), vp.columns(), vp.rows());
}
graph::Plot highPlot(graph::Plot p) {
    p.body2 = p.body;
    p.body = parseExpression("x");
    p.type = GraphType::Param;
    p.variable = "x";
    return p;
}
bool useHigh(const graph::Plot& p, DrawSpeed s) noexcept { return s == DrawSpeed::High && p.type == GraphType::Y; }
} // namespace
std::size_t frameSamples(const graph::Plot& plot, const graph::Viewport& vp, DrawSpeed speed) {
    if (useHigh(plot, speed)) return graph::sampleCount(highPlot(plot), highViewport(vp));
    return graph::sampleCount(plot, vp);
}
double frameParameter(const graph::Plot& plot, const graph::Viewport& vp, DrawSpeed speed, std::size_t k) {
    if (useHigh(plot, speed)) return graph::sampleParameter(highPlot(plot), highViewport(vp), k);
    return graph::sampleParameter(plot, vp, k);
}
FrameTask::FrameTask(const graph::GraphEngine& engine, graph::Plot plot, const graph::Viewport& vp, DrawSpeed speed, bool plotOnly,
                     std::size_t limit)
    : engine_(engine), high_(useHigh(plot, speed)), plot_(high_ ? highPlot(std::move(plot)) : std::move(plot)),
      vp_(high_ ? highViewport(vp) : vp), plotOnly_(plotOnly) {
    total_ = graph::sampleCount(plot_, vp_);
    curve_.limit = std::max<std::size_t>(16, std::min(limit, graph::maxCurvePoints()));
}
bool FrameTask::step(step::Budget& budget) {
    while (!finished()) {
        int evals = static_cast<int>(std::min<std::size_t>(budget.remaining(), 32));
        if (evals <= 0) return false;
        const std::size_t before = curve_.next;
        graph::sampleStep(engine_, plot_, vp_, plotOnly_, curve_, evals);
        if (!budget.consume(std::max<std::size_t>(1, curve_.next - before))) return finished();
    }
    return true;
}
void FrameTask::runAll() {
    int evals = 1 << 30;
    while (!finished()) graph::sampleStep(engine_, plot_, vp_, plotOnly_, curve_, evals);
}

// ---------------------------------------------------------------- cache e Locus
void FrameCache::prepare(std::uint64_t key, std::size_t frames) {
    if (key == key_ && frames == frames_.size()) return;
    frames_.clear(); frames_.shrink_to_fit();
    frames_.resize(frames);
    drawn_.assign(frames, false);
    key_ = key;
}
std::size_t FrameCache::limitPerFrame() const noexcept {
    const std::size_t n = std::max<std::size_t>(1, frames_.size());
    return std::max<std::size_t>(64, graph::maxTotalCurvePoints() / n);
}
void FrameCache::store(std::size_t i, graph::Curve&& curve) {
    if (i >= frames_.size()) return;
    Frame& f = frames_[i];
    f.xy = std::move(curve.xy);
    f.xy.shrink_to_fit();
    f.truncated = curve.truncated;
    f.ready = true;
}
std::size_t FrameCache::points() const noexcept {
    std::size_t n = 0;
    for (const Frame& f : frames_) n += f.xy.size() / 2;
    return n;
}
void FrameCache::markDrawn(std::size_t i) { if (i < drawn_.size()) drawn_[i] = true; }
std::vector<std::size_t> FrameCache::locus(std::size_t current) const {
    std::vector<std::size_t> out;
    for (std::size_t i = 0; i < frames_.size(); ++i)
        if (i != current && i < drawn_.size() && drawn_[i] && frames_[i].ready) out.push_back(i);
    return out;
}
std::uint64_t conditionsKey(const GraphFunction& f, char variable, const std::vector<Coefficient>& coefficients, double start,
                            double end, double pitch, const ViewWindow& view, DrawSpeed speed, bool plotOnly) {
    std::uint64_t h = 1469598103934665603ull;
    h = mix(h, f.expr.data(), f.expr.size());
    h = mix(h, "\x01", 1);
    h = mix(h, f.expr2.data(), f.expr2.size());
    const std::uint8_t small[4] = {static_cast<std::uint8_t>(f.type), static_cast<std::uint8_t>(variable), static_cast<std::uint8_t>(speed),
                                   static_cast<std::uint8_t>(plotOnly ? 1 : 0)};
    h = mix(h, small, sizeof small);
    for (const Coefficient& c : coefficients) { h = mix(h, &c.name, 1); h = mixD(h, c.value); }
    for (double d : {start, end, pitch, view.xmin, view.xmax, view.ymin, view.ymax, view.tmin, view.tmax, view.tstep}) h = mixD(h, d);
    return h == 0 ? 1 : h;
}

// ---------------------------------------------------------------- Dynamic Graph Memory
Memory capture(const State& s, int line, const GraphFunction& f, const CalculatorMemory& memory, double start, double end, double pitch,
               const ViewWindow& view) {
    Memory m;
    m.line = line;
    m.type = f.type;
    m.expr = f.expr.substr(0, MaxText);
    m.expr2 = f.type == GraphType::Param ? f.expr2.substr(0, MaxText) : std::string();
    m.color = f.color;
    m.style = f.style;
    m.variable = s.variable;
    std::string letters;
    try { letters = coefficientsOf(f); } catch (const std::exception&) {}
    for (char c : letters) m.coefficients.push_back({c, memory.recall(c)});
    m.start = start; m.end = end; m.pitch = pitch;
    m.speed = s.speed;
    m.stop = !s.loop;
    m.locus = s.locus;
    m.drawSpeed = s.drawSpeed;
    m.view = view;
    return m;
}
void apply(const Memory& m, State& s, std::array<GraphFunction, MaxGraphFunctions>& functions, CalculatorMemory& memory, double& start,
           double& end, double& pitch, ViewWindow& view) {
    GraphFunction& f = functions[static_cast<std::size_t>(m.line)];
    f.expr = m.expr;
    f.expr2 = m.type == GraphType::Param ? m.expr2 : std::string();
    f.type = m.type;
    f.color = m.color;
    f.style = m.style;
    s.select = 1u << m.line;
    s.line = static_cast<std::uint8_t>(m.line);
    s.variable = m.variable;
    for (const Coefficient& c : m.coefficients) if (c.name != m.variable) memory.store(c.name, c.value);
    start = m.start; end = m.end; pitch = m.pitch;
    s.speed = m.speed;
    s.loop = !m.stop;
    s.locus = m.locus;
    s.drawSpeed = m.drawSpeed;
    view = m.view;
}
std::string validate(const Memory& m) {
    if (m.line < 0 || m.line >= Lines) return "Argument ERROR: riga";
    if (!drawable(m.type)) return "Invalid graph type";
    if (m.expr.empty() || m.expr.size() > MaxText || m.expr2.size() > MaxText || (m.type == GraphType::Param && m.expr2.empty()))
        return "Argument ERROR: funzione";
    if (m.color >= GraphColorCount) return "Argument ERROR: colore";
    if (!letter(m.variable)) return "Argument ERROR: Dynamic Var";
    std::string seen;
    for (const Coefficient& c : m.coefficients) {
        if (!letter(c.name) || seen.find(c.name) != std::string::npos || !std::isfinite(c.value)) return "Argument ERROR: coefficienti";
        seen.push_back(c.name);
    }
    try { (void)frameValues(m.start, m.end, m.pitch); } catch (const std::exception& e) { return e.what(); }
    if (!validView(m.view)) return "Range ERROR: V-Window";
    return {};
}

// ---------------------------------------------------------------- file
std::vector<std::uint8_t> encodeFile(const Memory& m) {
    std::vector<std::uint8_t> out(kFileMark, kFileMark + 4);
    codec::Writer w{out};
    writeMemory(w, m);
    return out;
}
bool decodeFile(const std::uint8_t* data, std::size_t size, Memory& out) {
    if (size >= 4 && std::memcmp(data, kFileMark, 4) == 0) {
        codec::Reader r{data + 4, size - 4};
        Memory m;
        if (!readMemory(r, m) || !r.end()) return false;
        out = std::move(m);
        return true;
    }
    // v1 (v1.17.0): blob della sezione v1, poi Start, End, Pitch.
    codec::Reader r{data, size};
    const auto sec = r.blob(64 * 1024);
    Memory m;
    m.start = r.f64(); m.end = r.f64(); m.pitch = r.f64();
    State s;
    if (!r.end() || sec.empty() || sec[0] != 1 || !decode(s, sec.data(), sec.size())) return false;
    try { (void)parseExpression(s.legacy); } catch (const std::exception&) { return false; }
    m.line = 0;
    m.type = GraphType::Y;
    m.expr = s.legacy;
    m.variable = s.variable;
    m.speed = s.speed;
    m.stop = !s.loop;
    m.coefficients.push_back({s.variable, 0});
    if (!validate(m).empty()) return false;
    out = std::move(m);
    return true;
}
} // namespace fx::dyna
