// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=4354a4d86b2d7393e3db
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).
#include "core/source_origin.hpp"
LUNANX_SOURCE_ORIGIN(u4354a4d86b2d7393e3db, "4354a4d86b2d7393e3db")

// LunaNX — client Amazon Luna non officiel pour Nintendo Switch.
// Copyright (C) 2026 KazaR-RooT — licence GPL-3.0 (voir LICENSE).

#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef __SWITCH2__
#include <switch2/services/vi2.h>
#endif

#include <curl/curl.h>

#include <borealis.hpp>

#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <string>

#include "core/app_paths.hpp"
#include "core/app_version.hpp"
#include "core/i18n.hpp"
#include "core/stream_settings.hpp"
#include "core/runtime_journal.hpp"
#include "core/provenance.hpp"
#include "input/controller_layout.hpp"
#include "shortcuts/home_shortcuts.hpp"
#include "ui/cover_image_cache.hpp"
#include "ui/library_view.hpp"
#include "ui/theme.hpp"

#ifdef __SWITCH2__
namespace
{

// Switch 2 : mode (portable ou TV), taille de la fenêtre et fréquence de l'écran, notés
// dans le journal au démarrage puis à chaque changement (au plus une fois par seconde).
void LogDisplayState(bool force)
{
    static std::string last;
    static u64 last_check = 0;
    const u64 now = armTicksToNs(armGetSystemTick());
    if (!force && now - last_check < 1'000'000'000ULL)
        return;
    last_check = now;

    u32 width = 0, height = 0;
    nwindowGetDimensions(nwindowGetDefault(), &width, &height);
    s32 default_width = 0, default_height = 0;
    appletGetDefaultDisplayResolution(&default_width, &default_height);
    u32 hz = 0;
    bool vrr = false;
    Vi2Display* display = nullptr;
    if (!force && R_SUCCEEDED(nwindowGetVi2Display(nwindowGetDefault(), &display)))
        vi2QueryDisplayRefreshRate(display, &hz, &vrr);
    std::string state = std::string("mode=") +
                        (appletGetOperationMode() == AppletOperationMode_Handheld ? "handheld" : "docked") +
                        " window=" + std::to_string(width) + "x" + std::to_string(height) +
                        " default=" + std::to_string(default_width) + "x" + std::to_string(default_height);
    if (hz)
        state += " refresh=" + std::to_string(hz) + "Hz vrr=" + (vrr ? "on" : "off");
    if (state == last)
        return;
    last = state;
    lunanx::LogRuntimeEvent("display", "state", state);
}

} // namespace
#endif

int main(int argc, char* argv[])
{
    lunanx::PrepareAppStorage();
    lunanx::InitializeRuntimeJournal(lunanx::kAppVersion);
    // Le chemin du .nro, et le jeu demandé par un raccourci du menu HOME.
    lunanx::shortcuts::ReadLaunchArguments(argc, argv);
    lunanx::LogRuntimeEvent("app", "provenance", lunanx::BuildProvenanceSummary());
#ifdef __SWITCH__
    appletSetWirelessPriorityMode(AppletWirelessPriorityMode_OptimizedForWlan);
#endif

    int exit_code = EXIT_FAILURE;
    try
    {
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
            throw std::runtime_error("curl_global_init");
        // Langue choisie dans les réglages (anglais au premier lancement). Borealis n'a ses
        // propres textes (indications des boutons) qu'en anglais et en français.
        lunanx::SetUiLanguage(lunanx::LoadStreamSettings().language);
        brls::Platform::APP_LOCALE_DEFAULT = lunanx::UiLanguage() == "fr" ? "fr" : "en-US";
        if (!brls::Application::init())
            throw std::runtime_error("brls::Application::init");

#ifdef __SWITCH2__
        LogDisplayState(true);
#endif
        brls::Application::createWindow("LunaNX");
        // Polices Nunito et palette LunaNX (après la fenêtre : il faut le contexte NanoVG).
        lunanx::ui::InitializeTheme();
        // Plus sert de bouton Start en jeu : on désactive la sortie globale de Borealis.
        brls::Application::setGlobalQuit(false);
        brls::Application::setFPSStatus(false);
        // « Position Xbox » inverse aussi A/B et X/Y dans les menus (comme NxNow).
        brls::Application::setSwapInputKeys(lunanx::SwapsMenuButtons(lunanx::LoadStreamSettings().controller_layout));
        brls::Application::pushActivity(new lunanx::LibraryActivity(new lunanx::LibraryView()),
                                        brls::TransitionAnimation::FADE);

        while (brls::Application::mainLoop())
        {
#ifdef __SWITCH2__
            LogDisplayState(false);
#endif
        }
        exit_code = EXIT_SUCCESS;
    }
    catch (const std::exception& ex)
    {
        lunanx::LogRuntimeEvent("app", "fatal", ex.what());
    }

    lunanx::ShutdownImageCache();
    lunanx::ShutdownRuntimeJournal();
    curl_global_cleanup();
    return exit_code;
}
