// v1.23.0: tempi sull'host dello stato di lavoro (docs/reports/SVILUPPO_v1.23.0.md):
// autosalvataggio del record, apertura delle modalita', cronologia di Run-Matrix.
// Si compila contro fxai_core e fxai_host_board di una versione (Pimoroni Pico Plus 2 W)
// e si confrontano le uscite (v1.22.1 = main 0c84348, v1.23.0). Lo stesso workspace,
// lo stesso firmware simulato; i tempi sono del PC (non del Cortex-M33): contano i rapporti.
//   g++ -std=c++20 -O2 <definizioni FXAI_* della build> -Iinclude -Itests tools/storage_bench.cpp \
//       build/host-pico_plus_2w/libfxai_host_board.a build/host-pico_plus_2w/libfxai_core.a -lpthread
#include "app_rig.hpp"
#include "run_matrix.hpp"
#include "storage.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace {
double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
double mid(std::vector<double> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; }
} // namespace

int main() {
    using namespace fx;
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    testrig::Rig r;
    // un workspace pieno: 200 righe di cronologia, liste, matrici, funzioni
    Workspace& ws = r.ws();
    for (int i = 0; i < 200; ++i) runCalculation(ws, std::to_string(i) + "/7+sqrt(" + std::to_string(i) + ")");
    for (std::size_t l = 0; l < 6; ++l) { ws.lists[l].clear(); for (int k = 0; k < 900; ++k) ws.lists[l].push_back(k * 0.5 + l); }
    runCalculation(ws, "Identity 20\xE2\x86\x92Mat A");
    for (std::size_t f = 0; f < 10; ++f) { ws.functions[f].expr = "sin(x)+" + std::to_string(f); ws.functions[f].selected = true; }
    const std::size_t recordBytes = serializeWorkspace(ws).size();
    // 1. autosalvataggio (serializzazione + slot A/B)
    std::vector<double> save;
    for (int i = 0; i < 60; ++i) { r.fw.apps().context().markDirty(); const double t = now(); (void)r.fw.saveNow(); save.push_back(now() - t); }
    // 2. apertura delle modalita' senza un elenco di file (tasto, enter, primo disegno, MENU)
    const char* keys = "12456789acdfghijkmno";
    std::vector<double> open;
    for (int round = 0; round < 15; ++round) {
        const double t = now();
        for (const char* k = keys; *k; ++k) { r.type(std::string(1, *k)); r.fw.draw(board::graphics()); r.closeError(); r.home(); }
        open.push_back(now() - t);
    }
    // 3. cronologia di Run-Matrix: 50 calcoli dai tasti con la cronologia piena e lo scorrimento
    r.type("1");
    std::vector<double> hist;
    for (int round = 0; round < 5; ++round) {
        const double t = now();
        for (int i = 0; i < 50; ++i) r.enter("12345*" + std::to_string(i));
        for (int i = 0; i < 40; ++i) r.key(pckey::Up);
        for (int i = 0; i < 40; ++i) r.key(pckey::Down);
        hist.push_back(now() - t);
    }
    std::printf("firmware %s, record %zu B\n", FXAI_VERSION_STRING, recordBytes);
    std::printf("autosalvataggio (mediana di 60): %.3f ms\n", mid(save));
    std::printf("apertura di 20 modalita' (mediana di 15 giri): %.2f ms\n", mid(open));
    std::printf("cronologia di Run-Matrix, 50 calcoli + 80 scorrimenti (mediana di 5): %.2f ms\n", mid(hist));
    return 0;
}
