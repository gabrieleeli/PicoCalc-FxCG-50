#pragma once
// v1.33.0 (solo Pimoroni Pico Plus 2 W): i tempi del CAS per SYSTEM › DIAG.
#include "cas.hpp"

namespace fx::cas {

// SYSTEM › DIAG › CAS: gli esempi X1…X30 (PROGETTO_CAS.md §4.1) e i comandi N1…N15 della
// v1.35.0 uno alla volta, con i millisecondi, poi pila, memoria e il piu' lento. I tempi veri si misurano sulla scheda.
class Bench {
public:
    struct Line { bool ok{true}; std::string text; };
    explicit Bench(step::Clock clock);
    ~Bench();
    bool tick();                                     // un passo; false quando ha finito
    void cancel();                                   // AC
    bool running() const noexcept { return running_; }
    const std::vector<Line>& lines() const noexcept { return lines_; }
    static int count() noexcept;
private:
    void next();
    void add(bool ok, std::string text);
    step::Clock clock_;
    std::unique_ptr<Job> job_;
    std::unique_ptr<EvalTask> task_;                 // N1…N15 (v1.35.0): comandi interi
    port::Reply reply_;
    std::vector<Line> lines_;
    int index_{-1}, slowest_{-1}, failed_{0};
    std::uint32_t started_{0}, total_{0}, slowestMs_{0};
    std::size_t stackPeak_{0}, heapPeak_{0};
    bool running_{true}, wasOpen_{false};
};

} // namespace fx::cas
