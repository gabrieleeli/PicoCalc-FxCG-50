// v1.32.0 (solo Plus): nucleo della modalita' Distribution (distribution.hpp) contro
// la tabella di parita' di docs/reports/ANALISI_FONTI_v1.32.0.md: un caso per ogni
// voce DS con test «N», gli esempi X1-X13 del manuale (testo mostrato e valore pieno),
// i riferimenti di tools/dist_reference.py, la tabella dei valori (EX-05), la sezione
// 0x0117 v2 con la v1 letta.
#include "dist_math.hpp"
#include "distribution.hpp"
#include "expression.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace fx;
using namespace fx::dmode;

namespace {
constexpr double Inf = 9.99e99;
Set make(Family f, Region r, double x, double lo, double hi, std::array<double, 3> par) {
    Set s = defaults(f);
    s.region = r; s.x = x; s.lower = lo; s.upper = hi; s.par = par;
    return s;
}
Picture picture(Family f, const Set& s) { PictureTask t(f, s); step::Budget b; while (!t.step(b)) {} return t.take(); }
Picture picture(Family f, const Set& s, double p) { PictureTask t(f, s, p); step::Budget b; while (!t.step(b)) {} return t.take(); }
bool failsWith(const char* part, const std::function<void()>& fn) {
    try { fn(); } catch (const MathError& e) {
        if (std::string(e.what()).find(part) != std::string::npos) return true;
        std::fprintf(stderr, "  errore [%s] senza [%s]\n", e.what(), part);
        return false;
    }
    std::fprintf(stderr, "  nessun errore, atteso [%s]\n", part);
    return false;
}

// DS-02
void families() {
    const Family want[] = {Family::Binomial, Family::Normal, Family::Poisson, Family::Geometric, Family::Hypergeometric, Family::T, Family::Chi, Family::F};
    for (std::size_t i = 0; i < kFamilies; ++i) CHECK(familyAt(i) == want[i] && rowOf(want[i]) == i);
}
// DS-08, DS-09
void tailAllowed() {
    for (std::size_t i = 0; i < kFamilies; ++i) {
        const Family f = familyAt(i);
        CHECK(regionAllowed(f, Region::Left) && regionAllowed(f, Region::Central) && regionAllowed(f, Region::Right));
        CHECK(regionAllowed(f, Region::Point) == !dist::continuous(f));
    }
    CHECK(failsWith("Tail", [] { (void)probability(Family::Normal, make(Family::Normal, Region::Point, 0, 0, 0, {1, 0, 0})); }));
    CHECK_EQ_STR(regionText(Region::Left), "(X\xE2\x89\xA4)");
    CHECK_EQ_STR(regionText(Region::Point), "(X=)");
}
void fieldsPerTail() {
    // <=X<= usa Lower e Upper, gli altri Tail la x: gli altri valori non contano.
    const Set a = make(Family::Normal, Region::Left, 1, 5, -5, {1, 0, 0});          // Lower > Upper non guardati
    CHECK_NEAR(probability(Family::Normal, a), 0.8413447460685429, 1e-15);
    Set b = a; b.region = Region::Central; b.lower = -1; b.upper = 1; b.x = 77;
    CHECK_NEAR(probability(Family::Normal, b), 0.6826894921370859, 1e-15);
}
// DS-10 ... DS-17, DS-25
void domains() {
    auto bad = [](Family f, std::array<double, 3> p, const char* part) {
        CHECK(failsWith(part, [&] { (void)probability(f, make(f, Region::Left, 0, 0, 0, p)); }));
    };
    auto good = [](Family f, std::array<double, 3> p) { CHECK_NOTHROW(probability(f, make(f, Region::Left, 1, 0, 1, p))); };
    bad(Family::Binomial, {2.5, 0.5, 0}, "Numtrial"); bad(Family::Binomial, {-1, 0.5, 0}, "Numtrial");
    bad(Family::Binomial, {5, 1.1, 0}, "0<=p<=1"); bad(Family::Binomial, {5, -0.1, 0}, "0<=p<=1");
    good(Family::Binomial, {5, 0, 0}); good(Family::Binomial, {5, 1, 0}); good(Family::Binomial, {0, 0.5, 0});
    bad(Family::Poisson, {0, 0, 0}, "\xCE\xBB>0"); good(Family::Poisson, {0.5, 0, 0});
    bad(Family::Geometric, {0, 0, 0}, "0<p<=1"); bad(Family::Geometric, {1.5, 0, 0}, "0<p<=1"); good(Family::Geometric, {1, 0, 0});
    bad(Family::Hypergeometric, {5, 3, 4}, "n<=N"); bad(Family::Hypergeometric, {2, 5, 4}, "M<=N"); bad(Family::Hypergeometric, {1.5, 1, 4}, "interi");
    good(Family::Hypergeometric, {0, 0, 3}); good(Family::Hypergeometric, {4, 4, 4});
    bad(Family::Normal, {0, 0, 0}, "\xCF\x83>0"); bad(Family::Normal, {-1, 0, 0}, "\xCF\x83>0"); good(Family::Normal, {0.1, -5, 0});
    bad(Family::T, {0, 0, 0}, "df>0"); good(Family::T, {0.5, 0, 0});                  // anche non intero (18-4)
    bad(Family::Chi, {1.5, 0, 0}, "intero"); bad(Family::Chi, {0, 0, 0}, "intero"); good(Family::Chi, {3, 0, 0});
    bad(Family::F, {1, 2.5, 0}, "interi"); bad(Family::F, {0, 2, 0}, "interi"); good(Family::F, {2, 9, 0});
    bad(Family::Normal, {NAN, 0, 0}, "non finito");
    CHECK_EQ_STR(parLabel(Family::Poisson, 0), "\xCE\xBB");                              // λ, non μ
    CHECK_EQ_STR(parLabel(Family::F, 1), "d:df");
    // DS-59: Lower > Upper
    CHECK(failsWith("Lower<=Upper", [] { (void)probability(Family::Normal, make(Family::Normal, Region::Central, 0, 2, 1, {1, 0, 0})); }));
}
// DS-22
void detailsLines() {
    for (std::size_t i = 0; i < kFamilies; ++i) {
        const Family f = familyAt(i);
        CHECK(details(f, Region::Left).size() == 1 + parCount(f) && details(f, Region::Central).size() == 2 + parCount(f));
        for (std::size_t k = 0; k < parCount(f); ++k)
            CHECK(std::string(details(f, Region::Left)[1 + k]).rfind(std::string(parLabel(f, k)) + ":", 0) == 0);
    }
    CHECK(std::string(details(Family::Normal, Region::Central)[0]).rfind("Lower:", 0) == 0);
}
// DS-23, DS-24
void retainedDefaults() {
    State s;
    s.set(Family::Binomial).par[1] = 0.25; s.set(Family::Geometric).par[0] = 0.75;
    s.set(Family::Binomial).x = 3; s.set(Family::Normal).x = -2;
    CHECK(s.set(Family::Binomial).par[1] == 0.25 && s.set(Family::Geometric).par[0] == 0.75);
    CHECK(s.set(Family::Binomial).x == 3 && s.set(Family::Normal).x == -2 && s.set(Family::T).x == 0);
    const Set b = defaults(Family::Binomial);                                             // 18-2
    CHECK(b.region == Region::Left && b.x == 0 && b.par[0] == 1 && b.par[1] == 0);
    for (std::size_t i = 0; i < kFamilies; ++i) CHECK_NOTHROW(picture(familyAt(i), defaults(familyAt(i))));   // si calcola subito
}
// X1 ... X13: i valori della guida, testo mostrato e valore pieno
void manualExamples() {
    struct Ex { const char* id; Family f; Set s; const char* shown; double value; };
    const Ex ex[] = {
        {"X1", Family::Binomial, make(Family::Binomial, Region::Left, 2, 0, 0, {5, 0.5, 0}), "0.5", 0.5},
        {"X2", Family::Binomial, make(Family::Binomial, Region::Left, 4, 0, 0, {5, 0.5, 0}), "0.9687", 0.96875},
        {"X3", Family::Binomial, make(Family::Binomial, Region::Left, 5, 0, 0, {12, 0.5, 0}), "0.3872", 0.38720703125},
        {"X4", Family::Binomial, make(Family::Binomial, Region::Point, 5, 0, 0, {12, 0.5, 0}), "0.1933", 0.193359375},
        {"X5", Family::Normal, make(Family::Normal, Region::Left, 36, 0, 0, {2, 35, 0}), "0.6914", 0.6914624612740131},
        {"X6", Family::Normal, make(Family::Normal, Region::Left, 37.5, 0, 0, {2, 35, 0}), "0.8943", 0.8943502263331446},
        {"X8", Family::Poisson, make(Family::Poisson, Region::Central, 0, 3, 5, {5, 0, 0}), "0.4913", 0.4913086353499819},
        {"X9", Family::Geometric, make(Family::Geometric, Region::Central, 0, 1, 3, {0.5, 0, 0}), "0.875", 0.875},
        {"X10", Family::Hypergeometric, make(Family::Hypergeometric, Region::Point, 1, 0, 0, {5, 10, 20}), "0.1354", 0.13544891640866874},
        {"X11", Family::T, make(Family::T, Region::Central, 0, 0, 1, {1, 0, 0}), "0.25", 0.25},
        {"X12", Family::Chi, make(Family::Chi, Region::Central, 0, 1, 3, {1, 0, 0}), "0.234", 0.23404599119936376},
        {"X13", Family::F, make(Family::F, Region::Central, 0, 1, 3, {1, 2, 0}), "0.1972", 0.19724640005185767}};
    for (const Ex& e : ex) {
        const Picture p = picture(e.f, e.s);
        ::testutil::report(std::abs(p.p - e.value) < 1e-14, "valore", e.id, 0, std::to_string(p.p));
        ::testutil::report(fieldText(p.p) == e.shown, "testo", e.id, 0, fieldText(p.p) + " atteso " + e.shown);
    }
    const Picture x7 = picture(Family::Normal, ex[5].s, 0.8);                             // X7: inversa
    CHECK_NEAR(x7.set.x, 36.68324246714583, 1e-13);
    CHECK_EQ_STR(fieldText(x7.set.x), "36.683");
    CHECK_EQ_STR(fieldText(x7.p), "0.8");
}
// DS-26 ... DS-31, DS-37
void discreteTails() {
    const Family fs[] = {Family::Binomial, Family::Poisson, Family::Geometric, Family::Hypergeometric};
    const std::array<double, 3> ps[] = {{12, 0.3, 0}, {4.5, 0, 0}, {0.2, 0, 0}, {6, 8, 25}};
    for (int k = 0; k < 4; ++k) {
        const Family f = fs[k];
        double sum = 0;
        for (int x = -1; x <= 12; ++x) {
            const Set pt = make(f, Region::Point, x, 0, 0, ps[k]);
            const double pmf = probability(f, pt);                                        // discretePoint
            Set s = pt; s.region = Region::Left;
            const double before = sum;
            sum += pmf;
            CHECK_NEAR(probability(f, s), sum, 1e-14);                                    // discreteLeft: da 0 (Geometric da 1)
            s.region = Region::Right;
            CHECK_NEAR(probability(f, s), 1 - before, 1e-14);                             // discreteRight: da x a infinito
            s.region = Region::Central; s.lower = x; s.upper = x;
            CHECK_NEAR(probability(f, s), pmf, 1e-16);
            s.lower = -Inf;
            CHECK_NEAR(probability(f, s), sum, 1e-14);                                    // discreteCentral con Lower infinito
        }
    }
    CHECK(probability(Family::Geometric, make(Family::Geometric, Region::Point, 0, 0, 0, {0.5, 0, 0})) == 0);
    // Code minuscole di X>= senza 1 - cdf
    CHECK_NEAR(probability(Family::Geometric, make(Family::Geometric, Region::Right, 100, 0, 0, {0.5, 0, 0})) / 1.5777218104420236e-30, 1, 1e-12);
    CHECK_NEAR(probability(Family::Poisson, make(Family::Poisson, Region::Right, 30, 0, 0, {5, 0, 0})) / 2.817517615582e-14, 1, 1e-10);
    // x non intero (V9): X= vale 0, le cumulate contano gli interi dell'intervallo
    CHECK(probability(Family::Binomial, make(Family::Binomial, Region::Point, 2.5, 0, 0, {5, 0.5, 0})) == 0);
    CHECK_NEAR(probability(Family::Binomial, make(Family::Binomial, Region::Left, 2.5, 0, 0, {5, 0.5, 0})), 0.5, 1e-15);
    CHECK_NEAR(probability(Family::Binomial, make(Family::Binomial, Region::Right, 2.5, 0, 0, {5, 0.5, 0})), 0.5, 1e-15);
    CHECK(probability(Family::Binomial, make(Family::Binomial, Region::Central, 0, 2.2, 2.8, {5, 0.5, 0})) == 0);
}
void continuousTails() {
    const Family fs[] = {Family::Normal, Family::T, Family::Chi, Family::F};
    const std::array<double, 3> ps[] = {{2, 35, 0}, {6, 0, 0}, {4, 0, 0}, {4, 9, 0}};
    const double at[] = {37, 0.7, 5.2, 1.4};
    const double lower[] = {0.8413447460685429, 0.7449283095246202, 0.7326151184283981, 0.6909465060922325};
    for (int k = 0; k < 4; ++k) {
        const Family f = fs[k];
        const double l = probability(f, make(f, Region::Left, at[k], 0, 0, ps[k])), r = probability(f, make(f, Region::Right, at[k], 0, 0, ps[k]));
        CHECK_NEAR(l, lower[k], 1e-13);
        CHECK_NEAR(l + r, 1, 1e-15);
        CHECK_NEAR(probability(f, make(f, Region::Central, 0, at[k], Inf, ps[k])), r, 1e-15);
        CHECK_NEAR(probability(f, make(f, Region::Central, 0, -Inf, at[k], ps[k])), l, 1e-15);
        CHECK(probability(f, make(f, Region::Central, 0, -Inf, Inf, ps[k])) == 1);
    }
    CHECK_NEAR(probability(Family::Normal, make(Family::Normal, Region::Right, 10, 0, 0, {1, 0, 0})) / 7.619853024160527e-24, 1, 1e-12);
}
void infinity() {
    const Set s = make(Family::Normal, Region::Left, 9.99e99, 0, 0, {1, 0, 0});
    CHECK(probability(Family::Normal, s) == 1);
    CHECK(probability(Family::Normal, make(Family::Normal, Region::Right, -9.99e99, 0, 0, {1, 0, 0})) == 1);
    // Sotto 9.99E99 e' un numero: con sigma 1E99 la differenza si vede.
    CHECK_NEAR(probability(Family::Normal, make(Family::Normal, Region::Left, 9e98, 0, 0, {9e98, 0, 0})), 0.8413447460685429, 1e-14);
}
// DS-32 ... DS-36, DS-53
void inverseAll() {
    for (std::size_t i = 0; i < kFamilies; ++i) {
        const Family f = familyAt(i);
        CHECK(canInverse(f, Region::Left) && canInverse(f, Region::Right) && !canInverse(f, Region::Point));
        CHECK(canInverse(f, Region::Central) == (f == Family::Normal));
    }
    // Continue: andata e ritorno dalle due parti
    const Family fs[] = {Family::Normal, Family::T, Family::Chi, Family::F};
    const std::array<double, 3> ps[] = {{2, 35, 0}, {5, 0, 0}, {5, 0, 0}, {3, 10, 0}};
    for (int k = 0; k < 4; ++k)
        for (Region r : {Region::Left, Region::Right})
            for (double p : {1e-12, 0.05, 0.5, 0.8, 0.999}) {
                const Set s = inverse(fs[k], make(fs[k], r, 1, 0, 0, ps[k]), p);
                CHECK_NEAR(probability(fs[k], s) / p, 1, 1e-9);
            }
    CHECK_NEAR(inverse(Family::T, make(Family::T, Region::Right, 0, 0, 0, {5, 0, 0}), 0.05).x, 2.015048373333024, 1e-12);
    CHECK_NEAR(inverse(Family::Chi, make(Family::Chi, Region::Right, 0, 0, 0, {4, 0, 0}), 0.05).x, 9.487729036781158, 1e-12);
    // Normal centrale: simmetrica rispetto a mu
    const Set c = inverse(Family::Normal, make(Family::Normal, Region::Central, 0, 1, 2, {2, 35, 0}), 0.95);
    CHECK_NEAR(c.lower, 35 - 2 * 1.959963984540054, 1e-13);
    CHECK_NEAR(c.upper, 35 + 2 * 1.959963984540054, 1e-13);
    CHECK(failsWith("0<p<1", [] { (void)inverse(Family::Normal, defaults(Family::Normal), 1); }));
    CHECK(failsWith("0<=p<=1", [] { (void)inverse(Family::Binomial, defaults(Family::Binomial), 1.2); }));
    CHECK(failsWith("inverso", [] { (void)inverse(Family::T, make(Family::T, Region::Central, 0, 0, 1, {1, 0, 0}), 0.5); }));
}
void inverseDiscrete() {
    const Family fs[] = {Family::Binomial, Family::Poisson, Family::Geometric, Family::Hypergeometric};
    const std::array<double, 3> ps[] = {{12, 0.3, 0}, {4.5, 0, 0}, {0.2, 0, 0}, {6, 8, 25}};
    for (int k = 0; k < 4; ++k)
        for (double p : {1e-6, 0.05, 0.3, 0.5, 0.8, 0.95}) {
            const Family f = fs[k];
            Set s = inverse(f, make(f, Region::Left, 0, 0, 0, ps[k]), p);
            CHECK(s.x == std::floor(s.x) && probability(f, s) >= p);                      // il piu' piccolo x con la somma >= p
            Set less = s; less.x -= 1;
            CHECK(s.x == support(f, s, false) || probability(f, less) < p);
            s = inverse(f, make(f, Region::Right, 0, 0, 0, ps[k]), p);
            CHECK(probability(f, s) >= p);                                                // il piu' grande x con la somma >= p
            less = s; less.x += 1;
            CHECK(probability(f, less) < p);
        }
    const Set b = make(Family::Binomial, Region::Left, 0, 0, 0, {5, 0.5, 0});
    const Picture q = picture(Family::Binomial, b, 0.8);                                  // D-7: p vero di x
    CHECK(q.set.x == 3 && q.p == 0.8125);
    CHECK(inverse(Family::Binomial, b, 0).x == 0 && inverse(Family::Binomial, b, 1).x == 5);
    CHECK(inverse(Family::Binomial, b, 0.5).x == 2 && inverse(Family::Binomial, b, 0.96875).x == 4);   // somma esattamente uguale a p
    Set r = b; r.region = Region::Right;
    CHECK(inverse(Family::Binomial, r, 0).x == 5 && inverse(Family::Binomial, r, 1).x == 0);
    CHECK(failsWith("nessun x", [] { (void)inverse(Family::Poisson, make(Family::Poisson, Region::Left, 0, 0, 0, {5, 0, 0}), 1); }));
    CHECK(inverse(Family::Poisson, make(Family::Poisson, Region::Right, 0, 0, 0, {5, 0, 0}), 1).x == 0);
    CHECK(inverse(Family::Geometric, make(Family::Geometric, Region::Right, 0, 0, 0, {0.5, 0, 0}), 1).x == 1);
}
// DS-41
void fieldTexts() {
    const std::pair<double, const char*> t[] = {{0.96875, "0.9687"}, {0.193359375, "0.1933"}, {36.68324247, "36.683"}, {0.79999999999999993, "0.8"},
        {2, "2"}, {0, "0"}, {-0.0, "0"}, {37.5, "37.5"}, {1, "1"}, {0.99999999999999989, "1"}, {-12.345678, "-12.34"}, {123456, "123456"},
        {1234567, "1.23E6"}, {0.05, "0.05"}, {0.012345, "0.0123"}, {0.0012345, "1.2E-3"}, {6.22e-16, "6E-16"}, {-0.0012345, "-1E-3"}, {-123456, "-1.2E5"},
        {99999, "99999"}, {1.5e10, "1.5E10"}, {1000, "1000"}, {0.1, "0.1"}, {1234.5678, "1234.5"}, {12345.678, "12345"}};
    for (const auto& [v, want] : t) { CHECK_EQ_STR(fieldText(v), want); CHECK(fieldText(v).size() <= 6); }
    bool fits = true;
    for (double v = 1.2345678e-300; v < 1e300; v *= 7.3) fits = fits && fieldText(v).size() <= 6 && fieldText(-v).size() <= 7;
    CHECK(fits);
    CHECK(fieldText(std::numeric_limits<double>::infinity()).size() <= 6);
}
// DS-42, DS-43
void barModel() {
    Picture p = picture(Family::Poisson, make(Family::Poisson, Region::Central, 0, 3, 5, {5, 0, 0}));
    CHECK(p.curve.empty() && p.bars.front().x == 0);
    int in = 0;
    for (const Bar& b : p.bars) { in += b.in; CHECK(b.in == (b.x >= 3 && b.x <= 5)); CHECK_NEAR(b.p, distmath::poissonTerm(b.x, 5), 1e-17); }
    CHECK(in == 3 && p.bars.size() >= 14 && p.bars.size() <= 20);
    p = picture(Family::Hypergeometric, make(Family::Hypergeometric, Region::Point, 1, 0, 0, {5, 10, 20}));
    in = 0; for (const Bar& b : p.bars) in += b.in;
    CHECK(in == 1 && p.bars.size() == 6 && p.bars[1].in);
    p = picture(Family::Geometric, make(Family::Geometric, Region::Left, 2, 0, 0, {0.5, 0, 0}));
    CHECK(p.bars.front().x == 1 && p.bars[0].in && p.bars[1].in && !p.bars[2].in);
    // Molte barre: una per colonna, quella di X= c'e' sempre
    p = picture(Family::Binomial, make(Family::Binomial, Region::Point, 50001, 0, 0, {99999, 0.5, 0}));
    CHECK(p.bars.size() <= kColumns + 1 && p.bars.back().x == 50001 && p.bars.back().in);
}
// DS-44, DS-45
void curveModel() {
    Picture p = picture(Family::Normal, make(Family::Normal, Region::Left, 36, 0, 0, {2, 35, 0}));
    CHECK(p.bars.empty() && p.curve.size() == static_cast<std::size_t>(kColumns) && std::isinf(p.lo) && p.hi == 36);
    double top = 0; for (double y : p.curve) top = std::max(top, y);
    CHECK_NEAR(top, 0.19947114020071635, 1e-3);
    CHECK(p.window.ymax > top && p.window.ymin < 0);
    p = picture(Family::Chi, make(Family::Chi, Region::Central, 0, 1, 3, {1, 0, 0}));       // densita' infinita in 0: taglio in alto
    CHECK(p.window.xmin < 0 && p.window.ymax < 1);
    for (int i = 0; i < kColumns; ++i) {
        const double x = p.window.xmin + (p.window.xmax - p.window.xmin) * i / (kColumns - 1);
        if (x < 0) CHECK(p.curve[static_cast<std::size_t>(i)] == 0);
    }
}
// DS-46
void autoWindows() {
    auto w = [](Family f, std::array<double, 3> p) { return autoWindow(f, make(f, Region::Left, 0, 0, 0, p)); };
    const ViewWindow n = w(Family::Normal, {2, 35, 0});
    CHECK_NEAR(n.xmin, 26.2, 1e-12); CHECK_NEAR(n.xmax, 43.8, 1e-12); CHECK(n.xscl == 2);      // 18-7: da 28 a 42 a passi di 2
    CHECK(w(Family::Binomial, {5, 0.5, 0}).xmin < 0 && w(Family::Binomial, {5, 0.5, 0}).xmax > 5 && w(Family::Binomial, {5, 0.5, 0}).xscl == 1);
    CHECK(w(Family::Binomial, {99999, 0.5, 0}).xmin > 49000 && w(Family::Binomial, {99999, 0.5, 0}).xmax < 51000);
    // Ogni distribuzione, dai parametri piccoli a quelli al limite di 18-11: finestra valida e altezza giusta
    const std::pair<Family, std::array<double, 3>> all[] = {
        {Family::Binomial, {1, 0, 0}}, {Family::Binomial, {0, 0.5, 0}}, {Family::Binomial, {99999, 0.99998, 0}}, {Family::Poisson, {1e-6, 0, 0}}, {Family::Poisson, {999, 0, 0}},
        {Family::Geometric, {1, 0, 0}}, {Family::Geometric, {0.00002, 0, 0}}, {Family::Hypergeometric, {0, 0, 0}}, {Family::Hypergeometric, {200, 50000, 99999}},
        {Family::Hypergeometric, {200, 99999, 99999}}, {Family::Normal, {1e-5, 1e3, 0}}, {Family::Normal, {9e9, -9e9, 0}}, {Family::T, {0.01, 0, 0}}, {Family::T, {1e12, 0, 0}},
        {Family::Chi, {1, 0, 0}}, {Family::Chi, {2, 0, 0}}, {Family::Chi, {9e15, 0, 0}}, {Family::F, {1, 1, 0}}, {Family::F, {2000000, 2000000, 0}}, {Family::F, {2, 2000000, 0}},
        {Family::F, {2000000, 1, 0}}};
    for (const auto& [f, p] : all) {
        const Set s = make(f, Region::Left, 1, 0, 1, p);
        const Picture q = picture(f, s);
        double top = 0;
        for (const Bar& b : q.bars) top = std::max(top, b.p);
        for (double y : q.curve) if (std::isfinite(y)) top = std::max(top, y);
        ::testutil::report(validateView(q.window).empty() && q.window.xmax > q.window.xmin, "finestra valida", dist::familyName(f), 0, validateView(q.window));
        ::testutil::report(top > 0.2 * q.window.ymax, "il grafico si vede", dist::familyName(f), static_cast<int>(p[0]), std::to_string(top / q.window.ymax));
    }
}
// DS-60 ... DS-67
void graphLimits() {
    auto blocked = [](Family f, std::array<double, 3> p, const char* part) {
        const Set s = make(f, Region::Left, 1, 0, 1, p);
        CHECK(failsWith(part, [&] { (void)picture(f, s); }));
        CHECK_NOTHROW(probability(f, s));                                                 // il motore calcolerebbe
    };
    auto open = [](Family f, std::array<double, 3> p) { CHECK_NOTHROW(picture(f, make(f, Region::Left, 1, 0, 1, p))); };
    blocked(Family::Binomial, {100000, 0.5, 0}, "Numtrial < 100000"); open(Family::Binomial, {99999, 0.5, 0});
    blocked(Family::Binomial, {10, 0.00001, 0}, "0.00001 < p"); blocked(Family::Binomial, {10, 0.99999, 0}, "0.00001 < p");
    open(Family::Binomial, {10, 0, 0}); open(Family::Binomial, {10, 1, 0}); open(Family::Binomial, {10, 0.000011, 0});
    blocked(Family::Normal, {1e10, 0, 0}, "\xCF\x83 < 1E10"); blocked(Family::Normal, {1, 1e10, 0}, "\xCE\xBC"); blocked(Family::Normal, {1, -1e10, 0}, "\xCE\xBC");
    open(Family::Normal, {9.9e9, 9.9e9, 0});
    blocked(Family::Poisson, {1000, 0, 0}, "\xCE\xBB < 1000"); open(Family::Poisson, {999.9, 0, 0});
    blocked(Family::Geometric, {0.00001, 0, 0}, "0.00001 < p"); blocked(Family::Geometric, {0.99999, 0, 0}, "0.00001 < p"); open(Family::Geometric, {1, 0, 0});
    blocked(Family::Hypergeometric, {201, 300, 500}, "n < 201"); open(Family::Hypergeometric, {200, 300, 500});
    blocked(Family::Hypergeometric, {5, 100000, 100000}, "M e N < 100000"); blocked(Family::Hypergeometric, {5, 10, 100000}, "M e N < 100000");
    open(Family::Hypergeometric, {5, 10, 99999});
    blocked(Family::Chi, {1e16, 0, 0}, "df < 1E16"); open(Family::Chi, {9.9e15, 0, 0});
    blocked(Family::F, {2000001, 5, 0}, "2000001"); blocked(Family::F, {5, 2000001, 0}, "2000001"); open(Family::F, {2000000, 2000000, 0});
}
// DS-37, DS-81: lo stesso risultato in un passo solo o a un'unita' per volta
void recalcAll() {
    for (std::size_t i = 0; i < kFamilies; ++i) {
        const Family f = familyAt(i);
        Set s = defaults(f);
        s.x = 2; s.lower = 1; s.upper = 3;
        if (f == Family::Binomial) s.par = {5, 0.5, 0};
        if (f == Family::Hypergeometric) s.par = {5, 10, 20};
        for (Region r : {Region::Left, Region::Central, Region::Right, Region::Point}) {
            if (!regionAllowed(f, r)) continue;
            s.region = r;
            const Picture whole = picture(f, s);
            PictureTask t(f, s);
            int steps = 0;
            for (step::Clock none; ; ++steps) { step::Budget one(1, 0, &none); if (t.step(one)) break; CHECK(steps < 2000); if (steps >= 2000) break; }
            const Picture slow = t.take();
            CHECK(steps > 1 && slow.p == whole.p && slow.curve == whole.curve && slow.bars.size() == whole.bars.size() && slow.window == whole.window);
            CHECK(whole.p == probability(f, s) && whole.p >= 0 && whole.p <= 1);
        }
    }
}
// EX-05
void valueTable() {
    const Set s = make(Family::Binomial, Region::Left, 2, 0, 0, {5, 0.5, 0});
    TableSpec t = defaultTable(Family::Binomial, s);
    CHECK(t.start == 0 && t.end == 5 && t.step == 1);
    TableTask task(Family::Binomial, s, t);
    step::Budget b;
    CHECK(task.step(b) && task.rows().size() == 6);
    CHECK(task.rows()[2].x == 2 && std::abs(task.rows()[2].point - 0.3125) < 1e-15 && std::abs(task.rows()[2].lower - 0.5) < 1e-15 && std::abs(task.rows()[2].upper - 0.8125) < 1e-15);
    const Set n = make(Family::Normal, Region::Left, 0, 0, 0, {1, 0, 0});
    t = defaultTable(Family::Normal, n);
    CHECK(t.step == 0.25 && t.start == -4.25 && t.end == 4.25);
    const Row z = tableRow(Family::Normal, n, 0);
    CHECK_NEAR(z.point, 0.3989422804014327, 1e-16); CHECK(z.lower == 0.5 && z.upper == 0.5);
    CHECK(checkTable({0, 998, 1}) == 999);
    CHECK(checkTable({0, 1, 0.1}) == 11);                                                 // nessuna riga persa per gli arrotondamenti
    CHECK_THROWS(checkTable({0, 999, 1})); CHECK_THROWS(checkTable({0, 5, 0})); CHECK_THROWS(checkTable({5, 0, 1})); CHECK_THROWS(checkTable({NAN, 0, 1}));
    CHECK(checkTable(defaultTable(Family::Binomial, make(Family::Binomial, Region::Left, 0, 0, 0, {99999, 0.5, 0}))) <= kMaxRows);
}
// DS-69
void colors() {
    State s;
    for (std::size_t i = 0; i < kFamilies; ++i) CHECK(s.sets[i].color == 0);                 // Blue
    s.set(Family::Binomial).color = 1;
    CHECK(s.set(Family::Normal).color == 0);
}
// DS-80
void sectionV1() {
    // Una sezione della v1.18.0-v1.31.0 con funzioni cambiate.
    State old;
    old.kind = 13; old.params[13] = {3, 7, 20, 0.35}; old.params[12] = {6, 20, 0.4}; old.params[1] = {-2, 2, 1.5, 0.5}; old.params[3] = {0.7, 9};
    old.listData = true; old.list1 = 3; old.saveRes = 7; old.hasResult = true; old.lastResult = 0.25;
    std::vector<std::uint8_t> v1, v2;
    encodeV1(old, v1);
    CHECK(v1[0] == 1);
    State s;
    CHECK(decode(s, v1.data(), v1.size()));
    // Le 24 funzioni identiche
    std::vector<std::uint8_t> again;
    encodeV1(s, again);
    CHECK(again == v1);
    // I valori usati passano alle distribuzioni
    const Set& b = s.set(Family::Binomial);
    CHECK(b.region == Region::Central && b.lower == 3 && b.upper == 7 && b.x == 6 && b.par[0] == 20 && b.par[1] == 0.35);
    CHECK(s.set(Family::Normal).lower == -2 && s.set(Family::Normal).par[0] == 1.5 && s.set(Family::Normal).par[1] == 0.5);
    CHECK(s.set(Family::T).x == 0.7 && s.set(Family::T).par[0] == 9 && s.set(Family::T).region == Region::Left);
    CHECK(s.set(Family::Chi) == defaults(Family::Chi) && s.row == rowOf(Family::Binomial));
    // v2: andata e ritorno, troncature e dati non validi rifiutati senza toccare lo stato
    s.set(Family::F).color = 3; s.set(Family::Poisson).region = Region::Point; s.grid = GridMode::Off; s.axes = AxesMode::On; s.label = false; s.lowerZero = false; s.row = 7;
    encode(s, v2);
    State back;
    CHECK(v2[0] == 2 && decode(back, v2.data(), v2.size()) && back == s);
    bool safe = true;
    for (std::size_t n = 0; n < v2.size(); ++n) { State t; safe = safe && !decode(t, v2.data(), n) && t == State{}; }
    CHECK(safe);
    auto corrupt = [&](auto change) { State bad = s; change(bad); std::vector<std::uint8_t> d; encode(bad, d); State t; return !decode(t, d.data(), d.size()) && t == State{}; };
    CHECK(corrupt([](State& t) { t.row = 8; })); CHECK(corrupt([](State& t) { t.set(Family::T).region = Region::Point; }));
    CHECK(corrupt([](State& t) { t.set(Family::T).color = 7; })); CHECK(corrupt([](State& t) { t.set(Family::T).x = NAN; }));
    CHECK(corrupt([](State& t) { t.set(Family::F).par[2] = std::numeric_limits<double>::infinity(); }));
    CHECK(corrupt([](State& t) { t.grid = static_cast<GridMode>(3); }));
    // Nel record: scritta solo se diversa dai valori iniziali; la v1 dentro un record si legge
    Workspace ws; ws.distribution = s;
    const std::vector<std::uint8_t> rec = serializeWorkspace(ws);
    Workspace w2;
    CHECK(deserializeWorkspace(rec.data(), rec.size(), w2) && w2.distribution == s);
    CHECK(serializeWorkspace(Workspace{}).size() < rec.size());
}
} // namespace

int main() {
    families(); tailAllowed(); fieldsPerTail(); domains(); detailsLines(); retainedDefaults(); manualExamples();
    discreteTails(); continuousTails(); infinity(); inverseAll(); inverseDiscrete(); fieldTexts(); barModel(); curveModel();
    autoWindows(); graphLimits(); recalcAll(); valueTable(); colors(); sectionV1();
    return testutil::finish("distribution_test");
}
