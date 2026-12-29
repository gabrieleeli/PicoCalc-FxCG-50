// v1.31.0 (solo Pimoroni Pico Plus 2 W): SYSTEM con i tasti veri del firmware simulato, un
// caso per ogni voce «I» di SYS-01…SYS-35 in docs/reports/ANALISI_FONTI_v1.31.0.md.
#include "app_rig.hpp"
#include "memsys_fixture.hpp"
#include "plus_services.hpp"
#include "storage_browser.hpp"
#include "system_manager.hpp"
#include "test_util.hpp"
#include "ui_language.hpp"
#include <algorithm>

using namespace fx;
using namespace fx::app;
using files::Status;
using testrig::Rig;
namespace pk = fx::pckey;

namespace {
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, SHIFT = pk::F7, AC = pk::Break;
files::RamFileSystem& card() { return static_cast<files::RamFileSystem&>(board::host::ramCard()); }
SystemApp* app(Rig& r) { return r.active<SystemApp>(); }
SystemApp::Probe P(Rig& r) { auto* a = app(r); return a ? a->probe(r.fw.apps().context()) : SystemApp::Probe{}; }
std::string scr(Rig& r) { auto* a = app(r); return a ? a->screenName() : std::string("altra modalita'"); }
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
std::string error(Rig& r) { const std::string t = r.error() ? r.errorTitle() + ": " + r.errorDetail() : ""; r.closeError(); return t; }
board::host::PlusHardware& hw() { return board::host::hardware(); }
std::vector<std::uint16_t> frame() { const auto& c = board::graphics(); return {c.pixels(), c.pixels() + c.width() * c.height()}; }
void wait(Rig& r, std::uint32_t ms, std::uint32_t step = 1000) { for (std::uint32_t t = 0; t < ms; t += step) { board::host::advance(step); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } } }
void files(const std::vector<std::string>& paths) {
    std::vector<files::Entry> list;
    std::vector<std::string> old;
    if (card().list("PICOCALC", list) == Status::Ok) for (const auto& e : list) old.push_back("PICOCALC/" + e.name);
    smem::RemoveTree t(card(), old);
    step::Budget b;
    (void)t.step(b);
    for (const auto& p : paths) fixture::put(card(), p, "x");
}
void fresh(Rig& r, bool open = true) {
    r.closeError();
    r.home();
    card().setPresent(true);
    const auto probe = r.ws().pixelProbe;
    r.ws() = std::move(*fixture::filled());
    r.ws().system = sys::State{};
    r.ws().link.wakeup = true;
    r.ws().pixelProbe = probe;
    r.ws().apply();
    hw() = {};
    r.fw.apps().services().start();
    if (open) { r.type("g"); r.settle(); CHECK(scr(r) == "home"); }
}
void page2(Rig& r) { r.key(pk::F6); }

void home(Rig& r) {
    fresh(r);
    CHECK(P(r).lines.size() == 11 && P(r).page == 0);
    for (const auto& [k, s] : {std::pair<std::uint8_t, const char*>{pk::F1, "display"}, {pk::F2, "power"}, {pk::F3, "message"}, {pk::F4, "version"}, {pk::F5, "reset"}}) { r.key(k); CHECK(scr(r) == s); r.key(EXIT); CHECK(scr(r) == "home"); }
    page2(r); r.key(pk::F1); CHECK(scr(r) == "battery"); r.key(EXIT);
    page2(r); r.key(pk::F2); CHECK(scr(r) == "user"); r.key(EXIT);
    r.key(EXIT);
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}
void projectPages(Rig& r) {
    fresh(r);
    page2(r); r.key(pk::F3); CHECK(scr(r) == "form"); r.key(EXIT); CHECK(scr(r) == "home");
    page2(r); r.key(pk::F4); CHECK(scr(r) == "info"); r.key(EXIT); CHECK(scr(r) == "home");
    page2(r); page2(r); r.key(pk::F1); CHECK(scr(r) == "diag" && !app(r)->diagnostics().empty()); r.key(EXIT); CHECK(scr(r) == "home");
    r.key(EXIT); CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}
void setupUnchanged(Rig& r) {
    // SHIFT MENU: il modulo di sempre, con gli stessi campi, e il ritorno alla modalita' di prima.
    fresh(r, false);
    r.type("1"); r.key(pk::F10);
    CHECK(scr(r) == "form");
    r.key(pk::Down); r.key(pk::Right);                            // Angolo: Deg -> Rad
    CHECK(r.ws().settings.angle == AngleMode::Radians);
    r.key(EXIT);
    CHECK(r.fw.apps().activeId() == AppId::RunMatrix);
}
void display(Rig& r) {
    fresh(r);
    r.ws().settings.lcdBacklight = 160;
    r.key(pk::F1);
    r.key(pk::Right); CHECK(r.ws().settings.lcdBacklight == 176 && hw().lcd == 176);   // effetto immediato
    r.key(pk::Left); r.key(pk::Left); CHECK(r.ws().settings.lcdBacklight == 144 && hw().lcd == 144);
}
void displayInitial(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    for (int k = 0; k < 4; ++k) r.key(pk::Left);
    r.key(pk::F1);
    CHECK(r.ws().settings.lcdBacklight == sys::InitialBrightness && hw().lcd == sys::InitialBrightness);
}
void keyboardLight(Rig& r) {
    fresh(r);
    r.ws().settings.kbdBacklight = 0;
    r.key(pk::F1); r.key(pk::Down); r.key(pk::Right); r.key(pk::Right);
    CHECK(r.ws().settings.kbdBacklight == 32 && hw().keyboard == 32 && P(r).selected == 1);
    r.key(pk::F1); CHECK(r.ws().settings.kbdBacklight == 0);
}
void exitKeys(Rig& r) {
    fresh(r);
    for (std::uint8_t k : {pk::F1, pk::F2, pk::F3, pk::F4, pk::F5}) { r.key(k); CHECK(scr(r) != "home"); r.key(SHIFT); r.key(EXIT); CHECK(scr(r) == "home"); }
}
// ---- risparmio energetico
void powerProperties(Rig& r) {
    fresh(r);
    r.key(pk::F2);
    CHECK(P(r).lines[0].find("10 Min") != std::string::npos && P(r).lines[1].find("30 Sec") != std::string::npos);
    r.key(pk::F2); CHECK(r.ws().system.autoOff == 1 && P(r).lines[0].find("60 Min") != std::string::npos);
    r.key(pk::F3); CHECK(r.ws().system.autoOff == 2);
    r.key(pk::Down); r.key(pk::F2); CHECK(r.ws().system.backlight == 1 && P(r).lines[1].find("1 Min") != std::string::npos);
    r.key(pk::F3); CHECK(r.ws().system.backlight == 2);
    r.key(pk::F4); CHECK(r.ws().system.backlight == 3);
    r.key(pk::Up); r.key(pk::F1); CHECK(r.ws().system.autoOff == 0);
}
void backlightOff(Rig& r) {
    fresh(r, false);
    r.type("1");
    r.type("7");
    wait(r, 29'000); CHECK(hw().lcd == r.ws().settings.lcdBacklight);
    wait(r, 2'000); CHECK(hw().lcd == 0 && hw().panelOn);
    r.type("8");                                                  // il primo tasto riaccende e agisce anche (V2)
    CHECK(hw().lcd == r.ws().settings.lcdBacklight);
    r.key(EXE);
    CHECK(r.ws().history.back().value.real() == 78);
}
void autoPowerOff(Rig& r) {
    fresh(r, false);
    r.type("1"); r.type("5+");
    const auto before = frame();
    r.fw.apps().context().markDirty();
    const auto saves = r.fw.saves();
    wait(r, 601'000);
    CHECK(r.fw.apps().services().resting() && hw().lcd == 0 && !hw().panelOn && r.fw.saves() > saves && hw().powerOffs == 0);
    r.type("9");                                                  // risveglia e basta
    CHECK(!r.fw.apps().services().resting() && hw().panelOn && hw().lcd == r.ws().settings.lcdBacklight && frame() == before);
    r.type("4"); r.key(EXE);
    CHECK(r.ws().history.back().value.real() == 9);               // 5+4: stessa schermata, stesso input
    // Spegnimento vero solo con Wakeup Off e una tastiera che lo permette.
    r.ws().link.wakeup = false; hw().canPowerOff = true;
    wait(r, 601'000);
    CHECK(hw().powerOffs == 1);
    r.type(" ");
}
class BusyApp final : public App {
public:
    explicit BusyApp(App& original) : original_(original) {}
    AppId id() const override { return AppId::Symbols; }
    void key(Context&, const KeyEvent&) override {}
    void draw(Context&, gfx::Canvas& c) override { ui::clear(c); }
    bool tick(Context&) override { return working; }
    bool working{true};
    App& original() { return original_; }
private:
    App& original_;
};
void noPowerOffBusy(Rig& r) {
    fresh(r, false);
    r.fw.apps().open(AppId::Symbols);
    BusyApp busy(*r.fw.apps().active());
    r.fw.apps().add(busy);
    r.fw.apps().open(AppId::Symbols);
    r.type(" ");
    wait(r, 1'300'000, 200);                                      // lavora a passi: niente riposo
    CHECK(!r.fw.apps().services().resting() && r.fw.apps().services().busy());
    busy.working = false;
    wait(r, 598'000); CHECK(!r.fw.apps().services().resting());
    wait(r, 6'000); CHECK(r.fw.apps().services().resting());
    r.type(" ");
    r.fw.apps().add(busy.original());
    r.home();
}
// ---- lingua
void language(Rig& r) {
    fresh(r);
    r.key(pk::F3);
    CHECK((P(r).lines == std::vector<std::string>{"Italiano", "English"}) && P(r).selected == 0);
    r.key(pk::Down); r.key(pk::F1);
    CHECK(r.ws().system.message == sys::Language::English && r.ws().system.menu == sys::Language::Italian);
    r.key(EXIT); r.key(EXIT);
    r.type("f"); r.key(pk::F1); r.key(pk::F6);
    r.key(EXIT); r.home();
}
void languagePopup(Rig& r) {
    fresh(r);
    r.key(pk::F3); r.key(pk::F1);
    CHECK(P(r).notice == "I messaggi sono in italiano.");
    r.key(EXIT); CHECK(P(r).notice.empty() && scr(r) == "message");
    r.key(pk::Down); r.key(pk::F1);
    CHECK(P(r).notice == "The messages are in English.");         // gia' nella lingua scelta
    r.key(EXIT); CHECK(scr(r) == "message");
}
void languageMenu(Rig& r) {
    fresh(r);
    r.key(pk::F3); r.key(pk::F6); CHECK(scr(r) == "menu");
    r.key(pk::Down); r.key(pk::F1);
    CHECK(r.ws().system.menu == sys::Language::English && r.ws().system.message == sys::Language::Italian && P(r).notice == "The menus are in English.");
    r.key(EXIT); r.key(pk::F6); CHECK(scr(r) == "message");
}
void englishScreens(Rig& r) {
    fresh(r);
    r.key(pk::F5);
    const std::string it = P(r).lines[1];
    r.ws().system.message = r.ws().system.menu = sys::Language::English;
    r.fw.apps().services().applySettings();
    CHECK(P(r).lines[1] != it && P(r).lines[1].find("main memory") != std::string::npos);
    // Un errore comune e la conferma di un'altra modalita'
    card().setPresent(false);
    r.home(); r.type("f"); r.key(pk::F2);
    CHECK(error(r) == "Storage ERROR: no microSD card");
    card().setPresent(true);
    // Dopo un riavvio la lingua resta.
    r.fw.apps().context().markDirty();
    CHECK(r.fw.saveNow());
    lang::set(sys::Language::Italian, sys::Language::Italian);
    { Rig again; CHECK(lang::message() == sys::Language::English && lang::menu() == sys::Language::English); }
    fresh(r);
    CHECK(lang::message() == sys::Language::Italian);
}
void version(Rig& r) {
    fresh(r);
    r.key(pk::F4);
    CHECK(P(r).lines.size() >= 5 && starts(P(r).lines[0], "PicoCalc FX"));
    r.key(pk::Up); CHECK(P(r).selected == 0);
    for (int k = 0; k < 30; ++k) r.key(pk::Down);
    CHECK(P(r).selected == static_cast<int>(P(r).lines.size()) - 1);
}
// ---- RESET
const std::vector<std::string> kFiles = {"PICOCALC/EACT/A.pceact", "PICOCALC/CODE/C/a.c", "PICOCALC/LIB/C/geo/library.json", "PICOCALC/LIBDATA/C/x.dat", "DCIM/foto.jpg"};
// `keys` dalla schermata RESET, poi le conferme; restituisce quante conferme sono servite.
int reset(Rig& r, const std::vector<std::uint8_t>& keys) {
    fresh(r);
    files(kFiles);
    r.key(pk::F5);
    for (std::uint8_t k : keys) r.key(k);
    int asked = 0;
    for (; !P(r).confirm.empty() && asked < 5; ++asked) { r.key(pk::F1); r.settle(); }
    CHECK(P(r).notice == "Reset!" && !r.error());
    r.key(EXIT);
    CHECK(card().exists("DCIM/foto.jpg"));
    return asked;
}
bool programs() { return card().exists("PICOCALC/CODE/C/a.c") && card().exists("PICOCALC/EACT/A.pceact"); }
bool libraries() { return card().exists("PICOCALC/LIB/C/geo/library.json") && card().exists("PICOCALC/LIBDATA/C/x.dat"); }
void resetSetup(Rig& r) {
    CHECK(reset(r, {pk::F1}) == 1 && r.ws().settings.angle == AngleMode::Radians && r.ws().settings.csvSeparator == ',' && !r.ws().matrices.mat[0].empty() && programs() && libraries() && scr(r) == "home");
}
void resetMain(Rig& r) {
    CHECK(reset(r, {pk::F2}) == 1 && r.ws().matrices.mat[0].empty() && r.ws().history.empty() && r.ws().settings.wifiPassword == "segretissima" && programs() && libraries());
    // Salvato subito: un riavvio trova la memoria nuova.
    Rig again;
    CHECK(again.fw.loadedFromFlash() && again.ws().matrices.mat[0].empty() && again.ws().settings.wifiPassword == "segretissima");
}
void resetAddin(Rig& r) { CHECK(reset(r, {pk::F3}) == 2 && !card().exists("PICOCALC/LIB") && !card().exists("PICOCALC/LIBDATA") && programs() && !r.ws().matrices.mat[0].empty()); }
void resetStorage(Rig& r) { CHECK(reset(r, {pk::F4}) == 2 && !card().exists("PICOCALC/CODE") && !card().exists("PICOCALC/EACT") && libraries() && !r.ws().matrices.mat[0].empty()); }
void resetAddinStorage(Rig& r) { CHECK(reset(r, {pk::F5}) == 2 && !card().exists("PICOCALC/CODE") && !card().exists("PICOCALC/LIB") && !r.ws().matrices.mat[0].empty()); }
void resetMainStorage(Rig& r) { CHECK(reset(r, {pk::F6, pk::F1}) == 2 && !card().exists("PICOCALC/CODE") && libraries() && r.ws().matrices.mat[0].empty() && r.ws().settings.wifiPassword == "segretissima"); }
void resetAll(Rig& r) {
    CHECK(reset(r, {pk::F6, pk::F2}) == 2 && !card().exists("PICOCALC/CODE") && !card().exists("PICOCALC/LIB") && r.ws().matrices.mat[0].empty());
    CHECK(r.ws().settings.wifiSsid.empty() && r.ws().settings.wifiPassword.empty() && r.ws().settings.relayToken.empty());
}
void resetLanguage(Rig& r) {
    fresh(r);
    r.ws().system.message = r.ws().system.menu = sys::Language::English;
    r.fw.apps().services().applySettings();
    r.key(pk::F5); r.key(pk::F6); r.key(pk::F3); r.key(pk::F1);
    CHECK(P(r).notice == "Reset!" && r.ws().system.message == sys::Language::Italian && lang::menu() == sys::Language::Italian && !r.ws().matrices.mat[0].empty());
    r.key(EXIT);
}
void resetConfirm(Rig& r) {
    fresh(r);
    files(kFiles);
    r.key(pk::F5); r.key(pk::F2);
    CHECK(P(r).confirm.find("memoria principale") != std::string::npos);   // dice che cosa si perde
    r.key(pk::F6);
    CHECK(P(r).confirm.empty() && !r.ws().matrices.mat[0].empty() && scr(r) == "reset");
    r.key(pk::F6); r.key(pk::F1); r.key(pk::F1);
    CHECK(P(r).confirm.find("microSD") != std::string::npos);     // la seconda conferma
    r.key(pk::F6);
    CHECK(programs() && !r.ws().matrices.mat[0].empty());
    card().setPresent(false);
    r.key(EXIT); r.key(pk::F5); r.key(pk::F4); r.key(pk::F1);
    CHECK(starts(error(r), "Storage ERROR"));
    card().setPresent(true);
}
void firstRun(Rig& r) {
    fresh(r);
    files({});
    r.key(pk::F5); r.key(pk::F6); r.key(pk::F2); r.key(pk::F1);
    CHECK(P(r).notice == "Reset!" && r.ws().system.firstRun);
    r.key(EXIT); CHECK(scr(r) == "message");                      // lingua, luminosita', risparmio, batteria
    r.key(EXIT); CHECK(scr(r) == "display");
    r.key(EXIT); CHECK(scr(r) == "power");
    r.key(EXIT); CHECK(scr(r) == "battery");
    r.key(pk::F1); r.key(pk::F1);
    CHECK(r.fw.apps().activeId() == AppId::MainMenu && !r.ws().system.firstRun);
}
// ---- batteria, utente, aggiornamento
void battery(Rig& r) {
    fresh(r);
    board::host::setBattery(42, true);
    page2(r); r.key(pk::F1);
    CHECK(P(r).lines.size() == 1 && P(r).lines[0].find("18650") != std::string::npos);
    r.key(pk::F1); CHECK(!P(r).confirm.empty()); r.key(pk::F6); CHECK(scr(r) == "battery");
    r.key(pk::F1); r.key(pk::F1); CHECK(scr(r) == "home");
    board::host::setBattery(87, false);
}
void enterUser(Rig& r, const char* name, const char* org, const char* pw) {
    r.type(name); r.key(pk::Down); r.type(org); r.key(EXE); r.type(pw); r.key(EXE);
}
void userName(Rig& r) {
    fresh(r);
    page2(r); r.key(pk::F2);
    CHECK(P(r).lines[2].find("nessuna") != std::string::npos);
    r.key(pk::F1); enterUser(r, "Mario Rossi", "Liceo", "abcd"); r.key(pk::F1);
    CHECK(P(r).lines[0].find("Mario Rossi") != std::string::npos && P(r).lines[1].find("Liceo") != std::string::npos && P(r).lines[2].find("registrata") != std::string::npos);
}
void userNamePassword(Rig& r) {
    fresh(r);
    page2(r); r.key(pk::F2); r.key(pk::F1); enterUser(r, "Mario", "Liceo", "abcd"); r.key(pk::F1);
    r.key(pk::F1); CHECK(scr(r) == "useredit");
    r.type("errata"); r.key(EXE);                                 // resta su Password
    r.type("X"); r.key(EXE);
    CHECK(P(r).confirm.empty() && r.ws().system.userName == "Mario");
    r.type("abcd"); r.key(EXE);                                   // giusta: User Name
    r.type(" B"); r.key(EXE); r.key(EXE); r.key(EXE);
    CHECK(!P(r).confirm.empty()); r.key(pk::F1);
    CHECK(r.ws().system.userName == "Mario B" && sys::checkPassword(r.ws().system, "abcd"));   // password vuota: resta quella di prima
}
void userNameEdit(Rig& r) {
    fresh(r);
    page2(r); r.key(pk::F2); r.key(pk::F1);
    enterUser(r, "abcdefghijklmnopqrstuvwxyz", "0123456789012345678901", "123456789");
    r.key(pk::F6);                                                // No
    CHECK(r.ws().system.userName.empty() && scr(r) == "user");
    r.key(pk::F1);
    enterUser(r, "abcdefghijklmnopqrstuvwxyz", "0123456789012345678901", "123456789"); r.key(pk::F1);
    CHECK(r.ws().system.userName.size() == 19 && r.ws().system.organization.size() == 19 && sys::checkPassword(r.ws().system, "12345678"));
    r.key(pk::F1); r.key(EXIT); CHECK(scr(r) == "user");
}
void userNameDelete(Rig& r) {
    fresh(r);
    page2(r); r.key(pk::F2); r.key(pk::F2);
    CHECK(P(r).confirm.empty() && scr(r) == "user");              // niente da cancellare
    r.key(pk::F1); enterUser(r, "Mario", "Liceo", "abcd"); r.key(pk::F1);
    r.key(pk::F2); r.type("no"); r.key(EXE); CHECK(P(r).confirm.empty());
    r.type("abcd"); r.key(EXE); CHECK(!P(r).confirm.empty()); r.key(pk::F6);
    CHECK(r.ws().system.userName == "Mario");
    r.key(pk::F2); r.type("abcd"); r.key(EXE); r.key(pk::F1);
    CHECK(!sys::userRegistered(r.ws().system));
}
void osUpdate(Rig& r) {
    fresh(r);
    page2(r); r.key(pk::F5);
    CHECK(!P(r).confirm.empty()); r.key(pk::F6);
    wait(r, 1000, 10); CHECK(hw().updates == 0);
    r.ws().strings[5] = "da salvare";
    CHECK(P(r).page == 1);
    r.key(pk::F5);
    const auto saves = r.fw.saves();
    r.key(pk::F1);
    wait(r, 100, 10);
    CHECK(hw().updates == 1 && r.fw.saves() == saves + 1);        // prima salva, poi riavvia
    Rig again;
    CHECK(again.ws().strings[5] == "da salvare");
}
} // namespace

int main() {
    board::init();
    auto rig = std::make_unique<Rig>();
    Rig& r = *rig;
    home(r); projectPages(r); setupUnchanged(r); display(r); displayInitial(r); keyboardLight(r); exitKeys(r); powerProperties(r); backlightOff(r); autoPowerOff(r); noPowerOffBusy(r);
    language(r); languagePopup(r); languageMenu(r); englishScreens(r); version(r);
    resetSetup(r); resetMain(r); resetAddin(r); resetStorage(r); resetAddinStorage(r); resetMainStorage(r); resetAll(r); resetLanguage(r); resetConfirm(r); firstRun(r);
    battery(r); userName(r); userNamePassword(r); userNameEdit(r); userNameDelete(r); osUpdate(r);
    return testutil::finish("system_flow_test");
}
