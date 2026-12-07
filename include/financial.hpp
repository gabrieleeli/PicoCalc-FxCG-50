#pragma once
// Nucleo di Financial (v1.28.0, parita' del capitolo 7 della fx-CG50; solo
// Pimoroni Pico Plus 2 W). Un solo motore finanziario: la modalita', le
// funzioni di Run-Matrix (Smpl_…, Cmpd_…, Cash_…, Amt_…, Cnvt_…, Cost/Sell/
// Margin, Days_Prd, Bond_…, via calc_library ed expression.cpp) e la libreria
// `fx` di Program usano queste funzioni. Formule scritte dal manuale (solo come
// descrizione del comportamento) e verificate con il riferimento Python
// indipendente tests/financial_reference.py (voci FN di
// docs/reports/ANALISI_FONTI_v1.28.0.md). Le variabili TVM n, I%, PV, PMT, FV,
// P/Y, C/Y sono le variabili di modo del workspace (VARS › FINANCE).
//
// Errori: MathError con "Math ERROR: …" per i calcoli impossibili e
// "Argument ERROR: …" per gli ingressi fuori dal campo (Q16).
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::fin {
constexpr std::uint16_t SectionVersion = 2;   // sezione 0x010B (la v1 della v1.17.0 si legge)
constexpr std::uint16_t FileVersion = 2;      // .pcfin (i v1 si leggono)

// ---------------------------------------------------------------- calendario
struct Date {
    int y{1997}, m{1}, d{1};
    bool operator==(const Date& o) const noexcept { return y == o.y && m == o.m && d == o.d; }
};
constexpr int DaysMinYear = 1901, DaysMaxYear = 2099;   // Days Calculation (7-14)
constexpr int BondMinYear = 1902, BondMaxYear = 2097;   // Bond Calculation (7-19)
bool leapYear(int y) noexcept;
int monthLength(int y, int m) noexcept;
bool validDate(const Date& d, int minYear = DaysMinYear, int maxYear = DaysMaxYear) noexcept;
// Numero del giorno: 0 = 1/1/1901 (martedi'). Non controlla l'intervallo.
long dayNumber(const Date& d) noexcept;
Date fromDayNumber(long n) noexcept;
int weekday(const Date& d) noexcept;                     // 0 domenica … 6 sabato
const char* weekdayName(int w) noexcept;                  // "SUN"…"SAT"
std::string dateText(const Date& d);                      // "01M01D1997Y(WED)"
// Giorni da a a b con le regole dei 360 giorni (7-15, FN-60).
long days360(const Date& a, const Date& b) noexcept;
// PRD di Days Calculation: controlla l'intervallo 1901-2099 (Argument ERROR).
long daysBetween(const Date& a, const Date& b, bool days360Mode);
// d1 + D (D intero; con 360 giorni: Argument ERROR, FN-61; risultato nel campo 1901-2099).
Date addDays(const Date& a, double days, bool days360Mode);

// ---------------------------------------------------------------- SET UP
enum class Color : std::uint8_t { Black = 0, Blue, Red, Magenta, Green, Cyan, Yellow, Count };
const char* colorName(Color c) noexcept;
struct Settings {
    bool begin{false};          // Payment: BEGIN / END
    bool days360{false};        // Date Mode: 365 / 360
    bool semi{false};           // Periods/YR.: Annual / Semi
    Color color{Color::Blue};   // Graph Color
    bool operator==(const Settings& o) const noexcept { return begin == o.begin && days360 == o.days360 && semi == o.semi && color == o.color; }
};

// ---------------------------------------------------------------- interesse semplice
struct SimpleResult { double si, sfv; };
SimpleResult simple(double n, double rate, double pv, bool days360Mode);

// ---------------------------------------------------------------- interesse composto (TVM)
enum class TvmVar : std::uint8_t { N = 0, I = 1, PV = 2, PMT = 3, FV = 4, PY = 5, CY = 6 };
const char* tvmName(TvmVar v) noexcept;              // "n", "I%", "PV"...
struct Tvm {
    double n{0}, i{0}, pv{0}, pmt{0}, fv{0}, py{12}, cy{12};
    double& at(TvmVar v);
    double at(TvmVar v) const;
};
double periodRate(double rate, double py, double cy);          // i per periodo di pagamento
double rateFromPeriod(double i, double py, double cy);         // I% dal tasso per periodo
// Risolve n, I%, PV, PMT o FV con il pagamento all'inizio (begin) o alla fine.
double solve(TvmVar unknown, const Tvm& t, bool begin);

// ---------------------------------------------------------------- flussi di cassa
constexpr std::size_t MaxCashFlows = 255;           // n fino a 254 (7-7)
double npv(double rate, const std::vector<double>& cash);
double nfv(double rate, const std::vector<double>& cash);
double irr(const std::vector<double>& cash);
double pbp(double rate, const std::vector<double>& cash);

// ---------------------------------------------------------------- ammortamento
struct AmortResult { double bal, interest, principal, sumInterest, sumPrincipal; };
AmortResult amortization(double pm1, double pm2, const Tvm& t, bool begin);
// Riga k (k >= 1): interesse, capitale e saldo dopo la rata k.
struct AmortRow { double interest, principal, balance; };
std::vector<AmortRow> amortRows(const Tvm& t, bool begin, int count);

// ---------------------------------------------------------------- conversione, costo
double toEff(double n, double apr);
double toApr(double n, double eff);
double cost(double sell, double margin);
double sell(double cost, double margin);
double margin(double cost, double sell);

// ---------------------------------------------------------------- deprezzamento
enum class Depr : std::uint8_t { SL = 0, FP, SYD, DB };
const char* deprName(Depr m) noexcept;              // "SL", "FP", "SYD", "DB"
constexpr int MaxDeprYears = 99;
struct DeprRow { double amount, rdv; };
// Righe j = 1…n (n+1 con Y-1 != 12); Argument ERROR per n, Y-1 fuori dal campo.
std::vector<DeprRow> depreciationTable(Depr m, double n, double rate, double pv, double fv, double y1);
double depreciation(Depr m, double n, double rate, double pv, double fv, double j, double y1);
double fpRate(double n, double pv, double fv);      // I% di FP (Q12)

// ---------------------------------------------------------------- obbligazioni
struct BondDays {
    long prd{0};        // giorni da d1 a d2 (Date Mode)
    int n{0};           // cedole da d1 (escluso) a d2 (compreso)
    double a{0}, b{0}, d{0};
    Date prev, next;    // cedola precedente (<= d1) e seguente (> d1)
};
BondDays bondDays(const Date& d1, const Date& d2, bool semi, bool days360Mode);
// Date delle cedole ricevute dal rimborso all'indietro (MEMO, EXE: CPD).
std::vector<Date> couponDates(const Date& d1, const Date& d2, bool semi);
struct BondPrice { double prc, accrued, cst; };     // PRC, INT, CST
BondPrice bondPrice(const Date& d1, const Date& d2, double rdv, double cpn, double yld, bool semi, bool days360Mode);
double bondYield(const Date& d1, const Date& d2, double rdv, double cpn, double prc, bool semi, bool days360Mode);

// ---------------------------------------------------------------- stato della modalita'
enum class Page : std::uint8_t { Menu = 0, Simple, Compound, Cash, Amort, Convert, Cost, Days, Depr, Bond, Count };
// Calcoli dei F-tasti (anche per riaprire il risultato dalla striscia di eActivity).
enum class Calc : std::uint8_t {
    None = 0, SI, SFV, N, I, PV, PMT, FV, NPV, IRR, PBP, NFV, BAL, INT, PRN, SINT, SPRN, EFF, APR,
    COST, SELL, MARGIN, PRD, ADD, SUB, SL, FP, FPI, SYD, DB, PRC, YLD, Count
};
Page pageOf(Calc c) noexcept;
bool hasGraph(Calc c) noexcept;
struct State {
    Settings set;
    Page page{Page::Menu};
    std::uint8_t menuScreen{0};          // Financial(1/2) o (2/2)
    Calc last{Calc::None};               // ultimo calcolo riuscito
    double smplN{0}, smplI{0}, smplPV{0};
    double cashI{0};
    std::uint8_t cashList{1};            // Csh = List n (1…26)
    double pm1{0}, pm2{0};
    double cnvN{0}, cnvI{0};
    double cst{0}, sel{0}, mrg{0};
    Date d1, d2;
    double daysD{1};
    double dprN{5}, dprI{25}, dprPV{12000}, dprFV{0}, dprJ{1}, dprY1{12};
    Date b1, b2;
    double rdv{0}, cpn{0}, prc{0}, yld{0};
    std::vector<double> pendingCash;     // flussi della sezione v1 da portare in List 1 (Q19)
    bool operator==(const State& o) const noexcept;
};
void reset(State& s);
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);
bool decode(State& s, std::uint16_t sectionVersion, const std::uint8_t* data, std::size_t size);

// Risultato di un calcolo della modalita': righe "nome=valore" (o una data).
struct Line {
    std::string name;
    double value{0};
    bool isDate{false};
    Date date;
};
struct Result { Calc calc{Calc::None}; std::vector<Line> lines; };
// Esegue il calcolo sui dati della pagina; aggiorna lo stato (valore risolto
// di Compound e di FP I%, ultimo calcolo) e le variabili TVM. `cash` e' la List n.
Result compute(State& s, Tvm& t, Calc c, const std::vector<double>& cash);

// ---------------------------------------------------------------- grafici (FN-11…FN-17)
struct Mark {
    enum Kind : std::uint8_t { Bar = 0, Square, Point } kind{Bar};
    double t{0}, v{0};
};
struct TraceItem {
    double t{0}, v{0};                   // posizione del cursore
    std::array<const char*, 3> name{};   // fino a tre righe "nome=valore" (testi statici)
    std::array<double, 3> value{};
    std::uint8_t count{0};
    bool dateItem{false};
    Date date;                           // Bond: data del flusso
};
struct Graph {
    std::vector<Mark> marks;
    std::vector<TraceItem> trace;
    bool joined{false};                  // Amortization: punti uniti
    double xmin{0}, xmax{1}, ymin{-1}, ymax{1};
};
// Grafico dell'ultimo calcolo della pagina (Q5, Q7, Q8); vuoto se la pagina non ha grafico.
Graph graph(const State& s, const Tvm& t, Calc c, const std::vector<double>& cash);
constexpr std::size_t MaxGraphMarks = 400;

// ---------------------------------------------------------------- file .pcfin
struct FileData {
    State state;
    Tvm tvm;
    bool operator==(const FileData& o) const noexcept;
};
std::vector<std::uint8_t> encodeFile(const FileData& f);
bool decodeFile(const std::uint8_t* data, std::size_t size, FileData& out);
} // namespace fx::fin
