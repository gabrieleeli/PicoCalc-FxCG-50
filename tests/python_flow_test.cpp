// v1.22.0: flusso dell'interfaccia di Python alla parita' del capitolo 17 con il firmware
// vero (app_rig, solo Pimoroni Pico Plus 2 W): un caso per voce della tabella di
// docs/reports/ANALISI_FONTI_v1.22.0.md (PY-01...PY-71) dai tasti della PicoCalc.
#include "app_rig.hpp"
#include "board_config.hpp"
#include "code_store.hpp"
#include "file_store.hpp"
#include "mem_pools.hpp"
#include "python_port.hpp"
#include "sha256.hpp"
#include "test_util.hpp"
#include <string>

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
PythonApp& pa(testrig::Rig& r) { return *r.active<PythonApp>(); }
std::string consoleText(testrig::Rig& r) {
    std::string out;
    for (const auto& l : pa(r).consoleLines()) out += l + "\n";
    return out;
}
bool has(const std::string& a, const std::string& b) { return a.find(b) != std::string::npos; }
// Python aperto da capo nella cartella data di CODE/PY (EXIT fino al menu, poi "l")
void openIn(testrig::Rig& r, const std::string& folder = "") {
    for (int i = 0; i < 12 && r.fw.apps().activeId() == AppId::Python; ++i) { r.closeError(); r.key(pk::Esc); }
    if (r.fw.apps().activeId() != AppId::Python) r.home();
    r.ws().python.folder = folder;
    r.type("l");
}
void page2(testrig::Rig& r) { r.key(pk::F6); }                       // ▷
const std::string kRoot = "PICOCALC/CODE/PY/";
int ink(testrig::Rig& r) {
    int n = 0;
    std::uint8_t a, b, c;
    for (int y = 0; y < py::CanvasH; y += 2)
        for (int x = 0; x < py::CanvasW; x += 2)
            if (pa(r).plotPixel(x, y, a, b, c) && !(a == 255 && b == 255 && c == 255)) ++n;
    return n;
}
} // namespace

int main() {
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);   // heap di 512 KB come sulla Plus
    auto r = std::make_unique<testrig::Rig>();
    // ---- PY-09: script della v1.17.0 in PICOCALC/PY: la migrazione si propone una volta
    // (v1.23.0: dalla microSD; quelli della flash interna ci arrivano con la migrazione dei file)
    files::FileSystem* flash = &card();
    put(*flash, "PICOCALC/PY/vecchio.py", "print('v1.17')\n");
    r->type("l");
    CHECK(r->fw.apps().activeId() == AppId::Python && screen<PythonApp>(*r) == "list");
    r->key(pk::F1);                                                         // Si'
    CHECK(exists(kRoot + "vecchio.py") && r->ws().python.migrationOffered && has(toast(*r), "Convertiti 1"));
    openIn(*r);
    CHECK(screen<PythonApp>(*r) == "list");                                 // nessuna seconda proposta

    // ---- PY-01: elenco con le cartelle prima, in ordine alfabetico, con i byte
    put(card(), kRoot + "beta.py", "print('beta')\n");
    put(card(), kRoot + "Alfa.py", "x = 1\nprint('alfa', x + 1)\n");
    put(card(), kRoot + "scuola/geo.py", "print('geo')\n");
    put(card(), kRoot + "note.txt", "non uno script\n");
    openIn(*r);
    const auto rows = pa(*r).listRows();
    CHECK(rows.size() == 4 && rows[0] == "[scuola]" && rows[1] == "Alfa.py  27" && rows[2] == "beta.py  14" && rows[3].rfind("vecchio.py", 0) == 0);

    // ---- PY-02: F1 RUN, EXIT all'elenco; EXE = OPEN; una cartella con EXE, EXIT risale
    r->key(pk::Down);                                                       // Alfa.py
    r->key(pk::F1); r->settle();
    CHECK(screen<PythonApp>(*r) == "shell" && has(consoleText(*r), "alfa 2"));
    r->key(pk::Esc);
    CHECK(screen<PythonApp>(*r) == "list");
    r->key(pk::Enter);                                                      // OPEN
    CHECK(screen<PythonApp>(*r) == "edit" && pa(*r).editorFile() == "Alfa.py" && pa(*r).editorText() == "x = 1\nprint('alfa', x + 1)\n");
    r->key(pk::Esc);
    r->key(pk::Up); r->key(pk::Enter);                                      // [scuola]
    CHECK(r->ws().python.folder == "scuola" && pa(*r).listRows().size() == 1 && pa(*r).listRows()[0] == "geo.py  13");
    r->key(pk::Esc);                                                        // risale
    CHECK(r->ws().python.folder.empty() && screen<PythonApp>(*r) == "list");

    // ---- PY-03: NEW con le regole dei nomi (17-2); F5 A<->a
    r->key(pk::F3);
    CHECK(screen<PythonApp>(*r) == "name");
    r->enter("9ab");
    CHECK(r->error() && has(r->errorDetail(), "Nome non valido"));
    r->closeError();
    CHECK(screen<PythonApp>(*r) == "name");                                 // il nome si corregge
    for (int i = 0; i < 8; ++i) r->key(pk::Backspace);
    r->enter("while");                                                      // parola riservata
    CHECK(r->error());
    r->closeError();
    for (int i = 0; i < 8; ++i) r->key(pk::Backspace);
    r->enter("ALFA");                                                       // esiste gia' (senza maiuscole)
    CHECK(r->error() && has(r->errorDetail(), "gia' usato"));
    r->closeError();
    for (int i = 0; i < 8; ++i) r->key(pk::Backspace);
    r->type("a-b_c"); r->key(pk::F5); r->type("de"); r->key(pk::Enter);   // solo lettere e cifre; A<->a
    CHECK(screen<PythonApp>(*r) == "edit" && pa(*r).editorFile() == "abcDE.py" && exists(kRoot + "abcDE.py") && get(kRoot + "abcDE.py").empty());

    // ---- PY-10, PY-15, PY-20: rientro automatico di due spazi, SHIFT+EXE senza rientro, A<->a
    r->type("def f(x):");
    r->key(pk::Enter);
    r->type("if x > 0:");
    r->key(pk::Enter);
    r->type("return x");
    r->key(pk::Enter);
    r->key(pk::F7); r->key(pk::Enter);                                      // SHIFT+EXE
    r->key(pk::F5); r->type("y"); r->key(pk::F5);                           // A<->a: Y
    CHECK(pa(*r).editorText() == "def f(x):\n  if x > 0:\n    return x\n    \nY");
    CHECK(pa(*r).cursorLine() == 4);

    // ---- PY-11, PY-22: SAVE con CR+LF; SAVE-AS
    r->key(pk::F1); r->key(pk::F1);                                         // FILE > SAVE
    CHECK(get(kRoot + "abcDE.py") == "def f(x):\r\n  if x > 0:\r\n    return x\r\n    \r\nY");
    r->key(pk::F1); r->key(pk::F2); r->enter("copia");                      // FILE > SAV-AS
    CHECK(pa(*r).editorFile() == "copia.py" && get(kRoot + "copia.py") == get(kRoot + "abcDE.py"));
    // aprendo: CR+LF -> LF e tabulazioni -> due spazi
    put(card(), kRoot + "tab.py", "if 1:\r\n\tprint('t')\r\n");
    openIn(*r);
    r->key(pk::F6); r->enter("tab"); r->key(pk::Enter);                     // SEARCH, OPEN
    CHECK(pa(*r).editorText() == "if 1:\n  print('t')\n");

    // ---- PY-12: RUN con modifiche: "Salvare ed eseguire?"; No resta nell'editor, Si' salva ed esegue
    r->key(pk::End); r->type("  # nota");                                   // fine della riga 1
    r->key(pk::F2);
    r->key(pk::Esc);                                                        // No
    CHECK(screen<PythonApp>(*r) == "edit" && get(kRoot + "tab.py") == "if 1:\r\n\tprint('t')\r\n");
    r->key(pk::F2); r->key(pk::F1); r->settle();                            // Si'
    CHECK(screen<PythonApp>(*r) == "shell" && has(consoleText(*r), "t\n") && get(kRoot + "tab.py") == "if 1:  # nota\r\n  print('t')\r\n");
    r->key(pk::Esc);
    CHECK(screen<PythonApp>(*r) == "edit");                                 // PY-43: si torna all'editor

    // ---- PY-13, PY-14, PY-17: SYMBOL, CHAR (UTF-8), OPERAT su una riga nuova dopo la prima
    r->key(pk::Home); r->key(pk::End); r->key(pk::Enter);
    r->key(pk::F3); r->key(pk::Enter);                                      // SYMBOL: "("
    r->key(pk::F4); for (int i = 0; i < 46; ++i) r->key(pk::Right); r->key(pk::Enter);   // CHAR: "à"
    page2(*r); r->key(pk::F2); r->key(pk::Enter);                           // OPERAT: "=="
    CHECK(has(pa(*r).editorText(), "\n(\xC3\xA0==\n"));

    // ---- PY-16: COMMAND > for-range con il corpo rientrato e il cursore tra le parentesi
    r->key(pk::End); r->key(pk::Enter);                                     // (la barra e' tornata alla pagina 1)
    page2(*r); r->key(pk::F1); r->key(pk::F5);                              // COMMAND > for·rg
    r->type("3");
    CHECK(has(pa(*r).editorText(), "\nfor i in range(3):\n  \n"));

    // ---- PY-18, PY-19: JUMP TOP/BOTTOM/LINE; SEARCH con la seguente e "Not Found"
    page2(*r); r->key(pk::F3); r->key(pk::F1);                              // JUMP > TOP
    CHECK(pa(*r).cursorLine() == 0);
    page2(*r); r->key(pk::F3); r->key(pk::F2);                              // JUMP > BOTTOM
    const std::string all = pa(*r).editorText();
    CHECK(pa(*r).cursorLine() == static_cast<std::size_t>(std::count(all.begin(), all.end(), '\n')));
    page2(*r); r->key(pk::F3); r->key(pk::F3); r->enter("2");               // JUMP > LINE 2
    CHECK(pa(*r).cursorLine() == 1);
    page2(*r); r->key(pk::F4);                                              // SEARCH
    CHECK(screen<PythonApp>(*r) == "search");
    r->enter("i");
    const std::size_t l1 = pa(*r).cursorLine(), c1 = pa(*r).cursorColumn();
    CHECK(pa(*r).cursorLine() >= 1);
    page2(*r); r->key(pk::F4); r->key(pk::Enter);                           // SEARCH di nuovo: la seguente
    CHECK(pa(*r).cursorLine() != l1 || pa(*r).cursorColumn() != c1);
    page2(*r); r->key(pk::F4); for (int i = 0; i < 4; ++i) r->key(pk::Backspace); r->enter("zzz");
    CHECK(r->error() && has(r->errorDetail(), "Not Found"));
    r->closeError();

    // ---- PY-21: copia della riga e incolla (CLIP e PASTE dell'editor)
    r->key(pk::Home);
    r->raw(testrig::press(pk::ModCtrl, 1)); r->raw(testrig::press('c')); r->raw(testrig::press(pk::ModCtrl, 3));
    const std::size_t len0 = pa(*r).editorText().size();
    r->raw(testrig::press(pk::ModCtrl, 1)); r->raw(testrig::press('v')); r->raw(testrig::press(pk::ModCtrl, 3));
    CHECK(!r->fw.apps().context().textClipboard.empty() && pa(*r).editorText().size() > len0);

    // ---- PY-30, PY-31: CATALOG (OPTN) per categorie (F6 CAT) con la ricerca per prefisso
    r->key(pk::End); r->key(pk::Enter);
    r->key(pk::F8);                                                         // OPTN
    CHECK(screen<PythonApp>(*r) == "catalog");
    r->key(pk::F6);                                                         // CAT
    r->key(pk::Down); r->key(pk::Down); r->key(pk::Enter);                  // math
    r->type("sq"); r->key(pk::Enter);                                       // sqrt()
    r->type("2");
    CHECK(has(pa(*r).editorText(), "sqrt(2)"));
    r->key(pk::F8);                                                         // la categoria resta quella scelta (math)
    r->key(pk::F6); r->key(pk::Up); r->key(pk::Up); r->key(pk::Enter);      // CAT: da math su fino ad All
    r->type("for"); r->key(pk::Enter);                                      // for:range(,) (la prima voce)
    CHECK(has(pa(*r).editorText(), " in range(,):"));
    r->key(pk::F7); r->type("4");                                           // SHIFT+4: CATALOG
    CHECK(screen<PythonApp>(*r) == "catalog");
    r->key(pk::Esc);
    CHECK(screen<PythonApp>(*r) == "edit");
    r->key(pk::Esc);
    r->key(pk::Esc);                                                        // EXIT: "Salvare?" No
    CHECK(screen<PythonApp>(*r) == "list");

    // ---- PY-04, PY-40...PY-44: SHELL, storia evidenziata, copia nella riga di comando, inizializzazione
    openIn(*r);                                                             // modalita' riaperta: la prima SHELL senza messaggio
    r->key(pk::F4);
    CHECK(screen<PythonApp>(*r) == "shell" && !has(consoleText(*r), "SHELL Initialized"));
    r->enter("a = 6 * 7"); r->settle();
    r->enter("print(a, 'x' * 60)"); r->settle();
    CHECK(has(consoleText(*r), ">>> a = 6 * 7\n") && has(consoleText(*r), "42 xxxx"));
    r->key(pk::Up);                                                         // l'ultima riga del risultato
    r->key(pk::Up);                                                         // la riga del comando
    CHECK(pa(*r).highlighted() >= 0 && pa(*r).consoleLines()[static_cast<std::size_t>(pa(*r).highlighted())] == ">>> print(a, 'x' * 60)");
    r->key(pk::Right);
    r->key(pk::Enter);                                                      // la copia nella riga di comando
    CHECK(pa(*r).prompt() == "print(a, 'x' * 60)" && pa(*r).highlighted() == -1);
    for (int i = 0; i < 40; ++i) r->key(pk::Backspace);
    r->key(pk::F2); r->type("abc"); r->key(pk::F2);                         // A<->a nella SHELL
    CHECK(pa(*r).prompt() == "ABC");
    for (int i = 0; i < 3; ++i) r->key(pk::Backspace);
    r->key(pk::Esc);                                                        // all'elenco: la SHELL si inizializza
    r->key(pk::F4);
    CHECK(has(consoleText(*r), "SHELL Initialized"));
    r->enter("a"); r->settle();
    CHECK(has(consoleText(*r), "NameError"));                               // le variabili sono sparite
    // PY-70: il messaggio d'errore in rosso
    bool red = false;
    for (std::size_t i = 0; i < pa(*r).consoleLines().size(); ++i) if (has(pa(*r).consoleLines()[i], "NameError")) red = pa(*r).consoleError(i);
    CHECK(red);
    r->key(pk::Esc);

    // ---- PY-05, PY-06: DELETE con la conferma; SEARCH per nome e "Not Found"
    openIn(*r);
    r->key(pk::F6); r->enter("bet");
    CHECK(pa(*r).listRows()[static_cast<std::size_t>(pa(*r).listSelected())].rfind("beta.py", 0) == 0);
    r->key(pk::F5); r->key(pk::Esc);                                        // No
    CHECK(exists(kRoot + "beta.py"));
    r->key(pk::F5); r->key(pk::F1);                                         // Si'
    CHECK(!exists(kRoot + "beta.py"));
    r->key(pk::F6); r->enter("qq");
    CHECK(r->error() && has(r->errorDetail(), "Not Found"));
    r->closeError();

    // ---- PY-07: cartella senza script: solo NEW e SHELL
    (void)card().makeDirs(kRoot + "vuota");
    openIn(*r, "vuota");
    CHECK(pa(*r).listRows().empty());
    r->key(pk::F1);
    CHECK(screen<PythonApp>(*r) == "list" && !r->error());
    r->key(pk::F4);
    CHECK(screen<PythonApp>(*r) == "shell");
    r->key(pk::Esc);

    // ---- PY-64, PY-65: import dalla cartella e da LIB/PY
    put(card(), kRoot + "corso/util.py", "def f(a, b, c):\n    return a + b * c\n");
    put(card(), kRoot + "corso/main.py", "import util\nfrom frazioni import Frazione\nprint(util.f(1, 2, 3), Frazione(1, 2))\n");
    const std::string fraz = "class Frazione:\n    def __init__(self, n, d):\n        self.n, self.d = n, d\n    def __repr__(self):\n        return '%d/%d' % (self.n, self.d)\n";
    put(card(), "PICOCALC/LIB/PY/frazioni/library.json",
        "{\"name\": \"frazioni\", \"version\": \"1.0.0\", \"language\": \"py\", \"description\": \"prova\", \"files\": [{\"path\": \"frazioni.py\", \"sha256\": \"" +
            crypto::sha256Hex(fraz) + "\", \"size\": " + std::to_string(fraz.size()) + "}]}");
    put(card(), "PICOCALC/LIB/PY/frazioni/frazioni.py", fraz);
    openIn(*r, "corso");
    r->key(pk::F1); r->settle();                                            // main.py (il primo)
    CHECK(has(consoleText(*r), "7 1/2"));
    r->key(pk::Esc);
    // QP25: import distingue le maiuscole come CPython anche su FAT: Frazioni.py che importa
    // la libreria frazioni non importa se stesso; "import util" non trova Util.py
    put(card(), kRoot + "maiusc/Frazioni.py", "from frazioni import Frazione\nprint('fr', Frazione(3, 4))\n");
    put(card(), kRoot + "maiusc/Util.py", "x = 42\n");
    put(card(), kRoot + "maiusc/main.py", "try:\n    import util\nexcept ImportError:\n    print('util no')\nimport Util\nprint('Util', Util.x)\n");
    openIn(*r, "maiusc");
    r->key(pk::F1); r->settle();                                            // Frazioni.py (il primo)
    CHECK(has(consoleText(*r), "fr 3/4"));
    r->key(pk::Esc);
    r->key(pk::F6); r->enter("main"); r->key(pk::F1); r->settle();
    CHECK(has(consoleText(*r), "util no") && has(consoleText(*r), "Util 42"));
    r->key(pk::Esc);

    // ---- PY-54...PY-56, PY-66, PY-67: il disegno, EXIT alla SHELL, input() alla SHELL, turtle e matplotl
    put(card(), kRoot + "disegno.py", "from casioplot import *\nfor x in range(384):\n    set_pixel(x, 100, (255, 0, 0))\nshow_screen()\nn = input('n? ')\nprint('n =', n)\n");
    put(card(), kRoot + "tarta.py", "import turtle\nturtle.speed(0)\nfor i in range(4):\n    turtle.forward(60)\n    turtle.left(90)\n");
    put(card(), kRoot + "grafico.py", "import matplotl as plt\nplt.plot([0, 1, 2, 3], [0, 1, 4, 9], 'ro-')\nplt.title('Quadrati')\nplt.show()\n");
    openIn(*r);
    r->key(pk::F6); r->enter("disegno"); r->key(pk::F1);
    ticks(*r, 60);
    CHECK(screen<PythonApp>(*r) == "input");                               // input() torna alla SHELL
    std::uint8_t pr, pg, pb;
    CHECK(pa(*r).plotPixel(383, 100, pr, pg, pb) && pr == 255 && pg == 0 && pb == 0);
    r->enter("5"); r->settle();
    CHECK(has(consoleText(*r), "n = 5"));
    CHECK(screen<PythonApp>(*r) == "plot");                                // alla fine: il disegno
    r->key(pk::Esc);
    CHECK(screen<PythonApp>(*r) == "shell");
    r->key(pk::Esc);
    r->key(pk::F6); r->enter("tarta"); r->key(pk::F1); r->settle();
    CHECK(screen<PythonApp>(*r) == "plot" && ink(*r) > 100);
    r->key(pk::Esc); r->key(pk::Esc);
    r->key(pk::F6); r->enter("grafico"); r->key(pk::F1); r->settle();
    CHECK(screen<PythonApp>(*r) == "plot" && ink(*r) > 300);
    r->key(pk::Esc);
    r->key(pk::Esc);                                                        // la SHELL lasciata: alla prossima si cancella il disegno
    r->key(pk::F4);
    CHECK(ink(*r) == 0);                                                    // PY-56
    r->key(pk::Esc);

    // ---- PY-46: AC ferma uno script (KeyboardInterrupt); un tasto durante il disegno torna alla SHELL
    put(card(), kRoot + "ciclo.py", "from casioplot import *\nwhile True:\n    set_pixel(1, 1)\n    show_screen()\n");
    openIn(*r);                                                             // l'elenco con il file nuovo
    r->key(pk::F6); r->enter("ciclo"); r->key(pk::F1);
    ticks(*r, 20);
    CHECK(screen<PythonApp>(*r) == "plot");
    r->type("x");                                                           // un tasto: alla SHELL, lo script continua
    ticks(*r, 2);
    r->key(pk::Break);                                                      // AC
    r->settle();
    CHECK(screen<PythonApp>(*r) == "shell" && has(consoleText(*r), "KeyboardInterrupt"));
    r->key(pk::Esc);

    // ---- PY-71: l'errore nello script aperto: EXIT porta il cursore sulla sua riga
    put(card(), kRoot + "errore.py", "a = 1\nb = 2\nc = a / 0\n");
    openIn(*r);
    r->key(pk::F6); r->enter("errore"); r->key(pk::Enter);                  // OPEN
    r->key(pk::F2); r->settle();                                            // RUN
    CHECK(has(consoleText(*r), "ZeroDivisionError") && has(consoleText(*r), "File \"errore.py\", line 3"));
    r->key(pk::Esc);
    CHECK(screen<PythonApp>(*r) == "edit" && pa(*r).cursorLine() == 2);
    r->key(pk::Esc);

    // ---- PY-23: un file oltre i 256 KB non si apre ("Invalid Data Size") ma si esegue
    std::string big = "# commento lungo\n";
    while (big.size() < 300u * 1024u) big += "# " + std::string(60, 'z') + "\n";
    put(card(), kRoot + "grande.py", big + "print('fine grande')\n");
    openIn(*r);
    r->key(pk::F6); r->enter("grande"); r->key(pk::Enter);
    CHECK(r->error() && has(r->errorDetail(), "Invalid Data Size"));
    r->closeError();
    r->key(pk::F1); r->settle();
    CHECK(has(consoleText(*r), "fine grande"));
    r->key(pk::Esc);

    // ---- PY-08: senza microSD "Inserire la scheda SD"; la SHELL funziona
    card().setPresent(false);
    openIn(*r);
    r->key(pk::F3);
    CHECK(r->error() && has(r->errorDetail(), "Inserire la scheda SD"));
    r->closeError();
    r->key(pk::F4); r->enter("1 + 1"); r->settle();
    CHECK(screen<PythonApp>(*r) == "shell" && has(consoleText(*r), "2"));
    card().setPresent(true);
    r->key(pk::Esc);

    // ---- PY-80: lo stato nel record dopo il riavvio
    openIn(*r, "corso");
    r->key(pk::Enter);                                                      // OPEN main.py
    r->key(pk::Esc);
    r->home();
    CHECK(!py::Session::active());                                          // heap liberato uscendo
    r = std::make_unique<testrig::Rig>();
    CHECK(r->ws().python.folder == "corso" && r->ws().python.lastScript == "corso/main.py" && r->ws().python.migrationOffered);
    return ::testutil::finish("python_flow_test");
}
