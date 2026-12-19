// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=e71047723d993ab28a3e
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).
#include "core/source_origin.hpp"
LUNANX_SOURCE_ORIGIN(ue71047723d993ab28a3e, "e71047723d993ab28a3e")

#include "settings_view.hpp"

#include "core/app_version.hpp"
#include "core/i18n.hpp"
#include "core/runtime_journal.hpp"
#include "core/update_check.hpp"
#include "input/controller_layout.hpp"
#include "luna/amazon_auth.hpp"

#include <algorithm>

namespace lunanx
{
namespace
{

int IndexOf(const std::vector<std::string>& values, const std::string& value)
{
    const auto found = std::find(values.begin(), values.end(), value);
    return found == values.end() ? 0 : static_cast<int>(found - values.begin());
}

const std::vector<std::string> kRegionCodes = {
    "Auto", "eu-west-3", "eu-west-2", "eu-central-1", "eu-central-2", "eu-south-1",
    "eu-south-2", "eu-north-1", "us-east-1", "us-east-2", "us-west-1", "us-west-2",
};
const std::vector<std::string> kVolumeValues = {"400", "800", "1200", "1600"};
const std::vector<std::string> kBufferValues = {"30", "40", "60", "100"};
const std::vector<std::string> kLayoutCodes = {"Switch", "Xbox"};
const std::vector<std::string> kLibraryCodes = {"Covers", "List"};
const std::vector<std::string> kRateSuffixes = {"60", "30"};
const std::vector<std::string> kGyroCodes = {"Off", "Stick", "Mouse"};
const std::vector<std::string> kRumbleCodes = {"High", "Low"};
#ifdef __SWITCH2__
const std::vector<std::string> kResolutionCodes = {"1080p", "720p"};
#endif

// Les préréglages combinent résolution et fréquence : « 720p60 », « 1080p30 »...
std::string RateSuffix(const std::string& preset_id)
{
    return preset_id.size() > 2 && preset_id.compare(preset_id.size() - 2, 2, "30") == 0 ? "30" : "60";
}

} // namespace

SettingsView::SettingsView(std::function<void()> on_signed_out)
    : brls::Box(brls::Axis::COLUMN)
    , settings_(LoadStreamSettings())
{
    setGrow(1.0f);
    setBackgroundColor(nvgRGB(12, 11, 18));
    // Étendre la zone de défilement à droite, avec une gouttière réservée à l'indicateur.
    setPadding(26, 24, 20, 60);

    auto* header = new brls::Box(brls::Axis::ROW);
    header->setAlignItems(brls::AlignItems::CENTER);
    header->setMarginBottom(16);
    header->setMarginRight(36);
    auto* title = new brls::Label();
    title->setText(Tr("Réglages"));
    title->setFontSize(30);
    title->setTextColor(nvgRGB(176, 150, 255));
    title->setGrow(1.0f);
    header->addView(title);
    auto* back = new brls::Button();
    back->setText(Tr("Retour"));
    back->setStyle(&brls::BUTTONSTYLE_BORDERED);
    back->setHeight(44);
    back->registerClickAction([](brls::View*) {
        brls::Application::popActivity();
        return true;
    });
    header->addView(back);
    addView(header);

    auto* scroller = new brls::ScrollingFrame();
    scroller->setGrow(1.0f);
    auto* list = new brls::Box(brls::Axis::COLUMN);
    // Le contenu reste à gauche de la barre ; ScrollingFrame interdit son propre padding.
    list->setPaddingRight(56);
    scroller->setContentView(list);
    addView(scroller);

    // Langue : enregistrée et appliquée aussitôt. L'écran n'est pas reconstruit pendant que la
    // liste de choix est ouverte (cause du plantage d'une version précédente) : la
    // bibliothèque se met à jour au retour, les réglages à leur prochaine ouverture.
    std::vector<std::string> language_codes;
    std::vector<std::string> language_names;
    for (const auto& option : UiLanguageOptions())
    {
        language_codes.push_back(option.code);
        language_names.push_back(option.name);
    }
    auto* language = new brls::SelectorCell();
    language->init(Tr("Langue"), language_names, IndexOf(language_codes, settings_.language),
                   [this, language_codes](int index) {
                       if (settings_.language == language_codes[index])
                           return;
                       settings_.language = language_codes[index];
                       Save();
                       SetUiLanguage(settings_.language);
                       brls::Application::notify(
                           Tr("Langue modifiée. Certains textes seront mis à jour au prochain lancement de LunaNX."));
                   });
    list->addView(language);

    // Compte Amazon : pays de la boutique et déconnexion de la console.
    std::vector<std::string> market_labels;
    std::vector<std::string> market_codes;
    for (const auto& market : luna::AmazonMarkets())
    {
        market_labels.push_back(market.native_name);
        market_codes.push_back(market.code);
    }
    auto* market = new brls::SelectorCell();
    market->init(Tr("Compte Amazon"), market_labels, IndexOf(market_codes, settings_.amazon_market),
                 [this, market_codes](int index) {
                     settings_.amazon_market = market_codes[index];
                     // La langue suit la boutique choisie (modifiable juste au-dessus).
                     const std::string language = luna::FindAmazonMarket(settings_.amazon_market).language;
                     if (language != settings_.language)
                     {
                         settings_.language = language;
                         SetUiLanguage(language);
                         brls::Application::notify(Tr(
                             "Langue modifiée. Certains textes seront mis à jour au prochain lancement de LunaNX."));
                     }
                     Save();
                 });
    list->addView(market);

    luna::DeviceRegistration registration;
    const bool registered = luna::AmazonAuth::Load(registration);
    auto* logout = new brls::DetailCell();
    logout->setText(Tr("Se déconnecter d'Amazon"));
    logout->setDetailText(registered ? (registration.customer_name.empty() ? Tr("Connecté")
                                                                           : registration.customer_name)
                                     : Tr("Non connecté"));
    logout->registerClickAction([logout, on_signed_out = std::move(on_signed_out)](brls::View*) {
        luna::DeviceRegistration current;
        const bool registered = luna::AmazonAuth::Load(current);
        // Les données locales partent d'abord : elles sont effacées même sans réseau.
        const bool erased = luna::AmazonAuth::EraseAccountData();
        if (registered)
        {
            // Puis la console est retirée des appareils du compte, sans figer l'interface.
            brls::async([current]() {
                try
                {
                    luna::AmazonAuth::Deregister(current);
                }
                catch (const std::exception& ex)
                {
                    LogRuntimeEvent("auth", "deregister_failed", ex.what());
                }
            });
        }
        logout->setDetailText(Tr("Déconnecté"));
        brls::Application::notify(erased ? Tr("Session Amazon supprimée de la console")
                                         : Tr("Certaines données du compte n'ont pas pu être supprimées de la carte SD."));
        // Le rappel oublie le client en mémoire et annule toute connexion en cours,
        // y compris si une carte SD en lecture seule n'a pas pu être nettoyée.
        brls::sync([on_signed_out] {
            brls::Application::popActivity();
            if (on_signed_out)
                brls::sync(on_signed_out);
        });
        return true;
    });
    list->addView(logout);

    auto* library = new brls::SelectorCell();
    library->init(Tr("Affichage de la bibliothèque"), {Tr("Jaquettes"), Tr("Liste simple")},
                  IndexOf(kLibraryCodes, settings_.library_layout), [this](int index) {
                      settings_.library_layout = kLibraryCodes[index];
                      Save();
                  });
    list->addView(library);

    // 30 images par seconde par défaut, pour la stabilité maximale (sans saccades même
    // quand Luna est chargé), ou 60.
    auto* rate = new brls::SelectorCell();
    rate->init(Tr("Images par seconde"), {"60 FPS", Tr("30 FPS (le plus stable)")},
               IndexOf(kRateSuffixes, RateSuffix(settings_.preset_id)), [this](int index) {
                   settings_ = ApplyStreamPreset(settings_, settings_.resolution + kRateSuffixes[index]);
                   Save();
               });
    list->addView(rate);

#ifdef __SWITCH2__
    // Switch 2 : flux en 1080p (par défaut) ou en 720p, à la même fréquence d'images.
    auto* resolution = new brls::SelectorCell();
    resolution->init(Tr("Résolution du flux"), kResolutionCodes, IndexOf(kResolutionCodes, settings_.resolution),
                     [this](int index) {
                         settings_.resolution = kResolutionCodes[index];
                         settings_ = ApplyStreamPreset(settings_,
                                                       settings_.resolution + RateSuffix(settings_.preset_id));
                         Save();
                     });
    list->addView(resolution);
#endif

    auto* region = new brls::SelectorCell();
    region->init(Tr("Région du serveur"), kRegionCodes, IndexOf(kRegionCodes, settings_.region),
                 [this](int index) {
                     settings_.region = kRegionCodes[index];
                     Save();
                 });
    list->addView(region);

    auto* layout = new brls::SelectorCell();
    layout->init(Tr("Boutons A/B/X/Y"),
                 {Tr("Étiquettes Switch (A = A)"), Tr("Position Xbox (A Switch = B Xbox)")},
                 IndexOf(kLayoutCodes, settings_.controller_layout), [this](int index) {
                     settings_.controller_layout = kLayoutCodes[index];
                     Save();
                 });
    list->addView(layout);

    auto* rumble = new brls::SelectorCell();
    rumble->init(Tr("Intensité des vibrations"), {Tr("Forte"), Tr("Faible")},
                 IndexOf(kRumbleCodes, settings_.rumble_strength), [this](int index) {
                     settings_.rumble_strength = kRumbleCodes[index];
                     Save();
                 });
    list->addView(rumble);

    // + et − : le clavier de LunaONE par-dessus le jeu, pour y saisir du texte, et pour la
    // recherche de la bibliothèque. Coupé, + et − ne font que quitter (5 s) et la recherche
    // ouvre le clavier de la Switch.
    auto* keyboard = new brls::BooleanCell();
    keyboard->init(Tr("Clavier virtuel (+ et −)"), settings_.game_keyboard, [this](bool on) {
        settings_.game_keyboard = on;
        Save();
    });
    list->addView(keyboard);

    // Sa taille et son opacité, changées aussi en jeu (ZL / ZR, L / R) ; sa place, que
    // « D’origine » remet en bas au centre.
    const auto percent_labels = [](int from) {
        std::vector<std::string> labels;
        for (int value = from; value <= 100; value += 10)
            labels.push_back(std::to_string(value) + " %");
        return labels;
    };
    auto* keyboard_size = new brls::SelectorCell();
    keyboard_size->init(Tr("Taille du clavier virtuel"), percent_labels(40), (settings_.keyboard_size - 40) / 10,
                        [this](int index) {
                            settings_.keyboard_size = 40 + index * 10;
                            Save();
                        });
    list->addView(keyboard_size);
    auto* keyboard_opacity = new brls::SelectorCell();
    keyboard_opacity->init(Tr("Opacité du clavier virtuel"), percent_labels(20), (settings_.keyboard_opacity - 20) / 10,
                           [this](int index) {
                               settings_.keyboard_opacity = 20 + index * 10;
                               Save();
                           });
    list->addView(keyboard_opacity);
    const StreamSettings usual;
    const bool moved = settings_.keyboard_x != usual.keyboard_x || settings_.keyboard_y != usual.keyboard_y;
    auto* keyboard_place = new brls::SelectorCell();
    keyboard_place->init(Tr("Position du clavier virtuel"), {Tr("D’origine"), Tr("Personnalisée")}, moved ? 1 : 0,
                         [this](int index) {
                             if (index != 0)
                                 return;
                             const StreamSettings usual;
                             settings_.keyboard_x = usual.keyboard_x;
                             settings_.keyboard_y = usual.keyboard_y;
                             Save();
                         });
    list->addView(keyboard_place);

    // Désactivé : la croix envoie ses flèches seules. Activé : elle pousse le stick
    // gauche à la place, pour les jeux qui ne lisent pas la croix.
    auto* dpad = new brls::BooleanCell();
    dpad->init(Tr("Croix directionnelle comme joystick gauche"), settings_.dpad_as_stick, [this](bool on) {
        settings_.dpad_as_stick = on;
        Save();
    });
    list->addView(dpad);

    // Les combinaisons avec − pour une manette sans sticks (en jeu seulement ; − seul va
    // toujours au jeu) : − + L / R cliquent les sticks, − + croix envoie la vraie croix
    // tant qu'elle pousse le stick gauche, − + A / B / X / Y poussent le stick droit.
    const std::pair<const char*, bool StreamSettings::*> combos[] = {
        {"− + L / R : L3 / R3", &StreamSettings::select_stick_clicks},
        {"− + croix : croix directionnelle", &StreamSettings::select_dpad},
        {"− + A/B/X/Y : joystick droit", &StreamSettings::select_face_stick},
    };
    for (const auto& [title, field] : combos)
    {
        auto* combo = new brls::BooleanCell();
        combo->init(Tr(title), settings_.*field, [this, field = field](bool on) {
            settings_.*field = on;
            Save();
        });
        list->addView(combo);
    }

    // Portée des sticks envoyés au jeu : moins de 100 %, plus lent et plus précis ;
    // plus de 100 %, plus rapide.
    std::vector<std::string> sensitivity_labels;
    for (const int value : StickSensitivities())
        sensitivity_labels.push_back(std::to_string(value) + " %");
    const auto& sensitivities = StickSensitivities();
    const auto chosen = std::find(sensitivities.begin(), sensitivities.end(), settings_.stick_sensitivity);
    auto* sensitivity = new brls::SelectorCell();
    sensitivity->init(Tr("Sensibilité des joysticks"), sensitivity_labels,
                      chosen == sensitivities.end() ? 3 : static_cast<int>(chosen - sensitivities.begin()),
                      [this](int index) {
                          settings_.stick_sensitivity = StickSensitivities()[index];
                          Save();
                      });
    list->addView(sensitivity);

    // Visée gyroscopique : tourner la console ou la manette tourne la vue.
    auto* gyro = new brls::SelectorCell();
    gyro->init(Tr("Visée gyroscopique"), {Tr("Désactivée"), Tr("Joystick droit"), Tr("Souris")},
               IndexOf(kGyroCodes, settings_.gyro_mode), [this](int index) {
                   settings_.gyro_mode = kGyroCodes[index];
                   Save();
               });
    list->addView(gyro);
    std::vector<std::string> gyro_labels;
    for (const int value : GyroSensitivities())
        gyro_labels.push_back(std::to_string(value) + " %");
    auto* gyro_sensitivity = new brls::SelectorCell();
    gyro_sensitivity->init(Tr("Sensibilité du gyroscope"), gyro_labels,
                           IndexOf(gyro_labels, std::to_string(settings_.gyro_sensitivity) + " %"),
                           [this](int index) {
                               settings_.gyro_sensitivity = GyroSensitivities()[index];
                               Save();
                           });
    list->addView(gyro_sensitivity);
    auto* gyro_zl = new brls::BooleanCell();
    gyro_zl->init(Tr("Gyroscope seulement avec ZL"), settings_.gyro_only_zl, [this](bool on) {
        settings_.gyro_only_zl = on;
        Save();
    });
    list->addView(gyro_zl);

    auto* audio = new brls::BooleanCell();
    audio->init(Tr("Son"), settings_.audio_enabled, [this](bool on) {
        settings_.audio_enabled = on;
        Save();
    });
    list->addView(audio);

    auto* volume = new brls::SelectorCell();
    volume->init("Volume", {"x4", "x8", "x12", "x16"},
                 IndexOf(kVolumeValues, std::to_string(settings_.audio_volume)), [this](int index) {
                     settings_.audio_volume = std::stoi(kVolumeValues[index]);
                     Save();
                 });
    list->addView(volume);

    auto* buffer = new brls::SelectorCell();
    buffer->init(Tr("Tampon audio"), {"30 ms", "40 ms", "60 ms", "100 ms"},
                 IndexOf(kBufferValues, std::to_string(settings_.audio_buffer_ms)), [this](int index) {
                     settings_.audio_buffer_ms = std::stoi(kBufferValues[index]);
                     Save();
                 });
    list->addView(buffer);

    // Optimisation vidéo, activée par défaut : le décodeur ne saute plus le filtre de
    // déblocage (moins de blocs à l'image) et décode chaque image dès son arrivée. À
    // couper si le jeu saccade. Pris en compte au lancement du jeu suivant.
    auto* deblocking = new brls::BooleanCell();
    deblocking->init(Tr("Filtre de déblocage"), settings_.deblocking, [this](bool on) {
        settings_.deblocking = on;
        Save();
    });
    list->addView(deblocking);

    auto* low_delay = new brls::BooleanCell();
    low_delay->init(Tr("Mode faible latence"), settings_.low_delay, [this](bool on) {
        settings_.low_delay = on;
        Save();
    });
    list->addView(low_delay);

    auto* debug = new brls::BooleanCell();
    debug->init(Tr("Infos techniques en jeu (L3 + R3)"), settings_.debug_diagnostics, [this](bool on) {
        settings_.debug_diagnostics = on;
        Save();
    });
    list->addView(debug);

    // Compare la version installée à la dernière publiée sur GitHub.
    auto* updates = new brls::DetailCell();
    updates->setText(Tr("Vérifier les mises à jour"));
    updates->setDetailText(TrFormat("Version installée : {}", {kAppVersion}));
    updates->registerClickAction([this, updates](brls::View*) {
        if (checking_update_)
            return true;
        checking_update_ = true;
        updates->setDetailText(Tr("Vérification…"));
        auto alive = alive_;
        brls::async([this, alive, updates]() {
            const UpdateCheckResult result = CheckForUpdate();
            brls::sync([this, alive, updates, result]() {
                if (!*alive)
                    return;
                checking_update_ = false;
                if (!result.ok)
                {
                    updates->setDetailText(Tr("Vérification impossible"));
                    brls::Application::notify(
                        Tr("Impossible de contacter GitHub. Vérifie la connexion Internet puis réessaie."));
                }
                else if (result.update_available)
                {
                    updates->setDetailText(TrFormat("Version {} disponible", {result.latest_version}));
                    brls::Application::notify(TrFormat(
                        "Nouvelle version {} disponible sur github.com/kazar-root/LunaNX/releases",
                        {result.latest_version}));
                }
                else
                {
                    updates->setDetailText(TrFormat("À jour (version {})", {kAppVersion}));
                }
            });
        });
        return true;
    });
    list->addView(updates);

    auto* origin = new brls::DetailCell();
    origin->setText(Tr("Création et origine"));
    origin->setDetailText("KazaR-RooT");
    origin->registerClickAction([](brls::View*) {
        auto* dialog = new brls::Dialog("KazaR-RooT");
        dialog->addButton(Tr("Fermer"), [] {});
        dialog->setCancelable(true);
        dialog->open();
        return true;
    });
    list->addView(origin);

    // DarkevilPT a dessiné la console spatiale de LunaONE 2.0, reprise ici.
    auto* design = new brls::DetailCell();
    design->setText(Tr("Design de l’interface"));
    design->setDetailText("DarkevilPT");
    list->addView(design);

    auto* about = new brls::Label();
    about->setText(TrFormat("LunaNX {} · par KazaR-RooT · licence GPL-3.0\nClient non officiel, sans lien "
                            "avec Amazon ni Nintendo.\nQuitter une partie : + et − (5 s) · clavier : + et − · infos : L + R + −.",
                            {kAppVersion}));
    about->setFontSize(15);
    about->setTextColor(nvgRGB(130, 134, 145));
    about->setMarginTop(20);
    list->addView(about);

    registerAction(Tr("Retour"), brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity();
        return true;
    });
}

SettingsView::~SettingsView()
{
    *alive_ = false;
}

void SettingsView::Save()
{
    SaveStreamSettings(settings_);
    // « Position Xbox » inverse aussi A/B et X/Y dans les menus de LunaNX.
    brls::Application::setSwapInputKeys(SwapsMenuButtons(settings_.controller_layout));
}

} // namespace lunanx
