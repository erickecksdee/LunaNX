// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=344b356fdce442f337f5
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).
#include "core/source_origin.hpp"
LUNANX_SOURCE_ORIGIN(u344b356fdce442f337f5, "344b356fdce442f337f5")

#include "stream_view.hpp"

#include "core/i18n.hpp"
#include "input/controller_layout.hpp"
#include "ui/console_widgets.hpp"
#include "stream/ffmpeg/AVFrameHolder.hpp"
#include "ui/keyboard_canvas.hpp"
#include "ui/theme.hpp"
#include "webrtc/internal.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string_view>
#include <vector>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace lunanx
{
namespace
{

void ApplyRadialDeadzone(float& x, float& y)
{
    constexpr float kDeadzone = 0.12f;
    const float magnitude = std::sqrt(x * x + y * y);
    if (magnitude <= kDeadzone)
    {
        x = 0.0f;
        y = 0.0f;
        return;
    }
    const float normalized = std::min(1.0f, (magnitude - kDeadzone) / (1.0f - kDeadzone));
    const float scale = normalized / magnitude;
    x *= scale;
    y *= scale;
}

constexpr auto kAutoReturnDelay = std::chrono::milliseconds(1500);
constexpr auto kMaximumLoadingIndicator = std::chrono::seconds(20);

// Luminance moyenne (0-255) d'un échantillon de l'image, ou -1 si les pixels ne sont pas
// lisibles par le processeur (images du décodeur matériel).
int SampleLuma(const AVFrame* frame)
{
    const bool cpu_frame = frame->format == AV_PIX_FMT_YUV420P || frame->format == AV_PIX_FMT_YUVJ420P ||
                           frame->format == AV_PIX_FMT_NV12;
    if (!cpu_frame || !frame->data[0] || frame->width <= 0 || frame->height <= 0)
        return -1;
    constexpr int kSteps = 24;
    long total = 0;
    for (int row = 0; row < kSteps; ++row)
    {
        const uint8_t* line = frame->data[0] + static_cast<ptrdiff_t>(frame->height * (2 * row + 1) / (2 * kSteps)) *
                                                   frame->linesize[0];
        for (int col = 0; col < kSteps; ++col)
            total += line[frame->width * (2 * col + 1) / (2 * kSteps)];
    }
    return static_cast<int>(total / (kSteps * kSteps));
}

void DrawCenteredText(NVGcontext* vg, float cx, float y, float size, NVGcolor color, const std::string& text)
{
    nvgFontSize(vg, size);
    nvgFontFaceId(vg, brls::Application::getDefaultFont());
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    nvgFillColor(vg, color);
    nvgText(vg, cx, y, text.c_str(), nullptr);
}

} // namespace

StreamView::StreamView(std::shared_ptr<const luna::LunaClient> client, luna::Game game)
    : brls::Box(brls::Axis::COLUMN)
    , title_(game.title)
    , keyboard_(UiLanguage())
{
    setGrow(1.0f);
    setFocusable(true);
    setHideHighlight(true);
    launch_logo_ = std::make_unique<brls::Image>();
    launch_logo_->setImageFromRes("img/lunanx_logo.png");
    session_ = std::make_unique<LunaStreamSession>(std::move(client), std::move(game));
    controller_layout_ = session_->settings().controller_layout;
    show_debug_ = session_->settings().debug_diagnostics;
    // La taille, l'opacité et la place du clavier, des réglages. Sur l'écran de la
    // console, un doigt tape aussi ses touches (UpdateGameKeyboardTouches).
    const auto& settings = session_->settings();
    keyboard_.SetLook({settings.keyboard_size, settings.keyboard_opacity, settings.keyboard_x, settings.keyboard_y});
    session_->start();
}

StreamView::~StreamView()
{
    brls::Application::getPlatform()->getInputManager()->setPointerLock(false);
    if (session_)
        session_->stop();
    AVFrameHolder::instance().cleanup();
    ui::RetireImage(std::move(launch_logo_));
}

void StreamView::Exit()
{
    if (exiting_)
        return;
    exiting_ = true;
    if (session_)
    {
        keyboard_mouse_.ReleaseAll(*session_);
        session_->request_stop();
    }
    brls::sync([] { brls::Application::popActivity(); });
}

void StreamView::HandleInput(const brls::ControllerState& state)
{
    const auto now = std::chrono::steady_clock::now();
    const auto phase = session_->phase();

    // Quitter : + et − gardés 5 secondes (plus bas) ; B suffit tant que le jeu n'a pas démarré.
    const bool not_playing = phase != LunaStreamSession::Phase::Streaming &&
                             phase != LunaStreamSession::Phase::Connecting;
    if (not_playing && state.buttons[brls::BUTTON_B])
    {
        Exit();
        return;
    }

    // L3 + R3 n'affiche/masque les infos techniques que si l'option est activée dans les
    // réglages : en jeu, les deux sticks sont souvent enfoncés ensemble sans le vouloir.
    const bool debug_combo = session_->settings().debug_diagnostics &&
                             state.buttons[brls::BUTTON_LSB] && state.buttons[brls::BUTTON_RSB];
    if (debug_combo && !debug_combo_was_down_)
        show_debug_ = !show_debug_;
    debug_combo_was_down_ = debug_combo;

    if (phase != LunaStreamSession::Phase::Streaming && phase != LunaStreamSession::Phase::Connecting)
        return;

    // + et − gardés 5 secondes : quitter la partie (relâchés avant, le clavier).
    // Jamais envoyés au jeu ensemble (le clavier, sinon StreamMenuButtons).
    const bool pair = state.buttons[brls::BUTTON_START] && state.buttons[brls::BUTTON_BACK];
    if (pair && !pair_held_)
        pair_since_ = now;
    pair_held_ = pair;
    if (pair && now - pair_since_ >= ui::kLeaveHold)
    {
        Exit();
        return;
    }

    // Clavier et souris USB (sur la console ou le dock), en plus de la manette.
    if (keyboard_mouse_.Poll(*session_))
    {
        Exit();
        return;
    }
    // Le jeu dessine son propre viseur quand il capture la souris : le curseur
    // de l'app ne s'affiche que pour une souris libre.
    brls::Application::getPlatform()->getInputManager()->setPointerLock(session_->pointer_relative());

    // + et − pressés brièvement : le clavier, pour un nom ou un message dans le jeu
    // (réglage « Clavier virtuel » ; coupé, la combinaison ne fait que quitter).
    SendTypedKeys(now);
    if (UpdateGameKeyboard(state, now))
        return;

    // L + R + − : les infos (LB + RB + View dans LunaONE).
    const auto menu = menu_buttons_.Update(state.buttons[brls::BUTTON_START], state.buttons[brls::BUTTON_BACK],
                                           state.buttons[brls::BUTTON_LB], state.buttons[brls::BUTTON_RB], now);
    if (menu.toggle_stats)
        show_quick_stats_ = !show_quick_stats_;

    // Les combinaisons avec − des réglages, pour une manette sans sticks (comme NxNow) :
    // − + L / R cliquent les sticks, − + croix envoie la vraie croix tant qu'elle pousse le
    // stick gauche, − + A / B / X / Y poussent le stick droit vers la place du bouton.
    // Elles lisent les boutons tels que la Switch les nomme ; − seul va toujours au jeu.
    const auto& settings = session_->settings();
    const input::SelectComboOptions combo_options {settings.select_stick_clicks,
                                                   settings.select_dpad && settings.dpad_as_stick,
                                                   settings.select_face_stick};
    input::GamepadState raw;
    const std::pair<brls::ControllerButton, std::uint16_t> raw_buttons[] = {
        {brls::BUTTON_UP, input::kDpadUp},     {brls::BUTTON_DOWN, input::kDpadDown},
        {brls::BUTTON_LEFT, input::kDpadLeft}, {brls::BUTTON_RIGHT, input::kDpadRight},
        {brls::BUTTON_START, input::kStart},   {brls::BUTTON_BACK, input::kBack},
        {brls::BUTTON_LSB, input::kLeftThumb}, {brls::BUTTON_RSB, input::kRightThumb},
        {brls::BUTTON_LB, input::kLeftShoulder}, {brls::BUTTON_RB, input::kRightShoulder},
        {brls::BUTTON_A, input::kA},           {brls::BUTTON_B, input::kB},
        {brls::BUTTON_X, input::kX},           {brls::BUTTON_Y, input::kY}};
    for (const auto& [button, bit] : raw_buttons)
        if (state.buttons[button])
            raw.buttons |= bit;
    raw.left_trigger = state.buttons[brls::BUTTON_LT] ? 0xff : 0x00;
    raw.right_trigger = state.buttons[brls::BUTTON_RT] ? 0xff : 0x00;
    const auto combos = select_combos_.Update(raw, combo_options, now, input::FaceLayout::Nintendo);
    // L + R + − : − appartient aux infos jusqu'à son relâchement.
    if (menu.hold_shoulders)
        select_combos_.Swallow();
    const auto held = combos.state.buttons;

    input::GamepadState pad;
    pad.buttons |= held & (input::kDpadUp | input::kDpadDown | input::kDpadLeft | input::kDpadRight);
    if (menu.start) pad.buttons |= input::kStart;
    if (menu.guide) pad.buttons |= input::kGuide;
    if (combo_options.Any() ? (held & input::kBack) && !menu.hold_shoulders : menu.back)
        pad.buttons |= input::kBack;
    // L3 / R3 : le stick cliqué, ou L / R pressés avec − (hors des infos).
    const auto click = [&](std::uint16_t bit, brls::ControllerButton button) {
        if ((held & bit) && (state.buttons[button] || !menu.hold_shoulders))
            pad.buttons |= bit;
    };
    click(input::kLeftThumb, brls::BUTTON_LSB);
    click(input::kRightThumb, brls::BUTTON_RSB);
    if ((held & input::kLeftShoulder) && !menu.hold_shoulders) pad.buttons |= input::kLeftShoulder;
    if ((held & input::kRightShoulder) && !menu.hold_shoulders) pad.buttons |= input::kRightShoulder;
    pad.buttons |= MapFaceButtons(controller_layout_, held & input::kA, held & input::kB, held & input::kX,
                                  held & input::kY);
    pad.left_trigger = raw.left_trigger;
    pad.right_trigger = raw.right_trigger;

    float lx = state.axes[brls::LEFT_X];
    float ly = state.axes[brls::LEFT_Y];
    float rx = state.axes[brls::RIGHT_X];
    float ry = state.axes[brls::RIGHT_Y];
    ApplyRadialDeadzone(lx, ly);
    ApplyRadialDeadzone(rx, ry);
    // Borealis : vers le bas = positif ; XInput : vers le haut = positif.
    pad.left_x = input::AxisToXInput(lx);
    pad.left_y = input::AxisToXInput(-ly);
    pad.right_x = input::AxisToXInput(rx);
    pad.right_y = input::AxisToXInput(-ry);
    // Réglage « Sensibilité des joysticks », avant la croix : poussée, elle va au bord.
    pad = input::ScaleSticks(pad, session_->settings().stick_sensitivity);
    // La croix envoie ses flèches ; elle ne pousse le stick gauche que si le réglage
    // « Croix directionnelle comme joystick gauche » est activé (jusqu'à 3.1.3, elle
    // poussait toujours aussi le stick, ce qui gênait les jeux qui distinguent les deux).
    // − + croix : la vraie croix, le temps de l'appui.
    if (settings.dpad_as_stick && !combos.dpad_buttons)
        pad = input::DpadAsLeftStick(pad);
    // − + A / B / X / Y : le stick droit poussé jusqu'au bord (deux boutons voisins : la diagonale).
    pad = input::PushRightStick(pad, combos.right_x, combos.right_y);

    // Visée gyroscopique : lue à chaque image même quand ZL n'est pas tenu, pour ne jamais
    // rattraper d'un coup le mouvement fait entre-temps.
    if (settings.gyro_mode != "Off")
    {
        const auto turn = gyro_sensor_.Poll(now);
        const bool aiming = !settings.gyro_only_zl || raw.left_trigger;
        if (!aiming)
            gyro_mouse_.Reset();
        else if (settings.gyro_mode == "Stick")
        {
            const auto before = pad;
            pad = input::GyroAsRightStick(pad, turn, settings.gyro_sensitivity);
            gyro_sent_ += pad != before;
        }
        // La souris bouge la vue quand le jeu l'a capturée ; libre, elle ferait glisser le
        // curseur des menus, sauf si le joueur le demande en tenant ZL.
        else if (phase == LunaStreamSession::Phase::Streaming &&
                 (session_->pointer_relative() || settings.gyro_only_zl))
        {
            int dx = 0, dy = 0;
            if (gyro_mouse_.Move(turn, settings.gyro_sensitivity, dx, dy))
                gyro_sent_ += session_->send_input_message(
                    input::LunaInputEncoder::EncodeMouseMotion(dx, dy, 50.0, 50.0)) ? 1 : 0;
        }
        ReportGyro(turn, now);
    }

    // Envoi à chaque changement, plus un rappel toutes les 100 ms.
    const bool changed = !state_sent_ || pad != last_state_;
    const bool keepalive = now - last_report_at_ >= std::chrono::milliseconds(100);
    if (!changed && !keepalive)
        return;
    if (session_->send_gamepad(pad))
    {
        state_sent_ = true;
        last_state_ = pad;
        last_report_at_ = now;
        if (menu_buttons_.OnReportDelivered(pad.buttons & input::kStart, pad.buttons & input::kBack, now))
            state_sent_ = false;
    }
    else
    {
        state_sent_ = false;
    }
}

void StreamView::ReportGyro(const input::GyroTurn& turn, std::chrono::steady_clock::time_point now)
{
    const float degrees = std::sqrt(turn.right * turn.right + turn.up * turn.up);
    gyro_degrees_ += degrees;
    if (turn.seconds > 0.0f)
        gyro_peak_ = std::max(gyro_peak_, degrees / turn.seconds);
    if (now - gyro_text_at_ >= std::chrono::seconds(1))
    {
        gyro_text_at_ = now;
        gyro_text_ = std::string("Gyro: ") + gyro_sensor_.Name() + ", " +
                     std::to_string(static_cast<int>(std::lround(gyro_peak_))) + " °/s";
        gyro_peak_ = 0;
    }
    if (now - gyro_log_at_ >= std::chrono::seconds(15))
    {
        gyro_log_at_ = now;
        webrtc::internal::AppendStreamLog("GYRO mode=" + session_->settings().gyro_mode + " source=" + gyro_sensor_.Name() +
                        " samples=" + std::to_string(gyro_sensor_.Samples()) +
                        " attributes=" + std::to_string(gyro_sensor_.Attributes()) +
                        " degrees=" + std::to_string(static_cast<int>(gyro_degrees_)) +
                        " sent=" + std::to_string(gyro_sent_) +
                        " pointer=" + (session_->pointer_relative() ? "relative" : "free"));
        gyro_degrees_ = 0;
        gyro_sent_ = 0;
    }
}

// Tant que le clavier est ouvert, et jusqu'à ce que les boutons qui l'ont ouvert ou
// fermé soient relâchés, le jeu reçoit une manette au repos.
bool StreamView::UpdateGameKeyboard(const brls::ControllerState& state, std::chrono::steady_clock::time_point now)
{
    if (!session_->settings().game_keyboard || session_->phase() != LunaStreamSession::Phase::Streaming)
    {
        keyboard_.Close();
        return false;
    }
    // Les boutons de la Switch tels qu'ils sont nommés : A tape, B efface, X espace,
    // Y majuscule, L3 les symboles, + valide, − ferme, L / R l'opacité, ZL / ZR la taille.
    // En « Position Xbox », comme dans les menus, B tape et A efface, Y ajoute une espace
    // et X les majuscules ; la légende du clavier nomme alors ces boutons.
    const bool swapped = SwapsMenuButtons(controller_layout_);
    input::GamepadState keys;
    const std::pair<brls::ControllerButton, std::uint16_t> buttons[] = {
        {brls::BUTTON_UP, input::kDpadUp},     {brls::BUTTON_DOWN, input::kDpadDown},
        {brls::BUTTON_LEFT, input::kDpadLeft}, {brls::BUTTON_RIGHT, input::kDpadRight},
        {brls::BUTTON_A, swapped ? input::kB : input::kA}, {brls::BUTTON_B, swapped ? input::kA : input::kB},
        {brls::BUTTON_X, swapped ? input::kY : input::kX}, {brls::BUTTON_Y, swapped ? input::kX : input::kY},
        {brls::BUTTON_START, input::kStart},   {brls::BUTTON_BACK, input::kBack},
        {brls::BUTTON_LSB, input::kLeftThumb}, {brls::BUTTON_LB, input::kLeftShoulder},
        {brls::BUTTON_RB, input::kRightShoulder}};
    for (const auto& [button, bit] : buttons)
        if (state.buttons[button])
            keys.buttons |= bit;
    keys.left_trigger = state.buttons[brls::BUTTON_LT] ? 0xff : 0x00;
    keys.right_trigger = state.buttons[brls::BUTTON_RT] ? 0xff : 0x00;
    keys.left_x = input::AxisToXInput(state.axes[brls::LEFT_X]);
    keys.left_y = input::AxisToXInput(-state.axes[brls::LEFT_Y]);

    std::vector<ui::TypedKey> typed;
    const bool captured = keyboard_.Update(keys, now, typed);
    QueueTyped(typed);
    if (keyboard_.Open())
        UpdateGameKeyboardTouches(now);
    keyboard_.Hold(now);
    if (keyboard_.TakeLookChanged())
        SaveKeyboardLook();
    if (!captured && !keyboard_.Open())
        return false;
    // Le clavier a la manette : − et les combinaisons repartent de zéro après lui.
    select_combos_ = {};
    if ((!state_sent_ || last_state_ != input::GamepadState {} || now - last_report_at_ >= std::chrono::milliseconds(100)) &&
        session_->send_gamepad({}))
    {
        state_sent_ = true;
        last_state_ = {};
        last_report_at_ = now;
    }
    return true;
}

void StreamView::UpdateGameKeyboardTouches(std::chrono::steady_clock::time_point now)
{
    std::vector<brls::RawTouchState> touches;
    brls::Application::getPlatform()->getInputManager()->updateTouchStates(&touches);
    const auto [left, top, width, height] = keyboard_frame_;
    std::set<int> down;
    for (const auto& touch : touches)
    {
        if (!touch.pressed)
            continue;
        down.insert(touch.fingerId);
        const float x = touch.position.x - left, y = touch.position.y - top;
        const auto id = static_cast<std::uint64_t>(touch.fingerId);
        if (keyboard_fingers_.count(touch.fingerId) != 0)
        {
            keyboard_touches_[touch.fingerId] = {x, y};
            keyboard_.TouchMove(id, x, y, width, height, 76);
            continue;
        }
        // Posé à côté du clavier : pas le sien.
        if (keyboard_touches_.count(touch.fingerId) != 0)
            continue;
        keyboard_touches_[touch.fingerId] = {x, y};
        std::vector<ui::TypedKey> typed;
        if (keyboard_.TouchDown(id, x, y, width, height, 76, now, typed))
            keyboard_fingers_.insert(touch.fingerId);
        QueueTyped(typed);
        if (!keyboard_.Open())
            break;
    }
    // Levés là où ils étaient en dernier.
    for (auto it = keyboard_touches_.begin(); it != keyboard_touches_.end();)
    {
        if (down.count(it->first) != 0)
        {
            ++it;
            continue;
        }
        if (keyboard_fingers_.erase(it->first) != 0)
            keyboard_.TouchUp(static_cast<std::uint64_t>(it->first), it->second[0], it->second[1], width, height, 76);
        it = keyboard_touches_.erase(it);
    }
    if (!keyboard_.Open())
    {
        keyboard_fingers_.clear();
        // Ceux encore posés restent ignorés jusqu'à ce qu'ils se lèvent.
    }
}

void StreamView::SaveKeyboardLook()
{
    const auto look = keyboard_.Look();
    auto settings = LoadStreamSettings();
    settings.keyboard_size = look.size;
    settings.keyboard_opacity = look.opacity;
    settings.keyboard_x = look.x;
    settings.keyboard_y = look.y;
    if (!SaveStreamSettings(settings))
        brls::Logger::warning("Clavier virtuel : réglages non enregistrés");
}

namespace
{
// Les machines de Luna ont un clavier américain : majuscules et symboles avec Maj.
bool NeedsShift(const std::string& key)
{
    if (key.size() != 1)
        return false;
    const char c = key[0];
    return (c >= 'A' && c <= 'Z') || std::string_view("~!@#$%^&*()_+{}|:\"<>?").find(c) != std::string_view::npos;
}
} // namespace

// Chaque touche descend puis remonte, comme sous les doigts ; Maj autour des majuscules
// et des symboles. Comme dans LunaONE.
void StreamView::QueueTyped(const std::vector<ui::TypedKey>& typed)
{
    using namespace std::chrono_literals;
    for (const auto& key : typed)
    {
        // Les lettres accentuées gardent la casse du clavier ; le reste suit le clavier américain.
        const bool shift = key.key.size() == 1 ? NeedsShift(key.key)
                                               : key.shift && key.key != "Backspace" && key.key != "Enter";
        if (shift)
            typed_events_.push_back({"Shift", input::KeyLocation::Left, true, 20ms});
        typed_events_.push_back({key.key, input::KeyLocation::Standard, true, 30ms});
        typed_events_.push_back({key.key, input::KeyLocation::Standard, false, shift ? 20ms : 30ms});
        if (shift)
            typed_events_.push_back({"Shift", input::KeyLocation::Left, false, 30ms});
    }
}

void StreamView::SendTypedKeys(std::chrono::steady_clock::time_point now)
{
    while (!typed_events_.empty() && now >= typed_due_)
    {
        const auto& event = typed_events_.front();
        const auto message = input::LunaInputEncoder::EncodeKey(event.key, event.location, event.down);
        if (!session_->send_input_message(message))
            return;
        // Les relâchements partent deux fois : le canal ne retransmet rien.
        if (!event.down)
            session_->send_input_message(message);
        typed_due_ = now + event.after;
        typed_events_.pop_front();
    }
}

void StreamView::draw(NVGcontext* vg, float x, float y, float width, float height,
                      brls::Style style, brls::FrameContext* ctx)
{
    if (!session_)
        return;

    brls::ControllerState state {};
    auto* input = brls::Application::getPlatform()->getInputManager();
    const auto phase_before = session_->phase();
    if (phase_before == LunaStreamSession::Phase::Streaming || phase_before == LunaStreamSession::Phase::Connecting)
    {
        // En jeu, borealis ajouterait Entrée, Échap et les flèches du clavier aux
        // boutons A, B et à la croix : ces touches vont déjà au jeu comme touches.
        for (short i = 0, count = input->getControllersConnectedCount(); i < count; ++i)
        {
            brls::ControllerState pad {};
            input->updateControllerState(&pad, i);
            for (std::size_t b = 0; b < brls::_BUTTON_MAX; ++b)
                state.buttons[b] = state.buttons[b] || pad.buttons[b];
            for (std::size_t a = 0; a < brls::_AXES_MAX; ++a)
                state.axes[a] = std::clamp(state.axes[a] + pad.axes[a], -1.0f, 1.0f);
        }
    }
    else
    {
        input->updateUnifiedControllerState(&state);
    }
    HandleInput(state);
    if (exiting_)
        return;
    session_->poll();

    // Partie terminée (par exemple « Quitter le jeu » dans le jeu) : retour à la bibliothèque.
    const auto now = std::chrono::steady_clock::now();
    UpdateQuickStats(now);
    if (session_->phase() == LunaStreamSession::Phase::Ended)
    {
        if (ended_at_ == std::chrono::steady_clock::time_point {})
            ended_at_ = now;
        else if (now - ended_at_ >= kAutoReturnDelay)
        {
            Exit();
            return;
        }
    }

    // Jeu en streaming : on affiche toujours l'image la plus récente plutôt que de la caler
    // sur l'horloge du son, qui ajoutait la profondeur du tampon audio à la latence.
    bool got_frame = false;
    AVFrameHolder::instance().get(
        [this, vg, width, height, &got_frame](AVFrame* frame, uint64_t generation, bool) {
            session_->draw(vg, static_cast<int>(width), static_cast<int>(height), frame, generation);
            UpdateGameVisibility(frame);
            got_frame = true;
        });

    // La vidéo est dessinée directement par deko3d, alors que NanoVG n'envoie ses dessins
    // au GPU qu'en fin d'image : tout fond opaque dessiné ici recouvrirait la vidéo.
    const auto phase = session_->phase();
    if (!got_frame || !game_visible_ || phase == LunaStreamSession::Phase::Failed ||
        phase == LunaStreamSession::Phase::Ended)
    {
        nvgBeginPath(vg);
        nvgRect(vg, x, y, width, height);
        nvgFillColor(vg, nvgRGB(0, 0, 0));
        nvgFill(vg);
        DrawStatus(vg, x, y, width, height);
    }
    if (show_debug_)
        DrawDebugOverlay(vg, x, y, width);
    if (show_quick_stats_)
        DrawQuickStats(vg, x, y, width);
    if (keyboard_.Open())
        DrawGameKeyboard(vg, x, y, width, height);
}

void StreamView::DrawGameKeyboard(NVGcontext* vg, float x, float y, float width, float height)
{
    keyboard_frame_ = {x, y, width, height};
    nvgSave(vg);
    ui::KeyboardCanvas canvas(vg, x, y, ui::Font(ui::FontRole::Medium));
    ui::PaintGameKeyboard(canvas, keyboard_.View(SwapsMenuButtons(controller_layout_)), width, height);
    nvgRestore(vg);
}

void StreamView::UpdateQuickStats(std::chrono::steady_clock::time_point now)
{
    rates_.Update(now, session_->stream_counters());
    if (quick_stats_sampled_ && now - quick_stats_at_ < std::chrono::seconds(1))
        return;
    quick_stats_sampled_ = true;
    quick_stats_at_ = now;
    const std::time_t wall_time = std::time(nullptr);
    std::tm local {};
    localtime_r(&wall_time, &local);
    char clock[8] {};
    std::strftime(clock, sizeof(clock), "%H:%M", &local);
    quick_clock_ = clock;

    auto* platform = brls::Application::getPlatform();
    double percentage = platform->canShowBatteryLevel() ? platform->getBatteryLevel() : -1;
    bool charging = percentage >= 0 && platform->isBatteryCharging();
#ifdef __SWITCH__
    // GetBatteryChargeInfoFields changed layout with recent firmwares: its
    // charger field read « En charge » on a handheld console with no cable.
    // Ask the battery level and the charger directly, as the header does.
    u32 charge = 0;
    if (R_SUCCEEDED(psmGetBatteryChargePercentage(&charge)) && charge <= 100)
        percentage = charge;
    PsmChargerType charger = PsmChargerType_Unconnected;
    charging = R_SUCCEEDED(psmGetChargerType(&charger)) &&
               (charger == PsmChargerType_EnoughPower || charger == PsmChargerType_LowPower);
#endif
    const auto remaining = battery_estimate_.Update(now, percentage, charging);
    quick_battery_ = TrFormat("Batterie : {} %", {percentage >= 0 && percentage <= 100
        ? std::to_string(static_cast<int>(std::lround(percentage))) : "--"});
    if (charging)
        quick_battery_ += " · " + Tr("En charge");
    else if (remaining)
        quick_battery_ += " · ~" + std::to_string(*remaining / 60) + " h " + std::to_string(*remaining % 60) + " min";
    else if (percentage >= 0)
        quick_battery_ += " · " + Tr("Estimation en cours");

    char bitrate[24] {}, fps[24] {};
    std::snprintf(bitrate, sizeof(bitrate), "%.1f", rates_.mbps());
    std::snprintf(fps, sizeof(fps), "%.1f", rates_.fps());
    quick_rates_ = TrFormat("Débit : {} Mbit/s · {} FPS",
                            {rates_.ready() ? bitrate : "--", rates_.ready() ? fps : "--"});
}

void StreamView::DrawQuickStats(NVGcontext* vg, float x, float y, float width)
{
    const std::string text = quick_battery_ + "   |   " + quick_clock_ + "   |   " + quick_rates_ +
                             (gyro_text_.empty() ? std::string() : "   |   " + gyro_text_);
    nvgSave(vg);
    nvgFontFaceId(vg, brls::Application::getDefaultFont());
    float font_size = 18;
    nvgFontSize(vg, font_size);
    const float maximum_width = std::max(1.0f, width - 76);
    float text_width = nvgTextBounds(vg, 0, 0, text.c_str(), nullptr, nullptr);
    if (text_width > maximum_width)
    {
        font_size *= maximum_width / text_width;
        nvgFontSize(vg, font_size);
        text_width = nvgTextBounds(vg, 0, 0, text.c_str(), nullptr, nullptr);
    }
    const float w = std::min(width - 40, text_width + 36);
    const float left = x + width - w - 20;
    const float top = y + (show_debug_ ? 44 : 20);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, left, top, w, 44, 12);
    nvgFillColor(vg, nvgRGBA(12, 8, 26, 225));
    nvgFill(vg);
    nvgStrokeWidth(vg, 1);
    nvgStrokeColor(vg, nvgRGBA(166, 133, 255, 180));
    nvgStroke(vg);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    nvgFillColor(vg, nvgRGB(245, 242, 255));
    nvgText(vg, left + 18, top + 22, text.c_str(), nullptr);
    nvgRestore(vg);
}

void StreamView::DrawStatus(NVGcontext* vg, float x, float y, float width, float height)
{
    const float cx = x + width / 2.0f;
    const float cy = y + height / 2.0f;
    const auto phase = session_->phase();
    const bool failed = phase == LunaStreamSession::Phase::Failed;
    const bool ended = phase == LunaStreamSession::Phase::Ended;

    const float logo_size = std::min(216.0f, height * 0.30f);
    const float logo_top = cy - logo_size - 36;
    ui::DrawImage(vg, *launch_logo_, cx - logo_size / 2, logo_top,
                   logo_size, logo_size, false, 1, 20);

    // Le jeu et l'état restent sous le logo, y compris pour les titres longs.
    nvgFontSize(vg, 28);
    nvgFontFaceId(vg, brls::Application::getDefaultFont());
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    nvgFillColor(vg, nvgRGB(245, 246, 248));
    const float title_top = logo_top + logo_size + 22;
    float title_bounds[4] {};
    nvgTextBoxBounds(vg, x + width * 0.12f, title_top, width * 0.76f,
                       title_.c_str(), nullptr, title_bounds);
    nvgTextBox(vg, x + width * 0.12f, title_top, width * 0.76f, title_.c_str(), nullptr);

    if (!failed && !ended)
        DrawLoadingDots(vg, cx, y + height - 84);

    const NVGcolor status_color = failed ? nvgRGB(255, 120, 120) : nvgRGB(200, 204, 212);
    nvgFontSize(vg, 22);
    nvgFontFaceId(vg, brls::Application::getDefaultFont());
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    nvgFillColor(vg, status_color);
    nvgTextBox(vg, x + width * 0.15f, title_bounds[3] + 18, width * 0.7f,
                 session_->status_text().c_str(), nullptr);

    const std::string hint = Tr(failed || ended ? "B : retour à la bibliothèque"
                                : phase == LunaStreamSession::Phase::Connecting ? "+ et − (5 s) : quitter"
                                                                                 : "B : annuler");
    DrawCenteredText(vg, cx, y + height - 40, 18, nvgRGB(130, 134, 145), hint);
}

void StreamView::DrawLoadingDots(NVGcontext* vg, float cx, float cy)
{
    // Trois petits points violets qui s'allument à tour de rôle.
    const int active = static_cast<int>(brls::getCPUTimeUsec() / 300000) % 3;
    for (int i = 0; i < 3; ++i)
    {
        nvgBeginPath(vg);
        nvgCircle(vg, cx - 22 + i * 22, cy, 6);
        nvgFillColor(vg, nvgRGBAf(0.63f, 0.47f, 1.0f, i == active ? 1.0f : 0.3f));
        nvgFill(vg);
    }
}

void StreamView::UpdateGameVisibility(const AVFrame* frame)
{
    if (game_visible_ || !frame)
        return;
    const auto now = std::chrono::steady_clock::now();
    if (first_frame_at_ == std::chrono::steady_clock::time_point {})
    {
        first_frame_at_ = now;
    }
    const int luma = SampleLuma(frame);
    // Au-delà de 32 (16 = noir vidéo), l'image montre du contenu. Sans pixels lisibles, ou
    // pour un jeu très sombre, l'indicateur s'efface de lui-même après un délai.
    if ((luma >= 0 && luma > 32) || (luma < 0 && now - first_frame_at_ > std::chrono::seconds(3)) ||
        now - first_frame_at_ > kMaximumLoadingIndicator)
        game_visible_ = true;
}

void StreamView::DrawDebugOverlay(NVGcontext* vg, float x, float y, float width)
{
    const std::string text = session_->debug_text();
    nvgBeginPath(vg);
    nvgRect(vg, x, y, width, 30);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 170));
    nvgFill(vg);
    nvgFontSize(vg, 16);
    nvgFontFaceId(vg, brls::Application::getDefaultFont());
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    nvgFillColor(vg, nvgRGB(200, 255, 210));
    nvgText(vg, x + 12, y + 15, text.c_str(), nullptr);
}

} // namespace lunanx
