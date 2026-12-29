// v1.32.0: motore numerico delle distribuzioni (dist_math.hpp, entrambe le schede)
// contro i riferimenti di tools/dist_reference.py (mpmath e scipy), i difetti N1-N7
// di docs/reports/ANALISI_FONTI_v1.32.0.md nelle funzioni che li avevano
// (statistics.hpp, calc_library.hpp), quantili come inversi delle code, casi
// degeneri e parametri enormi sempre finiti.
#include "calc_library.hpp"
#include "dist_math.hpp"
#include "expression.hpp"
#include "statistics.hpp"
#include "test_util.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace fx;
using distmath::Tails;

namespace {
struct Ref { const char* name; double a[4]; double lower, upper, point; };
const Ref kRefs[] = {
#include "fixtures/dist_reference.inc"
};
constexpr double kInf = std::numeric_limits<double>::infinity();
bool close(double got, double want, double tol, const Ref& r, const char* what) {
    if (want < 0) return true;                                  // non calcolato
    const bool ok = std::abs(got - want) <= tol * std::abs(want) + 1e-307;
    if (!ok) std::fprintf(stderr, "  %s(%g, %g, %g, %g) %s: %.17g atteso %.17g\n", r.name, r.a[0], r.a[1], r.a[2], r.a[3], what, got, want);
    return ok;
}
// Ogni valore con l'errore relativo, anche nelle code piu' piccole.
void references() {
    int n = 0;
    for (const Ref& r : kRefs) {
        Tails t; double p = 0;
        const double* a = r.a;
        const std::string name = r.name;
        if (name == "normal") { t = distmath::normalTails(a[0]); p = calclib::normPD(a[0], 1, 0); }
        else if (name == "student") { t = distmath::studentTails(a[0], a[1]); p = distmath::studentPdf(a[0], a[1]); }
        else if (name == "chi2") { t = distmath::chiTails(a[0], a[1]); p = distmath::chiPdf(a[0], a[1]); }
        else if (name == "fisher") { t = distmath::fTails(a[0], a[1], a[2]); p = distmath::fPdf(a[0], a[1], a[2]); }
        else if (name == "binomial") { t = distmath::binomialTails(a[0], a[1], a[2]); p = distmath::binomialTerm(a[0], a[1], a[2], 1 - a[2]); }
        else if (name == "poisson") { t = distmath::poissonTails(a[0], a[1]); p = distmath::poissonTerm(a[0], a[1]); }
        else if (name == "geometric") { t = distmath::geometricTails(a[0], a[1]); p = calclib::geoPD(a[0], a[1]); }
        else { t = r.lower < 0 ? Tails{} : distmath::hypergeometricTails(a[0], a[1], a[2], a[3]); p = distmath::hypergeometricTerm(a[0], a[1], a[2], a[3]); }
        CHECK(close(t.lower, r.lower, 1e-11, r, "P(X<=x)"));
        CHECK(close(t.upper, r.upper, 1e-11, r, "P(X>x)"));
        CHECK(close(p, r.point, 1e-11, r, "punto"));
        ++n;
    }
    CHECK(n >= 70);
}
// I difetti misurati nella fase 1, dalle stesse funzioni di Run-Matrix e Statistics.
void defects() {
    // N1: chi^2 con df grandi (0.4216 e 0.1728 fino alla v1.31.0)
    CHECK_NEAR(calclib::chiCD(0, 1e6, 1e6), 0.5001880631966055, 1e-12);
    CHECK_NEAR(stats::chiSquareCd(0, 1e7, 1e7), 0.5000594708039379, 1e-12);
    CHECK_NEAR(calclib::chiCD(0, 1e5, 1e5), 0.5005947081047933, 1e-12);
    // N2: code alte con Upper infinito
    CHECK_NEAR(calclib::normCD(8, kInf, 1, 0) / 6.220960574271785e-16, 1, 1e-12);
    CHECK_NEAR(calclib::normCD(10, 1e99, 1, 0) / 7.619853024160527e-24, 1, 1e-12);
    CHECK_NEAR(calclib::chiCD(100, kInf, 5) / 5.285148360943217e-20, 1, 1e-11);
    CHECK_NEAR(calclib::tCD(100, kInf, 30) / 9.923058983635066e-40, 1, 1e-11);
    CHECK_NEAR(calclib::fCD(1000, kInf, 5, 20) / 2.8426513218747893e-23, 1, 1e-11);
    CHECK_NEAR(calclib::probR(10) / 7.619853024160527e-24, 1, 1e-12);
    // N3: Poisson oltre 1E6
    CHECK(stats::poissonCd(1e99, 5) == 1 && calclib::poissonCD(kInf, 5) == 1);
    // N4 (A2 della v1.13.1): HypergeoPD e BinomialPD con argomenti grandi
    CHECK_NEAR(calclib::hypergeoPD(5e8, 1e9, 1e9, 2e9) / 3.5682482309674e-5, 1, 1e-12);
    CHECK_NEAR(calclib::binomialPD(5e8, 1e9, 0.5) / 2.52313252138944e-5, 1, 1e-12);
    // N5, N6: t con df enormi, F con due milioni di gradi
    CHECK_NEAR(calclib::tCD(-1, 1, 1e10), 0.6826894921128888, 1e-13);
    CHECK_NEAR(calclib::fCD(0, 1, 2e6, 2e6), 0.5, 1e-13);
    // N7: inverse con aree minuscole
    CHECK_NEAR(calclib::invTCD(1e-12, 5) / 393.95695957760377, 1, 1e-12);
    CHECK_NEAR(calclib::invChiCD(1e-12, 5) / 65.238636213367845, 1, 1e-12);
    CHECK_NEAR(calclib::invFCD(1e-12, 3, 10) / 1018.2155264543962, 1, 1e-12);
    CHECK_NEAR(calclib::invNormCD(1, 1e-20, 1, 0), 9.262340089798409, 1e-13);
    CHECK_NEAR(calclib::invNormCD(-1, 1e-300, 1, 0), -37.0471, 1e-4);
    CHECK(calclib::invBinomialCD(1e-15, 100, 0.5) == 13);       // prima un'area sotto 1E-10 dava sempre 0
    CHECK(calclib::invPoissonCD(1e-20, 100) == 23);
}
// Il quantile e' l'inverso delle code, dalle due parti.
void quantiles() {
    bool ok = true;
    for (double p : {1e-250, 1e-100, 1e-12, 0.001, 0.05, 0.3, 0.5}) {
        for (int side = 0; side < 2; ++side) {
            const Tails want = side ? Tails{1 - p, p} : Tails{p, 1 - p};
            auto check = [&](const char* n, double x, const Tails& got) {
                const double v = side ? got.upper : got.lower;
                const bool good = std::isfinite(x) && std::abs(v / p - 1) < 2e-8;   // con df = 1E12 l'ultima cifra di x vale 3E-9
                if (!good) std::fprintf(stderr, "  %s p=%g lato %d: x=%.17g p=%.17g\n", n, p, side, x, v);
                ok = ok && good;
            };
            double x = distmath::normalQuantile(want); check("normal", x, distmath::normalTails(x));
            for (double df : {0.5, 1.0, 5.0, 300.0, 1e6}) {
                if (df < 1 && p < 1e-100) continue;             // x oltre il double
                x = distmath::studentQuantile(want, df); check("t", x, distmath::studentTails(x, df));
            }
            for (double df : {1.0, 2.0, 5.0, 300.0, 1e6, 1e12}) {
                if (df < 2 && p < 1e-150 && !side) continue;    // x sotto il minimo del double
                x = distmath::chiQuantile(want, df); check("chi", x, distmath::chiTails(x, df));
            }
            for (double d : {2.0, 7.0, 2e6}) {
                if (p < 1e-100) continue;
                x = distmath::fQuantile(want, d, 5); check("f", x, distmath::fTails(x, d, 5));
                x = distmath::fQuantile(want, 3, d); check("f2", x, distmath::fTails(x, 3, d));
            }
        }
    }
    CHECK(ok);
    CHECK(distmath::normalQuantile({0.5, 0.5}) == 0 && distmath::studentQuantile({0.5, 0.5}, 7) == 0);
    CHECK_NEAR(distmath::normalQuantile({0.8, 0.2}), 0.8416212335729143, 1e-15);
}
// Discrete: il piu' piccolo x con P(X <= x) >= p, confronto con la ricerca diretta.
void discreteQuantiles() {
    bool ok = true;
    for (double n : {1.0, 5.0, 40.0}) for (double q : {0.02, 0.5, 0.9}) for (double p : {1e-9, 0.1, 0.5, 0.8, 0.99999}) {
        double x = 0;
        while (x < n && distmath::binomialTails(x, n, q).lower < p * (1 - 1e-10)) ++x;
        ok = ok && distmath::discreteQuantile([&](double k) { return distmath::binomialTails(k, n, q); }, p, 0, n) == x;
        double y = 0;
        while (distmath::poissonTails(y, n).lower < p * (1 - 1e-10)) ++y;
        ok = ok && distmath::discreteQuantile([&](double k) { return distmath::poissonTails(k, n); }, p, 0, 1e6) == y;
    }
    CHECK(ok);
}
// Casi degeneri e parametri enormi: valori in [0, 1], complementari, mai NaN.
void robust() {
    bool ok = true;
    auto fine = [&](const char* n, const Tails& t, double a, double b, double c) {
        const bool good = t.lower >= 0 && t.lower <= 1 && t.upper >= 0 && t.upper <= 1 && std::abs(t.lower + t.upper - 1) < 1e-9;
        if (!good) std::fprintf(stderr, "  %s(%g, %g, %g): %g %g\n", n, a, b, c, t.lower, t.upper);
        ok = ok && good;
    };
    const double v[] = {5e-324, 1e-300, 1e-12, 0.5, 1, 7, 999, 1000, 1001, 1e6, 1e15, 1e100, 1e300};
    for (double a : v) for (double x : v) {
        fine("chi", distmath::chiTails(x, a), x, a, 0);
        fine("t", distmath::studentTails(x, a), x, a, 0); fine("t", distmath::studentTails(-3.75, a), -3.75, a, 0);
        fine("poisson", distmath::poissonTails(std::floor(x), a), x, a, 0);
        for (double b : v) fine("f", distmath::fTails(x, a, b), x, a, b);
        CHECK(!std::isnan(distmath::studentPdf(x, a)) && !std::isnan(distmath::poissonTerm(x, a)));
        CHECK(!std::isnan(distmath::chiPdf(x, a)));                               // trovato da fuzz_dist: infinito per zero
        for (double b : v) CHECK(!std::isnan(distmath::fPdf(x, a, b)));
    }
    for (double n : {0.0, 1.0, 1000.0, 1e6}) for (double p : {0.0, 1e-300, 1e-6, 0.5, 1 - 1e-12, 1.0}) for (double x : {-1.0, 0.0, 1.0, 500.0, 1e6})
        fine("binomial", distmath::binomialTails(x, n, p), x, n, p);
    CHECK(ok);
    CHECK(distmath::binomialTerm(0, 5, 0, 1) == 1 && distmath::binomialTerm(5, 5, 1, 0) == 1 && distmath::binomialTerm(1, 5, 0, 1) == 0);
    CHECK_NEAR(distmath::log1pmx(1e-8), -4.99999996666667e-17, 1e-30);
    CHECK_NEAR(distmath::log1pmx(0.39999), std::log1p(0.39999) - 0.39999, 1e-15);
    CHECK(distmath::hypergeometricTerm(0, 0, 0, 5) == 1 && distmath::hypergeometricTerm(3, 5, 3, 5) == 1);
    // Tempo: nessuna somma lunga (sul PC pochi microsecondi l'una).
    const auto t0 = std::chrono::steady_clock::now();
    double s = 0;
    for (int i = 0; i < 200; ++i) s += distmath::binomialTails(500000 + i, 1e6, 0.5).lower + distmath::chiTails(1e15, 1e15 + i).upper;
    const std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - t0;
    CHECK(s > 0 && ms.count() < 500);
}
} // namespace

int main() {
    references();
    defects();
    quantiles();
    discreteQuantiles();
    robust();
    return testutil::finish("dist_math_test");
}
