#pragma once
#include "app.hpp"
#include "keyboard_input.hpp"
#include "storage.hpp"
#include "workspace.hpp"
#include <cstdint>
#include <memory>
#include <vector>

namespace fx {
// Portable firmware core: owns the workspace, the applications, the key
// decoder and persistence. The Pico main loop and the host simulator both
// drive this class, so the logic tested on the host is the logic flashed.
class Firmware {
public:
    // legacy: record store of an older firmware, read once to migrate the
    // workspace when `flash` holds no record yet (v1.8.0 data). v1.24.0 (Pico
    // Plus 2 W): only read, to warn that it was not imported (old_flash.hpp).
    Firmware(app::Platform& platform, storage::FlashDevice& flash, storage::FlashDevice* legacy = nullptr);
    ~Firmware();
    void boot();
    void rawKey(std::uint16_t raw);
    void key(const KeyEvent& ev);
    // Periodic work; returns true when the screen must be redrawn.
    bool step();
    void draw(gfx::Canvas& canvas);
    bool saveNow();
    bool loadedFromFlash() const noexcept { return loaded_; }
    bool migrated() const noexcept { return migrated_; }      // workspace imported from the legacy store
    // v1.10.0: il record salvato non si e' potuto caricare per mancanza di
    // memoria (es. Pico Plus 2 W con la PSRAM disattivata e molte matrici):
    // il firmware parte con un workspace vuoto e non salva, per non
    // sovrascrivere i dati dell'utente.
    bool storageLocked() const noexcept { return storageLocked_; }
    // v1.36.0 (A1): il record e' integro ma questa versione non lo legge (di solito perche' lo ha
    // scritto un firmware piu' recente): non si sovrascrive. I salvataggi restano sospesi finche'
    // l'utente non azzera la memoria da SYSTEM (Context::releaseRecord).
    bool recordUnreadable() const noexcept { return unreadable_; }
    // Message shown in an error box once the main menu is up (boot reports:
    // previous crash, PSRAM disabled...).
    void notice(const std::string& message);
    void notice(const char* message);   // allocation-free
    Workspace& workspace() noexcept { return ws_; }
    app::AppManager& apps() noexcept { return manager_; }
    std::uint32_t saves() const noexcept { return saves_; }
private:
#if FXAI_SERVICE_MEMSYS
    void startExam();                                         // v1.31.0: Examination (exam_mode.hpp)
    void serviceExam();
    void renewApps();
    void registerApps();
#endif
    struct Apps;
    void loadRecord(std::vector<std::uint8_t>& blob);
    // v1.36.0 (R-03): AC durante un calcolo. In un tasto (Run-Matrix, SOLVER...) ferma subito; nei
    // lavori a passi l'AC lo prende la modalita', quindi solo se un passo non finisce entro 1,5 s.
    struct BreakWatch;
    static bool askBreak(void* self);
    app::Platform& platform_;
    Workspace ws_;
    storage::RecordStore store_;
    storage::FlashDevice* legacy_{};
    app::AppManager manager_;
    KeyDecoder decoder_;
    std::unique_ptr<Apps> apps_;
    bool redraw_{true};
    bool loaded_{};
    bool migrated_{};
    bool storageLocked_{};
    bool unreadable_{};
    std::uint32_t lastInput_{};
    std::uint32_t callStart_{}, lastAsk_{};       // BreakWatch
    bool inKey_{}, broken_{};
    std::uint32_t saves_{};
    app::AppId lastApp_{app::AppId::MainMenu};
#if FXAI_BOARD_PICO_PLUS_2W
    bool recordFound_{false};                        // v1.24.0: il record nuovo c'era all'avvio
#endif
};
} // namespace fx
