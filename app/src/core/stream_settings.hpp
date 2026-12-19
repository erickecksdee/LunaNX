// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=8f202f96a051663c679e
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).

#pragma once

#include <string>
#include <vector>

namespace lunanx
{

struct StreamSettings
{
#ifdef __SWITCH2__
    // Switch 2 : 1080p par défaut, 720p au choix (réglage « Résolution du flux »).
    // 30 i/s par défaut sur les deux consoles (le plus stable), 60 au choix.
    std::string resolution = "1080p";
    std::string preset_id = "1080p30";
    std::string label     = "1080p · 30 i/s";
    int width             = 1920;
    int height            = 1080;
    int fps               = 30;
    int bitrate_kbps      = 15000;
#else
    std::string resolution = "720p";
    std::string preset_id = "720p30";
    std::string label     = "720p · 30 i/s";
    int width             = 1280;
    int height            = 720;
    int fps               = 30;
    int bitrate_kbps      = 10000;
#endif
    // "Auto" ou un code de région Luna (ex. "eu-west-3").
    std::string region    = "Auto";
    bool audio_enabled    = true;
    int audio_volume      = 1200;
    int audio_buffer_ms   = 40;
    // Fixé à "Software" (voir Normalize) ; "Auto" et "NVDEC" restent gérés par le décodeur.
    std::string video_backend = "Software";
    bool debug_diagnostics = false;
    // "Switch" : A Switch = A Xbox (étiquette) ; "Xbox" : A Switch = B Xbox (position, par
    // défaut dans ce fork).
    std::string controller_layout = "Xbox";
    std::string image_quality_mode = "Adaptive";
    // Boutique Amazon utilisée pour la connexion directe (« fr », « de », « com »...) ; vide
    // tant qu'elle n'a pas été choisie au premier lancement.
    std::string amazon_market;
    // Bibliothèque : "Covers" (jaquettes, Top 10, Reprendre) ou "List" (liste simple).
    std::string library_layout = "Covers";
    // Langue de l'interface (code de UiLanguageOptions), anglais au premier lancement.
    std::string language = "en";
    // Vibrations : "High" (intensité demandée par le jeu) ou "Low" (moitié).
    std::string rumble_strength = "High";
    // + et − ouvrent le clavier violet en jeu et pour la recherche de la bibliothèque.
    bool game_keyboard = true;
    // La croix directionnelle pousse le stick gauche au lieu d'envoyer ses flèches.
    bool dpad_as_stick = false;
    // Les combinaisons avec − pour les manettes sans sticks, en jeu (input/select_combos.hpp) :
    // − + L / R cliquent les sticks (L3 / R3), − + croix envoie la vraie croix tant qu'elle
    // est le stick gauche, et − + A / B / X / Y poussent le stick droit. Désactivées au départ.
    bool select_stick_clicks = false;
    bool select_dpad = false;
    bool select_face_stick = false;
    // Optimisation vidéo, activée par défaut depuis 4.1.0 : le filtre de déblocage
    // (le décodeur logiciel ne le saute plus) et le mode faible latence (chaque image
    // décodée dès son arrivée, sur des fils par tranches plutôt que par images).
    bool deblocking = true;
    bool low_delay = true;
    // Portée des deux sticks envoyés au jeu, de 25 à 200 % (100 % : telle quelle).
    int stick_sensitivity = 100;
    // Visée gyroscopique (ce fork) : "Off", "Stick" (pousse le stick droit) ou "Mouse"
    // (mouvements de souris) ; sa sensibilité en pour cent ; seulement quand ZL est tenu.
    std::string gyro_mode = "Off";
    int gyro_sensitivity = 100;
    bool gyro_only_zl = false;
    // Le clavier violet : sa taille (40 à 100 %), son opacité (20 à 100 %), et sa place
    // en pour cent de l'espace autour de lui (en bas au centre au départ). Changées aussi
    // en jeu : L / R l'opacité, ZL / ZR la taille, un doigt gardé 3 s le déplace.
    int keyboard_size = 100;
    int keyboard_opacity = 100;
    int keyboard_x = 50;
    int keyboard_y = 100;
};

// Les valeurs proposées pour la sensibilité des sticks, en pour cent.
const std::vector<int>& StickSensitivities();
// Celles de la visée gyroscopique.
const std::vector<int>& GyroSensitivities();

const std::vector<StreamSettings>& StreamPresets();
StreamSettings LoadStreamSettings();
bool SaveStreamSettings(const StreamSettings& settings);
StreamSettings ApplyStreamPreset(const StreamSettings& current, const std::string& preset_id);
std::string FormatStreamSettings(const StreamSettings& settings);

} // namespace lunanx
