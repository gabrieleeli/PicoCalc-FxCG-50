#pragma once
// Stato della modalita' CAS (v1.33.0, solo Pimoroni Pico Plus 2 W): cronologia, definizioni e
// opzioni, come testo canonico. Sta nel Workspace (sezione 0x0118 del record), nella voce
// «CAS» di MEMORY e nei file .pccas. Nessun oggetto di Giac, nessun include pesante.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fx::cas {

enum class AngleUnit : std::uint8_t { Radian, Degree, Gradian };

struct Options {
    AngleUnit angle{AngleUnit::Radian};    // SET UP comune
    bool complexNumbers{false};            // Complex Mode a+bi: risultati complessi ammessi
    bool realVariables{true};              // le lettere sono numeri reali
    bool showConstant{true};               // «+ C» dopo una primitiva
    bool operator==(const Options&) const = default;
};

// 3→a, x²−1→f(x): il valore e' gia' calcolato e non contiene altre definizioni.
struct Definition {
    std::string name;                      // una lettera (o theta)
    std::vector<std::string> parameters;   // vuoto: un valore; altrimenti una funzione
    std::string text;                      // testo canonico
    bool operator==(const Definition&) const = default;
};

struct Result {
    enum class State : std::uint8_t {
        Empty,                             // da calcolare
        Value,                             // text e' il risultato
        Message,                           // solo un messaggio: «L'integrale diverge»
        Refused,                           // «Nessuna forma chiusa trovata», «Risultato non verificato»: l'input resta
        Error,                             // Syntax ERROR, Memory ERROR…
        Ask,                               // piu' variabili: choices
        Broken                             // AC
    };
    State state{State::Empty};
    std::string text;                      // testo canonico esatto (si rilegge con parseStored)
    std::string approx;                    // valore decimale di un risultato senza variabili
    std::string message;
    std::vector<std::string> notes;        // «con x≠1», «scartata x=-2»
    std::vector<std::string> choices;
    bool decimal{false};                   // l'input aveva un decimale: si mostra prima approx (CA-07)
    bool primitive{false};                 // + C
    int position{-1}, length{0};           // dove, nel testo scritto
    Definition stored;                     // name non vuoto: → ha memorizzato questo
    bool operator==(const Result&) const = default;
};

// Cio' che un calcolo legge: non cambia mai durante il calcolo.
struct Memory {
    std::vector<Definition> definitions;
    std::string ans;                       // testo canonico dell'ultimo risultato ("" = nessuno)
    const Definition* find(const std::string& name) const noexcept;
    void store(const Definition& d);
    bool erase(const std::string& name);
    bool operator==(const Memory&) const = default;
};

// Una riga del foglio di lavoro.
struct Entry {
    std::string input;                     // come l'ha scritto l'utente (testo lineare)
    std::string variable;                  // scelta nella finestra «Variabile?»
    Result result;                         // Value, Message, Refused o Empty (da rifare con EXE)
    bool showApprox{false};                // S⇔D
    bool operator==(const Entry&) const = default;
};

struct State {
    std::vector<Entry> history;
    Memory memory;
    bool realVariables{true}, showConstant{true};
    std::string file;                      // ultimo .pccas aperto o salvato, senza estensione
    bool operator==(const State&) const = default;
};

constexpr std::size_t MaxEntries = 60, MaxDefinitions = 52;
constexpr std::size_t MaxEntryText = 12000;    // un risultato piu' lungo si salva da ricalcolare
constexpr std::size_t MaxSavedBytes = 96u * 1024u;   // oltre: si lasciano le righe piu' vecchie
constexpr std::uint16_t SectionVersion = 1;

void addEntry(State& s, Entry e);              // toglie le righe piu' vecchie oltre MaxEntries
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);   // falso: s non cambia
std::uint8_t sectionVersion() noexcept;

} // namespace fx::cas
