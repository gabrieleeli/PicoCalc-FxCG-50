// SYMBOLS: guide of the symbols and functions accepted by the editor and the
// parser (content in cheatsheet.hpp, also published as docs/SYMBOL_CHEATSHEET.md).
// v1.22.1 (Pimoroni Pico Plus 2 W): the constant pages are generated from the
// single constants table (physical_constants.hpp), one group per page; pages
// longer than the screen scroll. The frozen Raspberry Pi Pico 2 W keeps the
// v1.16.0 screen (#else).
#include "apps.hpp"
#include "cheatsheet.hpp"
#include <cstdio>
#if FXAI_SERVICE_PHYSCONST
#include <cstring>
#include <string>

namespace fx::app {
using namespace ui::theme;

namespace {
// Numero con 15 cifre significative, esponente compatto: 6.02214076e23, 1.25663706127e-6.
// Buffer fissi e snprintf: niente concatenazioni di std::string nel codice di disegno.
void number(double v, char* out, std::size_t size) {
    std::snprintf(out, size, "%.15g", v);
    char* e = std::strchr(out, 'e');
    if (!e) return;
    char* src = e + 1;
    char* dst = e + 1;
    if (*src == '-') *dst++ = *src++;
    else if (*src == '+') ++src;
    while (src[0] == '0' && src[1]) ++src;
    std::memmove(dst, src, std::strlen(src) + 1);
}
// Riquadro di una costante: nome del parser e alias, valore con unita', incertezza, esempio del gruppo.
void constantLines(const help::Page& page, std::size_t i, char (&head)[96], char (&lines)[3][80]) {
    const std::size_t group = static_cast<std::size_t>(page.constGroup);
    const physconst::ConstDef& k = physconst::constantsOf(group)[i];
    int used = std::snprintf(head, sizeof(head), "Nome: %s", k.parserName);
    physconst::forEachAlias(k, [&](std::string_view alias) {
        if (used >= 0 && static_cast<std::size_t>(used) < sizeof(head))
            used += std::snprintf(head + used, sizeof(head) - static_cast<std::size_t>(used), "   alias: %.*s",
                                  static_cast<int>(alias.size()), alias.data());
    });
    char value[40];
    number(k.value, value, sizeof(value));
    std::snprintf(lines[0], sizeof(lines[0]), "= %s%s%s", value, k.unit[0] ? " " : "", k.unit);
    if (group == 0) std::snprintf(lines[1], sizeof(lines[1]), "Costante matematica");
    else if (physconst::isExact(k)) std::snprintf(lines[1], sizeof(lines[1]), "Esatta (per definizione)");
    else { number(k.relUncertainty, value, sizeof(value)); std::snprintf(lines[1], sizeof(lines[1]), "Incertezza relativa %s", value); }
    std::snprintf(lines[2], sizeof(lines[2]), "Es.: %s", physconst::constGroups()[group].example);
}
} // namespace

void SymbolsApp::key(Context& ctx, const KeyEvent& ev) {
    const unsigned pages = static_cast<unsigned>(help::PageCount);
    const unsigned entries = static_cast<unsigned>(help::entryCount(help::pages[page_ % help::PageCount]));
    switch (ev.key) {
    case Key::Left: case Key::F1: page_ = (page_ + pages - 1) % pages; selected_ = 0; first_ = 0; break;
    case Key::Right: case Key::F2: page_ = (page_ + 1) % pages; selected_ = 0; first_ = 0; break;
    case Key::Up: if (entries) selected_ = (selected_ + entries - 1) % entries; break;
    case Key::Down: if (entries) selected_ = (selected_ + 1) % entries; break;
    case Key::Exit: case Key::F6: ctx.home(); break;
    default: break;
    }
    // La finestra di VisibleRows voci segue la selezione.
    if (selected_ < first_) first_ = selected_;
    if (selected_ >= first_ + help::VisibleRows) first_ = selected_ + 1 - help::VisibleRows;
}
void SymbolsApp::draw(Context& ctx, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "SYMBOLS");
    const auto& data = help::pages[page_ % help::PageCount];
    const unsigned count = static_cast<unsigned>(help::entryCount(data));
    c.rect(0, ui::ContentTop, ui::ScreenW, 22, SelectSoft, true);
    char pg[16]; std::snprintf(pg, sizeof(pg), "%u/%u", page_ + 1, static_cast<unsigned>(help::PageCount));
    const int pgW = font::measure(font::Face::Small, pg).width;
    // Titoli lunghi ("COSTANTI FISICHE: ELETTROMAGNETICHE") nella faccia piccola.
    const char* title = help::pageTitle(data);
    const bool fits = font::measure(font::Face::Medium, title).width <= ui::ScreenW - 18 - pgW;
    if (fits) ui::text(c, 6, ui::ContentTop + 3, title, Ink);
    else ui::textFit(c, 6, ui::ContentTop + 5, title, ui::ScreenW - 18 - pgW, Ink, font::Face::Small);
    ui::textRight(c, ui::ScreenW - 6, ui::ContentTop + 5, pg, Muted, font::Face::Small);
    for (unsigned row = 0; row < help::VisibleRows && first_ + row < count; ++row) {
        const unsigned i = first_ + row;
        const int y = ui::ContentTop + 26 + static_cast<int>(row) * 26;
        const bool sel = i == selected_;
        if (sel) c.rect(2, y - 2, ui::ScreenW - 4, 24, Select, true);
        ui::textFit(c, 8, y + 2, help::entrySymbol(data, i), 100, sel ? SelectInk : Accent);
        ui::textFit(c, 112, y + 4, help::entryMeaning(data, i), ui::ScreenW - 124, sel ? SelectInk : Ink, font::Face::Small);
    }
    if (count > help::VisibleRows)
        ui::scrollBar(c, ui::ScreenW - 6, ui::ContentTop + 24, static_cast<int>(help::VisibleRows) * 26 - 2,
                      static_cast<int>(count), static_cast<int>(help::VisibleRows), static_cast<int>(first_));
    const int by = 202;
    ui::panel(c, {4, by, ui::ScreenW - 8, 74}, StatusBg, Faint);
    const unsigned sel = count ? selected_ % count : 0;
    if (count && help::isConstantPage(data)) {
        char head[96], lines[3][80];
        constantLines(data, sel, head, lines);
        ui::textFit(c, 10, by + 4, head, ui::ScreenW - 20, Muted, font::Face::Small);
        for (int i = 0; i < 3; ++i) ui::textFit(c, 10, by + 20 + i * 16, lines[i], ui::ScreenW - 20, Ink);
    } else {
        ui::text(c, 10, by + 4, "Esempio", Muted, font::Face::Small);
        std::string lines[3];
        const std::size_t n = count ? ui::wrapText(data.entries[sel].example, 37, lines, 3) : 0;
        for (std::size_t i = 0; i < n; ++i) ui::text(c, 10, by + 20 + static_cast<int>(i) * 16, lines[i].c_str(), Ink);
    }
    const char* keys[6] = {"\xE2\x97\x80PAG", "PAG\xE2\x96\xB6", nullptr, nullptr, nullptr, "EXIT"};
    ui::softKeys(c, keys);
}
} // namespace fx::app
#else
namespace fx::app {
using namespace ui::theme;

void SymbolsApp::key(Context& ctx, const KeyEvent& ev) {
    const unsigned pages = static_cast<unsigned>(help::PageCount);
    const unsigned entries = help::pages[page_].count;
    switch (ev.key) {
    case Key::Left: page_ = (page_ + pages - 1) % pages; selected_ = 0; break;
    case Key::Right: page_ = (page_ + 1) % pages; selected_ = 0; break;
    case Key::Up: if (entries) selected_ = (selected_ + entries - 1) % entries; break;
    case Key::Down: if (entries) selected_ = (selected_ + 1) % entries; break;
    case Key::F1: page_ = (page_ + pages - 1) % pages; selected_ = 0; break;
    case Key::F2: page_ = (page_ + 1) % pages; selected_ = 0; break;
    case Key::Exit: case Key::F6: ctx.home(); break;
    default: break;
    }
}
void SymbolsApp::draw(Context& ctx, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "SYMBOLS");
    const auto& data = help::pages[page_ % help::PageCount];
    c.rect(0, ui::ContentTop, ui::ScreenW, 22, SelectSoft, true);
    ui::text(c, 6, ui::ContentTop + 3, data.title, Ink);
    char pg[16]; std::snprintf(pg, sizeof(pg), "%u/%u", page_ + 1, static_cast<unsigned>(help::PageCount));
    ui::textRight(c, ui::ScreenW - 6, ui::ContentTop + 5, pg, Muted, font::Face::Small);
    for (unsigned i = 0; i < data.count; ++i) {
        const int y = ui::ContentTop + 26 + static_cast<int>(i) * 26;
        const bool sel = i == selected_;
        if (sel) c.rect(2, y - 2, ui::ScreenW - 4, 24, Select, true);
        ui::textFit(c, 8, y + 2, data.entries[i].symbol, 100, sel ? SelectInk : Accent);
        ui::textFit(c, 112, y + 4, data.entries[i].meaning, ui::ScreenW - 118, sel ? SelectInk : Ink, font::Face::Small);
    }
    const int by = 202;
    ui::panel(c, {4, by, ui::ScreenW - 8, 74}, StatusBg, Faint);
    ui::text(c, 10, by + 4, "Esempio", Muted, font::Face::Small);
    std::string lines[3];
    const std::size_t n = ui::wrapText(data.entries[selected_ % data.count].example, 37, lines, 3);
    for (std::size_t i = 0; i < n; ++i) ui::text(c, 10, by + 20 + static_cast<int>(i) * 16, lines[i].c_str(), Ink);
    const char* keys[6] = {"\xE2\x97\x80PAG", "PAG\xE2\x96\xB6", nullptr, nullptr, nullptr, "EXIT"};
    ui::softKeys(c, keys);
}
} // namespace fx::app
#endif
