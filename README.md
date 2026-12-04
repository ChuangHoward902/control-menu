# control-menu

An in-game menu (F5) for two other mods: the first-person view and FOV of [gta6-fov-wheel](https://github.com/ChuangHoward902/gta6-fov-wheel), and the steering-wheel settings of [wheel-support](https://github.com/ChuangHoward902/wheel-support). Changes take effect at once and are kept for the next start.

> **⬇️ Download:** this plugin is in **[GTA6-FOV-Wheel.zip](https://github.com/ChuangHoward902/gta6-fov-wheel/releases/latest)** (with the patched `victory.exe` and the other FOV / wheel plugins). See [gta6-fov-wheel](https://github.com/ChuangHoward902/gta6-fov-wheel#what-to-copy-for-what-you-want) for what to copy.

> **This repository contains no game files.** You must supply your own copy of the game. Nothing here downloads, extracts or redistributes game content.

> **For GTA VI, story mode only.** Made for the Xbox Series build of Grand Theft Auto VI (version 1.0.2.1) running on PC through a VIctory runtime. Single-player story mode only: do not use it online.

> **Supported runtime: ReVIctory only**, patched for SHVI and the wheel (see [wheel-support](https://github.com/ChuangHoward902/wheel-support)). The wheel page has been **tested with a MOZA R3 only**.

> **Tested on one PC only (mine).** It may not work the same on other hardware, other runtime versions or other game builds.

## Quick checklist (for people and AI assistants)

1. **SHVI works.** ReVIctory with the SHVI patch (or the prebuilt `victory.exe` from the [gta6-fov-wheel Releases](https://github.com/ChuangHoward902/gta6-fov-wheel/releases) (GTA6-FOV-Wheel.zip)), launched with `VICTORY_SCRIPTHOOK=1` and `VICTORY_SCRIPTHOOK_DIR=<folder with shvi\shvi_core.dll>`.
   - Check: `shvi\shvi.log` is written at every start. If it isn't, see the checklist in [gta6-fov-wheel](https://github.com/ChuangHoward902/gta6-fov-wheel#quick-checklist-for-people-and-ai-assistants).
2. **Plugin installed.** `control_menu.asi` is in `shvi\plugins\`.
   - Check: `shvi\shvi.log` has `control_menu: F5 opens the view and wheel menu`. Press F5 in game.
3. **View page.** It needs [gta6-fov-wheel](https://github.com/ChuangHoward902/gta6-fov-wheel).
   - `control_menu: first_person_native is not running; the view page has no effect`: install that plugin.
4. **Wheel page.** It needs the wheel runtime with `VICTORY_WHEEL=1` (see the [wheel-support checklist](https://github.com/ChuangHoward902/wheel-support#quick-checklist-for-people-and-ai-assistants)). Only tested with a MOZA R3.
   - Without it, the wheel page shows values but changes nothing.
5. **The menu doesn't show.** Too many things drawn at once (for example ESP boxes) can crowd it out. Turn the others off and try again.

## What it does

**View / FOV** (needs first-person-native):

- First person on / off, and first person in vehicles
- First-person FOV multiplier and third-person FOV multiplier (0.5 to 2.0)

**Steering wheel** (needs a runtime built with wheel-support):

- Centering force, and centering at small turns (the share that pulls in full as soon as the wheel leaves the centre)
- Damping
- Impact / rumble strength
- Steering sensitivity and anti dead zone

Each part works on its own: without first-person-native the view page does nothing, and without the wheel runtime the wheel page does nothing.

![The steering-wheel page](docs/wheel-menu.png)

## Keys

| Key | Action |
|---|---|
| F5 | Open / close the menu |
| Up / Down (Numpad 8 / 2) | Move |
| Left / Right (Numpad 4 / 6) | Change a value |
| Enter (Numpad 5) | Select |
| Backspace (Numpad 0) | Back |

While the menu is open the arrow keys drive the menu, not the game.

## How it works

The menu is drawn with the SHVI SDK's UI toolkit through the game's own UI drawing functions, in a dark blue theme. It talks to the other mods through the process environment (they all run in the same process):

- View: it sets `FIRST_PERSON_NATIVE_SET_*`, which first-person-native takes every few frames, and reads first-person-native's state from `FIRST_PERSON_NATIVE_*` when the menu opens. first-person-native saves the FOV in its own ini.
- Wheel: it sets the runtime's `VICTORY_WHEEL_*` variables, which the wheel runtime reads again every half second, and saves them under `[wheel]` in `control_menu.ini` next to the plugin. Saved values are handed over again at every start and win over the launcher's.

## Requirements

- Your own copy of the supported Xbox Series build of the game, run through ReVIctory with the SHVI hosted-start patch, and the SHVI core by [modpapi](https://github.com/modpapi).
- For the view page: [gta6-fov-wheel](https://github.com/ChuangHoward902/gta6-fov-wheel) (the version with "Control from another plugin").
- For the wheel page: ReVIctory built with [wheel-support](https://github.com/ChuangHoward902/wheel-support)'s patch (the prebuilt `victory.exe` on the [gta6-fov-wheel Releases](https://github.com/ChuangHoward902/gta6-fov-wheel/releases) (GTA6-FOV-Wheel.zip) has it). Only a MOZA R3 has been tested.

## Tested with

| Component | Version |
|---|---|
| Runtime | [ReVIctory](https://github.com/ReTerryDavis/ReVIctory) `631b2ed` + the SHVI and wheel patch from wheel-support |
| Wheel | **MOZA R3** base, ES wheel, SR-P Lite pedals (the only wheel tested) |
| PC | Windows 11, AMD Radeon RX 9070 XT, AMD Ryzen 7 7800X3D, 64 GB RAM |

## Install

1. Copy `control_menu.asi` into your `shvi\plugins\` folder.
2. Start the game and press F5. `shvi\shvi.log` shows `control_menu: F5 opens the view and wheel menu`.

## Build

```powershell
$env:SHVI_SDK = "D:\src\shvi-sdk"   # your SHVI SDK checkout
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
```

The plugin is written to `build\shvi\plugins\control_menu.asi`.

## Known limits

- Labels are English: the toolkit measures only Latin text.
- If the game's UI drawing functions are not bound for your build, the menu works but nothing appears on screen.

## Credits

- **modpapi** ([github.com/modpapi](https://github.com/modpapi)) for the SHVI SDK, its UI toolkit and the core.

## License

MIT. See [LICENSE](LICENSE).

This project is not affiliated with or endorsed by the game's publisher or developer.

Grand Theft Auto and GTA VI are trademarks of their respective owners. This project only names the game to say what it works with.
