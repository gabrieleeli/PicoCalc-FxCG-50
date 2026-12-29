// Testi in due lingue (v1.31.0): vedi ui_language.hpp.
#include "ui_language.hpp"
#include <algorithm>
#include <cstring>
#include <iterator>

namespace fx::lang {
namespace {
sys::Language g_message = sys::Language::Italian, g_menu = sys::Language::Italian;
// In ordine di testo italiano (strcmp): la ricerca e' binaria. Una voce che finisce con uno
// spazio e' un inizio, per trText.
const Pair kTable[] = {
#include "ui_language_table.inc"
};
const Pair* find(const char* s) noexcept {
    const Pair* end = std::end(kTable);
    const Pair* p = std::lower_bound(std::begin(kTable), end, s, [](const Pair& a, const char* b) { return std::strcmp(a.it, b) < 0; });
    return p != end && std::strcmp(p->it, s) == 0 ? p : nullptr;
}
const char* pick(sys::Language l, const char* s) noexcept {
    if (l == sys::Language::Italian || !s) return s;
    const Pair* p = find(s);
    return p ? p->en : s;
}
} // namespace
void set(sys::Language m, sys::Language n) noexcept { g_message = m; g_menu = n; }
sys::Language message() noexcept { return g_message; }
sys::Language menu() noexcept { return g_menu; }
const char* languageName(sys::Language l) noexcept { return l == sys::Language::English ? "English" : "Italiano"; }
const char* tr(const char* s) noexcept { return pick(g_message, s); }
const char* trm(const char* s) noexcept { return pick(g_menu, s); }
std::string trf(const char* s, const std::string& value) {
    std::string t = tr(s);
    if (const auto at = t.find("%s"); at != std::string::npos) t.replace(at, 2, value);
    return t;
}
std::string trText(const std::string& s) {
    if (g_message == sys::Language::Italian) return s;
    if (const Pair* p = find(s.c_str())) return p->en;
    const Pair* best = nullptr;
    std::size_t length = 0;
    for (const Pair& p : kTable) {
        const std::size_t n = std::strlen(p.it);
        if (n > length && n < s.size() && p.it[n - 1] == ' ' && s.compare(0, n, p.it) == 0) { best = &p; length = n; }
    }
    return best ? best->en + s.substr(length) : s;
}
const Pair* table(std::size_t& count) noexcept { count = std::size(kTable); return kTable; }
} // namespace fx::lang
