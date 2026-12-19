// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=18697a5bf5413a90c9a3
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).

#pragma once

#include "input/controller_delivery_policy.hpp"
#include "input/gyro_sensor.hpp"
#include "input/select_combos.hpp"
#include "input/stream_menu_buttons.hpp"
#include "input/luna_input_encoder.hpp"
#include "luna/luna_client.hpp"
#include "ui/game_keyboard.hpp"
#include "ui/keyboard_mouse_input.hpp"
#include "webrtc/luna_stream_session.hpp"

#include <borealis.hpp>

struct AVFrame;

#include <array>
#include <chrono>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <memory>
#include <vector>

namespace lunanx
{

// Plein écran pendant une partie : vidéo, état de connexion et manette.
// Quitter : Plus + Moins gardés 5 secondes, ou Ctrl + Alt + Maj + Q au clavier.
// Batterie/heure/débit/FPS : L + R + Moins.
// Clavier en jeu : Plus + Moins pressés brièvement, le clavier de LunaONE par-dessus le jeu ;
// L / R son opacité, ZL / ZR sa taille, un doigt gardé 3 s dessus le déplace.
class StreamView : public brls::Box
{
  public:
    StreamView(std::shared_ptr<const luna::LunaClient> client, luna::Game game);
    ~StreamView() override;

    void draw(NVGcontext* vg, float x, float y, float width, float height,
              brls::Style style, brls::FrameContext* ctx) override;

  private:
    void HandleInput(const brls::ControllerState& state);
    void DrawStatus(NVGcontext* vg, float x, float y, float width, float height);
    void DrawDebugOverlay(NVGcontext* vg, float x, float y, float width);
    void UpdateQuickStats(std::chrono::steady_clock::time_point now);
    void DrawQuickStats(NVGcontext* vg, float x, float y, float width);
    void DrawLoadingDots(NVGcontext* vg, float cx, float cy);
    void UpdateGameVisibility(const AVFrame* frame);
    void Exit();
    // + et − : le clavier de LunaONE, dans la langue de l'interface.
    // Chaque touche part au jeu au moment où elle est tapée, comme sur un vrai
    // clavier ; la manette ne joue plus tant qu'il est ouvert.
    bool UpdateGameKeyboard(const brls::ControllerState& state, std::chrono::steady_clock::time_point now);
    void QueueTyped(const std::vector<ui::TypedKey>& typed);
    void SendTypedKeys(std::chrono::steady_clock::time_point now);
    void DrawGameKeyboard(NVGcontext* vg, float x, float y, float width, float height);
    // L'écran tactile en mode portable, lu à chaque image : un doigt posé sur le
    // clavier lui appartient jusqu'à ce qu'il se lève (touches, − et +, gardé 3 s
    // pour le déplacer).
    void UpdateGameKeyboardTouches(std::chrono::steady_clock::time_point now);
    // Sa taille, son opacité et sa place changées en jeu vont dans les réglages.
    void SaveKeyboardLook();

    std::unique_ptr<LunaStreamSession> session_;
    std::string title_;
    std::unique_ptr<brls::Image> launch_logo_;
    std::string controller_layout_;
    bool exiting_ = false;
    // Le jeu est « visible » dès qu'une image n'est plus noire (les jeux démarrent sur du noir).
    bool game_visible_ = false;
    std::chrono::steady_clock::time_point first_frame_at_ {};
    std::chrono::steady_clock::time_point ended_at_ {};
    bool show_debug_ = false;
    bool debug_combo_was_down_ = false;
    // + et − tenus ensemble depuis pair_since_.
    bool pair_held_ = false;
    std::chrono::steady_clock::time_point pair_since_ {};
    bool show_quick_stats_ = false;
    input::StreamMenuButtons menu_buttons_;
    // − + L / R, croix ou A / B / X / Y, quand les réglages les demandent.
    input::SelectCombos select_combos_;
    StreamRateSampler rates_;
    BatteryEstimate battery_estimate_;
    bool quick_stats_sampled_ = false;
    std::chrono::steady_clock::time_point quick_stats_at_ {};
    std::string quick_clock_, quick_battery_, quick_rates_;
    std::chrono::steady_clock::time_point last_report_at_ {};
    input::GamepadState last_state_ {};
    bool state_sent_ = false;
    KeyboardMouseInput keyboard_mouse_;
    // La visée gyroscopique des réglages.
    input::GyroSensor gyro_sensor_;
    input::GyroMouse gyro_mouse_;
    // Sa mesure pour les infos (L + R + −) et le journal : le plus rapide de la dernière
    // seconde, et le total depuis la dernière ligne du journal.
    void ReportGyro(const input::GyroTurn& turn, std::chrono::steady_clock::time_point now);
    float gyro_peak_ = 0, gyro_degrees_ = 0;
    int gyro_sent_ = 0;
    std::string gyro_text_;
    std::chrono::steady_clock::time_point gyro_text_at_ {}, gyro_log_at_ {};
    ui::GameKeyboard keyboard_;
    // Le cadre où il est dessiné (x, y, largeur, hauteur), et les doigts sur l'écran.
    std::array<float, 4> keyboard_frame_ {0, 0, 1280, 720};
    std::set<int> keyboard_fingers_;
    std::map<int, std::array<float, 2>> keyboard_touches_;
    struct TypedEvent
    {
        std::string key;
        input::KeyLocation location = input::KeyLocation::Standard;
        bool down = true;
        std::chrono::milliseconds after {30};
    };
    std::deque<TypedEvent> typed_events_;
    std::chrono::steady_clock::time_point typed_due_ {};
};

} // namespace lunanx
