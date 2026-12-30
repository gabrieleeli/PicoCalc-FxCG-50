// Stato della modalita' CAS: codifica della sezione 0x0118 e dei file .pccas (vedi cas_state.hpp).
#include "cas_state.hpp"
#include "mode_codec.hpp"
#include <algorithm>

namespace fx::cas {
namespace {
constexpr std::size_t MaxInput = 4000, MaxNote = 400, MaxNotes = 12, MaxStored = MaxEntryText;
constexpr std::uint8_t Version = 1;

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

void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(Version);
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
    }
}

bool decode(State& out, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    State s;
    if (r.u8() != Version) return false;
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
            if (e.result.state == Result::State::Value && e.result.text.empty()) return false;
        } else if (f & 8) return false;
        s.history.push_back(std::move(e));
    }
    if (!r.end()) return false;
    out = std::move(s);
    return true;
}

} // namespace fx::cas
