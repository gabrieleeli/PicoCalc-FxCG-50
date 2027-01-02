// v1.36.0 (R-35): la memoria finisce a meta' di un tasto. Per ogni operazione si fa fallire la
// prima allocazione, poi la seconda, e cosi' via finche' l'operazione riesce: ogni volta deve
// comparire un errore, i dati devono restare e il tasto seguente deve funzionare. In piu', tasti
// a caso in ogni modalita' con allocazioni che falliscono a caso (seme fisso).
#include "app_rig.hpp"
#include "app_registry.hpp"
#include "eactivity.hpp"
#include "file_store.hpp"
#include "natural_editor.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include <cstdlib>
#include <functional>
#include <new>
#include <random>
#include <string>
#include <vector>

namespace {
long gLeft = -1;          // allocazioni riuscite prima di quella che fallisce; -1: nessun guasto
bool gSticky = false;     // falliscono anche tutte le seguenti
long gFired = 0;
void* allocate(std::size_t n) {
    if (gLeft == 0) {
        ++gFired;
        if (!gSticky) gLeft = -1;
        throw std::bad_alloc();
    }
    if (gLeft > 0) --gLeft;
    void* p = std::malloc(n ? n : 1);
    if (!p) throw std::bad_alloc();
    return p;
}
} // namespace
void* operator new(std::size_t n) { return allocate(n); }
void* operator new[](std::size_t n) { return allocate(n); }
void* operator new(std::size_t n, const std::nothrow_t&) noexcept { try { return allocate(n); } catch (...) { return nullptr; } }
void* operator new[](std::size_t n, const std::nothrow_t&) noexcept { try { return allocate(n); } catch (...) { return nullptr; } }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

using namespace fx;
using namespace fx::app;
using testrig::Rig;
namespace pk = fx::pckey;

namespace {
// Fa fallire l'allocazione 0, 1, 2… di `op`; `after` controlla dopo ogni guasto. Quanti guasti.
int everyFailure(const std::function<void()>& op, const std::function<void(bool)>& after, int limit = 400) {
    int failures = 0;
    for (int n = 0; n < limit; ++n) {
        const long before = gFired;
        gLeft = n;
        try { op(); } catch (const std::exception&) {}
        gLeft = -1;
        const bool fired = gFired != before;
        after(fired);
        if (!fired) break;
        ++failures;
    }
    return failures;
}
void openEveryMode(Rig& r) {
    for (std::size_t i = 0; i < AppCount; ++i) {
        const AppInfo& info = appInfoAt(i);
        if (!isOpen(info.status) || info.id == AppId::MainMenu) continue;
        bool ok = true;
        const int n = everyFailure([&] { r.fw.apps().open(info.id); }, [&](bool fired) {
            const AppId at = r.fw.apps().activeId();
            ok = ok && (at == info.id || (fired && at == AppId::MainMenu && r.error()));
            r.closeError();
            r.key(pk::F6); r.closeError();                    // il tasto seguente non trova una modalita' a meta'
            r.closeError(); r.home(); r.closeError(); r.home();
        }, 60);
        r.fw.apps().open(info.id);
        ::testutil::report(ok && !r.error() && r.fw.apps().activeId() == info.id, info.name, __FILE__, __LINE__, std::to_string(n) + " guasti");
        r.settle(200); r.closeError(); r.home(); r.home();
    }
}
void mathEditor() {
    NaturalEditor e;
    int failures = 0;
    const std::vector<std::function<void()>> steps = {[&] { e.insertMatrix(2, 2); }, [&] { e.insertFraction(); }, [&] { e.insertPower(); }, [&] { e.insertRadical(); },
                                                      [&] { (void)e.backspace(); }, [&] { (void)e.undo(); }, [&] { (void)e.moveRight(); }, [&] { e.insertText("12"); }, [&] { (void)e.moveDown(); }};
    for (std::size_t first = 0; first < steps.size(); ++first)
        for (const auto& step : steps) {
            e.clear();
            e.setExpression("1+(2)/(3)");
            steps[first]();
            failures += everyFailure(step, [&](bool) {
                try { e.insertText("7"); (void)e.moveLeft(); (void)e.backspace(); (void)e.moveRight(); } catch (const MathError&) { e.clear(); }   // il cursore e' in un posto valido
                (void)e.toExpression();
            }, 120);
        }
    e.clear(); e.insertText("1+1");
    CHECK(failures > 300 && e.toExpression() == "1+1");
}
#if FXAI_MODE_EACTIVITY
void eActivityLines(Rig& r) {
    // Attributi rimasti indietro (come dopo un guasto nella v1.35.0): il file si rilegge lo stesso.
    eact::Document doc;
    doc.lines.assign(1, eact::Line::textLine("una riga di testo lunga quanto basta per non stare nella stringa breve"));
    bool readable = true;
    for (std::size_t n = 0; n < 40; ++n) {
        doc.lines[0].attr.resize(n);
        const std::vector<std::uint8_t> bytes = eact::encode(doc);
        eact::Document back;
        readable = readable && eact::decode(bytes.data(), bytes.size(), back) && back.lines[0].text == doc.lines[0].text;
    }
    CHECK(readable);
    // Una riga divisa con EXE: nessuna meta' si perde.
    r.home(); r.fw.apps().open(AppId::EActivity); r.settle(200);
    r.key(pk::F2); r.enter("OOM"); r.settle();
    auto* a = r.active<EActivityApp>();
    CHECK(a && a->documentOpen());
    if (!a || !a->documentOpen()) return;
    const std::string text = "prima meta di una riga lunga e seconda meta di una riga lunga";
    r.type(text);
    for (int k = 0; k < 30; ++k) r.key(pk::Left);
    bool whole = true;
    const int n = everyFailure([&] { r.key(pk::Enter); }, [&](bool) {
        r.closeError();
        std::string all;
        for (const auto& l : a->document().lines) { all += l.text; whole = whole && l.attr.size() == l.text.size(); }
        whole = whole && all == text;
    });
    CHECK(n > 3 && whole);
    r.key(pk::Esc); r.key(pk::F6); r.closeError(); r.home();
}
#endif
#if FXAI_MODE_SPREADSHEET
void atomicWrite() {
    files::RamFileSystem fs(1u << 20);
    const std::vector<std::uint8_t> old(600, 1), fresh(9000, 2);
    CHECK(files::writeAtomic(fs, "A.BIN", old.data(), old.size()) == files::Status::Ok);
    bool intact = true;
    const int n = everyFailure([&] {
        files::AtomicWrite w(fs, "A.BIN", fresh);
        for (int k = 0; k < 100; ++k) {
            bool done = false;
            try { step::Budget b(1, 0, nullptr); done = w.step(b); } catch (const std::bad_alloc&) { continue; }   // il passo seguente deve reggere
            if (done) break;
        }
    }, [&](bool) {
        (void)files::recover(fs, "");
        std::vector<std::uint8_t> now;
        intact = intact && files::readAll(fs, "A.BIN", now, 1u << 16) == files::Status::Ok && (now == old || now == fresh);
    });
    CHECK(n > 5 && intact);
}
#endif
#if FXAI_SERVICE_MEMSYS
void screenCapture(Rig& r) {
    r.home(); r.closeError();
    const int n = everyFailure([&] { r.key(pk::F7); r.type("7"); }, [&](bool) { r.closeError(); r.key(pk::Esc); r.closeError(); r.home(); }, 40);
    CHECK(n > 0 && !r.error());
}
#endif
void randomKeys(Rig& r) {
    static const std::uint8_t F[] = {pk::F1, pk::F2, pk::F3, pk::F4, pk::F5, pk::F6};
    for (std::size_t i = 0; i < AppCount; ++i) {
        const AppInfo& info = appInfoAt(i);
        if (!isOpen(info.status)) continue;
        std::mt19937 rng(1360u + static_cast<unsigned>(i));
        r.closeError(); r.home(); r.fw.apps().open(info.id);
        for (int s = 0; s < 220; ++s) {
            const unsigned k = rng() % 100;
            const bool fail = rng() % 2 == 0;
            gSticky = rng() % 4 == 0;
            const long at = static_cast<long>(rng() % (rng() % 4 == 0 ? 400 : 30));
            if (fail) gLeft = at;
            if (k < 30) r.key(F[rng() % 6]);
            else if (k < 45) r.key(pk::Enter);
            else if (k < 52) r.key(pk::Esc);
            else if (k < 54) r.key(pk::Break);
            else if (k < 76) r.key(static_cast<std::uint8_t>(k < 62 ? pk::Down : k < 67 ? pk::Up : k < 72 ? pk::Right : pk::Left));
            else if (k < 83) r.key(static_cast<std::uint8_t>(k < 79 ? pk::F8 : pk::F7));
            else if (k < 85) r.key(pk::Backspace);
            else { static const char* const c = "0123456789x+-*/.(),^ABCsinxyt=\"' "; const char t[2] = {c[rng() % 33], 0}; r.type(t); }
            gLeft = -1;
            for (int q = 0; q < 20 && r.fw.step(); ++q) board::host::advance(5);
            if (r.fw.apps().activeId() != info.id && rng() % 4 == 0) { r.closeError(); r.home(); r.fw.apps().open(info.id); }
        }
    }
    gSticky = false;
    r.closeError(); r.home(); r.closeError();
    r.fw.apps().open(AppId::RunMatrix); r.closeError(); r.key(pk::Break); r.key(pk::Break);
    r.enter("12+30"); r.settle();
    CHECK(!r.error() && !r.ws().history.empty() && r.ws().history.back().value.real() == 42);
}
} // namespace

int main() {
    board::init();
    storage::RecordStore(board::storageFlash()).eraseAll();
    files::RamFileSystem card(8u << 20);
    board::host::setFileSystem(&card);
    {
        Rig r;
        openEveryMode(r);
        mathEditor();
#if FXAI_MODE_EACTIVITY
        eActivityLines(r);
#endif
#if FXAI_MODE_SPREADSHEET
        atomicWrite();
#endif
#if FXAI_SERVICE_MEMSYS
        screenCapture(r);
#endif
        randomKeys(r);
    }
    board::host::setFileSystem(nullptr);
    std::printf("allocazioni fallite: %ld\n", gFired);
    return testutil::finish("oom_keys_test");
}
