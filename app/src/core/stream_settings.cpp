// LunaNX-Origin: KazaR-RooT | urn:uuid:57e9877e-564c-4275-ae2a-a70f276bfbed | unit=72228dd1ac23967ee0d0
// Project origin: https://github.com/kazar-root/LunaNX (third-party notices remain applicable).
#include "core/source_origin.hpp"
LUNANX_SOURCE_ORIGIN(u72228dd1ac23967ee0d0, "72228dd1ac23967ee0d0")

#include "stream_settings.hpp"

#include "app_paths.hpp"
#include "atomic_file_replace.hpp"

#include <jansson.h>

#include <algorithm>
#include <memory>

namespace lunanx
{
namespace
{

using JsonPtr = std::unique_ptr<json_t, decltype(&json_decref)>;

std::string SettingsPath()
{
    return AppHomePath() + "/stream_settings.json";
}

std::string JsonField(json_t* object, const char* key, const std::string& fallback)
{
    json_t* value = json_object_get(object, key);
    return json_is_string(value) ? json_string_value(value) : fallback;
}

int JsonInt(json_t* object, const char* key, int fallback)
{
    json_t* value = json_object_get(object, key);
    return json_is_integer(value) ? static_cast<int>(json_integer_value(value)) : fallback;
}

bool JsonBool(json_t* object, const char* key, bool fallback)
{
    json_t* value = json_object_get(object, key);
    return json_is_boolean(value) ? json_is_true(value) : fallback;
}

bool OneOf(const std::string& value, std::initializer_list<const char*> allowed)
{
    return std::any_of(allowed.begin(), allowed.end(),
                       [&value](const char* item) { return value == item; });
}

StreamSettings Normalize(StreamSettings settings)
{
    // 720p à 30 i/s (le plus stable, par défaut) ou à 60 i/s (choisi dans les réglages).
    // Sur Switch 2, la résolution (1080p par défaut, ou 720p) se choisit à part.
    // Décodeur logiciel et traitement adaptatif restent fixes : la combinaison la plus
    // fluide sur Switch. Ils remplacent toute valeur enregistrée par une version précédente.
#ifdef __SWITCH2__
    if (!OneOf(settings.resolution, {"1080p", "720p"}))
        settings.resolution = "1080p";
#else
    settings.resolution = "720p";
#endif
    const bool rate30 = OneOf(settings.preset_id, {"720p30", "1080p30"});
    settings.preset_id = settings.resolution + (rate30 ? "30" : "60");
    settings.video_backend = "Software";
    settings.image_quality_mode = "Adaptive";
    settings = ApplyStreamPreset(settings, settings.preset_id);
    settings.audio_volume = std::clamp(settings.audio_volume, 100, 1600);
    settings.audio_buffer_ms = std::clamp(settings.audio_buffer_ms, 30, 100);
    if (!OneOf(settings.controller_layout, {"Xbox", "Switch"}))
        settings.controller_layout = "Xbox";
    if (!OneOf(settings.library_layout, {"Covers", "List"}))
        settings.library_layout = "Covers";
    if (!OneOf(settings.language, {"de", "en", "es", "fr", "it", "nl", "pl", "pt", "ru", "sv", "zh"}))
        settings.language = "en";
    if (!OneOf(settings.amazon_market, {"fr", "de", "co.uk", "es", "it", "pl", "nl", "se", "com.be", "at", "pt", "lu", "com", "ca"}))
        settings.amazon_market.clear();
    if (settings.region.empty())
        settings.region = "Auto";
    if (!OneOf(settings.rumble_strength, {"High", "Low"}))
        settings.rumble_strength = "High";
    const auto& sensitivities = StickSensitivities();
    if (std::find(sensitivities.begin(), sensitivities.end(), settings.stick_sensitivity) == sensitivities.end())
        settings.stick_sensitivity = 100;
    if (!OneOf(settings.gyro_mode, {"Off", "Stick", "Mouse"}))
        settings.gyro_mode = "Off";
    const auto& gyro = GyroSensitivities();
    if (std::find(gyro.begin(), gyro.end(), settings.gyro_sensitivity) == gyro.end())
        settings.gyro_sensitivity = 100;
    // Par pas de 10, comme dans le jeu.
    if (settings.keyboard_size < 40 || settings.keyboard_size > 100 || settings.keyboard_size % 10 != 0)
        settings.keyboard_size = 100;
    if (settings.keyboard_opacity < 20 || settings.keyboard_opacity > 100 || settings.keyboard_opacity % 10 != 0)
        settings.keyboard_opacity = 100;
    settings.keyboard_x = std::clamp(settings.keyboard_x, 0, 100);
    settings.keyboard_y = std::clamp(settings.keyboard_y, 0, 100);
    return settings;
}

} // namespace

const std::vector<StreamSettings>& StreamPresets()
{
    static const std::vector<StreamSettings> presets = [] {
        StreamSettings p720;
        p720.preset_id = "720p60";
        p720.label = "720p · 60 i/s";
        p720.width = 1280;
        p720.height = 720;
        p720.fps = 60;
        p720.bitrate_kbps = 10000;

        StreamSettings p720_30 = p720;
        p720_30.preset_id = "720p30";
        p720_30.label = "720p · 30 i/s";
        p720_30.fps = 30;

        // Switch 2 seulement (Normalize garde le 720p sur Switch). Débit de départ du
        // client web de Luna en 1080p.
        StreamSettings p1080;
        p1080.preset_id = "1080p60";
        p1080.label = "1080p · 60 i/s";
        p1080.width = 1920;
        p1080.height = 1080;
        p1080.fps = 60;
        p1080.bitrate_kbps = 15000;

        StreamSettings p1080_30 = p1080;
        p1080_30.preset_id = "1080p30";
        p1080_30.label = "1080p · 30 i/s";
        p1080_30.fps = 30;

        return std::vector<StreamSettings> {p720, p720_30, p1080, p1080_30};
    }();
    return presets;
}

const std::vector<int>& StickSensitivities()
{
    static const std::vector<int> values {25, 50, 75, 100, 125, 150, 175, 200};
    return values;
}

const std::vector<int>& GyroSensitivities()
{
    static const std::vector<int> values {25, 50, 75, 100, 125, 150, 200, 250, 300, 400};
    return values;
}

StreamSettings ApplyStreamPreset(const StreamSettings& current, const std::string& preset_id)
{
    StreamSettings result = current;
    const auto& presets = StreamPresets();
    auto found = std::find_if(presets.begin(), presets.end(),
                              [&preset_id](const StreamSettings& p) { return p.preset_id == preset_id; });
    const StreamSettings& preset = found != presets.end() ? *found : presets.front();
    result.preset_id = preset.preset_id;
    result.label = preset.label;
    result.width = preset.width;
    result.height = preset.height;
    result.fps = preset.fps;
    result.bitrate_kbps = preset.bitrate_kbps;
    return result;
}

StreamSettings LoadStreamSettings()
{
    StreamSettings settings;
    json_error_t error {};
    JsonPtr root(json_load_file(SettingsPath().c_str(), 0, &error), &json_decref);
    if (!root || !json_is_object(root.get()))
        return Normalize(settings);

    json_t* r = root.get();
    settings.preset_id = JsonField(r, "preset", settings.preset_id);
    // 4.0.0 passe tout le monde à 30 i/s une fois, le plus stable : beaucoup gardaient
    // le 60 i/s d'avant sans l'avoir choisi. Le 60 i/s choisi ensuite reste enregistré.
    if (!JsonBool(r, "fps_reset_4_0", false))
        settings.preset_id = "720p30";
#ifdef __SWITCH2__
    // Absent des réglages d'avant ce choix : 1080p par défaut.
    settings.resolution = JsonField(r, "resolution", settings.resolution);
#endif
    settings.region = JsonField(r, "region", settings.region);
    settings.audio_enabled = JsonBool(r, "audio_enabled", settings.audio_enabled);
    settings.audio_volume = JsonInt(r, "audio_volume", settings.audio_volume);
    settings.audio_buffer_ms = JsonInt(r, "audio_buffer_ms", settings.audio_buffer_ms);
    settings.video_backend = JsonField(r, "video_backend", settings.video_backend);
    settings.debug_diagnostics = JsonBool(r, "debug_diagnostics", settings.debug_diagnostics);
    settings.controller_layout = JsonField(r, "controller_layout", settings.controller_layout);
    settings.image_quality_mode = JsonField(r, "image_quality_mode", settings.image_quality_mode);
    settings.library_layout = JsonField(r, "library_layout", settings.library_layout);
    settings.amazon_market = JsonField(r, "amazon_market", settings.amazon_market);
    settings.language = JsonField(r, "language", settings.language);
    settings.rumble_strength = JsonField(r, "rumble_strength", settings.rumble_strength);
    settings.game_keyboard = JsonBool(r, "game_keyboard", settings.game_keyboard);
    settings.dpad_as_stick = JsonBool(r, "dpad_as_stick", settings.dpad_as_stick);
    settings.select_stick_clicks = JsonBool(r, "select_stick_clicks", settings.select_stick_clicks);
    settings.select_dpad = JsonBool(r, "select_dpad", settings.select_dpad);
    settings.select_face_stick = JsonBool(r, "select_face_stick", settings.select_face_stick);
    settings.deblocking = JsonBool(r, "deblocking", settings.deblocking);
    settings.low_delay = JsonBool(r, "low_latency", settings.low_delay);
    settings.stick_sensitivity = JsonInt(r, "stick_sensitivity", settings.stick_sensitivity);
    settings.gyro_mode = JsonField(r, "gyro_mode", settings.gyro_mode);
    settings.gyro_sensitivity = JsonInt(r, "gyro_sensitivity", settings.gyro_sensitivity);
    settings.gyro_only_zl = JsonBool(r, "gyro_only_zl", settings.gyro_only_zl);
    settings.keyboard_size = JsonInt(r, "virtual_keyboard_size", settings.keyboard_size);
    settings.keyboard_opacity = JsonInt(r, "virtual_keyboard_opacity", settings.keyboard_opacity);
    settings.keyboard_x = JsonInt(r, "virtual_keyboard_x", settings.keyboard_x);
    settings.keyboard_y = JsonInt(r, "virtual_keyboard_y", settings.keyboard_y);
    return Normalize(settings);
}

bool SaveStreamSettings(const StreamSettings& settings)
{
    PrepareAppStorage();
    const StreamSettings clean = Normalize(settings);
    JsonPtr root(json_object(), &json_decref);
    json_t* r = root.get();
    json_object_set_new(r, "preset", json_string(clean.preset_id.c_str()));
    json_object_set_new(r, "fps_reset_4_0", json_true());
#ifdef __SWITCH2__
    json_object_set_new(r, "resolution", json_string(clean.resolution.c_str()));
#endif
    json_object_set_new(r, "region", json_string(clean.region.c_str()));
    json_object_set_new(r, "audio_enabled", json_boolean(clean.audio_enabled));
    json_object_set_new(r, "audio_volume", json_integer(clean.audio_volume));
    json_object_set_new(r, "audio_buffer_ms", json_integer(clean.audio_buffer_ms));
    json_object_set_new(r, "video_backend", json_string(clean.video_backend.c_str()));
    json_object_set_new(r, "debug_diagnostics", json_boolean(clean.debug_diagnostics));
    json_object_set_new(r, "controller_layout", json_string(clean.controller_layout.c_str()));
    json_object_set_new(r, "image_quality_mode", json_string(clean.image_quality_mode.c_str()));
    json_object_set_new(r, "library_layout", json_string(clean.library_layout.c_str()));
    json_object_set_new(r, "language", json_string(clean.language.c_str()));
    json_object_set_new(r, "amazon_market", json_string(clean.amazon_market.c_str()));
    json_object_set_new(r, "rumble_strength", json_string(clean.rumble_strength.c_str()));
    json_object_set_new(r, "game_keyboard", json_boolean(clean.game_keyboard));
    json_object_set_new(r, "dpad_as_stick", json_boolean(clean.dpad_as_stick));
    json_object_set_new(r, "select_stick_clicks", json_boolean(clean.select_stick_clicks));
    json_object_set_new(r, "select_dpad", json_boolean(clean.select_dpad));
    json_object_set_new(r, "select_face_stick", json_boolean(clean.select_face_stick));
    json_object_set_new(r, "deblocking", json_boolean(clean.deblocking));
    json_object_set_new(r, "low_latency", json_boolean(clean.low_delay));
    json_object_set_new(r, "stick_sensitivity", json_integer(clean.stick_sensitivity));
    json_object_set_new(r, "gyro_mode", json_string(clean.gyro_mode.c_str()));
    json_object_set_new(r, "gyro_sensitivity", json_integer(clean.gyro_sensitivity));
    json_object_set_new(r, "gyro_only_zl", json_boolean(clean.gyro_only_zl));
    json_object_set_new(r, "virtual_keyboard_size", json_integer(clean.keyboard_size));
    json_object_set_new(r, "virtual_keyboard_opacity", json_integer(clean.keyboard_opacity));
    json_object_set_new(r, "virtual_keyboard_x", json_integer(clean.keyboard_x));
    json_object_set_new(r, "virtual_keyboard_y", json_integer(clean.keyboard_y));

    char* text = json_dumps(r, JSON_INDENT(2));
    if (!text)
        return false;
    const bool ok = WriteFileAtomically(SettingsPath(), text);
    free(text);
    return ok;
}

std::string FormatStreamSettings(const StreamSettings& settings)
{
    return settings.label + " · " + std::to_string(settings.bitrate_kbps / 1000) +
           " Mb/s · région " + settings.region;
}

} // namespace lunanx
