// Memoria e arresti di Giac (vedi cas_port.hpp). Non include Giac.
//
// cmake/fxai_giac.cmake unisce Giac, libtommath e cas_port.cpp in un solo oggetto in cui
//  * operator new/delete e malloc/free sono fxcas_new, fxcas_malloc...: tutta la memoria di
//    Giac viene da due blocchi, uno in SRAM (piccolo e veloce) e uno in PSRAM;
//  * .data, .bss e .init_array sono le sezioni fxcas_data, fxcas_bss e fxcas_init: i
//    costruttori globali partono solo aprendo la modalita' e, chiudendo, le variabili
//    tornano com'erano all'avvio.
// Chiudere vuol dire quindi restituire due blocchi: non puo' restare niente, neanche dopo
// un'interruzione a meta' di un calcolo.
#include "cas_port.hpp"
#include "board_config.hpp"
#include "mem_pools.hpp"
#include "tlsf.hpp"
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>

extern "C" {
extern char __start_fxcas_data[], __stop_fxcas_data[];
extern char __start_fxcas_bss[], __stop_fxcas_bss[];
using FxcasInit = void (*)();
extern FxcasInit __start_fxcas_init[], __stop_fxcas_init[];
#if FXAI_ON_DEVICE
extern char __fxcas_data_load[];   // immagine iniziale di fxcas_data nella flash (memmap_picocalc.ld)
#endif
}

namespace fx::cas::port {
namespace {

constexpr std::size_t CapDefault = (sizeof(void*) == 8 ? 3u : 1u) * 1024u * 1024u;   // i puntatori del PC sono doppi
constexpr std::size_t FastDefault = 48u * 1024u;
constexpr std::size_t FastSramReserve = 48u * 1024u;   // SRAM lasciata libera (Wi-Fi, TLS, pile)
constexpr std::size_t Emergency = 48u * 1024u;         // oltre il tetto solo mentre si esce per un arresto
constexpr std::size_t SmallBlock = 512;                // come FXAI_PSRAM_NEW_THRESHOLD

struct Engine {
    mem::detail::Tlsf fast, main;
    void* fastBlock{nullptr};
    void* mainBlock{nullptr};
    std::size_t cap{0};
};

Engine* g_engine = nullptr;
#if !FXAI_ON_DEVICE
char* g_pristine = nullptr;        // PC: copia di fxcas_data prima di ogni costruttore
#endif
std::size_t g_used = 0, g_peak = 0, g_fast = 0;
std::uint32_t g_allocations = 0, g_pollEvery = 128;
std::uint32_t g_polls = 0;
Poll g_poll = nullptr;
void* g_pollUser = nullptr;
std::uintptr_t g_stackLimit = 0;
Stop g_stop = Stop::None;

std::size_t usedNow() noexcept { return g_engine->main.usedBytes() + g_engine->fast.usedBytes(); }

void restoreGlobals() noexcept {
    const std::size_t dataBytes = static_cast<std::size_t>(__stop_fxcas_data - __start_fxcas_data);
#if FXAI_ON_DEVICE
    std::memcpy(__start_fxcas_data, __fxcas_data_load, dataBytes);
#else
    if (!g_pristine) {             // mai liberata: e' l'equivalente dell'immagine nella flash
        g_pristine = static_cast<char*>(std::malloc(dataBytes));
        if (g_pristine) std::memcpy(g_pristine, __start_fxcas_data, dataBytes);
    }
    if (g_pristine) std::memcpy(__start_fxcas_data, g_pristine, dataBytes);
#endif
    std::memset(__start_fxcas_bss, 0, static_cast<std::size_t>(__stop_fxcas_bss - __start_fxcas_bss));
}

[[gnu::noinline]] std::uintptr_t stackPointer() noexcept {
    return reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0));
}

void checkStack() {
    if (g_stackLimit && g_stop == Stop::None && stackPointer() < g_stackLimit) detail::stop(Stop::Stack);
}

void* allocate(std::size_t size) {
    if (!g_engine) return nullptr;
    // Qualche ciclo di Giac non chiede mai se deve fermarsi: lo si chiede ogni tanto da qui.
    if (g_stop == Stop::None && ++g_allocations % g_pollEvery == 0) detail::poll(); else checkStack();
    const std::size_t limit = g_engine->cap + (g_stop == Stop::None ? 0 : Emergency);
    void* p = nullptr;
    if (usedNow() + size <= limit) {
        if (size < SmallBlock && g_engine->fast.ready()) p = g_engine->fast.allocate(size);
        if (!p) p = g_engine->main.allocate(size);
        if (!p && g_engine->fast.ready()) p = g_engine->fast.allocate(size);
    }
    if (!p) return nullptr;
    g_used = usedNow();
    if (g_used > g_peak) g_peak = g_used;
    return p;
}

void release(void* p) noexcept {
    if (g_engine) {
        if (g_engine->fast.ready() && g_engine->fast.owns(p)) { g_engine->fast.deallocate(p); return; }
        if (g_engine->main.owns(p)) { g_engine->main.deallocate(p); return; }
    }
    ::operator delete(p);          // blocco nato fuori dall'arena (libstdc++)
}

} // namespace

namespace detail {

void begin() noexcept { g_stop = Stop::None; g_polls = 0; g_allocations = 0; }
Stop pending() noexcept { return g_stop; }

void stop(Stop why) {
    if (g_stop == Stop::None) g_stop = why;
    throw StopError{};
}

void poll() {
    ++g_polls;
    if (g_stop != Stop::None) throw StopError{};   // finche' l'arresto e' attivo ogni domanda lancia
    checkStack();
    if (g_poll) {
        const Stop why = g_poll(g_pollUser);
        if (why != Stop::None) stop(why);
    }
}

} // namespace detail

void open(const Config& config) {
    if (g_engine) return;
    auto engine = std::make_unique<Engine>();
    engine->cap = config.capBytes ? config.capBytes : CapDefault;
    const std::size_t wantFast = config.fastBytes ? config.fastBytes : FastDefault;
    if (mem::canAllocate(wantFast, mem::Policy::SRAM_ONLY, FastSramReserve))
        engine->fastBlock = mem::tryAlloc(mem::Policy::SRAM_ONLY, wantFast);
    if (engine->fastBlock && !engine->fast.init(engine->fastBlock, wantFast)) {
        mem::free(engine->fastBlock);
        engine->fastBlock = nullptr;
    }
    const std::size_t mainBytes = engine->cap + Emergency;
    engine->mainBlock = mem::tryAlloc(mem::Policy::PREFER_PSRAM, mainBytes);
    if (!engine->mainBlock || !engine->main.init(engine->mainBlock, mainBytes)) {
        mem::free(engine->mainBlock);
        mem::free(engine->fastBlock);
        throw std::bad_alloc();
    }
    g_fast = engine->fastBlock ? wantFast : 0;
    g_engine = engine.release();
    g_used = g_peak = 0;
    detail::begin();
    restoreGlobals();
    bool ok = true;
    try {
        // Aprire dura un istante e non si interrompe a meta': la domanda si rifa' subito dopo.
        struct Quiet { Poll saved; Quiet() : saved(g_poll) { g_poll = nullptr; } ~Quiet() { g_poll = saved; } } quiet;
        for (FxcasInit* f = __start_fxcas_init; f != __stop_fxcas_init; ++f)
            if (*f) (*f)();
        ok = detail::engineOpen();
    } catch (...) { ok = false; }
    if (!ok) {
        close();
        throw std::bad_alloc();
    }
    g_peak = g_used;
}

void close() noexcept {
    if (!g_engine) return;
    Engine* engine = g_engine;     // i distruttori globali non servono: la memoria e' tutta nei due blocchi
    g_engine = nullptr;
    mem::free(engine->mainBlock);
    mem::free(engine->fastBlock);
    delete engine;
    restoreGlobals();
    g_used = g_peak = g_fast = 0;
    g_stop = Stop::None;
}

bool isOpen() noexcept { return g_engine != nullptr; }
void setPoll(Poll poll, void* user) noexcept { g_poll = poll; g_pollUser = user; }
void setAllocationPoll(std::uint32_t every) noexcept { g_pollEvery = every ? every : 128; }
void setStackLimit(const void* lowest) noexcept { g_stackLimit = reinterpret_cast<std::uintptr_t>(lowest); }

Reply eval(const char* command, const Settings& settings) {
    Reply reply;
    if (!g_engine) { reply.text = "motore chiuso"; return reply; }
    detail::begin();
    struct Out { std::string* text; bool failed; } out{&reply.text, false};
    reply.ok = detail::engineEval(command, settings, [](void* user, const char* text, std::size_t size) {
        Out& o = *static_cast<Out*>(user);
        try { o.text->assign(text, size); } catch (...) { o.failed = true; }
    }, &out);
    reply.stop = g_stop;
    if (g_stop != Stop::None) reply.ok = false;
    g_stop = Stop::None;
    if (out.failed) throw std::bad_alloc();
    return reply;
}

Stats stats() noexcept {
    Stats s;
    if (!g_engine) return s;
    s.capacity = g_engine->cap;
    s.used = usedNow();
    s.peak = g_peak;
    s.fastBytes = g_fast;
    s.polls = g_polls;
    return s;
}

void resetPeak() noexcept { g_peak = stats().used; }

std::uint32_t globalsChecksum() noexcept {
    std::uint32_t h = 2166136261u;
    const auto feed = [&h](const char* a, const char* b) { for (; a != b; ++a) h = (h ^ static_cast<unsigned char>(*a)) * 16777619u; };
    feed(__start_fxcas_data, __stop_fxcas_data);
    feed(__start_fxcas_bss, __stop_fxcas_bss);
    return h;
}

} // namespace fx::cas::port

// ---------------------------------------------------------------- allocatori di Giac
using fx::cas::port::Stop;
namespace port = fx::cas::port;

extern "C" {

void* fxcas_malloc(std::size_t size) {
    // libtommath e Giac non controllano sempre un nullptr: la memoria finita e' un arresto.
    if (void* p = port::allocate(size ? size : 1)) return p;
    port::detail::stop(Stop::Memory);
}

void fxcas_free(void* p) noexcept {
    if (!p) return;
    if (port::g_engine) {
        auto& e = *port::g_engine;
        if (e.fast.ready() && e.fast.owns(p)) { e.fast.deallocate(p); return; }
        if (e.main.owns(p)) { e.main.deallocate(p); return; }
    }
    std::free(p);
}

void* fxcas_calloc(std::size_t n, std::size_t size) {
    if (size && n > static_cast<std::size_t>(-1) / size) port::detail::stop(Stop::Memory);
    void* p = fxcas_malloc(n * size);
    std::memset(p, 0, n * size);
    return p;
}

void* fxcas_realloc(void* p, std::size_t size) {
    if (!p) return fxcas_malloc(size);
    auto& e = *port::g_engine;
    const std::size_t old = e.fast.ready() && e.fast.owns(p) ? e.fast.usableSize(p) : e.main.usableSize(p);
    if (size <= old && size * 2 >= old) return p;
    void* q = fxcas_malloc(size);
    std::memcpy(q, p, old < size ? old : size);
    fxcas_free(p);
    return q;
}

void* fxcas_mp_realloc(void* p, std::size_t, std::size_t size) { return fxcas_realloc(p, size); }   // LibTomMath
void fxcas_mp_free(void* p, std::size_t) noexcept { fxcas_free(p); }

char* fxcas_strdup(const char* s) {
    const std::size_t n = std::strlen(s) + 1;
    return static_cast<char*>(std::memcpy(fxcas_malloc(n), s, n));
}

void* fxcas_new(std::size_t size) { return fxcas_malloc(size); }
void* fxcas_new_array(std::size_t size) { return fxcas_malloc(size); }
void* fxcas_new_nothrow(std::size_t size, const std::nothrow_t&) { return fxcas_malloc(size); }
// Giac non puo' chiudere il firmware ne' eseguire comandi.
[[noreturn]] void fxcas_exit(int) { port::detail::stop(Stop::Failure); }
[[noreturn]] void fxcas_abort() { port::detail::stop(Stop::Failure); }
[[noreturn]] void fxcas_assert(const char*, int, const char*, const char*) { port::detail::stop(Stop::Failure); }
int fxcas_system(const char*) { return -1; }
int fxcas_access(const char*, int) { return -1; }                      // nessun file
int fxcas_unlink(const char*) { return -1; }
int fxcas_setenv(const char*, const char*, int) { return -1; }
char* fxcas_setlocale(int, const char*) { return nullptr; }
void fxcas_delete(void* p) noexcept { if (p) port::release(p); }
void fxcas_delete_array(void* p) noexcept { if (p) port::release(p); }
void fxcas_delete_sized(void* p, std::size_t) noexcept { if (p) port::release(p); }
void fxcas_delete_array_sized(void* p, std::size_t) noexcept { if (p) port::release(p); }
// Distruttori globali e locali statici di Giac: mai eseguiti (la memoria torna con l'arena).
int fxcas_atexit(void*, void*, void*) noexcept { return 0; }

} // extern "C"
