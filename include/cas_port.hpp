#pragma once
// Porta di Giac (v1.33.0, solo Pimoroni Pico Plus 2 W): la parte sotto a cas.hpp.
//
// Tre pezzi, tenuti separati di proposito:
//  * src/cas_port.cpp   include Giac e lo configura; e' nello stesso oggetto collegato di
//                       Giac (cmake/fxai_giac.cmake), con i simboli locali;
//  * src/cas_memory.cpp memoria di Giac: un'arena con un tetto, i controlli di AC e della
//                       pila, le variabili globali rimesse com'erano alla chiusura;
//  * src/cas.cpp        l'unico che chiama questa interfaccia (con i test della porta).
//
// Tutto passa come testo: nessun oggetto di Giac esce di qui. Un arresto (AC, memoria,
// pila, tempo, numero troppo grande) esce con un'eccezione dal punto in cui Giac chiede
// se deve fermarsi; dopo un arresto il motore va chiuso e riaperto (reset()), cosi' i
// pochi byte che Giac perde per strada tornano comunque.
#include <cstddef>
#include <cstdint>
#include <string>

namespace fx::cas::port {

enum class Stop : std::uint8_t { None, Break, Memory, Stack, Time, TooBig, Failure };   // Failure: errore interno di Giac

struct Config {
    std::size_t capBytes{0};     // tetto della memoria di Giac (0 = predefinito: 1 MB sulla scheda)
    std::size_t fastBytes{0};    // parte in SRAM per le allocazioni piccole (0 = predefinito)
};

struct Stats {
    std::size_t capacity{0};     // tetto
    std::size_t used{0};         // byte in uso adesso
    std::size_t peak{0};         // massimo dall'apertura (o da resetPeak)
    std::size_t fastBytes{0};    // byte dell'arena in SRAM
    std::uint32_t polls{0};      // richieste di arresto fatte da Giac dall'inizio del calcolo
};

// Impostazioni del contesto, applicate a ogni calcolo.
struct Settings {
    enum class Angle : std::uint8_t { Radian, Degree, Gradian };
    Angle angle{Angle::Radian};
    bool complexNumbers{false};  // risultati complessi ammessi
    bool realVariables{true};    // le lettere sono reali
    bool squareRoots{true};      // radici quadrate ammesse nelle scomposizioni (no: solo razionali)
};

struct Reply {
    bool ok{false};              // text e' il risultato; altrimenti e' il messaggio di Giac
    Stop stop{Stop::None};       // perche' il calcolo si e' fermato
    std::string text;
};

// Apre il motore: arena, variabili globali, costruttori, contesto. std::bad_alloc se manca
// la memoria (nulla resta allocato).
void open(const Config& config = Config{});
void close() noexcept;           // restituisce tutta la memoria
bool isOpen() noexcept;

// Domanda ricorrente di Giac: Stop::None per continuare. Qui la coroutine cede il controllo.
using Poll = Stop (*)(void* user);
void setPoll(Poll poll, void* user) noexcept;
// La stessa domanda si fa anche ogni `every` allocazioni (0 = predefinito): Giac ha cicli che
// non chiedono mai. I test la fanno a ogni allocazione, come se la memoria finisse proprio li'.
void setAllocationPoll(std::uint32_t every) noexcept;
// Indirizzo piu' basso che la pila puo' raggiungere (nullptr = nessun controllo).
void setStackLimit(const void* lowest) noexcept;

// Un comando di Giac. Non lancia, salvo std::bad_alloc per il testo del risultato.
Reply eval(const char* command, const Settings& settings);

Stats stats() noexcept;
void resetPeak() noexcept;
// Impronta delle variabili globali di Giac (test: chiuso e riaperto devono coincidere).
std::uint32_t globalsChecksum() noexcept;

// Tra cas_memory.cpp e cas_port.cpp.
namespace detail {
struct StopError {};             // l'eccezione degli arresti (non deriva da std::exception)
void begin() noexcept;           // nuovo calcolo: azzera l'arresto e i contatori
Stop pending() noexcept;
void poll();                     // lancia StopError se bisogna fermarsi
[[noreturn]] void stop(Stop why);
using Sink = void (*)(void* user, const char* text, std::size_t size);
bool engineOpen() noexcept;      // crea il contesto (dentro l'oggetto di Giac)
void engineClose() noexcept;
bool engineEval(const char* command, const Settings& settings, Sink sink, void* user) noexcept;
} // namespace detail

} // namespace fx::cas::port
