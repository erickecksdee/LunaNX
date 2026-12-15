# Changelog

## v5.0.0 — 2026-12-15

- **The design of LunaONE 2.0, by DarkevilPT** ([fork](https://github.com/DarkevilPT/LunaONE)):
  the space console's palette in `ui/theme.hpp` (navy glass, ion cyan, amber for Luna Premium),
  cards edged in cyan, and a still space wallpaper over the selected game's artwork
  (`DrawSpace` in `console_widgets.cpp`: nebula clouds, orbits and stars, the same sky at any
  size).
- **Sign-in:** the card opens on the welcome title of LunaONE 2.0, « Ton espace de jeu Luna »,
  under the step in cyan.
- **Image cache on the SD card trimmed:** `sdmc:/switch/LunaNX/cache/images` kept growing; once
  per launch, one image worker now removes the oldest files past 300 MB or 1,500 files (down to
  three quarters) and the leftovers of interrupted writes, while the others keep loading.
- **Settings › Interface design: DarkevilPT.** Two new texts in the ten languages.

## v4.4.0 — 2026-12-15

- **− combinations for controllers without sticks**, as in LunaONE V1.8 and NxNow
  (`input/select_combos.hpp`, shared with LunaONE). Three settings, off by default (JSON keys
  `select_stick_clicks`, `select_dpad`, `select_face_stick`): **− + L / R** give L3 / R3,
  **− + D-pad** the real D-pad while **D-pad as left stick** is on, and **− + A / B / X / Y**
  push the right stick toward the button's place (X up, B down, Y left, A right; two buttons a
  diagonal). A button pressed with − keeps that job until it is let go. − alone still reaches
  the game: a short tap once let go, or as it is when held longer than 0.4 s or joined by
  another button. **+ and −** and **L + R + −** keep − from the game.
- **Xbox position swaps the menus too** (`brls::Application::setSwapInputKeys`, at start-up and
  when the setting changes), and the purple keyboard in game and in the search: B types or
  confirms, A deletes or goes back, Y adds a space, X shifts; the legend names them. The game
  still reads the buttons as before.

## v4.3.0 — 2026-12-14

- **Shortcuts of LunaONE V1.7.** **+ and −** pressed briefly open or close the on-screen keyboard
  (it was L + ZL + R + ZR), and held 5 seconds leave the game (`ui::kLeaveHold`; it was
  ZL + ZR + −). Both act once let go and never reach the game. **L + R + −** shows or hides the
  quick stats (`StreamMenuButtons`), with L, R and − kept from the game until released.
- **Library search on the purple keyboard** (`SearchKeyboardView`, a translucent activity over
  the library): the **Search** button, or + and − in the library, opens it; **+** searches,
  **−** or B on an empty line closes. Size, opacity and place come from the keyboard settings.
  With **Settings › Virtual keyboard** off, the search keeps the Switch keyboard (swkbd).
- About text, the Virtual keyboard setting and the tests follow the new buttons.

## v4.2.0 — 2026-12-09

- **On-screen keyboard size, opacity and place**, as in LunaONE V1.6 (shared `GameKeyboard`
  and `PaintGameKeyboard`). With the keyboard open, **ZL** / **ZR** pressed alone change its
  size (40 % to 100 %, steps of 10) and **L** / **R** its opacity (20 % to 100 %); the chord
  still opens and closes it, because a shoulder acts only when released alone. On the
  console's screen, − and + beside the line of text do the same, and holding the line of text
  or the edge for 3 seconds lets a finger drag the keyboard anywhere. Keys are drawn with the
  chosen opacity, their letters stay readable.
- **L3** or the **@#&** key: two pages of symbols and accented letters, **ABC** back to the
  letters. **−** closes the keyboard; **+** still sends Enter and closes it.
- Touch: each finger types on landing, on the nearest key when it lands between two, several
  at once (borealis `RawTouchState` read each frame).
- **Settings › On-screen keyboard size**, **opacity** and **position** (Default / Custom).
  JSON keys `virtual_keyboard_size`, `virtual_keyboard_opacity`, `virtual_keyboard_x` and
  `virtual_keyboard_y`; settings from 4.1.0 or before start at 100 %, 100 % and the bottom.

## v4.1.0 — 2026-12-08

- **Settings › Deblocking filter** (on by default): the software decoder applies H.264's whole
  loop filter (`skip_loop_filter` default). Until 4.0.0 it skipped it on non-reference pictures
  (on all of them in the Original image mode). Off, it skips it on every picture.
- **Settings › Low latency mode** (on by default): `AV_CODEC_FLAG_LOW_DELAY` and slice threads,
  as before. Off: no low-delay flag, and frame plus slice threads (3) for more throughput.
- **Settings › Stick sensitivity**: both sticks scaled from 25 % to 200 % (100 % by default),
  held at the edge, before the D-pad as left stick.
- Settings saved by 4.0.0 or before start with both video settings on; the JSON keys are
  `deblocking`, `low_latency` and `stick_sensitivity`.

## v4.0.0 — 2026-12-07

- **Nintendo Switch 2** build (thanks to Zak Thompson, pull request #7): libounce and
  OunceVK (Vulkan) instead of libnx and deko3d, Borealis updated to XITRIX's
  moonlight_wiliwili line, SDL3 for the window. 1080p stream by default, 720p in
  **Settings › Stream resolution**; the interface follows the console's display. HOME Menu
  shortcuts are not offered on Switch 2. Release files: `LunaNX.nro` (Switch) and
  `LunaNX-Switch2.nro` (Switch 2).
- **30 FPS by default** on both consoles; 60 FPS in **Settings › Frame rate**. Saved settings
  switch to 30 FPS once (`fps_reset_4_0`); 60 FPS chosen afterwards is kept.
- **L + ZL + R + ZR** opens LunaONE's on-screen keyboard over the game, in the interface
  language: each key is sent as it is typed (Shift around capitals and symbols), **+** sends
  Enter and closes it, and taps on the console's screen type too. It replaces the console
  keyboard (swkbd) tried for 3.1.4, whose text did not reach games' fields.
  **Settings › Virtual keyboard** turns the combination off.
- **D-pad fix**: the D-pad also pushed the left stick whenever the stick was at rest (since
  1.0), which some games read as stick movement. It now sends only its arrows.
  **Settings › D-pad as left stick** (off by default) makes it push the stick instead.
- **Library pages**: « ‹ 10 previous », « 1 / 6 » and « 10 next › » beside PLAY, as in
  LunaONE; at either end the unused button stays dimmed and out of the focus.
- **Settings › Rumble strength**: High or Low (half). Controller rumble is cleared with zero
  amplitude at startup, which stopped a faint endless rumble on Joy-Con 2.

## v3.1.3 — 2026-12-03

- **Settings › Frame rate**: 60 FPS (default) or 30 FPS, the most stable when Luna is busy and
  frames skip. The 720p 30 FPS preset asks Luna for 30 frames a second in the display
  configuration, and the decoder queue follows the chosen rate.

## v3.1.2 — 2026-12-02

- HOME Menu shortcuts. In the library, select a game, open **Main menu → Create a shortcut**,
  then **Create**: an icon made from the game's cover appears in the HOME Menu and starts the
  game straight in LunaNX. **Main menu → Add LunaNX to the HOME Menu** installs an icon for
  LunaNX itself, which always starts it as an application. Idea by @sdiraimondo.
  - Each shortcut is a small forwarder installed on the SD card: a program derived from
    nx-hbloader that starts LunaNX with `-g <game>`, whose application ID comes from the game
    (0x05… range of homebrew forwarders). Building and installing it is adapted from Cemu-nx
    (MPL-2.0): the console's own header key, program, control and meta NCAs, then the
    content and application records, with rollback on failure.
  - The launch settings live in `sdmc:/switch/LunaNX/forwarders/<id>.cfg`, and the games with
    a shortcut in `shortcuts.json`, so that a shortcut starts its game even before the library
    lists it.
  - Shortcuts need Atmosphère with signature patches, as every homebrew forwarder does.

## v3.1.1 — 2026-12-01

- USB keyboard and mouse in game, plugged into the console or the dock, sent as Luna's web
  client sends them (DCV key, button, motion and wheel messages on the input channel). Keys
  follow their US QWERTY position; key taps between two frames are kept by replaying every HID
  sample. The server's pointer mode decides whether the cursor shows: hidden when the game
  captures the mouse. Enter, Escape and the arrows no longer also press A, B and the D-pad while
  playing. **Ctrl + Alt + Shift + Q** leaves the game; held keys and buttons are released first.
- Fix the battery in the performance line: in handheld mode with no cable it said « Charging »
  and showed no remaining time. GetBatteryChargeInfoFields changed layout with recent
  firmwares, so LunaNX now reads the charger type and battery level with psmGetChargerType
  and psmGetBatteryChargePercentage, as the header icon already did.

## v3.1 — 2026-11-17

- Bug fix update: searching for a game that did not exist made LunaNX crash and close.
  **+ and − no longer quit LunaNX** from the library. The Switch keyboard confirms with +,
  which could still be held when the search results appeared.
  Quit with **Main menu → Quit** or the HOME button. Inputs are also ignored briefly after the
  keyboard closes, so the button that confirmed it cannot trigger another action.
- Search the whole catalog instead of only the current section (Top 10 by default): Luna
  Premium games are included and marked as locked when they are not in the subscription.
- Ask Luna's own search service as well, so games missing from the loaded catalog and titles
  typed with a typo are found. Games found this way are added to All games. If Luna finds
  nothing, its suggestions are not shown as results.
- Ignore case, Latin accents, punctuation, ™/®/© symbols, extra spaces and word order when
  matching titles; the best matches are listed first. A search with no result keeps focus on
  Search (A to edit, B to return).
- Find more games during background catalog exploration: rows that Luna loads separately are
  now resolved, game tiles without artwork are kept, and game pages no longer use up the
  exploration budget.

## v3.0 — 2026-11-17

- Introduce the redesigned cover carousel, new LunaNX logos, branded game launch screen
  and a small version label on the main library only.
- Deliver responsive 720p/60 H.264 streaming with bounded decode queues, latest-frame
  presentation and adaptive image tuning, alongside background artwork/catalog loading.
- Add a single-line performance overlay: battery percentage, estimated battery time,
  clock, measured stream bitrate and presented FPS. Toggle with + and − together.
- Replace the multi-step sign-in screen with one Amazon code flow and automatic confirmation.
  The country picker shows country names only; saved sessions remain supported.
- Order navigation as Main menu, Top 10, Continue playing, All games and Search. Start on
  Top 10, or Continue playing when playable recent history is detected.
- Restore local launch history and current catalog links, hydrate Luna's separate history
  collections across stores/locales, and preserve local history on remote load failures.
- Add touch selection/swipe navigation without accidental launches, retain portrait covers
  received after banners, preserve Amazon image recipes and fit complete cover images.
- Show the active Wi-Fi/Ethernet connection and Luna profile avatar; return to sign-in after logout.
- Separate the Settings scrollbar from text, keep Creator and origin limited to KazaR-RooT,
  and retain offline provenance, release integrity and source comparison tools.
- Validate authentication, history, artwork, input and metrics with host tests. The creator
  confirmed the final release on console and supplied the 3.0 screenshot gallery.

## v2.0.2

Update that takes user feedback and the user experience into account.

**New features**
- Queue position: the waiting screen now shows your position in the Luna queue, and the estimated
  wait when Luna provides it.
- Settings → Check for updates: compares the installed version with the latest LunaNX release
  published on GitHub.

**Fixes**
- Sign out of Amazon now returns to the sign-in screen and forgets the session still in memory.
  The games of the signed-out account can no longer be launched.
- Sign out now deletes all the account data from the SD card, including temporary copies of the
  session and the recently played games. A session renewal in progress can no longer restore the
  account just after signing out.
- Sign out no longer freezes the interface while the console is removed from the Amazon account,
  and the local data is deleted even without a network connection.

## v2.0.1

**New features**
- New countries requested by several users: all 14 Luna countries are now supported. New:
  Poland (amazon.pl), Netherlands (amazon.nl), Sweden (amazon.se), Belgium (amazon.com.be), and
  Austria, Portugal and Luxembourg, which use the amazon.de or amazon.es store while LunaNX tells
  Luna the player's real country. Choose your country at first launch or in Settings → Amazon
  account.
- Sign-in for amazon.pl, .nl, .se and .com.be accounts uses Amazon's European sign-in page on
  amazon.de, shown in the store's language (European Amazon accounts are shared).
- Interface in Polish, Dutch and Swedish (*Polski*, *Nederlands*, *Svenska*): 11 languages in
  total. The country's language is applied automatically when it is chosen.
- The Luna catalog and game texts now also follow the interface language for Dutch, Polish,
  Portuguese and Swedish (Portuguese catalog in European Portuguese, as on the Luna website).

**Known issue**
- Sign in with Amazon (Switch browser) does not work on firmware 23.x (CFW) for now. Use Sign in
  with my phone (QR code), or the `cookies.txt` fallback.

## v2.0

**New features**
- Sign in with your phone: a QR code on the Switch opens a LunaNX page on your phone or tablet
  (same Wi-Fi network). You sign in on the official Amazon page in the phone's browser, then
  paste the address of the last page into the LunaNX page. This sign-in does not use the Switch
  browser, which shows "This feature is not available" on some consoles. Your password is typed
  only on Amazon's site.
- Sign-in in the Switch browser is unchanged and still available.

## v1.2

**Fixes**
- Sign-in outside France: LunaNX always contacted the European Luna server, so United States
  and Canada accounts could get a "service unavailable" error after signing in. Accounts from
  amazon.com and amazon.ca now use the North American Luna server, the other stores the European
  one, with an automatic retry on the other server if the first one refuses.

## v1.1

**New features**
- Interface in 8 languages: Deutsch, English, Español, Français, Italiano, Português, Русский,
  简体中文 (English by default, changeable in Settings → Language). The Luna catalog and game
  texts follow the chosen language when the store offers it.
- Amazon store chosen at first launch (France, Germany, United Kingdom, Spain, Italy, United
  States, Canada); the store's language is applied automatically.
- Complete Luna catalog: live background exploration of the Luna pages ("All games", genres,
  collections) to show games missing from the home rows.
- "All games" grid shown as pages of 10 covers (Previous / Next page buttons, or L / R).
- Automatic return to the library when a game session ends.
- Loading animation (three dots) until the game picture appears.

**Fixes and optimizations**
- Fixed a crash when browsing to the last games: only the current page's covers are kept in
  memory, and oversized artwork is downscaled before display.
- Fixed duplicate games in the library (detection by Amazon ID or by title).
- Fixed a crash when changing the language in Settings.

## v1.0 — Initial release

**Account**
- Amazon sign-in from the console through the official Amazon page, with automatic session
  renewal and sign-out.
- Amazon stores: France, Germany, United Kingdom, Spain, Italy, United States, Canada.

**Library**
- Luna catalog loaded automatically.
- Featured banner, Continue playing (last 10 games), Top 10 and All games (covers loaded 10 at a
  time).
- Optional simple list view.

**Streaming**
- 720p 60 fps H.264 video with software decoding and adaptive image processing.
- Stereo audio.
- Automatic server selection by latency, with manual region choice.
- Bitrate adapted to the network.

**Controls**
- Joy-Con, Pro Controller and handheld mode, with rumble.
- Switch button labels by default; Xbox layout available.
- D-pad can drive the left stick.

**Interface**
- English interface.
