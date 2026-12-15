// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=dfab045e9d43a41a0ee0
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).
#include "core/source_origin.hpp"
LUNANX_SOURCE_ORIGIN(udfab045e9d43a41a0ee0, "dfab045e9d43a41a0ee0")

#include "search_keyboard_view.hpp"

#include "core/i18n.hpp"
#include "core/stream_settings.hpp"
#include "input/controller_layout.hpp"
#include "input/luna_input_encoder.hpp"
#include "ui/keyboard_canvas.hpp"
#include "ui/theme.hpp"
#include "ui/virtual_keyboard.hpp"

#include <algorithm>
#include <utility>

namespace lunanx
{

SearchKeyboardView::SearchKeyboardView(std::string text, std::function<void(std::string)> done)
    : brls::Box(brls::Axis::COLUMN)
    , keyboard_(UiLanguage())
    , text_(std::move(text))
    , done_(std::move(done))
{
    setGrow(1.0f);
    setFocusable(true);
    setHideHighlight(true);
    // La croix choisit les touches du clavier : borealis n'a nulle part où aller, sans
    // le son d'erreur qu'il joue au bord d'un écran.
    for (const auto direction : {brls::FocusDirection::UP, brls::FocusDirection::DOWN, brls::FocusDirection::LEFT,
                                 brls::FocusDirection::RIGHT})
        setCustomNavigationRoute(direction, this);
    const auto settings = LoadStreamSettings();
    swapped_ = SwapsMenuButtons(settings.controller_layout);
    keyboard_.SetLook({settings.keyboard_size, settings.keyboard_opacity, settings.keyboard_x, settings.keyboard_y});
    // Le bouton qui l'a ouvert (A, ou + et −) attend d'être relâché.
    keyboard_.Toggle();
}

void SearchKeyboardView::Apply(const std::vector<ui::TypedKey>& typed)
{
    for (const auto& key : typed)
    {
        if (finished_)
            return;
        if (key.key == "Enter")
            Finish(true);
        else if (key.key != "Backspace")
            text_ += key.key;
        else if (!text_.empty())
            ui::VirtualKeyboard::Backspace(text_);
        // Effacer un champ déjà vide ferme la recherche, comme dans LunaONE.
        else
            Finish(false);
    }
}

void SearchKeyboardView::UpdateTouches(std::chrono::steady_clock::time_point now)
{
    std::vector<brls::RawTouchState> touches;
    brls::Application::getPlatform()->getInputManager()->updateTouchStates(&touches);
    const auto [left, top, width, height] = frame_;
    std::set<int> down;
    for (const auto& touch : touches)
    {
        if (!touch.pressed)
            continue;
        down.insert(touch.fingerId);
        const float x = touch.position.x - left, y = touch.position.y - top;
        const auto id = static_cast<std::uint64_t>(touch.fingerId);
        if (fingers_.count(touch.fingerId) != 0)
        {
            touches_[touch.fingerId] = {x, y};
            keyboard_.TouchMove(id, x, y, width, height, 76);
            continue;
        }
        if (touches_.count(touch.fingerId) != 0)
            continue;
        touches_[touch.fingerId] = {x, y};
        std::vector<ui::TypedKey> typed;
        if (keyboard_.TouchDown(id, x, y, width, height, 76, now, typed))
            fingers_.insert(touch.fingerId);
        Apply(typed);
        if (!keyboard_.Open() || finished_)
            break;
    }
    for (auto it = touches_.begin(); it != touches_.end();)
    {
        if (down.count(it->first) != 0)
        {
            ++it;
            continue;
        }
        if (fingers_.erase(it->first) != 0)
            keyboard_.TouchUp(static_cast<std::uint64_t>(it->first), it->second[0], it->second[1], width, height, 76);
        it = touches_.erase(it);
    }
}

void SearchKeyboardView::SaveLook()
{
    const auto look = keyboard_.Look();
    auto settings = LoadStreamSettings();
    settings.keyboard_size = look.size;
    settings.keyboard_opacity = look.opacity;
    settings.keyboard_x = look.x;
    settings.keyboard_y = look.y;
    if (!SaveStreamSettings(settings))
        brls::Logger::warning("Clavier de recherche : réglages non enregistrés");
}

void SearchKeyboardView::Finish(bool search)
{
    if (finished_)
        return;
    finished_ = true;
    keyboard_.Close();
    auto done = done_;
    std::string text = search ? text_ : std::string();
    brls::sync([done, search, text] {
        brls::Application::popActivity(brls::TransitionAnimation::FADE, [done, search, text] {
            if (search && done)
                done(text);
        });
    });
}

void SearchKeyboardView::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
                              brls::FrameContext* ctx)
{
    const auto now = std::chrono::steady_clock::now();
    if (!finished_)
    {
        brls::ControllerState state {};
        brls::Application::getPlatform()->getInputManager()->updateUnifiedControllerState(&state);
        // Les boutons tels que la Switch les nomme : + valide, − ferme, L / R l'opacité,
        // ZL / ZR la taille. En « Position Xbox », comme dans les menus, B tape et A efface,
        // Y ajoute une espace et X les majuscules ; la légende nomme alors ces boutons.
        input::GamepadState keys;
        const std::pair<brls::ControllerButton, std::uint16_t> buttons[] = {
            {brls::BUTTON_UP, input::kDpadUp},     {brls::BUTTON_DOWN, input::kDpadDown},
            {brls::BUTTON_LEFT, input::kDpadLeft}, {brls::BUTTON_RIGHT, input::kDpadRight},
            {brls::BUTTON_A, swapped_ ? input::kB : input::kA}, {brls::BUTTON_B, swapped_ ? input::kA : input::kB},
            {brls::BUTTON_X, swapped_ ? input::kY : input::kX}, {brls::BUTTON_Y, swapped_ ? input::kX : input::kY},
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
        keyboard_.Update(keys, now, typed);
        Apply(typed);
        if (keyboard_.Open() && !finished_)
            UpdateTouches(now);
        keyboard_.Hold(now);
        if (keyboard_.TakeLookChanged())
            SaveLook();
        // Fermé par − (ou + et −) : la recherche en cours reste telle quelle.
        if (!keyboard_.Open() && !finished_)
            Finish(false);
    }

    // La bibliothèque assombrie, la carte de la recherche en haut, le clavier en bas.
    nvgSave(vg);
    nvgGlobalAlpha(vg, getAlpha());
    nvgBeginPath(vg);
    nvgRect(vg, x, y, width, height);
    nvgFillColor(vg, nvgRGBA(6, 4, 16, 150));
    nvgFill(vg);

    const float card_width = std::min(640.0f, width - 48), card_height = 92;
    const float card_x = x + (width - card_width) / 2, card_y = y + 20;
    nvgBeginPath(vg);
    nvgRoundedRect(vg, card_x, card_y, card_width, card_height, 22);
    nvgFillColor(vg, ui::Opacity(ui::Raised(), 0.96f));
    nvgFill(vg);
    nvgStrokeWidth(vg, 1.5f);
    nvgStrokeColor(vg, ui::Opacity(ui::Accent(), 0.55f));
    nvgStroke(vg);
    nvgFontFaceId(vg, ui::Font(ui::FontRole::Heading));
    nvgFontSize(vg, 26);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    nvgFillColor(vg, ui::Text());
    nvgText(vg, card_x + 26, card_y + 32, Tr("Rechercher un jeu").c_str(), nullptr);
    nvgFontFaceId(vg, ui::Font(ui::FontRole::Body));
    nvgFontSize(vg, 18);
    nvgFillColor(vg, ui::Muted());
    nvgText(vg, card_x + 26, card_y + 64, Tr("+ Rechercher · − Fermer").c_str(), nullptr);
    nvgRestore(vg);

    if (keyboard_.Open())
    {
        frame_ = {x, y, width, height};
        auto view = keyboard_.View(swapped_);
        view.text = text_;
        nvgSave(vg);
        nvgGlobalAlpha(vg, getAlpha());
        ui::KeyboardCanvas canvas(vg, x, y, ui::Font(ui::FontRole::Medium));
        ui::PaintGameKeyboard(canvas, view, width, height);
        nvgRestore(vg);
    }
}

} // namespace lunanx
