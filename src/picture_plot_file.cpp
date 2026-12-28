// Formati di Picture Plot (v1.30.0, ANALISI_FONTI_v1.30.0 §7): sezione 0x0111 v2
// (v1 della v1.17.0 letta), compagno .pcplot v2 (v1 letto) e flipbook .pcbook v1.
#include "picture_plot.hpp"
#include "mode_codec.hpp"
#include "storage.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace fx::pplot {
namespace {
constexpr std::size_t MaxPath = 255;
constexpr std::size_t MaxV1Name = 64;

bool finite(double v) { return std::isfinite(v) && std::abs(v) < 1e100; }

// ---- corpo comune del compagno e della sezione
void writeView(codec::Writer& w, const ViewWindow& v) {
    for (double d : {v.xmin, v.xmax, v.xscl, v.ymin, v.ymax, v.yscl, v.tmin, v.tmax, v.tstep}) w.f64(d);
}
ViewWindow readView(codec::Reader& r) {
    ViewWindow v;
    double* f[9] = {&v.xmin, &v.xmax, &v.xscl, &v.ymin, &v.ymax, &v.yscl, &v.tmin, &v.tmax, &v.tstep};
    for (double* d : f) *d = r.f64();
    return v;
}
void writeDrawn(codec::Writer& w, const Drawn& d) {
    w.u8(static_cast<std::uint8_t>(d.type + 1));
    w.u8(d.present() ? d.ncoef : 0);
    if (d.present()) for (std::size_t i = 0; i < d.ncoef; ++i) w.f64(d.coef[i]);
}
bool readDrawn(codec::Reader& r, Drawn& d) {
    d = Drawn{};
    const int type = static_cast<int>(r.u8()) - 1;
    const std::size_t n = r.u8();
    if (!r.ok || type >= static_cast<int>(stats::Reg::Count)) return false;
    if (type < 0) return n == 0;
    if (n != stats::regCoefficientCount(static_cast<stats::Reg>(type)) || n > d.coef.size()) return false;
    d.type = type;
    d.ncoef = static_cast<std::uint8_t>(n);
    for (std::size_t i = 0; i < n; ++i) { d.coef[i] = r.f64(); if (!std::isfinite(d.coef[i])) return false; }
    return r.ok;
}
void writeBody(codec::Writer& w, const State& s) {
    const Settings& t = s.set;
    w.u8(t.axtransManual ? 1 : 0); w.u8(t.plotColor); w.u8(static_cast<std::uint8_t>(t.plotType)); w.u8(t.sketchColor);
    w.u8(static_cast<std::uint8_t>(t.sketchLine)); w.u8(static_cast<std::uint8_t>(t.grid)); w.u8(static_cast<std::uint8_t>(t.axes));
    w.u8(t.label ? 1 : 0);
    writeView(w, s.view);
    w.u8(s.fade);
    w.f64(s.tStart); w.f64(s.tStep);
    w.u16(static_cast<std::uint16_t>(s.points.size()));
    for (const Point& p : s.points) { w.f64(p.x); w.f64(p.y); w.u8(p.color); }
    writeDrawn(w, s.regXY);
    writeDrawn(w, s.regT);
    w.u8(static_cast<std::uint8_t>(s.ax.plane)); w.u8(static_cast<std::uint8_t>(s.ax.layout)); w.u16(s.ax.cutout);
    w.u8(s.ax.rightSet ? 1 : 0);
    w.f64(s.ax.right.ymin); w.f64(s.ax.right.ymax); w.f64(s.ax.right.yscl);
}
bool readBody(codec::Reader& r, State& s) {
    Settings& t = s.set;
    const std::uint8_t manual = r.u8(), plotColor = r.u8(), plotType = r.u8(), sketchColor = r.u8(), line = r.u8(), grid = r.u8(),
                       axes = r.u8(), label = r.u8();
    if (!r.ok || manual > 1 || plotColor >= GraphColorCount || plotType > 2 || sketchColor >= GraphColorCount || line >= LineStyleCount ||
        grid > 2 || axes > 2 || label > 1)
        return false;
    t.axtransManual = manual != 0; t.plotColor = plotColor; t.plotType = static_cast<Shape>(plotType); t.sketchColor = sketchColor;
    t.sketchLine = static_cast<LineStyle>(line); t.grid = static_cast<GridMode>(grid); t.axes = static_cast<AxesMode>(axes); t.label = label != 0;
    s.view = readView(r);
    if (!r.ok || !validateView(s.view).empty()) return false;
    s.fade = r.u8();
    s.tStart = r.f64(); s.tStep = r.f64();
    if (!r.ok || s.fade > 100 || !validateTime(s.tStart, s.tStep).empty()) return false;
    const std::size_t n = r.u16();
    if (!r.ok || n > MaxPoints) return false;
    s.points.clear();
    s.points.reserve(n);
    for (std::size_t k = 0; k < n; ++k) {
        Point p;
        p.x = r.f64(); p.y = r.f64(); p.color = r.u8();
        if (!r.ok || !finite(p.x) || !finite(p.y) || p.color >= GraphColorCount) return false;
        s.points.push_back(p);
    }
    if (!readDrawn(r, s.regXY) || !readDrawn(r, s.regT)) return false;
    const std::uint8_t plane = r.u8(), layout = r.u8();
    const std::uint16_t cutout = r.u16();
    const std::uint8_t rightSet = r.u8();
    s.ax.right.ymin = r.f64(); s.ax.right.ymax = r.f64(); s.ax.right.yscl = r.f64();
    if (!r.ok || plane > 1 || layout > 2 || cutout > CutoutMax || rightSet > 1) return false;
    if (!finite(s.ax.right.ymin) || !finite(s.ax.right.ymax) || !(s.ax.right.ymin < s.ax.right.ymax) || !finite(s.ax.right.yscl) || s.ax.right.yscl < 0)
        return false;
    s.ax.plane = static_cast<Plane>(plane); s.ax.layout = static_cast<Layout>(layout); s.ax.cutout = cutout; s.ax.rightSet = rightSet != 0;
    return true;
}

// ---- v1 della v1.17.0: str sfondo, f64 Xmin Xmax Ymin Ymax, u8 regressione + 1 (0..9), u16 punti, f64 x y
bool readV1(codec::Reader& r, State& t, std::string& background) {
    background = r.str(MaxV1Name);
    ViewWindow v;
    v.xmin = r.f64(); v.xmax = r.f64(); v.ymin = r.f64(); v.ymax = r.f64();
    v.xscl = 1; v.yscl = 1;
    const int reg = static_cast<int>(r.u8()) - 1;
    const std::size_t n = r.u16();
    if (!r.ok || n > MaxPoints || reg < -1 || reg > 8) return false;
    for (double d : {v.xmin, v.xmax, v.ymin, v.ymax}) if (!finite(d)) return false;
    if (!(v.xmin < v.xmax) || !(v.ymin < v.ymax)) return false;
    for (std::size_t k = 0; k < n; ++k) {
        Point p{r.f64(), r.f64()};
        if (!r.ok || !finite(p.x) || !finite(p.y)) return false;
        t.points.push_back(p);
    }
    if (!r.ok) return false;
    // E1 (fuzz_modes): la v1.17.0 accettava finestre che la V-Window non accetta (larghezza
    // troppo piccola): allora la V-Window iniziale, i punti restano (si risalva in v2).
    t.view = validateView(v).empty() ? v : ViewWindow{};
    // La regressione della Base (tipi 0..8 = stats::Reg) diventa disegnata (Q7).
    if (reg >= 0 && t.points.size() >= 2) {
        try {
            std::vector<double> xs, ys;
            regressionData(t, false, xs, ys);
            t.regXY = Drawn::of(stats::fit(static_cast<stats::Reg>(reg), xs, ys));
            for (std::size_t i = 0; i < t.regXY.ncoef; ++i) if (!std::isfinite(t.regXY.coef[i])) t.regXY = Drawn{};
        } catch (const std::bad_alloc&) { throw; } catch (...) { t.regXY = Drawn{}; }
    }
    return true;
}
} // namespace

// ---------------------------------------------------------------- sezione 0x0111
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(SectionVersion);
    w.str(s.path);
    w.u8(static_cast<std::uint8_t>(s.kind));
    w.u32(s.imageCrc);
    w.u8(static_cast<std::uint8_t>((s.modified ? 1 : 0) | (s.everOpened ? 2 : 0)));
    w.u16(s.frame);
    w.u8(s.visited);
    writeBody(w, s);
}
bool decode(State& s, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    const std::uint8_t version = r.u8();
    State t;
    if (version == 1) {
        // v1.17.0: corpo v1 e nome del .pcplot (in PICOCALC/PPLOT)
        std::string bg;
        if (!readV1(r, t, bg)) return false;
        (void)r.str(MaxV1Name);
        if (!r.end()) return false;
        // Lo sfondo della Base e' un nome in PICT o in CAPT: il controller prova anche CAPT.
        if (!bg.empty()) { t.path = std::string(files::PictFolder) + "/" + bg; t.kind = Kind::Picture; t.everOpened = true; }
        s = std::move(t);
        return true;
    }
    if (version != SectionVersion) return false;
    t.path = r.str(MaxPath);
    const std::uint8_t kind = r.u8();
    t.imageCrc = r.u32();
    const std::uint8_t flags = r.u8();
    t.frame = r.u16();
    t.visited = r.u8();
    if (!r.ok || kind > 2 || flags > 3 || t.visited > 3 || t.frame >= MaxFrames) return false;
    t.kind = static_cast<Kind>(kind);
    t.modified = (flags & 1) != 0;
    t.everOpened = (flags & 2) != 0;
    if ((t.kind == Kind::None) != t.path.empty()) return false;
    if (!readBody(r, t) || !r.end()) return false;
    s = std::move(t);
    return true;
}

// ---------------------------------------------------------------- compagno .pcplot
std::vector<std::uint8_t> encodeFile(const State& s) {
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    w.u8(2);
    w.u8(static_cast<std::uint8_t>(s.kind));
    w.u32(s.imageCrc);
    writeBody(w, s);
    return out;
}
bool decodeFile(const std::uint8_t* data, std::size_t size, std::uint16_t version, State& out, V1File* v1) {
    codec::Reader r{data, size};
    const std::uint8_t inner = r.u8();
    State t;
    if (version <= 1 || inner == 1) {
        if (inner != 1) return false;
        std::string bg;
        if (!readV1(r, t, bg) || !r.end()) return false;
        if (v1) v1->background = bg;
    } else {
        if (inner != 2) return false;
        const std::uint8_t kind = r.u8();
        t.imageCrc = r.u32();
        if (!r.ok || kind > 2) return false;
        t.kind = static_cast<Kind>(kind);
        if (!readBody(r, t) || !r.end()) return false;
    }
    // Il percorso, il fotogramma e le schermate aperte sono del controller.
    t.path = out.path.empty() ? t.path : out.path;
    if (out.kind != Kind::None) t.kind = out.kind;
    t.everOpened = true;
    out = std::move(t);
    return true;
}
std::string companionPath(const std::string& image) {
    const std::size_t dot = image.rfind('.');
    const std::size_t slash = image.rfind('/');
    const std::string stem = dot == std::string::npos || (slash != std::string::npos && dot < slash) ? image : image.substr(0, dot);
    return stem + PlotExtension;
}

// ---------------------------------------------------------------- flipbook .pcbook
namespace {
constexpr char BookMagic[8] = {'P', 'C', 'F', 'L', 'I', 'P', 'B', 'K'};
constexpr std::size_t BookHeader = 16;
std::uint32_t get32(const std::uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<std::uint32_t>(p[3]) << 24); }
std::uint16_t get16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
} // namespace
std::string parseBook(const std::uint8_t* data, std::size_t size, Book& out) {
    if (!data || size < BookHeader + 4) return "file troppo corto";
    if (std::memcmp(data, BookMagic, 8) != 0) return "non e' un flipbook .pcbook";
    if (size > MaxBookBytes) return "flipbook troppo grande per la memoria";
    const std::uint16_t version = get16(data + 8);
    if (version > 1) return "creato da una versione piu' recente";
    if (version < 1) return "versione non valida";
    if (storage::crc32(data, size - 4) != get32(data + size - 4)) return "CRC errato: flipbook danneggiato";
    const std::size_t n = get16(data + 10);
    Book b;
    b.width = get16(data + 12);
    b.height = get16(data + 14);
    if (n < 1 || n > MaxFrames || b.width == 0 || b.height == 0 || b.width > 4096 || b.height > 4096) return "intestazione non valida";
    std::size_t at = BookHeader;
    for (std::size_t k = 0; k < n; ++k) {
        if (at + 4 > size - 4) return "lunghezza dei dati errata";
        const std::uint32_t len = get32(data + at);
        at += 4;
        if (len > size - 4 - at) return "lunghezza dei dati errata";
        pict::Image img;
        const std::string e = pict::parse(data + at, len, img);
        if (!e.empty()) return "fotogramma " + std::to_string(k + 1) + ": " + e;
        if (img.width != b.width || img.height != b.height) return "fotogramma " + std::to_string(k + 1) + ": dimensione diversa";
        b.frames.push_back(std::move(img));
        at += len;
    }
    if (at != size - 4) return "lunghezza dei dati errata";
    out = std::move(b);
    return {};
}
namespace {
void put16(std::vector<std::uint8_t>& o, std::uint32_t v) { o.push_back(static_cast<std::uint8_t>(v)); o.push_back(static_cast<std::uint8_t>(v >> 8)); }
void put32(std::vector<std::uint8_t>& o, std::uint32_t v) { put16(o, v & 0xFFFF); put16(o, v >> 16); }
std::vector<std::uint8_t> assemble(std::uint16_t w, std::uint16_t h, const std::vector<std::vector<std::uint8_t>>& blobs) {
    std::vector<std::uint8_t> o(BookMagic, BookMagic + 8);
    put16(o, 1); put16(o, static_cast<std::uint32_t>(blobs.size())); put16(o, w); put16(o, h);
    for (const auto& b : blobs) { put32(o, static_cast<std::uint32_t>(b.size())); o.insert(o.end(), b.begin(), b.end()); }
    put32(o, storage::crc32(o.data(), o.size()));
    return o;
}
} // namespace
std::vector<std::uint8_t> serializeBook(const Book& b) {
    std::vector<std::vector<std::uint8_t>> blobs;
    for (const pict::Image& f : b.frames) blobs.push_back(pict::serialize(f));
    return assemble(b.width, b.height, blobs);
}
std::string makeBook(const std::vector<std::vector<std::uint8_t>>& pictures, std::vector<std::uint8_t>& out) {
    if (pictures.empty()) return "nessuna immagine";
    if (pictures.size() > MaxFrames) return "oltre 30 immagini";
    std::uint16_t w = 0, h = 0;
    std::size_t total = BookHeader + 4;
    for (std::size_t k = 0; k < pictures.size(); ++k) {
        pict::Image img;
        const std::string e = pict::parse(pictures[k].data(), pictures[k].size(), img);
        if (!e.empty()) return "immagine " + std::to_string(k + 1) + ": " + e;
        if (k == 0) { w = img.width; h = img.height; }
        else if (img.width != w || img.height != h) return "immagine " + std::to_string(k + 1) + ": dimensione diversa";
        total += pictures[k].size() + 4;
    }
    if (total > MaxBookBytes) return "flipbook oltre 4 MB";
    out = assemble(w, h, pictures);
    return {};
}
} // namespace fx::pplot
