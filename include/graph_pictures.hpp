#pragma once
// Immagini di una schermata del grafico (v1.32.0, solo Pimoroni Pico Plus 2 W): sfondo
// del SET UP di Graph (Background, 5-10), PICTURE (STORE e RECALL, 5-20...5-22), Fade
// I/O (5-12) e BGV-WIN (5-11), con le finestre che servono. Un componente per le modalita'
// che hanno il loro disegno e la stessa schermata di 320 x 282 punti di Graph: il file,
// lo sfondo scelto e il Fade sono quelli di Graph (GraphSettings). La modalita' disegna i
// due strati (sfondo con griglia e assi, grafico); qui si catturano e si scrivono.
#include "app_widgets.hpp"
#include "graph_model.hpp"
#include "mode_shell.hpp"
#include "pict.hpp"
#include <functional>
#include <string>
#include <vector>

namespace fx::app {
class GraphPictures {
public:
    enum Layer : int { Back = 1, Graph = 2 };
    using DrawLayer = std::function<void(gfx::Canvas&, Layer)>;

    // Sfondo scelto nel SET UP: letto se e' cambiato. Un file che manca non e' un errore.
    void load(Context& ctx);
    const pict::Image& background() const noexcept { return background_; }
    bool hasBackground() const noexcept { return !background_.empty(); }
    bool hasOverlay() const noexcept { return !overlay_.empty(); }
    void clearOverlay() { overlay_ = pict::Image{}; }                      // Cls
    void drawBackground(gfx::Canvas& c, gfx::Rect pane, int fade) const;    // con il Fade
    void drawOverlay(gfx::Canvas& c, gfx::Rect pane) const;                 // immagine richiamata, bianco trasparente

    // Voci dei menu della modalita'.
    void openPictureMenu();                                                // STORE 1-20, STORE SAVE·AS, RECALL 1-20, RECALL OPEN
    void openFade(Context& ctx);
    void openBgvMenu();                                                    // SAVE, SAVE·AS
    void openBackground(Context& ctx);                                     // Background: OPEN del SET UP
    // Domanda dopo la scelta di uno sfondo: vero se la sua V-Window va usata (F1 Yes).
    std::function<void(Context&, bool)> onBackground;

    bool active() const noexcept;                                          // una finestra e' aperta
    bool fading() const noexcept { return fade_; }
    bool key(Context& ctx, const KeyEvent& ev, const ViewWindow& view);     // vero se il tasto e' stato usato
    void draw(Context& ctx, gfx::Canvas& c, gfx::Rect pane) const;          // finestre sopra il grafico
    // Dentro draw() della modalita': se c'e' un STORE in attesa cattura i due strati (la schermata
    // va poi ridisegnata, il valore e' vero). Il file si scrive in tick().
    bool capture(gfx::Canvas& c, gfx::Rect pane, const ViewWindow& view, const DrawLayer& layer);
    bool tick(Context& ctx);
    void reset();
    // prova: titolo della finestra aperta e righe della lista
    std::string title() const;
    const std::vector<std::string>& rows() const noexcept { return shell_.menu.open ? shell_.menu.items : list_.items; }
private:
    enum class Browse : std::uint8_t { None, StoreAs, Recall, Background, BgvAs };
    enum Tag : int { TagPicture = 1, TagBgv, AskStore, AskRecall, AskFade, AskName, ConfirmView, ConfirmBgv };
    files::FileSystem& disk(Context& ctx) const;                           // MathError se non si puo' usare
    pict::Image read(Context& ctx, const std::string& path) const;
    void browse(Context& ctx, Browse purpose, const std::string& folder);
    void browseKey(Context& ctx, const KeyEvent& ev);
    void chooseBackground(Context& ctx, const std::string& path);
    void saveBackground(Context& ctx, const std::string& path, const ViewWindow* view);
    void store(const std::string& path);
    pict::Image background_, overlay_, captured_;
    std::string backgroundPath_, storePath_, folder_, savePath_;
    bool pending_{false}, ready_{false}, fade_{false};
    Browse browse_{Browse::None};
    SelectList list_;
    std::vector<std::string> names_;                                       // cartelle ("[NOME]") e file di list_
    ModeShell shell_;
};
} // namespace fx::app
