// v1.24.0 (solo Pimoroni Pico Plus 2 W): protezione per chi passa da una
// versione <= v1.22.1 direttamente alla v1.24.0 (ANALISI_FONTI_v1.24.0 §3).
//  - flash della v1.22.1 non migrata (la flash REALE della fixture, scritta dalla
//    v1.22.1) -> avviso a schermo intero e flash identica byte per byte, anche
//    dopo DIAG, autosalvataggio e piu' avvii;
//  - flash migrata dalla v1.23.0 (superblocco cancellato, sezione 0x0001 con la
//    migrazione finita) -> nessun avviso;
//  - flash vuota -> nessun avviso;
//  - superblocco con dati non LittleFS -> avviso; regione spenta (immagine sopra
//    0x401000) -> nessun avviso e "controllo non attivo";
//  - record della v1.8.0 non importato -> avviso (solo se il record nuovo manca).
#include "app_rig.hpp"
#include "board_config.hpp"
#include "old_flash.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "fixtures/littlefs_v1_22_1_plus.inc"

using namespace fx;
namespace cfg = board::config;
using oldflash::Area;

namespace {
const char* const kNotice =
    "Ci sono file della flash interna di una versione \xE2\x89\xA4 1.22.1 non ancora copiati: installa la v1.23.0, "
    "avviala con la microSD e poi torna alla v1.24.0";

void loadFixture(storage::RamFlash& flash) {
    std::fill(flash.raw().begin(), flash.raw().end(), 0xFF);
    for (const FixtureBlock& b : kV1221Blocks) std::memcpy(flash.raw().data() + std::size_t{b.index} * 4096, kV1221Data + b.offset, b.length);
}
void blank(storage::RamFlash& flash) { std::fill(flash.raw().begin(), flash.raw().end(), 0xFF); }
void putRecord(const std::vector<std::uint8_t>& blob) {
    storage::RecordStore store(board::storageFlash());
    CHECK(store.eraseAll());
    if (!blob.empty()) CHECK(store.save(blob));
}
// Il record della v1.23.0 dopo la migrazione: sezione 0x0001 con "finita" e i conteggi.
std::vector<std::uint8_t> migratedRecord() {
    Workspace ws;
    std::vector<std::uint8_t> d{1};
    for (std::uint32_t v : {7u, 2u, 1u, 0u, 3u}) for (int k = 0; k < 4; ++k) d.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
    d.push_back(8); d.push_back(0);
    for (char ch : std::string("FLASHOLD")) d.push_back(static_cast<std::uint8_t>(ch));
    for (int k = 0; k < 4; ++k) d.push_back(static_cast<std::uint8_t>(0x12345678u >> (8 * k)));
    ws.preservedSections.push_back(RecordSection{0x0001, 1, d});
    return serializeWorkspace(ws);
}
std::string intLine(testrig::Rig& r) {
    r.home(); r.key(pckey::F10);
    auto* sys = r.active<app::SystemApp>();
    CHECK(sys != nullptr);
    if (!sys) return {};
    r.key(pckey::F2);                                                     // DIAG
    std::string line;
    for (const auto& l : sys->diagnostics()) if (l.second.rfind("INT flash \xE2\x89\xA4", 0) == 0) line = l.second;
    r.key(pckey::Esc); r.key(pckey::Esc);
    r.home();
    return line;
}
bool noticeShown(testrig::Rig& r) {
    auto* sys = r.active<app::SystemApp>();
    return r.fw.apps().activeId() == app::AppId::System && sys && sys->oldFlashNotice() == kNotice;
}
// Un FlashDevice di 8 KiB in RAM che conta le scritture tentate.
class Probe final : public storage::FlashDevice {
public:
    std::vector<std::uint8_t> data = std::vector<std::uint8_t>(cfg::kLegacyFsSuperblockBytes, 0xFF);
    bool failRead{false};
    int writes{0};
    std::size_t size() const override { return data.size(); }
    std::size_t eraseSize() const override { return 4096; }
    std::size_t programSize() const override { return 256; }
    bool read(std::size_t o, void* d, std::size_t n) override {
        if (failRead || o + n > data.size()) return false;
        std::memcpy(d, data.data() + o, n);
        return true;
    }
    bool erase(std::size_t, std::size_t) override { ++writes; return false; }
    bool program(std::size_t, const void*, std::size_t) override { ++writes; return false; }
};
} // namespace

int main() {
    board::init();
    auto& model = board::host::legacyFileFlashModel();

    // ================================================================ classificazione del superblocco
    {
        CHECK(oldflash::probeSuperblock(nullptr) == Area::Off);
        Probe p;
        CHECK(oldflash::probeSuperblock(&p) == Area::Blank);
        std::memcpy(p.data.data() + 8, "littlefs", 8);
        CHECK(oldflash::probeSuperblock(&p) == Area::LittleFs);
        std::fill(p.data.begin(), p.data.end(), 0xFF);
        std::memcpy(p.data.data() + 4096 + 8, "littlefs", 8);                // la copia valida nel blocco 1
        CHECK(oldflash::probeSuperblock(&p) == Area::LittleFs);
        std::fill(p.data.begin(), p.data.end(), 0xFF);
        p.data[5000] = 0x00;                                                  // un solo byte scritto
        CHECK(oldflash::probeSuperblock(&p) == Area::Data);
        std::memcpy(p.data.data() + 100 + 8, "littlefs", 8);                  // la firma fuori posto non conta
        CHECK(oldflash::probeSuperblock(&p) == Area::Data);
        p.failRead = true;
        CHECK(oldflash::probeSuperblock(&p) == Area::Off);
        CHECK(p.writes == 0);
        Probe small; small.data.resize(4096);
        CHECK(oldflash::probeSuperblock(&small) == Area::Off);
        // la finestra della scheda (host come dispositivo) rifiuta ogni scrittura
        storage::FlashDevice* sb = board::oldFlashSuperblock();
        CHECK(sb && sb->size() == cfg::kLegacyFsSuperblockBytes);
        const std::uint8_t z[256] = {};
        CHECK(sb && !sb->erase(0, 4096) && !sb->program(0, z, sizeof z));
    }

    // ================================================================ testi
    {
        oldflash::Report r;
        CHECK(!r.warn() && !r.active() && oldflash::noticeText(r).empty());
        r.superblock = Area::Blank;
        CHECK(!r.warn() && r.active() && oldflash::noticeText(r).empty());
        CHECK(oldflash::diagLine(r).find("nessun file da copiare") != std::string::npos);
        r.superblock = Area::LittleFs;
        CHECK(r.warn() && oldflash::noticeText(r) == kNotice);
        r.superblock = Area::Data;
        CHECK(r.warn() && oldflash::noticeText(r) == kNotice);
        r.superblock = Area::Off; r.v180 = true;
        CHECK(r.warn() && oldflash::noticeText(r).find("v1.8.0") != std::string::npos);
        CHECK(oldflash::diagLine(r).find("controllo non attivo") != std::string::npos);
    }

    // ================================================================ record della v1.8.0 (sola lettura)
    {
        storage::RamFlash v180(cfg::kLegacyRecordSize);
        Workspace empty;
        {
            storage::RecordStore old(v180);
            CHECK(old.save({1, 2, 3, 4}));
        }
        const auto before = v180.raw();
        const std::size_t writes = v180.writes();
        oldflash::Report r = oldflash::check(nullptr, &v180, false, empty);
        CHECK(r.recordRegion && r.v180 && r.warn());
        r = oldflash::check(nullptr, &v180, true, empty);                    // il record nuovo c'e': gia' importato
        CHECK(r.recordRegion && !r.v180 && !r.warn());
        storage::RamFlash none(cfg::kLegacyRecordSize);
        blank(none);
        r = oldflash::check(nullptr, &none, false, empty);
        CHECK(r.recordRegion && !r.v180 && !r.warn());
        CHECK(v180.raw() == before && v180.writes() == writes);
    }

    // ================================================================ 1. flash della v1.22.1 non migrata: avviso, nulla scritto
    {
        loadFixture(model);
        putRecord(std::vector<std::uint8_t>(kV1221Record, kV1221Record + sizeof kV1221Record));
        const std::vector<std::uint8_t> before = model.raw();
        const std::size_t writes = model.writes();
        board::host::setFileSystem(nullptr);                                  // senza microSD: la v1.23.0 non partirebbe
        {
            testrig::Rig r;
            r.closeError();
            CHECK(r.fw.loadedFromFlash());
            CHECK(noticeShown(r));
            r.fw.draw(board::graphics());
            CHECK(model.raw() == before);
            r.key(pckey::F2); r.key(pckey::Down);                             // gli altri tasti non chiudono l'avviso
            CHECK(noticeShown(r));
            r.key(pckey::Esc);                                                // EXIT: menu principale
            CHECK(r.fw.apps().activeId() == app::AppId::MainMenu);
            const std::string line = intLine(r);
            CHECK(line.find("LittleFS con file non copiati") != std::string::npos);
            r.ws().settings.lcdBacklight = 77; r.fw.apps().context().markDirty();
            board::host::advance(5000); r.settle();                           // autosalvataggio nel record nuovo
            CHECK(model.raw() == before && model.writes() == writes);
        }
        {
            testrig::Rig again;                                               // ogni avvio, finche' i file restano
            again.closeError();
            CHECK(again.ws().settings.lcdBacklight == 77 && noticeShown(again));
        }
        board::host::setFileSystem(&board::host::ramCard());
        {
            testrig::Rig withSd;                                              // con la microSD: stesso avviso, nessuna copia
            CHECK(noticeShown(withSd));
            withSd.key(pckey::Esc);
            withSd.settle();
            CHECK(withSd.fw.apps().activeId() == app::AppId::MainMenu);
        }
        CHECK(model.raw() == before && model.writes() == writes);
        board::host::setFileSystem(&board::host::ramCard());
    }

    // ================================================================ 2. flash migrata dalla v1.23.0: nessun avviso
    {
        loadFixture(model);
        std::fill(model.raw().begin(), model.raw().begin() + cfg::kLegacyFsSuperblockBytes, 0xFF);   // superblocco cancellato
        putRecord(migratedRecord());
        const std::vector<std::uint8_t> before = model.raw();
        testrig::Rig r;
        CHECK(r.fw.apps().activeId() == app::AppId::MainMenu && r.fw.apps().context().oldFlashNotice.empty());
        CHECK(r.fw.apps().context().oldFlash.superblock == Area::Blank && r.fw.apps().context().oldFlash.archive &&
              r.fw.apps().context().oldFlash.migrated && r.fw.apps().context().oldFlash.copied == 7);
        const std::string line = intLine(r);
        CHECK(line.find("nessun file da copiare") != std::string::npos && line.find("migrazione v1.23.0 finita (7 copiati, 2 uguali, 1 conflitti)") != std::string::npos);
        CHECK(model.raw() == before);
    }

    // ================================================================ 3. flash vuota (modulo che non ha mai avuto la v1.22.1)
    {
        blank(model);
        putRecord({});
        testrig::Rig r;
        CHECK(r.fw.apps().activeId() == app::AppId::MainMenu && r.fw.apps().context().oldFlashNotice.empty());
        CHECK(r.fw.apps().context().oldFlash.superblock == Area::Blank && !r.fw.apps().context().oldFlash.warn());
    }

    // ================================================================ 4. superblocco con dati non LittleFS: avviso
    {
        blank(model);
        model.raw()[4100] = 0x5A;
        putRecord({});
        testrig::Rig r;
        r.closeError();
        CHECK(noticeShown(r) && r.fw.apps().context().oldFlash.superblock == Area::Data);
        r.key(pckey::Esc);
        CHECK(intLine(r).find("dati non riconosciuti") != std::string::npos);
    }

    // ================================================================ 5. regione spenta (immagine sopra 0x401000): nessun avviso
    {
        loadFixture(model);
        putRecord({});
        board::host::setOldFlashSuperblock(nullptr);
        board::host::setFileSystem(nullptr);
        {
            testrig::Rig r;
            r.closeError();
            CHECK(r.fw.apps().activeId() == app::AppId::MainMenu && !r.fw.apps().context().oldFlash.active());
            CHECK(intLine(r).find("controllo non attivo") != std::string::npos);
        }
        board::host::resetOldFlashSuperblock();
        board::host::setFileSystem(&board::host::ramCard());
        blank(model);
    }

    // ================================================================ 6. sezione 0x0001 della v1.23.0 conservata byte per byte
    {
        const std::vector<std::uint8_t> blob = migratedRecord();
        Workspace ws;
        CHECK(deserializeWorkspace(blob.data(), blob.size(), ws));
        const RecordSection* sec = nullptr;
        for (const RecordSection& s : ws.preservedSections) if (s.id == 0x0001) sec = &s;
        CHECK(sec != nullptr && sec->version == 1 && sec->data.size() == 35);
        const std::vector<std::uint8_t> again = serializeWorkspace(ws);
        CHECK(again == blob);                                                 // riscritta identica
        // ...anche dopo l'autosalvataggio del firmware (ritorno alla v1.23.0 possibile)
        blank(model);
        putRecord(blob);
        {
            testrig::Rig r;
            r.ws().settings.lcdBacklight = 55; r.fw.apps().context().markDirty();
            board::host::advance(5000); r.settle();
            CHECK(r.fw.saves() >= 1);
        }
        std::vector<std::uint8_t> saved;
        CHECK(storage::RecordStore(board::storageFlash()).load(saved));
        Workspace back;
        CHECK(deserializeWorkspace(saved.data(), saved.size(), back) && back.settings.lcdBacklight == 55);
        bool same = false;
        for (const RecordSection& s : back.preservedSections) if (s.id == 0x0001) same = sec && s == *sec;
        CHECK(same);
    }

    // ================================================================ 7. record della v1.8.0 dal firmware: avviso, niente salvataggi
    {
        blank(model);
        putRecord({});
        storage::RamFlash v180(cfg::kLegacyRecordSize);
        {
            storage::RecordStore old(v180);
            CHECK(old.save(serializeWorkspace(Workspace{})));
        }
        const auto before = v180.raw();
        {
            testrig::Rig r(&v180);
            CHECK(r.fw.apps().activeId() == app::AppId::System && r.fw.storageLocked());
            auto* sys = r.active<app::SystemApp>();
            CHECK(sys && sys->oldFlashNotice().find("v1.8.0 non ancora importato") != std::string::npos);
            r.key(pckey::Esc);
            CHECK(intLine(r).find("workspace della v1.8.0 non importato") != std::string::npos);
            r.ws().settings.lcdBacklight = 33; r.fw.apps().context().markDirty();
            board::host::advance(5000); r.settle();
            CHECK(r.fw.saves() == 0);
        }
        std::vector<std::uint8_t> none;
        CHECK(!storage::RecordStore(board::storageFlash()).load(none));      // la v1.23.0 puo' ancora importarlo
        CHECK(v180.raw() == before);
    }

    // ================================================================ 8. DIAG FLS non tocca la flash vecchia
    {
        loadFixture(model);
        putRecord({});
        const std::vector<std::uint8_t> before = model.raw();
        const std::size_t writes = model.writes();
        testrig::Rig r;
        r.closeError();
        r.key(pckey::Esc);                                                    // chiude l'avviso
        r.home(); r.key(pckey::F10);
        auto* sys = r.active<app::SystemApp>();
        CHECK(sys != nullptr);
        r.key(pckey::F2);
        bool fls = false;
        if (sys) for (const auto& l : sys->diagnostics()) fls = fls || (l.second.rfind("FLS ", 0) == 0 && l.first);
        CHECK(fls);
        CHECK(model.raw() == before && model.writes() == writes);
        blank(model);
    }
    return testutil::finish("old_flash_test");
}
