#pragma once
// Espressioni regolari dei metodi di String di Java (v1.21.0): split,
// replaceAll, replaceFirst, matches. Motore proprio a ritorno indietro con la
// pila esplicita (nessuna ricorsione per carattere: la pila della coroutine
// sul dispositivo e' di 48 KB) e un limite di passi. Sintassi:
// docs/reports/ANALISI_FONTI_v1.21.0.md §5.2.
#include "program_vm.hpp"
#include <string>
#include <vector>

namespace fx::prog::rx {

struct Program;
// Compila `pattern`; errore: PatternSyntaxException del programma.
std::shared_ptr<Program> compile(Vm& vm, const std::u16string& pattern);
// Cerca da `from`: true con [start, end) e i gruppi (inizio, fine; -1 se non presi).
bool find(Vm& vm, const Program& p, const std::u16string& s, std::size_t from, std::vector<int>& groups);
bool fullMatch(Vm& vm, const Program& p, const std::u16string& s, std::vector<int>& groups);
int groupCount(const Program& p);

// Servizi dei metodi di String.
bool matches(Vm& vm, const std::u16string& pattern, const std::u16string& s);
std::u16string replace(Vm& vm, const std::u16string& s, const std::u16string& pattern, const std::u16string& replacement, bool all);
std::vector<std::u16string> split(Vm& vm, const std::u16string& s, const std::u16string& pattern, int limit);

} // namespace fx::prog::rx
