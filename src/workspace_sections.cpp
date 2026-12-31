// Sezioni TLV del record del workspace (v1.15.0, record v11): l'elenco delle
// codifiche compilate in questa build. Ogni modalita' realizzata dopo la
// v1.15.0 aggiunge qui la propria sezione (id section::ModeBase + AppId),
// solo sulle schede che hanno la modalita' (FXAI_MODE_<NOME>): sulle altre la
// sezione resta sconosciuta e viene conservata intatta da serializeWorkspace.
#include "workspace.hpp"
#include "app_registry.hpp"
#include "features.hpp"
#if FXAI_SERVICE_MEMSYS
#include "exam_mode.hpp"
#endif
#if FXAI_SERVICE_UNITS
#include <algorithm>
#include <cmath>
#include <cstring>
#endif

namespace fx {
namespace {
// ---- v1.16.0: eActivity (sezione 0x0102)
// u16 cartella, u16 ultimo file, u32 + memorie salvate, u32 + striscia salvata.
constexpr std::uint16_t EActivityId = section::ModeBase + static_cast<std::uint16_t>(app::AppId::EActivity);
void put16(std::vector<std::uint8_t>& o, std::size_t v) { o.push_back(static_cast<std::uint8_t>(v)); o.push_back(static_cast<std::uint8_t>(v >> 8)); }
#if FXAI_MODE_EACTIVITY
void put32(std::vector<std::uint8_t>& o, std::size_t v) { put16(o, v & 0xFFFF); put16(o, (v >> 16) & 0xFFFF); }
bool eactPresent(const Workspace& ws) { return !ws.eactivity.empty(); }
void eactEncode(const Workspace& ws, std::vector<std::uint8_t>& out) {
    const EActivityState& e = ws.eactivity;
    put16(out, e.folder.size()); out.insert(out.end(), e.folder.begin(), e.folder.end());
    put16(out, e.lastFile.size()); out.insert(out.end(), e.lastFile.begin(), e.lastFile.end());
    put32(out, e.savedMemories.size()); out.insert(out.end(), e.savedMemories.begin(), e.savedMemories.end());
    put32(out, e.savedStrip.size()); out.insert(out.end(), e.savedStrip.begin(), e.savedStrip.end());
}
bool eactDecode(Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) {
    std::size_t i = 0;
    auto take = [&](std::size_t k, std::vector<std::uint8_t>* v, std::string* s) {
        if (k > n - i) return false;
        if (v) v->assign(d + i, d + i + k);
        if (s) s->assign(reinterpret_cast<const char*>(d + i), k);
        i += k;
        return true;
    };
    auto len = [&](std::size_t bytes, std::size_t& out) {
        if (bytes > n - i) return false;
        out = 0;
        for (std::size_t k = 0; k < bytes; ++k) out |= static_cast<std::size_t>(d[i + k]) << (8 * k);
        i += bytes;
        return true;
    };
    EActivityState e;
    std::size_t k = 0;
    if (!len(2, k) || k > 64 || !take(k, nullptr, &e.folder)) return false;
    if (!len(2, k) || k > 64 || !take(k, nullptr, &e.lastFile)) return false;
    if (!len(4, k) || !take(k, &e.savedMemories, nullptr)) return false;
    if (!len(4, k) || !take(k, &e.savedStrip, nullptr)) return false;
    if (i != n) return false;
    // Un documento o una striscia erano aperti quando il record e' stato
    // salvato: il workspace contiene i loro dati; si rimettono quelli del
    // menu principale (prima la striscia, poi le memorie del documento).
    // Dati non validi qui non fanno perdere il resto del record.
    if (!e.savedStrip.empty()) (void)decodeParts(ws, e.savedStrip.data(), e.savedStrip.size());
    if (!e.savedMemories.empty()) (void)decodeParts(ws, e.savedMemories.data(), e.savedMemories.size());
    e.savedStrip.clear();
    e.savedMemories.clear();
    ws.eactivity = std::move(e);
    return true;
}
#endif
#if FXAI_SERVICE_GRAPHPARITY
// ---- v1.22.1 (solo Plus; dal branch della v1.18.0): Dual Screen di Graph
// (sezione 0x0104) e di Table (0x0106), scritte solo se lo stato non e' quello
// iniziale, quindi un record senza Dual Screen resta identico a quello della
// v1.22.0; i firmware v1.15.0-v1.22.0 conservano le due sezioni intatte
// (preservedSections) e le ignorano. Il Pico 2 W congelato non le ha.
constexpr std::uint16_t GraphId = section::ModeBase + static_cast<std::uint16_t>(app::AppId::Graph);
constexpr std::uint16_t TableId = section::ModeBase + static_cast<std::uint16_t>(app::AppId::Table);
bool graphPresent(const Workspace& ws) { return !ws.graph.dual.initial(); }
void graphEncode(const Workspace& ws, std::vector<std::uint8_t>& out) { encodeGraphDual(ws.graph.dual, out); }
bool graphDecode(Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return decodeGraphDual(d, n, ws.graph.dual); }
bool tablePresent(const Workspace& ws) { return ws.table.dual; }
void tableEncode(const Workspace& ws, std::vector<std::uint8_t>& out) { out.push_back(ws.table.dual ? 1 : 0); }
bool tableDecode(Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) {
    if (n != 1 || d[0] > 1) return false;
    ws.table.dual = d[0] != 0;
    return true;
}
void graphReset(Workspace& ws) { ws.graph.dual = GraphDual{}; }
void tableReset(Workspace& ws) { ws.table.dual = false; }
#endif
#if FXAI_BOARD_PICO_PLUS_2W
// ---- v1.17.0 (solo Pimoroni Pico Plus 2 W): le sezioni delle modalita' Base.
// Ognuna e' la codifica dello stato del nucleo della modalita' (versione 1);
// vuota (= valori iniziali) non viene scritta. La stessa codifica serve le
// strisce di eActivity (parti ModeBase + AppId) e i file "a stato" (.pcdyna...).
constexpr std::uint16_t modeId(app::AppId a) { return static_cast<std::uint16_t>(section::ModeBase + static_cast<std::uint16_t>(a)); }
#define FXAI_MODE_CODEC(NS, MEMBER, APP)                                                                                              \
    {modeId(app::AppId::APP), 1, [](const Workspace& ws) { NS::State d; NS::reset(d); return !(ws.MEMBER == d); },                  \
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { NS::encode(ws.MEMBER, out); },                                        \
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return NS::decode(ws.MEMBER, d, n); },                 \
     [](Workspace& ws) { NS::reset(ws.MEMBER); }}
#if FXAI_SERVICE_UNITS
// ---- v1.22.1: CONVERSION (sezione 0x0113, versione 1; prima nella coda del
// record v10 del branch della v1.14.0, mai pubblicata). u8 numero dei tassi
// (16) e i tassi (f64, >= 0), f64 DPI, f64 massa molare, u8 recenti (<= 8)
// con u16 voce, u16 da, u16 a, i8 prefisso da, i8 prefisso a, u16 + testo
// del valore (<= 64), u8 preferiti (<= 16) con u16 voce. Le voci (tipo << 8 |
// indice) e le unita' le controlla il controller (voci sconosciute ignorate).
constexpr std::uint16_t ConversionId = section::ModeBase + static_cast<std::uint16_t>(app::AppId::Conversion);
bool convPresent(const Workspace& ws) { return !(ws.conversion == ConversionState{}); }
void putF64(std::vector<std::uint8_t>& o, double v) {
    std::uint64_t b = 0; std::memcpy(&b, &v, sizeof b);
    for (int k = 0; k < 8; ++k) o.push_back(static_cast<std::uint8_t>(b >> (8 * k)));
}
void convEncode(const Workspace& ws, std::vector<std::uint8_t>& out) {
    const ConversionState& cv = ws.conversion;
    out.push_back(static_cast<std::uint8_t>(cv.rates.size()));
    for (double d : cv.rates) putF64(out, d);
    putF64(out, cv.dpi); putF64(out, cv.molarMass);
    const std::size_t recent = std::min(cv.recent.size(), ConversionState::MaxRecent);
    out.push_back(static_cast<std::uint8_t>(recent));
    for (std::size_t i = 0; i < recent; ++i) {
        const auto& r = cv.recent[i];
        put16(out, r.entry); put16(out, r.from); put16(out, r.to);
        out.push_back(static_cast<std::uint8_t>(r.fromPrefix)); out.push_back(static_cast<std::uint8_t>(r.toPrefix));
        const std::size_t n = std::min(r.value.size(), ConversionState::MaxValue);
        put16(out, n); out.insert(out.end(), r.value.begin(), r.value.begin() + static_cast<std::ptrdiff_t>(n));
    }
    const std::size_t fav = std::min(cv.favorites.size(), ConversionState::MaxFavorites);
    out.push_back(static_cast<std::uint8_t>(fav));
    for (std::size_t i = 0; i < fav; ++i) put16(out, cv.favorites[i]);
}
bool convDecode(Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) {
    std::size_t i = 0;
    auto u = [&](std::size_t bytes, std::uint64_t& v) {
        if (bytes > n - i) return false;
        v = 0;
        for (std::size_t k = 0; k < bytes; ++k) v |= static_cast<std::uint64_t>(d[i + k]) << (8 * k);
        i += bytes;
        return true;
    };
    auto f64 = [&](double& out) { std::uint64_t b = 0; if (!u(8, b)) return false; std::memcpy(&out, &b, sizeof out); return std::isfinite(out); };
    ConversionState cv;
    std::uint64_t v = 0;
    if (!u(1, v) || v != cv.rates.size()) return false;
    for (double& r : cv.rates) if (!f64(r) || r < 0) return false;
    if (!f64(cv.dpi) || !f64(cv.molarMass)) return false;
    if (!(cv.dpi > 0 && cv.dpi <= 1e5) || !(cv.molarMass > 0 && cv.molarMass <= 1e9)) return false;
    if (!u(1, v) || v > ConversionState::MaxRecent) return false;
    for (std::uint64_t k = 0, count = v; k < count; ++k) {
        ConversionState::Recent e;
        std::uint64_t a = 0, b = 0, c = 0, p = 0, q = 0, len = 0;
        if (!u(2, a) || !u(2, b) || !u(2, c) || !u(1, p) || !u(1, q) || !u(2, len)) return false;
        e.entry = static_cast<std::uint16_t>(a); e.from = static_cast<std::uint16_t>(b); e.to = static_cast<std::uint16_t>(c);
        e.fromPrefix = static_cast<std::int8_t>(p); e.toPrefix = static_cast<std::int8_t>(q);
        if ((e.entry >> 8) > 2 || e.fromPrefix < -1 || e.fromPrefix > 63 || e.toPrefix < -1 || e.toPrefix > 63 ||
            len > ConversionState::MaxValue || len > n - i) return false;
        e.value.assign(reinterpret_cast<const char*>(d + i), static_cast<std::size_t>(len));
        i += static_cast<std::size_t>(len);
        cv.recent.push_back(std::move(e));
    }
    if (!u(1, v) || v > ConversionState::MaxFavorites) return false;
    for (std::uint64_t k = 0, count = v; k < count; ++k) {
        std::uint64_t f = 0;
        if (!u(2, f) || (f >> 8) > 2) return false;
        cv.favorites.push_back(static_cast<std::uint16_t>(f));
    }
    if (i != n) return false;
    ws.conversion = std::move(cv);
    return true;
}
void convReset(Workspace& ws) { ws.conversion = ConversionState{}; }
#endif
#if FXAI_MODE_SPREADSHEET
// ---- v1.29.0: Workspace::listDataColors. u16 numero, poi per lista (in ordine
// crescente) u16 List File * 26 + lista, u16 lunghezza (1…999) e i colori (0-6).
constexpr std::uint16_t ListColorsId = 0x0002;
bool listColorsPresent(const Workspace& ws) { return !ws.listDataColors.empty(); }
void listColorsEncode(const Workspace& ws, std::vector<std::uint8_t>& out) {
    auto u16 = [&](std::size_t v) { out.push_back(static_cast<std::uint8_t>(v)); out.push_back(static_cast<std::uint8_t>(v >> 8)); };
    u16(ws.listDataColors.size());
    for (const auto& [k, colors] : ws.listDataColors) { u16(k); u16(colors.size()); out.insert(out.end(), colors.begin(), colors.end()); }
}
bool listColorsDecode(Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) {
    std::size_t i = 0;
    bool ok = true;
    auto u16 = [&]() -> std::size_t { if (n - i < 2) { ok = false; return 0; } i += 2; return static_cast<std::size_t>(d[i - 2] | (d[i - 1] << 8)); };
    std::map<std::uint16_t, std::vector<std::uint8_t>> fresh;
    const std::size_t count = u16();
    for (std::size_t k = 0; k < count && ok; ++k) {
        const std::size_t id = u16(), length = u16();
        if (!ok || id >= limits::kListFiles * limits::kListCount || length == 0 || length > limits::kListMaxLength || n - i < length ||
            (!fresh.empty() && id <= fresh.rbegin()->first)) return false;
        std::vector<std::uint8_t> colors(d + i, d + i + length);
        i += length;
        for (std::uint8_t c : colors) if (c >= stats::kPaletteColors) return false;
        fresh.emplace(static_cast<std::uint16_t>(id), std::move(colors));
    }
    if (!ok || i != n) return false;
    ws.listDataColors.swap(fresh);
    return true;
}
void listColorsReset(Workspace& ws) { ws.listDataColors.clear(); }
#endif
#if FXAI_SERVICE_MEMSYS
constexpr std::uint16_t SystemStateId = 0x0003;
constexpr std::uint16_t ExamTypeId = 0x0005;
#endif
const SectionCodec kCodecs[] = {
    // v1.18.0: Statistics (0x0101: StatGraph, SET, SET UP, colori e formule delle liste, risultati).
#if FXAI_MODE_SPREADSHEET
    // v1.29.0: colori dei singoli dati delle liste (0x0002), in una sezione comune cosi' la
    // sezione 0x0101 di Statistics resta quella della v1.18.0 e i firmware vecchi la leggono.
    {ListColorsId, 1, listColorsPresent, listColorsEncode, listColorsDecode, listColorsReset},
#endif
#if FXAI_SERVICE_MEMSYS
    // v1.31.0: SYSTEM (0x0003): risparmio energetico, lingue, batteria, nome utente, Examination.
    {SystemStateId, 1, [](const Workspace& ws) { return !(ws.system == sys::State{}); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { sys::encode(ws.system, out); },
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return sys::decode(ws.system, d, n); },
     [](Workspace& ws) { const std::uint8_t type = ws.system.examType; ws.system = sys::State{}; ws.system.examType = type; }},
    // v1.36.0: il tipo di Examination, solo durante un esame UK, NL o Texas. Sta in una sezione sua:
    // la v1.35.0 la conserva senza leggerla e riapre l'esame unico di prima; un record vecchio e' IB.
    {ExamTypeId, 1, [](const Workspace& ws) { return ws.system.exam && ws.system.examType != 0; },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { out.push_back(ws.system.examType); },
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { if (n != 1 || d[0] == 0 || d[0] >= exam::TypeCount) return false; ws.system.examType = d[0]; return true; },
     [](Workspace& ws) { ws.system.examType = 0; }},
#endif
    // v1.36.0: versione 2 solo con i colori delle parti o Color Link dei tipi nuovi.
    {modeId(app::AppId::Statistics), 2, [](const Workspace& ws) { stats::State d; stats::reset(d); return !(ws.statistics == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { stats::encode(ws.statistics, out); },
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return stats::decode(ws.statistics, d, n); },
     [](Workspace& ws) { stats::reset(ws.statistics); }, [](const Workspace& ws) { return static_cast<std::uint16_t>(stats::sectionVersion(ws.statistics)); }},
#if FXAI_MODE_EACTIVITY
    {EActivityId, 1, eactPresent, eactEncode, eactDecode},
#endif
#if FXAI_MODE_SPREADSHEET
    // v1.29.0: sezione 0x0103 versione 2 (formati, condizioni, grafici, impostazioni; la v1 della v1.17.0 si legge).
    {modeId(app::AppId::Spreadsheet), sheet::SectionVersion, [](const Workspace& ws) { sheet::State d; sheet::reset(d); return !(ws.sheet == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { sheet::encode(ws.sheet, out); },
     [](Workspace& ws, std::uint16_t v, const std::uint8_t* d, std::size_t n) { return sheet::decode(ws.sheet, v, d, n); },
     [](Workspace& ws) { sheet::reset(ws.sheet); }, [](const Workspace& ws) { return static_cast<std::uint16_t>(sheet::writtenVersion(ws.sheet.stat)); }},
#endif
#if FXAI_SERVICE_GRAPHPARITY
    {GraphId, 1, graphPresent, graphEncode, graphDecode, graphReset},   // v1.22.1: 0x0104
#endif
#if FXAI_MODE_DYNAGRAPH
    // v1.26.0: sezione 0x0105 versione 2 (la versione 1 della v1.17.0 si legge ancora).
    {modeId(app::AppId::DynaGraph), dyna::SectionVersion, [](const Workspace& ws) { dyna::State d; dyna::reset(d); return !(ws.dyna == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { dyna::encode(ws.dyna, out); },
     [](Workspace& ws, std::uint16_t v, const std::uint8_t* d, std::size_t n) { return dyna::decode(ws.dyna, v, d, n); },
     [](Workspace& ws) { dyna::reset(ws.dyna); }},
#endif
#if FXAI_SERVICE_GRAPHPARITY
    {TableId, 1, tablePresent, tableEncode, tableDecode, tableReset},   // v1.22.1: 0x0106
#endif
#if FXAI_MODE_RECURSION
    // v1.24.0: sezione 0x0107 versione 2 (la versione 1 della v1.17.0 si legge ancora).
    {modeId(app::AppId::Recursion), rec::SectionVersion, [](const Workspace& ws) { rec::State d; rec::reset(d); return !(ws.recursion == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { rec::encode(ws.recursion, out); },
     [](Workspace& ws, std::uint16_t v, const std::uint8_t* d, std::size_t n) { return rec::decode(ws.recursion, v, d, n); },
     [](Workspace& ws) { rec::reset(ws.recursion); }},
#endif
#if FXAI_MODE_CONICGRAPHS
    // v1.27.0: sezione 0x0108 versione 2 (la versione 1 della v1.17.0 si legge ancora).
    {modeId(app::AppId::ConicGraphs), conic::SectionVersion, [](const Workspace& ws) { conic::State d; conic::reset(d); return !(ws.conic == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { conic::encode(ws.conic, out); },
     [](Workspace& ws, std::uint16_t v, const std::uint8_t* d, std::size_t n) { return conic::decode(ws.conic, v, d, n); },
     [](Workspace& ws) { conic::reset(ws.conic); }},
#endif
#if FXAI_MODE_PROGRAM
    FXAI_MODE_CODEC(progmode, program, Program),
#endif
#if FXAI_MODE_FINANCIAL
    // v1.28.0: sezione 0x010B v2 (SET UP, nove pagine, ultimo calcolo; la v1 della v1.17.0 si legge).
    {modeId(app::AppId::Financial), fin::SectionVersion, [](const Workspace& ws) { fin::State d; fin::reset(d); return !(ws.financial == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { fin::encode(ws.financial, out); },
     [](Workspace& ws, std::uint16_t v, const std::uint8_t* d, std::size_t n) { return fin::decode(ws.financial, v, d, n); },
     [](Workspace& ws) { fin::reset(ws.financial); }},
#endif
#if FXAI_MODE_LINK || FXAI_SERVICE_MEMSYS
    // v1.31.0: sezione 0x010D v2 (cavo, Wakeup, formato di CAPTURE; la v1 della v1.17.0 si legge).
    {modeId(app::AppId::Link), link::SectionVersion, [](const Workspace& ws) { link::State d; link::reset(d); return !(ws.link == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { link::encode(ws.link, out); },
     [](Workspace& ws, std::uint16_t v, const std::uint8_t* d, std::size_t n) { return link::decode(ws.link, v, d, n); },
     [](Workspace& ws) { link::reset(ws.link); }},
#endif
#if FXAI_MODE_GEOMETRY
    FXAI_MODE_CODEC(geo, geometry, Geometry),
#endif
#if FXAI_MODE_PICTUREPLOT
    // v1.30.0: sezione 0x0111 v2 (immagine aperta, punti con il colore, tempo T, Fade, impostazioni,
    // regressioni, AXTRANS; la v1 della v1.17.0 si legge: il primo byte dei dati dice la versione).
    // Con la versione 2 nel record la v1.29.0 conserva la sezione senza leggerla.
    {modeId(app::AppId::PicturePlot), pplot::SectionVersion, [](const Workspace& ws) { pplot::State d; pplot::reset(d); return !(ws.pictplot == d); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { pplot::encode(ws.pictplot, out); },
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return pplot::decode(ws.pictplot, d, n); },
     [](Workspace& ws) { pplot::reset(ws.pictplot); }},
#endif
#if FXAI_SERVICE_UNITS
    {ConversionId, 1, convPresent, convEncode, convDecode, convReset},   // v1.22.1: 0x0113
#endif
#if FXAI_MODE_PYTHON
    FXAI_MODE_CODEC(py, python, Python),
#endif
#if FXAI_MODE_DISTRIBUTION
    // v1.32.0: sezione 0x0117 v2 (otto distribuzioni, colori, SET UP e le 24 funzioni); la v1 della v1.18.0 si legge.
    {modeId(app::AppId::Distribution), 2, [](const Workspace& ws) { return !(ws.distribution == dmode::State{}); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { dmode::encode(ws.distribution, out); },
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return dmode::decode(ws.distribution, d, n); },
     [](Workspace& ws) { dmode::reset(ws.distribution); }},
#endif
#if FXAI_MODE_CAS
    // v1.33.0: sezione 0x0118 v1 (cronologia, definizioni, Ans, opzioni: solo testo canonico);
    // v1.34.0: v2 solo se una riga ha passaggi o uno studio di funzione.
    {modeId(app::AppId::Cas), cas::SectionVersion, [](const Workspace& ws) { return !(ws.cas == cas::State{}); },
     [](const Workspace& ws, std::vector<std::uint8_t>& out) { cas::encode(ws.cas, out); },
     [](Workspace& ws, std::uint16_t, const std::uint8_t* d, std::size_t n) { return cas::decode(ws.cas, d, n); },
     [](Workspace& ws) { ws.cas = cas::State{}; }, [](const Workspace& ws) { return static_cast<std::uint16_t>(cas::needsVersion2(ws.cas) ? 2 : 1); }},
#endif
    {0, 0, nullptr, nullptr, nullptr},   // segnaposto (non contato)
};
} // namespace

const SectionCodec* workspaceSectionCodecs(std::size_t& count) noexcept {
    // v1.16.0: eActivity (su entrambe le schede, se la modalita' e' compilata);
    // v1.17.0: le modalita' Base della Plus. Gli id sono in ordine crescente.
    count = sizeof kCodecs / sizeof kCodecs[0] - 1;
    return count ? kCodecs : nullptr;
}
#else   // Pico 2 W congelato: la tabella della v1.16.0
const SectionCodec kCodecs[] = {
    {EActivityId, 1, eactPresent, eactEncode, eactDecode},
};
} // namespace

const SectionCodec* workspaceSectionCodecs(std::size_t& count) noexcept {
    // v1.16.0: eActivity (su entrambe le schede, se la modalita' e' compilata).
    count = features::kEActivity ? sizeof kCodecs / sizeof kCodecs[0] : 0;
    return count ? kCodecs : nullptr;
}
#endif
#if FXAI_BOARD_PICO_PLUS_2W
const char* sectionModeName(std::uint16_t id) noexcept {
    if (id == 0x0001) return "Archivio (migrazione della flash)";   // v1.23.0: la v1.24.0 la conserva intatta
#if FXAI_MODE_SPREADSHEET
    if (id == 0x0002) return "Liste (colori dei dati)";             // v1.29.0
#endif
#if FXAI_SERVICE_MEMSYS
    if (id == 0x0003) return "System";                              // v1.31.0
#endif
    if (id < section::ModeBase || id >= section::ModeBase + app::AppCount) return "?";
    return app::appInfo(static_cast<app::AppId>(id - section::ModeBase)).name;
}
#endif
} // namespace fx
