// v1.20.0: flusso dell'interfaccia di Program con il firmware vero (app_rig,
// solo Pimoroni Pico Plus 2 W): migrazione dei programmi della v1.17.0 al
// primo avvio, gestore dei file (NEW, RENAME, COPY, MOVE, DEL, DEL-ALL,
// SEARCH, SORT, PASS), editor (FIND, REPLACE, UNDO/REDO, JUMP, SAVE), RUN con
// l'input e la fine dell'input (Ctrl+D), DEBUG con un punto d'interruzione,
// LIB (LOCAL dal repository copiato sulla SD, INFO, VERIFY, DEL) e SD assente.
#include "app_rig.hpp"
#include "file_store.hpp"
#include "code_store.hpp"
#include "program_mode.hpp"
#include "test_util.hpp"
#include <filesystem>
#include <fstream>

using namespace fx;
using namespace fx::app;
namespace pk = fx::pckey;

namespace {
template <class A> std::string screen(testrig::Rig& r) { A* a = r.active<A>(); return a ? a->screenName() : "-"; }
files::RamFileSystem& card() { return static_cast<files::RamFileSystem&>(board::host::ramCard()); }
void put(files::FileSystem& fs, const std::string& path, const std::string& text) {
    const std::size_t slash = path.rfind('/');
    if (slash != std::string::npos) (void)fs.makeDirs(path.substr(0, slash));
    CHECK(files::writeAtomic(fs, path, reinterpret_cast<const std::uint8_t*>(text.data()), text.size()) == files::Status::Ok);
}
std::string get(const std::string& path) {
    std::vector<std::uint8_t> d;
    if (files::readAll(card(), path, d, 8u << 20) != files::Status::Ok) return "<assente>";
    return std::string(d.begin(), d.end());
}
bool exists(const std::string& path) { files::Entry e; return card().stat(path, e) == files::Status::Ok; }
void ticks(testrig::Rig& r, int n, std::uint32_t ms = 30) {
    for (int i = 0; i < n; ++i) { board::host::advance(ms); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
}
std::string toast(testrig::Rig& r) { return r.fw.apps().context().toastText(); }
void ctrl(testrig::Rig& r, char c) {
    r.raw(testrig::press(pk::ModCtrl, 1));
    r.raw(testrig::press(static_cast<std::uint8_t>(c)));
    r.raw(testrig::press(pk::ModCtrl, 3));
}
void clearField(testrig::Rig& r, int n = 48) { for (int i = 0; i < n; ++i) r.key(pk::Backspace); }
void page(testrig::Rig& r, int pages) { for (int i = 0; i < pages; ++i) r.key(pk::F6); }   // ▷
// v1.21.0: Program aperto da capo nella cartella data (EXIT fino al menu, poi "b").
void openIn(testrig::Rig& r, const std::string& folder) {
    for (int i = 0; i < 12 && r.fw.apps().activeId() == AppId::Program; ++i) { r.closeError(); r.key(pk::Esc); }
    if (r.fw.apps().activeId() != AppId::Program) r.home();
    r.ws().program.folder = folder;
    r.type("b");
}
ProgramApp& prg(testrig::Rig& r) { return *r.active<ProgramApp>(); }
bool hasRow(testrig::Rig& r, const std::string& prefix) {
    for (const std::string& row : prg(r).rows()) if (row.rfind(prefix, 0) == 0) return true;
    return false;
}
// SD-03: una SD protetta (legge, rifiuta ogni scrittura con IoError come FR_WRITE_PROTECTED)
class ProtectedCard final : public files::FileSystem {
public:
    explicit ProtectedCard(files::FileSystem& under) : u_(under) {}
    const char* name() const noexcept override { return "RO"; }
    files::Status status() override { return u_.status(); }
    files::Status list(const std::string& d, std::vector<files::Entry>& out) override { return u_.list(d, out); }
    files::Status stat(const std::string& p, files::Entry& out) override { return u_.stat(p, out); }
    files::Status openRead(const std::string& p, std::unique_ptr<files::Reader>& out) override { return u_.openRead(p, out); }
    files::Status openWrite(const std::string&, std::unique_ptr<files::Writer>&) override { return files::Status::IoError; }
    files::Status remove(const std::string&) override { return files::Status::IoError; }
    files::Status rename(const std::string&, const std::string&) override { return files::Status::IoError; }
    files::Status makeDirs(const std::string& p) override {
        files::Entry e;
        return u_.stat(p, e) == files::Status::Ok && e.directory ? files::Status::Ok : files::Status::IoError;
    }
    files::Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
private:
    files::FileSystem& u_;
};
void copyRepository(const std::string& to) {
    for (const auto& e : std::filesystem::recursive_directory_iterator(FXAI_LIBRARIES_DIR)) {
        if (!e.is_regular_file()) continue;
        std::ifstream in(e.path(), std::ios::binary);
        put(card(), to + "/" + std::filesystem::relative(e.path(), FXAI_LIBRARIES_DIR).generic_string(),
            std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()));
    }
}
} // namespace

int main() {
    // ---- migrazione: programmi della v1.17.0 in PICOCALC/PROG, proposta al primo ingresso.
    // v1.23.0: si leggono dalla microSD (quelli della flash interna ci arrivano con la
    // migrazione dei file della flash, provata in flash_migration_test).
    auto r = std::make_unique<testrig::Rig>();
    files::FileSystem* flash = &card();
    put(*flash, "PICOCALC/PROG/VECCHIO.pcprog", progmode::encodeProgram(prog::Dialect::C, "int main(void) { return 0; }\n"));
    put(*flash, "PICOCALC/PY/grafico.py", "print(1)\n");
    r->type("b");
    CHECK(r->fw.apps().activeId() == AppId::Program && screen<ProgramApp>(*r) == "list");
    CHECK(!r->ws().program.migrationAsked);
    r->key(pk::Enter);                                                      // menu: converti, originali tenuti
    CHECK(get("PICOCALC/CODE/C/VECCHIO.c") == "int main(void) { return 0; }\n" && exists("PICOCALC/CODE/PY/grafico.py"));
    CHECK(r->ws().program.migrationAsked && toast(*r).find("Convertiti 2") != std::string::npos);
    files::Entry fe;
    CHECK(flash->stat("PICOCALC/PROG/VECCHIO.pcprog", fe) == files::Status::Ok);   // originali tenuti
    r->key(pk::Esc);
    r->type("b");                                                           // riaperta: niente seconda proposta
    CHECK(screen<ProgramApp>(*r) == "list");

    // ---- NEW > File in CODE/CPP, editor: FIND, REPLACE, UNDO, REDO, JUMP, SAVE, RUN
    r->key(pk::Home); r->key(pk::Down); r->key(pk::Enter);                  // CODE/CPP
    r->key(pk::F3); r->key(pk::Enter);                                      // NEW > File
    r->key(pk::Enter);                                                      // v1.21.0: modello Ciao
    r->enter("CONTI");
    r->enter("");                                                           // password vuota: nessuna
    CHECK(screen<ProgramApp>(*r) == "edit" && exists("PICOCALC/CODE/CPP/CONTI.cpp"));
    r->key(pk::F4); r->enter("Ciao"); r->enter("Salve");                    // REPL Ciao -> Salve
    r->type("2");                                                           // Tutti
    CHECK(toast(*r) == "1 sostituzioni");
    r->key(pk::F2);                                                         // SAVE
    CHECK(get("PICOCALC/CODE/CPP/CONTI.cpp").find("Salve") != std::string::npos);
    page(*r, 1); r->key(pk::F1);                                            // UNDO
    page(*r, 2); r->key(pk::F2);                                            // SAVE
    CHECK(get("PICOCALC/CODE/CPP/CONTI.cpp").find("Ciao") != std::string::npos);
    page(*r, 1); r->key(pk::F2);                                            // REDO
    page(*r, 2); r->key(pk::F2);
    CHECK(get("PICOCALC/CODE/CPP/CONTI.cpp").find("Salve") != std::string::npos);
    r->key(pk::F4); r->enter("Salve");                                      // REPL: "Ciao" proposto, sostituito scrivendo
    r->key(pk::Backspace); r->enter("");                                    // ... con (vuoto): cancella
    r->type("2");                                                           // Tutti
    CHECK(toast(*r) == "1 sostituzioni");
    r->key(pk::F2);                                                         // SAVE
    CHECK(get("PICOCALC/CODE/CPP/CONTI.cpp").find("Salve") == std::string::npos);
    page(*r, 1); r->key(pk::F1);                                            // UNDO
    page(*r, 2); r->key(pk::F2);                                            // SAVE
    CHECK(get("PICOCALC/CODE/CPP/CONTI.cpp").find("Salve") != std::string::npos);
    r->key(pk::F5); r->key(pk::F3); r->enter("");                           // JUMP > LINE: il numero vuoto non basta
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);                                                        // annulla la domanda
    r->key(pk::F3); r->enter("nessuno");                                    // FIND non trovato
    CHECK(toast(*r).find("non trovato") != std::string::npos);
    r->key(pk::F5); r->key(pk::F3); r->enter("99");                         // JUMP > LINE oltre la fine
    CHECK(toast(*r).find("riga 99") != std::string::npos);
    // testo scritto con la tastiera: rientro automatico dopo '{'
    r->key(pk::F5); r->key(pk::F3); r->enter("3");                          // int main() {
    r->key(pk::End); r->key(pk::Enter);
    r->type("fx::setVar(\"A\", 7);");
    r->key(pk::F1);                                                         // RUN (salva e esegue)
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && r->ws().memory.recall('A') == 7);
    CHECK(get("PICOCALC/CODE/CPP/CONTI.cpp").find("    fx::setVar(\"A\", 7);") != std::string::npos);
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "list");

    // ---- file grande (3 MB, oltre i 256 KB dell'editor): a blocchi di 128 KB, modifica e salvataggio del solo blocco
    {
        std::string big;
        for (int i = 0; big.size() < 3u * 1024u * 1024u; ++i) big += "// riga " + std::to_string(i) + " del file grande\n";
        big += "// ultima riga senza a capo";
        put(card(), "PICOCALC/CODE/CPP/GRANDE.cpp", big);
        r->key(pk::Esc); r->key(pk::Enter);                                 // l'elenco si rilegge
        r->type("G"); r->key(pk::F2);                                       // EDIT
        CHECK(screen<ProgramApp>(*r) == "edit" && toast(*r).find("blocchi") != std::string::npos);
        page(*r, 2); r->key(pk::F2);                                        // BTM del blocco
        r->key(pk::PageDown);                                               // blocco seguente
        r->type("@");
        ctrl(*r, 's');                                                      // Ctrl+S
        const std::size_t first = big.rfind('\n', 128u * 1024u) + 1;        // il primo blocco finisce a fine riga
        const std::string want = big.substr(0, first) + "@" + big.substr(first);
        CHECK(get("PICOCALC/CODE/CPP/GRANDE.cpp") == want);
        // fino all'ultimo blocco: l'ultima riga resta senza a capo
        for (int i = 0; i < 40; ++i) { r->key(pk::F2); r->key(pk::PageDown); }
        r->key(pk::End);
        r->type("!");
        ctrl(*r, 's');
        CHECK(get("PICOCALC/CODE/CPP/GRANDE.cpp") == want + "!");
        r->key(pk::PageUp); r->key(pk::Home);
        page(*r, 1);                                                        // pagina 1
        r->key(pk::Esc);
        CHECK(screen<ProgramApp>(*r) == "list");
        CHECK(card().remove("PICOCALC/CODE/CPP/GRANDE.cpp") == files::Status::Ok);
        r->key(pk::Esc); r->key(pk::Enter);
    }

    // ---- input e fine dell'input (Ctrl+D)
    put(card(), "PICOCALC/CODE/CPP/SOMMA.cpp", "#include <iostream>\nint main() { int x, s = 0; while (std::cin >> x) s += x; fx::setVar(\"C\", s); return 0; }\n");
    r->key(pk::Esc); r->key(pk::Enter);                                     // l'elenco si rilegge
    r->type("S"); r->key(pk::Enter);                                        // salto alla lettera S, EXE = RUN
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "input");
    r->enter("4 5");
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "input");
    ctrl(*r, 'd');
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && r->ws().memory.recall('C') == 9);
    r->key(pk::Esc);
    if (screen<ProgramApp>(*r) == "edit") r->key(pk::Esc);

    // ---- gestore dei file: RENAME, COPY, MOVE, SEARCH, SORT, DEL, DEL-ALL
    CHECK(screen<ProgramApp>(*r) == "list");
    r->type("C");                                                           // CONTI.cpp
    page(*r, 1); r->key(pk::F2);                                            // REN
    clearField(*r);
    r->enter("CASSA.cpp");
    CHECK(exists("PICOCALC/CODE/CPP/CASSA.cpp") && !exists("PICOCALC/CODE/CPP/CONTI.cpp"));
    page(*r, 2);                                                            // pagina 1
    r->key(pk::F3); r->key(pk::Down); r->key(pk::Down); r->key(pk::Enter);  // NEW > Cartella
    r->enter("Archivio");
    CHECK(exists("PICOCALC/CODE/CPP/Archivio"));
    r->type("C");                                                           // CASSA.cpp
    page(*r, 1); r->key(pk::F3);                                            // COPY
    r->key(pk::Up); r->key(pk::Enter);                                      // in CPP/Archivio (l'elenco e' circolare: Su = ultima)
    CHECK(exists("PICOCALC/CODE/CPP/Archivio/CASSA.cpp") && exists("PICOCALC/CODE/CPP/CASSA.cpp"));
    r->type("S");                                                           // SOMMA.cpp
    r->key(pk::F4);                                                         // MOVE
    r->key(pk::Up); r->key(pk::Enter);
    CHECK(exists("PICOCALC/CODE/CPP/Archivio/SOMMA.cpp") && !exists("PICOCALC/CODE/CPP/SOMMA.cpp"));
    r->key(pk::F1); r->enter("som");                                        // SEARCH "som"
    r->key(pk::Enter);                                                      // CPP/Archivio/SOMMA.cpp
    r->key(pk::F5);                                                         // SORT: tipo
    CHECK(toast(*r) == "Ordine: tipo" && r->ws().program.sort == 1);
    r->key(pk::F5); r->key(pk::F5);                                         // dimensione, nome
    CHECK(r->ws().program.sort == 0);
    page(*r, 2);                                                            // pagina 1
    r->type("S"); r->key(pk::F4);                                           // DEL SOMMA.cpp: No
    r->key(pk::Esc);
    CHECK(exists("PICOCALC/CODE/CPP/Archivio/SOMMA.cpp"));
    r->key(pk::F4); r->key(pk::F1);                                         // DEL: Si'
    CHECK(!exists("PICOCALC/CODE/CPP/Archivio/SOMMA.cpp") && exists("PICOCALC/CODE/CPP/Archivio/CASSA.cpp"));
    r->key(pk::F5); r->key(pk::F1);                                         // DEL-ALL in Archivio
    CHECK(!exists("PICOCALC/CODE/CPP/Archivio/CASSA.cpp") && exists("PICOCALC/CODE/CPP/Archivio"));
    r->key(pk::Esc);                                                        // su: CODE/CPP

    // ---- password: chiesta per EDIT, non per RUN
    r->type("C");                                                           // CASSA.cpp
    page(*r, 2); r->key(pk::F1);                                            // PASS
    r->enter("abc");
    CHECK(toast(*r).find("Password impostata") != std::string::npos);
    {
        // PM-01 (v1.21.0): '*' dopo il nome dei file protetti, come la fx-CG50
        const auto rows = r->active<ProgramApp>()->rows();
        bool star = false;
        for (const std::string& row : rows) star = star || row.rfind("CASSA.cpp*", 0) == 0;
        CHECK(star);
        for (const std::string& row : rows) CHECK(row.find("(password)") == std::string::npos);
    }
    page(*r, 1);                                                            // pagina 1
    r->key(pk::F2); r->enter("zzz");                                        // EDIT con la password sbagliata
    CHECK(r->error() && r->errorDetail().find("password errata") != std::string::npos);
    r->closeError();
    page(*r, 2); r->key(pk::F4); r->enter("zzz");                           // DEBUG mostra il sorgente: chiede la password
    CHECK(r->error() && r->errorDetail().find("password errata") != std::string::npos);
    r->closeError();
    CHECK(screen<ProgramApp>(*r) == "list");
    page(*r, 1);                                                            // pagina 1
    r->key(pk::F2); r->enter("abc");
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);
    r->key(pk::F1);                                                         // RUN senza password
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done");
    r->key(pk::Esc);
    if (screen<ProgramApp>(*r) == "edit") r->key(pk::Esc);
    // nuova password vuota: la password e' tolta e EDIT non la chiede piu'
    r->type("C");
    page(*r, 2); r->key(pk::F1);                                            // PASS
    r->enter("abc"); r->enter("");
    CHECK(toast(*r).find("Password tolta") != std::string::npos);
    page(*r, 1); r->key(pk::F2);                                            // EDIT senza domanda
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);

    // ---- DEBUG: punto d'interruzione, pausa, VARS, CONT
    put(card(), "PICOCALC/CODE/C/DBG.c", "#include <stdio.h>\nint main(void) {\n    int a = 2;\n    int b = a * 21;\n    fx_setvar(\"D\", b);\n    return 0;\n}\n");
    r->key(pk::Esc);                                                        // CODE
    r->key(pk::Home); r->key(pk::Enter);                                    // CODE/C
    r->type("D"); r->key(pk::F2);                                           // EDIT DBG.c
    CHECK(screen<ProgramApp>(*r) == "edit");
    r->key(pk::F5); r->key(pk::F3); r->enter("5");                          // JUMP > LINE alla riga 5
    page(*r, 1); r->key(pk::F4);                                            // BRK
    CHECK(toast(*r).find("riga 5") != std::string::npos);
    r->key(pk::F5);                                                         // DEBUG
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "debug");
    r->key(pk::F4);                                                         // CONT fino al punto d'interruzione
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "debug");
    r->key(pk::F5);                                                         // VARS
    CHECK(screen<ProgramApp>(*r) == "vars");
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "debug");
    r->key(pk::F1);                                                         // STEP
    r->settle();
    r->key(pk::F4);                                                         // CONT fino alla fine
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && r->ws().memory.recall('D') == 42);
    r->key(pk::Esc);
    if (screen<ProgramApp>(*r) == "edit") r->key(pk::Esc);

    // ---- LIB: LOCAL dal repository copiato in LIB/IMPORT, INFO, VERIFY, DEL
    copyRepository("PICOCALC/LIB/IMPORT");
    r->key(pk::Esc);                                                        // CODE: tutti i linguaggi
    CHECK(screen<ProgramApp>(*r) == "list");
    page(*r, 2); r->key(pk::F2);                                            // LIB
    CHECK(screen<ProgramApp>(*r) == "lib");
    page(*r, 1); r->key(pk::F1);                                            // LOCAL
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Enter);                  // c/trasformazioni
    r->key(pk::F1);                                                         // installare matrici e trasformazioni? Si'
    ticks(*r, 200, 5);
    r->settle();
    CHECK(exists("PICOCALC/LIB/C/trasformazioni/library.json") && exists("PICOCALC/LIB/C/matrici/matrici.c"));
    CHECK(!exists("PICOCALC/LIB/.tmp/journal"));
    page(*r, 1);                                                            // pagina 1
    r->key(pk::Home); r->key(pk::F1);                                       // INFO di matrici
    CHECK(screen<ProgramApp>(*r) == "info");
    r->key(pk::Esc);
    r->key(pk::F5);                                                         // VERIFY
    CHECK(screen<ProgramApp>(*r) == "info");
    r->key(pk::Esc);
    // la libreria si usa da un programma (prima la cartella del programma, poi LIB)
    put(card(), "PICOCALC/CODE/C/TRA.c", "#include <trasformazioni.h>\nint main(void) { double x = 1, y = 0; tr_applica(tr_traslazione(2, 3), &x, &y); fx_setvar(\"E\", x + y); return 0; }\n");
    r->key(pk::Esc);                                                        // gestore dei file
    r->key(pk::Home); r->key(pk::Enter);                                    // CODE/C
    r->type("T"); r->key(pk::Enter);
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && r->ws().memory.recall('E') == 6);
    r->key(pk::Esc);
    if (screen<ProgramApp>(*r) == "edit") r->key(pk::Esc);
    // DEL di trasformazioni
    r->key(pk::Esc);
    page(*r, 2); r->key(pk::F2);                                            // LIB
    r->key(pk::End); r->key(pk::F4); r->key(pk::F1);                        // DEL dell'ultima (trasformazioni): Si'
    CHECK(!exists("PICOCALC/LIB/C/trasformazioni") && exists("PICOCALC/LIB/C/matrici"));
    r->key(pk::Esc);

    // ---- PM-05 (v1.21.0): i 28 modelli di NEW dall'interfaccia, ognuno compila, gira e da' l'uscita
    // di gcc, g++, Mono e javac/java (input 4 e 6, ripetuto nella console)
    {
        const char* folders[4] = {"C", "CPP", "CS", "JAVA"};
        std::string fatt;
        for (long n = 1, f = 1; n <= 10; ++n) { f *= n; fatt += std::to_string(n) + "! = " + std::to_string(f) + " (iterativo " + std::to_string(f) + ")\n"; }
        const std::string io = "Primo numero: 4\nSecondo numero: 6\n";
        const std::string letto = "Letto: riga 1\nLetto: riga 2\nLetto: riga 3\n";
        const std::string want[7][4] = {
            {"Ciao\n", "Ciao\n", "Ciao\n", "Ciao\n"},
            {io + "Somma: 10\nMedia: 5\n", io + "Somma: 10\nMedia: 5\n", io + "Somma: 10\nMedia: 5\n", io + "Somma: 10.0\nMedia: 5.0\n"},
            {fatt, fatt, fatt, fatt},
            {"Area: 12\nPerimetro: 14\n", "Area: 12\nPerimetro: 14\n", "Area: 12\nPerimetro: 14\n", "Area: 12.0\nPerimetro: 14.0\n"},
            {"3 7 19 25 42 \nSomma: 96\n", "3 7 19 25 42 \nAnna: 31\nBruno: 27\nCarla: 35\n", "3 7 19 25 42\nAnna: 31\nBruno: 27\nCarla: 35\n",
             "[3, 7, 19, 25, 42]\nBruno: 27\nCarla: 35\nAnna: 31\n"},
            {letto, letto, letto, letto},
            {"y = sin x: F6 GRAPH\n", "y = sin x: F6 GRAPH\n", "y = sin x: F6 GRAPH\n", "y = sin x: F6 GRAPH\n"},
        };
        for (int li = 0; li < 4; ++li) {
            for (int t = 0; t < 7; ++t) {
                openIn(*r, std::string("PICOCALC/CODE/") + folders[li]);
                CHECK(screen<ProgramApp>(*r) == "list");
                r->key(pk::F3); r->type("1");                                // NEW > File
                r->type(std::to_string(t + 1));                              // modello
                r->enter("Mod" + std::to_string(t));                         // nome (in Java anche la classe)
                r->enter("");                                                // nessuna password
                CHECK(screen<ProgramApp>(*r) == "edit");
                r->key(pk::F1);                                              // RUN
                r->settle();
                if (t == 1) {
                    CHECK(screen<ProgramApp>(*r) == "input");
                    r->enter("4"); r->settle();
                    r->enter("6"); r->settle();
                }
                CHECK(screen<ProgramApp>(*r) == "done");
                if (prg(*r).console() != want[t][li]) std::printf("modello %d in %s:\n%s\n", t, folders[li], prg(*r).console().c_str());
                CHECK(prg(*r).console() == want[t][li]);
                if (t == 5) CHECK(get(std::string("PICOCALC/CODE/") + folders[li] + "/dati.txt") == "riga 1\nriga 2\nriga 3\n");
                if (t == 6) {
                    r->key(pk::F6);                                          // GRAPH: i comandi in Graph
                    CHECK(r->fw.apps().activeId() == AppId::Graph);
                    r->home();
                }
            }
        }
    }

    // ---- PM-05: password a NEW (vuota = nessuna); in un progetto protegge il file principale
    openIn(*r, "PICOCALC/CODE/CPP");
    r->key(pk::F3); r->type("1"); r->type("1");
    r->enter("Segreto"); r->enter("pw");
    CHECK(screen<ProgramApp>(*r) == "edit");                                // appena creato: aperto senza chiederla
    CHECK(toast(*r).find("Password impostata") != std::string::npos);
    r->key(pk::Esc);
    CHECK(hasRow(*r, "Segreto.cpp*"));                                      // PM-01
    r->type("S"); r->key(pk::F2); r->enter("no");                           // EDIT: password errata
    CHECK(r->error() && r->errorDetail().find("password errata") != std::string::npos);
    r->closeError();
    r->key(pk::F2); r->enter("pw");
    CHECK(screen<ProgramApp>(*r) == "edit" && prg(*r).editorFile() == "PICOCALC/CODE/CPP/Segreto.cpp");
    r->key(pk::Esc);
    r->key(pk::F3); r->type("2"); r->type("1");                             // NEW > Progetto > Ciao
    r->enter("Cassaforte"); r->enter("k1");
    CHECK(exists("PICOCALC/CODE/CPP/Cassaforte/main.cpp") && hasRow(*r, "main.cpp*") && hasRow(*r, "util.cpp") && !hasRow(*r, "util.cpp*"));
    r->key(pk::Esc);
    // nome non valido in Java (il file prende il nome della classe): nessun file creato
    openIn(*r, "PICOCALC/CODE/JAVA");
    r->key(pk::F3); r->type("1"); r->type("1"); r->enter("mio-prog");
    CHECK(r->error() && r->errorDetail().find("nome della classe") != std::string::npos && !exists("PICOCALC/CODE/JAVA/mio-prog.java"));
    r->closeError();

    // ---- PM-13: RECENT, gli ultimi file aperti riaperti alla riga e colonna salvate
    openIn(*r, "PICOCALC/CODE/CPP");
    r->type("M"); r->key(pk::Down); r->key(pk::Down);                       // Mod2.cpp
    r->key(pk::F2);
    CHECK(prg(*r).editorFile() == "PICOCALC/CODE/CPP/Mod2.cpp");
    r->key(pk::F5); r->key(pk::F3); r->enter("4");                          // JUMP > LINE 4
    r->key(pk::Right); r->key(pk::Right);
    r->key(pk::Esc);
    CHECK(r->ws().program.recent.at(0) == "PICOCALC/CODE/CPP/Mod2.cpp");
    CHECK(r->ws().program.recentPos.at(0) == (std::pair<std::uint32_t, std::uint32_t>{3, 2}));
    r->key(pk::Down); r->key(pk::F2); r->key(pk::Esc);                      // Mod3.cpp aperto e chiuso
    CHECK(r->ws().program.recent.at(0) == "PICOCALC/CODE/CPP/Mod3.cpp");
    page(*r, 2); r->key(pk::F5);                                            // RECENT
    r->key(pk::Down); r->key(pk::Enter);                                    // il secondo: Mod2.cpp
    CHECK(screen<ProgramApp>(*r) == "edit" && prg(*r).editorFile() == "PICOCALC/CODE/CPP/Mod2.cpp");
    CHECK(prg(*r).cursorLine() == 3 && prg(*r).cursorColumn() == 2);
    r->key(pk::Esc);
    CHECK(card().remove("PICOCALC/CODE/CPP/Mod3.cpp") == files::Status::Ok);
    page(*r, 2); r->key(pk::F5);
    r->key(pk::Down); r->key(pk::Enter);                                    // Mod3.cpp sparito
    CHECK(r->error() && r->errorDetail().find("File non trovato") != std::string::npos);
    r->closeError();
    for (const std::string& f : r->ws().program.recent) CHECK(f != "PICOCALC/CODE/CPP/Mod3.cpp");

    // ---- ED-01: SET UP "Numeri di riga: No" (resta la colonna dei punti d'interruzione)
    put(card(), "PICOCALC/CODE/CPP/Ed.cpp", "int main() {\n\n    int a[2] = {1, 2};\n    if (a[0] > 0) { a[1] = (a[0] + 1; }\n    const char* s = \"(\";\n    return a[1];\n}\n");
    openIn(*r, "PICOCALC/CODE/CPP");
    r->type("E"); r->key(pk::F2);
    CHECK(prg(*r).editorFile() == "PICOCALC/CODE/CPP/Ed.cpp");
    const std::uint16_t faint = gfx::rgb888To565(200, 200, 200);
    CHECK(board::graphics().getPixel(16, 60) == faint);                     // riga 2 vuota: il bordo dei numeri
    r->key(pk::F10);                                                        // SET UP dall'editor
    CHECK(screen<ProgramApp>(*r) == "setup");
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Down); r->key(pk::Right); // Numeri di riga: No
    r->key(pk::F1);                                                         // OK
    CHECK(screen<ProgramApp>(*r) == "edit" && !r->ws().program.lineNumbers);
    CHECK(board::graphics().getPixel(16, 60) != faint);
    r->key(pk::F10);
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Down); r->key(pk::Right); // di nuovo Si'
    r->key(pk::F1);
    CHECK(r->ws().program.lineNumbers);

    // ---- ED-04: JUMP > MATCH (fuori da stringhe e commenti), parentesi senza compagna in rosso
    r->key(pk::Home); r->key(pk::PageUp);                                   // riga 1
    r->key(pk::F5); r->key(pk::F3); r->enter("1");
    r->key(pk::End);                                                        // dopo '{' (colonna 12)
    r->key(pk::F5); r->key(pk::F4);                                         // MATCH
    CHECK(prg(*r).cursorLine() == 6 && prg(*r).cursorColumn() == 0);       // la '}' dell'ultima riga
    r->key(pk::F5); r->key(pk::F4);                                         // e ritorno
    CHECK(prg(*r).cursorLine() == 0 && prg(*r).cursorColumn() == 11);
    r->key(pk::F5); r->key(pk::F3); r->enter("4");                          // if (a[0] > 0) { a[1] = (a[0] + 1; }
    for (int i = 0; i < 27; ++i) r->key(pk::Right);                         // sulla '(' senza compagna
    r->key(pk::F5); r->key(pk::F4);
    CHECK(toast(*r) == "Parentesi senza compagna");
    {
        const int x = 18 + 27 * 8, y = 36 + 3 * 16;
        CHECK(board::graphics().getPixel(x + 7, y + 15) == gfx::rgb888To565(255, 200, 200));   // in rosso
        const int xs = 18 + 21 * 8, ys = 36 + 4 * 16;                       // la '(' nella stringa: normale
        CHECK(board::graphics().getPixel(xs + 7, ys + 15) != gfx::rgb888To565(255, 200, 200));
    }

    // ---- ED-06: REPL uno per volta (F1 SI', F2 NO, F3 TUTTI), ricerca con o senza maiuscole
    put(card(), "PICOCALC/CODE/CPP/Rep.cpp", "int x = 1;\nint xx = x + x;\n");
    r->key(pk::Esc);
    r->key(pk::Esc); r->key(pk::Enter);                                     // l'elenco si rilegge
    r->type("R"); r->key(pk::F2);
    CHECK(prg(*r).editorFile() == "PICOCALC/CODE/CPP/Rep.cpp");
    r->key(pk::F4); r->enter("x"); r->enter("y");
    r->type("1");                                                           // uno per volta
    CHECK(screen<ProgramApp>(*r) == "replace" && prg(*r).cursorLine() == 0 && prg(*r).cursorColumn() == 4);
    r->key(pk::F1);                                                         // SI'
    CHECK(prg(*r).cursorLine() == 1 && prg(*r).cursorColumn() == 4);
    r->key(pk::F2);                                                         // NO
    r->key(pk::F1);                                                         // SI'
    r->key(pk::F3);                                                         // TUTTI (le rimanenti)
    CHECK(screen<ProgramApp>(*r) == "edit" && toast(*r) == "4 sostituzioni");
    CHECK(prg(*r).editorText() == "int y = 1;\nint xy = y + y;\n");
    page(*r, 1); r->key(pk::F1);                                            // UNDO: una sola volta
    CHECK(prg(*r).editorText() == "int x = 1;\nint xx = x + x;\n");
    page(*r, 2);
    r->key(pk::F4); r->enter("xx"); r->enter("z"); r->type("1");
    r->key(pk::Esc);                                                        // EXIT: fine, nessuna sostituzione
    CHECK(toast(*r) == "0 sostituzioni" && prg(*r).editorText() == "int x = 1;\nint xx = x + x;\n");
    r->key(pk::F3); r->enter("INT");                                        // FIND: Aa diverso da aa
    CHECK(toast(*r).find("non trovato") != std::string::npos);
    r->ws().program.caseSensitive = false;                                  // SET UP > Ricerca: Aa=aa
    r->key(pk::F3); r->enter("INT");                                        // dal cursore (riga 2, "xx") e da capo
    CHECK(prg(*r).cursorLine() == 0 && prg(*r).cursorColumn() == 0);
    r->ws().program.caseSensitive = true;

    // ---- ED-11: MENU (costrutti e funzioni fx al cursore, con il rientro) e CHAR, nei quattro linguaggi
    {
        const char* folders[4] = {"C", "CPP", "CS", "JAVA"};
        const char* ext[4] = {".c", ".cpp", ".cs", ".java"};
        const char* fxCalc[4] = {"fx_calc()", "fx::calc()", "Fx.Calc()", "Fx.calc()"};
        for (int li = 0; li < 4; ++li) {
            put(card(), std::string("PICOCALC/CODE/") + folders[li] + "/Menu" + ext[li], "    \n");
            openIn(*r, std::string("PICOCALC/CODE/") + folders[li]);
            r->type("M");                                                   // Menu.x (prima di Mod0.x)
            r->key(pk::F2);
            CHECK(prg(*r).editorFile() == std::string("PICOCALC/CODE/") + folders[li] + "/Menu" + ext[li]);
            r->key(pk::End);                                                // dopo i 4 spazi
            page(*r, 2); r->key(pk::F4); r->type("1");                      // MENU > if
            const std::string t = prg(*r).editorText();
            if (li == 2) CHECK(t == "    if ()\n    {\n        \n    }\n");  // C#: le graffe a capo
            else CHECK(t == "    if () {\n        \n    }\n");
            CHECK(prg(*r).cursorLine() == 0 && prg(*r).cursorColumn() == 8);   // dentro le parentesi
            r->key(pk::F4); r->key(pk::Up); r->key(pk::Enter);              // MENU > Funzioni fx
            r->type("1");                                                   // calc
            CHECK(prg(*r).editorText().find(std::string("if (") + fxCalc[li] + ")") != std::string::npos);
            r->key(pk::F5); r->key(pk::Right); r->key(pk::Right); r->key(pk::Enter);   // CHAR: '['
            CHECK(prg(*r).editorText().find("calc([)") != std::string::npos || prg(*r).editorText().find("Calc([)") != std::string::npos);
            r->key(pk::F5); for (int i = 0; i < 30; ++i) r->key(pk::Right); r->key(pk::Enter);   // CHAR: pi greco (UTF-8)
            CHECK(prg(*r).editorText().find("[\xCF\x80)") != std::string::npos);
            page(*r, 1);
            r->key(pk::Esc);
        }
    }

    // ---- DB-05: CALLS, la cornice scelta cambia la riga mostrata e VARS; i passi ripartono dalla cima
    put(card(), "PICOCALC/CODE/C/Pila.c",
        "#include <stdio.h>\nint g(int y) {\n    int z = y * 2;\n    return z;\n}\nint f(int x) {\n    int w = g(x + 1);\n    return w;\n}\n"
        "int main(void) {\n    int r = f(5);\n    fx_setvar(\"F\", r);\n    return 0;\n}\n");
    openIn(*r, "PICOCALC/CODE/C");
    r->type("P"); r->key(pk::F2);
    CHECK(prg(*r).editorFile() == "PICOCALC/CODE/C/Pila.c");
    r->key(pk::F5); r->key(pk::F3); r->enter("4");
    page(*r, 1); r->key(pk::F4);                                            // BRK alla riga 4
    r->key(pk::F5);                                                         // DEBUG
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "debug");
    r->key(pk::F4); r->settle();                                            // CONT: in g, riga 4
    CHECK(screen<ProgramApp>(*r) == "debug");
    page(*r, 1); r->key(pk::F1);                                            // CALLS
    CHECK(screen<ProgramApp>(*r) == "calls");
    {
        const auto rows = prg(*r).rows();
        CHECK(rows.size() == 3 && rows[0] == "g  Pila.c:4" && rows[1] == "f  Pila.c:7" && rows[2] == "main  Pila.c:11");
    }
    r->key(pk::Down); r->key(pk::Enter);                                    // la cornice di f
    CHECK(screen<ProgramApp>(*r) == "debug" && prg(*r).debugFrame() == 1);
    r->key(pk::F5);                                                         // VARS di f
    CHECK(screen<ProgramApp>(*r) == "vars" && hasRow(*r, "  x = 5") && !hasRow(*r, "  z = "));
    r->key(pk::Esc);
    page(*r, 1); r->key(pk::F2);                                            // BRK sulla riga mostrata (7)
    CHECK(toast(*r).find("riga 7") != std::string::npos);
    r->key(pk::F2);                                                         // e di nuovo: tolto
    CHECK(toast(*r).find("tolto") != std::string::npos);
    page(*r, 1);
    r->key(pk::F1); r->settle();                                            // STEP dalla cornice in cima
    CHECK(prg(*r).debugFrame() == 0);
    r->key(pk::F4); r->settle();                                            // CONT fino alla fine
    CHECK(screen<ProgramApp>(*r) == "done" && r->ws().memory.recall('F') == 12);
    r->key(pk::Esc);

    // ---- SD-03: SD in sola lettura, messaggio distinto dalla SD piena; il file resta com'era
    {
        ProtectedCard ro(card());
        board::host::setFileSystem(&ro);
        openIn(*r, "PICOCALC/CODE/C");
        r->type("P"); r->key(pk::F2);
        r->type("x");
        r->key(pk::F2);                                                     // SAVE
        CHECK(r->error() && r->errorDetail().find("SD in sola lettura (protezione)") != std::string::npos);
        r->closeError();
        board::host::setFileSystem(&card());
        page(*r, 1); r->key(pk::F1);                                        // UNDO: il testo di prima
        page(*r, 2);
        r->key(pk::Esc);
        board::host::setFileSystem(&ro);
        r->key(pk::F3); r->type("1"); r->type("1"); r->enter("Nuovo"); r->enter("");   // NEW
        CHECK(r->error() && r->errorDetail().find("SD in sola lettura (protezione)") != std::string::npos);
        r->closeError();
        r->type("P"); r->key(pk::F4); r->key(pk::F1);                       // DEL: Si'
        CHECK(r->error() && r->errorDetail().find("SD in sola lettura (protezione)") != std::string::npos);
        r->closeError();
        CHECK(exists("PICOCALC/CODE/C/Pila.c") && !exists("PICOCALC/CODE/C/Nuovo.c"));
        board::host::setFileSystem(&card());
    }

    // ---- percorso completo di un progetto Java con un pacchetto (util/Util.java)
    openIn(*r, "PICOCALC/CODE/JAVA");
    r->key(pk::F3); r->type("2"); r->type("1"); r->enter("Orto"); r->enter("");
    CHECK(exists("PICOCALC/CODE/JAVA/Orto/Main.java") && exists("PICOCALC/CODE/JAVA/Orto/util/Util.java"));
    r->type("M"); r->key(pk::Enter);                                        // EXE: RUN del progetto
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && prg(*r).console() == "Ciao da Orto\n");
    r->key(pk::Esc);
    r->type("u"); r->key(pk::Enter);                                        // nella cartella util
    r->type("U"); r->key(pk::F2);                                           // EDIT Util.java
    CHECK(prg(*r).editorFile() == "PICOCALC/CODE/JAVA/Orto/util/Util.java");
    r->key(pk::F4); r->enter("Orto"); r->enter("Pacchetto"); r->type("2");
    r->key(pk::F1);                                                         // RUN dal file del pacchetto: tutto il progetto
    r->settle();
    CHECK(screen<ProgramApp>(*r) == "done" && prg(*r).console() == "Ciao da Pacchetto\n");
    r->key(pk::Esc);
    r->key(pk::Esc);
    put(card(), "PICOCALC/CODE/JAVA/Orto/util/Util.java", "package util;\n\npublic class Util {\n    public static String nome() {\n        return 42;\n    }\n}\n");
    r->key(pk::Esc);                                                        // in Orto
    r->type("M"); r->key(pk::Enter);
    r->settle();
    CHECK(r->error());                                                      // errore di tipo nel pacchetto
    r->closeError();
    CHECK(screen<ProgramApp>(*r) == "edit" && prg(*r).editorFile() == "PICOCALC/CODE/JAVA/Orto/util/Util.java" && prg(*r).cursorLine() == 4);

    // ---- PM-15/SD-02: SD assente, "Inserire la scheda SD"; NEW apre un file senza nome che si esegue
    card().setPresent(false);
    openIn(*r, "PICOCALC/CODE/CPP");
    CHECK(screen<ProgramApp>(*r) == "list");
    r->key(pk::F3);                                                         // NEW senza SD
    CHECK(screen<ProgramApp>(*r) == "edit" && prg(*r).editorFile().empty() && prg(*r).editorText().find("std::cout << \"Ciao\"") != std::string::npos);
    r->key(pk::F1); r->settle();                                            // RUN dal testo
    CHECK(screen<ProgramApp>(*r) == "done" && prg(*r).console() == "Ciao\n");
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "edit");
    page(*r, 1); r->key(pk::F5); r->settle();                               // DEBUG
    CHECK(screen<ProgramApp>(*r) == "debug");
    r->key(pk::F4); r->settle();
    CHECK(screen<ProgramApp>(*r) == "done");
    r->key(pk::Esc);
    r->key(pk::End); r->type(" ");
    r->key(pk::F2);                                                         // SAVE senza SD
    CHECK(r->error() && r->errorDetail().find("Inserire la scheda SD") != std::string::npos);
    r->closeError();
    r->key(pk::Esc);                                                        // EXIT con modifiche: conferma
    CHECK(r->fw.apps().activeId() == AppId::Program && screen<ProgramApp>(*r) == "edit");
    r->key(pk::Esc);                                                        // No: resta nell'editor
    CHECK(screen<ProgramApp>(*r) == "edit");
    card().setPresent(true);
    r->key(pk::F2);                                                         // SAVE con la SD: il nome
    clearField(*r);
    r->enter("Libero");
    CHECK(exists("PICOCALC/CODE/CPP/Libero.cpp") && prg(*r).editorFile() == "PICOCALC/CODE/CPP/Libero.cpp");
    r->key(pk::Esc);
    CHECK(screen<ProgramApp>(*r) == "list");
    // Java dal SET UP (Linguaggio), senza SD: il file senza nome e' Java; EXIT con modifiche e Si'
    card().setPresent(false);
    r->ws().program.newDialect = 3;
    r->key(pk::F3);
    CHECK(screen<ProgramApp>(*r) == "edit" && prg(*r).editorText().find("public class Programma") != std::string::npos);
    r->key(pk::F1); r->settle();
    CHECK(prg(*r).console() == "Ciao\n");
    r->key(pk::Esc);
    r->type(" ");
    r->key(pk::Esc); r->key(pk::F1);                                        // perdere il file senza nome: Si'
    CHECK(screen<ProgramApp>(*r) == "list");
    r->ws().program.newDialect = 1;
    card().setPresent(true);
    r->key(pk::Esc);
    r->type("b");
    CHECK(screen<ProgramApp>(*r) == "list" && !r->error());
    return testutil::finish("program_flow_test");
}
