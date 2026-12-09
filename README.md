# Lord Of Apocalypse

A native port of the japanese game Lord Of Apocalypse which was never brought to the west. This game has english translations and should run natively on your PC without the need of emulators.

## Project Status

**v1.2.0 — experimental Windows x64 recompilation.**
Boot, menus and selected gameplay routes have been tested. Players have reported
completing a co-op mission. Full campaign, wider hardware, audio and multiplayer
acceptance remain in progress; the version number does not imply complete coverage.

| What | Status |
| --- | --- |
| Native Windows startup, first frame and menus | Tested in bounded native runs. PPSSPP is a development reference, not the player runtime. |
| Keyboard, mouse and controllers | Xbox/PlayStation support; separate Controller and Mouse/Keyboard binding pages, two slots per action, mouse side buttons and smooth mouse camera. Physical hardware coverage remains limited. |
| Launcher and F1 settings | Saved preferences, modern menu, selectors and binding descriptions. F1 keeps the game running and captures menu input. |
| Live graphics | Internal resolution through 8x (3840 x 2176, preserving PSP aspect), full colour, supersampling, window size and gameplay FPS can change without restarting on Vulkan. GPU changes may briefly stall. |
| Save/load | Tutorial and selected saves tested. Broader campaign and co-op save/reload checks remain. |
| Solo gameplay | Tutorial and selected routes tested; full campaign coverage remains. |
| Online co-op | Steam development integration is available. Remote mission loading and 60 FPS synchronization need more testing. Use matching FPS before readying; try 30 FPS if unstable. |
| 30 / 60 FPS | Implemented and locally tested. Movies retain original timing. Mid-session remote co-op FPS changes are not accepted as stable. |
| Audio and movies | Japanese audio retained. Intermittent distortion and reported voice changes still need investigation/testing. |
| English text | English is the default and includes the recomp's translation and cutscene subtitles. Select Japanese in the launcher or F1 menu. |
| Quest and reference panels | English descriptions use the available panel width. All 507 Monster Encyclopedia, Instruction Book, Arcana Recollections and Conquest entries passed renderer checks. All four menus were also opened in the native Windows game. |
| Texture options | Choose a custom texture folder or the locally generated HD pack. Mipmap transitions offer original PSP and smooth trilinear modes. |
| Optional HD textures | Environments and character textures are generated locally. Original geometry, 2D UI artwork and dialogue portraits are preserved. Original textures are the default. |
| Other platforms | Windows x64 only; no Linux/macOS release is provided. |

See [release notes](docs/RELEASE_NOTES.md) and
[distribution details](docs/DISTRIBUTION.md) for validation scope and known limits.

## How to build

### Player installation

1. Download **Setup.exe** from the matching [GitHub release](https://github.com/Khagatai/Lord-of-Apocalypse-Recompiled/releases).
2. Choose a writable, short ASCII installation path, such as `C:\Games\LordOfApocalypse-Recomp`.
3. Open **LordOfApocalypse.exe**, select your own unmodified Japanese PSP ISO and click Play.
4. Allow the initial native build, English text and subtitle generation to finish. CPU concurrency and memory controls are available; completed stages are retained for retries.

Python and the compiler are bundled with the release tools. No separate emulator,
Git installation or manual PowerShell policy change is required for player setup.
Use a Vulkan-capable graphics driver and allow about 18 GB free for installation,
compilation and optional full HD generation. The optional HD build can take hours.

RecompLauncher users can use the matching **Windows-x64.zip**. Its manifest is
included next to the launcher. ISO, CSO and DVD-layout CHD are supported by the
input adapter; compressed images are expanded and verified locally. Actual
real-game CSO/CHD and RecompLauncher cloud-save round trips need more testing.

Required source disc: **NPJH50503**, Japan, disc **1.01**, app **01.00**.
Required ISO size: **1,068,498,944 bytes**. SHA256:

```text
3a4d63713880dfb67ade00b6a912ac4975847cec06b1ab341b65963f328e1c93
```

No ISO, prepared game executable, generated game C, decrypted module, game texture,
subtitle bitmap, save or personal preference is included in the public package.
The launcher requires your own dump and prepares those outputs on your PC.

### Build from the source repository

Install Windows x64 Git and Python 3.14, then clone with the exact submodule pins:

```powershell
git clone --recurse-submodules https://github.com/Khagatai/Lord-of-Apocalypse-Recompiled.git
cd Lord-of-Apocalypse-Recompiled
py -3.14 tools/import-release-tools.py
private/tools/python314/python.exe tools/local_player_setup.py --image "C:/Games/MyOriginalDump.iso"
private/tools/python314/python.exe tools/build-windows-launcher.py
```

The importer downloads the matching release's hash-pinned public dependencies
and generation recipes. For an existing download, append
`--archive "C:/Downloads/Lord-of-Apocalypse-Recompiled-v1.2.0-Windows-x64.zip"`.
Use a fresh source checkout when importing a different
release; differing existing dependencies are refused. The original ISO is unchanged.

The native game is built under `private/native-release/lordofapocalypse/`.
The GUI launcher is `LordOfApocalypse.exe` in the project root. The active
[Nakagawa Recomp](https://github.com/Jstar269/Nakagawa-Recomp) framework is pinned
to `8704fba98007fff6d6f930365f2b2142af1bfbba`; do not substitute a different revision.

After initial preparation, individual native generation/build stages are available:

```powershell
private/tools/python314/python.exe tools/title.py generate --profile release
private/tools/python314/python.exe tools/title.py build --profile release --jobs 4
private/tools/python314/python.exe -m unittest discover -s tests -p "test_*.py"
git diff --check
```

See [ISO setup](docs/ISO_BUILD.md), [controls](docs/CONTROLS.md) and
[graphics](docs/GRAPHICS.md). Some native tests require the local Windows toolchain,
Vulkan and prepared private test inputs. Test counts alone do not prove playability.

## How it works

1. Local tools verify the dump and required module identities, then prepare measured boot inputs.
2. The pinned framework translates PSP Allegrex code into C and compiles a native Windows x64 executable.
3. A native runtime provides PSP threading, filesystem, graphics, audio and input services. The renderer uses Vulkan; unsupported operations must fail explicitly.
4. English text, subtitles and optional HD replacements are generated from the player's local ISO and the supplied recipes. Japanese audio stays unchanged.
5. PPSSPP traces and captures are used as development references. The released native executable runs without the PPSSPP emulator.

The launcher and F1 share saved settings. Most graphics/input changes are live;
language changes and first HD preparation still need setup/restart. F1 captures
input while gameplay continues, so your character can still be attacked.

In-place Setup updates preserve saves, settings, ISO selection and verified HD
work. Upgrading from v1.1.0 requires rebuilding the native game and preparing
the updated English image. Keep the installation's `private` folder and HD
completion records so setup can reuse verified work.

## Want to help

Test later quests, different hardware, controller USB/Bluetooth connections,
save/load, English layouts, audio and multiplayer. [Open an issue](https://github.com/Khagatai/Lord-of-Apocalypse-Recompiled/issues)
with your version, Windows/CPU/GPU/driver details, reproduction steps, location,
solo/co-op mode, FPS choice and the result you expected. For co-op, include every
player's version and FPS mode.

**F1 > Help** can export a local diagnostic report; nothing is uploaded
automatically. Review attachments for personal information. Do not attach ISOs,
extracted game files, generated game code, assets, saves or credentials.

Keep contributions focused, retain framework pins and run the relevant checks.
Translation work should preserve the original fonts, colours and layout.

## Credits

- **Square Enix** and the original game's creators and credited contributors.
- **[Jstar269 / Nakagawa Recomp](https://github.com/Jstar269/Nakagawa-Recomp)** — active recompilation framework and runtime.
- **[Tzeentchnet / psp-recomp](https://github.com/Tzeentchnet/psp-recomp)** — original framework used during the project's initial work.
- **[John-K / pspdecrypt](https://github.com/John-K/pspdecrypt)** and **[PPSSPP](https://github.com/hrydgard/ppsspp)** — local module preparation and development reference tools.
- **Serberker, Sabaku.D.Tonio and Jinouga** — upstream English v1.6 translation work used as a baseline. Its standalone play option is retired; the original contributors remain credited.
- The authors of **SDL, Python, xdelta, libdatachannel, Real-ESRGAN** and the other dependencies listed in [CREDITS.md](CREDITS.md).
- The testers and contributors helping with gameplay, translation, graphics and multiplayer reports.

The optional Steam development integration uses Valve's Steamworks SDK under
its own terms. SDK files are not included in the source repository. See
[CREDITS.md](CREDITS.md) for dependency licences and provenance.

## License

See [LICENSE](LICENSE) for the project's **GNU GPL version 3** licence.
Individual files and third-party components retain the licences stated in their
headers and notices; see [CREDITS.md](CREDITS.md).

The source licence does not grant rights to the original game, its artwork,
audio, trademarks or upstream translated assets. You must supply your own game
dump. This is an independent fan project, not affiliated with or endorsed by
Square Enix, Sony or Valve.
