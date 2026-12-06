// v1.26.0: nucleo di Dyna Graph alla parita' (sezioni 5-42...5-44; voci DG del
// nucleo di ANALISI_FONTI_v1.26.0 §4, una voce un caso): BUILT-IN, coefficienti,
// controlli prima del disegno, intervallo e ordine dei disegni confrontati con il
// riferimento Python indipendente (tests/dyna_reference.py -> dyna_reference_cases.inc),
// fotogrammi (Y=, r=, Param, Y=Draw Speed High), cache e Locus, Dynamic Graph
// Memory, VARS › DYNA, file .pcdyna v1/v2, sezione 0x0105 v1/v2 e ritorno alla v1.25.0.
#include "calc_library.hpp"
#include "dyna.hpp"
#include "graph_commands.hpp"
#include "mode_codec.hpp"
#include "run_matrix.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

#include "dyna_reference_cases.inc"

using namespace fx;

namespace {
bool near(double a, double b, double rel = 1e-12) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }
std::string thrown(const std::function<void()>& f) {
    try { f(); } catch (const std::exception& e) { return e.what(); }
    return {};
}
GraphFunction fn(const std::string& expr, GraphType type = GraphType::Y, const std::string& expr2 = {}) {
    GraphFunction f = emptyGraphFunction(0);
    f.expr = expr; f.type = type; f.expr2 = expr2;
    return f;
}
// Motore costruito sul workspace (memoria A-Z e nomi), come fa il controller.
struct Engine {
    Workspace& ws;
    graph::GraphEngine engine;
    explicit Engine(Workspace& w) : ws(w) { engine.build({&ws.functions, &ws.memory, &ws, &ws.lists, nullptr}); }
};
graph::Curve frameCurve(Engine& e, const GraphFunction& f, char var, double value, dyna::DrawSpeed speed = dyna::DrawSpeed::Norm) {
    const graph::Viewport vp(e.ws.view);
    dyna::FrameTask task(e.engine, dyna::framePlot(e.engine, f, var, value), vp, speed, false, graph::maxCurvePoints());
    task.runAll();
    return task.takeCurve();
}

// DG-02: SELECT solo per Y=, r=, Param.
void selectTypes() {
    CHECK(dyna::drawable(GraphType::Y) && dyna::drawable(GraphType::Polar) && dyna::drawable(GraphType::Param));
    for (GraphType t : {GraphType::X, GraphType::YGreater, GraphType::YLessEq, GraphType::XLess}) CHECK(!dyna::drawable(t));
    dyna::State s;
    dyna::setSelected(s, 3, true);
    CHECK(dyna::selected(s, 3) && !dyna::selected(s, 2) && s.select == 8u);
    dyna::setSelected(s, 3, false);
    CHECK(s.select == 0);
    dyna::setSelected(s, 25, true);                                       // fuori dalla lista: nulla
    CHECK(s.select == 0);
}

// DG-07: i sette tipi BUILT-IN nell'ordine della 5-42 e i loro valori (riferimento Python).
void builtinTexts() {
    CHECK_EQ_STR(dyna::builtinLabel(0), "Y=Ax+B");
    CHECK_EQ_STR(dyna::builtinLabel(1), "Y=A(x-B)\xC2\xB2+C");             // il secondo: es. 1 della 5-43
    CHECK_EQ_STR(dyna::builtinLabel(6), "Y=Atan(Bx+C)");
    CHECK_EQ_STR(dyna::builtinText(7), "");
    for (int i = 0; i < dyna::BuiltinCount; ++i) CHECK_NOTHROW(parseExpression(dyna::builtinText(i)));
}
void builtinValues() {
    auto ws = std::make_unique<Workspace>();
    int n = 0;
    for (const RefBuiltin& r : kRefBuiltins) {
        for (int k = 0; k < 4; ++k) ws->memory.store(static_cast<char>('A' + k), r.c[k]);
        Engine e(*ws);
        const GraphFunction f = fn(dyna::builtinText(r.index));
        // la Dynamic Var A legata al suo valore: lo stesso risultato della memoria
        const graph::Plot p = dyna::framePlot(e.engine, f, 'A', r.c[0]);
        double y = 0;
        const bool ok = e.engine.eval(p, r.x, y);
        const bool good = ok && near(y, r.y);
        if (!good) std::fprintf(stderr, "BUILT-IN %d x=%g: %g contro %g\n", r.index, r.x, y, r.y);
        CHECK(good);
        ++n;
    }
    CHECK(n == 49);
}

// DG-09: coefficienti della funzione (lettere A-Z tranne la sua variabile).
void coefficientsOf() {
    CHECK_EQ_STR(dyna::coefficientsOf(fn("A(x-B)^(2)+C")), "ABC");
    CHECK_EQ_STR(dyna::coefficientsOf(fn("Ax^(3)+Bx^(2)+Cx+D")), "ABCD");
    CHECK_EQ_STR(dyna::coefficientsOf(fn("A sin(Bx+C)")), "ABC");
    CHECK_EQ_STR(dyna::coefficientsOf(fn("x^2+1")), "");
    CHECK_EQ_STR(dyna::coefficientsOf(fn("2B sin(\xCE\xB8)", GraphType::Polar)), "B");
    CHECK_EQ_STR(dyna::coefficientsOf(fn("A cos(T)", GraphType::Param, "B sin(T)")), "AB");
    CHECK_THROWS(dyna::coefficientsOf(fn("A(x-")));
}

// DG-11: "No Variable".
void errorNoVariable() {
    std::array<GraphFunction, MaxGraphFunctions> f{};
    for (std::size_t i = 0; i < f.size(); ++i) f[i] = emptyGraphFunction(i);
    dyna::State s;
    f[0].expr = "x^2-1";
    dyna::setSelected(s, 0, true);
    CHECK_EQ_STR(thrown([&] { dyna::check(s, f); }), "No Variable");
    f[0].expr = "Bx+1";
    s.variable = 'A';                                                     // D Var assente dalla funzione
    CHECK_EQ_STR(thrown([&] { dyna::check(s, f); }), "No Variable");
    s.variable = 'B';
    CHECK(dyna::check(s, f) == 0);
}

// DG-13: intervallo (riferimento Python, valori bit per bit).
void frameValuesLimits() {
    int n = 0;
    for (const RefRange& r : kRefRanges) {
        std::string err;
        std::vector<double> v;
        try { v = dyna::frameValues(r.start, r.end, r.pitch); } catch (const std::exception& e) { err = e.what(); }
        if (r.error == 1) CHECK(err.rfind("Argument ERROR", 0) == 0);
        else if (r.error == 2) CHECK(err.rfind("Range ERROR", 0) == 0);
        else {
            bool same = err.empty() && v.size() == static_cast<std::size_t>(r.count);
            for (int k = 0; same && k < r.count; ++k) same = v[static_cast<std::size_t>(k)] == kRefValues[r.first + k];
            if (!same) std::fprintf(stderr, "intervallo %s\n", r.name);
            CHECK(same);
        }
        ++n;
    }
    CHECK(n == 11);
    CHECK_THROWS(dyna::frameValues(NAN, 1, 1));
}

// DG-15: Slow = meta' della Normal, Fast = il doppio, Stop&Go aspetta EXE.
void speedRatios() {
    using dyna::Speed;
    CHECK(dyna::frameDelayMs(Speed::Slow) == 2 * dyna::frameDelayMs(Speed::Normal));
    CHECK(2 * dyna::frameDelayMs(Speed::Fast) == dyna::frameDelayMs(Speed::Normal));
    CHECK(dyna::frameDelayMs(Speed::StopGo) == 0);
    CHECK_EQ_STR(dyna::speedName(Speed::StopGo), "Stop&Go");
    CHECK_EQ_STR(dyna::speedName(Speed::Slow), "Slow");
}

// DG-17: "No item is selected", "Too Many Functions", "Invalid graph type".
void errorSelection() {
    std::array<GraphFunction, MaxGraphFunctions> f{};
    for (std::size_t i = 0; i < f.size(); ++i) f[i] = emptyGraphFunction(i);
    f[0].expr = "Ax+1"; f[1].expr = "Ax^2"; f[2].expr = "Ay"; f[2].type = GraphType::X;
    dyna::State s;
    CHECK_EQ_STR(thrown([&] { dyna::check(s, f); }), "No item is selected");
    dyna::setSelected(s, 5, true);                                        // riga vuota: non conta
    CHECK_EQ_STR(thrown([&] { dyna::check(s, f); }), "No item is selected");
    dyna::setSelected(s, 0, true); dyna::setSelected(s, 1, true);
    CHECK_EQ_STR(thrown([&] { dyna::check(s, f); }), "Too Many Functions");
    s.select = 0; dyna::setSelected(s, 2, true);
    CHECK_EQ_STR(thrown([&] { dyna::check(s, f); }), "Invalid graph type");
    s.select = 0; dyna::setSelected(s, 1, true);
    CHECK(dyna::check(s, f) == 1);
}

// DG-18, DG-19: ordine avanti e indietro (riferimento Python).
void sequences(int stopFlag) {
    int n = 0;
    for (const RefOrder& o : kRefOrders) {
        if (o.stop != stopFlag) continue;
        dyna::Sequence seq(static_cast<std::size_t>(o.frames), o.stop == 1);
        bool same = seq.current() == static_cast<std::size_t>(kRefOrderIndex[o.first]);
        for (int k = 1; same && k < o.count; ++k) same = seq.advance() && seq.current() == static_cast<std::size_t>(kRefOrderIndex[o.first + k]);
        if (o.stop) same = same && seq.finished() && seq.draws() == dyna::StopDraws && !seq.advance();
        else same = same && !seq.finished();
        if (!same) std::fprintf(stderr, "ordine %s\n", o.name);
        CHECK(same);
        ++n;
    }
    CHECK(n == (stopFlag ? 4 : 3));
}
void sequenceCont() { sequences(0); }
void sequenceStopTen() {
    sequences(1);
    // es. 1 della 5-43: A da 2 a 5, 10 disegni 2,3,4,5,4,3,2,3,4,5
    const auto v = dyna::frameValues(2, 5, 1);
    dyna::Sequence seq(v.size(), true);
    std::vector<double> shown{v[seq.current()]};
    while (seq.advance()) shown.push_back(v[seq.current()]);
    CHECK(shown == std::vector<double>({2, 3, 4, 5, 4, 3, 2, 3, 4, 5}));
    seq.restart();
    CHECK(seq.current() == 0 && seq.draws() == 1 && !seq.finished());
}

// DG-20: Stop&Go, valore seguente e precedente fermi agli estremi.
void sequenceStopGo() {
    dyna::Sequence seq(4, false);
    seq.previous();
    CHECK(seq.current() == 0);
    seq.next(); seq.next(); seq.next(); seq.next();
    CHECK(seq.current() == 3);
    seq.previous();
    CHECK(seq.current() == 2);
    CHECK(seq.advance() && seq.current() == 1);                           // EXE continua nella direzione dell'ultimo spostamento
}

// DG-25: r= e Param con Tθ della V-Window.
void framePolarParam() {
    auto ws = std::make_unique<Workspace>();
    Engine e(*ws);
    const graph::Curve polar = frameCurve(e, fn("B", GraphType::Polar), 'B', 2);   // circonferenza di raggio 2
    CHECK(!polar.xy.empty() && polar.done);
    const graph::Viewport vp(ws->view);
    bool onCircle = true;
    for (std::size_t i = 0; i + 1 < polar.xy.size(); i += 2) {
        if (polar.xy[i] == graph::PenUp) continue;
        const double x = vp.mathX(polar.xy[i]), y = vp.mathY(polar.xy[i + 1]);
        onCircle = onCircle && std::abs(std::hypot(x, y) - 2) < 0.1;
    }
    CHECK(onCircle);
    const graph::Curve param = frameCurve(e, fn("A cos(T)", GraphType::Param, "sin(T)"), 'A', 3);
    double maxX = 0;
    for (std::size_t i = 0; i + 1 < param.xy.size(); i += 2) if (param.xy[i] != graph::PenUp) maxX = std::max(maxX, vp.mathX(param.xy[i]));
    CHECK(std::abs(maxX - 3) < 0.1);
    const graph::Plot pp = dyna::framePlot(e.engine, fn("A cos(T)", GraphType::Param, "sin(T)"), 'A', 3);
    CHECK(dyna::frameSamples(pp, vp, dyna::DrawSpeed::High) == graph::sampleCount(pp, vp));   // High solo per Y=
}

// DG-26: la Dynamic Var e' legata solo nel calcolo; gli altri coefficienti dalla memoria.
void bindingMemoryUnchanged() {
    auto ws = std::make_unique<Workspace>();
    ws->memory.store('A', 7); ws->memory.store('B', 1);
    Engine e(*ws);
    const graph::Plot p = dyna::framePlot(e.engine, fn("Ax+B"), 'A', 3);
    double y = 0;
    CHECK(e.engine.eval(p, 2, y) && y == 7);                              // 3*2+1
    CHECK(ws->memory.recall('A') == 7);
    (void)frameCurve(e, fn("Ax+B"), 'A', -2);
    CHECK(ws->memory.recall('A') == 7);
}

// DG-27: punti non definiti interrompono la linea; errori di sintassi prima del disegno.
void frameUndefinedPoints() {
    auto ws = std::make_unique<Workspace>();
    Engine e(*ws);
    const graph::Curve c = frameCurve(e, fn("A/x"), 'A', 1);
    CHECK(std::count(c.xy.begin(), c.xy.end(), graph::PenUp) >= 1);       // due rami, linea interrotta
    CHECK_THROWS(dyna::framePlot(e.engine, fn("A(x-"), 'A', 1));
}

// DG-29: cache dei fotogrammi e Locus (grafici gia' disegnati, tranne il corrente).
void locusFrames() {
    auto ws = std::make_unique<Workspace>();
    Engine e(*ws);
    dyna::FrameCache cache;
    const GraphFunction f = fn("Ax");
    const auto values = dyna::frameValues(1, 4, 1);
    const std::uint64_t key = dyna::conditionsKey(f, 'A', {}, 1, 4, 1, ws->view, dyna::DrawSpeed::Norm, false);
    cache.prepare(key, values.size());
    CHECK(cache.size() == 4 && cache.limitPerFrame() >= graph::maxTotalCurvePoints() / 4 && cache.points() == 0);
    dyna::Sequence seq(values.size(), true);
    do {
        const std::size_t i = seq.current();
        if (!cache.ready(i)) cache.store(i, frameCurve(e, f, 'A', values[i]));
        cache.markDrawn(i);
    } while (seq.advance() && seq.draws() <= 3);
    CHECK(cache.locus(2) == std::vector<std::size_t>({0, 1}));
    CHECK(cache.ready(2) && !cache.ready(3) && cache.points() > 0);
    cache.prepare(key, values.size());                                    // stessa chiave: resta
    CHECK(cache.ready(0));
    const std::uint64_t other = dyna::conditionsKey(f, 'A', {}, 1, 4, 1, ws->view, dyna::DrawSpeed::High, false);
    CHECK(other != key);
    cache.prepare(other, values.size());                                  // condizioni cambiate: svuotata
    CHECK(!cache.ready(0) && cache.locus(1).empty());
}

// DG-30: Y=Draw Speed High campiona una colonna si' e una no (riferimento Python).
void drawSpeedHigh() {
    auto ws = std::make_unique<Workspace>();
    Engine e(*ws);
    int n = 0;
    for (const RefWindow& w : kRefWindows) {
        ws->view.xmin = w.xmin; ws->view.xmax = w.xmax;
        const graph::Viewport vp(ws->view);
        const graph::Plot p = dyna::framePlot(e.engine, fn("Ax"), 'A', 1);
        const dyna::DrawSpeed sp = w.high ? dyna::DrawSpeed::High : dyna::DrawSpeed::Norm;
        bool same = dyna::frameSamples(p, vp, sp) == static_cast<std::size_t>(w.count);
        for (int k = 0; same && k < w.count; ++k)
            same = near(dyna::frameParameter(p, vp, sp, static_cast<std::size_t>(k)), kRefSampleX[w.first + k], 1e-12);
        if (!same) std::fprintf(stderr, "finestra %s high=%d\n", w.name, w.high);
        CHECK(same);
        ++n;
    }
    CHECK(n == 6);
    // il grafico High e' quello della stessa retta, con meta' delle valutazioni
    ws->view = ViewWindow{};
    const graph::Curve norm = frameCurve(e, fn("Ax"), 'A', 0.5), high = frameCurve(e, fn("Ax"), 'A', 0.5, dyna::DrawSpeed::High);
    CHECK(norm.steps == 320 && high.steps == 161 && !high.xy.empty());
}

// DG-33, DG-34: Dynamic Graph Memory.
void memoryStoreReplace() {
    auto ws = std::make_unique<Workspace>();
    ws->memory.store('B', 1); ws->memory.store('C', -1);
    dyna::State s;
    s.variable = 'A';
    const dyna::Memory m1 = dyna::capture(s, 0, fn("A(x-B)^(2)+C"), ws->memory, 2, 5, 1, ws->view);
    s.memory = m1; s.memoryUsed = true;
    const dyna::Memory m2 = dyna::capture(s, 4, fn("Ax+B"), ws->memory, 1, 4, 1, ws->view);
    s.memory = m2;                                                        // un solo insieme: il secondo sostituisce il primo
    CHECK(s.memory.line == 4 && s.memory.expr == "Ax+B" && s.memory.coefficients.size() == 2);
    CHECK(dyna::validate(m1).empty() && dyna::validate(m2).empty());
    dyna::Memory bad = m1; bad.pitch = 0;
    CHECK(!dyna::validate(bad).empty());
    bad = m1; bad.type = GraphType::X;
    CHECK_EQ_STR(dyna::validate(bad), "Invalid graph type");
}
void memoryRoundtrip() {
    auto ws = std::make_unique<Workspace>();
    ws->memory.store('B', 1); ws->memory.store('C', -1);
    ws->functions[2].expr = "A(x-B)^(2)+C"; ws->functions[2].color = 4; ws->functions[2].style = LineStyle::Thick;
    ws->view.xmin = -2; ws->view.xmax = 8;
    dyna::State s;
    s.variable = 'A'; s.speed = dyna::Speed::StopGo; s.loop = false; s.locus = true; s.drawSpeed = dyna::DrawSpeed::High;
    const dyna::Memory m = dyna::capture(s, 2, ws->functions[2], ws->memory, 2, 5, 1, ws->view);
    // cambiano funzione, coefficienti, V-Window e Setup; il RECALL rimette tutto
    auto other = std::make_unique<Workspace>();
    dyna::State t;
    double a = 0, b = 0, c = 0;
    dyna::apply(m, t, other->functions, other->memory, a, b, c, other->view);
    CHECK(other->functions[2].expr == "A(x-B)^(2)+C" && other->functions[2].color == 4 && other->functions[2].style == LineStyle::Thick);
    CHECK(t.select == (1u << 2) && t.line == 2 && t.variable == 'A' && t.speed == dyna::Speed::StopGo && !t.loop && t.locus &&
          t.drawSpeed == dyna::DrawSpeed::High);
    CHECK(other->memory.recall('B') == 1 && other->memory.recall('C') == -1 && a == 2 && b == 5 && c == 1 && other->view == ws->view);
    CHECK(other->memory.recall('A') == 0);                                // la Dynamic Var non si scrive
}

// DG-35: VARS › DYNA in Run-Matrix (lettura e assegnazione).
void varsDyna() {
    auto ws = std::make_unique<Workspace>();
    CHECK_NOTHROW(runCalculation(*ws, "2\xE2\x86\x92" "d_start"));
    CHECK_NOTHROW(runCalculation(*ws, "7\xE2\x86\x92" "d_end"));
    CHECK_NOTHROW(runCalculation(*ws, "0.5\xE2\x86\x92" "d_pitch"));
    CHECK(ws->modeVars.dynaStart == 2 && ws->modeVars.dynaEnd == 7 && ws->modeVars.dynaPitch == 0.5);
    CHECK(runCalculation(*ws, "d_end-d_start").value.real() == 5);
}

// DG-36: comandi di Run-Matrix e dei programmi (8-20, 8-41, 8-55, 8-56); tutto o niente.
// DG-36: i comandi di Dyna sono nel CATALOG e il testo inserito e' un comando che funziona.
void catalogCommands() {
    const char* const names[] = {"D SelOff", "D SelOn", "D Var", "LocusOff", "LocusOn", "ParamType", "r=Type", "Y=DrawSpeedHigh",
                                 "Y=DrawSpeedNorm", "Y=Type"};
    for (const char* n : names) {
        const calclib::CatalogEntry* hit = nullptr;
        for (const calclib::CatalogEntry* c = calclib::catalog(); c->shown; ++c) if (std::strcmp(c->shown, n) == 0) hit = c;
        CHECK(hit != nullptr);
        if (!hit) continue;
        const std::string ins = hit->insert;
        const std::string arg = ins == "D Var " ? "B" : ins.back() == ' ' ? "1" : "";
        auto ws = std::make_unique<Workspace>();
        ws->functions[0].expr = "Ax+B";
        CHECK(graphcmd::isCommand(ins + arg));
        CHECK_NOTHROW(runCalculation(*ws, ins + arg));
    }
}
void commands() {
    auto ws = std::make_unique<Workspace>();
    ws->functions[2].expr = "Ax+B";
    CHECK(graphcmd::isCommand("D SelOn 3") && graphcmd::isCommand("DrawDyna") && graphcmd::isCommand("Y=DrawSpeedHigh"));
    CHECK(!graphcmd::opensGraph("D SelOn 3") && !graphcmd::opensGraph("DrawDyna") && graphcmd::opensGraph("Plot 1,2"));
    CHECK_THROWS(runCalculation(*ws, "DrawDyna"));                          // No item is selected
    CHECK(runCalculation(*ws, "D SelOn 3").graphics && dyna::selected(ws->dyna, 2));
    CHECK_NOTHROW(runCalculation(*ws, "D Var C"));
    {
        // E3 (fuzz_dyna): un argomento con un letterale oltre 64 bit e' un errore e non cambia nulla
        const dyna::State before = ws->dyna;
        CHECK_THROWS(runCalculation(*ws, "D SelOff 0X1E991E991E991E990"));
        CHECK(ws->dyna == before);
    }
    CHECK(ws->dyna.variable == 'C');
    CHECK_THROWS(runCalculation(*ws, "DrawDyna"));                          // No Variable (C non c'e')
    CHECK_NOTHROW(runCalculation(*ws, "D Var B"));
    CHECK_THROWS(runCalculation(*ws, "D SelOn 21"));                        // Argument ERROR
    CHECK_THROWS(runCalculation(*ws, "D Var 3"));                           // Syntax ERROR
    CHECK_NOTHROW(runCalculation(*ws, "LocusOn"));
    CHECK_NOTHROW(runCalculation(*ws, "Y=DrawSpeedHigh"));
    CHECK(ws->dyna.locus && ws->dyna.drawSpeed == dyna::DrawSpeed::High);
    CHECK_NOTHROW(runCalculation(*ws, "LocusOff"));
    CHECK_NOTHROW(runCalculation(*ws, "Y=DrawSpeedNorm"));
    CHECK(!ws->dyna.locus && ws->dyna.drawSpeed == dyna::DrawSpeed::Norm);
    CHECK_NOTHROW(runCalculation(*ws, "r=Type"));
    CHECK(ws->graph.settings.funcType == GraphType::Polar);
    CHECK_NOTHROW(runCalculation(*ws, "ParamType"));
    CHECK(ws->graph.settings.funcType == GraphType::Param);
    CHECK_NOTHROW(runCalculation(*ws, "Y=Type"));
    CHECK(ws->graph.settings.funcType == GraphType::Y);
    ws->modeVars.dynaPitch = 0;
    CHECK_THROWS(runCalculation(*ws, "DrawDyna") );                         // Argument ERROR: intervallo
    CHECK(!ws->dyna.drawRequest);
    ws->modeVars.dynaPitch = 1;
    CHECK(runCalculation(*ws, "DrawDyna").graphics && ws->dyna.drawRequest && ws->graph.commandGraphs.empty() && !ws->graph.commandScreen);
    CHECK_NOTHROW(runCalculation(*ws, "D SelOff 3"));
    CHECK(!dyna::selected(ws->dyna, 2));
}

// DG-39: .pcdyna v2 e v1 (v1.17.0).
void fileV1V2() {
    auto ws = std::make_unique<Workspace>();
    dyna::State s;
    const dyna::Memory m = dyna::capture(s, 1, fn("A cos(T)", GraphType::Param, "B sin(T)"), ws->memory, -1, 1, 0.5, ws->view);
    const auto bytes = dyna::encodeFile(m);
    dyna::Memory back;
    CHECK(dyna::decodeFile(bytes.data(), bytes.size(), back) && back == m);
    CHECK(!dyna::decodeFile(bytes.data(), bytes.size() - 1, back));
    auto broken = bytes; broken.push_back(0);
    CHECK(!dyna::decodeFile(broken.data(), broken.size(), back));
    // v1: blob della sezione v1 ("B sin(X)", B, Stop, Fast) e Start/End/Pitch
    std::vector<std::uint8_t> sec, v1;
    codec::Writer ws1{sec};
    ws1.u8(1); ws1.str("B sin(X)"); ws1.u8('B'); ws1.u8(0); ws1.u8(2);
    codec::Writer wf{v1};
    wf.blob(sec); wf.f64(-2); wf.f64(2); wf.f64(0.5);
    dyna::Memory old;
    CHECK(dyna::decodeFile(v1.data(), v1.size(), old) && old.expr == "B sin(X)" && old.type == GraphType::Y && old.variable == 'B' &&
          old.stop && old.speed == dyna::Speed::Fast && old.start == -2 && old.end == 2 && old.pitch == 0.5);
    // v1 non validi: passo nullo, funzione illeggibile
    std::vector<std::uint8_t> bad;
    codec::Writer wb{bad};
    wb.blob(sec); wb.f64(1); wb.f64(5); wb.f64(0);
    CHECK(!dyna::decodeFile(bad.data(), bad.size(), old));
    std::vector<std::uint8_t> sec2, bad2;
    codec::Writer w2{sec2};
    w2.u8(1); w2.str("B(X-"); w2.u8('B'); w2.u8(0); w2.u8(1);
    codec::Writer wb2{bad2};
    wb2.blob(sec2); wb2.f64(1); wb2.f64(5); wb2.f64(1);
    CHECK(!dyna::decodeFile(bad2.data(), bad2.size(), old));
}

// DG-40: sezione 0x0105 v1/v2, adozione della funzione propria, ritorno alla v1.25.0.
bool decodeV1(Workspace& ws, std::uint16_t version, const std::uint8_t* d, std::size_t n) {
    // la v1.25.0: solo la versione 1 (primo byte 1)
    return version <= 1 && n > 0 && d[0] == 1 && dyna::decode(ws.dyna, d, n);
}
void encodeV1(const Workspace& ws, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(1); w.str(ws.dyna.legacy.empty() ? "A(X-1)^2-2" : ws.dyna.legacy); w.u8(static_cast<std::uint8_t>(ws.dyna.variable));
    w.u8(ws.dyna.loop ? 1 : 0); w.u8(static_cast<std::uint8_t>(ws.dyna.speed == dyna::Speed::StopGo ? dyna::Speed::Normal : ws.dyna.speed));
}
void sectionV1V2() {
    // codifica v2 andata e ritorno, con la memoria
    dyna::State s;
    s.variable = 'C'; s.loop = false; s.speed = dyna::Speed::StopGo; s.locus = true; s.drawSpeed = dyna::DrawSpeed::High;
    s.select = 1u << 7; s.line = 7; s.memoryUsed = true;
    auto ws = std::make_unique<Workspace>();
    s.memory = dyna::capture(s, 7, fn("Cx^2"), ws->memory, 1, 3, 1, ws->view);
    std::vector<std::uint8_t> out;
    dyna::encode(s, out);
    dyna::State t;
    CHECK(out[0] == 2 && dyna::decode(t, 2, out.data(), out.size()) && t == s);
    CHECK(!dyna::decode(t, 3, out.data(), out.size()));                  // versione piu' nuova
    for (std::size_t k = 0; k < out.size(); ++k) {                        // troncata: rifiutata
        dyna::State u;
        CHECK(!dyna::decode(u, 2, out.data(), k) || k == out.size());
    }
    // v1: la funzione propria in `legacy`, poi adottata nella prima riga vuota
    std::vector<std::uint8_t> v1;
    codec::Writer w{v1};
    w.u8(1); w.str("A(X-1)^2-2"); w.u8('A'); w.u8(1); w.u8(2);
    dyna::State l;
    CHECK(dyna::decode(l, 1, v1.data(), v1.size()) && l.legacy == "A(X-1)^2-2" && l.loop && l.speed == dyna::Speed::Fast);
    ws->functions[0].expr = "x^2";
    CHECK(dyna::adoptLegacy(l, ws->functions) && ws->functions[1].expr == "A(X-1)^2-2" && ws->functions[1].type == GraphType::Y &&
          l.select == 2u && l.line == 1 && l.legacy.empty() && !dyna::adoptLegacy(l, ws->functions));
    CHECK(dyna::check(l, ws->functions) == 1);
    // record v12: la v1.25.0 conserva la sezione v2 e la riscrive; ritorno senza perdite
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    std::vector<SectionCodec> old(codecs, codecs + count);
    bool found = false;
    for (SectionCodec& c : old)
        if (c.id == 0x0105) { found = c.version == 2; c.version = 1; c.decode = decodeV1; c.encode = encodeV1; }
    CHECK(found);
    ws = std::make_unique<Workspace>();
    ws->dyna = s;
    ws->functions[7].expr = "Cx^2";
    const auto v12 = serializeWorkspace(*ws);
    auto back = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(v12.data(), v12.size(), *back) && back->dyna == ws->dyna && back->preservedSections.empty());
    auto v125 = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(v12.data(), v12.size(), *v125, old.data(), old.size()));
    bool kept = false;
    for (const RecordSection& r : v125->preservedSections) kept = kept || (r.id == 0x0105 && r.version == 2);
    CHECK(kept && v125->dyna == dyna::State{} && v125->functions[7].expr == "Cx^2");
    const auto again = serializeWorkspace(*v125, old.data(), old.size());
    auto ret = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(again.data(), again.size(), *ret) && ret->dyna == ws->dyna);
    // un record della v1.25.0 con la sezione v1: migrazione v1 -> v2
    auto plain = std::make_unique<Workspace>();
    plain->dyna.legacy = "B sin(X)"; plain->dyna.variable = 'B'; plain->dyna.speed = dyna::Speed::Slow;
    const auto r125 = serializeWorkspace(*plain, old.data(), old.size());
    auto mig = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(r125.data(), r125.size(), *mig) && mig->dyna.legacy == "B sin(X)" && mig->dyna.variable == 'B' &&
          mig->dyna.speed == dyna::Speed::Slow);
}
} // namespace

int main() {
    selectTypes();
    builtinTexts();
    builtinValues();
    coefficientsOf();
    errorNoVariable();
    frameValuesLimits();
    speedRatios();
    errorSelection();
    sequenceCont();
    sequenceStopTen();
    sequenceStopGo();
    framePolarParam();
    bindingMemoryUnchanged();
    frameUndefinedPoints();
    locusFrames();
    drawSpeedHigh();
    memoryStoreReplace();
    memoryRoundtrip();
    varsDyna();
    commands();
    catalogCommands();
    fileV1V2();
    sectionV1V2();
    return testutil::finish("dyna_test");
}
