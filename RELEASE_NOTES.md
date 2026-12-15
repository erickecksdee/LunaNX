# LunaNX 4.4.0 — Shortcuts for controllers without sticks

LunaNX 4.4.0 brings the − combinations of LunaONE V1.8 and NxNow, and the A/B/X/Y setting to
LunaNX's own menus. Created by **KazaR-RooT**.

## Which file?

- **LunaNX.nro**: Nintendo Switch, Switch OLED and Switch Lite.
- **LunaNX-Switch2.nro**: Nintendo Switch 2. Copy it to **sdmc:/switch/LunaNX/LunaNX.nro**.

The two consoles need different files: the Switch 2 version is built with another homebrew
library (libounce) and draws with Vulkan instead of deko3d.

## New

Three new rows in **Settings**, off by default. They work in game only, and **−** pressed
alone still reaches the game.

- **− + A / B / X / Y: the right stick.** Hold **−** and press **X**, **B**, **Y** or **A**: the
  right stick goes up, down, left or right, toward the button's place. Two buttons side by side
  make a diagonal. It moves the camera with a controller that has no right stick.
- **− + L / R: L3 / R3**, the stick clicks.
- **− + D-pad: the D-pad**, while **D-pad as left stick** is on, for a menu or a map.
- **Xbox position also swaps the menus.** With **Settings › A/B/X/Y buttons › Xbox position**,
  LunaNX's menus and the purple keyboard follow the game: **B** confirms and **A** goes back,
  **Y** does what X did. The keyboard's legend names those buttons.

A quick **−** goes to the game when it is let go; held longer than 0.4 seconds, or with another
button, it goes as it is. **+ and −** stay the keyboard (held 5 seconds, leave the game), and
**L + R + −** the info.

LunaONE V1.8 has the same shortcuts on every platform, with View (Xbox), Share (PlayStation) or
SELECT (Anbernic handhelds) as Select.

## Install or update

1. Download the file for your console (see above) and copy it to
   **sdmc:/switch/LunaNX/LunaNX.nro**, replacing your current version.
2. Start LunaNX from the Homebrew Menu in application mode. Your session and settings are kept.
