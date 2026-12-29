// v1.31.0 (solo Pimoroni Pico Plus 2 W): nucleo di SYSTEM (system_manager.hpp,
// system_state.hpp, power_policy.hpp, ui_language.hpp), un caso per ogni voce «N» di
// SYS-01…SYS-35 in docs/reports/ANALISI_FONTI_v1.31.0.md, con il nome scritto nella tabella.
#include "exam_mode.hpp"
#include "font_renderer.hpp"
#include "memsys_fixture.hpp"
#include "power_policy.hpp"
#include "step_task.hpp"
#include "storage.hpp"
#include "storage_browser.hpp"
#include "system_manager.hpp"
#include "test_util.hpp"
#include "ui_language.hpp"
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

using namespace fx;
using files::Status;

namespace {
// ---- DISPLAY
void brightnessSteps() {
    CHECK(sys::brightnessValue(sys::brightnessStep(sys::InitialBrightness)) == sys::InitialBrightness);
    std::uint8_t v = sys::InitialBrightness;
    for (int k = 0; k < 40; ++k) v = sys::adjustBrightness(v, -1);
    CHECK(v == 16);                                                             // mai del tutto spenta
    int steps = 0;
    for (; sys::adjustBrightness(v, 1) != v; ++steps) { const std::uint8_t n = sys::adjustBrightness(v, 1); CHECK(n > v); v = n; }
    CHECK(v == 255 && steps == sys::BrightnessSteps - 1);
    for (int k = 0; k < 256; ++k) CHECK(sys::brightnessStep(static_cast<std::uint8_t>(k)) >= 0 && sys::brightnessStep(static_cast<std::uint8_t>(k)) < sys::BrightnessSteps);
    CHECK(sys::adjustKeyboard(0, -1) == 0 && sys::adjustKeyboard(0, 1) == 16 && sys::adjustKeyboard(16, -1) == 0 && sys::adjustKeyboard(255, 1) == 255);
}
// ---- risparmio energetico
void powerOptions() {
    CHECK(power::autoOffMs(0) == 600'000u && power::autoOffMs(1) == 3'600'000u && power::autoOffMs(2) == 0);
    CHECK(power::backlightMs(0) == 30'000u && power::backlightMs(1) == 60'000u && power::backlightMs(2) == 180'000u && power::backlightMs(3) == 0);
    CHECK_EQ_STR(power::autoOffName(0), "10 Min"); CHECK_EQ_STR(power::backlightName(0), "30 Sec");
    const sys::State initial;
    CHECK(initial.autoOff == 0 && initial.backlight == 0);                      // i valori iniziali del manuale (D-6)
}
void powerMachine() {
    using power::Action; using power::State;
    power::Policy p;
    p.configure(30'000, 600'000);
    CHECK(p.key(1000) == Action::None && p.tick(30'999, false) == Action::None && p.tick(31'000, false) == Action::LightOff && p.state() == State::Dark);
    CHECK(p.tick(40'000, false) == Action::None);
    CHECK(p.key(50'000) == Action::LightOn && p.state() == State::Lit);         // il primo tasto riaccende (e agisce)
    CHECK(p.tick(80'000, false) == Action::LightOff);
    CHECK(p.tick(649'999, false) == Action::None && p.tick(650'000, false) == Action::Rest && p.state() == State::Resting);
    CHECK(p.tick(900'000, false) == Action::None);
    CHECK(p.key(900'001) == Action::Wake && p.state() == State::Lit);           // a riposo il tasto serve a risvegliare
    p.configure(0, 0);                                                          // Off
    CHECK(p.tick(900'001 + 100'000'000u, false) == Action::None);
    p.configure(30'000, 600'000);
    CHECK(p.key(0xFFFFF000u) == Action::None && p.tick(0xFFFFF000u + 29'999u, false) == Action::None && p.tick(0xFFFFF000u + 30'000u, false) == Action::LightOff);   // giro del contatore
}
void powerInhibit() {
    using power::Action;
    power::Policy p;
    p.configure(30'000, 600'000);
    (void)p.key(0);
    CHECK(p.tick(30'000, true) == Action::LightOff);                            // la luce si spegne anche durante un programma
    for (std::uint32_t t = 60'000; t <= 2'000'000; t += 10'000) CHECK(p.tick(t, true) == Action::None);
    CHECK(p.tick(2'010'000, false) == Action::None && p.tick(2'599'000, false) == Action::None);
    CHECK(p.tick(2'600'000, false) == Action::Rest);                            // il conto riparte alla fine del lavoro
}
void powerOffPath() {
    using power::OffPath;
    CHECK(power::offPath(false, true, false) == OffPath::PowerOff);
    CHECK(power::offPath(true, true, false) == OffPath::Rest && power::offPath(false, false, false) == OffPath::Rest && power::offPath(false, true, true) == OffPath::Rest);
    CHECK(power::keyboardCanPowerOff(0x14) && power::keyboardCanPowerOff(0x20) && !power::keyboardCanPowerOff(0x13) && !power::keyboardCanPowerOff(0) && !power::keyboardCanPowerOff(0xFF));
}
// ---- lingua
std::string unescape(const std::string& s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\') { o += s[i]; continue; }
        ++i;
        if (s[i] == 'x') { o += static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16)); i += 2; }
        else o += s[i] == 'n' ? '\n' : s[i];
    }
    return o;
}
void translationsComplete() {
    std::size_t n = 0;
    const lang::Pair* t = lang::table(n);
    CHECK(n > 150);
    std::set<std::string> known;
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(i == 0 || std::strcmp(t[i - 1].it, t[i].it) < 0);                 // ordine della ricerca binaria
        CHECK(t[i].en && *t[i].en);
        const std::string it = t[i].it, en = t[i].en;
        CHECK((it.find("%s") == std::string::npos) == (en.find("%s") == std::string::npos));
        CHECK((it.back() == ' ') == (en.back() == ' '));
        // Una riga sola: l'inglese non esce dallo schermo dove l'italiano entrava.
        const int wi = font::measure(font::Face::Small, it.c_str()).width, we = font::measure(font::Face::Small, en.c_str()).width;
        if (wi <= 312) CHECK(we <= 312);
        known.insert(it);
    }
    // Ogni testo passato a tr, trm, trf e alle conferme nei sorgenti coperti ha la traduzione.
    // (Ricerca a mano: std::regex con AddressSanitizer da' un falso avviso di GCC 13.)
    const auto literals = [](const std::string& src) {
        std::vector<std::string> out;
        const auto wordChar = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
        for (const char* call : {"tr(", "trm(", "trf(", "FXAI_TR(", "confirm.open(", "box.open("})
            for (std::size_t at = src.find(call); at != std::string::npos; at = src.find(call, at + 1)) {
                if (call[0] == 't' && at > 0 && wordChar(src[at - 1])) continue;
                std::size_t i = src.find_first_not_of(" \t\r\n", at + std::strlen(call));
                if (i == std::string::npos || src[i] != '"') continue;
                std::size_t e = ++i;
                while (e < src.size() && src[e] != '"') e += src[e] == '\\' ? 2 : 1;
                out.push_back(src.substr(i, e - i));
            }
        return out;
    };
    std::size_t found = 0;
    for (const char* f : {"memory_plus_app", "system_plus_app", "link_app", "memory_browser", "plus_services", "widgets", "mode_shell", "graph_pictures", "distribution_app", "distribution_view"}) {
        std::ifstream in(std::string(FXAI_SOURCE_ROOT) + "/src/apps/" + f + ".cpp");
        std::stringstream ss; ss << in.rdbuf();
        const std::string src = ss.str();
        CHECK(!src.empty());
        for (const std::string& raw : literals(src)) {
            const std::string text = unescape(raw);
            if (text.empty()) continue;
            ++found;
            testutil::report(known.count(text) != 0, "traduzione", f, 0, text);
        }
    }
    CHECK(found > 60);
    for (int k = 0; k <= static_cast<int>(smem::FileKind::Unknown); ++k) CHECK(known.count(smem::fileKindName(static_cast<smem::FileKind>(k))) == 1);
    for (int k = 1; k <= static_cast<int>(files::Status::Unformatted); ++k) CHECK(known.count(files::statusMessage(static_cast<files::Status>(k))) == 1);
    for (auto r : {exam::ExitReason::Computer, exam::ExitReason::TwelveHours, exam::ExitReason::Unlock}) CHECK(known.count(exam::exitText(r)) == 1);
    // In italiano i testi non cambiano; in inglese le due lingue si scelgono a parte.
    using sys::Language;
    lang::set(Language::Italian, Language::Italian);
    CHECK_EQ_STR(lang::tr("file non trovato"), "file non trovato");
    lang::set(Language::English, Language::Italian);
    CHECK_EQ_STR(lang::tr("file non trovato"), "file not found"); CHECK_EQ_STR(lang::trm("Nome"), "Nome"); CHECK_EQ_STR(lang::tr("testo senza voce"), "testo senza voce");
    CHECK_EQ_STR(lang::trf("Eliminare %s?", "A.txt"), "Delete A.txt?"); CHECK_EQ_STR(lang::trText("Eliminare CONTI.pcsheet?"), "Delete CONTI.pcsheet?");
    lang::set(Language::Italian, Language::English);
    CHECK_EQ_STR(lang::trm("Nome"), "Name"); CHECK_EQ_STR(lang::tr("file non trovato"), "file non trovato");
    lang::set(Language::Italian, Language::Italian);
}
// ---- versioni
void versionList() {
    files::RamFileSystem fs;
    fixture::put(fs, "PICOCALC/LIB/C/geo/library.json", R"({"name":"geo","version":"1.2.0","language":"c","description":"","author":"","license":"","files":[{"path":"geo.h","sha256":")" + std::string(64, 'a') + R"(","size":3}],"dependencies":{},"minFirmware":"1.20.0"})");
    const auto v = sys::versionList(&fs);
    CHECK(v.size() == 6 && v[0].first == "PicoCalc FX" && !v[0].second.empty());
    CHECK(v[1].first == "LIB geo" && v[1].second == "1.2.0");
    CHECK(v[2].first == "Message: Italiano" && v.back().first == "Menu: English");
    CHECK(sys::versionList(nullptr).size() == 5);
}
// ---- RESET
void resetTable() {
    using sys::ResetOp;
    struct Row { ResetOp op; bool setup, main, addIn, language, storage; };
    const Row rows[] = {{ResetOp::Setup, true, false, false, false, false}, {ResetOp::Main, true, true, false, false, false}, {ResetOp::AddIn, false, false, true, false, false},
                        {ResetOp::Storage, false, false, false, false, true}, {ResetOp::AddInStorage, false, false, true, false, true}, {ResetOp::MainStorage, true, true, false, false, true},
                        {ResetOp::All, true, true, true, true, true}, {ResetOp::Language, false, false, false, true, false}};
    for (const Row& r : rows) {
        const auto s = sys::resetScope(r.op);
        CHECK(s.setup == r.setup && s.main == r.main && s.addIn == r.addIn && s.language == r.language && s.storage == r.storage);
        const auto w = fixture::filled();
        w->system.message = sys::Language::English;
        w->system.autoOff = 1;
        sys::resetWorkspace(*w, r.op);
        CHECK((w->settings.angle == AngleMode::Radians) == r.setup);
        CHECK(w->matrices.mat[0].empty() == r.main && w->strings[19].empty() == r.main && w->history.empty() == r.main);
        CHECK((w->system.message == sys::Language::Italian) == r.language);
        const bool all = r.op == ResetOp::All;
        CHECK(w->settings.wifiPassword.empty() == all && w->system.userName.empty() == all && w->system.firstRun == all && (w->system.autoOff == 0) == all);
        const auto back = std::make_unique<Workspace>();
        const auto record = serializeWorkspace(*w);
        CHECK(deserializeWorkspace(record.data(), record.size(), *back) && back->system == w->system);
    }
    CHECK_EQ_STR(sys::resetName(ResetOp::MainStorage), "M&S");
}
void resetStaysInside() {
    using sys::ResetOp;
    files::RamFileSystem fs;
    for (const char* p : {"PICOCALC/EACT/A.pceact", "PICOCALC/CODE/C/a.c", "PICOCALC/LIB/C/geo/library.json", "PICOCALC/LIBDATA/C/x.dat", "DCIM/foto.jpg", "PICOCALC2/x.txt"}) fixture::put(fs, p, "x");
    CHECK(sys::resetPaths(fs, ResetOp::Main).empty() && sys::resetPaths(fs, ResetOp::Language).empty());
    CHECK((sys::resetPaths(fs, ResetOp::AddIn) == std::vector<std::string>{"PICOCALC/LIB", "PICOCALC/LIBDATA"}));
    CHECK((sys::resetPaths(fs, ResetOp::Storage) == std::vector<std::string>{"PICOCALC/CODE", "PICOCALC/EACT"}));
    CHECK(sys::resetPaths(fs, ResetOp::All).size() == 4);
    smem::RemoveTree t(fs, sys::resetPaths(fs, ResetOp::All));
    step::Budget all;
    CHECK(t.step(all) && t.status() == Status::Ok);
    CHECK(fixture::there(fs, "DCIM/foto.jpg") && fixture::there(fs, "PICOCALC2/x.txt") && !fixture::there(fs, "PICOCALC/EACT") && !fixture::there(fs, "PICOCALC/LIB"));
}
void resetAtomic() {
    // Corrente persa in un punto qualsiasi del salvataggio: il record e' quello vecchio o quello nuovo.
    const auto old = fixture::filled();
    const auto oldRecord = serializeWorkspace(*old);
    const auto next = fixture::filled();
    sys::resetWorkspace(*next, sys::ResetOp::Main);
    const auto newRecord = serializeWorkspace(*next);
    std::size_t sawOld = 0, sawNew = 0;
    for (std::size_t cut = 0; cut < 80'000; cut += 997) {
        storage::RamFlash flash(128 * 1024);
        storage::RecordStore store(flash);
        CHECK(store.save(oldRecord));
        flash.failAfter(cut);
        (void)store.save(newRecord);
        flash.powerOn();
        std::vector<std::uint8_t> got;
        storage::RecordStore again(flash);
        CHECK(again.load(got) && (got == oldRecord || got == newRecord));
        (got == newRecord ? sawNew : sawOld)++;
    }
    CHECK(sawOld > 0 && sawNew > 0);
}
// ---- nome utente
void userPassword() {
    sys::State s;
    CHECK(sys::checkPassword(s, "qualsiasi") && !sys::userRegistered(s));       // senza password registrata non si chiede
    s.userName = "Io";
    sys::setPassword(s, "abc 1234", {1, 2, 3});
    CHECK(sys::userRegistered(s) && sys::checkPassword(s, "abc 1234"));
    for (const char* bad : {"", "abc 123", "abc 1235", "ABC 1234", "abc 12345"}) CHECK(!sys::checkPassword(s, bad));
    sys::clearUser(s);
    CHECK(s == sys::State{});
}
void userLimits() {
    CHECK(sys::validUserText("") && sys::validUserText(std::string(19, 'x')) && !sys::validUserText(std::string(20, 'x')) && !sys::validUserText("citt\xC3\xA0"));
    CHECK(!sys::validPassword("") && sys::validPassword("12345678") && !sys::validPassword("123456789"));
    sys::State s;
    s.userName = std::string(19, 'a'); s.organization = std::string(19, 'b'); s.autoOff = 2; s.backlight = 3; s.menu = sys::Language::English; s.exam = true;
    std::vector<std::uint8_t> d;
    sys::encode(s, d);
    sys::State t;
    CHECK(sys::decode(t, d.data(), d.size()) && t == s);
    for (std::size_t n = 0; n < d.size(); ++n) CHECK(!sys::decode(t, d.data(), n));
    auto bad = d; bad[0] = 9;
    CHECK(!sys::decode(t, bad.data(), bad.size()) && t == s);
}
void userPasswordHash() {
    sys::State a, b;
    sys::setPassword(a, "segreta", {1}); sys::setPassword(b, "segreta", {2});
    CHECK(a.hash != b.hash);                                                    // il sale cambia l'impronta
    const auto w = std::make_unique<Workspace>();
    w->system = a;
    const auto record = serializeWorkspace(*w);
    CHECK(std::string(record.begin(), record.end()).find("segreta") == std::string::npos);
    sys::strip(a);
    CHECK(!a.hasPassword && a.hash == sys::State{}.hash);
}
} // namespace

int main() {
    brightnessSteps(); powerOptions(); powerMachine(); powerInhibit(); powerOffPath(); translationsComplete(); versionList();
    resetTable(); resetStaysInside(); resetAtomic(); userPassword(); userLimits(); userPasswordHash();
    return testutil::finish("system_manager_test");
}
