#include "workspace.hpp"
#include "mem_pools.hpp"
#include "storage.hpp"
#include "board_config.hpp"
#include "graph_engine.hpp"
#include "solvers.hpp"
#include "statistics.hpp"
#include "table_model.hpp"
#if FXAI_SERVICE_MEMSYS
#include "app_registry.hpp"
#include "main_memory.hpp"
#endif
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace fx {
Workspace::Workspace() { resetAll(); }

// ---------------------------------------------------------------- EQUATION
EquationState::EquationState()
    : simultaneous(MaxUnknowns * SimStride), polynomial(MaxDegree + 1), inequality(MaxDegree + 1) {}
std::vector<eq::Number> EquationState::simCoefficients() const {
    std::vector<eq::Number> out;
    out.reserve(static_cast<std::size_t>(unknowns) * (unknowns + 1u));
    for (std::size_t r = 0; r < unknowns; ++r) for (std::size_t c = 0; c <= unknowns; ++c) out.push_back(sim(r, c));
    return out;
}
std::vector<eq::Number> EquationState::polyCoefficients() const {
    return std::vector<eq::Number>(polynomial.begin(), polynomial.begin() + degree + 1);
}

void Workspace::resetAll() {
    settings = Settings{};
    memory.clearAll();
    history.clear();
    for (std::size_t i = 0; i < functions.size(); ++i) functions[i] = emptyGraphFunction(i);
    functions[0].expr = "sin(x)";
    view = ViewWindow{};
    graph = GraphState{};
    table = TableRange{};
    for (auto& l : lists) l.clear();
    for (auto& n : listNames) n.clear();
    equation = EquationState{};
    chat.clear();
    graph3d.reset();
    matrices.clear();
    for (auto& f : listFiles) f = ListFileData{};
    for (auto& f : functionMemories) f.clear();
    for (auto& t : strings) t.clear();
    modeVars = ModeVariables{};
    preservedSections.clear();
    eactivity = EActivityState{};
#if FXAI_MODE_SPREADSHEET
    sheet::reset(sheet);
#endif
#if FXAI_MODE_DYNAGRAPH
    dyna::reset(dyna);
#endif
#if FXAI_MODE_RECURSION
    rec::reset(recursion);
#endif
#if FXAI_MODE_CONICGRAPHS
    conic::reset(conic);
#endif
#if FXAI_MODE_FINANCIAL
    fin::reset(financial);
#endif
#if FXAI_MODE_PROGRAM
    progmode::reset(program);
#endif
#if FXAI_MODE_LINK || FXAI_SERVICE_MEMSYS
    link::reset(link);
#endif
#if FXAI_MODE_GEOMETRY
    geo::reset(geometry);
#endif
#if FXAI_MODE_PICTUREPLOT
    pplot::reset(pictplot);
#endif
#if FXAI_MODE_PYTHON
    py::reset(python);
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    stats::reset(statistics);
#endif
#if FXAI_MODE_DISTRIBUTION
    dmode::reset(distribution);
#endif
#if FXAI_MODE_CAS
    cas = cas::State{};
#endif
#if FXAI_SERVICE_UNITS
    conversion = ConversionState{};
#endif
#if FXAI_MODE_SPREADSHEET
    listDataColors.clear();
#endif
#if FXAI_SERVICE_MEMSYS
    system = sys::State{};
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    damagedSections.clear();
    recordOrigin.clear();
#endif
}

// ---------------------------------------------------------------- matrici, vettori, liste
void CollectionMemory::clear() {
    for (CalcValue& v : mat) v = CalcValue{};
    for (CalcValue& v : vct) v = CalcValue{};
    matAns = vctAns = listAns = CalcValue{};
}
std::size_t CollectionMemory::elements() const noexcept {
    std::size_t total = matAns.size() + vctAns.size();
    for (const CalcValue& v : mat) total += v.size();
    for (const CalcValue& v : vct) total += v.size();
    return total;
}
namespace {
// Una matrice o un vettore memorizzabile: forma e limiti della scheda.
void checkStorable(const CalcValue& v, const char* what) {
    if (!v.isMatrixLike() || v.empty() || static_cast<std::size_t>(v.rows) * v.cols != v.size())
        throw TypeError(std::string("Argument ERROR: in ") + what + " si memorizza una matrice, non una " + valueTypeName(v.type));
    if (v.rows > limits::kMatrixMaxDim || v.cols > limits::kMatrixMaxDim || v.size() > limits::kMatrixElements)
        throw DimensionError("Dimension ERROR: matrice troppo grande (massimo " + std::to_string(limits::kMatrixMaxDim) +
                             " per lato e " + std::to_string(limits::kMatrixElements) + " elementi)");
}
// Le memorie insieme restano nel budget della scheda (RAM e record in flash).
void checkBudget(const CollectionMemory& m, std::size_t freed, std::size_t added) {
    const std::size_t used = m.elements() - std::min(freed, m.elements());
    if (used + added > limits::kMatrixStoreElements)
        throw MathError("Memory ERROR: memoria di matrici e vettori piena (" + std::to_string(used + added) + " elementi, massimo " +
                        std::to_string(limits::kMatrixStoreElements) + ")");
}
// Forme esatte di tutte le memorie insieme (limits::kExactStoreElements, v1.12.0):
// oltre il budget della scheda la nuova memoria conserva solo i valori.
std::size_t exactForms(const CollectionMemory& m) noexcept {
    std::size_t n = m.matAns.exact.size() + m.vctAns.exact.size() + m.listAns.exact.size();
    for (const CalcValue& v : m.mat) n += v.exact.size();
    for (const CalcValue& v : m.vct) n += v.exact.size();
    return n;
}
void fitExact(const CollectionMemory& m, CalcValue& value, std::size_t freed) {
    if (!value.hasExact() || value.complex()) { value.clearExact(); return; }
    const std::size_t used = exactForms(m) - std::min(freed, exactForms(m));
    if (used + value.exact.size() > limits::kExactStoreElements) value.clearExact();
}
} // namespace

bool Workspace::collection(Memory memory, int index, CalcValue& out) const {
    const CalcValue* src = nullptr;
    if (memory == Memory::Equation) {
        // VARS › EQUATION (manuale 1-33): soluzioni salvate dall'ultimo SOLVE,
        // coefficienti attuali (errore se non ne e' stato inserito nessuno).
        mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
        auto coefficients = [&](const std::vector<eq::Number>& c, std::size_t rows, std::size_t cols) {
            if (std::all_of(c.begin(), c.end(), [](const eq::Number& n) { return n.isZero(); })) return false;
            out = eq::toMatrix(c, rows, cols);
            return true;
        };
        switch (index) {
        case SimRes: src = &equation.simResult; break;
        case PlyRes: src = &equation.polyResult; break;
        case SimCoef: return coefficients(equation.simCoefficients(), equation.unknowns, equation.unknowns + 1u);
        case PlyCoef: return coefficients(equation.polyCoefficients(), 1, equation.degree + 1u);
        default: return false;
        }
        if (src->empty()) return false;
        out = *src;
        return true;
    }
    if (memory == Memory::List) {
        if (index == Answer) src = &matrices.listAns;
        else if (index >= 0 && static_cast<std::size_t>(index) < lists.size()) {
            const auto& l = lists[static_cast<std::size_t>(index)];
            if (l.empty()) return false;
            mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
            out = CalcValue{};
            out.type = ValueType::List; out.rows = static_cast<std::uint16_t>(l.size()); out.cols = 1;
            out.re = l;
            return true;
        } else return false;
    } else {
        const auto& slots = memory == Memory::Mat ? matrices.mat : matrices.vct;
        if (index == Answer) src = memory == Memory::Mat ? &matrices.matAns : &matrices.vctAns;
        else if (index >= 0 && static_cast<std::size_t>(index) < slots.size()) src = &slots[static_cast<std::size_t>(index)];
        else return false;
    }
    if (src->empty()) return false;
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    out = *src;
    return true;
}
void Workspace::storeMatrix(std::size_t slot, CalcValue value) {
    if (slot >= matrices.mat.size()) throw std::out_of_range("Mat A-Z");
    checkStorable(value, "Mat");
    checkBudget(matrices, matrices.mat[slot].size(), value.size());
    value.type = ValueType::Matrix;
    value.normalize();
    fitExact(matrices, value, matrices.mat[slot].exact.size());
    matrices.mat[slot] = std::move(value);
}
void Workspace::storeVector(std::size_t slot, CalcValue value) {
    if (slot >= matrices.vct.size()) throw std::out_of_range("Vct A-Z");
    checkStorable(value, "Vct");
    if (!value.vectorShaped())
        throw DimensionError("Dimension ERROR: un vettore ha una riga o una colonna, non " + dimensionText(value));
    checkBudget(matrices, matrices.vct[slot].size(), value.size());
    value.type = ValueType::Vector;
    value.normalize();
    fitExact(matrices, value, matrices.vct[slot].exact.size());
    matrices.vct[slot] = std::move(value);
}
void Workspace::storeList(std::size_t index, const CalcValue& value) {
    if (index >= lists.size()) throw MathError("Math ERROR: sono disponibili List 1-" + std::to_string(lists.size()));
    if (!value.isList() || value.empty()) throw TypeError(std::string("Argument ERROR: in List si memorizza una lista, non una ") + valueTypeName(value.type));
    if (value.complex() && std::any_of(value.im.begin(), value.im.end(), [](double d) { return d != 0.0; }))
        throw MathError("Complex Number In List: le liste contengono solo numeri reali");
    checkListLength(index, value.size());
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    std::vector<double> fresh = value.re;       // strong guarantee on std::bad_alloc
    lists[index].swap(fresh);
#if FXAI_MODE_SPREADSHEET
    listDataColors.erase(static_cast<std::uint16_t>(settings.listFile * ListCount + index));   // dati nuovi: colore della lista
#endif
}
void Workspace::setList(std::size_t index, std::vector<double> values) {
    if (index >= lists.size()) throw MathError("Argument ERROR: List da 1 a " + std::to_string(lists.size()));
    checkListLength(index, values.size());
    for (double d : values) if (!std::isfinite(d)) throw MathError("Math ERROR: valore non finito in una lista");
    lists[index].swap(values);
#if FXAI_MODE_SPREADSHEET
    listDataColors.erase(static_cast<std::uint16_t>(settings.listFile * ListCount + index));   // dati nuovi: colore della lista
#endif
}
#if FXAI_MODE_SPREADSHEET
const std::array<std::vector<double>, Workspace::ListCount>& Workspace::listsOfFile(std::size_t file) const {
    if (file >= listFiles.size()) throw MathError("Argument ERROR: List File da 1 a " + std::to_string(listFiles.size()));
    return file == settings.listFile ? lists : listFiles[file].lists;
}
void Workspace::storeListColumns(std::size_t file, std::size_t first, std::vector<std::vector<double>> columns, std::vector<std::vector<std::uint8_t>> colors) {
    (void)listsOfFile(file);
    if (first >= ListCount || first + columns.size() > ListCount) throw MathError("Argument ERROR: List da 1 a " + std::to_string(ListCount));
    auto& target = file == settings.listFile ? lists : listFiles[file].lists;
    std::size_t total = listElements();
    for (std::size_t k = 0; k < columns.size(); ++k) {
        if (columns[k].size() > MaxListLength) throw DimensionError("Dimension ERROR: massimo " + std::to_string(MaxListLength) + " elementi in una lista");
        for (double d : columns[k]) if (!std::isfinite(d)) throw MathError("Math ERROR: valore non finito in una lista");
        total = total - target[first + k].size() + columns[k].size();
    }
    if (total > MaxListElements) throw MathError("Memory ERROR: memoria delle liste piena");
    // I colori si preparano prima di toccare le liste (std::bad_alloc: niente cambia).
    auto fresh = listDataColors;
    for (std::size_t k = 0; k < columns.size(); ++k) {
        const auto id = static_cast<std::uint16_t>(file * ListCount + first + k);
        fresh.erase(id);
        const bool own = k < colors.size() && colors[k].size() == columns[k].size() &&
                         std::any_of(colors[k].begin(), colors[k].end(), [](std::uint8_t c) { return c != 6; });
        if (own) fresh.emplace(id, std::move(colors[k]));
    }
    listDataColors.swap(fresh);
    for (std::size_t k = 0; k < columns.size(); ++k) {
        target[first + k].swap(columns[k]);
        if (file == settings.listFile) { statistics.listFormula[first + k].clear(); statistics.listColor[first + k] = 6; }   // dati a mano: niente formula
    }
}
std::uint8_t Workspace::listDataColor(std::size_t file, std::size_t list, std::size_t element) const {
    const auto it = listDataColors.find(static_cast<std::uint16_t>(file * ListCount + list));
    if (it != listDataColors.end() && it->second.size() == listsOfFile(file)[list].size() && element < it->second.size()) return it->second[element];
    return file == settings.listFile ? statistics.listColor[list] : 6;
}
#endif
std::size_t Workspace::listElements() const noexcept {
    std::size_t n = 0;
    for (const auto& l : lists) n += l.size();
    for (const auto& f : listFiles) n += f.elements();        // List File 1-6: budget comune
    return n;
}
bool Workspace::special(const std::string& n, CalcValue& out) const {
    // VARS › EQUATION (SimRes, SimCoef, PlyRes, PlyCoef) e' in collection(Memory::Equation).
#if FXAI_MODE_RECURSION
    // v1.24.0: VARS › RECURSION › Result (Memory ERROR senza tabella).
    if (n == "rec_result") {
        const rec::Setup s = rec::setupOf(recursion, modeVars.recFormula, modeVars.recStart, modeVars.recEnd, modeVars.recInitial);
        rec::resultMatrix(recursion, s, evalContext(), out);
        return true;
    }
#endif
    if (n == "tbl_result") {
        // La tabella di TABLE: colonna della variabile e una colonna per funzione selezionata.
        // Sullo heap: il motore e' troppo grande per lo stack da 32 KB dell'RP2350.
        const auto enginePtr = std::make_unique<graph::GraphEngine>();
        graph::GraphEngine& engine = *enginePtr;
        engine.build({&functions, &memory, this, &lists, nullptr});
        const std::vector<table::Column> cols = table::columns(engine, table.funcType, false);
        if (cols.empty()) throw MathError("Math ERROR: nessuna funzione selezionata in TABLE");
        std::vector<double> rows = table.generated && !table.rows.empty() ? table.rows : table::rangeRows(table.start, table.end, table.step);
        if (rows.empty() || rows.size() * (cols.size() + 1) > limits::kMatrixElements) throw DimensionError("Dimension ERROR: tabella troppo grande per una matrice");
        out = CalcValue::matrix(rows.size(), cols.size() + 1);
        for (std::size_t r = 0; r < rows.size(); ++r) {
            out.set(r * (cols.size() + 1), {rows[r], 0});
            for (std::size_t c = 0; c < cols.size(); ++c) {
                double v = 0;
                if (!table::cell(engine, cols[c], rows[r], v)) throw MathError("Math ERROR: valore della tabella non definito");
                out.set(r * (cols.size() + 1) + c + 1, {v, 0});
            }
        }
        return true;
    }
    return false;
}
int Workspace::listByName(const std::string& subName) const {
    if (subName.empty()) return -1;
    for (std::size_t i = 0; i < listNames.size(); ++i) if (listNames[i] == subName) return static_cast<int>(i);
    return -1;
}
void Workspace::selectListFile(std::size_t file) {
    if (file >= listFiles.size()) throw MathError("Argument ERROR: List File da 1 a " + std::to_string(listFiles.size()));
    if (file == settings.listFile) return;
    ListFileData& active = listFiles[settings.listFile];
    active.lists = std::move(lists); active.names = std::move(listNames);
    ListFileData& chosen = listFiles[file];
    lists = std::move(chosen.lists); listNames = std::move(chosen.names);
    chosen = ListFileData{};
    settings.listFile = static_cast<std::uint8_t>(file);
}
void Workspace::setString(std::size_t index, std::string text) {
    if (index >= strings.size()) throw MathError("Argument ERROR: Str da 1 a " + std::to_string(strings.size()));
    if (text.size() > limits::kStringLength) throw MathError("Argument ERROR: una stringa ha al massimo " + std::to_string(limits::kStringLength) + " caratteri");
    strings[index] = std::move(text);
}
void Workspace::setRecursionFormula(std::string formula) {
    if (formula.size() > limits::kFunctionMemoryLength) throw MathError("Memory ERROR: formula troppo lunga");
    if (!formula.empty()) (void)parseExpression(formula);
    modeVars.recFormula = std::move(formula);
}
#if FXAI_MODE_RECURSION
void Workspace::setRecursionTerm(int type, int seq, std::string formula) {
    if (type < 0 || type >= rec::Types || seq < 0 || seq >= rec::Seqs) throw MathError("Argument ERROR: successione di Recursion");
    const std::string e = rec::checkFormula(static_cast<rec::Type>(type), formula);
    if (!formula.empty() && !e.empty()) {
        if (e.rfind("Syntax", 0) == 0) throw SyntaxError(e, 0);
        throw MathError(e);
    }
    if (type == rec::typeIndex(rec::Type::An1) && seq == 0) modeVars.recFormula = std::move(formula);
    else recursion.f[static_cast<std::size_t>(type)][static_cast<std::size_t>(seq)] = std::move(formula);
}
#endif
void Workspace::setFunctionMemory(std::size_t index, std::string expression) {
    if (index >= functionMemories.size()) throw MathError("Argument ERROR: f1-f" + std::to_string(functionMemories.size()));
    if (expression.size() > limits::kFunctionMemoryLength) throw MathError("Memory ERROR: espressione troppo lunga");
    if (!expression.empty()) (void)parseExpression(expression);        // Syntax ERROR prima di memorizzare
    functionMemories[index] = std::move(expression);
}
int Workspace::pixelTest(int row, int column) const { return pixelProbe ? pixelProbe(row, column) : 0; }
std::string Workspace::functionMemory(int n) const {
    return n >= 1 && static_cast<std::size_t>(n) <= functionMemories.size() ? functionMemories[static_cast<std::size_t>(n - 1)] : std::string();
}
#if FXAI_MODE_FINANCIAL
ServiceResolver::FinanceSetup Workspace::financeSetup() const {
    FinanceSetup f;
    f.begin = financial.set.begin; f.days360 = financial.set.days360; f.semi = financial.set.semi;
    return f;
}
// Il valutatore riceve il workspace come risolutore costante: le variabili TVM
// sono dati del workspace che Cmpd_… cambia di proposito (8-49), come Ans.
void Workspace::storeTvm(const double v[7]) const {
    ModeVariables& m = const_cast<Workspace*>(this)->modeVars;
    m.tvmN = v[0]; m.tvmI = v[1]; m.tvmPV = v[2]; m.tvmPMT = v[3]; m.tvmFV = v[4]; m.tvmPY = v[5]; m.tvmCY = v[6];
}
#endif
bool Workspace::storeSystemVariable(const std::string& n, double v) {
    if (!std::isfinite(v)) throw MathError("Math ERROR: valore non finito");
    // V-Window: stessi controlli di GRAPH (Range ERROR).
    double ViewWindow::* const viewFields[] = {&ViewWindow::xmin, &ViewWindow::xmax, &ViewWindow::xscl, &ViewWindow::ymin, &ViewWindow::ymax,
                                               &ViewWindow::yscl, &ViewWindow::tmin, &ViewWindow::tmax, &ViewWindow::tstep};
    const char* const viewNames[] = {"xmin", "xmax", "xscl", "ymin", "ymax", "yscl", "tmin", "tmax", "tptch"};
    for (std::size_t i = 0; i < 9; ++i) {
        if (n != viewNames[i]) continue;
        ViewWindow w = view;
        w.*viewFields[i] = v;
        const std::string bad = validateView(w);
        // Appendice α: un parametro della V-Window non valido e' un Range ERROR.
        if (!bad.empty()) throw MathError("Range ERROR: " + bad.substr(bad.find(':') == std::string::npos ? 0 : bad.find(':') + 2));
        view = w;
        return true;
    }
    if (n == "xfct" || n == "yfct") {
        if (!(v > 0)) throw MathError("Argument ERROR: il fattore di zoom e' positivo");
        (n == "xfct" ? graph.settings.xFactor : graph.settings.yFactor) = v;
        return true;
    }
    if (n == "tblstart") { table.start = v; return true; }
    if (n == "tblend") { table.end = v; return true; }
    if (n == "tblpitch") { if (v == 0) throw MathError("Argument ERROR: TblPitch diverso da 0"); table.step = v; return true; }
    ModeVariables& m = modeVars;
    const struct { const char* name; double* field; } fields[] = {
        {"d_start", &m.dynaStart}, {"d_end", &m.dynaEnd}, {"d_pitch", &m.dynaPitch}, {"r_start", &m.recStart}, {"r_end", &m.recEnd},
        {"rec_a0", &m.recInitial[0]}, {"rec_a1", &m.recInitial[1]}, {"rec_a2", &m.recInitial[2]}, {"rec_b0", &m.recInitial[3]},
        {"rec_b1", &m.recInitial[4]}, {"rec_b2", &m.recInitial[5]}, {"rec_c0", &m.recInitial[6]}, {"rec_c1", &m.recInitial[7]},
        {"rec_c2", &m.recInitial[8]}, {"rec_anstart", &m.recNStart[0]}, {"rec_bnstart", &m.recNStart[1]}, {"rec_cnstart", &m.recNStart[2]},
        {"tvm_n", &m.tvmN}, {"tvm_i", &m.tvmI}, {"tvm_pv", &m.tvmPV}, {"tvm_pmt", &m.tvmPMT}, {"tvm_fv", &m.tvmFV},
        {"tvm_py", &m.tvmPY}, {"tvm_cy", &m.tvmCY}};
    for (const auto& f : fields) {
        if (n != f.name) continue;
        if ((n == "r_start" || n == "r_end") && (v != std::floor(v) || v < 0 || v > 999)) throw MathError("Argument ERROR: R Start / R End interi da 0 a 999");
        if ((n == "tvm_py" || n == "tvm_cy") && !(v > 0)) throw MathError("Argument ERROR: P/Y e C/Y positivi");
        *f.field = v;
        return true;
    }
    return false;
}
bool Workspace::listFits(std::size_t index, std::size_t length) const noexcept {
    if (index >= lists.size() || length > MaxListLength) return false;
    return listElements() - lists[index].size() + length <= MaxListElements;
}
void Workspace::checkListLength(std::size_t index, std::size_t length) const {
    if (index >= lists.size()) throw MathError("Argument ERROR: List da 1 a " + std::to_string(lists.size()));
    if (length > MaxListLength) throw DimensionError("Dimension ERROR: massimo " + std::to_string(MaxListLength) + " elementi in una lista");
    const std::size_t used = listElements() - lists[index].size();
    if (used + length > MaxListElements)
        throw MathError("Memory ERROR: memoria delle liste piena (" + std::to_string(used + length) + " elementi, massimo " +
                        std::to_string(MaxListElements) + ")");
}
const std::string& Workspace::listName(std::size_t index) const {
    static const std::string none;
    return index < listNames.size() ? listNames[index] : none;
}
void Workspace::setListName(std::size_t index, std::string name) {
    if (index >= listNames.size()) throw MathError("Argument ERROR: List da 1 a " + std::to_string(listNames.size()));
    if (name.size() > limits::kListNameLength) throw MathError("Argument ERROR: un sottonome ha al massimo " + std::to_string(limits::kListNameLength) + " caratteri");
    for (char c : name) if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E || c == '"')
        throw MathError("Argument ERROR: sottonome con caratteri non ammessi");
    listNames[index] = std::move(name);
}
void Workspace::storeCollectionAnswer(const CalcValue& value) {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    if (value.isList()) {
        CalcValue l = value; l.normalize();
        fitExact(matrices, l, matrices.listAns.exact.size());
        matrices.listAns = std::move(l);
        return;
    }
    if (!value.isMatrixLike()) return;
    checkStorable(value, "MatAns");
    const bool vector = value.vectorShaped();
    checkBudget(matrices, matrices.matAns.size() + (vector ? matrices.vctAns.size() : 0), value.size() * (vector ? 2 : 1));
    CalcValue m = value;
    m.type = ValueType::Matrix; m.normalize();
    fitExact(matrices, m, matrices.matAns.exact.size() + (vector ? matrices.vctAns.exact.size() : 0));
    if (vector) { CalcValue v = m; v.type = ValueType::Vector; matrices.vctAns = std::move(v); }
    matrices.matAns = std::move(m);
}
std::unique_ptr<Workspace::CollectionSnapshot> Workspace::snapshotCollections() const {
    mem::PlacementScope heavy(mem::Policy::PREFER_PSRAM);
    auto s = std::make_unique<CollectionSnapshot>();
    s->matrices = matrices;
    s->lists = lists;
    s->strings = strings; s->functionMemories = functionMemories; s->modeVars = modeVars; s->view = view;
    s->tableStart = table.start; s->tableEnd = table.end; s->tableStep = table.step;
    s->xFactor = graph.settings.xFactor; s->yFactor = graph.settings.yFactor;
#if FXAI_MODE_SPREADSHEET
    s->listDataColors = listDataColors;
#endif
    return s;
}
void Workspace::restoreCollections(CollectionSnapshot& snapshot) {
    matrices = std::move(snapshot.matrices);
    lists = std::move(snapshot.lists);
#if FXAI_MODE_SPREADSHEET
    listDataColors = std::move(snapshot.listDataColors);
#endif
    strings = std::move(snapshot.strings); functionMemories = std::move(snapshot.functionMemories); modeVars = snapshot.modeVars;
    view = snapshot.view; table.start = snapshot.tableStart; table.end = snapshot.tableEnd; table.step = snapshot.tableStep;
    graph.settings.xFactor = snapshot.xFactor; graph.settings.yFactor = snapshot.yFactor;
}

void Workspace::apply() const { setAngleMode(settings.angle); }

EvalContext Workspace::evalContext() const {
    EvalContext c;
    c.memory = &memory;
    c.complexMode = settings.complex;
    c.names = this;
    c.collections = this;
    c.services = this;
    c.displayMode = static_cast<std::uint8_t>(settings.display.mode);
    c.displayDigits = settings.display.digits;
    return c;
}

bool Workspace::resolve(const std::string& n, double& out) const {
    const struct { const char* name; double value; } vars[] = {
        {"xmin", view.xmin}, {"xmax", view.xmax}, {"xscl", view.xscl}, {"ymin", view.ymin}, {"ymax", view.ymax},
        {"yscl", view.yscl}, {"tmin", view.tmin}, {"tmax", view.tmax}, {"tptch", view.tstep},
        {"tblstart", table.start}, {"tblend", table.end}, {"tblpitch", table.step}, {"xdot", viewXdot(view)}};
    for (const auto& v : vars) if (n == v.name) { out = v.value; return true; }
    // v1.12.0: VARS FACTOR, DYNA, RECURSION, TVM
    const ModeVariables& m = modeVars;
    const struct { const char* name; double value; } more[] = {
        {"xfct", graph.settings.xFactor}, {"yfct", graph.settings.yFactor}, {"d_start", m.dynaStart}, {"d_end", m.dynaEnd},
        {"d_pitch", m.dynaPitch}, {"r_start", m.recStart}, {"r_end", m.recEnd}, {"rec_a0", m.recInitial[0]}, {"rec_a1", m.recInitial[1]},
        {"rec_a2", m.recInitial[2]}, {"rec_b0", m.recInitial[3]}, {"rec_b1", m.recInitial[4]}, {"rec_b2", m.recInitial[5]},
        {"rec_c0", m.recInitial[6]}, {"rec_c1", m.recInitial[7]}, {"rec_c2", m.recInitial[8]}, {"rec_anstart", m.recNStart[0]},
        {"rec_bnstart", m.recNStart[1]}, {"rec_cnstart", m.recNStart[2]}, {"tvm_n", m.tvmN}, {"tvm_i", m.tvmI}, {"tvm_pv", m.tvmPV},
        {"tvm_pmt", m.tvmPMT}, {"tvm_fv", m.tvmFV}, {"tvm_py", m.tvmPY}, {"tvm_cy", m.tvmCY}};
    for (const auto& v : more) if (n == v.name) { out = v.value; return true; }
    // VARS STAT: risultati calcolati dalle liste scelte in Statistics (XList, YList).
    if (n.compare(0, 5, "stat_") == 0 || n.compare(0, 4, "reg_") == 0) return statisticVariable(n, out);
    return false;
}
bool Workspace::statisticVariable(const std::string& n, double& out) const {
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.18.0 (Q16): i valori dell'ultimo calcolo di Statistics (sezione 0x0101);
    // le variabili nuove (PTS, INPUT, RESULT) valgono 0 finche' non si calcolano;
    // quelle della v1.16.0 senza un calcolo salvato si ricalcolano dalle liste.
    if (n == "reg_type") { out = settings.statRegType == 0xFF ? -1 : settings.statRegType; return true; }
    const int id = stats::resultVarByName(n);
    if (id >= 0 && statistics.value(static_cast<std::uint8_t>(id), out)) return true;
    if (id >= static_cast<int>(stats::VX1)) { out = 0; return true; }
    if (settings.statRegType >= static_cast<std::uint8_t>(stats::RegType::Count) && settings.statRegType != 0xFF && n.compare(0, 4, "reg_") == 0) {
        // Sin, Logistic, a+bx senza valori salvati: si ricalcolano con il nucleo della v1.18.0.
        const auto& rx = lists[settings.statXList];
        const auto& ry = lists[settings.statYList];
        if (rx.empty() || rx.size() != ry.size()) throw MathError("Math ERROR: dati di Statistics insufficienti (XList / YList)");
        std::vector<std::pair<std::uint8_t, double>> vars;
        stats::fitVars(stats::fit(static_cast<stats::Reg>(settings.statRegType), rx, ry), vars);
        for (const auto& [v, value] : vars) if (v == id) { out = value; return true; }
        return false;
    }
#endif
    const auto& x = lists[settings.statXList];
    const auto& y = lists[settings.statYList];
    auto need = [](bool ok) { if (!ok) throw MathError("Math ERROR: dati di Statistics insufficienti (XList / YList)"); };
    if (n == "reg_type") { out = settings.statRegType == 0xFF ? -1 : settings.statRegType; return true; }
    if (n.compare(0, 4, "reg_") == 0) {
        if (settings.statRegType >= static_cast<std::uint8_t>(stats::RegType::Count))
            throw MathError("Math ERROR: nessuna regressione calcolata in Statistics");
        need(!x.empty() && x.size() == y.size());
        const stats::Regression r = stats::regress(static_cast<stats::RegType>(settings.statRegType), x, y);
        const char* const coef[] = {"reg_a", "reg_b", "reg_c", "reg_d", "reg_e"};
        for (std::size_t i = 0; i < 5; ++i) if (n == coef[i]) { out = i < r.coef.size() ? r.coef[i] : 0; return true; }
        if (n == "reg_r") { out = r.r; return true; }
        if (n == "reg_r2") { out = r.r2; return true; }
        if (n == "reg_mse") { out = r.mse; return true; }
        return false;
    }
    const bool second = n == "stat_meany" || n == "stat_sumy" || n == "stat_sumy2" || n == "stat_sumxy" || n == "stat_popsdy" ||
                        n == "stat_sdy" || n == "stat_miny" || n == "stat_maxy";
    if (second) {
        need(!x.empty() && x.size() == y.size());
        const stats::TwoVar t = stats::twoVariable(x, y);
        const struct { const char* name; double value; } v[] = {{"stat_meany", t.meanY}, {"stat_sumy", t.sumY}, {"stat_sumy2", t.sumY2},
            {"stat_sumxy", t.sumXY}, {"stat_popsdy", t.popSdY}, {"stat_sdy", t.sampleSdY}, {"stat_miny", t.minY}, {"stat_maxy", t.maxY}};
        for (const auto& e : v) if (n == e.name) { out = e.value; return true; }
        return false;
    }
    need(!x.empty());
    const stats::OneVar o = stats::oneVariable(x);
    const struct { const char* name; double value; } v[] = {{"stat_n", o.n}, {"stat_meanx", o.mean}, {"stat_sumx", o.sum},
        {"stat_sumx2", o.sumSq}, {"stat_popsdx", o.popSd}, {"stat_sdx", o.sampleSd}, {"stat_minx", o.min}, {"stat_maxx", o.max},
        {"stat_q1", o.q1}, {"stat_q3", o.q3}, {"stat_med", o.median}, {"stat_mod", o.modes.empty() ? o.mean : o.modes.front()},
        {"stat_hstart", o.min}, {"stat_hpitch", (o.max - o.min) / 10.0}};
    for (const auto& e : v) if (n == e.name) { out = e.value; return true; }
    return false;
}

void Workspace::addHistory(HistoryEntry entry) {
    history.push_back(std::move(entry));
    if (history.size() > MaxHistory) history.erase(history.begin());
}

// ---------------------------------------------------------------- serialisation
namespace {
constexpr std::uint32_t Magic = 0x46584157;   // "WAXF"
// Version 2 (v1.7.0) adds exact values, the Frac Result setting and complex Ans;
// version 3 (v1.8.0) the GRAPH data: 20 functions with line style and the
// parametric Yt, Setup items, V-Window/graph memories, sketches, overlay and
// project name. Version 1 (v1.6.0), 2 and 3 records are still accepted.
// Version 4 (v1.8.0, TABLE completion) adds the table variable, the table
// function type and the generated (possibly edited) rows.
// Version 5 (v1.9.0) appends the file store setting and the 3D Graph data.
// Version 6 (v1.10.0) aggiunge in coda la modalita' Input/Output, le memorie
// di matrici e vettori (Mat A-Z, Vct A-Z, MatAns, VctAns, ListAns) e i
// risultati lista / matrice / vettore della cronologia. I record delle
// versioni 1-5 si caricano con i valori predefiniti: Math, nessuna matrice.
// Version 7 (v1.11.0) aggiunge in coda: modalita' Base-N, Simplify, formato
// CSV e liste di Statistics; List 7-26 (List 1-6 restano dove erano) e i
// sottonomi delle 26 liste; le forme esatte delle memorie di matrici e
// vettori; base e frazione non ridotta (▶Simp) delle righe della cronologia;
// i grafici dei comandi di Run-Matrix. I record delle versioni 1-6 si caricano
// con i valori predefiniti di questi campi.
// Version 8 (v1.12.0) sposta i dati di EQUATION in coda: coefficienti come
// numeri con forma esatta (eq::Number), griglia SIML fissa 6 x 7, limiti e
// variabile del Solver, ultime soluzioni (SimRes, PlyRes). Il blocco della
// versione 1-7 (coefficienti double) non viene piu' scritto; i record 1-7 si
// convertono senza perdite (fromStoredDouble, celle SIML riportate alla loro
// riga e colonna, valore iniziale del Solver nella variabile X).
// Version 9 (v1.13.0, completamento di Run-Matrix) aggiunge in coda: List File attivo, Sub Name e tipo
// dell'ultima regressione; le variabili r e θ; le liste e i sottonomi degli
// altri List File (1-6); function memory f1-f20; Str 1-20; le variabili di
// Dyna Graph, Recursion e TVM; per le righe della cronologia lo spostamento
// ENG, i risultati intermedi di ◢ e i risultati stringa. I record delle
// versioni 1-8 si caricano con i valori predefiniti di questi campi.
// Version 10 (v1.14.0, completamento di 3D Graph) toglie il blocco 3D della
// versione 5 dal mezzo del record e aggiunge in coda il nuovo stato del 3D
// Graph: le tre funzioni (tipo, modulo, espressioni, coefficienti, selezione,
// colori), la 3D View Window con Xgrid/Ygrid, S, T, θ e φ, il Setup, lo zoom,
// le 3D V-Win 1-6 e le 3D G-Mem 1-20 (g3d::encode). I record 5-9 convertono
// Z1-Z3 in grafici Z=, la griglia (celle) in punti e yaw/pitch in θ/φ.
// Version 11 (v1.15.0, fondamenta comuni) aggiunge in coda le sezioni TLV:
// u16 numero, poi per sezione u16 id, u16 versione, u32 lunghezza e i dati,
// in ordine di id crescente (id duplicati o fuori ordine: record non valido).
// Le sezioni sconosciute o piu' nuove restano in Workspace::preservedSections
// e vengono riscritte intatte. Dalla v1.15.0 ogni modalita' nuova aggiunge una
// sezione invece di una versione del formato.
#if FXAI_BOARD_PICO_PLUS_2W
// Version 12 (v1.17.0, solo Pimoroni Pico Plus 2 W): dopo la versione la firma
// del firmware che scrive (str "<scheda> <versione>"), e nella coda TLV un
// CRC-32 per sezione (u32 dopo la lunghezza). Una sezione di modalita'
// danneggiata o non decodificabile viene isolata (la modalita' riparte dai
// valori iniziali, Workspace::damagedSections) invece di rendere illeggibile
// tutto il record. Il Pico 2 W congelato scrive ancora la versione 11.
constexpr std::uint16_t Version = 12;
#else
constexpr std::uint16_t Version = 11;
#endif
constexpr std::size_t MaxGraph3DSet = 16 * 1024;   // un insieme codificato (tre espressioni da 1000 byte al massimo)
constexpr std::size_t LegacyLists = 6;     // liste del blocco delle versioni 1-6
constexpr std::uint8_t NoValue = 0xFF;      // byte di tipo di una memoria non definita
constexpr std::size_t LegacyFunctions = 6;

struct Writer {
    std::vector<std::uint8_t> out;
    void u8(std::uint8_t v) { out.push_back(v); }
    void u16(std::uint16_t v) { u8(static_cast<std::uint8_t>(v)); u8(static_cast<std::uint8_t>(v >> 8)); }
    void u32(std::uint32_t v) { u16(static_cast<std::uint16_t>(v)); u16(static_cast<std::uint16_t>(v >> 16)); }
    void f64(double v) { std::uint64_t b; std::memcpy(&b, &v, 8); u32(static_cast<std::uint32_t>(b)); u32(static_cast<std::uint32_t>(b >> 32)); }
    void str(const std::string& s) { const auto n = static_cast<std::uint16_t>(std::min<std::size_t>(s.size(), 4000)); u16(n); out.insert(out.end(), s.begin(), s.begin() + n); }
    void blob(const std::string& s) { u32(static_cast<std::uint32_t>(s.size())); out.insert(out.end(), s.begin(), s.end()); }
    void f32(float v) { std::uint32_t b; std::memcpy(&b, &v, 4); u32(b); }
    void i64(std::int64_t v) { const auto b = static_cast<std::uint64_t>(v); u32(static_cast<std::uint32_t>(b)); u32(static_cast<std::uint32_t>(b >> 32)); }
    void slot(const ExactSlot& e) {
        u8(static_cast<std::uint8_t>((e.valid ? 1 : 0) | (e.decimal ? 2 : 0) | (e.value.form() == exact::Value::Form::Pi ? 4 : 0)));
        u8(static_cast<std::uint8_t>(e.value.termCount()));
        for (std::size_t i = 0; i < e.value.termCount(); ++i) { const auto& t = e.value.term(i); i64(t.coef.num); i64(t.coef.den); i64(t.radicand); }
    }
    // Lista / matrice / vettore: tipo, righe, colonne, indicatori (1 = parti
    // immaginarie, 2 = elementi omessi), poi gli elementi (8 byte l'uno, 16 se
    // complessi).
    void value(const CalcValue& v, bool withElements = true) {
        if (v.rows == 0 || v.cols == 0 || (withElements && v.empty())) { u8(NoValue); return; }
        const bool elements = withElements && !v.empty();
        u8(static_cast<std::uint8_t>(v.type)); u16(v.rows); u16(v.cols);
        u8(static_cast<std::uint8_t>((elements && v.complex() ? 1 : 0) | (elements ? 0 : 2)));
        if (!elements) return;
        for (double d : v.re) f64(d);
        if (v.complex()) for (double d : v.im) f64(d);
    }
};
// Numero di EQUATION (v8): indicatori (1 forma esatta, 2 decimale), valore
// complesso, forma esatta (parte reale e immaginaria).
void writeNumber(Writer& w, const eq::Number& n) {
    w.u8(static_cast<std::uint8_t>((n.hasExact ? 1 : 0) | (n.decimal ? 2 : 0)));
    w.f64(n.value.real()); w.f64(n.value.imag());
    if (n.hasExact) { w.slot(ExactSlot{n.exact.re, true, false}); w.slot(ExactSlot{n.exact.im, true, false}); }
}
struct Reader {
    const std::uint8_t* p; std::size_t n; std::size_t i{}; bool ok{true};
    bool need(std::size_t k) { if (!ok || i + k > n) { ok = false; return false; } return true; }
    std::uint8_t u8() { if (!need(1)) return 0; return p[i++]; }
    std::uint16_t u16() { const std::uint16_t a = u8(); return static_cast<std::uint16_t>(a | (u8() << 8)); }
    std::uint32_t u32() { const std::uint32_t a = u16(); return a | (static_cast<std::uint32_t>(u16()) << 16); }
    double f64() { const std::uint64_t a = u32(); const std::uint64_t b = u32(); const std::uint64_t bits = a | (b << 32); double v; std::memcpy(&v, &bits, 8); return v; }
    std::string str() { const std::uint16_t k = u16(); if (!need(k)) return {}; std::string s(reinterpret_cast<const char*>(p + i), k); i += k; return s; }
    std::string blob(std::size_t max) { const std::uint32_t k = u32(); if (k > max) { ok = false; return {}; } if (!need(k)) return {}; std::string s(reinterpret_cast<const char*>(p + i), k); i += k; return s; }
    float f32() { const std::uint32_t b = u32(); float v; std::memcpy(&v, &b, 4); return v; }
    std::int64_t i64() { const std::uint64_t a = u32(); const std::uint64_t b = u32(); return static_cast<std::int64_t>(a | (b << 32)); }
    // Exact slots are rebuilt through the normalising constructors, so a
    // corrupted record can never produce a non-canonical value.
    ExactSlot slot() {
        ExactSlot e;
        const std::uint8_t flags = u8(), count = u8();
        if (count > exact::Value::MaxTerms || flags > 7) { ok = false; return e; }
        exact::Term t[exact::Value::MaxTerms]{};
        for (std::uint8_t k = 0; k < count; ++k) {
            const std::int64_t num = i64(), den = i64(), rad = i64();
            if (!exact::Rational::make(num, den, t[k].coef) || !(t[k].coef == exact::Rational{num, den}) || rad < 1 || rad > exact::Value::MaxRadicand) { ok = false; return e; }
            t[k].radicand = rad;
        }
        if (flags & 4) {
            if (count != 1 || t[0].radicand != 1) { ok = false; return e; }
            e.value = exact::Value::piTimes(t[0].coef);
        } else if (!exact::Value::fromTerms(t, count, e.value) || e.value.termCount() != count) { ok = false; return e; }
        e.valid = (flags & 1) != 0; e.decimal = (flags & 2) != 0;
        return e;
    }
    bool number(eq::Number& out) {
        const std::uint8_t flags = u8();
        const double re = f64(), im = f64();
        if (!ok || flags > 3 || !std::isfinite(re) || !std::isfinite(im)) return ok = false;
        if (flags & 1) {
            const ExactSlot a = slot(), b = slot();
            if (!ok || !a.valid || !b.valid) return ok = false;
            out = eq::Number::fromExact({a.value, b.value}, (flags & 2) != 0);
            // La forma esatta deve corrispondere al valore memorizzato.
            const Complex z = out.value;
            if (!(std::abs(z.real() - re) <= 1e-12 * std::max(1.0, std::abs(re))) || !(std::abs(z.imag() - im) <= 1e-12 * std::max(1.0, std::abs(im)))) return ok = false;
        } else {
            if (flags & 2) return ok = false;
            out = eq::Number::fromComplex({re, im});
        }
        return true;
    }
    // Legge cio' che Writer::value() ha scritto e lo controlla con i limiti di
    // questa scheda (un record lo legge solo la scheda che l'ha scritto).
    // allowOmitted: i risultati della cronologia possono avere solo tipo e dimensioni.
    bool value(CalcValue& out, bool allowOmitted = false) {
        out = CalcValue{};
        const std::uint8_t type = u8();
        if (!ok) return false;
        if (type == NoValue) return true;
        if (type < 1 || type > 3) return ok = false;
        const std::uint16_t rows = u16(), cols = u16();
        const std::uint8_t flags = u8();
        if (!ok || flags > 3 || rows < 1 || cols < 1) return ok = false;
        const std::size_t count = static_cast<std::size_t>(rows) * cols;
        const bool list = type == static_cast<std::uint8_t>(ValueType::List);
        if (list ? (cols != 1 || rows > limits::kListMaxLength)
                 : (rows > limits::kMatrixMaxDim || cols > limits::kMatrixMaxDim || count > limits::kMatrixElements)) return ok = false;
        out.type = static_cast<ValueType>(type); out.rows = rows; out.cols = cols;
        if (flags & 2) return allowOmitted ? true : (ok = false);
        if (!need(count * ((flags & 1) ? 16 : 8))) return false;
        out.re.resize(count);
        for (double& d : out.re) { d = f64(); if (!std::isfinite(d)) return ok = false; }
        if (flags & 1) { out.im.resize(count); for (double& d : out.im) { d = f64(); if (!std::isfinite(d)) return ok = false; } }
        return ok;
    }
};
} // namespace

std::uint16_t workspaceRecordVersion() noexcept { return Version; }

std::vector<std::uint8_t> serializeWorkspace(const Workspace& ws) {
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    return serializeWorkspace(ws, codecs, count);
}

#if FXAI_BOARD_PICO_PLUS_2W
namespace { std::vector<std::uint8_t> serializeAt(const Workspace& ws, const SectionCodec* codecs, std::size_t count, std::uint16_t version); }
#ifndef FXAI_VERSION_STRING
#define FXAI_VERSION_STRING "dev"
#endif
std::vector<std::uint8_t> serializeWorkspace(const Workspace& ws, const SectionCodec* codecs, std::size_t count) { return serializeAt(ws, codecs, count, Version); }
std::vector<std::uint8_t> serializeWorkspaceV11(const Workspace& ws) {
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    return serializeAt(ws, codecs, count, 11);
}
std::vector<std::uint8_t> serializeWorkspaceV11(const Workspace& ws, const SectionCodec* codecs, std::size_t count) { return serializeAt(ws, codecs, count, 11); }
namespace {
std::vector<std::uint8_t> serializeAt(const Workspace& ws, const SectionCodec* codecs, std::size_t count, std::uint16_t version) {
    Writer w;
    w.u32(Magic); w.u16(version);
    if (version >= 12) w.str(std::string(FXAI_BOARD_ID) + " " + FXAI_VERSION_STRING);
#else
std::vector<std::uint8_t> serializeWorkspace(const Workspace& ws, const SectionCodec* codecs, std::size_t count) {
    Writer w;
    w.u32(Magic); w.u16(Version);
#endif
    const Settings& s = ws.settings;
    w.u8(static_cast<std::uint8_t>(s.angle)); w.u8(static_cast<std::uint8_t>(s.display.mode)); w.u8(s.display.digits);
    w.u8(static_cast<std::uint8_t>(s.complex)); w.u8(s.fractionResults ? 1 : 0); w.u8(s.lcdBacklight); w.u8(s.kbdBacklight);
    w.str(s.wifiSsid); w.str(s.wifiPassword); w.str(s.relayHost); w.u16(s.relayPort); w.str(s.relayPath); w.str(s.relayToken);
    w.u8(s.aiProvider); w.str(s.aiModel); w.u16(s.aiMaxChars);
    w.u8(s.mixedFractions ? 1 : 0);
    for (char v = 'A'; v <= 'Z'; ++v) { w.f64(ws.memory.recall(v)); w.slot(ws.memory.exactSlot(v)); }
    const CalculatorMemory& m = ws.memory;
    w.f64(m.answer()); w.f64(m.answerImag()); w.slot(m.exactAnswerSlot());
    w.f64(m.previousAnswer()); w.f64(m.previousAnswerImag()); w.slot(m.exactPreviousAnswerSlot());
    w.u16(static_cast<std::uint16_t>(ws.history.size()));
    for (const auto& h : ws.history) {
        w.str(h.expression); w.f64(h.value.real()); w.f64(h.value.imag()); w.str(h.error); w.u8(h.view);
        w.slot(h.exact); w.u8(static_cast<std::uint8_t>((h.numerical ? 1 : 0) | (h.flipMixed ? 2 : 0)));
    }
    w.u8(static_cast<std::uint8_t>(ws.functions.size()));
    for (const auto& f : ws.functions) {
        w.str(f.expr); w.u8(static_cast<std::uint8_t>(f.type)); w.u8(f.selected ? 1 : 0); w.u8(f.color);
        w.u8(static_cast<std::uint8_t>(f.style)); w.str(f.expr2);
    }
    auto view = [&](const ViewWindow& v) { for (double d : {v.xmin, v.xmax, v.xscl, v.ymin, v.ymax, v.yscl, v.tmin, v.tmax, v.tstep}) w.f64(d); };
    view(ws.view);
    const GraphState& g = ws.graph;
    const GraphSettings& gs = g.settings;
    w.u8(static_cast<std::uint8_t>(gs.funcType));
    w.u8(static_cast<std::uint8_t>((gs.plotDraw ? 1 : 0) | (gs.derivative ? 2 : 0) | (gs.coord ? 4 : 0) | (gs.label ? 8 : 0) |
                                   (gs.graphFunc ? 16 : 0) | (gs.simulGraph ? 32 : 0) | (gs.ineqUnion ? 64 : 0)));
    w.u8(static_cast<std::uint8_t>(gs.grid)); w.u8(static_cast<std::uint8_t>(gs.axes));
    w.u8(static_cast<std::uint8_t>(gs.sketchLine)); w.u8(gs.plotColor);
    w.f64(gs.xFactor); w.f64(gs.yFactor);
    w.u8(gs.background); w.str(gs.backgroundFile); w.u8(gs.fade);
    w.u8(g.vmemUsed);
    for (const auto& m : g.vmem) view(m);
    for (const auto& m : g.gmem) w.blob(m);
    w.u16(static_cast<std::uint16_t>(g.sketch.size()));
    for (const auto& s : g.sketch) {
        w.u8(static_cast<std::uint8_t>(s.kind)); w.f64(s.x0); w.f64(s.y0); w.f64(s.x1); w.f64(s.y1);
        w.u8(s.color); w.u8(static_cast<std::uint8_t>(s.style)); w.str(s.text);
        w.u16(static_cast<std::uint16_t>(s.path.size())); for (float f : s.path) w.f32(f);
    }
    w.str(g.overlay); w.str(g.project); w.u8(g.projectModified ? 1 : 0);
    w.f64(ws.table.start); w.f64(ws.table.end); w.f64(ws.table.step);
    w.u8(static_cast<std::uint8_t>(ws.table.variable)); w.u8(ws.table.list); w.u8(static_cast<std::uint8_t>(ws.table.funcType));
    w.u8(ws.table.generated ? 1 : 0);
    w.u16(static_cast<std::uint16_t>(ws.table.rows.size())); for (double d : ws.table.rows) w.f64(d);
    for (std::size_t li = 0; li < LegacyLists; ++li) { const auto& l = ws.lists[li]; w.u16(static_cast<std::uint16_t>(l.size())); for (double d : l) w.f64(d); }
    // (v1-v7: qui c'era il blocco di EQUATION, ora in coda al record v8)
    w.u16(static_cast<std::uint16_t>(ws.chat.size()));
    for (const auto& m : ws.chat) { w.u8(m.fromUser ? 1 : 0); w.str(m.text); }
    // v5 (v10: il blocco 3D della versione 5 e' in coda al record)
    w.u8(static_cast<std::uint8_t>(ws.settings.fileStore));
    // v6
    w.u8(static_cast<std::uint8_t>(ws.settings.inputMode));
    const CollectionMemory& cm = ws.matrices;
    for (const CalcValue& v : cm.mat) w.value(v);
    for (const CalcValue& v : cm.vct) w.value(v);
    w.value(cm.matAns); w.value(cm.vctAns); w.value(cm.listAns);
    std::uint16_t results = 0;
    for (const auto& h : ws.history) if (h.collection) ++results;
    w.u16(results);
    for (std::size_t i = 0; i < ws.history.size(); ++i) {
        const auto& c = ws.history[i].collection;
        if (!c) continue;
        w.u16(static_cast<std::uint16_t>(i));
        w.value(c->value, !c->value.empty());
        const bool exact = !c->value.empty() && c->exact.size() == c->value.size();
        w.u8(static_cast<std::uint8_t>((exact ? 1 : 0) | (c->decimal ? 2 : 0)));
        if (exact) for (const exact::Value& e : c->exact) w.slot(ExactSlot{e, true, false});
    }
    // v7
    const Settings& st = ws.settings;
    w.u8(static_cast<std::uint8_t>(st.baseMode)); w.u8(st.simplifyManual ? 1 : 0);
    w.u8(static_cast<std::uint8_t>(st.csvSeparator)); w.u8(static_cast<std::uint8_t>(st.csvDecimal));
    w.u8(st.statXList); w.u8(st.statYList);
    for (std::size_t li = LegacyLists; li < Workspace::ListCount; ++li) {
        const auto& l = ws.lists[li]; w.u16(static_cast<std::uint16_t>(l.size())); for (double d : l) w.f64(d);
    }
    for (const auto& n : ws.listNames) w.str(n);
    auto exactForms = [&](const CalcValue& v) {
        const bool has = v.hasExact();
        w.u8(has ? 1 : 0);
        if (has) for (const exact::Value& e : v.exact) w.slot(ExactSlot{e, true, false});
    };
    for (const CalcValue& v : cm.mat) exactForms(v);
    for (const CalcValue& v : cm.vct) exactForms(v);
    exactForms(cm.matAns); exactForms(cm.vctAns); exactForms(cm.listAns);
    std::uint16_t extras = 0;
    auto extra = [](const HistoryEntry& h) { return h.base != 0 || h.fracDen != 0 || h.simpFactor != 0 || h.command; };
    for (const auto& h : ws.history) if (extra(h)) ++extras;
    w.u16(extras);
    for (std::size_t i = 0; i < ws.history.size(); ++i) {
        const HistoryEntry& h = ws.history[i];
        if (!extra(h)) continue;
        w.u16(static_cast<std::uint16_t>(i)); w.u8(h.base); w.i64(h.fracNum); w.i64(h.fracDen); w.u32(h.simpFactor);
        w.u8(h.command ? 1 : 0);
    }
    w.u8(static_cast<std::uint8_t>(g.commandGraphs.size()));
    for (const CommandGraph& cg : g.commandGraphs) {
        w.u8(static_cast<std::uint8_t>(cg.type)); w.str(cg.expr); w.str(cg.expr2); w.u8(cg.color); w.u8(static_cast<std::uint8_t>(cg.style));
    }
    // v8: EQUATION
    const EquationState& e = ws.equation;
    w.u8(e.unknowns); for (const eq::Number& n : e.simultaneous) writeNumber(w, n);
    w.u8(e.degree); for (const eq::Number& n : e.polynomial) writeNumber(w, n);
    w.str(e.solverExpr); w.f64(e.solverLower); w.f64(e.solverUpper); w.u8(static_cast<std::uint8_t>(e.solverVariable));
    w.u8(e.ineqDegree); w.u8(e.ineqRelation); for (const eq::Number& n : e.inequality) writeNumber(w, n);
    w.value(e.simResult); exactForms(e.simResult);
    w.value(e.polyResult); exactForms(e.polyResult);
    // v9: Run-Matrix (v1.13.0)
    w.u8(st.listFile); w.u8(st.subName ? 1 : 0); w.u8(st.statRegType);
    for (char slot : {CalculatorMemory::RSlot, CalculatorMemory::ThetaSlot}) { w.f64(ws.memory.recall(slot)); w.slot(ws.memory.exactSlot(slot)); w.u8(ws.memory.used(slot) ? 1 : 0); }
    for (const ListFileData& f : ws.listFiles) {
        for (const auto& l : f.lists) { w.u16(static_cast<std::uint16_t>(l.size())); for (double d : l) w.f64(d); }
        for (const auto& n : f.names) w.str(n);
    }
    for (const auto& f : ws.functionMemories) w.str(f);
    for (const auto& t : ws.strings) w.str(t);
    const ModeVariables& mv = ws.modeVars;
    for (double d : {mv.dynaStart, mv.dynaEnd, mv.dynaPitch, mv.recStart, mv.recEnd}) w.f64(d);
    for (double d : mv.recInitial) w.f64(d);
    for (double d : mv.recNStart) w.f64(d);
    for (double d : {mv.tvmN, mv.tvmI, mv.tvmPV, mv.tvmPMT, mv.tvmFV, mv.tvmPY, mv.tvmCY}) w.f64(d);
    w.str(mv.recFormula);
    // Celle digitate come decimali (bit per elemento) delle memorie con forme esatte.
    auto decimals = [&](const CalcValue& v) {
        const bool has = v.hasExact() && v.anyDecimal();
        w.u8(has ? 1 : 0);
        if (!has) return;
        for (std::size_t k = 0; k < v.size(); k += 8) {
            std::uint8_t b = 0;
            for (std::size_t j = 0; j < 8 && k + j < v.size(); ++j) if (v.decimalAt(k + j)) b = static_cast<std::uint8_t>(b | (1u << j));
            w.u8(b);
        }
    };
    for (const CalcValue& v : cm.mat) decimals(v);
    for (const CalcValue& v : cm.vct) decimals(v);
    decimals(cm.matAns); decimals(cm.vctAns); decimals(cm.listAns);
    auto extra8 = [](const HistoryEntry& h) { return h.engShift != 0 || !h.displays.empty() || !h.text.empty(); };
    std::uint16_t extras8 = 0;
    for (const auto& h : ws.history) if (extra8(h)) ++extras8;
    w.u16(extras8);
    for (std::size_t i = 0; i < ws.history.size(); ++i) {
        const HistoryEntry& h = ws.history[i];
        if (!extra8(h)) continue;
        w.u16(static_cast<std::uint16_t>(i)); w.u8(static_cast<std::uint8_t>(h.engShift));
        w.u8(static_cast<std::uint8_t>(std::min<std::size_t>(h.displays.size(), 255)));
        for (std::size_t k = 0; k < h.displays.size() && k < 255; ++k) w.str(h.displays[k]);
        w.str(h.text);
    }
    // v10: 3D Graph (v1.14.0)
    const Graph3DState& g3 = ws.graph3d;
    w.blob(g3d::encode(g3.set));
    w.f32(g3.zoom);
    w.u8(g3.vmemUsed);
    for (const g3d::Window& vw : g3.vmem) w.blob(g3d::encodeWindow(vw));
    for (const std::string& m : g3.gmem) w.blob(m);
    // v11: sezioni TLV (v1.15.0). Una sezione conservata vince sulla codifica
    // conosciuta con lo stesso id solo se e' di una versione piu' nuova (i dati
    // di un firmware successivo non si perdono).
    std::vector<RecordSection> sections;
    for (std::size_t i = 0; i < count; ++i) {
        const SectionCodec& c = codecs[i];
        bool newer = false;
        for (const RecordSection& p : ws.preservedSections) newer = newer || (p.id == c.id && p.version > c.version);
        if (newer || !c.present(ws)) continue;
        RecordSection sec;
        sec.id = c.id; sec.version = c.version;
#if FXAI_MODE_CAS
        if (c.written) sec.version = c.written(ws);
#endif
        c.encode(ws, sec.data);
        sections.push_back(std::move(sec));
    }
    for (const RecordSection& p : ws.preservedSections) {
        bool known = false;
        for (const RecordSection& q : sections) known = known || q.id == p.id;
        if (!known) sections.push_back(p);
    }
    std::sort(sections.begin(), sections.end(), [](const RecordSection& a, const RecordSection& b) { return a.id < b.id; });
    w.u16(static_cast<std::uint16_t>(sections.size()));
    for (const RecordSection& sec : sections) {
        w.u16(sec.id); w.u16(sec.version); w.u32(static_cast<std::uint32_t>(sec.data.size()));
#if FXAI_BOARD_PICO_PLUS_2W
        if (version >= 12) w.u32(storage::crc32(sec.data.data(), sec.data.size()));
#endif
        w.out.insert(w.out.end(), sec.data.begin(), sec.data.end());
    }
    return std::move(w.out);
}
#if FXAI_BOARD_PICO_PLUS_2W
} // namespace
#endif

namespace {
// Blocco 3D delle versioni 5-9 (v1.9.0-v1.13.1): superfici Z1-Z3 con la
// selezione, finestra X/Y/Z, griglia in celle (5-128) e vista yaw/pitch/zoom.
// Diventa lo stato della v1.14.0: grafici Z=, Xgrid = Ygrid = celle + 1 punti
// (2-50), θ e φ con la stessa orientazione della vista (yaw = -θ - 90,
// pitch = 90 - φ), stesso zoom. Gli stessi controlli della versione 9.
bool readLegacyGraph3D(Reader& r, Graph3DState& g3) {
    if (r.u8() != g3d::Functions) return false;
    std::array<std::string, g3d::Functions> z{};
    std::array<bool, g3d::Functions> sel{};
    for (std::size_t i = 0; i < g3d::Functions; ++i) {
        z[i] = r.str(); sel[i] = r.u8() != 0;
        if (z[i].size() > MaxGraphExpression) return false;
    }
    double box[6];
    for (double& d : box) d = r.f64();
    const int grid = r.u8();
    const float yaw = r.f32(), pitch = r.f32(), zoom = r.f32();
    if (!r.ok) return false;
    if (!(box[0] < box[1]) || !(box[2] < box[3]) || !(box[4] < box[5]) || grid < 5 || grid > 128) return false;
    for (std::size_t i = 0; i < g3d::Functions; ++i) if (sel[i] && z[i].empty()) return false;
    if (!std::isfinite(yaw) || !std::isfinite(pitch) || !(zoom > 0.05F && zoom < 20.0F)) return false;
    g3.reset();                                   // in place: no Graph3DState temporary on the stack
    for (std::size_t i = 0; i < g3d::Functions; ++i) {
        g3d::Function& f = g3.set.fns[i];
        if (z[i].empty()) continue;
        f.kind = g3d::Kind::Z; f.expr[0] = std::move(z[i]); f.selected = sel[i];
    }
    g3d::Window& w = g3.set.window;
    w.xmin = box[0]; w.xmax = box[1]; w.ymin = box[2]; w.ymax = box[3]; w.zmin = box[4]; w.zmax = box[5];
    w.xgrid = w.ygrid = std::clamp(grid + 1, g3d::MinGrid, g3d::MaxGrid);
    w.theta = g3d::normalizeTheta(-(static_cast<double>(yaw) + 90.0));
    w.phi = g3d::normalizePhi(90.0 - static_cast<double>(pitch));
    if (!g3d::validate(w).empty()) {   // valori oltre 1E98 accettati dalla v1.9.0: finestra iniziale, stessa vista
        const double theta = w.theta, phi = w.phi;
        w = g3d::Window{};
        w.theta = theta; w.phi = phi;
    }
    g3.zoom = zoom;
    return true;
}
} // namespace

bool deserializeWorkspace(const std::uint8_t* data, std::size_t size, Workspace& out) {
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    return deserializeWorkspace(data, size, out, codecs, count);
}

bool deserializeWorkspace(const std::uint8_t* data, std::size_t size, Workspace& out, const SectionCodec* codecs, std::size_t count) {
    if (!data) return false;
    Reader r{data, size};
    if (r.u32() != Magic || !r.ok) return false;
    const std::uint16_t version = r.u16();
    if (version < 1 || version > Version || !r.ok) return false;
    const bool v2 = version >= 2;
#if FXAI_BOARD_PICO_PLUS_2W
    std::string origin;
    if (version >= 12) { origin = r.str(); if (!r.ok || origin.size() > 64) return false; }
#endif
    // The workspace being decoded lives on the heap (PSRAM on the Pico Plus
    // 2 W): as a local it took about 5.4 KB of the 32 KB stack.
    const auto holder = std::make_unique<Workspace>();
    Workspace& ws = *holder;
    Settings& s = ws.settings;
    const auto angle = r.u8(); if (angle > 2) return false; s.angle = static_cast<AngleMode>(angle);
    const auto dmode = r.u8(); if (dmode > 4) return false; s.display.mode = static_cast<DisplayMode>(dmode);
    s.display.digits = r.u8(); if (s.display.digits > 10) return false;
    const auto cm = r.u8(); if (cm > 2) return false; s.complex = static_cast<ComplexMode>(cm);
    s.fractionResults = r.u8() != 0; s.lcdBacklight = r.u8(); s.kbdBacklight = r.u8();
    s.wifiSsid = r.str(); s.wifiPassword = r.str(); s.relayHost = r.str(); s.relayPort = r.u16(); s.relayPath = r.str(); s.relayToken = r.str();
    s.aiProvider = r.u8(); s.aiModel = r.str(); s.aiMaxChars = r.u16();
    if (v2) { const auto mixed = r.u8(); if (mixed > 1) return false; s.mixedFractions = mixed != 0; }
    for (char v = 'A'; v <= 'Z'; ++v) {
        const double d = r.f64();
        const ExactSlot e = v2 ? r.slot() : ExactSlot{};
        if (e.valid && !e.value.isZero()) ws.memory.storeExact(v, d, e.value, e.decimal);
        else if (d != 0) ws.memory.store(v, d);
    }
    if (v2) {
        const double ans = r.f64(), ansIm = r.f64(); const ExactSlot ansE = r.slot();
        const double pre = r.f64(), preIm = r.f64(); const ExactSlot preE = r.slot();
        ws.memory.restoreAnswers(ans, ansIm, ansE, pre, preIm, preE);
    } else {
        const double ans = r.f64(), pre = r.f64();
        ws.memory.setAnswer(pre); ws.memory.setAnswer(ans);
    }
    const auto hn = r.u16(); if (hn > Workspace::MaxHistory) return false;
    for (std::uint16_t i = 0; i < hn && r.ok; ++i) {
        HistoryEntry h; h.expression = r.str(); const double re = r.f64(), im = r.f64(); h.value = {re, im}; h.error = r.str(); h.view = r.u8();
        if (h.view > (version >= 9 ? 10 : 7)) return false;          // v9: ENG, ►r∠θ, ►a+bi
        if (v2) {
            h.exact = r.slot();
            const auto flags = r.u8(); if (flags > 3) return false;
            h.numerical = (flags & 1) != 0; h.flipMixed = (flags & 2) != 0;
        }
        ws.history.push_back(std::move(h));
    }
    auto readView = [&](ViewWindow& v) { for (double* d : {&v.xmin, &v.xmax, &v.xscl, &v.ymin, &v.ymax, &v.yscl, &v.tmin, &v.tmax, &v.tstep}) *d = r.f64(); };
    ViewWindow& v = ws.view;
    if (version >= 3) {
        const auto count = r.u8(); if (count != ws.functions.size()) return false;
        for (auto& f : ws.functions) {
            f.expr = r.str(); const auto t = r.u8(); if (t >= GraphTypeCount) return false; f.type = static_cast<GraphType>(t);
            f.selected = r.u8() != 0; f.color = r.u8(); if (f.color >= GraphColorCount) return false;
            const auto st = r.u8(); if (st >= LineStyleCount) return false; f.style = static_cast<LineStyle>(st);
            f.expr2 = r.str();
            if (f.expr.size() > MaxGraphExpression || f.expr2.size() > MaxGraphExpression) return false;
        }
        readView(v);
        GraphState& g = ws.graph;
        GraphSettings& gs = g.settings;
        const auto ft = r.u8(); if (ft >= GraphTypeCount) return false; gs.funcType = static_cast<GraphType>(ft);
        const auto flags = r.u8(); if (flags > 127) return false;
        gs.plotDraw = flags & 1; gs.derivative = flags & 2; gs.coord = flags & 4; gs.label = flags & 8;
        gs.graphFunc = flags & 16; gs.simulGraph = flags & 32; gs.ineqUnion = flags & 64;
        const auto grid = r.u8(), axes = r.u8(), sk = r.u8(); if (grid > 2 || axes > 2 || sk >= LineStyleCount) return false;
        gs.grid = static_cast<GridMode>(grid); gs.axes = static_cast<AxesMode>(axes); gs.sketchLine = static_cast<LineStyle>(sk);
        gs.plotColor = r.u8(); if (gs.plotColor >= GraphColorCount) return false;
        gs.xFactor = r.f64(); gs.yFactor = r.f64();
        if (!(gs.xFactor > 0) || !(gs.yFactor > 0) || !std::isfinite(gs.xFactor) || !std::isfinite(gs.yFactor)) return false;
        gs.background = r.u8(); gs.backgroundFile = r.str(); gs.fade = r.u8();
        if (gs.background > BackgroundFile || gs.fade > 100) return false;
        g.vmemUsed = r.u8(); if (g.vmemUsed >> VWindowMemories) return false;
        for (auto& m : g.vmem) readView(m);
        std::size_t gbytes = 0;
        for (auto& m : g.gmem) { m = r.blob(MaxGraphMemoryBytes); gbytes += m.size(); }
        if (gbytes > MaxGraphMemoryBytes) return false;
        const auto sn = r.u16(); if (sn > MaxSketchItems) return false;
        for (std::uint16_t i = 0; i < sn && r.ok; ++i) {
            SketchItem s;
            const auto kind = r.u8(); s.kind = static_cast<SketchItem::Kind>(kind);
            s.x0 = r.f64(); s.y0 = r.f64(); s.x1 = r.f64(); s.y1 = r.f64();
            s.color = r.u8(); const auto style = r.u8(); if (style >= LineStyleCount) return false; s.style = static_cast<LineStyle>(style);
            s.text = r.str();
            const auto pn = r.u16(); if (pn > 2 * MaxPenPoints) return false;
            s.path.resize(pn); for (float& f : s.path) f = r.f32();
            if (r.ok && !validateSketch(s).empty()) return false;
            g.sketch.push_back(std::move(s));
        }
        g.overlay = r.str(); g.project = r.str(); g.projectModified = r.u8() != 0;
    } else {
        for (std::size_t i = 0; i < LegacyFunctions; ++i) {
            GraphFunction& f = ws.functions[i];
            f.expr = r.str(); const auto t = r.u8(); if (t > 5) return false; f.type = static_cast<GraphType>(t);
            f.selected = r.u8() != 0; f.color = static_cast<std::uint8_t>(r.u8() % 6);
        }
        for (std::size_t i = LegacyFunctions; i < ws.functions.size(); ++i) ws.functions[i] = emptyGraphFunction(i);
        readView(v);
        ws.graph.settings.grid = r.u8() != 0 ? GridMode::On : GridMode::Off;   // v1/v2 kept the grid in the V-Window
    }
    ws.table.start = r.f64(); ws.table.end = r.f64(); ws.table.step = r.f64();
    if (version >= 4) {
        const std::uint8_t var = r.u8(), list = r.u8(), type = r.u8(), generated = r.u8();
        if (var > 1 || list >= ws.lists.size() || type >= GraphTypeCount) return false;
        ws.table.variable = static_cast<TableRange::Variable>(var);
        ws.table.list = list;
        ws.table.funcType = static_cast<GraphType>(type);
        if (ws.table.funcType != GraphType::Y && ws.table.funcType != GraphType::Polar && ws.table.funcType != GraphType::Param) return false;
        ws.table.generated = generated != 0;
        const auto n = r.u16();
        if (n > 999) return false;
        ws.table.rows.resize(n);
        for (double& d : ws.table.rows) { d = r.f64(); if (!std::isfinite(d)) return false; }
    }
    // v1.13.1 (E01): un record si accetta solo se il record che se ne ricava al
    // salvataggio successivo si rilegge. Le liste con un elemento non finito
    // erano accettate qui ma rifiutate nel blocco dei List File (v9) dopo un
    // cambio di List File, e il workspace veniva azzerato all'avvio successivo.
    for (std::size_t li = 0; li < LegacyLists; ++li) {
        auto& l = ws.lists[li];
        const auto n = r.u16(); if (n > Workspace::MaxListLength) return false;
        l.resize(n); for (auto& d : l) { d = r.f64(); if (!std::isfinite(d)) return false; }
    }
    EquationState& e = ws.equation;
    double legacyGuess = 0;
    if (version < 8) {
        // Record 1-7: coefficienti double, griglia SIML n x (n+1) per righe.
        e.unknowns = r.u8();
        double sim[42], poly[7], ineq[7];
        for (double& d : sim) d = r.f64();
        e.degree = r.u8(); for (double& d : poly) d = r.f64();
        e.solverExpr = r.str(); legacyGuess = r.f64();
        e.ineqDegree = r.u8(); e.ineqRelation = r.u8(); for (double& d : ineq) d = r.f64();
        if (e.unknowns < 2 || e.unknowns > 6 || e.degree < 2 || e.degree > 6 || e.ineqDegree < 1 || e.ineqDegree > 6 || e.ineqRelation > 3) return false;
        // v1.13.1 (E01): gli stessi controlli del blocco v8, che rileggera' questi
        // dati dopo il primo salvataggio (coefficienti finiti, equazione del Solver
        // entro il limite).
        for (double d : sim) if (!std::isfinite(d)) return false;
        for (double d : poly) if (!std::isfinite(d)) return false;
        for (double d : ineq) if (!std::isfinite(d)) return false;
        if (e.solverExpr.size() > limits::kEquationExpression) return false;
        // Le celle del sistema attivo tornano alla loro riga e colonna; le altre
        // (valori di sistemi di altre dimensioni) occupano, nell'ordine, le
        // posizioni libere della griglia 6 x 7: nessun valore va perso.
        const std::size_t n = e.unknowns, active = n * (n + 1);
        std::vector<bool> taken(e.simultaneous.size(), false);
        for (std::size_t k = 0; k < active; ++k) {
            const std::size_t at = (k / (n + 1)) * EquationState::SimStride + k % (n + 1);
            e.simultaneous[at] = eq::fromStoredDouble(sim[k]); taken[at] = true;
        }
        std::size_t free = 0;
        for (std::size_t k = active; k < 42; ++k) {
            while (taken[free]) ++free;
            e.simultaneous[free] = eq::fromStoredDouble(sim[k]); taken[free] = true;
        }
        for (std::size_t k = 0; k < 7; ++k) { e.polynomial[k] = eq::fromStoredDouble(poly[k]); e.inequality[k] = eq::fromStoredDouble(ineq[k]); }
    }
    const auto cn = r.u16(); if (cn > Workspace::MaxChatMessages) return false;
    for (std::uint16_t i = 0; i < cn && r.ok; ++i) { ChatMessage m; m.fromUser = r.u8() != 0; m.text = r.str(); ws.chat.push_back(std::move(m)); }
    if (version >= 5) {
        const auto store = r.u8(); if (store > 1) return false;
#if FXAI_BOARD_PICO_PLUS_2W
        // v1.23.0: il byte dell'archivio si legge e si controlla come prima, ma
        // sulla Plus i file sono sempre sulla microSD (si riscrive 0).
        (void)store;
        s.fileStore = Settings::FileStore::MicroSd;
#else
        s.fileStore = static_cast<Settings::FileStore>(store);
#endif
        if (version < 10 && !readLegacyGraph3D(r, ws.graph3d)) return false;
    }
    if (version >= 6) {
        const auto mode = r.u8(); if (mode > 1) return false;
        s.inputMode = static_cast<Settings::InputMode>(mode);
        CollectionMemory& cm = ws.matrices;
        for (CalcValue& v : cm.mat) { if (!r.value(v)) return false; if (!v.empty() && v.type != ValueType::Matrix) return false; }
        for (CalcValue& v : cm.vct) { if (!r.value(v)) return false; if (!v.empty() && (v.type != ValueType::Vector || !v.vectorShaped())) return false; }
        if (!r.value(cm.matAns) || !r.value(cm.vctAns) || !r.value(cm.listAns)) return false;
        if ((!cm.matAns.empty() && cm.matAns.type != ValueType::Matrix) || (!cm.listAns.empty() && !cm.listAns.isList()) ||
            (!cm.vctAns.empty() && (cm.vctAns.type != ValueType::Vector || !cm.vctAns.vectorShaped()))) return false;
        if (cm.elements() > limits::kMatrixStoreElements) return false;
        const auto results = r.u16(); if (results > ws.history.size()) return false;
        std::size_t next = 0;                       // indici strettamente crescenti
        for (std::uint16_t k = 0; k < results && r.ok; ++k) {
            const std::size_t index = r.u16();
            if (index < next || index >= ws.history.size()) return false;
            next = index + 1;
            auto c = std::make_shared<CollectionResult>();
            if (!r.value(c->value, true) || c->value.rows == 0) return false;
            const auto flags = r.u8(); if (flags > 3) return false;
            c->decimal = (flags & 2) != 0;
            if (flags & 1) {
                if (c->value.empty()) return false;
                c->exact.resize(c->value.size());
                for (exact::Value& e : c->exact) { const ExactSlot slot = r.slot(); if (!r.ok || !slot.valid) return false; e = slot.value; }
            }
            ws.history[index].collection = std::move(c);
        }
    }
    if (version >= 7) {
        const auto base = r.u8(), simplify = r.u8(), sep = r.u8(), dec = r.u8(), xl = r.u8(), yl = r.u8();
        if (base > 4 || simplify > 1 || xl >= Workspace::ListCount || yl >= Workspace::ListCount) return false;
        s.baseMode = static_cast<Settings::BaseMode>(base); s.simplifyManual = simplify != 0;
        s.csvSeparator = static_cast<char>(sep); s.csvDecimal = static_cast<char>(dec);
        if ((s.csvSeparator != ',' && s.csvSeparator != ';') || (s.csvDecimal != '.' && s.csvDecimal != ',') || s.csvSeparator == s.csvDecimal) return false;
        s.statXList = xl; s.statYList = yl;
        for (std::size_t li = LegacyLists; li < Workspace::ListCount && r.ok; ++li) {
            auto& l = ws.lists[li];
            const auto n = r.u16(); if (n > Workspace::MaxListLength) return false;
            l.resize(n); for (auto& d : l) { d = r.f64(); if (!std::isfinite(d)) return false; }   // E01
        }
        for (auto& n : ws.listNames) {
            n = r.str();
            if (n.size() > limits::kListNameLength) return false;
            for (char ch : n) if (static_cast<unsigned char>(ch) < 0x20 || static_cast<unsigned char>(ch) > 0x7E || ch == '"') return false;
        }
        CollectionMemory& cm = ws.matrices;
        auto exactForms = [&](CalcValue& v) {
            const auto has = r.u8();
            if (has > 1 || (has && (v.empty() || v.complex() || v.size() > CalcValue::ExactElements))) return false;
            if (!has) return true;
            v.exact.resize(v.size());
            for (exact::Value& e : v.exact) {
                const ExactSlot slot = r.slot();
                if (!r.ok || !slot.valid) return false;
                e = slot.value;
            }
            // Le forme esatte devono corrispondere ai valori memorizzati.
            for (std::size_t k = 0; k < v.size(); ++k) {
                const double d = v.exact[k].toDouble(), x = v.re[k];
                if (!(std::abs(d - x) <= 1e-12 * std::max(1.0, std::abs(x)))) return false;
            }
            return true;
        };
        for (CalcValue& v : cm.mat) if (!exactForms(v)) return false;
        for (CalcValue& v : cm.vct) if (!exactForms(v)) return false;
        if (!exactForms(cm.matAns) || !exactForms(cm.vctAns) || !exactForms(cm.listAns)) return false;
        const auto extras = r.u16(); if (extras > ws.history.size()) return false;
        std::size_t next = 0;
        for (std::uint16_t k = 0; k < extras && r.ok; ++k) {
            const std::size_t index = r.u16();
            if (index < next || index >= ws.history.size()) return false;
            next = index + 1;
            HistoryEntry& h = ws.history[index];
            h.base = r.u8(); h.fracNum = r.i64(); h.fracDen = r.i64(); h.simpFactor = r.u32();
            const auto flags = r.u8();
            if (h.base > 4 || flags > 1 || h.fracDen < 0) return false;
            h.command = (flags & 1) != 0;
        }
        const auto graphs = r.u8(); if (graphs > MaxCommandGraphs) return false;
        for (std::uint8_t k = 0; k < graphs && r.ok; ++k) {
            CommandGraph cg;
            const auto type = r.u8(); cg.expr = r.str(); cg.expr2 = r.str(); cg.color = r.u8(); const auto style = r.u8();
            if (type >= GraphTypeCount || cg.color >= GraphColorCount || style >= LineStyleCount) return false;
            cg.type = static_cast<GraphType>(type); cg.style = static_cast<LineStyle>(style);
            // v1.12.0: anche le disequazioni (Graph Y>, Graph X<= ...); ogni tipo valido si accetta.
            if (cg.expr.empty() || cg.expr.size() > MaxGraphExpression || cg.expr2.size() > MaxGraphExpression) return false;
            ws.graph.commandGraphs.push_back(std::move(cg));
        }
    }
    if (version >= 8) {
        e.unknowns = r.u8();
        for (eq::Number& n : e.simultaneous) if (!r.number(n)) return false;
        e.degree = r.u8();
        for (eq::Number& n : e.polynomial) if (!r.number(n)) return false;
        e.solverExpr = r.str(); e.solverLower = r.f64(); e.solverUpper = r.f64();
        e.solverVariable = static_cast<char>(r.u8());
        e.ineqDegree = r.u8(); e.ineqRelation = r.u8();
        for (eq::Number& n : e.inequality) if (!r.number(n)) return false;
        if (!r.ok || e.unknowns < 2 || e.unknowns > 6 || e.degree < 2 || e.degree > 6 || e.ineqDegree < 1 || e.ineqDegree > 6 || e.ineqRelation > 3) return false;
        if (e.solverExpr.size() > limits::kEquationExpression || !std::isfinite(e.solverLower) || !std::isfinite(e.solverUpper) || !(e.solverLower < e.solverUpper)) return false;
        if (e.solverVariable != 0 && (e.solverVariable < 'A' || e.solverVariable > 'Z')) return false;
        auto result = [&](CalcValue& v, std::size_t maxRows, std::size_t maxCols) {
            if (!r.value(v)) return false;
            if (!v.empty() && (v.type != ValueType::Matrix || v.rows > maxRows || v.cols > maxCols)) return false;
            const auto has = r.u8();
            if (has > 1 || (has && (v.empty() || v.complex() || v.size() > CalcValue::ExactElements))) return false;
            if (!has) return true;
            v.exact.resize(v.size());
            for (std::size_t k = 0; k < v.size(); ++k) {
                const ExactSlot slot = r.slot();
                if (!r.ok || !slot.valid) return false;
                v.exact[k] = slot.value;
                if (!(std::abs(slot.value.toDouble() - v.re[k]) <= 1e-12 * std::max(1.0, std::abs(v.re[k])))) return false;
            }
            return true;
        };
        if (!result(e.simResult, EquationState::MaxUnknowns, EquationState::MaxUnknowns + 1) ||
            !result(e.polyResult, EquationState::MaxDegree, 1)) return false;
    } else {
        // Il valore iniziale del Solver (v1-v7, sempre per X) diventa il valore di X,
        // che e' il valore iniziale della fx-CG50, se X non e' stata usata.
        if (legacyGuess != 0 && std::isfinite(legacyGuess) && !ws.memory.used('X')) ws.memory.store('X', legacyGuess);
    }
    if (version >= 9) {
        Settings& st = ws.settings;
        const auto file = r.u8(), sub = r.u8(), reg = r.u8();
        if (file >= limits::kListFiles || sub > 1 || (reg != 0xFF && reg >= static_cast<std::uint8_t>(stats::RegType::Count))) return false;
        st.listFile = file; st.subName = sub != 0; st.statRegType = reg;
        for (char slot : {CalculatorMemory::RSlot, CalculatorMemory::ThetaSlot}) {
            const double v = r.f64(); const ExactSlot e = r.slot(); const auto used = r.u8();
            if (!r.ok || used > 1 || !std::isfinite(v)) return false;
            if (used) { if (e.valid) ws.memory.storeExact(slot, v, e.value, e.decimal); else ws.memory.store(slot, v); }
        }
        for (std::size_t k = 0; k < ws.listFiles.size() && r.ok; ++k) {
            ListFileData& f = ws.listFiles[k];
            for (auto& l : f.lists) {
                const auto n = r.u16(); if (n > Workspace::MaxListLength) return false;
                l.resize(n); for (auto& d : l) { d = r.f64(); if (!std::isfinite(d)) return false; }
            }
            for (auto& n : f.names) {
                n = r.str();
                if (n.size() > limits::kListNameLength) return false;
                for (char ch : n) if (static_cast<unsigned char>(ch) < 0x20 || static_cast<unsigned char>(ch) > 0x7E || ch == '"') return false;
            }
            // Il file attivo e' in lists / listNames: il suo slot e' vuoto.
            if (k == file && (f.elements() != 0 || std::any_of(f.names.begin(), f.names.end(), [](const std::string& x) { return !x.empty(); }))) return false;
        }
        for (auto& f : ws.functionMemories) { f = r.str(); if (f.size() > limits::kFunctionMemoryLength) return false; }
        for (auto& t : ws.strings) { t = r.str(); if (t.size() > limits::kStringLength) return false; }
        ModeVariables& mv = ws.modeVars;
        for (double* d : {&mv.dynaStart, &mv.dynaEnd, &mv.dynaPitch, &mv.recStart, &mv.recEnd}) *d = r.f64();
        for (double& d : mv.recInitial) d = r.f64();
        for (double& d : mv.recNStart) d = r.f64();
        for (double* d : {&mv.tvmN, &mv.tvmI, &mv.tvmPV, &mv.tvmPMT, &mv.tvmFV, &mv.tvmPY, &mv.tvmCY}) *d = r.f64();
        mv.recFormula = r.str();
        if (mv.recFormula.size() > limits::kFunctionMemoryLength) return false;
        if (!r.ok || !std::isfinite(mv.dynaStart) || !std::isfinite(mv.tvmPY) || mv.tvmPY <= 0 || mv.tvmCY <= 0) return false;
        auto decimals = [&](CalcValue& v) {
            const auto has = r.u8();
            if (has > 1 || (has && !v.hasExact())) return false;
            if (!has) return true;
            v.decimal.assign(v.size(), false);
            for (std::size_t k = 0; k < v.size(); k += 8) {
                const std::uint8_t b = r.u8();
                for (std::size_t j = 0; j < 8 && k + j < v.size(); ++j) v.decimal[k + j] = (b >> j) & 1u;
            }
            return r.ok;
        };
        CollectionMemory& cm8 = ws.matrices;
        for (CalcValue& v : cm8.mat) if (!decimals(v)) return false;
        for (CalcValue& v : cm8.vct) if (!decimals(v)) return false;
        if (!decimals(cm8.matAns) || !decimals(cm8.vctAns) || !decimals(cm8.listAns)) return false;
        const auto extras8 = r.u16(); if (extras8 > ws.history.size()) return false;
        std::size_t next8 = 0;
        for (std::uint16_t k = 0; k < extras8 && r.ok; ++k) {
            const std::size_t index = r.u16();
            if (index < next8 || index >= ws.history.size()) return false;
            next8 = index + 1;
            HistoryEntry& h = ws.history[index];
            h.engShift = static_cast<std::int8_t>(r.u8());
            const auto shown = r.u8();
            h.displays.clear();
            for (std::uint8_t d = 0; d < shown && r.ok; ++d) h.displays.push_back(r.str());
            h.text = r.str();
            if (h.engShift < -40 || h.engShift > 40) return false;
        }
    }
    if (version >= 10) {
        Graph3DState& g3 = ws.graph3d;
        if (!g3d::decode(r.blob(MaxGraph3DSet), g3.set)) return false;
        g3.zoom = r.f32();
        g3.vmemUsed = r.u8();
        if (!r.ok || !(g3.zoom >= 0.05F && g3.zoom <= 20.0F) || g3.vmemUsed >= (1u << g3d::WindowMemories)) return false;
        for (g3d::Window& vw : g3.vmem) if (!g3d::decodeWindow(r.blob(256), vw)) return false;
        std::size_t bytes = 0;
        for (std::string& m : g3.gmem) {
            m = r.blob(MaxGraph3DSet);
            bytes += m.size();
            g3d::GraphSet probe;
            if (!m.empty() && !g3d::decode(m, probe)) return false;
        }
        if (bytes > limits::kGraph3DMemoryBytes) return false;
    }
    if (version >= 11) {
        // v1.15.0: coda TLV. Id crescenti, lunghezze dentro il record; le
        // sezioni conosciute si decodificano, le altre si conservano.
        const std::uint16_t n = r.u16();
        if (!r.ok || n > section::MaxSections) return false;
        int previous = -1;
        for (std::uint16_t k = 0; k < n; ++k) {
            const std::uint16_t id = r.u16(), sv = r.u16();
            const std::uint32_t len = r.u32();
#if FXAI_BOARD_PICO_PLUS_2W
            const std::uint32_t crc = version >= 12 ? r.u32() : 0;
#endif
            if (!r.ok || static_cast<int>(id) <= previous || len > section::MaxSectionBytes || !r.need(len)) return false;
            previous = id;
            const std::uint8_t* bytes = r.p + r.i;
            r.i += len;
            const SectionCodec* codec = nullptr;
            for (std::size_t c = 0; c < count; ++c) if (codecs[c].id == id) codec = &codecs[c];
#if FXAI_BOARD_PICO_PLUS_2W
            if (version >= 12) {
                // v12: una sezione danneggiata (CRC) o non decodificabile resta fuori
                // da sola; il resto del record si legge.
                if (storage::crc32(bytes, len) != crc) { ws.damagedSections.push_back(id); continue; }
                if (codec && sv <= codec->version) {
                    if (!codec->decode(ws, sv, bytes, len)) ws.damagedSections.push_back(id);
                    continue;
                }
            }
#endif
            if (codec && sv <= codec->version) {
                if (!codec->decode(ws, sv, bytes, len)) return false;
            } else {
                RecordSection sec;
                sec.id = id; sec.version = sv;
                sec.data.assign(bytes, bytes + len);
                ws.preservedSections.push_back(std::move(sec));
            }
        }
    }
    if (ws.listElements() > Workspace::MaxListElements) return false;
    if (!r.ok || r.i != r.n) return false;
    if (version < 3) {
        // Older forms accepted values the v1.8.0 checks reject: keep the record
        // (the user's data) and repair only the window parameters.
        if (v.xmin < v.xmax && v.ymin < v.ymax) {
            v.xscl = std::abs(v.xscl); v.yscl = std::abs(v.yscl);
            if (!std::isfinite(v.tstep) || v.tstep == 0 || v.tmin == v.tmax || (v.tmax - v.tmin) / v.tstep < 0) {
                const ViewWindow d; v.tmin = d.tmin; v.tmax = d.tmax; v.tstep = d.tstep;
            }
        }
        if (!validateView(v).empty()) v = ViewWindow{};
    }
    if (!validateView(v).empty()) return false;
#if FXAI_BOARD_PICO_PLUS_2W
    ws.recordOrigin = std::move(origin);
    // v1.31.0 (E0-3): il servizio di PxlTest( e' di chi usa il workspace, non del record; prima
    // la lettura lo cancellava e dopo ogni avvio con un record PxlTest( dava sempre 0.
    ws.pixelProbe = std::move(out.pixelProbe);
#endif
    out = std::move(ws);
    return true;
}

// ---------------------------------------------------------------- v1.16.0: parti del workspace (F2.5)
namespace {
void writeView(Writer& w, const ViewWindow& v) { for (double d : {v.xmin, v.xmax, v.xscl, v.ymin, v.ymax, v.yscl, v.tmin, v.tmax, v.tstep}) w.f64(d); }
void readView(Reader& r, ViewWindow& v) { for (double* d : {&v.xmin, &v.xmax, &v.xscl, &v.ymin, &v.ymax, &v.yscl, &v.tmin, &v.tmax, &v.tstep}) *d = r.f64(); }
void writeExactForms(Writer& w, const CalcValue& v) {
    const bool has = v.hasExact();
    w.u8(has ? 1 : 0);
    if (has) for (const exact::Value& e : v.exact) w.slot(ExactSlot{e, true, false});
    const bool dec = has && v.anyDecimal();
    w.u8(dec ? 1 : 0);
    if (!dec) return;
    for (std::size_t k = 0; k < v.size(); k += 8) {
        std::uint8_t b = 0;
        for (std::size_t j = 0; j < 8 && k + j < v.size(); ++j) if (v.decimalAt(k + j)) b = static_cast<std::uint8_t>(b | (1u << j));
        w.u8(b);
    }
}
bool readExactForms(Reader& r, CalcValue& v) {
    const auto has = r.u8();
    if (has > 1 || (has && (v.empty() || v.complex() || v.size() > CalcValue::ExactElements))) return false;
    if (has) {
        v.exact.resize(v.size());
        for (std::size_t k = 0; k < v.size(); ++k) {
            const ExactSlot slot = r.slot();
            if (!r.ok || !slot.valid) return false;
            v.exact[k] = slot.value;
            if (!(std::abs(slot.value.toDouble() - v.re[k]) <= 1e-12 * std::max(1.0, std::abs(v.re[k])))) return false;
        }
    }
    const auto dec = r.u8();
    if (dec > 1 || (dec && !has)) return false;
    if (dec) {
        v.decimal.assign(v.size(), false);
        for (std::size_t k = 0; k < v.size(); k += 8) {
            const std::uint8_t b = r.u8();
            for (std::size_t j = 0; j < 8 && k + j < v.size(); ++j) v.decimal[k + j] = (b >> j) & 1u;
        }
    }
    return r.ok;
}
void writeHistoryPart(Writer& w, const std::vector<HistoryEntry>& history) {
    w.u16(static_cast<std::uint16_t>(history.size()));
    for (const HistoryEntry& h : history) {
        w.str(h.expression); w.f64(h.value.real()); w.f64(h.value.imag()); w.str(h.error); w.u8(h.view);
        w.slot(h.exact);
        w.u8(static_cast<std::uint8_t>((h.numerical ? 1 : 0) | (h.flipMixed ? 2 : 0) | (h.command ? 4 : 0)));
        w.u8(h.base); w.i64(h.fracNum); w.i64(h.fracDen); w.u32(h.simpFactor);
        w.u8(static_cast<std::uint8_t>(h.engShift));
        w.u8(static_cast<std::uint8_t>(std::min<std::size_t>(h.displays.size(), 255)));
        for (std::size_t k = 0; k < h.displays.size() && k < 255; ++k) w.str(h.displays[k]);
        w.str(h.text);
        const auto& c = h.collection;
        w.u8(c ? 1 : 0);
        if (!c) continue;
        w.value(c->value, !c->value.empty());
        const bool exact = !c->value.empty() && c->exact.size() == c->value.size();
        w.u8(static_cast<std::uint8_t>((exact ? 1 : 0) | (c->decimal ? 2 : 0)));
        if (exact) for (const exact::Value& e : c->exact) w.slot(ExactSlot{e, true, false});
    }
}
bool readHistoryPart(Reader& r, std::vector<HistoryEntry>& out) {
    const auto n = r.u16();
    if (!r.ok || n > Workspace::MaxHistory) return false;
    out.clear();
    for (std::uint16_t i = 0; i < n && r.ok; ++i) {
        HistoryEntry h;
        h.expression = r.str(); const double re = r.f64(), im = r.f64(); h.value = {re, im}; h.error = r.str(); h.view = r.u8();
        h.exact = r.slot();
        const auto flags = r.u8();
        h.base = r.u8(); h.fracNum = r.i64(); h.fracDen = r.i64(); h.simpFactor = r.u32();
        h.engShift = static_cast<std::int8_t>(r.u8());
        const auto shown = r.u8();
        for (std::uint8_t k = 0; k < shown && r.ok; ++k) h.displays.push_back(r.str());
        h.text = r.str();
        if (!r.ok || h.view > 10 || flags > 7 || h.base > 4 || h.fracDen < 0 || h.engShift < -40 || h.engShift > 40) return false;
        h.numerical = (flags & 1) != 0; h.flipMixed = (flags & 2) != 0; h.command = (flags & 4) != 0;
        const auto hasCollection = r.u8();
        if (hasCollection > 1) return false;
        if (hasCollection) {
            auto c = std::make_shared<CollectionResult>();
            if (!r.value(c->value, true) || c->value.rows == 0) return false;
            const auto cf = r.u8(); if (cf > 3) return false;
            c->decimal = (cf & 2) != 0;
            if (cf & 1) {
                if (c->value.empty()) return false;
                c->exact.resize(c->value.size());
                for (exact::Value& e : c->exact) { const ExactSlot slot = r.slot(); if (!r.ok || !slot.valid) return false; e = slot.value; }
            }
            h.collection = std::move(c);
        }
        out.push_back(std::move(h));
    }
    return r.ok;
}
struct GraphPart {
    std::array<GraphFunction, MaxGraphFunctions> functions{};
    ViewWindow view;
    GraphSettings settings;
    std::vector<SketchItem> sketch;
    std::vector<CommandGraph> commandGraphs;
};
void writeGraphPart(Writer& w, const Workspace& ws) {
    w.u8(static_cast<std::uint8_t>(ws.functions.size()));
    for (const auto& f : ws.functions) {
        w.str(f.expr); w.u8(static_cast<std::uint8_t>(f.type)); w.u8(f.selected ? 1 : 0); w.u8(f.color);
        w.u8(static_cast<std::uint8_t>(f.style)); w.str(f.expr2);
    }
    writeView(w, ws.view);
    const GraphSettings& gs = ws.graph.settings;
    w.u8(static_cast<std::uint8_t>(gs.funcType));
    w.u8(static_cast<std::uint8_t>((gs.plotDraw ? 1 : 0) | (gs.derivative ? 2 : 0) | (gs.coord ? 4 : 0) | (gs.label ? 8 : 0) |
                                   (gs.graphFunc ? 16 : 0) | (gs.simulGraph ? 32 : 0) | (gs.ineqUnion ? 64 : 0)));
    w.u8(static_cast<std::uint8_t>(gs.grid)); w.u8(static_cast<std::uint8_t>(gs.axes));
    w.u8(static_cast<std::uint8_t>(gs.sketchLine)); w.u8(gs.plotColor);
    w.f64(gs.xFactor); w.f64(gs.yFactor);
    w.u8(gs.background); w.str(gs.backgroundFile); w.u8(gs.fade);
    w.u16(static_cast<std::uint16_t>(ws.graph.sketch.size()));
    for (const auto& sk : ws.graph.sketch) {
        w.u8(static_cast<std::uint8_t>(sk.kind)); w.f64(sk.x0); w.f64(sk.y0); w.f64(sk.x1); w.f64(sk.y1);
        w.u8(sk.color); w.u8(static_cast<std::uint8_t>(sk.style)); w.str(sk.text);
        w.u16(static_cast<std::uint16_t>(sk.path.size())); for (float f : sk.path) w.f32(f);
    }
    w.u8(static_cast<std::uint8_t>(ws.graph.commandGraphs.size()));
    for (const CommandGraph& cg : ws.graph.commandGraphs) {
        w.u8(static_cast<std::uint8_t>(cg.type)); w.str(cg.expr); w.str(cg.expr2); w.u8(cg.color); w.u8(static_cast<std::uint8_t>(cg.style));
    }
}
bool readGraphPart(Reader& r, GraphPart& g) {
    if (r.u8() != g.functions.size()) return false;
    for (auto& f : g.functions) {
        f.expr = r.str(); const auto t = r.u8(); if (t >= GraphTypeCount) return false; f.type = static_cast<GraphType>(t);
        f.selected = r.u8() != 0; f.color = r.u8(); if (f.color >= GraphColorCount) return false;
        const auto st = r.u8(); if (st >= LineStyleCount) return false; f.style = static_cast<LineStyle>(st);
        f.expr2 = r.str();
        if (f.expr.size() > MaxGraphExpression || f.expr2.size() > MaxGraphExpression) return false;
    }
    readView(r, g.view);
    if (!r.ok || !validateView(g.view).empty()) return false;
    GraphSettings& gs = g.settings;
    const auto ft = r.u8(); if (ft >= GraphTypeCount) return false; gs.funcType = static_cast<GraphType>(ft);
    const auto flags = r.u8(); if (flags > 127) return false;
    gs.plotDraw = flags & 1; gs.derivative = flags & 2; gs.coord = flags & 4; gs.label = flags & 8;
    gs.graphFunc = flags & 16; gs.simulGraph = flags & 32; gs.ineqUnion = flags & 64;
    const auto grid = r.u8(), axes = r.u8(), sk = r.u8(); if (grid > 2 || axes > 2 || sk >= LineStyleCount) return false;
    gs.grid = static_cast<GridMode>(grid); gs.axes = static_cast<AxesMode>(axes); gs.sketchLine = static_cast<LineStyle>(sk);
    gs.plotColor = r.u8(); if (gs.plotColor >= GraphColorCount) return false;
    gs.xFactor = r.f64(); gs.yFactor = r.f64();
    if (!(gs.xFactor > 0) || !(gs.yFactor > 0) || !std::isfinite(gs.xFactor) || !std::isfinite(gs.yFactor)) return false;
    gs.background = r.u8(); gs.backgroundFile = r.str(); gs.fade = r.u8();
    if (gs.background > BackgroundFile || gs.fade > 100) return false;
    const auto sn = r.u16(); if (sn > MaxSketchItems) return false;
    for (std::uint16_t i = 0; i < sn && r.ok; ++i) {
        SketchItem s;
        s.kind = static_cast<SketchItem::Kind>(r.u8());
        s.x0 = r.f64(); s.y0 = r.f64(); s.x1 = r.f64(); s.y1 = r.f64();
        s.color = r.u8(); const auto style = r.u8(); if (style >= LineStyleCount) return false; s.style = static_cast<LineStyle>(style);
        s.text = r.str();
        const auto pn = r.u16(); if (pn > 2 * MaxPenPoints) return false;
        s.path.resize(pn); for (float& f : s.path) f = r.f32();
        if (!r.ok || !validateSketch(s).empty()) return false;
        g.sketch.push_back(std::move(s));
    }
    const auto graphs = r.u8(); if (graphs > MaxCommandGraphs) return false;
    for (std::uint8_t k = 0; k < graphs && r.ok; ++k) {
        CommandGraph cg;
        const auto type = r.u8(); cg.expr = r.str(); cg.expr2 = r.str(); cg.color = r.u8(); const auto style = r.u8();
        if (type >= GraphTypeCount || cg.color >= GraphColorCount || style >= LineStyleCount) return false;
        cg.type = static_cast<GraphType>(type); cg.style = static_cast<LineStyle>(style);
        if (cg.expr.empty() || cg.expr.size() > MaxGraphExpression || cg.expr2.size() > MaxGraphExpression) return false;
        g.commandGraphs.push_back(std::move(cg));
    }
    return r.ok;
}
void writeEquationPart(Writer& w, const EquationState& e) {
    w.u8(e.unknowns); for (const eq::Number& n : e.simultaneous) writeNumber(w, n);
    w.u8(e.degree); for (const eq::Number& n : e.polynomial) writeNumber(w, n);
    w.str(e.solverExpr); w.f64(e.solverLower); w.f64(e.solverUpper); w.u8(static_cast<std::uint8_t>(e.solverVariable));
    w.u8(e.ineqDegree); w.u8(e.ineqRelation); for (const eq::Number& n : e.inequality) writeNumber(w, n);
    w.value(e.simResult); writeExactForms(w, e.simResult);
    w.value(e.polyResult); writeExactForms(w, e.polyResult);
}
bool readEquationPart(Reader& r, EquationState& e) {
    e.unknowns = r.u8();
    for (eq::Number& n : e.simultaneous) if (!r.number(n)) return false;
    e.degree = r.u8();
    for (eq::Number& n : e.polynomial) if (!r.number(n)) return false;
    e.solverExpr = r.str(); e.solverLower = r.f64(); e.solverUpper = r.f64();
    e.solverVariable = static_cast<char>(r.u8());
    e.ineqDegree = r.u8(); e.ineqRelation = r.u8();
    for (eq::Number& n : e.inequality) if (!r.number(n)) return false;
    if (!r.ok || e.unknowns < 2 || e.unknowns > 6 || e.degree < 2 || e.degree > 6 || e.ineqDegree < 1 || e.ineqDegree > 6 || e.ineqRelation > 3) return false;
    if (e.solverExpr.size() > limits::kEquationExpression || !std::isfinite(e.solverLower) || !std::isfinite(e.solverUpper) || !(e.solverLower < e.solverUpper)) return false;
    if (e.solverVariable != 0 && (e.solverVariable < 'A' || e.solverVariable > 'Z')) return false;
    auto result = [&](CalcValue& v, std::size_t maxRows, std::size_t maxCols) {
        if (!r.value(v)) return false;
        if (!v.empty() && (v.type != ValueType::Matrix || v.rows > maxRows || v.cols > maxCols)) return false;
        return readExactForms(r, v);
    };
    return result(e.simResult, EquationState::MaxUnknowns, EquationState::MaxUnknowns + 1) && result(e.polyResult, EquationState::MaxDegree, 1);
}
void writeMatricesPart(Writer& w, const CollectionMemory& cm) {
    for (const CalcValue& v : cm.mat) { w.value(v); writeExactForms(w, v); }
    for (const CalcValue& v : cm.vct) { w.value(v); writeExactForms(w, v); }
    for (const CalcValue* v : {&cm.matAns, &cm.vctAns, &cm.listAns}) { w.value(*v); writeExactForms(w, *v); }
}
bool readMatricesPart(Reader& r, CollectionMemory& cm) {
    std::size_t exactCount = 0;
    auto one = [&](CalcValue& v, ValueType expected) {
        if (!r.value(v) || !readExactForms(r, v)) return false;
        if (!v.empty() && v.type != expected && !(expected == ValueType::Vector && v.type == ValueType::Vector)) return false;
        exactCount += v.exact.size();
        return true;
    };
    for (CalcValue& v : cm.mat) if (!one(v, ValueType::Matrix)) return false;
    for (CalcValue& v : cm.vct) if (!one(v, ValueType::Vector)) return false;
    if (!one(cm.matAns, ValueType::Matrix) || !one(cm.vctAns, ValueType::Vector) || !one(cm.listAns, ValueType::List)) return false;
    if (!cm.vctAns.empty() && !cm.vctAns.vectorShaped()) return false;
    return cm.elements() <= limits::kMatrixStoreElements && exactCount <= limits::kExactStoreElements;
}
} // namespace

#if FXAI_BOARD_PICO_PLUS_2W
namespace {
// v1.17.0: parte di una modalita' Base = la sua sezione del record.
const SectionCodec* modePartCodec(std::uint8_t which) noexcept {
    if (which < part::ModeBase) return nullptr;
#if FXAI_SERVICE_GRAPHPARITY
    // v1.22.1: Graph and Table have a section (Dual Screen) but travel as part::Graph, Table and Dual.
    if (which == part::ModeBase + 4 || which == part::ModeBase + 6) return nullptr;
#endif
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    const auto id = static_cast<std::uint16_t>(section::ModeBase + (which - part::ModeBase));
    for (std::size_t i = 0; i < count; ++i) if (codecs[i].id == id && codecs[i].reset) return &codecs[i];
    return nullptr;
}
} // namespace
#endif
#if FXAI_SERVICE_GRAPHPARITY
// v1.22.1 (solo Plus): codifica del Dual Screen di Graph (sezione 0x0104 e parte Dual).
void encodeGraphDual(const GraphDual& d, std::vector<std::uint8_t>& out) {
    Writer w;
    w.u8(static_cast<std::uint8_t>(d.mode));
    for (double v : {d.sub.xmin, d.sub.xmax, d.sub.xscl, d.sub.ymin, d.sub.ymax, d.sub.yscl, d.sub.tmin, d.sub.tmax, d.sub.tstep}) w.f64(v);
    for (DualSide side : d.side) w.u8(static_cast<std::uint8_t>(side));
    w.u8(static_cast<std::uint8_t>(d.gtotType));
    w.u16(static_cast<std::uint16_t>(std::min(d.gtot.size(), MaxGtoTRows)));
    for (std::size_t i = 0; i < d.gtot.size() && i < MaxGtoTRows; ++i) w.f64(d.gtot[i]);
    out.insert(out.end(), w.out.begin(), w.out.end());
}
bool decodeGraphDual(const std::uint8_t* data, std::size_t size, GraphDual& out) {
    Reader r{data, size};
    GraphDual d;
    const std::uint8_t mode = r.u8();
    if (!r.ok || mode > 2) return false;
    d.mode = static_cast<DualScreen>(mode);
    double v[9];
    for (double& x : v) x = r.f64();
    d.sub = {v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]};
    if (!r.ok || !validateView(d.sub).empty()) return false;
    for (DualSide& side : d.side) { const std::uint8_t b = r.u8(); if (b > 2) return false; side = static_cast<DualSide>(b); }
    const std::uint8_t type = r.u8();
    if (!r.ok || type >= GraphTypeCount || !(type == static_cast<std::uint8_t>(GraphType::Y) || type == static_cast<std::uint8_t>(GraphType::Polar) || type == static_cast<std::uint8_t>(GraphType::Param))) return false;
    d.gtotType = static_cast<GraphType>(type);
    const std::uint16_t n = r.u16();
    if (!r.ok || n > MaxGtoTRows || !r.need(static_cast<std::size_t>(n) * 8)) return false;
    d.gtot.resize(n);
    for (double& x : d.gtot) { x = r.f64(); if (!std::isfinite(x)) return false; }
    if (!r.ok || r.i != r.n) return false;
    out = std::move(d);
    return true;
}
#endif

std::vector<std::uint8_t> encodePart(const Workspace& ws, std::uint8_t which) {
    Writer w;
    w.u8(which);
    switch (which) {
#if FXAI_SERVICE_GRAPHPARITY
    case part::Dual: {
        w.u8(ws.table.dual ? 1 : 0);
        encodeGraphDual(ws.graph.dual, w.out);
        break;
    }
#endif
    case part::History: writeHistoryPart(w, ws.history); break;
    case part::Graph: writeGraphPart(w, ws); break;
    case part::Table: {
        const TableRange& t = ws.table;
        w.f64(t.start); w.f64(t.end); w.f64(t.step);
        w.u8(static_cast<std::uint8_t>(t.variable)); w.u8(t.list); w.u8(static_cast<std::uint8_t>(t.funcType)); w.u8(t.generated ? 1 : 0);
        w.u16(static_cast<std::uint16_t>(t.rows.size())); for (double d : t.rows) w.f64(d);
        break;
    }
    case part::Lists:
        for (const auto& l : ws.lists) { w.u16(static_cast<std::uint16_t>(l.size())); for (double d : l) w.f64(d); }
        for (const auto& n : ws.listNames) w.str(n);
        break;
    case part::Equation: writeEquationPart(w, ws.equation); break;
    case part::Matrices: writeMatricesPart(w, ws.matrices); break;
    case part::Graph3D: w.blob(g3d::encode(ws.graph3d.set)); w.f32(ws.graph3d.zoom); break;
    default:
#if FXAI_BOARD_PICO_PLUS_2W
        if (const SectionCodec* c = modePartCodec(which)) { c->encode(ws, w.out); break; }
#endif
        throw std::invalid_argument("parte del workspace sconosciuta");
    }
    return std::move(w.out);
}

bool decodePart(Workspace& ws, std::uint8_t which, const std::uint8_t* data, std::size_t size) {
    if (!data && size) return false;
    Reader r{data, size};
    if (r.u8() != which || !r.ok) return false;
    switch (which) {
    case part::History: {
        std::vector<HistoryEntry> h;
        if (!readHistoryPart(r, h) || r.i != r.n) return false;
        ws.history.swap(h);
        return true;
    }
#if FXAI_SERVICE_GRAPHPARITY
    case part::Dual: {
        const std::uint8_t tableDual = r.u8();
        if (!r.ok || tableDual > 1) return false;
        GraphDual d;
        if (!decodeGraphDual(r.p + r.i, r.n - r.i, d)) return false;
        ws.table.dual = tableDual != 0;
        ws.graph.dual = std::move(d);
        return true;
    }
#endif
    case part::Graph: {
        auto g = std::make_unique<GraphPart>();
        if (!readGraphPart(r, *g) || r.i != r.n) return false;
        ws.functions = std::move(g->functions);
        ws.view = g->view;
        ws.graph.settings = std::move(g->settings);
        ws.graph.sketch.swap(g->sketch);
        ws.graph.commandGraphs.swap(g->commandGraphs);
        return true;
    }
    case part::Table: {
        TableRange t;
        t.start = r.f64(); t.end = r.f64(); t.step = r.f64();
        const std::uint8_t var = r.u8(), list = r.u8(), type = r.u8(), generated = r.u8();
        if (!r.ok || var > 1 || list >= Workspace::ListCount || type >= GraphTypeCount) return false;
        t.variable = static_cast<TableRange::Variable>(var); t.list = list; t.funcType = static_cast<GraphType>(type); t.generated = generated != 0;
        if (t.funcType != GraphType::Y && t.funcType != GraphType::Polar && t.funcType != GraphType::Param) return false;
        if (!std::isfinite(t.start) || !std::isfinite(t.end) || !std::isfinite(t.step)) return false;
        const auto n = r.u16(); if (n > 999) return false;
        t.rows.resize(n);
        for (double& d : t.rows) { d = r.f64(); if (!std::isfinite(d)) return false; }
        if (!r.ok || r.i != r.n) return false;
        ws.table = std::move(t);
        return true;
    }
    case part::Lists: {
        std::array<std::vector<double>, Workspace::ListCount> lists{};
        std::array<std::string, Workspace::ListCount> names{};
        std::size_t total = 0;
        for (auto& l : lists) {
            const auto n = r.u16(); if (n > Workspace::MaxListLength) return false;
            if (!r.need(static_cast<std::size_t>(n) * 8)) return false;
            l.resize(n); for (double& d : l) { d = r.f64(); if (!std::isfinite(d)) return false; }
            total += n;
        }
        for (auto& n : names) {
            n = r.str();
            if (n.size() > limits::kListNameLength) return false;
            for (char ch : n) if (static_cast<unsigned char>(ch) < 0x20 || static_cast<unsigned char>(ch) > 0x7E || ch == '"') return false;
        }
        if (!r.ok || r.i != r.n) return false;
        // budget comune di tutti i List File
        std::size_t others = 0;
        for (std::size_t f = 0; f < ws.listFiles.size(); ++f) if (f != ws.settings.listFile) others += ws.listFiles[f].elements();
        if (total + others > Workspace::MaxListElements) return false;
        ws.lists.swap(lists);
        ws.listNames.swap(names);
        return true;
    }
    case part::Equation: {
        auto e = std::make_unique<EquationState>();
        if (!readEquationPart(r, *e) || r.i != r.n) return false;
        ws.equation = std::move(*e);
        return true;
    }
    case part::Matrices: {
        auto cm = std::make_unique<CollectionMemory>();
        if (!readMatricesPart(r, *cm) || r.i != r.n) return false;
        ws.matrices = std::move(*cm);
        return true;
    }
    case part::Graph3D: {
        auto set = std::make_unique<g3d::GraphSet>();
        if (!g3d::decode(r.blob(MaxGraph3DSet), *set)) return false;
        const float zoom = r.f32();
        if (!r.ok || r.i != r.n || !(zoom >= 0.05F && zoom <= 20.0F)) return false;
        ws.graph3d.set = *set;
        ws.graph3d.zoom = zoom;
        return true;
    }
    default:
#if FXAI_BOARD_PICO_PLUS_2W
        if (const SectionCodec* c = modePartCodec(which)) {
            // v1.36.0 (R-17): la parte non porta la versione della sezione, ma i dati cominciano con la
            // propria: una striscia scritta da un firmware vecchio si legge con quella.
            const std::uint16_t written = size > 1 && data[1] >= 1 && data[1] < c->version ? data[1] : c->version;
            return c->decode(ws, written, data + 1, size - 1) || (written != c->version && c->decode(ws, c->version, data + 1, size - 1));
        }
#endif
        return false;
    }
}

void resetPart(Workspace& ws, std::uint8_t which) {
    switch (which) {
    case part::History: ws.history.clear(); break;
    case part::Graph:
        for (std::size_t i = 0; i < ws.functions.size(); ++i) ws.functions[i] = emptyGraphFunction(i);
        ws.view = ViewWindow{};
        ws.graph.settings = GraphSettings{};
        ws.graph.sketch.clear();
        ws.graph.commandGraphs.clear();
#if FXAI_SERVICE_GRAPHPARITY
        ws.graph.dual = GraphDual{};                 // v1.22.1
#endif
        break;
    case part::Table: ws.table = TableRange{}; break;
#if FXAI_SERVICE_GRAPHPARITY
    case part::Dual: ws.graph.dual = GraphDual{}; ws.table.dual = false; break;
#endif
    case part::Lists: for (auto& l : ws.lists) l.clear(); for (auto& n : ws.listNames) n.clear(); break;
    case part::Equation: ws.equation = EquationState{}; break;
    case part::Matrices: ws.matrices.clear(); break;
    case part::Graph3D:
        for (std::size_t i = 0; i < g3d::Functions; ++i) ws.graph3d.set.fns[i] = g3d::emptyFunction(i);
        ws.graph3d.set.window = g3d::Window{};
        ws.graph3d.set.setup = g3d::Setup{};
        ws.graph3d.zoom = 1.0F;
        break;
    default:
#if FXAI_BOARD_PICO_PLUS_2W
        if (const SectionCodec* c = modePartCodec(which)) c->reset(ws);
#endif
        break;
    }
}

#if FXAI_SERVICE_GRAPHPARITY
std::vector<std::uint8_t> encodeParts(const Workspace& ws, const std::vector<std::uint8_t>& requested) {
    // v1.22.1 (Plus): the Dual Screen goes with Graph and Table, only when it is not the initial state.
    std::vector<std::uint8_t> parts = requested;
    const bool graphOrTable = std::find(parts.begin(), parts.end(), part::Graph) != parts.end() || std::find(parts.begin(), parts.end(), part::Table) != parts.end();
    if (graphOrTable && std::find(parts.begin(), parts.end(), part::Dual) == parts.end() && (!ws.graph.dual.initial() || ws.table.dual)) parts.push_back(part::Dual);
#else
std::vector<std::uint8_t> encodeParts(const Workspace& ws, const std::vector<std::uint8_t>& parts) {
#endif
    Writer w;
    w.u8(static_cast<std::uint8_t>(parts.size()));
    for (std::uint8_t p : parts) {
        const auto bytes = encodePart(ws, p);
        w.u8(p); w.u32(static_cast<std::uint32_t>(bytes.size()));
        w.out.insert(w.out.end(), bytes.begin(), bytes.end());
    }
    return std::move(w.out);
}

std::vector<std::uint8_t> encodeHistoryEntries(const std::vector<HistoryEntry>& entries) {
    Writer w;
    writeHistoryPart(w, entries);
    return std::move(w.out);
}
bool decodeHistoryEntries(const std::uint8_t* data, std::size_t size, std::vector<HistoryEntry>& out) {
    Reader r{data, size};
    std::vector<HistoryEntry> h;
    if (!readHistoryPart(r, h) || r.i != r.n) return false;
    out.swap(h);
    return true;
}

bool decodeParts(Workspace& ws, const std::uint8_t* data, std::size_t size) {
    Reader r{data, size};
    const auto n = r.u8();
#if FXAI_BOARD_PICO_PLUS_2W
    if (!r.ok || n > 32) return false;
#else
    if (!r.ok || n > part::Count) return false;
#endif
    struct Item { std::uint8_t id; const std::uint8_t* p; std::size_t len; };
#if FXAI_SERVICE_GRAPHPARITY
    bool seenDual = false;
#endif
    std::vector<Item> items;
#if FXAI_BOARD_PICO_PLUS_2W
    std::uint64_t seen = 0;                              // v1.34.0: 64 bit, le modalita' sono piu' di 24 (CAS, id 24)
#else
    std::uint8_t seen = 0;
#endif
    for (std::uint8_t k = 0; k < n; ++k) {
        const auto id = r.u8();
        const auto len = r.u32();
#if FXAI_SERVICE_GRAPHPARITY
        if (id == part::Dual) {
            if (!r.ok || seenDual || !r.need(len)) return false;
            seenDual = true;
            items.push_back({id, r.p + r.i, len});
            r.i += len;
            continue;
        }
#endif
#if FXAI_BOARD_PICO_PLUS_2W
        // Parti delle modalita' Base: bit 8 + (id - ModeBase), al piu' 56 modalita' (v1.34.0: anche CAS, id 24).
        const bool modePart = modePartCodec(id) != nullptr && id - part::ModeBase < 56;
        const std::uint64_t bit = modePart ? (std::uint64_t{1} << (8 + id - part::ModeBase)) : (id < part::Count ? std::uint64_t{1} << id : 0u);
        if (!r.ok || id == 0 || bit == 0 || (seen & bit) || !r.need(len)) return false;
        seen |= bit;
#else
        if (!r.ok || id == 0 || id >= part::Count || (seen & (1u << id)) || !r.need(len)) return false;
        seen = static_cast<std::uint8_t>(seen | (1u << id));
#endif
        items.push_back({id, r.p + r.i, len});
        r.i += len;
    }
    if (r.i != r.n) return false;
    // Tutto o niente: si prova su una copia delle parti, poi si applica.
    auto probe = std::make_unique<Workspace>();
    probe->settings.listFile = ws.settings.listFile;
    probe->listFiles = ws.listFiles;
    for (const Item& it : items) if (!decodePart(*probe, it.id, it.p, it.len)) return false;
    for (const Item& it : items) (void)decodePart(ws, it.id, it.p, it.len);
#if FXAI_SERVICE_GRAPHPARITY
    // v1.22.1: without the Dual part the Dual Screen of the parts is the initial one.
    if (!seenDual)
        for (const Item& it : items) {
            if (it.id == part::Graph) ws.graph.dual = GraphDual{};
            if (it.id == part::Table) ws.table.dual = false;
        }
#endif
    return true;
}
} // namespace fx

#if FXAI_SERVICE_MEMSYS
// ---------------------------------------------------------------- v1.31.0: voci di MEMORY › MAIN (main_memory.hpp)
namespace fx {
namespace {
using mainmem::Kind;
using mainmem::Result;
constexpr std::size_t AnsNumber = 26;                         // LIST Ans, MAT Ans, VCT Ans
void writeList(Writer& w, const std::vector<double>& l) { w.u16(static_cast<std::uint16_t>(l.size())); for (double d : l) w.f64(d); }
Result readList(Reader& r, std::vector<double>& l) {
    const auto n = r.u16();
    if (!r.ok) return Result::Invalid;
    if (n > Workspace::MaxListLength) return Result::TooMuchData;
    if (!r.need(static_cast<std::size_t>(n) * 8)) return Result::Invalid;
    l.resize(n);
    for (double& d : l) { d = r.f64(); if (!std::isfinite(d)) return Result::Invalid; }
    return Result::Ok;
}
bool readListName(Reader& r, std::string& n) {
    n = r.str();
    if (!r.ok || n.size() > limits::kListNameLength) return false;
    for (char ch : n) if (static_cast<unsigned char>(ch) < 0x20 || static_cast<unsigned char>(ch) > 0x7E || ch == '"') return false;
    return true;
}
void writeListColors(Writer& w, const Workspace& ws, std::size_t file, std::size_t list) {
    const auto it = ws.listDataColors.find(static_cast<std::uint16_t>(file * limits::kListCount + list));
    const bool has = it != ws.listDataColors.end();
    w.u16(static_cast<std::uint16_t>(has ? it->second.size() : 0));
    if (has) w.out.insert(w.out.end(), it->second.begin(), it->second.end());
}
bool readListColors(Reader& r, std::vector<std::uint8_t>& colors, std::size_t length) {
    const auto n = r.u16();
    if (!r.ok || (n != 0 && n != length) || !r.need(n)) return false;
    colors.assign(r.p + r.i, r.p + r.i + n);
    r.i += n;
    return std::all_of(colors.begin(), colors.end(), [](std::uint8_t c) { return c < stats::kPaletteColors; });
}
void setListColors(Workspace& ws, std::size_t file, std::size_t list, std::vector<std::uint8_t> colors) {
    const auto key = static_cast<std::uint16_t>(file * limits::kListCount + list);
    if (colors.empty()) ws.listDataColors.erase(key); else ws.listDataColors[key] = std::move(colors);
}
const SectionCodec* sectionCodec(app::AppId app) noexcept {
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    const auto id = static_cast<std::uint16_t>(section::ModeBase + static_cast<std::uint16_t>(app));
    for (std::size_t i = 0; i < count; ++i) if (codecs[i].id == id) return &codecs[i];
    return nullptr;
}
// La sezione della modalita' dentro una voce: u16 versione, u32 lunghezza, dati.
void writeSection(Writer& w, const Workspace& ws, app::AppId app) {
    const SectionCodec* c = sectionCodec(app);
    std::vector<std::uint8_t> bytes;
    c->encode(ws, bytes);
#if FXAI_MODE_CAS
    w.u16(c->written ? c->written(ws) : c->version); w.u32(static_cast<std::uint32_t>(bytes.size()));
#else
    w.u16(c->version); w.u32(static_cast<std::uint32_t>(bytes.size()));
#endif
    w.out.insert(w.out.end(), bytes.begin(), bytes.end());
}
struct SectionBytes { std::uint16_t version{0}; const std::uint8_t* p{}; std::size_t n{0}; };
Result readSection(Reader& r, app::AppId app, SectionBytes& s) {
    s.version = r.u16();
    s.n = r.u32();
    if (!r.ok || !r.need(s.n)) return Result::Invalid;
    if (s.version > sectionCodec(app)->version) return Result::Newer;
    s.p = r.p + r.i;
    r.i += s.n;
    return Result::Ok;
}
// Applica la sezione da sola (le decodifiche delle modalita' lasciano lo stato intatto se i dati non sono validi).
Result applySection(Workspace& ws, app::AppId app, const SectionBytes& s) {
    return sectionCodec(app)->decode(ws, s.version, s.p, s.n) ? Result::Ok : Result::Invalid;
}
bool finiteAll(std::initializer_list<double> v) { return std::all_of(v.begin(), v.end(), [](double d) { return std::isfinite(d); }); }
void writeSetup(Writer& w, const Workspace& ws) {
    const Settings& s = ws.settings;
    w.u8(static_cast<std::uint8_t>(s.angle)); w.u8(static_cast<std::uint8_t>(s.display.mode)); w.u8(s.display.digits);
    w.u8(static_cast<std::uint8_t>(s.complex)); w.u8(s.fractionResults ? 1 : 0); w.u8(s.mixedFractions ? 1 : 0);
    w.u8(static_cast<std::uint8_t>(s.inputMode)); w.u8(static_cast<std::uint8_t>(s.baseMode)); w.u8(s.simplifyManual ? 1 : 0);
    w.u8(static_cast<std::uint8_t>(s.csvSeparator)); w.u8(static_cast<std::uint8_t>(s.csvDecimal)); w.u8(s.subName ? 1 : 0);
    const GraphSettings& gs = ws.graph.settings;
    w.u8(static_cast<std::uint8_t>(gs.funcType));
    w.u8(static_cast<std::uint8_t>((gs.plotDraw ? 1 : 0) | (gs.derivative ? 2 : 0) | (gs.coord ? 4 : 0) | (gs.label ? 8 : 0) |
                                   (gs.graphFunc ? 16 : 0) | (gs.simulGraph ? 32 : 0) | (gs.ineqUnion ? 64 : 0)));
    w.u8(static_cast<std::uint8_t>(gs.grid)); w.u8(static_cast<std::uint8_t>(gs.axes));
    w.u8(static_cast<std::uint8_t>(gs.sketchLine)); w.u8(gs.plotColor);
    w.f64(gs.xFactor); w.f64(gs.yFactor);
    w.u8(gs.background); w.str(gs.backgroundFile); w.u8(gs.fade);
}
Result readSetup(Reader& r, Workspace& ws) {
    Settings s = ws.settings;                                  // Wi-Fi, relay, luci e liste scelte restano quelli di qui
    const auto angle = r.u8(), mode = r.u8(), digits = r.u8(), complex = r.u8(), frac = r.u8(), mixed = r.u8(), input = r.u8(), base = r.u8(),
               simp = r.u8(), sep = r.u8(), dec = r.u8(), sub = r.u8();
    if (!r.ok || angle > 2 || mode > 4 || digits > 10 || complex > 2 || frac > 1 || mixed > 1 || input > 1 || base > 4 || simp > 1 || sub > 1) return Result::Invalid;
    s.csvSeparator = static_cast<char>(sep); s.csvDecimal = static_cast<char>(dec);
    if ((s.csvSeparator != ',' && s.csvSeparator != ';') || (s.csvDecimal != '.' && s.csvDecimal != ',') || s.csvSeparator == s.csvDecimal) return Result::Invalid;
    s.angle = static_cast<AngleMode>(angle); s.display.mode = static_cast<DisplayMode>(mode); s.display.digits = digits;
    s.complex = static_cast<ComplexMode>(complex); s.fractionResults = frac != 0; s.mixedFractions = mixed != 0;
    s.inputMode = static_cast<Settings::InputMode>(input); s.baseMode = static_cast<Settings::BaseMode>(base);
    s.simplifyManual = simp != 0; s.subName = sub != 0;
    GraphSettings gs;
    const auto ft = r.u8(), flags = r.u8(), grid = r.u8(), axes = r.u8(), sk = r.u8();
    gs.plotColor = r.u8();
    gs.xFactor = r.f64(); gs.yFactor = r.f64();
    gs.background = r.u8(); gs.backgroundFile = r.str(); gs.fade = r.u8();
    if (!r.ok || r.i != r.n || ft >= GraphTypeCount || flags > 127 || grid > 2 || axes > 2 || sk >= LineStyleCount || gs.plotColor >= GraphColorCount ||
        !(gs.xFactor > 0) || !(gs.yFactor > 0) || !finiteAll({gs.xFactor, gs.yFactor}) || gs.background > BackgroundFile || gs.fade > 100) return Result::Invalid;
    gs.funcType = static_cast<GraphType>(ft);
    gs.plotDraw = flags & 1; gs.derivative = flags & 2; gs.coord = flags & 4; gs.label = flags & 8;
    gs.graphFunc = flags & 16; gs.simulGraph = flags & 32; gs.ineqUnion = flags & 64;
    gs.grid = static_cast<GridMode>(grid); gs.axes = static_cast<AxesMode>(axes); gs.sketchLine = static_cast<LineStyle>(sk);
    ws.settings = std::move(s);
    ws.graph.settings = std::move(gs);
    return Result::Ok;
}
void writeAlpha(Writer& w, const CalculatorMemory& m) {
    auto one = [&](char v) { w.u8(m.used(v) ? 1 : 0); w.f64(m.recall(v)); w.slot(m.exactSlot(v)); };
    for (char v = 'A'; v <= 'Z'; ++v) one(v);
    one(CalculatorMemory::RSlot); one(CalculatorMemory::ThetaSlot);
    w.f64(m.answer()); w.f64(m.answerImag()); w.slot(m.exactAnswerSlot());
    w.f64(m.previousAnswer()); w.f64(m.previousAnswerImag()); w.slot(m.exactPreviousAnswerSlot());
}
Result readAlpha(Reader& r, Workspace& ws) {
    auto m = std::make_unique<CalculatorMemory>();
    m->clearAll();
    auto one = [&](char v) {
        const auto used = r.u8(); const double d = r.f64(); const ExactSlot e = r.slot();
        if (!r.ok || used > 1 || !std::isfinite(d)) return false;
        if (used) { if (e.valid) m->storeExact(v, d, e.value, e.decimal); else m->store(v, d); }
        return true;
    };
    for (char v = 'A'; v <= 'Z'; ++v) if (!one(v)) return Result::Invalid;
    if (!one(CalculatorMemory::RSlot) || !one(CalculatorMemory::ThetaSlot)) return Result::Invalid;
    const double ans = r.f64(), ansIm = r.f64(); const ExactSlot ansE = r.slot();
    const double pre = r.f64(), preIm = r.f64(); const ExactSlot preE = r.slot();
    if (!r.ok || r.i != r.n || !finiteAll({ans, ansIm, pre, preIm})) return Result::Invalid;
    m->restoreAnswers(ans, ansIm, ansE, pre, preIm, preE);
    m->setIndependentMemory(ws.memory.independentMemory());
    ws.memory = *m;
    return Result::Ok;
}
Result readCell(Reader& r, CalcValue& v, ValueType type) {
    if (!r.value(v) || !readExactForms(r, v) || r.i != r.n) return Result::Invalid;
    if (!v.empty() && (v.type != type || (type == ValueType::Vector && !v.vectorShaped()))) return Result::Invalid;
    return Result::Ok;
}
std::size_t exactElements(const CollectionMemory& m) {
    std::size_t n = m.matAns.exact.size() + m.vctAns.exact.size() + m.listAns.exact.size();
    for (const CalcValue& v : m.mat) n += v.exact.size();
    for (const CalcValue& v : m.vct) n += v.exact.size();
    return n;
}
} // namespace

void encodeMemoryItem(const Workspace& ws, Kind kind, std::size_t n, std::vector<std::uint8_t>& out) {
    Writer w;
    const ModeVariables& mv = ws.modeVars;
    switch (kind) {
    case Kind::Graph3D: w.blob(g3d::encode(ws.graph3d.set)); w.f32(ws.graph3d.zoom); break;
    case Kind::G3dMemory: w.blob(ws.graph3d.gmem.at(n)); break;
    case Kind::G3dWindow: {
        const bool used = (ws.graph3d.vmemUsed >> n) & 1u;
        w.u8(used ? 1 : 0); w.blob(g3d::encodeWindow(used ? ws.graph3d.vmem.at(n) : g3d::Window{}));
        break;
    }
    case Kind::Alpha: writeAlpha(w, ws.memory); break;
    case Kind::Conics: writeSection(w, ws, app::AppId::ConicGraphs); break;
    case Kind::Dyna: writeSection(w, ws, app::AppId::DynaGraph); w.f64(mv.dynaStart); w.f64(mv.dynaEnd); w.f64(mv.dynaPitch); break;
    case Kind::Equation: writeEquationPart(w, ws.equation); break;
    case Kind::FMemory: w.str(ws.functionMemories.at(n)); break;
    case Kind::GMemory: w.blob(ws.graph.gmem.at(n)); break;
    case Kind::Geometry: writeSection(w, ws, app::AppId::Geometry); break;
    case Kind::List:
        if (n == AnsNumber) { w.value(ws.matrices.listAns); writeExactForms(w, ws.matrices.listAns); break; }
        writeList(w, ws.lists.at(n)); w.str(ws.listNames.at(n)); writeListColors(w, ws, ws.settings.listFile, n);
        w.u8(ws.statistics.listColor.at(n)); w.str(ws.statistics.listFormula.at(n));
        break;
    case Kind::ListFile: {
        const bool active = n == ws.settings.listFile;
        for (std::size_t k = 0; k < limits::kListCount; ++k) {
            writeList(w, active ? ws.lists[k] : ws.listFiles.at(n).lists[k]);
            w.str(active ? ws.listNames[k] : ws.listFiles.at(n).names[k]);
            writeListColors(w, ws, n, k);
        }
        break;
    }
    case Kind::Matrix: case Kind::Vector: {
        const CollectionMemory& m = ws.matrices;
        const CalcValue& v = kind == Kind::Matrix ? (n == AnsNumber ? m.matAns : m.mat.at(n)) : (n == AnsNumber ? m.vctAns : m.vct.at(n));
        w.value(v); writeExactForms(w, v);
        break;
    }
    case Kind::PictPlot: writeSection(w, ws, app::AppId::PicturePlot); break;
    case Kind::Program: writeSection(w, ws, app::AppId::Program); break;
    case Kind::Recursion:
        writeSection(w, ws, app::AppId::Recursion);
        w.f64(mv.recStart); w.f64(mv.recEnd); for (double d : mv.recInitial) w.f64(d); for (double d : mv.recNStart) w.f64(d); w.str(mv.recFormula);
        break;
    case Kind::SheetSetting: w.u8(ws.sheet.autoCalc ? 1 : 0); w.u8(ws.sheet.showFormula ? 1 : 0); w.u8(ws.sheet.moveRight ? 1 : 0); break;
    case Kind::Sheet: {
        // Il foglio aperto senza le tre impostazioni di SET UP, che sono la voce _SETTING.
        auto tmp = std::make_unique<Workspace>();
        tmp->sheet = ws.sheet;
        tmp->sheet.autoCalc = true; tmp->sheet.showFormula = false; tmp->sheet.moveRight = false;
        writeSection(w, *tmp, app::AppId::Spreadsheet);
        break;
    }
    case Kind::Setup: writeSetup(w, ws); break;
    case Kind::Stat: {
        // Colori e formule delle liste viaggiano con le liste.
        auto tmp = std::make_unique<Workspace>();
        const stats::PlusState initial;
        tmp->statistics = ws.statistics;
        tmp->statistics.listColor = initial.listColor; tmp->statistics.listFormula = initial.listFormula;
        writeSection(w, *tmp, app::AppId::Statistics);
        w.u8(ws.settings.statXList); w.u8(ws.settings.statYList); w.u8(ws.settings.statRegType);
        break;
    }
    case Kind::String: w.str(ws.strings.at(n)); break;
    case Kind::System: writeHistoryPart(w, ws.history); break;
    case Kind::Table: { const auto p = encodePart(ws, part::Table); w.out.insert(w.out.end(), p.begin(), p.end()); w.u8(ws.table.dual ? 1 : 0); break; }
    case Kind::Finance:
        writeSection(w, ws, app::AppId::Financial);
        for (double d : {mv.tvmN, mv.tvmI, mv.tvmPV, mv.tvmPMT, mv.tvmFV, mv.tvmPY, mv.tvmCY}) w.f64(d);
        break;
    case Kind::VWindow: {
        const bool used = (ws.graph.vmemUsed >> n) & 1u;
        w.u8(used ? 1 : 0); writeView(w, used ? ws.graph.vmem.at(n) : ViewWindow{});
        break;
    }
    case Kind::YData: {
        // La parte Graph con le impostazioni iniziali (quelle vere sono in SETUP), il Dual Screen, lo sfondo e il progetto.
        auto tmp = std::make_unique<Workspace>();
        tmp->functions = ws.functions; tmp->view = ws.view;
        tmp->graph.sketch = ws.graph.sketch; tmp->graph.commandGraphs = ws.graph.commandGraphs;
        writeGraphPart(w, *tmp);
        std::vector<std::uint8_t> dual;
        encodeGraphDual(ws.graph.dual, dual);
        w.blob(std::string(dual.begin(), dual.end()));
        w.str(ws.graph.overlay); w.str(ws.graph.project); w.u8(ws.graph.projectModified ? 1 : 0);
        break;
    }
    case Kind::EActivity: w.str(ws.eactivity.folder); w.str(ws.eactivity.lastFile); break;
    case Kind::Distribution: writeSection(w, ws, app::AppId::Distribution); break;
    case Kind::Cas: writeSection(w, ws, app::AppId::Cas); break;
    case Kind::Conversion: writeSection(w, ws, app::AppId::Conversion); break;
    case Kind::Python: writeSection(w, ws, app::AppId::Python); break;
    case Kind::AiChat:
        w.u16(static_cast<std::uint16_t>(ws.chat.size()));
        for (const auto& m : ws.chat) { w.u8(m.fromUser ? 1 : 0); w.str(m.text); }
        break;
    case Kind::Count_: break;
    }
    out.insert(out.end(), w.out.begin(), w.out.end());
}

Result decodeMemoryItem(Workspace& ws, Kind kind, std::size_t n, const std::uint8_t* data, std::size_t size) {
    static const std::uint8_t none = 0;
    Reader r{data ? data : &none, size};
    auto end = [&] { return r.ok && r.i == r.n; };
    auto onlySection = [&](app::AppId app) {
        SectionBytes s;
        const Result e = readSection(r, app, s);
        if (e != Result::Ok) return e;
        return end() ? applySection(ws, app, s) : Result::Invalid;
    };
    switch (kind) {
    case Kind::Graph3D: {
        auto set = std::make_unique<g3d::GraphSet>();
        if (!g3d::decode(r.blob(MaxGraph3DSet), *set)) return Result::Invalid;
        const float zoom = r.f32();
        if (!end() || !(zoom >= 0.05F && zoom <= 20.0F)) return Result::Invalid;
        ws.graph3d.set = *set; ws.graph3d.zoom = zoom;
        return Result::Ok;
    }
    case Kind::G3dMemory: {
        std::string m = r.blob(MaxGraph3DSet);
        auto probe = std::make_unique<g3d::GraphSet>();
        if (!end() || (!m.empty() && !g3d::decode(m, *probe))) return Result::Invalid;
        if (ws.graph3d.memoryBytes() - ws.graph3d.gmem.at(n).size() + m.size() > limits::kGraph3DMemoryBytes) return Result::MemoryFull;
        ws.graph3d.gmem[n] = std::move(m);
        return Result::Ok;
    }
    case Kind::G3dWindow: {
        const auto used = r.u8(); g3d::Window v;
        if (used > 1 || !g3d::decodeWindow(r.blob(256), v) || !end()) return Result::Invalid;
        ws.graph3d.vmem.at(n) = v;
        ws.graph3d.vmemUsed = static_cast<std::uint8_t>((ws.graph3d.vmemUsed & ~(1u << n)) | (static_cast<unsigned>(used) << n));
        return Result::Ok;
    }
    case Kind::Alpha: return readAlpha(r, ws);
    case Kind::Conics: return onlySection(app::AppId::ConicGraphs);
    case Kind::Dyna: {
        SectionBytes s;
        if (const Result e = readSection(r, app::AppId::DynaGraph, s); e != Result::Ok) return e;
        const double a = r.f64(), b = r.f64(), c = r.f64();
        if (!end() || !finiteAll({a, b, c})) return Result::Invalid;
        if (const Result e = applySection(ws, app::AppId::DynaGraph, s); e != Result::Ok) return e;
        ws.modeVars.dynaStart = a; ws.modeVars.dynaEnd = b; ws.modeVars.dynaPitch = c;
        return Result::Ok;
    }
    case Kind::Equation: {
        auto e = std::make_unique<EquationState>();
        if (!readEquationPart(r, *e) || !end()) return Result::Invalid;
        ws.equation = std::move(*e);
        return Result::Ok;
    }
    case Kind::FMemory: {
        std::string t = r.str();
        if (!end() || t.size() > limits::kFunctionMemoryLength) return Result::Invalid;
        ws.functionMemories.at(n) = std::move(t);
        return Result::Ok;
    }
    case Kind::GMemory: {
        std::string m = r.blob(MaxGraphMemoryBytes);
        if (!end()) return Result::Invalid;
        if (graphMemoryBytes(ws.graph) - ws.graph.gmem.at(n).size() + m.size() > MaxGraphMemoryBytes) return Result::MemoryFull;
        ws.graph.gmem[n] = std::move(m);
        return Result::Ok;
    }
    case Kind::Geometry: return onlySection(app::AppId::Geometry);
    case Kind::List: {
        if (n == AnsNumber) {
            CalcValue v;
            if (const Result e = readCell(r, v, ValueType::List); e != Result::Ok) return e;
            if (exactElements(ws.matrices) - ws.matrices.listAns.exact.size() + v.exact.size() > limits::kExactStoreElements) v.clearExact();
            ws.matrices.listAns = std::move(v);
            return Result::Ok;
        }
        std::vector<double> l; std::string name; std::vector<std::uint8_t> colors;
        if (const Result e = readList(r, l); e != Result::Ok) return e;
        if (!readListName(r, name) || !readListColors(r, colors, l.size())) return Result::Invalid;
        const auto color = r.u8(); std::string formula = r.str();
        if (!end() || color >= stats::kPaletteColors || formula.size() > stats::kFormulaMax) return Result::Invalid;
        if (!ws.listFits(n, l.size())) return Result::TooMuchData;
        ws.lists[n].swap(l); ws.listNames[n].swap(name);
        setListColors(ws, ws.settings.listFile, n, std::move(colors));
        ws.statistics.listColor[n] = color; ws.statistics.listFormula[n].swap(formula);
        return Result::Ok;
    }
    case Kind::ListFile: {
        auto f = std::make_unique<ListFileData>();
        std::array<std::vector<std::uint8_t>, limits::kListCount> colors{};
        for (std::size_t k = 0; k < limits::kListCount; ++k) {
            if (const Result e = readList(r, f->lists[k]); e != Result::Ok) return e;
            if (!readListName(r, f->names[k]) || !readListColors(r, colors[k], f->lists[k].size())) return Result::Invalid;
        }
        if (!end()) return Result::Invalid;
        const bool active = n == ws.settings.listFile;
        std::size_t old = 0;
        if (active) for (const auto& l : ws.lists) old += l.size(); else old = ws.listFiles.at(n).elements();
        if (ws.listElements() - old + f->elements() > Workspace::MaxListElements) return Result::TooMuchData;
        for (std::size_t k = 0; k < limits::kListCount; ++k) {
            (active ? ws.lists[k] : ws.listFiles[n].lists[k]).swap(f->lists[k]);
            (active ? ws.listNames[k] : ws.listFiles[n].names[k]).swap(f->names[k]);
            setListColors(ws, n, k, std::move(colors[k]));
        }
        return Result::Ok;
    }
    case Kind::Matrix: case Kind::Vector: {
        CalcValue v;
        if (const Result e = readCell(r, v, kind == Kind::Matrix ? ValueType::Matrix : ValueType::Vector); e != Result::Ok) return e;
        CollectionMemory& m = ws.matrices;
        CalcValue& target = kind == Kind::Matrix ? (n == AnsNumber ? m.matAns : m.mat.at(n)) : (n == AnsNumber ? m.vctAns : m.vct.at(n));
        if (m.elements() - target.size() + v.size() > limits::kMatrixStoreElements) return Result::MemoryFull;
        if (exactElements(m) - target.exact.size() + v.exact.size() > limits::kExactStoreElements) v.clearExact();
        target = std::move(v);
        return Result::Ok;
    }
    case Kind::PictPlot: return onlySection(app::AppId::PicturePlot);
    case Kind::Program: return onlySection(app::AppId::Program);
    case Kind::Recursion: {
        SectionBytes s;
        if (const Result e = readSection(r, app::AppId::Recursion, s); e != Result::Ok) return e;
        ModeVariables mv = ws.modeVars;
        mv.recStart = r.f64(); mv.recEnd = r.f64();
        bool finite = finiteAll({mv.recStart, mv.recEnd});
        for (double& d : mv.recInitial) { d = r.f64(); finite = finite && std::isfinite(d); }
        for (double& d : mv.recNStart) { d = r.f64(); finite = finite && std::isfinite(d); }
        mv.recFormula = r.str();
        if (!end() || !finite || mv.recFormula.size() > limits::kFunctionMemoryLength) return Result::Invalid;
        if (const Result e = applySection(ws, app::AppId::Recursion, s); e != Result::Ok) return e;
        ws.modeVars = std::move(mv);
        return Result::Ok;
    }
    case Kind::SheetSetting: {
        const auto a = r.u8(), b = r.u8(), c = r.u8();
        if (!end() || a > 1 || b > 1 || c > 1) return Result::Invalid;
        ws.sheet.autoCalc = a != 0; ws.sheet.showFormula = b != 0; ws.sheet.moveRight = c != 0;
        return Result::Ok;
    }
    case Kind::Sheet: {
        SectionBytes s;
        if (const Result e = readSection(r, app::AppId::Spreadsheet, s); e != Result::Ok) return e;
        if (!end()) return Result::Invalid;
        const bool a = ws.sheet.autoCalc, b = ws.sheet.showFormula, c = ws.sheet.moveRight;
        if (const Result e = applySection(ws, app::AppId::Spreadsheet, s); e != Result::Ok) return e;
        ws.sheet.autoCalc = a; ws.sheet.showFormula = b; ws.sheet.moveRight = c;
        return Result::Ok;
    }
    case Kind::Setup: return readSetup(r, ws);
    case Kind::Stat: {
        SectionBytes s;
        if (const Result e = readSection(r, app::AppId::Statistics, s); e != Result::Ok) return e;
        const auto x = r.u8(), y = r.u8(), reg = r.u8();
        if (!end() || x >= limits::kListCount || y >= limits::kListCount || (reg != 0xFF && reg >= static_cast<std::uint8_t>(stats::RegType::Count))) return Result::Invalid;
        const auto color = ws.statistics.listColor; const auto formula = ws.statistics.listFormula;
        if (const Result e = applySection(ws, app::AppId::Statistics, s); e != Result::Ok) return e;
        ws.statistics.listColor = color; ws.statistics.listFormula = formula;
        ws.settings.statXList = x; ws.settings.statYList = y; ws.settings.statRegType = reg;
        return Result::Ok;
    }
    case Kind::String: {
        std::string t = r.str();
        if (!end() || t.size() > limits::kStringLength) return Result::Invalid;
        ws.strings.at(n) = std::move(t);
        return Result::Ok;
    }
    case Kind::System: {
        std::vector<HistoryEntry> h;
        if (!readHistoryPart(r, h) || !end()) return Result::Invalid;
        ws.history.swap(h);
        return Result::Ok;
    }
    case Kind::Table: {
        if (size < 2 || r.p[size - 1] > 1) return Result::Invalid;
        if (!decodePart(ws, part::Table, data, size - 1)) return Result::Invalid;
        ws.table.dual = r.p[size - 1] != 0;
        return Result::Ok;
    }
    case Kind::Finance: {
        SectionBytes s;
        if (const Result e = readSection(r, app::AppId::Financial, s); e != Result::Ok) return e;
        double v[7]; bool finite = true;
        for (double& d : v) { d = r.f64(); finite = finite && std::isfinite(d); }
        if (!end() || !finite || v[5] <= 0 || v[6] <= 0) return Result::Invalid;
        if (const Result e = applySection(ws, app::AppId::Financial, s); e != Result::Ok) return e;
        ModeVariables& mv = ws.modeVars;
        mv.tvmN = v[0]; mv.tvmI = v[1]; mv.tvmPV = v[2]; mv.tvmPMT = v[3]; mv.tvmFV = v[4]; mv.tvmPY = v[5]; mv.tvmCY = v[6];
        return Result::Ok;
    }
    case Kind::VWindow: {
        const auto used = r.u8(); ViewWindow v; readView(r, v);
        if (!end() || used > 1 || !validateView(v).empty()) return Result::Invalid;
        ws.graph.vmem.at(n) = v;
        ws.graph.vmemUsed = static_cast<std::uint8_t>((ws.graph.vmemUsed & ~(1u << n)) | (static_cast<unsigned>(used) << n));
        return Result::Ok;
    }
    case Kind::YData: {
        auto g = std::make_unique<GraphPart>();
        if (!readGraphPart(r, *g)) return Result::Invalid;
        const std::string dualBytes = r.blob(64 * 1024);
        GraphDual dual;
        if (!r.ok || !decodeGraphDual(reinterpret_cast<const std::uint8_t*>(dualBytes.data()), dualBytes.size(), dual)) return Result::Invalid;
        std::string overlay = r.str(), project = r.str(); const auto modified = r.u8();
        if (!end() || modified > 1) return Result::Invalid;
        ws.functions = std::move(g->functions); ws.view = g->view;
        ws.graph.sketch.swap(g->sketch); ws.graph.commandGraphs.swap(g->commandGraphs);
        ws.graph.dual = std::move(dual);
        ws.graph.overlay = std::move(overlay); ws.graph.project = std::move(project); ws.graph.projectModified = modified != 0;
        return Result::Ok;
    }
    case Kind::EActivity: {
        std::string folder = r.str(), last = r.str();
        if (!end() || folder.size() > 64 || last.size() > 64) return Result::Invalid;
        ws.eactivity.folder = std::move(folder); ws.eactivity.lastFile = std::move(last);
        return Result::Ok;
    }
    case Kind::Distribution: return onlySection(app::AppId::Distribution);
    case Kind::Cas: return onlySection(app::AppId::Cas);
    case Kind::Conversion: return onlySection(app::AppId::Conversion);
    case Kind::Python: return onlySection(app::AppId::Python);
    case Kind::AiChat: {
        const auto count = r.u16();
        if (!r.ok || count > Workspace::MaxChatMessages) return Result::Invalid;
        std::vector<ChatMessage> chat;
        for (std::uint16_t k = 0; k < count && r.ok; ++k) { ChatMessage m; m.fromUser = r.u8() != 0; m.text = r.str(); chat.push_back(std::move(m)); }
        if (!end()) return Result::Invalid;
        ws.chat.swap(chat);
        return Result::Ok;
    }
    case Kind::Count_: break;
    }
    return Result::Invalid;
}
} // namespace fx
#endif
