#pragma once
// Modalita' e servizi compilati in questa build (v1.15.0, F1). Le definizioni
// FXAI_MODE_<NOME> e FXAI_SERVICE_<NOME> (0/1) arrivano da
// cmake/fxai_sources.cmake con il valore della scheda; un sorgente che le usa
// senza il build del progetto non compila, cosi' nessuna build puo' perdere
// una modalita' in silenzio.
#if !defined(FXAI_MODE_EACTIVITY) || !defined(FXAI_SERVICE_TYPEDFILES) || !defined(FXAI_SERVICE_INTERP)
#error "FXAI_MODE_* / FXAI_SERVICE_* non definite: compilare con cmake/fxai_sources.cmake"
#endif

namespace fx::features {
inline constexpr bool kEActivity = FXAI_MODE_EACTIVITY != 0;
inline constexpr bool kSpreadsheet = FXAI_MODE_SPREADSHEET != 0;
inline constexpr bool kDynaGraph = FXAI_MODE_DYNAGRAPH != 0;
inline constexpr bool kRecursion = FXAI_MODE_RECURSION != 0;
inline constexpr bool kConicGraphs = FXAI_MODE_CONICGRAPHS != 0;
inline constexpr bool kProgram = FXAI_MODE_PROGRAM != 0;
inline constexpr bool kFinancial = FXAI_MODE_FINANCIAL != 0;
inline constexpr bool kLink = FXAI_MODE_LINK != 0;
inline constexpr bool kGeometry = FXAI_MODE_GEOMETRY != 0;
inline constexpr bool kPicturePlot = FXAI_MODE_PICTUREPLOT != 0;
inline constexpr bool kPython = FXAI_MODE_PYTHON != 0;
// v1.18.0 (solo Plus): Distribution (Base) e Statistics alla parita' del capitolo 6.
inline constexpr bool kDistribution = FXAI_MODE_DISTRIBUTION != 0;
// v1.33.0 (solo Plus): CAS con il motore Giac (Base).
inline constexpr bool kCas = FXAI_MODE_CAS != 0;
inline constexpr bool kStatFull = FXAI_SERVICE_STATFULL != 0;
// v1.22.1 (solo Plus): CONVERSION completo con l'unica tabella delle unita' (units.hpp).
inline constexpr bool kUnits = FXAI_SERVICE_UNITS != 0;
// v1.22.1 (solo Plus): catalogo unico delle costanti (physical_constants.hpp).
inline constexpr bool kPhysConst = FXAI_SERVICE_PHYSCONST != 0;
// v1.22.1 (solo Plus): Graph e Table alla parita' completa (Dual Screen, FORMAT nello SKETCH, E1-E6...).
inline constexpr bool kGraphParity = FXAI_SERVICE_GRAPHPARITY != 0;
// v1.24.0 (solo Plus): controllo in sola lettura della flash delle versioni <= v1.22.1.
inline constexpr bool kOldFlash = FXAI_SERVICE_OLDFLASH != 0;
// v1.31.0 (solo Plus): Memory, System e Link alla parita' dei capitoli 11-13.
inline constexpr bool kMemSys = FXAI_SERVICE_MEMSYS != 0;
inline constexpr bool kTypedFiles = FXAI_SERVICE_TYPEDFILES != 0;
inline constexpr bool kModeShell = FXAI_SERVICE_MODESHELL != 0;
inline constexpr bool kTextEdit = FXAI_SERVICE_TEXTEDIT != 0;
inline constexpr bool kStepTask = FXAI_SERVICE_STEPTASK != 0;
inline constexpr bool kGraph2D = FXAI_SERVICE_GRAPH2D != 0;
inline constexpr bool kBinding = FXAI_SERVICE_BINDING != 0;
inline constexpr bool kInterp = FXAI_SERVICE_INTERP != 0;
} // namespace fx::features
