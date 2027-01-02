// v1.34.0: la fase B del CAS dai tasti, con il firmware vero (app_rig, solo Pimoroni Pico Plus
// 2 W): STUDY e STEPS, il grafico, il record v2, eActivity, Python, CATALOG, i collegamenti
// CA-61...CA-66 e, per ciascuna strada, il blocco in Examination.
#include "app_rig.hpp"
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_help.hpp"
#include "cas_verify.hpp"
#include "conic.hpp"
#include "eactivity.hpp"
#include "equation.hpp"
#include "exam_mode.hpp"
#include "features.hpp"
#include "file_store.hpp"
#include "geometry.hpp"
#include "math_engine.hpp"
#include "program.hpp"
#include "python_port.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;

#define SECTION(name) std::printf("- %s\n", name), std::fflush(stdout)
namespace {
using Rig = testrig::Rig;
using RS = cas::Result::State;
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc;
CasApp::Probe P(Rig& r) { auto* a = r.active<CasApp>(); return a ? a->probe(r.fw.apps().context()) : CasApp::Probe{}; }
cas::State& S(Rig& r) { return r.ws().cas; }
bool same(const std::string& a, const std::string& b) { if (a != b) std::fprintf(stderr, "  [%s] atteso [%s]\n", a.c_str(), b.c_str()); return a == b; }
std::string toast(Rig& r) { return r.fw.apps().context().toastText(); }
void ctrl(Rig& r, char c) {
    r.raw(testrig::press(pk::ModCtrl, 1));
    r.raw(testrig::press(static_cast<std::uint8_t>(c)));
    r.raw(testrig::press(pk::ModCtrl, 3));
}
void finish(Rig& r, int max = 20000) {
    for (int i = 0; i < max && P(r).running; ++i) { board::host::advance(5); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
    CHECK(!P(r).running);
    r.settle(20);
}
void put(Rig& r, const std::string& text) {
    NaturalEditor e;
    e.setExpression(text);
    r.fw.apps().context().clipboard = e.copyTree();
    ctrl(r, 'v');
}
void calc(Rig& r, const std::string& text) { put(r, text); r.key(EXE); finish(r); }
const cas::Entry& last(Rig& r) { static const cas::Entry none; return S(r).history.empty() ? none : S(r).history.back(); }
void fresh(Rig& r) {
    r.closeError();
    r.home();
    S(r) = cas::State{};
    r.ws().settings.angle = AngleMode::Radians;
    r.ws().settings.complex = ComplexMode::Real;
    r.type("p");
    r.settle(20);
    CHECK(r.fw.apps().activeId() == AppId::Cas && P(r).screen == "sheet");
}
const cas::Detail* detail(Rig& r, const std::string& title) {
    for (const auto& d : last(r).result.details) if (d.title.find(title) == 0) return &d;
    return nullptr;
}

void study(std::unique_ptr<Rig>& h) {
    SECTION("CA-54: STUDY dai tasti, voci, COPY, grafico, invio a Graph, record v2");
    Rig& r = *h;
    fresh(r);
    for (auto& f : r.ws().functions) f = GraphFunction{};
    calc(r, "x^3-3x");
    r.key(pk::F4); CHECK(P(r).menu); r.key(EXE); finish(r);                  // study(Ans)
    CHECK(P(r).screen == "detail" && P(r).items == static_cast<int>(last(r).result.details.size()) && P(r).items > 20 && P(r).focus == 0);
    CHECK(same(last(r).input, "study(Ans)") && detail(r, "Massimo relativo") && same(detail(r, "Massimo relativo")->text, "x=-1 and y=2"));
    CHECK(same(P(r).fkeys[0], "GRAPH") && same(P(r).fkeys[1], "COPY"));
    r.key(pk::Down); r.key(pk::F2); CHECK(toast(r) == "Niente da copiare in questa voce");      // Dominio: ogni x reale
    for (int i = 0; i < 3; ++i) r.key(pk::Down);
    r.key(pk::F2); CHECK(same(toast(r), "Copiato: CTRL V per incollare") && P(r).focus == 4);
    r.key(pk::End); CHECK(P(r).focus == P(r).items - 1); r.key(pk::Down); CHECK(P(r).focus == P(r).items - 1);
    r.key(pk::Home); CHECK(P(r).focus == 0);
    // grafico: il motore di Graph, senza toccare la V-Window dell'utente
    const ViewWindow before = r.ws().view;
    r.key(pk::F1); CHECK(P(r).screen == "plot");
    for (int i = 0; i < 400 && !P(r).drawn; ++i) { board::host::advance(5); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
    CHECK(P(r).drawn && r.ws().view == before);
    r.key(pk::F4); CHECK(P(r).caption.find("x=") != std::string::npos);
    r.key(pk::F1); r.key(pk::F2); r.key(pk::Left); r.key(pk::Up); r.key(pk::F3); CHECK(P(r).screen == "plot" && P(r).caption.empty());
    r.key(EXIT); CHECK(P(r).screen == "detail");
    r.key(EXIT); CHECK(P(r).screen == "sheet" && r.active<CasApp>());
    // dal foglio: F4 sulla riga scelta riapre lo studio
    r.key(pk::Up); r.key(pk::F4); CHECK(P(r).screen == "detail" && !P(r).menu);
    // invio alla prima riga Y libera: le altre restano com'erano
    r.ws().functions[0].expr = "7";
    r.key(pk::F1); r.key(pk::F6); r.settle(30);
    CHECK(r.fw.apps().activeId() == AppId::Graph && r.ws().functions[0].expr == "7" && same(r.ws().functions[1].expr, "x^3-3x") && r.ws().view == before);
    r.home();
    // record: versione 2 solo con le voci, 1 senza (la v1.33.0 la legge)
    const cas::State saved = S(r);
    std::vector<std::uint8_t> bytes;
    cas::encode(saved, bytes);
    cas::State copy;
    CHECK(cas::needsVersion2(saved) && bytes[0] == 2 && cas::decode(copy, bytes.data(), bytes.size()) && copy == saved);
    for (std::size_t n = 0; n < bytes.size(); n += 7) { cas::State x = copy; if (!cas::decode(x, bytes.data(), n)) CHECK(x == copy); }
    cas::State plain = saved;
    for (auto& e : plain.history) { e.result.details.clear(); e.result.plot = cas::Plot{}; }
    bytes.clear(); cas::encode(plain, bytes);
    CHECK(!cas::needsVersion2(plain) && bytes[0] == 1 && cas::decode(copy, bytes.data(), bytes.size()) && copy == plain);
    const auto file = files::encodeTypedFile(files::FileType::Cas, bytes);
    CHECK(file[4] == 1 && file[5] == 0);
    for (int i = 0; i < 400; ++i) { board::host::advance(100); if (r.fw.step()) r.fw.draw(board::graphics()); }
    h.reset(); h = std::make_unique<Rig>();
    CHECK(S(*h) == saved);
    fresh(*h);
    // una funzione che Graph non sa disegnare in una riga sola
    calc(*h, "study(piecewise(x<0,x^2,x))");
    if (h->error()) std::fprintf(stderr, "  %s %s\n", h->errorTitle().c_str(), h->errorDetail().c_str());
    h->key(pk::F1); CHECK(P(*h).screen == "plot"); h->key(pk::F6); CHECK(toast(*h).find("tratti") != std::string::npos);
    h->key(EXIT); h->key(EXIT);
    // v1.35.0: con un parametro chiede la variabile e mostra i casi; con due e' un errore
    calc(*h, "study(a x)"); CHECK(P(*h).menu && !h->error());
    h->key(pk::Down); h->key(EXE); finish(*h);
    CHECK(P(*h).screen == "detail" && last(*h).variable == "x" && last(*h).result.details.size() > 20 && last(*h).result.plot.function.empty());
    h->key(EXIT);
    calc(*h, "study(a x+b,x)"); CHECK(h->error()); h->closeError();
}
void steps(Rig& r) {
    SECTION("CA-53: STEPS dai tasti: ultima riga, riga scelta, Ans, rifiuto");
    fresh(r);
    calc(r, "x^2-5x+6"); calc(r, "factor(Ans)");
    r.key(pk::F4); r.key(pk::Down); r.key(EXE); finish(r);
    CHECK(P(r).screen == "detail" && same(last(r).input, "steps(factor((x^2-5x+6)))") && same(last(r).result.text, "(x-3)*(x-2)"));
    CHECK(P(r).items == 2 && detail(r, "Trinomio speciale") && same(P(r).fkeys[0], "") && same(P(r).fkeys[1], "COPY"));
    r.key(pk::Down); r.key(pk::F2); CHECK(same(toast(r), "Copiato: CTRL V per incollare"));
    r.key(EXIT); CHECK(P(r).screen == "sheet" && S(r).history.size() == 3);
    CHECK(same(S(r).memory.ans, "(x-3)*(x-2)"));                             // Ans e' il risultato, non i passaggi
    calc(r, "solve(sqrt(x+3)=x+1)");
    r.key(pk::Up); r.key(pk::F4); CHECK(P(r).menu); r.key(pk::Down); r.key(EXE); finish(r);
    CHECK(P(r).screen == "detail" && detail(r, "Verifica nell'equazione di partenza") && detail(r, "Verifica")->note.find("x=-2") != std::string::npos);
    r.key(EXIT);
    // una strada che non c'e': resta il risultato e lo dice, senza aprire la schermata
    calc(r, "steps(int(1/sqrt(x^2+4)))");
    CHECK(P(r).screen == "sheet" && last(r).result.state == RS::Value && last(r).result.details.empty() && last(r).result.notes.back().find("passaggi non trovati") == 0);
    calc(r, "steps((x-1)*(x+2)>0)");                                          // righe «A ⇔ B»
    CHECK(P(r).screen == "detail" && P(r).items == 4);
    for (int i = 0; i < 4; ++i) r.key(pk::Down);
    r.key(EXIT);
    calc(r, "steps(diff(x^2))"); r.key(EXIT);
    CHECK(same(last(r).result.text, "2*x"));
    // «x → f(x)» non ha passaggi
    calc(r, "x^2\xE2\x86\x92" "f(x)");
    r.key(pk::F4); r.key(pk::Down); r.key(EXE); CHECK(toast(r).find("STEPS") == 0);
}
void moreCommands(Rig& r) {
    SECTION("CA-51, CA-55...CA-57 dai menu: matrici, complessi, sistemi, equazioni differenziali");
    fresh(r);
    r.key(pk::F6); r.key(pk::F6);
    CHECK(same(P(r).fkeys[0], "OPEN") && same(P(r).fkeys[3], "MATRIX"));
    r.key(pk::F4); CHECK(P(r).menu); r.key(EXE);                              // modello 2x2
    r.type("1"); r.key(pk::Right); r.type("2"); r.key(pk::Right); r.type("3"); r.key(pk::Right); r.type("a"); r.key(pk::Right);
    r.key(EXE); finish(r);
    CHECK(last(r).result.state == RS::Value && same(last(r).result.text, "[[1,2][3,a]]"));
    r.key(pk::F4); r.key(pk::Down); r.key(pk::Down); r.key(EXE); finish(r);   // det(Ans)
    CHECK(same(last(r).input, "det(Ans)") && same(last(r).result.text, "a-6"));
    r.key(pk::F4); for (int i = 0; i < 8; ++i) r.key(pk::Down); r.key(EXE); finish(r);
    CHECK(r.error()); r.closeError();                                        // polar(a-6): serve un numero
    calc(r, "croots(1,3)"); CHECK(last(r).result.text.find("sqrt(3)") != std::string::npos);
    calc(r, "system(x+y=5,x*y=6)"); CHECK(same(last(r).result.text, "x=2 and y=3 or x=3 and y=2"));
    r.type("dsolve(y'=2y,0,3)"); r.key(EXE); finish(r);                      // l'apostrofo dalla tastiera
    CHECK(!r.error() && same(last(r).result.text, "y=3*e^(2*x)"));
    calc(r, "[[1,2][3,4]]\xE2\x86\x92" "M"); CHECK(S(r).memory.find("M") && same(S(r).memory.find("M")->text, "[[1,2][3,4]]"));
    calc(r, "M^2"); CHECK(same(last(r).result.text, "[[7,10][15,22]]"));
    // COPY: la matrice si incolla in Run-Matrix com'e'
    while (P(r).fkeys[1] != "COPY") r.key(pk::F6);
    r.key(pk::F2); CHECK(!P(r).menu && same(toast(r), "Copiato: CTRL V per incollare"));
    r.home(); r.fw.apps().open(AppId::RunMatrix); r.settle(20);
    ctrl(r, 'v'); r.key(EXE); r.settle(50);
    CHECK(!r.error() && r.ws().matrices.matAns.rows == 2 && r.ws().matrices.matAns.cols == 2);
    r.home();
}
// v1.35.0 (CA-96): i menu MULTI e SERIES della quarta pagina e la coda di MATRIX
void universityMenus(Rig& r) {
    SECTION("CA-96: MULTI, SERIES, MATRIX e la striscia");
    fresh(r);
    const auto page = [&](int n) { while (P(r).fkeys[0] != (n == 3 ? "OPEN" : "TABLE")) r.key(pk::F6); };
    const auto pick = [&](std::uint8_t f, int down) { r.key(f); CHECK(P(r).menu); for (int i = 0; i < down; ++i) r.key(pk::Down); r.key(EXE); finish(r); };
    calc(r, "x^2*y"); page(4);
    CHECK(same(P(r).fkeys[3], "MULTI") && same(P(r).fkeys[4], "SERIES"));
    pick(pk::F4, 0); CHECK(same(last(r).input, "gradient(Ans)") && same(last(r).result.text, "[[2*x*y,x^2]]"));
    calc(r, "x^3+y^3-3x*y"); page(4); pick(pk::F4, 7);
    CHECK(same(last(r).input, "critical(Ans)") && last(r).result.text.find("x=1 and y=1") != std::string::npos && last(r).result.details.size() == 2 && P(r).screen == "detail"); r.key(EXIT);
    calc(r, "1/k^2"); page(4); pick(pk::F5, 0); CHECK(same(last(r).input, "converge(Ans)") && same(last(r).result.message, "La serie converge assolutamente"));
    calc(r, "sin(t)"); page(4); pick(pk::F5, 4); CHECK(same(last(r).result.text, "1/(s^2+1)"));
    pick(pk::F5, 5); CHECK(same(last(r).result.text, "sin(t)"));
    calc(r, "[[2,1][1,2]]"); page(3); pick(pk::F4, 10); CHECK(same(last(r).input, "rref(Ans)") && same(last(r).result.text, "[[1,0][0,1]]"));
    calc(r, "[[2,1][1,2]]"); page(3); pick(pk::F4, 14); CHECK(same(last(r).input, "eigenvec(Ans)") && last(r).result.state == RS::Value && !last(r).result.details.empty()); r.key(EXIT);
    page(4); r.key(pk::F4); for (int i = 0; i < 9; ++i) r.key(pk::Down); r.key(EXE);        // int2 non e' diretto: si scrive con Ans
    CHECK(P(r).input.find("int2(") == 0);
    r.key(pk::Break); CHECK(P(r).input.empty());
    calc(r, "steps(lapsolve(y''+y=0,0,1))"); CHECK(P(r).screen == "detail" && same(last(r).result.text, "y=sin(x)") && last(r).result.details.size() > 4);
    for (int i = 0; i < 5; ++i) r.key(pk::Down);
    r.key(EXIT);
    // la sessione si salva e si riapre com'era
    auto back = std::make_unique<Workspace>();
    const auto rec = serializeWorkspace(r.ws());
    CHECK(!rec.empty() && deserializeWorkspace(rec.data(), rec.size(), *back) && back->cas == S(r));
}
// CA-58: la striscia tiene un foglio suo; quello della modalita' non cambia
void strip(Rig& r) {
    SECTION("CA-58: striscia CAS di eActivity, documenti della v1.33.0");
    fresh(r);
    calc(r, "7*6");
    const cas::State menu = S(r);
    r.home();
    auto& ctx = r.fw.apps().context();
    CHECK(static_cast<int>(eact::StripKind::Cas) == 25 && eact::stripAvailable(eact::StripKind::Cas) && std::string(eact::stripInfo(eact::StripKind::Cas).name) == "CAS");
    auto& ram = board::host::ramCard();
    (void)ram.makeDirs("PICOCALC/EACT");
    (void)ram.remove("PICOCALC/EACT/CASDOC.pceact");
    r.type("3"); r.key(pk::F2); r.enter("CASDOC"); r.settle();
    CHECK(r.active<EActivityApp>() && r.active<EActivityApp>()->documentOpen());
    r.key(pk::F2);
    for (int k = 0; k < static_cast<int>(eact::StripKind::Cas); ++k) r.key(pk::Down);
    r.key(EXE); r.key(EXE); r.settle();
    if (!r.active<CasApp>()) { r.key(EXE); r.settle(); }
    CHECK(ctx.inStrip(AppId::Cas) && S(r) == cas::State{} && cas::Engine::isOpen());      // un foglio vuoto
    calc(r, "factor(x^2-4)"); calc(r, "steps(diff(x^3))"); r.key(EXIT);
    CHECK(S(r).history.size() == 2);
    calc(r, "diverg({x^2,y,z})"); CHECK(same(last(r).result.text, "2*x+2"));         // v1.35.0, anche dalla striscia
    // da una striscia i collegamenti che scrivono altrove non partono
    const auto lines = r.ws().functions;
    calc(r, "x+1"); r.key(pk::F6); r.key(pk::F3); CHECK(ctx.inStrip(AppId::Cas) && toast(r).find("Non da una striscia") == 0);
    r.key(pk::F6); r.key(pk::F6); r.key(pk::F1); CHECK(ctx.inStrip(AppId::Cas) && toast(r).find("Non da una striscia") == 0);
    calc(r, "[[1,2][3,4]]"); r.key(pk::F2); CHECK(!P(r).menu && toast(r).find("Non da una striscia") == 0);
    ctx.openCas("x", false); CHECK(ctx.inStrip(AppId::Cas) && toast(r).find("CAS: non da una striscia") == 0);
    CHECK(r.ws().functions[0].expr == lines[0].expr && r.ws().functions[1].expr == lines[1].expr);
    const cas::State inside = S(r);
    r.key(EXIT); r.settle();                                                  // EXIT dal foglio: al documento
    CHECK(r.active<EActivityApp>() != nullptr && S(r) == menu && !cas::Engine::isOpen());
    r.key(pk::F1); r.key(pk::F1); r.settle();                                 // FILE > SAVE
    CHECK(!r.error());
    r.key(EXIT); r.settle(); r.key(EXE); r.settle();                          // riaperto dal file
    CHECK(r.active<EActivityApp>() && r.active<EActivityApp>()->documentOpen());
    for (int k = 0; k < 4 && !r.active<CasApp>(); ++k) { r.key(EXE); r.settle(); if (!r.active<CasApp>()) r.key(pk::Down); }
    CHECK(ctx.inStrip(AppId::Cas) && S(r) == inside);
    r.home();
    CHECK(r.active<EActivityApp>() != nullptr && S(r) == menu);
    r.key(EXIT); r.settle(); r.closeError(); r.home();
    CHECK(S(r) == menu);
    // un documento con tutte le strisce della v1.33.0: uguale, riga per riga
#include "fixtures/eactivity_v1_33_0.inc"
    std::vector<std::uint8_t> payload;
    CHECK(files::decodeTypedFile(files::FileType::EActivity, std::vector<std::uint8_t>(std::begin(kEactivityV1330), std::end(kEactivityV1330)), payload) == files::Status::Ok);
    eact::Document d;
    CHECK(eact::decode(payload.data(), payload.size(), d) && d.lines.size() == 25 && eact::encode(d) == payload);
    int opened = 0;
    for (const auto& l : d.lines) {
        if (l.kind != eact::LineKind::Strip || l.data.empty()) continue;
        auto ws = std::make_unique<Workspace>();
        // v1.36.0 (R-16): le strisce di Statistics scrivono anche StatGraph e SET; i dati vecchi restano gli stessi
        const auto kind = static_cast<eact::StripKind>(l.strip);
        const bool statistics = kind == eact::StripKind::StatGraph || kind == eact::StripKind::ListEditor;
        CHECK(decodeParts(*ws, l.data.data(), l.data.size()) && encodeParts(*ws, statistics ? std::vector<std::uint8_t>{part::Lists} : eact::stripParts(kind)) == l.data);
        if (statistics) { const auto now = encodeParts(*ws, eact::stripParts(kind)); CHECK(now.size() > l.data.size() && decodeParts(*ws, now.data(), now.size())); }
        ++opened;
    }
    CHECK(opened == 22);
    // e il record con il foglio del CAS
    auto old = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(kRecordV1330, sizeof kRecordV1330, *old) && old->cas.history.size() == 1 && same(old->cas.history[0].result.text, "(x-1)*(x+1)") && old->cas.memory.find("f") && !old->cas.showConstant && old->cas.file == "prova");
}

// Il foglio della v1.34.0 (calcolato da quella versione): ogni riga com'era, anche le due che oggi
// darebbero un altro risultato, e gli stessi byte quando si salva.
void oldSheet(Rig& r) {
#include "fixtures/cas_v1_34_0.inc"
    SECTION("CA-96: il foglio e il .pccas della v1.34.0 si aprono uguali");
    cas::State s;
    CHECK(cas::decode(s, kCasSectionV1340, sizeof kCasSectionV1340));
    const std::size_t rows = sizeof kCasRowsV1340 / sizeof kCasRowsV1340[0];
    CHECK(s.history.size() == rows && s.file == "scuola" && s.memory.definitions.size() == 3 && same(s.memory.ans, "x=2 and y=3 or x=3 and y=2"));
    for (std::size_t i = 0; i < rows && i < s.history.size(); ++i) CHECK(same(s.history[i].input, kCasRowsV1340[i][0]) && same(s.history[i].result.text, kCasRowsV1340[i][1]) && same(s.history[i].result.message, kCasRowsV1340[i][2]));
    CHECK(s.history[7].result.details.size() > 15 && !s.history[7].result.plot.function.empty() && s.history[8].result.details.size() > 2);
    std::vector<std::uint8_t> again;
    cas::encode(s, again);
    CHECK(again.size() == sizeof kCasSectionV1340 && std::equal(again.begin(), again.end(), kCasSectionV1340));
    auto old = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(kCasRecordV1340, sizeof kCasRecordV1340, *old) && old->cas == s);
    // nella modalita': si vede, si studia di nuovo, e niente cambia senza EXE
    fresh(r); r.home(); S(r) = s; r.type("p"); r.settle(20);
    CHECK(P(r).screen == "sheet" && S(r) == s);
    calc(r, "f(3)+a"); CHECK(same(last(r).result.text, "15"));
    r.home();
}

// ---- Python e Program: gli script veri, con l'orologio del test
std::string python(const std::string& source, int breakAfter = -1) {
    std::uint32_t now = 0;
    py::Session s([&now] { return now; }, nullptr);
    s.runScript(source, "main.py");
    for (int k = 0; k < 400000 && s.running(); ++k) {
        step::Clock clock = [&now] { return now; };
        step::Budget b(3000, 20, &clock);
        if (k == breakAfter) s.interrupt();
        (void)s.step(b);
        now += 25;
    }
    std::string out;
    for (const auto& l : s.console()) out += l + "\n";
    return out;
}
void pythonModule() {
    SECTION("CA-59: modulo cas di Python");
    CHECK(same(python("import cas\nprint(cas.factor('x^4-5x^2+4'))\nprint(cas.solve('sqrt(x+3)=x+1','x'))\nprint(cas.notes())\n"), "(x-2)*(x-1)*(x+1)*(x+2)\nx=1\n['scartata x=-2']\n\n"));
    CHECK(same(python("import cas\nprint(cas.solutions('x^2=2'), cas.solutions('x^2=-1'))\nprint(round(cas.value('sqrt(2)'),6), cas.integrate('x*e^x'))\n"), "['-sqrt(2)', 'sqrt(2)'] []\n1.414214 (x-1)*e^x\n\n"));
    CHECK(same(python("import cas\nprint(cas.det([[1,2],[3,4]]), cas.inverse([['a',1],[1,'a']]))\nprint(cas.eval('2^100'))\nprint(cas.subst('x^2+1','x=-3'))\n"), "-2 [[a/(a^2-1),-1/(a^2-1)][-1/(a^2-1),a/(a^2-1)]]\n1267650600228229401496703205376\n10\n\n"));
    CHECK(same(python("import cas\nfor r in cas.steps('diff(x^3)'):\n    print(r[1])\nprint(len(cas.study('x^2-1'))>15)\n"), "diff(x^3,x)\n3*x^2\nTrue\n\n"));
    CHECK(same(python("import cas\ntry:\n    cas.integrate('1/x','x',-1,1)\nexcept cas.CasError as e:\n    print(e)\ntry:\n    cas.eval('2+*3')\nexcept cas.CasError as e:\n    print(str(e)[:12])\n"), "L'integrale diverge\nSyntax ERROR\n\n"));
    CHECK(same(python("import cas\ncas.complex_mode()\nprint(cas.solve('x^2=-1','x'), cas.value('(1+i)^2'))\n"), "x=i or x=-i 2j\n\n"));
    CHECK(!cas::Engine::isOpen());                                            // il motore si chiude con la sessione
    // AC durante un calcolo lungo: KeyboardInterrupt, e lo script seguente funziona
    const std::string stopped = python("import cas\nprint('via')\ncas.eval('int(sin(x)^20*cos(x)^14)')\nprint('no')\n", 12);
    CHECK(stopped.find("via") != std::string::npos && stopped.find("KeyboardInterrupt") != std::string::npos && stopped.find("no\n") == std::string::npos);
    CHECK(same(python("import cas\nprint(cas.expand('(x+1)^2'))\n"), "x^2+2*x+1\n\n"));
    // ogni comando del CATALOG c'e' anche qui (int si chiama integrate, steps e study danno liste)
    std::size_t n = 0;
    const cas::HelpItem* list = cas::helpItems(n);
    std::string all = "import cas\n";
    for (std::size_t i = 0; i < n; ++i) all += "cas." + std::string(!std::strcmp(list[i].name, "int") ? "integrate" : list[i].name) + "\n";
    CHECK(same(python(all + "print('tutti')\n"), "tutti\n\n"));
    // v1.35.0
    CHECK(same(python("import cas\nprint(cas.rref([[1,2],[3,4]]), cas.dot([1,2,3],[4,5,6]), cas.cross([1,0,0],[0,1,0]))\nprint(cas.gradient('x^2*y'), cas.int2('x*y','y',0,'x','x',0,1))\nprint(cas.laplace('sin(t)'), cas.ilaplace('1/(s^2+1)'))\nprint(cas.converge('(-1)^k/k'), len(cas.notes())>0)\n"),
               "[[1,0][0,1]] 32 [[0,0,1]]\n[[2*x*y,x^2]] 1/8\n1/(s^2+1) sin(t)\nLa serie converge, ma non assolutamente True\n\n"));
    CHECK(same(python("import cas\nprint(cas.dsolve(\"y'+y=x*y^2\"), cas.notes())\nprint(cas.system('x+y+z=6','x*y*z=6','x+y=3'))\nprint(cas.sum('x^k/k','k',1,'\xE2\x88\x9E'))\nprint(len(cas.steps('laplace(t*sin(t))'))>2)\ntry:\n    cas.eval('laplce(x)')\nexcept cas.CasError as e:\n    print(e)\n"),
               "y=1/(C_1*e^x+x+1) ['1\\xb0 ordine di Bernoulli', 'anche y=0', 'C_1 costante qualsiasi']\nx=1 and y=2 and z=3 or x=2 and y=1 and z=3\n-ln(1-x)\nTrue\nSyntax ERROR: laplce( sconosciuto: forse laplace(\n\n"));
}
std::string program(Rig& r, const std::string& source, prog::Dialect d) {
    prog::WorkspaceHost host{r.ws()};
    try {
        prog::Machine m(prog::compile(source, d), host);
        m.runToEnd(20000000);
        return host.output;
    } catch (const std::exception& e) { return host.output + "ERR " + e.what(); }
}
void programs(Rig& r) {
    SECTION("CA-66: funzioni CAS nella libreria fx per C, C++, C# e Java");
    r.home();
    r.ws().settings.angle = AngleMode::Radians; setAngleMode(AngleMode::Radians);
    CHECK(same(program(r, "int main() { printf(\"%s|\", fx_cas(\"factor(x^2-1)\")); printf(\"%.4f\", fx_cas_value(\"int(x^2,x,0,1)\")); return 0; }", prog::Dialect::C), "(x-1)*(x+1)|0.3333"));
    CHECK(same(program(r, "#include <iostream>\n#include <string>\n#include <fx>\nint main() { std::string s = fx::cas(\"solve(sqrt(x+3)=x+1)\"); std::cout << s << \"|\" << fx::casNotes(); }", prog::Dialect::Cpp), "x=1|scartata x=-2"));
    CHECK(same(program(r, "class P { static void Main() { Console.Write(Fx.Cas(\"diff(x^3)\") + \"|\" + Fx.CasValue(\"sqrt(16)\")); } }", prog::Dialect::CSharp), "3*x^2|4"));
    CHECK(same(program(r, "public class Main { public static void main(String[] a) { System.out.print(Fx.cas(\"limit(sin(x)/x,x,0)\") + \"|\" + Fx.casValue(\"2^10\")); } }", prog::Dialect::Java), "1|1024.0"));
    CHECK(same(program(r, "int main() { printf(\"%s|\", fx_cas(\"laplace(sin(t))\")); printf(\"%s|\", fx_cas(\"converge(1/k^2)\")); printf(\"%.3f\", fx_cas_value(\"norm({3,4})\")); return 0; }", prog::Dialect::C), "1/(s^2+1)|La serie converge assolutamente|5.000"));
    // gli errori del CAS sono errori del programma, con il loro testo
    CHECK(program(r, "int main() { printf(\"%s\", fx_cas(\"int(1/x,x,-1,1)\")); return 0; }", prog::Dialect::C).find("L'integrale diverge") != std::string::npos);
    CHECK(program(r, "int main() { printf(\"%s\", fx_cas(\"2+*3\")); return 0; }", prog::Dialect::C).find("Syntax ERROR") != std::string::npos);
    CHECK(program(r, "int main() { printf(\"%f\", fx_cas_value(\"x+1\")); return 0; }", prog::Dialect::C).find("non \xC3\xA8 un numero") != std::string::npos);
    CHECK(!cas::Engine::isOpen());
}
void catalog(Rig& r) {
    SECTION("CA-60: CATALOG con l'aiuto e l'esempio");
    fresh(r);
    r.type("x+1");
    r.key(pk::F6); r.key(pk::F6); r.key(pk::F5);
    CHECK(P(r).screen == "catalog" && same(P(r).fkeys[0], "INSERT") && same(P(r).fkeys[1], "EXAMPLE") && P(r).focus == 0);
    r.type("f"); CHECK(std::string(cas::helpItems(*std::make_unique<std::size_t>())[P(r).focus].name) == "factor");
    r.key(pk::F2); finish(r);                                                // l'esempio: la riga che si scriveva resta
    CHECK(P(r).screen == "sheet" && same(last(r).input, "factor(x^4-5x^2+4)") && last(r).result.state == RS::Value);
    r.key(pk::F6); r.key(pk::F6); r.key(pk::F5); CHECK(P(r).screen == "catalog"); r.key(pk::Down); r.key(EXIT); CHECK(P(r).screen == "sheet");
    r.key(pk::F7); r.type("4");
    CHECK(P(r).screen == "catalog");
    r.type("t"); r.key(pk::Down); r.key(EXE); CHECK(P(r).screen == "sheet" && P(r).input.find("taylor(") != std::string::npos);     // prima c'e' tangent (v1.35.0)
}
// ---- collegamenti
void optn(Rig& r, char choice) { r.key(pk::F8); r.type(std::string(1, choice)); r.settle(20); }
bool inCas(Rig& r) { return r.fw.apps().activeId() == AppId::Cas && r.active<CasApp>() != nullptr; }
// il testo dell'editor (che scrive le parentesi dei modelli) e quello atteso, letti dal CAS
bool typed(Rig& r, const std::string& want) {
    const std::string got = P(r).input;
    try { return same(cas::linear(cas::parse(got)), cas::linear(cas::parse(want))); } catch (const std::exception&) { return same(got, want); }
}
void clearCas(Rig& r) { r.closeError(); r.home(); S(r) = cas::State{}; r.ws().settings.angle = AngleMode::Radians; setAngleMode(AngleMode::Radians); r.ws().settings.complex = ComplexMode::Real; r.ws().memory.clearAll(); }
void fromGraph(Rig& r) {
    SECTION("CA-61: Graph -> CAS, anche per STUDY; EXIT torna alla riga");
    clearCas(r);
    for (auto& f : r.ws().functions) f = GraphFunction{};
    r.ws().functions[0].expr = "x^2-1";
    r.ws().functions[1].expr = "A x^2+B x,[-1,2]";
    r.ws().functions[2].type = GraphType::Polar; r.ws().functions[2].expr = "2cos(theta)";
    r.ws().functions[3].type = GraphType::YGreater; r.ws().functions[3].expr = "x^2";
    r.ws().functions[4].type = GraphType::Param; r.ws().functions[4].expr = "cos(t)"; r.ws().functions[4].expr2 = "sin(t)";
    r.ws().functions[5].type = GraphType::X; r.ws().functions[5].expr = "y^2+1";
    r.ws().functions[6].expr = "@Y1+1";
    exact::Value third = exact::Value::fromRational({1, 3});
    r.ws().memory.store('A', 2); r.ws().memory.storeExact('B', 1.0 / 3, third, false);
    const auto lines = r.ws().functions;
    r.type("5"); r.settle(20);
    CHECK(r.fw.apps().activeId() == AppId::Graph);
    optn(r, '5'); CHECK(inCas(r) && typed(r, "x^2-1") && S(r).history.empty());
    r.key(EXE); finish(r); CHECK(same(last(r).result.text, "x^2-1"));
    r.key(EXIT); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::Graph && !cas::Engine::isOpen());
    r.key(pk::Down); optn(r, '5');                                            // le memorie A-Z con il loro valore, dichiarate
    CHECK(inCas(r) && typed(r, "2x^2+x/3") && same(toast(r), "A=2, B=1/3"));
    r.key(EXIT); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::Graph);
    r.key(pk::Up); r.key(pk::Up); r.key(pk::Down);
    optn(r, '6'); finish(r);                                                  // STUDY: gia' calcolato
    CHECK(inCas(r) && last(r).result.details.size() > 15 && !last(r).result.plot.function.empty() && P(r).screen == "detail");
    r.key(EXIT); CHECK(P(r).screen == "sheet"); r.key(EXIT); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::Graph);
    // le altre righe: polare, disequazione, X=; Param e i nomi che il CAS non ha danno un messaggio
    struct { int row; const char* input; const char* message; } const rows[] = {{2, "2cos(theta)", ""}, {3, "y>x^2", ""}, {4, "", "parametriche"}, {6, "y^2+1", ""}, {7, "", "il CAS"}};
    for (const auto& c : rows) {
        r.home(); r.type("5"); r.settle(20);
        r.key(pk::Home); for (int k = 0; k < c.row; ++k) r.key(pk::Down);
        optn(r, '5');
        if (*c.input) CHECK(inCas(r) && typed(r, c.input));
        else CHECK(!inCas(r) && toast(r).find(c.message) != std::string::npos);
        if (inCas(r) && c.row == 2) { r.key(EXE); finish(r); CHECK(last(r).result.state == RS::Value); }
    }
    r.home(); r.type("5"); r.settle(20); r.key(pk::Home); r.key(pk::Down); r.key(pk::Down); optn(r, '6');
    CHECK(!inCas(r) && toast(r).find("STUDY") == 0);
    r.home();
    CHECK(r.ws().functions.size() == lines.size() && r.ws().functions[1].expr == lines[1].expr && r.ws().functions[6].expr == lines[6].expr);
    // un angolo in gradi: la stessa unita' da tutte e due le parti
    r.ws().functions[0].expr = "sin(x)"; r.ws().settings.angle = AngleMode::Degrees; r.ws().apply();
    r.type("5"); r.settle(20); r.key(pk::Home); optn(r, '5'); CHECK(inCas(r) && typed(r, "sin(x)"));
    calc(r, "=1/2"); CHECK(last(r).result.state != RS::Empty);
    r.home(); r.ws().settings.angle = AngleMode::Radians; r.ws().apply();
}
void fromEquation(Rig& r) {
    SECTION("CA-62: Equation -> CAS, con i passaggi");
    clearCas(r);
    auto& e = r.ws().equation;
    e = EquationState{};
    const auto number = [&](const char* t) { return eq::evaluateNumber(t, r.ws().evalContext()); };
    // SIML: x+y=5, 2x-y=1/2
    const char* const sim[2][3] = {{"1", "1", "5"}, {"2", "-1", "1/2"}};
    e.unknowns = 2;
    for (std::size_t i = 0; i < 2; ++i) for (std::size_t k = 0; k < 3; ++k) e.sim(i, k) = number(sim[i][k]);
    r.type("a"); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::Equation);
    r.key(pk::F1); r.key(pk::F1);
    optn(r, '1'); CHECK(inCas(r) && typed(r, "system(x+y=5,2x-y=1/2,x,y)"));
    r.key(EXE); finish(r); CHECK(same(last(r).result.text, "x=11/6 and y=19/6"));
    r.key(EXIT); r.settle(20);
    CHECK(r.active<EquationApp>() && r.active<EquationApp>()->screen() == EquationApp::Screen::Coefficients && r.active<EquationApp>()->mode() == EquationApp::Mode::Simultaneous);
    r.key(pk::F1); CHECK(r.active<EquationApp>()->screen() == EquationApp::Screen::Solutions);   // dalle soluzioni, con i passaggi
    optn(r, '2'); finish(r);
    CHECK(inCas(r) && last(r).result.details.size() > 2 && same(last(r).result.text, "x=11/6 and y=19/6") && P(r).screen == "detail");
    r.key(EXIT); r.key(EXIT); r.settle(20); CHECK(r.active<EquationApp>() && r.active<EquationApp>()->screen() == EquationApp::Screen::Solutions);
    // POLY e disequazione
    r.home(); e.degree = 2;
    const char* const poly[] = {"1", "-5", "6"};
    for (std::size_t i = 0; i < 3; ++i) { e.polynomial[i] = number(poly[i]); e.inequality[i] = number(poly[i]); }
    r.type("a"); r.key(pk::F2); r.key(pk::F1); optn(r, '1');
    CHECK(inCas(r) && typed(r, "solve(x^2-5x+6=0,x)"));
    r.key(EXIT); r.settle(20); optn(r, '2'); finish(r);
    CHECK(same(last(r).result.text, "x=2 or x=3") && last(r).result.details.size() > 2);
    r.home(); e.ineqDegree = 2; e.ineqRelation = 3;
    r.type("a"); r.key(pk::F4); r.key(pk::F2); optn(r, '2'); finish(r);
    CHECK(same(last(r).input, "steps(solve(x^2-5x+6\xE2\x89\xA4" "0,x))") && same(last(r).result.text, "2\xE2\x89\xA4x and x\xE2\x89\xA4" "3"));
    r.home(); e.polynomial[0] = eq::Number{}; r.type("a"); r.key(pk::F2); r.key(pk::F1); optn(r, '1');
    CHECK(!inCas(r) && r.error()); r.closeError();                             // a=0: lo stesso errore di Equation
    // SOLVER: la variabile della riga, le altre con il loro valore
    r.home(); e.solverExpr = "H=1/2*G*T^2"; e.solverVariable = 'T';
    r.ws().memory.store('H', 20); r.ws().memory.store('G', 10);
    r.type("a"); r.key(pk::F3); optn(r, '1');
    CHECK(inCas(r) && typed(r, "solve(20=5t^2,t)") && toast(r).find("G=10") != std::string::npos);
    r.key(EXE); finish(r); CHECK(same(last(r).result.text, "t=-2 or t=2"));
    r.key(EXIT); r.settle(20); CHECK(r.active<EquationApp>() && r.active<EquationApp>()->screen() == EquationApp::Screen::SolverTable && e.solverExpr == "H=1/2*G*T^2");
    r.home(); e.solverExpr.clear(); r.type("a"); r.key(pk::F3); r.key(EXIT); r.home();
}
void toTable(Rig& r) {
    SECTION("CA-63: CAS -> Table, solo in una riga Y libera");
    fresh(r);
    for (auto& f : r.ws().functions) f = GraphFunction{};
    r.ws().functions[0].expr = "5";
    calc(r, "diff(x^3,x)");
    r.key(pk::F6); r.key(pk::F6); r.key(pk::F6); CHECK(same(P(r).fkeys[0], "TABLE"));
    r.key(pk::F1); r.settle(50);
    CHECK(r.fw.apps().activeId() == AppId::Table && !r.error() && r.ws().functions[0].expr == "5" && same(r.ws().functions[1].expr, "3x^2") && r.ws().functions[1].selected);
    for (auto& f : r.ws().functions) if (f.empty()) f.expr = "1";
    r.home(); r.type("p"); r.settle(20); r.key(pk::F6); r.key(pk::F6); r.key(pk::F6); r.key(pk::F1);
    CHECK(inCas(r) && toast(r).find("Nessuna riga Y libera") == 0 && r.ws().functions[2].expr == "1");
    calc(r, "solve(x^2=4)"); r.key(pk::F1); CHECK(inCas(r) && toast(r).find("TABLE") == 0);
    for (auto& f : r.ws().functions) f = GraphFunction{};
    r.home();
}
void matrices(Rig& r) {
    SECTION("CA-64: matrici Mat A-Z, solo numeriche e con conferma");
    fresh(r);
    auto& mat = r.ws().matrices.mat;
    for (auto& m : mat) m = CalcValue{};
    r.key(pk::F6); r.key(pk::F6); r.key(pk::F6);
    r.key(pk::F3); CHECK(toast(r).find("Nessuna matrice") == 0);
    calc(r, "inverse([[1,2][3,4]])");
    r.key(pk::F2); CHECK(P(r).menu); r.key(EXE);                              // Mat A
    CHECK(mat[0].rows == 2 && mat[0].re[2] == 1.5 && mat[0].hasExact() && toast(r).find("Mat A") == 0);
    calc(r, "transpose([[1,2,3][4,5,6]])");
    r.key(pk::F2); r.key(EXE); CHECK(P(r).confirm && mat[0].rows == 2);        // gia' usata: conferma
    r.key(pk::F6); CHECK(mat[0].rows == 2 && mat[0].re[2] == 1.5);             // No
    r.key(pk::F2); r.key(EXE); r.key(pk::F1); CHECK(mat[0].rows == 3 && mat[0].cols == 2 && mat[0].re[1] == 4);
    calc(r, "[[a,1][1,a]]"); r.key(pk::F2); CHECK(!P(r).menu && toast(r).find("la matrice contiene a") == 0);
    calc(r, "x+1"); r.key(pk::F2); CHECK(!P(r).menu && toast(r).find("matrice") != std::string::npos);
    // e indietro, con le forme esatte
    r.home(); r.fw.apps().open(AppId::RunMatrix); r.settle(20);
    put(r, "[[1/3,sqrt(2)][pi,-4]]"); r.key(EXE); r.settle(50);
    mat[2] = r.ws().matrices.matAns;
    CHECK(!r.error() && mat[2].rows == 2);
    r.home(); r.type("p"); r.settle(20); r.key(pk::F6); r.key(pk::F6); r.key(pk::F6);
    r.key(pk::F3); CHECK(P(r).menu); r.key(pk::Down); r.key(EXE);
    CHECK(typed(r, "[[1/3,sqrt(2)][pi,-4]]"));
    r.key(EXE); finish(r); CHECK(same(last(r).result.text, "[[1/3,sqrt(2)][pi,-4]]"));
    r.key(pk::F2); r.type("4"); CHECK(mat[3].rows == 2 && mat[3].hasExact() && mat[3].re == mat[2].re);
    r.home();
}
void curves(Rig& r) {
    SECTION("CA-65: Conic Graphs e Geometry -> CAS");
    clearCas(r);
    auto& c = r.ws().conic;
    conic::reset(c);
    int opened = 0;
    for (std::uint8_t kind = 0; kind < conic::KindCount; ++kind) for (int row = 0; row < conic::countOf(static_cast<conic::Kind>(kind)); ++row) {
        r.home();
        c.kind = static_cast<conic::Kind>(kind); c.row[kind] = static_cast<std::uint8_t>(row);
        c.value = {}; for (char l : std::string("ABCDEHKPR")) c.set(l, l == 'H' ? 1 : l == 'K' ? 2 : l == 'E' ? 0.5 : l == 'A' ? 3 : l == 'B' ? 2 : 1);
        if (!conic::check(c).empty()) c.set('E', 2);
        if (!conic::check(c).empty()) { c.set('D', 0); c.set('C', 0); c.set('E', 0); }
        if (!conic::check(c).empty()) { c.set('E', 1); }
        r.type("9"); r.settle(20);
        optn(r, '3');
        if (!conic::check(c).empty()) { CHECK(!inCas(r)); r.closeError(); continue; }
        if (!inCas(r)) { std::fprintf(stderr, "  modello %d/%d\n", kind, row); CHECK(false); r.closeError(); continue; }
        ++opened;
        // i punti dei rami soddisfano l'equazione arrivata nel CAS
        const std::string text = P(r).input;
        const cas::E e = cas::parse(text);
        int points = 0;
        const auto parts = conic::branches(c, 1, -10, 10, -10, 10);
        for (std::size_t m = 0; m < parts.size(); ++m) for (int k = 1; k < 8; ++k) {
            const auto& b = parts[m];
            double x, y;
            if (!conic::point(c, 1, m, b.t0 + (b.t1 - b.t0) * k / 8, x, y) || std::abs(x) + std::abs(y) > 1e3) continue;
            cas::Env env; env.set("x", x); env.set("y", y);
            const cas::Value v = cas::evaluate(e->args[0], env);
            CHECK(v.ok() && std::abs(v.real()) < 1e-6 * (1 + x * x + y * y) * 40);
            ++points;
        }
        CHECK(points > 3);
        r.key(EXIT); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::ConicGraphs);
    }
    std::printf("  %d modelli di conica aperti nel CAS\n", opened);
    CHECK(opened >= 25);
    // Geometry
    r.home();
    auto& g = r.ws().geometry;
    geo::reset(g);
    const geo::Id a = geo::addPoint(g, 0, 1), b = geo::addPoint(g, 2, 5);
    const geo::Id line = geo::addLine(g, geo::Kind::Line, a, b);
    const geo::Id circle = geo::addCircle(g, a, b);
    const geo::Id f = geo::addFunction(g, "sin(x)+1");
    struct { geo::Id id; const char* input; } const objects[] = {{line, "2x-y+1=0"}, {circle, "x^2+y^2-2y-19=0"}, {f, "sin(x)+1"}, {a, ""}};
    // si sceglie un oggetto: gli altri nascosti, Edit > Select All
    const auto choose = [&](geo::Id id) {
        for (auto& o : g.objects) o.hidden = o.id != id;
        r.key(pk::F2); r.type("2");
        CHECK(r.active<GeometryApp>()->selection() == std::vector<std::uint16_t>{id});
    };
    for (const auto& o : objects) {
        r.home(); r.type("h"); r.settle(20);
        CHECK(r.active<GeometryApp>());
        choose(o.id);
        r.key(pk::F2); r.type("7"); r.settle(20);
        if (*o.input) CHECK(inCas(r) && typed(r, o.input));
        else CHECK(!inCas(r) && toast(r).find("CAS: scegliere") == 0);
        if (inCas(r)) { r.key(EXIT); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::Geometry); }
    }
    // f(x) di Geometry e' in radianti: con i gradi nel SET UP non si apre in un altro modo
    r.home(); r.ws().settings.angle = AngleMode::Degrees; r.ws().apply();
    r.type("h"); r.settle(20); choose(f); r.key(pk::F2); r.type("7"); r.settle(20);
    CHECK(!inCas(r) && toast(r).find("radianti") != std::string::npos);
    r.home(); r.ws().settings.angle = AngleMode::Radians; r.ws().apply();
    geo::reset(g);
}
// ---- Examination: una strada per volta (CA-50 della fase A prova il menu e apps().open)
void examination(Rig& r) {
    SECTION("Examination: il CAS resta chiuso da ogni strada");
    clearCas(r);
    r.ws().functions[0] = GraphFunction{}; r.ws().functions[0].expr = "x^2-1";
    r.ws().equation = EquationState{};
    r.home();
    const auto enter = [&] { r.closeError(); r.home(); r.fw.apps().context().examRequest = Context::ExamRequest::Enter; r.settle(); r.closeError(); CHECK(exam::active() && !cas::allowed()); };
    const auto leave = [&] { r.closeError(); r.home(); r.fw.apps().context().examRequest = Context::ExamRequest::Exit; r.settle(); r.closeError(); r.key(EXIT); r.home(); CHECK(!exam::active() && cas::allowed()); };
    const auto closed = [&](const char* road) {
        const bool ok = !inCas(r) && !cas::Engine::isOpen() && S(r).history.empty();
        if (!ok) std::fprintf(stderr, "  strada aperta: %s\n", road);
        return ok;
    };
    auto& ctx = r.fw.apps().context();
    enter();
    // il menu, e l'apertura diretta
    r.type("p"); r.settle(20); CHECK(closed("menu")); r.closeError(); r.home();
    // CA-61 Graph (la riga e lo STUDY)
    r.ws().functions[0].expr = "x^2-1";
    r.type("5"); r.settle(20); CHECK(r.fw.apps().activeId() == AppId::Graph);
    r.key(pk::Home); optn(r, '5'); CHECK(closed("Graph") && (r.error() || !toast(r).empty())); r.closeError();
    CHECK(r.fw.apps().activeId() == AppId::Graph);
    optn(r, '6'); CHECK(closed("Graph STUDY")); r.closeError(); r.home();
    // CA-62 Equation
    r.ws().equation.polynomial[0] = eq::evaluateNumber("1", r.ws().evalContext());
    r.type("a"); r.key(pk::F2); r.key(pk::F1); CHECK(r.active<EquationApp>());
    optn(r, '1'); CHECK(closed("Equation")); r.closeError();
    optn(r, '2'); CHECK(closed("Equation passaggi")); r.closeError(); r.home();
    // CA-65 Conic Graphs e Geometry
    r.ws().conic.kind = conic::Kind::Rect; r.ws().conic.row = {{0, 0, 0}}; for (char l : std::string("AHK")) r.ws().conic.set(l, 1);
    r.type("9"); r.settle(20); optn(r, '3'); CHECK(closed("Conic Graphs")); r.closeError(); r.home();
    (void)geo::addFunction(r.ws().geometry, "x+1");                            // un solo oggetto: Select All lo sceglie
    r.type("h"); r.settle(20);
    // v1.36.0: in ogni esame Geometry non si apre proprio (guida 3.60, β-1); prima si apriva e fermava solo il CAS
    CHECK(r.active<GeometryApp>() == nullptr && r.error()); r.closeError(); r.key(pk::F2); r.type("7"); r.settle(20);
    CHECK(closed("Geometry")); r.closeError(); r.home();
    // il passaggio comune a tutti i collegamenti (CA-63 e CA-64 partono dal CAS, che non si apre)
    ctx.openCas("x+x", true); r.settle(20); CHECK(closed("openCas") && ctx.casRequest.input.empty()); r.closeError();
    ctx.returnTo(AppId::Cas); r.settle(20); CHECK(closed("returnTo")); r.closeError(); r.home();
    // CA-58 la striscia di eActivity
    CHECK(!eact::stripAvailable(eact::StripKind::Cas) || !exam::allowed(AppId::Cas));
    try { ctx.beginStrip(AppId::EActivity, AppId::Cas, 0); } catch (const std::exception&) {}
    r.settle(20); CHECK(closed("striscia di eActivity")); if (ctx.strip().active) ctx.endStrip();
    r.closeError(); r.home();
    // CA-59 Python, CA-66 Program (quattro linguaggi)
    CHECK(python("import cas\nprint(cas.eval('1+1'))\n").find("Examination") != std::string::npos && !cas::Engine::isOpen());
    const std::pair<const char*, prog::Dialect> sources[] = {
        {"int main() { printf(\"%s\", fx_cas(\"1+1\")); return 0; }", prog::Dialect::C}, {"#include <iostream>\nint main() { std::cout << fx::cas(\"1+1\"); }", prog::Dialect::Cpp},
        {"class P { static void Main() { Console.Write(Fx.Cas(\"1+1\")); } }", prog::Dialect::CSharp},
        {"public class Main { public static void main(String[] a) { System.out.print(Fx.cas(\"1+1\")); } }", prog::Dialect::Java}};
    for (const auto& s : sources) CHECK(program(r, s.first, s.second).find("Examination") != std::string::npos && !cas::Engine::isOpen());
    // i comandi della v1.35.0 passano dalle stesse strade
    CHECK(python("import cas\nprint(cas.laplace('sin(t)'))\n").find("Examination") != std::string::npos && !cas::Engine::isOpen());
    CHECK(program(r, "int main() { printf(\"%s\", fx_cas(\"gradient(x*y)\")); return 0; }", prog::Dialect::C).find("Examination") != std::string::npos && !cas::Engine::isOpen());
    ctx.openCas("laplace(sin(t))", true); r.settle(20); CHECK(closed("openCas laplace")); r.closeError(); r.home();
    // e il nucleo stesso
    cas::EvalTask task("1+1", cas::Memory{}, cas::Options{}, [] { return 0u; });
    for (int k = 0; k < 100000; ++k) { step::Budget b(1000, 0, nullptr); if (task.step(b)) break; }
    CHECK(task.result().state == RS::Error && same(task.result().message, cas::BlockedText));
    leave();
    // finito l'esame il CAS torna com'era
    r.type("p"); r.settle(20); CHECK(inCas(r)); calc(r, "1+1"); CHECK(same(last(r).result.text, "2"));
    r.home();
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    study(r);
    steps(*r);
    moreCommands(*r);
    universityMenus(*r);
    strip(*r);
    oldSheet(*r);
    pythonModule();
    programs(*r);
    catalog(*r);
    fromGraph(*r);
    fromEquation(*r);
    toTable(*r);
    matrices(*r);
    curves(*r);
    examination(*r);
    return testutil::finish("cas_flow_b_test");
}
