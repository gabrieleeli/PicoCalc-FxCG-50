#pragma once
// Nucleo di Recursion (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base
// (an+1, an+2 della sola an). v1.24.0: parita' con le sezioni 5-45...5-49 del
// manuale fx-CG50 (descrizione del comportamento, nessun codice copiato):
//  * tre tipi: an = f(n), an+1 = f(n, an, bn, cn), an+2 = f(n, an, an+1, bn,
//    bn+1, cn, cn+1); fino a tre successioni an, bn, cn per tipo, accoppiate;
//  * origine a0 (n da 0) o a1 (n da 1), termini iniziali a0 a1 a2 b0... c2;
//  * tabella da Start a End (Start < End) con le somme Σ dalla riga Start,
//    calcolata a passi (un termine di tutte le successioni per unita');
//  * ragnatela (WEB) di an+1 = f(an) a passi da anStr, con il giudizio di
//    convergenza (estensione, ANALISI_FONTI_v1.24.0 §6);
//  * punti dei grafici (GPH-CON, GPH-PLT, PHASE) dalle righe della tabella.
// Le formule sono testo lineare con i nomi legati del lexer unico (rec_n,
// rec_an, rec_an1, rec_bn, rec_bn1, rec_cn, rec_cn1; mostrati n, an, an+1...),
// valutate con un NameResolver che conosce i termini correnti: la memoria A-Z
// non cambia. La formula an+1 di an e Start/End, i nove termini iniziali e i
// tre punti di partenza del WEB sono le variabili di modo del workspace
// (VARS › RECURSION, condivise col Pico 2 W); il resto e' nella sezione 0x0107.
#include "expression.hpp"
#include "graph_model.hpp"
#include "number_format.hpp"
#include "step_task.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::rec {
constexpr int MaxN = 999;
constexpr int Seqs = 3;                                // an, bn, cn
constexpr int Types = 3;
// Valori della v1.17.0 invariati (An1 = 0, An2 = 1); An e' nuovo.
enum class Type : std::uint8_t { An1 = 0, An2 = 1, An = 2 };
constexpr int typeIndex(Type t) noexcept { return static_cast<int>(t); }
const char* seqName(int s) noexcept;                   // "a", "b", "c"
// Nome mostrato del termine definito dal tipo: "an", "an+1", "an+2" (s = 0..2: a, b, c).
std::string termName(Type t, int s);

struct Look {
    LineStyle style{LineStyle::Normal};
    std::uint8_t color{0};                             // GraphColor
    bool operator==(const Look& o) const noexcept { return style == o.style && color == o.color; }
};
struct State {
    Type type{Type::An1};
    std::uint8_t origin{0};                            // 0: a0 (n da 0), 1: a1 (n da 1)
    // Formule per tipo e successione; quella di an+1 di an (f[An1][0]) e' in
    // modeVars.recFormula e qui resta vuota.
    std::array<std::array<std::string, Seqs>, Types> f{};
    std::array<std::array<bool, Seqs>, Types> select{{{true, true, true}, {true, true, true}, {true, true, true}}};
    std::array<std::array<Look, Seqs>, Types> look{{{Look{LineStyle::Normal, 0}, Look{LineStyle::Normal, 1}, Look{LineStyle::Normal, 2}},
                                                    {Look{LineStyle::Normal, 0}, Look{LineStyle::Normal, 1}, Look{LineStyle::Normal, 2}},
                                                    {Look{LineStyle::Normal, 0}, Look{LineStyle::Normal, 1}, Look{LineStyle::Normal, 2}}}};
    bool sigma{false};                                 // ΣDisplay (SET UP), colonne Σ
    bool table{false};                                 // tabella generata (VARS › Result)
    bool dual{false};                                  // Dual Screen T+G (SET UP)
    bool operator==(const State& o) const noexcept {
        return type == o.type && origin == o.origin && f == o.f && select == o.select && look == o.look && sigma == o.sigma &&
               table == o.table && dual == o.dual;
    }
};

// ---- formule
// Controllo di una formula del tipo t per la successione s: nomi legati ammessi
// (an: solo n; an+1: n an bn cn; an+2: n an an+1 bn bn+1 cn cn+1), sintassi e
// lunghezza. "" se va bene, altrimenti il messaggio (Syntax ERROR...).
std::string checkFormula(Type t, const std::string& formula);
// Successioni nominate dalla formula (bit 0 a, 1 b, 2 c), solo termini legati.
unsigned usedSequences(const std::string& formula);
// Testo mostrato (n, an, an+1, bn...).
std::string shown(const std::string& formula);

// ---- tabella
struct Setup {
    Type type{Type::An1};
    int origin{0};
    int start{0}, end{10};
    std::array<std::string, Seqs> f{};                 // "" = successione non definita
    std::array<double, 9> init{};                      // a0 a1 a2 b0 b1 b2 c0 c1 c2
};
// Riga n = Start + indice: i termini e le somme da Start (0 per le successioni non definite).
struct Row { double v[Seqs]; double sum[Seqs]; };
// "" se Start/End/termini/formule vanno bene, altrimenti il messaggio.
std::string validate(const Setup& s);
// Indice in init del termine iniziale k (0 o 1) della successione s.
constexpr int initIndex(int s, int origin, int k) noexcept { return 3 * s + origin + k; }

// Termini correnti per il valutatore (NameResolver): n e i valori legati.
class Terms final : public NameResolver {
public:
    explicit Terms(const NameResolver* base) noexcept : base_(base) {}
    bool resolve(const std::string& lowerName, double& out) const override;
    double n{0};
    double a[Seqs]{}, a1[Seqs]{};                      // an e an+1 (an+2) di ogni successione
private:
    const NameResolver* base_;
};

// Tabella a passi: un'unita' = il termine n di tutte le successioni (da origine a End).
// Errori (Math ERROR...) lanciati con il numero del termine "(n=N)".
class Table final : public step::Task {
public:
    Table(Setup setup, EvalContext base);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return static_cast<std::size_t>(setup_.end - setup_.origin) + 1; }
    std::size_t done() const override { return static_cast<std::size_t>(n_ - setup_.origin); }
    const std::vector<Row>& rows() const noexcept { return rows_; }
    std::vector<Row> takeRows() { return std::move(rows_); }
    const Setup& setup() const noexcept { return setup_; }
    void runAll();
private:
    Setup setup_;
    EvalContext base_;
    Terms terms_;
    std::array<ast::NodePtr, Seqs> f_;
    int n_;
    double prev_[Seqs]{}, cur_[Seqs]{}, sum_[Seqs]{};
    std::vector<Row> rows_;
};
std::vector<Row> table(const Setup& setup, const EvalContext& base);

// ---- WEB (5-49): y = f(x) con an+1 = y, an = x; la ragnatela parte da (anStr, 0).
// "" se la formula si presta (an+1 = f(an) della stessa successione), altrimenti il messaggio.
std::string webCheck(const Setup& s, int seq);
// Valore di f(x) per la successione seq (nessun legame con n o con altre successioni).
class WebFunction {
public:
    WebFunction(const std::string& formula, int seq, EvalContext base);
    bool eval(double x, double& y) const;              // false: non definita o oltre 1E100
private:
    ast::NodePtr f_;
    int seq_;
    EvalContext base_;
};
// Vertici della ragnatela dopo k linee: (x0, 0), (x0, f(x0)), (f(x0), f(x0)), ...
// Le linee si fermano a un valore non definito (false).
bool webVertex(const WebFunction& f, double x0, int k, std::vector<double>& xs, std::vector<double>& ys);
enum class Verdict : std::uint8_t { Converge = 0, Diverge = 1, Cycle = 2, Undetermined = 3 };
struct Judgement { Verdict verdict{Verdict::Undetermined}; int period{0}; double limit{0}; };
constexpr int WebSteps = 1000, WebStreak = 20, WebWindow = 64, WebMaxPeriod = 16;
// Giudizio a passi (estensione): un'unita' = un'iterazione, al massimo WebSteps.
class Judge final : public step::Task {
public:
    Judge(const WebFunction& f, double x0);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return WebSteps; }
    std::size_t done() const override { return static_cast<std::size_t>(k_); }
    bool finished() const noexcept { return done_; }
    const Judgement& result() const noexcept { return j_; }
    void runAll();
private:
    void conclude();
    const WebFunction& f_;
    double x_;
    int k_{0}, streak_{0};
    std::size_t head_{0}, count_{0};
    std::array<double, WebWindow + WebMaxPeriod> hist_{};
    Judgement j_;
    bool done_{false};
};
Judgement judge(const WebFunction& f, double x0);
std::string verdictText(const Judgement& j, DisplayFormat format);

// ---- VARS › RECURSION › Result: la tabella come matrice (n, successioni
// selezionate, Σ con ΣDisplay On). Memory ERROR senza tabella (st.table falso).
void resultMatrix(const State& st, const Setup& s, const EvalContext& base, CalcValue& out);
// Setup dallo stato e dalle variabili di modo (formula an+1 di an, Start, End,
// termini iniziali): tipo, origine e formule del tipo.
Setup setupOf(const State& st, const std::string& an1, double start, double end, const std::array<double, 9>& init);

// ---- stato, sezione 0x0107 (v1 della v1.17.0, v2) e file .pcrecur (v1, v2)
void reset(State& s);
constexpr std::uint16_t SectionVersion = 2;
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, std::uint16_t version, const std::uint8_t* data, std::size_t size);
struct FileData {
    State state;
    std::string an1;                                   // formula an+1 di an
    double start{0}, end{10};
    std::array<double, 9> init{};
    std::array<double, 3> nstart{};                    // anStr bnStr cnStr
    bool operator==(const FileData& o) const noexcept {
        return state == o.state && an1 == o.an1 && start == o.start && end == o.end && init == o.init && nstart == o.nstart;
    }
};
std::vector<std::uint8_t> encodeFile(const FileData& f);   // v2
bool decodeFile(const std::uint8_t* data, std::size_t size, FileData& out);   // v1 e v2
} // namespace fx::rec
