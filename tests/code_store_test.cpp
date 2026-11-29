// v1.20.0: archivio dei programmi sulla microSD (PICOCALC/CODE/<LING>) e
// gestore dei file di Program. Una prova per voce delle tabelle SD/FM di
// docs/reports/ANALISI_FONTI_v1.20.0.md: cartelle per linguaggio, elenco con
// ordinamento, NEW file/progetto dai modelli, salvataggio atomico (file
// temporaneo, verifica, rinomina) con la SD tolta a meta' o piena, RENAME,
// COPY, MOVE, DEL, DEL-ALL, SEARCH, password, file grandi a blocchi,
// migrazione dei programmi della v1.17.0 e progetti per il compilatore.
#include "code_store.hpp"
#include "file_store.hpp"
#include "program.hpp"
#include "program_mode.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <memory>

using namespace fx;
using fx::code::Item;
using fx::code::Lang;
using fx::code::Store;
using fx::files::RamFileSystem;
using fx::files::Status;

namespace {
std::string text(RamFileSystem& fs, const std::string& path) {
    const auto* d = fs.data(path);
    return d ? std::string(d->begin(), d->end()) : std::string("<assente>");
}
std::vector<std::string> names(const std::vector<Item>& items) {
    std::vector<std::string> v;
    for (const Item& i : items) v.push_back(i.name);
    return v;
}
bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
const std::string Cpp = "PICOCALC/CODE/CPP";

// Esegue un progetto caricato dall'archivio (come RUN del gestore dei file).
std::string runProject(Store& st, const std::string& path, std::string* error = nullptr) {
    prog::Project p;
    std::unique_ptr<code::ProjectSources> src;
    std::string folder, err;
    if (!code::loadProject(st, path, p, src, folder, err)) { if (error) *error = err; return "LOAD[" + err + "]"; }
    Workspace ws;
    prog::WorkspaceHost host(ws);
    host.fs = st.fileSystem();
    host.folder = folder;
    try {
        auto prog = prog::compile(p);
        prog::Machine m(prog, host);
        m.runToEnd(5000000);
    } catch (const prog::Error& e) {
        if (error) *error = e.what();
        return host.output + "ERR[" + e.what() + "]";
    }
    return host.output;
}

// ---------------------------------------------------------------- SD-01..03
void testFolders() {
    RamFileSystem fs;
    Store st(&fs);
    CHECK(st.ready() == Status::Ok);
    for (const char* d : {"C", "CPP", "CS", "JAVA", "PY"}) CHECK(fs.exists(std::string("PICOCALC/CODE/") + d));
    CHECK_EQ_STR(code::rootOf(Lang::CSharp), "PICOCALC/CODE/CS");
    Lang l{};
    CHECK(code::langOfFile("a.CPP", l) && l == Lang::Cpp);
    CHECK(code::langOfFile("x.h", l) && l == Lang::C);
    CHECK(code::langOfFile("Main.java", l) && l == Lang::Java);
    CHECK(!code::langOfFile("note.txt", l));
    // nomi: niente '..', niente '/' o ':', niente '.' iniziale, al massimo 40 caratteri
    CHECK(code::validItemName("Gioco_2.cpp"));
    CHECK(!code::validItemName("../fuori.cpp"));
    CHECK(!code::validItemName("a/b.cpp"));
    CHECK(!code::validItemName(".nascosto"));
    CHECK(!code::validItemName("C:x"));
    CHECK(!code::validItemName(std::string(41, 'a')));
    // senza SD: messaggio chiaro, nessun crash
    RamFileSystem none;
    none.setPresent(false);
    Store ns(&none);
    CHECK(ns.ready() == Status::NoCard);
    CHECK_EQ_STR(code::message(ns.ready()), "Inserire la scheda SD");
    std::vector<Item> items;
    CHECK(ns.list(Cpp, items) == Status::NoCard);
    std::string path;
    CHECK(ns.newFile(Lang::Cpp, Cpp, "a", path) == Status::NoCard);
    Store nul(nullptr);
    CHECK(nul.ready() == Status::NoCard);
    CHECK(nul.writeText(Cpp + "/a.cpp", "x") == Status::NoCard);
    CHECK_EQ_STR(code::message(Status::Full), "SD piena: liberare spazio");
}

// ---------------------------------------------------------------- FM-01 elenco e ordinamento
void testListAndSort() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    CHECK(st.writeText(Cpp + "/zeta.cpp", std::string(10, 'z')) == Status::Ok);
    CHECK(st.writeText(Cpp + "/Alfa.cpp", std::string(300, 'a')) == Status::Ok);
    CHECK(st.writeText(Cpp + "/beta.h", std::string(50, 'b')) == Status::Ok);
    CHECK(st.makeFolder(Cpp + "/Progetto") == Status::Ok);
    CHECK(st.makeFolder(Cpp + "/Progetto") == Status::Exists);
    CHECK(st.makeFolder(Cpp + "/no..pe") == Status::InvalidName);
    // file temporanei e copie di sicurezza del salvataggio atomico non si vedono
    CHECK(st.writeText(Cpp + "/resto.cpp.tmp", "t") == Status::Ok);
    std::vector<Item> items;
    CHECK(st.list(Cpp, items, code::SortBy::Name) == Status::Ok);
    std::vector<std::string> n = names(items);
    CHECK(n.size() == 4);
    CHECK(!n.empty() && n[0] == "Progetto" && items[0].dir);            // cartelle prima
    CHECK(n.size() == 4 && n[1] == "Alfa.cpp" && n[2] == "beta.h" && n[3] == "zeta.cpp");
    CHECK(st.list(Cpp, items, code::SortBy::Size) == Status::Ok);
    n = names(items);
    CHECK(n.size() == 4 && n[1] == "Alfa.cpp" && n[2] == "beta.h" && n[3] == "zeta.cpp" && items[1].size == 300);
    CHECK(st.list(Cpp, items, code::SortBy::Type) == Status::Ok);
    n = names(items);
    CHECK(n.size() == 4 && n[1] == "Alfa.cpp" && n[2] == "zeta.cpp" && n[3] == "beta.h");   // .cpp < .h
}

// ---------------------------------------------------------------- FM-02 NEW dai modelli, progetti
void testNewAndTemplates() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    std::string path;
    CHECK(st.newFile(Lang::Cpp, Cpp, "ciao", path) == Status::Ok);
    CHECK_EQ_STR(path, Cpp + "/ciao.cpp");
    CHECK(text(fs, path).find("int main()") != std::string::npos);
    CHECK(text(fs, path).find("// pcprog") == std::string::npos);       // sorgente standard, nessuna riga aggiunta
    CHECK(st.newFile(Lang::Cpp, Cpp, "ciao", path) == Status::Exists);
    CHECK(st.newFile(Lang::Cpp, Cpp, "../x", path) == Status::InvalidName);
    CHECK_EQ_STR(runProject(st, Cpp + "/ciao.cpp"), "Ciao\n");
    // C#: la classe prende il nome del file (con l'iniziale maiuscola)
    CHECK(st.newFile(Lang::CSharp, "PICOCALC/CODE/CS", "saluto", path) == Status::Ok);
    CHECK(text(fs, path).find("class Saluto") != std::string::npos);
    CHECK_EQ_STR(runProject(st, path), "Ciao\n");
    CHECK(st.newFile(Lang::C, "PICOCALC/CODE/C", "primo", path) == Status::Ok);
    CHECK_EQ_STR(runProject(st, path), "Ciao\n");
    CHECK(Store::templateFor(Lang::Java, "9vite", false).find("class P9vite") != std::string::npos);
    CHECK(Store::templateFor(Lang::Python, "x", false) == "print(\"Ciao\")\n");
    // progetti: una cartella con piu' file che si compilano insieme
    CHECK(st.newProject(Lang::Cpp, Cpp, "Gioco", path) == Status::Ok);
    CHECK(fs.exists(Cpp + "/Gioco/main.cpp") && fs.exists(Cpp + "/Gioco/util.h") && fs.exists(Cpp + "/Gioco/util.cpp"));
    CHECK_EQ_STR(runProject(st, Cpp + "/Gioco"), "Ciao da Gioco\n");
    CHECK(st.newProject(Lang::C, "PICOCALC/CODE/C", "Calcolo", path) == Status::Ok);
    CHECK_EQ_STR(runProject(st, path), "Ciao da Calcolo\n");
    CHECK(st.newProject(Lang::CSharp, "PICOCALC/CODE/CS", "Conti", path) == Status::Ok);
    CHECK_EQ_STR(runProject(st, path), "Ciao da Conti\n");
    // v1.21.0: progetto Java con un pacchetto in una sottocartella (util/Util.java)
    CHECK(st.newProject(Lang::Java, "PICOCALC/CODE/JAVA", "Orto", path) == Status::Ok);
    CHECK(fs.exists("PICOCALC/CODE/JAVA/Orto/Main.java") && fs.exists("PICOCALC/CODE/JAVA/Orto/util/Util.java"));
    CHECK_EQ_STR(runProject(st, path), "Ciao da Orto\n");
    {
        // un file Java da solo e un pacchetto a due livelli
        std::string p2;
        CHECK(st.newFile(Lang::Java, "PICOCALC/CODE/JAVA", "Saluto", p2) == Status::Ok);
        CHECK_EQ_STR(runProject(st, p2), "Ciao\n");
        (void)fs.makeDirs("PICOCALC/CODE/JAVA/Geo/a/b");
        const std::string m = "import a.b.Punto;\npublic class Main { public static void main(String[] x) { System.out.println(new Punto(3, 4).norma()); } }\n";
        const std::string q = "package a.b;\npublic class Punto { final int x, y; public Punto(int x, int y) { this.x = x; this.y = y; } public double norma() { return Math.sqrt(x * x + y * y); } }\n";
        CHECK(files::writeAtomic(fs, "PICOCALC/CODE/JAVA/Geo/Main.java", reinterpret_cast<const std::uint8_t*>(m.data()), m.size()) == Status::Ok);
        CHECK(files::writeAtomic(fs, "PICOCALC/CODE/JAVA/Geo/a/b/Punto.java", reinterpret_cast<const std::uint8_t*>(q.data()), q.size()) == Status::Ok);
        CHECK_EQ_STR(runProject(st, "PICOCALC/CODE/JAVA/Geo"), "5.0\n");
    }
    CHECK(st.newProject(Lang::Cpp, Cpp, "Gioco", path) == Status::Exists);
    CHECK(st.newProject(Lang::Cpp, Cpp, "a.b", path) == Status::InvalidName);
    // un progetto che non entra nella SD non lascia cartelle a meta'
    RamFileSystem small(fs.used() + 2000);
    Store ss(&small);
    (void)ss.ready();
    CHECK(ss.newProject(Lang::Cpp, Cpp, "Grosso", path) == Status::Ok || !small.exists(Cpp + "/Grosso"));
}

// ---------------------------------------------------------------- SD-04/05 salvataggio atomico, SD tolta, SD piena
void testAtomicSave() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    const std::string f = Cpp + "/dati.cpp";
    const std::string v1 = "int main() { return 1; }\n";
    CHECK(st.writeText(f, v1) == Status::Ok);
    // SD tolta durante il salvataggio (dopo 0, 5, 20... byte): il file vecchio resta intero
    const std::string v2 = "int main() { /* nuova versione piu' lunga */ return 2; }\n";
    for (std::size_t cut : {std::size_t(0), std::size_t(5), std::size_t(20), v2.size() - 1, v2.size() + 3, v2.size() * 2 + 10}) {
        fs.failAfterBytes(cut);
        const Status s = st.writeText(f, v2);
        fs.powerOn();
        std::vector<Item> items;
        (void)st.list(Cpp, items);                         // l'elenco completa o annulla l'operazione rimasta a meta'
        const std::string now = text(fs, f);
        CHECK(now == v1 || (now == v2 && s == Status::Ok));
        if (now == v2) CHECK(st.writeText(f, v1) == Status::Ok);
    }
    // ogni operazione che modifica la SD puo' fallire: mai un file troncato
    for (int n = 1; n <= 8; ++n) {
        fs.failOperation(n);
        const Status s = st.writeText(f, v2);
        fs.powerOn();
        std::vector<Item> items;
        (void)st.list(Cpp, items);
        const std::string now = text(fs, f);
        CHECK(now == v1 || now == v2);
        if (s != Status::Ok) CHECK(!code::message(s).empty());
        if (now == v2) CHECK(st.writeText(f, v1) == Status::Ok);
    }
    // SD piena: "SD piena: liberare spazio" (v1.21.0, SD-03), il file vecchio resta
    RamFileSystem full(1024 * 1024);
    Store sf(&full);
    (void)sf.ready();
    CHECK(sf.writeText(Cpp + "/p.cpp", v1) == Status::Ok);
    full.setCapacity(full.used() + 40);
    const Status s = sf.writeText(Cpp + "/p.cpp", std::string(4000, 'x'));
    CHECK(s == Status::Full);
    CHECK_EQ_STR(code::message(s), "SD piena: liberare spazio");
    CHECK_EQ_STR(text(full, Cpp + "/p.cpp"), v1);
    // SD tolta: lettura e scrittura danno "Inserire la scheda SD"
    fs.setPresent(false);
    std::string out;
    CHECK(st.readText(f, out) == Status::NoCard);
    CHECK(st.writeText(f, v2) == Status::NoCard);
    fs.setPresent(true);
    CHECK(st.readText(f, out) == Status::Ok && out == v1);
}

// ---------------------------------------------------------------- SD-03 (v1.21.0) SD in sola lettura
// Una SD protetta (interruttore dell'adattatore, FR_WRITE_PROTECTED): legge come la
// RAM sotto, rifiuta ogni scrittura con IoError come il livello dei file comune.
class ProtectedFs final : public files::FileSystem {
public:
    explicit ProtectedFs(RamFileSystem& under) : u_(under) {}
    const char* name() const noexcept override { return "RO"; }
    Status status() override { return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& out) override { return u_.list(d, out); }
    Status stat(const std::string& p, files::Entry& out) override { return u_.stat(p, out); }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& out) override { return u_.openRead(p, out); }
    Status openWrite(const std::string&, std::unique_ptr<files::Writer>&) override { return Status::IoError; }
    Status remove(const std::string&) override { return Status::IoError; }
    Status rename(const std::string&, const std::string&) override { return Status::IoError; }
    Status makeDirs(const std::string& p) override { files::Entry e; return u_.stat(p, e) == Status::Ok && e.directory ? Status::Ok : Status::IoError; }
    Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
private:
    RamFileSystem& u_;
};
// v1.22.0: una SD che sbaglia una lettura (stat) e poi scrive: il nome non si da' per libero,
// quindi NEW, progetto, cartella, COPY, MOVE, RENAME e la migrazione non scrivono mai sopra un file
class FlakyStatFs final : public files::FileSystem {
public:
    explicit FlakyStatFs(RamFileSystem& under) : u_(under) {}
    const char* name() const noexcept override { return "FLAKY"; }
    Status status() override { return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& out) override { return u_.list(d, out); }
    Status stat(const std::string& p, files::Entry& out) override {
        if (!failing.empty() && lowerPath(p) == lowerPath(failing)) return Status::IoError;
        return u_.stat(p, out);
    }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& out) override { return u_.openRead(p, out); }
    Status openWrite(const std::string& p, std::unique_ptr<files::Writer>& out) override { return u_.openWrite(p, out); }
    Status remove(const std::string& p) override { return u_.remove(p); }
    Status rename(const std::string& a, const std::string& b) override { return u_.rename(a, b); }
    Status makeDirs(const std::string& p) override { return u_.makeDirs(p); }
    Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
    std::string failing;                                  // il percorso la cui stat da' IoError
private:
    static std::string lowerPath(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
    RamFileSystem& u_;
};
// v1.22.0 (capitolo 17-2): nomi degli script Python; migrazione della sola cartella PICOCALC/PY
void testPythonNamesAndMigration() {
    for (const char* ok : {"a", "abc123", "Prova", "x1", "ABCDEFGH", "print", "math"}) CHECK(code::pythonName(ok));
    for (const char* bad : {"", "1abc", "while", "None", "True", "if", "lambda", "abcdefghi", "a_b", "a.b", "a b", "\xC3\xA0" "b"})
        CHECK(!code::pythonName(bad));
    RamFileSystem old;
    auto put = [&old](const std::string& path, const std::string& text) {
        (void)old.makeDirs(path.substr(0, path.rfind('/')));
        (void)files::writeAtomic(old, path, reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    };
    put("PICOCALC/PROG/CIAO.pcprog", "// pcprog: C\nint main(void) { return 0; }\n");
    CHECK(Store::hasLegacy(old) && !Store::hasLegacy(old, true));      // solo Program: niente per Python
    put("PICOCALC/PY/conti.py", "print(1 + 1)\n");
    put("PICOCALC/PY/NOTE.txt", "non uno script\n");
    CHECK(Store::hasLegacy(old, true));
    RamFileSystem sd;
    Store st(&sd);
    CHECK(st.ready() == Status::Ok);
    const Store::Migration m = st.migrate(old, false, true);
    CHECK(m.converted == 1 && m.failed == 0);
    CHECK_EQ_STR(text(sd, "PICOCALC/CODE/PY/conti.py"), "print(1 + 1)\n");
    CHECK(!st.exists("PICOCALC/CODE/C/CIAO.c"));                         // Program non si tocca
    CHECK(old.exists("PICOCALC/PY/conti.py"));                           // originali tenuti
    CHECK(st.migrate(old, false, true).skipped == 1);                    // di nuovo: gia' convertito
}

void testNoOverwriteOnReadError() {
    RamFileSystem ram;
    FlakyStatFs flaky(ram);
    Store st(&flaky);
    CHECK(st.ready() == Status::Ok);
    const std::string mine = "// mio, da non perdere\n";
    CHECK(st.writeText(Cpp + "/dati.cpp", mine) == Status::Ok);
    CHECK(st.makeFolder(Cpp + "/Prog") == Status::Ok);
    CHECK(st.writeText(Cpp + "/Prog/main.cpp", mine) == Status::Ok);
    CHECK(st.makeFolder(Cpp + "/Altra") == Status::Ok);
    CHECK(st.writeText(Cpp + "/Altra/dati.cpp", mine) == Status::Ok);
    std::string path;
    flaky.failing = Cpp + "/dati.cpp";
    CHECK(st.newFile(Lang::Cpp, Cpp, "dati", path) == Status::IoError);
    flaky.failing = Cpp + "/Prog";
    CHECK(st.newProject(Lang::Cpp, Cpp, "Prog", path) == Status::IoError);
    CHECK(st.makeFolder(Cpp + "/Prog") == Status::IoError);
    flaky.failing = Cpp + "/Altra/dati.cpp";
    CHECK(st.copy(Cpp + "/dati.cpp", Cpp + "/Altra") == Status::IoError);
    CHECK(st.move(Cpp + "/dati.cpp", Cpp + "/Altra") == Status::IoError);
    flaky.failing = Cpp + "/Prog/main.cpp";
    CHECK(st.rename(Cpp + "/Prog/util.cpp", "main.cpp") != Status::Ok);
    flaky.failing.clear();
    CHECK_EQ_STR(text(ram, Cpp + "/dati.cpp"), mine);
    CHECK_EQ_STR(text(ram, Cpp + "/Prog/main.cpp"), mine);
    CHECK_EQ_STR(text(ram, Cpp + "/Altra/dati.cpp"), mine);
    // migrazione: la destinazione che non si legge non si sovrascrive (il file conta come non riuscito)
    RamFileSystem old;
    (void)old.makeDirs("PICOCALC/PY");
    const std::string py = "print('vecchio')\n";
    (void)files::writeAtomic(old, "PICOCALC/PY/conti.py", reinterpret_cast<const std::uint8_t*>(py.data()), py.size());
    CHECK(st.writeText("PICOCALC/CODE/PY/conti.py", mine) == Status::Ok);
    flaky.failing = "PICOCALC/CODE/PY/conti.py";
    const Store::Migration m = st.migrate(old, false, true);
    CHECK(m.converted == 0 && m.failed == 1);
    flaky.failing.clear();
    CHECK_EQ_STR(text(ram, "PICOCALC/CODE/PY/conti.py"), mine);
    // senza errori: la copia prende un nome nuovo, la migrazione anche (conti_1.py)
    CHECK(st.copy(Cpp + "/dati.cpp", Cpp + "/Altra", &path) == Status::Ok && path == Cpp + "/Altra/dati_1.cpp");
    const Store::Migration m2 = st.migrate(old, false, true);
    CHECK(m2.converted == 1 && st.exists("PICOCALC/CODE/PY/conti_1.py"));
}

void testReadOnly() {
    RamFileSystem ram;
    Store rw(&ram);
    CHECK(rw.ready() == Status::Ok);
    const std::string f = Cpp + "/fermo.cpp";
    CHECK(rw.writeText(f, "int main() { return 0; }\n") == Status::Ok);
    ProtectedFs ro(ram);
    Store st(&ro);
    CHECK(st.ready() == Status::Ok);                   // le cartelle ci sono: l'elenco si legge
    std::vector<Item> items;
    CHECK(st.list(Cpp, items) == Status::Ok && has(names(items), "fermo.cpp"));
    // SAVE, NEW, DEL, RENAME, COPY, MOVE e PASS: rifiutati, con il messaggio della protezione
    std::string path;
    const Status ws = st.writeText(f, "x");
    CHECK(ws == Status::IoError);
    CHECK_EQ_STR(code::message(ws, &ro), "SD in sola lettura (protezione)");
    CHECK(st.newFile(Lang::Cpp, Cpp, "nuovo", path) == Status::IoError);
    CHECK(st.remove(f) == Status::IoError);
    CHECK(st.rename(f, "altro.cpp") == Status::IoError);
    CHECK(st.setPassword(f, "abc") == Status::IoError);
    CHECK(code::writeProtected(ro) && !code::writeProtected(ram));
    CHECK_EQ_STR(text(ram, f), "int main() { return 0; }\n");   // il file resta quello di prima
    // distinta dalla SD piena e da un errore isolato (la scrittura di controllo riesce)
    CHECK_EQ_STR(code::message(Status::Full, &ro), "SD piena: liberare spazio");
    ram.failOperation(1);
    const Status once = rw.writeText(f, "int main() { return 1; }\n");
    CHECK(once == Status::IoError);
    CHECK(code::message(once, &ram) != "SD in sola lettura (protezione)" && !code::message(once, &ram).empty());
    CHECK(!ram.exists("PICOCALC/CODE/.probe"));       // la scrittura di controllo non resta
    ram.powerOn();
    // senza SD: "Inserire la scheda SD" (nessuna prova)
    ram.setPresent(false);
    CHECK_EQ_STR(code::message(Status::NoCard, &ram), "Inserire la scheda SD");
    ram.setPresent(true);
}

// ---------------------------------------------------------------- PM-05 (v1.21.0) i 28 modelli di NEW
// Uscite di gcc, g++, Mono e javac/java 21 per gli stessi file (input "4" e "6";
// Grafico fx non esiste sul PC: i comandi di Graph).
std::string runWith(Store& st, const std::string& path, std::vector<std::string>* commands = nullptr) {
    prog::Project p;
    std::unique_ptr<code::ProjectSources> src;
    std::string folder, err;
    if (!code::loadProject(st, path, p, src, folder, err)) return "LOAD[" + err + "]";
    Workspace ws;
    prog::WorkspaceHost host(ws);
    host.fs = st.fileSystem();
    host.folder = folder;
    host.input = {"4", "6"};
    host.endOfInput = true;
    try {
        auto prog = prog::compile(p);
        prog::Machine m(prog, host);
        m.runToEnd(50000000);
    } catch (const prog::Error& e) {
        return host.output + "ERR[" + e.what() + "]";
    }
    if (commands) *commands = host.commands;
    return host.output;
}
void testTemplates() {
    CHECK_EQ_STR(code::templateName(0), "Ciao");
    CHECK_EQ_STR(code::templateName(6), "Grafico fx");
    CHECK(code::templateCount(Lang::Java) == 7 && code::templateCount(Lang::Python) == 1);
    std::string fatt;
    for (long n = 1, f = 1; n <= 10; ++n) { f *= n; fatt += std::to_string(n) + "! = " + std::to_string(f) + " (iterativo " + std::to_string(f) + ")\n"; }
    const std::string io = "Primo numero: Secondo numero: ";
    const std::string letto = "Letto: riga 1\nLetto: riga 2\nLetto: riga 3\n";
    //                          C                       C++                                         C#                                         Java
    const std::string want[code::TemplateCount][4] = {
        {"Ciao\n", "Ciao\n", "Ciao\n", "Ciao\n"},
        {io + "Somma: 10\nMedia: 5\n", io + "Somma: 10\nMedia: 5\n", io + "Somma: 10\nMedia: 5\n", io + "Somma: 10.0\nMedia: 5.0\n"},
        {fatt, fatt, fatt, fatt},
        {"Area: 12\nPerimetro: 14\n", "Area: 12\nPerimetro: 14\n", "Area: 12\nPerimetro: 14\n", "Area: 12.0\nPerimetro: 14.0\n"},
        {"3 7 19 25 42 \nSomma: 96\n", "3 7 19 25 42 \nAnna: 31\nBruno: 27\nCarla: 35\n", "3 7 19 25 42\nAnna: 31\nBruno: 27\nCarla: 35\n",
         "[3, 7, 19, 25, 42]\nBruno: 27\nCarla: 35\nAnna: 31\n"},
        {letto, letto, letto, letto},
        {"y = sin x: F6 GRAPH\n", "y = sin x: F6 GRAPH\n", "y = sin x: F6 GRAPH\n", "y = sin x: F6 GRAPH\n"},
    };
    const std::vector<std::string> graph = {"ViewWindow -6.3,6.3,1,-1.5,1.5,0.5", "Graph Y=sin(x)", "DrawGraph"};
    for (int li = 0; li < 4; ++li) {
        const Lang l = static_cast<Lang>(li);
        for (int t = 0; t < code::TemplateCount; ++t) {
            for (int proj = 0; proj < 2; ++proj) {
                RamFileSystem fs;
                Store st(&fs);
                (void)st.ready();
                std::string path;
                const Status s = proj ? st.newProject(l, code::rootOf(l), "Prova", path, t) : st.newFile(l, code::rootOf(l), "Prova", path, t);
                CHECK(s == Status::Ok);
                std::vector<std::string> cmds;
                const std::string out = runWith(st, path, &cmds);
                const std::string expect = proj && t == 0 ? std::string("Ciao da Prova\n") : want[t][li];
                if (out != expect) std::printf("modello %d %s %s:\n%s\n", t, code::nameOf(l), proj ? "progetto" : "file", out.c_str());
                CHECK(out == expect);
                if (t == 5) CHECK_EQ_STR(text(fs, (proj ? path : code::rootOf(l)) + "/dati.txt"), "riga 1\nriga 2\nriga 3\n");
                if (t == 6) CHECK(cmds == graph);
            }
        }
    }
    // Rettangolo come nome del file: la classe del modello Classi diventa Rett
    for (Lang l : {Lang::CSharp, Lang::Java}) {
        RamFileSystem fs;
        Store st(&fs);
        (void)st.ready();
        std::string path;
        CHECK(st.newFile(l, code::rootOf(l), "Rettangolo", path, 3) == Status::Ok);
        CHECK(text(fs, path).find("class Rett") != std::string::npos);
        CHECK(runWith(st, path).find("Area: 12") == 0);
    }
    // Java: il nome del file e' quello della classe pubblica (identificatore, non riservato)
    {
        RamFileSystem fs;
        Store st(&fs);
        (void)st.ready();
        std::string path;
        const std::string J = "PICOCALC/CODE/JAVA";
        CHECK(st.newFile(Lang::Java, J, "mio-prog", path) == Status::InvalidName);
        CHECK(st.newFile(Lang::Java, J, "class", path) == Status::InvalidName);
        CHECK(st.newFile(Lang::Java, J, "9vite", path) == Status::InvalidName);
        CHECK(st.newFile(Lang::Java, J, "ciao", path) == Status::Ok);
        CHECK(text(fs, path).find("public class ciao ") != std::string::npos);   // il nome com'e', senza maiuscola
        CHECK(code::javaTypeName("Main") && code::javaTypeName("_x$1") && !code::javaTypeName("var") && !code::javaTypeName("a.b"));
    }
}

// ---------------------------------------------------------------- FM-03..07 RENAME COPY MOVE DEL DEL-ALL
void testFileOperations() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    std::string path;
    CHECK(st.newFile(Lang::Cpp, Cpp, "uno", path) == Status::Ok);
    CHECK(st.newFile(Lang::Cpp, Cpp, "due", path) == Status::Ok);
    CHECK(st.rename(Cpp + "/uno.cpp", "primo.cpp") == Status::Ok);
    CHECK(!fs.exists(Cpp + "/uno.cpp") && fs.exists(Cpp + "/primo.cpp"));
    CHECK(st.rename(Cpp + "/primo.cpp", "due.cpp") == Status::Exists);
    CHECK(st.rename(Cpp + "/primo.cpp", "a/b") == Status::InvalidName);
    CHECK(st.rename(Cpp + "/primo.cpp", "PRIMO.cpp") == Status::Ok);     // solo maiuscole: ammesso
    // COPY nella stessa cartella: NOME_1
    std::string copied;
    CHECK(st.copy(Cpp + "/due.cpp", Cpp, &copied) == Status::Ok);
    CHECK_EQ_STR(copied, Cpp + "/due_1.cpp");
    CHECK_EQ_STR(text(fs, copied), text(fs, Cpp + "/due.cpp"));
    CHECK(st.copy(Cpp + "/manca.cpp", Cpp) == Status::NotFound);
    // COPY e MOVE di una cartella (progetto) con il contenuto
    CHECK(st.newProject(Lang::Cpp, Cpp, "Prog", path) == Status::Ok);
    CHECK(st.makeFolder(Cpp + "/Archivio") == Status::Ok);
    CHECK(st.copy(Cpp + "/Prog", Cpp + "/Archivio") == Status::Ok);
    CHECK(fs.exists(Cpp + "/Archivio/Prog/main.cpp") && fs.exists(Cpp + "/Prog/main.cpp"));
    CHECK(st.copy(Cpp + "/Prog", Cpp + "/Prog") == Status::InvalidName);  // dentro se stessa
    CHECK(st.move(Cpp + "/Prog", Cpp + "/Prog") == Status::InvalidName);
    CHECK(st.move(Cpp + "/due_1.cpp", Cpp + "/Archivio") == Status::Ok);
    CHECK(!fs.exists(Cpp + "/due_1.cpp") && fs.exists(Cpp + "/Archivio/due_1.cpp"));
    CHECK(st.copy(Cpp + "/due.cpp", Cpp + "/Archivio") == Status::Ok);
    CHECK(st.move(Cpp + "/due.cpp", Cpp + "/Archivio") == Status::Exists); // non sovrascrive
    // MOVE tra linguaggi (la cartella di destinazione decide solo la posizione)
    CHECK(st.move(Cpp + "/Archivio/due.cpp", "PICOCALC/CODE/C") == Status::Ok);
    CHECK(fs.exists("PICOCALC/CODE/C/due.cpp"));
    // DEL e DEL-ALL
    CHECK(st.remove(Cpp + "/Archivio/Prog") == Status::Ok);
    CHECK(!fs.exists(Cpp + "/Archivio/Prog") && !fs.exists(Cpp + "/Archivio/Prog/main.cpp"));
    CHECK(st.removeAll(Cpp + "/Archivio") == Status::Ok);
    std::vector<Item> items;
    CHECK(st.list(Cpp + "/Archivio", items) == Status::Ok && items.empty());
    CHECK(fs.exists(Cpp + "/Archivio"));                                   // DEL-ALL svuota, la cartella resta
    // una COPY che non entra nella SD non lascia mezze copie
    std::vector<std::uint8_t> big(60000, 'q');
    CHECK(st.writeText(Cpp + "/grande.cpp", std::string(big.begin(), big.end())) == Status::Ok);
    fs.setCapacity(fs.used() + 1000);
    CHECK(st.copy(Cpp + "/grande.cpp", Cpp + "/Archivio") == Status::Full);
    CHECK(!fs.exists(Cpp + "/Archivio/grande.cpp"));
}

// ---------------------------------------------------------------- FM-08 SEARCH
void testSearch() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    std::string path;
    for (const char* n : {"Pianeti", "piano", "Retta", "PIXEL"}) CHECK(st.newFile(Lang::Cpp, Cpp, n, path) == Status::Ok);
    CHECK(st.newProject(Lang::Cpp, Cpp, "Pista", path) == Status::Ok);
    CHECK(st.writeText(Cpp + "/Pista/pila.cpp", "int x;\n") == Status::Ok);
    const std::vector<std::string> r = st.search(Cpp, "pi");
    CHECK(r.size() == 5);
    CHECK(has(r, Cpp + "/Pianeti.cpp") && has(r, Cpp + "/piano.cpp") && has(r, Cpp + "/PIXEL.cpp") && has(r, Cpp + "/Pista") && has(r, Cpp + "/Pista/pila.cpp"));
    CHECK(!has(r, Cpp + "/Retta.cpp"));
    CHECK(st.search(Cpp, "").empty());
    CHECK(st.search(Cpp, "zz").empty());
    CHECK(st.search(Cpp, "p", 2).size() == 2);
}

// ---------------------------------------------------------------- FM-09 password
void testPasswords() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    std::string path;
    CHECK(st.newFile(Lang::Cpp, Cpp, "segreto", path) == Status::Ok);
    CHECK(!st.locked(path));
    CHECK(st.checkPassword(path, "qualsiasi"));                           // senza password: libero
    CHECK(st.setPassword(path, "123456789") == Status::InvalidName);      // fx-CG50: al piu' 8 caratteri
    CHECK(st.setPassword(path, "abc") == Status::Ok);
    CHECK(st.locked(path));
    CHECK(st.checkPassword(path, "abc"));
    CHECK(!st.checkPassword(path, "abd"));
    CHECK(text(fs, "PICOCALC/CODE/.passwords").find("abc") == std::string::npos);   // solo l'impronta
    std::vector<Item> items;
    (void)st.list(Cpp, items);
    CHECK(items.size() == 1 && items[0].locked);
    // RUN non chiede la password (come la fx-CG50): si esegue
    CHECK_EQ_STR(runProject(st, path), "Ciao\n");
    // la password segue il file: RENAME, MOVE, COPY
    CHECK(st.rename(path, "riservato.cpp") == Status::Ok);
    CHECK(!st.locked(path) && st.locked(Cpp + "/riservato.cpp") && st.checkPassword(Cpp + "/riservato.cpp", "abc"));
    CHECK(st.makeFolder(Cpp + "/Cassaforte") == Status::Ok);
    CHECK(st.move(Cpp + "/riservato.cpp", Cpp + "/Cassaforte") == Status::Ok);
    CHECK(st.locked(Cpp + "/Cassaforte/riservato.cpp") && st.checkPassword(Cpp + "/Cassaforte/riservato.cpp", "abc"));
    CHECK(st.copy(Cpp + "/Cassaforte/riservato.cpp", Cpp) == Status::Ok);
    CHECK(st.locked(Cpp + "/riservato.cpp") && !st.checkPassword(Cpp + "/riservato.cpp", "zzz"));
    // la cartella rinominata porta con se' le password dei file
    CHECK(st.rename(Cpp + "/Cassaforte", "Forziere") == Status::Ok);
    CHECK(st.locked(Cpp + "/Forziere/riservato.cpp") && !st.locked(Cpp + "/Cassaforte/riservato.cpp"));
    // DEL della cartella: le password dei file dentro spariscono (un file nuovo con lo stesso nome e' libero)
    CHECK(st.remove(Cpp + "/Forziere") == Status::Ok);
    CHECK(st.makeFolder(Cpp + "/Forziere") == Status::Ok);
    CHECK(st.writeText(Cpp + "/Forziere/riservato.cpp", "int main() { return 0; }\n") == Status::Ok);
    CHECK(!st.locked(Cpp + "/Forziere/riservato.cpp"));
    // togliere la password
    CHECK(st.setPassword(Cpp + "/riservato.cpp", "") == Status::Ok);
    CHECK(!st.locked(Cpp + "/riservato.cpp"));
    CHECK(!fs.exists("PICOCALC/CODE/.passwords"));                        // nessuna password: niente file
    // file delle password guasto: ignorato senza crash
    CHECK(st.writeText("PICOCALC/CODE/.passwords", "riga senza tab\nx\tnon-esadecimale\n") == Status::Ok);
    CHECK(!st.locked(Cpp + "/riservato.cpp"));
}

// ---------------------------------------------------------------- ED-10 file grandi a blocchi
void testBlocks() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    std::string big;
    for (int i = 0; i < 20000; ++i) big += "// riga " + std::to_string(i) + "\n";     // circa 300 KB
    const std::string f = Cpp + "/lungo.cpp";
    CHECK(st.writeText(f, big) == Status::Ok);
    std::uint64_t size = 0;
    CHECK(st.fileSize(f, size) == Status::Ok && size == big.size());
    std::string out;
    CHECK(st.readText(f, out) == Status::TooLarge);                      // oltre MaxEditBytes: a blocchi
    std::uint64_t total = 0;
    CHECK(st.readBlock(f, 100000, 4096, out, &total) == Status::Ok && total == big.size());
    CHECK(out == big.substr(100000, 4096));
    CHECK(st.readBlock(f, big.size() - 10, 4096, out) == Status::Ok && out == big.substr(big.size() - 10));
    // modifica di un blocco: il resto si copia, la rinomina e' atomica
    const std::string block = "// BLOCCO NUOVO\n";
    CHECK(st.spliceBlock(f, 50000, 4096, block) == Status::Ok);
    const std::string want = big.substr(0, 50000) + block + big.substr(54096);
    CHECK(text(fs, f) == want);
    // interruzione durante il salvataggio del blocco: il file resta quello di prima
    fs.failAfterBytes(120000);
    CHECK(st.spliceBlock(f, 0, 10, "X") != Status::Ok);
    fs.powerOn();
    std::vector<Item> items;
    (void)st.list(Cpp, items);
    CHECK(text(fs, f) == want);
    // blocco in fondo e blocco vuoto
    CHECK(st.spliceBlock(f, want.size(), 0, "// fine\n") == Status::Ok);
    CHECK(text(fs, f) == want + "// fine\n");
}

// ---------------------------------------------------------------- SD-07 migrazione della v1.17.0
void testMigration() {
    RamFileSystem flash;                                                 // flash interna della v1.17.0
    (void)flash.makeDirs("PICOCALC/PROG");
    (void)flash.makeDirs("PICOCALC/PY");
    auto put = [&](RamFileSystem& fs, const std::string& p, const std::string& t) {
        return files::writeAtomic(fs, p, reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
    };
    CHECK(put(flash, "PICOCALC/PROG/HELLO.pcprog", progmode::encodeProgram(prog::Dialect::C, "int main(void) { printf(\"hi\"); return 0; }\n")) == Status::Ok);
    CHECK(put(flash, "PICOCALC/PROG/CONTI.pcprog", progmode::encodeProgram(prog::Dialect::CSharp, "class P { static void Main() { System.Console.Write(2); } }\n")) == Status::Ok);
    CHECK(put(flash, "PICOCALC/PROG/VECCHIO.pcprog", "int main() { return 0; }\n") == Status::Ok);   // senza riga: C++
    CHECK(put(flash, "PICOCALC/PROG/extra.cpp", "int main() { return 3; }\n") == Status::Ok);
    CHECK(put(flash, "PICOCALC/PY/grafico.py", "print(1)\n") == Status::Ok);
    CHECK(put(flash, "PICOCALC/PROG/leggimi.txt", "non e' un programma") == Status::Ok);
    CHECK(Store::hasLegacy(flash));
    RamFileSystem empty;
    CHECK(!Store::hasLegacy(empty));
    RamFileSystem sd;
    Store st(&sd);
    Store::Migration m = st.migrate(flash, false);
    CHECK(m.converted == 5 && m.failed == 0 && m.skipped == 0);
    CHECK_EQ_STR(text(sd, "PICOCALC/CODE/C/HELLO.c"), "int main(void) { printf(\"hi\"); return 0; }\n");   // la riga // pcprog e' tolta
    CHECK(sd.exists("PICOCALC/CODE/CS/CONTI.cs") && sd.exists("PICOCALC/CODE/CPP/VECCHIO.cpp") && sd.exists("PICOCALC/CODE/CPP/extra.cpp"));
    CHECK(sd.exists("PICOCALC/CODE/PY/grafico.py"));
    CHECK(!sd.exists("PICOCALC/CODE/CPP/leggimi.txt"));
    CHECK(flash.exists("PICOCALC/PROG/HELLO.pcprog"));                   // senza removeOld gli originali restano
    CHECK_EQ_STR(runProject(st, "PICOCALC/CODE/C/HELLO.c"), "hi");
    CHECK_EQ_STR(runProject(st, "PICOCALC/CODE/CS/CONTI.cs"), "2");
    // seconda volta: gia' migrati (stesso testo), niente doppioni
    m = st.migrate(flash, false);
    CHECK(m.converted == 0 && m.skipped == 5);
    // un file diverso con lo stesso nome non si sovrascrive: NOME_1
    CHECK(put(flash, "PICOCALC/PROG/extra.cpp", "int main() { return 4; }\n") == Status::Ok);
    m = st.migrate(flash, true);
    CHECK(m.converted == 1 && sd.exists("PICOCALC/CODE/CPP/extra_1.cpp"));
    CHECK(text(sd, "PICOCALC/CODE/CPP/extra.cpp") == "int main() { return 3; }\n");
    CHECK(!flash.exists("PICOCALC/PROG/extra.cpp"));                    // removeOld: via dalla flash
    // senza SD la migrazione non parte e lo dice
    RamFileSystem noSd;
    noSd.setPresent(false);
    Store sn(&noSd);
    m = sn.migrate(flash, false);
    CHECK(m.failed == 1 && m.converted == 0 && !m.notes.empty() && m.notes[0] == "Inserire la scheda SD");
    // SD piena a meta': i programmi gia' copiati restano, gli altri sono segnalati
    RamFileSystem tiny(1);
    Store sm(&tiny);
    tiny.setCapacity(64 * 1024);
    (void)sm.ready();
    tiny.setCapacity(tiny.used() + 60);
    m = sm.migrate(flash, false);
    CHECK(m.failed > 0 && m.converted + m.failed + m.skipped == 4);          // extra.cpp e' gia' stato tolto dalla flash
}

// ---------------------------------------------------------------- RN-03/LB-11 progetti e librerie per il compilatore
void testProjectSources() {
    RamFileSystem fs;
    Store st(&fs);
    (void)st.ready();
    // progetto C++ con un'intestazione e due file
    CHECK(st.makeFolder(Cpp + "/Geo") == Status::Ok);
    CHECK(st.writeText(Cpp + "/Geo/main.cpp", "#include <iostream>\n#include \"area.h\"\nint main() { std::cout << area(3, 4); return 0; }\n") == Status::Ok);
    CHECK(st.writeText(Cpp + "/Geo/area.h", "#pragma once\nint area(int a, int b);\n") == Status::Ok);
    CHECK(st.writeText(Cpp + "/Geo/area.cpp", "#include \"area.h\"\nint area(int a, int b) { return a * b; }\n") == Status::Ok);
    CHECK_EQ_STR(runProject(st, Cpp + "/Geo"), "12");
    // errore in un file del progetto: file e riga giusti
    CHECK(st.writeText(Cpp + "/Geo/area.cpp", "#include \"area.h\"\nint area(int a, int b) {\n  return a * c;\n}\n") == Status::Ok);
    std::string err;
    const std::string r = runProject(st, Cpp + "/Geo", &err);
    CHECK(r.find("ERR[") != std::string::npos && err.find("'c'") != std::string::npos);
    // intestazione mancante: suggerimento di LIB
    CHECK(st.writeText(Cpp + "/usa.cpp", "#include \"matrici.h\"\nint main() { return 0; }\n") == Status::Ok);
    err.clear();
    (void)runProject(st, Cpp + "/usa.cpp", &err);
    CHECK(err.find("matrici.h") != std::string::npos);
    // un file dell'utente con lo stesso nome di una libreria vince (prima il progetto, poi LIB)
    CHECK(st.writeText(Cpp + "/matrici.h", "#pragma once\ninline int traccia() { return 7; }\n") == Status::Ok);
    CHECK(st.writeText(Cpp + "/usa.cpp", "#include <iostream>\n#include \"matrici.h\"\nint main() { std::cout << traccia(); return 0; }\n") == Status::Ok);
    CHECK_EQ_STR(runProject(st, Cpp + "/usa.cpp"), "7");
    // file del programma: solo nella cartella del programma
    CHECK(st.writeText(Cpp + "/scrivi.cpp", "#include <fstream>\nint main() { std::ofstream f(\"out.txt\"); f << 42; return 0; }\n") == Status::Ok);
    CHECK_EQ_STR(runProject(st, Cpp + "/scrivi.cpp"), "");
    CHECK_EQ_STR(text(fs, Cpp + "/out.txt"), "42");
    // intestazioni non si eseguono; Python e Java hanno i loro messaggi
    err.clear();
    CHECK(runProject(st, Cpp + "/Geo/area.h", &err).rfind("LOAD[", 0) == 0);
    CHECK(st.writeText("PICOCALC/CODE/PY/a.py", "print(1)\n") == Status::Ok);
    err.clear();
    (void)runProject(st, "PICOCALC/CODE/PY/a.py", &err);
    CHECK(err.find("Python") != std::string::npos);
    // troppi file in un progetto: messaggio chiaro
    CHECK(st.makeFolder(Cpp + "/Enorme") == Status::Ok);
    for (std::size_t i = 0; i <= code::MaxProjectFiles; ++i) (void)st.writeText(Cpp + "/Enorme/f" + std::to_string(i) + ".cpp", "int f" + std::to_string(i) + "() { return 0; }\n");
    err.clear();
    CHECK(runProject(st, Cpp + "/Enorme", &err).rfind("LOAD[", 0) == 0 && err.find("troppi file") != std::string::npos);
    // SD tolta prima di RUN
    fs.setPresent(false);
    err.clear();
    CHECK(runProject(st, Cpp + "/Geo", &err).rfind("LOAD[", 0) == 0 && err == "Inserire la scheda SD");
}
} // namespace

int main() {
    testFolders();
    testListAndSort();
    testNewAndTemplates();
    testTemplates();
    testReadOnly();
    testNoOverwriteOnReadError();
    testPythonNamesAndMigration();
    testAtomicSave();
    testFileOperations();
    testSearch();
    testPasswords();
    testBlocks();
    testMigration();
    testProjectSources();
    return testutil::finish("code_store_test");
}
