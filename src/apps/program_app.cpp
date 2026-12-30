// PROGRAM (v1.20.0, solo Pimoroni Pico Plus 2 W).
// Capitolo 8 della fx-CG50 con i linguaggi scelti dall'utente (C, C++, C#;
// Java dalla v1.21.0, Python nella sua modalita'): programmi interpretati dal
// sorgente, salvati come file standard sulla microSD in PICOCALC/CODE/<LING>
// (progetti = cartelle). Schermate:
//  * gestore dei file: cartelle, EXE/RUN, EDIT, NEW (file, progetto o
//    cartella dai modelli), DEL, DEL·A con conferma, SEARCH per nome,
//    RENAME, COPY, MOVE, ordinamento, password come sulla fx-CG50, LIB,
//    SET UP, DEBUG, migrazione dei programmi della v1.17.0;
//  * editor: numeri di riga, evidenziazione per linguaggio, rientro
//    automatico, parentesi corrispondenti, trova/sostituisci, copia/incolla,
//    annulla/ripeti, salto alla riga dell'errore, file grandi a blocchi;
//  * esecuzione a passi (AC = Break) con console, input, grafici di Graph;
//  * DEBUG a passi con variabili, pila delle chiamate e punti d'interruzione;
//  * LIB: librerie installate, INFO, INSTALL/UPDATE dal repository (Wi-Fi e
//    HTTPS) o da una cartella della SD, REMOVE, VERIFY.
// Errori con file, riga e colonna e cursore sull'errore (manuale 8-6).
#include "apps.hpp"
#include "code_store.hpp"
#include "lib_fetch.hpp"
#include "lib_manager.hpp"
#include "limits.hpp"
#include "line_editor.hpp"
#include "mem_pools.hpp"
#include "net.hpp"
#include "program_mode.hpp"
#include "text_editor.hpp"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

namespace fx::app {
using namespace ui::theme;
namespace {
enum Act : int {
    ActRun = 0, ActEdit, ActNew, ActDel, ActDelAll, ActSearch, ActRename, ActCopy, ActMove, ActSort, ActPass, ActLib, ActSetup, ActDebug, ActMigrate,
    ActSave, ActFind, ActReplace, ActGoto, ActUndo, ActRedo, ActSaveAs, ActBreak, ActTop, ActBottom, ActErr, ActGraph,
    ActStep, ActOver, ActOut, ActCont, ActVars, ActStop,
    ActInfo, ActInstall, ActUpdate, ActRemove, ActVerify, ActLocal, ActIndex, ActOk,
    // v1.21.0: RECENT, JUMP > MATCH, MENU, CHAR, sostituzione una per volta, CALLS
    ActRecent, ActMatch, ActMenu, ActChar, ActYes, ActNo, ActAll, ActCalls, ActDbgBreak,
};
// gestore dei file (v1.21.0: F5 RECENT nella pagina 3; MIGR resta in SET UP)
const FKeyPage kFilePages[] = {
    {{{"EXE", ActRun}, {"EDIT", ActEdit}, {"NEW", ActNew}, {"DEL", ActDel}, {"DEL\xC2\xB7" "A", ActDelAll}, {}}},
    {{{"SRC", ActSearch}, {"REN", ActRename}, {"COPY", ActCopy}, {"MOVE", ActMove}, {"SORT", ActSort}, {}}},
    {{{"PASS", ActPass}, {"LIB", ActLib}, {"SETUP", ActSetup}, {"DEBUG", ActDebug}, {"RECENT", ActRecent}, {}}},
};
const FKeyMenu kFileMenu{kFilePages, 3, nullptr};
// ED-04: JUMP e' un sottomenu (TOP, BTM, LINE, MATCH, ERR); ED-11: MENU e CHAR nella pagina 3
const FKeyPage kJumpPage{{{"TOP", ActTop}, {"BTM", ActBottom}, {"LINE", ActGoto}, {"MATCH", ActMatch}, {"ERR", ActErr}, {}}};
const FKeyMenu kJumpMenu{&kJumpPage, 1, nullptr};
const FKeyPage kEditPages[] = {
    {{{"RUN", ActRun}, {"SAVE", ActSave}, {"FIND", ActFind}, {"REPL", ActReplace}, {"JUMP", -1, &kJumpMenu}, {}}},
    {{{"UNDO", ActUndo}, {"REDO", ActRedo}, {"SAV\xC2\xB7" "AS", ActSaveAs}, {"BRK", ActBreak}, {"DEBUG", ActDebug}, {}}},
    {{{"TOP", ActTop}, {"BTM", ActBottom}, {"ERR", ActErr}, {"MENU", ActMenu}, {"CHAR", ActChar}, {}}},
};
const FKeyMenu kEditMenu{kEditPages, 3, nullptr};
// ED-06: sostituzione una per volta (EXIT: fine)
const FKeyPage kReplPage{{{"S\xC3\xAC", ActYes}, {"NO", ActNo}, {"TUTTI", ActAll}, {}, {}, {}}};
const FKeyMenu kReplMenu{&kReplPage, 1, nullptr};
const FKeyPage kRunPage{{{}, {"EDIT", ActEdit}, {}, {}, {}, {"GRAPH", ActGraph}}};
const FKeyMenu kRunMenu{&kRunPage, 1, nullptr};
// DB-05: due pagine, CALLS (pila delle chiamate), BRK e STOP nella seconda
const FKeyPage kDebugPages[] = {
    {{{"STEP", ActStep}, {"OVER", ActOver}, {"OUT", ActOut}, {"CONT", ActCont}, {"VARS", ActVars}, {}}},
    {{{"CALLS", ActCalls}, {"BRK", ActDbgBreak}, {"STOP", ActStop}, {}, {}, {}}},
};
const FKeyMenu kDebugMenu{kDebugPages, 2, nullptr};
const FKeyPage kVarsPage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kVarsMenu{&kVarsPage, 1, nullptr};
const FKeyPage kLibPages[] = {
    {{{"INFO", ActInfo}, {"INST", ActInstall}, {"UPD", ActUpdate}, {"DEL", ActRemove}, {"VERIF", ActVerify}, {}}},
    {{{"LOCAL", ActLocal}, {"INDEX", ActIndex}, {}, {}, {}, {}}},
};
const FKeyMenu kLibMenu{kLibPages, 2, nullptr};
const FKeyPage kSetupPage{{{"OK", ActOk}, {}, {}, {}, {"MIGR", ActMigrate}, {}}};
const FKeyMenu kSetupMenu{&kSetupPage, 1, nullptr};
const FKeyPage kInfoPage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kInfoMenu{&kInfoPage, 1, nullptr};

enum Screen : int { Files, Edit, Run, Vars, Lib, Info, Setup, Calls };
// domande e nomi (FileDialog) e menu
enum Ask : int {
    AskNone = 0, AskNewName, AskRename, AskSearch, AskPick, AskPassOld, AskPassNew, AskEditPass, AskDebugPass, AskFind, AskReplaceWhat, AskReplaceWith,
    AskGoto, AskSaveAs, AskCopyTo, AskMoveTo, AskLibChoose,
    AskNewPass, AskRecent,                              // v1.21.0: password a NEW, RECENT
};
enum Confirm : int { ConfirmDel = 1, ConfirmDelAll, ConfirmLibDel, ConfirmLoseUnnamed };
// Domande con piu' risposte (il "No" della ConfirmBox chiude soltanto): menu.
enum MenuTag : int { MenuNewKind = 1, MenuNewLang, MenuMigrate, MenuTemplate, MenuReplaceMode, MenuConstruct, MenuFxFunction };
constexpr int EditorRows = 15;
constexpr int ListRowH = 18;
constexpr std::size_t BlockBytes = 128u * 1024u;          // blocco di un file grande nell'editor
constexpr const char* ImportFolder = "PICOCALC/LIB/IMPORT";   // repository copiato dal PC (index.json e cartelle)

std::uint16_t tokColor(progmode::Tok t) {
    switch (t) {
    case progmode::Tok::Keyword: return rgb888To565(0, 60, 200);
    case progmode::Tok::Comment: return rgb888To565(0, 130, 40);
    case progmode::Tok::String: return rgb888To565(190, 0, 0);
    case progmode::Tok::Number: return rgb888To565(160, 0, 160);
    case progmode::Tok::Preproc: return rgb888To565(140, 90, 0);
    default: return Ink;
    }
}
std::string shortPath(const std::string& p) { return p.rfind("PICOCALC/", 0) == 0 ? p.substr(9) : p; }
std::string baseName(const std::string& p) { const std::size_t s = p.rfind('/'); return s == std::string::npos ? p : p.substr(s + 1); }
std::string parentOf(const std::string& p) { const std::size_t s = p.rfind('/'); return s == std::string::npos ? std::string() : p.substr(0, s); }
bool langOfPath(const std::string& path, code::Lang& out) {
    // PICOCALC/CODE/<LING>/...
    const std::string root = std::string(code::CodeRoot) + "/";
    if (path.size() <= root.size() || path.compare(0, root.size(), root) != 0) return false;
    std::string seg = path.substr(root.size());
    seg = seg.substr(0, seg.find('/'));
    for (char& c : seg) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    for (std::size_t i = 0; i < code::LangCount; ++i) if (seg == code::folderOf(static_cast<code::Lang>(i))) { out = static_cast<code::Lang>(i); return true; }
    return false;
}
bool isLangRoot(const std::string& dir) {
    code::Lang l;
    return langOfPath(dir, l) && dir.size() == code::rootOf(l).size();
}
// Annulla/ripeti: istantanee del testo (con un limite di memoria).
struct History {
    struct Snap { std::string text; std::size_t line{0}, col{0}; };
    std::vector<Snap> undo, redo;
    std::size_t bytes{0};
    bool typing{false};
    static constexpr std::size_t MaxBytes = 1024u * 1024u, MaxSnaps = 64;
    void clear() { undo.clear(); redo.clear(); bytes = 0; typing = false; }
    void push(const TextEditor& e, bool typingKey) {
        if (typingKey && typing) return;                  // una parola digitata = un passo
        typing = typingKey;
        Snap s{e.text(), e.cursorLine(), e.cursorColumn()};
        bytes += s.text.size();
        undo.push_back(std::move(s));
        while (!undo.empty() && (bytes > MaxBytes || undo.size() > MaxSnaps)) { bytes -= undo.front().text.size(); undo.erase(undo.begin()); }
        redo.clear();
    }
    bool apply(TextEditor& e, std::vector<Snap>& from, std::vector<Snap>& to) {
        if (from.empty()) return false;
        to.push_back({e.text(), e.cursorLine(), e.cursorColumn()});
        Snap s = std::move(from.back());
        from.pop_back();
        bytes = 0;
        for (const Snap& x : undo) bytes += x.text.size();
        if (!e.setText(s.text)) return false;
        e.moveTo(s.line, s.col);
        typing = false;
        return true;
    }
};
// Host del programma: lo stesso del nucleo (graph_commands, fx::calc, A-Z,
// liste, file nella cartella del programma) con la console e i tasti della modalita'.
class ConsoleHost final : public prog::WorkspaceHost {
public:
    ConsoleHost(Workspace& ws, app::Platform& p) : WorkspaceHost(ws), platform_(p) {}
    void clearText() override { output.clear(); }
    std::uint32_t millis() override { return platform_.millis(); }
    int getKey() override {
        if (keys.empty()) return 0;
        const int k = keys.front();
        keys.erase(keys.begin());
        return k;
    }
    // fx pause (◢): EXE prosegue
    bool pauseDone() override {
        for (std::size_t i = 0; i < keys.size(); ++i)
            if (keys[i] == 13) { keys.erase(keys.begin(), keys.begin() + static_cast<std::ptrdiff_t>(i) + 1); return true; }
        return false;
    }
    std::vector<int> keys;
private:
    app::Platform& platform_;
};
// Domanda di testo del Program (v1.20.0): titolo, etichetta e suggerimento
// propri (Trova, Sostituisci, Vai alla riga, password) e risposta vuota quando
// ha un senso ("Sostituisci con" vuoto cancella, nuova password vuota la toglie).
// La FileDialog condivisa (congelata con la Pico 2 W) resta per i nomi e gli
// elenchi: dice sempre "Nome:"/"EXE salva" e non accetta il testo vuoto.
struct TextPrompt {
    bool active{false};
    bool allowEmpty{false};
    std::string title, label, hint;
    std::size_t maxLen{64};
    bool (*allowed)(char){nullptr};
    bool fresh{false};                                  // testo proposto ancora intatto (come selezionato)
    LineEditor ed{240};
    void open(std::string t, std::string l, std::string h, const std::string& initial, std::size_t max, bool empty, bool (*rule)(char)) {
        active = true; title = std::move(t); label = std::move(l); hint = std::move(h);
        maxLen = max; allowEmpty = empty; allowed = rule;
        ed.set(initial.size() > max ? initial.substr(0, max) : initial);
        fresh = !ed.empty();
    }
    const std::string& text() const noexcept { return ed.text(); }
    // 1: confermato (text()), -1: annullato, 0: ancora aperto
    int key(const KeyEvent& ev) {
        if (ev.is(Key::Exit) || ev.is(Key::AC)) { active = false; return -1; }
        if (ev.is(Key::Exe) || ev.is(Key::F1)) {
            if (ed.empty() && !allowEmpty) return 0;
            active = false;
            return 1;
        }
        if (fresh) {
            // il testo proposto (la ricerca precedente) si sostituisce scrivendo
            // o si cancella con DEL; le frecce lo tengono per modificarlo
            fresh = false;
            if (ev.is(Key::Del) || ev.is(Key::DelForward)) { ed.clear(); return 0; }
            if (ev.is(Key::Char) && !ev.ctrl) ed.clear();
        }
        if (ev.is(Key::Char) && !ev.ctrl && ((allowed && !allowed(ev.ch)) || ed.text().size() >= maxLen)) return 0;
        (void)ed.key(ev);
        return 0;
    }
    void draw(gfx::Canvas& c) const {
        if (!active) return;
        const gfx::Rect box{20, 70, ui::ScreenW - 40, 70};
        ui::panel(c, box, Bg, Ink);
        ui::text(c, box.x + 8, box.y + 5, title.c_str(), Accent, font::Face::Small);
        ui::text(c, box.x + 8, box.y + 26, label.c_str(), Ink);
        const int lx = box.x + 16 + static_cast<int>(label.size()) * 10;
        const int fw = box.x + box.w - 8 - lx;
        if (fresh) c.rect(lx - 1, box.y + 26, std::min(fw, static_cast<int>(ed.text().size()) * font::advance(font::Face::Medium) + 2), 16, Highlight, true);
        ed.draw(c, lx, box.y + 26, fw, Ink, true);
        ui::text(c, box.x + 8, box.y + 50, hint.c_str(), Muted, font::Face::Small);
    }
};
// Conferma del piano d'installazione su piu' righe (la ConfirmBox condivisa,
// congelata con il Pico 2 W, ha una riga sola): una riga per libreria.
struct PlanBox {
    bool active{false};
    bool warn{false};                                   // versione piu' vecchia
    std::string title;
    std::vector<std::string> lines;
    // 1: si', 0: no, -1: ancora aperta
    int key(const KeyEvent& ev) {
        if (ev.is(Key::F1) || ev.is(Key::Exe)) { active = false; return 1; }
        if (ev.is(Key::F6) || ev.is(Key::Exit) || ev.is(Key::AC)) { active = false; return 0; }
        return -1;
    }
    void draw(gfx::Canvas& c) const {
        if (!active) return;
        const int rows = static_cast<int>(std::min<std::size_t>(lines.size(), 6));
        const gfx::Rect box{16, 80, ui::ScreenW - 32, 50 + rows * 18};
        ui::panel(c, box, Bg, warn ? Error : Warn);
        ui::text(c, box.x + 8, box.y + 6, title.c_str(), warn ? Error : Accent, font::Face::Small);
        for (int i = 0; i < rows; ++i) ui::textFit(c, box.x + 8, box.y + 24 + i * 18, lines[static_cast<std::size_t>(i)], box.w - 16, Ink);
        ui::text(c, box.x + 8, box.y + box.h - 20, "F1/EXE: S\xC3\xAC   F6/EXIT: No", Muted, font::Face::Small);
    }
};
bool printable(char c) { return c >= 32 && c < 127; }
bool digit(char c) { return c >= '0' && c <= '9'; }
bool passChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.'; }
// Byte di un carattere UTF-8 dal primo (l'editor disegna per caratteri, il cursore e' in byte).
std::size_t u8len(unsigned char c) noexcept { return c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1; }
std::size_t glyphCol(const std::string& s, std::size_t bytes) {
    std::size_t g = 0;
    for (std::size_t k = 0; k < bytes && k < s.size(); k += u8len(static_cast<unsigned char>(s[k]))) ++g;
    return g;
}

// ED-11: CHAR, griglia dei simboli (frecce ed EXE inseriscono, EXIT chiude).
struct CharGrid {
    static constexpr int Cols = 10;
    bool active{false};
    int sel{0};
    static const std::vector<std::string>& symbols() {
        static const std::vector<std::string> s = {
            "{", "}", "[", "]", "(", ")", "<", ">", "&", "|", "^", "~", "!", "?", ":", ";", "#", "\\", "\"", "'",
            "%", "=", "+", "-", "*", "/", "_", "@", "$", "`",
            "\xCF\x80", "\xCE\xB8", "\xE2\x89\xA4", "\xE2\x89\xA5", "\xE2\x89\xA0", "\xC2\xB0", "\xC2\xB1", "\xC3\x97", "\xC3\xB7", "\xE2\x88\x9A",
            "\xE2\x88\x9E", "\xCE\xA3", "\xCE\xB1", "\xCE\xB2", "\xCE\xBB", "\xCE\xBC", "\xC3\xA0", "\xC3\xA8", "\xC3\xA9", "\xC3\xAC", "\xC3\xB2", "\xC3\xB9",
        };
        return s;
    }
    void open() { active = true; sel = 0; }
    const std::string& current() const { return symbols()[static_cast<std::size_t>(sel)]; }
    // 1: scelto (current()), -1: chiusa, 0: ancora aperta
    int key(const KeyEvent& ev) {
        const int n = static_cast<int>(symbols().size());
        if (ev.is(Key::Exit) || ev.is(Key::AC)) { active = false; return -1; }
        if (ev.is(Key::Exe) || ev.is(Key::F1)) { active = false; return 1; }
        if (ev.is(Key::Left)) sel = (sel + n - 1) % n;
        else if (ev.is(Key::Right)) sel = (sel + 1) % n;
        else if (ev.is(Key::Up)) sel = sel >= Cols ? sel - Cols : std::min(n - 1, sel + ((n - 1 - sel) / Cols) * Cols);
        else if (ev.is(Key::Down)) sel = sel + Cols < n ? sel + Cols : sel % Cols;
        return 0;
    }
    void draw(gfx::Canvas& c) const {
        if (!active) return;
        const int n = static_cast<int>(symbols().size());
        const int rows = (n + Cols - 1) / Cols;
        const gfx::Rect box{16, 40, ui::ScreenW - 32, 40 + rows * 22};
        ui::panel(c, box, Bg, Ink);
        ui::text(c, box.x + 8, box.y + 5, "CHAR  (EXE inserisce, EXIT chiude)", Accent, font::Face::Small);
        const int cw = (box.w - 16) / Cols;
        for (int i = 0; i < n; ++i) {
            const int x = box.x + 8 + (i % Cols) * cw, y = box.y + 24 + (i / Cols) * 22;
            if (i == sel) c.rect(x, y, cw - 2, 20, Highlight, true);
            ui::textCenter(c, x + cw / 2 - 1, y + 2, symbols()[static_cast<std::size_t>(i)].c_str(), Ink);
        }
    }
};

// ED-11: MENU, costrutti del linguaggio e funzioni fx. '\x01' segna il punto
// da completare (il cursore); le righe dopo la prima prendono il rientro della
// riga del cursore.
struct Construct { const char* label; const char* text; };
const std::vector<Construct>& constructsFor(code::Lang l) {
    static const std::vector<Construct> c = {
        {"if", "if (\x01) {\n    \n}"}, {"if / else", "if (\x01) {\n    \n} else {\n    \n}"},
        {"for", "for (int i = 0; i < \x01; i++) {\n    \n}"}, {"while", "while (\x01) {\n    \n}"}, {"do / while", "do {\n    \n} while (\x01);"},
        {"switch", "switch (\x01) {\n    case 1:\n        break;\n    default:\n        break;\n}"},
        {"funzione", "int \x01(int x) {\n    return x;\n}"}, {"struct", "typedef struct {\n    double \x01;\n} Nome;"},
        {"main", "int main(void) {\n    \x01\n    return 0;\n}"}, {"stampa (printf)", "printf(\"%d\\n\", \x01);"}, {"lettura (scanf)", "scanf(\"%d\", &\x01);"},
    };
    static const std::vector<Construct> cpp = {
        {"if", "if (\x01) {\n    \n}"}, {"if / else", "if (\x01) {\n    \n} else {\n    \n}"},
        {"for", "for (int i = 0; i < \x01; ++i) {\n    \n}"}, {"while", "while (\x01) {\n    \n}"}, {"do / while", "do {\n    \n} while (\x01);"},
        {"switch", "switch (\x01) {\n    case 1:\n        break;\n    default:\n        break;\n}"},
        {"funzione", "int \x01(int x) {\n    return x;\n}"}, {"classe", "class \x01 {\npublic:\n    \nprivate:\n    \n};"},
        {"try / catch", "try {\n    \x01\n} catch (const std::exception& e) {\n    std::cout << e.what() << std::endl;\n}"},
        {"main", "int main() {\n    \x01\n    return 0;\n}"}, {"stampa (cout)", "std::cout << \x01 << std::endl;"}, {"lettura (cin)", "std::cin >> \x01;"},
    };
    static const std::vector<Construct> cs = {
        {"if", "if (\x01)\n{\n    \n}"}, {"if / else", "if (\x01)\n{\n    \n}\nelse\n{\n    \n}"},
        {"for", "for (int i = 0; i < \x01; i++)\n{\n    \n}"}, {"while", "while (\x01)\n{\n    \n}"}, {"do / while", "do\n{\n    \n} while (\x01);"},
        {"switch", "switch (\x01)\n{\n    case 1:\n        break;\n    default:\n        break;\n}"},
        {"funzione", "static int \x01(int x)\n{\n    return x;\n}"}, {"classe", "class \x01\n{\n}"},
        {"try / catch", "try\n{\n    \x01\n}\ncatch (Exception e)\n{\n    Console.WriteLine(e.Message);\n}"},
        {"Main", "static void Main()\n{\n    \x01\n}"}, {"stampa (WriteLine)", "Console.WriteLine(\x01);"}, {"lettura (ReadLine)", "string \x01 = Console.ReadLine();"},
    };
    static const std::vector<Construct> java = {
        {"if", "if (\x01) {\n    \n}"}, {"if / else", "if (\x01) {\n    \n} else {\n    \n}"},
        {"for", "for (int i = 0; i < \x01; i++) {\n    \n}"}, {"while", "while (\x01) {\n    \n}"}, {"do / while", "do {\n    \n} while (\x01);"},
        {"switch", "switch (\x01) {\n    case 1:\n        break;\n    default:\n        break;\n}"},
        {"metodo", "static int \x01(int x) {\n    return x;\n}"}, {"classe", "class \x01 {\n}"},
        {"try / catch", "try {\n    \x01\n} catch (Exception e) {\n    System.out.println(e.getMessage());\n}"},
        {"main", "public static void main(String[] args) {\n    \x01\n}"}, {"stampa (println)", "System.out.println(\x01);"},
        {"lettura (Scanner)", "Scanner in = new Scanner(System.in);\nint \x01 = in.nextInt();"},
    };
    static const std::vector<Construct> py = {
        {"if", "if \x01:\n    pass"}, {"if / else", "if \x01:\n    pass\nelse:\n    pass"}, {"for", "for i in range(\x01):\n    pass"},
        {"while", "while \x01:\n    pass"}, {"funzione", "def \x01(x):\n    return x"}, {"classe", "class \x01:\n    pass"},
        {"try / except", "try:\n    \x01\nexcept Exception as e:\n    print(e)"}, {"stampa", "print(\x01)"}, {"lettura", "\x01 = input()"},
    };
    switch (l) {
    case code::Lang::C: return c;
    case code::Lang::CSharp: return cs;
    case code::Lang::Java: return java;
    case code::Lang::Python: return py;
    default: return cpp;
    }
}
// Funzioni fx del menu: nome camelCase (C++ fx::, Java Fx.), C# in PascalCase, C fx_ minuscolo.
struct FxItem { const char* name; const char* args; };
constexpr FxItem kFxItems[] = {
    {"calc", "espressione"}, {"calcExact", "espressione"}, {"getVar", "lettera"}, {"setVar", "lettera, valore"}, {"getList", "lista, i"},
    {"setList", "lista, i, valore"}, {"listSize", "lista"}, {"getMat", "nome, riga, col"}, {"setMat", "nome, riga, col, valore"}, {"cls", ""},
    {"viewWindow", "xmin, xmax, xscl, ymin, ymax, yscl"}, {"plot", "x, y"}, {"line", "x1, y1, x2, y2"}, {"circle", "x, y, r"},
    {"text", "x, y, testo"}, {"graphY", "espressione"}, {"drawGraph", ""}, {"setColor", "colore"}, {"locate", "col, riga, valore"},
    {"clrText", ""}, {"getKey", ""}, {"waitKey", ""}, {"pause", ""}, {"getAns", ""}, {"stat1Var", "lista"}, {"normCD", "a, b, sigma, mu"},
    {"invNorm", "p, sigma, mu"}, {"tvmFV", "n, i, pv, pmt, p, c"},
#if FXAI_MODE_CAS
    {"cas", "comando"}, {"casValue", "comando"}, {"casNotes", ""},   // v1.34.0
#endif
};
std::string fxName(code::Lang l, const char* camel) {
    std::string n = camel;
    switch (l) {
    case code::Lang::C: {
        if (n == "calcExact") return "fx_calc_exact";
        if (n == "tvmFV") return "fx_tvm_fv";
#if FXAI_MODE_CAS
        if (n == "casValue") return "fx_cas_value";
        if (n == "casNotes") return "fx_cas_notes";
#endif
        for (char& ch : n) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return "fx_" + n;
    }
    case code::Lang::CSharp: n[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(n[0]))); return "Fx." + n;
    case code::Lang::Java: return "Fx." + n;
    default: return "fx::" + n;
    }
}
// ED-04: parentesi del testo fuori da stringhe, caratteri e commenti (con
// l'evidenziazione del linguaggio), abbinate con una pila; partner -1 = senza compagna.
struct Bracket { std::uint32_t line, col; std::int32_t partner; char ch; };
constexpr std::size_t MaxBrackets = 65536;              // oltre: niente rosso, MATCH sul testo semplice
bool scanBrackets(const TextEditor& e, code::Lang lang, std::vector<Bracket>& out) {
    out.clear();
    std::vector<std::int32_t> stack;
    int state = 0;
    for (std::size_t l = 0; l < e.lineCount(); ++l) {
        const std::string& s = e.line(l);
        const auto cls = progmode::highlightCode(s, static_cast<int>(lang), state);
        for (std::size_t k = 0; k < s.size(); ++k) {
            const char ch = s[k];
            if (ch != '(' && ch != ')' && ch != '[' && ch != ']' && ch != '{' && ch != '}') continue;
            if (cls[k] == progmode::Tok::Comment || cls[k] == progmode::Tok::String) continue;
            if (out.size() >= MaxBrackets) { out.clear(); return false; }
            out.push_back({static_cast<std::uint32_t>(l), static_cast<std::uint32_t>(k), -1, ch});
            const std::int32_t me = static_cast<std::int32_t>(out.size() - 1);
            if (ch == '(' || ch == '[' || ch == '{') { stack.push_back(me); continue; }
            const char open = ch == ')' ? '(' : ch == ']' ? '[' : '{';
            // la chiusa abbina l'aperta dello stesso tipo piu' vicina: le aperte sopra restano
            // senza compagna; senza un'aperta del suo tipo resta lei senza compagna
            for (std::size_t d = stack.size(); d-- > 0;) {
                if (out[static_cast<std::size_t>(stack[d])].ch != open) continue;
                out[static_cast<std::size_t>(stack[d])].partner = me;
                out.back().partner = stack[d];
                stack.resize(d);
                break;
            }
        }
    }
    return true;
}
} // namespace

struct ProgramApp::View {
    ModeShell shell;
    Screen screen{Files};
    Screen back{Files};                                 // da dove si e' arrivati (Run, Lib...)
    // ---- gestore dei file
    std::string dir;
    std::vector<code::Item> items;
    SelectList list;
    std::string status;                                 // "Inserire la scheda SD"...
    FileDialog dialog;
    TextPrompt prompt;                                  // Trova, Sostituisci, riga, password
    PlanBox planBox;                                    // conferma del piano d'installazione
    Ask ask{AskNone};
    std::string target;                                 // file o cartella dell'operazione
    std::vector<std::string> picks;                     // risultati di SEARCH, cartelle di COPY/MOVE
    int newKind{0};                                     // 0 file, 1 progetto, 2 cartella
    int migrateChoices{0};                              // voci del menu della migrazione
    code::Lang newLang{code::Lang::Cpp};
    std::string passOld;
    std::set<std::string> unlocked;                     // file protetti aperti con la password in questa sessione
    // ---- editor
    TextEditor editor{code::MaxEditBytes};
    std::string file;
    code::Lang lang{code::Lang::Cpp};
    bool modified{false};
    std::size_t first{0};
    int scroll{0};
    History history;
    std::string findText, replaceText;
    std::map<std::string, std::set<int>> breakpoints;  // percorso -> righe (1-based)
    // file grande: blocco aperto
    bool block{false};
    bool blockEndsNl{false};                            // il blocco sulla SD finisce con '\n'
    std::uint64_t blockOffset{0}, blockLength{0}, fileSize{0};
    std::size_t blockFirstLine{0};
    std::vector<std::pair<std::uint64_t, std::size_t>> blockStack;   // blocchi precedenti (offset, prima riga)
    // ---- esecuzione e debug
    std::unique_ptr<ConsoleHost> host;
    std::unique_ptr<code::ProjectSources> sources;
    std::unique_ptr<prog::Machine> machine;
    // v1.23.0 (E1): un salvataggio non riuscito per la microSD si riprova da solo
    // quando la scheda torna (tick, ogni secondo); il testo resta nell'editor.
    bool pendingSave{false};
    std::uint32_t lastSaveTry{0};
    step::Runner runner;
    LineEditor input{200};
    bool finished{false};
    bool debugging{false};
    std::string runStatus;
    std::string runFolder;                              // cartella del programma in esecuzione
    prog::Dialect runDialect{prog::Dialect::Cpp};
    std::string runName;                                // nome mostrato durante l'esecuzione
    std::map<std::string, std::vector<std::string>> runSources;   // file (relativo) -> righe, per il debug
    int errLine{0}, errColumn{0};
    std::string errFile;                                // percorso completo del file con l'errore
    // ---- variabili (debug)
    std::vector<prog::VarInfo> vars;
    SelectList varList;
    std::vector<std::pair<std::string, std::uint32_t>> varPath;   // espansioni aperte
    // ---- librerie
    std::vector<libs::Installed> libsInstalled;
    SelectList libList;
    std::vector<libs::IndexEntry> index;
    bool indexLoaded{false};
    std::string indexSource;                            // "rete" o "SD"
    std::string libStatus;
    std::vector<libs::PlanStep> plan;
    std::unique_ptr<libs::FolderSource> folderSource;
    std::unique_ptr<net::HttpsSource> httpsSource;
    std::unique_ptr<libs::Installer> installer;
    std::string pendingLib;                             // libreria scelta per INST/UPD
    bool fetchingIndex{false};
    std::string indexText;
    ResultList info;
    // ---- SET UP
    Form setup;
    // ---- v1.21.0
    int newTemplate{0};                                 // PM-05: modello scelto a NEW
    int pendingLine{0}, pendingCol{0};                  // posizione da riaprire dopo la password (RECENT)
    std::string newName;                                // nome scelto (poi la password)
    bool unnamed{false};                                // PM-15/SD-02: file senza nome (senza SD)
    std::uint32_t textRev{0};                           // versione del testo dell'editor
    std::vector<Bracket> brackets;                      // ED-04: parentesi del testo (per versione)
    std::uint32_t bracketsRev{~0u};
    bool bracketsOk{false};
    bool replacing{false};                              // ED-06: sostituzione una per volta
    int replaced{0};
    std::size_t replLine{0}, replCol{0};                // occorrenza evidenziata
    CharGrid chars;                                     // ED-11
    std::size_t frame{0};                               // DB-05: cornice scelta (0 = in cima)
    std::vector<prog::FrameInfo> calls;
    SelectList callList;
};

ProgramApp::ProgramApp() = default;
ProgramApp::~ProgramApp() = default;

namespace {
using V = ProgramApp::View;
files::FileSystem* sd(Context& ctx) { return ctx.platform.files(); }
// SD-03: la scrittura rifiutata da una SD protetta ha un messaggio suo (scrittura di controllo)
[[noreturn]] void storeError(Context& ctx, files::Status st, const std::string& what = {}) {
    throw MathError((what.empty() ? std::string() : what + ": ") + code::message(st, sd(ctx)));
}
code::Store store(Context& ctx) { return code::Store(sd(ctx)); }

// ================================================================ gestore dei file
void refresh(Context& ctx, V& v) {
    v.items.clear();
    v.list.items.clear();
    v.status.clear();
    code::Store st = store(ctx);
    const files::Status rs = st.ready();
    if (rs != files::Status::Ok) { v.status = code::message(rs); return; }
    if (v.dir.empty() || v.dir.rfind(code::CodeRoot, 0) != 0 || !st.isFolder(v.dir)) v.dir = code::CodeRoot;
    const files::Status ls = st.list(v.dir, v.items, static_cast<code::SortBy>(ctx.ws.program.sort));
    if (ls != files::Status::Ok) { v.status = code::message(ls); return; }
    for (const code::Item& it : v.items) {
        std::string row = it.dir ? "[" + it.name + "]" : it.name;
        if (it.locked) row += "*";                       // PM-01: come la fx-CG50, '*' dopo il nome dei file protetti
        if (!it.dir) {
            char sz[24];
            if (it.size < 10240) std::snprintf(sz, sizeof sz, "  %u B", static_cast<unsigned>(it.size));
            else std::snprintf(sz, sizeof sz, "  %u KB", static_cast<unsigned>(it.size / 1024));
            row += sz;
        }
        v.list.items.push_back(row);
    }
    v.list.clampSelection();
    ctx.ws.program.folder = v.dir;
}
void selectName(V& v, const std::string& name) {
    for (std::size_t i = 0; i < v.items.size(); ++i) if (v.items[i].name == name) v.list.selected = static_cast<int>(i);
}
const code::Item* selectedItem(V& v) {
    if (v.items.empty()) return nullptr;
    return &v.items[static_cast<std::size_t>(std::clamp(v.list.selected, 0, static_cast<int>(v.items.size()) - 1))];
}
std::string selectedPath(V& v) {
    const code::Item* it = selectedItem(v);
    if (!it) throw MathError(v.status.empty() ? "nessun file qui (F3 NEW)" : v.status);
    return v.dir + "/" + it->name;
}
void toFiles(Context& ctx, V& v) {
    v.screen = Files;
    v.shell.fkeys.set(&kFileMenu);
    refresh(ctx, v);
}
std::vector<std::string> foldersUnder(code::Store& st, const std::string& root) {
    std::vector<std::string> out{root};
    for (std::size_t i = 0; i < out.size() && out.size() < 200; ++i) {
        std::vector<code::Item> items;
        if (st.list(out[i], items) != files::Status::Ok) continue;
        for (const code::Item& it : items) if (it.dir) out.push_back(out[i] + "/" + it.name);
    }
    std::sort(out.begin(), out.end());
    return out;
}
void nameRule(FileDialog& d, std::size_t maxLen) {
    d.setNameRule([](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.'; }, [](char c) { return c; }, maxLen);
    d.setExisting({});
    d.setExtension("");
}

// PM-05: NEW > File o Progetto > modello > nome > password; la cartella chiede solo il nome.
void askNewName(V& v) {
    v.ask = AskNewName;
    v.dialog.openName(v.newKind == 0 ? "Nome del file" : v.newKind == 1 ? "Nome del progetto" : "Nome della cartella", "");
    nameRule(v.dialog, 32);
}
void askTemplate(V& v) {
    v.newTemplate = 0;
    if (v.newKind == 2 || code::templateCount(v.newLang) <= 1) { askNewName(v); return; }
    std::vector<std::string> names;
    for (int i = 0; i < code::templateCount(v.newLang); ++i) names.push_back(code::templateName(i));
    v.shell.showMenu("Modello", names, MenuTemplate);
}
// PM-13: posizione del file nei recenti (riga e colonna; un file a blocchi si riapre dal primo blocco)
void rememberPos(Context& ctx, V& v) {
    if (v.file.empty() || v.unnamed) return;
    const std::uint32_t line = v.block ? 0u : static_cast<std::uint32_t>(v.editor.cursorLine());
    const std::uint32_t col = v.block ? 0u : static_cast<std::uint32_t>(v.editor.cursorColumn());
    progmode::addRecent(ctx.ws.program, v.file, line, col);
    ctx.ws.program.cursorLine = line;
    ctx.ws.program.cursorColumn = col;
    ctx.markDirty();
}
// Un file in cima ai recenti senza perdere la posizione salvata (RUN dall'elenco).
void touchRecent(Context& ctx, const std::string& path) {
    progmode::State& s = ctx.ws.program;
    std::pair<std::uint32_t, std::uint32_t> pos{0, 0};
    for (std::size_t i = 0; i < s.recent.size(); ++i)
        if (s.recent[i] == path && i < s.recentPos.size()) pos = s.recentPos[i];
    progmode::addRecent(s, path, pos.first, pos.second);
    ctx.markDirty();
}
// File principale di un progetto nuovo (la password di NEW protegge questo).
std::string projectMain(code::Lang l, const std::string& dir) {
    switch (l) {
    case code::Lang::CSharp: return dir + "/Program.cs";
    case code::Lang::Java: return dir + "/Main.java";
    default: return dir + "/main" + std::string(code::extensionOf(l));
    }
}
code::Lang setupLang(const Context& ctx) {
    const int d = ctx.ws.program.newDialect;
    return d >= 0 && d < 4 ? static_cast<code::Lang>(d) : code::Lang::Cpp;
}

// ================================================================ editor
void ensureVisible(V& v) {
    const std::size_t cl = v.editor.cursorLine();
    if (cl < v.first) v.first = cl;
    if (cl >= v.first + EditorRows) v.first = cl - EditorRows + 1;
}
void toEdit(Context& ctx, V& v) {
    (void)ctx;
    v.editor.setWrap(false);
    v.editor.setVisibleRows(EditorRows);
    v.screen = Edit;
    v.shell.fkeys.set(&kEditMenu);
    ensureVisible(v);
}
void loadBlock(Context& ctx, V& v, std::uint64_t offset, std::size_t firstLine) {
    code::Store st = store(ctx);
    std::string text;
    std::uint64_t total = 0;
    const files::Status rs = st.readBlock(v.file, offset, BlockBytes + 4096, text, &total);
    if (rs != files::Status::Ok) storeError(ctx, rs, "lettura del blocco");
    // il blocco finisce a fine riga
    std::uint64_t len = text.size();
    if (offset + len < total) {
        const std::size_t nl = text.rfind('\n', BlockBytes);
        if (nl == std::string::npos) throw MathError("Memory ERROR: riga troppo lunga per l'editor");
        text.resize(nl + 1);
        len = nl + 1;
    }
    std::string shown = text;
    v.blockEndsNl = !shown.empty() && shown.back() == '\n';
    if (v.blockEndsNl) shown.pop_back();
    if (!v.editor.setText(shown)) throw MathError("Memory ERROR: blocco troppo grande");
    v.block = true;
    v.blockOffset = offset;
    v.blockLength = len;
    v.fileSize = total;
    v.blockFirstLine = firstLine;
    v.modified = false;
    v.first = 0;
    v.history.clear();
    ++v.textRev;
}
std::string blockText(V& v) {
    // il blocco torna com'era: con l'a capo finale se l'aveva (sempre, tranne l'ultimo
    // blocco di un file che non finisce con un a capo)
    std::string t = v.editor.text();
    if (v.blockEndsNl) t += "\n";
    return t;
}
void saveFile(Context& ctx, V& v) {
    if (v.file.empty()) return;
    code::Store st = store(ctx);
    files::Status rs;
    if (v.block) {
        const std::string t = blockText(v);
        rs = st.spliceBlock(v.file, v.blockOffset, v.blockLength, t);
        if (rs == files::Status::Ok) { v.fileSize = v.fileSize - v.blockLength + t.size(); v.blockLength = t.size(); }
    } else rs = st.writeText(v.file, v.editor.text());
    if (rs != files::Status::Ok) {
        // v1.23.0 (E1): il testo resta nell'editor e si salva quando la microSD torna
        if (rs == files::Status::NoCard || rs == files::Status::IoError) v.pendingSave = true;
        storeError(ctx, rs, "non salvato");      // il file sulla SD resta quello di prima (scrittura atomica)
    }
    v.modified = false;
    v.pendingSave = false;
}
void openEditor(Context& ctx, V& v, const std::string& path, int line = 0, int column = 0) {
    code::Store st = store(ctx);
    // fx-CG50 8-5: il salto all'errore non apre un file protetto (si apre con EDIT e la password)
    if (!v.unlocked.count(path) && st.locked(path)) throw MathError("file protetto da password: aprirlo con EDIT");
    std::uint64_t size = 0;
    const files::Status ss = st.fileSize(path, size);
    if (ss != files::Status::Ok) storeError(ctx, ss, baseName(path));
    if (size > code::MaxFileBytes) throw MathError("Memory ERROR: il file supera " + std::to_string(code::MaxFileBytes / (1024 * 1024)) + " MB (limite dell'editor)");
    if (v.screen == Edit && !v.file.empty() && v.file != path) rememberPos(ctx, v);   // PM-13: il file lasciato
    v.file = path;
    v.unnamed = false;
    v.replacing = false;
    ++v.textRev;
    if (!code::langOfFile(path, v.lang)) v.lang = code::Lang::Cpp;
    v.block = false;
    v.blockStack.clear();
    v.blockOffset = v.blockLength = 0;                  // niente resti del file grande aperto prima
    v.blockFirstLine = 0;
    v.blockEndsNl = false;
    v.fileSize = size;
    v.history.clear();
    v.first = 0;
    v.scroll = 0;
    if (size > code::MaxEditBytes) {
        loadBlock(ctx, v, 0, 0);
        ctx.toast("File grande: aperto a blocchi di " + std::to_string(BlockBytes / 1024) + " KB");
    } else {
        std::string text;
        const files::Status rs = st.readText(path, text);
        if (rs != files::Status::Ok) storeError(ctx, rs, baseName(path));
        if (!v.editor.setText(text)) throw MathError("Memory ERROR: file troppo grande per l'editor");
    }
    v.modified = false;
    v.editor.moveTo(static_cast<std::size_t>(std::max(0, line - 1)), static_cast<std::size_t>(std::max(0, column - 1)));
    progmode::addRecent(ctx.ws.program, path, static_cast<std::uint32_t>(v.editor.cursorLine()), static_cast<std::uint32_t>(v.editor.cursorColumn()));
    ctx.ws.program.lastFile = path;
    ctx.markDirty();
    toEdit(ctx, v);
}
void editFile(Context& ctx, V& v, const std::string& path, int line = 0, int column = 0) {
    code::Store st = store(ctx);
    if (st.locked(path)) {                              // fx-CG50: la password a ogni EDIT
        v.target = path;
        v.pendingLine = line;                           // riga e colonna da riaprire dopo la password (RECENT)
        v.pendingCol = column;
        v.ask = AskEditPass;
        v.prompt.open("Password di " + baseName(path), "Password:", "EXE apre il file, EXIT annulla", "", 8, false, passChar);
        return;
    }
    openEditor(ctx, v, path, line, column);
}
// PM-15/SD-02: senza SD, NEW apre un file senza nome nel linguaggio di SET UP (modello Ciao):
// si modifica ed esegue; SAVE chiede la SD, poi il nome (in CODE/<LING>).
void openUnnamed(Context& ctx, V& v) {
    if (v.screen == Edit && !v.file.empty()) rememberPos(ctx, v);
    v.lang = setupLang(ctx);
    v.file.clear();
    v.unnamed = true;
    v.block = false;
    v.blockStack.clear();
    v.blockOffset = v.blockLength = v.fileSize = 0;
    v.blockFirstLine = 0;
    v.blockEndsNl = false;
    v.history.clear();
    v.first = 0;
    v.scroll = 0;
    v.replacing = false;
    (void)v.editor.setText(code::Store::templateFor(v.lang, "Programma", false, 0));
    v.editor.moveTo(0, 0);
    v.modified = false;
    ++v.textRev;
    toEdit(ctx, v);
}
// Parentesi corrispondente a quella sotto (o prima del) cursore.
bool matchBracket(const TextEditor& e, std::size_t& l0, std::size_t& c0, std::size_t& l1, std::size_t& c1) {
    const std::string& line = e.line(e.cursorLine());
    std::size_t col = e.cursorColumn();
    auto isB = [](char c) { return c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}'; };
    if (col >= line.size() || !isB(line[col])) { if (col > 0 && col - 1 < line.size() && isB(line[col - 1])) --col; else return false; }
    const char ch = line[col];
    const char open = ch == ')' ? '(' : ch == ']' ? '[' : ch == '}' ? '{' : ch;
    const char close = open == '(' ? ')' : open == '[' ? ']' : '}';
    const bool forward = ch == open;
    int depth = 0;
    std::size_t L = e.cursorLine();
    long C = static_cast<long>(col);
    for (std::size_t steps = 0; steps < 200000; ++steps) {
        const std::string& s = e.line(L);
        if (C >= 0 && static_cast<std::size_t>(C) < s.size()) {
            const char x = s[static_cast<std::size_t>(C)];
            if (x == open) depth += forward ? 1 : -1;
            else if (x == close) depth += forward ? -1 : 1;
            if (depth == 0) { l0 = e.cursorLine(); c0 = col; l1 = L; c1 = static_cast<std::size_t>(C); return true; }
        }
        if (forward) {
            ++C;
            if (C >= static_cast<long>(s.size())) { if (L + 1 >= e.lineCount()) return false; ++L; C = 0; if (e.line(L).empty()) C = -1; }
        } else {
            --C;
            if (C < 0) { if (L == 0) return false; --L; C = static_cast<long>(e.line(L).size()) - 1; }
        }
        if (C < 0 && forward) C = 0;
    }
    return false;
}
// Rientro automatico: quello della riga, piu' uno dopo '{' o ':' (Python).
std::string indentFor(const V& v) {
    const std::string& line = v.editor.line(v.editor.cursorLine());
    std::string ind;
    for (char c : line) { if (c == ' ' || c == '\t') ind += c; else break; }
    std::string head = line.substr(0, v.editor.cursorColumn());
    while (!head.empty() && head.back() == ' ') head.pop_back();
    if (!head.empty() && (head.back() == '{' || (v.lang == code::Lang::Python && head.back() == ':'))) ind += "    ";
    return ind;
}
// ED-06: ricerca con o senza maiuscole (SET UP "Ricerca"); le lettere non ASCII si confrontano come sono.
std::size_t findCase(const std::string& hay, const std::string& needle, std::size_t from, bool cs) {
    if (cs) return hay.find(needle, from);
    if (needle.empty() || hay.size() < needle.size()) return std::string::npos;
    auto low = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
    for (std::size_t p = from; p + needle.size() <= hay.size(); ++p) {
        std::size_t k = 0;
        while (k < needle.size() && low(hay[p + k]) == low(needle[k])) ++k;
        if (k == needle.size()) return p;
    }
    return std::string::npos;
}
// FIND: dopo il cursore nella sua riga, poi le righe seguenti e da capo (come TextEditor::find).
bool findText(V& v, const std::string& what, bool cs) {
    if (what.empty()) return false;
    TextEditor& e = v.editor;
    const std::size_t n = e.lineCount(), l0 = e.cursorLine();
    const std::string& cur = e.line(l0);
    if (e.cursorColumn() < cur.size()) {
        const std::size_t hit = findCase(cur, what, e.cursorColumn() + u8len(static_cast<unsigned char>(cur[e.cursorColumn()])), cs);
        if (hit != std::string::npos) { e.moveTo(l0, hit); return true; }
    }
    for (std::size_t k = 1; k <= n; ++k) {
        const std::size_t li = (l0 + k) % n;
        const std::size_t hit = findCase(e.line(li), what, 0, cs);
        if (hit != std::string::npos) { e.moveTo(li, hit); return true; }
    }
    return false;
}
// Occorrenza da (line, col) in avanti, senza ricominciare da capo.
bool findForward(const TextEditor& e, const std::string& what, bool cs, std::size_t& line, std::size_t& col) {
    if (what.empty()) return false;
    for (std::size_t l = line; l < e.lineCount(); ++l) {
        const std::size_t hit = findCase(e.line(l), what, l == line ? col : 0, cs);
        if (hit != std::string::npos) { line = l; col = hit; return true; }
    }
    return false;
}
// Sostituisce `bytes` byte da (line, col) con `with` (il resto del testo non si tocca).
void replaceAt(V& v, std::size_t line, std::size_t col, std::size_t bytes, const std::string& with) {
    TextEditor& e = v.editor;
    e.moveTo(line, col);
    const std::size_t target = e.line(line).size() - bytes;
    while (e.line(line).size() > target && e.cursorColumn() < e.line(line).size()) e.deleteForward();
    if (!with.empty() && !e.insert(with)) throw MathError("Memory ERROR: testo troppo grande");
    ++v.textRev;
    v.modified = true;
}
int replaceAll(V& v, const std::string& what, const std::string& with, bool cs) {
    if (what.empty()) return 0;
    std::string t = v.editor.text();
    int n = 0;
    std::size_t p = 0;
    while ((p = findCase(t, what, p, cs)) != std::string::npos) { t.replace(p, what.size(), with); p += with.size(); ++n; }
    if (n > 0) {
        v.history.push(v.editor, false);
        const std::size_t l = v.editor.cursorLine(), c = v.editor.cursorColumn();
        if (!v.editor.setText(t)) throw MathError("Memory ERROR: testo troppo grande");
        v.editor.moveTo(l, c);
        v.modified = true;
        ++v.textRev;
    }
    return n;
}
// ED-06 uno per volta: la prossima occorrenza dal punto (replLine, replCol); false alla fine.
bool replaceNext(Context& ctx, V& v) {
    std::size_t l = v.replLine, c = v.replCol;
    if (!findForward(v.editor, v.findText, ctx.ws.program.caseSensitive, l, c)) return false;
    v.replLine = l;
    v.replCol = c;
    v.editor.moveTo(l, c);
    return true;
}
// ED-04: parentesi del testo, ricalcolate una volta per versione del testo.
const std::vector<Bracket>* bracketsOf(V& v) {
    if (v.bracketsRev != v.textRev) {
        v.bracketsOk = scanBrackets(v.editor, v.lang, v.brackets);
        v.bracketsRev = v.textRev;
    }
    return v.bracketsOk ? &v.brackets : nullptr;
}
// Parentesi sotto (o prima del) cursore e la sua compagna: 1 trovata, 0 nessuna parentesi, -1 senza compagna.
int bracketPartner(V& v, std::size_t& l0, std::size_t& c0, std::size_t& l1, std::size_t& c1) {
    const std::vector<Bracket>* b = bracketsOf(v);
    if (!b) return matchBracket(v.editor, l0, c0, l1, c1) ? 1 : 0;
    const std::size_t line = v.editor.cursorLine(), col = v.editor.cursorColumn();
    auto at = [&](std::size_t c) -> const Bracket* {
        const auto it = std::lower_bound(b->begin(), b->end(), std::make_pair(line, c),
                                         [](const Bracket& x, const std::pair<std::size_t, std::size_t>& k) { return std::make_pair<std::size_t, std::size_t>(x.line, x.col) < k; });
        return it != b->end() && it->line == line && it->col == c ? &*it : nullptr;
    };
    const Bracket* hit = at(col);
    if (!hit && col > 0) hit = at(col - 1);
    if (!hit) return 0;
    l0 = hit->line;
    c0 = hit->col;
    if (hit->partner < 0) return -1;
    const Bracket& p = (*b)[static_cast<std::size_t>(hit->partner)];
    l1 = p.line;
    c1 = p.col;
    return 1;
}
// ED-11: testo di MENU al cursore con il rientro della riga; il cursore va su '\x01'.
void insertSnippet(V& v, const std::string& snippet) {
    const std::string& line = v.editor.line(v.editor.cursorLine());
    std::string ind;
    for (char c : line) { if (c == ' ' || c == '\t') ind += c; else break; }
    std::string text;
    std::size_t l = 0, col = 0, mLine = 0, mCol = 0;
    bool mark = false;
    for (char c : snippet) {
        if (c == '\x01') { mLine = l; mCol = col; mark = true; continue; }
        if (c == '\n') { text += '\n'; text += ind; ++l; col = ind.size(); continue; }
        text += c;
        ++col;
    }
    v.history.push(v.editor, false);
    const std::size_t baseLine = v.editor.cursorLine(), baseCol = v.editor.cursorColumn();
    if (!v.editor.insert(text)) throw MathError("Memory ERROR: file al limite dell'editor");
    if (mark) v.editor.moveTo(baseLine + mLine, mLine == 0 ? baseCol + mCol : mCol);
    v.modified = true;
    ++v.textRev;
}
// SAVE dell'editor; PM-15: il file senza nome chiede la SD, poi il nome (come SAV-AS) in CODE/<LING>.
void saveCommand(Context& ctx, V& v) {
    if (v.unnamed) {
        code::Store st = store(ctx);
        const files::Status rs = st.ready();
        if (rs != files::Status::Ok) storeError(ctx, rs);
        v.ask = AskSaveAs;
        v.dialog.openName("Salva in " + shortPath(code::rootOf(v.lang)), "Programma");
        nameRule(v.dialog, 40);
        return;
    }
    saveFile(ctx, v);
    ctx.toast("Salvato " + baseName(v.file));
}
void blockMove(Context& ctx, V& v, bool next) {
    if (!v.block) return;
    if (v.modified) saveFile(ctx, v);
    if (next) {
        if (v.blockOffset + v.blockLength >= v.fileSize) { ctx.toast("Fine del file"); return; }
        v.blockStack.emplace_back(v.blockOffset, v.blockFirstLine);
        const std::size_t lines = v.editor.lineCount();
        loadBlock(ctx, v, v.blockOffset + v.blockLength, v.blockFirstLine + lines);
        v.editor.moveTo(0, 0);
    } else {
        if (v.blockStack.empty()) { ctx.toast("Inizio del file"); return; }
        const auto [off, firstLine] = v.blockStack.back();
        v.blockStack.pop_back();
        loadBlock(ctx, v, off, firstLine);
        v.editor.moveTo(v.editor.lineCount() - 1, 0);
    }
    ensureVisible(v);
}

// ================================================================ esecuzione
void leaveRun(V& v) {
    v.runner.reset();
    v.machine.reset();
    v.sources.reset();
}
std::string projectFor(code::Store& st, const std::string& path) {
    // un file nella cartella di un progetto: si esegue tutto il progetto; v1.21.0: anche da una
    // sottocartella (i pacchetti di Java), il progetto e' la cartella di primo livello in CODE/<LING>
    code::Lang l;
    if (langOfPath(path, l)) {
        const std::string root = code::rootOf(l) + "/";
        if (path.size() > root.size() && path.compare(0, root.size(), root) == 0) {
            const std::size_t slash = path.find('/', root.size());
            if (slash != std::string::npos) return path.substr(0, slash);
            return path;                                // un file (o una cartella) di primo livello
        }
    }
    if (st.isFolder(path)) return path;
    const std::string parent = parentOf(path);
    if (!isLangRoot(parent) && parent.rfind(code::CodeRoot, 0) == 0 && parent.size() > std::string(code::CodeRoot).size()) return parent;
    return path;
}
// Percorso completo del file di un errore (vuoto: il file senza nome).
std::string errorPath(const V& v, const std::string& file) {
    if (v.unnamed) return {};
    return file.empty() ? v.file : (v.runFolder.empty() ? file : v.runFolder + "/" + file);
}
void failCompile(Context& ctx, V& v, const prog::Error& e) {
    v.errLine = e.line;
    v.errColumn = e.column;
    v.errFile = errorPath(v, e.file);
    std::string where = (e.file.empty() ? std::string() : e.file + ", ") + "riga " + std::to_string(e.line) + ", colonna " + std::to_string(e.column);
    // il cursore va sull'errore (manuale 8-6), anche in un altro file del progetto
    try {
        if (v.unnamed) {
            if (e.line > 0) v.editor.moveTo(static_cast<std::size_t>(e.line - 1), static_cast<std::size_t>(std::max(0, e.column - 1)));
            toEdit(ctx, v);
        } else if (!v.errFile.empty() && v.errFile != v.file && store(ctx).exists(v.errFile)) {
            if (v.modified && !v.file.empty()) saveFile(ctx, v);
            openEditor(ctx, v, v.errFile, e.line, e.column);
        } else if (!v.file.empty() && (v.errFile == v.file || v.errFile.empty())) {
            if (e.line > 0) v.editor.moveTo(static_cast<std::size_t>(e.line - 1), static_cast<std::size_t>(std::max(0, e.column - 1)));
            toEdit(ctx, v);
        }
    } catch (...) {
    }
    throw MathError(std::string(e.what()) + " (" + where + ")");
}
void startRun(Context& ctx, V& v, const std::string& path, bool debug) {
    leaveRun(v);
    v.errLine = v.errColumn = 0;
    v.errFile.clear();
    v.frame = 0;
    code::Store st = store(ctx);
    prog::Project project;
    std::string folder, err;
    const bool unnamed = path.empty() && v.unnamed;
    if (unnamed) {
        // PM-15/SD-02: il file senza nome si esegue dal testo dell'editor (senza SD: niente file ne' librerie)
        if (v.lang == code::Lang::Python) throw MathError("i programmi Python si eseguono nella modalita' Python (CODE/PY)");
        project.dialect = code::dialectOf(v.lang);
        project.files.push_back({std::string("Programma") + code::extensionOf(v.lang), v.editor.text(), -1});
        project.entry = project.files.back().path;
        folder = code::rootOf(v.lang);                  // con la SD i file del programma vanno in CODE/<LING>
    } else {
        const files::Status rs = st.ready();
        if (rs != files::Status::Ok) storeError(ctx, rs);
        code::Lang l;
        const std::string what = projectFor(st, path);
        if (!st.isFolder(what) && code::langOfFile(what, l)) {
            if (l == code::Lang::Python) throw MathError("i programmi Python si eseguono nella modalita' Python (CODE/PY)");
        }
        const std::string edited = v.screen == Edit && !v.block ? v.file : std::string();
        const std::string editedText = edited.empty() ? std::string() : v.editor.text();
        if (!code::loadProject(st, what, project, v.sources, folder, err, edited, edited.empty() ? nullptr : &editedText)) throw MathError(err);
    }
    v.runFolder = folder;
    v.runDialect = project.dialect;
    v.runName = unnamed ? std::string() : baseName(projectFor(st, path));   // il programma (o il progetto) eseguito
    std::shared_ptr<const prog::Program> program;
    try {
        program = prog::compile(project);
    } catch (const prog::Error& e) {
        failCompile(ctx, v, e);
    }
    v.runSources.clear();
    for (const prog::SourceFile& sf : project.files) {
        std::vector<std::string> lines(1);
        for (char c : sf.text) { if (c == '\n') lines.emplace_back(); else lines.back() += c; }
        v.runSources[sf.path] = std::move(lines);
    }
    v.host = std::make_unique<ConsoleHost>(ctx.ws, ctx.platform);
    v.host->fs = sd(ctx);
    v.host->folder = folder;
    const prog::Limits limits = prog::defaultLimits(mem::available(mem::Pool::PSRAM_BOARD));
    v.machine = std::make_unique<prog::Machine>(program, *v.host, limits);
    v.debugging = debug;
    if (debug) {
        v.machine->setDebug(true);
        std::vector<std::pair<std::string, int>> bps;
        if (unnamed) for (int ln : v.breakpoints[std::string()]) bps.emplace_back(project.entry, ln);
        else
            for (const auto& [file, lines] : v.breakpoints) {
                if (file.size() <= folder.size() || file.compare(0, folder.size() + 1, folder + "/") != 0) continue;
                for (int ln : lines) bps.emplace_back(file.substr(folder.size() + 1), ln);
            }
        v.machine->setBreakpoints(bps);
    }
    v.runner.start(*v.machine, step::Runner::Config{2000, 25});
    v.finished = false;
    v.runStatus = std::string(debug ? "Debug" : "Esecuzione") + " (" + prog::dialectName(project.dialect) + ")";
    v.input.clear();
    if (v.screen != Run) v.back = v.screen == Edit ? Edit : Files;
    v.screen = Run;
    v.shell.fkeys.set(debug ? &kDebugMenu : &kRunMenu);
    if (!unnamed) {
        touchRecent(ctx, path);                         // PM-13: la posizione salvata resta
        ctx.ws.program.lastFile = path;
    }
    ctx.markDirty();
}
void refreshVars(V& v) {
    v.vars.clear();
    v.varList.items.clear();
    if (!v.machine) return;
    if (v.varPath.empty()) v.vars = v.machine->variables(v.frame);   // DB-05: la cornice scelta in CALLS
    else v.vars = v.machine->children(v.varPath.back().second);
    for (const prog::VarInfo& vi : v.vars) v.varList.items.push_back((vi.expandable ? "+ " : "  ") + vi.name + " = " + vi.value);
    v.varList.clampSelection();
}

// ================================================================ librerie
std::string libLang(const V& v) {
    code::Lang l;
    if (langOfPath(v.dir, l)) return code::libLanguage(l);
    return {};
}
void refreshLibs(Context& ctx, V& v) {
    v.libsInstalled.clear();
    v.libList.items.clear();
    files::FileSystem* fs = sd(ctx);
    if (!fs || fs->status() != files::Status::Ok) { v.libStatus = code::message(files::Status::NoCard); return; }
    std::string note;
    (void)libs::recoverInstall(*fs, note);
    v.libsInstalled = libs::listInstalled(*fs, libLang(v));
    for (const libs::Installed& l : v.libsInstalled)
        v.libList.items.push_back(l.manifest.name + " " + (l.manifestOk ? l.manifest.version.text() : std::string("?")) + "  [" + l.manifest.language + "]" +
                                  (l.manifestOk ? "" : "  (manifest non valido)"));
    v.libList.clampSelection();
}
void toLib(Context& ctx, V& v) {
    v.screen = Lib;
    v.shell.fkeys.set(&kLibMenu);
    v.libStatus.clear();
    refreshLibs(ctx, v);
}
const libs::Installed* selectedLib(V& v) {
    if (v.libsInstalled.empty()) return nullptr;
    return &v.libsInstalled[static_cast<std::size_t>(std::clamp(v.libList.selected, 0, static_cast<int>(v.libsInstalled.size()) - 1))];
}
libs::Version firmwareVersion() {
    libs::Version v;
    (void)libs::Version::parse(FXAI_VERSION_STRING, v);
    return v;
}
void startIndexFetch(Context& ctx, V& v) {
    net::Fetcher* f = ctx.platform.fetcher();
    if (!f) throw MathError("download non disponibile: copia il repository in " + shortPath(ImportFolder) + " e usa LOCAL");
    if (net::ChatTransport* t = ctx.platform.chat()) (void)t->configureWifi(ctx.ws.settings.wifiSsid, ctx.ws.settings.wifiPassword);
    if (!f->begin(ctx.ws.program.libIndexUrl)) throw MathError("indice: " + f->error());
    v.indexText.clear();
    v.fetchingIndex = true;
    v.libStatus = "Download dell'indice...";
}
void chooseLibrary(V& v, const std::string& lang) {
    // l'ultima versione di ogni libreria del linguaggio
    std::map<std::string, const libs::IndexEntry*> latest;
    for (const libs::IndexEntry& e : v.index) {
        if (!lang.empty() && e.language != lang && !(lang == "cpp" && e.language == "c")) continue;
        auto& slot = latest[e.language + "/" + e.name];
        if (!slot || slot->version < e.version) slot = &e;
    }
    std::vector<std::string> names;
    v.picks.clear();
    for (const auto& [k, e] : latest) {
        names.push_back(e->name + " " + e->version.text() + " [" + e->language + "]  " + e->description);
        v.picks.push_back(k);
    }
    if (names.empty()) throw MathError("nessuna libreria " + (lang.empty() ? std::string() : "per " + lang + " ") + "nell'indice");
    v.ask = AskLibChoose;
    v.dialog.setExtension("");
    v.dialog.setEmptyText("Indice vuoto");
    v.dialog.openList("Installa (" + v.indexSource + ")", names);
}
void proposePlan(Context& ctx, V& v, const std::string& key) {
    const std::size_t slash = key.find('/');
    const std::string lang = key.substr(0, slash), name = key.substr(slash + 1);
    std::string err;
    files::FileSystem* fs = sd(ctx);
    if (!fs) storeError(ctx, files::Status::NoCard);
    if (!libs::makePlan(v.index, libs::listInstalled(*fs, ""), name, lang, firmwareVersion(), v.plan, err)) throw MathError(err);
    std::vector<std::string> lines;
    bool down = false;
    for (const libs::PlanStep& s : v.plan) {
        if (s.upToDate) continue;
        std::string l = s.entry.name + " " + (s.fromVersion.empty() ? std::string() : s.fromVersion + " -> ") + s.entry.version.text();
        if (s.entry.name != name) l += "  (dipendenza)";
        if (s.downgrade) l += "  VERSIONE PIU' VECCHIA";
        lines.push_back(l);
        down = down || s.downgrade;
    }
    if (lines.empty()) { ctx.toast(name + " e' gia' aggiornata"); return; }
    v.planBox.title = down ? "ATTENZIONE: versione piu' vecchia. Installare?" : "Installare " + std::to_string(lines.size()) + (lines.size() == 1 ? " libreria?" : " librerie?");
    v.planBox.lines = std::move(lines);
    v.planBox.warn = down;
    v.planBox.active = true;
}
void startInstall(Context& ctx, V& v) {
    files::FileSystem* fs = sd(ctx);
    if (!fs) storeError(ctx, files::Status::NoCard);
    libs::Source* src = nullptr;
    if (v.indexSource == "SD") {
        v.folderSource = std::make_unique<libs::FolderSource>(*fs, ImportFolder);
        src = v.folderSource.get();
    } else {
        net::Fetcher* f = ctx.platform.fetcher();
        if (!f) throw MathError("download non disponibile");
        v.httpsSource = std::make_unique<net::HttpsSource>(*f, net::urlFolder(ctx.ws.program.libIndexUrl));
        src = v.httpsSource.get();
    }
    v.installer = std::make_unique<libs::Installer>(*fs, *src);
    v.installer->start(v.plan, firmwareVersion());
    v.libStatus = "Installazione...";
}
void loadLocalIndex(Context& ctx, V& v) {
    files::FileSystem* fs = sd(ctx);
    if (!fs || fs->status() != files::Status::Ok) storeError(ctx, files::Status::NoCard);
    std::string err;
    if (!libs::localIndex(*fs, ImportFolder, v.index, err))
        throw MathError(err.find("assente") != std::string::npos ? "manca " + shortPath(ImportFolder) + " (copia la cartella libraries/ del repository o usa picocalc_link.py send-library)" : err);
    if (v.index.empty()) throw MathError("nessuna libreria in " + shortPath(ImportFolder));
    v.indexLoaded = true;
    v.indexSource = "SD";
}

// ================================================================ SET UP
void openSetup(Context& ctx, V& v) {
    v.setup.fields.clear();
    FormField url;
    url.label = "Indice LIB";
    url.type = FormField::Type::Text;
    url.text = ctx.ws.program.libIndexUrl;
    v.setup.fields.push_back(url);
    FormField sort;
    sort.label = "Ordine";
    sort.type = FormField::Type::Choice;
    sort.choices = {"Nome", "Tipo", "Dimensione"};
    sort.choice = std::min<int>(ctx.ws.program.sort, 2);
    sort.text = sort.choices[static_cast<std::size_t>(sort.choice)];       // il Form disegna text
    v.setup.fields.push_back(sort);
    // v1.21.0: linguaggio del file senza nome (PM-15), numeri di riga (ED-01), maiuscole nella ricerca (ED-06)
    v.setup.fields.push_back(choiceField("Linguaggio", {"C", "C++", "C#", "Java"}, static_cast<int>(setupLang(ctx))));
    v.setup.fields.push_back(choiceField("Numeri di riga", {"S\xC3\xAC", "No"}, ctx.ws.program.lineNumbers ? 0 : 1));
    v.setup.fields.push_back(choiceField("Ricerca", {"Aa\xE2\x89\xA0" "aa", "Aa=aa"}, ctx.ws.program.caseSensitive ? 0 : 1));
    v.setup.selected = 0;
    v.back = v.screen == Setup ? v.back : v.screen;
    v.screen = Setup;
    v.shell.fkeys.set(&kSetupMenu);
}
void applySetupForm(Context& ctx, V& v) {
    std::string url = v.setup.fields[0].text;
    std::string err;
    net::Url u;
    if (!net::parseHttpsUrl(url, u, err)) throw MathError("Indice LIB: " + err);
    ctx.ws.program.libIndexUrl = url;
    ctx.ws.program.sort = static_cast<std::uint8_t>(v.setup.fields[1].choice);
    ctx.ws.program.newDialect = static_cast<std::uint8_t>(std::clamp(v.setup.fields[2].choice, 0, 3));
    ctx.ws.program.lineNumbers = v.setup.fields[3].choice == 0;
    ctx.ws.program.caseSensitive = v.setup.fields[4].choice == 0;
    v.indexLoaded = false;
    ctx.markDirty();
}

// ================================================================ migrazione
// v1.23.0: i .pcprog di PICOCALC/PROG si leggono solo dalla microSD; quelli che
// erano nella flash interna ci arrivano con la migrazione dei file della flash
// della v1.23.0, nello stesso percorso (la v1.24.0 non legge piu' la flash vecchia).
void offerMigration(Context& ctx, V& v, bool manual) {
    files::FileSystem* card = sd(ctx);
    const bool fromCard = card && card->status() == files::Status::Ok && code::Store::hasLegacy(*card);
    if (!fromCard) {
        if (manual) ctx.toast("Nessun programma della v1.17.0 da convertire");
        ctx.ws.program.migrationAsked = true;
        ctx.markDirty();
        return;
    }
    // EXIT: si richiede al prossimo ingresso; "Non chiedere piu'": MIGR (SET UP o pagina 3) resta disponibile
    std::vector<std::string> choices{"Converti in PICOCALC/CODE (originali tenuti)"};
    choices.push_back("Non chiedere piu' (MIGR per convertire dopo)");
    v.migrateChoices = static_cast<int>(choices.size());
    v.shell.showMenu("Programmi della v1.17.0 trovati", choices, MenuMigrate);
}
void migrate(Context& ctx, V& v) {
    code::Store st = store(ctx);
    if (st.ready() != files::Status::Ok) throw MathError(code::message(files::Status::NoCard));
    int converted = 0, failed = 0;
    if (files::FileSystem* card = sd(ctx)) {
        const auto r = st.migrate(*card, false);
        converted += r.converted;
        failed += r.failed;
    }
    ctx.ws.program.migrationAsked = true;
    ctx.markDirty();
    refresh(ctx, v);
    ctx.toast("Convertiti " + std::to_string(converted) + " programmi" + (failed ? ", " + std::to_string(failed) + " non riusciti" : std::string()));
}
} // namespace

// ================================================================ App
void ProgramApp::enter(Context& ctx) {
    if (kept_ && v_) {
        // v1.23.0 (E1): si torna all'editor con le modifiche che non si erano potute salvare
        kept_ = false;
        v_->pendingSave = !v_->unnamed;
        v_->lastSaveTry = 0;
        ctx.toast(v_->unnamed ? std::string("File senza nome: le modifiche sono ancora qui")
                              : "Modifiche di " + baseName(v_->file) + " non salvate (microSD): si salvano quando la scheda torna", 3000);
        return;
    }
    v_ = std::make_unique<View>();
    View& v = *v_;
    v.dir = ctx.ws.program.folder;
    toFiles(ctx, v);
    if (!ctx.ws.program.lastFile.empty()) selectName(v, baseName(ctx.ws.program.lastFile));
    if (!ctx.ws.program.migrationAsked && v.status.empty()) offerMigration(ctx, v, false);
}
void ProgramApp::leave(Context& ctx) {
    if (v_ && v_->screen == Edit && v_->modified && !v_->unnamed) {
        try { saveFile(ctx, *v_); } catch (...) {}       // EXIT/MENU dall'editor: il programma resta salvato
    }
    // v1.23.0 (E1): se non si e' potuto salvare (microSD estratta, piena, protetta) o
    // il file non ha nome, il testo non si butta: l'editor resta in memoria (senza
    // l'esecuzione) e si riapre al ritorno; si scarta solo con il No della conferma.
    if (v_ && v_->screen == Edit && v_->modified) {
        if (v_->installer) v_->installer->cancel();
        v_->machine.reset(); v_->sources.reset(); v_->host.reset();
        kept_ = true;
        return;
    }
    if (v_ && v_->screen == Edit) rememberPos(ctx, *v_);   // PM-13 (il file senza nome non si ricorda)
    if (v_ && v_->installer) v_->installer->cancel();
    v_.reset();
}
std::string ProgramApp::console() const { return v_ && v_->host ? v_->host->output : std::string(); }
std::string ProgramApp::editorText() const { return v_ ? v_->editor.text() : std::string(); }
std::string ProgramApp::editorFile() const { return v_ ? v_->file : std::string(); }
std::size_t ProgramApp::cursorLine() const { return v_ ? v_->editor.cursorLine() : 0; }
std::size_t ProgramApp::cursorColumn() const { return v_ ? v_->editor.cursorColumn() : 0; }
std::size_t ProgramApp::debugFrame() const { return v_ ? v_->frame : 0; }
std::vector<std::string> ProgramApp::rows() const {
    if (!v_) return {};
    switch (v_->screen) {
    case Vars: return v_->varList.items;
    case Calls: return v_->callList.items;
    case Lib: return v_->libList.items;
    default: return v_->list.items;
    }
}
std::string ProgramApp::screenName() const {
    if (!v_) return "closed";
    switch (v_->screen) {
    case Run:
        if (v_->finished) return "done";
        if (v_->machine && v_->machine->state() == prog::Machine::State::WaitingInput) return "input";
        if (v_->machine && v_->machine->state() == prog::Machine::State::Paused) return "debug";
        return "run";
    case Edit: return v_->replacing ? "replace" : v_->chars.active ? "char" : "edit";
    case Vars: return "vars";
    case Calls: return "calls";
    case Lib: return "lib";
    case Info: return "info";
    case Setup: return "setup";
    default: return "list";
    }
}
bool ProgramApp::tick(Context& ctx) {
    if (!v_) return false;
    View& v = *v_;
    bool changed = false;
    // v1.23.0 (E1): il salvataggio rimasto in sospeso riparte quando la microSD c'e'
    if (v.pendingSave && v.screen == Edit && v.modified && !v.unnamed && ctx.now() - v.lastSaveTry >= 1000) {
        v.lastSaveTry = ctx.now();
        files::FileSystem* card = sd(ctx);
        if (card && card->status() == files::Status::Ok) {
            try { saveFile(ctx, v); ctx.toast("Salvato " + baseName(v.file) + " (microSD inserita)"); }
            catch (const MathError&) { v.pendingSave = false; }   // errore vero (piena, protetta): SAVE di nuovo
            changed = true;
        }
    }
    // download dell'indice
    if (v.fetchingIndex) {
        net::Fetcher* f = ctx.platform.fetcher();
        if (!f) { v.fetchingIndex = false; return true; }
        const net::Fetcher::State s = f->poll(v.indexText);
        if (v.indexText.size() > libs::MaxIndexBytes) { f->cancel(); v.fetchingIndex = false; v.libStatus = "indice troppo grande"; return true; }
        if (s == net::Fetcher::State::Failed) {
            v.fetchingIndex = false;
            v.libStatus = "Indice: " + f->error();
            // senza rete: l'ultimo indice scaricato (solo per vedere le librerie e le versioni)
            if (files::FileSystem* fs = sd(ctx)) {
                std::vector<std::uint8_t> data;
                std::string err;
                if (files::readAll(*fs, std::string(libs::CacheRoot) + "/index.json", data, libs::MaxIndexBytes) == files::Status::Ok &&
                    libs::parseIndex(std::string(data.begin(), data.end()), v.index, err)) {
                    v.indexLoaded = true;
                    v.indexSource = "copia";
                    v.libStatus += " (mostro l'ultimo indice scaricato)";
                }
            }
            return true;
        }
        if (s == net::Fetcher::State::Done) {
            v.fetchingIndex = false;
            std::string err;
            if (!libs::parseIndex(v.indexText, v.index, err)) { v.libStatus = err; return true; }
            v.indexLoaded = true;
            v.indexSource = "rete";
            // copia dell'indice in LIB/.cache: elenco e INFO anche senza rete
            if (files::FileSystem* fs = sd(ctx)) {
                if (fs->makeDirs(libs::CacheRoot) == files::Status::Ok)
                    (void)files::writeAtomic(*fs, std::string(libs::CacheRoot) + "/index.json", reinterpret_cast<const std::uint8_t*>(v.indexText.data()), v.indexText.size());
            }
            v.libStatus.clear();
            try {
                if (!v.pendingLib.empty()) { const std::string k = v.pendingLib; v.pendingLib.clear(); proposePlan(ctx, v, k); }
                else chooseLibrary(v, libLang(v));
            } catch (const MathError& e) {
                v.libStatus = e.what();
            }
        }
        return true;
    }
    // installazione a passi
    if (v.installer) {
        const bool more = v.installer->tick(8192);
        changed = true;
        if (!more) {
            const libs::Installer::State s = v.installer->state();
            v.libStatus = s == libs::Installer::State::Done ? "Installazione completata" : v.installer->error();
            v.installer.reset();
            v.folderSource.reset();
            v.httpsSource.reset();
            refreshLibs(ctx, v);
        } else v.libStatus = "Installazione: " + v.installer->progress();
        return changed;
    }
    if (v.screen != Run || !v.runner.running()) return false;
    try {
        v.runner.tick([&ctx] { return ctx.now(); });
    } catch (const prog::Error& e) {
        v.finished = true;
        v.errLine = e.line;
        v.errColumn = e.column;
        v.errFile = errorPath(v, e.file);
        v.runStatus = "Errore" + (e.file.empty() ? std::string() : " in " + e.file) + " alla riga " + std::to_string(e.line);
        std::string trace;
        for (std::size_t i = 0; i < e.trace.size() && i < 4; ++i) trace += "\n  " + e.trace[i];
        // Java: l'eccezione non catturata e' gia' nella console come la stampa il JDK (con la pila)
        if (v.host && v.runDialect != prog::Dialect::Java) v.host->output += std::string("\n") + e.what() + trace + "\n";
        v.shell.fkeys.set(&kRunMenu);
        throw MathError(std::string(e.what()) + " (" + (e.file.empty() ? std::string() : e.file + ", ") + "riga " + std::to_string(e.line) + ", colonna " + std::to_string(e.column) + ")");
    }
    if (!v.runner.running()) {
        v.finished = true;
        v.shell.fkeys.set(&kRunMenu);                   // anche dopo un DEBUG: EDIT e GRAPH
        v.runStatus = v.runner.state() == step::State::Break ? "Break" : "Fine (codice " + std::to_string(v.machine ? v.machine->exitCode() : 0) + ")";
    }
    return true;
}

void ProgramApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    // ---- nomi, elenchi e domande
    if (v.planBox.active) {
        const int r = v.planBox.key(ev);
        if (r == 1) startInstall(ctx, v);
        return;
    }
    if (v.prompt.active || v.dialog.active()) {
        const bool fromPrompt = v.prompt.active;
        const int r = fromPrompt ? v.prompt.key(ev) : v.dialog.key(ev);
        if (r == 0) return;
        const Ask ask = v.ask;
        v.ask = AskNone;
        if (r < 0) return;
        const std::string name = fromPrompt ? v.prompt.text() : v.dialog.name();
        const int pick = fromPrompt ? -1 : v.dialog.selectedIndex();
        if (!fromPrompt) v.dialog.close();
        code::Store st = store(ctx);
        switch (ask) {
        case AskNewName: {
            if (v.newKind == 2) {                       // cartella: subito, senza password
                const std::string path = v.dir + "/" + name;
                const files::Status s = st.makeFolder(path);
                if (s != files::Status::Ok) storeError(ctx, s, name);
                refresh(ctx, v);
                selectName(v, name);
                return;
            }
            // PM-05: il nome si controlla prima della password (fx-CG50 8-10)
            std::string n = name;
            if (v.newKind == 0 && n.find('.') == std::string::npos) n += code::extensionOf(v.newLang);
            if (!code::validItemName(n) || (v.newKind == 1 && n.find('.') != std::string::npos)) throw MathError("nome non valido: " + name);
            if (v.newKind == 0 && v.newLang == code::Lang::Java && !code::javaTypeName(n.substr(0, n.rfind('.'))))
                throw MathError("nome non valido: in Java il file prende il nome della classe (lettere, cifre e _, non una parola riservata)");
            if (st.exists(v.dir + "/" + n)) throw MathError("nome gia' usato: " + n);
            v.newName = name;
            v.ask = AskNewPass;
            v.prompt.open("Password di " + n, "Password:", "EXE crea (vuota: nessuna password)", "", 8, true, passChar);
            return;
        }
        case AskNewPass: {
            std::string path;
            const files::Status s = v.newKind == 0 ? st.newFile(v.newLang, v.dir, v.newName, path, v.newTemplate)
                                                   : st.newProject(v.newLang, v.dir, v.newName, path, v.newTemplate);
            if (s != files::Status::Ok) storeError(ctx, s, v.newName);
            const std::string protect = v.newKind == 0 ? path : projectMain(v.newLang, path);
            if (!name.empty()) {
                const files::Status ps = st.setPassword(protect, name);
                if (ps != files::Status::Ok) storeError(ctx, ps, "password");
                v.unlocked.insert(protect);             // appena creato: si apre senza chiederla
            }
            refresh(ctx, v);
            selectName(v, baseName(path));
            if (v.newKind == 0) openEditor(ctx, v, path);
            else {
                v.dir = path;
                refresh(ctx, v);
                selectName(v, baseName(protect));
            }
            if (!name.empty()) ctx.toast("Password impostata (chiesta per EDIT)");
            return;
        }
        case AskRecent: {
            // PM-13: riapre il file alla riga e colonna salvate; un file sparito esce dall'elenco
            progmode::State& ps = ctx.ws.program;
            if (pick < 0 || static_cast<std::size_t>(pick) >= ps.recent.size()) return;
            const std::string p = ps.recent[static_cast<std::size_t>(pick)];
            const auto pos = static_cast<std::size_t>(pick) < ps.recentPos.size() ? ps.recentPos[static_cast<std::size_t>(pick)] : std::pair<std::uint32_t, std::uint32_t>{0, 0};
            const files::Status rs = st.ready();
            if (rs != files::Status::Ok) storeError(ctx, rs);
            if (!st.exists(p)) {
                progmode::forgetRecent(ps, p);
                ctx.markDirty();
                throw MathError("File non trovato: " + shortPath(p) + " (tolto dai recenti)");
            }
            if (st.isFolder(p)) { v.dir = p; refresh(ctx, v); return; }
            const std::string folder = parentOf(p);
            if (!folder.empty()) v.dir = folder;
            editFile(ctx, v, p, static_cast<int>(pos.first) + 1, static_cast<int>(pos.second) + 1);
            return;
        }
        case AskRename: {
            const files::Status s = st.rename(v.target, name);
            if (s != files::Status::Ok) storeError(ctx, s, name);
            refresh(ctx, v);
            selectName(v, name);
            return;
        }
        case AskSearch: {
            v.picks = st.search(v.dir, name);
            if (v.picks.empty()) { ctx.toast("Nessun nome inizia con \"" + name + "\""); return; }
            std::vector<std::string> shown;
            for (const std::string& p : v.picks) shown.push_back(p.substr(v.dir.size() + 1));
            v.ask = AskPick;
            v.dialog.setExtension("");
            v.dialog.openList("Trovati", shown);
            return;
        }
        case AskPick: {
            if (pick < 0 || static_cast<std::size_t>(pick) >= v.picks.size()) return;
            const std::string p = v.picks[static_cast<std::size_t>(pick)];
            v.dir = parentOf(p);
            refresh(ctx, v);
            selectName(v, baseName(p));
            return;
        }
        case AskPassOld:
            if (!st.checkPassword(v.target, name)) throw MathError("password errata");
            v.passOld = name;
            v.ask = AskPassNew;
            v.prompt.open("Nuova password di " + baseName(v.target), "Password:", "EXE conferma (vuota: nessuna password)", "", 8, true, passChar);
            return;
        case AskPassNew: {
            v.unlocked.erase(v.target);
            const files::Status s = st.setPassword(v.target, name);
            if (s != files::Status::Ok) storeError(ctx, s, "password");
            ctx.toast(name.empty() ? "Password tolta" : "Password impostata (chiesta per EDIT)");
            refresh(ctx, v);
            return;
        }
        case AskEditPass:
            if (!st.checkPassword(v.target, name)) throw MathError("password errata");
            v.unlocked.insert(v.target);
            openEditor(ctx, v, v.target, v.pendingLine, v.pendingCol);
            v.pendingLine = v.pendingCol = 0;
            return;
        case AskDebugPass:
            // DEBUG mostra il sorgente: chiede la password come EDIT (RUN no)
            if (!st.checkPassword(v.target, name)) throw MathError("password errata");
            v.unlocked.insert(v.target);
            startRun(ctx, v, v.target, true);
            return;
        case AskFind:
            v.findText = name;
            if (!findText(v, name, ctx.ws.program.caseSensitive)) ctx.toast("\"" + name + "\" non trovato");
            ensureVisible(v);
            return;
        case AskReplaceWhat:
            v.findText = name;
            v.ask = AskReplaceWith;
            v.prompt.open("Sostituisci \"" + name + "\" con", "Testo:", "EXE poi: uno per volta o tutti (vuoto: cancella)", v.replaceText, 64, true, printable);
            return;
        case AskReplaceWith:
            // ED-06: uno per volta (con conferma) o tutti
            v.replaceText = name;
            v.shell.showMenu("Sostituire", {"Uno per volta", "Tutti"}, MenuReplaceMode);
            return;
        case AskGoto: {
            const long n = std::strtol(name.c_str(), nullptr, 10);
            const std::size_t local = n > 0 && static_cast<std::size_t>(n) > v.blockFirstLine ? static_cast<std::size_t>(n) - v.blockFirstLine : 0;
            if (local == 0 || !v.editor.gotoLine(local)) ctx.toast("riga " + name + " non nel testo aperto");
            ensureVisible(v);
            return;
        }
        case AskSaveAs: {
            std::string n = name;
            std::string e = code::extensionOf(v.lang);
            if (n.find('.') == std::string::npos) n += e;
            if (!code::validItemName(n)) throw MathError("nome non valido");
            // PM-15: il file senza nome si salva in CODE/<LING> (la SD deve esserci)
            if (v.unnamed) { const files::Status rs = st.ready(); if (rs != files::Status::Ok) storeError(ctx, rs); }
            const std::string path = (v.unnamed ? code::rootOf(v.lang) : parentOf(v.file)) + "/" + n;
            if (st.exists(path)) throw MathError("esiste gia' " + n);
            if (v.block) throw MathError("SAVE-AS non disponibile per i file aperti a blocchi");
            const files::Status s = st.writeText(path, v.editor.text());
            if (s != files::Status::Ok) storeError(ctx, s, n);
            v.file = path;
            v.unnamed = false;
            v.modified = false;
            progmode::addRecent(ctx.ws.program, path, static_cast<std::uint32_t>(v.editor.cursorLine()), static_cast<std::uint32_t>(v.editor.cursorColumn()));
            ctx.ws.program.lastFile = path;
            ctx.markDirty();
            ctx.toast("Salvato come " + n);
            return;
        }
        case AskCopyTo: case AskMoveTo: {
            if (pick < 0 || static_cast<std::size_t>(pick) >= v.picks.size()) return;
            const std::string dest = v.picks[static_cast<std::size_t>(pick)];
            std::string np;
            const files::Status s = ask == AskCopyTo ? st.copy(v.target, dest, &np) : st.move(v.target, dest);
            if (s != files::Status::Ok) storeError(ctx, s, baseName(v.target));
            ctx.toast(std::string(ask == AskCopyTo ? "Copiato in " : "Spostato in ") + shortPath(dest));
            refresh(ctx, v);
            return;
        }
        case AskLibChoose:
            if (pick < 0 || static_cast<std::size_t>(pick) >= v.picks.size()) return;
            proposePlan(ctx, v, v.picks[static_cast<std::size_t>(pick)]);
            return;
        default: return;
        }
    }
    const bool modal = v.shell.modalKey(ev,
        [&](int tag, bool yes) {
            code::Store st = store(ctx);
            switch (tag) {
            case ConfirmDel:
                if (!yes) return;
                {
                    const files::Status s = st.remove(v.target);
                    if (s != files::Status::Ok) storeError(ctx, s, baseName(v.target));
                    refresh(ctx, v);
                }
                return;
            case ConfirmDelAll:
                if (!yes) return;
                {
                    const files::Status s = st.removeAll(v.dir);
                    if (s != files::Status::Ok) storeError(ctx, s);
                    refresh(ctx, v);
                }
                return;
            case ConfirmLibDel:
                if (!yes) return;
                if (const libs::Installed* l = selectedLib(v)) {
                    std::string err;
                    files::FileSystem* fs = sd(ctx);
                    if (!fs || libs::removeLibrary(*fs, l->manifest.language, l->manifest.name, err) != files::Status::Ok) throw MathError(err.empty() ? "rimozione non riuscita" : err);
                    ctx.toast("Libreria rimossa (i suoi dati restano in LIBDATA)");
                    refreshLibs(ctx, v);
                }
                return;
            case ConfirmLoseUnnamed:
                // PM-15: EXIT dal file senza nome con modifiche
                if (!yes) return;
                v.unnamed = false;
                v.modified = false;
                toFiles(ctx, v);
                return;
            default: return;
            }
        },
        [](int) {},
        [&](int tag, int choice) {
            if (choice < 0) return;
            if (tag == MenuTemplate) { v.newTemplate = choice; askNewName(v); return; }
            if (tag == MenuReplaceMode) {
                if (choice == 1) {
                    const int n = replaceAll(v, v.findText, v.replaceText, ctx.ws.program.caseSensitive);
                    ctx.toast(std::to_string(n) + " sostituzioni");
                    ensureVisible(v);
                    return;
                }
                // uno per volta dall'inizio del testo: F1 SI', F2 NO, F3 TUTTI, EXIT fine
                v.replLine = v.replCol = 0;
                v.replaced = 0;
                if (!replaceNext(ctx, v)) { ctx.toast("0 sostituzioni"); return; }
                v.history.push(v.editor, false);
                v.replacing = true;
                v.shell.fkeys.set(&kReplMenu);
                ensureVisible(v);
                return;
            }
            if (tag == MenuConstruct) {
                const auto& items = constructsFor(v.lang);
                if (static_cast<std::size_t>(choice) < items.size()) { insertSnippet(v, items[static_cast<std::size_t>(choice)].text); ensureVisible(v); return; }
                std::vector<std::string> names;
                for (const FxItem& f : kFxItems) names.push_back(fxName(v.lang, f.name) + "(" + f.args + ")");
                v.shell.showMenu("Funzioni fx", names, MenuFxFunction);
                return;
            }
            if (tag == MenuFxFunction) {
                if (static_cast<std::size_t>(choice) >= std::size(kFxItems)) return;
                const FxItem& f = kFxItems[static_cast<std::size_t>(choice)];
                insertSnippet(v, fxName(v.lang, f.name) + (f.args[0] ? "(\x01)" : "()"));
                ensureVisible(v);
                return;
            }
            if (tag == MenuMigrate) {
                if (choice == v.migrateChoices - 1) { ctx.ws.program.migrationAsked = true; ctx.markDirty(); return; }
                migrate(ctx, v);
                return;
            }
            if (tag == MenuNewKind) {
                v.newKind = choice;
                code::Lang l;
                if (choice < 2 && !langOfPath(v.dir, l)) {
                    std::vector<std::string> names;
                    for (std::size_t i = 0; i < code::LangCount; ++i) names.push_back(code::nameOf(static_cast<code::Lang>(i)));
                    v.shell.showMenu("Linguaggio", names, MenuNewLang);
                    return;
                }
                if (choice < 2) v.newLang = l;
                askTemplate(v);
                return;
            }
            if (tag == MenuNewLang) {
                v.newLang = static_cast<code::Lang>(choice);
                v.dir = code::rootOf(v.newLang);
                refresh(ctx, v);
                askTemplate(v);
            }
        });
    if (modal) return;
    if (ev.is(Key::Setup)) { openSetup(ctx, v); return; }
    switch (v.screen) {
    // ------------------------------------------------------------ gestore dei file
    case Files: {
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        if (a == FKeyBar::Handled) return;
        code::Store st = store(ctx);
        const code::Item* it = selectedItem(v);
        switch (a) {
        case ActRun: case ActDebug: {
            const std::string p = selectedPath(v);
            if (it && it->dir && isLangRoot(p)) { v.dir = p; refresh(ctx, v); return; }
            if (a == ActDebug && it && !it->dir && it->locked && !v.unlocked.count(p)) {
                v.target = p;
                v.ask = AskDebugPass;
                v.prompt.open("Password di " + baseName(p), "Password:", "DEBUG mostra il sorgente: EXE conferma", "", 8, false, passChar);
                return;
            }
            startRun(ctx, v, p, a == ActDebug);
            return;
        }
        case ActEdit: {
            const std::string p = selectedPath(v);
            if (it && it->dir) { v.dir = p; refresh(ctx, v); return; }
            editFile(ctx, v, p);
            return;
        }
        case ActNew:
            // PM-15/SD-02: senza SD (o SD non leggibile) un file senza nome, che si esegue ma non si salva
            if (!v.status.empty() || st.ready() != files::Status::Ok) { openUnnamed(ctx, v); return; }
            v.shell.showMenu("NEW", {"File", "Progetto (cartella con i file)", "Cartella"}, MenuNewKind);
            return;
        case ActRecent: {
            // PM-13: gli ultimi 8 file aperti, il piu' recente per primo
            const auto& rec = ctx.ws.program.recent;
            if (rec.empty()) { ctx.toast("Nessun file recente"); return; }
            std::vector<std::string> shown;
            for (const std::string& p : rec) shown.push_back(shortPath(p));
            v.ask = AskRecent;
            v.dialog.setExtension("");
            v.dialog.openList("RECENT (EXE riapre)", shown);
            return;
        }
        case ActDel:
            v.target = selectedPath(v);
            v.shell.confirm.open(std::string(it && it->dir ? "Eliminare la cartella " : "Eliminare ") + baseName(v.target) + (it && it->dir ? " e il suo contenuto?" : "?"), ConfirmDel);
            return;
        case ActDelAll:
            if (v.items.empty()) return;
            v.shell.confirm.open("Eliminare TUTTO in " + shortPath(v.dir) + "?", ConfirmDelAll);
            return;
        case ActSearch:
            if (!v.status.empty()) throw MathError(v.status);
            v.ask = AskSearch;
            v.dialog.openSearch("Cerca il nome (inizio)");
            return;
        case ActRename:
            v.target = selectedPath(v);
            v.ask = AskRename;
            v.dialog.openName("Nuovo nome", baseName(v.target));
            nameRule(v.dialog, 40);
            return;
        case ActCopy: case ActMove: {
            v.target = selectedPath(v);
            code::Lang l;
            const std::string root = langOfPath(v.target, l) ? code::rootOf(l) : std::string(code::CodeRoot);
            v.picks = foldersUnder(st, root);
            std::vector<std::string> shown;
            for (const std::string& p : v.picks) shown.push_back(shortPath(p));
            v.ask = a == ActCopy ? AskCopyTo : AskMoveTo;
            v.dialog.setExtension("");
            v.dialog.openList(a == ActCopy ? "Copia in" : "Sposta in", shown);
            return;
        }
        case ActSort:
            ctx.ws.program.sort = static_cast<std::uint8_t>((ctx.ws.program.sort + 1) % 3);
            ctx.markDirty();
            refresh(ctx, v);
            ctx.toast(std::string("Ordine: ") + (ctx.ws.program.sort == 0 ? "nome" : ctx.ws.program.sort == 1 ? "tipo" : "dimensione"));
            return;
        case ActPass: {
            v.target = selectedPath(v);
            if (it && it->dir) throw MathError("la password vale per i file");
            if (st.locked(v.target)) { v.ask = AskPassOld; v.prompt.open("Password attuale di " + baseName(v.target), "Password:", "EXE conferma, EXIT annulla", "", 8, false, passChar); }
            else { v.ask = AskPassNew; v.prompt.open("Password di " + baseName(v.target), "Password:", "Al piu' 8 caratteri (chiesta per EDIT)", "", 8, false, passChar); }
            return;
        }
        case ActLib: toLib(ctx, v); return;
        case ActSetup: openSetup(ctx, v); return;
        case ActMigrate: offerMigration(ctx, v, true); return;
        default: break;
        }
        if (ev.is(Key::Exe)) {
            const std::string p = selectedPath(v);
            if (it && it->dir) { v.dir = p; refresh(ctx, v); v.list.selected = 0; return; }
            startRun(ctx, v, p, false);
            return;
        }
        if (ev.is(Key::Right) && it && it->dir) { v.dir = v.dir + "/" + it->name; refresh(ctx, v); v.list.selected = 0; return; }
        if (ev.is(Key::Exit) || ev.is(Key::Left)) {
            if (v.dir.size() > std::string(code::CodeRoot).size()) {
                const std::string was = baseName(v.dir);
                v.dir = parentOf(v.dir);
                refresh(ctx, v);
                selectName(v, was);
                return;
            }
            if (ev.is(Key::Exit)) ctx.home();
            return;
        }
        if (ev.key == Key::Char && !ev.ctrl && std::isalnum(static_cast<unsigned char>(ev.ch))) {
            // salto al primo nome con la lettera (come l'elenco della fx-CG50)
            for (std::size_t i = 0; i < v.items.size(); ++i)
                if (std::tolower(static_cast<unsigned char>(v.items[i].name[0])) == std::tolower(static_cast<unsigned char>(ev.ch))) { v.list.selected = static_cast<int>(i); break; }
            return;
        }
        (void)v.list.key(ev, 14);
        return;
    }
    // ------------------------------------------------------------ editor
    case Edit: {
        // ED-11: CHAR aperta
        if (v.chars.active) {
            if (v.chars.key(ev) == 1) {
                v.history.push(v.editor, false);
                if (!v.editor.insert(v.chars.current())) ctx.toast("Memory ERROR: file al limite dell'editor");
                v.modified = true;
                ++v.textRev;
                ensureVisible(v);
            }
            return;
        }
        // ED-06: sostituzione una per volta (F1 SI', F2 NO, F3 TUTTI, EXIT fine)
        if (v.replacing) {
            const int a = v.shell.fkeys.key(ev, false);
            auto finish = [&] {
                v.replacing = false;
                v.shell.fkeys.set(&kEditMenu);
                ctx.toast(std::to_string(v.replaced) + " sostituzioni");
                ensureVisible(v);
            };
            if (a == ActYes || a == ActAll) {
                do {
                    replaceAt(v, v.replLine, v.replCol, v.findText.size(), v.replaceText);
                    ++v.replaced;
                    v.replCol += v.replaceText.size();      // il testo nuovo non si cerca di nuovo
                } while (a == ActAll && replaceNext(ctx, v));
                if (a == ActAll || !replaceNext(ctx, v)) finish(); else ensureVisible(v);
                return;
            }
            if (a == ActNo) {
                v.replCol += std::max<std::size_t>(1, u8len(static_cast<unsigned char>(v.editor.line(v.replLine)[v.replCol])));
                if (!replaceNext(ctx, v)) finish(); else ensureVisible(v);
                return;
            }
            if (ev.is(Key::Exit) || ev.is(Key::AC)) finish();
            return;
        }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        if (a >= 0 && v.shell.fkeys.inSubmenu()) v.shell.fkeys.back();   // JUMP: dopo la scelta torna la barra
        switch (a) {
        case ActRun: case ActDebug: {
            if (v.block) throw MathError("Memory ERROR: il file supera " + std::to_string(prog::MaxSourceBytes / 1024) + " KB e non si esegue");
            if (v.modified && !v.unnamed) saveFile(ctx, v);
            rememberPos(ctx, v);
            startRun(ctx, v, v.file, a == ActDebug);
            return;
        }
        case ActSave: saveCommand(ctx, v); return;
        case ActFind:
            if (!v.findText.empty() && ctx.shift()) { if (!findText(v, v.findText, ctx.ws.program.caseSensitive)) ctx.toast("non trovato"); ensureVisible(v); return; }
            v.ask = AskFind;
            v.prompt.open("Trova", "Testo:", ctx.ws.program.caseSensitive ? "EXE cerca dal cursore (SHIFT+FIND: ancora)" : "EXE cerca, Aa=aa (SHIFT+FIND: ancora)", v.findText, 64, false, printable);
            return;
        case ActReplace:
            v.ask = AskReplaceWhat;
            v.prompt.open("Sostituisci", "Cerca:", "EXE poi il testo nuovo, EXIT annulla", v.findText, 64, false, printable);
            return;
        case ActGoto:
            v.ask = AskGoto;
            v.prompt.open("Vai alla riga", "Riga:", "EXE va alla riga, EXIT annulla", "", 7, false, digit);
            return;
        case ActMatch: {
            // ED-04: salta alla compagna della parentesi sotto (o prima del) cursore
            std::size_t l0 = 0, c0 = 0, l1 = 0, c1 = 0;
            const int r = bracketPartner(v, l0, c0, l1, c1);
            if (r == 0) { ctx.toast("Nessuna parentesi al cursore"); return; }
            if (r < 0) { v.editor.moveTo(l0, c0); ensureVisible(v); ctx.toast("Parentesi senza compagna"); return; }
            v.editor.moveTo(l1, c1);
            ensureVisible(v);
            return;
        }
        case ActMenu: {
            // ED-11: costrutti del linguaggio e (pagina seguente) funzioni fx
            std::vector<std::string> names;
            for (const Construct& k : constructsFor(v.lang)) names.push_back(k.label);
            if (v.lang != code::Lang::Python) names.push_back("Funzioni fx \xE2\x96\xB6");
            v.shell.showMenu("MENU", names, MenuConstruct);
            return;
        }
        case ActChar: v.chars.open(); return;
        case ActUndo: if (!v.history.apply(v.editor, v.history.undo, v.history.redo)) ctx.toast("niente da annullare"); else { v.modified = true; ++v.textRev; } ensureVisible(v); return;
        case ActRedo: if (!v.history.apply(v.editor, v.history.redo, v.history.undo)) ctx.toast("niente da ripetere"); else { v.modified = true; ++v.textRev; } ensureVisible(v); return;
        case ActSaveAs:
            v.ask = AskSaveAs;
            v.dialog.openName("Salva come", v.unnamed ? std::string("Programma") : baseName(v.file));
            nameRule(v.dialog, 40);
            return;
        case ActBreak: {
            auto& set = v.breakpoints[v.file];
            const int ln = static_cast<int>(v.blockFirstLine + v.editor.cursorLine() + 1);
            if (set.count(ln)) set.erase(ln); else set.insert(ln);
            ctx.toast(set.count(ln) ? "Punto d'interruzione alla riga " + std::to_string(ln) : "Punto d'interruzione tolto");
            return;
        }
        case ActTop: if (v.block && !v.blockStack.empty()) { while (!v.blockStack.empty()) blockMove(ctx, v, false); } v.editor.top(); ensureVisible(v); return;
        case ActBottom: v.editor.bottom(); ensureVisible(v); return;
        case ActErr:
            if (v.errLine <= 0) { ctx.toast("nessun errore"); return; }
            if (!v.errFile.empty() && v.errFile != v.file) { if (v.modified) saveFile(ctx, v); openEditor(ctx, v, v.errFile, v.errLine, v.errColumn); return; }
            v.editor.moveTo(static_cast<std::size_t>(v.errLine - 1), static_cast<std::size_t>(std::max(0, v.errColumn - 1)));
            ensureVisible(v);
            return;
        default: break;
        }
        if (ev.is(Key::Exit)) {
            if (v.unnamed) {
                // PM-15: il file senza nome non si salva da solo
                if (v.modified) { v.shell.confirm.open("Il file senza nome si perde. Uscire?", ConfirmLoseUnnamed); return; }
                v.unnamed = false;
                toFiles(ctx, v);
                return;
            }
            if (v.modified) saveFile(ctx, v);
            rememberPos(ctx, v);
            const std::string name = baseName(v.file);
            const std::string folder = parentOf(v.file);
            if (!folder.empty()) v.dir = folder;
            toFiles(ctx, v);
            selectName(v, name);
            return;
        }
        // scorciatoie: Ctrl+S salva, Ctrl+Z annulla, Ctrl+Y ripete, Ctrl+F trova
        if (ev.key == Key::Char && ev.ctrl) {
            const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(ev.ch)));
            if (c == 's') { saveCommand(ctx, v); return; }
            if (c == 'z') { if (v.history.apply(v.editor, v.history.undo, v.history.redo)) { v.modified = true; ++v.textRev; } ensureVisible(v); return; }
            if (c == 'y') { if (v.history.apply(v.editor, v.history.redo, v.history.undo)) { v.modified = true; ++v.textRev; } ensureVisible(v); return; }
            if (c == 'f') { v.ask = AskFind; v.prompt.open("Trova", "Testo:", "EXE cerca dal cursore (SHIFT+FIND: ancora)", v.findText, 64, false, printable); return; }
        }
        // file a blocchi: Pagina giu' alla fine / su all'inizio cambiano blocco
        if (v.block && ev.is(Key::PageDown) && v.editor.cursorLine() + 1 >= v.editor.lineCount()) { blockMove(ctx, v, true); return; }
        if (v.block && ev.is(Key::PageUp) && v.editor.cursorLine() == 0) { blockMove(ctx, v, false); return; }
        const bool typing = ev.key == Key::Char && !ev.ctrl;
        const bool editing = typing || ev.is(Key::Exe) || ev.is(Key::Del) || ev.is(Key::DelForward) || ev.is(Key::AC) || (ev.key == Key::Char && ev.ctrl && (ev.ch == 'x' || ev.ch == 'v' || ev.ch == 'X' || ev.ch == 'V'));
        if (editing) { v.history.push(v.editor, typing && ev.ch != ' '); ++v.textRev; }
        if (ev.is(Key::Exe)) {
            const std::string ind = indentFor(v);
            if (v.editor.newline() && !ind.empty()) (void)v.editor.insert(ind);
            v.modified = true;
            ensureVisible(v);
            return;
        }
        if (ev.key == Key::Char && ev.ch == '\t') { (void)v.editor.insert("    "); v.modified = true; return; }
        if (ev.key == Key::Char && ev.ch == '}' && !ev.ctrl) {
            // '}' a inizio riga: un livello di rientro in meno
            const std::string& line = v.editor.line(v.editor.cursorLine());
            const bool blank = line.find_first_not_of(' ') == std::string::npos && v.editor.cursorColumn() == line.size();
            if (blank && line.size() >= 4) { for (int k = 0; k < 4; ++k) v.editor.backspace(); }
        }
        if (v.editor.key(ev, &ctx.textClipboard)) { if (editing) v.modified = true; }
        if (v.editor.full()) ctx.toast("Memory ERROR: file al limite dell'editor");
        ensureVisible(v);
        return;
    }
    // ------------------------------------------------------------ esecuzione e debug
    case Run: {
        const bool running = v.runner.running();
        const bool paused = v.machine && v.machine->state() == prog::Machine::State::Paused && running;
        if (running && ev.is(Key::AC)) {
            v.runner.interrupt();
            v.finished = true;
            v.runStatus = "Break";
            v.shell.fkeys.set(&kRunMenu);
            throw MathError("Break: programma interrotto (file del programma chiusi)");
        }
        if (paused) {
            const int a = v.shell.fkeys.key(ev, false);
            prog::StepMode m = prog::StepMode::Into;
            switch (a) {
            case ActStep: m = prog::StepMode::Into; break;
            case ActOver: m = prog::StepMode::Over; break;
            case ActOut: m = prog::StepMode::Out; break;
            case ActCont: m = prog::StepMode::Run; break;
            case ActVars: v.varPath.clear(); refreshVars(v); v.screen = Vars; v.shell.fkeys.set(&kVarsMenu); return;
            case ActStop: v.runner.interrupt(); v.finished = true; v.runStatus = "Fermato"; v.shell.fkeys.set(&kRunMenu); return;
            case ActCalls: {
                // DB-05: pila delle chiamate (la cornice in cima per prima); EXE ne sceglie una
                v.calls = v.machine->callStack();
                v.callList.items.clear();
                for (const prog::FrameInfo& f : v.calls) v.callList.items.push_back(f.function + "  " + f.file + ":" + std::to_string(f.line));
                v.callList.selected = static_cast<int>(std::min(v.frame, v.calls.empty() ? 0 : v.calls.size() - 1));
                v.screen = Calls;
                v.shell.fkeys.set(&kVarsMenu);
                return;
            }
            case ActDbgBreak: {
                // punto d'interruzione sulla riga mostrata (della cornice scelta)
                const auto st = v.machine->callStack();
                if (st.empty()) return;
                const prog::FrameInfo& f = st[std::min(v.frame, st.size() - 1)];
                const std::string key = v.unnamed ? std::string() : v.runFolder + "/" + f.file;
                auto& set = v.breakpoints[key];
                if (set.count(f.line)) set.erase(f.line); else set.insert(f.line);
                std::vector<std::pair<std::string, int>> bps;
                for (const auto& [file, lines] : v.breakpoints) {
                    if (v.unnamed) { if (!file.empty()) continue; for (int ln : lines) bps.emplace_back(f.file, ln); continue; }
                    if (file.size() <= v.runFolder.size() || file.compare(0, v.runFolder.size() + 1, v.runFolder + "/") != 0) continue;
                    for (int ln : lines) bps.emplace_back(file.substr(v.runFolder.size() + 1), ln);
                }
                v.machine->setBreakpoints(bps);
                ctx.toast(set.count(f.line) ? "Punto d'interruzione alla riga " + std::to_string(f.line) : "Punto d'interruzione tolto");
                return;
            }
            default:
                if (ev.is(Key::Exe)) { m = prog::StepMode::Into; break; }
                return;
            }
            v.frame = 0;                                // i passi ripartono sempre dalla cornice in cima
            v.machine->resume(m);
            return;
        }
        const bool waiting = v.machine && v.machine->state() == prog::Machine::State::WaitingInput;
        if (waiting && !v.finished) {
            if (ev.is(Key::Exe)) {
                v.host->output += v.input.text() + "\n";
                v.host->input.push_back(v.input.text());
                v.input.clear();
                return;
            }
            if (ev.ctrl && ev.key == Key::Char && (ev.ch == 'd' || ev.ch == 'D')) {
                // Ctrl+D: fine dell'input (EOF), dopo l'eventuale riga gia' scritta
                if (!v.input.text().empty()) { v.host->output += v.input.text() + "\n"; v.host->input.push_back(v.input.text()); v.input.clear(); }
                v.host->output += "^D\n";
                v.host->endOfInput = true;
                return;
            }
            (void)v.input.key(ev);
            return;
        }
        if (running && v.host) {
            // tasti per Getkey / Console.ReadKey
            if (ev.key == Key::Char) v.host->keys.push_back(static_cast<unsigned char>(ev.ch));
            else if (ev.is(Key::Exe)) v.host->keys.push_back(13);
            else if (ev.is(Key::Up)) v.host->keys.push_back(28);
            else if (ev.is(Key::Down)) v.host->keys.push_back(37);
            else if (ev.is(Key::Left)) v.host->keys.push_back(38);
            else if (ev.is(Key::Right)) v.host->keys.push_back(27);
            return;
        }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActEdit || (v.finished && ev.is(Key::Exe) && v.errLine > 0)) {
            leaveRun(v);
            if (!v.errFile.empty() && v.errFile != v.file) { openEditor(ctx, v, v.errFile, v.errLine, v.errColumn); return; }
            if (v.file.empty() && !v.unnamed) { toFiles(ctx, v); return; }
            if (v.errLine > 0) v.editor.moveTo(static_cast<std::size_t>(v.errLine - 1), static_cast<std::size_t>(std::max(0, v.errColumn - 1)));
            toEdit(ctx, v);
            return;
        }
#if FXAI_MODE_DYNAGRAPH
        // v1.26.0: dopo DrawDyna il tasto del grafico apre il disegno di Dyna.
        if (a == ActGraph && v.host && !v.host->commands.empty() && ctx.ws.dyna.drawRequest) { ctx.open(AppId::DynaGraph); return; }
#endif
        if (a == ActGraph && v.host && !v.host->commands.empty()) { ctx.open(AppId::Graph); return; }
        if (v.finished && (ev.is(Key::Exit) || ev.is(Key::Exe))) {
            leaveRun(v);
            if (v.back == Edit && (!v.file.empty() || v.unnamed)) toEdit(ctx, v);
            else toFiles(ctx, v);
        }
        return;
    }
    case Calls: {
        if (ev.is(Key::Exit)) { v.screen = Run; v.shell.fkeys.set(&kDebugMenu); return; }
        if (ev.is(Key::Exe)) {
            if (!v.calls.empty()) v.frame = static_cast<std::size_t>(std::clamp(v.callList.selected, 0, static_cast<int>(v.calls.size()) - 1));
            v.screen = Run;
            v.shell.fkeys.set(&kDebugMenu);
            return;
        }
        (void)v.callList.key(ev, 14);
        return;
    }
    case Vars: {
        if (ev.is(Key::Exit)) {
            if (!v.varPath.empty()) { v.varPath.pop_back(); refreshVars(v); return; }
            v.screen = Run;
            v.shell.fkeys.set(&kDebugMenu);
            return;
        }
        if (ev.is(Key::Exe) || ev.is(Key::Right)) {
            if (v.vars.empty()) return;
            const prog::VarInfo& vi = v.vars[static_cast<std::size_t>(std::clamp(v.varList.selected, 0, static_cast<int>(v.vars.size()) - 1))];
            if (vi.expandable && vi.handle) { v.varPath.emplace_back(vi.name, vi.handle); v.varList.selected = 0; refreshVars(v); }
            return;
        }
        (void)v.varList.key(ev, 14);
        return;
    }
    // ------------------------------------------------------------ librerie
    case Lib: {
        if (ev.is(Key::AC) && (v.installer || v.fetchingIndex)) {
            if (v.installer) v.installer->cancel();
            if (v.fetchingIndex && ctx.platform.fetcher()) ctx.platform.fetcher()->cancel();
            v.fetchingIndex = false;
            v.installer.reset();
            v.libStatus = "Annullato: nessuna libreria lasciata a meta'";
            refreshLibs(ctx, v);
            return;
        }
        if (v.installer || v.fetchingIndex) return;
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        if (a == FKeyBar::Handled) return;
        files::FileSystem* fs = sd(ctx);
        switch (a) {
        case ActInfo: {
            const libs::Installed* l = selectedLib(v);
            if (!l) return;
            v.info.clear();
            v.info.title = "LIB " + l->manifest.name;
            if (!l->manifestOk) v.info.add("Errore", l->error);
            v.info.add("Versione", l->manifest.version.text());
            v.info.add("Linguaggio", l->manifest.language);
            if (!l->manifest.description.empty()) v.info.add("Descrizione", l->manifest.description);
            if (!l->manifest.author.empty()) v.info.add("Autore", l->manifest.author);
            if (!l->manifest.license.empty()) v.info.add("Licenza", l->manifest.license);
            if (!l->manifest.ns.empty()) v.info.add("Namespace", l->manifest.ns);
            v.info.add("Firmware minimo", l->manifest.minFirmware.text());
            std::uint64_t bytes = 0;
            for (const auto& f : l->manifest.files) bytes += f.size;
            v.info.add("File", std::to_string(l->manifest.files.size()) + " (" + std::to_string(bytes) + " byte)");
            for (const auto& d : l->manifest.dependencies) v.info.add("Dipende da", d.name + " " + d.range);
            v.info.add("Cartella", shortPath(l->root));
            v.screen = Info;
            v.shell.fkeys.set(&kInfoMenu);
            return;
        }
        case ActInstall:
            v.pendingLib.clear();
            if (v.indexLoaded) { chooseLibrary(v, libLang(v)); return; }
            startIndexFetch(ctx, v);
            return;
        case ActLocal:
            loadLocalIndex(ctx, v);
            chooseLibrary(v, libLang(v));
            return;
        case ActIndex:
            v.indexLoaded = false;
            startIndexFetch(ctx, v);
            return;
        case ActUpdate: {
            const libs::Installed* l = selectedLib(v);
            if (!l) return;
            v.pendingLib = l->manifest.language + "/" + l->manifest.name;
            if (v.indexLoaded) { const std::string k = v.pendingLib; v.pendingLib.clear(); proposePlan(ctx, v, k); return; }
            startIndexFetch(ctx, v);
            return;
        }
        case ActRemove: {
            const libs::Installed* l = selectedLib(v);
            if (!l || !fs) return;
            const auto deps = libs::dependents(*fs, l->manifest.language, l->manifest.name);
            std::string warn;
            for (const std::string& d : deps) warn += (warn.empty() ? "" : ", ") + d;
            v.shell.confirm.open("Rimuovere " + l->manifest.name + "?" + (warn.empty() ? std::string() : " Serve a: " + warn), ConfirmLibDel);
            return;
        }
        case ActVerify: {
            const libs::Installed* l = selectedLib(v);
            if (!l || !fs) return;
            const libs::VerifyReport rep = libs::verify(*fs, *l);
            v.info.clear();
            v.info.title = "VERIFY " + l->manifest.name;
            if (rep.ok) v.info.add("Esito", "OK: " + std::to_string(l->manifest.files.size()) + " file integri (SHA-256)");
            for (const std::string& p : rep.problems) v.info.add("!", p);
            v.screen = Info;
            v.shell.fkeys.set(&kInfoMenu);
            return;
        }
        default: break;
        }
        if (ev.is(Key::Exit)) { toFiles(ctx, v); return; }
        (void)v.libList.key(ev, 14);
        return;
    }
    case Info:
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) { v.screen = Lib; v.shell.fkeys.set(&kLibMenu); return; }
        (void)v.info.key(ev);
        return;
    case Setup: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActOk || (ev.is(Key::Exe) && !v.setup.editing() && v.setup.fields[static_cast<std::size_t>(v.setup.selected)].type == FormField::Type::Choice)) {
            applySetupForm(ctx, v);
            ctx.toast("SET UP salvato");
            if (a == ActOk) { if (v.back == Lib) toLib(ctx, v); else if (v.back == Edit && (!v.file.empty() || v.unnamed)) toEdit(ctx, v); else toFiles(ctx, v); }
            return;
        }
        if (a == ActMigrate) { offerMigration(ctx, v, true); return; }
        if (ev.is(Key::Exit) && !v.setup.editing()) { if (v.back == Lib) toLib(ctx, v); else if (v.back == Edit && (!v.file.empty() || v.unnamed)) toEdit(ctx, v); else toFiles(ctx, v); return; }
        (void)v.setup.key(ctx, ev);
        return;
    }
    }
}

void ProgramApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "PROGRAM");
    const int top = ui::ContentTop;
    switch (v.screen) {
    case Files: {
        const char* sortName = ctx.ws.program.sort == 0 ? "nome" : ctx.ws.program.sort == 1 ? "tipo" : "dim.";
        drawModeHeader(c, shortPath(v.dir) + "/   (" + std::to_string(v.items.size()) + ", per " + sortName + ")");
        if (!v.status.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, v.status.c_str(), Warn);
        else if (v.items.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, "Cartella vuota: F3 NEW", Muted);
        else v.list.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 18}, ListRowH);
        break;
    }
    case Edit: {
        const std::size_t lineNo = v.blockFirstLine + v.editor.cursorLine() + 1;
        std::string head = (v.unnamed ? std::string("(senza nome)") : baseName(v.file)) + (v.modified ? " *" : "") + "  [" + code::nameOf(v.lang) + "]  " +
                           std::to_string(lineNo) + ":" + std::to_string(v.editor.cursorColumn() + 1);
        if (v.block) head += "  blocco " + std::to_string(v.blockStack.size() + 1);
        if (v.replacing) head = "Sostituire \"" + v.findText + "\"?  (" + std::to_string(v.replaced) + ")";
        drawModeHeader(c, head);
        ensureVisible(v);
        // ED-01: numeri di riga (SET UP); senza numeri resta la colonna di 2 pixel dei punti d'interruzione
        const bool numbers = ctx.ws.program.lineNumbers;
        const std::size_t lastNo = v.blockFirstLine + std::min(v.editor.lineCount(), v.first + EditorRows);
        int digits = 1;
        for (std::size_t n = lastNo; n >= 10; n /= 10) ++digits;
        const int gutter = numbers ? 6 * std::max(digits, 2) + 6 : 4;
        const int charW = 8, cols = (ui::ScreenW - gutter - 4) / charW;
        // colonne visibili in caratteri (UTF-8: un carattere puo' essere di piu' byte)
        const std::string& curLine = v.editor.line(v.editor.cursorLine());
        const int cc = static_cast<int>(glyphCol(curLine, v.editor.cursorColumn()));
        if (cc < v.scroll) v.scroll = cc;
        if (cc >= v.scroll + cols) v.scroll = cc - cols + 1;
        std::size_t ml0 = 0, mc0 = 0, ml1 = 0, mc1 = 0;
        const int match = bracketPartner(v, ml0, mc0, ml1, mc1);
        // ED-04: parentesi senza compagna delle righe visibili
        std::set<std::pair<std::size_t, std::size_t>> lone;
        if (const std::vector<Bracket>* br = bracketsOf(v)) {
            auto it = std::lower_bound(br->begin(), br->end(), v.first, [](const Bracket& x, std::size_t l) { return x.line < l; });
            for (; it != br->end() && it->line < v.first + EditorRows; ++it)
                if (it->partner < 0) lone.emplace(it->line, it->col);
        }
        int state = 0;
        for (std::size_t l = 0; l < v.first && l < v.editor.lineCount(); ++l) (void)progmode::highlightCode(v.editor.line(l), static_cast<int>(v.lang), state);
        const auto& bps = v.breakpoints[v.unnamed ? std::string() : v.file];
        for (int r = 0; r < EditorRows && v.first + static_cast<std::size_t>(r) < v.editor.lineCount(); ++r) {
            const std::size_t li = v.first + static_cast<std::size_t>(r);
            const std::string& line = v.editor.line(li);
            const auto cls = progmode::highlightCode(line, static_cast<int>(v.lang), state);
            const int y = top + 18 + r * 16;
            const int no = static_cast<int>(v.blockFirstLine + li + 1);
            const bool err = v.errLine > 0 && no == v.errLine && (v.errFile.empty() || v.errFile == v.file);
            if (err) c.rect(0, y, ui::ScreenW, 16, ErrorHighlight, true);
            if (bps.count(no)) c.rect(0, y, numbers ? gutter - 3 : 2, 16, numbers ? rgb888To565(255, 190, 190) : Error, true);
            if (numbers) {
                char num[12];
                std::snprintf(num, sizeof num, "%d", no);
                ui::textRight(c, gutter - 4, y + 3, num, Muted, font::Face::Small);
                c.vLine(gutter - 2, y, 16, Faint);
            }
            int g = 0;                                  // carattere (colonna visibile)
            for (std::size_t k = 0; k < line.size(); ++g) {
                const std::size_t n = std::min(u8len(static_cast<unsigned char>(line[k])), line.size() - k);
                if (g >= v.scroll + cols) break;
                if (g >= v.scroll) {
                    const int x = gutter + (g - v.scroll) * charW;
                    const bool inRepl = v.replacing && li == v.replLine && k >= v.replCol && k < v.replCol + v.findText.size();
                    const bool loneHere = lone.count({li, k}) > 0;
                    if (inRepl) c.rect(x, y, charW, 16, SelectSoft, true);
                    else if (loneHere) c.rect(x, y, charW, 16, rgb888To565(255, 200, 200), true);
                    else if (match == 1 && ((li == ml0 && k == mc0) || (li == ml1 && k == mc1))) c.rect(x, y, charW, 16, Highlight, true);
                    if (line[k] != '\t') font::draw(c, font::Face::Medium, x, y, line.substr(k, n).c_str(), loneHere ? Error : tokColor(cls[k]));
                }
                k += n;
            }
            if (li == v.editor.cursorLine()) c.vLine(gutter + (cc - v.scroll) * charW, y + 1, 14, Cursor);
        }
        break;
    }
    case Run: {
        const bool paused = v.machine && v.machine->state() == prog::Machine::State::Paused && v.runner.running();
        drawModeHeader(c, (v.runName.empty() ? std::string(v.unnamed ? "(senza nome)" : "programma") : v.runName) + "  " + (paused ? std::string("pausa") : v.runStatus));
        if (paused) {
            // debug: righe attorno alla riga della cornice mostrata (DB-05: quella scelta in CALLS) e le sue variabili
            const auto stack = v.machine->callStack();
            const std::size_t fi = stack.empty() ? 0 : std::min(v.frame, stack.size() - 1);
            const std::string file = stack.empty() ? std::string() : stack[fi].file;
            const int line = stack.empty() ? 0 : stack[fi].line;
            const auto it = v.runSources.find(file);
            const auto bit = v.breakpoints.find(v.unnamed ? std::string() : v.runFolder + "/" + file);
            const int y0 = top + 18;
            std::string where = (stack.empty() ? std::string("?") : stack[fi].function) + "  " + file + ":" + std::to_string(line);
            if (fi > 0) where += "  (cornice " + std::to_string(fi + 1) + " di " + std::to_string(stack.size()) + ")";
            ui::textFit(c, 4, y0, where, ui::ScreenW - 8, fi > 0 ? Warn : Accent, font::Face::Small);
            for (int r = 0; r < 7; ++r) {
                const int ln = line - 3 + r;
                const int y = y0 + 14 + r * 16;
                if (it == v.runSources.end() || ln < 1 || static_cast<std::size_t>(ln) > it->second.size()) continue;
                if (ln == line) c.rect(0, y, ui::ScreenW, 16, fi > 0 ? rgb888To565(255, 236, 200) : Highlight, true);
                if (bit != v.breakpoints.end() && bit->second.count(ln)) c.rect(0, y, 27, 16, rgb888To565(255, 190, 190), true);
                char num[12];
                std::snprintf(num, sizeof num, "%d", ln);
                ui::textRight(c, 26, y + 3, num, Muted, font::Face::Small);
                if (ln == line) ui::text(c, 28, y, ">", Error);
                ui::textFit(c, 38, y, it->second[static_cast<std::size_t>(ln - 1)], ui::ScreenW - 42, Ink);
            }
            const auto vars = v.machine->variables(fi);
            int y = y0 + 14 + 7 * 16 + 4;
            c.hLine(0, y - 2, ui::ScreenW, Faint);
            for (std::size_t i = 0; i < vars.size() && y < ui::ContentBottom - 14; ++i, y += 14)
                ui::textFit(c, 4, y, vars[i].name + " = " + vars[i].value + "  (" + vars[i].type + ")", ui::ScreenW - 8, Ink, font::Face::Small);
            break;
        }
        const std::string& out = v.host ? v.host->output : std::string();
        std::vector<std::string> lines(1);
        for (char ch : out) {
            if (ch == '\n') lines.emplace_back();
            else if (ch == '\t') lines.back().append(4 - glyphCol(lines.back(), lines.back().size()) % 4, ' ');   // tabulazioni ogni 4 colonne
            else lines.back() += ch;
        }
        const bool waiting = !v.finished && v.machine && v.machine->state() == prog::Machine::State::WaitingInput;
        const int rows = 15 - (waiting ? 1 : 0);
        const std::size_t from = lines.size() > static_cast<std::size_t>(rows) ? lines.size() - static_cast<std::size_t>(rows) : 0;
        for (std::size_t i = from; i < lines.size(); ++i) ui::textFit(c, 4, top + 18 + static_cast<int>(i - from) * 16, lines[i], ui::ScreenW - 8, Ink);
        if (waiting) {
            const int y = top + 18 + rows * 16;
            ui::text(c, 4, y, "?", Accent);
            v.input.draw(c, 16, y, ui::ScreenW - 20, Ink);
        }
        if (v.runner.running() && !waiting) ui::textRight(c, ui::ScreenW - 4, ui::ContentBottom - 16, "AC: Break", Warn, font::Face::Small);
        break;
    }
    case Calls:
        drawModeHeader(c, "CALLS  (EXE sceglie la cornice, EXIT torna)");
        if (v.calls.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, "pila vuota", Muted);
        else v.callList.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 18}, ListRowH);
        break;
    case Vars: {
        std::string path = "Variabili";
        for (const auto& p : v.varPath) path += " > " + p.first;
        drawModeHeader(c, path);
        if (v.vars.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, "nessuna variabile", Muted);
        else v.varList.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 18}, ListRowH);
        break;
    }
    case Lib: {
        drawModeHeader(c, "LIB  " + (libLang(v).empty() ? std::string("tutte") : libLang(v)) + "  (" + std::to_string(v.libsInstalled.size()) + " installate)");
        if (v.libsInstalled.empty()) ui::textCenter(c, ui::ScreenW / 2, 110, "Nessuna libreria: F2 INST", Muted);
        else v.libList.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 40}, ListRowH);
        if (!v.libStatus.empty()) ui::textFit(c, 4, ui::ContentBottom - 20, v.libStatus, ui::ScreenW - 8, v.installer || v.fetchingIndex ? Accent : Warn, font::Face::Small);
        if (v.installer || v.fetchingIndex) ui::textRight(c, ui::ScreenW - 4, top + 2, "AC: annulla", Warn, font::Face::Small);
        break;
    }
    case Info:
        drawModeHeader(c, v.info.title);
        v.info.draw(c, top + 18, ui::ContentBottom);
        break;
    case Setup: {
        static const char* const keys[6] = {"OK", "", "", "", "MIGR", ""};
        drawFormScreen(c, "SET UP Program", v.setup, ui::ContentBottom, keys);
        v.shell.drawModals(c);
        v.dialog.draw(c);
        v.prompt.draw(c);
        return;
    }
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.dialog.draw(c);
    v.prompt.draw(c);
    v.planBox.draw(c);
    v.chars.draw(c);
}
} // namespace fx::app
