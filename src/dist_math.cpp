// Motore numerico delle distribuzioni (v1.32.0): vedi dist_math.hpp.
#include "dist_math.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace fx::distmath {
namespace {
constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr double kTwoPi = 6.283185307179586476925286766559;
constexpr double kSqrtTwoPi = 2.506628274631000502415765284811;
constexpr double kLogSqrtTwoPi = 0.91893853320467274178032973640562;
constexpr double kLarge = 1000;                         // oltre: quadratura al posto delle serie
double clamp01(double v) noexcept { return v < 0 ? 0 : v > 1 ? 1 : v; }
Tails fromLower(double p) noexcept { p = clamp01(p); return {p, 1 - p}; }
Tails fromUpper(double q) noexcept { q = clamp01(q); return {1 - q, q}; }

// log Gamma(z+1) - (z+1/2) log z + z - log sqrt(2 pi): errore della formula di Stirling.
double stirlingError(double z) noexcept {
    if (z < 15) return z <= 0 ? 0 : std::lgamma(z + 1) - (z + 0.5) * std::log(z) + z - kLogSqrtTwoPi;
    const double w = 1 / (z * z);
    return (1.0 / 12 - w * (1.0 / 360 - w * (1.0 / 1260 - w * (1.0 / 1680 - w * (1.0 / 1188 - w * 691.0 / 360360))))) / z;
}
// Devianza: x log(x/m) + m - x, senza perdita di cifre per x vicino a m.
// `diff` = m - x, dato da chi lo conosce senza arrotondamenti.
double deviance(double x, double m, double diff) noexcept {
    const double u = diff / x;
    return std::abs(u) <= 0.4 ? -x * log1pmx(u) : x * std::log(x / m) + diff;
}
double deviance(double x, double m) noexcept { return deviance(x, m, m - x); }

// Integrale di exp(delta(d)) per d da 0 fino a `limit` (nel verso di `sign`), con
// l'integrando che decresce allontanandosi: pannelli di Gauss-Legendre a 16 punti
// larghi quanto la scala locale (pendenza e curvatura date da `scale(d)`).
template <typename D, typename S> double tailIntegral(D delta, S scale, double sign, double limit) noexcept {
    static constexpr double node[8] = {0.0950125098376374401853193, 0.2816035507792589132304605, 0.4580167776572273863424194, 0.6178762444026437484466718,
                                       0.7554044083550030338951012, 0.8656312023878317438804679, 0.9445750230732325760779884, 0.9894009349916499325961542};
    static constexpr double weight[8] = {0.1894506104550684962853967, 0.1826034150449235888667637, 0.1691565193950025381893121, 0.1495959888165767320815017,
                                         0.1246289712555338720524763, 0.0951585116824927848099251, 0.0622535239386478928628438, 0.0271524594117540948517806};
    double sum = 0, from = 0;
    for (int panel = 0; panel < 200 && from < limit; ++panel) {
        double width = scale(sign * from);
        if (!(width > 0)) break;
        if (from + width > limit) width = limit - from;
        const double c = from + width / 2, h = width / 2;
        double part = 0;
        for (int i = 0; i < 8; ++i)
            part += weight[i] * (std::exp(delta(sign * (c + h * node[i]))) + std::exp(delta(sign * (c - h * node[i]))));
        part *= h;
        sum += part;
        if (part <= sum * 1e-17) break;
        from += width;
    }
    return sum;
}
// Larghezza di un pannello da pendenza e radice della curvatura (la radice: senza overflow).
double panelWidth(double slope, double root) noexcept { return 4 / (std::abs(slope) + 2.5 * root); }

// Coda di una gamma con a >= kLarge dalla parte di `sign`, lontano dalla moda.
double gammaTailLarge(double a, double x, double sign) noexcept {
    const double term = poissonTerm(a, x);
    if (!(term > 0)) return 0;
    const double slope0 = ((a - x) - 1) / x;
    const double in = tailIntegral([&](double d) { return (a - 1) * log1pmx(d / x) + d * slope0; },
                                   [&](double d) { const double t = x + d; return panelWidth(((a - t) - 1) / t, std::sqrt(a - 1) / t); },
                                   sign, sign > 0 ? kInf : x);
    return a / x * term * in;
}
// Coda inferiore di una beta con a >= kLarge e x <= a/(a+b): si integra verso 0.
double betaLowerLarge(double x, double y, double a, double b, double term) noexcept {
    // term = x^a y^b / B(a,b); densita' = term / (x y)
    const double slope0 = ((a - 1) * y - (b - 1) * x) / (x * y);
    const double in = tailIntegral([&](double d) { return (a - 1) * log1pmx(d / x) + (b - 1) * log1pmx(-d / y) + d * slope0; },
                                   [&](double d) {
                                       const double t = x + d, u = y - d;
                                       return panelWidth((a - 1) / t - (b - 1) / u, std::sqrt(a - 1) / t + std::sqrt(std::abs(b - 1)) / u);
                                   },
                                   -1, x);
    return term / (x * y) * in;
}
// C(x+r, x) p^x q^r con x, r > 0 anche non interi (r a parte: con x molto piu'
// grande di r la somma x + r perderebbe r).
double saddleTerm(double x, double r, double p, double q) noexcept {
    const double n = x + r, diff = r * p - x * q;          // n p - x = -(n q - r)
    const double e = stirlingError(n) - stirlingError(x) - stirlingError(r) - deviance(x, n * p, diff) - deviance(r, n * q, -diff);
    const double g = n / x / r / kTwoPi;                   // n/x esce dal double solo con x < 1E-8 e r enorme: g = 1/(2 pi x)
    return std::exp(e) * std::sqrt(std::isfinite(g) ? g : 1 / (kTwoPi * std::min(x, r)));
}
// I_x(a,b) per x <= a/(a+b): serie a termini positivi o quadratura.
double betaLower(double x, double y, double a, double b) noexcept {
    const double term = saddleTerm(a, b, x, y) * (a / (a + b)) * b;   // x^a y^b / B(a,b)
    if (!(term > 0)) return 0;
    if (a >= kLarge) return betaLowerLarge(x, y, a, b, term);
    double t = 1, sum = 1;
    for (int n = 0; n < 20000; ++n) {
        t *= x * ((a + b + n) / (a + 1 + n));
        sum += t;
        if (t <= sum * 1e-17) break;
    }
    return term / a * sum;
}
// Zero di log(tail(x)/p) per x > 0 e una coda monotona: Newton nella variabile
// log x con intervallo di sicurezza. rising: la coda cresce con x.
template <typename T, typename P> double solveTailLog(T tail, P pdf, double p, bool rising, double start) noexcept {
    double u = std::log(start), lo = -kInf, hi = kInf, grow = 1;
    for (int k = 0; k < 200; ++k) {
        const double x = std::exp(u), v = tail(x);
        const bool high = rising ? v >= p : v < p;       // x e' a destra della soluzione
        if (high) hi = u; else lo = u;
        double next = std::numeric_limits<double>::quiet_NaN();
        if (v > 0) {
            const double h = std::log(v / p), d = pdf(x) * x / v * (rising ? 1 : -1);
            if (h == 0) return x;
            next = u - h / d;
        }
        if (!std::isfinite(next) || next <= lo || next >= hi || std::abs(next - u) > 50) {
            // Fuori dall'intervallo: bisezione, o un passo che lo allarga.
            if (std::isinf(lo)) { next = hi - grow; grow *= 2; }
            else if (std::isinf(hi)) { next = lo + grow; grow *= 2; }
            else next = 0.5 * (lo + hi);
        }
        if (next < -745 || next > 709) { next = std::clamp(next, -745.0, 709.0); if (next == u) return x; }
        if (std::abs(next - u) <= 2.3e-16 * std::max(1.0, std::abs(u)) || next == lo || next == hi) return std::exp(next);
        u = next;
    }
    return std::exp(u);
}
// Due passi di Newton in x: con parametri enormi log x non ha abbastanza cifre.
template <typename T, typename P> double solveTail(T tail, P pdf, double p, bool rising, double start) noexcept {
    double x = solveTailLog(tail, pdf, p, rising, start);
    for (int k = 0; k < 2; ++k) {
        const double d = pdf(x), step = d > 0 ? (tail(x) - p) / d * (rising ? 1 : -1) : 0;
        if (!std::isfinite(step) || std::abs(step) > 1e-6 * x) break;
        x -= step;
    }
    return x;
}
// Oltre questo |t|/sqrt(df) il quadrato esce dal double: forme asintotiche.
constexpr double kFarStudent = 1e100;
} // namespace

Tails swapped(Tails t) noexcept { return {t.upper, t.lower}; }
double between(const Tails& a, const Tails& b) noexcept { return clamp01(a.lower > 0.5 ? a.upper - b.upper : b.lower - a.lower); }

double log1pmx(double u) noexcept {
    if (std::abs(u) > 0.4) return std::log1p(u) - u;
    // log(1+u) = 2 atanh(r), r = u/(2+u): log(1+u) - u = r (2 r^2 (1/3 + r^2/5 + ...) - u)
    const double r = u / (2 + u), y = r * r;
    double s = 0;
    for (int k = 14; k >= 0; --k) s = s * y + 1.0 / (2 * k + 3);
    return r * (2 * y * s - u);
}
double poissonTerm(double x, double lambda) noexcept {
    if (lambda <= 0) return x == 0 ? 1 : 0;
    if (x < 0 || std::isinf(lambda) || std::isinf(x)) return 0;
    if (x == 0) return std::exp(-lambda);
    if (x < 1e-5 * lambda && x < 15) return std::exp(-lambda + x * std::log(lambda) - std::lgamma(x + 1));
    return std::exp(-stirlingError(x) - deviance(x, lambda)) / std::sqrt(kTwoPi * x);
}
double binomialTerm(double x, double n, double p, double q) noexcept {
    if (x < 0 || x > n) return 0;
    if (p <= 0) return x == 0 ? 1 : 0;
    if (q <= 0) return x == n ? 1 : 0;
    const double r = n - x;
    if (x == 0) return std::exp(p < 0.5 ? n * std::log1p(-p) : n * std::log(q));
    if (r == 0) return std::exp(q < 0.5 ? n * std::log1p(-q) : n * std::log(p));
    return saddleTerm(x, r, p, q);
}
double hypergeometricTerm(double x, double n, double M, double N) noexcept {
    if (x < std::max(0.0, n + M - N) || x > std::min(n, M)) return 0;
    if (n == 0) return x == 0 ? 1 : 0;
    if (n == N) return x == M ? 1 : 0;
    const double p = n / N, q = (N - n) / N;
    return binomialTerm(x, M, p, q) * (binomialTerm(n - x, N - M, p, q) / binomialTerm(n, N, p, q));
}
double studentPdf(double t, double df) noexcept {
    if (df / 2 <= 0) return 0;                            // df che la meta' azzera: densita' limite
    const double r = std::abs(t) / std::sqrt(df), l = r > kFarStudent ? 2 * std::log(r) : std::log1p(r * r);
    // Gamma((df+1)/2) / (Gamma(df/2) sqrt(df/2)): 1 per df grande.
    const double e = stirlingError((df + 1) / 2) - stirlingError(df / 2) - deviance(df / 2, (df + 1) / 2);
    return std::exp(e - (df + 1) / 2 * l) / kSqrtTwoPi;
}
double chiPdf(double x, double df) noexcept {
    const double a = df / 2, term = poissonTerm(a, x / 2);
    return term > 0 ? a / x * term : 0;                   // a/x puo' essere infinito: mai infinito per zero
}
double fPdf(double x, double d1, double d2) noexcept {
    const double a = d1 / 2, b = d2 / 2, s = d1 * x + d2;
    if (std::isinf(s) || a <= 0 || b <= 0) return 0;      // a o b = 0: solo con un df che la meta' azzera
    const double p = d1 * x / s, q = d2 / s;
    return saddleTerm(a, b, p, q) * (a / (a + b)) * b / x;
}

Tails gammaTails(double a, double x) noexcept {
    if (!(x > 0)) return {0, 1};
    if (std::isinf(x)) return {1, 0};
    if (x <= std::max(a, 1.0)) {
        if (a >= kLarge) return fromLower(gammaTailLarge(a, x, -1));
        double t = 1, sum = 1;
        for (int n = 1; n < 20000; ++n) { t *= x / (a + n); sum += t; if (t <= sum * 1e-17) break; }
        return fromLower(poissonTerm(a, x) * sum);
    }
    if (a >= kLarge) return fromUpper(gammaTailLarge(a, x, 1));
    // Frazione continua (Lentz).
    double b = x + 1 - a, c = 1e300, d = 1 / b, h = d;
    for (int i = 1; i < 20000; ++i) {
        const double an = -static_cast<double>(i) * (i - a);
        b += 2;
        d = an * d + b; if (std::abs(d) < 1e-300) d = 1e-300;
        c = b + an / c; if (std::abs(c) < 1e-300) c = 1e-300;
        d = 1 / d;
        const double del = d * c;
        h *= del;
        if (std::abs(del - 1) < 4e-16) break;
    }
    return fromUpper(poissonTerm(a, x) * a * h);
}
Tails betaTails(double x, double y, double a, double b) noexcept {
    if (!(x > 0)) return {0, 1};
    if (!(y > 0)) return {1, 0};
    if (x * b <= y * a) return fromLower(betaLower(x, y, a, b));
    return fromUpper(betaLower(y, x, b, a));
}

Tails normalTails(double z) noexcept { return {0.5 * std::erfc(-z / 1.4142135623730950488), 0.5 * std::erfc(z / 1.4142135623730950488)}; }
Tails studentTails(double t, double df) noexcept {
    if (std::isinf(t)) return t > 0 ? Tails{1, 0} : Tails{0, 1};
    const double s = std::abs(t);
    double up = 0;                                       // P(X > |t|)
    if (df >= kLarge) {
        const double in = tailIntegral([&](double d) { return -(df + 1) / 2 * std::log1p((2 * s + d) * d / (df + s * s)); },
                                       [&](double d) { const double v = s + d, k = df + v * v; return panelWidth((df + 1) * v / k, std::sqrt((df + 1) / k)); }, 1, kInf);
        up = std::min(0.5, studentPdf(s, df) * in);
    } else {
        // x = df/(df+t^2), y = t^2/(df+t^2) senza overflow
        const double r = s / std::sqrt(df), a = df / 2;
        if (r > kFarStudent) up = 0.5 * std::exp(-df * std::log(r) - (std::lgamma(a + 1) + std::lgamma(0.5) - std::lgamma(a + 0.5)));   // log(a B(a, 1/2)), anche con a = 0
        else { const double k = 1 + r * r; up = 0.5 * betaTails(1 / k, r * r / k, a, 0.5).lower; }
    }
    return t >= 0 ? Tails{1 - up, up} : Tails{up, 1 - up};
}
Tails chiTails(double x, double df) noexcept { return gammaTails(df / 2, x / 2); }
Tails fTails(double x, double d1, double d2) noexcept {
    if (!(x > 0)) return {0, 1};
    if (std::isinf(x)) return {1, 0};
    const double r = d1 / d2 * x, k = 1 + r;
    if (std::isinf(k)) return {1, 0};
    return betaTails(r / k, 1 / k, d1 / 2, d2 / 2);
}
Tails binomialTails(double x, double n, double p) noexcept {
    if (x < 0) return {0, 1};
    if (x >= n) return {1, 0};
    if (p <= 0) return {1, 0};
    if (p >= 1) return {0, 1};
    return swapped(betaTails(p, 1 - p, x + 1, n - x));   // P(X > x) = I_p(x+1, n-x)
}
Tails poissonTails(double x, double lambda) noexcept {
    if (x < 0) return {0, 1};
    if (std::isinf(x)) return {1, 0};
    return swapped(gammaTails(x + 1, lambda));           // P(X <= x) = Q(x+1, lambda)
}
Tails geometricTails(double x, double p) noexcept {
    if (x < 1) return {0, 1};
    if (p >= 1 || std::isinf(x)) return {1, 0};
    const double l = x * std::log1p(-p);
    return {-std::expm1(l), std::exp(l)};
}
Tails hypergeometricTails(double x, double n, double M, double N) noexcept {
    const double lo = std::max(0.0, n + M - N), hi = std::min(n, M);
    if (x < lo) return {0, 1};
    if (x >= hi) return {1, 0};
    // Somma dal termine piu' vicino a x verso la coda lontana dalla media.
    const bool left = x * N <= n * M;
    double k = left ? x : x + 1, t = 1, sum = 1;
    const double first = hypergeometricTerm(k, n, M, N);
    for (long i = 0; i < 2000000; ++i) {
        if (left) { if (k <= lo) break; t *= (k / (M - k + 1)) * ((N - M - n + k) / (n - k + 1)); --k; }
        else { if (k >= hi) break; t *= ((M - k) / (k + 1)) * ((n - k) / (N - M - n + k + 1)); ++k; }
        sum += t;
        if (t <= sum * 1e-17) break;
    }
    return left ? fromLower(first * sum) : fromUpper(first * sum);
}

double normalQuantile(Tails target) noexcept {
    const bool left = target.lower <= target.upper;
    const double p = left ? target.lower : target.upper;
    if (!(p > 0)) return left ? -kInf : kInf;
    if (p == 0.5) return 0;
    // Stima iniziale (coda di Mills), poi Newton su log P(Z > z) (concava).
    double z = p > 0.1 ? 1.2533 * (1 - 2 * p) : std::sqrt(std::max(0.0, -2 * std::log(p * std::max(1.0, std::sqrt(-2 * std::log(p)) * kSqrtTwoPi))));
    for (int k = 0; k < 40; ++k) {
        const double up = normalTails(z).upper;
        if (!(up > 0)) { z *= 0.99; continue; }
        const double step = std::log(up / p) * up * kSqrtTwoPi * std::exp(0.5 * z * z);
        z += step;
        if (std::abs(step) <= 1e-16 * std::max(1.0, std::abs(z))) break;
    }
    return left ? -z : z;
}
double studentQuantile(Tails target, double df) noexcept {
    const bool left = target.lower <= target.upper;
    const double p = left ? target.lower : target.upper;
    if (!(p > 0)) return left ? -kInf : kInf;
    if (p == 0.5) return 0;
    const double x = solveTail([&](double v) { return studentTails(v, df).upper; }, [&](double v) { return studentPdf(v, df); }, p, false, 1);
    return left ? -x : x;
}
double chiQuantile(Tails target, double df) noexcept {
    const bool left = target.lower <= target.upper;
    const double p = left ? target.lower : target.upper;
    if (!(p > 0)) return left ? 0 : kInf;
    return solveTail([&](double v) { const Tails t = chiTails(v, df); return left ? t.lower : t.upper; }, [&](double v) { return chiPdf(v, df); }, p, left, df);
}
double fQuantile(Tails target, double d1, double d2) noexcept {
    const bool left = target.lower <= target.upper;
    const double p = left ? target.lower : target.upper;
    if (!(p > 0)) return left ? 0 : kInf;
    return solveTail([&](double v) { const Tails t = fTails(v, d1, d2); return left ? t.lower : t.upper; }, [&](double v) { return fPdf(v, d1, d2); }, p, left, 1);
}
bool lowerReaches(const Tails& t, double p) noexcept {
    // Tolleranza di una parte su 1E10, come le dieci cifre della calcolatrice (la
    // guida: «precisione ridotta con p di dieci o piu' cifre»). Prima era 1E-10
    // assoluto e un'area piu' piccola dava sempre 0 (N7).
    const double slack = 1e-10 * p;
    return p <= 0.5 ? t.lower >= p - slack : t.upper <= (1 - p) + slack;
}
} // namespace fx::distmath
