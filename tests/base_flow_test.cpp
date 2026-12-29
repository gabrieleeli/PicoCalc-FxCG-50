// v1.17.0: flussi delle modalita' Base con il firmware vero (app_rig, solo
// Pimoroni Pico Plus 2 W): per ogni modalita' apri dal menu, usa, salva il file
// tipizzato, esci, riapri e riavvia (il record v12 conserva lo stato).
#include "app_rig.hpp"
#include "calc_library.hpp"
#include "link_protocol.hpp"
#include "main_memory.hpp"
#include "pict.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <cmath>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;

namespace {
template <class A> std::string screen(testrig::Rig& r) { A* a = r.active<A>(); return a ? a->screenName() : "-"; }
void reboot(std::unique_ptr<testrig::Rig>& r) {
    CHECK(r->fw.saveNow());
    r.reset();
    r = std::make_unique<testrig::Rig>();
}
bool fileExists(const std::string& path) {
    files::Entry e;
    return board::host::ramCard().stat(path, e) == files::Status::Ok && !e.directory;
}
double cell(Workspace& ws, int col, int row) {
    const sheet::Cell* c = ws.sheet.sheet.cell(sheet::Ref{col, row});
    return c ? c->value : NAN;
}
void ticks(testrig::Rig& r, int n, std::uint32_t ms = 30) {
    for (int i = 0; i < n; ++i) { board::host::advance(ms); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
}

// v1.29.0: Spreadsheet alla parita' (i casi per voce sono in spreadsheet_flow_test).
void spreadsheet(std::unique_ptr<testrig::Rig>& r) {
    r->type("4");
    CHECK(r->fw.apps().activeId() == AppId::Spreadsheet && screen<SpreadsheetApp>(*r) == "grid");
    r->enter("2");                                                          // A1 = 2, il cursore scende in A2
    r->key(pk::Up); r->key(pk::Right);
    r->enter("=A1*3");                                                      // B1
    r->enter("8");                                                           // B2 = 8
    r->settle();
    CHECK(cell(r->ws(), 1, 1) == 6 && cell(r->ws(), 1, 2) == 8 && !r->error());
    r->key(pk::Left); r->key(pk::Up); r->key(pk::Up);                        // A1
    r->enter("5");
    r->settle();
    CHECK(cell(r->ws(), 1, 1) == 15);                                       // ricalcolo automatico
    // EDIT > COPY di B1, PASTE in C1: il riferimento relativo si sposta
    r->key(pk::Up); r->key(pk::Right);
    r->key(pk::F2); r->key(pk::F2);
    r->key(pk::Right);
    r->key(pk::F1); r->key(pk::Esc);
    r->settle();
    const sheet::Cell* c1 = r->ws().sheet.sheet.cell(sheet::Ref{2, 1});
    CHECK(c1 && c1->text == "=B1*3" && cell(r->ws(), 2, 1) == 45);
    // ciclo: Circular ERROR, nessun crash
    r->key(pk::Down); r->enter("=C3");                                     // C2 = C3
    r->enter("=C2");                                                        // C3 = C2
    r->settle();
    const sheet::Cell* c2 = r->ws().sheet.sheet.cell(sheet::Ref{2, 2});
    CHECK(c2 && c2->error == sheet::Err::Circular && r->errorTitle() == sheet::CircularError);
    r->closeError();
    // FILE > SAVE·AS
    r->key(pk::F1); r->key(pk::F3);
    for (int i = 0; i < 8; ++i) r->key(pk::Backspace);
    r->enter("CONTI");
    CHECK(!r->error() && fileExists("PICOCALC/SHEET/CONTI.pcsheet") && r->ws().sheet.file == "CONTI.pcsheet");
    r->fw.draw(board::graphics());
    r->home();
    r->type("4");
    CHECK(cell(r->ws(), 1, 1) == 15);
    // FILE > NEW, poi OPEN del file salvato
    r->key(pk::F1); r->key(pk::F1); r->enter("VUOTO");
    CHECK(r->ws().sheet.sheet.empty() && r->ws().sheet.file == "VUOTO.pcsheet");
    r->key(pk::F1); r->key(pk::F2); r->key(pk::Enter);
    r->settle();
    CHECK(cell(r->ws(), 1, 1) == 15 && cell(r->ws(), 0, 1) == 5);
    r->home();
    reboot(r);
    r->type("4");
    r->settle();
    CHECK(cell(r->ws(), 1, 1) == 15 && r->ws().sheet.file == "CONTI.pcsheet");
    r->home();
}

void dynaGraph(std::unique_ptr<testrig::Rig>& r) {
    // v1.26.0: Dyna non e' piu' Base (flusso completo in dyna_flow_test); qui il giro della
    // v1.17.0 sul controller nuovo: la funzione e' una riga della lista di Graph.
    r->ws().functions[0].expr = "A(X-1)^2-2";
    dyna::setSelected(r->ws().dyna, 0, true);
    r->type("6");
    CHECK(r->fw.apps().activeId() == AppId::DynaGraph && screen<DynaGraphApp>(*r) == "list");
    r->key(pk::F4);                                                         // VAR
    CHECK(screen<DynaGraphApp>(*r) == "var");
    r->key(pk::F6);                                                         // DYNA
    CHECK(screen<DynaGraphApp>(*r) == "draw");
    ticks(*r, 80);
    r->key(pk::Break);                                                      // AC: menu della velocita'
    r->key(pk::F4);                                                         // Fast, riprende
    CHECK(r->ws().dyna.speed == dyna::Speed::Fast);
    r->key(pk::Esc);
    CHECK(screen<DynaGraphApp>(*r) == "var");
    // Pitch 0: Argument ERROR, nulla cambia
    r->key(pk::F2);                                                         // SET
    r->key(pk::Down); r->key(pk::Down);                                     // Pitch
    r->enter("0");
    r->key(pk::Esc);
    CHECK(r->error());
    r->closeError();
    CHECK(r->ws().modeVars.dynaPitch == 1);
    r->enter("1");                                                          // Pitch di nuovo valido
    r->key(pk::Up); r->key(pk::Up); r->enter("2");                          // Start = 2
    r->key(pk::Esc);
    CHECK(r->ws().modeVars.dynaStart == 2 && screen<DynaGraphApp>(*r) == "var");
    r->key(pk::Esc);                                                        // lista
    r->key(pk::F8); r->type("3"); r->enter("ONDA");                         // OPTN SAVE·AS
    CHECK(fileExists("PICOCALC/DYNA/ONDA.pcdyna"));
    // Il file porta anche Start, End e Pitch: OPEN li rimette
    r->key(pk::F4); r->key(pk::F2); r->enter("3"); r->key(pk::Esc);       // Start = 3, non salvato
    CHECK(r->ws().modeVars.dynaStart == 3);
    r->key(pk::Esc);
    r->key(pk::F8); r->type("2"); r->key(pk::Enter);                        // OPTN OPEN
    CHECK(!r->error() && r->ws().modeVars.dynaStart == 2 && r->ws().modeVars.dynaEnd == 5 &&
          r->ws().modeVars.dynaPitch == 1 && r->ws().dyna.speed == dyna::Speed::Fast);
    r->home();
    reboot(r);
    CHECK(r->ws().dyna.speed == dyna::Speed::Fast);
}

void recursion(std::unique_ptr<testrig::Rig>& r) {
    // v1.24.0: i tasti della parita' (F3 TYPE, F4 n.an··, OPTN FILE); il resto in recursion_flow_test.
    r->type("8");
    CHECK(r->fw.apps().activeId() == AppId::Recursion);
    r->type("2"); r->key(pk::F2); r->type("+1");                            // an+1 = 2an+1
    r->key(pk::Enter);
    CHECK(r->ws().modeVars.recFormula == "2rec_an+1");
    r->ws().modeVars.recInitial[0] = 1;
    r->ws().modeVars.recEnd = 5;
    r->key(pk::F6);                                                         // TABLE
    r->settle();
    CHECK(screen<RecursionApp>(*r) == "table" && !r->error());
    r->key(pk::F6);                                                         // GPH-PLT
    CHECK(screen<RecursionApp>(*r) == "graph");
    r->key(pk::Esc);
    r->key(pk::F4);                                                         // WEB-GPH
    CHECK(screen<RecursionApp>(*r) == "web");
    r->key(pk::Esc); r->key(pk::F1);                                        // FORMULA
    // an+2: Fibonacci
    r->key(pk::F3); r->key(pk::F3);                                         // TYPE an+2
    CHECK(r->ws().recursion.type == rec::Type::An2);
    r->key(pk::Enter); r->key(pk::F3); r->type("+"); r->key(pk::F2); r->key(pk::Enter);
    CHECK(r->ws().recursion.f[1][0] == "rec_an1+rec_an");
    r->key(pk::F8); r->key(pk::Down); r->key(pk::Enter); r->enter("FIBO");   // OPTN › SAVE·AS
    CHECK(fileExists("PICOCALC/RECUR/FIBO.pcrecur"));
    // Il file porta anche Start, End e i termini iniziali: OPEN li rimette
    r->ws().modeVars.recEnd = 9; r->ws().modeVars.recInitial[0] = 0; r->ws().recursion.type = rec::Type::An1;
    r->key(pk::F8); r->key(pk::Enter); r->key(pk::Enter);                  // OPTN › OPEN
    CHECK(!r->error() && r->ws().modeVars.recEnd == 5 && r->ws().modeVars.recInitial[0] == 1 &&
          r->ws().recursion.type == rec::Type::An2 && r->ws().modeVars.recFormula == "2rec_an+1");
    r->home();
    reboot(r);
    CHECK(r->ws().recursion.type == rec::Type::An2 && r->ws().modeVars.recFormula == "2rec_an+1");
}

void conics(std::unique_ptr<testrig::Rig>& r) {
    r->type("9");
    CHECK(r->fw.apps().activeId() == AppId::ConicGraphs && screen<ConicGraphsApp>(*r) == "list");
    for (int k = 0; k < 4; ++k) r->key(pk::Down);                           // v1.27.0: la circonferenza e' la quinta riga
    r->key(pk::Enter);
    CHECK(screen<ConicGraphsApp>(*r) == "coef" && r->ws().conic.model() == conic::Model::R5);
    r->key(pk::Down); r->key(pk::Down); r->enter("3");                      // R = 3
    r->key(pk::F6);                                                         // DRAW
    r->settle();
    CHECK(screen<ConicGraphsApp>(*r) == "graph" && r->ws().conic.get('R') == 3);
    r->key(pk::F7); r->key(pk::F5);                                         // v1.27.0: SHIFT F5 G-SOLVE
    r->key(pk::Down); r->key(pk::Enter);                                    // RADIUS
    CHECK(!r->error());
    r->key(pk::Esc);
    r->key(pk::F7); r->key(pk::F1);                                         // SHIFT F1 TRACE
    CHECK(screen<ConicGraphsApp>(*r) == "trace");
    r->key(pk::Right);
    r->key(pk::Esc); r->key(pk::Esc); r->key(pk::Esc);
    r->key(pk::F8); r->key(pk::Down); r->key(pk::Enter); r->enter("CERCHIO");   // OPTN › FILE › SAVE·AS
    CHECK(fileExists("PICOCALC/CONIC/CERCHIO.pcconic"));
    r->home();
    reboot(r);
    CHECK(r->ws().conic.model() == conic::Model::R5 && r->ws().conic.get('R') == 3);
}

// v1.28.0: Financial alla parita' (il flusso completo e' in financial_flow_test).
void financial(std::unique_ptr<testrig::Rig>& r) {
    r->type("c");
    CHECK(r->fw.apps().activeId() == AppId::Financial && screen<FinancialApp>(*r) == "menu");
    r->key(pk::F2);                                                         // COMPND
    CHECK(screen<FinancialApp>(*r) == "input" && r->ws().financial.page == fin::Page::Compound);
    r->enter("12"); r->enter("5"); r->enter("-1000"); r->enter("0");       // EXE passa al campo seguente
    r->key(pk::Down); r->enter("1"); r->enter("1");                         // P/Y, C/Y
    r->key(pk::F5);                                                         // FV
    CHECK(!r->error() && screen<FinancialApp>(*r) == "result" && std::abs(r->ws().modeVars.tvmFV - 1795.856326) < 1e-5);
    r->key(pk::F8); r->key(pk::Enter);                                      // OPTN -> Ans
    CHECK(std::abs(r->ws().memory.answer() - 1795.856326) < 1e-5);
    r->key(pk::F10); r->key(pk::Left); r->key(pk::F6);                      // SET UP: Payment BEGIN
    CHECK(r->ws().financial.set.begin);
    r->key(pk::Esc); r->key(pk::Esc);                                       // risultato -> inserimento -> menu
    CHECK(screen<FinancialApp>(*r) == "menu");
    r->ws().setList(0, {-1000, 300, 400, 500});
    r->key(pk::F3); r->key(pk::F1);                                         // Cash Flow, NPV di List 1
    CHECK(!r->error() && screen<FinancialApp>(*r) == "result");
    r->key(pk::Esc); r->key(pk::Esc);
    r->key(pk::F8); r->key(pk::Down); r->key(pk::Enter); r->enter("MUTUO");  // OPTN FILE SAVE-AS
    CHECK(fileExists("PICOCALC/FIN/MUTUO.pcfin"));
    r->home();
    reboot(r);
    CHECK(r->ws().financial.set.begin && std::abs(r->ws().modeVars.tvmFV - 1795.856326) < 1e-5);
}

void program(std::unique_ptr<testrig::Rig>& r) {
    // v1.20.0: programmi come file sorgente standard sulla SD (PICOCALC/CODE/<LING>)
    auto put = [&](const std::string& path, const std::string& text) {
        auto& card = board::host::ramCard();
        CHECK(card.makeDirs(path.substr(0, path.rfind('/'))) == files::Status::Ok);
        CHECK(files::writeAtomic(card, path, reinterpret_cast<const std::uint8_t*>(text.data()), text.size()) == files::Status::Ok);
    };
    r->type("b");
    CHECK(r->fw.apps().activeId() == AppId::Program && screen<ProgramApp>(*r) == "list");
    r->key(pk::Home); r->key(pk::Down); r->key(pk::Enter);                  // CODE/CPP (C, CPP, CS, JAVA, PY)
    r->key(pk::F3); r->key(pk::Enter);                                      // NEW > File
    r->key(pk::Enter);                                                      // v1.21.0: modello Ciao
    r->enter("HELLO");
    r->enter("");                                                           // nessuna password
    CHECK(screen<ProgramApp>(*r) == "edit" && fileExists("PICOCALC/CODE/CPP/HELLO.cpp"));
    {
        std::vector<std::uint8_t> data;
        CHECK(files::readAll(board::host::ramCard(), "PICOCALC/CODE/CPP/HELLO.cpp", data, 4096) == files::Status::Ok);
        const std::string text(data.begin(), data.end());
        CHECK(text.rfind("#include <iostream>", 0) == 0 && text.find("pcprog") == std::string::npos);   // nessuna riga aggiunta
    }
    r->key(pk::F1);                                                         // RUN
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done");
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "list");
    put("PICOCALC/CODE/CPP/ASK.cpp", "#include <iostream>\nint main() { int n; std::cin >> n; std::cout << n * 2; fx::setVar(\"B\", n); return 0; }\n");
    put("PICOCALC/CODE/CPP/BAD.cpp", "int main() {\n    return y;\n}\n");
    put("PICOCALC/CODE/CPP/LOOP.cpp", "int main() { while (true) { } }\n");
    r->key(pk::Esc); r->key(pk::Enter);                                     // fuori e dentro: l'elenco si aggiorna
    r->key(pk::Home); r->key(pk::Enter);                                    // ASK (primo in ordine)
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "input");
    r->enter("21");
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && r->ws().memory.recall('B') == 21);
    r->key(pk::Esc);
    r->key(pk::Home); r->key(pk::Down); r->key(pk::Enter);                  // BAD: errore con riga e cursore
    CHECK(r->error() && r->errorDetail().find("riga 2") != std::string::npos);
    r->closeError();
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);
    r->key(pk::End); r->key(pk::Enter);                                     // LOOP: AC = Break
    ticks(*r, 10);
    CHECK(screen<ProgramApp>(*r) == "run");
    r->key(pk::Break);
    CHECK(r->error() && r->errorTitle() == "Break");
    r->closeError();
    r->home();
    reboot(r);
    CHECK(r->ws().program.lastFile == "PICOCALC/CODE/CPP/LOOP.cpp");
}

void linkMode(std::unique_ptr<testrig::Rig>& r) {
    link::LoopPort dev, pc;
    link::connect(dev, pc);
    board::host::setSerialPort(&dev);
    std::uint32_t now = 0;
    r->type("e");
    CHECK(r->fw.apps().activeId() == AppId::Link && screen<LinkApp>(*r) == "main");
    // v1.31.0: TRANSMIT > MAIN > SELECT > ALL verso un PC con lo strumento della v1.17.0: nessuna
    // risposta a HELLO, poi il pacchetto con un file di memoria (Link v2 e' in link_v2_test).
    r->ws().strings[2] = "prova";
    r->key(pk::F1); r->key(pk::F1); r->key(pk::F1); r->key(pk::F2); r->key(pk::F6); r->key(pk::F1);
    CHECK(screen<LinkApp>(*r) == "transfer");
    link::Receiver rx(pc, [&now] { return now; });
    for (int k = 0; k < 4000 && rx.status() == link::Status::Running; ++k) { ticks(*r, 1, 20); now += 20; step::Budget b; (void)rx.step(b); }
    ticks(*r, 3);
    std::vector<link::Entry> got;
    CHECK(rx.status() == link::Status::Done && link::decodePackage(rx.package().data(), rx.package().size(), got) && got.size() == 1);
    std::vector<std::uint8_t> payload;
    mainmem::MemoryFile file;
    CHECK(got[0].path == "PICOCALC/MEM/LINK.pcmem" && files::decodeTypedFile(files::FileType::Memory, got[0].data, payload) == files::Status::Ok &&
          mainmem::decodeFile(payload.data(), payload.size(), file) && file.items.size() > 3);
    CHECK(r->ws().link.sent == 1 && screen<LinkApp>(*r) == "main");
    r->key(pk::Esc);                                                        // «Complete!»
    // RECEIVE: il PC invia uno script; il pacchetto resta in PICOCALC/LINK, APPLY scrive il file
    r->key(pk::F2);
    std::vector<link::Entry> es(1);
    es[0].path = "PICOCALC/PY/HI.py";
    const std::string script = "print('hi')\n";
    es[0].data.assign(script.begin(), script.end());
    link::Sender tx(pc, [&now] { return now; }, link::encodePackage(es), "DAL PC");
    for (int k = 0; k < 400 && tx.status() == link::Status::Running; ++k) { ticks(*r, 1, 20); now += 20; step::Budget b; (void)tx.step(b); }
    ticks(*r, 3);
    CHECK(tx.status() == link::Status::Done && screen<LinkApp>(*r) == "contents" && fileExists("PICOCALC/LINK/DALPC.pclink"));
    r->key(pk::F1);                                                         // APPLY
    CHECK(fileExists("PICOCALC/PY/HI.py") && r->ws().link.received == 1);
    // AC durante l'attesa
    r->key(pk::F2);
    r->key(pk::Break);
    CHECK(!r->error() && screen<LinkApp>(*r) == "main");                    // v1.31.0: non era cominciato niente
    r->home();
    board::host::setSerialPort(nullptr);
    r->type("e");
    r->key(pk::F2);
    CHECK(r->error() && r->errorTitle() == "USB Connect ERROR");
    r->closeError();
    r->home();
    reboot(r);
    CHECK(r->ws().link.sent == 1 && r->ws().link.received == 1);
}

// v1.19.0: il flusso di Geometry (Available) e' in geometry_flow_test.

// v1.30.0: Picture Plot e' Available; i casi per voce sono in picture_plot_flow_test. Qui
// il giro di base: lista delle immagini al primo ingresso, apertura, tre punti, record.
void picturePlot(std::unique_ptr<testrig::Rig>& r) {
    {
        std::vector<std::uint16_t> px(320 * 100, 0xFFFF);
        for (int x = 0; x < 320; ++x) px[50 * 320 + x] = 0x001F;
        pict::Image img;
        CHECK(pict::encode(px.data(), 320, 320, 100, img));
        const auto bytes = pict::serialize(img);
        (void)board::host::ramCard().makeDirs(files::PictFolder);
        CHECK(files::writeAtomic(board::host::ramCard(), "PICOCALC/PICT/PICT01.pcpict", bytes.data(), bytes.size()) == files::Status::Ok);
    }
    r->type("i");
    CHECK(r->fw.apps().activeId() == AppId::PicturePlot && screen<PicturePlotApp>(*r) == "files");
    r->key(pk::Enter);                                                      // [PICT]
    r->key(pk::Enter);                                                      // PICT01.pcpict
    CHECK(r->ws().pictplot.path == "PICOCALC/PICT/PICT01.pcpict" && screen<PicturePlotApp>(*r) == "main" && !r->error());
    r->key(pk::F8); r->key(pk::F2);                                         // OPTN > Plot
    CHECK(screen<PicturePlotApp>(*r) == "plot");
    for (int k = 0; k < 3; ++k) {
        for (int i = 0; i < 10; ++i) r->key(pk::Right);
        r->key(pk::Enter);
    }
    r->key(pk::Esc);
    CHECK(r->ws().pictplot.points.size() == 3 && screen<PicturePlotApp>(*r) == "main");
    r->home();
    reboot(r);
    CHECK(r->ws().pictplot.points.size() == 3 && r->ws().pictplot.path == "PICOCALC/PICT/PICT01.pcpict");
}

void python(std::unique_ptr<testrig::Rig>& r) {
    // v1.22.0: elenco di CODE/PY con F4 SHELL e F3 NEW (capitolo 17); i casi per voce in python_flow_test
    r->type("l");
    CHECK(r->fw.apps().activeId() == AppId::Python && screen<PythonApp>(*r) == "list");
    // PY-09: lo script ricevuto da Link in PICOCALC/PY (v1.17.0) si propone di convertirlo una volta
    r->key(pk::F1);                                                         // Si'
    CHECK(fileExists("PICOCALC/CODE/PY/HI.py") && r->ws().python.migrationOffered);
    r->key(pk::F4);                                                         // SHELL
    CHECK(screen<PythonApp>(*r) == "shell");
    r->enter("6*7");
    r->settle();
    r->enter("for i in range(2):");
    r->enter("  print(i)");
    r->enter("");
    r->settle();
    r->enter("while True:");
    r->enter("  pass");
    r->enter("");
    ticks(*r, 5);
    CHECK(screen<PythonApp>(*r) == "run");
    r->key(pk::Break);
    r->settle();
    const auto* app = dynamic_cast<const PythonApp*>(r->fw.apps().active());
    bool forty2 = false, interrupted = false;
    for (const auto& l : app->consoleLines()) { forty2 |= l == "42"; interrupted |= l.find("KeyboardInterrupt") != std::string::npos; }
    CHECK(screen<PythonApp>(*r) == "shell" && forty2 && interrupted);
    r->key(pk::Esc);                                                        // all'elenco
    r->key(pk::F3); r->enter("DEMO");                                       // NEW
    CHECK(screen<PythonApp>(*r) == "edit" && fileExists("PICOCALC/CODE/PY/DEMO.py"));
    r->key(pk::F2);                                                         // RUN
    r->settle();
    CHECK(screen<PythonApp>(*r) == "shell" && !r->error());
    r->home();
    CHECK(!py::Session::active());                                         // heap liberato uscendo
    reboot(r);
    CHECK(r->ws().python.lastScript == "DEMO.py");
}
#if FXAI_MODE_DISTRIBUTION
// v1.18.0: Distribution (Base): menu delle 24 funzioni, modulo, CALC in Ans,
// List in ListAns e Save Res, DRAW, AC sulle inverse in lista, stato dopo il riavvio.
void distribution(std::unique_ptr<testrig::Rig>& r) {
    r->type("o");
    CHECK(r->fw.apps().activeId() == AppId::Distribution && screen<DistributionApp>(*r) == "select");
    r->key(pk::F6);                                                         // v1.32.0: le 24 funzioni dietro PD/CD (EX-01)
    CHECK(screen<DistributionApp>(*r) == "functions");
    r->key(pk::Enter);                                                      // Normal C.D (iniziale)
    CHECK(screen<DistributionApp>(*r) == "form");
    r->key(pk::F1);                                                         // CALC
    r->settle();
    CHECK(screen<DistributionApp>(*r) == "results" && std::abs(r->ws().memory.answer() - 0.682689492137) < 1e-11);
    r->key(pk::F6);                                                         // DRAW
    CHECK(screen<DistributionApp>(*r) == "curve");
    r->key(pk::Esc); r->key(pk::Esc);
    CHECK(screen<DistributionApp>(*r) == "form");
    r->key(pk::F6);                                                         // DRAW dal modulo: calcola e disegna
    r->settle();
    CHECK(screen<DistributionApp>(*r) == "curve");
    r->key(pk::Esc); r->key(pk::Esc); r->key(pk::Esc);
    CHECK(screen<DistributionApp>(*r) == "functions");
    // Binomial P.D con Data List: risultati in ListAns e in List 3 (Save Res)
    r->ws().setList(0, {0, 1, 2, 3});
    for (int i = 0; i < 11; ++i) r->key(pk::Down);                          // Bpd (indice 12)
    r->key(pk::Enter);
    CHECK(r->ws().distribution.kind == 12);
    r->key(pk::Right);                                                      // Data: List (le scelte ciclano)
    CHECK(r->ws().distribution.listData);
    for (int i = 0; i < 4; ++i) r->key(pk::Down);                           // List, Numtrial, p, Save Res
    r->key(pk::Right); r->key(pk::Right); r->key(pk::Right);               // Save Res: List 3
    r->key(pk::F1);
    r->settle();
    CalcValue la;
    CHECK(!r->error() && screen<DistributionApp>(*r) == "results" && r->ws().collection(CollectionResolver::Memory::List, CollectionResolver::Answer, la) &&
          la.size() == 4 && std::abs(la.re[2] - calclib::binomialPD(2, 10, 0.5)) < 1e-15 && r->ws().lists[2].size() == 4);
    r->key(pk::Esc); r->key(pk::Esc);
    // Inverse Student-t con 999 aree in lista: step::Task interrotto con AC
    std::vector<double> areas(999);
    for (int i = 0; i < 999; ++i) areas[static_cast<std::size_t>(i)] = 0.001 + 0.998 * i / 998.0;
    r->ws().setList(0, areas);
    for (int i = 0; i < 7; ++i) r->key(pk::Up);                             // Invt (indice 5)
    r->key(pk::Enter);
    CHECK(r->ws().distribution.kind == 5);
    if (!r->ws().distribution.listData) r->key(pk::Right);
    r->key(pk::F1);
    CHECK(screen<DistributionApp>(*r) == "running");
    r->key(pk::Break);
    CHECK(r->error() && (r->errorTitle() + r->errorDetail()).find("Break") != std::string::npos);
    r->closeError();
    CHECK(screen<DistributionApp>(*r) == "form");
    // Lo stato resta dopo l'uscita e il riavvio (sezione 0x0117).
    r->home();
    reboot(r);
    CHECK(r->ws().distribution.kind == 5 && r->ws().distribution.listData && r->ws().distribution.hasResult);
    r->type("o");
    CHECK(screen<DistributionApp>(*r) == "select");
    r->home();
}
#endif
} // namespace

int main() {
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    auto r = std::make_unique<testrig::Rig>();
    spreadsheet(r);
    dynaGraph(r);
    recursion(r);
    conics(r);
    financial(r);
    program(r);
    linkMode(r);
    picturePlot(r);
    python(r);
#if FXAI_MODE_DISTRIBUTION
    distribution(r);
#endif
    CHECK(r->fw.apps().activeId() == AppId::MainMenu);
    return testutil::finish("base_flow_test");
}
