// v1.36.0 — revisione completa: un gruppo di controlli per ogni errore di
// docs/reports/REVISIONE_v1.36.0.md (R-01...). Ogni gruppo riproduce l'errore della v1.35.0
// (fallisce con quei sorgenti) e verifica la correzione. Vale per le due schede.
#include "app_rig.hpp"
#include "equation.hpp"
#include "expression.hpp"
#include "keyboard_input.hpp"
#include "run_matrix.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace fx;
using testrig::Rig;
using testrig::press;

namespace {
using Bytes = std::vector<std::uint8_t>;
double millisSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}
// Il contenuto dei due slot (vuoto: nessun record valido), letto senza il firmware.
Bytes slotPayload(int slot) {
    storage::FlashDevice& f = board::storageFlash();
    const std::size_t half = (f.size() / 2) / f.eraseSize() * f.eraseSize();
    storage::FlashWindow w(f, static_cast<std::size_t>(slot) * half, half);
    Bytes raw(half);
    if (!w.read(0, raw.data(), raw.size())) return {};
    return raw;
}
Bytes flashImage() {
    storage::FlashDevice& f = board::storageFlash();
    Bytes all(f.size());
    if (!f.read(0, all.data(), all.size())) all.clear();
    return all;
}
void change(Rig& r, double v) {
    r.ws().memory.store('Z', v);
    r.fw.apps().context().markDirty();
    board::host::advance(3000);
    r.settle();
}
void resetFromSystem(Rig& r) {
    r.closeError();
    r.home();
    r.fw.apps().open(app::AppId::System);
#if FXAI_SERVICE_MEMSYS
    r.key(pckey::F5); r.key(pckey::F2);                       // RESET, MAIN
    r.key(pckey::F1);                                         // Yes
#else
    r.key(pckey::F5); r.key(pckey::Enter);
#endif
    board::host::advance(3000);
    r.settle();
}

// ---------------------------------------------------------------- R-01 (A1): record che non si legge
void unreadableRecord() {
    Workspace mine;
    mine.memory.store('A', 9.0);
    const Bytes good = serializeWorkspace(mine);
    Bytes future = good;                                      // un firmware piu' recente: versione 99
    future[4] = 99; future[5] = 0;
    // Tutti e due gli slot scritti dal firmware piu' recente.
    {
        storage::RecordStore s(board::storageFlash());
        s.eraseAll();
        CHECK(s.save(future) && s.save(future));
        const Bytes before = flashImage();
        for (int boot = 0; boot < 2; ++boot) {
            Rig r;
            CHECK(!r.fw.loadedFromFlash() && r.fw.storageLocked() && r.error() && r.errorTitle() == "Data ERROR");
            r.closeError();
            for (int i = 0; i < 3; ++i) change(r, i + 1.0);
            CHECK(r.fw.saves() == 0 && flashImage() == before);   // prima: i due slot cancellati
        }
    }
    // Lo slot vecchio si legge ancora: si parte da li', senza scrivere.
    {
        storage::RecordStore s(board::storageFlash());
        s.eraseAll();
        CHECK(s.save(good) && s.save(future));
        const Bytes before = flashImage();
        Rig r;
        CHECK(r.fw.loadedFromFlash() && r.fw.storageLocked() && r.ws().memory.recall('A') == 9.0 && r.error());
        r.closeError();
        change(r, 5.0);
        CHECK(flashImage() == before);
        // RESET e' la scelta dell'utente: da li' si salva di nuovo.
        resetFromSystem(r);
        CHECK(!r.fw.storageLocked() && r.fw.saves() > 0);
        change(r, 6.0);
        Bytes blob;
        Workspace back;
        CHECK(storage::RecordStore(board::storageFlash()).load(blob) && deserializeWorkspace(blob.data(), blob.size(), back));
        CHECK(back.memory.recall('Z') == 6.0 && back.memory.recall('A') == 0.0);
    }
    // Un record buono continua ad aprirsi e a salvarsi come prima.
    {
        storage::RecordStore s(board::storageFlash());
        s.eraseAll();
        CHECK(s.save(good));
        Rig r;
        CHECK(r.fw.loadedFromFlash() && !r.fw.storageLocked() && !r.error());
        change(r, 7.0);
        CHECK(r.fw.saves() == 1);
    }
    storage::RecordStore(board::storageFlash()).eraseAll();
    CHECK(!slotPayload(0).empty());
}

// ---------------------------------------------------------------- R-03: AC ferma un calcolo lungo
void breakStopsCalculation() {
    storage::RecordStore(board::storageFlash()).eraseAll();
    Rig r;
    r.fw.apps().open(app::AppId::RunMatrix);
    // Decine di miliardi di termini: senza AC non finirebbe mai (PicoCalc bloccata).
    const char* const slow[] = {"sum(sum(sum(x,x,1,99999),y,1,99999),z,1,99999)", "integral(sum(sin(x*y),y,1,99999),0,1)", "seq(sum(sin(x*y),y,1,99999),x,1,200,1)"};
    for (const char* e : slow) {
        r.type(e);
        const std::size_t history = r.ws().history.size();
        board::host::pushKey(press(pckey::Break));            // AC mentre il motore lavora
        board::host::pushKey(press('7'));                     // premuto dopo l'AC: resta
        const auto t0 = std::chrono::steady_clock::now();
        r.key(pckey::Enter);
        CHECK(millisSince(t0) < 1000);
        CHECK(r.error() && r.errorTitle() == "Break");
        if (r.errorTitle() != "Break") std::fprintf(stderr, "  %s -> %s: %s\n", e, r.errorTitle().c_str(), r.errorDetail().c_str());
        CHECK(r.ws().history.size() == history);
        std::uint16_t raw = 0;
        CHECK(board::pollKey(raw) && raw == press('7') && !board::pollKey(raw));
        r.closeError();
        r.raw(press(pckey::Break));                           // AC: cancella la riga
        r.raw(press(pckey::Break, 3));
    }
    r.enter("2+3");                                           // e il calcolo dopo e' normale
    CHECK(!r.error() && !r.ws().history.empty() && r.ws().history.back().value.real() == 5.0);
    // Un AC che arriva dopo la fine del calcolo non lo cambia: la domanda si fa solo nei calcoli lunghi.
    r.enter("sum(x,x,1,20)");
    CHECK(!r.error() && r.ws().history.back().value.real() == 210.0);
}

// ---------------------------------------------------------------- R-04 (A6): SOLVER con SolveN, FMin, FMax
void solverTimeOut() {
    Workspace w;
    const EvalContext ctx = w.evalContext();
    for (const char* e : {"solve_n(min-x-6)=a", "f_min(x^2-a*x,0,5)=a", "sum(f_max(sin(x)+a,0,3))=-900"}) {
        const auto t0 = std::chrono::steady_clock::now();
        std::string why;
        try { (void)eq::solveFor(e, 'A', -9e99, 9e99, ctx); } catch (const std::exception& x) { why = x.what(); }
        if (millisSince(t0) >= 1500) std::fprintf(stderr, "  %s: %.0f ms, %s\n", e, millisSince(t0), why.c_str());
        CHECK(millisSince(t0) < 1500);                        // prima circa 6 s sul PC, minuti sulla PicoCalc
    }
    // Le equazioni di sempre danno lo stesso risultato.
    CHECK_NEAR(eq::solveFor("x^2=2", 'X', 0, 10, ctx).value, std::sqrt(2.0), 1e-12);
    CHECK_NEAR(eq::solveFor("integral(x^2,0,a)=9", 'A', 0, 10, ctx).value, 3.0, 1e-9);
}

// ---------------------------------------------------------------- R-18: posizione di un errore nel secondo membro
void errorPosition() {
    auto position = [](const char* e) {
        try { (void)eq::solverVariables(e); } catch (const SyntaxError& x) { return x.where.position; }
        return -1;
    };
    CHECK(position("x^2=3+)") == 6 && position("x^2=3+5)") == 7);      // prima 2 e 3
    CHECK(position("x)=3") == 1);
}
#if FXAI_BOARD_PICO_PLUS_2W
// ---------------------------------------------------------------- R-17: strisce scritte dalle versioni vecchie
struct Raw {
    Bytes b;
    Raw& u8(std::uint8_t v) { b.push_back(v); return *this; }
    Raw& u16(std::uint16_t v) { return u8(static_cast<std::uint8_t>(v)).u8(static_cast<std::uint8_t>(v >> 8)); }
    Raw& u32(std::uint32_t v) { return u16(static_cast<std::uint16_t>(v)).u16(static_cast<std::uint16_t>(v >> 16)); }
    Raw& f64(double v) { std::uint8_t x[8]; std::memcpy(x, &v, 8); b.insert(b.end(), x, x + 8); return *this; }
};
// Una striscia con la sola parte della modalita': u8 numero, u8 id, u32 lunghezza, u8 id, dati.
Bytes stripOf(app::AppId id, const Bytes& payload) {
    const auto which = static_cast<std::uint8_t>(part::ModeBase + static_cast<std::uint8_t>(id));
    Raw r;
    r.u8(1).u8(which).u32(static_cast<std::uint32_t>(payload.size() + 1)).u8(which);
    r.b.insert(r.b.end(), payload.begin(), payload.end());
    return r.b;
}
void oldStrips() {
    Workspace w;
    // Conics della v1.17.0: u8 1, modello, A B H K R
    const Bytes conics = stripOf(app::AppId::ConicGraphs, Raw{}.u8(1).u8(4).f64(1).f64(1).f64(2).f64(-1).f64(3).b);
    CHECK(decodeParts(w, conics.data(), conics.size()) && w.conic.get('H') == 2 && w.conic.get('K') == -1 && w.conic.get('R') == 3);
    // Financial della v1.17.0: u8 1, begin, otto numeri, sei numeri di date, flussi
    Raw f;
    f.u8(1).u8(1);
    for (double v : {30.0, 5.0, 1000.0, 7.0, 1.0, 12.0, 4.0, 6.0}) f.f64(v);
    for (double v : {1.0, 2.0, 2020.0, 3.0, 4.0, 2021.0}) f.f64(v);
    f.u16(2).f64(-100).f64(60);
    const Bytes financial = stripOf(app::AppId::Financial, f.b);
    CHECK(decodeParts(w, financial.data(), financial.size()) && w.financial.smplI == 5 && w.financial.pendingCash.size() == 2);
}
#endif
} // namespace

int main() {
    board::init();
    unreadableRecord();
    breakStopsCalculation();
    solverTimeOut();
    errorPosition();
#if FXAI_BOARD_PICO_PLUS_2W
    oldStrips();
#endif
    return testutil::finish("fixes_v1360_test");
}
