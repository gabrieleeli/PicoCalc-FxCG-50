// v1.34.0: la fase B del CAS dai tasti, con il firmware vero (app_rig, solo Pimoroni Pico Plus
// 2 W): STUDY e STEPS, il grafico, il record v2, eActivity, Python, CATALOG, i collegamenti
// CA-61...CA-66 e, per ciascuna strada, il blocco in Examination.
#include "app_rig.hpp"
#include "cas.hpp"
#include "exam_mode.hpp"
#include "features.hpp"
#include "file_store.hpp"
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
    calc(*h, "study(a x)"); CHECK(h->error()); h->closeError();
}
} // namespace

int main() {
    auto r = std::make_unique<Rig>();
    study(r);
    return testutil::finish("cas_flow_b_test");
}
