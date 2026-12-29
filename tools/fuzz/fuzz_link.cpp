// v1.17.0 — Fuzzing del protocollo di Link: decodificatore a flusso (rumore,
// trame troncate, CRC sbagliati), pacchetti .pclink e un trasferimento
// guidato dai byte del "PC" (ricevitore e mittente). Primo byte: modo.
// v1.31.0: modi 4-7, Link v2: il telecomando del PC (Responder) e l'invio (Transmit) con risposte
// a caso, le trame scelte dai byte, lo schermo RLE. Niente si scrive fuori da PICOCALC.
#include "file_store.hpp"
#include "link_protocol.hpp"
#include "link_session.hpp"
#include "memsys_fixture.hpp"
#include <cstdio>
#include <cstdlib>
using namespace fx;
namespace {
void v2(std::uint8_t mode, const std::uint8_t* p, std::size_t m) {
    link::LoopPort dev, pc;
    link::connect(dev, pc);
    std::uint32_t now = 0;
    const link::Clock clock = [&now] { return now; };
    if (mode == 7) {
        std::vector<std::uint16_t> px;
        if (link::decodeScreen(p, m, 32, 16, px)) {
            const auto again = link::encodeScreen(px.data(), 32, 32, 16);
            std::vector<std::uint16_t> back;
            if (!link::decodeScreen(again.data(), again.size(), 32, 16, back) || back != px) { std::fprintf(stderr, "SCREEN\n"); std::abort(); }
        }
        link::Hello h;
        (void)link::decode(h, p, m);
        return;
    }
    files::RamFileSystem fs;
    const std::uint8_t keep[] = {'x'};
    (void)fs.makeDirs("PICOCALC/PICT"); (void)fs.makeDirs("FOTO");
    (void)files::writeAtomic(fs, "FOTO/A", keep, 1); (void)files::writeAtomic(fs, "PICOCALC/PICT/B.txt", keep, 1);
    Workspace ws;
    if (mode == 6) {                                          // il mittente riceve i byte come risposte
        static const auto src = fixture::filled();
        std::vector<link::Outgoing> items{link::outgoing(mainmem::pack(*src, {mainmem::Kind::Matrix, 0}))};
        (void)link::outgoingTree(fs, {"PICOCALC/PICT"}, items);
        link::Transmit tx(dev, clock, &fs, items, link::Hello{});
        std::size_t i = 0;
        for (int k = 0; k < 200 && tx.status() == link::Status::Running; ++k) {
            step::Budget b(4, 0, nullptr);
            (void)tx.step(b);
            link::Decoder dec;                                // risposta con la sequenza giusta e dati a caso
            dec.push(pc.inbox.data(), pc.inbox.size());
            pc.inbox.clear();
            link::Frame f;
            while (dec.next(f)) {
                const std::size_t len = i < m ? std::min<std::size_t>(p[i] % 16, m - i - 1) : 0;
                std::vector<std::uint8_t> r{static_cast<std::uint8_t>(f.type), static_cast<std::uint8_t>(i < m ? p[i] >> 5 : 0)};
                if (i < m) { r.insert(r.end(), p + i + 1, p + i + 1 + len); i += len + 1; }
                const auto raw = link::encodeFrame({link::Type::Result, f.seq, r});
                pc.write(raw.data(), raw.size());
            }
            now += 300;
        }
        tx.cancelled();
        return;
    }
    link::Environment env;
    env.ws = &ws; env.fs = &fs; env.capacity = 64 * 1024; env.exam = mode == 5 && m && (p[0] & 1);
    static const std::vector<std::uint16_t> screen(320 * 320, 7);
    env.screen = [] { return screen.data(); };
    link::Responder rx(dev, clock, env);
    std::uint16_t seq = 0;
    auto send = [&](link::Type t, std::vector<std::uint8_t> payload) { const auto f = link::encodeFrame({t, ++seq, std::move(payload)}); pc.write(f.data(), f.size()); };
    if (mode == 5) { std::vector<std::uint8_t> h; link::encode(link::Hello{}, h); send(link::Type::Hello, h); }
    std::size_t i = 0;
    for (int k = 0; k < 120 && rx.status() == link::Status::Running; ++k) {
        if (mode == 4) { if (i < m) { const std::size_t len = std::min<std::size_t>(64, m - i); pc.write(p + i, len); i += len; } }
        else if (i + 1 < m) {                                 // tipo, lunghezza, dati: trame ben formate
            const std::size_t len = std::min<std::size_t>(p[i + 1], m - i - 2);
            send(static_cast<link::Type>(p[i] % 18), {p + i + 2, p + i + 2 + len});
            i += len + 2;
        }
        step::Budget b(8, 0, nullptr);
        (void)rx.step(b);
        if (rx.question() != link::Responder::Question::None) rx.answer(k % 3 == 0 ? mainmem::CopyPlan::Answer::No : mainmem::CopyPlan::Answer::Yes);
        now += 100;
        pc.inbox.clear();
    }
    rx.cancelled();
    files::Entry e;
    if (fs.stat("FOTO/A", e) != files::Status::Ok) { std::fprintf(stderr, "FUORI DA PICOCALC\n"); std::abort(); }
    std::vector<files::Entry> root;
    if (fs.list("", root) == files::Status::Ok && root.size() != 2) { std::fprintf(stderr, "SCRITTO FUORI\n"); std::abort(); }
}
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    const std::uint8_t mode = d[0] % 8;
    const std::uint8_t* p = d + 1;
    const std::size_t m = n - 1;
    if (mode >= 4) { v2(mode, p, m); return 0; }
    if (mode == 0) {
        link::Decoder dec;
        std::size_t i = 0, step = 1 + (n % 7);
        link::Frame f;
        while (i < m) {
            const std::size_t k = std::min(step, m - i);
            dec.push(p + i, k);
            i += k;
            while (dec.next(f)) {
                const auto again = link::encodeFrame(f);
                link::Decoder d2;
                d2.push(again.data(), again.size());
                link::Frame g;
                if (!d2.next(g) || g.type != f.type || g.seq != f.seq || g.payload != f.payload) { std::fprintf(stderr, "FRAME\n"); std::abort(); }
            }
        }
        return 0;
    }
    if (mode == 1) {
        std::vector<link::Entry> es;
        if (!link::decodePackage(p, m, es)) return 0;
        const auto again = link::encodePackage(es);
        if (again != std::vector<std::uint8_t>(p, p + m)) { std::fprintf(stderr, "PACKAGE\n"); std::abort(); }
        for (const auto& e : es) if (e.kind == link::Entry::Kind::File && !link::validPath(e.path)) std::abort();
        return 0;
    }
    // modo 2: il ricevitore legge i byte; modo 3: il mittente riceve i byte come risposte
    link::LoopPort dev, pc;
    link::connect(dev, pc);
    std::uint32_t now = 0;
    dev.inbox.assign(p, p + m);
    if (mode == 2) {
        link::Receiver rx(dev, [&now] { return now; }, 64 * 1024);
        for (int k = 0; k < 64 && rx.status() == link::Status::Running; ++k) { step::Budget b(32, 0, nullptr); (void)rx.step(b); now += 400; }
        if (rx.status() == link::Status::Done && rx.package().size() != rx.total()) std::abort();
    } else {
        std::vector<std::uint8_t> pkg(3000, 0x5A);
        link::Sender tx(dev, [&now] { return now; }, pkg, "F");
        for (int k = 0; k < 64 && tx.status() == link::Status::Running; ++k) { step::Budget b(32, 0, nullptr); (void)tx.step(b); now += 700; }
        tx.cancelled();
    }
    return 0;
}
