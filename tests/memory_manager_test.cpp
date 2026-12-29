// v1.31.0 (solo Pimoroni Pico Plus 2 W): nucleo di MEMORY (main_memory.hpp,
// storage_browser.hpp), un caso per ogni voce «N» di MEM-01…MEM-77 in
// docs/reports/ANALISI_FONTI_v1.31.0.md, con il nome scritto nella tabella.
#include "memsys_fixture.hpp"
#include "link_session.hpp"
#include "storage.hpp"
#include "storage_browser.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <algorithm>
#include <cstring>

using namespace fx;
using files::Status;
using mainmem::Item;
using mainmem::Kind;
using mainmem::Result;

namespace {
std::vector<std::string> names(const Workspace& w) { std::vector<std::string> n; for (const auto& e : mainmem::list(w)) n.push_back(e.name); return n; }
bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
// Una voce passa da un workspace a un altro byte per byte e cambia solo se stessa.
void roundTrip(Kind kind, std::uint16_t number, const char* name, bool overwrite) {
    const Item i{kind, number};
    const auto a = fixture::filled();
    const auto b = std::make_unique<Workspace>();
    const mainmem::KindInfo* info = mainmem::kindInfo(static_cast<std::uint16_t>(kind));
    CHECK(info && info->overwrite == overwrite);
    CHECK_EQ_STR(mainmem::itemName(i), name);
    CHECK(kind == Kind::Setup || mainmem::present(*a, i));
    const auto bytes = mainmem::encode(*a, i);
    const auto before = mainmem::list(*b);
    CHECK(!bytes.empty() && mainmem::decode(*b, i, info->version, bytes.data(), bytes.size()) == Result::Ok);
    CHECK(mainmem::encode(*b, i) == bytes);
    // Tutte le altre voci di b restano iniziali (LIST e LISTFILE mostrano le stesse liste).
    for (const auto& e : mainmem::list(*b)) CHECK(e.item == i || kind == Kind::List || kind == Kind::ListFile || e.item.kind == Kind::Setup);
    // Ogni prefisso dei dati e' rifiutato senza cambiare niente.
    const auto c = std::make_unique<Workspace>();
    const auto record = serializeWorkspace(*c);
    for (std::size_t n = 0; n < bytes.size(); n += std::max<std::size_t>(1, bytes.size() / 40))
        CHECK(mainmem::decode(*c, i, info->version, bytes.data(), n) != Result::Ok);
    CHECK(serializeWorkspace(*c) == record);
    CHECK(mainmem::decode(*c, i, static_cast<std::uint16_t>(info->version + 1), bytes.data(), bytes.size()) == Result::Newer);
}

// ---- schermata iniziale e liste
void mainItems() {
    const Workspace blank;
    CHECK(names(blank) == std::vector<std::string>{"SETUP"});                   // solo le voci con dati; SETUP c'e' sempre
    const auto w = fixture::filled();
    const auto n = names(*w);
    for (const char* s : {"3DGRAPH", "3DGMEM 7", "3DVWIN 2", "ALPHA MEM", "CONICS", "DYNA MEM", "EQUATION", "F-MEM 4", "G-MEM 5", "@IMAGE", "LIST 1", "LIST 26", "LIST Ans", "LISTFILE 1",
                          "LISTFILE 3", "MAT A", "MAT Z", "MAT Ans", "VCT B", "VCT Ans", "PICTPLOT", "PROGRAM", "RECURSION", "_SETTING", "CONTI", "SETUP", "STAT", "STRING 20", "SYSTEM",
                          "TABLE", "FINANCE", "V-WIN 3", "Y=DATA", "EACT", "DIST", "CONVERT", "PYTHON", "AI CHAT"})
        CHECK(has(n, s));
    CHECK(!has(n, "MAT B") && !has(n, "LIST 2") && !has(n, "V-WIN 1"));
    std::size_t sum = 0;
    for (const auto& e : mainmem::list(*w)) { CHECK(e.bytes == mainmem::encode(*w, e.item).size() && e.bytes > 0); sum += e.bytes; }
    CHECK(sum == mainmem::totalBytes(mainmem::list(*w)));
}
void freeText() {
    CHECK_EQ_STR(smem::freeText(0), "0 Bytes");
    CHECK_EQ_STR(smem::freeText(1023), "1023 Bytes");
    CHECK_EQ_STR(smem::freeText(40 * 1024), "40 KBytes");
    CHECK_EQ_STR(smem::freeText(30ull * 1024 * 1024 + 512 * 1024), "30.5 MBytes");
    CHECK_EQ_STR(smem::freeText(29ull << 30), "29.0 GBytes");
}
void smemPath() {
    CHECK_EQ_STR(smem::smemPath("PICOCALC"), "SMEM\\");
    CHECK_EQ_STR(smem::smemPath("PICOCALC/EACT/SCUOLA"), "SMEM\\EACT\\SCUOLA");
    CHECK_EQ_STR(smem::smemPath("PICOCALC/a\xC3\xA8" "b"), "SMEM\\a?b");
}
std::vector<smem::Entry> entries(const std::vector<std::string>& n) {
    std::vector<smem::Entry> e;
    for (const auto& s : n) e.push_back({s, smem::displayName(s), 1, smem::fileKind(s)});
    return e;
}
void shortNames() {
    // L'esempio di 11-2, i doppioni e le estensioni oltre tre caratteri.
    CHECK((smem::shortNames(entries({"AAAABBBBCC.txt"})) == std::vector<std::string>{"AAAABB~1.txt"}));
    CHECK((smem::shortNames(entries({"AAAABBBBCC.txt", "AAAABBBBDD.txt", "CORTO.pcmem", "corto.pcmxx"})) ==
           std::vector<std::string>{"AAAABB~1.txt", "AAAABB~2.txt", "CORTO.pcm", "corto~1.pcm"}));
    std::vector<std::string> many;
    for (int k = 0; k < 120; ++k) many.push_back("NOMELUNGO" + std::to_string(k) + ".txt");
    auto s = smem::shortNames(entries(many));
    for (const auto& n : s) CHECK(n.size() <= 12);
    std::sort(s.begin(), s.end());
    CHECK(std::adjacent_find(s.begin(), s.end()) == s.end());
}
void folderLimit() {
    files::RamFileSystem fs;
    (void)fs.makeDirs("PICOCALC/PIENA");
    for (int k = 0; k < 1005; ++k) fixture::put(fs, "PICOCALC/PIENA/F" + std::to_string(k) + ".txt", "x");
    std::vector<smem::Entry> e;
    bool cut = false;
    CHECK(smem::listFolder(fs, "PICOCALC/PIENA", e, cut) == Status::Ok && cut && e.size() == smem::MaxFolderEntries);
    (void)fs.remove("PICOCALC/PIENA/F1.txt");
    for (int k = 0; k < 4; ++k) (void)fs.remove("PICOCALC/PIENA/F" + std::to_string(100 + k) + ".txt");
    CHECK(smem::listFolder(fs, "PICOCALC/PIENA", e, cut) == Status::Ok && !cut && e.size() == 1000);
}
void levels() {
    // D-8: si aprono tutti i livelli; oltre MaxDepth un percorso non e' ammesso.
    files::RamFileSystem fs;
    std::string p = "PICOCALC";
    for (int k = 0; k < 10; ++k) p += "/L" + std::to_string(k);
    fixture::put(fs, p + "/FONDO.txt", "x");
    std::vector<smem::Entry> e;
    bool cut = false;
    CHECK(smem::listFolder(fs, p, e, cut) == Status::Ok && e.size() == 1 && e[0].name == "FONDO.txt" && smem::safePath(p + "/FONDO.txt"));
    std::string deep = "PICOCALC";
    for (int k = 0; k < 17; ++k) deep += "/X";
    CHECK(!smem::safePath(deep));
    CHECK(smem::listFolder(fs, "PICOCALC/NIENTE", e, cut) == Status::NotFound);
    files::RamFileSystem empty;
    CHECK(smem::listFolder(empty, smem::Root, e, cut) == Status::Ok && e.empty());   // «No Data», non un errore
}
void displayName() {
    CHECK_EQ_STR(smem::displayName("Az09!#$%',()+-.;=@[]^_`~ "), "Az09!#$%',()+-.;=@[]^_`~ ");
    CHECK_EQ_STR(smem::displayName("citt\xC3\xA0&\xE2\x82\xAC\xF0\x9F\x98\x80.txt"), "citt????.txt");
}
void fileKinds() {
    using smem::FileKind;
    const std::pair<const char*, FileKind> k[] = {{"A.pcmem", FileKind::Memory}, {"a.PCEACT", FileKind::EActivity}, {"library.json", FileKind::Library}, {"A.pcpict", FileKind::Picture},
        {"A.pcbook", FileKind::Flipbook}, {"A.bmp", FileKind::Bitmap}, {"A.txt", FileKind::Text}, {"A.csv", FileKind::Csv}, {"A.java", FileKind::Source}, {"A.pcsheet", FileKind::Mode},
        {"A.pclink", FileKind::Package}, {"A.exe", FileKind::Unknown}, {"senza", FileKind::Unknown}, {".txt", FileKind::Unknown}};
    for (const auto& [n, kind] : k) { CHECK(smem::fileKind(n) == kind); CHECK(std::strlen(smem::fileKindName(kind)) > 0); }
}

// ---- voci (colonna Sì/No di 11-3 e 11-4)
void item3dGraph() { roundTrip(Kind::Graph3D, 0, "3DGRAPH", false); }
void item3dGmem() { roundTrip(Kind::G3dMemory, 6, "3DGMEM 7", true); }
void item3dVwin() { roundTrip(Kind::G3dWindow, 1, "3DVWIN 2", false); }
void itemAlpha() { roundTrip(Kind::Alpha, 0, "ALPHA MEM", false); }
void itemConics() { roundTrip(Kind::Conics, 0, "CONICS", false); }
void itemDyna() { roundTrip(Kind::Dyna, 0, "DYNA MEM", true); }
void itemEquation() { roundTrip(Kind::Equation, 0, "EQUATION", false); }
void itemFmem() { roundTrip(Kind::FMemory, 3, "F-MEM 4", false); }
void itemGmem() { roundTrip(Kind::GMemory, 4, "G-MEM 5", true); }
void itemGeometry() { roundTrip(Kind::Geometry, 0, "@IMAGE", true); }
void itemList() {
    roundTrip(Kind::List, 0, "LIST 1", true);
    roundTrip(Kind::List, 26, "LIST Ans", true);
    // Sottonome, colori dei dati, colore e formula della lista viaggiano con lei.
    const auto a = fixture::filled();
    const auto b = std::make_unique<Workspace>();
    const auto bytes = mainmem::encode(*a, {Kind::List, 0});
    CHECK(mainmem::decode(*b, {Kind::List, 0}, 1, bytes.data(), bytes.size()) == Result::Ok);
    CHECK(b->lists[0] == a->lists[0] && b->listNames[0] == "QTY" && b->listDataColors[0] == a->listDataColors[0] && b->statistics.listColor[0] == 4 && b->statistics.listFormula[0] == "List 2+1");
}
void itemListFile() {
    roundTrip(Kind::ListFile, 2, "LISTFILE 3", true);
    roundTrip(Kind::ListFile, 0, "LISTFILE 1", true);                           // il file attivo
}
void itemMatrix() { roundTrip(Kind::Matrix, 0, "MAT A", true); roundTrip(Kind::Matrix, 26, "MAT Ans", true); }
void itemVector() { roundTrip(Kind::Vector, 1, "VCT B", true); roundTrip(Kind::Vector, 26, "VCT Ans", true); }
void itemPictPlot() { roundTrip(Kind::PictPlot, 0, "PICTPLOT", true); }
void itemProgram() { roundTrip(Kind::Program, 0, "PROGRAM", true); }
void itemRecursion() { roundTrip(Kind::Recursion, 0, "RECURSION", false); }
void itemSheet() {
    roundTrip(Kind::Sheet, 0, "S-SHEET", true);
    roundTrip(Kind::SheetSetting, 0, "_SETTING", false);
    const auto a = fixture::filled();
    CHECK_EQ_STR(mainmem::itemName(*a, {Kind::Sheet, 0}), "CONTI");              // il foglio aperto ha il suo nome
    mainmem::erase(*a, {Kind::Sheet, 0});
    CHECK(!a->sheet.autoCalc && a->sheet.file.empty());                         // le impostazioni sono _SETTING
}
void itemSetup() {
    roundTrip(Kind::Setup, 0, "SETUP", false);
    const auto a = fixture::filled();
    const auto bytes = mainmem::encode(*a, {Kind::Setup, 0});
    const std::string s(bytes.begin(), bytes.end());
    for (const char* secret : {"segretissima", "gettone-1234", "casa", "relay.example"}) CHECK(s.find(secret) == std::string::npos);
    const auto blank = std::make_unique<Workspace>();
    const auto initial = mainmem::encode(*blank, {Kind::Setup, 0});
    CHECK(mainmem::decode(*a, {Kind::Setup, 0}, 1, initial.data(), initial.size()) == Result::Ok);
    CHECK(a->settings.wifiPassword == "segretissima" && a->settings.angle == AngleMode::Radians);
}
void itemStat() { roundTrip(Kind::Stat, 0, "STAT", false); }
void itemString() { roundTrip(Kind::String, 19, "STRING 20", false); }
void itemSystem() { roundTrip(Kind::System, 0, "SYSTEM", false); }
void itemTable() { roundTrip(Kind::Table, 0, "TABLE", false); }
void itemFinance() { roundTrip(Kind::Finance, 0, "FINANCE", false); }
void itemVwin() { roundTrip(Kind::VWindow, 2, "V-WIN 3", false); }
void itemYData() { roundTrip(Kind::YData, 0, "Y=DATA", false); }
void itemExtras() {
    roundTrip(Kind::EActivity, 0, "EACT", true);
    roundTrip(Kind::Distribution, 0, "DIST", false);
    roundTrip(Kind::Conversion, 0, "CONVERT", true);
    roundTrip(Kind::Python, 0, "PYTHON", true);
    roundTrip(Kind::AiChat, 0, "AI CHAT", true);
}
// v1.32.0: la voce si chiama DIST, con «No» (11-3), subito dopo CONICS; quella della v1.31.0
// (DISTRIB, sezione v1) si legge ancora, da un .pcmem e da un file di @MainMem.
void itemDist() {
    const auto& k = mainmem::kinds();
    std::size_t at = 0;
    while (at < k.size() && k[at].kind != Kind::Distribution) ++at;
    CHECK(at > 0 && at < k.size() && std::string(k[at - 1].label) == "CONICS" && std::string(k[at].label) == "DIST" && !k[at].overwrite && std::string(k[at].file) == "DIST");
}
void oldDistrib() {
    mainmem::Item i;
    CHECK(mainmem::itemFromFile("ROOT", "DISTRIB", i) && i.kind == Kind::Distribution);
    CHECK(mainmem::itemFromFile("ROOT", "DIST", i) && i.kind == Kind::Distribution);
    CHECK(!mainmem::itemFromFile("VMEM", "DISTRIB", i));
    // La voce com'era scritta dalla v1.31.0: la stessa codifica con la sezione 0x0117 versione 1.
    const auto w = fixture::filled();
    std::vector<std::uint8_t> now = mainmem::encode(*w, {Kind::Distribution, 0}), v2, v1;
    dmode::encode(w->distribution, v2);
    dmode::encodeV1(w->distribution, v1);
    const auto body = std::search(now.begin(), now.end(), v2.begin(), v2.end());
    CHECK(body != now.end());
    if (body == now.end()) return;
    std::vector<std::uint8_t> old(now.begin(), body);
    CHECK(old.size() >= 6);
    // ... id u16, versione u16, lunghezza u32
    const std::size_t n = old.size();
    old[n - 6] = 1; old[n - 5] = 0;
    for (int b = 0; b < 4; ++b) old[n - 4 + static_cast<std::size_t>(b)] = static_cast<std::uint8_t>(v1.size() >> (8 * b));
    old.insert(old.end(), v1.begin(), v1.end());
    Workspace back;
    CHECK(mainmem::decode(back, {Kind::Distribution, 0}, 1, old.data(), old.size()) == Result::Ok);
    CHECK(back.distribution.kind == w->distribution.kind && back.distribution.params == w->distribution.params);
}
void overwriteTable() {
    // La colonna del manuale, voce per voce, in un solo posto.
    const std::vector<std::string> yes = {"3DGMEM", "DYNA MEM", "G-MEM", "@IMAGE", "LIST", "LISTFILE", "MAT", "VCT", "PICTPLOT", "PROGRAM", "S-SHEET", "EACT", "CONVERT", "PYTHON", "AI CHAT", "CAS"};   // CAS: v1.33.0
    std::vector<std::string> found;
    for (const auto& k : mainmem::kinds()) if (k.overwrite) found.push_back(k.label);
    CHECK(found == yes);
    CHECK(mainmem::kinds().size() == static_cast<std::size_t>(Kind::Count_) - 1);
    for (const auto& k : mainmem::kinds()) CHECK(mainmem::kindInfo(static_cast<std::uint16_t>(k.kind)) == &k);
    CHECK(!mainmem::validItem(0, 0) && !mainmem::validItem(999, 0) && !mainmem::validItem(static_cast<std::uint16_t>(Kind::Matrix), 27));
}
void eraseEach() {
    const auto reference = fixture::filled();
    for (const auto& e : mainmem::list(*reference)) {
        const auto w = fixture::filled();
        mainmem::erase(*w, e.item);
        CHECK(e.item.kind == Kind::Setup || !mainmem::present(*w, e.item));
        for (const auto& o : mainmem::list(*reference)) {
            const bool lists = (e.item.kind == Kind::List || e.item.kind == Kind::ListFile) && (o.item.kind == Kind::List || o.item.kind == Kind::ListFile);
            if (!(o.item == e.item) && !lists) CHECK(mainmem::encode(*w, o.item) == mainmem::encode(*reference, o.item));
        }
        CHECK(w->settings.wifiPassword == "segretissima");
        const auto back = std::make_unique<Workspace>();
        const auto record = serializeWorkspace(*w);
        CHECK(deserializeWorkspace(record.data(), record.size(), *back));       // il record resta valido
    }
}

// ---- cartelle, dettaglio, scelta
void folderName() {
    for (const char* ok : {"A", "SCUOLA1", "{A}'~", "12345678"}) CHECK(smem::validFolderName(ok));
    for (const char* bad : {"", "123456789", "scuola", "A B", "A.B", "A/B", "CON", "LPT1", "\xC3\x88"}) CHECK(!smem::validFolderName(bad));
    CHECK(smem::folderNameChar('a') && smem::folderNameChar('{') && !smem::folderNameChar('-') && !smem::folderNameChar(' '));
    files::RamFileSystem fs;
    CHECK(smem::makeFolder(fs, "PICOCALC", "NUOVA") == Status::Ok && fixture::there(fs, "PICOCALC/NUOVA"));
    CHECK(smem::makeFolder(fs, "PICOCALC", "NUOVA") == Status::Exists);
    CHECK(smem::makeFolder(fs, "PICOCALC", "nuova") == Status::InvalidName);
    fixture::put(fs, "PICOCALC/NUOVA/A.txt", "x");
    CHECK(smem::renameFolder(fs, "PICOCALC/NUOVA", "VECCHIA") == Status::Ok && fixture::get(fs, "PICOCALC/VECCHIA/A.txt") == "x");
    (void)smem::makeFolder(fs, "PICOCALC", "ALTRA");
    CHECK(smem::renameFolder(fs, "PICOCALC/ALTRA", "VECCHIA") == Status::Exists);
}
void reservedFolders() {
    for (const char* p : {"PICOCALC", "PICOCALC/EACT", "PICOCALC/CODE", "PICOCALC/code/java", "PICOCALC/PICT", "PICOCALC/LIB/IMPORT", "PICOCALC/@MainMem"}) CHECK(smem::reservedFolder(p));
    for (const char* p : {"PICOCALC/SCUOLA", "PICOCALC/EACT/SCUOLA", "PICOCALC/CODE/C/GIOCHI", "PICOCALC/PICT/PICT"}) CHECK(!smem::reservedFolder(p));
    files::RamFileSystem fs;
    (void)fs.makeDirs("PICOCALC/EACT");
    CHECK(smem::renameFolder(fs, "PICOCALC/EACT", "ALTRO") == Status::InvalidName && fixture::there(fs, "PICOCALC/EACT"));
}
void previewScale() {
    auto same = [](smem::Fit f, int w, int h) { return f.w == w && f.h == h; };
    CHECK(same(smem::previewFit(320, 320, 320, 260), 260, 260));
    CHECK(same(smem::previewFit(320, 200, 320, 260), 320, 200));                // mai ingrandita
    CHECK(same(smem::previewFit(640, 480, 320, 260), 320, 240));
    CHECK(same(smem::previewFit(100, 5000, 320, 260), 5, 260));
    CHECK(same(smem::previewFit(5000, 1, 320, 260), 320, 1));
    CHECK(same(smem::previewFit(0, 10, 320, 260), 0, 0));
}
smem::Selection::Children tree() {
    return [](const std::string& f) -> std::vector<std::string> {
        if (f == "G") return {"G/a", "G/b", "G/s"};
        if (f == "G/s") return {"G/s/1", "G/s/2"};
        return {};
    };
}
using Mark = smem::Selection::Mark;
void selection() {
    smem::Selection s;
    s.toggle("x", {}); s.toggle("y", {});
    CHECK(s.mark("x") == Mark::Full && s.mark("y") == Mark::Full && s.mark("z") == Mark::None && s.keys().size() == 2);
    s.toggle("x", {});
    CHECK(s.mark("x") == Mark::None && s.mark("y") == Mark::Full);
    s.clear();
    CHECK(s.empty());
}
void selectionTree() {
    smem::Selection s;
    s.toggle("G", tree());
    CHECK(s.mark("G") == Mark::Full && s.mark("G/a") == Mark::Full && s.mark("G/s/2") == Mark::Full && s.keys().size() == 1);
    s.toggle("G", tree());
    CHECK(s.empty() && s.mark("G/a") == Mark::None);
}
void selectionPartial() {
    smem::Selection s;
    s.toggle("G/a", tree());
    CHECK(s.mark("G/a") == Mark::Full && s.mark("G") == Mark::Partial && s.mark("G/b") == Mark::None);
    s.clear();
    s.toggle("G", tree());
    s.toggle("G/s/1", tree());                                                  // togliere una voce da una cartella scelta
    CHECK(s.mark("G") == Mark::Partial && s.mark("G/s") == Mark::Partial && s.mark("G/s/1") == Mark::None && s.mark("G/s/2") == Mark::Full && s.mark("G/a") == Mark::Full);
    s.toggle("G/s/1", tree());                                                  // tutte di nuovo: e' scelta la cartella
    CHECK(s.mark("G") == Mark::Full && s.keys().size() == 1);
    CHECK(s.mark("GX") == Mark::None);
}

// ---- COPY
void memoryFile() {
    const auto a = fixture::filled();
    std::vector<Item> items;
    for (const auto& e : mainmem::list(*a)) items.push_back(e.item);
    const auto data = mainmem::encodeFile(mainmem::makeFile(*a, items));
    const auto raw = files::encodeTypedFile(files::FileType::Memory, data);
    CHECK(raw.size() == data.size() + files::HeaderBytes && std::memcmp(raw.data(), "PCMM", 4) == 0);
    std::vector<std::uint8_t> payload;
    CHECK(files::decodeTypedFile(files::FileType::Memory, raw, payload) == Status::Ok && payload == data);
    mainmem::MemoryFile f;
    CHECK(mainmem::decodeFile(payload.data(), payload.size(), f) && !f.backup && f.items.size() == items.size() && f.origin == mainmem::origin());
    CHECK(mainmem::encodeFile(f) == data);
    // Tutte le voci in un workspace nuovo: le stesse voci, byte per byte.
    const auto b = std::make_unique<Workspace>();
    for (const auto& p : f.items) CHECK(mainmem::decode(*b, p.item, p.version, p.data.data(), p.data.size()) == Result::Ok);
    for (const Item& i : items) CHECK(mainmem::encode(*b, i) == mainmem::encode(*a, i));
}
std::vector<mainmem::Packed> packed(const Workspace& w, const std::vector<Item>& items) { std::vector<mainmem::Packed> p; for (const Item& i : items) p.push_back(mainmem::pack(w, i)); return p; }
void copyPlan() {
    using Plan = mainmem::CopyPlan;
    const auto a = fixture::filled();
    const auto b = std::make_unique<Workspace>();
    b->matrices.mat[0] = fixture::matrix(100, 1, 2);                            // MAT A c'e' gia'
    b->strings[19] = "VECCHIA";                                                // STRING: voce «No»
    Plan p(packed(*a, {{Kind::Matrix, 0}, {Kind::Matrix, 25}, {Kind::String, 19}}), 0);
    CHECK(p.next(*b) == Plan::Step::Ask && p.current()->name == "MAT A");       // conferma solo per la voce «Sì» presente
    CHECK(p.next(*b) == Plan::Step::Ask);
    CHECK(p.next(*b, Plan::Answer::Yes) == Plan::Step::Copied);
    CHECK(p.next(*b) == Plan::Step::Copied);                                    // MAT Z non c'era
    CHECK(p.next(*b) == Plan::Step::Copied && b->strings[19] == "CIAO");        // nessuna conferma
    CHECK(p.next(*b) == Plan::Step::Done && p.copied() == 3 && p.error() == Result::Ok);
    CHECK(b->matrices.mat[0].re == a->matrices.mat[0].re);
}
void copyDecisions() {
    using Plan = mainmem::CopyPlan;
    const auto a = fixture::filled();
    const auto b = fixture::filled();
    b->matrices.mat[0].re[0] = 77; b->matrices.mat[25].re[0] = 78; b->matrices.vct[1].re[0] = 79;
    Plan p(packed(*a, {{Kind::Matrix, 0}, {Kind::Matrix, 25}, {Kind::Vector, 1}}), 0);
    CHECK(p.next(*b) == Plan::Step::Ask && p.next(*b, Plan::Answer::No) == Plan::Step::Skipped && b->matrices.mat[0].re[0] == 77);
    CHECK(p.next(*b) == Plan::Step::Ask && p.next(*b, Plan::Answer::Yes) == Plan::Step::Copied && b->matrices.mat[25].re[0] == 5);
    CHECK(p.next(*b) == Plan::Step::Ask && p.next(*b, Plan::Answer::Stop) == Plan::Step::Done);
    CHECK(p.stopped() && p.copied() == 1 && p.skipped() == 1 && b->matrices.vct[1].re[0] == 79 && b->matrices.mat[25].re[0] == 5);   // cio' che e' copiato resta
}
void batteryGate() {
    CHECK(mainmem::batteryTooLow(9, false) && mainmem::batteryTooLow(0, false));
    CHECK(!mainmem::batteryTooLow(10, false) && !mainmem::batteryTooLow(5, true) && !mainmem::batteryTooLow(-1, false));
}
void memoryFull() {
    using Plan = mainmem::CopyPlan;
    const auto a = std::make_unique<Workspace>();
    a->matrices.mat[0] = fixture::matrix(1, 60, 60);
    const auto b = std::make_unique<Workspace>();
    const std::size_t now = serializeWorkspace(*b).size();
    CHECK(!mainmem::fits(*b, {Kind::Matrix, 0}, 28800, now + 1000) && mainmem::fits(*b, {Kind::Matrix, 0}, 28800, now + 40000));
    Plan p(packed(*a, {{Kind::Matrix, 0}}), now + 1000);
    const auto before = serializeWorkspace(*b);
    CHECK(p.next(*b) == Plan::Step::Failed && p.error() == Result::MemoryFull && serializeWorkspace(*b) == before);   // controllato prima di scrivere
    CHECK(std::string(mainmem::resultMessage(Result::MemoryFull)).rfind("Memory Full", 0) == 0);
    // Sostituire una voce grande con una uguale entra ancora.
    b->matrices.mat[0] = fixture::matrix(9, 60, 60);
    CHECK(mainmem::fits(*b, {Kind::Matrix, 0}, mainmem::encode(*b, {Kind::Matrix, 0}).size(), serializeWorkspace(*b).size() + 100));
}
void tooMuchData() {
    const auto a = std::make_unique<Workspace>();
    a->setList(0, std::vector<double>(999, 1));
    const auto b = std::make_unique<Workspace>();
    for (std::size_t f = 1; f < 2; ++f) for (std::size_t k = 0; k < 20; ++k) b->listFiles[f].lists[k].assign(999, 2);
    const auto bytes = mainmem::encode(*a, {Kind::List, 0});
    CHECK(mainmem::decode(*b, {Kind::List, 0}, 1, bytes.data(), bytes.size()) == Result::TooMuchData && b->lists[0].empty());
    CHECK(std::string(mainmem::resultMessage(Result::TooMuchData)).rfind("Too Much Data", 0) == 0);
}
void damagedFile() {
    const auto a = fixture::filled();
    const auto good = mainmem::encodeFile(mainmem::makeFile(*a, {{Kind::Matrix, 0}, {Kind::String, 19}}));
    mainmem::MemoryFile f;
    for (std::size_t n = 0; n < good.size(); ++n) CHECK(!mainmem::decodeFile(good.data(), n, f));
    auto extra = good; extra.push_back(0);
    CHECK(!mainmem::decodeFile(extra.data(), extra.size(), f));
    auto raw = files::encodeTypedFile(files::FileType::Memory, good);
    raw[raw.size() / 2] ^= 1;
    std::vector<std::uint8_t> payload;
    CHECK(files::decodeTypedFile(files::FileType::Memory, raw, payload) == Status::Corrupt);   // CRC
    using Plan = mainmem::CopyPlan;
    auto p = packed(*a, {{Kind::Matrix, 0}});
    p[0].data.resize(p[0].data.size() / 2);
    const auto b = std::make_unique<Workspace>();
    Plan plan(std::move(p), 0);
    CHECK(plan.next(*b) == Plan::Step::Failed && plan.error() == Result::Invalid && b->matrices.mat[0].empty());
}
void newerItem() {
    using Plan = mainmem::CopyPlan;
    const auto a = fixture::filled();
    auto p = packed(*a, {{Kind::Matrix, 0}, {Kind::String, 19}});
    p[0].version = 9;
    const auto b = std::make_unique<Workspace>();
    Plan plan(p, 0);
    CHECK(plan.next(*b) == Plan::Step::Skipped && plan.next(*b) == Plan::Step::Copied && plan.next(*b) == Plan::Step::Done);
    CHECK(plan.newer() == 1 && b->matrices.mat[0].empty() && b->strings[19] == "CIAO");
    // Una voce di tipo sconosciuto nel file: saltata, le altre si leggono.
    mainmem::MemoryFile f;
    f.items = p;
    auto data = mainmem::encodeFile(f);
    const std::size_t at = 1 + 2 + 2;                                           // tipo, origine vuota, numero
    data[at] = 0xEE; data[at + 1] = 0x03;
    mainmem::MemoryFile g;
    CHECK(mainmem::decodeFile(data.data(), data.size(), g) && g.skipped == 1 && g.items.size() == 1);
}

// ---- DELETE, SEARCH, BACKUP, OPT
void removeTree() {
    files::RamFileSystem fs;
    for (const char* p : {"PICOCALC/A/1.txt", "PICOCALC/A/B/2.txt", "PICOCALC/A/B/C/D/3.txt", "PICOCALC/ALTRO.txt", "FOTO/x.jpg"}) fixture::put(fs, p, "x");
    smem::RemoveTree t(fs, {"PICOCALC/A"});
    int steps = 0;
    for (;; ++steps) { step::Budget one(1, 0, nullptr); if (t.step(one)) break; }
    CHECK(steps >= 5 && t.status() == Status::Ok && t.total() == 7 && t.done() == 7);
    CHECK(!fixture::there(fs, "PICOCALC/A") && fixture::there(fs, "PICOCALC/ALTRO.txt") && fixture::there(fs, "FOTO/x.jpg"));
    for (const char* bad : {"FOTO", "PICOCALC", "PICOCALC/../FOTO", ""}) {
        smem::RemoveTree no(fs, {bad});
        step::Budget all;
        CHECK(no.step(all) && no.status() == Status::InvalidName && fixture::there(fs, "FOTO/x.jpg") && fixture::there(fs, "PICOCALC/ALTRO.txt"));
    }
}
void searchPrefix() {
    const std::vector<std::string> n = {"ALPHA MEM", "MAT A", "recursion", "RISULTATI"};
    CHECK(smem::searchPrefix(n, "R") == 2 && smem::searchPrefix(n, "ri") == 3 && smem::searchPrefix(n, "Z") == -1 && smem::searchPrefix(n, "") == -1);
    CHECK(smem::searchPrefix(n, "RISULTATxxx") == 3);                           // contano otto caratteri
}
void backupFile() {
    const auto a = fixture::filled();
    a->preservedSections.push_back({0x01F0, 7, {1, 2, 3}});                     // una sezione che questo firmware non conosce
    mainmem::MemoryFile f;
    f.backup = true; f.origin = mainmem::origin(); f.record = mainmem::publicRecord(*a);
    const auto data = mainmem::encodeFile(f);
    mainmem::MemoryFile g;
    CHECK(mainmem::decodeFile(data.data(), data.size(), g) && g.backup && g.record == f.record);
    const auto b = std::make_unique<Workspace>();
    b->settings = a->settings; b->system = a->system;
    b->strings[0] = "da perdere";
    CHECK(mainmem::loadRecord(*b, g.record.data(), g.record.size()));
    CHECK(serializeWorkspace(*b) == serializeWorkspace(*a));                    // il ritorno e' esatto
}
// E0-3: rileggere un record non stacca PxlTest( dalla schermata di GRAPH (la v1.30.0 lo faceva a ogni avvio).
void recordKeepsPixelProbe() {
    const auto a = fixture::filled();
    const auto record = serializeWorkspace(*a);
    Workspace w;
    w.pixelProbe = [](int x, int y) { return x == 3 && y == 4 ? 1 : 0; };
    CHECK(deserializeWorkspace(record.data(), record.size(), w));
    CHECK(w.pixelProbe && w.pixelProbe(3, 4) == 1 && w.pixelProbe(1, 1) == 0);
}
void backupSecrets() {
    const auto a = fixture::filled();
    sys::setPassword(a->system, "pw", {});
    const auto before = serializeWorkspace(*a);
    const auto record = mainmem::publicRecord(*a);
    CHECK(serializeWorkspace(*a) == before);                                    // i segreti tornano al loro posto
    const std::string s(record.begin(), record.end());
    CHECK(s.find("segretissima") == std::string::npos && s.find("gettone-1234") == std::string::npos);
    CHECK(s.find(std::string(a->system.hash.begin(), a->system.hash.end())) == std::string::npos);
    const auto b = std::make_unique<Workspace>();
    b->settings.wifiSsid = "ufficio"; b->settings.wifiPassword = "altra"; b->settings.relayToken = "mio"; b->system.userName = "Io";
    CHECK(mainmem::loadRecord(*b, record.data(), record.size()));
    CHECK(b->settings.wifiSsid == "ufficio" && b->settings.wifiPassword == "altra" && b->settings.relayToken == "mio" && b->system.userName == "Io" && b->strings[19] == "CIAO");
    // Anche una sezione conservata, il servizio di PxlTest( e un record della v1.30.0 passano.
    b->pixelProbe = [](int, int) { return 1; };
    CHECK(mainmem::loadRecord(*b, record.data(), record.size()) && b->pixelTest(1, 1) == 1);
    CHECK(deserializeWorkspace(record.data(), record.size(), *b) && b->pixelTest(1, 1) == 1);   // E0-3
}
void backupDamaged() {
    const auto a = fixture::filled();
    auto record = mainmem::publicRecord(*a);
    record.resize(record.size() - 5);
    const auto b = fixture::filled();
    b->strings[0] = "resta";
    const auto before = serializeWorkspace(*b);
    CHECK(!mainmem::loadRecord(*b, record.data(), record.size()) && serializeWorkspace(*b) == before);
}
void optimizePlan() {
    files::RamFileSystem fs;
    fixture::put(fs, "PICOCALC/SHEET/A.pcsheet", "nuovo");
    fixture::put(fs, "PICOCALC/SHEET/A.pcsheet.bak", "vecchio");
    fixture::put(fs, "PICOCALC/SHEET/B.pcsheet.bak", "solo questo");            // interrotto dopo «file -> .bak»
    fixture::put(fs, "PICOCALC/SHEET/C.pcsheet.tmp", "meta'");
    fixture::put(fs, "PICOCALC/LINK/0A0B0C0D.part", std::string(5000, 'x'));
    fixture::put(fs, "PICOCALC/MIEI/appunti.tmp", "dell'utente");
    fixture::put(fs, "PICOCALC/MIEI/lista.part", "dell'utente");
    fixture::put(fs, "FOTO/a.pcsheet.tmp", "fuori");
    smem::Optimize t(fs);
    int steps = 1;
    for (;; ++steps) { step::Budget one(1, 0, nullptr); if (t.step(one)) break; }
    CHECK(steps > 2 && t.status() == Status::Ok && t.removed() == 4 && t.done() == t.total() && t.freed() > 4900);
    CHECK(fixture::get(fs, "PICOCALC/SHEET/A.pcsheet") == "nuovo" && !fixture::there(fs, "PICOCALC/SHEET/A.pcsheet.bak"));
    CHECK(fixture::get(fs, "PICOCALC/SHEET/B.pcsheet") == "solo questo" && !fixture::there(fs, "PICOCALC/SHEET/C.pcsheet.tmp"));
    CHECK(!fixture::there(fs, "PICOCALC/LINK/0A0B0C0D.part"));
    CHECK(fixture::there(fs, "PICOCALC/MIEI/appunti.tmp") && fixture::there(fs, "PICOCALC/MIEI/lista.part") && fixture::there(fs, "FOTO/a.pcsheet.tmp"));   // mai i file dell'utente
    files::RamFileSystem empty;
    smem::Optimize none(empty);
    step::Budget all;
    CHECK(none.step(all) && none.status() == Status::Ok && none.removed() == 0);
}
void autoOptimize() {
    files::RamFileSystem fs(20000);
    fixture::put(fs, "PICOCALC/LINK/11223344.part", std::string(12000, 'x'));
    const std::vector<std::uint8_t> data(9000, 7);
    (void)fs.makeDirs("PICOCALC/MEM");
    int tries = 0;
    auto save = [&] { ++tries; return files::writeAtomic(fs, "PICOCALC/MEM/A.pcmem", data.data(), data.size()); };
    CHECK(smem::withOptimize(fs, save) == Status::Ok && tries == 2 && fixture::there(fs, "PICOCALC/MEM/A.pcmem"));
    tries = 0;
    const std::vector<std::uint8_t> big(30000, 1);
    CHECK(smem::withOptimize(fs, [&] { ++tries; return files::writeAtomic(fs, "PICOCALC/MEM/B.pcmem", big.data(), big.size()); }) == Status::Full && tries == 1);   // niente da liberare
}
void errorNames() {
    // I messaggi di α-9 hanno un titolo della fx-CG50 e la spiegazione; quelli di α-7, α-8
    // dell'archivio (checkCard) sono provati con i tasti in memory_flow_test.
    for (const char* n : {"USB Connect ERROR", "Com ERROR", "Transmit ERROR", "Receive ERROR", "Invalid Data Size", "Invalid Data Number"}) {
        const std::string t = link::errorText(n);
        CHECK(t.rfind(std::string(n) + ": ", 0) == 0 && t.size() > std::strlen(n) + 8);
    }
}
} // namespace

int main() {
    mainItems(); freeText(); smemPath(); shortNames(); folderLimit(); levels(); displayName(); fileKinds();
    item3dGraph(); item3dGmem(); item3dVwin(); itemAlpha(); itemConics(); itemDyna(); itemEquation(); itemFmem(); itemGmem(); itemGeometry(); itemList(); itemListFile();
    itemMatrix(); itemVector(); itemPictPlot(); itemProgram(); itemRecursion(); itemSheet(); itemSetup(); itemStat(); itemString(); itemSystem(); itemTable(); itemFinance();
    itemVwin(); itemYData(); itemExtras(); itemDist(); oldDistrib(); overwriteTable(); eraseEach();
    folderName(); reservedFolders(); previewScale(); selection(); selectionTree(); selectionPartial();
    memoryFile(); copyPlan(); copyDecisions(); batteryGate(); memoryFull(); tooMuchData(); damagedFile(); newerItem();
    removeTree(); searchPrefix(); backupFile(); backupSecrets(); recordKeepsPixelProbe(); backupDamaged(); optimizePlan(); autoOptimize(); errorNames();
    return testutil::finish("memory_manager_test");
}
