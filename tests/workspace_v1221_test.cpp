// v1.22.1: migrazione dai record REALI della v1.22.0 e ritorno alla v1.22.0.
//  * Pimoroni Pico Plus 2 W: il record v12 scritto dalla v1.22.0
//    (fixtures/workspace_v1_22_0_plus.inc, generato con i sorgenti del tag
//    v1.22.0) si legge senza perdite, le funzioni nuove partono dai valori
//    iniziali (CONVERSION, Dual Screen di Graph e Table) e il record si
//    riscrive byte per byte uguale salvo la firma; le preferenze nuove vanno
//    nelle sezioni 0x0104 (Graph), 0x0106 (Table) e 0x0113 (CONVERSION).
//  * Ritorno alla v1.22.0: la v1.22.0 vera ha letto e riscritto il record della
//    v1.22.1 (fixtures/workspace_v1_22_1_back.inc): le tre sezioni sono state
//    conservate intatte e tornando alla v1.22.1 si ritrovano tutti i dati; lo
//    stesso con le codifiche della v1.22.0 simulate (sezioni sconosciute).
//  * Raspberry Pi Pico 2 W (congelato): il record v11 della v1.22.0 si legge e
//    si riscrive identico byte per byte.
#include "app_registry.hpp"
#include "app_rig.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include "board_config.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace fx;

namespace {
#if FXAI_BOARD_PICO_PLUS_2W
std::uint16_t get16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
const std::uint8_t kV1220[] = {
#include "fixtures/workspace_v1_22_0_plus.inc"
};
const std::uint8_t kBack[] = {
#include "fixtures/workspace_v1_22_1_back.inc"
};
#else
const std::uint8_t kV1220[] = {
#include "fixtures/workspace_v1_22_0_pico2w.inc"
};
#endif
// Dati comuni scritti dal generatore della v1.22.0 (gen_workspace_v1_22_0.cpp.txt).
bool sameOldData(const Workspace& w) {
    return w.settings.angle == AngleMode::Degrees && w.history.size() == 4 &&
           w.history[0].expression == "10[cm]\xE2\x96\xB6[in]" && w.history[1].expression == "physc*2" &&
           w.memory.recall('A') == 2.5 && w.lists[0] == std::vector<double>({1, 2, 3}) &&
           w.functions[0].expr == "sin(x)" && w.functions[0].selected && w.functions[1].expr == "x^2-1" && w.functions[1].color == 1 &&
           w.view.xmin == -6.3 && w.view.ymax == 3.1 && w.table.start == -3 && w.table.end == 3 && w.table.step == 0.5 &&
           w.graph.settings.fade == 40 && w.eactivity.folder == "SCUOLA";
}
} // namespace

int main() {
    board::init();
    auto w = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(kV1220, sizeof kV1220, *w));
    CHECK(sameOldData(*w));
    // I risultati della cronologia della v1.22.0 sono quelli di oggi: CONVERT e costanti invariati.
    CHECK(std::abs(w->history[0].value.real() - 10 / 2.54) < 1e-12 && w->history[1].value.real() == 599584916.0);
#if FXAI_BOARD_PICO_PLUS_2W
    CHECK(kV1220[4] == 12 && w->recordOrigin == "pico_plus_2w 1.22.0" && w->damagedSections.empty());
    CHECK(w->sheet.sheet.cell(sheet::Ref{1, 1}) != nullptr && w->python.lastScript == "DEMO.py" && w->python.folder == "scuola");
    CHECK(!w->geometry.objects.empty());
    // Funzioni nuove: valori iniziali.
    CHECK(w->conversion == ConversionState{} && w->graph.dual.initial() && !w->table.dual && w->preservedSections.empty());
    // ---- riscritto: identico byte per byte salvo la firma ("<scheda> <versione>")
    // v1.29.0: la sezione di Spreadsheet (0x0103) passa alla versione 2; qui resta fuori
    // dalle codifiche, quindi conservata intatta, e si confronta tutto il resto.
    {
        std::size_t n = 0;
        const SectionCodec* all = workspaceSectionCodecs(n);
        std::vector<SectionCodec> rest;
        for (std::size_t i = 0; i < n; ++i) if (all[i].id != section::ModeBase + static_cast<std::uint16_t>(app::AppId::Spreadsheet)) rest.push_back(all[i]);
        auto kept = std::make_unique<Workspace>();
        CHECK(deserializeWorkspace(kV1220, sizeof kV1220, *kept, rest.data(), rest.size()) && kept->preservedSections.size() == 1);
        const auto again = serializeWorkspace(*kept, rest.data(), rest.size());
        const std::size_t oldSig = get16(&kV1220[6]), newSig = get16(&again[6]);
        const std::string sig(reinterpret_cast<const char*>(&again[8]), newSig);
        CHECK(sig == std::string("pico_plus_2w ") + FXAI_VERSION_STRING);
        CHECK(again.size() - newSig == sizeof kV1220 - oldSig);
        // dopo la firma tutto uguale (anche i CRC delle sezioni): solo la firma cambia
        std::vector<std::uint8_t> tailNew(again.begin() + 8 + static_cast<std::ptrdiff_t>(newSig), again.end());
        std::vector<std::uint8_t> tailOld(kV1220 + 8 + oldSig, kV1220 + sizeof kV1220);
        CHECK(tailNew == tailOld);
        // il foglio v1 riscritto in v2 si rilegge uguale
        const auto v2 = serializeWorkspace(*w);
        auto back = std::make_unique<Workspace>();
        CHECK(deserializeWorkspace(v2.data(), v2.size(), *back) && back->sheet == w->sheet && !back->sheet.sheet.empty());
    }
    // ---- funzioni nuove nelle sezioni 0x0104, 0x0106, 0x0113
    w->conversion.rates[1] = 1.08; w->conversion.dpi = 300; w->conversion.favorites = {0x0000, 0x0200};
    w->conversion.recent.push_back({0x0001, 2, 3, -1, 14, "1/3"});
    w->graph.dual.mode = DualScreen::GraphGraph;
    w->graph.dual.sub.xmin = -4; w->graph.dual.sub.xmax = 4;
    w->graph.dual.side[1] = DualSide::Sub; w->graph.dual.gtotType = GraphType::Y; w->graph.dual.gtot = {0.5, 1.5};
    w->table.dual = true;
    const auto rec = serializeWorkspace(*w);
    const std::uint16_t ids[3] = {static_cast<std::uint16_t>(section::ModeBase + static_cast<std::uint16_t>(app::AppId::Graph)),
                                  static_cast<std::uint16_t>(section::ModeBase + static_cast<std::uint16_t>(app::AppId::Table)),
                                  static_cast<std::uint16_t>(section::ModeBase + static_cast<std::uint16_t>(app::AppId::Conversion))};
    CHECK(ids[0] == 0x0104 && ids[1] == 0x0106 && ids[2] == 0x0113);
    auto has = [](const std::vector<std::uint8_t>& r, std::uint16_t id) {
        const std::uint8_t pat[4] = {static_cast<std::uint8_t>(id), static_cast<std::uint8_t>(id >> 8), 1, 0};
        return std::search(r.begin(), r.end(), pat, pat + 4) != r.end();
    };
    for (std::uint16_t id : ids) CHECK(has(rec, id));
    if (const char* dump = std::getenv("FXAI_DUMP_V1221")) {
        // per rigenerare fixtures/workspace_v1_22_1_back.inc con la v1.22.0 (gen_workspace_v1_22_1_back.cpp.txt)
        if (std::FILE* f = std::fopen(dump, "wb")) { std::fwrite(rec.data(), 1, rec.size(), f); std::fclose(f); }
    }
    auto sameNew = [&](const Workspace& b) {
        return b.conversion == w->conversion && b.graph.dual == w->graph.dual && b.table.dual && sameOldData(b) &&
               b.sheet == w->sheet && b.python == w->python && b.geometry == w->geometry;
    };
    {
        auto b = std::make_unique<Workspace>();
        CHECK(deserializeWorkspace(rec.data(), rec.size(), *b) && sameNew(*b) && b->damagedSections.empty());
    }
    // ---- ritorno alla v1.22.0 vera: ha conservato le tre sezioni e riscritto il record
    {
        CHECK(kBack[4] == 12);
        auto b = std::make_unique<Workspace>();
        CHECK(deserializeWorkspace(kBack, sizeof kBack, *b));
        CHECK(b->recordOrigin == "pico_plus_2w 1.22.0" && b->damagedSections.empty() && b->preservedSections.empty());
        CHECK(sameNew(*b));                                                   // nessun dato perso
    }
    // ---- la stessa cosa con le codifiche della v1.22.0 simulate (le tre sezioni sconosciute)
    {
        std::size_t n = 0;
        const SectionCodec* all = workspaceSectionCodecs(n);
        std::vector<SectionCodec> old;
        for (std::size_t i = 0; i < n; ++i)
            if (std::find(std::begin(ids), std::end(ids), all[i].id) == std::end(ids)) old.push_back(all[i]);
        CHECK(old.size() + 3 == n);
        auto v1220 = std::make_unique<Workspace>();
        CHECK(deserializeWorkspace(rec.data(), rec.size(), *v1220, old.data(), old.size()));
        CHECK(v1220->preservedSections.size() == 3 && v1220->conversion == ConversionState{} && v1220->graph.dual.initial() && !v1220->table.dual);
        CHECK(sameOldData(*v1220));
        const auto saved = serializeWorkspace(*v1220, old.data(), old.size());
        auto back = std::make_unique<Workspace>();
        CHECK(deserializeWorkspace(saved.data(), saved.size(), *back) && sameNew(*back));
    }
    // ---- RESET (SYSTEM) cancella anche le funzioni nuove
    w->resetAll();
    CHECK(w->conversion == ConversionState{} && w->graph.dual.initial() && !w->table.dual);
#else
    // Pico 2 W congelato alla v1.16.0: record v11, riletto e riscritto identico byte per byte.
    CHECK(kV1220[4] == 11);
    const auto again = serializeWorkspace(*w);
    CHECK(again.size() == sizeof kV1220 && std::equal(again.begin(), again.end(), kV1220));
#endif
    return testutil::finish("workspace_v1221_test");
}
