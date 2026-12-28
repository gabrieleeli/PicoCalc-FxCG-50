#pragma once
// Interno del nucleo di Spreadsheet (v1.29.0): codifica delle condizioni,
// condivisa tra il foglio (insiemi uguali una volta sola) e i file.
#include "spreadsheet.hpp"
#include <string>

namespace fx::sheet::detail {
std::string conditionBytes(const CondSet& s);
bool cleanText(const std::string& s, bool relative);              // UTF-8 senza caratteri di controllo
// Un valore che sta in un intero a 16 bit (non -0, che non c'e': i valori sono normalizzati).
inline bool shortInt(double v) noexcept { return v >= -ShortInt && v <= ShortInt && v == static_cast<double>(static_cast<int>(v)); }
} // namespace fx::sheet::detail
