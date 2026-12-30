#pragma once
// v1.31.0: un workspace con dati in ogni voce della memoria principale (test di Memory,
// System, Link e @MainMem, fuzzer).
#include "app_models.hpp"
#include "file_store.hpp"
#include "graph_file.hpp"
#include "main_memory.hpp"
#include "workspace.hpp"
#include <memory>
#include <string>

namespace fixture {
using namespace fx;
inline CalcValue matrix(double base, std::uint16_t rows, std::uint16_t cols, ValueType type = ValueType::Matrix) {
    CalcValue v;
    v.type = type; v.rows = rows; v.cols = cols;
    for (int i = 0; i < rows * cols; ++i) v.re.push_back(base + i * 0.5);
    return v;
}
inline std::unique_ptr<Workspace> filled() {
    auto p = std::make_unique<Workspace>();
    Workspace& w = *p;
    w.settings.angle = AngleMode::Degrees; w.settings.csvSeparator = ';'; w.settings.csvDecimal = ','; w.settings.statXList = 3; w.settings.statYList = 4;
    w.settings.wifiSsid = "casa"; w.settings.wifiPassword = "segretissima"; w.settings.relayHost = "relay.example"; w.settings.relayToken = "gettone-1234";
    w.memory.store('A', 12.5); w.memory.store('Z', -3); w.memory.store(CalculatorMemory::ThetaSlot, 30); w.memory.setAnswer(7, 2);
    HistoryEntry h; h.expression = "1+2"; h.value = {3, 0}; w.history.push_back(h);
    w.functions[1].expr = "x^2"; w.functions[1].selected = true; w.functions[1].color = 2;
    w.view.xmin = -5; w.view.xmax = 5;
    w.graph.settings.grid = GridMode::Line;
    w.graph.vmem[2] = w.view; w.graph.vmemUsed = 4;
    w.graph.gmem[4] = std::string("memoria grafica 5");
    w.graph.project = "PROVA";
    w.graph.dual.mode = static_cast<DualScreen>(2); w.graph.dual.gtot = {1, 2, 3};
    w.table.rows = {1, 2, 3}; w.table.generated = true; w.table.dual = true;
    w.setList(0, {1, 2, 3.5}); w.setListName(0, "QTY"); w.setList(25, {9});
    w.listDataColors[0] = {1, 2, 3};
    w.statistics.listColor[0] = 4; w.statistics.listFormula[0] = "List 2+1";
    w.statistics.graphs[1].xList = 2;
    w.listFiles[2].lists[5] = {4, 5}; w.listFiles[2].names[5] = "ALTRA";
    w.equation.unknowns = 3; w.equation.solverExpr = "x^2=2";
    w.chat.push_back({true, "ciao"}); w.chat.push_back({false, "salve"});
    w.graph3d.set.fns[0].kind = g3d::Kind::Z; w.graph3d.set.fns[0].expr[0] = "x*y"; w.graph3d.set.fns[0].selected = true;
    w.graph3d.gmem[6] = g3d::encode(w.graph3d.set); w.graph3d.vmem[1] = w.graph3d.set.window; w.graph3d.vmemUsed = 2;
    w.matrices.mat[0] = matrix(1, 2, 3); w.matrices.mat[25] = matrix(5, 1, 1); w.matrices.matAns = matrix(2, 2, 2);
    w.matrices.vct[1] = matrix(3, 3, 1, ValueType::Vector); w.matrices.vctAns = matrix(4, 1, 3, ValueType::Vector);
    w.matrices.listAns = matrix(8, 4, 1, ValueType::List);
    w.functionMemories[3] = "sin(x)+1"; w.strings[19] = "CIAO";
    w.modeVars.dynaEnd = 9; w.modeVars.recEnd = 20; w.modeVars.recFormula = "rec_an+1"; w.modeVars.tvmN = 60; w.modeVars.tvmI = 5.5;
    w.eactivity.folder = "SCUOLA"; w.eactivity.lastFile = "NOTE.pceact";
    w.sheet.autoCalc = false;
    w.sheet.file = "CONTI.pcsheet";
    w.program.lastFile = "PICOCALC/CODE/C/ciao.c";
    w.python.lastScript = "prova.py";
    w.conversion.dpi = 300;
    w.distribution.kind = 3; w.conic.step = 0.5; w.dyna.locus = true;
    w.geometry.fade = 20;
    w.pictplot.points.push_back({1, 2});
    w.link.lastName = "PRIMA"; w.link.sent = 2;
#if FXAI_MODE_CAS
    { cas::Entry e; e.input = "factor(x^2-1)"; e.result.state = cas::Result::State::Value; e.result.text = "(x-1)*(x+1)"; w.cas.history.push_back(e); }
    w.cas.memory.ans = "(x-1)*(x+1)"; w.cas.memory.definitions.push_back({"f", {"x"}, "x^2"}); w.cas.showConstant = false;
#endif
    w.system.userName = "Utente"; w.system.organization = "Scuola";
    return p;
}
inline void put(files::FileSystem& fs, const std::string& path, const std::string& text) {
    if (path.find('/') != std::string::npos) (void)fs.makeDirs(path.substr(0, path.rfind('/')));
    std::unique_ptr<files::Writer> w;
    if (fs.openWrite(path, w) != files::Status::Ok) return;
    (void)w->write(text.data(), text.size());
    (void)w->close();
}
inline std::string get(files::FileSystem& fs, const std::string& path) {
    std::vector<std::uint8_t> d;
    return files::readAll(fs, path, d, 16u * 1024u * 1024u) == files::Status::Ok ? std::string(d.begin(), d.end()) : std::string("<assente>");
}
inline bool there(files::FileSystem& fs, const std::string& path) { files::Entry e; return fs.stat(path, e) == files::Status::Ok; }
} // namespace fixture
