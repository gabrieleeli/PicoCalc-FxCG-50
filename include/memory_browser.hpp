#pragma once
// Elenco dei dati comune a MEMORY e a Link › TRANSMIT (v1.31.0, solo Pimoroni Pico Plus 2
// W; manuale 11-1…11-7, 13-11): memoria principale con i gruppi, archivio con le cartelle,
// scelta di piu' voci, ricerca. Con le finestre piccole usate da tutte e due le modalita'.
#include "app_widgets.hpp"
#include "main_memory.hpp"
#include "mode_shell.hpp"
#include "step_task.hpp"
#include "storage_browser.hpp"
#include <memory>
#include <string>
#include <vector>

namespace fx::app {
class DataBrowser {
public:
    enum class Source : std::uint8_t { Main, Storage };
    struct Row {
        std::string key;                                      // chiave della scelta
        std::string name;                                     // testo mostrato
        std::string shortName;                                // archivio: nome 8.3 se quello intero non entra
        std::size_t bytes{0};
        bool folder{false};                                   // gruppo o cartella
        smem::FileKind kind{smem::FileKind::Unknown};         // archivio
        mainmem::Item item;                                   // memoria principale
    };
    void open(Context& ctx, Source source);                   // dalla radice, senza voci scelte
    void reload(Context& ctx);                                // dopo una modifica: stessa cartella, cursore vicino
    Source source() const noexcept { return source_; }
    const std::string& path() const noexcept { return path_; }   // "" = radice di MAIN; "PICOCALC/..." nell'archivio
    void goTo(Context& ctx, const std::string& folder);
    bool enter(Context& ctx);                                 // EXE: apre il gruppo o la cartella; falso su una voce
    bool up(Context& ctx);                                    // EXIT: torna indietro col cursore sulla cartella; falso alla radice
    bool key(const KeyEvent& ev) { return list_.key(ev, 8); }
    void toggle(Context& ctx);                                // F1 SELECT
    void selectAll(Context& ctx);
    void clearSelection() noexcept { selection_.clear(); }
    smem::Selection& selection() noexcept { return selection_; }
    const std::vector<Row>& rows() const noexcept { return rows_; }
    int selected() const noexcept { return list_.selected; }
    void select(int row) noexcept { list_.selected = row; list_.clampSelection(); }
    const Row* current() const noexcept { return rows_.empty() ? nullptr : &rows_[static_cast<std::size_t>(list_.selected)]; }
    bool step(int direction);                                 // DETAIL: file precedente o successivo della lista
    // Le voci scelte, o quella evidenziata se non c'e' nessuna scelta (V1).
    std::vector<mainmem::Item> items(const Workspace& ws) const;
    std::vector<std::string> paths() const;
    bool search(Context& ctx, const std::string& prefix);     // falso: «Not Found»
    bool truncated() const noexcept { return truncated_; }
    std::string freeText(Context& ctx) const;                 // barra di stato: posto libero della memoria mostrata
    std::string header() const;
    void draw(Context& ctx, gfx::Canvas& c, int top, int bottom) const;
private:
    smem::Selection::Children children(Context& ctx) const;
    void rebuild(Context& ctx);
    Source source_{Source::Main};
    std::string path_;
    std::vector<Row> rows_;
    std::vector<mainmem::Entry> entries_;                     // MAIN: tutte le voci, con i byte
    SelectList list_;
    smem::Selection selection_;
    bool truncated_{false};
};

// «Specificare la cartella» (11-8, 11-11): ROOT e le cartelle; F1 OPEN entra, poi si salva li'.
class FolderPicker {
public:
    void open(Context& ctx, std::string title, bool inside);  // inside: COPY, si apre una cartella e poi SAVE•AS
    bool active() const noexcept { return active_; }
    void close() noexcept { active_ = false; }
    // 1: scelta fatta (folder()), -1: annullata, 0: ancora aperta.
    int key(Context& ctx, const KeyEvent& ev);
    const std::string& folder() const noexcept { return folder_; }
    bool opened() const noexcept { return opened_; }
    const std::vector<std::string>& names() const noexcept { return list_.items; }
    int selected() const noexcept { return list_.selected; }
    void draw(gfx::Canvas& c) const;
private:
    void load(Context& ctx);
    bool active_{false}, inside_{false}, opened_{false};
    std::string title_, folder_;
    SelectList list_;
};

// «[MAT A] Already Exists»: F1 Yes, F6 No (salta), AC ferma.
class OverwriteBox {
public:
    void open(std::string name) { name_ = std::move(name); open_ = true; }
    void close() noexcept { open_ = false; }
    bool active() const noexcept { return open_; }
    const std::string& name() const noexcept { return name_; }
    mainmem::CopyPlan::Answer key(const KeyEvent& ev);        // None: ancora aperta
    void draw(gfx::Canvas& c) const;
private:
    std::string name_;
    bool open_{false};
};

// Barra di avanzamento a tutto schermo con «AC».
void drawProgress(gfx::Canvas& c, const std::string& title, const std::string& what, int percent);
// La microSD o l'errore della fx-CG50 («Storage ERROR»...).
files::FileSystem& memoryCard(Context& ctx);
void checkCard(files::Status st);                             // lancia MathError con il titolo giusto (α-7, α-8)
} // namespace fx::app
