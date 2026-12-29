// SYSTEM › DIAG › CAS (vedi cas.hpp): i tempi degli esempi X1…X30.
#include "cas_bench.hpp"
#include "mem_pools.hpp"
#include <cstdio>

namespace fx::cas {
namespace {
struct Example { const char* name; const char* command; };
constexpr Example kExamples[] = {
    {"X1", "factor(x^4-5x^2+4)"}, {"X2", "factor(x^4+4)"}, {"X3", "normal((x^3-1)/(x^2-1))"},
    {"X4", "partfrac((3x+5)/(x^2-x-2))"}, {"X5", "expand((x-2)^5)"}, {"X6", "2^200"},
    {"X7", "factor(diff(x^2*exp(-x),x))"}, {"X8", "normal(diff(ln((x-1)/(x+1)),x))"}, {"X9", "int(x*exp(x),x)"},
    {"X10", "int(1/(x^2+4),x)"}, {"X11", "int((3x+5)/(x^2-x-2),x)"}, {"X12", "int(sin(x)^2,x)"},
    {"X13", "int(ln(x),x,1,e)"}, {"X14", "int(1/x^2,x,1,inf)"}, {"X15", "int(1/x^2,x)"},
    {"X16", "limit(sin(3x)/x,x,0)"}, {"X17", "limit((1+2/x)^x,x,inf)"}, {"X18", "limit(sqrt(x^2+x)-x,x,inf)"},
    {"X19", "[limit(1/x,x,0,-1),limit(1/x,x,0,1)]"}, {"X20", "series(exp(x)*cos(x),x,0,4,polynom)"},
    {"X21", "solve(x^4-5x^2+4=0,x)"}, {"X22", "solve(sqrt(x+3)=x+1,x)"}, {"X23", "solve(4^x-3*2^x+2=0,x)"},
    {"X24", "solve((x-1)/(x+2)>=0,x)"}, {"X25", "linsolve([2x+a=5,x-a=1],[x,a])"}, {"X26", "solve(x^2-2x-a=0,x)"},
    {"X27", "solve(x^3-3x+1=0,x)"}, {"X28", "int(exp(-x^2),x)"}, {"X29", "solve(ln(x-1)+ln(x+1)=ln(3),x)"},
    {"X30", "simplify(sqrt(x^2))"}};
constexpr int kCount = static_cast<int>(sizeof kExamples / sizeof kExamples[0]);
} // namespace

int Bench::count() noexcept { return kCount; }

Bench::Bench(step::Clock clock) : clock_(std::move(clock)), wasOpen_(Engine::isOpen()) {}

Bench::~Bench() {
    job_.reset();
    if (!wasOpen_) Engine::close();
}

void Bench::add(bool ok, std::string text) {
    std::printf("[DIAG] %s CAS %s\n", ok ? "OK  " : "FAIL", text.c_str());
    lines_.push_back({ok, std::move(text)});
}

void Bench::next() {
    ++index_;
    if (index_ >= kCount) {
        char b[112];
        std::snprintf(b, sizeof b, "Totale %lu ms, falliti %d, il piu' lento %s: %lu ms", static_cast<unsigned long>(total_), failed_,
                      slowest_ < 0 ? "-" : kExamples[slowest_].name, static_cast<unsigned long>(slowestMs_));
        add(failed_ == 0, b);
        std::snprintf(b, sizeof b, "Pila %u B di %u, memoria %u KB", static_cast<unsigned>(stackPeak_), static_cast<unsigned>(StackBytes),
                      static_cast<unsigned>(heapPeak_ / 1024));
        add(true, b);
        job_.reset();
        if (!wasOpen_) Engine::close();
        running_ = false;
        return;
    }
    started_ = clock_();
    const char* command = kExamples[index_].command;
    job_ = std::make_unique<Job>([this, command] { reply_ = Job::run(command, port::Settings{}); }, clock_);
}

bool Bench::tick() {
    if (!running_) return false;
    if (index_ < 0) {
        started_ = clock_();
        Engine::open();
        add(true, "Avvio del motore: " + std::to_string(clock_() - started_) + " ms");
        next();
        return true;
    }
    step::Budget budget(0, 100, &clock_);
    if (!job_->step(budget)) return true;
    const std::uint32_t ms = clock_() - started_;
    const bool ok = job_->stopped() == Stop::None && reply_.ok;
    if (!ok) ++failed_;
    total_ += ms;
    if (slowest_ < 0 || ms > slowestMs_) { slowest_ = index_; slowestMs_ = ms; }
    if (job_->stackPeak() > stackPeak_) stackPeak_ = job_->stackPeak();
    if (port::stats().peak > heapPeak_) heapPeak_ = port::stats().peak;
    std::string text = ok ? reply_.text : std::string(stopMessage(job_->stopped()));
    if (text.size() > 40) text = text.substr(0, 37) + "...";
    add(ok, std::string(kExamples[index_].name) + "  " + std::to_string(ms) + " ms  " + text);
    next();
    return running_;
}

void Bench::cancel() {
    if (!running_) return;
    job_.reset();
    if (!wasOpen_) Engine::close();
    running_ = false;
    add(true, "Interrotto con AC");
}

} // namespace fx::cas
