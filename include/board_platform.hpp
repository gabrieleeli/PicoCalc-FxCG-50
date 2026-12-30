#pragma once
#include "app.hpp"
#include "board_port.hpp"

namespace fx {
// app::Platform backed by the board:: functions (works for both ports).
class BoardPlatform final : public app::Platform {
public:
    std::uint32_t millis() override { return board::millis(); }
    bool breakPending() override { return board::breakPending(); }
    void dropKeys() override { std::uint16_t raw = 0; while (board::pollKey(raw) && raw != (0x0100 | pckey::Break)) {} }
    int batteryPercent() override { return board::batteryPercent(); }
    bool charging() override { return board::charging(); }
    void setBacklight(std::uint8_t lcd, std::uint8_t kbd) override { board::setBacklight(lcd, kbd); }
    std::size_t freeHeap() override { return board::freeHeap(); }
    std::size_t storageCapacity() override { return storage::RecordStore(board::storageFlash()).capacity(); }
    const char* name() override { return board::name(); }
#if FXAI_SERVICE_MEMSYS
    net::ChatTransport* chat() override { return exam::active() ? nullptr : board::chatTransport(); }
#else
    net::ChatTransport* chat() override { return board::chatTransport(); }
#endif
#if FXAI_SERVICE_MEMSYS
    // v1.31.0: Examination (Q22): microSD e rete «assenti» per tutte le modalita', in un punto solo.
    files::FileSystem* files() override { return exam::active() ? nullptr : board::fileSystem(); }
#else
    files::FileSystem* files() override { return board::fileSystem(); }
#endif
    sysinfo::Hardware hardware() override {
        const auto fb = board::framebufferInfo();
        const auto fl = board::flashStats();
        sysinfo::Hardware h;
        h.framebufferBytes = fb.bytes; h.framebufferInPsram = fb.inPsram; h.framebufferRequestedPsram = fb.requestedPsram;
        h.framebufferPixels = fb.pixels;
        h.lastPresentUs = board::lastPresentUs();
        h.flashJobs = fl.jobs; h.flashFailures = fl.failures;
        h.firmwareBytes = board::firmwareBytes();
        const auto chip = board::flashChip();
        h.flashChipBytes = chip.bytes;
        h.flashJedec[0] = chip.manufacturer; h.flashJedec[1] = chip.type; h.flashJedec[2] = chip.capacity;
        return h;
    }
    storage::FlashDevice* diagnosticFlash() override { return board::diagnosticFlash(); }
#if !FXAI_BOARD_PICO_PLUS_2W
    files::FileSystem* internalFiles() override { return board::internalFileSystem(); }
#endif
    std::uint32_t benchmarkPresent() override { return board::benchmarkFullPresent(); }
#if FXAI_BOARD_PICO_PLUS_2W
    link::Port* serialPort() override { return board::serialPort(); }
    net::Fetcher* fetcher() override { return exam::active() ? nullptr : board::fetcher(); }
    storage::FlashDevice* oldFlashSuperblock() override { return board::oldFlashSuperblock(); }
    bool usbConfigured() override { return board::usbConfigured(); }
    bool diskStart() override { return board::diskStart(); }
    DiskState diskState() override { return static_cast<DiskState>(board::diskState()); }
    void diskStop() override { board::diskStop(); }
    link::Port* hostStart() override { return board::hostStart(); }
    void hostStop() override { board::hostStop(); }
    void setPanel(bool on) override { board::setPanel(on); }
    bool canPowerOff() override { return board::canPowerOff(); }
    void powerOff() override { board::powerOff(); }
    void rebootToUpdate() override { board::rebootToUpdate(); }
    void randomBytes(std::uint8_t* out, std::size_t n) override { board::randomBytes(out, n); }
#endif
};
} // namespace fx
