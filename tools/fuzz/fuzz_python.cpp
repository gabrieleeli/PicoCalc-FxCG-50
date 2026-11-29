// v1.17.0 — Fuzzing della modalita' Python: sorgenti qualsiasi eseguiti da
// MicroPython (porta embed) nella coroutine della sessione, a passi con un
// budget e poi interrotti (KeyboardInterrupt). Cerca crash nella colla
// (cambio di pila, I/O, input(), casioplot): MicroPython stesso e' codice di terzi.
// v1.22.0: import dalla SD con il fornitore vero (py::SdFiles su una RamFileSystem:
// cartella dello script con moduli, un pacchetto, un modulo rotto, uno che solleva,
// due che si importano a vicenda, uno con CR+LF e uno con le maiuscole; una libreria
// in LIB/PY), i moduli turtle e matplotl incorporati, la tela completa di 384 x 192
// (linee e rettangoli delle primitive private con le coordinate qualsiasi), restart
// della sessione (SHELL Initialized) e l'heap di 512 KB della Pico Plus 2 W.
// Primo byte: bit 0 = una riga della SHELL invece di uno script; bit 1 = restart prima;
// bit 1 e 2 insieme = il sorgente diventa il modulo dati.py, eseguito con "import dati".
#include "board_config.hpp"
#include "board_port.hpp"
#include "file_store.hpp"
#include "mem_pools.hpp"
#include "python_files.hpp"
#include "python_port.hpp"
#include <string>
#include <vector>
using namespace fx;
namespace {
struct MemCanvas final : py::Canvas {
    std::vector<std::uint8_t> px = std::vector<std::uint8_t>(static_cast<std::size_t>(py::CanvasW) * py::CanvasH * 3, 255);
    void setPixel(int x, int y, std::uint8_t r, std::uint8_t g, std::uint8_t b) override {
        if (x < 0 || y < 0 || x >= py::CanvasW || y >= py::CanvasH) return;
        std::uint8_t* p = &px[(static_cast<std::size_t>(y) * py::CanvasW + static_cast<std::size_t>(x)) * 3];
        p[0] = r; p[1] = g; p[2] = b;
    }
    bool getPixel(int x, int y, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) override {
        if (x < 0 || y < 0 || x >= py::CanvasW || y >= py::CanvasH) return false;
        const std::uint8_t* p = &px[(static_cast<std::size_t>(y) * py::CanvasW + static_cast<std::size_t>(x)) * 3];
        r = p[0]; g = p[1]; b = p[2];
        return true;
    }
    void drawString(int x, int y, const std::string& s, std::uint8_t r, std::uint8_t g, std::uint8_t b, py::TextSize size) override {
        int w = 0, h = 0;
        py::textCell(size, w, h);
        const int width = py::textWidth(s, size);
        for (int i = 0; i < width && i < 400; i += 3) setPixel(x + i, y + h / 2, r, g, b);
    }
    void clear() override { std::fill(px.begin(), px.end(), static_cast<std::uint8_t>(255)); }
    void show() override {}
};
void put(files::RamFileSystem& fs, const std::string& path, const std::string& text) {
    (void)fs.makeDirs(path.substr(0, path.rfind('/')));
    (void)files::writeAtomic(fs, path, reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
}
const char* const kFolder = "PICOCALC/CODE/PY/fz";
files::RamFileSystem& card() {
    static files::RamFileSystem fs(1024u * 1024u);
    static bool ready = false;
    if (!ready) {
        ready = true;
        const std::string d = std::string(kFolder) + "/";
        put(fs, d + "util.py", "def f(a, b=2):\n    return a * b\nX = [1, 2, 3]\n");
        put(fs, d + "Maiusc.py", "M = 'maiuscolo'\n");
        put(fs, d + "pac/__init__.py", "from pac.sotto import g\nV = 1\n");
        put(fs, d + "pac/sotto.py", "def g(x):\n    return -x\n");
        put(fs, d + "rotto.py", "def h(:\n    pass\n");
        put(fs, d + "errore.py", "x = 1\nraise ValueError('modulo')\n");
        put(fs, d + "ciclo.py", "import ciclo2\nA = 1\n");
        put(fs, d + "ciclo2.py", "import ciclo\nB = getattr(ciclo, 'A', 0)\n");
        put(fs, d + "crlf.py", "a = 1\r\nif a:\r\n  b = a + 1\r\n");
        put(fs, "PICOCALC/LIB/PY/fraz/fraz.py", "class F:\n    def __init__(self, n, d=1):\n        self.n, self.d = n, d\n    def __repr__(self):\n        return '%d/%d' % (self.n, self.d)\n");
        put(fs, "PICOCALC/LIB/PY/fraz/sub/x.py", "Y = 3\n");
    }
    return fs;
}
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    static MemCanvas canvas;
    static std::uint32_t now = 0;
    static py::Session* s = nullptr;
    static py::SdFiles provider;
    if (!s) {
        board::init();
        if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);
        s = new py::Session([] { return now; }, &canvas);
    }
    const std::string src(reinterpret_cast<const char*>(d), n);
    if (n == 0 || n > 4000 || src.find('\0') != std::string::npos) return 0;
    files::RamFileSystem& fs = card();
    const bool asModule = (d[0] & 6) == 6;
    if (asModule) put(fs, std::string(kFolder) + "/dati.py", src);
    provider.set(&fs, kFolder, {{"fraz", "PICOCALC/LIB/PY/fraz"}});
    if ((d[0] & 2) && !s->restart()) {                  // come la modalita': una sessione nuova
        delete s;
        s = new py::Session([] { return now; }, &canvas);
    }
    s->setFiles(&provider);
    s->setSysPath(provider.sysPath());
    s->clearConsole();
    if (asModule) s->runScript("import dati\n", "main.py");
    else if (d[0] & 1) s->runLine(src);
    else s->runScript(src, "fuzz.py");
    for (int k = 0; k < 40 && s->running(); ++k) {
        if (s->waitingInput()) s->provideInput("1");
        step::Budget b(20000, 0, nullptr);
        (void)s->step(b);
        now += 30;
        if (k == 30) s->interrupt();
    }
    for (int k = 0; k < 200 && s->running(); ++k) { s->interrupt(); step::Budget b(20000, 0, nullptr); (void)s->step(b); }
    (void)s->errorFrames();
    if (s->running()) {                                 // KeyboardInterrupt catturato per sempre: come uscire dalla modalita'
        delete s;
        s = new py::Session([] { return now; }, &canvas);
    }
    return 0;
}
