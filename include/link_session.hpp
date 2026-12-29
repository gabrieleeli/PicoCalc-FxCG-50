#pragma once
// Link v2 (v1.31.0, solo Pimoroni Pico Plus 2 W; docs/LINK.md): sopra le trame della v1
// (link_protocol.hpp) una sessione a richieste e risposte. Chi chiama (Caller: la PicoCalc
// che trasmette, il PC) manda una richiesta; chi risponde (Responder: la PicoCalc in RECV)
// risponde con RESULT e lo stesso numero di sequenza. Una richiesta ripetuta, perche' la
// risposta si e' persa, riceve la stessa risposta senza essere rifatta.
//
//   RESULT: u8 tipo della richiesta, u8 codice (Code), poi i dati o il testo dell'errore.
//   Code::Wait: il lavoro continua o serve una risposta sulla calcolatrice: si richiede.
//
// Una v1 (BEGIN) si riconosce dalla prima trama e si riceve come prima.
#include "file_store.hpp"
#include "link_protocol.hpp"
#include "main_memory.hpp"
#include "step_task.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace fx { struct Workspace; }
namespace fx::link {

constexpr std::uint8_t ProtocolVersion = 2;
constexpr std::uint32_t CapItems = 1, CapFiles = 2, CapScreen = 4, CapResume = 8, CapUnlock = 16;
constexpr std::uint32_t WaitMs = 250;                         // fra due richieste dopo Code::Wait
constexpr std::uint32_t ReceiveTimeoutMs = 6u * 60'000u;      // 13-13: nessun dato per circa 6 minuti
constexpr int HelloRetries = 2;                               // 3 secondi, poi «Transmit ERROR»
constexpr std::size_t ChunkBytes = MaxPayload - 4;            // DATA: u32 posizione + byte
constexpr std::size_t DurableBytes = 64 * 1024;               // la posizione della ripresa e' sicura ogni 64 KB
constexpr std::size_t MaxItemBytes = 1024 * 1024;
constexpr std::uint32_t MaxFileBytes = 0x40000000u;           // 1 GB

enum class Code : std::uint8_t { Ok = 0, Wait = 1, Skip = 2, Stop = 3, Error = 4 };
struct Hello {
    std::uint8_t version{ProtocolVersion};
    std::uint8_t role{0};                                     // 0 PicoCalc, 1 computer
    std::string board, firmware;
    std::uint32_t caps{0}, freeKb{0};
};
void encode(const Hello& h, std::vector<std::uint8_t>& out);
bool decode(Hello& h, const std::uint8_t* data, std::size_t size);

// ---- schermo dal vivo: una riga uguale alla precedente e' un byte 0; altrimenti 1, u16 tratti
// e per ognuno u16 pixel, u16 colore (RGB565).
std::vector<std::uint8_t> encodeScreen(const std::uint16_t* pixels, int stride, int w, int h);
bool decodeScreen(const std::uint8_t* data, std::size_t size, int w, int h, std::vector<std::uint16_t>& out);

// ---------------------------------------------------------------- chi chiama
class Caller {
public:
    enum class Poll : std::uint8_t { Busy, Reply, Lost, Aborted };
    struct Reply { Code code{Code::Error}; std::vector<std::uint8_t> data; std::string text() const { return {data.begin(), data.end()}; } };
    Caller(Port& port, Clock clock) : port_(port), clock_(std::move(clock)) {}
    void request(Type type, std::vector<std::uint8_t> payload, int retries = MaxRetries);
    Poll poll(Reply& out);                                    // Wait non arriva qui: si richiede da solo
    void abort();
    std::size_t retries() const noexcept { return total_; }
private:
    void send();
    Port& port_;
    Clock clock_;
    Decoder dec_;
    std::vector<std::uint8_t> frame_;
    Type type_{Type::Hello};
    std::uint16_t seq_{0};
    std::uint32_t at_{0};
    int tries_{0}, limit_{MaxRetries};
    bool waiting_{false}, pending_{false};
    std::size_t total_{0};
};

// Una voce della memoria principale, un file o una cartella da trasmettere (13-11…13-13).
struct Outgoing {
    enum class Kind : std::uint8_t { Item, Folder, File, Unlock } kind{Kind::Item};
    mainmem::Packed item;
    std::string path;
    std::uint32_t size{0};
    std::string name() const { return kind == Kind::Item ? item.name : kind == Kind::Unlock ? std::string("UNLOCK") : path; }
};
Outgoing outgoing(mainmem::Packed item);
// I file e le cartelle di piu' percorsi, le cartelle prima del loro contenuto.
files::Status outgoingTree(files::FileSystem& fs, const std::vector<std::string>& paths, std::vector<Outgoing>& out);

class Transmit final : public step::Task {
public:
    Transmit(Port& port, Clock clock, files::FileSystem* fs, std::vector<Outgoing> items, Hello self);
    ~Transmit() override;
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return totalBytes_; }
    std::size_t done() const override { return doneBytes_; }
    void cancelled() override;
    Status status() const noexcept { return status_; }
    const std::string& error() const noexcept { return error_; }
    bool noPeer() const noexcept { return noPeer_; }          // nessuna risposta al primo HELLO
    const Hello& peer() const noexcept { return peer_; }
    std::string current() const { return at_ < items_.size() ? items_[at_].name() : std::string(); }
    std::size_t index() const noexcept { return at_; }
    std::size_t count() const noexcept { return items_.size(); }
    std::size_t sent() const noexcept { return sent_; }
    std::size_t skipped() const noexcept { return skipped_; }
private:
    enum class Phase : std::uint8_t { Hello, Start, Checksum, Offer, Resume, Data, End, Bye, Finished };
    void begin();
    bool fail(std::string why);
    void next(bool wasSent);
    void offerFile(bool restart);
    bool sendChunk();
    Port& port_;
    Caller caller_;
    files::FileSystem* fs_;
    std::vector<Outgoing> items_;
    Hello self_, peer_;
    Phase phase_{Phase::Hello};
    std::size_t at_{0}, sent_{0}, skipped_{0}, totalBytes_{0}, doneBytes_{0}, itemBase_{0};
    std::unique_ptr<files::Reader> reader_;
    std::uint32_t crc_{0}, resumeCrc_{0}, partCrc_{0};
    std::size_t pos_{0}, resumeAt_{0}, checked_{0};
    Status status_{Status::Running};
    std::string error_;
    bool noPeer_{false}, asked_{false};
};

// ---------------------------------------------------------------- chi risponde
struct Environment {
    Workspace* ws{nullptr};                                   // voci della memoria principale (nullptr: rifiutate)
    files::FileSystem* fs{nullptr};
    std::size_t capacity{0};                                  // posto del record
    // Schermata di adesso, 320 x 320 (nullptr: niente schermo dal vivo).
    std::function<const std::uint16_t*()> screen;
    bool screenOnly{false};                                   // ScreenRecv in sottofondo: solo HELLO e SCREEN
    bool exam{false};                                         // Examination: solo UNLOCK, o un invio, che la termina
    Hello self;
};
class Responder final : public step::Task {
public:
    Responder(Port& port, Clock clock, Environment env);
    ~Responder() override;
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return v1_ ? v1_->total() : expected_; }
    std::size_t done() const override { return v1_ ? v1_->done() : received_; }
    void cancelled() override;
    Status status() const noexcept { return status_; }
    const std::string& error() const noexcept { return error_; }
    bool started() const noexcept { return hello_ || v1_; }
    const Hello& peer() const noexcept { return peer_; }
    Receiver* package() noexcept { return v1_.get(); }        // trasferimento v1 (pacchetto .pclink)
    const std::string& current() const noexcept { return current_; }
    std::size_t applied() const noexcept { return applied_; } // voci e file arrivati per intero
    std::size_t skipped() const noexcept { return skipped_; }
    bool changedWorkspace() const noexcept { return changedWs_; }
    bool unlocked() const noexcept { return unlocked_; }      // Examination da terminare
    std::uint32_t bytes() const noexcept { return totalReceived_; }
    // Domanda da fare all'utente ("" = nessuna): «[MAT A]» gia' presente, file da cancellare.
    enum class Question : std::uint8_t { None, Overwrite, Delete };
    Question question() const noexcept { return answer_ == mainmem::CopyPlan::Answer::None ? question_ : Question::None; }
    const std::string& subject() const noexcept { return subject_; }
    void answer(mainmem::CopyPlan::Answer a);
private:
    class Replay;                                             // rimette in testa la trama BEGIN gia' letta
    enum class Incoming : std::uint8_t { None, Item, File };
    void handle(const Frame& f);
    void reply(Code c, const std::vector<std::uint8_t>& data = {});
    void replyError(const std::string& text);
    void replyStatus(files::Status st);
    bool ask(Question q, const std::string& subject, bool& yes);   // false: ha gia' risposto (Wait, Skip o Stop)
    void onItem(const Frame& f);
    void onPut(const Frame& f);
    void onData(const Frame& f);
    void onEnd(const Frame& f);
    void onList(const Frame& f);
    void onGet(const Frame& f);
    void onDelete(const Frame& f);
    void onScreen(const Frame& f);
    bool checksum(const std::string& path, std::uint32_t& crc, std::size_t& size);   // false: ancora in corso
    void runJob(step::Budget& budget);
    void closeIncoming();
    Port& port_;
    Clock clock_;
    Environment env_;
    Decoder dec_;
    std::unique_ptr<Receiver> v1_;
    std::unique_ptr<Replay> replay_;
    Hello peer_;
    bool hello_{false}, unlocked_{false}, changedWs_{false};
    std::uint32_t lastAt_;
    // ultima richiesta conclusa: stessa sequenza e stessi dati = stessa risposta
    bool haveLast_{false};
    Frame request_;
    std::uint16_t lastSeq_{0};
    Type lastType_{Type::Abort};
    std::uint32_t lastCrc_{0};
    std::vector<std::uint8_t> lastReply_;
    // domanda in sospeso
    Question question_{Question::None};
    std::string subject_;
    mainmem::CopyPlan::Answer answer_{mainmem::CopyPlan::Answer::None};
    // dati in arrivo
    Incoming incoming_{Incoming::None};
    mainmem::Packed item_;
    std::string path_, part_;
    std::unique_ptr<files::Writer> writer_;
    std::uint32_t crc_{0}, running_{0};
    std::size_t expected_{0}, received_{0}, durable_{0};
    // impronta di un file, a passi
    struct Job { std::string path; std::unique_ptr<files::Reader> reader; std::uint32_t crc{0}; std::size_t size{0}; bool finished{false}; files::Status status{files::Status::Ok}; };
    std::unique_ptr<Job> job_;
    std::vector<std::uint8_t> screen_;
    std::uint32_t screenCrc_{0};
    std::string current_;
    std::size_t applied_{0}, skipped_{0};
    std::uint32_t totalReceived_{0};
    Status status_{Status::Running};
    std::string error_, refused_;                             // refused_: l'errore appena risposto
};

// ---------------------------------------------------------------- cavo, risveglio, finestra USB
enum class Role : std::uint8_t { Device, Host };
// Con USB C-C chi trasmette fa da host USB per la durata del trasferimento (Q18).
constexpr Role cableRole(Cable cable, bool transmitting) noexcept { return cable == Cable::CC && transmitting ? Role::Host : Role::Device; }
enum class WakeAction : std::uint8_t { None, ConnectionDialog, Receive };
// Cavo collegato mentre la calcolatrice e' a riposo (13-1, 13-2).
constexpr WakeAction wakeAction(bool wakeup, Cable cable) noexcept { return !wakeup ? WakeAction::None : cable == Cable::CC ? WakeAction::Receive : WakeAction::ConnectionDialog; }
// Finestra «Select Connection Mode» (13-2): una volta per collegamento, mai per il cavo che
// era gia' collegato all'accensione, mai durante un calcolo, un grafico o una figura che lampeggia.
class ConnectionWatch {
public:
    static constexpr std::uint32_t BootGraceMs = 5000;        // l'enumerazione dopo l'accensione
    bool update(bool configured, bool busy, std::uint32_t now) noexcept;   // vero: aprire la finestra
private:
    bool was_{false}, seenAbsent_{false};
};
// Messaggi di α-9 con la spiegazione.
const char* errorText(const char* code) noexcept;             // "Transmit ERROR" -> "Transmit ERROR: ..."
} // namespace fx::link
