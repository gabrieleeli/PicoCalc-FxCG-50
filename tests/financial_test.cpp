// v1.28.0: nucleo di Financial alla parita' del capitolo 7 della fx-CG50
// (voci FN del nucleo di docs/reports/ANALISI_FONTI_v1.28.0.md §4, una voce
// un caso): calendario 365/360, Simple, Compound (TVM con BGN/END, P/Y e C/Y,
// I% iterativo), Cash Flow, Amortization, Conversion, Cost/Sel/Margin, Days,
// Depreciation, Bond, grafici e TRACE, sezione 0x010B e .pcfin v1/v2. I valori
// attesi vengono dal riferimento Python indipendente
// (tests/financial_reference.py -> financial_reference_cases.inc, confrontato
// con numpy-financial e QuantLib) e dagli esempi stampati nel manuale (§1.1).
#include "financial.hpp"
#include "expression.hpp"
#include "graph_commands.hpp"
#include "mode_codec.hpp"
#include "run_matrix.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "financial_reference_cases.inc"

using namespace fx;
using fin::Calc;
using fin::Date;

namespace {
bool near(double a, double b, double rel = 1e-12) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }
std::string thrown(const std::function<void()>& f) {
    try { f(); } catch (const std::exception& e) { return e.what(); }
    return {};
}
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
Date D(int y, int m, int d) { Date r; r.y = y; r.m = m; r.d = d; return r; }
fin::Tvm tvm(double n, double i, double pv, double pmt, double fv, double py = 12, double cy = 12) {
    fin::Tvm t;
    t.n = n; t.i = i; t.pv = pv; t.pmt = pmt; t.fv = fv; t.py = py; t.cy = cy;
    return t;
}
std::vector<double> cashOf(const FinRefCash& c) { return std::vector<double>(c.cash, c.cash + c.count); }
fin::Depr method(int m) { return static_cast<fin::Depr>(m); }

// ---------------------------------------------------------------- FN-10 sezione
void sectionRoundTrip() {
    fin::State s;
    s.set.begin = true; s.set.days360 = true; s.set.semi = true; s.set.color = fin::Color::Magenta;
    s.page = fin::Page::Bond; s.menuScreen = 1; s.last = Calc::PRC;
    s.smplN = 90; s.cashList = 7; s.pm1 = 3; s.pm2 = 9; s.cst = 1700; s.d1 = D(2026, 2, 28); s.daysD = -45;
    s.dprY1 = 9; s.b1 = D(2026, 3, 15); s.b2 = D(2031, 9, 15); s.cpn = 4.5; s.yld = 5;
    std::vector<std::uint8_t> b;
    fin::encode(s, b);
    CHECK(b[0] == fin::SectionVersion);
    fin::State t;
    CHECK(fin::decode(t, b.data(), b.size()) && t == s);
    CHECK(fin::decode(t, fin::SectionVersion, b.data(), b.size()) && t == s);
    CHECK(!fin::decode(t, 3, b.data(), b.size()));
    // ogni campo fuori dal campo isola la sezione (fuzz_modes)
    auto bad = [&](std::size_t at, std::uint8_t v) { auto c = b; c[at] = v; fin::State x; return !fin::decode(x, c.data(), c.size()); };
    CHECK(bad(1, 8));                       // flag sconosciuti
    CHECK(bad(2, 7));                       // colore
    CHECK(bad(3, 11));                      // pagina
    CHECK(bad(4, 2));                       // schermata del menu
    CHECK(bad(5, static_cast<std::uint8_t>(Calc::Count)));
    fin::State nan = s;
    nan.yld = NAN;
    std::vector<std::uint8_t> nb;
    fin::encode(nan, nb);
    CHECK(!fin::decode(t, nb.data(), nb.size()));
    fin::State def;
    fin::reset(def);
    CHECK(def.set.color == fin::Color::Blue && !def.set.begin && !def.set.days360 && !def.set.semi);   // iniziali di 7-2
}

// ---------------------------------------------------------------- FN-11 grafici
void graphWindowAuto() {
    fin::State s;
    fin::Tvm t = tvm(4, 5, -1000, 0, 1215.50625, 1, 1);
    const fin::Graph g = fin::graph(s, t, Calc::FV, {});
    CHECK(near(g.xmin, -0.5) && near(g.xmax, 4.5));
    CHECK(g.ymin < -1000 && g.ymax > 1215.50625 && g.ymin > -1000 - 2215.50625 * 0.2 && g.ymax < 1215.50625 + 2215.50625 * 0.2);
    // tutto zero: finestra simmetrica (asse sempre visibile)
    fin::State z;
    const fin::Graph g0 = fin::graph(z, tvm(0, 0, 0, 0, 0), Calc::SI, {});
    CHECK(g0.ymin < 0 && g0.ymax > 0);
    CHECK(fin::graph(z, t, Calc::EFF, {}).marks.empty() && fin::graph(z, t, Calc::PRD, {}).marks.empty() && !fin::hasGraph(Calc::COST));
}

// ---------------------------------------------------------------- Simple
void simple365() {
    for (const auto& c : kFinSimple) {
        if (c.d360) continue;
        const auto r = fin::simple(c.n, c.i, c.pv, false);
        CHECK(near(r.si, c.si) && near(r.sfv, c.sfv));
    }
}
void simple360() {
    for (const auto& c : kFinSimple) {
        if (!c.d360) continue;
        const auto r = fin::simple(c.n, c.i, c.pv, true);
        CHECK(near(r.si, c.si) && near(r.sfv, c.sfv));
    }
    CHECK(near(fin::simple(360, 10, -1000, true).si, 100));
}
void manualSimpleScreen() {
    // 7-3 (X5): SI=26.81506849 (ingressi ricostruiti n=90, I%=7.25, PV=-1500)
    CHECK(std::abs(fin::simple(90, 7.25, -1500, false).si - 26.81506849) < 5e-9);
}
void simpleGraph() {
    fin::State s;
    s.smplN = 90; s.smplI = 7.25; s.smplPV = -1500;
    const fin::Graph g = fin::graph(s, fin::Tvm{}, Calc::SI, {});
    CHECK(g.trace.size() == 3 && std::string(g.trace[0].name[0]) == "PV" && std::string(g.trace[1].name[0]) == "SI" &&
          std::string(g.trace[2].name[0]) == "SFV");
    CHECK(near(g.trace[1].value[0], 26.815068493150684, 1e-12) && near(g.trace[2].value[0], 1526.8150684931506, 1e-12));
    CHECK(g.marks.size() == 3 && g.marks[0].kind == fin::Mark::Bar && g.marks[2].kind == fin::Mark::Square);
}

// ---------------------------------------------------------------- Compound
double tvmRef(const FinRefTvm& c) {
    const fin::Tvm t = tvm(c.n, c.i, c.pv, c.pmt, c.fv, c.py, c.cy);
    return fin::solve(static_cast<fin::TvmVar>(c.unknown), t, c.begin);
}
void compoundSolveEnd() {
    int n = 0;
    for (const auto& c : kFinTvm) if (!c.begin && c.i != 0 && c.unknown != 1) { CHECK(near(tvmRef(c), c.expected, 1e-11)); ++n; }
    CHECK(n >= 5);
}
void compoundSolveBegin() {
    int n = 0;
    for (const auto& c : kFinTvm) if (c.begin && c.unknown != 1) { CHECK(near(tvmRef(c), c.expected, 1e-11)); ++n; }
    CHECK(n >= 3);
    // BGN: PMT = PMT(END)/(1+i)
    const fin::Tvm m = tvm(360, 6, 100000, 0, 0);
    CHECK(near(fin::solve(fin::TvmVar::PMT, m, true), fin::solve(fin::TvmVar::PMT, m, false) / 1.005, 1e-12));
}
void compoundZeroRate() {
    const fin::Tvm t = tvm(10, 0, 1000, -100, 0);
    CHECK(fin::solve(fin::TvmVar::FV, t, false) == 0);
    CHECK(fin::solve(fin::TvmVar::PV, tvm(10, 0, 0, -100, 0), false) == 1000);
    CHECK(fin::solve(fin::TvmVar::PMT, tvm(10, 0, 1000, 0, 0), false) == -100);
    CHECK(fin::solve(fin::TvmVar::N, tvm(0, 0, 1000, -100, 0), false) == 10);
    for (const auto& c : kFinTvm) if (c.i == 0 && c.unknown != 1) CHECK(near(tvmRef(c), c.expected, 1e-12));
}
void compoundPeriodRate() {
    CHECK(near(fin::periodRate(12, 12, 12), 0.01));
    CHECK(near(fin::periodRate(5, 1, 1), 0.05));
    CHECK(near(fin::periodRate(12, 12, 4), std::pow(1.03, 1.0 / 3) - 1));
    CHECK(near(fin::rateFromPeriod(fin::periodRate(7.5, 12, 2), 12, 2), 7.5, 1e-13));
    CHECK(starts(thrown([] { (void)fin::periodRate(5, 0, 12); }), "Argument ERROR"));
    for (const auto& c : kFinTvm) if (c.py != c.cy && c.unknown != 1) CHECK(near(tvmRef(c), c.expected, 1e-11));
}
void compoundRate() {
    for (const auto& c : kFinTvm) if (c.unknown == 1) CHECK(near(tvmRef(c), c.expected, 1e-9));
    // FN-25: Newton anche partendo lontano (tasso alto)
    const fin::Tvm hi = tvm(5, 0, -100, 0, 500, 1, 1);
    CHECK(near(fin::solve(fin::TvmVar::I, hi, false), (std::pow(5.0, 0.2) - 1) * 100, 1e-10));
}
// E3 (fuzz_financial, fase 4): la tolleranza e' relativa ai termini dell'equazione nel tasso trovato;
// con FV enorme o PV = PMT = 0 un tasso che non e' radice non si accetta piu'.
void compoundRateTolerance() {
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::I, tvm(154, 0, 0, 0, 1.78896e-305, 1, 1), false); }), "Math ERROR"));
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::I, tvm(42, 0, 0, 0, 5, 1, 7), false); }), "Math ERROR"));
    const double r = fin::solve(fin::TvmVar::I, tvm(256, 0, 1, 0, -4.65316e129, 3, 3), false);
    CHECK(near(r, (std::pow(4.65316e129, 1.0 / 256) - 1) * 300, 1e-9));
    CHECK(starts(thrown([] { (void)fin::irr({0, 0, 1e-300}); }), "Math ERROR"));
}
void compoundGraph() {
    fin::State s;
    const fin::Tvm t = tvm(3, 5, -1000, -100, 0, 1, 1);
    fin::Tvm u = t;
    u.fv = fin::solve(fin::TvmVar::FV, t, false);
    fin::Graph g = fin::graph(s, u, Calc::FV, {});
    CHECK(g.marks.size() == 4 && g.trace.size() == 4);
    CHECK(near(g.marks[0].v, -1000) && near(g.marks[1].v, -100) && near(g.marks[3].v, -100 + u.fv));
    CHECK(std::string(g.trace[0].name[1]) == "PV" && g.trace[0].count == 2 && std::string(g.trace[3].name[2]) == "FV");
    s.set.begin = true;
    g = fin::graph(s, u, Calc::FV, {});
    CHECK(near(g.marks[0].v, -1100) && near(g.marks[3].v, u.fv) && g.trace[0].count == 3);
    // n grande: al piu' MaxGraphMarks barre, l'ultimo tempo c'e'
    g = fin::graph(s, tvm(5000, 1, 1000, -10, 0), Calc::PMT, {});
    CHECK(g.marks.size() <= fin::MaxGraphMarks + 1 && near(g.marks.back().t, 5000));
}
void compoundNoSolution() {
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::N, tvm(0, 7, 1000, -1, 0), false); }), "Math ERROR"));     // log(<=0)
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::N, tvm(0, 0, 1000, 0, 0), false); }), "Math ERROR"));      // PMT=0, I%=0
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::I, tvm(10, 0, 100, 10, 100), false); }), "Math ERROR"));   // nessuna radice
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::I, tvm(0, 0, -100, 0, 110), false); }), "Argument ERROR")); // n<=0
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::PMT, tvm(10, 5, 100, 0, 0, -12, 12), false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::PY, tvm(10, 5, 100, 0, 0), false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::FV, tvm(1e5, 50, 1e90, 0, 0, 1, 1), false); }), "Math ERROR"));   // >= 1E100
}

// ---------------------------------------------------------------- Cash
void cashNpv() { for (const auto& c : kFinCash) CHECK(near(fin::npv(c.rate, cashOf(c)), c.npv, 1e-12)); }
void cashNfv() { for (const auto& c : kFinCash) CHECK(near(fin::nfv(c.rate, cashOf(c)), c.nfv, 1e-12)); }
void cashIrr() {
    for (const auto& c : kFinCash) if (!std::isnan(c.irr)) CHECK(near(fin::irr(cashOf(c)), c.irr, 1e-9));
}
void cashPbp() {
    int ok = 0, none = 0;
    for (const auto& c : kFinCash) {
        if (std::isnan(c.pbp)) { CHECK(starts(thrown([&] { (void)fin::pbp(c.rate, cashOf(c)); }), "Math ERROR")); ++none; }
        else { CHECK(near(fin::pbp(c.rate, cashOf(c)), c.pbp, 1e-12)); ++ok; }
    }
    CHECK(ok >= 3 && none >= 1);
    CHECK(fin::pbp(5, {100, -50}) == 0);                       // CF0 >= 0
    CHECK(fin::pbp(0, {-100, 50, 50}) == 2);                   // NPV2 = 0 esattamente
}
void cashGraph() {
    fin::State s;
    const std::vector<double> cash{-1000, 300, 400, 500};
    const fin::Graph g = fin::graph(s, fin::Tvm{}, Calc::NPV, cash);
    CHECK(g.marks.size() == 4 && g.trace.size() == 4 && near(g.trace[2].value[1], 400) && std::string(g.trace[2].name[1]) == "CF");
    std::vector<double> big(255, 1.0);
    big[0] = -100;
    CHECK(fin::graph(s, fin::Tvm{}, Calc::NPV, big).marks.size() == 255);
}
void cashErrors() {
    CHECK(starts(thrown([] { (void)fin::npv(5, {}); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::irr({-100}); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::npv(5, std::vector<double>(256, 1.0)); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::irr({100, 50, 60}); }), "Math ERROR"));          // nessun cambio di segno
    CHECK_NOTHROW(fin::npv(5, std::vector<double>(255, 1.0)));                            // n fino a 254
}

// E1 (fuzz_financial, fase 4): flussi denormali o di un solo segno non hanno IRR (prima un tasso qualsiasi).
void cashIrrDegenerate() {
    CHECK(starts(thrown([] { (void)fin::irr({3.78948e-321, 0, 0, 0}); }), "Math ERROR"));
    CHECK(starts(thrown([] { (void)fin::irr({0, 7.22497e-309}); }), "Math ERROR"));
    CHECK(starts(thrown([] { (void)fin::irr({-1e-320, -5e-321}); }), "Math ERROR"));
    CHECK(near(fin::irr({-1e-300, 1.1e-300}), 10, 1e-9));                              // piccoli ma validi
    CHECK(starts(thrown([] { (void)fin::solve(fin::TvmVar::I, tvm(10, 0, 1e-320, 0, -2e-320, 1, 1), false); }), "Math ERROR") ||
          near(fin::solve(fin::TvmVar::I, tvm(10, 0, 1e-320, 0, -2e-320, 1, 1), false), (std::pow(2.0, 0.1) - 1) * 100, 1e-6));
}

// ---------------------------------------------------------------- Amortization
fin::AmortResult amortRef(const FinRefAmort& c) { return fin::amortization(c.pm1, c.pm2, tvm(0, c.i, c.pv, c.pmt, 0, c.py, c.cy), c.begin); }
// Tolleranza relativa al capitale (i saldi vicini a zero accumulano gli arrotondamenti delle rate).
bool sameAmort(const fin::AmortResult& r, const FinRefAmort& c) {
    const double tol = 1e-11 * std::max(1.0, std::abs(c.pv));
    return std::abs(r.bal - c.bal) <= tol && std::abs(r.interest - c.in) <= tol && std::abs(r.principal - c.prn) <= tol &&
           std::abs(r.sumInterest - c.sin) <= tol * 360 && std::abs(r.sumPrincipal - c.sprn) <= tol * 360;
}
void amortEnd() {
    for (const auto& c : kFinAmort) if (!c.begin && c.py == c.cy && c.pv > 0) CHECK(sameAmort(amortRef(c), c));
    const fin::AmortResult r = fin::amortization(1, 1, tvm(0, 6, 100000, -599.5505251527569, 0), false);
    CHECK(near(r.interest, -500) && near(r.principal + r.interest, -599.5505251527569));    // a + b = PMT
}
void amortBegin() {
    for (const auto& c : kFinAmort) if (c.begin) CHECK(sameAmort(amortRef(c), c));
    const fin::AmortResult r = fin::amortization(1, 1, tvm(0, 6, 100000, -596.57, 0), true);
    CHECK(r.interest == 0 && r.principal == -596.57 && near(r.bal, 100000 - 596.57));   // INT1 = 0, PRN1 = PMT
}
void amortSums() {
    const auto& c = kFinAmort[2];                              // 1..360: tutto il prestito
    const fin::AmortResult r = amortRef(c);
    CHECK(std::abs(r.bal) < 1e-6 && near(r.sumPrincipal, -100000, 1e-9));
    for (const auto& k : kFinAmort) CHECK(sameAmort(amortRef(k), k));
    // risparmio: INT con il segno di PMT (7-9, alla lettera)
    const fin::AmortResult s = fin::amortization(2, 2, tvm(0, 12, -1000, -100, 0), false);
    CHECK(s.interest < 0 && near(s.interest, -11.1));                                  // BAL1 = -1000 - 110

}
void amortRateConversion() {
    for (const auto& c : kFinAmort) if (c.py != c.cy) CHECK(sameAmort(amortRef(c), c));
    const auto rows = fin::amortRows(tvm(0, 12, 1000, -100, 0, 12, 4), false, 1);
    const double i = std::pow(1.03, 1.0 / 3) - 1;                                     // I%' di 7-10
    CHECK(near(rows[0].interest, -1000 * i, 1e-12) && near(rows[0].principal, -100 + 1000 * i, 1e-12));
}
void amortGraph() {
    fin::State s;
    s.pm1 = 1; s.pm2 = 12;
    const fin::Tvm t = tvm(12, 6, 10000, -860.6642970708, 0);
    const fin::Graph g = fin::graph(s, t, Calc::BAL, {});
    CHECK(g.joined && g.marks.size() == 13 && g.trace.size() == 12);
    CHECK(near(g.trace[0].t, 1) && std::string(g.trace[0].name[1]) == "INT" && std::string(g.trace[0].name[2]) == "PRN");
    CHECK(near(g.trace[0].value[1], -50) && std::abs(g.marks.back().v) < 1e-6);
}
// E2 (fuzz_financial, fase 4): grafico con saldi oltre 1E100 -> Math ERROR, niente segni infiniti.
void amortGraphOverflow() {
    fin::State s;
    s.pm1 = 1; s.pm2 = 1;
    CHECK(starts(thrown([&] { (void)fin::graph(s, tvm(1000, 1000, 1e99, 0, 0), Calc::PRN, {}); }), "Math ERROR"));
    CHECK(fin::graph(s, tvm(12, 6, 10000, -860.6642970708, 0), Calc::PRN, {}).marks.size() == 13);
}
void amortErrors() {
    const fin::Tvm t = tvm(12, 6, 10000, -860, 0);
    for (auto pm : {std::pair<double, double>{0, 1}, {3, 2}, {1.5, 3}, {1, 10000}})
        CHECK(starts(thrown([&] { (void)fin::amortization(pm.first, pm.second, t, false); }), "Argument ERROR"));
}

// ---------------------------------------------------------------- Conversion, Cost
void conversionFormulas() {
    for (const auto& c : kFinCnv) { CHECK(near(fin::toEff(c.n, c.i), c.eff, 1e-12)); CHECK(near(fin::toApr(c.n, c.i), c.apr, 1e-12)); }
    CHECK(near(fin::toApr(4, fin::toEff(4, 12)), 12, 1e-13));
    CHECK(starts(thrown([] { (void)fin::toEff(0, 5); }), "Argument ERROR"));
}
void manualConversion() {
    // 7-12 (X3): EFF=12.550881 con n=4, I%=12 (ingressi ricostruiti)
    CHECK(std::abs(fin::toEff(4, 12) - 12.550881) < 5e-7);
}
void costFormulas() {
    for (const auto& c : kFinCost) {
        CHECK(near(fin::cost(c.a, c.b), c.cost));
        CHECK(near(fin::sell(c.a, c.b), c.sell));
        CHECK(near(fin::margin(c.a, 2000), c.margin));
    }
    CHECK(near(fin::margin(fin::cost(2000, 15), 2000), 15, 1e-13));
}
void manualCost() {
    // 7-13 (X4): Cst=1700 con Sel=2000, Mrg=15 (ingressi ricostruiti)
    CHECK(fin::cost(2000, 15) == 1700);
}

// ---------------------------------------------------------------- Days
void manualDaysDefaults() {
    fin::State s;
    CHECK(s.d1 == D(1997, 1, 1) && s.d2 == D(1997, 1, 1) && s.daysD == 1);
    CHECK_EQ_STR(fin::dateText(s.d1), "01M01D1997Y(WED)");                 // 7-14 (X9)
    CHECK_EQ_STR(fin::dateText(D(2012, 1, 1)), "01M01D2012Y(SUN)");        // 7-20 (X6)
}
void days365() {
    for (const auto& c : kFinDays) {
        CHECK(fin::daysBetween(D(c.y1, c.m1, c.d1), D(c.y2, c.m2, c.d2), false) == c.d365);
        CHECK(fin::weekday(D(c.y1, c.m1, c.d1)) == c.w1 && fin::weekday(D(c.y2, c.m2, c.d2)) == c.w2);
    }
    // numero del giorno e ritorno
    for (long n : {0L, 59L, 365L, 36524L, 72684L}) CHECK(fin::dayNumber(fin::fromDayNumber(n)) == n);
}
void daysAddSub() {
    for (const auto& c : kFinAdd) CHECK(fin::addDays(D(c.y, c.m, c.d), static_cast<double>(c.days), false) == D(c.ry, c.rm, c.rd));
    fin::State s;
    fin::Tvm t;
    s.d1 = D(1997, 1, 1); s.daysD = 30;
    const fin::Result r = fin::compute(s, t, Calc::ADD, {});
    CHECK(r.lines.size() == 1 && r.lines[0].isDate && r.lines[0].date == D(1997, 1, 31) && fin::dateText(r.lines[0].date) == "01M31D1997Y(FRI)");
    CHECK(fin::compute(s, t, Calc::SUB, {}).lines[0].date == D(1996, 12, 2));
}
void days360Rules() {
    for (const auto& c : kFinDays) CHECK(fin::daysBetween(D(c.y1, c.m1, c.d1), D(c.y2, c.m2, c.d2), true) == c.d360);
    CHECK(fin::days360(D(2024, 2, 29), D(2025, 2, 28)) == 360);           // regola 1
    CHECK(fin::days360(D(2023, 2, 28), D(2023, 3, 31)) == 30);            // regole 2 e 3
    CHECK(fin::days360(D(2023, 1, 30), D(2023, 3, 31)) == 60);            // regola 3
    CHECK(fin::days360(D(2023, 1, 31), D(2023, 2, 15)) == 15);            // regola 4
    CHECK(fin::days360(D(2023, 1, 15), D(2023, 3, 31)) == 76);            // d2 31 con d1 < 30
}
void days360AddRefused() {
    CHECK(starts(thrown([] { (void)fin::addDays(D(2026, 1, 1), 10, true); }), "Argument ERROR"));
    fin::State s;
    fin::Tvm t;
    s.set.days360 = true;
    CHECK(starts(thrown([&] { (void)fin::compute(s, t, Calc::SUB, {}); }), "Argument ERROR") && s.last == Calc::None);
}
void daysRange() {
    CHECK(fin::daysBetween(D(1901, 1, 1), D(2099, 12, 31), false) == 72683);
    CHECK(starts(thrown([] { (void)fin::daysBetween(D(1900, 12, 31), D(2000, 1, 1), false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::daysBetween(D(2000, 1, 1), D(2100, 1, 1), false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::daysBetween(D(2021, 2, 29), D(2021, 3, 1), false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::addDays(D(2099, 12, 31), 1, false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::addDays(D(2000, 1, 1), 1.5, false); }), "Argument ERROR"));
}

// ---------------------------------------------------------------- Depreciation
bool sameTable(const FinRefDepr& c) {
    const auto rows = fin::depreciationTable(method(c.method), c.n, c.i, c.pv, c.fv, c.y1);
    if (static_cast<int>(rows.size()) != c.rows) return false;
    for (int j = 0; j < c.rows; ++j)
        if (!near(rows[static_cast<std::size_t>(j)].amount, c.amount[j], 1e-12) || !near(rows[static_cast<std::size_t>(j)].rdv, c.rdv[j], 1e-11)) return false;
    return true;
}
void deprMethod(int m) {
    int n = 0;
    for (const auto& c : kFinDepr) if (c.method == m) { CHECK(sameTable(c)); ++n; }
    CHECK(n >= 2);
}
void deprSl() {
    deprMethod(0);
    CHECK(near(fin::depreciation(fin::Depr::SL, 5, 0, 12000, 0, 3, 12), 2400));
}
void deprFp() {
    deprMethod(1);
    CHECK(near(fin::depreciation(fin::Depr::FP, 5, 25, 12000, 0, 2, 12), 2250));      // (9000 + 0) * 25%
}
void deprFpRate() {
    for (const auto& c : kFinFpRate) CHECK(near(fin::fpRate(c.n, c.pv, c.fv), c.rate, 1e-12));
    // con il tasso di FP il valore residuo dopo n anni e' FV (RDV_n = 0)
    const double r = fin::fpRate(5, 12000, 1000);
    CHECK(std::abs(fin::depreciationTable(fin::Depr::FP, 5, r, 12000, 1000, 12).back().rdv) < 1e-9);
    fin::State s;
    fin::Tvm t;
    s.dprN = 5; s.dprPV = 12000; s.dprFV = 1000;
    fin::compute(s, t, Calc::FPI, {});
    CHECK(near(s.dprI, r));                                   // il risultato va nel campo I%
    CHECK(starts(thrown([] { (void)fin::fpRate(5, 0, 10); }), "Argument ERROR"));
}
void deprSyd() { deprMethod(2); }
void manualDepreciationSyd() {
    // 7-16/7-17 (X2): n=5, I%=25, PV=12000, FV=0, j=1, Y-1=12: SYD=4000; tabella 4000/3200/2400/1600, RDV 8000/4800/2400/800
    fin::State s;
    fin::Tvm t;
    const fin::Result r = fin::compute(s, t, Calc::SYD, {});
    CHECK(r.lines.size() == 1 && r.lines[0].name == "SYD" && r.lines[0].value == 4000);
    const auto rows = fin::depreciationTable(fin::Depr::SYD, 5, 25, 12000, 0, 12);
    const double am[] = {4000, 3200, 2400, 1600}, rdv[] = {8000, 4800, 2400, 800};
    for (int j = 0; j < 4; ++j) CHECK(near(rows[static_cast<std::size_t>(j)].amount, am[j], 1e-12) && near(rows[static_cast<std::size_t>(j)].rdv, rdv[j], 1e-12));
}
void deprDb() {
    deprMethod(3);
    CHECK(near(fin::depreciation(fin::Depr::DB, 5, 200, 10000, 0, 1, 12), 4000));    // 200%/5 = 40%
}
void deprExtraYear() {
    CHECK(fin::depreciationTable(fin::Depr::SL, 5, 0, 1000, 0, 12).size() == 5);
    CHECK(fin::depreciationTable(fin::Depr::SL, 5, 0, 1000, 0, 7).size() == 6);
    const auto sl = fin::depreciationTable(fin::Depr::SL, 5, 0, 1200, 0, 3);
    CHECK(near(sl[0].amount, 60) && near(sl[5].amount, 180) && std::abs(sl[5].rdv) < 1e-12);
    const auto fp = fin::depreciationTable(fin::Depr::FP, 4, 30, 1000, 100, 6);
    CHECK(fp[4].rdv == 0 && near(fp[4].amount, fp[3].rdv));                          // FP_n+1 = RDV_n
}
void deprGraph() {
    fin::State s;
    s.dprY1 = 12;
    const fin::Graph g = fin::graph(s, fin::Tvm{}, Calc::SYD, {});
    CHECK(g.marks.size() == 10 && g.trace.size() == 5);
    CHECK(g.marks[0].kind == fin::Mark::Bar && near(g.marks[0].v, 8000) && g.marks[1].kind == fin::Mark::Square && near(g.marks[1].v, 4000));
    CHECK(std::string(g.trace[0].name[1]) == "SYD" && std::string(g.trace[0].name[2]) == "RDV" && near(g.trace[4].value[1], 800));
}
void deprErrors() {
    for (double n : {0.0, 1.5, 100.0}) CHECK(starts(thrown([&] { (void)fin::depreciationTable(fin::Depr::SL, n, 0, 1000, 0, 12); }), "Argument ERROR"));
    for (double y : {0.0, 13.0, 6.5}) CHECK(starts(thrown([&] { (void)fin::depreciationTable(fin::Depr::SL, 5, 0, 1000, 0, y); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::depreciation(fin::Depr::SL, 5, 0, 1000, 0, 6, 12); }), "Argument ERROR"));   // j = n+1 con Y-1 = 12
    CHECK_NOTHROW(fin::depreciation(fin::Depr::SL, 5, 0, 1000, 0, 6, 11));
    CHECK(starts(thrown([] { (void)fin::depreciation(fin::Depr::SL, 5, 0, 1000, 0, 0, 12); }), "Argument ERROR"));
}

// ---------------------------------------------------------------- Bond
Date d1Of(const FinRefBond& c) { return D(c.y1, c.m1, c.d1); }
Date d2Of(const FinRefBond& c) { return D(c.y2, c.m2, c.d2); }
void bondCouponDates() {
    const auto c = fin::couponDates(D(2024, 2, 10), D(2034, 8, 31), true);
    CHECK(c.size() == 22 && c[0] == D(2034, 8, 31) && c[1] == D(2034, 2, 28) && c[2] == D(2033, 8, 31) && c.back() == D(2024, 2, 29));   // fine mese
    CHECK(fin::bondDays(D(2024, 2, 10), D(2034, 8, 31), true, false).prev == D(2023, 8, 31));
    const auto d = fin::couponDates(D(2026, 3, 15), D(2031, 9, 15), true);
    CHECK(d.size() == 11 && d.back() == D(2026, 9, 15));
    const fin::BondDays b = fin::bondDays(D(2026, 5, 31), D(2027, 8, 30), true, false);
    CHECK(b.prev == D(2026, 2, 28) && b.next == D(2026, 8, 30));                      // giorno 30 ridotto a febbraio
}
void bondDays365() {
    for (const auto& c : kFinBond) {
        if (c.d360) continue;
        const fin::BondDays b = fin::bondDays(d1Of(c), d2Of(c), c.semi, false);
        CHECK(b.prd == c.prd && b.n == c.n && b.a == c.a && b.b == c.b && b.d == c.d);
    }
}
void bondDays360() {
    for (const auto& c : kFinBond) {
        if (!c.d360) continue;
        const fin::BondDays b = fin::bondDays(d1Of(c), d2Of(c), c.semi, true);
        CHECK(b.prd == c.prd && b.n == c.n && b.a == c.a && b.b == c.b && b.d == c.d && (b.d == 180 || b.d == 360));
    }
}
bool samePrice(const FinRefBond& c) {
    const fin::BondPrice p = fin::bondPrice(d1Of(c), d2Of(c), c.rdv, c.cpn, c.yld, c.semi, c.d360);
    return near(p.prc, c.prc, 1e-12) && near(p.accrued, c.acc, 1e-12) && near(p.cst, c.cst, 1e-12);
}
void bondPriceShort() {
    int n = 0;
    for (const auto& c : kFinBond) if (c.n == 1) { CHECK(samePrice(c)); ++n; }
    CHECK(n >= 2);
}
void bondPriceLong() {
    int n = 0;
    for (const auto& c : kFinBond) if (c.n > 1) { CHECK(samePrice(c)); ++n; }
    CHECK(n >= 5);
}
void bondAccrued() {
    const fin::BondPrice p = fin::bondPrice(D(2026, 3, 15), D(2031, 9, 15), 100, 4.5, 5, true, false);
    const fin::BondDays b = fin::bondDays(D(2026, 3, 15), D(2031, 9, 15), true, false);
    CHECK(near(p.accrued, -b.a / b.d * 2.25) && near(p.cst, p.prc + p.accrued));
    fin::State s;
    fin::Tvm t;
    s.b1 = D(2026, 3, 15); s.b2 = D(2031, 9, 15); s.rdv = 100; s.cpn = 4.5; s.yld = 5; s.set.semi = true;
    const fin::Result r = fin::compute(s, t, Calc::PRC, {});
    CHECK(r.lines.size() == 3 && r.lines[0].name == "PRC" && r.lines[1].name == "INT" && r.lines[2].name == "CST" && near(s.prc, p.prc));
}
void bondYield() {
    for (const auto& c : kFinBond) CHECK(near(fin::bondYield(d1Of(c), d2Of(c), c.rdv, c.cpn, c.prc, c.semi, c.d360), c.yld, 1e-9));
    fin::State s;
    fin::Tvm t;
    s.b1 = D(2026, 3, 15); s.b2 = D(2031, 9, 15); s.rdv = 100; s.cpn = 4.5; s.prc = -97.5;
    fin::compute(s, t, Calc::YLD, {});
    CHECK(near(fin::bondPrice(s.b1, s.b2, 100, 4.5, s.yld, false, false).prc, -97.5, 1e-10));
}
void manualBondMemo() {
    // 7-19/7-20 (X6, X7): PRD=1095, N=3, A=0, B=365, D=365 (Annual, 365); EXE: CPD=01M01D2012Y(SUN); INT=0, CST=PRC
    const fin::BondDays b = fin::bondDays(D(2009, 1, 1), D(2012, 1, 1), false, false);
    CHECK(b.prd == 1095 && b.n == 3 && b.a == 0 && b.b == 365 && b.d == 365);
    const auto cpd = fin::couponDates(D(2009, 1, 1), D(2012, 1, 1), false);
    CHECK(cpd.size() == 3 && fin::dateText(cpd[0]) == "01M01D2012Y(SUN)");
    const fin::BondPrice p = fin::bondPrice(D(2009, 1, 1), D(2012, 1, 1), 100, 3, 2.456148579, false, false);
    CHECK(p.accrued == 0 && p.cst == p.prc && std::abs(p.prc - -101.5545715) < 5e-8);
}
void bondGraph() {
    fin::State s;
    s.b1 = D(2009, 1, 1); s.b2 = D(2012, 1, 1); s.rdv = 100; s.cpn = 3; s.yld = 2.456148579;
    const fin::Graph g = fin::graph(s, fin::Tvm{}, Calc::PRC, {});
    CHECK(g.marks.size() == 4 && g.trace.size() == 4);
    CHECK(g.marks[0].kind == fin::Mark::Bar && g.marks[0].v < 0 && g.marks[1].kind == fin::Mark::Square && near(g.marks[3].v, 103));
    CHECK(g.trace[3].dateItem && g.trace[3].date == D(2012, 1, 1) && std::string(g.trace[3].name[1]) == "RDV");
}
void bondErrors() {
    CHECK(starts(thrown([] { (void)fin::bondDays(D(1901, 12, 31), D(2000, 1, 1), false, false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::bondDays(D(2000, 1, 1), D(2098, 1, 1), false, false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::bondDays(D(2000, 1, 1), D(2000, 1, 1), false, false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::bondPrice(D(2000, 1, 1), D(2001, 1, 1), -1, 3, 4, false, false); }), "Argument ERROR"));
    CHECK(starts(thrown([] { (void)fin::bondYield(D(2000, 1, 1), D(2005, 1, 1), 100, 3, 50, false, false); }), "Math ERROR"));   // PRC positivo
}

// ---------------------------------------------------------------- FN-101/102 file e sezione v1
std::vector<std::uint8_t> sectionV1(bool begin, const std::vector<double>& cash, double day1 = 29) {
    std::vector<std::uint8_t> b;
    codec::Writer w{b};
    w.u8(1);
    w.u8(begin ? 1 : 0);
    for (double v : {120.0, 7.0, -1000.0, 5.0, 1.0, 12.0, 4.0, 12.0}) w.f64(v);
    for (double v : {2.0, day1, 2024.0, 12.0, 31.0, 2026.0}) w.f64(v);
    w.u16(static_cast<std::uint16_t>(cash.size()));
    for (double v : cash) w.f64(v);
    return b;
}
void sectionV1V2() {
    const auto v1 = sectionV1(true, {-1000, 300, 400, 500});
    fin::State s;
    CHECK(fin::decode(s, 1, v1.data(), v1.size()));
    CHECK(s.set.begin && s.smplN == 120 && s.cashI == 5 && s.pm2 == 12 && s.cnvN == 4 && s.d1 == D(2024, 2, 29) && s.d2 == D(2026, 12, 31));
    CHECK((s.pendingCash == std::vector<double>{-1000, 300, 400, 500}) && s.cashList == 1);
    CHECK(!fin::decode(s, 2, v1.data(), v1.size()));                                  // versione dell'intestazione diversa dal byte
    // data impossibile della v1: resta quella iniziale
    const auto bad = sectionV1(false, {}, 30);
    fin::State t;
    CHECK(fin::decode(t, bad.data(), bad.size()) && t.pendingCash.empty() && t.d1 == D(1997, 1, 1) && t.d2 == D(2026, 12, 31));
    std::vector<std::uint8_t> v2;
    fin::encode(s, v2);
    fin::State u;
    CHECK(fin::decode(u, 2, v2.data(), v2.size()) && u == s);
}
void fileV1V2() {
    // .pcfin v1: blob della sezione v1 + sette variabili TVM
    std::vector<std::uint8_t> f;
    codec::Writer w{f};
    w.blob(sectionV1(false, {-100, 60, 60}));
    for (double v : {360.0, 6.0, 100000.0, -599.55, 0.0, 12.0, 12.0}) w.f64(v);
    fin::FileData d;
    CHECK(fin::decodeFile(f.data(), f.size(), d) && d.tvm.n == 360 && d.tvm.pmt == -599.55 && d.state.pendingCash.size() == 3);
    const auto v2 = fin::encodeFile(d);
    fin::FileData e;
    CHECK(fin::decodeFile(v2.data(), v2.size(), e) && e == d);
    auto newer = v2;
    newer[4] = 3;                                                                      // primo byte della sezione: versione 3
    CHECK(!fin::decodeFile(newer.data(), newer.size(), e));
    fin::FileData badPy = d;
    badPy.tvm.py = 0;
    const auto bp = fin::encodeFile(badPy);
    CHECK(!fin::decodeFile(bp.data(), bp.size(), e));
}
// ---------------------------------------------------------------- FN-88…FN-95 funzioni di Run-Matrix
double num(Workspace& w, const std::string& t) { runCalculation(w, t); return w.history.back().value.real(); }
std::string failText(Workspace& w, const std::string& t) {
    try { runCalculation(w, t); } catch (const std::exception& e) { return e.what(); }
    return "(nessun errore)";
}
void manualSimpleFunctions() {
    Workspace w;
    CHECK(num(w, "smpl_si(730,5,300)") == -30);                                       // 7-20 (X1)
    CHECK(num(w, "smpl_sfv(730,5,300)") == -330);
}
void functionsDateMode() {
    Workspace w;
    w.financial.set.days360 = true;
    CHECK(near(num(w, "smpl_si(360,10,-1000)"), 100));
    CHECK(num(w, "days_prd(1,31,2023,3,31,2023)") == 60);
    w.financial.set.days360 = false;
    CHECK(near(num(w, "smpl_si(360,10,-1000)"), 100 * 360.0 / 365));
    CHECK(num(w, "days_prd(1,31,2023,3,31,2023)") == 59);
}
void functionsCompoundStore() {
    Workspace w;
    const double fv = num(w, "cmpd_fv(12,5,-1000,0)");                               // P/Y e C/Y omessi: 12
    CHECK(near(fv, 1000 * std::pow(1 + 5.0 / 1200, 12), 1e-12));
    const ModeVariables& m = w.modeVars;
    CHECK(m.tvmN == 12 && m.tvmI == 5 && m.tvmPV == -1000 && m.tvmPMT == 0 && m.tvmFV == fv && m.tvmPY == 12 && m.tvmCY == 12);
    CHECK(near(num(w, "cmpd_i(10,-100,0,162.8894627,1,1)"), 5, 1e-8) && w.modeVars.tvmPY == 1 && w.modeVars.tvmI == w.history.back().value.real());
    w.financial.set.begin = true;                                                    // Payment del SET UP
    CHECK(near(num(w, "cmpd_pmt(360,6,100000,0)"), fin::solve(fin::TvmVar::PMT, tvm(360, 6, 100000, 0, 0), true), 1e-12));
    const double before = w.modeVars.tvmN;
    (void)num(w, "amt_bal(1,12,6,100000,-599.55,12,12)");                             // le altre funzioni non salvano
    CHECK(w.modeVars.tvmN == before);
    CHECK(starts(failText(w, "cmpd_fv(12,5,-1000,0,12)"), "Argument ERROR"));        // P/Y senza C/Y
}
void functionsCash() {
    Workspace w;
    CHECK(near(num(w, "cash_npv(10,{-1000,300,400,500})"), -1000 + 300 / 1.1 + 400 / 1.21 + 500 / 1.331, 1e-12));
    runCalculation(w, "{-1000,300,400,500}->List 2");
    CHECK(near(num(w, "cash_irr(List 2)"), kFinCash[0].irr, 1e-9));
    CHECK(near(num(w, "cash_pbp(5,List 2)"), kFinCash[1].pbp, 1e-12) && near(num(w, "cash_nfv(5,List 2)"), kFinCash[1].nfv, 1e-12));
}
void functionsAmortization() {
    Workspace w;
    CHECK(near(num(w, "amt_int(1,1,6,100000,-599.5505251527569,12,12)"), -500, 1e-9));
    w.financial.set.begin = true;
    CHECK(num(w, "amt_int(1,1,6,100000,-596.57,12,12)") == 0);                         // BGN: INT1 = 0
    CHECK(near(num(w, "amt_sprn(5,9,6,100000,-596.5676867191611,12,12)"), kFinAmort[4].sprn, 1e-9));
}
void functionsOthers() {
    Workspace w;
    CHECK(near(num(w, "cnvt_eff(4,12)"), 12.550881, 1e-6) && near(num(w, "cnvt_apr(4,12.550881)"), 12, 1e-6));
    CHECK(num(w, "fin_cost(2000,15)") == 1700 && near(num(w, "fin_sell(1700,15)"), 2000, 1e-12) && near(num(w, "fin_margin(1700,2000)"), 15, 1e-12));
    CHECK(num(w, "days_prd(1,1,1901,12,31,2099)") == 72683);                          // campo 1901-2099 (7-14)
    CHECK(starts(failText(w, "days_prd(2,30,2021,3,1,2021)"), "Argument ERROR"));
    CHECK(starts(failText(w, "fin_sell(10,100)"), "Math ERROR"));
}
void functionsBond() {
    Workspace w;
    runCalculation(w, "bond_prc(1,1,2009,1,1,2012,100,3,2.456148579)");
    const CalcValue& l = w.matrices.listAns;
    CHECK(l.type == ValueType::List && l.re.size() == 3 && std::abs(l.re[0] - -101.5545715) < 5e-8 && l.re[1] == 0 && l.re[2] == l.re[0]);
    CHECK(near(num(w, "bond_yld(1,1,2009,1,1,2012,100,3,-101.55457149295282)"), 2.456148579, 1e-9));
    w.financial.set.semi = true;                                                     // Periods/YR. del SET UP
    runCalculation(w, "bond_prc(3,15,2026,9,15,2031,100,4.5,5)");
    CHECK(near(w.matrices.listAns.re[0], fin::bondPrice(D(2026, 3, 15), D(2031, 9, 15), 100, 4.5, 5, true, false).prc, 1e-12));
    CHECK(starts(failText(w, "bond_prc(1,1,2009,1,1,2012,100,3)"), "Argument ERROR"));
}
void setupCommands() {
    Workspace w;
    for (const char* c : {"DateMode360", "PmtBgn", "PeriodsSemi"}) { CHECK(graphcmd::isCommand(c) && !graphcmd::opensGraph(c)); runCalculation(w, c); }
    CHECK(w.financial.set.days360 && w.financial.set.begin && w.financial.set.semi);
    for (const char* c : {"DateMode365", "PmtEnd", "PeriodsAnnual"}) runCalculation(w, c);
    CHECK(!w.financial.set.days360 && !w.financial.set.begin && !w.financial.set.semi);
    CHECK(starts(failText(w, "PmtBgn 1"), "Syntax ERROR") && !w.financial.set.begin);
    CHECK(w.history.back().command);
}
} // namespace

int main() {
    sectionRoundTrip();
    graphWindowAuto();
    simple365();
    simple360();
    manualSimpleScreen();
    simpleGraph();
    compoundSolveEnd();
    compoundSolveBegin();
    compoundZeroRate();
    compoundPeriodRate();
    compoundRate();
    compoundRateTolerance();
    compoundGraph();
    compoundNoSolution();
    cashNpv();
    cashNfv();
    cashIrr();
    cashPbp();
    cashGraph();
    cashErrors();
    cashIrrDegenerate();
    amortEnd();
    amortBegin();
    amortSums();
    amortRateConversion();
    amortGraph();
    amortErrors();
    amortGraphOverflow();
    conversionFormulas();
    manualConversion();
    costFormulas();
    manualCost();
    manualDaysDefaults();
    days365();
    daysAddSub();
    days360Rules();
    days360AddRefused();
    daysRange();
    deprSl();
    deprFp();
    deprFpRate();
    deprSyd();
    manualDepreciationSyd();
    deprDb();
    deprExtraYear();
    deprGraph();
    deprErrors();
    bondCouponDates();
    bondDays365();
    bondDays360();
    bondPriceShort();
    bondPriceLong();
    bondAccrued();
    bondYield();
    manualBondMemo();
    bondGraph();
    bondErrors();
    sectionV1V2();
    fileV1V2();
    manualSimpleFunctions();
    functionsDateMode();
    functionsCompoundStore();
    functionsCash();
    functionsAmortization();
    functionsOthers();
    functionsBond();
    setupCommands();
    return testutil::finish("financial_test");
}
