#pragma once
// CATALOG e aiuto del CAS (v1.34.0, CA-60): ogni comando con la sintassi, che cosa fa e un
// esempio. cas_b_test esegue tutti gli esempi e controlla che ogni comando abbia la sua voce.
#include <cstddef>

namespace fx::cas {
struct HelpItem {
    const char* name;         // comando
    const char* group;        // ALGEB, CALC, SOLVE, STUDY, MAT, CPLX
    const char* syntax;
    const char* text;         // che cosa fa
    const char* example;
    const char* result;       // testo canonico, o il messaggio ("" = passaggi o studio)
};
const HelpItem* helpItems(std::size_t& count) noexcept;      // in ordine alfabetico
const HelpItem* helpFor(const char* name) noexcept;          // nullptr: nessuna voce
std::size_t commandCount() noexcept;                         // comandi del parser
const char* commandName(std::size_t i) noexcept;
} // namespace fx::cas
