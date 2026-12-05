// Board profile and flash layout (v1.9.0): partitions computed from the
// flash size never overlap, the last flash sector is never written (RP2350-E10
// UF2 workaround), the Pico 2 W keeps the v1.8.0 record location, records
// written by v1.8.0 (format 4) load unchanged. v1.24.0: on the Pico 2 W a v1.8.0
// workspace found at the old location is migrated once; the Pico Plus 2 W only
// reads it, warns and does not write its own record while it is there.
#include "app_rig.hpp"
#include "board_config.hpp"
#include "limits.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include <cstring>
#include <vector>

using namespace fx;
namespace cfg = board::config;

namespace {
const std::uint8_t kV180Record[] = {
#include "fixtures/workspace_v1_8_0.inc"
};
void checkV180(const Workspace& ws) {
    CHECK(ws.settings.angle == AngleMode::Degrees);
    CHECK(ws.memory.recall('A') == 5.0 && ws.memory.answer() == 42.0);
    CHECK(ws.history.size() == 1 && ws.history[0].expression == "40+2");
    CHECK(ws.functions[0].expr == "(x)^(2)-1" && ws.functions[1].expr == "2x+1");
    CHECK(ws.lists[0].size() == 3 && ws.lists[0][2] == 3.5);
    CHECK(ws.table.start == -2 && ws.table.step == 0.5);
    CHECK(ws.chat.size() == 1 && ws.chat[0].text == "Ciao");
    // fields added in v1.9.0 (format 5) take their defaults
    CHECK(ws.settings.fileStore == Settings::FileStore::MicroSd);
    // v1.14.0 (record v10): the 3D Graph list starts empty as on the fx-CG50, grid 25 points
    CHECK(ws.graph3d.set.fns[0].kind == g3d::Kind::None && ws.graph3d.set.window.xgrid == 25);
}
} // namespace

int main() {
    // ================================================================ flash layout
    CHECK(cfg::kFlashDiagOffset == cfg::kFirmwarePartitionBytes);
    CHECK(cfg::kFlashBtOffset + cfg::kFlashBtBytes == cfg::kFlashRecordOffset);
    CHECK(cfg::kFlashRecordOffset % cfg::kFlashSectorBytes == 0);
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.23.0: firmware [0, 0xEFC000), diagnostic sector right before BTstack;
    // BTstack, record store and the last sector where they were in v1.22.1.
    CHECK(cfg::kFlashSize == 16u * 1024u * 1024u && cfg::kHasPsram);
    CHECK(cfg::kFirmwarePartitionBytes == 0xEFC000u && cfg::kFlashDiagOffset == 0xEFC000u);
    CHECK(cfg::kFlashDiagOffset + cfg::kFlashSectorBytes == cfg::kFlashBtOffset && cfg::kFlashBtOffset == 0xEFD000u);
    CHECK(cfg::kFlashRecordOffset == 0xEFF000u && cfg::kFlashRecordSize == 1024u * 1024u);
    CHECK(cfg::kFlashRecordOffset + cfg::kFlashRecordSize == cfg::kFlashSize - cfg::kFlashTailGuardBytes);   // E10 guard
    // v1.24.0: the LittleFS of v1.9.0-v1.22.1 is not migrated any more; only its
    // 8 KiB superblock at the old address is read (old_flash.hpp), together with
    // the v1.8.0 record at 0x3E0000. No image ceiling: both windows switch off by
    // themselves once the image covers them (FlashRegion).
    CHECK(cfg::kLegacyFsOffset == 0x401000u && cfg::kLegacyFsSize == 11517952u && cfg::kLegacyFsSize / 4096u == 2812u);
    CHECK(cfg::kLegacyFsOffset + cfg::kLegacyFsSize == cfg::kFlashBtOffset);
    CHECK(cfg::kLegacyFsSuperblockBytes == 8192u);
    CHECK(cfg::kLegacyFsOffset + cfg::kLegacyFsSuperblockBytes < cfg::kFirmwarePartitionBytes);   // inside the image partition
    CHECK(cfg::kLegacyRecordOffset == 0x3E0000u && cfg::kLegacyRecordOffset + cfg::kLegacyRecordSize <= cfg::kLegacyFsOffset);
    {
        storage::FlashDevice* sb = board::oldFlashSuperblock();   // host: read-only window
        const std::uint8_t z[16] = {};
        CHECK(sb && sb->size() == cfg::kLegacyFsSuperblockBytes && !sb->erase(0, 4096) && !sb->program(0, z, sizeof z));
    }
    // budget: 90 % of the new partition, the percentage is not lowered
    CHECK(FXAI_FIRMWARE_PARTITION_BYTES == 15712256u);
    CHECK(cfg::kPsramCsPin == 47 && cfg::kGpioCount == 48 && cfg::kAdcBasePin == 40);
#else
    CHECK(cfg::kFirmwarePartitionBytes == 2u * 1024u * 1024u);
    CHECK(cfg::kFlashFsOffset == cfg::kFlashDiagOffset + cfg::kFlashSectorBytes);
    CHECK(cfg::kFlashFsOffset + cfg::kFlashFsSize == cfg::kFlashBtOffset);
    CHECK(cfg::kFlashFsSize % cfg::kFlashSectorBytes == 0);
    CHECK(cfg::kFlashSize == 4u * 1024u * 1024u && !cfg::kHasPsram);
    CHECK(cfg::kFlashRecordOffset == cfg::kFlashSize - 128u * 1024u);                 // v1.8.0 location
    CHECK(cfg::kFlashFsSize > 1800u * 1024u);
    CHECK(cfg::kPsramCsPin == -1 && cfg::kGpioCount == 30 && cfg::kAdcBasePin == 26);
#endif
    // ================================================================ flash chip check (wrong UF2)
    CHECK(cfg::flashBytesFromJedec(0xEF, 0x16) == 4u * 1024u * 1024u);     // W25Q32 (Pico 2 W)
    CHECK(cfg::flashBytesFromJedec(0xEF, 0x18) == 16u * 1024u * 1024u);    // W25Q128 class (Pico Plus 2 W)
    CHECK(cfg::flashBytesFromJedec(0xC8, 0x18) == 16u * 1024u * 1024u);    // GigaDevice, same encoding
    CHECK(cfg::flashBytesFromJedec(0xFF, 0x18) == 0 && cfg::flashBytesFromJedec(0x00, 0x00) == 0);   // no reply
    CHECK(cfg::flashBytesFromJedec(0x1F, 0x01) == 0);                      // other encoding: unknown
    CHECK(cfg::usableFlashBytes(0) == cfg::kFlashSize);                    // unknown chip: layout of the build
    CHECK(cfg::usableFlashBytes(64u * 1024u * 1024u) == cfg::kFlashSize);  // larger chip: layout of the build
    CHECK(cfg::usableFlashBytes(cfg::kFlashSize) == cfg::kFlashSize);
#if FXAI_BOARD_PICO_PLUS_2W
    {
        // The Plus image on a 4 MB chip: every storage region lies beyond it and
        // is disabled (also the read-only window on the old superblock); only the
        // (read-only) v1.8.0 location stays inside.
        const std::size_t limit = cfg::usableFlashBytes(4u * 1024u * 1024u);
        CHECK(limit == 4u * 1024u * 1024u);
        CHECK(cfg::kFlashDiagOffset + cfg::kFlashSectorBytes > limit && cfg::kFlashRecordOffset + cfg::kFlashRecordSize > limit);
        CHECK(cfg::kLegacyFsOffset + cfg::kLegacyFsSize > limit && cfg::kLegacyFsOffset + cfg::kLegacyFsSuperblockBytes > limit);
        CHECK(cfg::kLegacyRecordOffset + cfg::kLegacyRecordSize <= limit);
    }
#endif
    {
        const auto chip = board::flashChip();                              // simulated module: its own chip
        CHECK(chip.bytes == cfg::kFlashSize && chip.manufacturer == 0xEF);
    }
    // PicoCalc wiring identical on both modules (v1.8.0 driver values)
    CHECK(cfg::kLcdSck == 10 && cfg::kLcdMosi == 11 && cfg::kLcdMiso == 12 && cfg::kLcdCs == 13 && cfg::kLcdDc == 14 && cfg::kLcdReset == 15);
    CHECK(cfg::kKeyboardSda == 6 && cfg::kKeyboardScl == 7 && cfg::kKeyboardAddress == 0x1F && cfg::kKeyboardI2cHz == 10000);
    CHECK(cfg::kSdSck == 18 && cfg::kSdMosi == 19 && cfg::kSdMiso == 16 && cfg::kSdCs == 17 && cfg::kSdDetect == 22);
    CHECK(!cfg::gpioHasAdc(26) == cfg::kIsPicoPlus2W);                                  // GP26 is analog only on the RP2350A

    // ================================================================ record store and the reserved tail
    {
        // Pico 2 W geometry: 2 x 64 KB at the end of the flash, last 4 KB reserved.
        storage::RamFlash flash(128 * 1024);
        flash.setReservedTail(4096);
        storage::RecordStore store(flash);
        CHECK(store.capacity() == 64u * 1024u - 256u - 4096u);
        std::vector<std::uint8_t> big(store.capacity(), 0xA5), back;
        // Both slots are written alternately: neither save touches the last sector.
        for (int i = 0; i < 4; ++i) { big[0] = static_cast<std::uint8_t>(i); CHECK(store.save(big)); }
        bool tailBlank = true;
        for (std::size_t i = 128 * 1024 - 4096; i < 128 * 1024; ++i) tailBlank = tailBlank && flash.raw()[i] == 0xFF;
        CHECK(tailBlank);
        CHECK(store.load(back) && back == big);
        big.push_back(1);
        CHECK(!store.save(big));                                              // one byte too many
        // A record that an older firmware stored into the tail (v1.8.0 saves were
        // up to 65280 bytes) is still read.
        storage::RamFlash old(128 * 1024);
        std::vector<std::uint8_t> legacyBig(65000, 0x3C);
        {
            storage::RecordStore v180(old);                                   // no reserved tail: v1.8.0 behaviour
            CHECK(v180.save({1, 2, 3}) && v180.save(legacyBig));              // the second save goes to slot B
        }
        old.setReservedTail(4096);
        storage::RecordStore now(old);
        std::vector<std::uint8_t> got;
        CHECK(now.load(got) && got == legacyBig && now.activeSlot() == 1);
        // the device refuses writes into the tail even when asked directly
        CHECK(!old.erase(128 * 1024 - 4096, 4096));
        std::uint8_t page[256] = {};
        CHECK(!old.program(128 * 1024 - 256, page, 256));
    }

    // ================================================================ v1.8.0 record (format 4)
    {
        Workspace ws;
        CHECK(deserializeWorkspace(kV180Record, sizeof kV180Record, ws));
        checkV180(ws);
        // saved again in the current format (7 since v1.11.0) and read back with the new fields
        ws.settings.fileStore = Settings::FileStore::Internal;   // v1.23.0: on the Plus read back as microSD
        ws.graph3d.set.fns[2].kind = g3d::Kind::Z; ws.graph3d.set.fns[2].expr[0] = "x*y"; ws.graph3d.set.fns[2].selected = true;
        ws.graph3d.set.window.theta = 100;
        const auto blob = serializeWorkspace(ws);
        CHECK(blob[4] == workspaceRecordVersion() && blob[5] == 0);
        Workspace back;
        CHECK(deserializeWorkspace(blob.data(), blob.size(), back));
        CHECK(back.settings.fileStore == (cfg::kIsPicoPlus2W ? Settings::FileStore::MicroSd : Settings::FileStore::Internal) &&
              back.graph3d.set.fns[2].expr[0] == "x*y" &&
              back.graph3d.set.window.theta == 100);
        CHECK(back.lists[0] == ws.lists[0] && back.history.size() == 1);
        // corrupt 3D data is rejected like any other field
        Workspace bad = ws;
        bad.graph3d.set.window.xgrid = 200;
        const auto badBlob = serializeWorkspace(bad);
        Workspace sink;
        CHECK(!deserializeWorkspace(badBlob.data(), badBlob.size(), sink));
    }

#if FXAI_BOARD_PICO_PLUS_2W
    // ================================================================ v1.8.0 workspace on the Plus (v1.24.0): read only
    board::init();
    {
        storage::RamFlash legacy(128 * 1024);
        {
            storage::RecordStore old(legacy);
            CHECK(old.save(std::vector<std::uint8_t>(kV180Record, kV180Record + sizeof kV180Record)));
        }
        const auto legacyBefore = legacy.raw();
        const std::size_t legacyWrites = legacy.writes();
        storage::RecordStore(board::storageFlash()).eraseAll();               // no new record: v1.23.0 would import it
        for (int boot = 0; boot < 2; ++boot) {
            testrig::Rig r(&legacy);
            CHECK(!r.fw.loadedFromFlash() && !r.fw.migrated() && r.fw.storageLocked());
            CHECK(r.fw.apps().activeId() == app::AppId::System && r.fw.apps().context().oldFlash.v180);
            auto* sys = r.active<app::SystemApp>();                       // the notice moves into SYSTEM
            CHECK(sys && sys->oldFlashNotice().find("v1.8.0") != std::string::npos);
            r.key(pckey::Esc);
            CHECK(r.fw.apps().activeId() == app::AppId::MainMenu);
            r.ws().memory.store('B', 7.0);
            r.fw.apps().context().markDirty();
            board::host::advance(3000);
            r.settle();
            CHECK(r.fw.saves() == 0);                                         // the new record stays absent
            std::vector<std::uint8_t> blob;
            CHECK(!storage::RecordStore(board::storageFlash()).load(blob));
        }
        CHECK(legacy.raw() == legacyBefore && legacy.writes() == legacyWrites);   // the old store is never written
        // once a new record exists (written by v1.23.0 after the import) nothing is said
        {
            Workspace mine;
            mine.memory.store('A', 9.0);
            CHECK(storage::RecordStore(board::storageFlash()).save(serializeWorkspace(mine)));
        }
        {
            testrig::Rig r(&legacy);
            CHECK(r.fw.loadedFromFlash() && !r.fw.migrated() && !r.fw.storageLocked());
            CHECK(r.fw.apps().activeId() == app::AppId::MainMenu && r.fw.apps().context().oldFlashNotice.empty());
            CHECK(r.ws().memory.recall('A') == 9.0);
        }
        CHECK(legacy.raw() == legacyBefore);
        storage::RecordStore(board::storageFlash()).eraseAll();
    }
#else
    // ================================================================ migration of a v1.8.0 workspace
    board::init();
    {
        storage::RamFlash legacy(128 * 1024);
        {
            storage::RecordStore old(legacy);
            CHECK(old.save(std::vector<std::uint8_t>(kV180Record, kV180Record + sizeof kV180Record)));
        }
        const auto legacyBefore = legacy.raw();
        const std::size_t legacyWrites = legacy.writes();
        storage::RecordStore(board::storageFlash()).eraseAll();               // new store empty: first boot of v1.9.0
        {
            testrig::Rig r(&legacy);
            CHECK(r.fw.loadedFromFlash() && r.fw.migrated());
            checkV180(r.ws());
            r.settle();
            board::host::advance(3000);
            r.settle();                                                       // autosave to the new store
            CHECK(r.fw.saves() >= 1);
        }
        CHECK(legacy.raw() == legacyBefore && legacy.writes() == legacyWrites);   // the old store is never written
        {
            testrig::Rig r(&legacy);                                          // next boot: the new store wins
            CHECK(r.fw.loadedFromFlash() && !r.fw.migrated());
            checkV180(r.ws());
        }
        // an existing record is never replaced by the legacy one
        {
            testrig::Rig r(&legacy);
            r.ws().memory.store('A', 9.0);
            r.fw.apps().context().markDirty();
            board::host::advance(3000);
            r.settle();
        }
        {
            testrig::Rig r(&legacy);
            CHECK(!r.fw.migrated() && r.ws().memory.recall('A') == 9.0);
        }
        storage::RecordStore(board::storageFlash()).eraseAll();
    }
#endif
    return testutil::finish("board_profile_test");
}
