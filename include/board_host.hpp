#pragma once
#include <cstdint>
#include <string>
namespace fx::net { class ChatTransport; }
namespace fx::files { class FileSystem; }
namespace fx::link { class Port; }
namespace fx::net { class Fetcher; }
namespace storage { class FlashDevice; class RamFlash; }

// Host-only extensions of the board interface (simulator and tests).
namespace board::host {
void pushKey(std::uint16_t raw);              // queue a FIFO word (state<<8 | code)
void advance(std::uint32_t ms);               // advance the simulated clock
bool savePng(const std::string& path, int scale = 2);
std::size_t flushCount();                     // number of present() calls that sent pixels
void setBattery(int percent, bool charging);
void setChatTransport(fx::net::ChatTransport* transport);   // tests: inject a mock
void setFileSystem(fx::files::FileSystem* fs);              // tests: replace the RAM card (nullptr: none)
fx::files::FileSystem& ramCard();                            // the default RAM card
void setLegacyStorage(storage::FlashDevice* device);         // tests: v1.8.0 record to migrate
void setSerialPort(fx::link::Port* port);                    // v1.17.0 tests: canale di Link (nullptr: nessuno)
void setFetcher(fx::net::Fetcher* fetcher);                  // v1.20.0 tests: download delle librerie (nullptr: nessuno)
// v1.23.0 (Pimoroni Pico Plus 2 W): the LittleFS area of v1.9.0-v1.22.1, a RAM
// NOR model with the device geometry (11 517 952 B); tests and the simulator
// write old file systems into it. The board exposes it read only, with an
// erase-only view of its first two sectors (superblock).
// setLegacyFileFlash() replaces the two regions (nullptr: no region, as with a
// wrong UF2 or an image above 0x401000); resetLegacyFileFlash() restores them.
storage::RamFlash& legacyFileFlashModel();
void setLegacyFileFlash(storage::FlashDevice* device, storage::FlashDevice* superblock);
void resetLegacyFileFlash();
// v1.24.0: la finestra di sola lettura del superblocco vista dal controllo di
// old_flash.hpp (nullptr: regione assente, come con l'immagine sopra 0x401000);
// resetOldFlashSuperblock() torna ai primi 8 KiB di legacyFileFlashModel().
void setOldFlashSuperblock(storage::FlashDevice* device);
void resetOldFlashSuperblock();
} // namespace board::host
