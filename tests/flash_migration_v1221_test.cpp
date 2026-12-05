// v1.23.0 (solo Pimoroni Pico Plus 2 W): la flash interna REALE della v1.22.1.
// La fixture tests/fixtures/littlefs_v1_22_1_plus.inc e' scritta dai sorgenti della
// v1.22.1 (main 0c84348, generatore gen_littlefs_v1_22_1.cpp.txt) con la geometria del
// dispositivo: LittleFS a 0x401000 di 2 812 blocchi, i file delle modalita' salvati con
// "Archivio file" = Flash interna, un salvataggio interrotto, e il record del workspace.
// Qui: aggiornamento alla v1.23.0 (il record si legge, l'archivio diventa microSD), copia
// sulla SD identica byte per byte (SHA-256), le modalita' riaprono i file dalla SD
// (anche dal firmware simulato, con eActivity che ritrova l'immagine del documento).
#include "app_rig.hpp"
#include "board_config.hpp"
#include "csv_io.hpp"
#include "eactivity.hpp"
#include "file_store.hpp"
#include "flash_migration.hpp"
#include "geometry.hpp"
#include "graph_file.hpp"
#include "legacy_fs.hpp"
#include "picture_plot.hpp"
#include "pict.hpp"
#include "program_mode.hpp"
#include "sha256.hpp"
#include "spreadsheet.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <cstring>
#include <string>
#include <vector>

#include "fixtures/littlefs_v1_22_1_plus.inc"

using namespace fx;
using files::Status;
namespace cfg = board::config;

namespace {
void loadFixture(storage::RamFlash& flash) {
    std::fill(flash.raw().begin(), flash.raw().end(), 0xFF);
    for (const FixtureBlock& b : kV1221Blocks) std::memcpy(flash.raw().data() + std::size_t{b.index} * 4096, kV1221Data + b.offset, b.length);
}
std::vector<std::uint8_t> readAll(files::FileSystem& fs, const std::string& p) {
    std::vector<std::uint8_t> d;
    if (files::readAll(fs, p, d, 1u << 20) != Status::Ok) d.clear();
    return d;
}
std::string sha(const std::vector<std::uint8_t>& d) { return crypto::sha256Hex(std::string_view(reinterpret_cast<const char*>(d.data()), d.size())); }
class ReadOnly final : public storage::FlashDevice {
public:
    explicit ReadOnly(storage::FlashDevice& b) : b_(b) {}
    std::size_t size() const override { return b_.size(); }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { return b_.read(o, d, n); }
    bool erase(std::size_t, std::size_t) override { return false; }
    bool program(std::size_t, const void*, std::size_t) override { return false; }
private:
    storage::FlashDevice& b_;
};
class Superblock final : public storage::FlashDevice {
public:
    explicit Superblock(storage::FlashDevice& b) : b_(b) {}
    std::size_t size() const override { return cfg::kLegacyFsSuperblockBytes; }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { return o + n <= size() && b_.read(o, d, n); }
    bool erase(std::size_t o, std::size_t n) override { return o + n <= size() && b_.erase(o, n); }
    bool program(std::size_t, const void*, std::size_t) override { return false; }
private:
    storage::FlashDevice& b_;
};
} // namespace

int main() {
    // ================================================================ il record della v1.22.1
    Workspace ws;
    CHECK(deserializeWorkspace(kV1221Record, sizeof kV1221Record, ws));
    CHECK(ws.settings.fileStore == Settings::FileStore::MicroSd);          // era "Flash interna": letto e ignorato
    CHECK(ws.graph.project == "SINE" && ws.eactivity.folder == "SCUOLA" && !ws.archive.migrated);
    {
        const auto again = serializeWorkspace(ws);
        Workspace back;
        CHECK(deserializeWorkspace(again.data(), again.size(), back) && back.settings.fileStore == Settings::FileStore::MicroSd);
    }

    // ================================================================ la flash della v1.22.1 e la copia
    storage::RamFlash flash(cfg::kLegacyFsSize);
    loadFixture(flash);
    const std::vector<std::uint8_t> image = flash.raw();
    ReadOnly ro(flash);
    Superblock sb(flash);
    {
        fmig::LegacyFs lfs(ro);
        CHECK(lfs.mount() == fmig::LegacyFs::Mount::Ok && lfs.blockCount() == 2812);
    }
    files::RamFileSystem sd(64u << 20);
    fmig::Migration m(&ro, &sb);
    CHECK(m.probe() == fmig::State::Pending);
    CHECK(m.files().size() == sizeof kV1221Files / sizeof kV1221Files[0] && m.problems().empty());
    CHECK(std::find(m.folders().begin(), m.folders().end(), "PICOCALC/EACT/VUOTA") != m.folders().end());
    CHECK(m.start(sd, ws, [] { return true; }) == Status::Ok);
    for (int i = 0; i < 100000; ++i) { step::Budget b(5, 0, nullptr); if (m.step(b)) break; }
    CHECK(m.outcome() == fmig::Outcome::Done && m.state() == fmig::State::Absent);
    CHECK(ws.archive.migrated && ws.archive.copied == m.files().size() && ws.archive.conflicts == 0);
    for (const FixtureFile& f : kV1221Files) {
        const auto d = readAll(sd, f.path);
        ::testutil::report(d.size() == f.size && sha(d) == f.sha256, "copiato identico (SHA-256)", __FILE__, __LINE__, f.path);
    }
    files::Entry e;
    CHECK(sd.stat("PICOCALC/EACT/VUOTA", e) == Status::Ok && e.directory);
    CHECK(sd.stat("PICOCALC/CSV/NOTE.csv.tmp", e) == Status::NotFound && sd.stat("PICOCALC/CSV/NOTE.csv.bak", e) == Status::NotFound);
    // la flash: solo il superblocco cancellato
    for (std::size_t i = 0; i < 8192; i += 512) CHECK(flash.raw()[i] == 0xFF);
    CHECK(std::equal(image.begin() + 8192, image.end(), flash.raw().begin() + 8192));

    // ================================================================ i formati della v1.22.1 si riaprono dalla SD
    {
        const auto g = readAll(sd, "PICOCALC/GRAPH/SINE.pcgraph");
        graphfile::Project p;
        CHECK(graphfile::decode(std::string(g.begin(), g.end()), p).empty() && p.functions[0].expr == "sin(x)" &&
              p.settings.background == 3 && p.overlay == "PICOCALC/CAPT/CAPT01.pcpict");
        for (const char* pic : {"PICOCALC/PICT/PICT03.pcpict", "PICOCALC/PICT/IMG.pcpict", "PICOCALC/PICT/sfondi/BG.pcpict", "PICOCALC/CAPT/CAPT01.pcpict"}) {
            const auto d = readAll(sd, pic);
            pict::Image img;
            ::testutil::report(pict::parse(d.data(), d.size(), img).empty() && img.width == 64, "immagine", __FILE__, __LINE__, pic);
        }
        const auto l = readAll(sd, "PICOCALC/CSV/LISTE.csv");
        const csv::Table t = csv::decode(l.data(), l.size(), csv::Format{}, 999, 26);
        CHECK(t.cols >= 2 && t.rows == 3 && t.at(2, 0) == 3 && t.at(1, 1) == 6);
        for (const char* doc : {"PICOCALC/EACT/FISICA.pceact", "PICOCALC/EACT/SCUOLA/A/B/ESAME.pceact"}) {
            std::vector<std::uint8_t> payload;
            eact::Document d;
            CHECK(files::decodeTypedFile(files::FileType::EActivity, readAll(sd, doc), payload) == Status::Ok &&
                  eact::decode(payload.data(), payload.size(), d) && d.lines.size() == 3 && d.lines[1].kind == eact::LineKind::Picture);
            // il riferimento per nome resta valido: l'immagine e' in PICT o CAPT con lo stesso nome
            const std::string img = d.lines.size() > 1 ? d.lines[1].text : std::string();
            CHECK(sd.stat(files::join(files::PictFolder, img), e) == Status::Ok || sd.stat(files::join(files::CaptureFolder, img), e) == Status::Ok);
        }
        std::vector<std::uint8_t> payload;
        files::TypedStore store(sd);
        CHECK(store.open(files::FileType::Spreadsheet, "CONTI.pcsheet", payload) == Status::Ok);
        sheet::State s;
        CHECK(sheet::decode(s, payload.data(), payload.size()) && s.sheet.cell(sheet::Ref{1, 1}) && s.sheet.cell(sheet::Ref{1, 1})->input == "=A1*3");
        CHECK(store.open(files::FileType::Geometry, "TRIANG.pcgeo", payload) == Status::Ok);
        geo::State gs;
        CHECK(geo::decode(gs, payload.data(), payload.size()) && gs.background == "IMG.pcpict" && sd.stat("PICOCALC/PICT/IMG.pcpict", e) == Status::Ok);
        CHECK(store.open(files::FileType::PicturePlot, "PALLA.pcplot", payload) == Status::Ok);
        pplot::State ps;
        CHECK(pplot::decode(ps, payload.data(), payload.size()) && ps.background == "CAPT01.pcpict");
        for (files::FileType t2 : {files::FileType::DynaGraph, files::FileType::Recursion, files::FileType::Conic, files::FileType::Financial}) {
            std::vector<files::TypedEntry> list;
            CHECK(store.list(t2, list) == Status::Ok && list.size() == 1 && store.open(t2, list[0].file, payload) == Status::Ok);
        }
        const auto pr = readAll(sd, "PICOCALC/PROG/VECCHIO.pcprog");
        prog::Dialect dl{};
        CHECK(progmode::decodeProgram(std::string(pr.begin(), pr.end()), prog::Dialect::Cpp, dl) == "int main(void) { return 0; }\n" && dl == prog::Dialect::C);
    }

#if !FXAI_SERVICE_OLDFLASH   // v1.24.0: all'avvio vale l'avviso in sola lettura (old_flash_test); file tolto nella fase 2
    // ================================================================ dal firmware: aggiornamento con la SD inserita
    {
        board::init();
        loadFixture(board::host::legacyFileFlashModel());
        {
            storage::RecordStore store(board::storageFlash());
            CHECK(store.eraseAll() && store.save(std::vector<std::uint8_t>(kV1221Record, kV1221Record + sizeof kV1221Record)));
        }
        auto& card = static_cast<files::RamFileSystem&>(board::host::ramCard());
        testrig::Rig r;                                                       // primo avvio della v1.23.0
        CHECK(r.fw.loadedFromFlash() && r.ws().settings.fileStore == Settings::FileStore::MicroSd);
        CHECK(r.fw.migration() && r.fw.migration()->state() == fmig::State::Absent && r.ws().archive.migrated);
        for (const FixtureFile& f : kV1221Files) ::testutil::report(sha(readAll(card, f.path)) == f.sha256, "dal firmware", __FILE__, __LINE__, f.path);
        r.key(pckey::Esc);                                                    // chiude SYSTEM > FLASH
        CHECK(r.fw.apps().activeId() == app::AppId::MainMenu);
        // Graph: il progetto SINE aperto (dal record) e il suo overlay si leggono dalla SD
        r.type("5");
        CHECK(!r.error() && r.active<app::GraphApp>() != nullptr && r.ws().graph.project == "SINE");
        r.home();
        // eActivity: la cartella SCUOLA del record, poi il documento con la sua immagine
        r.type("3");
        auto* ea = r.active<app::EActivityApp>();
        CHECK(ea && ea->folder() == "SCUOLA");
        r.key(pckey::Esc);                                                    // alla radice
        int idx = -1;
        for (std::size_t i = 0; ea && i < ea->items().size(); ++i) if (ea->items()[i].name == "FISICA") idx = static_cast<int>(i);
        CHECK(idx >= 0);
        for (int i = 0; i < idx; ++i) r.key(pckey::Down);
        r.key(pckey::Enter);
        r.fw.draw(board::graphics());
        int green = 0;
        for (int y = 0; y < 320; ++y) for (int x = 0; x < 320; ++x) green += board::graphics().getPixel(x, y) == 0x07E0;
        CHECK(!r.error() && ea && ea->documentOpen() && green > 100);         // IMG.pcpict (verde e nero) ritrovata
        r.key(pckey::Esc); r.closeError(); r.home();
        // la v1.22.1 dopo il ritorno: il LittleFS non si monta (lo riformatterebbe vuoto)
        fmig::LegacyFs lfs(*board::legacyFileFlash());
        CHECK(lfs.mount() == fmig::LegacyFs::Mount::Blank);
        CHECK(board::host::legacyFileFlashModel().erase(0, cfg::kLegacyFsSize));
    }
#endif
    return testutil::finish("flash_migration_v1221_test");
}
