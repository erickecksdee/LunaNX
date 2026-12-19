> **This is a modified version of [LunaNX](https://github.com/kazar-root/LunaNX) by KazaR-RooT** (based on 5.0.0, December 2026), under the same GPL-3.0 license. Changes:
>
> - Gyro aiming (Settings › Gyro aiming: off, right stick or mouse), with its own sensitivity and an option to use it only while ZL is held. Off by default.
> - A/B/X/Y use the Xbox positions by default.
> - Moving through an empty game list no longer closes the app, and the drawing command buffer is larger, for an out-of-memory crash seen when opening the search keyboard.
>
> Builds come from this repository's Actions tab. Please report problems with these changes here, not to the original project.

<p align="center">
  <img src="resources/img/lunanx_logo.png" width="260" alt="LunaNX 5.0.0 logo">
</p>

<h1 align="center">LunaNX 5.0.0</h1>
<p align="center"><strong>Amazon Luna cloud gaming on Nintendo Switch and Switch 2</strong></p>

<p align="center">
  <a href="https://github.com/kazar-root/LunaNX/releases/tag/v5.0.0"><img src="https://img.shields.io/badge/release-v5.0.0-6fe3ff" alt="Release v5.0.0"></a>
  <img src="https://img.shields.io/badge/platform-Switch%20%7C%20Switch%202%20Homebrew-e60012" alt="Nintendo Switch and Switch 2 homebrew">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-blue" alt="GPL-3.0 license"></a>
</p>

Play your Amazon Luna library directly on a homebrew-enabled Nintendo Switch and Switch 2, with no PC
streaming host required. Browse your games, sign in with an Amazon code and start playing
with Joy-Con, a Pro Controller or the console in handheld mode.

**Created by KazaR-RooT.** This is the official LunaNX repository.

**[Download LunaNX 5.0.0](https://github.com/kazar-root/LunaNX/releases/tag/v5.0.0)** ·
[Installation guide](INSTALLATION.md) · [Release notes](RELEASE_NOTES.md) · [Report an issue](https://github.com/kazar-root/LunaNX/issues)

> LunaNX is an unofficial community project, independent of Amazon and Nintendo. You need
> your own Amazon account with access to Luna. Available games depend on your country and subscription.

![LunaNX 3.0 library and Top 10](docs/screenshots/v3/library.jpg)

**You can even play Warhammer 40,000: Space Marine 2 on the Switch with LunaNX, since December 4, 2026.**

![Warhammer 40,000: Space Marine 2 in the LunaNX library on a Nintendo Switch](docs/screenshots/v3/space-marine-2.jpg)

## What's new in 5.0.0

The new design of [LunaONE V2.0](https://github.com/kazar-root/LunaONE/releases/tag/V2.0), by
**[DarkevilPT](https://github.com/DarkevilPT)**: a console in deep space.

- **The space console's colours**: deep navy glass, ion cyan for the focus and the buttons,
  amber for Luna Premium, cards with a cyan edge.
- **A starry sky behind the library**: nebula clouds, orbits and stars over the selected
  game's artwork.
- **A new sign-in card**, with the welcome title « Your Luna play space ».
- **Covers on the SD card stay tidy**: LunaNX already kept them in
  `sdmc:/switch/LunaNX/cache/images`; past 300 MB, the oldest now go.

The controls do not change.

## What's new in 4.4.0

The shortcuts of [LunaONE V1.8](https://github.com/kazar-root/LunaONE/releases/tag/V1.8) and NxNow
for controllers without sticks, with **−** as Select. Three new rows in **Settings**, off by
default; each works in game only, and **−** pressed alone still reaches the game.

- **− + A / B / X / Y: the right stick.** Hold **−** and press **X**, **B**, **Y** or **A**: the
  right stick goes up, down, left or right, toward the button's place. Two buttons side by side
  make a diagonal. The button stays the stick until you let it go.
- **− + L / R: L3 / R3**, the stick clicks.
- **− + D-pad: the D-pad**, while **D-pad as left stick** is on.
- **Xbox position also swaps the menus.** With **Settings › A/B/X/Y buttons › Xbox position**,
  LunaNX's menus and the purple keyboard follow the game: **B** confirms and **A** goes back,
  **Y** does what X did. The keyboard's legend names those buttons.

A quick **−** goes to the game when it is let go; held longer than 0.4 seconds, or with another
button, it goes as it is. **+ and −** stay the keyboard (held 5 seconds, leave the game), and
**L + R + −** the info.

## What's new in 4.3.0

The same shortcuts as [LunaONE V1.7](https://github.com/kazar-root/LunaONE/releases/tag/V1.7), and
the purple keyboard for the search.

- **+ and −, pressed briefly: the on-screen keyboard** (it was **L + ZL + R + ZR**). It opens
  when both are let go; the game gets neither of them.
- **+ and −, held for 5 seconds: leave the game** (it was **ZL + ZR + −**).
  **Ctrl + Alt + Shift + Q** on a USB keyboard still leaves.
- **L + R + −: the stream's info** (battery, clock, bitrate, FPS), shown or hidden. None of the
  three buttons reaches the game while they are held.
- **Search with the purple keyboard.** The **Search** button, or **+ and −** in the library,
  opens the keyboard of the game over the library: the D-pad or the left stick picks the
  letters, **A** types, **B** deletes, **+** searches and **−** closes. The games found are
  then chosen straight away with the controller. With **Settings › Virtual keyboard** off, the
  search uses the Switch's keyboard as before.

LunaONE uses the same buttons on every platform: View + Menu and LB + RB + View on an Xbox
controller or the virtual gamepad, Share + Options and L1 + R1 + Share on PlayStation,
SELECT + START and L1 + R1 + SELECT on Anbernic handhelds.

## What's new in 4.2.0

The on-screen keyboard of LunaONE V1.6: resize it, move it, see the game through it.

- **Size and opacity.** In game, with the keyboard open (**L + ZL + R + ZR**), **ZL** / **ZR**
  make it smaller or larger (40 % to 100 %) and **L** / **R** less or more opaque (20 % to
  100 %): the game shows through it, and the letters of the keys stay readable. On the
  console's screen, the **−** and **+** beside the line of text do the same.
- **Move it with a finger.** Hold the line of text or the edge of the keyboard for 3 seconds:
  a purple bar fills, then the keyboard follows your finger. It stays where you leave it.
- **Symbols and accented letters.** **L3** or the **@#&** key shows two pages of symbols;
  **ABC** brings the letters back. **−** now closes the keyboard, and **+** still sends Enter
  and closes it.
- **Settings › On-screen keyboard size**, **On-screen keyboard opacity** and **On-screen
  keyboard position** keep what you chose in game; **Default** puts the keyboard back at the
  bottom.

## What's new in 4.1.0

The video optimization and stick sensitivity of LunaONE V1.5, on Switch and Switch 2.

- **Video optimization, on by default.** Two new settings, both **activated by default**, can
  be turned off in **Settings** at any time:
  - **Deblocking filter**: the Switch decodes the stream in software, and until 4.0.0 LunaNX
    skipped part of H.264's deblocking filter to save time. It now applies the whole filter,
    which removes the blocks that compression leaves on the picture. If a game stutters, turn
    it off in **Settings › Deblocking filter**.
  - **Low latency mode**: each picture is decoded as soon as it arrives. Turned off, the
    decoder works on several pictures at once: more throughput, a little more latency.

  Both take effect at the next game. Thanks to **Kronos256**, who found this combination on
  Anbernic handhelds.
- **Settings › Stick sensitivity**: from 25 % to 200 % in steps of 25 % (100 % by default).
  Below 100 % the sticks are slower and more precise, above 100 % faster. The D-pad as left
  stick still pushes the stick all the way.

## What's new in 4.0.0

A new version, with Nintendo Switch 2 support and an on-screen keyboard that works in games.

- **Nintendo Switch 2 version.** Download **LunaNX-Switch2.nro** for a Switch 2 and
  **LunaNX.nro** for a Switch, Switch OLED or Switch Lite: the two consoles need separate files.
  On Switch 2, LunaNX streams in **1080p** by default (720p in **Settings › Stream resolution**)
  and draws with Vulkan. HOME Menu shortcuts are not available there. Thanks to Zak Thompson,
  who gave me the idea and the Switch 2 port
  ([pull request #7](https://github.com/kazar-root/LunaNX/pull/7)).
- **An on-screen keyboard that works in games.** Games such as Fallout 4 ask you to type a
  name or other details during play. Press **L + ZL + R + ZR** together: a keyboard in your
  language (AZERTY in French, QWERTZ in German…) appears over the game, the same as in LunaONE,
  and each key reaches the game as soon as it is typed. D-pad or left stick to move, **A**
  types, **B** deletes, **X** is a space, **Y** is Shift, **+** sends Enter and closes it,
  **L + ZL + R + ZR** closes it. On the console's screen, tap the keys. Turn it off in
  **Settings › Virtual keyboard** for a game that uses that combination.
- **Previous and next pages beside PLAY.** The library shows ten games at a time; the
  **‹ 10 previous** and **10 next ›** buttons next to **PLAY** turn the pages, as in LunaONE
  (**L** and **R** still do too).
- **30 FPS by default** on both consoles, the most stable choice. 4.0.0 switches every console
  to 30 FPS once; 60 FPS stays one click away in **Settings › Frame rate**, and is kept once chosen.
- **The D-pad is a D-pad again.** Until 3.1.3 it also pushed the left stick, so some games
  saw a stick where they expected the D-pad. It now sends only its arrows. For games that ignore
  the D-pad, **Settings › D-pad as left stick** makes it push the left stick instead.
- **Settings › Rumble strength**: High or Low. Controllers no longer rumble faintly at startup.

![The on-screen keyboard over Fallout 4 GOTY on a Nintendo Switch: the character's name, "hello world", typed in game](docs/screenshots/v3/fallout4-keyboard.jpg)
<p align="center"><sub>The on-screen keyboard in Fallout 4 GOTY on a Nintendo Switch: the name typed with the keyboard reaches the game's registration form.</sub></p>

## What's new in 3.1.3

- **Choose 30 or 60 FPS.** **Settings › Frame rate** now offers 30 FPS, the most stable choice
  when Luna is busy and frames skip. 60 FPS stays the default. See
  [Streaming resolution and FPS settings](#streaming-resolution-and-fps-settings).

## What's new in 3.1.2

- **HOME Menu shortcuts.** Put any Luna game on the Switch HOME Menu as its own icon, made from
  its cover; the icon starts the game straight in LunaNX. To create one:
  1. in the library, select the game;
  2. go up to **Main menu** (top left) and press **A**;
  3. choose **Create a shortcut**, then **Create**.

  **Main menu → Add LunaNX to the HOME Menu** adds an icon for LunaNX itself, which always
  starts it with all of the console's memory. Shortcuts need Atmosphère with signature patches,
  as every homebrew forwarder does, and LunaNX.nro must stay in `sdmc:/switch/LunaNX/`. Thanks
  to @sdiraimondo for the idea.

## What's new in 3.1.1

- **USB keyboard and mouse in game.** Plug them into the console or the dock: they reach the game
  as on Luna's website, alongside the Joy-Con. Keys follow their place on a US QWERTY keyboard,
  as games expect for WASD. The mouse cursor shows while the game leaves the pointer free and
  hides when the game takes over the mouse, as in first-person games.
  **Ctrl + Alt + Shift + Q** leaves the game.
- **The battery reads right in handheld mode.** The performance line (**+** and **−** together)
  said « Charging » on a console with no cable plugged in, and estimated no remaining time.
  LunaNX now asks the Switch for the charger and the battery level directly.

## What's new in 3.1

- **Searching no longer closes LunaNX.** **+** and **−** no longer quit from the library. The
  Switch keyboard confirms with **+**, which could still be held when the results appeared.
  Quit with **Main menu → Quit** or the HOME button.
- **Search finds every game.** It covers the whole catalog instead of only the section on screen,
  and also asks Luna's own search service, so games that were not loaded yet and titles typed
  with a typo are found. Accents, case, punctuation, ™/® symbols and word order are ignored.
- **More complete All games.** Background exploration now loads the rows that Luna sends
  separately, and games found by a search are added to All games.

## What's new in 3.0

- **A redesigned interface and a new logo.** Browse an animated cover carousel over the
  selected game's artwork. Header icons have permanent labels, the active Luna profile has
  its own avatar, and the status bar shows the actual Wi-Fi or Ethernet connection.
- **Optimized streaming and responsiveness.** The 720p/60 H.264 streaming path uses bounded
  decode queues, latest-frame presentation and adaptive image tuning to keep gameplay responsive.
  Artwork loading and catalog exploration also run in the background.
- **Live in-game performance information.** Press **+ and − together** to show battery level,
  estimated remaining battery time, the clock, measured stream bitrate and presented FPS
  in one compact line. Press the shortcut again to hide it.
- **A simpler Amazon sign-in method.** Choose your country, scan the QR code or open the
  displayed official Amazon page, then enter the short code. LunaNX signs in automatically
  after confirmation. Your phone can use another Wi-Fi network or mobile data.
- **A more useful home screen.** Navigation is now **Main menu → Top 10 → Continue playing →
  All games → Search**. LunaNX starts on Top 10, or Continue playing when recent games are
  detected. Luna Premium remains accessible from the main menu.
- **Continue playing that keeps your games available.** Local launches are saved and matched
  to the current catalog; Luna's account history is loaded too, including separate collections.
  The latest console launches appear first, without duplicates.
- **Better touch browsing and cover artwork.** Tap a cover to select it, swipe to browse and
  use PLAY to launch. Portrait artwork is retained when a game also has a landscape banner;
  images fit their cards without stretching or cutting off the cover.
- **A clearer launch screen and settings.** The centered LunaNX logo sits above the game name
  and launch status. Country choices show country names only, the settings scrollbar has its
  own space, and a small white version label appears only on the main library screen.

## Streaming resolution and FPS settings

LunaNX streams in 720p (1080p on Switch 2) at 30 FPS by default since 4.0.0, and 60 FPS is in **Settings › Frame rate**.

Depending on your Luna subscription and the time of day you play, 60 FPS may work perfectly fine. However, if you want the most stable experience under all conditions and want to avoid frame skipping issues, switch to 30 FPS in **Settings › Frame rate**.

**Recommendation:**
- **30 FPS:** recommended for maximum stability and compatibility.
- **60 FPS:** available for users who want smoother gameplay. Performance may vary depending on your subscription and playing conditions.
- **Resolution:** the Switch decodes the stream in software, so LunaNX stays at 720p there. The Switch 2 streams in 1080p, or 720p in **Settings › Stream resolution**. The 2K (1440p) and 4K (2160p) options, anticipating future Amazon Luna support, are in [LunaONE](https://github.com/kazar-root/LunaONE) for computers, phones and TVs.

If you experience frame skipping, switching to 30 FPS is the recommended workaround.

## Screenshots

These are real console captures supplied by the creator. The interface supports multiple
languages; individual captures may show different language settings.

| Continue playing | Search results and corrected covers |
| --- | --- |
| ![Continue playing](docs/screenshots/v3/continue-playing.jpg) | ![Sonic search results](docs/screenshots/v3/search-results.jpg) |
| **Branded game launch screen** | **Live performance overlay** |
| ![Launching a game](docs/screenshots/v3/game-launch.jpg) | ![Battery, bitrate and FPS during gameplay](docs/screenshots/v3/performance-overlay.jpg) |
| **On-screen game search** | **Language selection** |
| ![Search keyboard](docs/screenshots/v3/search-keyboard.jpg) | ![Language settings](docs/screenshots/v3/languages.jpg) |

![STAR WARS: Galactic Racer running through LunaNX](docs/screenshots/v3/galactic-racer.jpg)

## Get started

1. Download **LunaNX.nro** from the [latest release](https://github.com/kazar-root/LunaNX/releases/latest).
2. Copy it to **sdmc:/switch/LunaNX/LunaNX.nro**.
3. Open the Homebrew Menu in **application mode**: hold **R** while launching a game, then select LunaNX.
4. Choose your country and **Simplified sign-in (Amazon code)**. Confirm the code on Amazon;
   the library opens automatically.

See [INSTALLATION.md](INSTALLATION.md) for updating, account management and file locations.

Amazon may display **Audible for iPhone** during sign-in or in its device notifications.
This is the compatibility profile used by the current sign-in implementation. Enter your
password only on the official Amazon page shown by LunaNX.

## Controls

| Action | Control |
| --- | --- |
| Start the selected game | **A** or the **PLAY** button |
| Browse covers | D-pad, left stick, or horizontal touch swipe |
| Select by touch | Tap a cover; it does not launch automatically |
| Previous / next page | **L / R** |
| Previous / next section | **ZL / ZR** |
| Main menu / search / account | Labeled header buttons |
| Add the selected game to the HOME Menu | **Main menu → Create a shortcut** |
| Search | **Search** button, or **+ and −** together: the purple keyboard, then **+** to search. The whole catalog, plus Luna's own search |
| Settings | Header button or **X** |
| Refresh library | **Y** |
| Close the search / return to All games | **B** |
| Leave a running game | **+ and −** held together for 5 seconds, or **Ctrl + Alt + Shift + Q** on a USB keyboard |
| Type text in a game with the on-screen keyboard | **+ and −** pressed together briefly (**Settings › Virtual keyboard**) |
| On-screen keyboard: type / delete / space / Shift / symbols | **A**, **B**, **X**, **Y**, **L3** |
| On-screen keyboard: Enter / close / size / opacity | **+**, **−**, **ZL / ZR**, **L / R** |
| Toggle battery, clock, bitrate and FPS | **L + R + −** together during gameplay |
| Technical overlay, if enabled in Settings | **L3 + R3** |
| Quit LunaNX | **Main menu → Quit**, or the HOME button (**+** and **−** never quit LunaNX itself) |

## Features and compatibility

- H.264 video at **720p** (**1080p** on Switch 2), **30 FPS** by default for maximum stability or 60 FPS (see [Streaming resolution and FPS settings](#streaming-resolution-and-fps-settings)), stereo audio and stream bitrate adapted to the connection.
- Automatic server selection using measured latency, with manual region selection available.
- Joy-Con, Pro Controller, handheld controls and rumble. Switch and Xbox button layouts.
- USB keyboard and mouse in game, on the console or the dock.
- Subscription-aware library, Top 10, Continue playing, search and an optional simple list view.
- **11 interface languages:** English, Deutsch, Español, Français, Italiano, Nederlands,
  Polski, Português, Русский, Svenska and 简体中文.
- **14 country configurations:** France, Germany, United Kingdom, Spain, Italy, Poland,
  Netherlands, Sweden, Belgium, Austria, Portugal, Luxembourg, United States and Canada.

A homebrew-enabled Nintendo Switch, application mode, an internet connection and an eligible
Amazon Luna account are required. A stable 5 GHz Wi-Fi connection is recommended.

The current configuration uses software video decoding. Actual FPS, image quality and
latency depend on the game, server and connection. Keyboard/mouse controls and Luna parental
PIN prompts are not supported. The on-screen battery time is an estimate based on observed
discharge; it is not shown as a fixed promised runtime.

## Account data and release integrity

Your session and settings stay on the SD card. Do not share `amazon_device.json`, cookies or
unreviewed logs. Use **Settings → Sign out of Amazon** to remove the saved account.

Download from this repository's [Releases](https://github.com/kazar-root/LunaNX/releases).
Compare the file with the supplied **SHA256SUMS.txt**:

```sh
shasum -a 256 LunaNX.nro
```

The release includes source attribution and a deterministic source manifest. Offline verification
instructions are in [docs/PROVENANCE.md](docs/PROVENANCE.md); Continue playing implementation
notes are in [docs/CONTINUE-PLAYING.md](docs/CONTINUE-PLAYING.md).

## Build from source

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started), CMake, Ninja and the Switch dependencies:

```sh
sudo dkp-pacman -S --needed devkitA64 switch-dev switch-curl switch-jansson switch-mbedtls \
  switch-ffmpeg switch-dav1d switch-libopus switch-glfw switch-libdrm_nouveau switch-zlib \
  switch-freetype switch-libpng switch-libwebp switch-sdl2 ninja
python3 -m pip install --user cmake
bash build.sh
```

The resulting file is **build/LunaNX.nro**. Host test instructions are in [tests/README.md](tests/README.md).

### Switch 2

The Switch 2 version is built with [ounce-devkit](https://github.com/ouncebrew/ounce-devkit)
(libounce and its Vulkan driver, OunceVK) installed in the same devkitPro, plus
`glslangValidator` on the host. It reuses
the Switch portlibs above (curl, Jansson, zlib, bzip2) and fetches SDL3 during configuration:

```sh
bash build.sh --switch2
```

The resulting file is **build/switch2/LunaNX.nro**. It draws the interface and the video with Vulkan
instead of deko3d. HOME Menu shortcuts are not offered on Switch 2. The interface follows the
console's display (1080p in handheld mode), and **Settings → Stream resolution** chooses a 1080p
(default) or 720p stream.

## Credits and license

**LunaNX is created by KazaR-RooT** and released under [GPL-3.0](LICENSE). Preserve the original
notices when sharing the project. Dependencies retain their own authors and licenses; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [licenses/](licenses/).

Thanks to Zak Thompson for the Nintendo Switch 2 port
([pull request #7](https://github.com/kazar-root/LunaNX/pull/7)).

The 5.0.0 design comes from LunaONE 2.0's, by **[DarkevilPT](https://github.com/DarkevilPT)**.

Thanks to devkitPro, libnx, deko3d, Borealis, libpeer, FFmpeg and averne's NVTEGRA branch,
Moonlight-Switch, OpenNOW-Switch, Mbed TLS, libsrtp, usrsctp, curl, Jansson and the other
open-source projects listed in the notices. Game artwork and game screenshots belong to
their respective rights holders.

Development assistance: Claude Code and Codex.
