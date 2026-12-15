// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=a0ec24d003bc82c682ce
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).

#pragma once

#include "ui/game_keyboard.hpp"

#include <borealis.hpp>

#include <array>
#include <chrono>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace lunanx
{

// La recherche de la bibliothèque, tapée sur le clavier violet du jeu (celui de LunaONE),
// par-dessus la bibliothèque : la croix ou le stick choisit une touche, A la tape, B efface,
// X ajoute une espace, Y les majuscules, L3 les symboles, + lance la recherche, − ferme,
// L / R l'opacité, ZL / ZR la taille ; un doigt tape aussi sur l'écran de la console.
class SearchKeyboardView : public brls::Box
{
  public:
    // `done` reçoit le texte quand la recherche est lancée (+ ou Entrée), rien si elle est
    // fermée (− ou B sur un champ vide).
    SearchKeyboardView(std::string text, std::function<void(std::string)> done);

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;
    // La bibliothèque reste visible dessous.
    bool isTranslucent() override { return true; }

  private:
    void Apply(const std::vector<ui::TypedKey>& typed);
    void UpdateTouches(std::chrono::steady_clock::time_point now);
    void SaveLook();
    void Finish(bool search);

    ui::GameKeyboard keyboard_;
    std::string text_;
    std::function<void(std::string)> done_;
    bool finished_ = false;
    // « Position Xbox » : B tape et A efface, comme dans les menus.
    bool swapped_ = false;
    std::array<float, 4> frame_ {};
    std::map<int, std::array<float, 2>> touches_;
    std::set<int> fingers_;
};

} // namespace lunanx
