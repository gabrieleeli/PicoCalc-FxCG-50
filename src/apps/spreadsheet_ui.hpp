#pragma once
// Interno della modalita' Spreadsheet (v1.29.0, solo Pimoroni Pico Plus 2 W):
// stato della vista condiviso tra i tasti (spreadsheet_app.cpp), i moduli e i
// file (spreadsheet_forms.cpp) e il disegno (spreadsheet_view.cpp).
#include "apps.hpp"
#include "file_store.hpp"
#include "line_editor.hpp"
#include "mode_shell.hpp"
#include "spreadsheet.hpp"
#include "typed_files.hpp"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fx::app::sheetui {
using sheet::Block;
using sheet::Ref;

// ---- geometria della griglia (320 x 320): 5 colonne, 12 righe, casella di modifica
constexpr int HeadW = 30, CellW = 58, RowH = 20, HeadH = 18, VisibleCols = 5, VisibleRows = 12;
constexpr std::size_t CellGlyphs = 8;                                // caratteri di una cella
constexpr int GridTop = ui::ContentTop, CellsTop = GridTop + HeadH, BoxTop = CellsTop + VisibleRows * RowH + 1;

enum Act : int {                                    // da 500: i numeri piu' piccoli sono delle barre di StatisticsApp
    ActNew = 500, ActOpen, ActSaveAs, ActRecalc, ActCsvLoad, ActCsvSave, ActCsvSet,
    ActCut, ActCopy, ActPaste, ActCell, ActSeq, ActFill, ActSortAsc, ActSortDes,
    ActGo, ActTop, ActLeftmost, ActBottom, ActRightmost,
    ActDelRow, ActDelCol, ActDelAll, ActDelWhole, ActInsRow, ActInsCol, ActInsWhole,
    ActClrContent, ActClrFormat, ActClrAll,
    ActStoreVar, ActStoreList, ActStoreFile, ActStoreMat, ActStoreVct, ActRecallList, ActRecallFile, ActRecallMat, ActRecallVct,
    ActCondit,
    // immissione
    ActGrab, ActSet, ActDollar, ActColon, ActIf, ActMin, ActMax, ActMean, ActMed, ActSum, ActProd,
    ActEq, ActNe, ActGt, ActLt, ActGe, ActLe, ActError, ActBlank, ActAnd, ActOr,
    // CONDIT
    ActCond1, ActCond2, ActCellVal, ActExpress, ActValError, ActValBlank, ActSetForm, ActNoForm,
    ActOp = 600,                                    // + sheet::CondOp
};
enum class Screen { Grid, Form, Condition, Stat };
enum class Sel { Cell, Rows, Columns, All };
enum class FormKind { None, Seq, Fill, StoreVar, StoreList, StoreFile, StoreMat, StoreVct, RecallList, RecallFile, RecallMat, RecallVct, Setup, CsvSet };
enum class Target { Cell, Expression, Value, V1, V2 };              // che cosa si sta scrivendo
enum class CondRow { Number, Type, Expre, Value, V1, V2, Format };
enum Tag : int { ConfirmDelAll = 1, ConfirmDelFile, ConfirmUnsaved, MenuCatalog, MenuVars };

// Dati di GRAPH e CALC letti dagli intervalli di celle (StatSource di StatisticsApp).
class CellSource final : public StatSource {
public:
    CellSource(Context& ctx, sheet::State& s, std::function<void()> changed) : ctx_(ctx), s_(s), changed_(std::move(changed)) { load(); }
    void load();                                                    // StatGraph del foglio -> stato di lavoro
    void store();                                                   // e ritorno (senza gli indici dei posti)
    stats::PlusState& state() override { return plus_; }
    const Lists& lists() const override { return lists_; }
    void refreshGraph(int graph) override;
    void refreshCalc(bool twoVariables) override;
    std::string range(int index) const override;
    void setRange(int index, const std::string& text) override;
    std::uint16_t ink(int index, std::size_t k) const override;
    std::string category(int graph, std::size_t k) const override;
    void recolor(int index, std::size_t k, int color) override;
    const char* title() const override { return title_.c_str(); }
private:
    std::string& text(int index);
    void read(const std::vector<int>& slots);
    Context& ctx_;
    sheet::State& s_;
    std::function<void()> changed_;
    stats::PlusState plus_;
    Lists lists_{};
    std::array<std::vector<Ref>, 26> cells_{};
    std::string title_;
};

// SHIFT 5 (9-13): 1 Char Color, 2 Area Color, 3 Paint Style; EXIT = OK, AC = annulla.
struct FormatDialog {
    bool open{false}, condition{false};
    sheet::Format value;
    int row{0}, pick{-1};                                           // pick >= 0: elenco delle scelte della riga
};
} // namespace fx::app::sheetui

namespace fx::app {
struct SpreadsheetApp::View {
    ModeShell shell;
    const FKeyMenu* bar{nullptr};                                   // barra radice mostrata
    sheetui::Screen screen{sheetui::Screen::Grid};
    // selezione
    sheetui::Sel sel{sheetui::Sel::Cell};
    bool clipping{false};
    sheet::Ref anchor{};
    // immissione (cella o CONDIT) e GRAB
    bool editing{false};
    sheetui::Target target{sheetui::Target::Cell};
    LineEditor edit{sheet::MaxInput};
    std::string original;
    bool grab{false}, grabClip{false};
    sheet::Ref grabCursor{}, grabAnchor{};
    int grabTop{1}, grabLeft{0};
    // JUMP › GO
    bool asking{false};
    LineEditor ask{12};
    // appunti
    sheet::Clipboard clip;
    bool pasting{false};
    // moduli, file, CSV
    Form form;
    sheetui::FormKind formKind{sheetui::FormKind::None};
    std::string formTitle;
    TypedFileMenu files{fx::files::FileType::Spreadsheet};
    FileDialog csv;
    bool csvSaving{false};
    std::string pendingFile;                                        // NEW o OPEN in attesa di conferma (A5)
    bool pendingNew{false};
    std::vector<VarsItem> items;                                    // CATALOG o VARS aperto
    sheetui::FormatDialog format;
    // CONDIT
    sheet::CondSet cond;
    sheet::Block condBlock{};
    int condIndex{0}, condRow{0};
    std::uint8_t condDirty{0};
    // lavori a passi
    step::Runner runner;
    std::unique_ptr<step::Task> task;
    std::function<void()> done;
    bool modalJob{false};                                           // la modifica in corso si annulla con AC
    bool waiting{false};                                            // un'azione aspetta la fine del ricalcolo
    bool recalcAgain{false};                                        // un ricalcolo interrotto da una modifica
    std::string jobName;
    std::size_t circular{0};
    // formati mostrati delle celle visibili con condizioni
    std::map<std::uint32_t, sheet::Format> shown;
    std::unique_ptr<sheet::FormatTask> shownTask;
    bool shownDirty{true};
    int shownTop{0}, shownLeft{-1};
    // Auto Save
    std::unique_ptr<fx::files::AtomicWrite> writer;
    std::string writerFile;
    std::uint32_t writerCrc{0};
    std::uint32_t revision{0}, writerRevision{0};
    std::uint32_t lastKey{0}, lastTry{0};
    bool tried{false}, saveFailed{false};
    // GRAPH e CALC
    StatisticsApp stat;
    std::unique_ptr<sheetui::CellSource> source;
    sheet::Block statBlock{};
    bool statFilled{false};
};
} // namespace fx::app

namespace fx::app::sheetui {
using View = SpreadsheetApp::View;
inline sheet::State& st(Context& ctx) { return ctx.ws.sheet; }
bool inStrip(Context& ctx);
Block selection(const View& v, const sheet::State& s);
std::string stemOf(const sheet::State& s);                          // "SHEET"
std::string pretty(const std::string& text);                        // × ÷ ≤ ≥ al posto di * / <= >=
const char* colorName(int color);
std::uint16_t colorOf(int color);                                   // Black…White -> RGB565
std::string cellText(Context& ctx, const sheet::Cell* c, std::size_t glyphs);
std::string conditionText(const sheet::Condition& c, CondRow row, Ref first);
std::vector<CondRow> conditionRows(const View& v);
sheet::Format shownOf(const View& v, const sheet::State& s, Ref r);
void showCell(int& top, int& left, Ref r);                          // scorre la griglia

// ---- lavori (spreadsheet_app.cpp)
void stopWork(View& v);
void run(Context& ctx, View& v, std::unique_ptr<step::Task> task, std::string name, std::function<void()> done);
void edit(Context& ctx, View& v, std::unique_ptr<sheet::EditTask> task, const char* name, bool recalcAll = false, std::function<void()> after = {});
void changed(Context& ctx, View& v, std::vector<Ref> formulas, bool recalcAll = false);
void touched(Context& ctx, View& v);                                // modifica senza ricalcolo (formati, grafici)
void recalc(Context& ctx, View& v, std::vector<Ref> only, bool announce, bool manual = false);
// Chi legge i valori (GRAPH, CALC, STORE, SEQ, CSV, una costante con riferimenti) aspetta
// la fine del ricalcolo: vero se `then` e' stato rimandato. AC ferma il ricalcolo e lo lascia perdere.
bool afterRecalc(View& v, std::function<void()> then);
bool pump(Context& ctx, View& v);                                   // un passo del lavoro in corso
void clearSelection(View& v);

// ---- moduli, file, CSV, STORE, RECALL (spreadsheet_forms.cpp)
void openForm(Context& ctx, View& v, FormKind kind);
void formKey(Context& ctx, View& v, const KeyEvent& ev);
void fileAction(Context& ctx, View& v, int action);
void filesKey(Context& ctx, View& v, const KeyEvent& ev);
void csvKey(Context& ctx, View& v, const KeyEvent& ev);
void fileConfirmed(Context& ctx, View& v, int tag);
void newSheet(Context& ctx, View& v, const std::string& file);
void loadSheet(Context& ctx, View& v, const std::string& file);     // OPEN; anche il foglio che il record tiene solo per nome
bool autoSaveTick(Context& ctx, View& v);
bool saveNow(Context& ctx, View& v, std::string* error = nullptr);  // Auto Save subito (uscita, NEW, OPEN)
void finishWriter(Context& ctx, View& v);

// ---- disegno (spreadsheet_view.cpp)
void drawGrid(Context& ctx, View& v, gfx::Canvas& c);
void drawCondition(Context& ctx, View& v, gfx::Canvas& c);
void drawBox(Context& ctx, View& v, gfx::Canvas& c);
void drawFormat(const View& v, gfx::Canvas& c);
void drawAsk(const View& v, gfx::Canvas& c);
void drawConditionIcon(gfx::Canvas& c, int titleWidth);
std::string boxText(Context& ctx, const View& v);
} // namespace fx::app::sheetui
