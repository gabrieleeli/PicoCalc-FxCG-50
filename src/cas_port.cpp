// L'unico sorgente che include Giac (vedi cas_port.hpp): contesto, impostazioni, un comando
// per volta come testo, e cio' che la porta Numworks di Giac chiede alla calcolatrice
// (schermo, tastiera, tartaruga: finti, qui serve solo il motore).
//
// Si compila con le opzioni di Giac e finisce nel suo oggetto (cmake/fxai_giac.cmake):
// new, malloc e le variabili globali di questo file sono quelli dell'arena.
#include "cas_port.hpp"
#include <cstring>
#include <string>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#include "giacPCH.h"
#include "gen.h"
#include "prog.h"
#include "global.h"
#include "usual.h"
#include "vecteur.h"
#include "gausspol.h"
#include "cocoa.h"
#include "kdisplay.h"
#undef printf
#pragma GCC diagnostic pop

// Le funzioni di std::string vengono istanziate qui: con quelle di libstdc++ i testi di Giac
// nascerebbero fuori dall'arena e non tornerebbero alla chiusura.
template class std::basic_string<char>;

namespace {
giac::context* g_context = nullptr;

void apply(const fx::cas::port::Settings& s) {
    using Angle = fx::cas::port::Settings::Angle;
    giac::context* c = g_context;
    giac::angle_mode(s.angle == Angle::Radian ? 0 : s.angle == Angle::Degree ? 1 : 2, c);
    giac::complex_mode(s.complexNumbers, c);
    giac::complex_variables(!s.realVariables, c);
    giac::approx_mode(false, c);
    giac::all_trig_sol(true, c);          // tutte le soluzioni goniometriche
    giac::withsqrt(s.squareRoots, c);
    giac::python_compat(0, c);            // ^ e' la potenza
    giac::xcas_mode(0, c);
    giac::i_sqrt_minus1(1, c);
    giac::proba_epsilon(c) = 0;           // niente algoritmi solo probabili
    giac::eval_level(c) = 5;
    giac::FACTORIAL_SIZE_LIMIT = 3000;
    giac::MAX_PRINTABLE_ZINT = 2048;      // cifre: oltre, Memory ERROR (fxai_cas_too_big)
}
} // namespace

namespace fx::cas::port::detail {

bool engineOpen() noexcept {
    try {
        // Numeri enormi: moltiplicarli e scriverli in decimale e' un lavoro quadratico dentro
        // LibTomMath, che non chiede mai se fermarsi. I limiti di Giac per un computer (80 milioni
        // di bit, un milione di cifre messe sulla pila) qui sarebbero un blocco di minuti.
        giac::MPZ_MAXLOG2 = 86000;
        giac::powlog2float = 86000;
        giac::MAX_PRINTABLE_ZINT = 4000;                  // sulla pila: meno di StackReserve (cas.hpp)
        g_context = new giac::context;
        apply(Settings{});
        return true;
    } catch (...) { return false; }
}

void engineClose() noexcept { g_context = nullptr; }

bool engineEval(const char* command, const Settings& settings, Sink sink, void* user) noexcept {
    try {
        apply(settings);
        on_key_enabled = 1;
        giac::ctrl_c = giac::interrupted = giac::kbd_interrupted = false;
        giac::gen g(std::string(command), g_context);
        // Un errore di scrittura non lancia: Giac lo segna nel contesto e da' un risultato vuoto.
        if (giac::first_error_line(g_context) > 0) {
            static const char message[] = "syntax";
            sink(user, message, sizeof message - 1);
            return false;
        }
        g = giac::eval(g, 1, g_context);
        const std::string text = g.print(g_context);
        sink(user, text.data(), text.size());
        return true;
    } catch (const StopError&) {
        return false;
    } catch (const std::bad_alloc&) {
        try { stop(Stop::Memory); } catch (...) {}
        return false;
    } catch (const std::exception& e) {
        sink(user, e.what(), std::strlen(e.what()));
        return false;
    } catch (...) {
        sink(user, "errore", 6);
        return false;
    }
}

} // namespace fx::cas::port::detail

bool on_key_pressed() {
    fx::cas::port::detail::poll();        // lancia se bisogna fermarsi
    return false;
}

void fxai_cas_bad_access() { fx::cas::port::detail::stop(fx::cas::port::Stop::Failure); }
void fxai_cas_too_big() { fx::cas::port::detail::stop(fx::cas::port::Stop::TooBig); }

// ---------------------------------------------------------------- la calcolatrice finta
// La porta Numworks/KhiCAS di Giac chiede uno schermo, una tastiera, file e una tartaruga:
// nessun comando della nostra tabella (cas.cpp) ci arriva, servono solo al collegamento.
const char* gettext(const char* s) { return s; }
int read_nand(...) { return 0; }
bool warn_nr = false;
short int nspirelua = 0;
int lang = 1;
int on_key_enabled = 1;
int select_item(const char**, const char*, bool) { return -1; }
extern "C" {
int alloc_mp_div(mp_int* a, mp_int* b, mp_int* q, mp_int* r, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*) { return mp_div(a, b, q, r); }
short exam_mode = 0, nspire_exam_mode = 0;
unsigned _heap_size = 0;
int inexammode() { return 0; }
void GetKey(int* key) { *key = 0; }
int getkey(int) { return 0; }
void disable_back_interrupt() {}
void enable_back_interrupt() {}
int file_exists(const char*) { return 0; }
const char* read_file(const char*) { return nullptr; }
const char* extapp_fileRead(const char*, size_t*, int) { return nullptr; }
bool extapp_erasesector(void*) { return false; }
bool extapp_writememory(unsigned char*, const unsigned char*, size_t) { return false; }
void numworks_set_pixel(int, int, int) {}
int numworks_get_pixel(int, int) { return 0; }
void numworks_fill_rect(int, int, int, int, int) {}
int numworks_draw_string(int, int, int, int, const char*, int) { return 0; }
int numworks_draw_string_small(int, int, int, int, const char*, int) { return 0; }
void numworks_hide_graph() {}
void numworks_wait_1ms(int) {}
void fxcas_sync_screen() __asm__("sync_screen");   // nelle intestazioni e' inline solo in parte
void fxcas_sync_screen() {}
double millis() { return 0; }             // nessuna scadenza dentro Giac: il tempo lo misura cas.cpp
}

namespace xcas {
int dconsole_mode = 0;
void dConsolePut(const char*) {}
int displaylogo() { return 0; }
int Console_Disp(int, const giac::context*) { return 0; }
int displaygraph(const giac::gen&, const giac::gen&, const giac::context*) { return 0; }
void save_session(const giac::context*, int) {}
char* Console_GetLine(const giac::context*) { return nullptr; }
int Console_NewLine(int, int) { return 0; }
giac::gen eqw(const giac::gen& g, bool, const giac::context*) { return g; }
int run(const char*, int, const giac::context*) { return 0; }
bool textedit(char*, int, bool, const giac::context*, const char*) { return false; }
} // namespace xcas

namespace giac {
const char* giac_aide_location = "";
logo_turtle* turtleptr = nullptr;
logo_turtle& turtle() { static logo_turtle t; return t; }
gen select_var(const context*) { return undef; }
int showCatalog(char*, int, int, const context*) { return 0; }
gen turtle_state(const context*) { return undef; }
int inputline(const char*, const char*, std::string&, bool, int, const context*) { return 0; }
gen _efface_logo(const gen&, const context*) { return undef; }
gen _tourne_droite(const gen&, const context*) { return undef; }
gen _tourne_gauche(const gen&, const context*) { return undef; }
gen _rond(const gen&, const context*) { return undef; }
gen _ecris(const gen&, const context*) { return undef; }
gen _position(const gen&, const context*) { return undef; }
bool pari_galoisconj(const gen&, vecteur&, const context*) { return false; }
longlong memory_usage() { return 0; }     // CoCoA non c'e': le basi di Groebner usano quelle di Giac
bool f5(vectpoly&, const gen&) { return false; }
bool cocoa_gbasis(vectpoly&, const gen&) { return false; }
bool cocoa_greduce(const vectpoly&, const vectpoly&, const gen&, vectpoly&) { return false; }

// Funzioni tolte (tartaruga, foglio, pari, MathML, quaternioni): la tabella dei nomi di Giac
// le cita ancora.
namespace { alignas(16) const unsigned long long kNoFunction[8] = {}; }
#define FXAI_NO_FUNCTIONS(X) \
    X(forward) X(heading) X(towards) X(backward) X(pencolor) X(position) X(hideturtle) X(showturtle) \
    X(clearscreen) X(leve_crayon) X(pari_unlock) X(pas_de_cote) X(cache_tortue) X(turtle_stack) \
    X(baisse_crayon) X(current_sheet) X(disque_centre) X(montre_tortue) X(tourne_droite) X(tourne_gauche) \
    X(dessine_tortue) X(triangle_plein) X(polygone_rempli) X(rectangle_plein) X(fin_enregistrement) \
    X(debut_enregistrement) X(cap) X(jump) X(pari) X(rond) X(skip) X(vers) X(ecris) X(penup) X(saute) \
    X(signe) X(speed) X(avance) X(crayon) X(disque) X(efface) X(recule) X(repete) X(mathml) X(quaternion) \
    X(spread2mathml)
#define FXAI_NO_FUNCTION(name) \
    extern const unary_function_ptr* const at_##name; \
    const unary_function_ptr* const at_##name = reinterpret_cast<const unary_function_ptr*>(kNoFunction);
FXAI_NO_FUNCTIONS(FXAI_NO_FUNCTION)
} // namespace giac
