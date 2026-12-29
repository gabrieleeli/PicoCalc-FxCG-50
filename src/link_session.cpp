// Link v2 (v1.31.0): vedi link_session.hpp.
#include "link_session.hpp"
#include "mode_codec.hpp"
#include "storage.hpp"
#include "storage_browser.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace fx::link {
namespace {
constexpr int ScreenSide = 320;
std::string partPath(std::uint32_t crc) {
    char b[24];
    std::snprintf(b, sizeof b, "%08lX.part", static_cast<unsigned long>(crc));
    return std::string("PICOCALC/LINK/") + b;
}
std::vector<std::uint8_t> pathPayload(const std::string& path) {
    std::vector<std::uint8_t> p;
    codec::Writer{p}.str(path);
    return p;
}
} // namespace

void encode(const Hello& h, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(h.version); w.u8(h.role); w.str(h.board); w.str(h.firmware); w.u32(h.caps); w.u32(h.freeKb);
}
bool decode(Hello& h, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    Hello t;
    t.version = r.u8(); t.role = r.u8(); t.board = r.str(64); t.firmware = r.str(64); t.caps = r.u32(); t.freeKb = r.u32();
    if (!r.ok || t.version < 2 || t.role > 1) return false;   // byte in piu': una versione piu' nuova
    h = std::move(t);
    return true;
}

// ---------------------------------------------------------------- schermo
std::vector<std::uint8_t> encodeScreen(const std::uint16_t* px, int stride, int w, int h) {
    std::vector<std::uint8_t> out;
    codec::Writer o{out};
    for (int y = 0; y < h; ++y) {
        const std::uint16_t* row = px + static_cast<std::size_t>(y) * stride;
        if (y > 0 && std::equal(row, row + w, row - stride)) { o.u8(0); continue; }
        o.u8(1);
        const std::size_t countAt = out.size();
        o.u16(0);
        std::uint16_t runs = 0;
        for (int x = 0; x < w; ++runs) {
            int n = 1;
            while (x + n < w && row[x + n] == row[x]) ++n;
            o.u16(static_cast<std::uint16_t>(n)); o.u16(row[x]);
            x += n;
        }
        out[countAt] = static_cast<std::uint8_t>(runs); out[countAt + 1] = static_cast<std::uint8_t>(runs >> 8);
    }
    return out;
}
bool decodeScreen(const std::uint8_t* data, std::size_t size, int w, int h, std::vector<std::uint16_t>& out) {
    codec::Reader r{data, size};
    std::vector<std::uint16_t> px(static_cast<std::size_t>(w) * h);
    for (int y = 0; y < h; ++y) {
        std::uint16_t* row = px.data() + static_cast<std::size_t>(y) * w;
        const auto kind = r.u8();
        if (!r.ok || kind > 1 || (kind == 0 && y == 0)) return false;
        if (kind == 0) { std::copy(row - w, row, row); continue; }
        int x = 0;
        for (int k = r.u16(); k > 0; --k) {
            const int n = r.u16(); const std::uint16_t c = r.u16();
            if (!r.ok || n == 0 || x + n > w) return false;
            std::fill(row + x, row + x + n, c);
            x += n;
        }
        if (x != w) return false;
    }
    if (!r.end()) return false;
    out.swap(px);
    return true;
}

// ---------------------------------------------------------------- Caller
void Caller::send() { port_.write(frame_.data(), frame_.size()); at_ = clock_(); }
void Caller::request(Type type, std::vector<std::uint8_t> payload, int retries) {
    Frame f;
    f.type = type_ = type;
    f.seq = ++seq_;
    f.payload = std::move(payload);
    frame_ = encodeFrame(f);
    tries_ = 0; limit_ = retries; waiting_ = false; pending_ = true;
    send();
}
Caller::Poll Caller::poll(Reply& out) {
    if (!pending_) return Poll::Lost;
    std::uint8_t buf[256];
    std::size_t n;
    while ((n = port_.read(buf, sizeof buf)) > 0) dec_.push(buf, n);
    Frame f;
    while (dec_.next(f)) {
        if (f.type == Type::Abort) { pending_ = false; return Poll::Aborted; }
        if (f.type != Type::Result || f.seq != seq_ || f.payload.size() < 2 || f.payload[0] != static_cast<std::uint8_t>(type_)) continue;
        const std::uint8_t code = f.payload[1];
        if (code == static_cast<std::uint8_t>(Code::Wait)) { waiting_ = true; tries_ = 0; at_ = clock_(); continue; }
        if (code > static_cast<std::uint8_t>(Code::Error)) continue;
        out.code = static_cast<Code>(code);
        out.data.assign(f.payload.begin() + 2, f.payload.end());
        pending_ = false;
        return Poll::Reply;
    }
    if (clock_() - at_ < (waiting_ ? WaitMs : RetryMs)) return Poll::Busy;
    if (!waiting_) {
        if (++tries_ > limit_) { pending_ = false; return Poll::Lost; }
        ++total_;
    }
    waiting_ = false;
    send();
    return Poll::Busy;
}
void Caller::abort() {
    Frame f;
    f.type = Type::Abort; f.seq = seq_;
    const std::string why = "Break";
    f.payload.assign(why.begin(), why.end());
    const auto b = encodeFrame(f);
    port_.write(b.data(), b.size());
    pending_ = false;
}

// ---------------------------------------------------------------- Transmit
Outgoing outgoing(mainmem::Packed item) {
    Outgoing o;
    o.size = static_cast<std::uint32_t>(item.data.size());
    o.item = std::move(item);
    return o;
}
files::Status outgoingTree(files::FileSystem& fs, const std::vector<std::string>& paths, std::vector<Outgoing>& out) {
    for (const std::string& p : paths) {
        std::vector<smem::TreeItem> items;
        const files::Status st = smem::walk(fs, p, items);
        if (st != files::Status::Ok) return st;
        for (const smem::TreeItem& i : items) {
            // I file interni e i nomi che l'altro lato rifiuterebbe restano qui.
            if (!smem::safePath(i.path) || smem::leftoverFile(i.path)) continue;
            Outgoing o;
            o.kind = i.folder ? Outgoing::Kind::Folder : Outgoing::Kind::File;
            o.path = i.path; o.size = i.size;
            out.push_back(std::move(o));
        }
    }
    return files::Status::Ok;
}
Transmit::Transmit(Port& port, Clock clock, files::FileSystem* fs, std::vector<Outgoing> items, Hello self)
    : port_(port), caller_(port, std::move(clock)), fs_(fs), items_(std::move(items)), self_(std::move(self)) {
    for (const Outgoing& o : items_) totalBytes_ += o.size;
}
Transmit::~Transmit() = default;
bool Transmit::fail(std::string why) {
    status_ = Status::Failed; error_ = std::move(why); phase_ = Phase::Finished; reader_.reset();
    return true;
}
void Transmit::cancelled() {
    if (status_ != Status::Running) return;
    caller_.abort();
    (void)fail("Break: interrotto");
}
void Transmit::next(bool wasSent) {
    if (at_ < items_.size()) itemBase_ += items_[at_].size;
    doneBytes_ = itemBase_;
    if (wasSent) ++sent_; else ++skipped_;
    ++at_;
    reader_.reset();
    phase_ = Phase::Start;
}
void Transmit::offerFile(bool restart) {
    std::vector<std::uint8_t> p = pathPayload(items_[at_].path);
    codec::Writer w{p};
    w.u32(items_[at_].size); w.u32(crc_); w.u8(restart ? 1 : 0);
    caller_.request(Type::Put, std::move(p));
    asked_ = true;
}
void Transmit::begin() {
    const Outgoing& o = items_[at_];
    pos_ = 0; checked_ = 0; crc_ = 0; asked_ = false;
    switch (o.kind) {
    case Outgoing::Kind::Unlock: caller_.request(Type::Unlock, {}); phase_ = Phase::End; break;
    case Outgoing::Kind::Folder: caller_.request(Type::MkDir, pathPayload(o.path)); phase_ = Phase::End; break;
    case Outgoing::Kind::Item: {
        std::vector<std::uint8_t> p;
        codec::Writer w{p};
        w.u16(static_cast<std::uint16_t>(o.item.item.kind)); w.u16(o.item.item.number); w.str(o.item.name); w.u16(o.item.version);
        crc_ = storage::crc32(o.item.data.data(), o.item.data.size());
        w.u32(static_cast<std::uint32_t>(o.item.data.size())); w.u32(crc_);
        caller_.request(Type::Item, std::move(p));
        phase_ = Phase::Offer;
        break;
    }
    case Outgoing::Kind::File: phase_ = Phase::Checksum; break;
    }
}
bool Transmit::sendChunk() {
    const Outgoing& o = items_[at_];
    std::vector<std::uint8_t> p;
    codec::Writer{p}.u32(static_cast<std::uint32_t>(pos_));
    const std::size_t n = std::min<std::size_t>(ChunkBytes, o.size - pos_);
    if (o.kind == Outgoing::Kind::Item) {
        p.insert(p.end(), o.item.data.begin() + static_cast<std::ptrdiff_t>(pos_), o.item.data.begin() + static_cast<std::ptrdiff_t>(pos_ + n));
    } else {
        p.resize(4 + n);
        for (std::size_t have = 0; have < n;) {
            std::size_t got = 0;
            if (reader_->read(p.data() + 4 + have, n - have, got) != files::Status::Ok || got == 0) { caller_.abort(); return !fail(errorText("Transmit ERROR")); }
            have += got;
        }
    }
    caller_.request(Type::Data, std::move(p));
    pos_ += n;
    return true;
}
bool Transmit::step(step::Budget& budget) {
    while (status_ == Status::Running) {
        if (phase_ == Phase::Hello && !asked_) {
            std::vector<std::uint8_t> p;
            encode(self_, p);
            caller_.request(Type::Hello, std::move(p), HelloRetries);
            asked_ = true;
        }
        if (phase_ == Phase::Start) {
            if (at_ >= items_.size()) { caller_.request(Type::End, {}); phase_ = Phase::Bye; }
            else begin();
        }
        if (phase_ == Phase::Checksum || phase_ == Phase::Resume) {
            // Checksum: il CRC di tutto il file. Resume: salta la parte che l'altro lato ha gia'
            // e controlla che sia la stessa; il lettore resta li' per i dati che seguono.
            const Outgoing& o = items_[at_];
            const bool whole = phase_ == Phase::Checksum;
            if (!reader_) {
                if (!fs_ || fs_->openRead(o.path, reader_) != files::Status::Ok) { caller_.abort(); return fail(errorText("Transmit ERROR")); }
                checked_ = 0;
                (whole ? crc_ : resumeCrc_) = 0;
            }
            const std::size_t goal = whole ? o.size : resumeAt_;
            std::uint32_t& crc = whole ? crc_ : resumeCrc_;
            std::uint8_t buf[512];
            while (checked_ < goal) {
                std::size_t got = 0;
                if (reader_->read(buf, std::min(sizeof buf, goal - checked_), got) != files::Status::Ok || got == 0) { caller_.abort(); return fail(errorText("Transmit ERROR")); }
                crc = storage::crc32(buf, got, crc);
                checked_ += got;
                if (checked_ % 8192 == 0 && !budget.consume()) return false;
            }
            if (whole) { reader_.reset(); offerFile(false); phase_ = Phase::Offer; }
            else if (resumeCrc_ != partCrc_) { reader_.reset(); offerFile(true); phase_ = Phase::Offer; }
            else { pos_ = resumeAt_; doneBytes_ = itemBase_ + pos_; phase_ = Phase::Data; asked_ = false; }
        }
        if (phase_ == Phase::Data && !asked_) {
            asked_ = true;
            if (pos_ >= items_[at_].size) { caller_.request(Type::End, {}); phase_ = Phase::End; }
            else if (!sendChunk()) return true;
        }
        Caller::Reply r;
        switch (caller_.poll(r)) {
        case Caller::Poll::Busy: return false;
        case Caller::Poll::Aborted: return fail("Break: interrotto dall'altro lato");
        case Caller::Poll::Lost:
            if (phase_ == Phase::Bye) { status_ = Status::Done; return true; }   // tutto confermato: manca solo il saluto
            noPeer_ = phase_ == Phase::Hello;
            return fail(errorText(noPeer_ ? "Transmit ERROR" : "Com ERROR"));
        case Caller::Poll::Reply: break;
        }
        if (r.code == Code::Error) { caller_.abort(); return fail(r.data.empty() ? errorText("Receive ERROR") : r.text()); }   // l'altro lato smette di aspettare
        if (r.code == Code::Stop) return fail("Break: fermato sull'altro lato");
        switch (phase_) {
        case Phase::Hello:
            if (!decode(peer_, r.data.data(), r.data.size())) return fail(errorText("Com ERROR"));
            phase_ = Phase::Start; asked_ = false;
            break;
        case Phase::Offer: {
            if (r.code == Code::Skip) { next(false); break; }
            if (items_[at_].kind == Outgoing::Kind::File) {
                codec::Reader c{r.data.data(), r.data.size()};
                resumeAt_ = c.u32(); partCrc_ = c.u32();
                if (!c.ok || resumeAt_ > items_[at_].size) return fail(errorText("Com ERROR"));
                reader_.reset();
                phase_ = Phase::Resume;
                continue;
            }
            pos_ = 0;
            phase_ = Phase::Data; asked_ = false;
            break;
        }
        case Phase::Data: doneBytes_ = itemBase_ + pos_; asked_ = false; break;
        case Phase::End: next(r.code == Code::Ok); break;
        case Phase::Bye: status_ = Status::Done; doneBytes_ = totalBytes_; return true;
        default: break;
        }
        if (!budget.consume()) return false;
    }
    return true;
}

// ---------------------------------------------------------------- Responder
class Responder::Replay final : public Port {
public:
    Replay(Port& base, std::vector<std::uint8_t> head) : base_(base), head_(std::move(head)) {}
    std::size_t read(std::uint8_t* buf, std::size_t max) override {
        if (at_ >= head_.size()) return base_.read(buf, max);
        const std::size_t n = std::min(max, head_.size() - at_);
        std::copy_n(head_.begin() + static_cast<std::ptrdiff_t>(at_), n, buf);
        at_ += n;
        return n;
    }
    void write(const std::uint8_t* data, std::size_t size) override { base_.write(data, size); }
    bool connected() override { return base_.connected(); }
private:
    Port& base_;
    std::vector<std::uint8_t> head_;
    std::size_t at_{0};
};
Responder::Responder(Port& port, Clock clock, Environment env) : port_(port), clock_(std::move(clock)), env_(std::move(env)) { lastAt_ = clock_(); }
Responder::~Responder() { closeIncoming(); }
void Responder::closeIncoming() {
    if (writer_) { (void)writer_->close(); writer_.reset(); }  // il .part resta per la ripresa
    incoming_ = Incoming::None;
    item_ = {};
    expected_ = received_ = 0;
}
void Responder::cancelled() {
    if (status_ != Status::Running) return;
    if (v1_) v1_->cancelled();
    else if (hello_ && !env_.screenOnly) {
        Frame f;
        f.type = Type::Abort; f.seq = lastSeq_;
        const auto b = encodeFrame(f);
        port_.write(b.data(), b.size());
    }
    closeIncoming();
    status_ = Status::Failed;
    error_ = "Break: interrotto";
}
void Responder::reply(Code c, const std::vector<std::uint8_t>& data) {
    Frame f;
    f.type = Type::Result; f.seq = request_.seq;
    f.payload = {static_cast<std::uint8_t>(request_.type), static_cast<std::uint8_t>(c)};
    f.payload.insert(f.payload.end(), data.begin(), data.end());
    const auto bytes = encodeFrame(f);
    port_.write(bytes.data(), bytes.size());
    if (c == Code::Wait) return;                              // la richiesta torna: va riesaminata
    haveLast_ = true;
    lastSeq_ = request_.seq; lastType_ = request_.type;
    lastCrc_ = storage::crc32(request_.payload.data(), request_.payload.size());
    lastReply_ = bytes;
}
void Responder::replyError(const std::string& text) {
    refused_ = text;
    const std::string t = text.substr(0, 200);
    reply(Code::Error, std::vector<std::uint8_t>(t.begin(), t.end()));
}
void Responder::replyStatus(files::Status st) {
    if (st == files::Status::Ok) reply(Code::Ok);
    else if (st == files::Status::Full) replyError("Memory Full: microSD piena");
    else replyError(std::string("Receive ERROR: ") + files::statusMessage(st));
}
void Responder::answer(mainmem::CopyPlan::Answer a) { if (question_ != Question::None) answer_ = a; }
bool Responder::ask(Question q, const std::string& subject, bool& yes) {
    using Answer = mainmem::CopyPlan::Answer;
    if (question_ != q || subject_ != subject) { question_ = q; subject_ = subject; answer_ = Answer::None; }
    if (answer_ == Answer::None) { reply(Code::Wait); return false; }
    const Answer a = answer_;
    question_ = Question::None; subject_.clear(); answer_ = Answer::None;
    if (a == Answer::Stop) {
        reply(Code::Stop);
        status_ = Status::Failed; error_ = "Break: interrotto";
        return false;
    }
    yes = a == Answer::Yes;
    return true;
}
bool Responder::checksum(const std::string& path, std::uint32_t& crc, std::size_t& size) {
    if (!job_ || job_->path != path) {
        job_ = std::make_unique<Job>();
        job_->path = path;
        job_->status = env_.fs->openRead(path, job_->reader);
        job_->finished = job_->status != files::Status::Ok;
    }
    if (!job_->finished) { reply(Code::Wait); return false; }
    crc = job_->status == files::Status::Ok ? job_->crc : 0;
    size = job_->status == files::Status::Ok ? job_->size : 0;
    job_.reset();
    return true;
}
void Responder::runJob(step::Budget& budget) {
    while (job_ && !job_->finished) {
        std::uint8_t buf[512];
        for (int k = 0; k < 16 && !job_->finished; ++k) {
            std::size_t got = 0;
            job_->status = job_->reader->read(buf, sizeof buf, got);
            if (job_->status != files::Status::Ok || got == 0) { job_->finished = true; job_->reader.reset(); break; }
            job_->crc = storage::crc32(buf, got, job_->crc);
            job_->size += got;
        }
        if (!budget.consume()) return;
    }
}
void Responder::onItem(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    mainmem::Packed p;
    const std::uint16_t kind = r.u16(), number = r.u16();
    p.name = r.str(mainmem::MaxNameBytes); p.version = r.u16();
    const std::uint32_t length = r.u32(), crc = r.u32();
    if (!r.end() || !env_.ws) { replyError(errorText("Com ERROR")); return; }
    if (!mainmem::validItem(kind, number)) { ++skipped_; reply(Code::Skip); return; }   // voce di un firmware piu' nuovo
    p.item = {static_cast<mainmem::Kind>(kind), number};
    if (length > MaxItemBytes) { replyError(errorText("Invalid Data Size")); return; }
    current_ = p.name;
    const mainmem::KindInfo* info = mainmem::kindInfo(kind);
    if (p.version > info->version) { ++skipped_; reply(Code::Skip); return; }
    // Prima il posto, poi la domanda: non si chiede di sostituire cio' che non entra.
    if (!mainmem::fits(*env_.ws, p.item, length, env_.capacity)) {
        replyError(mainmem::resultMessage(mainmem::Result::MemoryFull));
        status_ = Status::Failed; error_ = mainmem::resultMessage(mainmem::Result::MemoryFull);
        return;
    }
    if (info->overwrite && mainmem::present(*env_.ws, p.item)) {
        bool yes = false;
        if (!ask(Question::Overwrite, mainmem::itemName(*env_.ws, p.item), yes)) return;
        if (!yes) { ++skipped_; reply(Code::Skip); return; }
    }
    closeIncoming();
    incoming_ = Incoming::Item;
    item_ = std::move(p);
    item_.data.clear();
    crc_ = crc; running_ = 0; expected_ = length; received_ = 0;
    reply(Code::Ok);
}
void Responder::onPut(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    const std::string path = r.str(smem::MaxPathBytes);
    const std::uint32_t size = r.u32(), crc = r.u32();
    const std::uint8_t restart = r.u8();
    if (!r.end() || restart > 1) { replyError(errorText("Com ERROR")); return; }
    if (size > MaxFileBytes) { replyError(errorText("Invalid Data Size")); return; }
    if (!smem::safePath(path) || smem::leftoverFile(path)) { replyError("Invalid Name: percorso non ammesso"); return; }
    files::FileSystem& fs = *env_.fs;
    if (const files::Status st = fs.status(); st != files::Status::Ok) { replyStatus(st); return; }
    current_ = path;
    files::Entry old;
    const bool exists = fs.stat(path, old) == files::Status::Ok;
    if (exists && old.directory) { replyError("Invalid Name: c'e' una cartella con questo nome"); return; }
    // La domanda gia' fatta non rilegge il file.
    if (exists && !(question_ == Question::Overwrite && subject_ == path)) {
        std::uint32_t have = 0; std::size_t n = 0;
        if (old.size == size) {
            if (!checksum(path, have, n)) return;
            if (n == size && have == crc) { ++skipped_; reply(Code::Skip); return; }   // e' gia' lo stesso file
        }
    }
    if (exists) {
        bool yes = false;
        if (!ask(Question::Overwrite, path, yes)) return;
        if (!yes) { ++skipped_; reply(Code::Skip); return; }
        answer_ = mainmem::CopyPlan::Answer::Yes;             // la ripresa qui sotto puo' chiedere altri giri
        question_ = Question::Overwrite; subject_ = path;
    }
    const std::string part = partPath(crc);
    std::uint32_t partCrc = 0; std::size_t partSize = 0;
    files::Entry pe;
    if (fs.stat(part, pe) == files::Status::Ok) {
        if (restart || pe.size > size) (void)fs.remove(part);
        else if (pe.size) { if (!checksum(part, partCrc, partSize)) return; }
    }
    question_ = Question::None; subject_.clear(); answer_ = mainmem::CopyPlan::Answer::None;
    std::uint64_t room = 0;
    const files::Status sp = smem::withOptimize(fs, [&] { const files::Status st = fs.freeSpace(room); return st != files::Status::Ok ? st : room < size - partSize ? files::Status::Full : files::Status::Ok; });
    if (sp != files::Status::Ok) {
        replyStatus(sp);
        if (sp == files::Status::Full) { status_ = Status::Failed; error_ = "Memory Full: microSD piena"; }
        return;
    }
    closeIncoming();
    files::Status st = fs.makeDirs("PICOCALC/LINK");
    if (st == files::Status::Ok) st = partSize ? fs.openAppend(part, writer_) : fs.openWrite(part, writer_);
    if (st != files::Status::Ok) { replyStatus(st); return; }
    incoming_ = Incoming::File;
    path_ = path; part_ = part;
    crc_ = crc; running_ = partCrc; expected_ = size; received_ = durable_ = partSize;
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    w.u32(static_cast<std::uint32_t>(partSize)); w.u32(partCrc);
    reply(Code::Ok, out);
}
void Responder::onData(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    const std::uint32_t at = r.u32();
    const std::size_t n = r.ok ? f.payload.size() - 4 : 0;
    if (incoming_ == Incoming::None || !r.ok || at != received_ || received_ + n > expected_) { replyError(errorText("Invalid Data Number")); return; }
    const std::uint8_t* d = f.payload.data() + 4;
    if (incoming_ == Incoming::Item) item_.data.insert(item_.data.end(), d, d + n);
    else {
        files::Status st = writer_->write(d, n);
        if (st == files::Status::Ok && received_ + n - durable_ >= DurableBytes) {
            // Chiudere e riaprire scrive la dimensione nella cartella: la ripresa parte da qui.
            st = writer_->close();
            writer_.reset();
            if (st == files::Status::Ok) st = env_.fs->openAppend(part_, writer_);
            durable_ = received_ + n;
        }
        if (st != files::Status::Ok) { closeIncoming(); replyStatus(st); return; }
    }
    running_ = storage::crc32(d, n, running_);
    received_ += n;
    totalReceived_ += static_cast<std::uint32_t>(n);
    reply(Code::Ok);
}
void Responder::onEnd(const Frame&) {
    if (incoming_ == Incoming::None) {                        // fine della sessione
        reply(Code::Ok);
        status_ = Status::Done;
        return;
    }
    if (received_ != expected_ || running_ != crc_) {
        if (incoming_ == Incoming::File) { closeIncoming(); (void)env_.fs->remove(part_); }
        closeIncoming();
        replyError("Data ERROR: CRC errato");
        return;
    }
    if (incoming_ == Incoming::Item) {
        const mainmem::Result res = mainmem::decode(*env_.ws, item_.item, item_.version, item_.data.data(), item_.data.size());
        closeIncoming();
        if (res == mainmem::Result::Newer) { ++skipped_; reply(Code::Skip); return; }
        if (res != mainmem::Result::Ok) { replyError(mainmem::resultMessage(res)); return; }
        changedWs_ = true;
    } else {
        files::Status st = files::Status::Ok;
        if (writer_) { st = writer_->close(); writer_.reset(); }
        if (st == files::Status::Ok) {                        // riletto dalla scheda, come writeAtomic
            std::uint32_t crc = 0; std::size_t size = 0;
            if (!checksum(part_, crc, size)) return;
            if (crc != crc_ || size != expected_) { (void)env_.fs->remove(part_); st = files::Status::IoError; }
        }
        const std::string path = path_, part = part_;
        closeIncoming();
        if (st == files::Status::Ok) st = env_.fs->makeDirs(path.substr(0, path.rfind('/')));
        if (st == files::Status::Ok) st = files::adoptFile(*env_.fs, part, path);
        if (st != files::Status::Ok) { replyStatus(st); return; }
    }
    ++applied_;
    reply(Code::Ok);
}
void Responder::onList(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    const std::string path = r.str(smem::MaxPathBytes);
    const std::uint32_t from = r.u32();
    if (!r.end() || !(path == smem::Root || smem::safePath(path))) { replyError("Invalid Name: percorso non ammesso"); return; }
    std::vector<smem::Entry> list;
    bool truncated = false;
    if (const files::Status st = smem::listFolder(*env_.fs, path, list, truncated); st != files::Status::Ok) { replyStatus(st); return; }
    std::vector<std::uint8_t> out(4);                         // u16 voci, u8 altre, u8 troncata; poi le voci
    codec::Writer w{out};
    std::uint16_t count = 0;
    std::size_t k = from;
    for (; k < list.size() && out.size() + 7 + list[k].name.size() <= MaxPayload - 2; ++k, ++count) { w.u8(list[k].folder() ? 1 : 0); w.u32(list[k].size); w.str(list[k].name); }
    out[0] = static_cast<std::uint8_t>(count); out[1] = static_cast<std::uint8_t>(count >> 8);
    out[2] = k < list.size() ? 1 : 0; out[3] = truncated ? 1 : 0;
    reply(Code::Ok, out);
}
void Responder::onGet(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    const std::string path = r.str(smem::MaxPathBytes);
    const std::uint32_t at = r.u32();
    if (!r.end() || !smem::safePath(path)) { replyError("Invalid Name: percorso non ammesso"); return; }
    files::Entry e;
    if (const files::Status st = env_.fs->stat(path, e); st != files::Status::Ok || e.directory) { replyStatus(st == files::Status::Ok ? files::Status::NotFound : st); return; }
    if (at > e.size) { replyError(errorText("Invalid Data Number")); return; }
    // Letture in ordine: lo stesso lettore serve tutto il file (path_ e' libero, nessun dato in arrivo).
    if (!job_ || job_->path != "GET " + path || job_->size != at) {
        job_ = std::make_unique<Job>();
        job_->path = "GET " + path;
        job_->finished = true;                                // non e' un'impronta: runJob lo salta
        if (const files::Status st = env_.fs->openRead(path, job_->reader); st != files::Status::Ok) { job_.reset(); replyStatus(st); return; }
        std::uint8_t skip[512];
        while (job_->size < at) {
            std::size_t got = 0;
            const files::Status st = job_->reader->read(skip, std::min<std::size_t>(sizeof skip, at - job_->size), got);
            if (st != files::Status::Ok || got == 0) { job_.reset(); replyStatus(st == files::Status::Ok ? files::Status::IoError : st); return; }
            job_->size += got;
        }
    }
    std::vector<std::uint8_t> out;
    codec::Writer{out}.u32(e.size);
    const std::size_t n = std::min<std::size_t>(MaxPayload - 2 - 4, e.size - at);
    out.resize(4 + n);
    for (std::size_t have = 0; have < n;) {
        std::size_t got = 0;
        const files::Status st = job_->reader->read(out.data() + 4 + have, n - have, got);
        if (st != files::Status::Ok || got == 0) { job_.reset(); replyStatus(st == files::Status::Ok ? files::Status::IoError : st); return; }
        have += got;
    }
    job_->size = at + n;
    current_ = path;
    reply(Code::Ok, out);
}
void Responder::onDelete(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    const std::string path = r.str(smem::MaxPathBytes);
    if (!r.end() || !smem::safePath(path)) { replyError("Invalid Name: percorso non ammesso"); return; }
    files::Entry e;
    if (const files::Status st = env_.fs->stat(path, e); st != files::Status::Ok) { replyStatus(st); return; }
    bool yes = false;
    if (!ask(Question::Delete, path, yes)) return;
    if (!yes) { reply(Code::Skip); return; }
    smem::RemoveTree task(*env_.fs, {path});
    step::Budget unlimited;
    while (!task.step(unlimited)) {}
    replyStatus(task.status());
}
void Responder::onScreen(const Frame& f) {
    codec::Reader r{f.payload.data(), f.payload.size()};
    const std::uint32_t at = r.u32(), seen = r.u32();
    if (!r.end() || !env_.screen) { replyError(errorText("Com ERROR")); return; }
    if (at == 0) {
        const std::uint16_t* px = env_.screen();
        if (!px) { reply(Code::Wait); return; }
        screen_ = encodeScreen(px, ScreenSide, ScreenSide, ScreenSide);
        screenCrc_ = storage::crc32(screen_.data(), screen_.size());
    }
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    if (at == 0 && seen == screenCrc_) { w.u32(0); w.u32(screenCrc_); reply(Code::Ok, out); return; }   // niente di nuovo
    if (at > screen_.size()) { replyError(errorText("Invalid Data Number")); return; }
    w.u32(static_cast<std::uint32_t>(screen_.size())); w.u32(screenCrc_);
    const std::size_t n = std::min<std::size_t>(MaxPayload - 2 - 8, screen_.size() - at);
    out.insert(out.end(), screen_.begin() + static_cast<std::ptrdiff_t>(at), screen_.begin() + static_cast<std::ptrdiff_t>(at + n));
    reply(Code::Ok, out);
}
void Responder::handle(const Frame& f) {
    request_ = f;
    if (haveLast_ && f.seq == lastSeq_ && f.type == lastType_ && storage::crc32(f.payload.data(), f.payload.size()) == lastCrc_) {
        port_.write(lastReply_.data(), lastReply_.size());    // risposta persa: la stessa, senza rifare niente
        return;
    }
    if (f.type == Type::Hello) {
        Hello h;
        if (!decode(h, f.payload.data(), f.payload.size())) { replyError(errorText("Com ERROR")); return; }
        closeIncoming();
        job_.reset();
        question_ = Question::None;
        peer_ = std::move(h);
        hello_ = true;
        std::uint64_t room = 0;
        if (env_.fs && !env_.exam && !env_.screenOnly && env_.fs->status() == files::Status::Ok) (void)env_.fs->freeSpace(room);
        Hello me = env_.self;
        me.freeKb = static_cast<std::uint32_t>(std::min<std::uint64_t>(room / 1024, 0xFFFFFFFFu));
        me.caps = env_.exam ? CapUnlock : (env_.screen ? CapScreen : 0) | (env_.screenOnly ? 0 : (env_.ws ? CapItems : 0) | (env_.fs ? CapFiles | CapResume : 0) | CapUnlock);
        std::vector<std::uint8_t> out;
        encode(me, out);
        reply(Code::Ok, out);
        return;
    }
    if (!hello_) return;                                      // prima ci si presenta
    if (env_.exam) {
        // β-3: UNLOCK o un invio qualsiasi da un'altra PicoCalc termina Examination; niente altro.
        const bool data = f.type == Type::Item || f.type == Type::Put || f.type == Type::MkDir;
        if (f.type == Type::Unlock || data) { reply(f.type == Type::Unlock ? Code::Ok : Code::Stop); unlocked_ = true; status_ = Status::Done; }
        else if (f.type == Type::End) reply(Code::Ok);
        else replyError("Examination: trasferimento non disponibile durante l'esame");
        return;
    }
    if (f.type == Type::Screen) { onScreen(f); return; }
    if (env_.screenOnly) { replyError("Com ERROR: sulla PicoCalc aprire Link, RECV"); return; }
    const bool needsFiles = f.type == Type::List || f.type == Type::Get || f.type == Type::Put || f.type == Type::MkDir || f.type == Type::Delete;
    if (needsFiles && !env_.fs) { replyStatus(files::Status::NoCard); return; }
    switch (f.type) {
    case Type::Item: onItem(f); break;
    case Type::Put: onPut(f); break;
    case Type::Data: onData(f); break;
    case Type::End: onEnd(f); break;
    case Type::List: onList(f); break;
    case Type::Get: onGet(f); break;
    case Type::Delete: onDelete(f); break;
    case Type::MkDir: {
        codec::Reader r{f.payload.data(), f.payload.size()};
        const std::string path = r.str(smem::MaxPathBytes);
        if (!r.end() || !smem::safePath(path)) { replyError("Invalid Name: percorso non ammesso"); break; }
        replyStatus(env_.fs->makeDirs(path));
        break;
    }
    case Type::Unlock: reply(Code::Ok); break;                // non e' in Examination: niente da fare
    default: break;
    }
}
bool Responder::step(step::Budget& budget) {
    while (status_ == Status::Running) {
        if (v1_) {
            if (!v1_->step(budget)) return false;
            status_ = v1_->status(); error_ = v1_->error();
            return true;
        }
        runJob(budget);
        std::uint8_t buf[256];
        std::size_t n;
        while ((n = port_.read(buf, sizeof buf)) > 0) dec_.push(buf, n);
        Frame f;
        if (!dec_.next(f)) {
            if (env_.screenOnly || question_ != Question::None) { lastAt_ = clock_(); return false; }
            if (clock_() - lastAt_ >= ReceiveTimeoutMs) {
                closeIncoming();
                status_ = Status::Failed; error_ = errorText("Receive ERROR");
                return true;
            }
            return false;
        }
        lastAt_ = clock_();
        if (f.type == Type::Begin && !hello_ && !env_.exam && !env_.screenOnly) {
            // Un trasferimento v1 (pacchetto intero): da qui in poi se ne occupa il ricevitore di sempre.
            replay_ = std::make_unique<Replay>(port_, encodeFrame(f));
            v1_ = std::make_unique<Receiver>(*replay_, clock_);
            continue;
        }
        if (f.type == Type::Abort) {
            closeIncoming();
            if (env_.screenOnly) { hello_ = false; continue; }
            // Chi trasmette si ferma dopo un nostro errore: qui si dice quello, non «Break».
            status_ = Status::Failed; error_ = refused_.empty() ? "Break: interrotto dall'altro lato" : refused_;
            return true;
        }
        refused_.clear();
        handle(f);
        if (!budget.consume()) return status_ != Status::Running;
    }
    return true;
}

// ---------------------------------------------------------------- finestra USB, messaggi
bool ConnectionWatch::update(bool configured, bool busy, std::uint32_t now) noexcept {
    if (!configured) { was_ = false; if (now >= BootGraceMs) seenAbsent_ = true; return false; }
    if (was_) return false;
    was_ = true;                                              // questo collegamento e' stato visto, anche se occupati
    return seenAbsent_ && !busy;
}
const char* errorText(const char* code) noexcept {
    static const struct { const char* code; const char* text; } k[] = {
        {"USB Connect ERROR", "USB Connect ERROR: collegamento USB non riuscito, controllare il cavo"},
        {"Com ERROR", "Com ERROR: comunicazione interrotta, controllare il cavo"},
        {"Transmit ERROR", "Transmit ERROR: l'altro lato non riceve; aprire RECV prima di TRANSMIT"},
        {"Receive ERROR", "Receive ERROR: nessun dato ricevuto"},
        {"Invalid Data Size", "Invalid Data Size: dati troppo grandi"},
        {"Invalid Data Number", "Invalid Data Number: blocco di dati fuori posto"}};
    for (const auto& e : k) if (std::strcmp(e.code, code) == 0) return e.text;
    return "Com ERROR";
}
} // namespace fx::link
