// v1.23.0 (solo Pimoroni Pico Plus 2 W): che cosa va dove.
//  - Lo stato di lavoro non tocca mai la SD: autosalvataggio, apertura delle
//    modalita' (quelle che non mostrano un elenco di file), cronologia di
//    Run-Matrix e disegno fanno 0 operazioni sulla scheda (un FileSystem che le
//    conta al posto della microSD).
//  - Ogni modalita' che salva file salva e riapre dalla microSD, anche con un
//    record della v1.22.1 che diceva "Flash interna"; senza SD il messaggio dice
//    di inserirla, con la SD piena o protetta lo dice; nessun crash.
//  - Un file aperto quando la SD viene estratta (eActivity, Program, Python):
//    le modifiche restano in memoria e si salvano quando la SD torna (E1).
#include "app_rig.hpp"
#include "board_config.hpp"
#include "file_store.hpp"
#include "mode_shell.hpp"
#include "run_matrix.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::app;
using files::Status;
namespace pk = fx::pckey;

namespace {
// La microSD con un contatore di ogni operazione (letture comprese).
class Counting final : public files::FileSystem {
public:
    explicit Counting(files::FileSystem& u) : u_(u) {}
    const char* name() const noexcept override { return u_.name(); }
    Status status() override { ++status_; return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& o) override { ++ops; ++reads; return u_.list(d, o); }
    Status stat(const std::string& p, files::Entry& o) override { ++ops; ++reads; return u_.stat(p, o); }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& o) override { ++ops; ++reads; return u_.openRead(p, o); }
    Status openWrite(const std::string& p, std::unique_ptr<files::Writer>& o) override { ++ops; ++writes; return u_.openWrite(p, o); }
    Status remove(const std::string& p) override { ++ops; ++writes; return u_.remove(p); }
    Status rename(const std::string& a, const std::string& b) override { ++ops; ++writes; return u_.rename(a, b); }
    Status makeDirs(const std::string& p) override { ++ops; ++writes; return u_.makeDirs(p); }
    Status freeSpace(std::uint64_t& b) override { ++ops; return u_.freeSpace(b); }
    void reset() { ops = reads = writes = status_ = 0; }
    int ops{0}, reads{0}, writes{0}, status_{0};
private:
    files::FileSystem& u_;
};
class Protected final : public files::FileSystem {
public:
    explicit Protected(files::FileSystem& u) : u_(u) {}
    const char* name() const noexcept override { return u_.name(); }
    Status status() override { return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& o) override { return u_.list(d, o); }
    Status stat(const std::string& p, files::Entry& o) override { return u_.stat(p, o); }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& o) override { return u_.openRead(p, o); }
    Status openWrite(const std::string&, std::unique_ptr<files::Writer>&) override { return Status::IoError; }
    Status remove(const std::string&) override { return Status::IoError; }
    Status rename(const std::string&, const std::string&) override { return Status::IoError; }
    Status makeDirs(const std::string& p) override { files::Entry e; return u_.stat(p, e) == Status::Ok && e.directory ? Status::Ok : Status::IoError; }
    Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
private:
    files::FileSystem& u_;
};
std::string text(files::FileSystem& fs, const std::string& p) {
    std::vector<std::uint8_t> d;
    if (files::readAll(fs, p, d, 1u << 20) != Status::Ok) return "<assente>";
    return {d.begin(), d.end()};
}
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
std::vector<std::uint8_t> bytes(const std::string& s) { return {s.begin(), s.end()}; }
double ms(std::chrono::steady_clock::time_point a) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
}
} // namespace

int main() {
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    auto& card = static_cast<files::RamFileSystem&>(board::host::ramCard());
    Counting counting(card);
    board::host::setFileSystem(&counting);
    testrig::Rig r;
    Context& ctx = r.fw.apps().context();

    // ================================================================ 1. lo stato di lavoro non tocca la SD
    {
        // cronologia di Run-Matrix piena (200 righe sulla Plus) e autosalvataggio
        r.type("1");
        counting.reset();
        for (int i = 0; i < 205; ++i) r.enter(std::to_string(i) + "+1");
        CHECK(r.ws().history.size() == 200);
        for (int i = 0; i < 6; ++i) r.key(pk::Up);                           // scorrimento della cronologia
        r.key(pk::Down);
        const std::uint32_t saves = r.fw.saves();
        board::host::advance(3000);
        r.settle();
        CHECK(r.fw.saves() > saves);                                           // autosalvataggio avvenuto
        CHECK(counting.ops == 0 && counting.status_ == 0);                    // ...senza la SD
        // il salvataggio del record da solo
        counting.reset();
        r.ws().memory.store('A', 42);
        ctx.markDirty();
        CHECK(r.fw.saveNow() && counting.ops == 0 && counting.status_ == 0);
        r.home();
        // apertura delle modalita': quelle senza un elenco di file non leggono la SD
        const char* keys = "123456789ABCDEFGHIJKLMNO";
        for (const char* k = keys; *k; ++k) {
            counting.reset();
            r.type(std::string(1, static_cast<char>(*k | 0x20)));
            const AppId id = r.fw.apps().activeId();
            r.fw.draw(board::graphics());
            // v1.30.0: Picture Plot apre la lista delle immagini al primo ingresso (manuale 15-5)
            const bool fileList = id == AppId::EActivity || id == AppId::Program || id == AppId::Python || id == AppId::PicturePlot;
            if (id != AppId::MainMenu && !fileList)
                ::testutil::report(counting.ops == 0, "apertura senza la SD", __FILE__, __LINE__, appInfo(id).name);
            r.closeError();
            r.home();
        }
        // apertura e cronologia: tempi sull'host (le misure sono nei rapporti; qui solo un limite largo)
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 20; ++i) { r.type("1"); r.fw.draw(board::graphics()); r.home(); }
        const double openMs = ms(t0) / 20;
        const auto t1 = std::chrono::steady_clock::now();
        for (int i = 0; i < 20; ++i) { ctx.markDirty(); CHECK(r.fw.saveNow()); }
        const double saveMs = ms(t1) / 20;
        std::printf("  tempi sull'host: apertura di Run-Matrix %.2f ms, salvataggio del record %.2f ms\n", openMs, saveMs);
        CHECK(openMs < 500 && saveMs < 500);
    }

    // ================================================================ 2. ogni modalita' che salva file: SD
    {
        // un record della v1.22.1 con "Archivio file" = Flash interna: i file vanno comunque sulla SD
        r.ws().settings.fileStore = Settings::FileStore::Internal;
        // Graph: SAVE AS e OPEN del progetto
        r.type("5");
        r.ws().functions[0].expr = "(x)^(2)";
        r.key(pk::F4); r.type("5"); r.type("4"); r.enter("SDPROJ");
        CHECK(!r.error() && card.exists("PICOCALC/GRAPH/SDPROJ.pcgraph"));
        r.home();
        r.ws().settings.fileStore = Settings::FileStore::MicroSd;
        // CSV di Statistics
        r.ws().lists[0] = {1, 2, 3};
        r.type("2");
        r.key(pk::F8); r.key(pk::Down); r.key(pk::Enter);                   // CSV SAVE·AS
        r.enter("SDLIST");
        CHECK(!r.error() && text(card, "PICOCALC/CSV/SDLIST.csv").rfind("1", 0) == 0);
        r.home();
        // file "a stato" delle modalita' Base (FILE della barra, TypedFileMenu): salva e riapri
        const files::FileType types[] = {files::FileType::Spreadsheet, files::FileType::DynaGraph, files::FileType::Recursion,
                                         files::FileType::Conic, files::FileType::Financial, files::FileType::Geometry,
                                         files::FileType::PicturePlot, files::FileType::EActivity, files::FileType::Link};
        for (files::FileType t : types) {
            TypedFileMenu menu(t);
            const std::vector<std::uint8_t> payload = bytes(std::string("dati di ") + files::fileType(t).name);
            const std::string file = files::TypedStore::fileName(t, "SDTEST");
            CHECK_NOTHROW(menu.save(ctx, file, payload));
            ::testutil::report(card.exists(files::TypedStore::path(t, file)), "salvato sulla SD", __FILE__, __LINE__, files::fileType(t).name);
            std::vector<std::uint8_t> back;
            CHECK_NOTHROW(back = menu.load(ctx, file));
            ::testutil::report(back == payload, "riaperto dalla SD", __FILE__, __LINE__, files::fileType(t).name);
            // senza SD: il messaggio dice di inserirla
            card.setPresent(false);
            std::string err;
            try { menu.save(ctx, file, payload); } catch (const std::exception& e) { err = e.what(); }
            ::testutil::report(has(err, "inserire la microSD"), "messaggio senza SD", __FILE__, __LINE__, err);
            err.clear();
            try { (void)menu.load(ctx, file); } catch (const std::exception& e) { err = e.what(); }
            ::testutil::report(has(err, "inserire la microSD"), "apertura senza SD", __FILE__, __LINE__, err);
            card.setPresent(true);
        }
        // SD piena e protetta in scrittura: messaggio chiaro, il file di prima resta
        {
            TypedFileMenu menu(files::FileType::Spreadsheet);
            const std::string file = files::TypedStore::fileName(files::FileType::Spreadsheet, "SDTEST");
            const std::string before = text(card, files::TypedStore::path(files::FileType::Spreadsheet, file));
            card.setCapacity(card.used() + 10);
            std::string err;
            try { menu.save(ctx, file, std::vector<std::uint8_t>(4000, 7)); } catch (const std::exception& e) { err = e.what(); }
            CHECK(has(err, "microSD piena"));
            card.setCapacity(16u * 1024u * 1024u);
            CHECK(text(card, files::TypedStore::path(files::FileType::Spreadsheet, file)) == before);
            Protected locked(card);
            board::host::setFileSystem(&locked);
            err.clear();
            try { menu.save(ctx, file, std::vector<std::uint8_t>(10, 7)); } catch (const std::exception& e) { err = e.what(); }
            CHECK(has(err, "protetta in scrittura"));
            board::host::setFileSystem(&counting);
            CHECK(text(card, files::TypedStore::path(files::FileType::Spreadsheet, file)) == before);
        }
        // Run-Matrix: CAPTURE senza SD e con la SD
        card.setPresent(false);
        r.type("1"); r.enter("1+1");
        r.key(pk::F7); r.type("7"); r.type("3");                            // SHIFT 7: CAPTURE, Capture 3
        CHECK(r.error() && has(r.errorDetail(), "inserire la microSD"));
        r.closeError();
        card.setPresent(true);
        r.key(pk::F7); r.type("7"); r.type("3");
        CHECK(!r.error() && card.exists("PICOCALC/CAPT/CAPT03.pcpict"));
        r.home();
    }

    // ================================================================ 3. file aperto e SD estratta (E1)
    {
        // eActivity: SAVE con la SD estratta -> il documento resta aperto; si salva da solo al ritorno
        r.type("3");
        auto* ea = r.active<EActivityApp>();
        CHECK(ea != nullptr);
        r.key(pk::F2); r.type("APPUNTI"); r.key(pk::Enter);                  // NEW
        CHECK(ea && ea->documentOpen());
        r.type("prima riga");
        card.setPresent(false);
        r.key(pk::Esc);                                                       // Salvare il file? ...
        r.key(pk::F1);                                                        // ...Si': non riesce
        CHECK(r.error() && has(r.errorDetail(), "inserire la microSD"));
        r.closeError();
        CHECK(ea && ea->documentOpen() && ea->modified() && ea->pendingSave());   // le modifiche restano
        card.setPresent(true);
        board::host::advance(1500);
        r.settle();
        CHECK(ea && !ea->modified() && !ea->pendingSave());
        {
            std::vector<std::uint8_t> raw, payload;
            CHECK(files::readAll(card, "PICOCALC/EACT/APPUNTI.pceact", raw, 1u << 20) == Status::Ok);
            CHECK(files::decodeTypedFile(files::FileType::EActivity, raw, payload) == Status::Ok);
            CHECK(std::string(payload.begin(), payload.end()).find("prima riga") != std::string::npos);
        }
        r.key(pk::Esc); r.closeError();
        r.home();

        // Program: MENU dall'editor con la SD estratta -> il testo non si perde
        if (board::config::kIsPicoPlus2W) {
            auto put = [&](const std::string& p, const std::string& s) {
                CHECK(card.makeDirs(p.substr(0, p.rfind('/'))) == Status::Ok);
                CHECK(files::writeAtomic(card, p, reinterpret_cast<const std::uint8_t*>(s.data()), s.size()) == Status::Ok);
            };
            put("PICOCALC/CODE/C/UNO.c", "int main(void) { return 0; }\n");
            r.ws().program.migrationAsked = true;
            r.type("b");
            auto* pa = r.active<ProgramApp>();
            CHECK(pa && pa->screenName() == "list");
            r.key(pk::Enter);                                                 // [C]
            r.key(pk::F2);                                                    // EDIT UNO.c
            CHECK(pa && pa->screenName() == "edit" && has(pa->editorFile(), "UNO.c"));
            r.type("// nuova\n");
            card.setPresent(false);
            r.home();                                                         // MENU: il salvataggio non riesce
            CHECK(pa && pa->keptUnsaved() && text(card, "PICOCALC/CODE/C/UNO.c") == "<assente>");
            r.type("b");                                                      // si torna all'editor con le modifiche
            CHECK(pa && pa->screenName() == "edit" && has(pa->editorText(), "// nuova"));
            card.setPresent(true);
            board::host::advance(1500);
            r.settle();
            CHECK(has(text(card, "PICOCALC/CODE/C/UNO.c"), "// nuova"));     // salvato quando la SD e' tornata
            r.home();
            // Python: lo stesso
            put("PICOCALC/CODE/PY/due.py", "print(2)\n");
            r.ws().python.folder = "";
            r.ws().python.migrationOffered = true;
            r.type("l");
            auto* py = r.active<PythonApp>();
            CHECK(py && py->screenName() == "list");
            for (int i = 0; i < 10 && py && py->editorFile().empty() && py->screenName() == "list"; ++i) {
                const auto rows = py->listRows();
                int idx = -1;
                for (std::size_t k = 0; k < rows.size(); ++k) if (rows[k].rfind("due.py", 0) == 0) idx = static_cast<int>(k);
                while (py->listSelected() < idx) r.key(pk::Down);
                r.key(pk::Enter);                                             // OPEN
            }
            CHECK(py && py->screenName() == "edit" && py->editorFile() == "due.py");
            r.type("x = 3");
            card.setPresent(false);
            r.home();
            CHECK(py && py->keptUnsaved());
            r.type("l");
            CHECK(py && py->screenName() == "edit" && has(py->editorText(), "x = 3"));
            card.setPresent(true);
            board::host::advance(1500);
            r.settle();
            CHECK(has(text(card, "PICOCALC/CODE/PY/due.py"), "x = 3"));
            r.home();
        }
    }
    board::host::setFileSystem(&card);
    return testutil::finish("storage_split_test");
}
