#pragma once
// Testi in due lingue (v1.31.0, solo Pimoroni Pico Plus 2 W; manuale 12-3, D-5). Il testo
// italiano del codice e' la chiave: in italiano le funzioni lo restituiscono com'e' (nessun
// pixel cambia), in inglese danno la voce della tabella. Coperti: Memory, System, Link,
// Examination, le conferme, i messaggi dei file e le finestre comuni. Un testo senza
// traduzione resta in italiano.
#include "system_state.hpp"
#include <cstddef>
#include <string>

namespace fx::lang {
void set(sys::Language message, sys::Language menu) noexcept;
sys::Language message() noexcept;
sys::Language menu() noexcept;
const char* languageName(sys::Language l) noexcept;           // "Italiano", "English"

const char* tr(const char* italian) noexcept;                 // messaggi, conferme, errori
const char* trm(const char* italian) noexcept;                // menu: titoli e voci degli elenchi
// Con un valore al posto di «%s»: trf("Eliminare %s?", nome).
std::string trf(const char* italian, const std::string& value);
// Testo gia' composto da un'altra modalita': la voce uguale, altrimenti l'inizio piu' lungo in
// tabella («Eliminare » + nome). Usato dalle finestre comuni.
std::string trText(const std::string& italian);

struct Pair { const char* it; const char* en; };
const Pair* table(std::size_t& count) noexcept;               // in ordine di testo italiano (test)
} // namespace fx::lang
