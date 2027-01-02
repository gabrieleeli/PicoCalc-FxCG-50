// v1.36.0 — revisione completa: un gruppo di controlli per ogni errore di
// docs/reports/REVISIONE_v1.36.0.md (R-01...). Ogni gruppo riproduce l'errore della v1.35.0
// (fallisce con quei sorgenti) e verifica la correzione. Vale per le due schede.
#include "app_rig.hpp"
#include "conic.hpp"
#include "equation.hpp"
#include "expression.hpp"
#include "file_store.hpp"
#include "keyboard_input.hpp"
#if FXAI_MODE_PROGRAM
#include "lib_manager.hpp"
#include "natural_editor.hpp"
#include "program.hpp"
#endif
#include "run_matrix.hpp"
#include "statistics.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "ui_kit.hpp"
#include "workspace.hpp"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <pthread.h>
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
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
constexpr long TimeLimit = 15000;
#else
constexpr long TimeLimit = 3000;
#endif
void solverTimeOut() {
    Workspace w;
    const EvalContext ctx = w.evalContext();
    for (const char* e : {"solve_n(min-x-6)=a", "f_min(x^2-a*x,0,5)=a", "sum(f_max(sin(x)+a,0,3))=-900"}) {
        const auto t0 = std::chrono::steady_clock::now();
        std::string why;
        try { (void)eq::solveFor(e, 'A', -9e99, 9e99, ctx); } catch (const std::exception& x) { why = x.what(); }
        if (millisSince(t0) >= 1500) std::fprintf(stderr, "  %s: %.0f ms, %s\n", e, millisSince(t0), why.c_str());
        CHECK(millisSince(t0) < TimeLimit);                   // prima circa 6 s sul PC, minuti sulla PicoCalc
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

// ---------------------------------------------------------------- R-19, R-20, R-21: seno, tangente, zero negativo
void complexAndTrig() {
    auto value = [](const char* e, ComplexMode mode, AngleMode angle) {
        Workspace w;
        w.settings.complex = mode;
        w.settings.angle = angle;
        w.apply();
        try { return runCalculation(w, e).value; } catch (const std::exception&) { return Complex(-999, -999); }
    };
    const ComplexMode real = ComplexMode::Real, ab = ComplexMode::Rectangular;
    const AngleMode deg = AngleMode::Degrees, rad = AngleMode::Radians;
    CHECK(value("sin(1E-16)", real, rad).real() == 1e-16 && value("tan(1E-20)", real, rad).real() == 1e-20);
    CHECK_NEAR(value("sin(1E-16)*1E16", real, deg).real(), 0.017453292519943295, 1e-15);
    CHECK(value("sin(180)*1E20", real, deg).real() == 0 && value("cos(90)*1E20", real, deg).real() == 0);
    for (const char* e : {"tan(90)", "tan(-270)", "tan(90)*i"}) CHECK(value(e, ab, deg) == Complex(-999, -999));
    CHECK(value("sin(180)*1E20", ab, deg) == Complex(0, 0) && value("sin(180)*i", ab, deg) == Complex(0, 0));
    CHECK(std::abs(value("sqrt(i^(-2))", ab, rad) - Complex(0, 1)) < 1e-15);
    CHECK(std::abs(value("ln(1/(i*i))", ab, rad) - Complex(0, 3.141592653589793)) < 1e-15);
    CHECK(value("arg(conj(-2))", ab, deg).real() == 180);
    // R-22: e^(iπ) e' -1, senza residuo; con il residuo la radice finiva dal lato sbagliato
    CHECK(value("e^(i*pi)", ab, rad) == Complex(-1, 0) && value("exp(-i*pi)", ab, rad) == Complex(-1, 0));
    CHECK(value("im(e^(i*pi))", ab, rad) == Complex(0, 0) && value("sqrt(e^(-i*pi))", ab, rad) == Complex(0, 1));
    CHECK(value("re((-1)^(-0.5))", ab, rad) == Complex(0, 0));
    CHECK(std::abs(value("im(e^(1E-17i))", ab, rad).real() - 1e-17) < 1e-32);
}

// ---------------------------------------------------------------- R-23, R-24, R-25: ∫, d/dx, Solve
// Riferimenti: mpmath 1.3 (25 cifre).
void calculus() {
    std::string why;
    auto value = [&](const char* e) {
        Workspace w;
        w.settings.angle = AngleMode::Radians;
        w.apply();
        why.clear();
        try { return runCalculation(w, e).value.real(); } catch (const std::exception& x) { why = x.what(); }
        return std::nan("");
    };
    auto near = [&](const char* e, double reference, double tolerance = 1e-9) {
        const double v = value(e);
        const bool ok = std::abs(v - reference) <= tolerance * std::max(std::abs(reference), 1e-300);
        if (!ok) std::fprintf(stderr, "  %s = %.15g, atteso %.15g %s\n", e, v, reference, why.c_str());
        return ok;
    };
    // R-23: valori falsi senza avviso nella v1.35.0 (19.49, 1.99991, 8.589, -3.99796, 1.570733)
    CHECK(near("integral(1/x,1,1E10)", 23.025850929940457));
    CHECK(near("integral(1/sqrt(x),0,1)", 2) && near("integral(x^(-0.9),0,1)", 10) && near("integral(ln(x)/sqrt(x),0,1)", -4));
    CHECK(near("integral(1/sqrt(1-x^2),0,1)", 1.5707963267948966, 1e-7));
    CHECK(near("integral(1/(1+x^2),-1E6,1E6)", 3.1415906535897933));
    CHECK(near("integral(sin(x^2),0,20)", 0.63981600617583289, 1e-9) && near("integral(int(x),0,5)", 10) && near("integral(1E-20*x,0,1)", 5e-21));
    CHECK(near("integral(1/(x-3),4,1E4)", 9.2100403269671807, 1e-9) && near("integral(x,3,1)", -4));
    // integrali che divergono: errore, mai un numero
    for (const char* e : {"integral(1/x,-1,2)", "integral(tan(x),0,pi/2)", "integral(1/x,0,1)", "integral(1/x^2,0,1)", "integral(1/x^3,0,2)", "integral(1/(x-1),0,3)"}) {
        const double v = value(e);
        if (!std::isnan(v)) std::fprintf(stderr, "  %s = %.15g\n", e, v);
        CHECK(std::isnan(v));
    }
    // R-24: derivate vicino a zero
    CHECK(near("derivative(ln(x),1E-5)", 1e5) && near("derivative(1/x,1E-3)", -1e6) && near("derivative(sqrt(x),1E-8)", 5000));
    CHECK(near("derivative(sin(x),1E-10)", 1) && near("derivative(x^2,0)", 0) && near("derivative2(ln(x),0.001)", -1e6, 1e-7));
    CHECK(std::isnan(value("derivative(sqrt(x),0)")));
    // R-25: Solve
    for (const char* e : {"solve(1/x,1)", "solve(e^(-x),1)", "solve(1/x^2,1)", "solve(x^2+1,1)"}) {
        const double v = value(e);
        if (!std::isnan(v)) std::fprintf(stderr, "  %s = %.15g\n", e, v);
        CHECK(std::isnan(v) && why.rfind("Iteration ERROR", 0) == 0);
    }
    CHECK(value("solve(ln(x),3)") == 1 && value("solve(sqrt(x)-1,9)") == 1 && value("solve((x-1)^3,0)") == 1 && value("solve(x^2,1)") == 0);
    CHECK(near("solve(x-1E-8,1)", 1e-8) && near("solve(x^2-2,1)", 1.4142135623730951, 1e-14) && near("solve(cos(x)-x,0)", 0.73908513321516064, 1e-14));
    CHECK(near("solve(x-1E8,1)", 1e8) && near("solve(x^2=3,5,0,9)", 1.7320508075688772, 1e-13));
    // lo stesso nel SOLVER di EQUATION (prima 999999.948, 0.99996 e 2.4E-7)
    Workspace w;
    w.memory.store('X', 1);
    const auto solver = [&](const char* e) { return eq::solveFor(e, 'X', -1e10, 1e10, w.evalContext()).value; };
    CHECK_NEAR(solver("1/x=1E-6"), 1e6, 1e-3);
    CHECK(solver("(x-3)^3=0") == 3 && solver("x^2=0") == 0);
    CHECK_NEAR(solver("x=1E-8"), 1e-8, 1e-20);
}

// ---------------------------------------------------------------- R-26: POLY con radici piccole o vicine
// Riferimenti: mpmath.polyroots con 400 cifre.
void smallRoots() {
    auto roots = [](std::vector<const char*> coefficients) {
        Workspace w;
        std::vector<eq::Number> c;
        for (const char* t : coefficients) c.push_back(eq::evaluateNumber(t, w.evalContext()));
        return eq::solvePolynomial(c);
    };
    const auto two = roots({"6", "-0.00000005", "-0.0000000000000002"});               // prima 4.17E-9 doppia
    CHECK(two.size() == 2 && two[0].multiplicity == 1);
    if (two.size() == 2) { CHECK_NEAR(two[0].value.value.real() * 1e8, 1.12866697877646, 1e-9); CHECK_NEAR(two[1].value.value.real() * 1e9, -2.95333645443128, 1e-9); }
    const auto wide = roots({"1", "-80000.0005", "1500000040.00000004", "-750000.0032", "60"});   // 50000, 30000, 0.0004, 0.0001
    CHECK(wide.size() == 4);
    if (wide.size() == 4) { CHECK_NEAR(wide[2].value.value.real() * 1e4, 4.0, 1e-7); CHECK_NEAR(wide[3].value.value.real() * 1e4, 1.0, 1e-7); }
    // radici vere doppie e triple: ancora riconosciute, con tutte le cifre
    const auto triple = roots({"-1", "-73/6", "-419/12", "2693/24", "18697/24", "15827/12", "1715/3"});
    CHECK(triple.size() == 4 && triple[2].multiplicity == 3 && std::abs(triple[2].value.value.real() + 3.5) < 1e-12);
    const auto irrational = roots({"1", "-2*sqrt(2)", "2"});
    CHECK(irrational.size() == 1 && irrational[0].multiplicity == 2);
    CHECK(roots({"sqrt(2)", "-2.0001*sqrt(2)", "1.0001*sqrt(2)"}).size() == 2);          // 1 e 1.0001
}

// ---------------------------------------------------------------- R-27: regressioni con gli anni come X
// Riferimento: minimi quadrati con mpmath a 60 cifre.
void yearRegressions() {
    std::vector<double> x, y = {7.2, 7.18, 7.21, 7.20, 7.16, 7.21, 7.17, 7.13, 7.23, 7.17, 7.25, 7.255};
    for (int i = 0; i < 12; ++i) x.push_back(2000 + i);
    const struct { stats::RegType type; double a, b, r2; } reference[] = {
        {stats::RegType::Quad, 0.00178196803197, -7.14406468531, 0.3875765674},
        {stats::RegType::Cubic, 0.000329577829578, -1.98112304362, 0.4702258646},
        {stats::RegType::Quart, -2.20352564103e-5, 0.177096404753, 0.4732284047}};
    for (const auto& q : reference) {
        const auto r = stats::regress(q.type, x, y);
        CHECK_NEAR(r.coef[0] / q.a, 1, 1e-9); CHECK_NEAR(r.coef[1] / q.b, 1, 1e-9); CHECK_NEAR(r.r2, q.r2, 1e-9);
    }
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
// R-31: la fine di un messaggio lungo si deve vedere (finestra d'errore e avviso).
std::vector<std::uint16_t> pixelsOf(const std::function<void(gfx::Canvas&)>& draw) {
    std::vector<std::uint16_t> px(static_cast<std::size_t>(ui::ScreenW) * ui::ScreenH, 0xFFFF);
    gfx::Canvas c(px.data(), ui::ScreenW, ui::ScreenH);
    draw(c);
    return px;
}
void longMessages() {
    const std::string head = "selezionare un punto e un segmento, una retta, una circonferenza, un arco, una funzione o una ";
    const auto box = [&](const std::string& d) { return pixelsOf([&](gfx::Canvas& c) { ui::errorBox(c, "Argument ERROR", d.c_str()); }); };
    CHECK(box(head + "conica") != box(head + "curva"));
    CHECK(box("breve") == box("breve") && box("breve") != box("brevi"));
    const std::string note = "Copiato (Ctrl+V per incollare, risultato in Ans) ";
    const auto toast = [&](const std::string& d) { return pixelsOf([&](gfx::Canvas& c) { ui::toast(c, d.c_str()); }); };
    CHECK(toast(note + "ora si'") != toast(note + "ora no"));
    // senza spazi, e più lungo di due righe: niente fuori dai margini
    const auto wide = toast(std::string(300, 'x'));
    bool margins = true;
    for (std::size_t y = 0; y < static_cast<std::size_t>(ui::ScreenH); ++y) margins = margins && wide[y * ui::ScreenW] == 0xFFFF && wide[(y + 1) * ui::ScreenW - 1] == 0xFFFF;
    CHECK(margins);
}
// R-31: un errore di sintassi ha il suo titolo anche in Graph (prima: solo «ERROR»).
void syntaxTitle() {
    Rig r;
    r.fw.apps().open(app::AppId::Graph); r.settle();
    r.type("2+?");                                      // carattere che l'editor non accetta
    CHECK(r.error() && r.errorTitle() == "Syntax ERROR");
    r.closeError(); r.key(pckey::Esc);
    r.enter("2+*3");                                     // espressione che non si legge
    CHECK(r.error() && r.errorTitle() == "Syntax ERROR");
}
#if FXAI_MODE_CONICGRAPHS
// R-34: intercette di una curva tangente all'asse o che passa per l'origine.
void conicIntercepts() {
    const auto solve = [](conic::Model m, std::initializer_list<std::pair<char, double>> v, conic::Solve what) {
        conic::State s;
        conic::select(s, m);
        for (const auto& [k, x] : v) s.set(k, x);
        std::vector<double> z;
        for (const auto& i : conic::solve(s, 1, what).items) z.push_back(what == conic::Solve::XIntercept ? i.x : i.y);
        return z;
    };
    using conic::Model; using conic::Solve;
    using Z = std::vector<double>;
    CHECK(solve(Model::L5, {{'A', 14.551}}, Solve::YIntercept) == Z{0});                       // r = 2A cos θ: tangente all'asse Y in 0
    CHECK(solve(Model::L5, {{'A', 14.551}}, Solve::XIntercept) == (Z{0, 29.102}));
    CHECK(solve(Model::L6, {{'A', -16.075}}, Solve::XIntercept) == Z{0});
    CHECK(solve(Model::P3, {{'H', -1000}, {'K', -0.81195}, {'R', 1000}}, Solve::YIntercept) == Z{-0.81195});
    CHECK(solve(Model::R4, {{'A', 1}, {'B', -2.2}, {'C', 1.21}}, Solve::XIntercept).size() == 1);
    CHECK(solve(Model::R4, {{'A', 1}, {'B', -2.000001}, {'C', 1.000001}}, Solve::XIntercept).size() == 2);   // 1 e 1.000001
    CHECK(solve(Model::R1, {{'A', 1}, {'K', 2}, {'H', -4}}, Solve::XIntercept) == Z{0});         // x = (y-2)² - 4
}
#endif

#if !defined(__SANITIZE_ADDRESS__) && !defined(__SANITIZE_THREAD__)
// Pila usata da una funzione: si esegue su una pila dipinta e si guarda fin dove e' arrivata.
std::size_t stackOf(const std::function<void()>& f) {
    constexpr std::size_t Bytes = 1u << 20;
    std::unique_ptr<unsigned char, void (*)(void*)> stack(static_cast<unsigned char*>(std::aligned_alloc(4096, Bytes)), std::free);
    std::memset(stack.get(), 0xA5, Bytes);
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstack(&attr, stack.get(), Bytes);
    pthread_t thread;
    pthread_create(&thread, &attr, [](void* p) -> void* { (*static_cast<const std::function<void()>*>(p))(); return nullptr; }, const_cast<std::function<void()>*>(&f));
    pthread_join(thread, nullptr);
    pthread_attr_destroy(&attr);
    std::size_t free = 0;
    while (free < Bytes && stack.get()[free] == 0xA5) ++free;
    return Bytes - free;
}
// R-45: 32 livelli di parentesi sono ammessi, ma nella v1.35.0 ognuno chiedeva circa 1,1 KB di pila sulla
// scheda (1,6 KB sul PC): 35 KB, piu' dei 32 KB che ci sono. Ora circa 450 B (800 sul PC).
void nestedParentheses() {
    const std::size_t allowed = sizeof(void*) == 8 ? 1000 : 600;
    for (const char* open : {"(", "(1+", "sin(", "abs(", "{", "\xE2\x88\x9A("}) {
        const auto level = [&](int n) {
            std::string text;
            for (int i = 0; i < n; ++i) text += open;
            text += "1" + std::string(static_cast<std::size_t>(n), *open == '{' ? '}' : ')');
            return stackOf([&] { CHECK(fx::parseExpression(text) != nullptr); });
        };
        const std::size_t one = level(1), many = level(31);
        CHECK(many > one && (many - one) / 30 < allowed);
    }
    CHECK_THROWS_AS(fx::parseExpression(std::string(33, '(') + "1" + std::string(33, ')')), fx::MathError);
}
#if FXAI_MODE_PROGRAM
// R-46: un programma si compilava sulla pila principale (32 KB sulla scheda), e ogni termine di una somma
// ne chiedeva 2 KB, ogni pezzo di un testo 5. Ora la compilazione ha una pila sua.
void compileStack() {
    using namespace fx::prog;
    std::string sum = "1", text = "\"\"";
    for (int i = 0; i < 40; ++i) { sum += "+a"; text += "+a+\"b\""; }
    const std::string c = "int main(void){int a=1;int s=" + sum + ";return s==41?0:1;}";
    const std::string java = "public class Main{public static void main(String[] z){int a=1;String s=" + text + ";System.out.println(s);}}";
    CHECK(stackOf([&] { CHECK(compile(c, Dialect::C) != nullptr); }) < 40 * 1024);
    CHECK(stackOf([&] { CHECK(compile(java, Dialect::Java) != nullptr); }) < 40 * 1024);
}
#endif
#endif
#if FXAI_MODE_PROGRAM
std::string runProgram(const std::string& source, fx::prog::Dialect d) {
    using namespace fx::prog;
    fx::Workspace ws;
    WorkspaceHost host(ws);
    try {
        Machine m(compile(source, d), host, limitsForCells(200000));
        m.runToEnd(20000000);
    } catch (const std::exception& e) { return e.what(); }
    return "ok";
}
// R-46: il testo, l'hash e il confronto di liste dentro liste scendono nella pila del programma; prima di
// finirla ora danno un errore. Fino alla v1.35.0 il programma cadeva (sulla scheda bastavano 70 livelli).
void nestedValues() {
    const std::string head = "import java.util.*;\npublic class Main{public static void main(String[] z){List<Object> a=new ArrayList<>();"
                             "for(int i=0;i<LEVELS;i++){List<Object> b=new ArrayList<>();b.add(a);a=b;}";
    const auto run = [&](const char* levels, const char* tail) {
        std::string s = head + tail + "}}";
        s.replace(s.find("LEVELS"), 6, levels);
        return runProgram(s, fx::prog::Dialect::Java);
    };
    const char* const text = "System.out.println(a.toString().length());";
    CHECK(run("20", text) == "ok");
    CHECK(run("3000", text).rfind("Nesting ERROR", 0) == 0);
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
    CHECK(run("500", "System.out.println(a.hashCode());") == "ok");         // con i sanitizer ogni livello occupa circa il triplo
#else
    CHECK(run("3000", "System.out.println(a.hashCode());") == "ok");
#endif
}
// R-47: in un ramo spento di C# ogni direttiva costava un livello di pila (80 000 righe «#x»: il programma cadeva),
// e un #error in un ramo spento fermava la compilazione. Uscita di mcs per il secondo caso: compila.
void inactiveBranch() {
    std::string s = "#if NO\n";
    for (int i = 0; i < 80000; ++i) s += "#x\n";
    s += "#endif\nclass P{static void Main(){}}";
    CHECK(runProgram(s, fx::prog::Dialect::CSharp) == "ok");
    CHECK(runProgram("#if NO\n#error mai\n#endif\nclass P{static void Main(){}}", fx::prog::Dialect::CSharp) == "ok");
    CHECK(runProgram("#error sempre\nclass P{static void Main(){}}", fx::prog::Dialect::CSharp).find("sempre") != std::string::npos);
    CHECK(runProgram("#if " + std::string(200000, '(') + "\n#endif\nclass P{static void Main(){}}", fx::prog::Dialect::CSharp) != "ok");
}
// R-48: cartelle piu' profonde di 32 livelli, fatte sul PC: un errore, non la pila finita.
void deepFolders() {
    fx::files::RamFileSystem disk(4u << 20);
    std::string path = "PICOCALC/CODE/C/A";
    CHECK(disk.makeDirs(path + "/x/y") == fx::files::Status::Ok);
    CHECK(fx::libs::removeTree(disk, path) == fx::files::Status::Ok);
    for (int i = 0; i < 60; ++i) path += "/a";
    CHECK(disk.makeDirs(path) == fx::files::Status::Ok);
    CHECK(fx::libs::removeTree(disk, "PICOCALC/CODE/C/A") == fx::files::Status::InvalidName);
}
#endif
} // namespace

// Il valore di un testo, e di cio' che l'editor scrive per gli stessi tasti ("[" e "]": entra ed esce da una potenza).
struct Typed {
    fx::Workspace ws;
    Typed() {
        ws.memory.store('X', 2); ws.memory.store('A', 7); ws.memory.store('B', 10); ws.memory.store('E', 100); ws.memory.store('H', 4);
        ws.setList(0, {1, 2, 3});
        fx::CalcValue m = fx::CalcValue::matrix(2, 2);
        m.re = {1, 2, 3, 5};
        ws.storeMatrix(0, m); ws.storeMatrix(1, m);
    }
    double value(const std::string& text) const {
        const auto ec = ws.evalContext();
        const fx::CalcValue v = fx::evaluateAny(*fx::parseExpression(text), ec);
        return v.isScalar() ? v.scalar().real() : std::numeric_limits<double>::quiet_NaN();
    }
    static std::string keys(const std::string& typed) {
        fx::NaturalEditor ed;
        for (const char c : typed) {
            if (c == '[') ed.insertPower();
            else if (c == '/') ed.insertFraction();
            else if (c == ']') ed.handle({fx::NaturalKey::Right});
            else ed.insertText(std::string(1, c));
        }
        return ed.toExpression();
    }
    // stesso valore scrivendo, riaprendo, e in riga (Input/Output Line)
    bool same(const std::string& typed, double expected) const {
        const std::string text = keys(typed);
        fx::NaturalEditor again;
        again.setExpression(text);
        const std::string line = fx::NaturalEditor::toLinearText(text);
        bool ok = true;
        for (const std::string& t : {text, again.toExpression(), line})
            if (!(std::abs(value(t) - expected) <= 1e-9 * std::max(1.0, std::abs(expected)))) { std::printf("  %s -> %s = %.10g, non %.10g\n", typed.c_str(), t.c_str(), value(t), expected); ok = false; }
        return ok && again.toExpression() == text;
    }
};
// R-49: un numero attaccato a una funzione o a una lettera. log2, log10, ln2, ln10 e sqrt2 erano nomi: log25
// dava log₂5 = 2.32 e ln20 dava ln2·0 = 0; sin12.5 era un Syntax ERROR, ln1E3 dipendeva dalla variabile E.
// Valori: log 1.23 dall'esempio della guida 3.60 (2-16), gli altri dalla libreria C.
void attachedNumbers() {
    const Typed t;
    const struct { const char* text; double value; } cases[] = {
        {"log25", std::log10(25.0)}, {"log100", 2}, {"log2.5", std::log10(2.5)}, {"log10.5", std::log10(10.5)}, {"log1.23", 0.08990511144}, {"log2x", std::log10(4.0)},
        {"log1000+1", 4}, {"ln20", std::log(20.0)}, {"ln25", std::log(25.0)}, {"ln100", std::log(100.0)}, {"ln2.5", std::log(2.5)}, {"ln1E3", std::log(1000.0)},
        {"ln2E-1", std::log(0.2)}, {"sin12", std::sin(12.0)}, {"sin12.5", std::sin(12.5)}, {"2sin0.5", 2 * std::sin(0.5)}, {"sqrt2.25", 1.5}, {"sqrt25", 5},
        {"cos60.5+1", std::cos(60.5) + 1}, {"x2.5", 5}, {"x1E3", 2000}, {"A2.5B", 175}, {"pi2.5", 2.5 * std::acos(-1.0)}, {"atan2", std::atan(2.0)}, {"Alog2", 7 * std::log10(2.0)},
        // i nomi con le cifre davanti a una parentesi restano quelli
        {"log2(8)", 3}, {"log10(1000)", 3}, {"xlog2(8)", 6}, {"root3(8)", 2}, {"log(2,8)", 3}, {"ln2", std::log(2.0)}, {"sqrt2", std::sqrt(2.0)}, {"ln10", std::log(10.0)}};
    for (const auto& c : cases) {
        const double v = t.value(c.text);
        if (!(std::abs(v - c.value) <= 1e-9 * std::max(1.0, std::abs(c.value)))) std::printf("  %s = %.10g, non %.10g\n", c.text, v, c.value);
        CHECK(std::abs(v - c.value) <= 1e-9 * std::max(1.0, std::abs(c.value)));
    }
    CHECK_THROWS_AS(t.value("sin1.5.5"), fx::SyntaxError);
#if FXAI_MODE_SPREADSHEET
    // Nel foglio era peggio: ogni cifra da sola. =sin12 dava sin(1·2), =2sin30 dava 0.
    fx::sheet::Sheet s;
    const auto ec = t.ws.evalContext();
    const auto cell = [&](const char* f) {
        fx::sheet::enter(s, fx::sheet::Ref{4, 4}, f, ec);
        fx::sheet::recalculate(s, ec);
        return s.cell(fx::sheet::Ref{4, 4})->value;
    };
    fx::sheet::enter(s, fx::sheet::Ref{1, 1}, "3", ec);           // B1
    CHECK(std::abs(cell("=sin12") - std::sin(12.0)) < 1e-12 && std::abs(cell("=2sin30") - 2 * std::sin(30.0)) < 1e-12);
    CHECK(std::abs(cell("=ln1.5") - std::log(1.5)) < 1e-12 && std::abs(cell("=log25") - std::log10(25.0)) < 1e-12);
    CHECK(std::abs(cell("=sin30B1") - std::sin(90.0)) < 1e-12);
    // una cella dopo Mat A o List 1: era la variabile B per 1
    CHECK(cell("=det(MatAB1)") == -9 && cell("=Sum(List1B1)") == 18);
    for (const char* text : {"J4N1fx9MathErcell_z2", "1o4Mat3cell_y99", "a130Matxq1cell_t60Ma"}) {       // trovati da fuzz_sheet
        try {
            const std::string rel = fx::sheet::toRelative(text, fx::sheet::Ref{3, 7});
            CHECK(fx::sheet::toRelative(fx::sheet::fromRelative(rel, fx::sheet::Ref{3, 7}), fx::sheet::Ref{3, 7}) == rel);
        } catch (const fx::SyntaxError&) { CHECK(true); }
    }
#endif
}
// R-50: parole attaccate a una lettera. L'editor toglie gli spazi: A Int÷ 2 era un Syntax ERROR, Mat A Mat B
// il prodotto di Mat A per le variabili M, A, T, B, e A sin(0.5) l'arcoseno.
void attachedWords() {
    const Typed t;
    CHECK(t.value("AInt\xC3\xB7" "2") == 3 && t.value("ABInt\xC3\xB7" "3") == 23);
    CHECK(std::abs(t.value("det(MatAMatB)") - 1) < 1e-12 && std::abs(t.value("det(AMatB)") + 49) < 1e-9);
    CHECK(std::abs(t.value("Asin(.5)") - 7 * std::sin(0.5)) < 1e-12 && std::abs(t.value("Acos(.5)") - 7 * std::cos(0.5)) < 1e-12);
    CHECK(std::abs(t.value("asin(.5)") - std::asin(0.5)) < 1e-12 && std::abs(t.value("ASIN(.5)") - std::asin(0.5)) < 1e-12);
    CHECK(std::abs(t.value("cosH+1") - std::cos(4.0) - 1) < 1e-12 && std::abs(t.value("cosh1") - std::cosh(1.0)) < 1e-12);
    CHECK(t.same("Asin(.5)", 7 * std::sin(0.5)));
    fx::NaturalEditor tan;                                        // "eta" non resta un nome greco dentro e·tan
    tan.insertText("etan(1)");
    bool whole = false;
    const fx::ast::NodePtr tree = tan.copyTree();
    for (const auto& c : tree->children) whole = whole || c->text == "tan";
    CHECK(whole);
    fx::NaturalEditor list;                                       // "tAn" dentro List Ans non e' una tangente
    list.setExpression("List");                                    // un token solo, come dal menu
    list.insertText("Ans");
    CHECK(list.copyTree()->children.size() == 2);
}
// R-51: lo schermo mostrava una cosa e se ne calcolava un'altra. x(x+1)² era (x(x+1))²; ln3² era (ln 3)²;
// 2E3² era 2·E·3². Priorita' della guida 3.60, 2-3: potenza, poi funzioni, poi prodotto davanti a una parentesi.
void typedPowers() {
    const Typed t;
    CHECK(t.same("x(x+1)[2]", 18) && t.same("A(x-1)[2]", 7) && t.same("2x(x+1)[2]", 36) && t.same("B(3)[2]", 90));
    CHECK(t.same("ln3[2]", std::log(9.0)) && t.same("cos2[2]", std::cos(4.0)) && t.same("sinx[2]", std::sin(4.0)) && t.same("2ln3[2]+1", 2 * std::log(9.0) + 1));
    CHECK(t.same("sin(x)[2]", std::sin(2.0) * std::sin(2.0)) && t.same("3sin(x)[2]", 3 * std::sin(2.0) * std::sin(2.0)));
    CHECK(t.same("2E3[2]", 4e6) && t.same("2E-3[2]", 4e-6) && t.same("3![2]", 36) && t.same("3[2]!", 362880));
    CHECK(t.same("x[2]3", 12) && t.same("x[2]3x", 24) && t.same("x[1.5x]", 8) && t.same("x[xx]A", 112) && t.same("x[2]sin(x)", 4 * std::sin(2.0)));
    CHECK(t.same("sin1/2]x", std::sin(1.0)) && t.same("ln1/2]", std::log(0.5)) && t.same("6/2]!", 6));
    CHECK(std::abs(t.value("sin2(3)") - 3 * std::sin(2.0)) < 1e-12 && std::abs(t.value("sinx(x+1)") - 3 * std::sin(2.0)) < 1e-12);
    CHECK(std::abs(t.value("sin2(x)^(2)") - std::sin(8.0)) < 1e-12 && std::abs(t.value("sin2((1)/(2))x") - std::sin(2.0)) < 1e-12);      // parentesi dell'editor
    {   // righe lunghe: nessuna ricorsione per segno o radice
        fx::NaturalEditor ed;
        ed.setExpression("3" + std::string(400, '!') + "^2");
        ed.setExpression([] { std::string s = "x^"; for (int i = 0; i < 300; ++i) s += "\xE2\x88\x9A"; return s + "2"; }());
        CHECK(ed.toExpression().size() > 900);
    }
    // testi in riga riaperti in Math: l'esponente finisce dove lo finisce il parser
    const struct { const char* line; const char* math; } lines[] = {{"x^2sin(x)", "(x)^(2)sin(x)"}, {"x^2y", "(x)^(2)y"}, {"x^sin(x)", "(x)^(sin(x))"}, {"x^-2y", "(x)^(-2)y"},
                                                                   {"x^2!", "(x)^(2!)"}, {"x^2E3x", "(x)^(2E3)x"}, {"x^ln25", "(x)^(ln25)"}, {"ln3^2", "ln+(3)^(2)"}, {"\xCF\x80^2", "(\xCF\x80)^(2)"}};
    for (const auto& c : lines) {
        fx::NaturalEditor ed;
        ed.setExpression(c.line);
        CHECK_EQ_STR(ed.toExpression(), c.math);
    }
}

int main() {
    board::init();
#if !defined(__SANITIZE_ADDRESS__) && !defined(__SANITIZE_THREAD__)
    nestedParentheses();
#if FXAI_MODE_PROGRAM
    compileStack();
#endif
#endif
#if FXAI_MODE_PROGRAM
    nestedValues();
    inactiveBranch();
    deepFolders();
#endif
    attachedNumbers();
    attachedWords();
    typedPowers();
    unreadableRecord();
    breakStopsCalculation();
    solverTimeOut();
    errorPosition();
    complexAndTrig();
    calculus();
    smallRoots();
    yearRegressions();
    longMessages();
    syntaxTitle();
#if FXAI_MODE_CONICGRAPHS
    conicIntercepts();
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    oldStrips();
#endif
    return testutil::finish("fixes_v1360_test");
}
