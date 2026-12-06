// v1.27.0 — Fuzzing di Conic Graphs (solo Pimoroni Pico Plus 2 W). Primo byte: caso.
//  0 sezione 0x0108 / .pcconic (v1 della v1.17.0 e v2): ogni stato letto si
//    riscrive e si rilegge uguale; una versione sbagliata non tocca lo stato;
//  1 modello e valori casuali (anche enormi, minuscoli, negativi, non finiti):
//    check; se valido canonicalOf, quadricOf, i rami (punti finiti sulla quadrica
//    entro la tolleranza relativa), i valori del TRACE e tutte le voci di G-Solve
//    (solo MathError, risultati finiti, voci del menu del tipo);
//  2 Modify: sequenze di passi e valori scritti; lo stato resta sempre valido
//    (un passo rifiutato non cambia nulla);
//  3 COPY verso Graph: il testo si legge con il parser unico.
#include "conic.hpp"
#include "expression.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "CONIC: %s\n", what); std::abort(); }
struct In {
    const std::uint8_t* p;
    std::size_t n;
    std::uint8_t u8() { if (!n) return 0; --n; return *p++; }
    double f64() { std::uint8_t b[8] = {}; for (auto& x : b) x = u8(); double d; std::memcpy(&d, b, 8); return d; }
    // Valori tipici o grezzi.
    double value() {
        static const double kTypical[] = {0, 1, -1, 2, -2, 0.5, 3, 0.25, 1e-300, 1e300, 1e-9, 7.5, -0.75, 1.0000001, 0.9999999, 100};
        const std::uint8_t k = u8();
        if (k < 200) return kTypical[k % 16] * (k & 0x40 ? -1 : 1);
        return f64();
    }
};
void roundtrip(const conic::State& s) {
    std::vector<std::uint8_t> b;
    conic::encode(s, b);
    conic::State again;
    if (!conic::decode(again, conic::SectionVersion, b.data(), b.size()) || !(again == s)) fail("ricodifica diversa");
}
conic::State randomState(In& in) {
    conic::State s;
    conic::select(s, static_cast<conic::Model>(in.u8() % conic::ModelCount));
    // Gli stati reali hanno solo valori finiti (il controller e le codifiche li rifiutano).
    for (double& v : s.value) { v = in.value(); if (!std::isfinite(v)) v = 0; }
    s.step = std::abs(in.value());
    if (!(s.step > 0) || !std::isfinite(s.step)) s.step = 1;
    s.color = static_cast<std::uint8_t>(in.u8() % conic::ColorCount);
    return s;
}
double scaleOf(In& in) {
    switch (in.u8() % 3) {
    case 0: return 1;
    case 1: return 3.14159265358979323846 / 180;
    default: return 3.14159265358979323846 / 200;
    }
}
void sectionCase(In in) {
    const std::uint16_t version = in.u8() % 4;
    std::vector<std::uint8_t> data(in.p, in.p + in.n);
    conic::State s;
    conic::State before = s;
    if (conic::decode(s, version, data.data(), data.size())) {
        if (conic::checkStep(s.step) != "") fail("Step non valido accettato");
        for (double v : s.value) if (!std::isfinite(v)) fail("valore non finito accettato");
        roundtrip(s);
    } else if (!(s == before)) fail("decodifica fallita ma stato cambiato");
    conic::State f;
    if (conic::decode(f, data.data(), data.size())) roundtrip(f);
}
void geometryCase(In in) {
    const conic::State s = randomState(in);
    const double scale = scaleOf(in);
    const std::string err = conic::check(s);
    conicmath::Canonical c;
    conicmath::Quadric q;
    if (!err.empty()) {
        if (err.rfind("Math ERROR", 0) != 0) fail("errore non della calcolatrice");
        if (conic::canonicalOf(s, scale, c) || !conic::branches(s, scale, -10, 10, -10, 10).empty()) fail("valori non validi disegnati");
        try { (void)conic::solve(s, scale, conic::Solve::Focus); fail("G-Solve con valori non validi"); } catch (const MathError&) {}
        return;
    }
    if (!conic::canonicalOf(s, scale, c) || !conic::quadricOf(s, scale, q)) fail("canonica mancante");
    double w[4];
    for (double& x : w) { x = in.value(); if (!std::isfinite(x)) x = 1; }
    const double xmin = std::min(w[0], w[1]) - 1, xmax = std::max(w[0], w[1]) + 1, ymin = std::min(w[2], w[3]) - 1, ymax = std::max(w[2], w[3]) + 1;
    const auto bs = conic::branches(s, scale, xmin, xmax, ymin, ymax);
    for (std::size_t b = 0; b < bs.size(); ++b) {
        if (!(bs[b].dt > 0) || !std::isfinite(bs[b].t0) || !std::isfinite(bs[b].t1)) fail("ramo non valido");
        for (int k = 0; k <= conic::SamplesPerBranch; k += 7) {
            double x, y;
            if (!conic::point(s, scale, b, bs[b].t0 + k * bs[b].dt, x, y)) continue;
            if (!std::isfinite(x) || !std::isfinite(y)) fail("punto non finito");
            (void)conic::traceValues(s, scale, x, y);
        }
    }
    const auto menu = conic::solveMenu(conic::curveOf(s.model()));
    for (int k = 0; k <= static_cast<int>(conic::Solve::Asymptote); ++k) {
        const auto what = static_cast<conic::Solve>(k);
        const bool inMenu = std::find(menu.begin(), menu.end(), what) != menu.end();
        try {
            const conic::Result r = conic::solve(s, scale, what);
            if (!inMenu || r.items.empty()) fail("voce fuori dal menu o vuota");
            for (const auto& it : r.items) (void)conic::lineForm(it.line);
        } catch (const MathError&) {}
    }
}
void modifyCase(In in) {
    conic::State s = randomState(in);
    if (!conic::check(s).empty()) return;
    const std::string letters = conic::editableLetters(s.model());
    if (letters.empty() || letters.size() > conic::ModifyMaxVariables) fail("variabili di Modify");
    const int steps = in.u8() % 32;
    for (int i = 0; i < steps; ++i) {
        const char l = letters[in.u8() % letters.size()];
        const conic::State before = s;
        std::string err;
        const bool ok = (in.u8() & 1) ? conic::modifyStep(s, l, (in.u8() & 1) ? 1 : -1, err) : conic::modifySet(s, l, in.value(), err);
        if (!ok && !(s == before)) fail("passo rifiutato ma stato cambiato");
        if (!conic::check(s).empty()) fail("Modify ha lasciato uno stato non valido");
    }
    roundtrip(s);
}
void copyCase(In in) {
    const conic::State s = randomState(in);
    if (!conic::check(s).empty()) return;
    const conic::GraphCopy g = conic::graphCopy(s, scaleOf(in));
    try {
        (void)parseExpression(g.expr);
        if (g.form == conic::GraphForm::Param) (void)parseExpression(g.expr2);
    } catch (const std::exception&) { fail("testo di COPY non leggibile"); }
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    In in{d + 1, n - 1};
    switch (d[0] % 4) {
    case 0: sectionCase(in); break;
    case 1: geometryCase(in); break;
    case 2: modifyCase(in); break;
    default: copyCase(in); break;
    }
    return 0;
}
