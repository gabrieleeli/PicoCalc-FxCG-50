// CAS (v1.33.0): porta di Giac — memoria con un tetto, chiusura che restituisce tutto, AC in
// ogni punto, pila, errori puliti (CA-44, CA-45). Con "-" legge comandi di Giac da stdin.
#include "cas.hpp"
#include "mem_pools.hpp"
#include "test_util.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <malloc.h>
#include <string>

using namespace fx;
using namespace fx::cas;

namespace {
const char* const kCases[] = {
#include "cas_port_cases.inc"
};

// Esegue un comando in un Job; stopAt >= 0: AC alla domanda numero stopAt.
struct Outcome { port::Reply reply; Stop stop{Stop::None}; std::size_t stack{0}; bool hit{false}; };
Outcome run(const char* command, long stopAt = -1, port::Settings settings = {}) {
    Outcome out;
    Job job([&] { out.reply = Job::run(command, settings); });
    if (stopAt < 0) {
        step::Budget budget;
        while (!job.step(budget)) {}
    } else {
        step::Budget budget(static_cast<std::size_t>(stopAt) + 1, 0, nullptr);
        if (!job.step(budget)) { out.hit = true; job.cancelled(); }
    }
    out.stop = job.stopped();
    out.stack = job.stackPeak();
    return out;
}
std::size_t live() { return mem::stats(mem::Pool::SRAM).used + mem::stats(mem::Pool::PSRAM_BOARD).used; }
} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        std::string line;
        Engine::open();
        while (std::getline(std::cin, line)) {
            if (line.empty() || line[0] == '#') { std::cout << line << "\n"; continue; }
            const Outcome o = run(line.c_str());
            std::cout << line << (o.reply.ok ? " => " : " [ERR " + std::string(stopMessage(o.stop)) + "] ") << o.reply.text << std::endl;
        }
        return 0;
    }
    #define SECTION(name) std::printf("- %s\n", name)
    {
        SECTION("apertura e chiusura: tutta la memoria torna, le variabili globali tornano com'erano");
        const std::size_t before = live();
        Engine::open();
        Engine::close();
        const std::uint32_t closed = port::globalsChecksum();
        for (int i = 0; i < 30; ++i) {
            Engine::open();
            CHECK(run("factor(x^4-5x^2+4)").reply.text == "(x-2)*(x-1)*(x+1)*(x+2)");
            CHECK(run("int(x*exp(x),x)").reply.ok);
            if (i % 3 == 0) CHECK(run("expand((x+y+1)^20)", 200).hit);        // anche con un AC a meta'
            Engine::close();
            CHECK(port::globalsChecksum() == closed);
        }
        CHECK(live() == before);
        CHECK(!port::isOpen());
    }
    {
        SECTION("i 49 calcoli della prova");
        Engine::open();
        std::size_t stack = 0, peak = 0;
        for (const char* c : kCases) {
            port::resetPeak();
            const Outcome o = run(c);
            const bool big = !std::strcmp(c, "1000!");                        // oltre il limite: mai +infinito
            CHECK(big ? o.stop == Stop::TooBig && !o.reply.ok : o.reply.ok && o.stop == Stop::None);
            if (o.stack > stack) stack = o.stack;
            if (!big && port::stats().peak > peak) peak = port::stats().peak;
        }
        std::printf("  pila %zu B, picco %zu B di %zu\n", stack, peak, port::stats().capacity);
        CHECK(run("2^200").reply.text == "1606938044258990275541962092341162602522202993782792835301376");
        CHECK(!run("solve(x+").reply.ok);
        Engine::close();
    }
    {
        SECTION("AC in punti diversi di ogni calcolo: uscita pulita, calcolo dopo giusto");
        const std::size_t before = live();
        Engine::open();
        int interrupted = 0;
        for (const char* c : kCases)
            for (long at : {0L, 1L, 2L, 5L, 11L, 40L, 150L, 600L, 2500L}) {
                const Outcome o = run(c, at);
                if (!o.hit) break;
                ++interrupted;
                CHECK(o.stop == Stop::Break);
                CHECK(run("factor(x^2-1)").reply.text == "(x-1)*(x+1)");
            }
        std::printf("  %d interruzioni\n", interrupted);
        CHECK(interrupted > 250);
        Engine::close();
        CHECK(live() == before);
    }
    {
        // Trovato da fuzz_cas: un vettore di Giac restava a meta' se l'eccezione usciva da new.
        SECTION("arresto a un'allocazione qualsiasi (come la memoria finita): il motore resta sano");
        const int turns = argc > 2 && !std::strcmp(argv[1], "stress") ? std::atoi(argv[2]) : 30;
        port::setAllocationPoll(1);
        const std::size_t before = live();
        Engine::open();
        std::uint32_t seed = argc > 3 ? static_cast<std::uint32_t>(std::atoi(argv[3])) : 1;
        int stopped = 0;
        for (const char* c : kCases) {
            (void)run(c);
            const std::uint32_t total = port::stats().polls;
            for (int i = 0; i < turns && total > 1; ++i) {
                seed = seed * 1664525u + 1013904223u;
                const Outcome o = run(c, static_cast<long>((seed >> 8) % total));
                stopped += o.hit ? 1 : 0;
                if (o.hit && o.stop != Stop::Break && argc > 1) std::printf("  %s: arresto %d\n", c, static_cast<int>(o.stop));
                CHECK(!o.hit || o.stop == Stop::Break);
            }
            CHECK(run("factor(x^2-1)").reply.text == "(x-1)*(x+1)");
        }
        std::printf("  %d arresti\n", stopped);
        CHECK(stopped > 20 * turns);
        Engine::close();
        CHECK(live() == before);
        port::setAllocationPoll(0);
    }
    {
        SECTION("tetto della memoria: Memory ERROR, poi si continua");
        port::Config small;
        small.capBytes = 96u * 1024u;
        Engine::configure(small);
        Engine::open();
        const Outcome o = run("expand((x+y+1)^20)");
        CHECK(!o.reply.ok && o.stop == Stop::Memory);
        CHECK(run("expand((x+1)^3)").reply.text == "x^3+3*x^2+3*x+1");
        Engine::close();
        Engine::configure(port::Config{});
        Engine::open();
        CHECK(run("expand((x+y+1)^20)").reply.ok);
        // 2^300000: contarne le cifre era un lavoro quadratico senza una domanda di arresto.
        for (const char* c : {"3^500000", "2^300000", "3^90000", "3^5000", "100000!", "1000000!", "comb(100000,50000)", "expand((x+y+z+t+1)^60)"}) {
            const Outcome big = run(c);
            CHECK(!big.reply.ok && (big.stop == Stop::Memory || big.stop == Stop::TooBig));
            if (big.reply.ok) std::printf("  %s => %.60s\n", c, big.reply.text.c_str());
        }
        CHECK(run("1+1").reply.text == "2");
        Engine::close();
    }
    {
        SECTION("pila: Stack ERROR invece di un crash");
        Engine::open();
        std::string deep;
        for (int i = 0; i < 20000; ++i) deep += "sin(";
        deep += "x";
        deep.append(20000, ')');
        const Outcome o = run(deep.c_str());
        CHECK(!o.reply.ok);
        CHECK(run("1+1").reply.text == "2");
        Engine::close();
    }
    {
        SECTION("tempo massimo e lavoro abbandonato");
        std::uint32_t now = 0;
        Engine::open();
        port::Reply reply;
        Job slow([&] { reply = Job::run("int(1/(x^8+1),x)", {}); }, [&] { return now += 5; }, 400);
        const step::Clock clock = [&] { return now; };
        while (true) { step::Budget b(10, 0, &clock); if (slow.step(b)) break; }
        CHECK(slow.stopped() == Stop::Time);
        { Job dropped([&] { reply = Job::run("factor(x^40-1)", {}); }); step::Budget b(5, 0, nullptr); CHECK(!dropped.step(b)); }
        CHECK(run("1+1").reply.text == "2");
        Engine::close();
    }
    return testutil::finish("cas_port_test");
}
