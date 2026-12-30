#pragma once
// Nucleo di Spreadsheet (solo Pimoroni Pico Plus 2 W): v1.17.0 modalita' Base,
// v1.29.0 parita' con il capitolo 9 della fx-CG50 (voci SS-01…SS-134 di
// docs/reports/ANALISI_FONTI_v1.29.0.md).
//
// Foglio A..Z x 999 sparso. Una cella e' vuota, un numero (costante calcolata
// all'immissione e fissata), un testo (inizia con le virgolette) o una formula
// (inizia con '=') con il suo valore o il suo errore; in piu' un formato (Char
// Color, Area Color, Paint Style) e fino a due condizioni. Le espressioni sono
// quelle della calcolatrice: un solo lexer, parser e valutatore
// (ParseOptions::cellReferences) con bind::BindingResolver per le celle.
// Ricalcolo, SEQ, FILL, PASTE, SORT, INSERT, DELETE, CSV e condizioni sono
// step::Task: la modalita' li esegue a passi e AC li interrompe. Le modifiche
// preparano un Change e lo applicano in un colpo solo (tutto o niente).
// Nessuna interfaccia qui.
#include "csv_io.hpp"
#include "expression.hpp"
#include "stat_engine.hpp"
#include "step_task.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fx::bind { class BindingResolver; }

namespace fx::sheet {

constexpr int Columns = 26;
constexpr int Rows = 999;
constexpr std::size_t MaxInput = 255;             // caratteri di un'immissione (fx-CG50: 255)
constexpr const char* CircularError = "Circular ERROR";

struct Ref {
    int col{0};                                    // 0..25 = A..Z
    int row{1};                                    // 1..999
    bool operator==(const Ref& o) const noexcept { return col == o.col && row == o.row; }
    bool valid() const noexcept { return col >= 0 && col < Columns && row >= 1 && row <= Rows; }
};
std::string refName(Ref r);                        // {1, 12} -> "B12"
bool parseRef(const std::string& text, Ref& out) noexcept;   // "B12", "$b$12"
inline std::uint32_t key(Ref r) noexcept { return static_cast<std::uint32_t>(r.row) * 32u + static_cast<std::uint32_t>(r.col); }
inline Ref refOf(std::uint32_t k) noexcept { return Ref{static_cast<int>(k % 32u), static_cast<int>(k / 32u)}; }

// Blocco di celle (estremi compresi, in qualsiasi ordine).
struct Block {
    Ref a, b;
    int c0() const noexcept { return a.col < b.col ? a.col : b.col; }
    int c1() const noexcept { return a.col < b.col ? b.col : a.col; }
    int r0() const noexcept { return a.row < b.row ? a.row : b.row; }
    int r1() const noexcept { return a.row < b.row ? b.row : a.row; }
    int columns() const noexcept { return c1() - c0() + 1; }
    int rows() const noexcept { return r1() - r0() + 1; }
    std::size_t cells() const noexcept { return static_cast<std::size_t>(columns()) * static_cast<std::size_t>(rows()); }
    bool single() const noexcept { return a == b; }
    bool contains(Ref r) const noexcept { return r.col >= c0() && r.col <= c1() && r.row >= r0() && r.row <= r1(); }
    bool operator==(const Block& o) const noexcept { return a == o.a && b == o.b; }
};
std::string blockName(const Block& b);             // "A1:B5", "A1" per una cella sola
bool parseBlock(const std::string& text, Block& out) noexcept;   // "A1:B5", "b2", anche con $

// ---------------------------------------------------------------- celle
enum class Kind : std::uint8_t { Empty = 0, Number = 1, Text = 2, Formula = 3 };
// Errore di una formula: la griglia mostra "ERROR", la casella il nome.
enum class Err : std::uint8_t { None = 0, Syntax, Math, Circular, Range, Argument, Dimension, NonReal, Memory, Stack, Other, Count };
const char* errorName(Err e) noexcept;             // "Math ERROR", "" senza errore
Err errorCode(const std::string& message) noexcept;

// Formato di una cella (manuale 9-13): otto colori, nell'ordine dei tasti 1-8.
enum Color : std::uint8_t { Black = 0, Blue, Red, Magenta, Green, Cyan, Yellow, White, ColorCount };
struct Format {
    std::uint8_t ink{Black};                       // Char Color
    std::uint8_t area{White};                      // Area Color
    bool normal{false};                            // Paint Style: false Lighter (iniziale), true Normal
    bool operator==(const Format& o) const noexcept { return ink == o.ink && area == o.area && normal == o.normal; }
    bool isDefault() const noexcept { return *this == Format{}; }
};
std::uint16_t packFormat(const Format& f) noexcept;
bool unpackFormat(std::uint16_t v, Format& out) noexcept;

// Formattazione condizionale (9-21…9-26).
enum class CondOp : std::uint8_t { Between = 0, Outside, Equal, NotEqual, Greater, Less, GreaterEq, LessEq, Count };
enum class CondValue : std::uint8_t { None = 0, Number, Error, Blank, Count };
struct Condition {
    bool expression{false};                        // Type: Value Of Cell / Expression
    CondOp op{CondOp::Less};                       // iniziale "Cell < Value"
    CondValue kind{CondValue::None};               // Value (operatori con un valore)
    double value{0};
    bool has1{false}, has2{false};                 // V1, V2 (Between, Outside)
    double v1{0}, v2{0};
    std::string expr;                              // espressione con i riferimenti relativi alla cella (toRelative)
    bool hasFormat{false};
    Format format;
    bool operator==(const Condition& o) const noexcept;
    bool isDefault() const noexcept { return *this == Condition{}; }
};
using CondSet = std::array<Condition, 2>;
bool isDefault(const CondSet& s) noexcept;

struct Cell {
    std::string text;                              // Text: con le virgolette iniziali; Formula: con '='; Number: vuoto
    double value{0};                               // numero o risultato della formula
    Kind kind{Kind::Empty};
    Err error{Err::None};
    bool computed{true};                           // formula mai calcolata: false
    Format format;
    std::uint16_t cond{0};                         // 0 = nessuna condizione, k = Sheet::conditionAt(k)
    bool numeric() const noexcept { return kind == Kind::Number || (kind == Kind::Formula && error == Err::None && computed); }
    bool blank() const noexcept { return kind == Kind::Empty; }
    bool plain() const noexcept { return blank() && format.isDefault() && cond == 0; }   // niente da conservare
};
// Contenuto come si modifica (numero con 15 cifre significative, testo con le virgolette, formula con '=').
std::string editText(const Cell& c);

struct Limits { std::size_t cells, bytes; };
Limits limitsNow() noexcept;                       // con la PSRAM / solo SRAM (Q12)
constexpr std::size_t RecordBytes = 448u * 1024u;  // celle di un foglio nel record (slot da 512 KB); oltre, solo il nome del file
constexpr int ShortInt = 32767;                    // interi fino a qui: 2 byte nei file e nel record

class Sheet;
// Modifiche preparate a parte: `put` sostituisce le celle intere, `drop` le toglie.
struct Change {
    std::map<std::uint32_t, Cell> put;
    std::vector<std::uint32_t> drop;
    std::vector<Ref> formulas;                     // formule scritte (Auto Calc Off: si calcolano solo queste)
};

class Sheet {
public:
    const Cell* cell(Ref r) const noexcept;
    const std::map<std::uint32_t, Cell>& cells() const noexcept { return cells_; }
    std::size_t size() const noexcept { return cells_.size(); }
    std::size_t bytes() const noexcept { return bytes_; }          // celle codificate, senza i valori delle formule
    bool empty() const noexcept { return cells_.empty(); }
    void clearAll() noexcept;
    // Valore numerico mostrato (false: vuota, testo, errore o mai calcolata).
    bool numberAt(Ref r, double& out) const noexcept;
    // Una sola cella: garanzia forte (Memory ERROR). Il formato e le condizioni restano.
    void setNumber(Ref r, double v);
    void setText(Ref r, const std::string& quoted);                // aggiunge le virgolette iniziali se mancano
    void setFormula(Ref r, const std::string& withEquals);         // lancia Syntax ERROR; resta da calcolare
    void setFormulaRaw(Ref r, const std::string& withEquals);      // senza controllo (file v1: il testo si conserva comunque)
    void clearContent(Ref r);
    void setFormat(Ref r, const Format& f);
    void setConditions(Ref r, const CondSet& s);
    // Condizioni della cella (nullptr: nessuna).
    const CondSet* conditions(Ref r) const noexcept;
    const CondSet* conditionAt(std::uint16_t index) const noexcept;
    std::uint16_t intern(const CondSet& s);                        // 0 per un insieme iniziale
    // Controlla i limiti e applica (nessuna modifica se lancia).
    void apply(Change&& change);
    void check(const Change& change) const;
    void load(std::map<std::uint32_t, Cell>&& cells) noexcept;     // celle gia' controllate (file, record)
    // Risultato di una formula (ricalcolo).
    void setResult(std::uint32_t k, double value, Err error) noexcept;
    // Per INSERT e DELETE: sposta tutte le celle con `move` (false: cella tolta), tutto
    // con i nodi esistenti (non alloca). `texts` e `conds`: testi e condizioni nuovi per chiave vecchia.
    void restructure(const std::function<bool(Ref& r)>& move, std::map<std::uint32_t, std::string>& texts,
                     const std::map<std::uint32_t, std::uint16_t>& conds) noexcept;
    bool operator==(const Sheet& o) const;
private:
    static std::size_t cost(const Cell& c) noexcept;
    void put(Ref r, Cell c);
    std::map<std::uint32_t, Cell> cells_;
    std::size_t bytes_{0};
    std::vector<CondSet> conds_;                                   // indice cond - 1
    std::map<std::string, std::uint16_t> condIndex_;               // per non ripetere insiemi uguali
};

// ---------------------------------------------------------------- espressioni con le celle
// Valutatore con le celle del foglio (vuota = 0, testo ed ERROR = errore; Q4).
class Evaluator {
public:
    Evaluator(const Sheet& sheet, const EvalContext& base);
    ~Evaluator();
    double evaluate(const std::string& expression) const;          // senza '='
    double evaluate(const std::string& expression, const char* variable, double x) const;   // SEQ
private:
    const Sheet& sheet_;
    EvalContext base_;
    std::unique_ptr<bind::BindingResolver> resolver_;
};
// Controlla la sintassi (anche ERROR, BLANK e i testi solo nei confronti con una cella).
void checkExpression(const std::string& expression);
// Immissione in una cella (Q2, Q3): '"' testo, '=' formula, altrimenti costante
// calcolata ora. Lancia l'errore dell'espressione, foglio intatto. "" svuota il contenuto.
void enter(Sheet& sheet, Ref r, const std::string& input, const EvalContext& base);
// La stessa cosa per una cella da scrivere in un Change (PASTE, FILL).
Cell makeCell(const Sheet& sheet, const std::string& input, const EvalContext& base);

// ---------------------------------------------------------------- riferimenti nei testi
struct Endpoint {
    int col{0}, row{1};
    bool absCol{false}, absRow{false};
    bool outCol{false}, outRow{false};             // "?"
};
struct RefToken { std::size_t pos{0}, len{0}; bool range{false}; Endpoint a, b; };
// Riferimenti di un testo (dal lexer unico); vuoto se il testo non si puo' leggere.
std::vector<RefToken> references(const std::string& text);
std::string endpointText(const Endpoint& e);
// Riscrive i riferimenti; `changed` dice se il testo e' diverso.
std::string mapReferences(const std::string& text, const std::function<void(RefToken&)>& fn, bool* changed = nullptr);
// COPY e FILL: i riferimenti relativi si spostano, quelli che escono diventano "?" (SS-58, SS-59).
std::string shiftReferences(const std::string& text, int dCol, int dRow);
// CUT: solo i riferimenti a celle dentro il blocco spostato (SS-60, SS-61).
std::string moveReferences(const std::string& text, const Block& from, int dCol, int dRow);
// INSERT e DELETE di n righe o colonne da `at` (regole R1…R8 dell'analisi, §5.2).
struct Structure { bool rows{true}; bool insert{true}; int at{1}; int count{1}; };
std::string restructureReferences(const std::string& text, const Structure& s);
// Espressioni delle condizioni con i riferimenti relativi alla cella e viceversa.
std::string toRelative(const std::string& text, Ref cell);
std::string fromRelative(const std::string& relative, Ref cell);

// ---------------------------------------------------------------- ricalcolo
// Ricalcolo a passi (Q8): visita in profondita' con una pila esplicita, prima
// `first`; un'unita' per formula e per gruppo di celle guardate. I cicli sono
// le componenti fortemente connesse (Tarjan), quindi non dipendono dall'ordine.
// Interrotto con AC lascia i valori vecchi alle celle non ancora raggiunte (SS-45).
class Recalc final : public step::Task {
public:
    // only non vuoto: solo quelle formule (Auto Calc Off), le altre come sono.
    Recalc(Sheet& sheet, const EvalContext& base, std::vector<Ref> first = {}, std::vector<Ref> only = {});
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return total_; }
    std::size_t done() const override { return done_; }
    void runAll();
    std::size_t circular() const noexcept { return circular_; }    // celle in un ciclo o che ne dipendono
private:
    struct Frame { std::uint32_t key{0}; std::vector<Block> refs; std::size_t ref{0}; int row{0}; std::uint32_t from{0}; std::uint32_t index{0}, low{0}; bool self{false}; };
    enum : std::uint8_t { White = 0, Grey = 1, Done = 2 };          // Grey: aperta (visita o ciclo non ancora chiuso)
    std::uint8_t mark(std::uint32_t k) const noexcept { return static_cast<std::uint8_t>((marks_[k >> 2] >> ((k & 3u) * 2)) & 3u); }
    void setMark(std::uint32_t k, std::uint8_t m) noexcept;
    bool nextRoot(std::uint32_t& k);
    void push(std::uint32_t k);
    void finish();                                                  // chiude la cella in cima alla pila
    void compute(std::uint32_t k, bool circular);
    Sheet& sheet_;
    Evaluator evaluator_;
    std::vector<Ref> first_;
    std::vector<Ref> only_;
    bool limited_;
    std::vector<std::uint8_t> marks_;
    std::vector<Frame> stack_;
    std::vector<std::uint32_t> open_;                               // celle aperte nell'ordine di visita
    std::map<std::uint32_t, std::uint32_t> index_;                  // numero di visita delle celle aperte
    std::size_t firstIndex_{0}, total_{0}, done_{0}, circular_{0};
    std::uint32_t scan_{0}, counter_{0};
};
void recalculate(Sheet& sheet, const EvalContext& base);

// ---------------------------------------------------------------- modifiche a passi
// Prepara un Change senza toccare il foglio; apply() alla fine (Q11).
class EditTask : public step::Task {
public:
    explicit EditTask(Sheet& sheet) : sheet_(sheet) {}
    virtual void apply() { sheet_.apply(std::move(change_)); }
    std::vector<Ref> formulas() const { return change_.formulas; }
    void runAll();                                                  // passi e apply
protected:
    Sheet& sheet_;
    Change change_;
};

// Appunti (9-14, 9-15). COPY tiene una copia delle celle, CUT solo il blocco.
struct Clipboard {
    bool valid{false};
    bool cut{false};
    Block source{};
    std::vector<std::pair<Ref, Cell>> items;                       // posizione relativa all'angolo
    std::vector<CondSet> conditions;                               // cond di items: 1 + indice
};
void copyBlock(const Sheet& sheet, Block block, bool cut, Clipboard& out);
// PASTE con l'angolo in `at`: Range ERROR se il blocco esce dal foglio.
class PasteTask final : public EditTask {
public:
    PasteTask(Sheet& sheet, const Clipboard& clip, Ref at);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return items_.size() + 1; }
    std::size_t done() const override { return next_; }
private:
    std::vector<std::pair<Ref, Cell>> items_;                      // posizione d'arrivo
    std::vector<CondSet> conditions_;
    Block source_, target_;
    bool cut_;
    std::size_t next_{0};
};
// FILL (9-16): come PASTE della stessa immissione da una cella all'altra.
class FillTask final : public EditTask {
public:
    FillTask(Sheet& sheet, Block block, std::string input, const EvalContext& base);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return block_.cells(); }
    std::size_t done() const override { return next_; }
private:
    Block block_;
    std::string input_;
    EvalContext base_;
    std::size_t next_{0};
};
// SEQ (9-9, 9-10): f(x) per x = start, start+step, … fino a end compreso.
struct Sequence { std::string expression; char variable{'X'}; double start{0}, end{0}, step{1}; Ref first{0, 1}; bool right{false}; };
class SequenceTask final : public EditTask {
public:
    SequenceTask(Sheet& sheet, const Sequence& s, const EvalContext& base);   // Argument ERROR, Range ERROR
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return count_; }
    std::size_t done() const override { return next_; }
private:
    Sequence s_;
    Evaluator evaluator_;
    std::string name_;
    std::size_t count_{0}, next_{0};
};
// SORTASC / SORTDES (9-17): una riga o una colonna di sole costanti, altrimenti Syntax ERROR.
class SortTask final : public EditTask {
public:
    SortTask(Sheet& sheet, Block line, bool descending);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return line_.cells(); }
    std::size_t done() const override { return next_; }
private:
    Block line_;
    bool descending_;
    std::vector<double> values_;
    std::size_t next_{0};
};
// INSERT e DELETE (9-17, 9-18): riferimenti di formule e condizioni con R1…R8.
class StructureTask final : public EditTask {
public:
    StructureTask(Sheet& sheet, const Structure& s);               // Range ERROR se dei dati escono dal foglio
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return total_; }
    std::size_t done() const override { return done_; }
    void apply() override;
private:
    Structure s_;
    std::uint32_t scan_{0};
    std::size_t total_{0}, done_{0};
    std::map<std::uint32_t, std::string> texts_;
    std::map<std::uint32_t, std::uint16_t> conds_;
};
// CLEAR, FORMAT e condizioni su un blocco (9-13, 9-18, 9-22).
struct BlockEdit {
    bool content{false};                                           // toglie il contenuto
    bool format{false};                                            // CLEAR › FORMAT: colori, stile e condizioni
    bool setFormat{false};
    Format newFormat{};
    std::uint8_t conditions{0};                                    // bit k: scrive Condition k+1
    CondSet newConditions{};
};
class BlockTask final : public EditTask {
public:
    BlockTask(Sheet& sheet, Block block, const BlockEdit& edit);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return block_.cells(); }
    std::size_t done() const override { return next_; }
private:
    Block block_;
    BlockEdit edit_;
    std::map<std::uint16_t, std::uint16_t> merged_;                // cond vecchia -> nuova
    std::size_t next_{0};
};

// ---------------------------------------------------------------- condizioni
// Espressione di una condizione valida (sintassi, 255 byte); lancia l'errore.
void checkCondition(const std::string& expression);
bool holds(const Sheet& sheet, Ref r, const Condition& c, const Evaluator& evaluator);
// Formato mostrato: la prima condizione vera con un formato, altrimenti quello diretto.
Format shownFormat(const Sheet& sheet, Ref r, const Evaluator& evaluator);
// Formati delle celle visibili a passi (SS-107).
class FormatTask final : public step::Task {
public:
    FormatTask(const Sheet& sheet, std::vector<Ref> cells, const EvalContext& base);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return cells_.size(); }
    std::size_t done() const override { return next_; }
    const std::map<std::uint32_t, Format>& result() const noexcept { return result_; }
private:
    const Sheet& sheet_;
    Evaluator evaluator_;
    std::vector<Ref> cells_;
    std::map<std::uint32_t, Format> result_;
    std::size_t next_{0};
};

// ---------------------------------------------------------------- STORE, RECALL, CSV
// Valori di un blocco per righe (SS-119): 0 per le celle vuote, i testi e gli errori.
struct Values { std::size_t rows{0}, cols{0}; std::vector<double> v; std::vector<std::uint8_t> ink, present; };   // present vuoto: tutti
Values blockValues(const Sheet& sheet, Block block);
// Costanti da `first` (Range ERROR se escono dal foglio); ink vuoto = Black, formato iniziale.
Change recallChange(const Sheet& sheet, Ref first, const Values& values);

// CSV › LOAD: il file sostituisce il foglio (formati e condizioni compresi).
class CsvLoadTask final : public step::Task {
public:
    CsvLoadTask(std::vector<std::uint8_t> data, const csv::Format& format);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return decode_.total() * 2; }
    std::size_t done() const override;
    Sheet take() { return std::move(out_); }
private:
    std::vector<std::uint8_t> data_;
    csv::DecodeTask decode_;
    bool decoded_{false};
    std::size_t next_{0};
    Sheet out_;
};
// CSV › SAVE·AS: valori mostrati (senza ricalcolo), ERROR = campo vuoto, testi tra virgolette (Q25).
class CsvSaveTask final : public step::Task {
public:
    CsvSaveTask(const Sheet& sheet, const csv::Format& format);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return static_cast<std::size_t>(rows_); }
    std::size_t done() const override { return static_cast<std::size_t>(row_); }
    const std::string& text() const noexcept { return text_; }
private:
    const Sheet& sheet_;
    csv::Format format_;
    int rows_{0}, cols_{0}, row_{0};
    std::string text_;
};

// ---------------------------------------------------------------- GRAPH e CALC
// Intervalli di un StatGraph e di CALC › SET (testo "A1:A5"; "" = 1 per le frequenze, None per gli altri).
struct GraphRanges { std::string x, y, freq, category; std::array<std::string, 3> data; bool operator==(const GraphRanges& o) const noexcept; };
struct CalcRanges { std::string oneX, oneFreq, twoX, twoY, twoFreq; bool operator==(const CalcRanges& o) const noexcept; };
struct StatSetup {
    std::array<stats::StatGraph, 3> graphs{stats::defaultGraph(0), stats::defaultGraph(1), stats::defaultGraph(2)};
    std::array<GraphRanges, 3> ranges;
    CalcRanges calc;
    bool operator==(const StatSetup& o) const noexcept;
};
// Compilazione dalle colonne selezionate (9-28, 9-30, Q19).
void autoGraphRanges(StatSetup& s, Block selection);
void autoCalcRanges(StatSetup& s, Block selection);
void restructureRanges(StatSetup& s, const Structure& st);         // INSERT e DELETE
// Dati di piu' intervalli insieme: le righe con una cella non numerica si saltano (Q18),
// `labels` non conta. Dimension ERROR se le lunghezze sono diverse o non resta niente.
struct Series { std::vector<double> v; std::vector<Ref> cells; std::vector<std::uint8_t> ink; };
std::vector<Series> collect(const Sheet& sheet, const std::vector<std::string>& ranges);
// Celle di un intervallo nell'ordine dei dati (per colonne).
std::vector<Ref> blockCells(const Block& b);

// ---------------------------------------------------------------- stato, sezione 0x0103, file .pcsheet
constexpr std::uint16_t SectionVersion = 3;                 // v1.36.0: 3 solo con i colori delle parti dei grafici
std::uint8_t writtenVersion(const StatSetup& s) noexcept;
constexpr const char* DefaultName = "SHEET";
struct State {
    Sheet sheet;
    Ref cursor{0, 1};
    int top{1}, left{0};                           // prima riga e colonna visibili
    std::string file;                              // "SHEET.pcsheet" ("" = foglio di una striscia o mai aperto)
    bool autoCalc{true};
    bool showFormula{false};                       // Show Cell: Form
    bool moveRight{false};                         // Move: Right
    StatSetup stat;
    // Auto Save (A1…A8): il file e' cambiato rispetto all'ultima scrittura; CRC-32 dei dati scritti o letti.
    bool unsaved{false};
    bool synced{false};
    std::uint32_t fileCrc{0};
    bool detached{false};                          // foglio oltre RecordBytes: le celle sono solo nel file (Q12)
    bool operator==(const State& o) const;
};
void reset(State& s);
// I valori delle formule si scrivono solo se stanno in RecordBytes; altrimenti restano da calcolare.
void encode(const State& s, std::vector<std::uint8_t>& out);
// false (stato invariato) se i dati non sono validi; legge anche la versione 1.
bool decode(State& s, std::uint16_t version, const std::uint8_t* data, std::size_t size);
// File .pcsheet: celle, formati, condizioni e intervalli dei grafici.
std::vector<std::uint8_t> encodeFile(const Sheet& sheet, const StatSetup& stat);
std::vector<std::uint8_t> encodeFile(const Sheet& sheet);
bool decodeFile(const std::uint8_t* data, std::size_t size, Sheet& out, StatSetup& stat);
bool decodeFile(const std::uint8_t* data, std::size_t size, Sheet& out);
// Dati nel formato della v1.17.0 (test della lettura della versione 1).
std::vector<std::uint8_t> encodeFileV1(const std::vector<std::pair<Ref, std::string>>& cells);

} // namespace fx::sheet
