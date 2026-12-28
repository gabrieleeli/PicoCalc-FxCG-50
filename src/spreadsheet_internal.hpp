#pragma once
// Interno del nucleo di Spreadsheet (v1.29.0): codifica delle condizioni,
// condivisa tra il foglio (insiemi uguali una volta sola) e i file.
#include "spreadsheet.hpp"
#include <string>

namespace fx::sheet::detail {
std::string conditionBytes(const CondSet& s);
} // namespace fx::sheet::detail
