// Stato della modalita' CAS: codifica della sezione 0x0118 e dei file .pccas (vedi cas_state.hpp).
#include "cas_state.hpp"
#include "mode_codec.hpp"
#include <algorithm>
#include <cmath>

namespace fx::cas {
namespace {
constexpr std::size_t MaxInput = 4000, MaxNote = 400, MaxNotes = 12, MaxStored = MaxEntryText;
constexpr std::uint8_t Version = 2;
constexpr std::size_t MaxTitle = 160, MaxFunction = 2000;

void writeDetails(codec::Writer& w, const Result& r) {
    const std::size_t n = std::min(r.details.size(), MaxDetails);
    w.u8(static_cast<std::uint8_t>(n));
    for (std::size_t i = 0; i < n; ++i) {
        const Detail& d = r.details[i];
        w.u8(static_cast<std::uint8_t>(d.link));
        w.str(d.title.substr(0, MaxTitle)); w.str(d.text.substr(0, MaxEntryText)); w.str(d.also.substr(0, MaxEntryText)); w.str(d.note.substr(0, MaxNote));
    }
    const Plot& p = r.plot;
    w.str(p.function.size() <= MaxFunction ? p.function : std::string());
    if (p.function.empty() || p.function.size() > MaxFunction) return;
    for (double v : {p.xmin, p.xmax, p.ymin, p.ymax}) w.f64(v);
    const std::size_t marks = std::min(p.marks.size(), MaxMarks), vertical = std::min(p.vertical.size(), MaxMarks), lines = std::min(p.lines.size(), MaxMarks);
    w.u8(static_cast<std::uint8_t>(marks));
    for (std::size_t i = 0; i < marks; ++i) { w.u8(p.marks[i].kind); w.f64(p.marks[i].x); w.f64(p.marks[i].y); }
    w.u8(static_cast<std::uint8_t>(vertical));
    for (std::size_t i = 0; i < vertical; ++i) w.f64(p.vertical[i]);
    w.u8(static_cast<std::uint8_t>(lines));
    for (std::size_t i = 0; i < lines; ++i) { w.f64(p.lines[i].m); w.f64(p.lines[i].q); }
}
bool readDetails(codec::Reader& r, Result& out) {
    const std::size_t n = r.u8();
    if (n > MaxDetails) return false;
    for (std::size_t i = 0; r.ok && i < n; ++i) {
        Detail d;
        const std::uint8_t link = r.u8();
        if (link > static_cast<std::uint8_t>(Detail::Link::Missing)) return false;
        d.link = static_cast<Detail::Link>(link);
        d.title = r.str(MaxTitle); d.text = r.str(MaxEntryText); d.also = r.str(MaxEntryText); d.note = r.str(MaxNote);
        out.details.push_back(std::move(d));
    }
    Plot p;
    p.function = r.str(MaxFunction);
    if (!r.ok || p.function.empty()) return r.ok;
    bool finite = true;
    const auto number = [&] { const double v = r.f64(); finite = finite && std::isfinite(v); return v; };
    p.xmin = number(); p.xmax = number(); p.ymin = number(); p.ymax = number();
    const std::size_t marks = r.u8();
    if (marks > MaxMarks) return false;
    for (std::size_t i = 0; r.ok && i < marks; ++i) { Plot::Mark m; m.kind = r.u8(); m.x = number(); m.y = number(); p.marks.push_back(m); }
    const std::size_t vertical = r.u8();
    if (vertical > MaxMarks) return false;
    for (std::size_t i = 0; r.ok && i < vertical; ++i) p.vertical.push_back(number());
    const std::size_t lines = r.u8();
    if (lines > MaxMarks) return false;
    for (std::size_t i = 0; r.ok && i < lines; ++i) { Plot::Line l; l.m = number(); l.q = number(); p.lines.push_back(l); }
    if (!r.ok || !finite || !(p.xmin < p.xmax) || !(p.ymin < p.ymax)) return false;
    out.plot = std::move(p);
    return true;
}

void writeDefinition(codec::Writer& w, const Definition& d) {
    w.str(d.name);
    w.u8(static_cast<std::uint8_t>(d.parameters.size()));
    for (const auto& p : d.parameters) w.str(p);
    w.str(d.text);
}
bool letter(const std::string& s) { return s == "theta" || (s.size() == 1 && ((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z')) && s[0] != 'e' && s[0] != 'i'); }
bool readDefinition(codec::Reader& r, Definition& d) {
    d.name = r.str(8);
    const std::size_t n = r.u8();
    if (n > 6) return false;
    for (std::size_t i = 0; r.ok && i < n; ++i) { d.parameters.push_back(r.str(8)); if (!letter(d.parameters.back())) return false; }
    d.text = r.str(MaxStored);
    return r.ok && letter(d.name) && !d.text.empty();
}
std::size_t sizeOf(const Entry& e) {
    std::size_t n = 32 + e.input.size() + e.variable.size() + e.result.message.size();
    if (e.result.text.size() <= MaxEntryText) n += e.result.text.size() + e.result.approx.size();
    for (const auto& s : e.result.notes) n += s.size() + 2;
    for (const Detail& d : e.result.details) n += 9 + d.title.size() + d.text.size() + d.also.size() + d.note.size();
    if (!e.result.plot.function.empty()) n += 40 + e.result.plot.function.size() + 17 * e.result.plot.marks.size() + 8 * e.result.plot.vertical.size() + 16 * e.result.plot.lines.size();
    return n;
}
} // namespace

const Definition* Memory::find(const std::string& name) const noexcept {
    for (const Definition& d : definitions) if (d.name == name) return &d;
    return nullptr;
}
void Memory::store(const Definition& d) {
    for (Definition& o : definitions) if (o.name == d.name) { Definition copy = d; o = std::move(copy); return; }
    definitions.push_back(d);
}
bool Memory::erase(const std::string& name) {
    const auto it = std::find_if(definitions.begin(), definitions.end(), [&](const Definition& d) { return d.name == name; });
    if (it == definitions.end()) return false;
    definitions.erase(it);
    return true;
}

void addEntry(State& s, Entry e) {
    s.history.push_back(std::move(e));
    if (s.history.size() > MaxEntries) s.history.erase(s.history.begin(), s.history.end() - static_cast<std::ptrdiff_t>(MaxEntries));
}

std::uint8_t sectionVersion() noexcept { return Version; }
bool needsVersion2(const State& s) noexcept {
    return std::any_of(s.history.begin(), s.history.end(), [](const Entry& e) { return !e.result.details.empty() || !e.result.plot.function.empty(); });
}

void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    const bool extended = needsVersion2(s);
    w.u8(extended ? 2 : 1);
    w.u8(static_cast<std::uint8_t>((s.realVariables ? 1 : 0) | (s.showConstant ? 2 : 0)));
    w.str(s.file.substr(0, 40));
    std::vector<const Definition*> defs;
    for (const Definition& d : s.memory.definitions) if (d.text.size() <= MaxStored && defs.size() < MaxDefinitions) defs.push_back(&d);
    w.u8(static_cast<std::uint8_t>(defs.size()));
    for (const Definition* d : defs) writeDefinition(w, *d);
    w.str(s.memory.ans.size() <= MaxStored ? s.memory.ans : std::string());
    // Le righe piu' nuove che ci stanno.
    std::size_t first = s.history.size(), bytes = 0;
    while (first > 0 && s.history.size() - first < MaxEntries && bytes + sizeOf(s.history[first - 1]) <= MaxSavedBytes) bytes += sizeOf(s.history[--first]);
    w.u8(static_cast<std::uint8_t>(s.history.size() - first));
    for (std::size_t i = first; i < s.history.size(); ++i) {
        const Entry& e = s.history[i];
        const Result& r = e.result;
        const bool keep = r.text.size() <= MaxEntryText && e.input.size() <= MaxInput;
        w.str(e.input.substr(0, MaxInput));
        w.str(e.variable);
        w.u8(static_cast<std::uint8_t>(keep ? r.state : Result::State::Empty));
        w.u8(static_cast<std::uint8_t>((r.decimal ? 1 : 0) | (r.primitive ? 2 : 0) | (e.showApprox ? 4 : 0) | (keep && !r.stored.name.empty() ? 8 : 0)));
        if (!keep) continue;
        w.str(r.text);
        w.str(r.approx.substr(0, 100));
        w.str(r.message.substr(0, MaxNote));
        const std::size_t notes = std::min(r.notes.size(), MaxNotes);
        w.u8(static_cast<std::uint8_t>(notes));
        for (std::size_t k = 0; k < notes; ++k) w.str(r.notes[k].substr(0, MaxNote));
        if (!r.stored.name.empty()) writeDefinition(w, r.stored);
        if (extended) writeDetails(w, r);
    }
}

bool decode(State& out, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    State s;
    const std::uint8_t version = r.u8();
    if (version < 1 || version > Version) return false;
    const std::uint8_t flags = r.u8();
    if (flags > 3) return false;
    s.realVariables = flags & 1;
    s.showConstant = flags & 2;
    s.file = r.str(40);
    const std::size_t defs = r.u8();
    if (defs > MaxDefinitions) return false;
    for (std::size_t i = 0; i < defs; ++i) {
        Definition d;
        if (!readDefinition(r, d) || s.memory.find(d.name)) return false;
        s.memory.definitions.push_back(std::move(d));
    }
    s.memory.ans = r.str(MaxStored);
    const std::size_t entries = r.u8();
    if (entries > MaxEntries) return false;
    for (std::size_t i = 0; r.ok && i < entries; ++i) {
        Entry e;
        e.input = r.str(MaxInput);
        e.variable = r.str(8);
        const std::uint8_t state = r.u8(), f = r.u8();
        if (!r.ok || state > static_cast<std::uint8_t>(Result::State::Refused) || f > 15 || e.input.empty()) return false;
        e.result.state = static_cast<Result::State>(state);
        e.result.decimal = f & 1;
        e.result.primitive = f & 2;
        e.showApprox = f & 4;
        if (e.result.state != Result::State::Empty) {
            e.result.text = r.str(MaxEntryText);
            e.result.approx = r.str(100);
            e.result.message = r.str(MaxNote);
            const std::size_t notes = r.u8();
            if (notes > MaxNotes) return false;
            for (std::size_t k = 0; r.ok && k < notes; ++k) e.result.notes.push_back(r.str(MaxNote));
            if ((f & 8) && !readDefinition(r, e.result.stored)) return false;
            if (version >= 2 && !readDetails(r, e.result)) return false;
            if (e.result.state == Result::State::Value && e.result.text.empty()) return false;
        } else if (f & 8) return false;
        s.history.push_back(std::move(e));
    }
    if (!r.end()) return false;
    out = std::move(s);
    return true;
}

} // namespace fx::cas
