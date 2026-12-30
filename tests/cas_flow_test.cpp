// v1.33.0: la modalita' CAS dai tasti, con il firmware vero (app_rig, solo Pimoroni Pico Plus
// 2 W): un caso per ogni voce CA-44...CA-50 di docs/reports/PROGETTO_CAS.md §4, i menu, SET UP,
// le variabili e gli esempi della guida (docs/CAS.md). Il calcolo e' in cas_test.
#include "app_rig.hpp"
#include "cas.hpp"
#include "exam_mode.hpp"
#include "features.hpp"
#include "file_store.hpp"
#include "main_memory.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <cmath>
#include <cstdio>
#include <memory>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;

#define SECTION(name) std::printf("- %s\n", name), std::fflush(stdout)
namespace {
using Rig = testrig::Rig;
using RS = cas::Result::State;
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, AC = pk::Break, SHIFT = pk::F7, OPTN = pk::F8, VARS = pk::F9, SETUP = pk::F10;
CasApp::Probe P(Rig& r) { auto* a = r.active<CasApp>(); return a ? a->probe(r.fw.apps().context()) : CasApp::Probe{}; }
cas::State& S(Rig& r) { return r.ws().cas; }
bool same(const std::string& a, const std::string& b) { if (a != b) std::fprintf(stderr, "  [%s] atteso [%s]\n", a.c_str(), b.c_str()); return a == b; }
std::string toast(Rig& r) { return r.fw.apps().context().toastText(); }
void ctrl(Rig& r, char c) {
    r.raw(testrig::press(pk::ModCtrl, 1));
    r.raw(testrig::press(static_cast<std::uint8_t>(c)));
    r.raw(testrig::press(pk::ModCtrl, 3));
}
// Fino alla fine del calcolo (e degli eventuali ricalcoli).
void finish(Rig& r, int max = 20000) {
    for (int i = 0; i < max && P(r).running; ++i) { board::host::advance(5); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
    CHECK(!P(r).running);
    r.settle(20);
}
void key(Rig& r, std::uint8_t k) { r.key(k); r.settle(20); }
// Scrive la riga incollandola (il testo lineare diventa l'albero dell'editor) e preme EXE.
void put(Rig& r, const std::string& text) {
    NaturalEditor e;
    e.setExpression(text);
    r.fw.apps().context().clipboard = e.copyTree();
    ctrl(r, 'v');
}
void calc(Rig& r, const std::string& text) { put(r, text); r.key(EXE); finish(r); }
const cas::Entry& last(Rig& r) { static const cas::Entry none; return S(r).history.empty() ? none : S(r).history.back(); }
bool result(Rig& r, const std::string& human) {
    const cas::Result& x = last(r).result;
    return x.state == RS::Value ? same(cas::human(cas::parseStored(x.text)), human) : same(x.message, human);
}
bool errorHas(Rig& r, const char* text) {
    const bool ok = r.error() && (r.errorTitle() + ": " + r.errorDetail()).find(text) != std::string::npos;
    if (!ok) std::fprintf(stderr, "  errore: [%s] [%s], atteso [%s]\n", r.errorTitle().c_str(), r.errorDetail().c_str(), text);
    return ok;
}
bool fkeys(Rig& r, std::initializer_list<const char*> want) {
    const auto p = P(r);
    std::size_t i = 0; bool ok = true;
    for (const char* w : want) ok = ok && p.fkeys[i++] == w;
    if (!ok) std::fprintf(stderr, "  F1-F6: [%s] [%s] [%s] [%s] [%s] [%s] (%s)\n", p.fkeys[0].c_str(), p.fkeys[1].c_str(), p.fkeys[2].c_str(), p.fkeys[3].c_str(), p.fkeys[4].c_str(), p.fkeys[5].c_str(), p.screen.c_str());
    return ok;
}
void fresh(Rig& r) {
    r.closeError();
    r.home();
    S(r) = cas::State{};
    r.ws().settings.angle = AngleMode::Radians;
    r.ws().settings.complex = ComplexMode::Real;
    r.type("p");
    r.settle(20);
    CHECK(r.fw.apps().activeId() == AppId::Cas && P(r).screen == "sheet" && cas::Engine::isOpen());
}

// L'esempio della guida, tasto per tasto.
void typed(Rig& r) {
    SECTION("tasti veri: scrittura, potenze, Ans, comando diretto dal menu");
    fresh(r);
    CHECK(fkeys(r, {"ALGEB", "CALC", "SOLVE", "STUDY", "MATH"}));          // v1.34.0: F4 e' STUDY
    r.type("x^4"); r.key(pk::Right); r.type("-5x^2"); r.key(pk::Right); r.type("+4");
    r.key(EXE); finish(r);
    CHECK(result(r, "x^4-5x^2+4") && P(r).input.empty());
    r.key(pk::F1); CHECK(P(r).menu);
    r.key(pk::Down); r.key(EXE); finish(r);                                  // factor(Ans)
    CHECK(result(r, "(x-2)(x-1)(x+1)(x+2)") && last(r).input == "factor(Ans)");
    r.type("Ans"); r.key(EXE); finish(r);
    CHECK(result(r, "(x-2)(x-1)(x+1)(x+2)"));
    r.type("diff(x sin(x))"); r.key(EXE); finish(r);
    CHECK(result(r, "sin(x)+x cos(x)"));
}
void menus(Rig& r) {
    SECTION("F1-F5: ogni voce inserisce il suo testo");
    fresh(r);
    r.type("x");                                                             // riga non vuota: il comando si scrive
    const auto choose = [&](std::uint8_t f, int row) {
        while (!P(r).input.empty()) { r.key(EXIT); r.home(); r.type("p"); r.settle(20); }
        r.type("2"); r.key(pk::Backspace);
        r.key(f); for (int i = 0; i < row; ++i) r.key(pk::Down);
        r.key(EXE); r.settle(20);
        return P(r).input;
    };
    S(r).memory.ans.clear();
    const char* const algebra[] = {"simplify(", "factor(", "expand(", "apart(", "together(", "collect(", "subst(", "trigexp(", "trigred(", "lnexp(", "lncol(", "gcd(", "lcm(", "quo(", "rem(", "approx("};
    for (int i = 0; i < 16; ++i) CHECK(same(choose(pk::F1, i), algebra[i]));
    const char* const calculus[] = {"diff(", "int(", "", "int(", "limit(", "taylor(", "sum(", "prod("};
    for (int i = 0; i < 8; ++i) if (i != 2) CHECK(same(choose(pk::F2, i), calculus[i]));
    CHECK(!choose(pk::F2, 2).empty());
    const char* const solve[] = {"solve(", "system(", "nsolve(", "domain("};
    for (int i = 0; i < 4; ++i) CHECK(same(choose(pk::F3, i), solve[i]));
    for (int i = 0; i < 17; ++i) CHECK(!choose(pk::F5, i).empty() || i == 3);
    CHECK(same(choose(pk::F5, 13), "\xE2\x86\x92") && same(choose(OPTN, 14), "Ans"));
    r.home();
}
void templates(Rig& r) {
    SECTION("modello dell'integrale definito e frazione dal menu MATH");
    fresh(r);
    put(r, "1/2+x/3"); r.key(EXE); finish(r);
    CHECK(result(r, "x/3+1/2"));
    // L'eco mostra cio' che e' stato scritto: 0.1 non diventa 1/10, d/dq resta d/dq.
    CHECK(same(cas::text(cas::parseShown("0.1+0.2")), "0.1+0.2") && same(cas::text(cas::parse("0.5")), "1/2"));
    const auto drawn = [](const std::string& text, const std::string& variable) {
        const ast::NodePtr t = cas::tree(cas::parseShown(text), variable);
        const ast::Node& call = *t->children.at(0);
        return call.text + " " + call.children.at(1)->children.at(0)->text;
    };
    CHECK(same(drawn("diff(p q^2)", "q"), "cas_diff q") && same(drawn("diff(p q^2)", ""), "cas_diff p") && same(drawn("int(x^2)", ""), "cas_int x"));
    calc(r, "integral(x^2,0,3)");
    CHECK(result(r, "9"));
    calc(r, "abs(x)+abs(-x)");
    CHECK(result(r, "2|x|"));
}

void ca44(Rig& r) {
    SECTION("CA-44: barra di avanzamento e AC");
    fresh(r);
    calc(r, "2+3");
    const cas::State before = S(r);
    put(r, "int(sin(x)^20*cos(x)^14)");
    r.key(EXE);
    bool ran = P(r).running;
    int frames = 0;
    for (int i = 0; i < 6 && P(r).running; ++i) { board::host::advance(80); if (r.fw.step()) ++frames; }
    CHECK(ran && frames > 0);
    r.key(pk::F1);                                                           // un altro tasto non ferma e non apre menu
    CHECK(!P(r).running || !P(r).menu);
    if (P(r).running) {
        r.key(AC); r.settle(20);
        CHECK(!P(r).running && S(r) == before && same(toast(r), "Break") && !r.error() && !P(r).input.empty());
    } else CHECK(false);
    for (int i = 0; i < 60; ++i) r.key(pk::Backspace);
    r.key(AC);
    calc(r, "5*8");
    CHECK(result(r, "40") && S(r).history.size() == 2);
    // EXIT durante il calcolo ferma, non esce; MENU esce e lascia il motore chiuso
    put(r, "int(sin(x)^20*cos(x)^14)"); r.key(EXE);
    CHECK(P(r).running);
    r.key(EXIT); CHECK(r.active<CasApp>() != nullptr && !P(r).running);
    r.key(EXE);
    r.home();
    CHECK(r.active<CasApp>() == nullptr && !cas::Engine::isOpen() && S(r).history.size() == 2);
}
void ca45(Rig& r) {
    SECTION("CA-45: memoria finita, sessione intatta");
    r.home();
    cas::port::Config small; small.capBytes = 1100u * 1024u;
    cas::Engine::configure(small);
    fresh(r);
    calc(r, "7\xE2\x86\x92" "a");
    const cas::State before = S(r);
    calc(r, "expand((x+y+z)^60)");
    CHECK(errorHas(r, "ERROR") && S(r) == before && !P(r).input.empty());
    r.closeError();
    r.home();
    cas::Engine::configure(cas::port::Config{});
    r.type("p"); r.settle(20);
    calc(r, "a+1");
    CHECK(result(r, "8"));
    calc(r, "expand((x+y+z)^40)");                                            // 861 termini: si dice, niente numeri a meta'
    CHECK(last(r).result.state == RS::Refused && same(last(r).result.message, "Risultato troppo lungo da mostrare"));
    // errore di sintassi: la riga resta nell'editor con il punto segnato
    calc(r, "3+*4");
    CHECK(errorHas(r, "Syntax ERROR") && S(r).history.size() == 3 && same(P(r).input, "3+*4"));
    r.closeError();
}
void ca46(Rig& r) {
    SECTION("CA-46: modifica e ricalcolo, DEL, DEL-ALL, CLIP e PASTE");
    fresh(r);
    calc(r, "x+1"); calc(r, "Ans^2"); calc(r, "expand(Ans)");
    CHECK(result(r, "x^2+2x+1") && S(r).history.size() == 3);
    key(r, pk::Up); key(r, pk::Up); key(r, pk::Up);
    CHECK(P(r).selected == 0);
    r.key(EXE);
    CHECK(P(r).editing == 0 && same(P(r).input, "x+1"));
    r.key(pk::Backspace); r.type("3"); r.key(EXE); finish(r);                // x+3: le righe dopo seguono
    CHECK(S(r).history.size() == 3 && S(r).history[0].input == "x+3" && result(r, "x^2+6x+9") && P(r).editing == -1);
    CHECK(same(cas::human(cas::parseStored(S(r).history[1].result.text)), "(x+3)^2") && same(cas::human(cas::parseStored(S(r).memory.ans)), "x^2+6x+9"));
    // EXIT lascia la modifica
    key(r, pk::Up); r.key(EXE); CHECK(P(r).editing == 2); r.key(EXIT); CHECK(P(r).editing == -1 && P(r).input.empty() && r.active<CasApp>());
    // una definizione cambiata
    calc(r, "2\xE2\x86\x92" "k"); calc(r, "k x"); CHECK(result(r, "2x"));
    key(r, pk::Up); key(r, pk::Up); r.key(EXE); r.key(pk::Home); r.key(pk::Del); r.type("5"); r.key(EXE); finish(r);
    CHECK(result(r, "5x") && S(r).history.size() == 5);
    // una riga che ora sbaglia tiene l'errore scritto, le altre si calcolano
    calc(r, "1/k"); calc(r, "3+4");
    for (int i = 0; i < 4; ++i) key(r, pk::Up);
    r.key(EXE); r.key(pk::Home); r.key(pk::Del); r.type("0"); r.key(EXE); finish(r);
    CHECK(!r.error() && S(r).history.size() == 7 && S(r).history[5].result.state != RS::Value && !S(r).history[5].result.message.empty() && result(r, "7"));
    key(r, pk::Up); r.key(pk::Backspace); r.key(pk::Backspace); r.key(EXIT);
    CHECK(S(r).history.size() == 5);
    // CLIP / PASTE
    put(r, "a+b"); ctrl(r, 'x'); CHECK(P(r).input.empty()); ctrl(r, 'v'); CHECK(same(P(r).input, "a+b"));
    ctrl(r, 'c'); r.key(AC); ctrl(r, 'v'); CHECK(P(r).input.find("a+b") != std::string::npos);
    r.key(AC);
    for (int i = 0; i < 8; ++i) r.key(pk::Backspace);
    // DEL di una riga
    key(r, pk::Up); CHECK(P(r).selected == 4); r.key(pk::Backspace); CHECK(S(r).history.size() == 4 && P(r).selected == 3);
    r.key(pk::Down); CHECK(P(r).selected == -1);
    // DEL-ALL con la conferma
    r.key(pk::F6); CHECK(fkeys(r, {"S\xE2\x87\x94" "D", "COPY", "GRAPH", "VARS", "DEL-ALL"}));
    r.key(pk::F5); CHECK(P(r).menu); r.key(pk::F6); CHECK(S(r).history.size() == 4);
    r.key(pk::F5); r.key(pk::F1); CHECK(S(r).history.empty() && S(r).memory.ans.empty() && S(r).memory.definitions.size() == 1);
}
void ca47(Rig& r) {
    SECTION("CA-47: risultati larghi e alti scorrono");
    fresh(r);
    calc(r, "expand((x+y)^12)");
    key(r, pk::Up);
    CHECK(P(r).selected == 0 && P(r).scrollX == 0);
    r.key(pk::Right); CHECK(P(r).scrollX > 0);
    r.key(pk::End); const int end = P(r).scrollX; CHECK(end > 100);
    r.key(pk::Right); CHECK(P(r).scrollX == end);
    r.key(pk::Left); CHECK(P(r).scrollX == end - 64);
    r.key(pk::Home); CHECK(P(r).scrollX == 0);
    r.key(EXIT); CHECK(P(r).selected == -1 && r.active<CasApp>());
    // alta: una somma di frazioni annidate
    std::string tall = "x";
    for (int i = 0; i < 16; ++i) tall = "1/(" + std::string(1, static_cast<char>('a' + i == 'e' ? 'z' : 'a' + i == 'i' ? 'w' : 'a' + i)) + "+" + tall + ")";
    S(r).history.clear();
    cas::Entry e; e.input = "x"; e.result.state = RS::Value; e.result.text = cas::text(cas::parse(tall));
    S(r).history.push_back(e);
    r.home(); r.type("p"); r.settle(20);
    key(r, pk::Up); CHECK(P(r).selected == 0 && P(r).scrollY == 0);
    r.key(pk::Down);
    if (P(r).selected == 0) { CHECK(P(r).scrollY > 0); r.key(pk::Up); CHECK(P(r).scrollY == 0); }
    else { std::fprintf(stderr, "  altezza insufficiente\n"); CHECK(false); }
}
void ca48(std::unique_ptr<Rig>& r) {
    SECTION("CA-48: record 0x0118, voce CAS in MEMORY, file .pccas");
    fresh(*r);
    calc(*r, "factor(x^2-1)"); calc(*r, "3\xE2\x86\x92" "a"); calc(*r, "sqrt(2)");
    r->key(pk::F6); r->key(pk::F1);                                          // S⇔D
    CHECK(last(*r).showApprox);
    const cas::State saved = S(*r);
    r->home();
    for (int i = 0; i < 400; ++i) { board::host::advance(100); if (r->fw.step()) r->fw.draw(board::graphics()); }
    r.reset(); r = std::make_unique<Rig>();
    CHECK(S(*r) == saved && !cas::Engine::isOpen());
    r->type("p"); r->settle(20);
    // SAVE·AS e OPEN
    (void)board::host::ramCard().remove("PICOCALC/CAS/prova.pccas");
    r->key(pk::F6); r->key(pk::F6); CHECK(fkeys(*r, {"OPEN", "SAVE\xC2\xB7" "AS", "RECALL"}));
    r->key(pk::F2); CHECK(P(*r).screen == "files");
    r->type("prova"); key(*r, EXE);
    files::Entry entry;
    CHECK(!r->error() && board::host::ramCard().stat("PICOCALC/CAS/prova.pccas", entry) == files::Status::Ok && S(*r).file == "prova");
    cas::State again = S(*r);
    CHECK(testrig::deleteMemoryItem(*r, "CAS") && S(*r) == cas::State{});
    r->home(); r->type("p"); r->settle(20);
    r->key(pk::F6); r->key(pk::F6); r->key(pk::F1); CHECK(P(*r).screen == "files"); key(*r, EXE);
    CHECK(!r->error() && S(*r) == again);
    // un file rovinato non tocca la sessione
    std::vector<std::uint8_t> bytes;
    CHECK(files::readAll(board::host::ramCard(), "PICOCALC/CAS/prova.pccas", bytes, 300000) == files::Status::Ok && bytes.size() > 40);
    bytes[bytes.size() / 2] ^= 0x5A;
    CHECK(files::writeAtomic(board::host::ramCard(), "PICOCALC/CAS/prova.pccas", bytes.data(), bytes.size()) == files::Status::Ok);
    r->key(pk::F1); key(*r, EXE);
    if (P(*r).menu) r->key(pk::F1);
    CHECK(r->error() && S(*r) == again);
    r->closeError();
    // troncature e byte a caso nella sezione del record: mai uno stato a meta'
    std::vector<std::uint8_t> record;
    cas::encode(again, record);
    cas::State copy;
    CHECK(cas::decode(copy, record.data(), record.size()));
    for (std::size_t n = 0; n < record.size(); n += 3) { cas::State x = saved; if (!cas::decode(x, record.data(), n)) CHECK(x == saved); }
}
void ca49(Rig& r) {
    SECTION("CA-49: COPY verso Run-Matrix, GRAPH verso una riga Y libera");
    fresh(r);
    for (auto& f : r.ws().functions) f = GraphFunction{};
    calc(r, "int(1/(1+x^2),x,0,1)");
    CHECK(result(r, "\xCF\x80/4"));
    r.key(pk::F6); r.key(pk::F2);
    CHECK(same(toast(r), "Copiato: CTRL V per incollare"));
    r.home(); r.fw.apps().open(AppId::RunMatrix); r.settle(20);
    ctrl(r, 'v'); r.key(EXE); r.settle(50);
    CHECK(!r.error() && std::abs(r.ws().memory.answer() - 0.78539816339744831) < 1e-13);
    r.home(); r.type("p"); r.settle(20);
    calc(r, "solve(x^2-3x+2=0,x)");
    r.key(pk::F6); r.key(pk::F2); CHECK(P(r).menu); r.key(pk::Down); r.key(EXE);             // due soluzioni: si sceglie
    ctrl(r, 'v'); CHECK(same(P(r).input, "2")); r.key(pk::Backspace);
    r.key(pk::F3); CHECK(toast(r).find("GRAPH") == 0 && r.active<CasApp>());  // soluzioni: niente da disegnare
    calc(r, "a x+1"); r.key(pk::F3); CHECK(toast(r).find("GRAPH") == 0 && r.active<CasApp>());
    r.ws().functions[0].expr = "5";
    calc(r, "diff(t^3+sin(t),t)");
    r.key(pk::F3); r.settle(50);
    CHECK(r.fw.apps().activeId() == AppId::Graph && !r.error());
    CHECK(r.ws().functions[0].expr == "5" && same(r.ws().functions[1].expr, "3x^2+cos(x)"));
    r.home();
}
void ca50(Rig& r) {
    SECTION("CA-50: bloccata in Examination");
    fresh(r);
    calc(r, "x+x");
    const cas::State before = S(r);
    r.home();
    CHECK(!exam::allowed(AppId::Cas));
    r.fw.apps().context().examRequest = Context::ExamRequest::Enter; r.settle();
    CHECK(exam::active());
    r.type("p"); r.settle(20);
    CHECK(r.active<CasApp>() == nullptr && !cas::Engine::isOpen());
    r.closeError();
    r.fw.apps().open(AppId::Cas); r.settle(20);
    CHECK(r.active<CasApp>() == nullptr && !cas::Engine::isOpen());
    r.closeError(); r.home();
    r.fw.apps().context().examRequest = Context::ExamRequest::Exit; r.settle();
    CHECK(!exam::active() && S(r) == before);
    r.closeError();
}
void variables(Rig& r) {
    SECTION("VARS: elenco, INSERT, RECALL, DELETE, DEL-ALL; scelta della variabile");
    fresh(r);
    r.ws().memory.clearAll();
    calc(r, "x^2-1\xE2\x86\x92" "f(x)"); calc(r, "f(3)"); CHECK(result(r, "8"));
    calc(r, "7\xE2\x86\x92" "b");
    r.key(VARS); CHECK(P(r).screen == "vars" && fkeys(r, {"INSERT", "DELETE", "DEL-ALL", "RECALL"}));
    r.key(pk::Home); r.key(pk::F1);
    CHECK(P(r).screen == "sheet" && (P(r).input == "b" || P(r).input == "f("));
    r.key(AC);
    for (int i = 0; i < 4; ++i) r.key(pk::Backspace);
    r.ws().memory.store('A', 2.5);
    r.key(VARS); r.key(pk::F4); CHECK(P(r).menu); r.key(EXE);
    CHECK(S(r).memory.find("a") && same(S(r).memory.find("a")->text, "5/2") && S(r).memory.definitions.size() == 3);
    r.key(pk::F2); CHECK(S(r).memory.definitions.size() == 2);
    r.key(pk::F3); CHECK(P(r).menu); r.key(pk::F1); CHECK(S(r).memory.definitions.empty());
    r.key(EXIT); CHECK(P(r).screen == "sheet");
    const std::size_t n = S(r).history.size();
    calc(r, "diff(p q^2)");                                                  // due variabili: si chiede
    CHECK(P(r).menu && S(r).history.size() == n);
    r.key(pk::Down); r.key(EXE); finish(r);
    CHECK(S(r).history.size() == n + 1 && same(last(r).variable, "q") && result(r, "2pq"));
}
void setup(Rig& r) {
    SECTION("SET UP: angolo, complessi, +C");
    fresh(r);
    calc(r, "int(x)"); CHECK(last(r).result.primitive);
    r.key(SETUP); CHECK(P(r).screen == "setup" && fkeys(r, {"", "", "", "", "", "OK"}));
    r.key(pk::Left);                                                         // Rad -> Deg
    r.key(pk::Down); r.key(pk::Right); r.key(pk::Down); r.key(pk::Down); r.key(pk::Right);
    r.key(EXIT);
    CHECK(P(r).screen == "sheet" && r.ws().settings.angle == AngleMode::Degrees && r.ws().settings.complex == ComplexMode::Rectangular && !S(r).showConstant && S(r).realVariables);
    calc(r, "sin(30)"); CHECK(result(r, "1/2"));
    calc(r, "solve(x^2+1=0)"); CHECK(last(r).result.text.find('i') != std::string::npos);
    r.ws().settings.angle = AngleMode::Radians; r.ws().settings.complex = ComplexMode::Real;
}
void messages(Rig& r) {
    SECTION("messaggi al posto di un risultato, decimali mostrati per primi");
    fresh(r);
    calc(r, "int(1/x,x,-1,1)"); CHECK(last(r).result.state == RS::Message && S(r).memory.ans.empty());
    calc(r, "0.1+0.2"); CHECK(last(r).showApprox && same(last(r).result.approx, "0.3") && result(r, "3/10"));
    r.key(pk::F6); r.key(pk::F1); CHECK(!last(r).showApprox);
    calc(r, "x+1"); r.key(pk::F1); CHECK(!last(r).showApprox && same(toast(r), "Nessun valore decimale diverso"));
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    typed(*r); menus(*r); templates(*r); ca44(*r); ca45(*r); ca46(*r); ca47(*r); ca48(r); ca49(*r); ca50(*r); variables(*r); setup(*r); messages(*r);
    return testutil::finish("cas_flow_test");
}
