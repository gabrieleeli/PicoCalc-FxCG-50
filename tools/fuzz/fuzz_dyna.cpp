// v1.26.0 — Fuzzing di Dyna Graph (solo Pimoroni Pico Plus 2 W). Primo byte: caso.
//  0 sezione 0x0105 (v1 della v1.17.0 e v2): ogni sezione letta si riscrive e si
//    rilegge uguale; la funzione propria della v1 si adotta nella lista;
//  1 file .pcdyna (v1 e v2): accettati solo validi (validate vuoto, al piu' 100
//    grafici), ricodificati identici; apply e poi capture rimettono le condizioni;
//  2 sequenze di comandi (D SelOn, D SelOff, D Var, LocusOn/Off, Y=DrawSpeed...,
//    Y=Type, r=Type, ParamType, DrawDyna) con argomenti casuali: solo errori della
//    calcolatrice, tutto o niente, lo stato resta codificabile;
//  3 disegno: funzione da pezzi casuali (Y=, r=, Param), coefficiente, intervallo,
//    V-Window e Y=Draw Speed; check, frameValues, due grafici a passi con budget
//    casuali (punti nel limite della cache, dentro lo schermo o PenUp) e l'ordine
//    dei disegni (indici nell'intervallo, Stop al piu' 10 disegni).
#include "dyna.hpp"
#include "graph_commands.hpp"
#include "graph_engine.hpp"
#include "workspace.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "DYNA: %s\n", what); std::abort(); }
struct In {
    const std::uint8_t* p;
    std::size_t n;
    std::uint8_t u8() { if (!n) return 0; --n; return *p++; }
    double f64() { std::uint8_t b[8] = {}; for (auto& x : b) x = u8(); double d; std::memcpy(&d, b, 8); return d; }
};
// Errori che la calcolatrice mostra nel riquadro: anche std::overflow_error e std::invalid_argument
// del tokenizzatore per i letterali in base oltre 64 bit ("0X1E99...", errore E3 dell'harness).
bool calculatorError(const std::exception& e) {
    return dynamic_cast<const SyntaxError*>(&e) || dynamic_cast<const MathError*>(&e) || dynamic_cast<const DimensionError*>(&e) ||
           dynamic_cast<const std::bad_alloc*>(&e) || dynamic_cast<const std::overflow_error*>(&e) ||
           dynamic_cast<const std::invalid_argument*>(&e);
}
const char* const kPieces[] = {"A", "B", "C", "x", "X", "T", "\xCE\xB8", "+", "-", "*", "/", "^", "(", ")", "2", "0.5", "sin(", "cos(",
                               "tan(", "sqrt(", "ln(", "abs(", "1E99", ",", ".", " ", "Ax+B", "A(x-B)^(2)+C", "A sin(Bx+C)"};
std::string text(In& in) {
    std::string s;
    const std::uint8_t len = in.u8() % 20;
    for (std::uint8_t i = 0; i < len; ++i) {
        const std::uint8_t c = in.u8();
        if (c >= 0x80) s += kPieces[c % (sizeof kPieces / sizeof kPieces[0])];
        else if (c >= 0x20) s += static_cast<char>(c);
    }
    return s;
}
void roundtripState(const dyna::State& s) {
    std::vector<std::uint8_t> b;
    dyna::encode(s, b);
    dyna::State again;
    if (!dyna::decode(again, dyna::SectionVersion, b.data(), b.size()) || !(again == s)) fail("sezione: ricodifica diversa");
}

void sectionCase(In in) {
    const std::uint16_t version = in.u8() % 3;               // 0 (non valida), 1, 2
    dyna::State s;
    if (!dyna::decode(s, version, in.p, in.n)) return;
    roundtripState(s);
    std::array<GraphFunction, MaxGraphFunctions> fns{};
    for (std::size_t i = 0; i < fns.size(); ++i) fns[i] = emptyGraphFunction(i);
    const bool had = !s.legacy.empty();
    if (dyna::adoptLegacy(s, fns) != had || !s.legacy.empty()) fail("adozione della funzione propria");
    roundtripState(s);
    try { (void)dyna::check(s, fns); } catch (const std::exception& e) { if (!calculatorError(e)) fail(e.what()); }
}

void fileCase(In in) {
    dyna::Memory m;
    if (!dyna::decodeFile(in.p, in.n, m)) return;
    if (!dyna::validate(m).empty()) fail("file accettato non valido");
    if (dyna::frameValues(m.start, m.end, m.pitch).size() > dyna::MaxFrames) fail("oltre 100 grafici");
    const auto b = dyna::encodeFile(m);
    dyna::Memory again;
    if (!dyna::decodeFile(b.data(), b.size(), again) || !(again == m)) fail("file: ricodifica diversa");
    auto ws = std::make_unique<Workspace>();
    ModeVariables& v = ws->modeVars;
    dyna::apply(m, ws->dyna, ws->functions, ws->memory, v.dynaStart, v.dynaEnd, v.dynaPitch, ws->view);
    if (ws->dyna.select != (1u << m.line) || ws->view != m.view || v.dynaPitch != m.pitch) fail("apply");
    roundtripState(ws->dyna);
}

void commandCase(In in) {
    static const char* const kCmd[] = {"D SelOn ", "D SelOff ", "D Var ", "LocusOn", "LocusOff", "Y=DrawSpeedNorm", "Y=DrawSpeedHigh",
                                       "Y=Type", "r=Type", "ParamType", "DrawDyna", "Plot 1,2", "Cls"};
    auto ws = std::make_unique<Workspace>();
    ws->functions[0].expr = "Ax+B";
    const std::uint8_t count = in.u8() % 16;
    for (std::uint8_t k = 0; k < count; ++k) {
        std::string line = kCmd[in.u8() % (sizeof kCmd / sizeof kCmd[0])];
        if (in.u8() & 1) line += text(in);
        if (in.u8() % 4 == 0) { ws->modeVars.dynaStart = in.f64(); ws->modeVars.dynaEnd = in.f64(); ws->modeVars.dynaPitch = in.f64(); }
        const dyna::State before = ws->dyna;
        const auto funcType = ws->graph.settings.funcType;
        try {
            if (!graphcmd::isCommand(line)) continue;
            graphcmd::execute(*ws, line);
        } catch (const std::exception& e) {
            if (!calculatorError(e)) fail(e.what());
            if (!(ws->dyna == before) || ws->dyna.drawRequest != before.drawRequest || ws->graph.settings.funcType != funcType)
                fail("comando non tutto o niente");
            continue;
        }
        if (ws->dyna.drawRequest) {
            // DrawDyna accetta solo condizioni disegnabili
            try {
                (void)dyna::check(ws->dyna, ws->functions);
                (void)dyna::frameValues(ws->modeVars.dynaStart, ws->modeVars.dynaEnd, ws->modeVars.dynaPitch);
            } catch (const std::exception&) { fail("DrawDyna con condizioni non valide"); }
            ws->dyna.drawRequest = false;
        }
        roundtripState(ws->dyna);
    }
}

void drawCase(In in) {
    auto ws = std::make_unique<Workspace>();
    GraphFunction f;
    const std::uint8_t t = in.u8() % 3;
    f.type = t == 0 ? GraphType::Y : t == 1 ? GraphType::Polar : GraphType::Param;
    f.expr = text(in);
    if (f.type == GraphType::Param) f.expr2 = text(in);
    ws->functions[0] = f;
    ws->dyna.select = 1;
    ws->dyna.variable = static_cast<char>('A' + in.u8() % 4);
    ws->dyna.loop = in.u8() & 1;
    ws->dyna.drawSpeed = (in.u8() & 1) ? dyna::DrawSpeed::High : dyna::DrawSpeed::Norm;
    for (char c = 'A'; c <= 'D'; ++c) ws->memory.store(c, static_cast<double>(static_cast<std::int8_t>(in.u8())) / 8.0);
    ViewWindow v;
    if (in.u8() & 1) { v.xmin = in.f64(); v.xmax = in.f64(); v.ymin = in.f64(); v.ymax = in.f64(); v.tmin = in.f64(); v.tmax = in.f64(); v.tstep = in.f64(); }
    if (!validateView(v).empty()) v = ViewWindow{};
    ws->view = v;
    const double start = static_cast<double>(static_cast<std::int8_t>(in.u8())) / 4.0, end = static_cast<double>(static_cast<std::int8_t>(in.u8())) / 4.0;
    const double pitch = static_cast<double>(static_cast<std::int8_t>(in.u8())) / 16.0;
    std::vector<double> values;
    try {
        (void)dyna::check(ws->dyna, ws->functions);
        values = dyna::frameValues(start, end, pitch);
    } catch (const std::exception& e) {
        if (!calculatorError(e)) fail(e.what());
        return;
    }
    if (values.empty() || values.size() > dyna::MaxFrames) fail("numero di grafici");
    graph::GraphEngine engine;
    engine.build({&ws->functions, &ws->memory, ws.get(), &ws->lists, nullptr});
    const graph::Viewport vp(ws->view);
    dyna::FrameCache cache;
    cache.prepare(1, values.size());
    dyna::Sequence order(values.size(), !ws->dyna.loop);
    for (int frame = 0; frame < 2; ++frame) {
        const std::size_t i = order.current();
        if (i >= values.size()) fail("indice del grafico");
        try {
            dyna::FrameTask task(engine, dyna::framePlot(engine, f, ws->dyna.variable, values[i]), vp, ws->dyna.drawSpeed, in.u8() & 1,
                                 cache.limitPerFrame());
            for (int guard = 0; !task.finished(); ++guard) {
                step::Budget b(1 + in.u8() % 64, 0, nullptr);
                (void)task.step(b);
                if (guard > 200000) fail("grafico senza fine");
            }
            const graph::Curve& c = task.curve();
            if (c.xy.size() / 2 > std::max<std::size_t>(16, std::min(cache.limitPerFrame(), graph::maxCurvePoints())) + 2) fail("oltre il limite di punti");
            cache.store(i, task.takeCurve());
            cache.markDrawn(i);
        } catch (const std::exception& e) {
            if (!calculatorError(e)) fail(e.what());
            return;
        }
        (void)order.advance();
    }
    for (int k = 0; k < 40; ++k) {
        const std::uint8_t op = in.u8() % 3;
        if (op == 0) (void)order.advance(); else if (op == 1) order.next(); else order.previous();
        if (order.current() >= values.size()) fail("Sequence fuori dall'intervallo");
        if (!ws->dyna.loop && order.draws() > dyna::StopDraws) fail("Stop oltre 10 disegni");
    }
    for (std::size_t j : cache.locus(order.current())) if (!cache.ready(j)) fail("Locus con un grafico non pronto");
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    In in{d + 1, n - 1};
    switch (d[0] % 4) {
    case 0: sectionCase(in); break;
    case 1: fileCase(in); break;
    case 2: commandCase(in); break;
    default: drawCase(in); break;
    }
    return 0;
}
