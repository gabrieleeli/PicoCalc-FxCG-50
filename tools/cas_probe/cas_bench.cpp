// Prova CAS (Giac) sulla scheda: esegue i casi e mostra i millisecondi. NON e' la modalita' CAS.
#include "board_port.hpp"
#include "coroutine.hpp"
#include "mem_pools.hpp"
#include "ui_kit.hpp"
#include "pico/stdlib.h"
#include <cstdio>
#include <cstring>
extern "C" { void casb_open(); void casb_close(); void casb_break(int); int casb_run(const char*, char*, int); }
namespace {
const char* const kCases[] = {
#include "cases.inc"
};
constexpr int kN = sizeof(kCases) / sizeof(kCases[0]);
struct Job { int index; char out[256]; int ok; bool open; } job;
void body(void*) { try { if (job.open) casb_open(); else job.ok = casb_run(kCases[job.index], job.out, sizeof job.out); } catch (...) { job.ok = 0; std::strcpy(job.out, "EXC"); } }
bool waitKey() { std::uint16_t raw = 0; while (true) { board::service(); if (board::pollKey(raw) && (raw >> 8) == 1) return true; board::idle(); } }
}
void casBench() {
    auto& c = board::graphics();
    constexpr std::size_t Stack = 64u * 1024u;
    std::uint32_t total = 0, slowest = 0; int slowIndex = 0, bad = 0; std::size_t stackMax = 0;
    auto run = [&](std::uint32_t& us) {
        fx::coro::Coroutine co(Stack, body, nullptr);
        const auto t0 = time_us_64(); while (!co.finished()) co.resume(); us = static_cast<std::uint32_t>(time_us_64() - t0);
        const std::size_t used = Stack - co.stackUntouched(); if (used > stackMax) stackMax = used;
    };
    c.clear(0xFFFF); ui::text(c, 4, 2, "PROVA CAS (Giac): millisecondi", 0x0000); board::invalidate(); board::present();
    std::uint32_t us = 0; char line[96];
    job.open = true; run(us); job.open = false;
    std::printf("[cas] avvio %lu us\n", static_cast<unsigned long>(us));
    int row = 0;
    for (int i = 0; i < kN; ++i) {
        job.index = i; job.out[0] = 0; run(us); total += us / 1000; if (!job.ok) ++bad;
        if (us > slowest) { slowest = us; slowIndex = i; }
        const auto s = mem::stats(mem::Pool::SRAM), p = mem::stats(mem::Pool::PSRAM_BOARD);
        std::printf("[cas] %8lu us  sram %u psram %u  %s => %s\n", static_cast<unsigned long>(us), static_cast<unsigned>(s.used), static_cast<unsigned>(p.used), kCases[i], job.out);
        if (row == 22) { ui::text(c, 4, 306, "un tasto: avanti", 0x001F, font::Face::Small); board::invalidate(); board::present(); waitKey(); c.clear(0xFFFF); row = 0; }
        std::snprintf(line, sizeof line, "%7lu.%lu %c %.38s", static_cast<unsigned long>(us / 1000), static_cast<unsigned long>(us / 100 % 10), job.ok ? ' ' : '!', kCases[i]);
        ui::text(c, 4, 22 + 12 * row++, line, us > 1000000 ? 0xF800 : 0x0000, font::Face::Small); board::invalidate(); board::present();
    }
    ui::text(c, 4, 306, "un tasto: riepilogo", 0x001F, font::Face::Small); board::invalidate(); board::present(); waitKey();
    casb_close();
    const auto s = mem::stats(mem::Pool::SRAM), p = mem::stats(mem::Pool::PSRAM_BOARD);
    c.clear(0xFFFF); int y = 10; auto put = [&](const char* t) { ui::text(c, 4, y, t, 0x0000); y += 20; std::printf("[cas] %s\n", t); };
    std::snprintf(line, sizeof line, "Calcoli %d, eccezioni %d", kN, bad); put(line);
    std::snprintf(line, sizeof line, "Totale %lu ms", static_cast<unsigned long>(total)); put(line);
    std::snprintf(line, sizeof line, "Piu' lento %lu ms:", static_cast<unsigned long>(slowest / 1000)); put(line); put(kCases[slowIndex]);
    std::snprintf(line, sizeof line, "Pila massima %u B", static_cast<unsigned>(stackMax)); put(line);
    std::snprintf(line, sizeof line, "Picco SRAM %u B", static_cast<unsigned>(s.peakUsed)); put(line);
    std::snprintf(line, sizeof line, "Picco PSRAM %u B", static_cast<unsigned>(p.peakUsed)); put(line);
    put("Fotografa e premi un tasto:"); put("parte il firmware normale"); board::invalidate(); board::present(); waitKey();
}
