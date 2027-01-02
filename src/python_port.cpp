// Nucleo della modalita' Python (v1.17.0): vedi python_port.hpp.
//
// La sessione esegue MicroPython in una coroutine con una pila propria:
//  * sul PC con ucontext (makecontext/swapcontext), annotato per
//    AddressSanitizer quando il build lo usa;
//  * sul dispositivo (Cortex-M33) con pc_ctx_switch, che salva r4-r11, lr,
//    s16-s31 e MSPLIM: il limite della pila segue la pila attiva (la guardia
//    della pila del core 0 resta valida fuori dalla coroutine).
// La coroutine resta viva per tutta la sessione (le variabili della SHELL
// restano tra una riga e l'altra); l'ultimo lavoro e' mp_deinit.
#include "python_port.hpp"
#if FXAI_MODE_CAS
#include "cas.hpp"
#endif
#include "board_config.hpp"
#include "font_renderer.hpp"
#include "mem_pools.hpp"
#include "mode_codec.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <new>
#include <stdexcept>

#if !FXAI_ON_DEVICE
#include <ucontext.h>
#if defined(__SANITIZE_ADDRESS__)
#define FXAI_PY_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define FXAI_PY_ASAN 1
#endif
#endif
#ifdef FXAI_PY_ASAN
// Dal runtime di AddressSanitizer (le stesse dichiarazioni di sanitizer/common_interface_defs.h).
extern "C" void __sanitizer_start_switch_fiber(void** fakeStackSave, const void* bottom, std::size_t size);
extern "C" void __sanitizer_finish_switch_fiber(void* fakeStackSave, const void** bottomOld, std::size_t* sizeOld);
#endif
#endif

extern "C" {
void pc_py_glue_init(void* heap, std::size_t heapSize, void* stackTop, std::size_t stackLimit);
void pc_py_glue_deinit(void);
int pc_py_glue_exec(const char* src, std::size_t len, int single, const char* name);
void pc_py_glue_set_path(std::size_t n, const char* const* paths);
void pc_py_glue_interrupt(void);
int pc_py_glue_continue(const char* text);
}

namespace fx::py {
namespace {
enum class Job : std::uint8_t { None, Script, Line, Continue, Quit, Restart };
Session::Impl* g_impl = nullptr;
} // namespace

struct Session::Impl {
    Session& owner;
    Canvas* canvas;
    std::uint8_t* heap{nullptr};
    std::uint8_t* stack{nullptr};
    std::size_t heapBytes{0};
    Job job{Job::None};
    std::string source;
    std::string name;                             // file negli errori ("<stdin>" per la SHELL)
    Files* files{nullptr};
    std::vector<std::string> sysPath{"", "/builtin"};
    std::vector<const char*> pathText{std::vector<const char*>(2)};   // posto gia' preso per le voci di sysPath
    bool pathDirty{true};
    int result{0};
    bool jobDone{false};
    bool finished{false};                         // la coroutine e' terminata (dopo Quit o un errore fatale)
    bool waiting{false};                          // input() aspetta una riga
    bool haveLine{false};
    bool breakInput{false};
    std::string line;
    step::Budget* budget{nullptr};
#if FXAI_MODE_CAS
    std::unique_ptr<cas::Lease> cas;                 // v1.34.0: il motore, dal primo uso alla fine della sessione
    bool casBreak{false};                            // AC mentre calcola il CAS
#endif
#if FXAI_ON_DEVICE
    void* mainSp{nullptr};
    void* coroSp{nullptr};
#else
    ucontext_t mainCtx{}, coroCtx{};
#ifdef FXAI_PY_ASAN
    void* fakeMain{nullptr};
    void* fakeCoro{nullptr};
    const void* mainBottom{nullptr};
    std::size_t mainSize{0};
#endif
#endif
    explicit Impl(Session& s, Canvas* c) : owner(s), canvas(c) {}
    void toCoroutine();
    void toMain();
};

} // namespace fx::py

// ---------------------------------------------------------------- cambio di contesto
#if FXAI_ON_DEVICE
// r0 = dove salvare la pila attuale, r1 = la pila da riprendere (AAPCS).
extern "C" __attribute__((naked, noinline)) void pc_ctx_switch(void** /*saveSp*/, void* /*nextSp*/) {
    __asm volatile(
        "push {r4-r11, lr}\n"
#if defined(__ARM_FP)
        "vpush {s16-s31}\n"
#endif
        "mrs r2, msplim\n"
        "push {r2, r3}\n"
        "mov r2, sp\n"
        "str r2, [r0]\n"
        "movs r2, #0\n"
        "msr msplim, r2\n"
        "mov sp, r1\n"
        "pop {r2, r3}\n"
        "msr msplim, r2\n"
#if defined(__ARM_FP)
        "vpop {s16-s31}\n"
#endif
        "pop {r4-r11, pc}\n");
}
#endif

namespace fx::py {
namespace {
void coroutineBody() {
    Session::Impl* im = g_impl;
    pc_py_glue_init(im->heap, im->heapBytes, im->stack + StackBytes, StackBytes - StackMarginBytes);
    for (;;) {
        if (im->job == Job::Quit) break;
        if (im->job == Job::Restart) {
            // interprete nuovo nello stesso heap: deinit e init sulla pila della coroutine
            pc_py_glue_deinit();
            pc_py_glue_init(im->heap, im->heapBytes, im->stack + StackBytes, StackBytes - StackMarginBytes);
            im->pathDirty = true;
            im->job = Job::None;
            im->jobDone = true;
        } else if (im->job == Job::Continue) {
            // Il lexer di MicroPython alloca nell'heap GC: si lavora sulla pila della coroutine.
            im->result = pc_py_glue_continue(im->source.c_str());
            im->job = Job::None;
            im->jobDone = true;
        } else if (im->job == Job::Script || im->job == Job::Line) {
            if (im->pathDirty) {
                // Niente memoria dinamica qui: un'eccezione non puo' uscire dalla coroutine (R-35).
                im->pathText.clear();
                for (const auto& e : im->sysPath) if (im->pathText.size() < im->pathText.capacity()) im->pathText.push_back(e.c_str());
                pc_py_glue_set_path(im->pathText.size(), im->pathText.data());
                im->pathDirty = false;
            }
            im->result = pc_py_glue_exec(im->source.c_str(), im->source.size(), im->job == Job::Line ? 1 : 0,
                                         im->job == Job::Line ? "" : im->name.c_str());
            im->job = Job::None;
            im->jobDone = true;
        }
        im->toMain();
    }
    pc_py_glue_deinit();
    im->finished = true;
    im->toMain();
}
#if FXAI_ON_DEVICE
extern "C" void pc_coro_entry() {
    coroutineBody();
    for (;;) {}
}
#else
void coroEntry() {
#ifdef FXAI_PY_ASAN
    __sanitizer_finish_switch_fiber(nullptr, &g_impl->mainBottom, &g_impl->mainSize);
#endif
    coroutineBody();
}
#endif
} // namespace

void Session::Impl::toCoroutine() {
    if (finished) return;
    g_impl = this;
#if FXAI_ON_DEVICE
    pc_ctx_switch(&mainSp, coroSp);
#else
#ifdef FXAI_PY_ASAN
    __sanitizer_start_switch_fiber(&fakeMain, stack, StackBytes);
#endif
    swapcontext(&mainCtx, &coroCtx);
#ifdef FXAI_PY_ASAN
    __sanitizer_finish_switch_fiber(fakeMain, nullptr, nullptr);
#endif
#endif
}
void Session::Impl::toMain() {
#if FXAI_ON_DEVICE
    pc_ctx_switch(&coroSp, mainSp);
#else
#ifdef FXAI_PY_ASAN
    __sanitizer_start_switch_fiber(finished ? nullptr : &fakeCoro, mainBottom, mainSize);
#endif
    swapcontext(&coroCtx, &mainCtx);
#ifdef FXAI_PY_ASAN
    __sanitizer_finish_switch_fiber(fakeCoro, &mainBottom, &mainSize);
#endif
#endif
}

// ---------------------------------------------------------------- sessione
namespace { bool g_active = false; }
bool Session::active() noexcept { return g_active; }

Session::Session(Clock clock, Canvas* canvas) : impl_(std::make_unique<Impl>(*this, canvas)), clock_(std::move(clock)) {
    if (g_active) throw std::logic_error("Python: una sola sessione alla volta");
    lines_.assign(1, std::string());
    kinds_.assign(1, 0);
    // Heap separato: nella PSRAM se c'e', altrimenti un heap piccolo in SRAM.
    const bool psram = mem::available(mem::Pool::PSRAM_BOARD);
    heapBytes_ = psram ? PsramHeapBytes : SramHeapBytes;
    impl_->heapBytes = heapBytes_;
    impl_->heap = static_cast<std::uint8_t*>(mem::tryAlloc(psram ? mem::Pool::PSRAM_BOARD : mem::Pool::SRAM, heapBytes_, 16));
    impl_->stack = static_cast<std::uint8_t*>(mem::tryAlloc(mem::Pool::SRAM, StackBytes, 16));
    if (!impl_->heap || !impl_->stack) {
        mem::free(impl_->heap);
        mem::free(impl_->stack);
        throw std::bad_alloc();
    }
#if FXAI_ON_DEVICE
    // Cornice iniziale letta da pc_ctx_switch: MSPLIM, r3, [s16-s31], r4-r11, pc.
    auto* top = reinterpret_cast<std::uint32_t*>(impl_->stack + StackBytes);
#if defined(__ARM_FP)
    constexpr int words = 2 + 16 + 9;
#else
    constexpr int words = 2 + 9;
#endif
    std::uint32_t* sp = top - words;
    std::memset(sp, 0, words * 4);
    sp[0] = reinterpret_cast<std::uint32_t>(impl_->stack + 64);          // MSPLIM della coroutine
    sp[words - 1] = reinterpret_cast<std::uint32_t>(&pc_coro_entry);      // pc (bit Thumb gia' nel puntatore)
    impl_->coroSp = sp;
#else
    getcontext(&impl_->coroCtx);
    impl_->coroCtx.uc_stack.ss_sp = impl_->stack;
    impl_->coroCtx.uc_stack.ss_size = StackBytes;
    impl_->coroCtx.uc_link = nullptr;
    makecontext(&impl_->coroCtx, reinterpret_cast<void (*)()>(&coroEntry), 0);
#endif
    g_active = true;
    impl_->toCoroutine();                         // mp_init sulla pila della coroutine
}

Session::~Session() {
    Impl& im = *impl_;
    // Uno script ancora in corso: KeyboardInterrupt, poi la fine della sessione.
    for (int k = 0; k < 64 && !im.finished && (state_ != State::Idle); ++k) {
        interrupt();
        step::Budget b;
        im.budget = &b;
        im.toCoroutine();
        im.budget = nullptr;
        if (im.jobDone) state_ = State::Idle;
    }
    if (!im.finished) {
        im.job = Job::Quit;
        im.toCoroutine();
    }
    mem::free(im.heap);
    mem::free(im.stack);
    g_active = false;
    if (g_impl == impl_.get()) g_impl = nullptr;
}

void Session::setFiles(Files* files) noexcept { impl_->files = files; }
void Session::setSysPath(std::vector<std::string> path) {
    impl_->pathText.reserve(path.size());
    impl_->sysPath = std::move(path);
    impl_->pathDirty = true;
}
void Session::runScript(const std::string& source, const std::string& name) {
    impl_->source = source;
    impl_->name = name;
    frames_.clear();
    impl_->job = Job::Script;
    impl_->jobDone = false;
    state_ = State::Running;
    outcome_ = Outcome::Ok;
}
void Session::runLine(const std::string& source) {
    impl_->source = source;
    frames_.clear();
    impl_->job = Job::Line;
    impl_->jobDone = false;
    state_ = State::Running;
    outcome_ = Outcome::Ok;
}
bool Session::needsMoreInput(const std::string& text) const {
    if (state_ != State::Idle || impl_->finished) return false;
    Impl& im = *impl_;
    im.source = text;
    im.job = Job::Continue;
    im.jobDone = false;
    im.toCoroutine();
    return im.jobDone && im.result != 0;
}
bool Session::restart() {
    if (state_ != State::Idle || impl_->finished) return false;
    Impl& im = *impl_;
    im.job = Job::Restart;
    im.jobDone = false;
    im.toCoroutine();
    frames_.clear();
    return im.jobDone;
}
void Session::provideInput(const std::string& line) {
    impl_->line = line;
    impl_->haveLine = true;
    if (state_ == State::WaitingInput) state_ = State::Running;
}
void Session::interrupt() noexcept {
    if (state_ == State::WaitingInput) { impl_->breakInput = true; state_ = State::Running; return; }
#if FXAI_MODE_CAS
    impl_->casBreak = state_ == State::Running;
#endif
    if (state_ == State::Running) pc_py_glue_interrupt();
}
bool Session::step(step::Budget& budget) {
    if (state_ == State::Idle) return true;
    if (state_ == State::WaitingInput) return false;
    Impl& im = *impl_;
    im.budget = &budget;
    im.toCoroutine();
    im.budget = nullptr;
    if (im.finished) { state_ = State::Idle; outcome_ = Outcome::Exception; return true; }
    if (im.waiting) { state_ = State::WaitingInput; return false; }
    if (im.jobDone) {
        state_ = State::Idle;
        outcome_ = im.result == 0 ? Outcome::Ok : im.result == 2 ? Outcome::Interrupted : im.result == 3 ? Outcome::Exit : Outcome::Exception;
        return true;
    }
    return false;
}
void Session::write(const char* s, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        const char c = s[i];
        if (c == '\r') continue;
        // a capo oltre ConsoleColumns caratteri (17-14: 509), mai dentro un carattere UTF-8
        const bool lead = (static_cast<unsigned char>(c) & 0xC0) != 0x80;
        if (c == '\n' || (lead && cols_ >= ConsoleColumns)) {
            lines_.emplace_back();
            kinds_.push_back(0);                     // il colore lo decide il primo carattere della riga
            cols_ = 0;
            if (lines_.size() > ConsoleLines) { lines_.erase(lines_.begin()); kinds_.erase(kinds_.begin()); }
            if (c == '\n') continue;
        }
        if (errorOut_) kinds_.back() = 1;
        if (lead) ++cols_;
        lines_.back() += c;
    }
}

// ---------------------------------------------------------------- testo e tela (v1.22.0)
void textCell(TextSize size, int& advance, int& height) noexcept {
    switch (size) {
    case TextSize::Small: advance = 6; height = 12; break;
    case TextSize::Medium: advance = 8; height = 16; break;
    default: advance = 12; height = 24; break;
    }
}
int textWidth(const std::string& utf8, TextSize size) noexcept {
    int a = 0, h = 0;
    textCell(size, a, h);
    return static_cast<int>(font::glyphCount(utf8.c_str())) * a;
}
void Canvas::line(int x0, int y0, int x1, int y1, std::uint8_t r, std::uint8_t g, std::uint8_t b, int width) {
    // Bresenham con un pennello quadrato di width punti; fuori dalla tela niente
    width = std::clamp(width, 1, 64);
    const int lo = -(width - 1) / 2, hi = width / 2;
    if (std::abs(static_cast<long>(x1) - x0) > 4 * CanvasW || std::abs(static_cast<long>(y1) - y0) > 4 * CanvasH) {
        // segmento lunghissimo: si accorcia al riquadro della tela allargato (niente cicli infiniti)
        const double ax = x0, ay = y0, bx = x1, by = y1;
        double t0 = 0, t1 = 1;
        const double dx = bx - ax, dy = by - ay;
        const double p[4] = {-dx, dx, -dy, dy};
        const double q[4] = {ax + 2.0 * CanvasW, 3.0 * CanvasW - ax, ay + 2.0 * CanvasH, 3.0 * CanvasH - ay};
        for (int k = 0; k < 4; ++k) {
            if (p[k] == 0) { if (q[k] < 0) return; continue; }
            const double t = q[k] / p[k];
            if (p[k] < 0) t0 = std::max(t0, t); else t1 = std::min(t1, t);
        }
        if (t0 > t1) return;
        x0 = static_cast<int>(ax + t0 * dx); y0 = static_cast<int>(ay + t0 * dy);
        x1 = static_cast<int>(ax + t1 * dx); y1 = static_cast<int>(ay + t1 * dy);
    }
    const int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    const int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (width == 1) setPixel(x0, y0, r, g, b);
        else for (int yy = lo; yy <= hi; ++yy) for (int xx = lo; xx <= hi; ++xx) setPixel(x0 + xx, y0 + yy, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
void Canvas::fillRect(int x, int y, int w, int h, std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    const int x0 = std::max(x, 0), y0 = std::max(y, 0);
    const int x1 = std::min<long>(static_cast<long>(x) + w, CanvasW), y1 = std::min<long>(static_cast<long>(y) + h, CanvasH);
    for (int yy = y0; yy < y1; ++yy) for (int xx = x0; xx < x1; ++xx) setPixel(xx, yy, r, g, b);
}

// ---------------------------------------------------------------- stato nel workspace
void reset(State& s) { s = State{}; }
// Versione 2 (v1.22.0): cartella, ultimo script, migrazione proposta. La versione 1 (v1.17.0):
// ultimo script e storia della SHELL, che si scarta (il manuale la cancella uscendo dalla modalita').
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(2);
    w.str(s.folder);
    w.str(s.lastScript);
    w.u8(s.migrationOffered ? 1 : 0);
}
bool decode(State& s, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    const std::uint8_t v = r.u8();
    State t;
    if (v == 1) {
        t.lastScript = r.str(64);
        const std::size_t n = r.u8();
        if (n > 20) return false;
        for (std::size_t i = 0; i < n; ++i) (void)r.str(255);
    } else if (v == 2) {
        t.folder = r.str(255);
        t.lastScript = r.str(255);
        const std::uint8_t m = r.u8();
        if (m > 1) return false;
        t.migrationOffered = m == 1;
    } else {
        return false;
    }
    if (!r.end()) return false;
    s = std::move(t);
    return true;
}
void drawReduced(gfx::Canvas& c, const std::uint16_t* px, int ox, int oy) {
    for (int dy = 0; dy < ReducedH; ++dy) {
        const int sy0 = dy * CanvasH / ReducedH, sy1 = std::max(sy0 + 1, (dy + 1) * CanvasH / ReducedH);
        for (int dx = 0; dx < ReducedW; ++dx) {
            const int sx0 = dx * CanvasW / ReducedW, sx1 = std::max(sx0 + 1, (dx + 1) * CanvasW / ReducedW);
            std::uint16_t best = 0xFFFF;
            int bestInk = -1;
            for (int sy = sy0; sy < sy1; ++sy)
                for (int sx = sx0; sx < sx1; ++sx) {
                    const std::uint16_t v = px[sy * CanvasW + sx];
                    const int ink = 3 * 63 - (((v >> 11) & 31) * 2 + ((v >> 5) & 63) + (v & 31) * 2);
                    if (ink > bestInk) { bestInk = ink; best = v; }
                }
            if (best != 0xFFFF) c.pixel(ox + dx, oy + dy, best);
        }
    }
}

} // namespace fx::py

// ---------------------------------------------------------------- funzioni chiamate dal C
using fx::py::g_impl;
extern "C" {
void pc_py_poll(void) {
    if (!g_impl) return;
    // Fetta di tempo finita (o budget di unita'): torna al ciclo del firmware.
    if (g_impl->budget && !g_impl->budget->consume(32)) g_impl->toMain();
}
// Nessuna eccezione C++ attraversa il codice C di MicroPython.
void pc_py_write(const char* s, std::size_t n) {
    if (!g_impl) return;
    try { g_impl->owner.write(s, n); } catch (...) {}
}
void pc_py_fatal(void) {
    if (!g_impl) return;
    g_impl->finished = true;
    pc_py_write("\nFatal: MicroPython\n", 20);
    for (;;) g_impl->toMain();
}
int pc_py_read_line(char* buf, int max) {
    if (!g_impl) return -1;
    while (!g_impl->haveLine && !g_impl->breakInput) {
        g_impl->waiting = true;
        g_impl->toMain();
    }
    g_impl->waiting = false;
    if (g_impl->breakInput) { g_impl->breakInput = false; return -2; }
    g_impl->haveLine = false;
    const int n = static_cast<int>(std::min<std::size_t>(g_impl->line.size(), static_cast<std::size_t>(max - 1)));
    std::memcpy(buf, g_impl->line.data(), static_cast<std::size_t>(n));
    buf[n] = 0;
    pc_py_write(g_impl->line.data(), g_impl->line.size());
    pc_py_write("\n", 1);
    return n;
}
void pc_py_set_pixel(int x, int y, int r, int g, int b) {
    if (g_impl && g_impl->canvas) try { g_impl->canvas->setPixel(x, y, static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b)); } catch (...) {}
}
int pc_py_get_pixel(int x, int y, int* r, int* g, int* b) {
    std::uint8_t rr = 0, gg = 0, bb = 0;
    try { if (!g_impl || !g_impl->canvas || !g_impl->canvas->getPixel(x, y, rr, gg, bb)) return 0; } catch (...) { return 0; }
    *r = rr; *g = gg; *b = bb;
    return 1;
}
void pc_py_draw_string(int x, int y, const char* s, int r, int g, int b, int size) {
    // x o y fuori dalla tela: niente (17-21)
    if (x < 0 || y < 0 || x >= fx::py::CanvasW || y >= fx::py::CanvasH) return;
    const auto ts = size <= 0 ? fx::py::TextSize::Small : size == 1 ? fx::py::TextSize::Medium : fx::py::TextSize::Large;
    if (g_impl && g_impl->canvas) try { g_impl->canvas->drawString(x, y, s, static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b), ts); } catch (...) {}
}
void pc_py_line(int x0, int y0, int x1, int y1, int r, int g, int b, int width) {
    if (g_impl && g_impl->canvas) try { g_impl->canvas->line(x0, y0, x1, y1, static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b), width); } catch (...) {}
}
void pc_py_rect(int x, int y, int w, int h, int r, int g, int b) {
    if (g_impl && g_impl->canvas) try { g_impl->canvas->fillRect(x, y, w, h, static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b)); } catch (...) {}
}
void pc_py_turtle(double x, double y, double heading, int visible, int r, int g, int b) {
    if (g_impl && g_impl->canvas) try { g_impl->canvas->turtle(x, y, heading, visible != 0, static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b)); } catch (...) {}
}
int pc_py_text_width(const char* s, int size) {
    try { return fx::py::textWidth(s, size <= 0 ? fx::py::TextSize::Small : size == 1 ? fx::py::TextSize::Medium : fx::py::TextSize::Large); } catch (...) { return 0; }
}
int pc_py_text_height(int size) {
    int a = 0, h = 0;
    fx::py::textCell(size <= 0 ? fx::py::TextSize::Small : size == 1 ? fx::py::TextSize::Medium : fx::py::TextSize::Large, a, h);
    return h;
}
void pc_py_error_output(int on) {
    if (g_impl) g_impl->owner.setErrorOutput(on != 0);
}
void pc_py_error_frame(const char* file, int line) {
    if (!g_impl) return;
    try { g_impl->owner.noteErrorFrame(file ? file : "", line); } catch (...) {}
}
void pc_py_clear_screen(void) { if (g_impl && g_impl->canvas) try { g_impl->canvas->clear(); } catch (...) {} }
void pc_py_show_screen(void) {
    if (!g_impl || !g_impl->canvas) return;
    try { g_impl->canvas->show(); } catch (...) {}
    g_impl->toMain();                            // il firmware ridisegna lo schermo
}
}
// ---------------------------------------------------------------- import e random (v1.22.0)
namespace {
// "/builtin/<nome>.py": i moduli scritti in Python; il resto al fornitore della modalita'
constexpr const char* kBuiltin = "/builtin";
int builtinStat(const std::string& path) {
    if (path == kBuiltin) return 2;
    if (path.rfind(std::string(kBuiltin) + "/", 0) != 0) return -1;
    const std::string n = path.substr(std::strlen(kBuiltin) + 1);
    if (n.size() >= 4 && n.compare(n.size() - 3, 3, ".py") == 0) return fx::py::builtinModuleSource(n.substr(0, n.size() - 3)) ? 1 : 0;
    for (const auto& m : fx::py::builtinModuleNames()) if (m.rfind(n + "/", 0) == 0) return 2;   // pacchetto (matplotlib)
    return 0;
}
bool readPath(const std::string& path, std::string& out) {
    if (builtinStat(path) >= 0) {
        if (builtinStat(path) != 1) return false;
        out = fx::py::builtinModuleSource(path.substr(std::strlen(kBuiltin) + 1, path.size() - std::strlen(kBuiltin) - 4));
        return true;
    }
    return g_impl && g_impl->files && g_impl->files->read(path, out);
}
std::string g_lastRead, g_lastPath;               // il file letto da size() e poi da read()
std::uint32_t g_seedCounter = 0;
} // namespace
extern "C" {
unsigned int pc_py_random_seed(void) {
    const std::uint32_t t = g_impl ? g_impl->owner.clockNow() : 0;
    return (t * 2654435761u) ^ (++g_seedCounter * 0x9E3779B9u) ^ 0x2545F491u;
}
int pc_py_file_stat(const char* p) {
    try {
        const std::string path = p ? p : "";
        const int b = builtinStat(path);
        if (b >= 0) return b;
        if (!g_impl || !g_impl->files) return 0;
        switch (g_impl->files->stat(path)) {
        case fx::py::Files::Kind::File: return 1;
        case fx::py::Files::Kind::Dir: return 2;
        default: return 0;
        }
    } catch (...) { return 0; }
}
// v1.34.0: _cas.run(). 0: `out` e' il risultato; -1 non disponibile, -2 AC, -3 memoria finita.
int pc_py_cas_run(const char* text, std::size_t len, int flags, const char** out, std::size_t* outLen) {
#if FXAI_MODE_CAS
    static std::string reply;
    if (!g_impl) return -1;
    try {
        if (!g_impl->cas && fx::cas::allowed()) g_impl->cas = std::make_unique<fx::cas::Lease>();
        fx::cas::Options options;                        // radianti, come math
        options.complexNumbers = flags & 1;
        bool broken = false;
        const fx::cas::Result r = fx::cas::runCommand(std::string(text, len), options, {}, [&broken] {
            if (g_impl->budget && !g_impl->budget->consume(400)) g_impl->toMain();
            broken = g_impl->casBreak;
            return broken;
        }, [] { return g_impl->owner.clockNow(); });
        g_impl->casBreak = false;
        if (broken || r.state == fx::cas::Result::State::Broken) return -2;
        using S = fx::cas::Result::State;
        reply = r.state == S::Value ? "V" : r.state == S::Message ? "M" : "E";
        reply += '\x1f' + r.text + '\x1f' + r.approx + '\x1f' + (r.state == S::Ask ? std::string("indicare la variabile") : r.message) + '\x1f';
        for (std::size_t i = 0; i < r.notes.size(); ++i) reply += (i ? "\x1e" : "") + r.notes[i];
        reply += '\x1f';
        for (std::size_t i = 0; i < r.details.size(); ++i) {
            const fx::cas::Detail& d = r.details[i];
            reply += (i ? "\x1e" : "") + d.title + '\x1d' + d.text + (d.also.empty() ? "" : " <=> " + d.also) + '\x1d' + d.note;
        }
        *out = reply.data();
        *outLen = reply.size();
        return 0;
    } catch (const std::bad_alloc&) {
        return -3;
    } catch (const std::exception&) {
        return -1;
    }
#else
    (void)text; (void)len; (void)flags; (void)out; (void)outLen;
    return -1;
#endif
}
long pc_py_file_size(const char* p) {
    try {
        g_lastPath = p ? p : "";
        g_lastRead.clear();
        if (!readPath(g_lastPath, g_lastRead)) { g_lastPath.clear(); return -1; }
        return static_cast<long>(g_lastRead.size());
    } catch (...) { return -1; }
}
int pc_py_file_read(const char* p, char* buf, std::size_t len) {
    if (!p || g_lastPath != p || g_lastRead.size() != len) return 0;
    std::memcpy(buf, g_lastRead.data(), len);
    g_lastRead.clear();
    g_lastRead.shrink_to_fit();
    g_lastPath.clear();
    return 1;
}
}
