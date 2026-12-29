#pragma once
// Servizi sopra le modalita' (v1.31.0, solo Pimoroni Pico Plus 2 W), di AppManager:
//  * risparmio energetico (12-2): luce, riposo e spegnimento con power_policy.hpp;
//  * CAPTURE (SHIFT 7, 1-38) in ogni schermata;
//  * finestra «Select Connection Mode» (13-2) e schermo dal vivo in sottofondo;
//  * Examination (β-2): cornice verde, icona lampeggiante, tempo trascorso, 12 ore;
//  * avvisi con [EXIT] («Complete!»).
#include "app.hpp"
#include "link_session.hpp"
#include "line_editor.hpp"
#include "pict.hpp"
#include "power_policy.hpp"
#include <memory>
#include <string>

namespace fx::app {
class PlusServices {
public:
    PlusServices(Context& ctx, AppManager& manager);
    ~PlusServices();
    void start();                                             // dopo la lettura del record e dopo RESET: lingua, luci, tempi
    void applySettings();                                     // PWRProp, LANGUAGE e DISPLAY cambiati
    bool wakeKey();                                           // vero: il tasto e' servito solo a risvegliare
    bool key(const KeyEvent& ev);                             // vero: usato da una finestra
    bool tick(bool appRedraw);
    void draw(gfx::Canvas& c);

    void capture();                                           // SHIFT 7
    void notice(const std::string& text);                     // finestra con [EXIT]
    void openConnectionDialog();
    void stopScreenServer();                                  // Link usa la porta
    link::Hello hello() const;

    power::State powerState() const noexcept { return power_.state(); }
    bool resting() const noexcept { return power_.state() == power::State::Resting; }
    bool busy() const noexcept { return busy_; }
    bool screenServerRunning() const noexcept { return screen_ != nullptr; }
    enum class Window : std::uint8_t { None, Notice, Capture, Connection, ExamTime };
    Window window() const noexcept { return window_; }
    const std::string& noticeText() const noexcept { return notice_; }
private:
    void lights();
    void act(power::Action a);
    void saveCapture(int n);
    Context& ctx_;
    AppManager& manager_;
    power::Policy power_;
    link::ConnectionWatch watch_;
    std::unique_ptr<link::Responder> screen_;
    Window window_{Window::None};
    std::string notice_;
    pict::Image shot_;
    LineEditor number_{2};
    std::uint32_t lastWork_{0};
    bool work_{false}, busy_{false}, iconOn_{true}, usbWas_{false};
    std::uint32_t examSecond_{0};
};
// Una schermata in PICOCALC/CAPT, nel formato scelto con Link › CAPTURE: CAPTnn.pcpict o .bmp.
std::string captureName(int n, link::Capture format);
// Riquadro con il testo a capo e «Press:[EXIT]».
void drawNotice(gfx::Canvas& c, const std::string& text);
} // namespace fx::app
