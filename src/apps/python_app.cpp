// PYTHON (v1.17.0 Base; v1.22.0 alla parita' del capitolo 17; solo Pimoroni Pico Plus 2 W).
// Funzioni del capitolo 17 del manuale fx-CG50 (descrizione del comportamento, nessun
// codice o testo copiato) con MicroPython v1.24.1 (porta embed, licenza MIT):
//  * elenco degli script .py di PICOCALC/CODE/PY (lo stesso archivio di Program) con le
//    cartelle e i byte: RUN, OPEN, NEW, SHELL, DELETE, SEARCH;
//  * editor: FILE (SAVE, SAVE-AS), RUN, SYMBOL, CHAR, A<->a; COMMAND, OPERAT, JUMP, SEARCH;
//    rientro automatico di due spazi, file salvati con CR+LF come la calcolatrice;
//  * CATALOG (SHIFT+4 o OPTN) per categorie con la ricerca per prefisso;
//  * SHELL: storia di 200 righe con l'evidenziazione, la copia nella riga di comando,
//    l'inizializzazione ("SHELL Initialized") e gli errori in rosso;
//  * casioplot su una tela di 384 x 192 punti, mostrata ridotta di 5/6 sullo schermo,
//    con la tartaruga del modulo turtle sopra la tela;
//  * import dalla cartella dello script, dalle librerie di PICOCALC/LIB/PY e dei moduli
//    turtle e matplotl scritti in Python.
#include "apps.hpp"
#include "code_store.hpp"
#include "lib_manager.hpp"
#include "line_editor.hpp"
#include "mem_pools.hpp"
#include "python_port.hpp"
#include "text_editor.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace fx::app {
using namespace ui::theme;
namespace {
enum Act : int {
    ActRun = 0, ActOpen, ActNew, ActShell, ActDelete, ActSearch,
    ActSave, ActSaveAs, ActSymbol, ActChar, ActCase, ActOperat, ActFind,
    ActTop, ActBottom, ActLine,
    ActIf, ActIfElse, ActIfElif, ActFor, ActForRange, ActWhile,
    ActInput, ActCat,
};
// Elenco (17-4): con i file RUN OPEN NEW SHELL DELETE SEARCH; senza file NEW e SHELL
const FKeyPage kListPage{{{"RUN", ActRun}, {"OPEN", ActOpen}, {"NEW", ActNew}, {"SHELL", ActShell}, {"DELETE", ActDelete}, {"SEARCH", ActSearch}}};
const FKeyMenu kListMenu{&kListPage, 1, nullptr};
const FKeyPage kEmptyPage{{{}, {}, {"NEW", ActNew}, {"SHELL", ActShell}, {}, {}}};
const FKeyMenu kEmptyMenu{&kEmptyPage, 1, nullptr};
// Editor (17-5): FILE, JUMP e COMMAND sono sottomenu
const FKeyPage kFilePage{{{"SAVE", ActSave}, {"SAV\xC2\xB7" "AS", ActSaveAs}, {}, {}, {}, {}}};
const FKeyMenu kFileMenu{&kFilePage, 1, nullptr};
const FKeyPage kJumpPage{{{"TOP", ActTop}, {"BOTTOM", ActBottom}, {"LINE", ActLine}, {}, {}, {}}};
const FKeyMenu kJumpMenu{&kJumpPage, 1, nullptr};
const FKeyPage kCommandPage{{{"if", ActIf}, {"if\xC2\xB7" "els", ActIfElse}, {"if\xC2\xB7" "elf", ActIfElif}, {"for", ActFor}, {"for\xC2\xB7" "rg", ActForRange}, {"while", ActWhile}}};
const FKeyMenu kCommandMenu{&kCommandPage, 1, nullptr};
const FKeyPage kEditPages[2] = {
    {{{"FILE", -1, &kFileMenu}, {"RUN", ActRun}, {"SYMBOL", ActSymbol}, {"CHAR", ActChar}, {"A\xE2\x87\x94" "a", ActCase}, {}}},
    {{{"COMMAND", -1, &kCommandMenu}, {"OPERAT", ActOperat}, {"JUMP", -1, &kJumpMenu}, {"SEARCH", ActFind}, {}, {}}},
};
const FKeyMenu kEditMenu{kEditPages, 2, nullptr};
// SHELL (17-5): RUN, A<->a, CHAR
const FKeyPage kShellPage{{{"RUN", ActRun}, {"A\xE2\x87\x94" "a", ActCase}, {"CHAR", ActChar}, {}, {}, {}}};
const FKeyMenu kShellMenu{&kShellPage, 1, nullptr};
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNoneMenu{&kNonePage, 1, nullptr};
const FKeyPage kNamePage{{{}, {}, {}, {}, {"A\xE2\x87\x94" "a", ActCase}, {}}};
const FKeyMenu kNameMenu{&kNamePage, 1, nullptr};
const FKeyPage kCatPage{{{"INPUT", ActInput}, {}, {}, {}, {}, {"CAT", ActCat}}};
const FKeyMenu kCatMenu{&kCatPage, 1, nullptr};

enum Screen : int { List, Edit, Shell, Plot };
enum class Modal : std::uint8_t { None, Name, ListSearch, TextSearch, Line, Grid, Catalog };
enum class NameFor : std::uint8_t { New, SaveAs };
constexpr int ConfirmDelete = 1, ConfirmSaveRun = 2, ConfirmSaveExit = 3, ConfirmMigrate = 4;
constexpr int EditRows = 16, ShellRows = 14, Cols = ui::ScreenW / 8;
constexpr int DispW = 320, DispH = 160;                  // la tela 384 x 192 ridotta di 5/6
const char* const kRoot = "PICOCALC/CODE/PY";

// ---------------------------------------------------------------- evidenziazione di Python
enum class Tok : std::uint8_t { Plain, Keyword, String, Comment, Number };
const char* const kKeywords[] = {"False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def",
                                 "del", "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is",
                                 "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try", "while", "with", "yield"};
// state: 0 normale, 1/2 dentro una stringa su piu' righe con """ / '''
std::vector<Tok> highlight(const std::string& line, int& state) {
    std::vector<Tok> out(line.size(), Tok::Plain);
    std::size_t i = 0;
    while (i < line.size()) {
        if (state) {
            const char q = state == 1 ? '"' : '\'';
            const std::size_t e = line.find(std::string(3, q), i);
            const std::size_t stop = e == std::string::npos ? line.size() : e + 3;
            for (std::size_t k = i; k < stop; ++k) out[k] = Tok::String;
            if (e != std::string::npos) state = 0;
            i = stop;
            continue;
        }
        const char c = line[i];
        if (c == '#') { for (std::size_t k = i; k < line.size(); ++k) out[k] = Tok::Comment; break; }
        if (c == '"' || c == '\'') {
            if (line.compare(i, 3, std::string(3, c)) == 0) { state = c == '"' ? 1 : 2; for (std::size_t k = i; k < i + 3; ++k) out[k] = Tok::String; i += 3; continue; }
            std::size_t k = i + 1;
            while (k < line.size() && line[k] != c) k += line[k] == '\\' ? 2 : 1;
            const std::size_t stop = std::min(line.size(), k + 1);
            for (std::size_t m = i; m < stop; ++m) out[m] = Tok::String;
            i = stop;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            std::size_t k = i;
            while (k < line.size() && (std::isalnum(static_cast<unsigned char>(line[k])) || line[k] == '.' || line[k] == '_')) out[k++] = Tok::Number;
            i = k;
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            std::size_t k = i;
            while (k < line.size() && (std::isalnum(static_cast<unsigned char>(line[k])) || line[k] == '_')) ++k;
            const std::string w = line.substr(i, k - i);
            bool kw = false;
            for (const char* x : kKeywords) if (w == x) kw = true;
            if (kw) for (std::size_t m = i; m < k; ++m) out[m] = Tok::Keyword;
            i = k;
            continue;
        }
        ++i;
    }
    return out;
}
std::uint16_t tokColor(Tok t) {
    switch (t) {
    case Tok::Keyword: return rgb888To565(0, 60, 200);
    case Tok::Comment: return rgb888To565(0, 130, 40);
    case Tok::String: return rgb888To565(190, 0, 0);
    case Tok::Number: return rgb888To565(160, 0, 160);
    default: return Ink;
    }
}
std::size_t u8len(unsigned char c) noexcept { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }
std::size_t glyphCol(const std::string& s, std::size_t bytes) {
    std::size_t g = 0;
    for (std::size_t k = 0; k < bytes && k < s.size(); k += u8len(static_cast<unsigned char>(s[k]))) ++g;
    return g;
}

// ---------------------------------------------------------------- catalogo (17-9...17-11)
struct CatItem { const char* label; const char* text; };   // '\x01' = il cursore dopo l'inserimento
struct Category { const char* name; std::vector<CatItem> items; };
const std::vector<Category>& categories() {
    static const std::vector<Category> c = {
        {"Built-in", {{"abs()", "abs(\x01)"}, {"all()", "all(\x01)"}, {"and", "and "}, {"any()", "any(\x01)"}, {"bin()", "bin(\x01)"},
                      {"bool()", "bool(\x01)"}, {"break", "break"}, {"chr()", "chr(\x01)"}, {"class", "class \x01:\n  "}, {"complex()", "complex(\x01)"},
                      {"continue", "continue"}, {"def:return", "def \x01():\n  return "}, {"del", "del "}, {"dict()", "dict(\x01)"},
                      {"divmod()", "divmod(\x01)"}, {"elif", "elif \x01:"}, {"else", "else:"}, {"enumerate()", "enumerate(\x01)"},
                      {"eval()", "eval(\x01)"}, {"False", "False"}, {"filter()", "filter(\x01)"}, {"float()", "float(\x01)"},
                      {"for:range(,)", "for \x01 in range(,):\n  "}, {"for:range(,,)", "for \x01 in range(,,):\n  "}, {"from import", "from \x01 import "},
                      {"global", "global "}, {"hex()", "hex(\x01)"}, {"if\xC2\xB7" "and:else", "if \x01 and :\n  \nelse:\n  "},
                      {"if\xC2\xB7" "or:else", "if \x01 or :\n  \nelse:\n  "}, {"import", "import "}, {"in", "in "}, {"input()", "input(\x01)"},
                      {"int()", "int(\x01)"}, {"is", "is "}, {"isinstance()", "isinstance(\x01)"}, {"lambda", "lambda \x01:"}, {"len()", "len(\x01)"},
                      {"list()", "list(\x01)"}, {"map()", "map(\x01)"}, {"max()", "max(\x01)"}, {"min()", "min(\x01)"}, {"None", "None"},
                      {"not", "not "}, {"oct()", "oct(\x01)"}, {"or", "or "}, {"ord()", "ord(\x01)"}, {"pass", "pass"}, {"pow()", "pow(\x01)"},
                      {"print()", "print(\x01)"}, {"range()", "range(\x01)"}, {"return", "return "}, {"reversed()", "reversed(\x01)"},
                      {"round()", "round(\x01)"}, {"set()", "set(\x01)"}, {"sorted()", "sorted(\x01)"}, {"str()", "str(\x01)"},
                      {"sum()", "sum(\x01)"}, {"True", "True"}, {"try:except", "try:\n  \x01\nexcept:\n  "}, {"tuple()", "tuple(\x01)"},
                      {"type()", "type(\x01)"}, {"while", "while \x01:\n  "}, {"zip()", "zip(\x01)"}}},
        {"math", {{"from math import *", "from math import *"}, {"import math", "import math"}, {"acos()", "acos(\x01)"}, {"asin()", "asin(\x01)"},
                  {"atan()", "atan(\x01)"}, {"atan2()", "atan2(\x01)"}, {"ceil()", "ceil(\x01)"}, {"cos()", "cos(\x01)"}, {"cosh()", "cosh(\x01)"},
                  {"degrees()", "degrees(\x01)"}, {"e", "e"}, {"erf()", "erf(\x01)"}, {"exp()", "exp(\x01)"}, {"fabs()", "fabs(\x01)"},
                  {"factorial()", "factorial(\x01)"}, {"floor()", "floor(\x01)"}, {"fmod()", "fmod(\x01)"}, {"frexp()", "frexp(\x01)"},
                  {"gamma()", "gamma(\x01)"}, {"isclose()", "isclose(\x01)"}, {"isfinite()", "isfinite(\x01)"}, {"isinf()", "isinf(\x01)"},
                  {"isnan()", "isnan(\x01)"}, {"ldexp()", "ldexp(\x01)"}, {"lgamma()", "lgamma(\x01)"}, {"log()", "log(\x01)"},
                  {"log10()", "log10(\x01)"}, {"log2()", "log2(\x01)"}, {"modf()", "modf(\x01)"}, {"pi", "pi"}, {"pow()", "pow(\x01)"},
                  {"radians()", "radians(\x01)"}, {"sin()", "sin(\x01)"}, {"sinh()", "sinh(\x01)"}, {"sqrt()", "sqrt(\x01)"},
                  {"tan()", "tan(\x01)"}, {"tanh()", "tanh(\x01)"}, {"tau", "tau"}, {"trunc()", "trunc(\x01)"}}},
        {"random", {{"from random import *", "from random import *"}, {"import random", "import random"}, {"choice()", "choice(\x01)"},
                    {"getrandbits()", "getrandbits(\x01)"}, {"randint(,)", "randint(\x01,)"}, {"random()", "random()"},
                    {"randrange()", "randrange(\x01)"}, {"seed()", "seed(\x01)"}, {"uniform(,)", "uniform(\x01,)"}}},
        {"casioplot", {{"from casioplot import *", "from casioplot import *"}, {"clear_screen()", "clear_screen()"},
                       {"draw_string(,,)", "draw_string(\x01,,)"}, {"get_pixel(,)", "get_pixel(\x01,)"}, {"set_pixel(,)", "set_pixel(\x01,)"},
                       {"show_screen()", "show_screen()"}}},
        {"turtle", {{"from turtle import *", "from turtle import *"}, {"backward()", "backward(\x01)"}, {"begin_fill()", "begin_fill()"},
                    {"circle()", "circle(\x01)"}, {"clear()", "clear()"}, {"color()", "color(\x01)"}, {"done()", "done()"}, {"dot()", "dot(\x01)"},
                    {"end_fill()", "end_fill()"}, {"forward()", "forward(\x01)"}, {"goto(,)", "goto(\x01,)"}, {"heading()", "heading()"},
                    {"hideturtle()", "hideturtle()"}, {"home()", "home()"}, {"left()", "left(\x01)"}, {"pencolor()", "pencolor(\x01)"},
                    {"pendown()", "pendown()"}, {"pensize()", "pensize(\x01)"}, {"penup()", "penup()"}, {"position()", "position()"},
                    {"reset()", "reset()"}, {"right()", "right(\x01)"}, {"setheading()", "setheading(\x01)"}, {"showturtle()", "showturtle()"},
                    {"speed()", "speed(\x01)"}, {"write()", "write(\x01)"}}},
        {"matplotl", {{"import matplotl as plt", "import matplotl as plt"}, {"arrow(,,,)", "plt.arrow(\x01,,,)"}, {"axis()", "plt.axis(\x01)"},
                      {"bar(,)", "plt.bar(\x01,)"}, {"boxplot()", "plt.boxplot(\x01)"}, {"clf()", "plt.clf()"}, {"grid()", "plt.grid(\x01)"},
                      {"hist()", "plt.hist(\x01)"}, {"plot(,)", "plt.plot(\x01,)"}, {"scatter(,)", "plt.scatter(\x01,)"}, {"show()", "plt.show()"},
                      {"text(,,)", "plt.text(\x01,,)"}, {"title()", "plt.title(\x01)"}, {"xlabel()", "plt.xlabel(\x01)"}, {"ylabel()", "plt.ylabel(\x01)"}}},
        {"Symbol", {{"(", "("}, {")", ")"}, {"[", "["}, {"]", "]"}, {"{", "{"}, {"}", "}"}, {":", ":"}, {";", ";"}, {",", ","}, {"#", "#"},
                    {"'", "'"}, {"\"", "\""}, {"\\", "\\"}, {"_", "_"}, {"=", "="}, {"==", "=="}, {"!=", "!="}, {"<=", "<="}, {">=", ">="},
                    {"**", "**"}, {"//", "//"}, {"%", "%"}}},
    };
    return c;
}
std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
// All: tutte le voci in ordine alfabetico (senza i simboli)
const std::vector<CatItem>& allItems() {
    static const std::vector<CatItem> all = [] {
        std::vector<CatItem> v;
        for (const auto& c : categories()) if (std::strcmp(c.name, "Symbol") != 0) v.insert(v.end(), c.items.begin(), c.items.end());
        std::stable_sort(v.begin(), v.end(), [](const CatItem& a, const CatItem& b) { return lower(a.label) < lower(b.label); });
        return v;
    }();
    return all;
}

// ---------------------------------------------------------------- griglie: SYMBOL, CHAR, OPERAT
const std::vector<std::string> kSymbols = {"(", ")", "[", "]", "{", "}", ":", ";", ",", ".", "#", "'", "\"", "\\", "_", "@", "$", "?", "!", "`"};
const std::vector<std::string> kOperators = {"==", "!=", ">", "<", ">=", "<=", "=", "%", "|", "^", "&", "~", "//", "**", "+=", "-="};
const std::vector<std::string> kChars = {
    "{", "}", "[", "]", "(", ")", "<", ">", "&", "|", "^", "~", "!", "?", ":", ";", "#", "\\", "\"", "'",
    "%", "=", "+", "-", "*", "/", "_", "@", "$", "`",
    "\xCF\x80", "\xCE\xB8", "\xE2\x89\xA4", "\xE2\x89\xA5", "\xE2\x89\xA0", "\xC2\xB0", "\xC2\xB1", "\xC3\x97", "\xC3\xB7", "\xE2\x88\x9A",
    "\xE2\x88\x9E", "\xCE\xA3", "\xCE\xB1", "\xCE\xB2", "\xCE\xBB", "\xCE\xBC", "\xC3\xA0", "\xC3\xA8", "\xC3\xA9", "\xC3\xAC", "\xC3\xB2", "\xC3\xB9",
};
struct Grid {
    const std::vector<std::string>* items{&kSymbols};
    const char* title{""};
    int sel{0};
    static constexpr int Cols = 10;
    void open(const std::vector<std::string>& it, const char* t) { items = &it; title = t; sel = 0; }
    // 1: scelto, -1: chiusa, 0: aperta
    int key(const KeyEvent& ev) {
        const int n = static_cast<int>(items->size());
        if (ev.is(Key::Exit) || ev.is(Key::AC)) return -1;
        if (ev.is(Key::Exe) || ev.is(Key::F1)) return 1;
        if (ev.is(Key::Left)) sel = (sel + n - 1) % n;
        else if (ev.is(Key::Right)) sel = (sel + 1) % n;
        else if (ev.is(Key::Up)) sel = sel >= Cols ? sel - Cols : std::min(n - 1, sel + ((n - 1 - sel) / Cols) * Cols);
        else if (ev.is(Key::Down)) sel = sel + Cols < n ? sel + Cols : sel % Cols;
        return 0;
    }
    const std::string& current() const { return (*items)[static_cast<std::size_t>(sel)]; }
    void draw(gfx::Canvas& c) const {
        const int n = static_cast<int>(items->size());
        const int rows = (n + Cols - 1) / Cols;
        const gfx::Rect box{16, 40, ui::ScreenW - 32, 40 + rows * 22};
        ui::panel(c, box, Bg, Ink);
        ui::text(c, box.x + 8, box.y + 5, (std::string(title) + "  (EXE inserisce, EXIT chiude)").c_str(), Accent, font::Face::Small);
        const int cw = (box.w - 16) / Cols;
        for (int i = 0; i < n; ++i) {
            const int x = box.x + 8 + (i % Cols) * cw, y = box.y + 24 + (i / Cols) * 22;
            if (i == sel) c.rect(x, y, cw - 2, 20, Highlight, true);
            ui::textCenter(c, x + cw / 2 - 1, y + 2, (*items)[static_cast<std::size_t>(i)].c_str(), Ink);
        }
    }
};

// ---------------------------------------------------------------- tela di casioplot
// 384 x 192 a 16 bit (nella PSRAM se c'e'; i colori si arrotondano come sullo schermo della
// calcolatrice); sullo schermo ridotta di 5/6 con la priorita' all'inchiostro: di ogni gruppo
// di punti della tela vince quello piu' lontano dal bianco, cosi' le linee sottili restano.
class PlotCanvas final : public py::Canvas {
public:
    ~PlotCanvas() override { mem::free(px_); }
    bool used() const noexcept { return px_ != nullptr; }
    bool dirty() const noexcept { return dirty_; }
    void clearDirty() noexcept { dirty_ = false; }
    bool shown() const noexcept { return shown_; }
    void clearShown() noexcept { shown_ = false; }
    void setPixel(int x, int y, std::uint8_t r, std::uint8_t g, std::uint8_t b) override {
        if (x < 0 || y < 0 || x >= py::CanvasW || y >= py::CanvasH || !ensure()) return;
        px_[y * py::CanvasW + x] = gfx::rgb888To565(r, g, b);
        dirty_ = true;
    }
    bool getPixel(int x, int y, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) override {
        if (x < 0 || y < 0 || x >= py::CanvasW || y >= py::CanvasH) return false;
        if (!px_) { r = g = b = 255; return true; }
        const auto c = gfx::rgb565To888(px_[y * py::CanvasW + x]);
        r = c.r; g = c.g; b = c.b;
        return true;
    }
    void drawString(int x, int y, const std::string& s, std::uint8_t r, std::uint8_t g, std::uint8_t b, py::TextSize size) override {
        if (!ensure()) return;
        int adv = 0, h = 0;
        py::textCell(size == py::TextSize::Large ? py::TextSize::Medium : size, adv, h);
        const int w = std::max(1, static_cast<int>(font::glyphCount(s.c_str())) * adv);
        if (w > 4096) return;
        // il testo in una tela di prova (nero su bianco), poi i punti d'inchiostro col colore vero
        std::vector<std::uint16_t> tmp(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0xFFFF);
        try {
            gfx::Canvas view(tmp.data(), w, h);
            font::draw(view, size == py::TextSize::Small ? font::Face::Small : font::Face::Medium, 0, 0, s.c_str(), 0x0000);
        } catch (...) { return; }
        const std::uint16_t ink = gfx::rgb888To565(r, g, b);
        const int scale2 = size == py::TextSize::Large ? 3 : 2;            // "large": 1,5 volte (12 x 24)
        const int ow = w * scale2 / 2, oh = h * scale2 / 2;
        for (int yy = 0; yy < oh; ++yy) {
            const int sy = yy * 2 / scale2, ty = y + yy;
            if (ty < 0 || ty >= py::CanvasH) continue;
            for (int xx = 0; xx < ow; ++xx) {
                const int sx = xx * 2 / scale2, tx = x + xx;
                if (tx < 0 || tx >= py::CanvasW) continue;
                if (tmp[static_cast<std::size_t>(sy) * static_cast<std::size_t>(w) + static_cast<std::size_t>(sx)] == 0x0000) px_[ty * py::CanvasW + tx] = ink;
            }
        }
        dirty_ = true;
    }
    void clear() override {
        if (px_) std::fill(px_, px_ + py::CanvasW * py::CanvasH, 0xFFFF);
        dirty_ = true;
    }
    void show() override { shown_ = true; dirty_ = true; }
    void turtle(double x, double y, double heading, bool visible, std::uint8_t r, std::uint8_t g, std::uint8_t b) override {
        tx_ = x; ty_ = y; th_ = heading; tvis_ = visible; tcol_ = gfx::rgb888To565(r, g, b);
        haveTurtle_ = true;
    }
    void reset() {
        clear();
        dirty_ = false;
        haveTurtle_ = false;
        tvis_ = false;
    }
    // Disegno ridotto nello schermo, con l'angolo in alto a sinistra in (ox, oy).
    void draw(gfx::Canvas& c, int ox, int oy) const {
        c.rect(ox, oy, DispW, DispH, Bg, true);
        if (px_) {
            for (int dy = 0; dy < DispH; ++dy) {
                const int sy0 = dy * py::CanvasH / DispH, sy1 = std::max(sy0 + 1, (dy + 1) * py::CanvasH / DispH);
                for (int dx = 0; dx < DispW; ++dx) {
                    const int sx0 = dx * py::CanvasW / DispW, sx1 = std::max(sx0 + 1, (dx + 1) * py::CanvasW / DispW);
                    std::uint16_t best = 0xFFFF;
                    int bestInk = -1;
                    for (int sy = sy0; sy < sy1; ++sy)
                        for (int sx = sx0; sx < sx1; ++sx) {
                            const std::uint16_t v = px_[sy * py::CanvasW + sx];
                            const int ink = 3 * 63 - (((v >> 11) & 31) * 2 + ((v >> 5) & 63) + (v & 31) * 2);
                            if (ink > bestInk) { bestInk = ink; best = v; }
                        }
                    if (best != 0xFFFF) c.pixel(ox + dx, oy + dy, best);
                }
            }
        }
        if (haveTurtle_ && tvis_) {
            // freccia della tartaruga: punta nella direzione, coordinate della tela ridotte
            const double a = th_ * 3.14159265358979323846 / 180.0;
            const double cx = ox + tx_ * DispW / py::CanvasW, cy = oy + ty_ * DispH / py::CanvasH;
            const double fx = std::cos(a), fy = -std::sin(a);
            const int px1 = static_cast<int>(std::lround(cx + 7 * fx)), py1 = static_cast<int>(std::lround(cy + 7 * fy));
            const int px2 = static_cast<int>(std::lround(cx - 4 * fx - 4 * fy)), py2 = static_cast<int>(std::lround(cy - 4 * fy + 4 * fx));
            const int px3 = static_cast<int>(std::lround(cx - 4 * fx + 4 * fy)), py3 = static_cast<int>(std::lround(cy - 4 * fy - 4 * fx));
            c.line(px1, py1, px2, py2, tcol_);
            c.line(px2, py2, px3, py3, tcol_);
            c.line(px3, py3, px1, py1, tcol_);
        }
    }
private:
    bool ensure() noexcept {
        if (px_) return true;
        px_ = static_cast<std::uint16_t*>(mem::tryAlloc(mem::Policy::PREFER_PSRAM, py::CanvasW * py::CanvasH * 2, 4));
        if (!px_) return false;
        std::fill(px_, px_ + py::CanvasW * py::CanvasH, 0xFFFF);
        return true;
    }
    std::uint16_t* px_{nullptr};
    bool dirty_{false}, shown_{false};
    bool haveTurtle_{false}, tvis_{false};
    double tx_{0}, ty_{0}, th_{0};
    std::uint16_t tcol_{0};
};

// ---------------------------------------------------------------- file per import
// "" = la cartella dello script; "/lib/<nome>/..." = una libreria installata in LIB/PY.
class SdFiles final : public py::Files {
public:
    void set(files::FileSystem* fs, std::string folder, std::vector<std::pair<std::string, std::string>> libs) {
        fs_ = fs;
        folder_ = std::move(folder);
        libs_ = std::move(libs);
    }
    std::vector<std::string> sysPath() const {
        std::vector<std::string> p{""};
        for (const auto& l : libs_) p.push_back("/lib/" + l.first);
        p.push_back("/builtin");
        return p;
    }
    Kind stat(const std::string& path) override {
        const std::string real = map(path);
        if (real.empty() || !fs_) return Kind::None;
        code::Store st(fs_);
        if (st.isFolder(real)) return Kind::Dir;
        return st.exists(real) ? Kind::File : Kind::None;
    }
    bool read(const std::string& path, std::string& out) override {
        const std::string real = map(path);
        if (real.empty() || !fs_) return false;
        code::Store st(fs_);
        return st.readText(real, out, code::MaxEditBytes) == files::Status::Ok;
    }
private:
    std::string map(const std::string& path) const {
        if (path.find("..") != std::string::npos) return {};
        if (path.rfind("/lib/", 0) == 0) {
            const std::string rest = path.substr(5);
            const std::size_t s = rest.find('/');
            const std::string name = rest.substr(0, s);
            for (const auto& l : libs_) if (l.first == name) return s == std::string::npos ? l.second : l.second + rest.substr(s);
            return {};
        }
        if (path.empty() || path[0] == '/') return {};
        return folder_ + "/" + path;
    }
    files::FileSystem* fs_{nullptr};
    std::string folder_;
    std::vector<std::pair<std::string, std::string>> libs_;
};

struct Entry {
    std::string name;
    bool dir{false};
    std::uint32_t size{0};
};
} // namespace

struct PythonApp::View {
    ModeShell shell;
    Screen screen{List};
    Modal modal{Modal::None};
    NameFor nameFor{NameFor::New};
    std::vector<Entry> entries;
    SelectList list;
    std::string listMessage;                     // SD assente o illeggibile
    TextEditor editor{code::MaxEditBytes};
    std::string file;                            // script aperto, relativo a CODE/PY
    bool modified{false};
    std::size_t first{0};                        // prima riga visibile dell'editor
    int scroll{0};                               // prima colonna visibile
    LineEditor field{8};                         // NEW, SAVE-AS, SEARCH, LINE
    std::string lastFind;
    Grid grid;
    bool gridToShell{false};
    // catalogo
    int category{-1};                            // -1 All
    bool catList{false};                         // elenco delle categorie (F6 CAT)
    int catSel{0};
    std::string catPrefix;
    bool catToShell{false};
    // sessione
    PlotCanvas plot;
    SdFiles pyFiles;
    std::unique_ptr<py::Session> session;
    step::Runner runner;
    bool script{false};                          // gira uno script (non una riga della SHELL)
    bool needInit{false};                        // la SHELL e' stata lasciata: va inizializzata
    bool shownOnce{false};
    Screen origin{List};                         // da dove si e' arrivati alla SHELL
    LineEditor input{py::PromptColumns};
    std::string pending;                         // righe di un blocco della SHELL (dopo ':')
    int hl{-1};                                  // riga evidenziata della storia
    int hscroll{0};
    bool caseFlip{false};
    std::vector<py::ErrorFrame> frames;          // l'ultimo errore
    std::string runFile;                         // lo script eseguito (relativo a CODE/PY)
};

PythonApp::PythonApp() = default;
PythonApp::~PythonApp() = default;

namespace {
using V = PythonApp::View;
files::FileSystem* sd(Context& ctx) { return ctx.platform.files(); }
std::string folderPath(const std::string& rel) { return rel.empty() ? std::string(kRoot) : std::string(kRoot) + "/" + rel; }
std::string parentOf(const std::string& p) { const std::size_t s = p.rfind('/'); return s == std::string::npos ? std::string() : p.substr(0, s); }
std::string baseName(const std::string& p) { const std::size_t s = p.rfind('/'); return s == std::string::npos ? p : p.substr(s + 1); }
bool isPy(const std::string& n) { return n.size() >= 4 && lower(n.substr(n.size() - 3)) == ".py"; }
[[noreturn]] void storeError(Context& ctx, files::Status st) { throw MathError(code::message(st, sd(ctx))); }

void setListKeys(V& v) { v.shell.fkeys.set(v.entries.empty() ? &kEmptyMenu : &kListMenu); }
void refresh(Context& ctx, V& v) {
    v.entries.clear();
    v.list.items.clear();
    v.listMessage.clear();
    code::Store st(sd(ctx));
    const files::Status rs = st.ready();
    if (rs != files::Status::Ok) {
        v.listMessage = code::message(rs);
    } else {
        std::vector<code::Item> items;
        files::Status ls = st.list(folderPath(ctx.ws.python.folder), items, code::SortBy::Name);
        if (ls != files::Status::Ok && !ctx.ws.python.folder.empty()) {        // cartella sparita: si torna in CODE/PY
            ctx.ws.python.folder.clear();
            items.clear();
            ls = st.list(folderPath(""), items, code::SortBy::Name);
        }
        if (ls != files::Status::Ok) v.listMessage = code::message(ls);
        for (const auto& it : items)
            if (it.dir || isPy(it.name)) v.entries.push_back(Entry{it.name, it.dir, it.size});
        std::stable_sort(v.entries.begin(), v.entries.end(), [](const Entry& a, const Entry& b) {
            if (a.dir != b.dir) return a.dir;
            return lower(a.name) < lower(b.name);
        });
    }
    for (const auto& e : v.entries) v.list.items.push_back(e.dir ? "[" + e.name + "]" : e.name);
    v.list.clampSelection();
    const std::string last = baseName(ctx.ws.python.lastScript);
    if (parentOf(ctx.ws.python.lastScript) == ctx.ws.python.folder)
        for (std::size_t i = 0; i < v.entries.size(); ++i) if (!v.entries[i].dir && v.entries[i].name == last) v.list.selected = static_cast<int>(i);
    if (v.screen == List && v.modal == Modal::None) setListKeys(v);
}
const Entry* selectedEntry(V& v) {
    if (v.entries.empty()) return nullptr;
    return &v.entries[static_cast<std::size_t>(std::clamp(v.list.selected, 0, static_cast<int>(v.entries.size()) - 1))];
}
std::string relOf(Context& ctx, const std::string& name) { return ctx.ws.python.folder.empty() ? name : ctx.ws.python.folder + "/" + name; }

// PY-22: aprendo, CR+LF e CR -> LF e tabulazioni -> due spazi; salvando, LF -> CR+LF
std::string fromFile(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const char c = raw[i];
        if (c == '\r') { out += '\n'; if (i + 1 < raw.size() && raw[i + 1] == '\n') ++i; }
        else if (c == '\t') out += "  ";
        else out += c;
    }
    return out;
}
std::string toFile(const std::string& text) {
    std::string out;
    out.reserve(text.size() + text.size() / 16);
    for (char c : text) { if (c == '\n') out += "\r\n"; else out += c; }
    return out;
}
std::string loadScript(Context& ctx, const std::string& rel, std::size_t maxBytes = code::MaxEditBytes) {
    code::Store st(sd(ctx));
    std::string raw;
    const files::Status rs = st.readText(folderPath(rel), raw, maxBytes);
    if (rs == files::Status::TooLarge) throw MathError("Invalid Data Size");
    if (rs != files::Status::Ok) storeError(ctx, rs);
    return fromFile(raw);
}
void save(Context& ctx, V& v) {
    if (v.file.empty()) return;
    code::Store st(sd(ctx));
    const files::Status ws = st.writeText(folderPath(v.file), toFile(v.editor.text()));
    if (ws != files::Status::Ok) storeError(ctx, ws);
    v.modified = false;
}
void openEditor(Context& ctx, V& v, const std::string& rel) {
    const std::string text = loadScript(ctx, rel);
    if (!v.editor.setText(text)) throw MathError("Invalid Data Size");
    v.file = rel;
    v.modified = false;
    v.first = 0;
    v.scroll = 0;
    v.screen = Edit;
    v.modal = Modal::None;
    v.shell.fkeys.set(&kEditMenu);
    ctx.ws.python.lastScript = rel;
    ctx.markDirty();
}

// ---------------------------------------------------------------- sessione e SHELL
void preparePaths(Context& ctx, V& v, const std::string& folderRel) {
    std::vector<std::pair<std::string, std::string>> libs;
    if (files::FileSystem* fs = sd(ctx); fs && fs->status() == files::Status::Ok)
        for (const libs::Installed& l : libs::listInstalled(*fs, "py")) if (l.manifestOk) libs.emplace_back(l.manifest.name, l.root);
    v.pyFiles.set(sd(ctx), folderPath(folderRel), std::move(libs));
    v.session->setFiles(&v.pyFiles);
    v.session->setSysPath(v.pyFiles.sysPath());
}
void ensureSession(Context& ctx, V& v) {
    if (v.session) return;
    v.session = std::make_unique<py::Session>([&ctx] { return ctx.now(); }, &v.plot);   // std::bad_alloc -> Memory ERROR
    v.shownOnce = false;
}
// 17-17: un interprete nuovo; il disegno si cancella; la storia resta
void initShell(Context& ctx, V& v, bool message) {
    ensureSession(ctx, v);
    if (v.needInit) {
        if (!v.session->restart()) { v.session.reset(); ensureSession(ctx, v); }
        v.plot.reset();
        if (message) v.session->write("SHELL Initialized\n", 18);
    }
    v.needInit = false;
    v.pending.clear();
}
void startRun(Context& ctx, V& v, const std::string& text, const std::string& rel, Screen origin) {
    v.needInit = v.session != nullptr;                    // ogni RUN parte da una SHELL nuova
    initShell(ctx, v, false);
    preparePaths(ctx, v, parentOf(rel));
    v.plot.clearDirty();
    v.plot.clearShown();
    v.frames.clear();
    v.runFile = rel;
    v.session->runScript(text, baseName(rel));
    v.runner.reset();
    v.runner.start(*v.session, step::Runner::Config{64000, 25});
    v.script = true;
    v.origin = origin;
    v.screen = Shell;
    v.hl = -1;
    v.shownOnce = true;
    v.shell.fkeys.set(&kNoneMenu);
}
void showShell(Context& ctx, V& v, Screen origin) {
    const bool first = v.session == nullptr || !v.shownOnce;
    initShell(ctx, v, !first);
    preparePaths(ctx, v, origin == Edit ? parentOf(v.file) : ctx.ws.python.folder);
    v.shownOnce = true;
    v.origin = origin;
    v.screen = Shell;
    v.hl = -1;
    v.shell.fkeys.set(&kShellMenu);
}
void leaveShell(Context& ctx, V& v) {
    v.needInit = true;                                    // 17-17: lasciando la SHELL si inizializza
    v.pending.clear();
    v.hl = -1;
    if (v.origin == Edit && !v.file.empty()) {
        // QP20: un errore nello script aperto porta il cursore sulla sua riga
        for (const auto& f : v.frames)
            if (f.file == baseName(v.file) && f.line > 0) {
                (void)v.editor.gotoLine(static_cast<std::size_t>(f.line));
                break;
            }
        v.screen = Edit;
        v.shell.fkeys.set(&kEditMenu);
    } else {
        v.screen = List;
        refresh(ctx, v);
        setListKeys(v);
    }
}
std::string promptText(const std::string& line) {
    for (const char* p : {">>> ", "... "}) if (line.rfind(p, 0) == 0) return line.substr(4);
    return line;
}

// ---------------------------------------------------------------- inserimento di testo
// '\x01' segna il cursore; le righe dopo la prima prendono il rientro della riga del cursore
void insertSnippet(V& v, std::string text, bool toShell) {
    if (toShell) {
        const std::size_t nl = text.find('\n');                // nella SHELL solo la prima riga (17-8)
        if (nl != std::string::npos) text = text.substr(0, nl);
        const std::size_t mark = text.find('\x01');
        std::string clean = text;
        if (mark != std::string::npos) clean.erase(mark, 1);
        v.input.insert(clean);
        if (mark != std::string::npos)
            for (std::size_t k = 0, n = font::glyphCount(clean.substr(mark).c_str()); k < n; ++k) (void)v.input.key(KeyEvent{Key::Left});
        return;
    }
    TextEditor& e = v.editor;
    const std::string& cur = e.line(e.cursorLine());
    std::size_t ind = 0;
    while (ind < cur.size() && cur[ind] == ' ') ++ind;
    const std::string indent(ind, ' ');
    std::string out;
    std::size_t markLine = 0, markCol = 0, line = 0, col = 0;
    bool marked = false;
    for (char ch : text) {
        if (ch == '\x01') { markLine = line; markCol = col; marked = true; continue; }
        if (ch == '\n') { out += '\n' + indent; ++line; col = indent.size(); continue; }
        out += ch;
        ++col;
    }
    const std::size_t l0 = e.cursorLine(), c0 = e.cursorColumn();
    if (!e.insert(out)) throw MathError("Memory ERROR: script troppo grande");
    v.modified = true;
    if (marked) e.moveTo(l0 + markLine, markLine == 0 ? c0 + markCol : markCol);
}
void typeText(V& v, const std::string& s, bool toShell) {
    if (toShell) { v.input.insert(s); return; }
    if (!v.editor.insert(s)) throw MathError("Memory ERROR: script troppo grande");
    v.modified = true;
}
// PY-20: dopo ":" due spazi in piu', altrimenti lo stesso rientro
void newlineIndent(V& v) {
    TextEditor& e = v.editor;
    const std::string cur = e.line(e.cursorLine());
    std::size_t ind = 0;
    while (ind < cur.size() && cur[ind] == ' ') ++ind;
    std::string head = cur.substr(0, e.cursorColumn());
    while (!head.empty() && head.back() == ' ') head.pop_back();
    if (!head.empty() && head.back() == ':') ind += 2;
    if (!e.newline() || !e.insert(std::string(std::min<std::size_t>(ind, 200), ' '))) throw MathError("Memory ERROR: script troppo grande");
    v.modified = true;
}
KeyEvent flipped(const V& v, KeyEvent ev) {
    if (v.caseFlip && ev.key == Key::Char && std::isalpha(static_cast<unsigned char>(ev.ch)))
        ev.ch = static_cast<char>(std::isupper(static_cast<unsigned char>(ev.ch)) ? std::tolower(static_cast<unsigned char>(ev.ch)) : std::toupper(static_cast<unsigned char>(ev.ch)));
    return ev;
}

// ---------------------------------------------------------------- catalogo e finestre
std::vector<const CatItem*> catalogItems(const V& v) {
    std::vector<const CatItem*> out;
    const std::vector<CatItem>& src = v.category < 0 ? allItems() : categories()[static_cast<std::size_t>(v.category)].items;
    const std::string p = lower(v.catPrefix);
    for (const auto& it : src) if (p.empty() || lower(it.label).rfind(p, 0) == 0) out.push_back(&it);
    return out;
}
void openCatalog(V& v, bool toShell) {
    v.modal = Modal::Catalog;
    v.catToShell = toShell;
    v.catList = false;
    v.catPrefix.clear();
    v.catSel = 0;
    v.shell.fkeys.set(&kCatMenu);
}
void closeModal(V& v) {
    v.modal = Modal::None;
    v.shell.fkeys.set(v.screen == Edit ? &kEditMenu : v.screen == Shell ? &kShellMenu : v.entries.empty() ? &kEmptyMenu : &kListMenu);
}
void openField(V& v, Modal m, std::size_t max, const std::string& text = {}) {
    v.modal = m;
    v.field = LineEditor(max);
    if (!text.empty()) v.field.set(text);
    v.shell.fkeys.set(m == Modal::Name ? &kNameMenu : &kNoneMenu);
}
void openGrid(V& v, const std::vector<std::string>& items, const char* title, bool toShell) {
    v.grid.open(items, title);
    v.gridToShell = toShell;
    v.modal = Modal::Grid;
}

void offerMigration(Context& ctx, V& v) {
    if (ctx.ws.python.migrationOffered) return;
    files::FileSystem* flash = ctx.platform.internalFiles();
    files::FileSystem* card = sd(ctx);
    const bool any = (flash && code::Store::hasLegacy(*flash, true)) || (card && card->status() == files::Status::Ok && code::Store::hasLegacy(*card, true));
    if (!any) return;
    v.shell.confirm.open("Script .py della v1.17.0 in PICOCALC/PY: convertirli in CODE/PY? (originali tenuti)", ConfirmMigrate);
}
void migrate(Context& ctx, V& v) {
    code::Store st(sd(ctx));
    if (st.ready() != files::Status::Ok) throw MathError(code::message(files::Status::NoCard));
    int converted = 0;
    if (files::FileSystem* flash = ctx.platform.internalFiles()) converted += st.migrate(*flash, false, true).converted;
    if (files::FileSystem* card = sd(ctx)) converted += st.migrate(*card, false, true).converted;
    refresh(ctx, v);
    ctx.toast("Convertiti " + std::to_string(converted) + " script in CODE/PY");
}

// ---------------------------------------------------------------- tasti delle finestre
// true se una finestra ha usato il tasto
bool modalKey(Context& ctx, V& v, const KeyEvent& evIn, const KeyEvent& ev) {
    switch (v.modal) {
    case Modal::Name: {
        if (v.shell.fkeys.key(evIn, false) == ActCase) { v.caseFlip = !v.caseFlip; return true; }
        if (evIn.is(Key::Exit) || evIn.is(Key::AC)) { closeModal(v); return true; }
        if (evIn.is(Key::Exe)) {
            const std::string name = v.field.text();
            if (!code::pythonName(name)) throw MathError("Nome non valido: 1-8 lettere e cifre, non una cifra all'inizio ne' una parola riservata");
            code::Store st(sd(ctx));
            const files::Status rs = st.ready();
            if (rs != files::Status::Ok) storeError(ctx, rs);
            const std::string base = v.nameFor == NameFor::SaveAs ? parentOf(v.file) : ctx.ws.python.folder;
            const std::string rel = (base.empty() ? std::string() : base + "/") + name + ".py";
            // gia' usato, senza distinguere le maiuscole (17-2; FAT non le distingue)
            std::vector<code::Item> items;
            (void)st.list(folderPath(base), items, code::SortBy::Name);
            for (const auto& it : items)
                if (lower(it.name) == lower(name + ".py")) throw MathError("Nome gia' usato: " + it.name);
            const files::Status ws = st.writeText(folderPath(rel), v.nameFor == NameFor::SaveAs ? toFile(v.editor.text()) : std::string());
            if (ws != files::Status::Ok) storeError(ctx, ws);
            v.modal = Modal::None;
            v.caseFlip = false;
            if (v.nameFor == NameFor::SaveAs) {
                v.file = rel;
                v.modified = false;
                ctx.ws.python.lastScript = rel;
                ctx.markDirty();
                v.shell.fkeys.set(&kEditMenu);
                ctx.toast("Salvato " + baseName(rel));
            } else {
                refresh(ctx, v);
                openEditor(ctx, v, rel);
            }
            return true;
        }
        if (ev.key == Key::Char && !std::isalnum(static_cast<unsigned char>(ev.ch))) return true;   // solo lettere e cifre
        (void)v.field.key(ev);
        return true;
    }
    case Modal::ListSearch: case Modal::TextSearch: case Modal::Line: {
        if (evIn.is(Key::Exit) || evIn.is(Key::AC)) { closeModal(v); return true; }
        if (evIn.is(Key::Exe)) {
            const std::string t = v.field.text();
            const Modal m = v.modal;
            closeModal(v);
            if (t.empty()) return true;
            if (m == Modal::ListSearch) {
                for (std::size_t i = 0; i < v.entries.size(); ++i)
                    if (lower(v.entries[i].name).rfind(lower(t), 0) == 0) { v.list.selected = static_cast<int>(i); return true; }
                throw MathError("Not Found");
            }
            if (m == Modal::Line) {
                const std::size_t n = static_cast<std::size_t>(std::strtoul(t.c_str(), nullptr, 10));
                if (n == 0 || !v.editor.gotoLine(n)) throw MathError("Riga non valida (1-" + std::to_string(v.editor.lineCount()) + ")");
                return true;
            }
            // SEARCH dal punto dopo il cursore, poi da capo (SEARCH di nuovo: la seguente)
            v.lastFind = t;
            TextEditor& e = v.editor;
            const std::size_t lines = e.lineCount();
            for (std::size_t k = 0; k <= lines; ++k) {
                const std::size_t l = (e.cursorLine() + k) % lines;
                const std::string& s = e.line(l);
                const std::size_t from = k == 0 ? e.cursorColumn() + 1 : 0;
                if (from > s.size()) continue;
                const std::size_t at = s.find(t, from);
                if (at == std::string::npos || (k == lines && at >= e.cursorColumn())) continue;
                e.moveTo(l, at);
                return true;
            }
            throw MathError("Not Found");
        }
        if (v.modal == Modal::Line && evIn.key == Key::Char && !std::isdigit(static_cast<unsigned char>(evIn.ch))) return true;
        (void)v.field.key(v.modal == Modal::Line ? evIn : ev);
        return true;
    }
    case Modal::Grid: {
        const int r = v.grid.key(evIn);
        if (r == 0) return true;
        const std::string s = v.grid.current();
        closeModal(v);
        if (r == 1) typeText(v, s, v.gridToShell);
        return true;
    }
    case Modal::Catalog: {
        const int a = v.shell.fkeys.key(evIn, false);
        if (v.catList) {
            const int n = static_cast<int>(categories().size()) + 1;
            if (evIn.is(Key::Exit) || a == ActCat) { v.catList = false; return true; }
            if (evIn.is(Key::Up)) v.catSel = (v.catSel + n - 1) % n;
            else if (evIn.is(Key::Down)) v.catSel = (v.catSel + 1) % n;
            else if (evIn.is(Key::Exe) || a == ActInput) { v.category = v.catSel - 1; v.catList = false; v.catPrefix.clear(); v.catSel = 0; }
            return true;
        }
        if (evIn.is(Key::Exit) || evIn.is(Key::AC)) { closeModal(v); return true; }
        if (a == ActCat) { v.catList = true; v.catSel = v.category + 1; return true; }
        const auto items = catalogItems(v);
        const int n = static_cast<int>(items.size());
        if (evIn.is(Key::Exe) || a == ActInput) {
            if (n == 0) return true;
            const std::string text = items[static_cast<std::size_t>(std::clamp(v.catSel, 0, n - 1))]->text;
            const bool toShell = v.catToShell;
            closeModal(v);
            insertSnippet(v, text, toShell);
            return true;
        }
        if (evIn.is(Key::Up) && n) { v.catSel = (v.catSel + n - 1) % n; return true; }
        if (evIn.is(Key::Down) && n) { v.catSel = (v.catSel + 1) % n; return true; }
        // ricerca per le prime lettere, fino a 8 (non tra i simboli)
        const bool symbols = v.category >= 0 && std::strcmp(categories()[static_cast<std::size_t>(v.category)].name, "Symbol") == 0;
        if (evIn.is(Key::Del) && !v.catPrefix.empty()) { v.catPrefix.pop_back(); v.catSel = 0; return true; }
        if (!symbols && evIn.key == Key::Char && (std::isalnum(static_cast<unsigned char>(evIn.ch)) || evIn.ch == '_') && v.catPrefix.size() < 8) {
            v.catPrefix += evIn.ch;
            v.catSel = 0;
        }
        return true;
    }
    default: return false;
    }
}
} // namespace

void PythonApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    v_->editor.setWrap(false);
    refresh(ctx, *v_);
    setListKeys(*v_);
    offerMigration(ctx, *v_);
}
void PythonApp::leave(Context& ctx) {
    if (v_ && v_->screen == Edit && v_->modified) { try { save(ctx, *v_); } catch (...) {} }
    v_.reset();                                   // la sessione (heap di MicroPython) e la storia si liberano qui
}
std::string PythonApp::screenName() const {
    if (!v_) return "closed";
    switch (v_->modal) {
    case Modal::Name: return "name";
    case Modal::ListSearch: case Modal::TextSearch: return "search";
    case Modal::Line: return "line";
    case Modal::Grid: return "grid";
    case Modal::Catalog: return "catalog";
    default: break;
    }
    if (v_->screen == Shell) return v_->session && v_->session->waitingInput() ? "input" : v_->runner.running() ? "run" : "shell";
    static const char* const n[] = {"list", "edit", "shell", "plot"};
    return n[v_->screen];
}
bool PythonApp::tick(Context& ctx) {
    if (!v_ || !v_->runner.running()) return false;
    View& v = *v_;
    v.runner.tick([&ctx] { return ctx.now(); });
    const bool waiting = v.session && v.session->waitingInput();
    // show_screen() (anche dalla SHELL): il disegno; input() torna alla SHELL (17-23)
    if (v.plot.shown()) {
        v.plot.clearShown();
        v.screen = Plot;
        v.shell.fkeys.set(&kNoneMenu);
    }
    if (waiting && v.screen == Plot) v.screen = Shell;
    if (!v.runner.running()) {
        v.frames = v.session ? v.session->errorFrames() : std::vector<py::ErrorFrame>{};
        const py::Outcome out = v.session ? v.session->outcome() : py::Outcome::Ok;
        const bool clean = out == py::Outcome::Ok || out == py::Outcome::Exit;
        // alla fine di uno script che ha disegnato si mostra il disegno, salvo un errore o AC (il messaggio nella SHELL)
        if (v.script && v.plot.dirty() && clean) v.screen = Plot;
        else if (v.screen == Plot && !clean) v.screen = Shell;
        v.script = false;
        v.shell.fkeys.set(v.screen == Plot ? &kNoneMenu : &kShellMenu);
    } else if (waiting && v.screen == Shell) {
        v.shell.fkeys.set(&kShellMenu);
    }
    return true;
}

void PythonApp::key(Context& ctx, const KeyEvent& evIn) {
    if (!v_) enter(ctx);
    View& v = *v_;
    // Conferme: Si' (F1/EXE) e No (F6/EXIT) hanno entrambi un effetto (non salvare, non convertire)
    if (v.shell.confirm.active()) {
        const int answer = v.shell.confirm.key(evIn);
        if (answer < 0) return;
        const int tag = v.shell.confirm.tag();
        const bool yes = answer == 1;
        v.shell.confirm.close();
        if (tag == ConfirmDelete && yes) {
            if (const Entry* e = selectedEntry(v)) {
                code::Store st(sd(ctx));
                const files::Status rs = st.remove(folderPath(relOf(ctx, e->name)));
                if (rs != files::Status::Ok) storeError(ctx, rs);
                refresh(ctx, v);
                setListKeys(v);
            }
        } else if (tag == ConfirmSaveRun && yes) {
            save(ctx, v);
            startRun(ctx, v, v.editor.text(), v.file, Edit);
        } else if (tag == ConfirmSaveExit) {
            if (yes) save(ctx, v);
            v.modified = false;
            v.screen = List;
            refresh(ctx, v);
            setListKeys(v);
        } else if (tag == ConfirmMigrate) {
            ctx.ws.python.migrationOffered = true;
            ctx.markDirty();
            if (yes) migrate(ctx, v);
        }
        return;
    }
    if (v.shell.modalKey(evIn, [](int, bool) {}, [](int) {}, [](int, int) {})) return;
    const KeyEvent ev = flipped(v, evIn);
    if (modalKey(ctx, v, evIn, ev)) return;
    // CATALOG: SHIFT+4 o OPTN nell'editor e nella SHELL
    const bool catalogKey = evIn.is(Key::Optn) || (ctx.shift() && evIn.isChar('4'));
    switch (v.screen) {
    case List: {
        const int a = v.shell.fkeys.key(evIn, ctx.shift());
        const Entry* e = selectedEntry(v);
        if (a == ActNew) {
            code::Store st(sd(ctx));
            const files::Status rs = st.ready();
            if (rs != files::Status::Ok) storeError(ctx, rs);
            v.nameFor = NameFor::New;
            v.caseFlip = false;
            openField(v, Modal::Name, 8);
            return;
        }
        if (a == ActShell) { showShell(ctx, v, List); return; }
        if (evIn.is(Key::Exit)) {
            if (!ctx.ws.python.folder.empty()) { ctx.ws.python.folder = parentOf(ctx.ws.python.folder); ctx.markDirty(); refresh(ctx, v); return; }
            ctx.home();
            return;
        }
        if (!e) { (void)v.list.key(evIn); return; }
        if (e->dir && (a == ActOpen || a == ActRun || evIn.is(Key::Exe))) {
            ctx.ws.python.folder = relOf(ctx, e->name);
            ctx.markDirty();
            v.list.selected = 0;
            refresh(ctx, v);
            return;
        }
        if (a == ActRun) {
            const std::string rel = relOf(ctx, e->name);
            ctx.ws.python.lastScript = rel;
            ctx.markDirty();
            startRun(ctx, v, loadScript(ctx, rel, 1024u * 1024u), rel, List);
            return;
        }
        if (a == ActOpen || evIn.is(Key::Exe)) { openEditor(ctx, v, relOf(ctx, e->name)); return; }
        if (a == ActDelete) { v.shell.confirm.open("Eliminare " + e->name + "?", ConfirmDelete); return; }
        if (a == ActSearch) { openField(v, Modal::ListSearch, 8); return; }
        (void)v.list.key(evIn);
        return;
    }
    case Edit: {
        const int a = v.shell.fkeys.key(evIn, false);
        if (a == ActRun) {
            if (v.modified) { v.shell.confirm.open("Salvare ed eseguire?", ConfirmSaveRun); return; }
            startRun(ctx, v, v.editor.text(), v.file, Edit);
            return;
        }
        if (a == ActSave) { save(ctx, v); v.shell.fkeys.set(&kEditMenu); ctx.toast("Salvato " + baseName(v.file)); return; }
        if (a == ActSaveAs) { v.nameFor = NameFor::SaveAs; v.caseFlip = false; openField(v, Modal::Name, 8); return; }
        if (a == ActSymbol) { openGrid(v, kSymbols, "SYMBOL", false); return; }
        if (a == ActChar) { openGrid(v, kChars, "CHAR", false); return; }
        if (a == ActOperat) { openGrid(v, kOperators, "OPERAT", false); return; }
        if (a == ActCase) { v.caseFlip = !v.caseFlip; return; }
        if (a == ActFind) { openField(v, Modal::TextSearch, 64, v.lastFind); return; }
        if (a == ActTop) { v.editor.top(); v.shell.fkeys.set(&kEditMenu); return; }
        if (a == ActBottom) { v.editor.bottom(); v.shell.fkeys.set(&kEditMenu); return; }
        if (a == ActLine) { openField(v, Modal::Line, 6); return; }
        static const char* const kBlocks[] = {"if \x01:\n  ", "if \x01:\n  \nelse:\n  ", "if \x01:\n  \nelif :\n  \nelse:\n  ",
                                              "for i in \x01:\n  ", "for i in range(\x01):\n  ", "while \x01:\n  "};
        if (a >= ActIf && a <= ActWhile) { insertSnippet(v, kBlocks[a - ActIf], false); v.shell.fkeys.set(&kEditMenu); return; }
        if (a != FKeyBar::None) return;
        if (catalogKey) { openCatalog(v, false); return; }
        if (evIn.is(Key::Exit)) {
            if (v.modified) { v.shell.confirm.open("Salvare le modifiche a " + baseName(v.file) + "?", ConfirmSaveExit); return; }
            v.screen = List;
            refresh(ctx, v);
            setListKeys(v);
            return;
        }
        if (evIn.is(Key::Exe)) {
            if (ctx.shift()) {                                   // SHIFT+EXE: a capo senza rientro
                if (!v.editor.newline()) throw MathError("Memory ERROR: script troppo grande");
                v.modified = true;
            } else {
                newlineIndent(v);
            }
            return;
        }
        if (evIn.key == Key::Char && evIn.ch == '\t') { typeText(v, "  ", false); return; }
        if (v.editor.key(ev, &ctx.textClipboard)) v.modified = true;
        return;
    }
    case Plot:
        // EXIT, AC, SHIFT+EXIT tornano alla SHELL; durante lo script un tasto torna alla SHELL e AC lo ferma
        if (v.runner.running()) {
            if (evIn.is(Key::AC)) v.session->interrupt();
            v.screen = Shell;
            v.shell.fkeys.set(v.session->waitingInput() ? &kShellMenu : &kNoneMenu);
            return;
        }
        if (evIn.is(Key::Exit) || evIn.is(Key::Exe) || evIn.is(Key::AC)) { v.screen = Shell; v.shell.fkeys.set(&kShellMenu); }
        return;
    case Shell: {
        if (evIn.is(Key::AC) && v.runner.running()) { v.session->interrupt(); return; }   // KeyboardInterrupt
        if (v.runner.running() && !v.session->waitingInput()) return;
        const int a = v.shell.fkeys.key(evIn, false);
        if (a == ActCase) { v.caseFlip = !v.caseFlip; return; }
        if (a == ActChar) { openGrid(v, kChars, "CHAR", true); return; }
        if (catalogKey) { openCatalog(v, true); return; }
        const auto& lines = v.session->console();
        const int n = static_cast<int>(lines.size()) - (!lines.empty() && lines.back().empty() ? 1 : 0);
        // storia: evidenziazione, scorrimento orizzontale, copia nella riga di comando (17-15)
        if (evIn.is(Key::Up) && n > 0) { v.hl = v.hl < 0 ? n - 1 : std::max(0, v.hl - 1); v.hscroll = 0; return; }
        if (evIn.is(Key::Down) && v.hl >= 0) { ++v.hl; v.hscroll = 0; if (v.hl >= n) v.hl = -1; return; }
        if (v.hl >= 0 && (evIn.is(Key::Left) || evIn.is(Key::Right))) {
            const std::string& l = lines[static_cast<std::size_t>(v.hl)];
            const int len = static_cast<int>(glyphCol(l, l.size()));
            v.hscroll = std::clamp(v.hscroll + (evIn.is(Key::Right) ? 8 : -8), 0, std::max(0, len - Cols + 1));
            return;
        }
        if (v.hl >= 0 && (evIn.is(Key::Exe) || a == ActRun)) {
            v.input.set(promptText(lines[static_cast<std::size_t>(v.hl)]).substr(0, py::PromptColumns));
            v.hl = -1;
            return;
        }
        if (evIn.is(Key::Exe) || a == ActRun) {
            const std::string line = v.input.text();
            v.input.clear();
            if (v.session->waitingInput()) { v.session->provideInput(line); return; }
            const std::string text = v.pending.empty() ? line : v.pending + "\n" + line;
            v.session->write(v.pending.empty() ? ">>> " : "... ", 4);
            v.session->write(line.data(), line.size());
            v.session->write("\n", 1);
            if (!line.empty() && v.session->needsMoreInput(text)) { v.pending = text; return; }
            v.pending.clear();
            if (text.empty()) return;
            v.session->runLine(text);
            v.frames.clear();
            v.runner.reset();
            v.runner.start(*v.session, step::Runner::Config{64000, 25});
            return;
        }
        if (evIn.is(Key::Exit) && !v.session->waitingInput()) { leaveShell(ctx, v); return; }
        if (v.hl >= 0 && evIn.key == Key::Char) v.hl = -1;
        (void)v.input.key(ev);
        return;
    }
    }
}

void PythonApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "PYTHON");
    const int top = ui::ContentTop;
    switch (v.screen) {
    case List: {
        drawModeHeader(c, ctx.ws.python.folder.empty() ? std::string("CODE/PY") : "CODE/PY/" + ctx.ws.python.folder);
        if (!v.listMessage.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, v.listMessage.c_str(), Error);
        else if (v.entries.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, "Nessuno script: F3 NEW, F4 SHELL", Muted);
        else {
            v.list.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 18}, 20);
            // i byte a destra (17-1)
            const int first = v.list.first();
            for (int r = 0; r < 13 && first + r < static_cast<int>(v.entries.size()); ++r) {
                const Entry& e = v.entries[static_cast<std::size_t>(first + r)];
                if (e.dir) continue;
                const bool sel = first + r == v.list.selected;
                ui::textRight(c, ui::ScreenW - 6, top + 18 + r * 20 + 4, std::to_string(e.size).c_str(), sel ? SelectInk : Muted, font::Face::Small);
            }
        }
        break;
    }
    case Edit: {
        TextEditor& e = v.editor;
        drawModeHeader(c, baseName(v.file) + (v.modified ? " *" : "") + (v.caseFlip ? "  [A]" : ""));
        char pos[40];
        std::snprintf(pos, sizeof pos, "%zu/%zu", e.cursorLine() + 1, e.lineCount());
        ui::textRight(c, ui::ScreenW - 6, top + 3, pos, Muted, font::Face::Small);
        if (e.cursorLine() < v.first) v.first = e.cursorLine();
        if (e.cursorLine() >= v.first + EditRows) v.first = e.cursorLine() - EditRows + 1;
        const std::string& curLine = e.line(e.cursorLine());
        const int cc = static_cast<int>(glyphCol(curLine, e.cursorColumn()));
        if (cc < v.scroll) v.scroll = cc;
        if (cc >= v.scroll + Cols) v.scroll = cc - Cols + 1;
        int state = 0;
        for (std::size_t l = 0; l < v.first && l < e.lineCount(); ++l) (void)highlight(e.line(l), state);
        for (int r = 0; r < EditRows && v.first + static_cast<std::size_t>(r) < e.lineCount(); ++r) {
            const std::size_t li = v.first + static_cast<std::size_t>(r);
            const std::string& line = e.line(li);
            const auto cls = highlight(line, state);
            const int y = top + 18 + r * 16;
            int g = 0;
            for (std::size_t k = 0; k < line.size(); ++g) {
                const std::size_t n = std::min(u8len(static_cast<unsigned char>(line[k])), line.size() - k);
                if (g >= v.scroll + Cols) break;
                if (g >= v.scroll) font::draw(c, font::Face::Medium, (g - v.scroll) * 8, y, line.substr(k, n).c_str(), tokColor(cls[k]));
                k += n;
            }
            if (li == e.cursorLine()) c.vLine((cc - v.scroll) * 8, y + 1, 14, Cursor);
        }
        break;
    }
    case Plot:
        v.plot.draw(c, 0, top + (ui::ContentBottom - top - DispH) / 2);
        break;
    case Shell: {
        const bool busy = v.runner.running() && !(v.session && v.session->waitingInput());
        drawModeHeader(c, std::string("SHELL") + (v.caseFlip ? "  [A]" : "") + (busy ? "  AC: KeyboardInterrupt" : ""));
        if (v.session) {
            const auto& lines = v.session->console();
            const int n = static_cast<int>(lines.size()) - (!lines.empty() && lines.back().empty() ? 1 : 0);
            int from = std::max(0, n - ShellRows);
            if (v.hl >= 0 && v.hl < from) from = v.hl;
            for (int i = from; i < n && i < from + ShellRows; ++i) {
                const std::string& l = lines[static_cast<std::size_t>(i)];
                const int y = top + 18 + (i - from) * 16;
                const bool hl = i == v.hl;
                if (hl) c.rect(0, y, ui::ScreenW, 16, SelectSoft, true);
                // la riga evidenziata scorre di lato; le altre si tagliano
                std::size_t k = 0;
                for (int skip = hl ? v.hscroll : 0; skip > 0 && k < l.size(); --skip) k += u8len(static_cast<unsigned char>(l[k]));
                ui::textFit(c, 2, y, l.substr(std::min(k, l.size())), ui::ScreenW - 4, v.session->consoleError(static_cast<std::size_t>(i)) ? Error : Ink);
            }
        }
        const int y = top + 18 + ShellRows * 16 + 2;
        const bool idle = !v.runner.running() || (v.session && v.session->waitingInput());
        if (idle) {
            ui::text(c, 2, y, v.session && v.session->waitingInput() ? "?" : v.pending.empty() ? ">>>" : "...", Accent);
            v.input.draw(c, 34, y, ui::ScreenW - 36, Ink);
        }
        break;
    }
    }
    // finestre
    if (v.modal == Modal::Name || v.modal == Modal::ListSearch || v.modal == Modal::TextSearch || v.modal == Modal::Line) {
        const gfx::Rect box{24, 110, ui::ScreenW - 48, 64};
        ui::panel(c, box, Bg, Ink);
        const char* title = v.modal == Modal::Name ? (v.nameFor == NameFor::New ? "Nome del nuovo file (max 8)" : "Salva come (max 8)")
                          : v.modal == Modal::Line ? "Vai alla riga" : "Cerca";
        ui::text(c, box.x + 8, box.y + 6, title, Accent, font::Face::Small);
        v.field.draw(c, box.x + 8, box.y + 28, box.w - 16 - (v.modal == Modal::Name ? 40 : 0), Ink);
        if (v.modal == Modal::Name) {
            ui::text(c, box.x + box.w - 36, box.y + 28, ".py", Muted);
            if (v.caseFlip) ui::text(c, box.x + box.w - 30, box.y + 6, "[A]", Muted, font::Face::Small);
        }
    } else if (v.modal == Modal::Grid) {
        v.grid.draw(c);
    } else if (v.modal == Modal::Catalog) {
        const gfx::Rect box{8, top + 4, ui::ScreenW - 16, ui::ContentBottom - top - 8};
        ui::panel(c, box, Bg, Ink);
        if (v.catList) {
            ui::text(c, box.x + 8, box.y + 4, "CATALOG: categorie", Accent, font::Face::Small);
            const int n = static_cast<int>(categories().size()) + 1;
            for (int i = 0; i < n; ++i) {
                const int y = box.y + 22 + i * 20;
                if (i == v.catSel) c.rect(box.x + 4, y, box.w - 8, 18, Select, true);
                ui::text(c, box.x + 10, y + 1, i == 0 ? "All" : categories()[static_cast<std::size_t>(i - 1)].name, i == v.catSel ? SelectInk : Ink);
            }
        } else {
            const std::string title = std::string("CATALOG: ") + (v.category < 0 ? "All" : categories()[static_cast<std::size_t>(v.category)].name) +
                                      (v.catPrefix.empty() ? std::string() : "  [" + v.catPrefix + "]");
            ui::text(c, box.x + 8, box.y + 4, title.c_str(), Accent, font::Face::Small);
            const auto items = catalogItems(v);
            const int n = static_cast<int>(items.size()), rows = 12;
            const int sel = std::clamp(v.catSel, 0, std::max(0, n - 1));
            const int from = std::clamp(sel - rows / 2, 0, std::max(0, n - rows));
            for (int i = from; i < n && i < from + rows; ++i) {
                const int y = box.y + 22 + (i - from) * 20;
                if (i == sel) c.rect(box.x + 4, y, box.w - 8, 18, Select, true);
                ui::text(c, box.x + 10, y + 1, items[static_cast<std::size_t>(i)]->label, i == sel ? SelectInk : Ink);
            }
            if (n == 0) ui::textCenter(c, ui::ScreenW / 2, box.y + 60, "Nessuna voce", Muted);
        }
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
}

// ---------------------------------------------------------------- accessi per i test
std::vector<std::string> PythonApp::listRows() const {
    std::vector<std::string> out;
    if (!v_) return out;
    for (const auto& e : v_->entries) out.push_back(e.dir ? "[" + e.name + "]" : e.name + "  " + std::to_string(e.size));
    return out;
}
int PythonApp::listSelected() const { return v_ ? v_->list.selected : -1; }
std::string PythonApp::editorText() const { return v_ ? v_->editor.text() : std::string(); }
std::string PythonApp::editorFile() const { return v_ ? v_->file : std::string(); }
std::size_t PythonApp::cursorLine() const { return v_ ? v_->editor.cursorLine() : 0; }
std::size_t PythonApp::cursorColumn() const { return v_ ? v_->editor.cursorColumn() : 0; }
std::vector<std::string> PythonApp::consoleLines() const { return v_ && v_->session ? v_->session->console() : std::vector<std::string>{}; }
bool PythonApp::consoleError(std::size_t line) const { return v_ && v_->session && v_->session->consoleError(line); }
std::string PythonApp::prompt() const { return v_ ? v_->input.text() : std::string(); }
int PythonApp::highlighted() const { return v_ ? v_->hl : -1; }
bool PythonApp::caseFlip() const { return v_ && v_->caseFlip; }
bool PythonApp::plotPixel(int x, int y, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) const {
    return v_ && v_->plot.used() && v_->plot.getPixel(x, y, r, g, b);
}
} // namespace fx::app
