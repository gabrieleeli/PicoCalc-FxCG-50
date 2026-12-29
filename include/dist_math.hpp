#pragma once
// Motore numerico delle distribuzioni (v1.32.0, entrambe le schede): un solo
// calcolo per Statistics, Distribution, Run-Matrix, Spreadsheet e Program.
// Corregge i difetti N1-N7 di docs/reports/ANALISI_FONTI_v1.32.0.md (chi^2 e F
// con gradi di liberta' grandi, code alte calcolate come 1 - cdf, densita' con
// argomenti grandi - il punto A2 della v1.13.1 -, inverse con aree minuscole).
//  - densita' nella forma a punto di sella (C. Loader, "Fast and accurate
//    computation of binomial probabilities"): nessuna differenza di lgamma;
//  - code inferiore e superiore calcolate direttamente (Tails): serie a termini
//    positivi, frazione continua o quadratura di Gauss-Legendre secondo i parametri;
//  - quantili cercati sulla coda piu' piccola.
// Funzioni pure: argomenti gia' controllati da chi chiama (statistics.cpp,
// calc_library.cpp, dist_core.cpp); nessuna eccezione.
namespace fx::distmath {

struct Tails { double lower{0}, upper{1}; };            // P(X <= x) e P(X > x), entrambe precise
Tails swapped(Tails t) noexcept;
// P(a < X <= b) dalle code in a e in b, dalla parte che non perde cifre.
double between(const Tails& a, const Tails& b) noexcept;

double log1pmx(double u) noexcept;                      // log(1+u) - u
// Termine di Poisson lambda^x e^-lambda / Gamma(x+1), x >= 0 anche non intero.
double poissonTerm(double x, double lambda) noexcept;
// C(n,x) p^x q^(n-x) con q = 1 - p, 0 <= x <= n anche non interi.
double binomialTerm(double x, double n, double p, double q) noexcept;
double hypergeometricTerm(double x, double n, double M, double N) noexcept;
double studentPdf(double t, double df) noexcept;
double chiPdf(double x, double df) noexcept;            // x > 0
double fPdf(double x, double d1, double d2) noexcept;   // x > 0

Tails gammaTails(double a, double x) noexcept;          // gamma incomplete regolarizzate
Tails betaTails(double x, double y, double a, double b) noexcept;   // beta incompleta, y = 1 - x
// Code in x, anche infinito.
Tails normalTails(double z) noexcept;
Tails studentTails(double t, double df) noexcept;
Tails chiTails(double x, double df) noexcept;
Tails fTails(double x, double d1, double d2) noexcept;
// Discrete: x intero (o infinito); fuori dal supporto 0/1 esatti.
Tails binomialTails(double x, double n, double p) noexcept;
Tails poissonTails(double x, double lambda) noexcept;
Tails geometricTails(double x, double p) noexcept;
Tails hypergeometricTails(double x, double n, double M, double N) noexcept;

// Quantili: `target` = (area a sinistra, area a destra) di x, somma 1; si usa la
// piu' piccola delle due.
double normalQuantile(Tails target) noexcept;
double studentQuantile(Tails target, double df) noexcept;
double chiQuantile(Tails target, double df) noexcept;
double fQuantile(Tails target, double d1, double d2) noexcept;

// Discrete: il piu' piccolo intero x di [lo, hi] con P(X <= x) >= p (confronto
// sulla coda piu' piccola, con la tolleranza di una parte su 1E10).
bool lowerReaches(const Tails& t, double p) noexcept;
template <typename F> double discreteQuantile(F tails, double p, double lo, double hi) {
    if (p <= 0) return lo;
    // Passi raddoppiati da lo, poi bisezione sugli interi.
    double a = lo - 1, b = lo, step = 1;                // P(X <= a) < p sempre
    while (b < hi && !lowerReaches(tails(b), p)) { a = b; step *= 2; b = b + step < hi ? b + step : hi; }
    while (b - a > 1) {
        const double m = a + static_cast<double>(static_cast<long long>((b - a) / 2));
        if (m <= a || m >= b) break;
        if (lowerReaches(tails(m), p)) b = m; else a = m;
    }
    return b;
}
} // namespace fx::distmath
