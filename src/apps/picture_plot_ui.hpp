#pragma once
// Stato del controller di Picture Plot (v1.30.0), condiviso dai tre sorgenti:
// picture_plot_app.cpp (schermata, Plot, EDIT, PLAY, Fade, file, tasti),
// picture_plot_list.cpp (lista dei file, Plot List, SET UP, tempo T),
// picture_plot_axtrans.cpp (AXTRANS, REG con StatisticsApp).
#include "apps.hpp"
#include "picture_plot.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace fx::app {
namespace ppui {
// Azioni delle barre F1-F6 (da 500: i numeri piu' piccoli sono di Statistics, kStatRegMenu).
enum Act : int {
    ActOpen = 500, ActSave, ActSaveAs, ActPlot, ActList, ActDefG, ActModify, ActTY, ActTX, ActEdit, ActDelete,
    ActPlayAuto, ActPlayManual, ActPict, ActPictSaveAs, ActPan, ActFade, ActUndo,
    ActLEdit, ActDelBtm, ActDelAll, ActSet, ActTop, ActBottom, ActStore, ActRecall,
    ActSwitch, ActCutout, ActBackList, ActPLink,
    ActFOpen, ActFDelete, ActFSearch, ActFDetail, ActFMake, ActFSaveHere,
};
enum class Screen : std::uint8_t { Files, Main, List, Axtrans, Setup, Time, RightWin, Stat };
enum class Mode : std::uint8_t { View, Plot, Edit, Play, Cutout, PLink };
enum class FilePurpose : std::uint8_t { Open, SaveAs, Make };
// Modali (tag di ModeShell).
enum Tag : int { ConfirmDelete = 1, ConfirmDelAll, ConfirmFileDelete, ConfirmOverwrite, ConfirmUnsaved, ConfirmMake,
                 AskEdit = 20, AskStore, AskRecall, AskSearch, AskName, AskFade, AskMakeName, MenuFormat = 40 };

struct FileEntry {
    std::string name;            // nome mostrato (cartella o file con l'estensione)
    std::string path;            // percorso completo
    bool folder{false};
    pplot::Kind kind{pplot::Kind::None};
    std::uint32_t size{0};
    bool data{false};            // ha i dati di Picture Plot (compagno o .pcplot v1)
    bool v1{false};              // .pcplot della v1.17.0 in PICOCALC/PPLOT
};

// GraphHost: la GraphApp ospitata disegna il fotogramma, i punti e la regressione (Q1).
class Host final : public GraphHost {
public:
    Host(Context& ctx, PicturePlotApp::View& v) : ctx_(ctx), v_(v) {}
    const pict::Image* frame() const override;
    int fade() const override { return ctx_.ws.pictplot.fade; }
    void drawPlots(gfx::Canvas& c, const graph::Viewport& vp) override;
    std::vector<std::string> extraGraphs() const override;
    std::size_t plotCount() const override { return ctx_.ws.pictplot.points.size(); }
    bool plotAt(std::size_t k, double& x, double& y) const override;
    void recolor(Context& ctx, std::size_t k, std::uint8_t color) override;
    std::uint8_t sketchColor() const override { return ctx_.ws.pictplot.set.sketchColor; }
    std::uint64_t fingerprint() const override;
private:
    Context& ctx_;
    PicturePlotApp::View& v_;
};
// StatSource: REG con le schermate di Statistics (Q2); X, Y dei punti o T e Y/X (AXTRANS).
class Source final : public StatSource {
public:
    Source(Context& ctx, bool right) : ctx_(ctx), right_(right) {}
    stats::PlusState& state() override { return state_; }
    const Lists& lists() const override { return lists_; }
    void refreshGraph(int) override {}
    void refreshCalc(bool) override;
    std::string range(int index) const override;
    void setRange(int, const std::string&) override {}
    std::uint16_t ink(int, std::size_t) const override { return 0; }
    std::string category(int, std::size_t) const override { return {}; }
    void recolor(int, std::size_t, int) override {}
    const char* title() const override { return "PICTURE PLOT"; }
    bool drawFit(Context& ctx, const stats::Fit& fit) override;
    bool drawn() const noexcept { return drawn_; }
private:
    Context& ctx_;
    bool right_;
    bool drawn_{false};
    stats::PlusState state_;
    Lists lists_;
};
} // namespace ppui

struct PicturePlotApp::View {
    ModeShell shell;
    ppui::Screen screen{ppui::Screen::Main};
    ppui::Screen statReturn{ppui::Screen::Main};
    ppui::Mode mode{ppui::Mode::View};
    bool optn{false};                                   // barra di OPTN visibile sulla schermata
    GraphApp graph;
    std::unique_ptr<ppui::Host> host;
    StatisticsApp stat;
    std::unique_ptr<ppui::Source> source;
    bool statRight{false};                              // REG del lato destro di AXTRANS
    // immagine aperta
    std::string loaded{"\x01"};                         // percorso caricato
    pict::Image picture;                                // immagine singola
    pplot::Book book;                                   // flipbook
    std::string imageError;
    // puntatore (pixel dell'area 320 x 282) e modi
    int px{pplot::Columns / 2}, py{pplot::Rows / 2};
    pplot::UndoBuffer undo;
    int edit{0};
    bool editSelected{false};
    std::size_t playStep{0}, playFrame{0};
    bool playAuto{false};
    std::uint32_t playLast{0}, blinkStart{0}, blinkPhase{0};
    bool fadeOpen{false};
    // Plot List
    int row{0}, column{0}, firstRow{0};
    // AXTRANS
    int plink{0};
    int cutoutStart{0};
    // lista dei file
    ppui::FilePurpose purpose{ppui::FilePurpose::Open};
    std::string folder;                                 // cartella aperta ("" = radice con PICT, CAPT, PPLOT)
    std::vector<ppui::FileEntry> entries;
    int fileSel{0}, fileFirst{0};
    int detail{0};                                      // 0 lista, 1 DETAIL, 2 anteprima
    pict::Image preview;
    std::string pendingOpen;                            // file da aprire dopo la conferma
    std::string saveFolder;                             // SAVE·AS: cartella scelta
    std::vector<std::string> makeFiles;                 // MAKE: immagini della cartella
    Form form;                                          // SET UP, tempo T, V-WIN del lato destro
    // scritture sulla scheda a passi (files::AtomicWrite): SAVE, SAVE·AS, MAKE
    struct Write { std::string path; std::vector<std::uint8_t> data; };
    std::vector<Write> writes;
    std::unique_ptr<files::AtomicWrite> writing;
    step::Runner runner;
    std::function<void(Context&)> afterWrites;
    pplot::Book* bookPtr() noexcept { return book.frames.empty() ? nullptr : &book; }
};

namespace ppui {
using V = PicturePlotApp::View;
// ---- picture_plot_app.cpp
std::size_t frames(const V& v) noexcept;                                // 1 per un'immagine, 0 senza immagine
const pict::Image* frameImage(const V& v, std::size_t k) noexcept;
std::size_t shownFrame(Context& ctx, const V& v) noexcept;
void loadImage(Context& ctx, V& v, bool force = false);
void openFile(Context& ctx, V& v, const FileEntry& e);                  // immagine, flipbook o .pcplot v1
void saveFile(Context& ctx, V& v, const std::string& imagePath, bool copyImage);
void enterMain(Context& ctx, V& v);
void startPlot(V& v);                                                   // modo Plot, puntatore al centro
void showMain(Context& ctx, V& v);                                      // torna alla schermata (barra nascosta)
void cycle(Context& ctx, V& v);                                         // SHIFT F6 G<->T
std::uint16_t inkOf(std::uint8_t color) noexcept;
void drawShape(gfx::Canvas& c, int x, int y, pplot::Shape shape, std::uint16_t col);
void drawHeaderLine(gfx::Canvas& c, const std::string& left, const std::string& badge);
void markChanged(Context& ctx);
// ---- picture_plot_list.cpp
void openFiles(Context& ctx, V& v, FilePurpose purpose);
void filesKey(Context& ctx, V& v, const KeyEvent& ev);
void drawFiles(Context& ctx, const V& v, gfx::Canvas& c);
void openList(Context& ctx, V& v);
void listKey(Context& ctx, V& v, const KeyEvent& ev);
void drawList(Context& ctx, const V& v, gfx::Canvas& c);
void openSetup(Context& ctx, V& v);
void openTime(Context& ctx, V& v);
void formKey(Context& ctx, V& v, const KeyEvent& ev);
void drawForm(Context& ctx, const V& v, gfx::Canvas& c);
void onModalAnswer(Context& ctx, V& v, int tag);
void onModalConfirm(Context& ctx, V& v, int tag, bool yes);
void onModalMenu(Context& ctx, V& v, int tag, int choice);
std::vector<std::string> fileLines(const V& v);
std::vector<std::string> listLines(Context& ctx, const V& v);
// ---- picture_plot_axtrans.cpp
void openAxtrans(Context& ctx, V& v, pplot::Plane plane);
void axtransKey(Context& ctx, V& v, const KeyEvent& ev);
void drawAxtrans(Context& ctx, V& v, gfx::Canvas& c);
void startRegression(Context& ctx, V& v, int action, bool right);
void statKey(Context& ctx, V& v, const KeyEvent& ev);
void closeStatIfIdle(Context& ctx, V& v);
} // namespace ppui
} // namespace fx::app
