// Nucleo di Financial (v1.28.0): vedi financial.hpp e
// docs/reports/ANALISI_FONTI_v1.28.0.md (§4 voci FN, §5 decisioni Q, §7 formule).
#include "financial.hpp"
#include "expression.hpp"
#include "mode_codec.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace fx::fin {
namespace {
[[noreturn]] void argError(const std::string& what) { throw MathError("Argument ERROR: " + what); }
[[noreturn]] void mathError(const std::string& what) { throw MathError("Math ERROR: " + what); }
void need(bool ok, const char* what) { if (!ok) argError(what); }
bool integral(double v) { return std::isfinite(v) && v == std::floor(v); }
// Risultato come la calcolatrice: finito e sotto 1E100 (manuale 2-4).
double checked(double v, const char* what) {
    if (!std::isfinite(v) || std::abs(v) >= 1e100) mathError(what);
    return v;
}
} // namespace

// ================================================================ calendario
bool leapYear(int y) noexcept { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
int monthLength(int y, int m) noexcept {
    static const int len[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 0;
    return len[m - 1] + (m == 2 && leapYear(y) ? 1 : 0);
}
bool validDate(const Date& d, int minYear, int maxYear) noexcept {
    return d.y >= minYear && d.y <= maxYear && d.m >= 1 && d.m <= 12 && d.d >= 1 && d.d <= monthLength(d.y, d.m);
}
long dayNumber(const Date& d) noexcept {
    // Giorni dal 1/1/1901 (gli anni 1901-2099 sono tutti nel ciclo giuliano: 2000 e' bisestile).
    long n = 0;
    const int y = d.y - 1901;
    n += 365L * y + (y >= 0 ? y / 4 : -((-y + 3) / 4));
    for (int k = 1; k < d.m; ++k) n += monthLength(d.y, k);
    return n + d.d - 1;
}
Date fromDayNumber(long n) noexcept {
    Date r;
    long q = n >= 0 ? n / 1461 : -((-n + 1460) / 1461);   // cicli di quattro anni
    long rest = n - q * 1461;
    int y = 1901 + static_cast<int>(q) * 4;
    for (int k = 0; k < 3 && rest >= (leapYear(y) ? 366 : 365); ++k) { rest -= leapYear(y) ? 366 : 365; ++y; }
    int m = 1;
    while (m < 12 && rest >= monthLength(y, m)) { rest -= monthLength(y, m); ++m; }
    r.y = y; r.m = m; r.d = static_cast<int>(rest) + 1;
    return r;
}
int weekday(const Date& d) noexcept {
    const long n = dayNumber(d) + 2;                      // 1/1/1901: martedi' (2)
    return static_cast<int>(((n % 7) + 7) % 7);
}
const char* weekdayName(int w) noexcept {
    static const char* const n[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    return n[((w % 7) + 7) % 7];
}
std::string dateText(const Date& d) {
    char b[40];
    std::snprintf(b, sizeof b, "%02dM%02dD%04dY(%s)", d.m, d.d, d.y, validDate(d, 1, 9999) ? weekdayName(weekday(d)) : "---");
    return b;
}
long days360(const Date& a, const Date& b) noexcept {
    int d1 = a.d, d2 = b.d;
    const bool lastFeb1 = a.m == 2 && a.d == monthLength(a.y, 2);
    const bool lastFeb2 = b.m == 2 && b.d == monthLength(b.y, 2);
    if (lastFeb1 && lastFeb2) d2 = 30;                    // regola 1 (7-15)
    if (lastFeb1) d1 = 30;                                // regola 2
    if (d2 == 31 && d1 >= 30) d2 = 30;                    // regola 3
    if (d1 == 31) d1 = 30;                                // regola 4
    return (static_cast<long>(b.y) - a.y) * 360 + (static_cast<long>(b.m) - a.m) * 30 + (d2 - d1);
}
long daysBetween(const Date& a, const Date& b, bool days360Mode) {
    need(validDate(a) && validDate(b), "data 1/1/1901-31/12/2099");
    return days360Mode ? days360(a, b) : dayNumber(b) - dayNumber(a);
}
Date addDays(const Date& a, double days, bool days360Mode) {
    if (days360Mode) argError("d1+D e d1-D solo con Date Mode 365");
    need(validDate(a), "data 1/1/1901-31/12/2099");
    need(integral(days) && std::abs(days) <= 1e6, "D intero");
    const Date r = fromDayNumber(dayNumber(a) + static_cast<long>(days));
    need(validDate(r), "risultato fuori da 1/1/1901-31/12/2099");
    return r;
}

const char* colorName(Color c) noexcept {
    static const char* const n[] = {"Black", "Blue", "Red", "Magenta", "Green", "Cyan", "Yellow"};
    return n[static_cast<int>(c) % 7];
}

// ================================================================ interesse semplice
SimpleResult simple(double n, double rate, double pv, bool days360Mode) {
    const double si1 = n / (days360Mode ? 360.0 : 365.0) * pv * (rate / 100.0);
    return {checked(-si1, "SI fuori intervallo"), checked(-(pv + si1), "SFV fuori intervallo")};
}

// ================================================================ metodi iterativi (Q9)
namespace {
// Radice di f: Newton con la derivata numerica dal punto `start`, poi
// bisezione di ripiego sulla griglia [lo, hi] (cambio di segno piu' vicino a
// `start`). Il risultato x vale se |f(x)| <= 1E-9 * scale(x), con scale(x) la
// somma dei valori assoluti dei termini dell'equazione in x.
// v1.28.0 (E1, E3, fuzz_financial): la scala era la somma dei dati con un minimo
// fisso: con dati denormali (1E-321) ogni tasso andava bene, e con FV enorme (o
// PV = PMT = 0) un tasso lontano dalla radice dava un residuo «piccolo» rispetto a FV.
template <typename F, typename S> bool findRoot(F f, S scale, double start, double lo, double hi, double& out) {
    // Termini tutti nulli (anche per underflow): nessuna radice, non un residuo nullo.
    auto good = [&](double x, double y) { const double sc = scale(x); return std::isfinite(y) && sc > 0 && std::abs(y) <= 1e-9 * sc; };
    double x = start;
    for (int k = 0; k < 100; ++k) {
        const double y = f(x);
        if (!std::isfinite(y)) break;
        const double h = 1e-7 * std::max(1e-3, std::abs(x));
        const double d = (f(x + h) - f(x - h)) / (2 * h);
        if (!std::isfinite(d) || d == 0) break;
        const double next = x - y / d;
        if (!std::isfinite(next) || next <= lo || next > hi * 10) break;
        if (std::abs(next - x) <= 1e-14 * std::max(1.0, std::abs(x))) { x = next; break; }
        x = next;
    }
    {
        const double y = f(x);
        if (x > lo && good(x, y)) { out = x; return true; }
    }
    // Bisezione di ripiego: griglia piu' fitta vicino a 0 (cubi), 2 x 200 punti.
    std::vector<double> grid;
    grid.reserve(402);
    for (int k = 200; k >= 1; --k) { const double u = k / 200.0; grid.push_back(lo * u * u * u); }
    grid.push_back(0.0);
    for (int k = 1; k <= 200; ++k) { const double u = k / 200.0; grid.push_back(hi * u * u * u); }
    double bestA = 0, bestB = 0, bestDist = std::numeric_limits<double>::infinity();
    double fa = f(grid[0]);
    for (std::size_t k = 1; k < grid.size(); ++k) {
        const double fb = f(grid[k]);
        if (std::isfinite(fa) && std::isfinite(fb) && ((fa <= 0 && fb >= 0) || (fa >= 0 && fb <= 0))) {
            const double dist = std::abs((grid[k - 1] + grid[k]) / 2 - start);
            if (dist < bestDist) { bestDist = dist; bestA = grid[k - 1]; bestB = grid[k]; }
        }
        fa = fb;
    }
    if (!std::isfinite(bestDist)) return false;
    double a = bestA, b = bestB, fA = f(a);
    for (int k = 0; k < 200 && b - a > 1e-15 * std::max(1.0, std::abs(a)); ++k) {
        const double m = (a + b) / 2, fm = f(m);
        if ((fA <= 0 && fm <= 0) || (fA >= 0 && fm >= 0)) { a = m; fA = fm; } else b = m;
    }
    x = (a + b) / 2;
    if (!good(x, f(x))) return false;
    out = x;
    return true;
}
} // namespace

// ================================================================ interesse composto
const char* tvmName(TvmVar v) noexcept {
    static const char* const n[] = {"n", "I%", "PV", "PMT", "FV", "P/Y", "C/Y"};
    return n[static_cast<int>(v) % 7];
}
double& Tvm::at(TvmVar v) {
    switch (v) { case TvmVar::N: return n; case TvmVar::I: return i; case TvmVar::PV: return pv; case TvmVar::PMT: return pmt; case TvmVar::FV: return fv; case TvmVar::PY: return py; default: return cy; }
}
double Tvm::at(TvmVar v) const { return const_cast<Tvm*>(this)->at(v); }
double periodRate(double rate, double py, double cy) {
    need(std::isfinite(py) && std::isfinite(cy) && py > 0 && cy > 0, "P/Y>0, C/Y>0");
    need(std::isfinite(rate), "I%");
    if (py == cy) return rate / (100.0 * cy);
    const double base = 1 + rate / (100.0 * cy);
    if (base <= 0) mathError("tasso non valido");
    return std::pow(base, cy / py) - 1;
}
double rateFromPeriod(double i, double py, double cy) {
    if (py == cy) return i * 100.0 * cy;
    return (std::pow(1 + i, py / cy) - 1) * cy * 100.0;
}
namespace {
// alpha = (1 + iS)(1 - beta)/i, beta = (1 + i)^-n; con i = 0 alpha = n, beta = 1 (7-4).
void factors(double n, double i, bool begin, double& alpha, double& beta) {
    if (i == 0) { alpha = n; beta = 1; return; }
    const double l = n * std::log1p(i);
    beta = std::exp(-l);
    const double g = std::abs(i) < 1e-12 ? n * (1 - (n + 1) * i / 2) : -std::expm1(-l) / i;
    alpha = (1 + (begin ? i : 0.0)) * g;
}
} // namespace
double solve(TvmVar unknown, const Tvm& t, bool begin) {
    for (double v : {t.n, t.i, t.pv, t.pmt, t.fv}) need(std::isfinite(v), "valori finiti");
    if (unknown == TvmVar::PY || unknown == TvmVar::CY) argError("P/Y e C/Y non si risolvono");
    if (unknown == TvmVar::I) {
        need(t.n > 0, "n>0");
        need(t.py > 0 && t.cy > 0, "P/Y>0, C/Y>0");
        auto f = [&](double i) { double a = 0, b = 0; factors(t.n, i, begin, a, b); return t.pv + a * t.pmt + b * t.fv; };
        auto scale = [&](double i) { double a = 0, b = 0; factors(t.n, i, begin, a, b); return std::abs(t.pv) + std::abs(a * t.pmt) + std::abs(b * t.fv); };
        double i = 0;
        if (!findRoot(f, scale, 0.01, -0.99, 10.0, i)) mathError("I% non trovato");
        return checked(rateFromPeriod(i, t.py, t.cy), "I% fuori intervallo");
    }
    const double i = periodRate(t.i, t.py, t.cy);
    const double s = begin ? 1.0 : 0.0;
    if (unknown == TvmVar::N) {
        if (i == 0) {
            if (t.pmt == 0) mathError("PMT=0 con I%=0");
            return checked(-(t.pv + t.fv) / t.pmt, "n fuori intervallo");
        }
        const double g = (1 + i * s) * t.pmt;
        const double num = g - t.fv * i, den = g + t.pv * i;
        if (den == 0 || !(num / den > 0)) mathError("nessun numero di periodi");
        return checked(std::log(num / den) / std::log1p(i), "n fuori intervallo");
    }
    double a = 0, b = 0;
    factors(t.n, i, begin, a, b);
    switch (unknown) {
    case TvmVar::PV: return checked(-(a * t.pmt + b * t.fv), "PV fuori intervallo");
    case TvmVar::PMT:
        if (a == 0) mathError("n=0");
        return checked(-(t.pv + b * t.fv) / a, "PMT fuori intervallo");
    case TvmVar::FV:
        if (b == 0) mathError("FV non definito");
        return checked(-(t.pv + a * t.pmt) / b, "FV fuori intervallo");
    default: argError("variabile TVM");
    }
}

// ================================================================ flussi di cassa
namespace {
void needCash(const std::vector<double>& cash, std::size_t minimum) {
    need(!cash.empty(), "lista dei flussi vuota");
    need(cash.size() >= minimum, "almeno due flussi");
    need(cash.size() <= MaxCashFlows, "al piu' 255 flussi (n<=254)");
    for (double v : cash) need(std::isfinite(v), "flussi finiti");
}
double npvAt(double i, const std::vector<double>& cash, std::size_t count) {
    double s = 0;
    for (std::size_t k = 0; k < count; ++k) s += cash[k] * std::pow(1 + i, -static_cast<double>(k));
    return s;
}
} // namespace
double npv(double rate, const std::vector<double>& cash) {
    needCash(cash, 1);
    const double i = rate / 100.0;
    need(i > -1, "I%>-100");
    return checked(npvAt(i, cash, cash.size()), "NPV fuori intervallo");
}
double nfv(double rate, const std::vector<double>& cash) {
    const double v = npv(rate, cash);
    return checked(v * std::pow(1 + rate / 100.0, static_cast<double>(cash.size() - 1)), "NFV fuori intervallo");
}
double irr(const std::vector<double>& cash) {
    needCash(cash, 2);
    double scale = 0;
    bool positive = false, negative = false;
    for (double v : cash) { scale += std::abs(v); positive = positive || v > 0; negative = negative || v < 0; }
    // NPV = 0 ha una radice solo con flussi di segno diverso (E1: flussi di un solo segno davano un tasso qualsiasi).
    if (!positive || !negative) mathError("IRR non trovato");
    auto terms = [&](double x) { double t = 0; for (std::size_t k = 0; k < cash.size(); ++k) t += std::abs(cash[k]) * std::pow(1 + x, -static_cast<double>(k)); return t; };
    double i = 0;
    if (scale == 0 || !findRoot([&](double x) { return npvAt(x, cash, cash.size()); }, terms, 0.1, -0.99, 10.0, i)) mathError("IRR non trovato");
    return checked(i * 100, "IRR fuori intervallo");
}
double pbp(double rate, const std::vector<double>& cash) {
    needCash(cash, 1);
    if (cash[0] >= 0) return 0;
    const double i = rate / 100.0;
    need(i > -1, "I%>-100");
    double prev = cash[0];                               // NPV_0
    for (std::size_t k = 1; k < cash.size(); ++k) {
        const double next = prev + cash[k] * std::pow(1 + i, -static_cast<double>(k));
        if (prev <= 0 && next >= 0) {
            if (next == prev) return static_cast<double>(k - 1);
            return checked(static_cast<double>(k - 1) - prev / (next - prev), "PBP fuori intervallo");
        }
        prev = next;
    }
    mathError("il periodo di recupero supera i flussi");
}

// ================================================================ ammortamento
std::vector<AmortRow> amortRows(const Tvm& t, bool begin, int count) {
    for (double v : {t.i, t.pv, t.pmt}) need(std::isfinite(v), "valori finiti");
    const double i = periodRate(t.i, t.py, t.cy);           // i = I%'/100 (7-10)
    const double sign = t.pmt < 0 ? -1.0 : 1.0;
    std::vector<AmortRow> rows;
    rows.reserve(static_cast<std::size_t>(std::max(0, count)));
    double bal = t.pv;                                      // BAL_0 = PV
    for (int k = 1; k <= count; ++k) {
        AmortRow r{};
        if (begin && k == 1) { r.interest = 0; r.principal = t.pmt; }   // INT_1 = 0, PRN_1 = PMT
        else { r.interest = std::abs(bal * i) * sign; r.principal = t.pmt + bal * i; }
        bal += r.principal;
        r.balance = bal;
        rows.push_back(r);
    }
    return rows;
}
AmortResult amortization(double pm1, double pm2, const Tvm& t, bool begin) {
    need(integral(pm1) && integral(pm2) && pm1 >= 1 && pm2 >= pm1 && pm2 <= 9999, "1<=PM1<=PM2<=9999 interi");
    const auto rows = amortRows(t, begin, static_cast<int>(pm2));
    AmortResult r{};
    const std::size_t a = static_cast<std::size_t>(pm1) - 1, b = static_cast<std::size_t>(pm2) - 1;
    r.bal = rows[b].balance;
    r.interest = rows[a].interest;
    r.principal = rows[a].principal;
    for (std::size_t k = a; k <= b; ++k) { r.sumInterest += rows[k].interest; r.sumPrincipal += rows[k].principal; }
    for (double v : {r.bal, r.interest, r.principal, r.sumInterest, r.sumPrincipal}) checked(v, "ammortamento fuori intervallo");
    return r;
}

// ================================================================ conversione, costo
double toEff(double n, double apr) {
    need(n > 0 && std::isfinite(n) && std::isfinite(apr), "n>0");
    return checked((std::pow(1 + apr / (100.0 * n), n) - 1) * 100.0, "EFF fuori intervallo");
}
double toApr(double n, double eff) {
    need(n > 0 && std::isfinite(n) && std::isfinite(eff), "n>0");
    if (1 + eff / 100.0 < 0) mathError("EFF<-100");
    return checked(n * (std::pow(1 + eff / 100.0, 1.0 / n) - 1) * 100.0, "APR fuori intervallo");
}
double cost(double sellPrice, double marginPct) { return checked(sellPrice * (1 - marginPct / 100.0), "Cost fuori intervallo"); }
double sell(double costPrice, double marginPct) {
    if (marginPct == 100) mathError("Margin=100");
    return checked(costPrice / (1 - marginPct / 100.0), "Sell fuori intervallo");
}
double margin(double costPrice, double sellPrice) {
    if (sellPrice == 0) mathError("Sell=0");
    return checked((1 - costPrice / sellPrice) * 100.0, "Margin fuori intervallo");
}

// ================================================================ deprezzamento (7-15, 7-16)
const char* deprName(Depr m) noexcept {
    static const char* const n[] = {"SL", "FP", "SYD", "DB"};
    return n[static_cast<int>(m) % 4];
}
std::vector<DeprRow> depreciationTable(Depr m, double n, double rate, double pv, double fv, double y1) {
    need(integral(n) && n >= 1 && n <= MaxDeprYears, "n intero 1-99");
    need(integral(y1) && y1 >= 1 && y1 <= 12, "Y-1 intero 1-12");
    for (double v : {rate, pv, fv}) need(std::isfinite(v), "valori finiti");
    const int years = static_cast<int>(n);
    const bool extra = y1 != 12;
    const int rows = years + (extra ? 1 : 0);
    const double f1 = y1 / 12.0, fLast = (12 - y1) / 12.0;
    std::vector<DeprRow> out(static_cast<std::size_t>(rows));
    double rdv = pv - fv;                                   // valore ammortizzabile
    switch (m) {
    case Depr::SL:
        for (int j = 1; j <= rows; ++j) {
            double a = (pv - fv) / n;
            if (j == 1) a *= f1;
            else if (j == years + 1) a *= fLast;
            rdv -= a;
            out[static_cast<std::size_t>(j - 1)] = {a, rdv};
        }
        break;
    case Depr::FP:
    case Depr::DB: {
        const double r = m == Depr::FP ? rate / 100.0 : rate / (100.0 * n);
        for (int j = 1; j <= rows; ++j) {
            double a = 0;
            if (j == 1) a = pv * r * f1;
            else if (j == years + 1) a = rdv;               // FP_n+1 = RDV_n, RDV_n+1 = 0
            else a = (rdv + fv) * r;
            rdv = j == years + 1 ? 0.0 : rdv - a;
            out[static_cast<std::size_t>(j - 1)] = {a, rdv};
        }
        break;
    }
    case Depr::SYD: {
        const double z = n * (n + 1) / 2;
        const double n1 = n - y1 / 12.0;                    // n'
        const double ip = std::floor(n1), fp = n1 - ip;
        const double z1 = (ip + 1) * (ip + 2 * fp) / 2;     // Z'
        const double syd1 = n / z * f1 * (pv - fv);
        const double rest = pv - fv - syd1;
        for (int j = 1; j <= rows; ++j) {
            double a = 0;
            if (j == 1) a = syd1;
            else {
                if (z1 == 0) mathError("Z'=0");
                a = (n1 - j + 2) / z1 * rest;
                if (j == years + 1) a *= fLast;             // alla lettera (Q13)
            }
            rdv -= a;
            out[static_cast<std::size_t>(j - 1)] = {a, rdv};
        }
        break;
    }
    }
    for (const DeprRow& r : out) { checked(r.amount, "deprezzamento fuori intervallo"); checked(r.rdv, "RDV fuori intervallo"); }
    return out;
}
double depreciation(Depr m, double n, double rate, double pv, double fv, double j, double y1) {
    const auto rows = depreciationTable(m, n, rate, pv, fv, y1);
    need(integral(j) && j >= 1 && j <= static_cast<double>(rows.size()), y1 == 12 ? "j intero 1-n" : "j intero 1-(n+1)");
    return rows[static_cast<std::size_t>(j) - 1].amount;
}
double fpRate(double n, double pv, double fv) {
    need(integral(n) && n >= 1 && n <= MaxDeprYears, "n intero 1-99");
    need(std::isfinite(pv) && std::isfinite(fv) && pv != 0, "PV<>0");
    const double q = fv / pv;
    if (q < 0) mathError("FV/PV<0");
    return checked((1 - std::pow(q, 1.0 / n)) * 100.0, "I% fuori intervallo");
}

// ================================================================ obbligazioni (7-17…7-20)
namespace {
// Data della cedola k periodi prima del rimborso (Q15: giorno di d2, fine mese se d2 e' a fine mese).
Date couponBefore(const Date& d2, int k, int months) {
    long total = static_cast<long>(d2.y) * 12 + (d2.m - 1) - static_cast<long>(k) * months;
    Date c;
    c.y = static_cast<int>(total / 12);
    c.m = static_cast<int>(total % 12) + 1;
    const bool eom = d2.d == monthLength(d2.y, d2.m);
    c.d = eom ? monthLength(c.y, c.m) : std::min(d2.d, monthLength(c.y, c.m));
    return c;
}
void needBondDates(const Date& d1, const Date& d2) {
    need(validDate(d1, BondMinYear, BondMaxYear) && validDate(d2, BondMinYear, BondMaxYear), "data 1/1/1902-31/12/2097");
    need(dayNumber(d1) < dayNumber(d2), "d1<d2");
}
} // namespace
BondDays bondDays(const Date& d1, const Date& d2, bool semi, bool days360Mode) {
    needBondDates(d1, d2);
    const int months = semi ? 6 : 12;
    BondDays r;
    r.prd = days360Mode ? days360(d1, d2) : dayNumber(d2) - dayNumber(d1);
    const long day1 = dayNumber(d1);
    int k = 1;
    while (dayNumber(couponBefore(d2, k, months)) > day1) ++k;
    r.prev = couponBefore(d2, k, months);
    r.next = couponBefore(d2, k - 1, months);
    r.n = k;
    if (days360Mode) {
        r.d = 360.0 / (semi ? 2 : 1);
        r.a = static_cast<double>(days360(r.prev, d1));
    } else {
        r.d = static_cast<double>(dayNumber(r.next) - dayNumber(r.prev));
        r.a = static_cast<double>(day1 - dayNumber(r.prev));
    }
    r.b = r.d - r.a;
    return r;
}
std::vector<Date> couponDates(const Date& d1, const Date& d2, bool semi) {
    const BondDays b = bondDays(d1, d2, semi, false);
    std::vector<Date> out;
    for (int k = 0; k < b.n; ++k) out.push_back(couponBefore(d2, k, semi ? 6 : 12));
    return out;
}
namespace {
double priceAt(const BondDays& b, double rdv, double cpn, double yld, double m) {
    const double c = cpn / m, y = 1 + yld / (100.0 * m), f = b.b / b.d;
    double prc = 0;
    if (b.n == 1) prc = -(rdv + c) / (1 + f * yld / (100.0 * m));
    else {
        prc = -rdv / std::pow(y, b.n - 1 + f);
        for (int k = 1; k <= b.n; ++k) prc -= c / std::pow(y, k - 1 + f);
    }
    return prc + b.a / b.d * c;
}
} // namespace
BondPrice bondPrice(const Date& d1, const Date& d2, double rdv, double cpn, double yld, bool semi, bool days360Mode) {
    need(std::isfinite(rdv) && std::isfinite(cpn) && std::isfinite(yld) && rdv >= 0 && cpn >= 0, "RDV>=0, CPN>=0");
    const double m = semi ? 2 : 1;
    if (1 + yld / (100.0 * m) <= 0) mathError("YLD fuori dominio");
    const BondDays b = bondDays(d1, d2, semi, days360Mode);
    if (b.d <= 0) mathError("D=0");
    BondPrice p{};
    p.prc = checked(priceAt(b, rdv, cpn, yld, m), "PRC fuori intervallo");
    p.accrued = -b.a / b.d * cpn / m;
    p.cst = checked(p.prc + p.accrued, "CST fuori intervallo");
    return p;
}
double bondYield(const Date& d1, const Date& d2, double rdv, double cpn, double prc, bool semi, bool days360Mode) {
    need(std::isfinite(rdv) && std::isfinite(cpn) && std::isfinite(prc) && rdv >= 0 && cpn >= 0, "RDV>=0, CPN>=0");
    const double m = semi ? 2 : 1;
    const BondDays b = bondDays(d1, d2, semi, days360Mode);
    if (b.d <= 0) mathError("D=0");
    auto f = [&](double yld) { return priceAt(b, rdv, cpn, yld, m) - prc; };
    // termini del prezzo: rimborso e cedole scontati, rateo, PRC
    auto scale = [&](double yld) {
        const double c = cpn / m, g = 1 + yld / (100.0 * m), fr = b.b / b.d;
        double t = std::abs(prc) + b.a / b.d * c + rdv * std::pow(g, -(b.n - 1 + fr));
        for (int k = 1; k <= b.n; ++k) t += c * std::pow(g, -(k - 1 + fr));
        return t;
    };
    double y = 0;
    if (rdv + cpn + std::abs(prc) == 0 || !findRoot(f, scale, cpn > 0 ? cpn : 5.0, -99.0 * m, 1000.0, y)) mathError("YLD non trovato");
    return checked(y, "YLD fuori intervallo");
}

// ================================================================ stato
Page pageOf(Calc c) noexcept {
    switch (c) {
    case Calc::SI: case Calc::SFV: return Page::Simple;
    case Calc::N: case Calc::I: case Calc::PV: case Calc::PMT: case Calc::FV: return Page::Compound;
    case Calc::NPV: case Calc::IRR: case Calc::PBP: case Calc::NFV: return Page::Cash;
    case Calc::BAL: case Calc::INT: case Calc::PRN: case Calc::SINT: case Calc::SPRN: return Page::Amort;
    case Calc::EFF: case Calc::APR: return Page::Convert;
    case Calc::COST: case Calc::SELL: case Calc::MARGIN: return Page::Cost;
    case Calc::PRD: case Calc::ADD: case Calc::SUB: return Page::Days;
    case Calc::SL: case Calc::FP: case Calc::FPI: case Calc::SYD: case Calc::DB: return Page::Depr;
    case Calc::PRC: case Calc::YLD: return Page::Bond;
    default: return Page::Menu;
    }
}
bool hasGraph(Calc c) noexcept {
    switch (pageOf(c)) {
    case Page::Simple: case Page::Compound: case Page::Cash: case Page::Amort: case Page::Depr: case Page::Bond: return true;
    default: return false;
    }
}
bool State::operator==(const State& o) const noexcept {
    return set == o.set && page == o.page && menuScreen == o.menuScreen && last == o.last && smplN == o.smplN && smplI == o.smplI &&
           smplPV == o.smplPV && cashI == o.cashI && cashList == o.cashList && pm1 == o.pm1 && pm2 == o.pm2 && cnvN == o.cnvN &&
           cnvI == o.cnvI && cst == o.cst && sel == o.sel && mrg == o.mrg && d1 == o.d1 && d2 == o.d2 && daysD == o.daysD &&
           dprN == o.dprN && dprI == o.dprI && dprPV == o.dprPV && dprFV == o.dprFV && dprJ == o.dprJ && dprY1 == o.dprY1 &&
           b1 == o.b1 && b2 == o.b2 && rdv == o.rdv && cpn == o.cpn && prc == o.prc && yld == o.yld && pendingCash == o.pendingCash;
}
void reset(State& s) { s = State{}; }

namespace {
void putDate(codec::Writer& w, const Date& d) { w.u16(static_cast<std::uint16_t>(d.y)); w.u8(static_cast<std::uint8_t>(d.m)); w.u8(static_cast<std::uint8_t>(d.d)); }
Date getDate(codec::Reader& r) { Date d; d.y = r.u16(); d.m = r.u8(); d.d = r.u8(); return d; }
// Date della sezione: anno 1901-2099, mese 1-12, giorno 1-31 (il giorno impossibile si rifiuta al calcolo, Q21).
bool sectionDate(const Date& d) { return d.y >= DaysMinYear && d.y <= DaysMaxYear && d.m >= 1 && d.m <= 12 && d.d >= 1 && d.d <= 31; }
} // namespace
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(2);
    w.u8(static_cast<std::uint8_t>((s.set.begin ? 1 : 0) | (s.set.days360 ? 2 : 0) | (s.set.semi ? 4 : 0)));
    w.u8(static_cast<std::uint8_t>(s.set.color));
    w.u8(static_cast<std::uint8_t>(s.page));
    w.u8(s.menuScreen);
    w.u8(static_cast<std::uint8_t>(s.last));
    for (double v : {s.smplN, s.smplI, s.smplPV, s.cashI}) w.f64(v);
    w.u8(s.cashList);
    for (double v : {s.pm1, s.pm2, s.cnvN, s.cnvI, s.cst, s.sel, s.mrg}) w.f64(v);
    putDate(w, s.d1);
    putDate(w, s.d2);
    w.f64(s.daysD);
    for (double v : {s.dprN, s.dprI, s.dprPV, s.dprFV, s.dprJ, s.dprY1}) w.f64(v);
    putDate(w, s.b1);
    putDate(w, s.b2);
    for (double v : {s.rdv, s.cpn, s.prc, s.yld}) w.f64(v);
    w.u16(static_cast<std::uint16_t>(s.pendingCash.size()));
    for (double v : s.pendingCash) w.f64(v);
}
bool decode(State& s, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    const std::uint8_t ver = r.u8();
    State t;
    if (ver == 1) {
        // v1.17.0: begin, n I% PV dell'interesse semplice, I% dei flussi, PM1 PM2, n I% della
        // conversione, m1 d1 y1 m2 d2 y2, flussi (Q19: vanno in List 1 alla prima apertura).
        const std::uint8_t b = r.u8();
        for (double* v : {&t.smplN, &t.smplI, &t.smplPV, &t.cashI, &t.pm1, &t.pm2, &t.cnvN, &t.cnvI}) *v = r.f64();
        double dates[6];
        for (double& v : dates) v = r.f64();
        const std::size_t n = r.u16();
        if (n > 999) return false;
        t.pendingCash.assign(n, 0);
        for (double& v : t.pendingCash) v = r.f64();
        if (!r.end() || b > 1) return false;
        for (double v : {t.smplN, t.smplI, t.smplPV, t.cashI, t.pm1, t.pm2, t.cnvN, t.cnvI}) if (!std::isfinite(v)) return false;
        for (double v : dates) if (!std::isfinite(v)) return false;
        for (double v : t.pendingCash) if (!std::isfinite(v)) return false;
        t.set.begin = b == 1;
        auto dateOf = [](double m, double d, double y, Date& out) {
            Date x;
            if (!(m >= 1 && m <= 12 && d >= 1 && d <= 31 && y >= DaysMinYear && y <= DaysMaxYear)) return;
            x.m = static_cast<int>(m); x.d = static_cast<int>(d); x.y = static_cast<int>(y);
            if (x.m == m && x.d == d && x.y == y && validDate(x)) out = x;
        };
        dateOf(dates[0], dates[1], dates[2], t.d1);
        dateOf(dates[3], dates[4], dates[5], t.d2);
        s = std::move(t);
        return true;
    }
    if (ver != 2) return false;
    const std::uint8_t flags = r.u8(), color = r.u8(), page = r.u8(), menu = r.u8(), last = r.u8();
    for (double* v : {&t.smplN, &t.smplI, &t.smplPV, &t.cashI}) *v = r.f64();
    t.cashList = r.u8();
    for (double* v : {&t.pm1, &t.pm2, &t.cnvN, &t.cnvI, &t.cst, &t.sel, &t.mrg}) *v = r.f64();
    t.d1 = getDate(r);
    t.d2 = getDate(r);
    t.daysD = r.f64();
    for (double* v : {&t.dprN, &t.dprI, &t.dprPV, &t.dprFV, &t.dprJ, &t.dprY1}) *v = r.f64();
    t.b1 = getDate(r);
    t.b2 = getDate(r);
    for (double* v : {&t.rdv, &t.cpn, &t.prc, &t.yld}) *v = r.f64();
    const std::size_t n = r.u16();
    if (n > 999) return false;
    t.pendingCash.assign(n, 0);
    for (double& v : t.pendingCash) v = r.f64();
    if (!r.end() || flags > 7 || color >= static_cast<std::uint8_t>(Color::Count) || page >= static_cast<std::uint8_t>(Page::Count) || menu > 1 ||
        last >= static_cast<std::uint8_t>(Calc::Count) || t.cashList < 1 || t.cashList > 26)
        return false;
    for (double v : {t.smplN, t.smplI, t.smplPV, t.cashI, t.pm1, t.pm2, t.cnvN, t.cnvI, t.cst, t.sel, t.mrg, t.daysD, t.dprN, t.dprI, t.dprPV,
                     t.dprFV, t.dprJ, t.dprY1, t.rdv, t.cpn, t.prc, t.yld})
        if (!std::isfinite(v)) return false;
    for (double v : t.pendingCash) if (!std::isfinite(v)) return false;
    for (const Date* d : {&t.d1, &t.d2, &t.b1, &t.b2}) if (!sectionDate(*d)) return false;
    t.set.begin = flags & 1;
    t.set.days360 = (flags & 2) != 0;
    t.set.semi = (flags & 4) != 0;
    t.set.color = static_cast<Color>(color);
    t.page = static_cast<Page>(page);
    t.menuScreen = menu;
    t.last = static_cast<Calc>(last);
    s = std::move(t);
    return true;
}
bool decode(State& s, std::uint16_t sectionVersion, const std::uint8_t* data, std::size_t size) {
    if (sectionVersion < 1 || sectionVersion > SectionVersion || size == 0 || data[0] != sectionVersion) return false;
    return decode(s, data, size);
}

// ================================================================ calcolo delle pagine
namespace {
Line line(const char* name, double v) { Line l; l.name = name; l.value = v; return l; }
Line dateLine(const char* name, const Date& d) { Line l; l.name = name; l.isDate = true; l.date = d; return l; }
} // namespace
Result compute(State& s, Tvm& t, Calc c, const std::vector<double>& cash) {
    Result res;
    res.calc = c;
    auto& L = res.lines;
    switch (c) {
    case Calc::SI: L.push_back(line("SI", simple(s.smplN, s.smplI, s.smplPV, s.set.days360).si)); break;
    case Calc::SFV: L.push_back(line("SFV", simple(s.smplN, s.smplI, s.smplPV, s.set.days360).sfv)); break;
    case Calc::N: case Calc::I: case Calc::PV: case Calc::PMT: case Calc::FV: {
        const auto var = static_cast<TvmVar>(static_cast<int>(c) - static_cast<int>(Calc::N));
        const double v = solve(var, t, s.set.begin);
        t.at(var) = v;
        L.push_back(line(tvmName(var), v));
        break;
    }
    case Calc::NPV: L.push_back(line("NPV", npv(s.cashI, cash))); break;
    case Calc::IRR: L.push_back(line("IRR", irr(cash))); break;
    case Calc::PBP: L.push_back(line("PBP", pbp(s.cashI, cash))); break;
    case Calc::NFV: L.push_back(line("NFV", nfv(s.cashI, cash))); break;
    case Calc::BAL: case Calc::INT: case Calc::PRN: case Calc::SINT: case Calc::SPRN: {
        const AmortResult a = amortization(s.pm1, s.pm2, t, s.set.begin);
        static const char* const names[] = {"BAL", "INT", "PRN", "\xCE\xA3" "INT", "\xCE\xA3" "PRN"};
        const double vals[] = {a.bal, a.interest, a.principal, a.sumInterest, a.sumPrincipal};
        const int k = static_cast<int>(c) - static_cast<int>(Calc::BAL);
        L.push_back(line(names[k], vals[k]));
        break;
    }
    case Calc::EFF: L.push_back(line("EFF", toEff(s.cnvN, s.cnvI))); break;
    case Calc::APR: L.push_back(line("APR", toApr(s.cnvN, s.cnvI))); break;
    case Calc::COST: s.cst = cost(s.sel, s.mrg); L.push_back(line("Cst", s.cst)); break;
    case Calc::SELL: s.sel = sell(s.cst, s.mrg); L.push_back(line("Sel", s.sel)); break;
    case Calc::MARGIN: s.mrg = margin(s.cst, s.sel); L.push_back(line("Mrg", s.mrg)); break;
    case Calc::PRD: L.push_back(line("PRD", static_cast<double>(daysBetween(s.d1, s.d2, s.set.days360)))); break;
    case Calc::ADD: L.push_back(dateLine("d1+D", addDays(s.d1, s.daysD, s.set.days360))); break;
    case Calc::SUB: L.push_back(dateLine("d1-D", addDays(s.d1, -s.daysD, s.set.days360))); break;
    case Calc::SL: case Calc::FP: case Calc::SYD: case Calc::DB: {
        const Depr m = c == Calc::SL ? Depr::SL : c == Calc::FP ? Depr::FP : c == Calc::SYD ? Depr::SYD : Depr::DB;
        L.push_back(line(deprName(m), depreciation(m, s.dprN, s.dprI, s.dprPV, s.dprFV, s.dprJ, s.dprY1)));
        break;
    }
    case Calc::FPI: s.dprI = fpRate(s.dprN, s.dprPV, s.dprFV); L.push_back(line("I%", s.dprI)); break;
    case Calc::PRC: {
        const BondPrice p = bondPrice(s.b1, s.b2, s.rdv, s.cpn, s.yld, s.set.semi, s.set.days360);
        s.prc = p.prc;
        L.push_back(line("PRC", p.prc));
        L.push_back(line("INT", p.accrued));
        L.push_back(line("CST", p.cst));
        break;
    }
    case Calc::YLD: s.yld = bondYield(s.b1, s.b2, s.rdv, s.cpn, s.prc, s.set.semi, s.set.days360); L.push_back(line("YLD", s.yld)); break;
    default: argError("calcolo sconosciuto");
    }
    s.last = c;
    s.page = pageOf(c);
    return res;
}

// ================================================================ grafici
namespace {
void window(Graph& g) {
    if (g.marks.empty()) return;
    // E2 (fuzz_financial, fase 4): con n grande e tasso alto i saldi di Amortization superavano
    // il double: segni e finestra infiniti. Come la calcolatrice, oltre 1E100 e' Math ERROR.
    for (const Mark& m : g.marks) { checked(m.t, "grafico fuori intervallo"); checked(m.v, "grafico fuori intervallo"); }
    double t0 = g.marks.front().t, t1 = t0, v0 = 0, v1 = 0;
    for (const Mark& m : g.marks) { t0 = std::min(t0, m.t); t1 = std::max(t1, m.t); v0 = std::min(v0, m.v); v1 = std::max(v1, m.v); }
    g.xmin = t0 - 0.5;
    g.xmax = t1 + 0.5;
    if (v0 == 0 && v1 == 0) { v0 = -1; v1 = 1; }
    const double pad = (v1 - v0) * 0.12;
    g.ymin = v0 - pad;
    g.ymax = v1 + pad;
}
TraceItem item(double t, double v, const char* n0, double x0, const char* n1 = nullptr, double x1 = 0, const char* n2 = nullptr, double x2 = 0) {
    TraceItem it;
    it.t = t; it.v = v;
    it.name = {n0, n1, n2};
    it.value = {x0, x1, x2};
    it.count = static_cast<std::uint8_t>(n2 ? 3 : n1 ? 2 : 1);
    return it;
}
// Indici 0…count-1 campionati per tenere al piu' MaxGraphMarks tempi (Q8); l'ultimo c'e' sempre.
std::vector<long> samples(long count) {
    const long step = std::max<long>(1, (count + static_cast<long>(MaxGraphMarks) - 1) / static_cast<long>(MaxGraphMarks));
    std::vector<long> out;
    for (long k = 0; k < count; k += step) out.push_back(k);
    if (count > 0 && out.back() != count - 1) out.push_back(count - 1);
    return out;
}
} // namespace
Graph graph(const State& s, const Tvm& t, Calc c, const std::vector<double>& cash) {
    Graph g;
    switch (pageOf(c)) {
    case Page::Simple: {
        const SimpleResult r = simple(s.smplN, s.smplI, s.smplPV, s.set.days360);
        g.marks = {{Mark::Bar, 0, s.smplPV}, {Mark::Bar, 1, r.sfv}, {Mark::Square, 1, r.si}};
        g.trace = {item(0, s.smplPV, "PV", s.smplPV), item(1, r.si, "SI", r.si), item(1, r.sfv, "SFV", r.sfv)};
        break;
    }
    case Page::Compound: {
        for (double v : {t.n, t.pv, t.pmt, t.fv}) need(std::isfinite(v), "valori finiti");
        need(t.n >= 0 && t.n <= 1e6, "n 0-1E6");
        const long periods = std::max<long>(1, static_cast<long>(std::ceil(t.n - 1e-9)));
        for (long k : samples(periods + 1)) {
            const bool first = k == 0, lastK = k == periods;
            const bool pay = s.set.begin ? !lastK : !first;
            double v = (first ? t.pv : 0) + (pay ? t.pmt : 0) + (lastK ? t.fv : 0);
            g.marks.push_back({Mark::Bar, static_cast<double>(k), v});
            const double kd = static_cast<double>(k);
            if (first) g.trace.push_back(pay ? item(kd, v, "n", kd, "PV", t.pv, "PMT", t.pmt) : item(kd, v, "n", kd, "PV", t.pv));
            else if (lastK) g.trace.push_back(pay ? item(kd, v, "n", kd, "PMT", t.pmt, "FV", t.fv) : item(kd, v, "n", kd, "FV", t.fv));
            else g.trace.push_back(item(kd, v, "n", kd, "PMT", t.pmt));
        }
        break;
    }
    case Page::Cash: {
        needCash(cash, 1);
        for (long kk : samples(static_cast<long>(cash.size()))) {
            const std::size_t k = static_cast<std::size_t>(kk);
            g.marks.push_back({Mark::Bar, static_cast<double>(k), cash[k]});
            g.trace.push_back(item(static_cast<double>(k), cash[k], "n", static_cast<double>(k), "CF", cash[k]));
        }
        break;
    }
    case Page::Amort: {
        need(std::isfinite(t.n), "n finito");
        const double count = std::max(std::max(1.0, std::round(t.n)), std::isfinite(s.pm2) ? s.pm2 : 1.0);
        need(count <= 9999, "n<=9999");
        const auto rows = amortRows(t, s.set.begin, static_cast<int>(count));
        g.joined = true;
        g.marks.push_back({Mark::Point, 0, t.pv});
        for (long kk : samples(static_cast<long>(rows.size()))) {
            const std::size_t k = static_cast<std::size_t>(kk);
            const double kd = static_cast<double>(k + 1);
            g.marks.push_back({Mark::Point, kd, rows[k].balance});
            g.trace.push_back(item(kd, rows[k].balance, "n", kd, "INT", rows[k].interest, "PRN", rows[k].principal));
        }
        break;
    }
    case Page::Depr: {
        const Depr m = c == Calc::SL ? Depr::SL : c == Calc::SYD ? Depr::SYD : c == Calc::DB ? Depr::DB : Depr::FP;
        const auto rows = depreciationTable(m, s.dprN, s.dprI, s.dprPV, s.dprFV, s.dprY1);
        for (std::size_t j = 0; j < rows.size(); ++j) {
            const double jd = static_cast<double>(j + 1);
            g.marks.push_back({Mark::Bar, jd, rows[j].rdv});
            g.marks.push_back({Mark::Square, jd, rows[j].amount});
            g.trace.push_back(item(jd, rows[j].amount, "j", jd, deprName(m), rows[j].amount, "RDV", rows[j].rdv));
        }
        break;
    }
    case Page::Bond: {
        const BondDays b = bondDays(s.b1, s.b2, s.set.semi, s.set.days360);
        const BondPrice p = bondPrice(s.b1, s.b2, s.rdv, s.cpn, s.yld, s.set.semi, s.set.days360);
        const double m = s.set.semi ? 2 : 1, c1 = s.cpn / m, f = b.b / b.d;
        g.marks.push_back({Mark::Bar, 0, p.cst});
        g.trace.push_back(item(0, p.cst, "PRC", p.prc, "INT", p.accrued, "CST", p.cst));
        g.trace.back().dateItem = true;
        g.trace.back().date = s.b1;
        for (long kk : samples(b.n)) {
            const long k = kk + 1;
            const double tk = static_cast<double>(k - 1) + f;
            TraceItem it;
            if (k == b.n) {
                g.marks.push_back({Mark::Bar, tk, s.rdv + c1});
                it = item(tk, s.rdv + c1, "CPN", c1, "RDV", s.rdv);
            } else {
                g.marks.push_back({Mark::Square, tk, c1});
                it = item(tk, c1, "CPN", c1);
            }
            it.dateItem = true;
            it.date = couponBefore(s.b2, static_cast<int>(b.n - k), s.set.semi ? 6 : 12);
            g.trace.push_back(it);
        }
        break;
    }
    default: return g;
    }
    window(g);
    return g;
}

// ================================================================ file .pcfin
bool FileData::operator==(const FileData& o) const noexcept {
    const Tvm& a = tvm;
    const Tvm& b = o.tvm;
    return state == o.state && a.n == b.n && a.i == b.i && a.pv == b.pv && a.pmt == b.pmt && a.fv == b.fv && a.py == b.py && a.cy == b.cy;
}
std::vector<std::uint8_t> encodeFile(const FileData& f) {
    std::vector<std::uint8_t> sec, out;
    encode(f.state, sec);
    codec::Writer w{out};
    w.blob(sec);
    const Tvm& t = f.tvm;
    for (double d : {t.n, t.i, t.pv, t.pmt, t.fv, t.py, t.cy}) w.f64(d);
    return out;
}
bool decodeFile(const std::uint8_t* data, std::size_t size, FileData& out) {
    codec::Reader r{data, size};
    const auto sec = r.blob(64 * 1024);
    FileData f;
    Tvm& t = f.tvm;
    for (double* d : {&t.n, &t.i, &t.pv, &t.pmt, &t.fv, &t.py, &t.cy}) *d = r.f64();
    if (!r.end() || sec.empty() || sec[0] > FileVersion || !decode(f.state, sec.data(), sec.size())) return false;
    for (double d : {t.n, t.i, t.pv, t.pmt, t.fv, t.py, t.cy}) if (!std::isfinite(d)) return false;
    if (!(t.py > 0) || !(t.cy > 0)) return false;
    out = std::move(f);
    return true;
}
} // namespace fx::fin
