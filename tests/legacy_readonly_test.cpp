// v1.23.0 (solo Pimoroni Pico Plus 2 W): il lettore del LittleFS della v1.22.1
// compilato come nel firmware della Plus, con LFS_READONLY (lfs.c senza le funzioni
// di scrittura: lfs_format, lfs_file_write, lfs_remove... non esistono qui). Eseguibile
// a parte (lfs.c, lfs_util.c, legacy_fs.cpp, storage.cpp, sha256.cpp), senza fxai_core,
// che sull'host ha LittleFS completo per scrivere le immagini di prova.
// Legge la flash REALE della v1.22.1 (tests/fixtures/littlefs_v1_22_1_plus.inc) e
// ritrova ogni file identico (SHA-256), senza mai scrivere nel modello della flash.
#include "legacy_fs.hpp"
#include "lfs.h"
#include "sha256.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "fixtures/littlefs_v1_22_1_plus.inc"

#ifndef LFS_READONLY
#error "legacy_readonly_test va compilato con LFS_READONLY, come il firmware della Pimoroni Pico Plus 2 W"
#endif

using namespace fx;
namespace {
class Counting final : public storage::FlashDevice {
public:
    explicit Counting(storage::FlashDevice& b) : b_(b) {}
    std::size_t size() const override { return b_.size(); }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { ++reads; return b_.read(o, d, n); }
    bool erase(std::size_t, std::size_t) override { ++writes; return false; }
    bool program(std::size_t, const void*, std::size_t) override { ++writes; return false; }
    int reads{0}, writes{0};
private:
    storage::FlashDevice& b_;
};
void walk(fmig::LegacyFs& fs, const std::string& dir, std::map<std::string, std::string>& out) {
    std::vector<files::Entry> es;
    if (fs.list(dir.empty() ? "/" : dir, es) != files::Status::Ok) return;
    for (const auto& e : es) {
        const std::string p = dir.empty() ? e.name : dir + "/" + e.name;
        if (e.directory) { walk(fs, p, out); continue; }
        std::unique_ptr<files::Reader> r;
        if (fs.openRead(p, r) != files::Status::Ok) { out[p] = "<illeggibile>"; continue; }
        crypto::Sha256 h;
        std::uint8_t buf[700];
        std::size_t got = 0, total = 0;
        while (r->read(buf, sizeof buf, got) == files::Status::Ok && got) { h.update(buf, got); total += got; }
        out[p] = h.hex();
        if (total != e.size) out[p] = "<dimensione>";
    }
}
} // namespace

int main() {
    storage::RamFlash flash(2812u * 4096u);
    for (const FixtureBlock& b : kV1221Blocks) std::memcpy(flash.raw().data() + std::size_t{b.index} * 4096, kV1221Data + b.offset, b.length);
    const std::vector<std::uint8_t> before = flash.raw();
    Counting dev(flash);
    std::map<std::string, std::string> got;
    {
        fmig::LegacyFs fs(dev);
        CHECK(fs.mount() == fmig::LegacyFs::Mount::Ok && fs.blockCount() == 2812);
        walk(fs, "", got);
    }
    for (const FixtureFile& f : kV1221Files) {
        // NOTE.csv esiste solo come salvataggio interrotto (.tmp verificato + .bak)
        const std::string path = std::string(f.path) == "PICOCALC/CSV/NOTE.csv" ? std::string(f.path) + ".tmp" : std::string(f.path);
        ::testutil::report(got.count(path) && got[path] == f.sha256, "letto con LFS_READONLY", __FILE__, __LINE__, path);
    }
    CHECK(got.count("PICOCALC/CSV/NOTE.csv.bak") == 1);
    CHECK(dev.writes == 0 && dev.reads > 0 && flash.raw() == before);
    // un'area cancellata non si monta e non si formatta (nemmeno potrebbe: lfs_format non c'e')
    storage::RamFlash blank(2812u * 4096u);
    fmig::LegacyFs none(blank);
    CHECK(none.mount() == fmig::LegacyFs::Mount::Blank);
    return testutil::finish("legacy_readonly_test");
}
