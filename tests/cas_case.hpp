#pragma once
// Comune ai test del CAS della v1.35.0: calcolo, testo del risultato, confronti per valore.
// Niente di qui usa Giac o i controlli del firmware, salvo il valutatore numerico.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_verify.hpp"
#include "font_renderer.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>

namespace cascase {
using namespace fx;
using namespace fx::cas;
using RS = Result::State;
using Link = Detail::Link;
inline Memory g_memory;
inline Options g_options;
inline std::size_t g_stack = 0;
// Ogni carattere di note, titoli e messaggi esiste nel font piccolo dello schermo.
inline std::string missingGlyph(const Result& r) {
    std::vector<std::string> all = r.notes;
    for (const Detail& d : r.details) { all.push_back(d.title); all.push_back(d.note); }
    all.push_back(r.message);
    for (const std::string& s : all)
        for (std::size_t i = 0; i < s.size();) {
            const unsigned char c = static_cast<unsigned char>(s[i]);
            const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
            std::uint32_t u = n == 1 ? c : c & (0xFFu >> (n + 1));
            for (int k = 1; k < n; ++k) u = u << 6 | (static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0x3F);
            if (!font::hasGlyph(font::Face::Small, u)) return "carattere senza glifo in: " + s;
            i += static_cast<std::size_t>(n);
        }
    return {};
}
inline Result calc(const std::string& input, const std::string& variable = {}) {
    EvalTask task(input, g_memory, g_options, {}, variable);
    step::Budget budget;
    while (!task.step(budget)) {}
    g_stack = std::max(g_stack, task.stackPeak());
    if (const std::string bad = missingGlyph(task.result()); !bad.empty()) testutil::report(false, input.c_str(), "", 0, bad);
    return task.result();
}
inline std::string line(const Detail& d) {
    static const char* const link[] = {" ", "=", "<=>", "=>", ".", "-", "?"};
    return std::string(link[static_cast<int>(d.link)]) + " " + d.title + ": " + d.text + (d.also.empty() ? "" : "  <=>  " + d.also) + (d.note.empty() ? "" : "  [" + d.note + "]");
}
inline std::string show(const Result& r) {
    std::string s = r.state == RS::Value ? r.text + (r.approx.empty() ? "" : " \xE2\x89\x88 " + r.approx) : "<" + r.message + ">";
    for (const auto& n : r.notes) s += " | " + n;
    for (const auto& n : r.choices) s += " ?" + n;
    for (const auto& d : r.details) s += "\n      " + line(d);
    return s;
}
inline bool hasNote(const Result& r, const std::string& n) { return std::any_of(r.notes.begin(), r.notes.end(), [&](const std::string& s) { return s.find(n) != std::string::npos; }); }
inline void fail(const char* id, const std::string& input, const Result& r, const std::string& want) { testutil::report(false, id, input.c_str(), 0, "\n    ottenuto " + show(r) + "\n    atteso   " + want); }
inline Result form(const char* id, const std::string& input, const std::string& want, const std::string& note = {}) {
    const Result r = calc(input);
    if (r.state != RS::Value || r.text != want || (!note.empty() && !hasNote(r, note))) fail(id, input, r, want + (note.empty() ? "" : " | " + note)); else testutil::report(true, id, "", 0);
    return r;
}
inline Result says(const char* id, const std::string& input, const std::string& message, RS state = RS::Message) {
    const Result r = calc(input);
    if (r.state != state || r.message.find(message) != 0) fail(id, input, r, "<" + message + ">"); else testutil::report(true, id, "", 0);
    return r;
}
inline void truth(const char* id, const std::string& input, bool ok, const std::string& what) { testutil::report(ok, id, input.c_str(), 0, ok ? "" : what); }
inline double value(const E& e, const Env& env) { const Value v = evaluate(e, env); return v.ok() && std::abs(v.z.imag()) <= 8 * v.error + 1e-12 ? v.real() : std::nan(""); }
inline bool close(double a, double b, double t = 1e-8) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); }
// Con "-": comandi da stdin (#complex, #real, #deg, #rad).
inline bool interactive(int argc, char** argv) {
    if (argc < 2 || std::strcmp(argv[1], "-")) return false;
    for (std::string s; std::getline(std::cin, s);) {
        if (s == "#complex" || s == "#real") { g_options.complexNumbers = s == "#complex"; continue; }
        if (s == "#deg" || s == "#rad") { g_options.angle = s == "#deg" ? AngleUnit::Degree : AngleUnit::Radian; continue; }
        std::cout << s << "  => " << show(calc(s)) << "\n" << std::flush;
    }
    std::cout << "pila " << g_stack << "\n";
    return true;
}
} // namespace cascase
