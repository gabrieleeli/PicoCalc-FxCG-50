// v1.31.0 (solo Pimoroni Pico Plus 2 W): MEMORY con i tasti veri del firmware simulato, un
// caso per ogni voce «I» di MEM-01…MEM-77 in docs/reports/ANALISI_FONTI_v1.31.0.md.
#include "app_rig.hpp"
#include "memsys_fixture.hpp"
#include "picture_plot.hpp"
#include "pict.hpp"
#include "storage_browser.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <algorithm>

using namespace fx;
using namespace fx::app;
using files::Status;
using testrig::Rig;
namespace pk = fx::pckey;

namespace {
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, SHIFT = pk::F7, AC = pk::Break;
files::RamFileSystem& card() { return static_cast<files::RamFileSystem&>(board::host::ramCard()); }
MemoryApp* app(Rig& r) { return r.active<MemoryApp>(); }
MemoryApp::Probe P(Rig& r) { auto* a = app(r); return a ? a->probe(r.fw.apps().context()) : MemoryApp::Probe{}; }
std::string scr(Rig& r) { auto* a = app(r); return a ? a->screenName() : std::string("altra modalita'"); }
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
std::string error(Rig& r) { const std::string t = r.error() ? r.errorTitle() + ": " + r.errorDetail() : ""; r.closeError(); return t; }
void wipe() {
    smem::RemoveTree t(card(), {});
    std::vector<files::Entry> list;
    if (card().list("PICOCALC", list) != Status::Ok) return;
    std::vector<std::string> paths;
    for (const auto& e : list) paths.push_back("PICOCALC/" + e.name);
    smem::RemoveTree all(card(), paths);
    step::Budget b;
    (void)all.step(b);
}
// Workspace con dati in ogni voce, scheda vuota, schermata iniziale di MEMORY.
void fresh(Rig& r, bool filled = true) {
    r.closeError();
    r.home();
    board::host::setBattery(87, false);
    board::host::setFileSystem(&card());
    card().setPresent(true);
    card().setCapacity(16u * 1024u * 1024u);
    wipe();
    const auto probe = r.ws().pixelProbe;
    if (filled) r.ws() = std::move(*fixture::filled()); else r.ws().resetAll();
    r.ws().system.userName.clear();
    r.ws().pixelProbe = probe;
    r.ws().apply();
    r.type("f");
    r.settle();
    CHECK(scr(r) == "home");
}
bool go(Rig& r, const std::string& name) {                       // cursore sulla riga con questo nome
    const auto p = P(r);
    const auto it = std::find(p.lines.begin(), p.lines.end(), name);
    if (it == p.lines.end()) { std::fprintf(stderr, "riga assente: %s\n", name.c_str()); return false; }
    for (int d = static_cast<int>(it - p.lines.begin()) - p.selected; d != 0; d += d > 0 ? -1 : 1) r.key(d > 0 ? pk::Down : pk::Up);
    return P(r).selected == static_cast<int>(it - p.lines.begin());
}
std::string mark(Rig& r, const std::string& name) {
    const auto p = P(r);
    const auto it = std::find(p.lines.begin(), p.lines.end(), name);
    return it == p.lines.end() ? "?" : p.marks[static_cast<std::size_t>(it - p.lines.begin())];
}
void name(Rig& r, const std::string& text) { r.type(text); r.key(EXE); r.settle(); }

void home(Rig& r) {
    fresh(r);
    r.key(pk::F3); r.key(pk::F6);                                // vuoti
    CHECK(scr(r) == "home" && !r.error());
    for (const auto& [k, s] : {std::pair<std::uint8_t, const char*>{pk::F1, "main"}, {pk::F2, "storage"}, {pk::F4, "backup"}}) { r.key(k); CHECK(scr(r) == s); r.key(EXIT); CHECK(scr(r) == "home"); }
    r.key(EXIT);
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}
void mainList(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    const auto p = P(r);
    // I gruppi una volta sola, le altre voci da sole, nell'ordine della tabella.
    const std::vector<std::string> want = {"@3DGRAPH", "ALPHA MEM", "CONICS", "DIST", "DYNA MEM", "EQUATION", "F-MEM", "G-MEM", "@GEOM", "LISTFILE", "MAT_VCT", "@PICTPLT", "PROGRAM", "RECURSION", "S-SHEET",
                                           "SETUP", "STAT", "STRING", "SYSTEM", "TABLE", "FINANCE", "V-WIN", "Y=DATA", "EACT", "CONVERT", "PYTHON", "AI CHAT", "CAS"};
    CHECK(p.lines == want && p.selected == 0);
    r.key(pk::Up);
    CHECK(P(r).selected == static_cast<int>(want.size()) - 1);
    r.key(pk::Down); r.key(pk::Down);
    CHECK(P(r).selected == 1);
}
void statusFree(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    const std::string main = P(r).free;
    CHECK(main == smem::freeText(r.platform.storageCapacity() - serializeWorkspace(r.ws()).size()));
    r.key(EXIT); r.key(pk::F2);
    CHECK(P(r).free == "16.0 MBytes");
    fixture::put(card(), "PICOCALC/A.txt", std::string(1024 * 1024, 'x'));
    r.key(EXIT); r.key(pk::F2);
    CHECK(P(r).free == "15.0 MBytes");
}
void groupsOpenClose(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    CHECK(go(r, "MAT_VCT"));
    r.key(EXE);
    CHECK((P(r).lines == std::vector<std::string>{"MAT A", "MAT Z", "MAT Ans", "VCT B", "VCT Ans"}) && P(r).header == "MAT_VCT");
    r.key(EXIT);
    CHECK(scr(r) == "main" && P(r).lines[static_cast<std::size_t>(P(r).selected)] == "MAT_VCT");   // il cursore torna sul gruppo
    r.key(EXE); r.key(SHIFT); r.key(EXIT);
    CHECK(scr(r) == "home");
}
void storagePath(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/EACT/SCUOLA/A.pceact", "x");
    r.key(pk::F2);
    CHECK(P(r).header == "SMEM\\");
    CHECK(go(r, "EACT")); r.key(EXE); CHECK(go(r, "SCUOLA")); r.key(EXE);
    CHECK(P(r).header == "SMEM\\EACT\\SCUOLA" && P(r).lines == std::vector<std::string>{"A.pceact"});
    r.key(EXIT);
    CHECK(P(r).header == "SMEM\\EACT" && P(r).lines[static_cast<std::size_t>(P(r).selected)] == "SCUOLA");
}
void longNames(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/NOMEDIFILEMOLTOLUNGO.txt", "x");
    fixture::put(card(), "PICOCALC/" + std::string(60, 'W') + ".txt", "x");
    r.key(pk::F2);
    CHECK(P(r).lines[0] == "NOMEDIFILEMOLTOLUNGO.txt" && P(r).lines.size() == 2);   // nome intero; quello che non entra si vede breve
    CHECK(!r.error());
}
void folderLimitUi(Rig& r) {
    fresh(r);
    for (int k = 0; k < 1003; ++k) fixture::put(card(), "PICOCALC/PIENA/F" + std::to_string(k) + ".txt", "");
    r.key(pk::F2);
    CHECK(go(r, "PIENA"));
    r.key(EXE);
    CHECK(P(r).notice.find("1000") != std::string::npos && P(r).lines.size() == 1000);
    r.key(EXIT);
    CHECK(P(r).notice.empty() && scr(r) == "storage");
}
void levelsUi(Rig& r) {
    fresh(r);
    std::string p = "PICOCALC";
    for (int k = 0; k < 6; ++k) p += "/L" + std::to_string(k);
    fixture::put(card(), p + "/FONDO.txt", "x");
    r.key(pk::F2);
    for (int k = 0; k < 6; ++k) { CHECK(go(r, "L" + std::to_string(k))); r.key(EXE); }
    CHECK(P(r).lines == std::vector<std::string>{"FONDO.txt"} && P(r).header == "SMEM\\L0\\L1\\L2\\L3\\L4\\L5");
}
void noData(Rig& r) {
    fresh(r, false);
    r.key(pk::F2);
    CHECK(scr(r) == "storage" && P(r).lines.empty() && !r.error());
    for (std::uint8_t k : {pk::F1, pk::F2, pk::F5, pk::F6, EXE, pk::Down, pk::Right}) r.key(k);
    CHECK(scr(r) == "storage" && !r.error() && P(r).confirm.empty());
    r.key(EXIT); r.key(pk::F1);
    CHECK(P(r).lines == std::vector<std::string>{"SETUP"});
}
void storageIcons(Rig& r) {
    fresh(r);
    for (const char* n : {"A.pcmem", "B.pceact", "C.pcpict", "D.pcbook", "E.bmp", "F.txt", "G.csv", "H.c", "I.pcsheet", "L.pclink", "M.xyz"}) fixture::put(card(), std::string("PICOCALC/") + n, "x");
    fixture::put(card(), "PICOCALC/ZETA/library.json", "x");
    r.key(pk::F2);
    // Icone diverse sullo schermo: le righe non scelte hanno disegni diversi tra loro.
    std::vector<std::vector<std::uint16_t>> icons;
    const auto& c = board::graphics();
    for (int row = 1; row < 12; ++row) {
        std::vector<std::uint16_t> px;
        for (int y = 0; y < 12; ++y) for (int x = 0; x < 13; ++x) px.push_back(c.pixels()[(ui::ContentTop + 1 + 19 + row * 18 + 3 + y) * c.width() + 14 + x]);
        CHECK(std::any_of(px.begin(), px.end(), [](std::uint16_t v) { return v != 0xFFFF; }));
        icons.push_back(px);
    }
    std::sort(icons.begin(), icons.end());
    CHECK(std::unique(icons.begin(), icons.end()) == icons.end());
}
void cardRemoved(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/EACT/A.pceact", "x");
    r.key(pk::F2);
    card().setPresent(false);
    r.key(EXE);
    CHECK(starts(error(r), "Storage ERROR"));
    r.key(EXIT); r.closeError();
    CHECK(scr(r) == "home");
    r.key(pk::F2);
    CHECK(starts(error(r), "Storage ERROR"));
    board::host::setFileSystem(nullptr);
    r.key(pk::F2);
    CHECK(starts(error(r), "Storage ERROR"));
    CHECK(!r.ws().matrices.mat[0].empty());                       // nessuna perdita
}
// ---- cartelle
void makeFolder(Rig& r) {
    fresh(r);
    r.key(pk::F2); r.key(pk::F4); r.key(pk::F1);
    name(r, "scuola");                                            // le minuscole diventano maiuscole
    CHECK(card().exists("PICOCALC/SCUOLA") && P(r).lines == std::vector<std::string>{"SCUOLA"} && !r.error());
    r.key(EXE); r.key(pk::F4); r.key(pk::F1); name(r, "DENTRO");
    CHECK(card().exists("PICOCALC/SCUOLA/DENTRO"));
    r.key(pk::F4); r.key(pk::F1); r.type("NO"); r.key(EXIT);      // EXIT annulla
    CHECK(!card().exists("PICOCALC/SCUOLA/NO") && scr(r) == "storage");
}
void invalidName(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/USATO/x.txt", "x");
    r.key(pk::F2); r.key(pk::F4); r.key(pk::F1); name(r, "USATO");
    CHECK(starts(error(r), "Invalid Name"));
    r.key(pk::F4); r.key(pk::F1); name(r, "CON");
    CHECK(starts(error(r), "Invalid Name") && !card().exists("PICOCALC/CON"));
    r.key(pk::F4); r.key(pk::F1); name(r, "NOVECARATTERI");       // al piu' otto caratteri
    CHECK(card().exists("PICOCALC/NOVECARA"));
}
void renameFolder(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/VECCHIA/x.txt", "x");
    r.key(pk::F2); r.key(pk::F4); r.key(pk::F2); name(r, "NUOVA");
    CHECK(card().exists("PICOCALC/NUOVA/x.txt") && !card().exists("PICOCALC/VECCHIA") && P(r).lines == std::vector<std::string>{"NUOVA"});
}
void reservedFolder(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/EACT/A.pceact", "x");
    r.key(pk::F2); r.key(pk::F4); r.key(pk::F2);
    CHECK(starts(error(r), "Invalid Name") && card().exists("PICOCALC/EACT"));
    r.key(EXIT);
    r.key(EXE);                                                   // si apre e si svuota
    CHECK(P(r).lines == std::vector<std::string>{"A.pceact"});
}
// ---- dettaglio
std::string picture(int w, int h, std::uint16_t color) {
    std::vector<std::uint16_t> px(static_cast<std::size_t>(w * h), color);
    pict::Image img;
    CHECK(pict::encode(px.data(), w, w, h, img));
    const auto d = pict::serialize(img);
    return {d.begin(), d.end()};
}
void detail(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/NOTE.txt", "12345");
    fixture::put(card(), "PICOCALC/PICT/BLU.pcpict", picture(320, 200, 0x001F));
    r.key(pk::F2);
    CHECK(go(r, "NOTE.txt"));
    r.key(pk::F5);
    CHECK(scr(r) == "detail");
    const auto d = P(r).detail;
    CHECK(d.size() == 3 && d[0].second == "NOTE.txt" && d[2].first == "Size(Byte)" && d[2].second == "5");
    r.key(EXIT); CHECK(scr(r) == "storage");
    r.key(pk::Right); CHECK(scr(r) == "detail");                  // → come F5
    r.key(pk::Right); CHECK(scr(r) == "detail");                  // un testo non ha anteprima
    r.key(pk::Left); CHECK(scr(r) == "storage");
    CHECK(go(r, "PICT")); r.key(EXE); r.key(pk::F5);
    CHECK(P(r).detail.back().second.find("320") != std::string::npos);
}
void preview(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/PICT/BLU.pcpict", picture(320, 200, 0x001F));
    r.key(pk::F2); r.key(EXE); r.key(pk::Right); r.key(pk::Right);
    CHECK(scr(r) == "preview" && board::graphics().pixels()[160 * 320 + 160] == 0x001F);
    r.key(pk::Left); CHECK(scr(r) == "detail");
    // Un flipbook mostra il primo fotogramma.
    std::vector<std::vector<std::uint8_t>> pics;
    for (std::uint16_t color : {0xF800, 0x07E0}) { const std::string s = picture(320, 200, color); pics.emplace_back(s.begin(), s.end()); }
    std::vector<std::uint8_t> book;
    CHECK(pplot::makeBook(pics, book).empty());
    fixture::put(card(), "PICOCALC/PICT/LIBRO.pcbook", std::string(book.begin(), book.end()));
    r.key(EXIT); r.key(EXIT); r.key(EXE);
    CHECK(go(r, "LIBRO.pcbook"));
    r.key(pk::Right); r.key(pk::Right);
    CHECK(scr(r) == "preview" && board::graphics().pixels()[160 * 320 + 160] == 0xF800);
    // Un'immagine danneggiata lo dice e non ha anteprima.
    fixture::put(card(), "PICOCALC/PICT/ROTTA.pcpict", "xx");
    r.key(pk::Left); r.key(EXIT); r.key(EXIT); r.key(EXE);
    CHECK(go(r, "ROTTA.pcpict"));
    r.key(pk::Right); r.key(pk::Right);
    CHECK(scr(r) == "detail" && !r.error());
}
void detailNext(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/CART/x.txt", "x");
    for (const char* n : {"A.txt", "B.txt"}) fixture::put(card(), std::string("PICOCALC/") + n, "x");
    fixture::put(card(), "PICOCALC/C.pcpict", picture(320, 320, 0xF800)); fixture::put(card(), "PICOCALC/D.pcpict", picture(320, 320, 0x07E0));
    r.key(pk::F2);
    CHECK(go(r, "A.txt"));
    r.key(pk::F5);
    r.key(pk::Up); CHECK(P(r).detail[0].second == "A.txt");       // sopra c'e' solo una cartella
    r.key(pk::Down); CHECK(P(r).detail[0].second == "B.txt");
    r.key(pk::Down); r.key(pk::Right); CHECK(scr(r) == "preview");
    r.key(pk::Down); CHECK(scr(r) == "preview" && P(r).detail[0].second == "D.pcpict" && board::graphics().pixels()[160 * 320 + 160] == 0x07E0);
    r.key(pk::Down); CHECK(P(r).detail[0].second == "D.pcpict");
    r.key(pk::Up); r.key(pk::Up); CHECK(scr(r) == "detail" && P(r).detail[0].second == "B.txt");   // da un'immagine a un testo
}
// ---- scelta
void selectToggle(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    CHECK(go(r, "CONICS")); r.key(pk::F1); CHECK(go(r, "EQUATION")); r.key(pk::F1);
    CHECK(mark(r, "CONICS") == "full" && mark(r, "EQUATION") == "full" && mark(r, "SETUP").empty());
    r.key(pk::F1);
    CHECK(mark(r, "EQUATION").empty() && mark(r, "CONICS") == "full");
}
void selectGroup(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    CHECK(go(r, "MAT_VCT")); r.key(pk::F1); r.key(EXE);
    for (const auto& m : P(r).marks) CHECK(m == "full");
    r.key(pk::F1);                                                // toglie MAT A dal gruppo scelto
    CHECK(mark(r, "MAT A").empty() && mark(r, "VCT B") == "full");
    r.key(EXIT); CHECK(mark(r, "MAT_VCT") == "part");             // segno vuoto sul gruppo
    r.key(pk::F1); CHECK(mark(r, "MAT_VCT").empty()); r.key(EXE);
    for (const auto& m : P(r).marks) CHECK(m.empty());
    // Lo stesso con le cartelle dell'archivio.
    fixture::put(card(), "PICOCALC/C/A.txt", "x"); fixture::put(card(), "PICOCALC/C/B.txt", "x");
    r.key(SHIFT); r.key(EXIT); r.key(pk::F2); r.key(EXE); r.key(pk::F1); r.key(EXIT);
    CHECK(mark(r, "C") == "part");
    r.key(EXE); r.key(pk::Down); r.key(pk::F1); r.key(EXIT);
    CHECK(mark(r, "C") == "full");
}
void selectionCleared(Rig& r) {
    fresh(r);
    r.key(pk::F1); r.key(pk::F1);
    CHECK(P(r).marks[0] == "full");
    r.key(EXIT); r.key(pk::F1);
    for (const auto& m : P(r).marks) CHECK(m.empty());
}
void noSelection(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    CHECK(go(r, "STRING")); r.key(EXE); r.key(pk::F6);
    CHECK(P(r).confirm == "Eliminare STRING 20?");
    r.key(pk::F1);
    CHECK(r.ws().strings[19].empty() && !r.ws().functionMemories[3].empty());
}
// ---- COPY
void copyToStorage(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/SCUOLA/x.txt", "x");
    r.key(pk::F1);
    CHECK(go(r, "MAT_VCT")); r.key(pk::F1); CHECK(go(r, "STRING")); r.key(pk::F1);
    r.key(pk::F2);
    CHECK(scr(r) == "folders" && P(r).lines[0] == "ROOT" && P(r).lines.back() == "SCUOLA");
    CHECK(go(r, "SCUOLA")); r.key(pk::F1);
    CHECK(P(r).header == "SMEM\\SCUOLA");
    r.key(pk::F1); name(r, "dati");                               // SAVE•AS
    CHECK(P(r).notice == "Complete!" && scr(r) == "main");
    r.key(EXIT);
    const std::string raw = fixture::get(card(), "PICOCALC/SCUOLA/DATI.pcmem");
    std::vector<std::uint8_t> payload;
    mainmem::MemoryFile f;
    CHECK(files::decodeTypedFile(files::FileType::Memory, {raw.begin(), raw.end()}, payload) == Status::Ok && mainmem::decodeFile(payload.data(), payload.size(), f));
    CHECK(f.items.size() == 6 && f.items[0].name == "MAT A" && f.items[5].name == "STRING 20");   // tutte in un solo file
    r.key(pk::F2); r.key(EXIT); CHECK(scr(r) == "main");          // EXIT annulla
    r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); r.type("X"); r.key(EXIT);
    CHECK(!card().exists("PICOCALC/X.pcmem") && scr(r) == "main");
}
void copyExisting(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/DATI.pcmem", "vecchio");
    r.key(pk::F1); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); r.type("DATI"); r.key(EXE);
    CHECK(fixture::get(card(), "PICOCALC/DATI.pcmem") == "vecchio");
    r.key(pk::F6);                                                // No
    CHECK(fixture::get(card(), "PICOCALC/DATI.pcmem") == "vecchio");
    r.key(EXIT);
    r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); r.type("DATI"); r.key(EXE); r.key(pk::F1);
    CHECK(P(r).notice == "Complete!" && fixture::get(card(), "PICOCALC/DATI.pcmem") != "vecchio");
}
void invalidType(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/NOTE.txt", "x");
    r.key(pk::F2); r.key(pk::F2);
    CHECK(starts(error(r), "Invalid Type"));
    fixture::put(card(), "PICOCALC/ROTTO.pcmem", "non e' un file di memoria");
    r.key(EXIT); r.key(pk::F2); CHECK(go(r, "ROTTO.pcmem")); r.key(pk::F2);
    CHECK(starts(error(r), "Data ERROR") && r.ws().strings[19] == "CIAO");
}
void put(const std::string& path, const Workspace& w, const std::vector<mainmem::Item>& items) {
    const auto raw = files::encodeTypedFile(files::FileType::Memory, mainmem::encodeFile(mainmem::makeFile(w, items)));
    fixture::put(card(), path, std::string(raw.begin(), raw.end()));
}
using mainmem::Kind;
void copyToMain(Rig& r) {
    fresh(r);
    const auto src = std::make_unique<Workspace>();
    src->matrices.mat[0] = fixture::matrix(100, 1, 1); src->matrices.mat[25] = fixture::matrix(200, 1, 1); src->matrices.vct[1] = fixture::matrix(300, 1, 2, ValueType::Vector); src->strings[19] = "NUOVA";
    put("PICOCALC/D.pcmem", *src, {{Kind::Matrix, 0}, {Kind::Matrix, 25}, {Kind::String, 19}, {Kind::Vector, 1}});
    r.key(pk::F2); r.key(pk::F2);
    CHECK(P(r).overwrite == "MAT A"); r.key(pk::F1);              // Yes
    CHECK(P(r).overwrite == "MAT Z" && r.ws().matrices.mat[0].re[0] == 100); r.key(pk::F6);   // No: salta
    CHECK(P(r).overwrite == "VCT B" && r.ws().matrices.mat[25].re[0] == 5 && r.ws().strings[19] == "NUOVA");   // STRING senza conferma
    r.key(AC);                                                    // ferma: cio' che e' copiato resta
    CHECK(P(r).overwrite.empty() && P(r).notice.empty() && r.ws().matrices.vct[1].re[0] == 3 && r.ws().matrices.mat[0].re[0] == 100);
    r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); r.key(pk::F1);
    CHECK(P(r).notice == "Complete!" && r.ws().matrices.vct[1].re[0] == 300);
    r.key(EXIT);
}
void lowBattery(Rig& r) {
    fresh(r);
    board::host::setBattery(5, false);
    put("PICOCALC/D.pcmem", r.ws(), {{Kind::String, 19}});
    r.key(pk::F1); r.key(pk::F2);
    CHECK(starts(error(r), "Low Battery") && scr(r) == "main");
    r.key(EXIT); r.key(pk::F2); r.key(pk::F2);
    CHECK(starts(error(r), "Low Battery"));
    board::host::setBattery(5, true);                             // in carica si puo'
    r.key(pk::F2);
    CHECK(P(r).notice == "Complete!");
}
void memoryFullUi(Rig& r) {
    fresh(r);
    // microSD piena: niente a meta'
    card().setCapacity(card().used() + 100);
    r.key(pk::F1); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); name(r, "DATI");
    CHECK(starts(error(r), "Memory Full") && !card().exists("PICOCALC/DATI.pcmem") && !card().exists("PICOCALC/DATI.pcmem.tmp"));
    card().setCapacity(16u * 1024u * 1024u);
    // memoria principale piena: la voce che non entra non si copia
    const auto src = std::make_unique<Workspace>();
    src->matrices.mat[7] = fixture::matrix(1, 99, 99); src->matrices.mat[8] = fixture::matrix(1, 99, 99);
    put("PICOCALC/D.pcmem", *src, {{Kind::Matrix, 7}, {Kind::Matrix, 8}});
    auto store = std::make_unique<Workspace>();
    for (int k = 0; k < 2; ++k) r.ws().matrices.mat[static_cast<std::size_t>(10 + k)] = fixture::matrix(k, 99, 90);   // oltre il limite delle matrici insieme
    r.key(SHIFT); r.key(EXIT); r.key(pk::F2); r.key(pk::F2);
    CHECK(starts(error(r), "Memory Full") && r.ws().matrices.mat[8].empty());
}
// ---- DELETE, SEARCH
void deleteMain(Rig& r) {
    fresh(r);
    r.key(pk::F1);
    CHECK(go(r, "MAT_VCT")); r.key(pk::F1); CHECK(go(r, "SYSTEM")); r.key(pk::F1); r.key(pk::F6);
    CHECK(P(r).confirm == "Eliminare le voci scelte (2)?");
    r.key(pk::F6);                                                // No
    CHECK(!r.ws().matrices.mat[0].empty());
    r.key(pk::F6); r.key(pk::F1);
    CHECK(r.ws().matrices.mat[0].empty() && r.ws().matrices.vctAns.empty() && r.ws().history.empty() && r.ws().strings[19] == "CIAO");
    const auto p = P(r);
    CHECK(std::find(p.lines.begin(), p.lines.end(), "MAT_VCT") == p.lines.end() && scr(r) == "main");
}
void deleteFiles(Rig& r) {
    fresh(r);
    for (const char* n : {"A.txt", "B.txt", "C.txt"}) fixture::put(card(), std::string("PICOCALC/") + n, "x");
    r.key(pk::F2); r.key(pk::F1); r.key(pk::Down); r.key(pk::Down); r.key(pk::F1); r.key(pk::F6); r.key(pk::F1); r.settle();
    CHECK(P(r).lines == std::vector<std::string>{"B.txt"} && scr(r) == "storage");
    r.key(pk::F6);
    CHECK(P(r).confirm == "Eliminare B.txt?");
    r.key(EXIT);
    CHECK(card().exists("PICOCALC/B.txt"));
}
void deleteTree(Rig& r) {
    fresh(r);
    for (int k = 0; k < 200; ++k) fixture::put(card(), "PICOCALC/GRANDE/S" + std::to_string(k % 7) + "/F" + std::to_string(k) + ".txt", "x");
    fixture::put(card(), "PICOCALC/RESTA.txt", "x");
    r.key(pk::F2); CHECK(go(r, "GRANDE")); r.key(pk::F6); r.raw(testrig::press(pk::F1));
    CHECK(scr(r) == "work");                                      // a passi, con l'avanzamento
    r.raw(testrig::press(AC));
    r.settle();
    CHECK(scr(r) == "storage" && card().exists("PICOCALC/GRANDE") && !r.error());   // AC: il resto rimane
    CHECK(go(r, "GRANDE")); r.key(pk::F6); r.key(pk::F1); r.settle();
    CHECK(P(r).lines == std::vector<std::string>{"RESTA.txt"});
}
void searchR(Rig& r) {
    fresh(r);
    r.key(pk::F1); r.key(pk::F3); name(r, "r");
    CHECK(P(r).lines[static_cast<std::size_t>(P(r).selected)] == "RECURSION");
    r.key(pk::F3); name(r, "VCT");                                // dentro un gruppo
    CHECK(P(r).header == "MAT_VCT" && P(r).lines[static_cast<std::size_t>(P(r).selected)] == "VCT B");
    r.key(pk::F3); name(r, "QQ");
    CHECK(starts(error(r), "Not Found"));
    fixture::put(card(), "PICOCALC/ALFA.txt", "x"); fixture::put(card(), "PICOCALC/ROMA.txt", "x");
    r.key(SHIFT); r.key(EXIT); r.key(pk::F2); r.key(pk::F3); name(r, "ro");
    CHECK(P(r).lines[static_cast<std::size_t>(P(r).selected)] == "ROMA.txt");
}
// ---- BACKUP
void backupRoundTrip(Rig& r) {
    fresh(r);
    r.ws().settings.wifiPassword = "segretissima";
    fixture::put(card(), "PICOCALC/COPIE/x.txt", "x");
    const auto before = serializeWorkspace(r.ws());
    r.key(pk::F4); r.key(pk::F1);
    CHECK(go(r, "COPIE")); r.key(EXE);
    CHECK(P(r).notice == "Complete!");
    r.key(EXIT);
    CHECK(fixture::get(card(), "PICOCALC/COPIE/BACKUP.pcmem").find("segretissima") == std::string::npos);
    r.ws().matrices.mat[0] = CalcValue{}; r.ws().strings[19] = "persa";
    r.key(pk::F2); CHECK(go(r, "COPIE")); r.key(EXE);
    CHECK(P(r).confirm == "Sostituire la memoria principale?");
    r.key(pk::F1);
    CHECK(P(r).notice == "Complete!" && serializeWorkspace(r.ws()) == before);   // identico, segreti compresi
    r.key(EXIT);
}
void backupExisting(Rig& r) {
    fresh(r);
    r.key(pk::F4); r.key(pk::F1); r.key(EXE); r.key(EXIT);        // ROOT
    const std::string first = fixture::get(card(), "PICOCALC/BACKUP.pcmem");
    r.ws().strings[0] = "altro";
    r.key(pk::F1); r.key(EXE);
    CHECK(P(r).confirm == "Sostituire il backup esistente?");
    r.key(pk::F6);
    CHECK(fixture::get(card(), "PICOCALC/BACKUP.pcmem") == first);
    r.key(pk::F1); r.key(EXE); r.key(pk::F1);
    CHECK(P(r).notice == "Complete!" && fixture::get(card(), "PICOCALC/BACKUP.pcmem") != first);
    r.key(EXIT);
    (void)card().remove("PICOCALC/BACKUP.pcmem");
    card().setCapacity(card().used() + 50);
    r.key(pk::F1); r.key(EXE);
    CHECK(starts(error(r), "Memory Full") && !card().exists("PICOCALC/BACKUP.pcmem"));
}
std::vector<std::uint16_t> frame() { const auto& c = board::graphics(); return {c.pixels(), c.pixels() + c.width() * c.height()}; }
void backupInfo(Rig& r) {
    fresh(r);
    r.key(pk::F4);
    const auto none = frame();
    r.key(pk::F1); r.key(EXE); r.key(EXIT);
    CHECK(scr(r) == "backup" && frame() != none);                 // la schermata dice dove si trova
    r.key(EXIT); r.key(pk::F4);
    CHECK(frame() != none);
}
void backupLoad(Rig& r) {
    fresh(r);
    r.key(pk::F4); r.key(pk::F2); r.key(EXE);
    CHECK(P(r).notice == "No Data"); r.key(EXIT);
    CHECK(scr(r) == "backup");
    r.key(pk::F1); r.key(EXE); r.key(EXIT);
    r.ws().strings[19] = "resta";
    r.key(pk::F2); r.key(EXE); r.key(pk::F6);                     // No
    CHECK(r.ws().strings[19] == "resta");
    auto* raw = card().data("PICOCALC/BACKUP.pcmem");
    CHECK(raw != nullptr);
    (*raw)[raw->size() / 2] ^= 1;
    r.key(pk::F2); r.key(EXE); r.key(pk::F1);
    CHECK(starts(error(r), "Data ERROR") && r.ws().strings[19] == "resta");   // danneggiato: niente cambia
}
void optimize(Rig& r) {
    fresh(r);
    fixture::put(card(), "PICOCALC/LINK/00112233.part", std::string(300 * 1024, 'x'));
    fixture::put(card(), "PICOCALC/MIO.tmp", "resta");
    r.key(pk::F5); r.settle();
    CHECK(starts(P(r).notice, "Complete!") && P(r).notice.find("300 KBytes") != std::string::npos);
    CHECK(!card().exists("PICOCALC/LINK/00112233.part") && card().exists("PICOCALC/MIO.tmp"));
    r.key(EXIT);
    CHECK(scr(r) == "home");
    card().setPresent(false);
    r.key(pk::F5); r.settle();
    CHECK(starts(error(r), "Storage ERROR") && scr(r) == "home");
}
} // namespace

int main() {
    board::init();
    auto rig = std::make_unique<Rig>();
    Rig& r = *rig;
    home(r); mainList(r); statusFree(r); groupsOpenClose(r); storagePath(r); longNames(r); folderLimitUi(r); levelsUi(r); noData(r); storageIcons(r); cardRemoved(r);
    makeFolder(r); invalidName(r); renameFolder(r); reservedFolder(r); detail(r); preview(r); detailNext(r); selectToggle(r); selectGroup(r); selectionCleared(r); noSelection(r);
    copyToStorage(r); copyExisting(r); invalidType(r); copyToMain(r); lowBattery(r); memoryFullUi(r); deleteMain(r); deleteFiles(r); deleteTree(r); searchR(r);
    backupRoundTrip(r); backupExisting(r); backupInfo(r); backupLoad(r); optimize(r);
    return testutil::finish("memory_flow_test");
}
