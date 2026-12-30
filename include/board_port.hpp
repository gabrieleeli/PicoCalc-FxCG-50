#pragma once
#include "graphics_engine.hpp"
#include "storage.hpp"
#include <cstddef>
#include <cstdint>

namespace fx::net { class ChatTransport; }
namespace fx::files { class FileSystem; }

// Board support interface. Implemented by src/platform/pico/board_pico.cpp for
// the PicoCalc (RP2350) and by src/platform/host/board_host.cpp for host tests
// and the screenshot simulator.
namespace fx::link { class Port; }
namespace fx::net { class Fetcher; }
namespace board {
void init();
gfx::Canvas& graphics() noexcept;
// Sends the 16x16 tiles that changed since the previous call to the LCD.
void present();
// Forces a full-frame transfer on the next present().
void invalidate();
// Non-blocking keyboard poll: returns true and the FIFO word (state<<8 | key).
bool pollKey(std::uint16_t& raw);
// v1.36.0: AC (Break) is waiting in the queue. Reads the keyboard; removes nothing.
bool breakPending();
// Runs periodic hardware work (keyboard I2C state machine, battery, Wi-Fi).
void service();
// Sleeps until the next scheduler tick (a few milliseconds).
void idle();
std::uint32_t millis();
int batteryPercent();          // -1 when unknown
bool charging();
void setBacklight(std::uint8_t lcd, std::uint8_t keyboard);
std::size_t freeHeap();
// Internal flash regions (board_config.hpp): the workspace record store, the
// LittleFS partition and the 4 KB diagnostic sector. On the RP2350 every write
// goes through flash_safe_execute() with an SRAM bounce buffer and a check of
// the PSRAM (QMI M1) configuration.
storage::FlashDevice& storageFlash();
// Pico Plus 2 W: record store of a v1.8.0 (pico2_w) firmware that ran on the
// same module (v1.24.0: only read, to warn that it was not imported); nullptr
// elsewhere.
storage::FlashDevice* legacyStorageFlash();
#if !FXAI_BOARD_PICO_PLUS_2W
storage::FlashDevice* internalFlash();
#endif
storage::FlashDevice* diagnosticFlash();
struct FramebufferInfo { std::uint16_t* pixels; std::size_t bytes; bool inPsram; bool requestedPsram; };
FramebufferInfo framebufferInfo() noexcept;
std::uint32_t lastPresentUs() noexcept;      // duration of the last present() (0 on the host)
std::uint32_t benchmarkFullPresent();        // sends a full frame, returns its duration in us
struct FlashStats { std::uint32_t jobs; std::uint32_t failures; };
FlashStats flashStats() noexcept;            // flash_safe_execute() calls and failures
std::size_t firmwareBytes() noexcept;        // flash occupied by the firmware image (0 on the host)
// Flash chip identified at boot (JEDEC ID). bytes == 0 when the answer was not
// recognised; storage regions beyond the chip (wrong UF2) are disabled.
struct FlashChip { std::uint8_t manufacturer; std::uint8_t type; std::uint8_t capacity; std::size_t bytes; };
FlashChip flashChip() noexcept;
fx::net::ChatTransport* chatTransport();   // nullptr when Wi-Fi is not available
// User files: microSD (FatFs) on the PicoCalc, RAM card on the host.
fx::files::FileSystem* fileSystem();
#if !FXAI_BOARD_PICO_PLUS_2W
// LittleFS on the internal flash partition (both ports; nullptr if unusable).
// v1.23.0: Raspberry Pi Pico 2 W only.
fx::files::FileSystem* internalFileSystem();
#endif
const char* name();
#if FXAI_BOARD_PICO_PLUS_2W
// v1.17.0 (Link, solo Plus): la USB seriale come canale di Link (USB CDC sul
// dispositivo, il tubo dei test sul PC); nullptr se non c'e'.
fx::link::Port* serialPort();
// v1.20.0 (LIB, solo Plus): download HTTPS delle librerie (nullptr se non c'e').
fx::net::Fetcher* fetcher();
// v1.24.0 (solo Plus): il superblocco del LittleFS vecchio (8 KiB a 0x401000) in
// sola lettura; nullptr se l'immagine copre la regione o il chip e' piu' piccolo.
storage::FlashDevice* oldFlashSuperblock();
// v1.31.0 (solo Plus): porta USB-C del modulo, riposo, aggiornamento (app::Platform).
bool usbConfigured();
bool diskStart();                    // la microSD diventa un disco USB del PC
int diskState();                     // app::Platform::DiskState
void diskStop();
fx::link::Port* hostStart();         // la porta fa da host: l'altra PicoCalc sul cavo USB-C - USB-C
void hostStop();
void setPanel(bool on);              // pannello LCD spento a riposo
bool canPowerOff();                  // registro 0x0E del controllore della tastiera (BIOS 1.4)
void powerOff();
void rebootToUpdate();               // BOOTSEL
void randomBytes(std::uint8_t* out, std::size_t n);
#endif
// Statistics for the System app (bytes sent to the LCD by the last present()).
std::size_t lastFlushBytes();
} // namespace board
