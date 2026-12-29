// Prova dell'oggetto di Giac del firmware (Cortex-M33) con qemu-arm: gli stessi calcoli di
// tests/cas_port_test, senza la scheda. Lo compila tools/cas_probe/run_arm.sh.
#include "cas_port.hpp"
#include "mem_pools.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Il minimo dei pool di memoria: qui basta la malloc di newlib.
namespace mem {
void* tryAlloc(Policy, std::size_t n, std::size_t) noexcept { return std::malloc(n); }
void free(void* p) noexcept { std::free(p); }
bool canAllocate(std::size_t, Policy, std::size_t) noexcept { return true; }
} // namespace mem

namespace {
const char* const kCases[] = {
#include "cas_port_cases.inc"
};
long g_polls = 0, g_stopAt = -1;
fx::cas::port::Stop poll(void*) { return g_stopAt >= 0 && g_polls++ >= g_stopAt ? fx::cas::port::Stop::Break : fx::cas::port::Stop::None; }
} // namespace

int main() {
    using namespace fx::cas;
    const port::Settings settings;
    port::open();
    const std::size_t idle = port::stats().used;
    std::printf("aperto: %u B, tetto %u B\n", static_cast<unsigned>(idle), static_cast<unsigned>(port::stats().capacity));
    for (const char* c : kCases) {
        port::resetPeak();
        const port::Reply r = port::eval(c, settings);
        std::printf("%s => %s%s {picco %u, domande %u}\n", c, r.ok ? "" : "[ERR] ", r.text.c_str(), static_cast<unsigned>(port::stats().peak),
                    static_cast<unsigned>(port::stats().polls));
    }
    port::setPoll(poll, nullptr);
    int stops = 0, bad = 0;
    for (const char* c : kCases)
        for (long at : {0L, 3L, 30L, 300L, 3000L}) {
            g_polls = 0; g_stopAt = at;
            const port::Reply r = port::eval(c, settings);
            g_stopAt = -1;
            if (r.stop != port::Stop::Break) break;
            ++stops;
            port::close(); port::open();
            if (port::eval("factor(x^2-1)", settings).text != "(x-1)*(x+1)" ) ++bad;
        }
    // Un arresto a un'allocazione qualsiasi, come la memoria finita (cas_port_test fa lo stesso sul PC).
    port::setAllocationPoll(1);
    std::uint32_t seed = 1;
    int anywhere = 0;
    for (const char* c : kCases) {
        g_polls = 0; g_stopAt = 1L << 30;
        (void)port::eval(c, settings);
        const long total = g_polls;
        for (int i = 0; i < 12 && total > 1; ++i) {
            seed = seed * 1664525u + 1013904223u;
            g_polls = 0; g_stopAt = static_cast<long>((seed >> 8) % static_cast<std::uint32_t>(total));
            const port::Reply r = port::eval(c, settings);
            g_stopAt = -1;
            if (r.stop == port::Stop::Break) ++anywhere;
            port::close(); port::open();
        }
        if (port::eval("factor(x^2-1)", settings).text != "(x-1)*(x+1)") ++bad;
    }
    port::setAllocationPoll(0);
    std::printf("interruzioni %d, a un'allocazione qualsiasi %d, calcoli dopo sbagliati %d\n", stops, anywhere, bad);
    port::close();
    port::open();
    std::printf("riaperto: %u B\n", static_cast<unsigned>(port::stats().used));
    port::close();
    return bad;
}
