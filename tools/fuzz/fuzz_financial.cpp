// v1.28.0 — Fuzzing di Financial (solo Pimoroni Pico Plus 2 W). Primo byte: caso.
//  0 sezione 0x010B / .pcfin (v1 della v1.17.0 e v2): ogni stato letto si
//    riscrive e si rilegge uguale; una versione sbagliata non tocca lo stato;
//  1 date: calendario (numero del giorno e ritorno, giorno della settimana,
//    testo), 360 giorni, d1+D e d1-D, date delle cedole e giorni di Bond con
//    date qualsiasi (anche impossibili): solo MathError, valori coerenti;
//  2 calcoli della modalita' con ingressi numerici estremi (enormi, minuscoli,
//    negativi, non finiti): ogni calcolo di ogni pagina e il suo grafico danno un
//    risultato finito o un MathError; il grafico ha al piu' MaxGraphMarks + 1 tempi
//    e la finestra contiene i segni;
//  3 metodi iterativi (I%, IRR, YLD): se c'e' un risultato, rimesso nella formula
//    da' il residuo atteso.
#include "financial.hpp"
#include "expression.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "FINANCIAL: %s\n", what); std::abort(); }
struct In {
    const std::uint8_t* p;
    std::size_t n;
    std::uint8_t u8() { if (!n) return 0; --n; return *p++; }
    int i16() { const int a = u8(); return static_cast<std::int16_t>(a | (u8() << 8)); }
    double f64() { std::uint8_t b[8] = {}; for (auto& x : b) x = u8(); double d; std::memcpy(&d, b, 8); return d; }
    // Valori tipici o grezzi; gli stati reali hanno solo numeri finiti (le codifiche e i campi li rifiutano).
    double value() {
        static const double kTypical[] = {0, 1, -1, 12, 5, 100, 1000, -1000, 0.5, 360, 1e-300, 1e300, 1e99, 1e-9, 9999, 2.456148579};
        const std::uint8_t k = u8();
        if (k < 200) return kTypical[k % 16] * (k & 0x40 ? -1 : 1);
        const double d = f64();
        return std::isfinite(d) ? d : 0.0;
    }
    fin::Date date() {
        fin::Date d;
        if (u8() & 1) { d.y = 1890 + u8(); d.m = u8() % 14; d.d = u8() % 33; }       // anche fuori dal campo
        else { d.y = 1901 + u8() % 199; d.m = 1 + u8() % 12; d.d = 1 + u8() % 31; }
        return d;
    }
};
bool mathOnly(const std::function<void()>& f) {
    try { f(); return true; } catch (const MathError&) { return false; } catch (const std::exception& e) {
        std::fprintf(stderr, "eccezione non MathError: %s\n", e.what());
        fail("eccezione inattesa");
    }
}
void sectionCase(In in) {
    std::vector<std::uint8_t> raw(in.p, in.p + in.n);
    fin::State s;
    if (fin::decode(s, raw.data(), raw.size())) {
        std::vector<std::uint8_t> b;
        fin::encode(s, b);
        fin::State again;
        if (!fin::decode(again, fin::SectionVersion, b.data(), b.size()) || !(again == s)) fail("sezione ricodificata diversa");
    }
    fin::FileData f;
    if (fin::decodeFile(raw.data(), raw.size(), f)) {
        const auto b = fin::encodeFile(f);
        fin::FileData g;
        if (!fin::decodeFile(b.data(), b.size(), g) || !(g == f)) fail("file ricodificato diverso");
    }
    // versione sbagliata: lo stato non cambia
    fin::State keep;
    keep.cst = 42;
    const fin::State before = keep;
    if (!raw.empty()) { raw[0] = 9; if (fin::decode(keep, raw.data(), raw.size()) || !(keep == before)) fail("versione sbagliata accettata"); }
}
void dateCase(In in) {
    const fin::Date a = in.date(), b = in.date();
    if (fin::validDate(a)) {
        const long n = fin::dayNumber(a);
        if (!(fin::fromDayNumber(n) == a)) fail("numero del giorno e ritorno");
        if (fin::weekday(a) != static_cast<int>(((n + 2) % 7 + 7) % 7)) fail("giorno della settimana");
        if (fin::dateText(a).size() != 16) fail("testo della data");
    }
    (void)mathOnly([&] {
        const long d = fin::daysBetween(a, b, false);
        if (d != -fin::daysBetween(b, a, false)) fail("PRD non antisimmetrico");
        const long d3 = fin::daysBetween(a, b, true);
        if (std::abs(d3 - d) > 6 + std::abs(d) / 60) fail("360 giorni lontani dai giorni reali");
    });
    const double D = static_cast<double>(in.i16()) * (in.u8() & 1 ? 1 : 37);
    (void)mathOnly([&] {
        const fin::Date r = fin::addDays(a, D, false);
        if (!fin::validDate(r) || fin::dayNumber(r) - fin::dayNumber(a) != static_cast<long>(D)) fail("d1+D");
    });
    if (mathOnly([&] { (void)fin::addDays(a, D, true); })) fail("d1+D con 360 giorni accettato");
    const bool semi = in.u8() & 1, d360 = in.u8() & 1;
    (void)mathOnly([&] {
        const fin::BondDays bd = fin::bondDays(a, b, semi, d360);
        if (bd.n < 1 || bd.a < 0 || bd.b < 0 || !(bd.d > 0) || bd.a + bd.b != bd.d) fail("giorni di Bond");
        if (fin::dayNumber(bd.prev) > fin::dayNumber(a) || fin::dayNumber(bd.next) <= fin::dayNumber(a)) fail("cedole intorno a d1");
        const auto c = fin::couponDates(a, b, semi);
        if (static_cast<int>(c.size()) != bd.n || !(c.front() == b)) fail("date delle cedole");
        for (std::size_t k = 1; k < c.size(); ++k) if (fin::dayNumber(c[k]) >= fin::dayNumber(c[k - 1])) fail("cedole non decrescenti");
    });
}
void calcCase(In in) {
    fin::State s;
    s.set.begin = in.u8() & 1; s.set.days360 = in.u8() & 1; s.set.semi = in.u8() & 1;
    for (double* v : {&s.smplN, &s.smplI, &s.smplPV, &s.cashI, &s.pm1, &s.pm2, &s.cnvN, &s.cnvI, &s.cst, &s.sel, &s.mrg, &s.daysD, &s.dprN, &s.dprI,
                      &s.dprPV, &s.dprFV, &s.dprJ, &s.dprY1, &s.rdv, &s.cpn, &s.prc, &s.yld})
        if (in.u8() & 1) *v = in.value();
    s.d1 = in.date(); s.d2 = in.date(); s.b1 = in.date(); s.b2 = in.date();
    fin::Tvm t;
    for (double* v : {&t.n, &t.i, &t.pv, &t.pmt, &t.fv, &t.py, &t.cy}) if (in.u8() & 1) *v = in.value();
    std::vector<double> cash(in.u8() % 12);
    for (double& v : cash) v = in.value();
    const int c = 1 + in.u8() % (static_cast<int>(fin::Calc::Count) - 1);
    fin::State w = s;
    fin::Tvm u = t;
    fin::Result r;
    if (!mathOnly([&] { r = fin::compute(w, u, static_cast<fin::Calc>(c), cash); })) {
        if (!(w == s)) fail("calcolo fallito ma stato cambiato");
        return;
    }
    for (const fin::Line& l : r.lines) if (!l.isDate && !std::isfinite(l.value)) fail("risultato non finito");
    (void)mathOnly([&] {
        const fin::Graph g = fin::graph(w, u, w.last, cash);
        if (g.marks.size() > 2 * (fin::MaxGraphMarks + 2)) fail("troppi segni");
        if (g.trace.size() > fin::MaxGraphMarks + 2) fail("troppe voci del TRACE");
        for (const fin::Mark& m : g.marks)
            if (!std::isfinite(m.t) || !std::isfinite(m.v) || m.t < g.xmin || m.t > g.xmax || m.v < g.ymin || m.v > g.ymax) fail("segno fuori finestra");
    });
}
void iterCase(In in) {
    fin::Tvm t;
    t.n = 1 + in.u8() % 600; t.pv = in.value(); t.pmt = in.value(); t.fv = in.value(); t.py = 1 + in.u8() % 12; t.cy = 1 + in.u8() % 12;
    const bool begin = in.u8() & 1;
    double rate = 0;
    if (mathOnly([&] { rate = fin::solve(fin::TvmVar::I, t, begin); })) {
        // Il tasso trovato rimesso nell'equazione di 7-4: residuo relativo ai termini
        // (|PV| + |α·PMT| + |β·FV|), perche' con β e α enormi i termini si annullano. Con la base
        // 1 + I%/(100·C/Y) sotto 0,01 la conversione I% -> tasso per periodo perde cifre: non si controlla.
        const double base = 1 + rate / (100.0 * t.cy);
        double i = 0;
        if (base >= 0.01 && mathOnly([&] { i = fin::periodRate(rate, t.py, t.cy); }) && 1 + i > 0 && i != 0) {
            const double l = t.n * std::log1p(i), beta = std::exp(-l), alpha = (1 + (begin ? i : 0.0)) * -std::expm1(-l) / i;
            const double f = t.pv + alpha * t.pmt + beta * t.fv;
            const double scale = std::abs(t.pv) + std::abs(alpha * t.pmt) + std::abs(beta * t.fv);
            if (std::isfinite(scale) && std::abs(f) > 1e-6 * scale) fail("I% non annulla l'equazione");
        }
    }
    std::vector<double> cash(2 + in.u8() % 10);
    for (double& v : cash) v = in.value();
    double irr = 0;
    if (mathOnly([&] { irr = fin::irr(cash); })) {
        // residuo relativo ai termini scontati (vicino a -100 % i termini sono enormi e si annullano)
        double s = 0;
        for (std::size_t k = 0; k < cash.size(); ++k) s += std::abs(cash[k]) * std::pow(1 + irr / 100, -static_cast<double>(k));
        double npv = 0;
        if (mathOnly([&] { npv = fin::npv(irr, cash); }) && std::isfinite(s) && std::abs(npv) > 1e-6 * s) fail("IRR non annulla NPV");
    }
    const fin::Date a = in.date(), b = in.date();
    const double rdv = std::abs(in.value()), cpn = std::abs(in.value()), prc = in.value();
    const bool semi = in.u8() & 1, d360 = in.u8() & 1;
    double y = 0;
    if (mathOnly([&] { y = fin::bondYield(a, b, rdv, cpn, prc, semi, d360); })) {
        fin::BondPrice p{};
        // residuo relativo ai termini del prezzo (rimborso e cedole scontati)
        double terms = std::abs(prc) + cpn;
        (void)mathOnly([&] {
            const fin::BondDays bd = fin::bondDays(a, b, semi, d360);
            const double m = semi ? 2 : 1, g = 1 + y / (100 * m), fr = bd.b / bd.d;
            terms += rdv * std::pow(g, -(bd.n - 1 + fr));
            for (int k = 1; k <= bd.n; ++k) terms += cpn / m * std::pow(g, -(k - 1 + fr));
        });
        if (mathOnly([&] { p = fin::bondPrice(a, b, rdv, cpn, y, semi, d360); }) && std::isfinite(terms) && std::abs(p.prc - prc) > 1e-6 * terms)
            fail("YLD non ridà PRC");
    }
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    In in{d + 1, n - 1};
    switch (d[0] % 4) {
    case 0: sectionCase(in); break;
    case 1: dateCase(in); break;
    case 2: calcCase(in); break;
    default: iterCase(in); break;
    }
    return 0;
}
