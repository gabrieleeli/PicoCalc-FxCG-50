// v1.33.0 (solo Pico Plus 2 W): CAS. Primo byte: 0-1 testo qualsiasi, 2-6 espressioni e comandi
// costruiti dai byte (quasi sempre leggibili), 7 sezione 0x0118, 8-9 tasti dentro la modalita'
// con il firmware vero. Il secondo byte dice quante domande di Giac lasciar passare prima di
// AC (0: nessun AC) e le opzioni.
// Invarianti: niente crash; un risultato si rilegge uguale; un comando che conserva il valore
// lo conserva in punti a caso; una soluzione soddisfa la sua equazione; derivate e primitive
// coincidono con la derivata numerica; dopo un arresto il motore da' ancora 2+2=4; la sessione si rilegge.
#include "app_rig.hpp"
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_verify.hpp"
#include "expression.hpp"
#include "math_renderer.hpp"
#include "storage.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace fx;
namespace {
using RS = cas::Result::State;
[[noreturn]] void fail(const char* what, const std::string& a = {}, const std::string& b = {}, const std::string& c = {}) {
    std::fprintf(stderr, "%s\n  ingresso: %s\n  risultato: %s\n  %s\n", what, a.c_str(), b.c_str(), c.c_str());
    std::abort();
}
struct Bytes {
    const std::uint8_t* p; std::size_t n, i{0};
    std::uint8_t u8() { return i < n ? p[i++] : 0; }
    bool end() const { return i >= n; }
};
std::string expression(Bytes& b, int depth) {
    static const char* const leaf[] = {"x", "x", "x", "y", "a", "1", "2", "3", "5", "7", "10", "pi", "e", "0", "x^2", "x^3", "(x+1)", "(x-2)", "1/2", "0.5", "12", "-1"};
    const std::uint8_t k = b.u8();
    if (depth <= 0 || b.end() || k < 90) return leaf[k % (sizeof leaf / sizeof leaf[0])];
    const auto s = [&] { return expression(b, depth - 1); };
    switch (k % 16) {
    case 0: case 1: return "(" + s() + ")+(" + s() + ")";
    case 2: return "(" + s() + ")-(" + s() + ")";
    case 3: case 4: return "(" + s() + ")*(" + s() + ")";
    case 5: case 6: return "(" + s() + ")/(" + s() + ")";
    case 7: { const std::uint8_t e = b.u8(); return "(" + s() + ")^" + std::to_string(e % 6); }
    case 8: return "sqrt(" + s() + ")";
    case 9: return "sin(" + s() + ")";
    case 10: return "cos(" + s() + ")";
    case 11: return "ln(" + s() + ")";
    case 12: return "e^(" + s() + ")";
    case 13: return "abs(" + s() + ")";
    case 14: return "tan(" + s() + ")";
    default: return "atan(" + s() + ")";
    }
}
struct Outcome { cas::Result result; bool stopped{false}; };
Outcome calculate(const std::string& text, const cas::Memory& memory, const cas::Options& options, std::size_t stopAfter, const std::string& variable = {}) {
    cas::EvalTask task(text, memory, options, {}, variable);
    Outcome out;
    const std::size_t limit = stopAfter ? stopAfter : 60000;                  // un calcolo troppo lungo si ferma come con AC
    step::Budget budget(limit, 0, nullptr);
    if (!task.step(budget)) { task.cancelled(); out.stopped = true; }
    out.result = task.result();
    if (out.stopped && out.result.state != RS::Broken) fail("DOPO AC NON E' Break", text, out.result.text);
    return out;
}
cas::Options optionsOf(std::uint8_t o) {
    cas::Options r;
    r.angle = o % 8 == 1 ? cas::AngleUnit::Degree : o % 8 == 2 ? cas::AngleUnit::Gradian : cas::AngleUnit::Radian;
    r.complexNumbers = (o & 8) != 0;
    return r;
}
void readable(const std::string& input, const cas::Result& r) {
    if (r.state != RS::Value) {
        if (r.state != RS::Ask && r.state != RS::Broken && r.message.empty()) fail("SENZA MESSAGGIO", input);
        return;
    }
    try {
        const cas::E e = cas::parseStored(r.text);
        const std::string again = cas::text(e);
        if (cas::text(cas::parseStored(again)) != again) fail("NON SI RILEGGE UGUALE", input, r.text, again);
        (void)cas::human(e);
        const ast::NodePtr t = cas::tree(cas::parseShown(r.text));
        (void)math::measure(*t);
    } catch (const MathError& x) { fail("RISULTATO ILLEGGIBILE", input, r.text, x.what()); }
    for (const char* bad : {"undef", "rootof", "\"", "GIAC", "giac"}) if (r.text.find(bad) != std::string::npos) fail("PAROLA DI GIAC", input, r.text, bad);
}
// Solo reali: con i numeri complessi le radici cambiano ramo.
void sameValue(const std::string& f, const cas::Result& r, const cas::Options& o) {
    cas::Env env; env.angle = o.angle;
    const cas::E a = cas::parse(f), b = cas::parseStored(r.text);
    std::vector<std::string> names;
    cas::collectVars(a, names);
    for (int k = 0; k < 24; ++k) {
        cas::samplePoint(names, k, env);
        const cas::Value x = cas::evaluate(a, env), y = cas::evaluate(b, env);
        if (x.ok() && y.ok() && cas::compare(x, y) == cas::Match::Different) fail("VALORE DIVERSO", f, r.text, std::to_string(x.real()) + " " + std::to_string(y.real()));
    }
}
void solutions(const cas::E& e, const cas::E& f, const std::string& x, cas::Env env, const std::string& input) {
    if (e->op == cas::Op::Or) { for (const auto& a : e->args) solutions(a, f, x, env, input); return; }
    if (e->op != cas::Op::Rel || e->text != "=" || e->args[0]->text != x) return;
    std::vector<std::string> names;
    cas::collectVars(f, names); cas::collectVars(e->args[1], names);
    for (int k = 0; k < 6; ++k) {
        cas::samplePoint(names, k, env);
        for (const auto& n : names) if (n[0] == 'k') env.set(n, k - 2);
        const cas::Value v = cas::evaluate(e->args[1], env);
        if (!v.ok()) continue;
        env.set(x, v.real());
        const cas::Value y = cas::evaluate(f, env);
        const cas::Value slope = cas::slope(f, x, v.real(), env);
        // l'errore della soluzione arrotondata si ingrandisce con la pendenza
        const double room = 1e-6 + 64 * y.error + (slope.ok() ? std::abs(slope.real()) : 1e6) * (std::abs(v.real()) + 1) * 1e-9;
        if (y.ok() && std::abs(y.real()) > room) fail("SOLUZIONE FALSA", input, cas::text(e), std::to_string(v.real()) + " -> " + std::to_string(y.real()));
    }
}
void alive(const std::string& after) {
    const Outcome o = calculate("factor(12)", {}, {}, 0);
    if (o.result.state != RS::Value || o.result.text != "2^2*3") fail("MOTORE ROTTO DOPO", after, o.result.text, o.result.message);
}
void calculations(Bytes& b, bool raw) {
    const std::uint8_t stop = b.u8();
    const cas::Options options = optionsOf(b.u8());
    const std::size_t stopAfter = stop & 1 ? static_cast<std::size_t>(stop) * 7 : 0;
    std::string text, f;
    enum { None, Value, Slope, Primitive, Zero } check = None;
    if (raw) {
        text.assign(reinterpret_cast<const char*>(b.p + b.i), std::min<std::size_t>(b.n - b.i, 200));
        if (text.find('\0') != std::string::npos) return;
    } else {
        const std::uint8_t c = b.u8() % 24;
        f = expression(b, 3);
        if (c < 12) {
            static const char* const keep[] = {"", "simplify", "factor", "expand", "apart", "together", "collect", "trigexp", "trigred", "lnexp", "lncol", "simplify"};
            text = c ? std::string(keep[c]) + "(" + f + (c == 4 || c == 6 ? ",x)" : ")") : f;
            check = Value;
        } else if (c < 14) { text = "diff(" + f + ",x)"; check = Slope; }
        else if (c < 16) { text = "int(" + f + ",x)"; check = Primitive; }
        else if (c < 19) { text = "solve(" + f + "=0,x)"; check = Zero; }
        else if (c == 19) text = "solve(" + f + ">0,x)";
        else if (c == 20) text = "limit(" + f + ",x,0)";
        else if (c == 21) text = "int(" + f + ",x,0,1)";
        else if (c == 22) text = "taylor(" + f + ",x,0,4)";
        else text = "domain(" + f + ",x)";
    }
    if (std::getenv("FXAI_FUZZ_SHOW")) std::fprintf(stderr, "[%s] stop %zu opzioni %d %d\n", text.c_str(), stopAfter, static_cast<int>(options.angle), options.complexNumbers);
    Outcome o = calculate(text, {}, options, stopAfter);
    if (o.result.state == RS::Ask) {
        if (o.result.choices.size() < 2) fail("VARIABILE? CON MENO DI DUE", text);
        o = calculate(text, {}, options, stopAfter, o.result.choices[b.u8() % o.result.choices.size()]);
        if (o.result.state == RS::Ask) fail("VARIABILE? DUE VOLTE", text);
    }
    readable(text, o.result);
    if (o.result.state == RS::Value && !options.complexNumbers) {
        cas::Env env; env.angle = options.angle;
        const cas::E e = cas::parseStored(o.result.text);
        if (check == Value && e->op != cas::Op::Rel) sameValue(f, o.result, options);
        // «valida se ...», «reali per ...»: la soluzione vale solo per certe lettere
        const bool limited = !o.result.notes.empty();
        if (check == Zero && !limited) solutions(e, cas::parse(f), "x", env, text);
        if (check == Slope || check == Primitive) {
            const cas::E g = cas::parse(f);
            std::vector<std::string> names; cas::collectVars(g, names); cas::collectVars(e, names);
            int agree = 0, differ = 0;                                       // vicino ai poli di tan(tan(x)) la derivata numerica sbaglia: decide la maggioranza
            for (int k = 0; k < 24; ++k) {
                cas::samplePoint(names, k, env);
                const double* x = env.find("x");
                const bool back = check == Primitive;
                const cas::Value want = cas::slope(back ? e : g, "x", x ? *x : 0, env), got = cas::evaluate(back ? g : e, env);
                if (!want.ok() || !got.ok()) continue;
                if (std::abs(want.real() - got.real()) > 1e-3 * (1 + std::abs(want.real())) + 64 * (want.error + got.error)) ++differ; else ++agree;
            }
            if (differ > 3 && differ > agree) fail(check == Primitive ? "PRIMITIVA FALSA" : "DERIVATA FALSA", text, o.result.text, std::to_string(agree) + " punti uguali, " + std::to_string(differ) + " diversi");
        }
    }
    if (o.stopped || o.result.state == RS::Error) alive(text);
}
void sectionBytes(Bytes& b) {
    cas::State s;
    s.file = "prima";
    const cas::State before = s;
    if (!cas::decode(s, b.p + b.i, b.n - b.i)) { if (!(s == before)) fail("DECODE A META'"); return; }
    std::vector<std::uint8_t> one, two;
    cas::encode(s, one);
    cas::State t;
    if (!cas::decode(t, one.data(), one.size())) fail("NON SI RILEGGE LA SEZIONE");
    cas::encode(t, two);
    if (one != two) fail("SEZIONE DIVERSA");
}
const std::uint8_t kKeys[] = {'x', 'x', 'y', 'a', '1', '2', '3', '0', '+', '-', '*', '/', '^', '=', '(', ')', ',', '.', '<',
    pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F6, pckey::F7, pckey::F8, pckey::F9, pckey::F10, pckey::Insert,
    pckey::Up, pckey::Down, pckey::Up, pckey::Down, pckey::Left, pckey::Right, pckey::Home, pckey::End,
    pckey::Enter, pckey::Enter, pckey::Enter, pckey::Enter, pckey::Esc, pckey::Esc, pckey::Backspace, pckey::Del, pckey::Break, 0xE0, 0xE1, 0xE2, 0xE3};
void keys(Bytes& b) {
    { storage::RecordStore rs(board::storageFlash()); (void)rs.eraseAll(); }
    files::RamFileSystem fs;
    board::host::setFileSystem(&fs);
    {
        testrig::Rig r;
        r.ws().memory.store('A', 2.5);
        r.home(); r.type("p"); r.settle(20);
        bool card = true;
        while (!b.end()) {
            const std::uint8_t k = kKeys[b.u8() % sizeof(kKeys)];
            if (k == 0xE0) { r.home(); r.type("p"); }
            else if (k == 0xE1) { card = !card; fs.setPresent(card); }
            else if (k == 0xE2) r.settle(200);
            else if (k == 0xE3) { r.raw(testrig::press(pckey::ModCtrl, 1)); r.raw(testrig::press(b.u8() % 2 ? 'v' : 'c')); r.raw(testrig::press(pckey::ModCtrl, 3)); }
            else if (k >= 0x80 || k < 0x20) r.key(k);
            else r.raw(testrig::press(k));
        }
        r.settle(300);
        r.key(pckey::Break);
        for (const cas::Entry& e : r.ws().cas.history) readable(e.input, e.result);
        fs.setPresent(true);
        const auto rec = serializeWorkspace(r.ws());
        Workspace back;
        if (rec.empty() || !deserializeWorkspace(rec.data(), rec.size(), back)) fail("RECORD");
        r.home();
        if (cas::Engine::isOpen()) fail("MOTORE APERTO FUORI DALLA MODALITA'");
    }
    board::host::setFileSystem(nullptr);
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 4) return 0;
    Bytes b{d + 1, n - 1};
    switch (d[0] % 10) {
    case 0: case 1: calculations(b, true); break;
    case 7: sectionBytes(b); break;
    case 8: case 9: {
        static const bool coreOnly = std::getenv("FXAI_FUZZ_CAS_CORE") != nullptr;   // solo calcoli: i tasti disegnano e sono lenti
        if (coreOnly) calculations(b, false);
        else if (n <= 200) { cas::Engine::close(); keys(b); }
        break;
    }
    default: calculations(b, false); break;
    }
    return 0;
}
