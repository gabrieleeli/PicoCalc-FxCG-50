// CAS: lavori a passi, motore, tabella dei comandi di Giac, comandi dell'utente (vedi cas.hpp).
// Con cas_port.cpp e' l'unico file che conosce Giac: gli altri chiedono con Machine::ask.
#include "cas_internal.hpp"
#include "cas_steps.hpp"
#include "exam_mode.hpp"
#include <algorithm>
#include <map>
#include <new>

namespace fx::cas {
namespace {
Job* g_job = nullptr;              // il lavoro la cui coroutine e' in esecuzione
bool g_dirty = false;              // il motore va rimesso a nuovo prima del prossimo calcolo
port::Config g_config;
} // namespace

const char* stopMessage(Stop stop) noexcept {
    switch (stop) {
    case Stop::None: return "";
    case Stop::Break: return "Break";
    case Stop::Memory: return "Memory ERROR: calcolo troppo grande per la memoria del CAS";
    case Stop::Stack: return "Stack ERROR: espressione troppo annidata";
    case Stop::Time: return "Time Out: calcolo troppo lungo";
    case Stop::TooBig: return "Memory ERROR: numero troppo grande";
    case Stop::Failure: return "Math ERROR: calcolo non riuscito";
    }
    return "";
}

const char* const BlockedText = "Examination: CAS non disponibile durante l'esame";
bool allowed() noexcept { return !exam::active() || exam::allowed(app::AppId::Cas); }

Lease::Lease() { if (!Engine::isOpen()) { Engine::open(); opened_ = true; } }
Lease::~Lease() { if (opened_) Engine::close(); }

Result runCommand(const std::string& input, const Options& options, const Memory& memory, const std::function<bool()>& pause, step::Clock clock, std::uint32_t timeMs) {
    EvalTask task(input, memory, options, std::move(clock), {}, timeMs);
    for (;;) {
        step::Budget budget(400, 0, nullptr);
        if (task.step(budget)) break;
        if (pause && pause()) { task.cancelled(); break; }
    }
    return task.result();
}

// ---------------------------------------------------------------- motore
void Engine::open() {
    port::open(g_config);
    g_dirty = false;
}
void Engine::close() noexcept {
    port::close();
    g_dirty = false;
}
bool Engine::isOpen() noexcept { return port::isOpen(); }
void Engine::markDirty() noexcept { g_dirty = true; }
void Engine::configure(const port::Config& config) noexcept { g_config = config; }

// ---------------------------------------------------------------- lavoro
Job::Job(Body body, step::Clock clock, std::uint32_t timeMs)
    : body_(std::move(body)), clock_(std::move(clock)), timeMs_(timeMs),
      coroutine_(std::make_unique<coro::Coroutine>(StackBytes, &Job::entry, this)) {}

Job::~Job() {
    if (!finished_) cancelled();
}

#ifdef FXAI_CAS_STACK_PROBE
std::size_t stackProbe = StackReserve;            // tools/cas_probe/stack_probe.cpp la sposta per misurare
static std::size_t reserve() noexcept { return stackProbe; }
#else
static constexpr std::size_t reserve() noexcept { return StackReserve; }
#endif
void Job::entry(void* p) {
    Job& self = *static_cast<Job*>(p);
    // Le eccezioni non attraversano il cambio di pila: si riportano in step().
    try {
        self.body_();
    } catch (const port::detail::StopError&) {
        if (self.stop_ == Stop::None) self.stop_ = Stop::Failure;
    } catch (const std::bad_alloc&) {
        self.stop_ = Stop::Memory;
    } catch (...) {
        self.error_ = std::current_exception();
    }
}

Stop Job::poll(void* p) { return static_cast<Job*>(p)->ask(); }

// Chiamata dentro la coroutine: cede il controllo se il passo e' finito, poi dice se fermarsi.
Stop Job::ask() {
    if (request_ == Stop::None && budget_ && !budget_->consume()) {
        coroutine_->yield();
        if (request_ == Stop::None && clock_ && timeMs_ && static_cast<std::uint32_t>(clock_() - started_) >= timeMs_) request_ = Stop::Time;
    }
    if (request_ == Stop::None && allowance_ && !--allowance_) return Stop::TooBig;
    return request_;
}

bool Job::step(step::Budget& budget) {
    if (finished_) return true;
    if (!coroutine_->started() && clock_) started_ = clock_();
    budget_ = &budget;
    Job* outer = g_job;
    g_job = this;
    port::setPoll(&Job::poll, this);
    port::setStackLimit(coroutine_->stackBottom() + reserve());
    stackFloor = reinterpret_cast<std::uintptr_t>(coroutine_->stackBottom()) + reserve();
    coroutine_->resume();
    stackFloor = outer ? reinterpret_cast<std::uintptr_t>(outer->coroutine_->stackBottom()) + reserve() : 0;
    port::setStackLimit(nullptr);
    port::setPoll(nullptr, nullptr);
    g_job = outer;
    budget_ = nullptr;
    if (!coroutine_->finished()) return false;
    finish();
    if (error_) {
        std::exception_ptr error;
        std::swap(error, error_);
        std::rethrow_exception(error);
    }
    return true;
}

void Job::finish() noexcept {
    finished_ = true;
    stackPeak_ = coroutine_->stackBytes() - coroutine_->stackUntouched();
    coroutine_.reset();
}

void Job::cancelled() {
    if (finished_) return;
    if (!coroutine_->started()) {
        stop_ = Stop::Break;
        finish();
        return;
    }
    request_ = Stop::Break;
    step::Budget unlimited;
    // Una ripresa basta (ogni domanda lancia); il ciclo copre un corpo che cede ancora.
    while (!finished_) {
        try { (void)step(unlimited); } catch (...) {}
    }
    if (stop_ == Stop::None) stop_ = Stop::Break;
}

std::uintptr_t stackFloor = 0;

void outOfStack() { Job::stackExhausted(); }

void Job::stackExhausted() {
    if (g_job) g_job->stop_ = Stop::Stack;
    throw port::detail::StopError{};
}

void Job::checkpoint() {
    if (!g_job) return;
    const Stop why = g_job->ask();
    if (why == Stop::None) return;
    g_job->stop_ = why;
    throw port::detail::StopError{};
}

bool Job::recover() noexcept {
    if (!g_job || g_job->stop_ == Stop::Break || g_job->stop_ == Stop::Time) return false;
    g_job->stop_ = Stop::None;
    return true;
}

port::Reply Job::run(const std::string& command, const port::Settings& settings) {
    port::Reply reply = attempt(command, settings);
    // Un errore interno di Giac (indice fuori da un vettore, abort) vale «non trovato»: chi ha
    // chiesto lo dice con le sue parole, e il prossimo comando trova un motore nuovo.
    if (reply.stop == Stop::Failure) reply.stop = Stop::None;
    if (reply.stop != Stop::None) {
        if (g_job) g_job->stop_ = reply.stop;
        throw port::detail::StopError{};
    }
    return reply;
}

port::Reply Job::attempt(const std::string& command, const port::Settings& settings, std::uint32_t most) {
    if (g_dirty) {                                    // dopo un arresto: motore nuovo
        port::close();
        g_dirty = false;
    }
    if (!port::isOpen()) port::open(g_config);
    if (g_job) g_job->allowance_ = most;
    port::Reply reply = port::eval(command.c_str(), settings);
    if (g_job) g_job->allowance_ = 0;
    if (reply.stop == Stop::None) return reply;
    g_dirty = true;
    if (reply.stop == Stop::Break || reply.stop == Stop::Time) {
        if (g_job) g_job->stop_ = reply.stop;
        throw port::detail::StopError{};
    }
    return reply;
}

// ---------------------------------------------------------------- comandi di Giac (tabella unica)
namespace {
struct Command {
    G id;
    const char* name;
    bool rationals;                    // scomposizione sui razionali: withsqrt(0)
    const char* tail;                  // argomenti fissi in coda
};
constexpr Command kGiac[] = {
    {G::Eval, "", false, ""}, {G::Simplify, "simplify", false, ""}, {G::Normal, "normal", false, ""}, {G::Expand, "expand", false, ""},
    {G::Factor, "factor", true, ""}, {G::FactorInteger, "ifactor", true, ""}, {G::PartFrac, "partfrac", true, ""}, {G::Collect, "collect", true, ""},
    {G::TrigExpand, "trigexpand", false, ""}, {G::TrigLinear, "tlin", false, ""}, {G::TrigCollect, "tcollect", false, ""},
    {G::LnExpand, "lnexpand", false, ""}, {G::LnCollect, "lncollect", false, ""}, {G::Gcd, "gcd", true, ""}, {G::Lcm, "lcm", true, ""},
    {G::Quo, "quo", true, ""}, {G::Rem, "rem", true, ""}, {G::Diff, "diff", false, ""}, {G::Integrate, "int", false, ""}, {G::IntegrateBetween, "int", false, ""},
    {G::Limit, "limit", false, ""}, {G::LimitSide, "limit", false, ""}, {G::Taylor, "series", false, ",polynom"}, {G::Sum, "sum", false, ""},
    {G::Product, "product", false, ""}, {G::Solve, "solve", false, ""}, {G::LinSolve, "linsolve", false, ""}, {G::Determinant, "det", false, ""},
    {G::Resultant, "resultant", false, ""}, {G::Coefficients, "symb2poly", false, ""}, {G::Assume, "assume", false, ""}, {G::Purge, "purge", false, ""},
    {G::ExpandLn, "expexpand", false, ""}, {G::Inverse, "inv", false, ""}, {G::Rank, "rank", false, ""}, {G::Desolve, "desolve", false, ""},
    {G::Real, "re", false, ""}, {G::Imaginary, "im", false, ""},
    {G::DeterminantMinors, "det_minor", false, ""}, {G::Groebner, "gbasis", true, ",plex"}, {G::Laplace, "laplace", false, ""}, {G::InverseLaplace, "ilaplace", false, ""}};
const Command& commandOf(G g) {
    for (const Command& c : kGiac) if (c.id == g) return c;
    return kGiac[0];
}
} // namespace

Machine::Machine(const Options& o) : options(o) {
    env.angle = o.angle;
    env.complexNumbers = o.complexNumbers;
    settings.angle = o.angle == AngleUnit::Radian ? port::Settings::Angle::Radian : o.angle == AngleUnit::Degree ? port::Settings::Angle::Degree : port::Settings::Angle::Gradian;
    settings.complexNumbers = o.complexNumbers;
    settings.realVariables = o.realVariables;
}

void Machine::note(const std::string& s) {
    if (std::find(notes.begin(), notes.end(), s) == notes.end()) notes.push_back(s);
}

namespace {
std::string commandText(const Command& c, const std::vector<E>& args) {
    std::string t = c.name;
    t += "(";
    for (std::size_t i = 0; i < args.size(); ++i) t += (i ? "," : "") + giac(args[i]);
    return t + c.tail + ")";
}
} // namespace

// Oltre, una semplificazione facoltativa si lascia perdere: con questo tetto nessun risultato dei test cambia.
constexpr std::uint32_t OptionalPolls = 60000;

E Machine::attempt(G g, const std::vector<E>& args) {
    const Command& c = commandOf(g);
    port::Settings s = settings;
    s.squareRoots = !c.rationals;
    const port::Reply r = Job::attempt(commandText(c, args), s, OptionalPolls);
    return r.ok ? fromGiac(r.text) : nullptr;
}

E Machine::ask(G g, const std::vector<E>& args, std::string* raw) {
    const Command& c = commandOf(g);
    port::Settings s = settings;
    s.squareRoots = !c.rationals;
    const port::Reply r = Job::run(commandText(c, args), s);
    if (raw) *raw = r.text;
    if (!r.ok) return nullptr;
    E e = fromGiac(r.text);
    if (!e && r.text.size() > 6000) throw Refusal{"Risultato troppo lungo da mostrare"};
    return e;
}

// ---------------------------------------------------------------- confronti
namespace {
// Aritmetica modulo un primo: per interi e polinomi troppo grandi per i double.
struct Modular {
    std::uint64_t p;
    const std::map<std::string, std::uint64_t>& values;
    std::uint64_t power_(std::uint64_t b, std::uint64_t e) const { std::uint64_t r = 1; for (b %= p; e; e >>= 1) { if (e & 1) r = r * b % p; b = b * b % p; } return r; }
    std::optional<std::uint64_t> eval(const E& e) const {
        switch (e->op) {
        case Op::Num: {
            std::uint64_t r = 0;
            const bool minus = e->text[0] == '-';
            for (std::size_t i = minus; i < e->text.size(); ++i) r = (r * 10 + static_cast<std::uint64_t>(e->text[i] - '0')) % p;
            return minus ? (p - r) % p : r;
        }
        case Op::Var: { const auto it = values.find(e->text); if (it == values.end()) return std::nullopt; return it->second % p; }
        case Op::Add: { std::uint64_t r = 0; for (const E& a : e->args) { const auto v = eval(a); if (!v) return v; r = (r + *v) % p; } return r; }
        case Op::Mul: { std::uint64_t r = 1; for (const E& a : e->args) { const auto v = eval(a); if (!v) return v; r = r * *v % p; } return r; }
        case Op::Pow: {
            const auto b = eval(e->args[0]);
            std::int64_t n, d;
            if (!b || !rational(e->args[1], n, d) || d != 1) return std::nullopt;
            if (n >= 0) return *b == 0 && n == 0 ? std::nullopt : std::optional(power_(*b, static_cast<std::uint64_t>(n)));
            if (*b == 0) return std::nullopt;
            return power_(power_(*b, p - 2), static_cast<std::uint64_t>(-n));
        }
        case Op::Fn: {
            std::int64_t n, d;
            if (e->text != "factorial" || !rational(e->args[0], n, d) || d != 1 || n < 0 || n > 5000) return std::nullopt;
            std::uint64_t r = 1;
            for (std::int64_t i = 2; i <= n; ++i) r = r * static_cast<std::uint64_t>(i) % p;
            return r;
        }
        default: return std::nullopt;
        }
    }
};
// 1 uguali, 0 diverse, -1 non sono espressioni razionali.
int modularCompare(const E& a, const E& b) {
    std::vector<std::string> names;
    collectVars(a, names);
    collectVars(b, names);
    int good = 0;
    std::uint64_t seed = 0x9E3779B97F4A7C15ull;
    for (std::uint64_t p : {2147483647ull, 2147483629ull, 2147483587ull, 2147483579ull}) {
        std::map<std::string, std::uint64_t> values;
        for (const auto& n : names) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; values[n] = 2 + seed % 2000000000ull; }
        const Modular m{p, values};
        const auto x = m.eval(a), y = m.eval(b);
        if (!x) continue;
        if (!y || *x != *y) return !y ? -1 : 0;
        ++good;
    }
    return good >= 3 ? 1 : -1;
}
} // namespace

bool Machine::verified(const E& original, const E& result, bool mayShrink) {
    CheckOptions o;
    o.conditions = conditions;
    o.mayShrink = mayShrink;
    const Check c = equalValues(original, result, env, o);
    if (c.ok) return true;
    if (!c.where.empty()) return false;                // un punto le smentisce
    return modularCompare(original, result) == 1;
}

bool Machine::zero(const E& e) {
    const E t = tidy(e);
    if (isNum(t, 0)) return true;
    const E s = ask(G::Simplify, {t});
    return s && isNum(tidy(s), 0) && verified(t, num(0));
}

Sign Machine::sign(const E& c) {
    const auto of = [&](const E& e) {
        const Value v = evaluate(e, env);
        if (v.state == Value::State::Undefined) return Sign::Undefined;
        if (!v.ok() || v.z.imag() != 0) return Sign::Unknown;
        if (v.real() == 0 && v.error == 0) return Sign::Zero;
        if (std::abs(v.real()) <= 32 * v.error) return Sign::Unknown;
        return v.real() > 0 ? Sign::Positive : Sign::Negative;
    };
    Sign s = of(c);
    if (s != Sign::Unknown) return s;
    s = of(tidy(c));                                   // (−2+2)^−1: qui lo zero e' esatto
    if (s != Sign::Unknown) return s;
    const E e = attempt(G::Simplify, {c});
    if (e && (isConst(e, "undef") || isInfinite(e))) return Sign::Undefined;
    if (!e || !readable(e)) return Sign::Unknown;
    const E t = tidy(e);
    if (isNum(t, 0)) return Sign::Zero;
    return of(t);
}

namespace {
bool cosineBelow(const E& e) {
    std::int64_t n, d;
    if (e->op == Op::Pow && rational(e->args[1], n, d) && n < 0 && contains(e->args[0], Op::Fn, "cos")) return true;
    return std::any_of(e->args.begin(), e->args.end(), cosineBelow);
}
} // namespace

E Machine::best(const E& original, const std::vector<E>& list_, bool mayShrink) {
    E out;
    for (const E& e : list_) {
        if (!e || !readable(e)) continue;
        if (!settings.complexNumbers && contains(e, Op::Const, "i") && !contains(original, Op::Const, "i")) continue;
        const E t = tidy(e);
        // una tangente che prima non c'era toglie i punti π/2+kπ (v1.35.0)
        if (contains(t, Op::Fn, "tan") && !contains(original, Op::Fn, "tan") && !cosineBelow(original)) continue;
        if (out && weight(t) >= weight(out)) continue;
        if (verified(original, t, mayShrink)) out = t;
    }
    return out;
}

E Machine::simplest(const E& e) {
    if (isInfinite(e)) return e;
    const E t = tidy(e);
    std::int64_t n, d;
    if (t->op == Op::Var || rational(t, n, d)) return t;
    std::vector<E> list_{t, attempt(G::Simplify, {e}), attempt(G::Normal, {e})};
    if (!contains(t, Op::Const, "i")) list_.push_back(attempt(G::Factor, {e}));
    if (contains(e, Op::Fn, "sin") || contains(e, Op::Fn, "cos")) list_.push_back(attempt(G::TrigCollect, {e}));
    const E out = best(e, list_);
    return out ? out : t;
}

// ---------------------------------------------------------------- esistenza
E Machine::condition(const Need& n) {
    return rel(n.kind == Need::Kind::NonZero ? NotEqual : n.kind == Need::Kind::Positive ? ">" : GreaterEqual, n.u, num(0));
}

void Machine::needs(const E& e, std::vector<Need>& out) {
    guardStack();
    using K = Need::Kind;
    const std::function<void(K, const E&)> put = [&](K k, const E& u) {
        std::int64_t n, d;
        if (k == K::NonZero && u->op == Op::Mul) { for (const E& a : u->args) put(k, a); return; }
        if (k == K::NonZero && u->op == Op::Pow && rational(u->args[1], n, d) && n > 0) { put(k, u->args[0]); return; }
        if (k == K::NonZero && (isConst(u, "pi") || isConst(u, "e") || (u->op == Op::Pow && isConst(u->args[0], "e")))) return;
        if (rational(u, n, d) && (k == K::NonZero ? n != 0 : k == K::Positive ? n > 0 : n >= 0)) return;
        for (Need& o : out)
            if (same(o.u, u)) {                        // u≠0 e u≥0 insieme: u>0
                if (o.kind == k || o.kind == K::Positive) return;
                o.kind = K::Positive;
                return;
            }
        out.push_back({k, u});
    };
    const bool real = !env.complexNumbers;
    if (e->op == Op::Pow) {
        const E& b = e->args[0];
        std::int64_t n, d;
        if (rational(e->args[1], n, d)) {
            if (n < 0) {
                if (isFn(b, "sqrt") && real) put(K::Positive, b->args[0]);
                else put(K::NonZero, b);
            }
            if (d % 2 == 0 && real) put(n < 0 ? K::Positive : K::NonNegative, b);
            if (n == 0) put(K::NonZero, b);
        } else if (!isConst(b, "e") && !(rational(b, n, d) && n > 0) && !isConst(b, "pi")) put(K::Positive, b);
    }
    if (e->op == Op::Fn) {
        const std::string& f = e->text;
        const auto& a = e->args;
        if (f == "sqrt" && real) put(K::NonNegative, a[0]);
        if (f == "root") { std::int64_t n, d; if (real && rational(a[0], n, d) && n % 2 == 0) put(K::NonNegative, a[1]); }
        if (f == "ln" || (f == "log" && a.size() == 1)) put(real ? K::Positive : K::NonZero, a[0]);
        if (f == "log" && a.size() == 2) { put(K::Positive, a[1]); put(K::Positive, a[0]); put(K::NonZero, sub(a[0], num(1))); }
        if (f == "tan") put(K::NonZero, fn("cos", {a[0]}));
        if ((f == "asin" || f == "acos") && real) { put(K::NonNegative, sub(num(1), a[0])); put(K::NonNegative, add({a[0], num(1)})); }
        if (f == "acosh" && real) put(K::NonNegative, sub(a[0], num(1)));
        if (f == "atanh") { put(K::Positive, sub(num(1), a[0])); put(K::Positive, add({a[0], num(1)})); }
    }
    if (isFn(e, "piecewise")) {
        // v1.35.0: ln(x) nel tratto x>2 chiede x>0 solo li': la condizione diventa piecewise(…,1), che
        // fuori dal tratto e' sempre vera
        for (std::size_t i = 0; i < e->args.size(); ++i) {
            const bool last = i + 1 == e->args.size() && e->args.size() % 2;
            if (i % 2 == 0 && !last) continue;
            std::vector<Need> own;
            needs(e->args[i], own);
            for (const Need& n : own) {
                std::vector<E> a;
                for (std::size_t k = 0; k < (last ? i : i - 1); k += 2) { a.push_back(e->args[k]); a.push_back(num(1)); }
                if (last) a.push_back(n.u); else { a.push_back(e->args[i - 1]); a.push_back(n.u); a.push_back(num(1)); }
                out.push_back({n.kind, fn("piecewise", a)});
            }
        }
        return;
    }
    for (const E& a : e->args) needs(a, out);
}

namespace {
bool conditionImplied(const Need& n, const std::vector<Need>& list_) {
    for (const Need& o : list_)
        if (sortedKey(tidy(o.u)) == sortedKey(tidy(n.u)) && (o.kind == n.kind || o.kind == Need::Kind::Positive)) return true;
    return false;
}
} // namespace

// Le condizioni di `original` che `result` non mostra piu': (x³−1)/(x²−1) -> con x≠1.
void Machine::noteLostConditions(const E& original, const E& result) {
    std::vector<Need> before, after;
    needs(original, before);
    needs(result, after);
    for (const Need& n : before) {
        if (conditionImplied(n, after)) continue;
        std::vector<std::string> names;
        collectVars(n.u, names);
        if (names.empty() || impliedByAssumptions(condition(n))) continue;
        const std::string plain = "con " + human(rel(n.kind == Need::Kind::NonZero ? NotEqual : n.kind == Need::Kind::Positive ? ">" : GreaterEqual, tidy(n.u), num(0)));
        if (names.size() > 1) { note(plain); continue; }
        const std::string& x = names[0];
        try {
            if (n.kind == Need::Kind::NonZero) {
                // Solo i punti in cui il risultato esiste ancora
                const Roots r = solve(n.u, num(0), x);
                for (const Root& s : r.list) {
                    if (s.family) { note("con " + human(rel(NotEqual, var(x), s.value)) + ", k intero"); continue; }
                    std::vector<Need> at;
                    needs(substitute(result, x, s.value), at);
                    bool exists = true;
                    for (const Need& q : at) {
                        const Sign z = sign(q.u);
                        if (z == Sign::Undefined || (z == Sign::Zero && q.kind != Need::Kind::NonNegative) || (z == Sign::Negative && q.kind != Need::Kind::NonZero)) exists = false;
                    }
                    if (exists) note("con " + human(rel(NotEqual, var(x), s.value)));
                }
                continue;
            }
            const std::vector<std::string> saved = notes;
            E where;
            try { where = region({n}, nullptr, x); } catch (const Message&) { notes = saved; continue; }
            // il risultato esiste gia' solo li'?
            Env e = env;
            bool wider = false;
            std::vector<std::string> all{x};
            std::vector<std::string> others;
            collectVars(result, others);
            for (const auto& n_ : others) if (n_ != x) all.push_back(n_);
            for (int k = 0; k < 40 && !wider; ++k) { samplePoint(all, k, e); wider = evaluate(result, e).ok() && !holds(where, e).value_or(true); }
            notes = saved;
            if (wider) note("con " + human(where));
        } catch (const Refusal&) { note(plain); }
    }
}

// Le ipotesi del comando (x>0) bastano gia': in nessun punto permesso la condizione cade.
bool Machine::impliedByAssumptions(const E& c) const {
    if (conditions.empty()) return false;
    std::vector<std::string> names;
    collectVars(c, names);
    for (const E& h : conditions) collectVars(h, names);
    Env e = env;
    int seen = 0;
    for (int k = 0; k < 120; ++k) {
        samplePoint(names, k, e);
        bool allowed = true;
        for (const E& h : conditions) allowed = allowed && holds(h, e).value_or(false);
        if (!allowed) continue;
        ++seen;
        if (!holds(c, e).value_or(false)) return false;
    }
    return seen > 4;
}

// Condizioni sui parametri di una soluzione: −b/a -> a≠0; √(a+1) -> reali per a≥−1.
void Machine::noteParameters(const E& result, const std::string& except) {
    std::vector<Need> list_;
    needs(result, list_);
    std::map<std::string, std::vector<Need>> single;   // condizioni su una sola lettera: insieme
    for (const Need& n : list_) {
        std::vector<std::string> names;
        collectVars(n.u, names);
        names.erase(std::remove(names.begin(), names.end(), except), names.end());
        if (names.empty() || impliedByAssumptions(condition(n))) continue;
        if (names.size() == 1 && !containsVar(n.u, except)) { single[names[0]].push_back(n); continue; }
        const bool real = n.kind != Need::Kind::NonZero;
        if (std::find(notes.begin(), notes.end(), "con " + human(condition(n))) != notes.end()) continue;
        note((real ? "reali per " : "con ") + human(rel(real ? (n.kind == Need::Kind::Positive ? ">" : GreaterEqual) : NotEqual, tidy(n.u), num(0))));
    }
    for (const auto& [name, all] : single) for (const auto& f : parameterRange(all, name, "reali per ")) note(f);
}
std::vector<std::string> Machine::parameterRange(const std::vector<Need>& all, const std::string& name, const char* prefix) {
    std::vector<Need> ranges;
    for (const Need& n : all) if (n.kind != Need::Kind::NonZero) ranges.push_back(n);
    for (std::size_t i = 0, n = ranges.size(); i < n; ++i) { const E u = ranges[i].u; needs(u, ranges); }      // -a/(a-1)≥0: anche a≠1
    const std::vector<std::string> saved = notes;
    std::vector<std::string> found;
    E inside;
    if (!ranges.empty()) {
        try {
            inside = region(ranges, nullptr, name);
            // «con a≥-2» dice gia' «reali per a≥-9/4»
            bool told = rootRange != nullptr;
            Env e = env;
            for (int k = 0; told && k < 80; ++k) {
                e.set(name, 0.25 * (k - 40) + 0.0037);
                told = !holds(rootRange, e).value_or(true) || holds(inside, e).value_or(false);
            }
            if (!told) found.push_back(prefix + human(inside));
            lastRange = inside;
        }
        catch (const Message&) {}
        catch (const Refusal&) { for (const Need& n : ranges) found.push_back(prefix + human(condition(n))); }
    }
    for (const Need& n : all) {
        if (n.kind != Need::Kind::NonZero) continue;
        try {
            for (const Root& r : solve(n.u, num(0), name).list) {
                Env e = env;
                e.set(name, r.at);
                if (!r.family && ((inside && !holds(inside, e).value_or(true)) || (rootRange && !holds(rootRange, e).value_or(true)))) continue;
                const std::string s = "con " + human(rel(NotEqual, var(name), r.value));
                if (std::find(found.begin(), found.end(), s) == found.end()) found.push_back(s);
            }
        } catch (const Refusal&) { found.push_back("con " + human(condition(n))); }
    }
    notes = saved;
    return found;
}

// v1.36.0 (R-37): una soluzione con un parametro vale solo dove l'equazione esiste in quel punto (i
// denominatori, le radici, i logaritmi) e dove un valore assoluto si e' aperto con il segno giusto.
void Machine::noteRoots(const E& lhs, const E& rhs, const std::string& x, const Roots& roots) {
    struct Told { E value; std::vector<std::string> conditions; };
    rootRange = nullptr;
    rootRanges.clear();
    std::vector<Told> told;
    for (const Root& root : roots.list) {
        Told t{root.value, {}};
        if (!root.family) {
            const E l = substitute(lhs, x, root.value), r = substitute(rhs, x, root.value);
            std::vector<Need> all, kept;
            needs(l, all);
            needs(r, all);
            const auto letters = [](const E& u) { std::vector<std::string> v; collectVars(u, v); return v; };
            if (root.partly && settings.complexNumbers) t.conditions.push_back("valida se " + human(rel("=", simplest(l), simplest(r))));
            else if (root.partly) {
                // a sinistra e a destra lo stesso, a meno di |u|: serve u≥0 oppure u≤0
                const E a = simplest(l), b = simplest(r);
                std::vector<E> bars;
                const std::function<void(const E&)> find = [&](const E& e) { if (isFn(e, "abs") && std::none_of(bars.begin(), bars.end(), [&](const E& s) { return same(s, e->args[0]); })) bars.push_back(e->args[0]); for (const E& c : e->args) find(c); };
                find(a);
                find(b);
                bool clear = same(a, b) || (bars.empty() && zero(sub(a, b)));
                if (!clear && bars.size() == 1)
                    for (int s : {1, -1}) {
                        const E open = s > 0 ? bars[0] : neg(bars[0]);
                        const std::function<E(const E&)> without = [&](const E& e) -> E {
                            if (isFn(e, "abs")) return open;
                            if (e->args.empty()) return e;
                            std::vector<E> args;
                            for (const E& c : e->args) args.push_back(without(c));
                            return std::make_shared<Expr>(e->op, e->text, std::move(args));
                        };
                        if (!zero(sub(without(a), without(b)))) continue;
                        all.push_back({Need::Kind::NonNegative, simplest(open)});
                        clear = true;
                        break;
                    }
                if (!clear) t.conditions.push_back("valida se " + human(rel("=", a, b)));
            }
            for (Need& n : all) {
                if (n.kind != Need::Kind::NonZero && (!root.partly || settings.complexNumbers)) continue;       // vale gia' ovunque la soluzione e' reale
                n.u = simplest(n.u);
                if (!letters(n.u).empty() && !impliedByAssumptions(condition(n))) kept.push_back(n);
            }
            std::vector<std::string> names;
            for (const Need& n : kept) for (const auto& s : letters(n.u)) if (std::find(names.begin(), names.end(), s) == names.end()) names.push_back(s);
            lastRange = nullptr;
            if (names.size() == 1) {
                for (const auto& s : parameterRange(kept, names[0], "con ")) t.conditions.push_back(s);
                if (roots.list.size() == 1) rootRange = lastRange;
                else if (lastRange) rootRanges.push_back({text(root.value), lastRange});
            } else for (const Need& n : kept) {
                Env e = env;
                bool always = true;                    // un quadrato ≥ 0 non e' una condizione
                for (int k = 0; always && k < 60; ++k) { samplePoint(names, k, e); always = holds(condition(n), e).value_or(true); }
                for (const Env& b : borderPoints({root.value}, names, env)) always = always && holds(condition(n), b).value_or(true);
                if (!always) t.conditions.push_back("con " + human(condition(n)));
            }
        }
        told.push_back(std::move(t));
    }
    for (const Told& t : told)
        for (const std::string& s : t.conditions) {
            const bool everywhere = std::all_of(told.begin(), told.end(), [&](const Told& o) { return std::find(o.conditions.begin(), o.conditions.end(), s) != o.conditions.end(); });
            note(everywhere ? s : human(rel("=", var(x), t.value)) + " solo " + s);
        }
}

// ---------------------------------------------------------------- comandi dell'utente
namespace {
bool isRelation(const E& e) { return e->op == Op::Rel || e->op == Op::And || e->op == Op::Or; }
bool isCondition(const E& e) { return isRelation(e) && !(e->op == Op::Rel && (e->text == "=" || e->text == Approx)); }

struct Interpreter {
    Machine& m;
    const Memory& memory;
    const Names& names;
    std::string chosen;                // variabile scelta dall'utente nella finestra
    bool primitive{false};

    E definitionValue(const Definition& d) const { return parseStored(d.text); }

    // Definizioni e Ans al posto dei nomi; `keep`: la variabile di un comando resta lettera.
    E expand(const E& e, const std::vector<std::string>& keep) const {
        if (e->op == Op::Var) {
            if (e->text == "ans") {
                if (memory.ans.empty()) throw Failure{"Argument ERROR: Ans \xC3\xA8 vuota", e->pos, e->len};
                return parseStored(memory.ans);
            }
            if (std::find(keep.begin(), keep.end(), e->text) != keep.end()) return e;
            const Definition* d = memory.find(e->text);
            return d && d->parameters.empty() ? definitionValue(*d) : e;
        }
        if (e->args.empty()) return e;
        std::vector<E> args;
        std::vector<std::string> inner = keep;
        if (e->op == Op::Fn && isCommandName(e->text) && e->args.size() > 1) {
            // int(a x, x): x e' la variabile anche se ha un valore
            const auto hold = [&](const E& a) { if (a->op == Op::Var) inner.push_back(a->text); };
            hold(e->args[1]);
            if (e->args[1]->op == Op::List) for (const E& a : e->args[1]->args) hold(a);
            if (e->text == "limit2") hold(e->args[2]);
            if (e->text == "int2" || e->text == "int3") for (std::size_t i = 4; i < e->args.size(); i += 3) hold(e->args[i]);
        }
        for (std::size_t i = 0; i < e->args.size(); ++i) args.push_back(expand(e->args[i], inner));
        if (e->op == Op::Fn) {
            const Definition* d = memory.find(e->text);
            if (d && !d->parameters.empty()) {
                if (args.size() != d->parameters.size()) throw Failure{"Argument ERROR: " + e->text + " numero di argomenti errato", e->pos, e->len};
                E body = definitionValue(*d);
                // prima nomi provvisori: f(y,x) con parametri x,y non si confonde
                for (std::size_t i = 0; i < args.size(); ++i) body = substitute(body, d->parameters[i], var("p_" + std::to_string(i)));
                for (std::size_t i = 0; i < args.size(); ++i) body = substitute(body, "p_" + std::to_string(i), args[i]);
                return body;
            }
        }
        auto out = std::make_shared<Expr>(e->op, e->text, std::move(args));
        out->pos = e->pos; out->len = e->len;
        return out;
    }

    std::string variableOf(const E& f, const E* given, const char* fallback = "x") const {
        if (given) {
            if ((*given)->op != Op::Var) throw Failure{"Argument ERROR: serve una variabile", (*given)->pos, (*given)->len};
            return (*given)->text;
        }
        std::vector<std::string> v;
        collectVars(f, v);
        if (!chosen.empty() && std::find(v.begin(), v.end(), chosen) != v.end()) return chosen;
        if (v.empty()) return fallback;
        if (v.size() == 1) return v[0];
        if (std::find(v.begin(), v.end(), "x") != v.end()) return "x";
        std::sort(v.begin(), v.end());
        throw AskVariable{v};
    }
    int integerOf(const E& e, int lo, int hi, const char* what) const {
        std::int64_t n, d;
        if (!rational(tidy(e), n, d) || d != 1 || n < lo || n > hi)
            throw Failure{std::string("Argument ERROR: ") + what + " da " + std::to_string(lo) + " a " + std::to_string(hi), e->pos, e->len};
        return static_cast<int>(n);
    }
    // Un'espressione, non un'equazione o un elenco.
    void plain(const E& e) const {
        if (isRelation(e) || e->op == Op::List) throw Failure{"Argument ERROR: serve un'espressione", e->pos, e->len};
        for (const E& a : e->args) if (e->op != Op::Fn || e->text != "piecewise") plain(a);
    }
    // Le ipotesi in coda (x>0): vanno a Giac e scelgono i punti del controllo.
    struct Assumptions {
        Machine& m;
        std::vector<std::string> names;
        ~Assumptions() { if (!names.empty()) { try { for (const auto& n : names) (void)m.ask(G::Purge, {var(n)}); } catch (...) {} } }
    };
    void assume(std::vector<E>& args, Assumptions& scope) const {
        while (args.size() > 1 && isCondition(args.back())) { m.conditions.insert(m.conditions.begin(), args.back()); args.pop_back(); }
        std::map<std::string, std::vector<E>> byName;
        const std::function<void(const E&)> walk = [&](const E& c) {
            if (c->op == Op::And) { for (const E& a : c->args) walk(a); return; }
            std::vector<std::string> v;
            collectVars(c, v);
            if (v.size() != 1 || c->op != Op::Rel || c->text == NotEqual) return;      // vale solo per il controllo
            byName[v[0]].push_back(c);
        };
        for (const E& c : m.conditions) walk(c);
        for (const auto& [name, list_] : byName) { scope.names.push_back(name); (void)m.ask(G::Assume, {logical(Op::And, list_)}); }
    }
    E checked(const E& f, const E& answer, bool mayShrink = false, const TidyOptions& o = {}) const {
        if (!answer || !Machine::readable(answer)) throw Refusal{"Nessuna forma chiusa trovata"};
        const E t = tidy(answer, o);
        if (!m.verified(f, t, mayShrink)) throw Refusal{"Risultato non verificato"};
        return t;
    }

    // Un'espressione senza comandi: forma canonica, senza sviluppare cio' che e' scritto.
    E canonical(const E& e) const {
        if (e->op == Op::List || isRelation(e)) {
            std::vector<E> args;
            for (const E& a : e->args) args.push_back(canonical(a));
            return std::make_shared<Expr>(e->op, e->text, std::move(args));
        }
        if (contains(e, Op::Const, "inf")) return withInfinity(e);
        std::vector<std::string> v;
        collectVars(e, v);
        const Value value = v.empty() ? evaluate(e, m.env) : Value{};
        if (v.empty() && value.state == Value::State::Undefined) {
            Env complexEnv = m.env;
            complexEnv.complexNumbers = true;
            if (!m.env.complexNumbers && evaluate(e, complexEnv).ok()) throw Failure{"Non-Real ERROR: nessun valore reale"};
            throw Message{"Indefinito", ""};
        }
        std::vector<E> list_{tidy(e), m.ask(G::Eval, {e})};
        if (v.empty() || contains(e, Op::Fn, "abs") || contains(e, Op::Fn, "sqrt") || contains(e, Op::Fn, "ln")) list_.push_back(m.ask(G::Simplify, {e}));
        const E out = m.best(e, list_);
        if (!out) throw Refusal{"Risultato non verificato"};
        m.noteLostConditions(e, out);
        return out;
    }
    // ∞ nei conti: il risultato di Giac deve concordare con un numero sempre piu' grande.
    E withInfinity(const E& e) const {
        const E r = m.ask(G::Eval, {e});
        if (!r || isConst(r, "undef") || isConst(r, "uinf")) throw Message{"Indefinito", ""};
        const std::function<E(const E&, const E&)> replace = [&](const E& x, const E& big) -> E {
            if (isConst(x, "inf")) return big;
            if (x->args.empty()) return x;
            std::vector<E> a;
            for (const E& c : x->args) a.push_back(replace(c, big));
            return std::make_shared<Expr>(x->op, x->text, std::move(a));
        };
        const E t = tidy(r);
        const Value a = evaluate(replace(e, num(1000000)), m.env), b = evaluate(replace(e, num(1000000000)), m.env);
        const int s = isConst(t, "inf") ? 1 : isMinusInf(t) ? -1 : 0;
        bool ok = false;
        if (s) ok = !b.ok() ? a.state != Value::State::Undefined : a.ok() && s * b.real() > s * a.real() && s * b.real() > 10;
        else if (const auto v = constantValue(t, m.env)) ok = b.ok() && std::abs(b.real() - *v) < 1e-3 * (1 + std::abs(*v));
        if (!ok) throw Message{"Indefinito", ""};
        return t;
    }

    E command(const E& call) {
        const std::string& f = call->text;
        std::vector<E> a;
        for (const E& x : call->args) a.push_back(run(x));
        Assumptions scope{m, {}};
        if (f != "domain" && f != "system" && !(a.size() == 2 && f == "solve" && a[1]->op == Op::List)) assume(a, scope);
        const auto arg = [&](std::size_t i) -> const E* { return i < a.size() ? &a[i] : nullptr; };
        const auto tooMany = [&](std::size_t n) { if (a.size() > n) throw Failure{"Argument ERROR: " + f + " numero di argomenti errato", call->pos, call->len}; };
        const auto each = [&](const std::function<E(const E&)>& g) -> E {      // anche sui due lati di un'equazione
            if (!isRelation(a[0])) { plain(a[0]); return g(a[0]); }
            std::vector<E> v;
            for (const E& x : a[0]->args) { plain(x); v.push_back(g(x)); }
            return std::make_shared<Expr>(a[0]->op, a[0]->text, std::move(v));
        };

        if (f == "simplify") {
            tooMany(1);
            return each([&](const E& e) {
                std::vector<E> list_{tidy(e), m.attempt(G::Simplify, {e}), m.attempt(G::Normal, {e})};
                if (contains(e, Op::Fn, "sin") || contains(e, Op::Fn, "cos") || contains(e, Op::Fn, "tan")) { list_.push_back(m.attempt(G::TrigCollect, {e})); list_.push_back(m.attempt(G::TrigLinear, {e})); }
                if (contains(e, Op::Fn, "ln")) list_.push_back(m.attempt(G::LnCollect, {e}));
                // v1.35.0: (x³−8)/(x²−4) ha un fattore comune: la forma di partenza, anche se corta, non e' semplificata
                E top, bottom;
                fraction(list_[0], top, bottom);
                std::vector<std::string> names;
                collectVars(bottom, names);
                if (!names.empty() && std::all_of(names.begin(), names.end(), [&](const std::string& n) { return isPolynomial(top, n) && isPolynomial(bottom, n); })) {
                    const E g = m.attempt(G::Gcd, {top, bottom});
                    if (g && contains(g, Op::Var)) { list_.erase(list_.begin()); list_.push_back(m.attempt(G::Factor, {e})); }
                }
                const E out = m.best(e, list_);
                if (!out) throw Refusal{"Risultato non verificato"};
                m.noteLostConditions(e, out);
                return out;
            });
        }
        if (f == "expand") {
            tooMany(1);
            return each([&](const E& e) {
                // (a+b)²/(a+b): prima si semplifica la frazione
                const E joined = contains(e, Op::Pow) ? m.attempt(G::Normal, {e}) : nullptr, simple = joined && Machine::readable(joined) ? m.ask(G::Expand, {joined}) : nullptr;
                E out = checked(e, m.ask(G::Expand, {e}));
                if (simple && Machine::readable(simple) && weight(tidy(simple)) < weight(out) && m.verified(e, tidy(simple))) out = tidy(simple);
                m.noteLostConditions(e, out);
                return out;
            });
        }
        if (f == "factor") {
            tooMany(1);
            return each([&](const E& e) {
                std::int64_t n, d;
                const E t = tidy(e);
                if (t->op == Op::Num || rational(t, n, d)) {
                    if (t->op != Op::Num) {            // 12/35: numeratore e denominatore
                        std::vector<E> v;
                        const auto put = [&](const E& p) { if (p->op == Op::Mul) v.insert(v.end(), p->args.begin(), p->args.end()); else v.push_back(p); };
                        put(n == 1 || n == -1 ? num(n) : integerFactors(num(n)));
                        const E bottom = integerFactors(num(d));
                        for (const E& p : bottom->op == Op::Mul ? bottom->args : std::vector<E>{bottom}) v.push_back(p->op == Op::Pow ? power(p->args[0], neg(p->args[1])) : inv(p));
                        return mul(v);
                    }
                    if (isNum(t, 0) || isNum(t, 1) || isNum(t, -1)) return t;
                    return integerFactors(t);
                }
                const E out = checked(e, m.ask(G::Factor, {e}));
                m.noteLostConditions(e, out);
                return out;
            });
        }
        if (f == "apart") { tooMany(2); plain(a[0]); const std::string x = variableOf(a[0], arg(1)); const E out = checked(a[0], m.ask(G::PartFrac, {a[0], var(x)})); m.noteLostConditions(a[0], out); return out; }
        if (f == "together") {
            tooMany(1); plain(a[0]);
            const E joined = m.ask(G::Normal, {a[0]});
            const E out = checked(a[0], joined);
            const E g = m.ask(G::Factor, {a[0]});
            m.noteLostConditions(a[0], out);
            return g && Machine::readable(g) && weight(tidy(g)) < weight(out) && m.verified(a[0], tidy(g)) ? tidy(g) : out;
        }
        if (f == "collect") { tooMany(2); plain(a[0]); const std::string x = variableOf(a[0], arg(1)); return collected(a[0], x); }
        if (f == "subst") {
            E e = a[0];
            std::vector<std::pair<std::string, E>> list_;
            if (a.size() == 3 && a[1]->op == Op::Var && !isRelation(a[2])) list_.emplace_back(a[1]->text, a[2]);
            else for (std::size_t i = 1; i < a.size(); ++i) {
                const std::function<void(const E&)> take = [&](const E& r) {
                    if (r->op == Op::And) { for (const E& x : r->args) take(x); return; }
                    if (r->op != Op::Rel || r->text != "=" || r->args[0]->op != Op::Var) throw Failure{"Argument ERROR: subst vuole x=valore", a[i]->pos, a[i]->len};
                    list_.emplace_back(r->args[0]->text, r->args[1]);
                };
                take(a[i]);
            }
            for (std::size_t i = 0; i < list_.size(); ++i) e = substitute(e, list_[i].first, var("p_" + std::to_string(i)));
            for (std::size_t i = 0; i < list_.size(); ++i) e = substitute(e, "p_" + std::to_string(i), list_[i].second);
            return canonical(e);
        }
        if (f == "trigexp" || f == "trigred") {
            tooMany(1); plain(a[0]);
            const E raw = m.ask(f == "trigexp" ? G::TrigExpand : G::TrigLinear, {a[0]});
            if (!raw) throw Refusal{"Nessuna forma chiusa trovata"};
            // 2cos(x)sin(x): anche i prodotti restanti sviluppati
            const E wide = f == "trigexp" ? m.ask(G::Expand, {raw}) : raw;
            if (wide && Machine::readable(wide) && !contains(a[0], Op::Fn, "tan") && m.verified(a[0], tidy(wide), f == "trigexp")) return tidy(wide);
            return checked(a[0], raw, f == "trigexp");
        }
        if (f == "lnexp") { tooMany(1); plain(a[0]); return logarithms(a[0]); }
        if (f == "lncol") {
            tooMany(1); plain(a[0]);
            const E out = checked(a[0], m.ask(G::LnCollect, {a[0]}));
            m.noteLostConditions(a[0], out);
            return out;
        }
        if (f == "gcd" || f == "lcm") {
            E r = a[0];
            plain(r);
            for (std::size_t i = 1; i < a.size(); ++i) { plain(a[i]); r = divisor(r, a[i], f == "gcd"); }
            return r;
        }
        if (f == "quo" || f == "rem") {
            const std::string x = variableOf(mul({a[0], a[1]}), arg(2));
            plain(a[0]); plain(a[1]);
            if (!isPolynomial(a[0], x) || !isPolynomial(a[1], x)) throw Failure{"Argument ERROR: servono polinomi in " + x, call->pos, call->len};
            const E q = m.ask(G::Quo, {a[0], a[1], var(x)}), r = m.ask(G::Rem, {a[0], a[1], var(x)});
            if (!q || !r || !Machine::readable(q) || !Machine::readable(r)) throw Refusal{"Nessuna forma chiusa trovata"};
            if (!m.verified(a[0], add({mul({q, a[1]}), r}))) throw Refusal{"Risultato non verificato"};
            m.noteParameters(f == "quo" ? q : r, x);
            return tidy(f == "quo" ? q : r);
        }
        if (f == "diff" || f == "derivative" || f == "derivative2") {
            plain(a[0]);
            const std::string x = f == "diff" ? variableOf(a[0], arg(1)) : variableOf(a[0], nullptr);
            const int order = f == "derivative2" ? 2 : f == "diff" && a.size() > 2 ? integerOf(a[2], 0, 20, "ordine") : 1;
            E d = m.derivative(a[0], x, order);
            if (f != "diff" && a.size() > 1) {             // modello d/dx con il punto
                m.notes.clear();
                std::vector<Need> n;
                m.needs(substitute(a[0], x, a[1]), n);
                for (const Need& q : n) if (m.sign(q.u) == Sign::Undefined) throw Message{"La derivata non esiste in " + text(a[1]), ""};
                const Value v = evaluate(substitute(d, x, a[1]), m.env);
                if (v.state == Value::State::Undefined) throw Message{"La derivata non esiste in " + text(a[1]), ""};
                d = m.simplest(substitute(d, x, a[1]));
            }
            return d;
        }
        if (f == "int" || f == "integral") {
            plain(a[0]);
            const bool bounds = f == "integral" ? a.size() >= 3 : a.size() == 4;
            if (f == "int" && a.size() == 3) throw Failure{"Argument ERROR: int(f,x) o int(f,x,a,b)", call->pos, call->len};
            if (f == "integral" && a.size() == 2) throw Failure{"Argument ERROR: servono i due estremi", call->pos, call->len};
            const std::string x = variableOf(a[0], f == "int" ? arg(1) : nullptr);
            if (bounds) { const std::size_t k = f == "int" ? 2 : 1; return m.definite(a[0], x, a[k], a[k + 1]); }
            primitive = true;
            const E r = m.primitive(a[0], x);
            m.noteParameters(r, x);
            return r;
        }
        if (f == "limit") {
            plain(a[0]);
            const bool named = a.size() >= 3 && a[1]->op == Op::Var;
            const std::string x = variableOf(a[0], named ? &a[1] : nullptr);
            const E at = named ? a[2] : a[1]->op == Op::Rel && a[1]->text == "=" && a[1]->args[0]->op == Op::Var ? a[1]->args[1] : a[1];
            const E* side = named ? arg(3) : arg(2);
            const int s = side ? integerOf(*side, -1, 1, "lato") : 0;
            return m.limit(a[0], x, at, s);
        }
        if (f == "taylor") {
            plain(a[0]);
            const std::string x = variableOf(a[0], arg(1));
            const E at = a.size() > 2 ? a[2] : num(0);
            return m.taylor(a[0], x, at, a.size() > 3 ? integerOf(a[3], 0, 20, "ordine") : 5);
        }
        if (f == "sum" || f == "prod") {
            plain(a[0]);
            // sum(f,k,a,b) come il modello Σ; sum(f,a,b) usa la variabile di f
            const bool named = a.size() == 4;
            if (!named && a.size() != 3) throw Failure{"Argument ERROR: " + f + "(f,k,a,b)", call->pos, call->len};
            const std::string k = variableOf(a[0], named ? &a[1] : nullptr, "k");
            return m.sum(a[0], k, a[named ? 2 : 1], a[named ? 3 : 2], f == "prod");
        }
        if (f == "solve") return solving(a, call);
        if (f == "system") {
            std::vector<E> equations, unknowns;
            sorted(a, equations, unknowns);
            return linearSystem(equations, unknowns);
        }
        if (f == "nsolve") {
            const E eq = isRelation(a[0]) ? a[0] : rel("=", a[0], num(0));
            if (eq->op != Op::Rel || eq->text != "=") throw Failure{"Argument ERROR: nsolve vuole un'equazione", call->pos, call->len};
            const bool named = a.size() > 1 && a[1]->op == Op::Var;
            const std::string x = variableOf(eq, named ? &a[1] : nullptr);
            const std::size_t k = named ? 2 : 1;
            return m.numericSolve(eq->args[0], eq->args[1], x, arg(k), arg(k + 1));
        }
        // ---- v1.34.0: matrici, equazioni differenziali, complessi
        if (f == "det") { tooMany(1); return m.determinant(a[0]); }
        if (f == "inverse") { tooMany(1); return m.inverse(a[0]); }
        if (f == "transpose") { tooMany(1); return m.transposed(a[0]); }
        if (f == "rank") { tooMany(1); return m.rank(a[0]); }
        if (f == "eigenval") { tooMany(1); return m.eigenvalues(a[0]); }
        // ---- v1.35.0: algebra lineare e vettori
        if (f == "rref") { tooMany(1); return m.rref(a[0]); }
        if (f == "kernel") { tooMany(1); return m.kernel(a[0]); }
        if (f == "image") { tooMany(1); return m.image(a[0]); }
        if (f == "eigenvec") { tooMany(1); return m.eigenvectors(a[0]); }
        if (f == "diagonal") { tooMany(1); return m.diagonalized(a[0]); }
        if (f == "charpoly") {
            if (a.size() > 1 && a[1]->op != Op::Var) throw Failure{"Argument ERROR: serve una variabile", a[1]->pos, a[1]->len};
            const std::string x = a.size() > 1 ? a[1]->text : containsVar(a[0], "x") ? "t" : "x";
            const E r = m.characteristic(a[0], x);
            m.note("det(" + x + "I-M)");
            return r;
        }
        if (f == "norm") { tooMany(1); return m.vectorNorm(m.vectorArgument(a[0])); }
        if (f == "dot" || f == "cross" || f == "angle" || f == "proj") {
            if (a.size() != 2) throw Failure{"Argument ERROR: " + f + " vuole due vettori", call->pos, call->len};
            const auto u = m.vectorArgument(a[0]), v = m.vectorArgument(a[1]);
            if (u.size() != v.size()) throw Failure{"Dimension ERROR: vettori di dimensioni diverse", call->pos, call->len};
            return f == "dot" ? m.dotProduct(u, v) : f == "cross" ? m.crossProduct(u, v) : f == "angle" ? m.vectorAngle(u, v) : m.projection(u, v);
        }
        // ---- v1.35.0: serie
        if (f == "converge" || f == "radius") {
            plain(a[0]);
            std::vector<std::string> v;
            collectVars(a[0], v);
            const auto has = [&](const char* n) { return std::find(v.begin(), v.end(), n) != v.end(); };
            const std::string k = a.size() > 1 ? variableOf(a[0], &a[1]) : has("k") ? "k" : has("n") ? "n" : variableOf(a[0], nullptr, "k");
            if (f == "converge") { tooMany(2); return m.converges(a[0], k); }
            tooMany(3);
            v.erase(std::remove(v.begin(), v.end(), k), v.end());
            if (a.size() < 3 && v.size() != 1) throw Failure{"Argument ERROR: radius(a,k,x)", call->pos, call->len};
            return m.radius(a[0], k, a.size() > 2 ? variableOf(a[0], &a[2]) : v[0]);
        }
        if (f == "fourier") {
            if (a.size() != 4 && a.size() != 1) throw Failure{"Argument ERROR: fourier(f,x,a,b)", call->pos, call->len};
            plain(a[0]);
            return m.fourierSeries(a[0], variableOf(a[0], arg(1)), a.size() > 2 ? a[2] : neg(constant("pi")), a.size() > 3 ? a[3] : constant("pi"));
        }
        if (f == "laplace" || f == "ilaplace" || f == "ftransf") {
            tooMany(3); plain(a[0]);
            const char* const from = f == "ilaplace" ? "s" : f == "laplace" ? "t" : "x";
            std::vector<std::string> v;
            collectVars(a[0], v);
            std::string x = std::find(v.begin(), v.end(), from) != v.end() ? from : "x";
            if (a.size() > 1 || (!v.empty() && std::find(v.begin(), v.end(), x) == v.end())) x = variableOf(a[0], arg(1));
            else if (v.empty()) x = from;
            std::string to = f == "ilaplace" ? "t" : f == "laplace" ? "s" : "w";
            if (a.size() > 2) { if (a[2]->op != Op::Var) throw Failure{"Argument ERROR: la terza \xC3\xA8 la nuova variabile", a[2]->pos, a[2]->len}; to = a[2]->text; }
            if (to == x || std::find(v.begin(), v.end(), to) != v.end()) throw Failure{"Argument ERROR: la lettera " + to + " \xC3\xA8 gi\xC3\xA0 usata: " + f + "(f," + x + ",z)", call->pos, call->len};
            return f == "laplace" ? m.laplace(a[0], x, to) : f == "ilaplace" ? m.inverseLaplace(a[0], x, to) : m.fourierTransform(a[0], x, to);
        }
        if (f == "lapsolve") {
            std::vector<std::string> v;
            collectVars(a[0], v);
            std::string y, x;
            for (const auto& n : v) if (n.back() == '\'') { y = n.substr(0, n.find('\'')); break; }
            if (y.empty()) throw Failure{"Argument ERROR: lapsolve vuole un'equazione con y'", a[0]->pos, a[0]->len};
            std::size_t first = 1;
            if (a.size() > 1 && a[1]->op == Op::Var && (a[1]->text == "x" || a[1]->text == "t")) { x = a[1]->text; first = 2; }
            if (x.empty()) x = y == "x" || std::find(v.begin(), v.end(), "t") != v.end() ? "t" : "x";
            return m.laplaceSolve(a[0], x, y, std::vector<E>(a.begin() + static_cast<std::ptrdiff_t>(first), a.end()));
        }
        // ---- v1.35.0: piu' variabili
        const auto vectorArg = [&](const E& e) { return e->op == Op::List ? e->args : std::vector<E>{e}; };
        if (f == "gradient" || f == "hessian") { tooMany(2); plain(a[0]); const auto v = m.variablesOf(a[0], arg(1)); if (v.empty()) throw Failure{"Argument ERROR: servono le variabili, come {x,y}", call->pos, call->len}; return f == "gradient" ? m.gradient(a[0], v) : m.hessian(a[0], v); }
        if (f == "jacobian" || f == "diverg" || f == "curl") {
            tooMany(2);
            const std::vector<E> field = isMatrix(a[0]) ? m.vectorArgument(a[0]) : vectorArg(a[0]);
            for (const E& c : field) plain(c);
            const std::vector<std::string> v = m.variablesOf(a[0], arg(1), f == "jacobian" ? 0 : field.size());
            if (f == "jacobian") { if (v.empty()) throw Failure{"Argument ERROR: servono le variabili, come {x,y}", call->pos, call->len}; return m.jacobian(field, v); }
            if (field.size() != v.size() || (f == "curl" && field.size() != 2 && field.size() != 3)) throw Failure{"Dimension ERROR: " + f + " vuole tante componenti quante variabili", call->pos, call->len};
            return f == "diverg" ? m.divergence(field, v) : m.curl(field, v);
        }
        if (f == "tangent") {
            if (a.size() < 2) throw Failure{"Argument ERROR: tangent(f,{x,y},{a,b})", call->pos, call->len};
            plain(a[0]);
            const std::vector<E> at = vectorArg(a.back());
            const auto v = m.variablesOf(a[0], a.size() > 2 ? &a[1] : nullptr, at.size());
            if (v.size() != at.size()) throw Failure{"Dimension ERROR: un valore per ogni variabile", call->pos, call->len};
            return m.tangentPlane(a[0], v, at);
        }
        if (f == "limit2") {
            if (a.size() != 5 || a[1]->op != Op::Var || a[2]->op != Op::Var) throw Failure{"Argument ERROR: limit2(f,x,y,a,b)", call->pos, call->len};
            plain(a[0]);
            return m.limitTwo(a[0], a[1]->text, a[2]->text, a[3], a[4]);
        }
        if (f == "critical") { tooMany(2); plain(a[0]); return m.criticalPoints(a[0], m.variablesOf(a[0], arg(1), 2)); }
        if (f == "lagrange") {
            if (a.size() < 2) throw Failure{"Argument ERROR: lagrange(f,g=0,{x,y})", call->pos, call->len};
            tooMany(3); plain(a[0]);
            return m.lagrange(a[0], a[1], m.variablesOf(add({a[0], a[1]->op == Op::Rel ? sub(a[1]->args[0], a[1]->args[1]) : a[1]}), arg(2), 2));
        }
        if (f == "int2" || f == "int3") {
            const std::size_t n = f == "int2" ? 2 : 3;
            if (a.size() != 1 + 3 * n) throw Failure{f == "int2" ? "Argument ERROR: int2(f,y,c,d,x,a,b): prima l'integrale interno" : "Argument ERROR: int3(f,z,a,b,y,c,d,x,e,g): prima l'integrale interno", call->pos, call->len};
            plain(a[0]);
            std::vector<IntegralRange> ranges;
            for (std::size_t i = 0; i < n; ++i) { const E& x = a[1 + 3 * i]; if (x->op != Op::Var) throw Failure{"Argument ERROR: serve una variabile", x->pos, x->len}; ranges.push_back({x->text, a[2 + 3 * i], a[3 + 3 * i]}); }
            return m.iterated(a[0], ranges);
        }
        if (f == "dsolve" && a.size() > 1 && isRelation(a[0]) && isRelation(a[1])) {       // v1.35.0: due equazioni
            std::string t;
            std::vector<E> initial(a.begin() + 2, a.end());
            if (!initial.empty() && initial.size() != 3 && initial[0]->op == Op::Var) { t = initial[0]->text; initial.erase(initial.begin()); }
            return m.differentialSystem(a[0], a[1], t, initial);
        }
        if (f == "dsolve") {
            std::string x, y;
            std::vector<E> initial;
            for (std::size_t i = 1; i < a.size(); ++i) {
                if (a[i]->op == Op::Var && initial.empty() && y.empty()) (x.empty() ? x : y) = a[i]->text;
                else initial.push_back(a[i]);
            }
            std::vector<std::string> v;
            collectVars(a[0], v);
            if (y.empty()) for (const auto& n : v) if (n.back() == '\'') { y = n.substr(0, n.find('\'')); break; }
            if (y.empty()) throw Failure{"Argument ERROR: dsolve vuole un'equazione con y'", a[0]->pos, a[0]->len};
            if (x.empty()) x = y == "x" ? "t" : "x";
            return m.differential(a[0], x, y, initial);
        }
        if (f == "cexpand") { tooMany(1); plain(a[0]); return m.rectangular(a[0]); }
        if (f == "polar") { tooMany(1); plain(a[0]); return m.polarForm(a[0]); }
        if (f == "croots") { if (a.size() != 2) throw Failure{"Argument ERROR: croots(z,n)", call->pos, call->len}; plain(a[0]); return m.complexRoots(a[0], integerOf(a[1], 1, 12, "indice")); }
        if (f == "study") {
            tooMany(2); plain(a[0]);
            std::vector<std::string> v;
            collectVars(a[0], v);
            if (v.size() > 1 && a.size() == 1 && std::find(v.begin(), v.end(), chosen) == v.end()) { std::sort(v.begin(), v.end()); throw AskVariable{v}; }   // con un parametro la variabile si chiede
            m.study(a[0], variableOf(a[0], arg(1)));
            throw Message{v.size() > 1 ? "Studio di funzione con i casi del parametro" : "Studio di funzione", ""};
        }
        if (f == "domain") { plain(a[0]); return m.domain(a[0], variableOf(a[0], arg(1))); }
        if (f == "approx") {
            const E e = canonical(a[0]);
            const std::function<E(const E&)> walk = [&](const E& x) -> E {
                if (const auto v = constantValue(x, m.env)) return dec(*v);
                if (x->args.empty()) return x;
                std::vector<E> v;
                for (const E& y : x->args) v.push_back(walk(y));
                return std::make_shared<Expr>(x->op, x->text, std::move(v));
            };
            return walk(e);
        }
        throw Failure{"Argument ERROR: comando sconosciuto", call->pos, call->len};
    }

    E integerFactors(const E& t) const {
        if (t->text[0] == '-') {
            const E p = integerFactors(neg(t));
            std::vector<E> v{num(-1)};
            if (p->op == Op::Mul) v.insert(v.end(), p->args.begin(), p->args.end()); else v.push_back(p);
            return mul(v);
        }
        const E r = m.ask(G::FactorInteger, {t});
        if (!r) throw Refusal{"Nessuna forma chiusa trovata"};
        // 2^3*3^2*5: solo potenze di numeri, senza rifare il prodotto
        const std::function<bool(const E&)> factors = [&](const E& e) {
            if (e->op == Op::Num) return true;
            if (e->op == Op::Pow) return e->args[0]->op == Op::Num && e->args[1]->op == Op::Num;
            return e->op == Op::Mul && std::all_of(e->args.begin(), e->args.end(), factors);
        };
        if (!factors(r) || !m.verified(t, r)) throw Refusal{"Risultato non verificato"};
        return r;
    }
    E collected(const E& f, const std::string& x) const {
        // Coefficiente di ogni potenza di x, quando f e' un polinomio in x
        if (isPolynomial(f, x)) {
            const E c = m.ask(G::Coefficients, {f, var(x)});
            if (c && c->op == Op::List && !c->args.empty()) {
                std::vector<E> terms;
                const std::size_t n = c->args.size();
                for (std::size_t i = 0; i < n; ++i) {
                    const E k = tidy(c->args[i]);
                    if (isNum(k, 0)) continue;
                    const std::size_t p = n - 1 - i;
                    terms.push_back(p ? tidy(mul({k, power(var(x), num(static_cast<long long>(p)))})) : k);
                }
                const E out = add(terms);
                if (m.verified(f, out)) return out;
            }
        }
        return checked(f, m.ask(G::Collect, {f, var(x)}));
    }
    // ln(xy) = ln|x|+ln|y|; senza valore assoluto solo se le ipotesi lo permettono (CA-18).
    E logarithms(const E& f) const {
        const E r = m.ask(G::LnExpand, {f});
        if (!r || !Machine::readable(r)) throw Refusal{"Nessuna forma chiusa trovata"};
        const E t = tidy(r);
        if (m.verified(f, t)) { m.noteLostConditions(f, t); return t; }
        const std::function<E(const E&)> walk = [&](const E& e) -> E {
            if (e->args.empty()) return e;
            std::vector<E> a;
            for (const E& c : e->args) a.push_back(walk(c));
            std::int64_t n, d;
            if (isFn(e, "ln") && !isFn(a[0], "abs") && !rational(a[0], n, d)) return fn("ln", {fn("abs", {a[0]})});
            return std::make_shared<Expr>(e->op, e->text, std::move(a));
        };
        const E absolute = tidy(walk(t));
        if (!m.verified(f, absolute)) throw Refusal{"Risultato non verificato"};
        m.noteLostConditions(f, absolute);
        return absolute;
    }
    E divisor(const E& a, const E& b, bool greatest) const {
        const E g = m.ask(G::Gcd, {a, b}), l = m.ask(G::Lcm, {a, b});
        if (!g || !l || !Machine::readable(g) || !Machine::readable(l)) throw Refusal{"Nessuna forma chiusa trovata"};
        // MCD · mcm = a·b (a meno di un numero) e l'MCD divide tutti e due
        std::vector<std::string> v;
        collectVars(mul({a, b}), v);
        for (const E& x : {a, b}) {
            const E q = m.ask(G::Normal, {mul({x, inv(g)})});
            if (!q) throw Refusal{"Risultato non verificato"};
            for (const auto& n : v) if (!isPolynomial(tidy(q), n)) throw Refusal{"Risultato non verificato"};
            std::int64_t n, d;
            if (v.empty() && (!rational(tidy(q), n, d) || d != 1)) throw Refusal{"Risultato non verificato"};
        }
        const E ratio = m.ask(G::Normal, {mul({g, l, inv(mul({a, b}))})});
        std::vector<std::string> left;
        if (ratio) collectVars(ratio, left);
        if (!ratio || !left.empty() || isNum(tidy(ratio), 0) || (v.empty() && !isNum(tidy(ratio), 1) && !isNum(tidy(ratio), -1))) throw Refusal{"Risultato non verificato"};
        if (greatest) return tidy(g);
        const E compact = m.ask(G::Factor, {l});
        return compact && v.size() ? checked(l, compact) : tidy(l);
    }
    E solving(const std::vector<E>& a, const E& call) {
        if (a[0]->op == Op::List || (a[0]->op == Op::And && a.size() > 1 && a[1]->op == Op::List)) {
            std::vector<E> unknowns;
            for (std::size_t i = 1; i < a.size(); ++i) { if (a[i]->op == Op::List) unknowns.insert(unknowns.end(), a[i]->args.begin(), a[i]->args.end()); else unknowns.push_back(a[i]); }
            return linearSystem(a[0]->args, unknowns);
        }
        if (a.size() > 2) throw Failure{"Argument ERROR: solve(equazione,x)", call->pos, call->len};
        const E eq = isRelation(a[0]) ? a[0] : rel("=", a[0], num(0));
        const std::string x = variableOf(eq, a.size() > 1 ? &a[1] : nullptr);
        if (eq->op == Op::Rel && eq->text == "=") {
            plain(eq->args[0]); plain(eq->args[1]);
            Roots r = m.solve(eq->args[0], eq->args[1], x);
            if (r.region) return r.region;
            if (!m.conditions.empty()) {               // solve(x²=4,x,x>0)
                r.list.erase(std::remove_if(r.list.begin(), r.list.end(), [&](const Root& s) {
                    if (s.family) return false;
                    Env e = m.env;
                    e.set(x, s.at);
                    return std::any_of(m.conditions.begin(), m.conditions.end(), [&](const E& c) { return !holds(c, e).value_or(true); });
                }), r.list.end());
                r.rejected.clear();
            }
            if (r.all) { m.noteLostConditions(sub(eq->args[0], eq->args[1]), num(0)); throw Message{"Vera per ogni " + x, ""}; }
            return m.solutionSet(r, x);
        }
        return m.inequality(eq, x);
    }
    static void sorted(const std::vector<E>& a, std::vector<E>& equations, std::vector<E>& unknowns) {
        for (const E& x : a) {
            if (x->op == Op::List || x->op == Op::And) for (const E& y : x->args) (y->op == Op::Var ? unknowns : equations).push_back(y);
            else (x->op == Op::Var ? unknowns : equations).push_back(x);
        }
    }
    std::vector<std::string> unknownsOf(const std::vector<E>& equations, const std::vector<E>& given) const {
        if (equations.empty()) throw Failure{"Argument ERROR: servono le equazioni del sistema"};
        std::vector<std::string> x;
        for (const E& u : given) {
            if (u->op != Op::Var) throw Failure{"Argument ERROR: servono le incognite", u->pos, u->len};
            if (std::find(x.begin(), x.end(), u->text) == x.end()) x.push_back(u->text);
        }
        if (x.empty()) {
            for (const E& e : equations) collectVars(e, x);
            // x, y, z per prime: 2x+a=5, x−a=1 da' x e a
            std::stable_sort(x.begin(), x.end(), [](const std::string& p, const std::string& q) { return (p >= "x") != (q >= "x") ? p >= "x" : p >= "x" && p < q; });
            // v1.35.0: a x+y=1, x+a y=1: piu' lettere che equazioni, le incognite sono x, y, z, t; le altre parametri
            if (x.size() > equations.size()) {
                std::vector<std::string> main;
                for (const auto& n : x) if (n == "x" || n == "y" || n == "z" || n == "t") main.push_back(n);
                if (!main.empty() && main.size() < x.size()) x = main;
            }
            if (x.size() > equations.size() && x.size() > 6) throw Failure{"Argument ERROR: indicare le incognite"};
        }
        if (x.empty()) throw Failure{"Argument ERROR: servono le incognite"};
        return x;
    }
    E linearSystem(const std::vector<E>& equations, const std::vector<E>& given) const {
        const std::vector<std::string> x = unknownsOf(equations, given);
        const bool plainEquations = std::all_of(equations.begin(), equations.end(), [](const E& e) { return e->op == Op::Rel && (e->text == "=" || e->text == Approx); });
        return plainEquations ? m.system(equations, x) : m.mixedSystem(equations, x);
    }

    // v1.35.0: i comandi il cui procedimento sta in cas_steps_matrix.cpp e seguenti.
    E explainedMore(const std::string& f, const E& c) {
        std::vector<E> a;
        for (const E& x : c->args) a.push_back(run(x));
        E result;
        std::string message;
        std::optional<Message> said;
        m.explaining = true;
        try { result = f == "matrix" ? m.matrices(run(c)) : command(fn(f, a)); } catch (const Message& w) { said = w; message = w.text; }
        const auto notes = m.notes;
        const auto matrix = [&] { return m.matrixArgument(a[0], false); };
        if (!m.trail.empty()) { m.details = m.trail; if (said) throw *said; return result; }
        if (f == "dsolve") m.explain([&](Steps&) { throw NoSteps{}; });
        if (f == "matrix") m.explain([&](Steps& s) { s.matrixProduct(run(c), result); });
        if (f == "det") m.explain([&](Steps& s) { s.determinant(matrix(), result); });
        if (f == "inverse") m.explain([&](Steps& s) { s.inverse(matrix(), result, message); });
        while (a.size() > 1 && isCondition(a.back())) a.pop_back();
        if (f == "simplify") { if (isRelation(a[0])) throw Failure{"Argument ERROR: serve un'espressione", c->pos, c->len}; m.explain([&](Steps& s) { s.simplification(a[0], result); }); }
        if (f == "domain") m.explain([&](Steps& s) { s.domain(a[0], variableOf(a[0], a.size() > 1 ? &a[1] : nullptr), result, message); });
        if (f == "rref") m.explain([&](Steps& s) { s.reducedForm(matrix(), result); });
        if (f == "kernel") m.explain([&](Steps& s) { s.nullSpace(matrix(), result, message); });
        if (f == "image") m.explain([&](Steps& s) { s.columnSpace(matrix(), result); });
        if (f == "charpoly") m.explain([&](Steps& s) { s.characteristic(matrix(), a.size() > 1 ? a[1]->text : containsVar(a[0], "x") ? "t" : "x", result); });
        if (f == "eigenvec" || f == "diagonal") m.explain([&](Steps& s) { s.eigen(matrix(), result, message, f == "diagonal"); });
        if (f == "dot" || f == "cross" || f == "norm" || f == "angle" || f == "proj")
            m.explain([&](Steps& s) { if (!result) throw NoSteps{}; const auto u = m.vectorArgument(a[0]); s.vectors(f, u, a.size() > 1 ? m.vectorArgument(a[1]) : u, fn(f, a), result); });
        if (f == "rank") m.explain([&](Steps& s) { s.rank(matrix(), result, notes); });
        if (said) throw *said;
        return result;
    }
    // steps(comando): il risultato e' quello del comando, i passaggi vanno in m.details.
    E explained(const E& call) {
        const E& c = call->args[0];
        const bool relation = isRelation(c), named = c->op == Op::Fn && (isCommandName(c->text) || c->text == "integral" || c->text == "derivative");
        const bool product = !relation && !named && containsMatrix(c) && !isMatrix(c);
        const std::string f = product ? "matrix" : relation || c->op == Op::List ? "solve" : named ? c->text : "";
        static const char* const more[] = {"matrix", "det", "inverse", "rank", "simplify", "domain", "dsolve",
                                             "rref", "kernel", "image", "charpoly", "eigenvec", "diagonal", "dot", "cross", "norm", "angle", "proj",
                                             "gradient", "hessian", "jacobian", "diverg", "curl", "tangent", "limit2", "critical", "lagrange", "int2", "int3",
                                             "converge", "radius", "sum", "fourier", "laplace", "ilaplace", "lapsolve", "ftransf"};   // v1.35.0
        const bool known = std::any_of(std::begin(more), std::end(more), [&](const char* k) { return f == k; });
        if (known) return explainedMore(f, c);
        if (f != "factor" && f != "diff" && f != "derivative" && f != "int" && f != "integral" && f != "limit" && f != "solve" && f != "system")
            throw Failure{"Argument ERROR: steps non vale per questo comando (CATALOG dice quali)", c->pos, c->len};
        std::vector<E> a;
        if (relation) a.push_back(c); else for (const E& x : c->args) a.push_back(run(x));
        if (relation) for (std::size_t i = 1; i < call->args.size(); ++i) a.push_back(call->args[i]);
        const E inner = relation ? fn("solve", a) : fn(f, a);
        while (f != "system" && a.size() > 1 && isCondition(a.back())) a.pop_back();        // le ipotesi restano in m.conditions
        const auto variable = [&](const E& e, std::size_t i) { return variableOf(e, i < a.size() && a[i]->op == Op::Var ? &a[i] : nullptr); };
        E result;
        std::string message;
        std::optional<Message> said;
        try { result = command(inner); } catch (const Message& w) { said = w; message = w.text; }
        if (f == "factor") {
            if (isRelation(a[0])) throw Failure{"Argument ERROR: serve un'espressione", c->pos, c->len};
            m.explain([&](Steps& s) { s.factor(a[0], result); });
        } else if (f == "diff") {
            const std::string x = variable(a[0], 1);
            const int order = a.size() > 2 ? integerOf(a[2], 0, 20, "ordine") : 1;
            m.explain([&](Steps& s) { s.derivative(a[0], x, order, result); });
        } else if (f == "derivative") {
            if (a.size() > 1) m.explain([&](Steps&) { throw NoSteps{}; });
            else m.explain([&](Steps& s) { s.derivative(a[0], variable(a[0], 9), 1, result); });
        } else if (f == "int" || f == "integral") {
            const std::string x = variable(a[0], f == "int" ? 1 : 9);
            const std::size_t k = f == "int" ? 2 : 1;
            const bool bounds = a.size() > k + 1;
            m.explain([&](Steps& s) { s.integral(a[0], x, bounds ? &a[k] : nullptr, bounds ? &a[k + 1] : nullptr, result); });
        } else if (f == "limit") {
            const bool named_ = a.size() >= 3 && a[1]->op == Op::Var;
            const std::string x = variableOf(a[0], named_ ? &a[1] : nullptr);
            const E at = named_ ? a[2] : a[1]->op == Op::Rel ? a[1]->args[1] : a[1];
            const std::size_t k = named_ ? 3 : 2;
            const int side = a.size() > k ? integerOf(a[k], -1, 1, "lato") : 0;
            m.explain([&](Steps& s) { s.limit(a[0], x, at, side, result, message); });
        } else if (f == "system") {
            std::vector<E> equations, unknowns;
            sorted(a, equations, unknowns);
            const std::vector<std::string> x = unknownsOf(equations, unknowns);
            const bool plainEquations = std::all_of(equations.begin(), equations.end(), [](const E& e) { return e->op == Op::Rel && e->text == "="; });
            const std::vector<Detail> cases = m.details;
            m.explain([&](Steps& s) {
                if (!cases.empty()) { s.parametricSystem(equations, x, cases, result, message); return; }
                if (!plainEquations) { if (x.size() != 1) throw NoSteps{}; s.inequalitySystem(equations, x[0], result, message); return; }
                try { s.system(equations, x, result, message); }
                catch (const NoSteps&) { s.out.clear(); s.nonlinearSystem(equations, x, result, message); }
            });
        } else {
            const E eq = isRelation(a[0]) ? a[0] : rel("=", a[0], num(0));
            const std::string x = variable(eq, 1);
            m.explain([&](Steps& s) {
                if (a[0]->op == Op::List || a.size() > 2) throw NoSteps{};
                if (eq->op == Op::Rel && eq->text == "=") s.equation(eq->args[0], eq->args[1], x, result, message);
                else s.inequality(eq, x, result, message);
            });
        }
        if (said) throw *said;
        return result;
    }

    // Valuta i comandi dall'interno; un'espressione senza comandi resta com'e'.
    E run(const E& e) {
        guardStack();
        if (isFn(e, "steps")) return explained(e);
        if (e->op == Op::Fn && (isCommandName(e->text) || e->text == "integral" || e->text == "derivative" || e->text == "derivative2")) return command(e);
        if (e->args.empty()) return e;
        std::vector<E> args;
        bool changed = false;
        for (const E& a : e->args) { args.push_back(run(a)); changed = changed || args.back() != a; }
        if (!changed) return e;
        auto out = std::make_shared<Expr>(e->op, e->text, std::move(args));
        out->pos = e->pos; out->len = e->len;
        return out;
    }
    static bool hasCommand(const E& e) {
        if (e->op == Op::Fn && (isCommandName(e->text) || e->text == "integral" || e->text == "derivative" || e->text == "derivative2")) return true;
        return std::any_of(e->args.begin(), e->args.end(), [](const E& a) { return hasCommand(a); });
    }
    E evaluateInput(const E& e) {
        const bool direct = e->op == Op::Fn && hasCommand(e);
        const E r = run(e);
        if (direct) return r;
        primitive = false;
        if (containsMatrix(r)) return m.matrices(r);
        return canonical(r);
    }
};

constexpr const char* Arrow = "\xE2\x86\x92";
} // namespace

EvalTask::EvalTask(std::string input, const Memory& memory, const Options& options, step::Clock clock, std::string variable, std::uint32_t timeMs)
    : input_(std::move(input)), variable_(std::move(variable)), memory_(memory), options_(options), job_([this] { run(); }, std::move(clock), timeMs) {}

void EvalTask::finish() {
    if (finished_) return;
    finished_ = true;
    const Stop s = job_.stopped();
    if (s == Stop::None) return;
    result_ = Result{};
    result_.state = s == Stop::Break ? Result::State::Broken : Result::State::Error;
    result_.message = stopMessage(s);
}

void EvalTask::run() {
    Result r;
    Machine m(options_);
    const auto error = [&](const std::string& what, int position, int length) {
        r = Result{};
        r.state = Result::State::Error;
        r.message = what;
        r.position = position;
        r.length = length;
    };
    try {
        if (!allowed()) throw Failure{BlockedText};        // l'unico punto da cui passano tutte le strade
        Names names;
        for (const Definition& d : memory_.definitions) if (!d.parameters.empty()) names.functions.push_back(d.name);
        // espressione → nome
        const std::size_t arrow = input_.rfind(Arrow);
        const std::string left = input_.substr(0, arrow);
        Definition target;
        if (arrow != std::string::npos) {
            std::string t = input_.substr(arrow + 3);
            t.erase(std::remove(t.begin(), t.end(), ' '), t.end());
            const int at = static_cast<int>(arrow) + 3, size = static_cast<int>(t.size());
            const std::size_t open = t.find('(');
            target.name = t.substr(0, open);
            const auto letter = [](const std::string& s) { return (s.size() == 1 && std::isalpha(static_cast<unsigned char>(s[0]))) || s == "theta"; };
            if (target.name == "\xCE\xB8") target.name = "theta";
            if (!letter(target.name) || target.name == "e" || target.name == "i") throw Failure{"Syntax ERROR: dopo \xE2\x86\x92 serve una lettera (non e, i) o f(x)", at, size};
            if (open != std::string::npos) {
                std::string list_ = t.substr(open + 1);
                if (!list_.empty() && list_.back() == ')') list_.pop_back();
                std::size_t from = 0;
                while (from <= list_.size()) {
                    const std::size_t comma = std::min(list_.find(',', from), list_.size());
                    const std::string p = list_.substr(from, comma - from);
                    if (!letter(p) || p == "e" || p == "i" || p == target.name || std::find(target.parameters.begin(), target.parameters.end(), p) != target.parameters.end())
                        throw Failure{"Syntax ERROR: parametri non validi", at, size};
                    target.parameters.push_back(p);
                    from = comma + 1;
                }
                if (target.parameters.size() > 6) throw Failure{"Argument ERROR: al massimo 6 parametri", at, size};
            }
        }
        bool decimal = false;
        const E parsed = parse(left, names, &decimal);
        Interpreter in{m, memory_, names, variable_};
        const E e = in.expand(parsed, target.parameters);
        // cexpand, polar e croots parlano di numeri complessi: valgono anche con Complex Mode Real
        if (contains(e, Op::Fn, "cexpand") || contains(e, Op::Fn, "polar") || contains(e, Op::Fn, "croots")) m.settings.complexNumbers = m.env.complexNumbers = true;
        else if (!options_.complexNumbers && contains(e, Op::Const, "i")) throw Failure{"Non-Real ERROR: Complex Mode \xC3\xA8 Real"};
        const E out = in.evaluateInput(e);
        r.state = Result::State::Value;
        r.text = text(out);
        r.decimal = decimal;
        r.primitive = in.primitive && out->op != Op::Rel;
        std::vector<std::string> v;
        collectVars(out, v);
        if (v.empty() && isMatrix(out)) {
            // il valore decimale di una matrice: elemento per elemento
            const std::function<E(const E&)> each = [&](const E& x) -> E {
                if (x->op == Op::List) { std::vector<E> w; for (const E& y : x->args) w.push_back(each(y)); return list(w); }
                const auto d = constantValue(x, m.env);
                return d && x->op != Op::Num ? dec(*d) : x;
            };
            r.approx = text(each(out));
            if (r.approx == r.text) r.approx.clear();
        } else if (v.empty() && !isInfinite(out)) {
            Value value = evaluate(out, m.env);
            // −2 = 2e^(iπ): una parte sotto l'errore del conto e' zero
            if (value.ok() && value.z.imag() != 0) {
                if (std::abs(value.z.imag()) <= 8 * value.error) value.z = value.z.real();
                else if (std::abs(value.z.real()) <= 8 * value.error) value.z = {0, value.z.imag()};
            }
            if (value.ok() && out->op != Op::Dec && !(out->op == Op::Num && out->text.size() <= 11)) {
                const E re = dec(value.z.real());
                const E im = dec(value.z.imag());
                const E part = isNum(tidy(im), 1) || im->text == "1" ? constant("i") : im->text == "-1" ? neg(constant("i")) : mul({im, constant("i")});
                r.approx = value.z.imag() == 0 ? text(re) : re->text == "0" ? text(part) : text(add({re, part}));
                if (r.approx == r.text) r.approx.clear();
            }
        }
        if (r.text.size() > 40000) throw Failure{"Memory ERROR: risultato troppo lungo"};
        for (const E& t : {out}) {                    // tetto delle cifre (CA-01)
            const std::function<void(const E&)> digits = [&](const E& x) {
                if (x->op == Op::Num && x->text.size() > 2001) throw Failure{"Memory ERROR: oltre 2000 cifre"};
                // 3^90000 resta una potenza: non e' un risultato, e' un numero che non si calcola
                if (x->op == Op::Pow && x->args[0]->op == Op::Num && x->args[1]->op == Op::Num) {
                    const double base = std::abs(std::strtod(x->args[0]->text.c_str(), nullptr)), power = std::abs(std::strtod(x->args[1]->text.c_str(), nullptr));
                    if (base > 1 && power * std::log10(base) > 2000) throw Failure{"Memory ERROR: oltre 2000 cifre"};
                }
                for (const E& y : x->args) digits(y);
            };
            digits(t);
        }
        if (!target.name.empty()) {
            const bool own = std::find(v.begin(), v.end(), target.name) != v.end();
            if (own) throw Failure{"Circular ERROR: " + target.name + " \xC3\xA8 definita con se stessa", static_cast<int>(arrow), 3};
            if (isRelation(out) || (out->op == Op::List && !isMatrix(out))) throw Failure{"Argument ERROR: si memorizza un'espressione, non un'equazione", 0, static_cast<int>(left.size())};
            target.text = r.text;
            r.stored = target;
            r.primitive = false;
        }
        r.notes = m.notes;
        r.details = std::move(m.details);
    } catch (const Message& x) {
        r = Result{};
        r.state = Result::State::Message;
        r.message = x.text;
        r.notes = m.notes;
        r.details = std::move(m.details);
        r.plot = std::move(m.plot);
    } catch (const Refusal& x) {
        r = Result{};
        r.state = Result::State::Refused;
        r.message = x.text;
    } catch (const Failure& x) {
        error(x.title, x.position, x.length);
    } catch (const AskVariable& x) {
        r = Result{};
        r.state = Result::State::Ask;
        r.message = "Variabile?";
        r.choices = x.names;
    } catch (const SyntaxError& x) {
        error(x.what(), x.where.position, x.where.length);
    } catch (const MathError& x) {
        error(x.what(), x.where.position, x.where.length);
    }
    result_ = std::move(r);
}

} // namespace fx::cas
