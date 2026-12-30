// SYSTEM (v1.9.0): DIAG runs the memory/PSRAM/allocator/flash/display tests
// next to the microSD, internal flash and GRAPH tests of v1.8.0; INFO shows
// the pools; the "Archivio file" setting selects microSD or internal flash.
// On the Pico Plus 2 W a missing PSRAM is reported as a failure (degraded
// mode); on the Pico 2 W it is simply "not present".
#include "app_rig.hpp"
#include "board_config.hpp"
#include "diagnostics.hpp"
#include "file_store.hpp"
#include "flash_fs.hpp"
#include "mem_pools.hpp"
#include "storage.hpp"
#include "system_info.hpp"
#include "test_util.hpp"
#include <cstring>
#include <string>

using namespace fx;
using SA = app::SystemApp;

namespace {
struct Summary { int fails{}; bool mem{}, psr{}, alc{}, fls{}, lcd{}, sd{}, intl{}, gph{}, intPending{}; std::string failText; };
Summary diagnose(testrig::Rig& r) {
    Summary s;
    r.home(); r.key(pckey::F10);
    auto* sys = r.active<SA>();
    CHECK(sys != nullptr);
    if (!sys) return s;
    r.key(pckey::F2);                                                     // DIAG
    for (const auto& l : sys->diagnostics()) {
        if (!l.first) { ++s.fails; s.failText += l.second + " | "; }
        const std::string& t = l.second;
        s.mem = s.mem || t.rfind("MEM ", 0) == 0;
        s.psr = s.psr || t.rfind("PSR ", 0) == 0;
        s.alc = s.alc || (t.rfind("ALC ", 0) == 0 && t.find(" 0 corruzioni") != std::string::npos);
        s.fls = s.fls || (t.rfind("FLS ", 0) == 0 && t.find("verifica OK") != std::string::npos);
        s.lcd = s.lcd || t.rfind("LCD ", 0) == 0;
        s.sd = s.sd || (t.rfind("SD  ", 0) == 0 && t.find("dati identici") != std::string::npos);
#if FXAI_BOARD_PICO_PLUS_2W
        // v1.24.0: INT guarda in sola lettura il superblocco del LittleFS delle versioni <= v1.22.1
        s.intl = s.intl || (t.rfind("INT flash \xE2\x89\xA4 v1.22.1", 0) == 0 && t.find("nessun file da copiare") != std::string::npos);
        s.intPending = s.intPending || (t.rfind("INT ", 0) == 0 && t.find("LittleFS con file non copiati") != std::string::npos);
#else
        s.intl = s.intl || (t.rfind("INT ", 0) == 0 && t.find("dati identici") != std::string::npos);
#endif
        s.gph = s.gph || (t.rfind("GPH ", 0) == 0 && t.find("radici") != std::string::npos);
    }
    r.key(pckey::Esc);
    return s;
}
} // namespace

int main() {
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    testrig::Rig r;
    // ---- complete DIAG with the board's memory as expected
    if (board::config::kHasPsram) mem::testing::simulatePsram(8u << 20);
    Summary s = diagnose(r);
    if (s.fails) std::printf("  unexpected failures: %s\n", s.failText.c_str());
    CHECK(s.fails == 0);
    CHECK(s.mem && s.psr && s.alc && s.fls && s.lcd && s.sd && s.intl && s.gph);
    // the test files are removed from both stores
    std::vector<files::Entry> list;
    if (board::host::ramCard().list("PICOCALC", list) == files::Status::Ok)
        for (const auto& e : list) CHECK(e.name != "DIAG");
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.23.0: no internal file system for the user. v1.24.0: INT only looks at the
    // superblock of the old LittleFS; FLS always runs on the diagnostic sector.
    CHECK(r.platform.internalFiles() == nullptr);
    {
        // a LittleFS of v1.22.1 with a file: FLS runs anyway, INT reports the files
        // that were not copied (failure line) and nothing is written in the old area
        auto& model = board::host::legacyFileFlashModel();
        {
            files::LittleFsFileSystem old(model);                             // as written by v1.22.1
            CHECK(old.makeDirs("PICOCALC/GRAPH") == files::Status::Ok);
            const std::uint8_t data[3] = {1, 2, 3};
            CHECK(files::writeAtomic(old, "PICOCALC/GRAPH/OLD.pcgraph", data, 3) == files::Status::Ok);
        }
        const std::vector<std::uint8_t> before = model.raw();
        const std::size_t writes = model.writes();
        const Summary p = diagnose(r);
        CHECK(p.fls && !p.intl && p.intPending && p.fails == 1);
        CHECK(model.raw() == before && model.writes() == writes);            // nothing written in the old area
        CHECK(model.erase(0, model.size()));                                  // back to a module that never ran v1.22.1
        const Summary q = diagnose(r);
        CHECK(q.fls && q.intl && !q.intPending && q.fails == 0);
    }
#else
    files::FileSystem* internal = r.platform.internalFiles();
    CHECK(internal != nullptr);
    if (internal && internal->list("PICOCALC", list) == files::Status::Ok)
        for (const auto& e : list) CHECK(e.name != "DIAG");
#endif

#if FXAI_MODE_CAS
    {
        // v1.33.0: DIAG › CAS esegue X1…X30 e lascia una riga con i millisecondi per ciascuno;
        // AC interrompe; il motore si richiude e la memoria torna.
        const std::size_t before = mem::stats(mem::Pool::PSRAM_BOARD).used;
        r.home(); r.key(pckey::F10);
        auto* sys = r.active<SA>();
        CHECK(sys != nullptr);
        r.key(pckey::F2); r.key(pckey::F3);
        for (int i = 0; i < 4; ++i) { (void)r.fw.apps().tick(); board::host::advance(1); }
        r.key(pckey::F1);                                                 // i tasti aspettano
        CHECK(sys->diagnostics().size() >= 1);
        CHECK(sys->diagnostics().back().second.find("Totale") == std::string::npos);
        for (int i = 0; i < 100000 && sys->diagnostics().back().second.find("Pila") == std::string::npos; ++i) { (void)r.fw.apps().tick(); board::host::advance(1); }
        CHECK(sys->diagnostics().size() == 48);              // v1.35.0: anche N1…N15
        for (const auto& l : sys->diagnostics()) CHECK(l.first && (l.second.find(" ms") != std::string::npos || l.second.find("Pila") == 0));
        CHECK(sys->diagnostics()[1].second.find("X1  ") == 0 && sys->diagnostics()[30].second.find("X30 ") == 0 && sys->diagnostics()[45].second.find("N15 ") == 0);
        r.key(pckey::F3);
        for (int i = 0; i < 3; ++i) { (void)r.fw.apps().tick(); board::host::advance(1); }
        r.key(pckey::Esc);
        CHECK(sys->diagnostics().back().second == "Interrotto con AC");
        r.key(pckey::F1); r.key(pckey::Esc);
        CHECK(mem::stats(mem::Pool::PSRAM_BOARD).used <= before + 4096);
    }
#endif
    // ---- flash chip line (MEM group and USB log): the module's chip, or a wrong UF2
    {
        char lines[24][sysinfo::kLineChars];
        auto has = [&](std::size_t n, const char* text) {
            for (std::size_t i = 0; i < n; ++i) if (std::strstr(lines[i], text)) return true;
            return false;
        };
        sysinfo::Hardware hw = r.platform.hardware();
        std::size_t n = sysinfo::formatMemory(sysinfo::collect(hw), lines, 24);
        CHECK(has(n, board::config::kIsPicoPlus2W ? "chip 16.0M (JEDEC EF 40 18)" : "chip 4.0M (JEDEC EF 40 16)"));
        hw.flashChipBytes = board::config::kFlashSize / 4;                // image built for a 4x larger flash
        n = sysinfo::formatMemory(sysinfo::collect(hw), lines, 24);
        CHECK(has(n, "UF2 errato"));
    }

    // ---- Pico Plus 2 W whose PSRAM did not pass its self-test: reported, the rest works
    if (board::config::kHasPsram) {
        mem::testing::simulatePsram(0);
        s = diagnose(r);
        CHECK(s.fails >= 2 && s.failText.find("PSRAM") != std::string::npos);
        CHECK(s.alc && s.fls && s.sd && s.intl && s.gph);
        mem::testing::simulatePsram(8u << 20);
    }

    // ---- INFO page with the pools
    r.home(); r.key(pckey::F10);
    r.key(pckey::F1);
    CHECK(!r.error());
    r.key(pckey::Esc);

    auto* sys = r.active<SA>();
    CHECK(sys != nullptr);
#if FXAI_BOARD_PICO_PLUS_2W
    // ---- v1.23.0: no "Archivio file" on the Plus: the ninth field is Wi-Fi SSID.
    // v1.24.0: F3 (FLASH of the v1.23.0 migration) is empty, as on the Pico 2 W.
    for (int i = 0; i < 8; ++i) r.key(pckey::Down);
    r.key(pckey::Right);
    CHECK(r.ws().settings.fileStore == Settings::FileStore::MicroSd);
    r.key(pckey::F3);
    CHECK(sys && sys->oldFlashNotice().empty() && !r.error() && r.active<SA>() != nullptr);
#else
    // ---- "Archivio file": Right on the choice switches to the internal flash
    for (int i = 0; i < 8; ++i) r.key(pckey::Down);                       // Input/Output, Angolo .. Luce tastiera -> Archivio file
    r.key(pckey::Right);
    CHECK(r.ws().settings.fileStore == Settings::FileStore::Internal);
    r.key(pckey::Left);
    CHECK(r.ws().settings.fileStore == Settings::FileStore::MicroSd);
#endif

    // ---- the allocator stress kernel on its own (host: single thread)
    const auto st = diag::allocatorStress(1234, 5000, 2048);
    CHECK(st.operations == 5000 && st.corruptions == 0 && st.allocations > 1000);
    CHECK(mem::checkIntegrity());
    mem::testing::reset();
    return testutil::finish("system_diag_test");
}
