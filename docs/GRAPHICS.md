# Windows graphics settings

## When settings take effect

Current behaviour (2026-12-09) supersedes the older implementation notes below.
F1 saves each choice before applying a live update. A GPU/window failure is
reported and leaves the saved choice pending for restart; it is never reported
as applied. Live changes retain focus on the edited selector. Launcher settings
are edited before play and are used on the next launch; use F1 during play.

F1 now draws its GPU overlay over the running game. It claims gameplay input
without entering the scheduler pause loop; game time, audio and networking keep
running. Live settings still apply on the guest/GUI thread before UI command
recording. Resource rebuilds can briefly stall while GPU work is drained.

| Option | F1 application | Reason or limit |
| --- | --- | --- |
| Language / version | Restart | Executable text tables, streamed archives and mounted ISO must belong to the same language. |
| Internal resolution | Live | 1x through 8x. 8x shows 3840 x 2176 pixels, preserving the PSP aspect ratio when fitted to a 4K display. Colour/depth are committed before GPU resources are rebuilt. |
| Display mode | Live | Switches windowed / borderless fullscreen. |
| Window resolution | Live | Resizes the window; in fullscreen it is saved and applied when returning to windowed mode. |
| Image scaling | Live | Changes the presentation filter. |
| VSync | Live | Waits for presentation users and recreates the swapchain; the GPU may fall back to a supported present mode. |
| Performance HUD | Live | Toggles the host HUD. |
| FSR 1 | Live | Creates its pass on demand and retains it while disabled for in-flight resource safety. |
| Texture filtering | Live | Optional device capability is reserved at startup; unsupported GPU levels are explicitly refused. |
| Reduce texture shimmer / mipmaps | Live | Finishes pending GE work, rebuilds texture storage and enables/disables the mip builder. |
| Reduce colour banding / full colour | Live | Rebuilds the host colour twin and render passes while retaining the guest session. |
| Supersampling | Live | Rebuilds colour/depth storage and checks device limits and memory budgeting. |
| 3D texture smoothing / xBRZ | Live | Rebuilds affected cached copies; stale worker results cannot attach to new generations. |
| Texture replacements | Live if loaded | A generated or custom pack verified and opened at launch can be toggled off/on. First enable needs verification and restart. |
| Texture pack source | Restart | Selects Generated HD or Custom folder. The pack reader and hash namespace are opened at startup. |
| Mipmap transitions | Live | Original PSP or Smooth (trilinear). Smooth blends automatic/slope 3D levels without changing their images or LOD distance. Fixed modes and through-mode UI keep PSP sampling. |
| Gameplay frame rate | Live | The measured update boundary restores the original timing floor before selecting 30/60. Movies retain their context protection. Every co-op player should choose the same rate before readying; mid-session co-op transitions still need remote testing. |
| Graphics preset | Live | Applies graphics choices through the same live paths. Device/resource failures are reported. |
| Master volume / mute | Live | Includes gameplay and movie host output. |
| Controller bindings / reset | Live | Select a primary/secondary input, then press the controller input. Escape cancels. Applies after supervisor save acknowledgement. |
| Keyboard / mouse bindings | Live | Separate Mouse/Keyboard page, including analog movement keys and all five mouse buttons. Press-to-bind, Escape cancel and Clear are supported. Reassigning an input clears its old action. |
| Mouse camera / sensitivity / invert Y | Live | Mouse movement drives the smooth camera orbit, independently of controller mode; while locked on it selects targets/weak points. Input is released/reset for F1 and focus loss, and disabled in scripted/headless input routes. |
| Camera mode / rotation speed | Live | Applies after supervisor save acknowledgement. |
| Steam host / join / leave | Live | Existing networking actions; this change does not alter co-op protocol or timing. |
| Setup compiler threads / memory cap / HD build profile | Next setup | Controls build processes, not an active game; no rebuild is triggered just by saving these choices. |
| ISO path / existing game directory | Next launch | Selects existing inputs/installation without moving data or switching files under an active run. |

## Editable custom textures

Choose **Texture pack source → Custom folder**, turn **Texture replacements** on,
then restart. In the launcher this is on the **Textures** page; F1 exposes both
choices on **Graphics**. **Open folder** opens `private/custom-textures/` next to
this installation's generated files. Put the pack's `textures.ini` at that folder's
root with its PNG files. Changing the source never moves or rewrites a pack.

This mode uses the real PPSSPP-style hash reader, with quick/xxh32/xxh64 hashes,
explicit `[hashes]` mappings or hash-named PNGs and `_0` through `_7` mip entries.
Use whole 2x–6x size multiples and complete compatible mip chains where the guest
uses them. ZIP packs, external per-game INI overrides, arbitrary DDS/JPEG images
and one-to-one replacements are not supported by this integration. Missing
matches use original textures, with xBRZ if selected. Native pack notes report
unsupported image sizes/chains; validation is not proof that every mapping matches
the game. Original through-mode UI and dialogue portraits remain preserved.

Custom mode checks contained paths, readable PNG structures/CRCs/compression,
size limits and the disc ID when supplied. It accepts deliberate edits instead
of comparing them with the generated pack's immutable art manifest. Unchanged
files reuse an installation-local validation cache; changed files are checked
again on the next launch. The generated HD pack retains its original strict hash
checks. Use a separate custom folder rather than editing that pack. Generated HD
and Custom folder are alternative sources, not layered packs. Custom mode does
not invoke the generated HD pack builder, and works with Japanese or WIP English.

## Texture transitions and pop-in scope

High Quality enables smooth mip transitions. Existing preferences with host
mipmaps enabled gain this default on read without rewriting their saved file;
Original/Balanced retain original PSP mip sampling. Both options are available
live in F1. They drain pending texture work and invalidate cached copies before
changing sampling, so stale descriptors and worker results cannot be reused.

Synthetic Vulkan readbacks at 1x/4x/8x verify half-level blending in automatic/slope modes,
unchanged integer levels, UI and fixed-mode sampling, and repeated live changes.
Separate draws verify a custom PNG, its edited replacement after relaunch, and
original fallback for missing hashes. Run:

```powershell
& private/tools/python314/python.exe -m unittest discover -s tests -p test_texture_transitions.py -v
& private/tools/python314/python.exe -m unittest discover -s tests -p test_custom_textures.py -v
```

The final full source suite passes **488 tests**. Real launcher Graphics/Textures
pages and F1's 17-setting save contract also pass. Numeric evidence, owned-window
captures and logs are retained in `private/feedback-easy-review/`; the normal
source preflight accepts an isolated custom pack with full PNG validation.

This tunes texture transitions. It does not change guest mesh selection, model
LOD thresholds or object draw distances, and is not evidence that all geometry
pop-in is fixed. A scene-specific near/far comparison with PPSSPP is still needed
before modifying model selection. No game art, Japanese audio or HD recipes are
changed, and existing HD textures do not need regeneration for these options.

GPU texture-setting changes drain relevant GE submissions, release affected
descriptors and images, and preserve source textures and game assets. GPU
descriptor capacity and available anisotropy support are reserved even when
starting with Original settings; no quality effect is enabled until selected.
Original 2D UI and dialogue-portrait policy remains in force.

Render-target changes additionally preserve active colour/depth in guest VRAM,
wait for GPU users, rebuild the renderer and seed its next targets from that
state. A failed new configuration attempts to restore the previous renderer;
failure of that recovery is fatal and logged explicitly. The already verified
HD pack reader/index is retained, so these changes neither rebuild nor rescan
the full texture pack. A resource change can briefly stall, and very demanding
resolution/supersampling combinations can be refused by the GPU.

Validation and its limits are recorded locally in `private/live-settings-review/`.
No HD textures need rebuilding for this runtime update.

Source-launch repair: an observed launch stopped before opening the runtime
because the HD validator detected changing file identities. A read-only check
subsequently verified all 28,189 PNG hashes with stable metadata; the exact
writer responsible for the earlier change was not observed. Cached validation
now retries once after that specific race, discarding all cached hits and
rehashing every PNG. A second race, corrupt PNG or other validation failure
still stops startup. This does not bypass asset integrity checks.

The source EXE passes actual startup, visible F1 and clean exit with the saved
graphics profile; warm startup checks took 5.4 seconds. Saved preferences and
save files remain hash-identical. All 284 source tests pass, including recovery
from one metadata race and refusal of corruption or persistent changes.
Evidence stays local in `private/source-launch-repair/`. Distribution work is
paused; existing player archives/installers need this repair incorporated and
revalidated before release.

Current visual policy: original title/menu/item/UI artwork, with English text
retained, and HD environments/models. 2D draws bypass HD replacements/xBRZ;
the F1 toggle is now labelled **HD world / models (WIP only)**. A restrained
detail pass covers the observed player atlases; dialogue portraits stay original.
This supersedes older all-UI/HD-font recommendations below. See the
[audio and visual validation record](AUDIO_AND_UI.md).

Normal launches cache successful HD PNG verification in
`private/settings/hd-verification-cache.json`. Manifest structure, every mip
identity/dimension, INI contents, game images, executable and framework identity
are still checked. Unchanged PNGs reuse their verified hash/header only when
Windows file ID, creation/write/change times, size and attributes match. Changed
files are rehashed; reparse points are refused. A second directory snapshot
rejects concurrent changes. Missing/corrupt caches or unsupported directory
queries fall back to hashing. Validator changes invalidate the cache. This is a
local build-style cache, not a signed security boundary or a claim to detect
silent storage corruption without metadata changes.

The measured pre-launch checks took 35.3 seconds before this change (profiled),
then 4.5 seconds on a normal warm cached preflight. The first cache-building
pass takes longer; subsequent launches reuse unchanged files. Startup progress
now appears in the launcher details box. No game binaries/assets are copied,
and the currently running game is unaffected. Full explicit validation remains:

```powershell
private/tools/python314/python.exe tools/launch-preview.py --variant saved --check
```

`--check-cached` exercises the normal cached checks without opening a game.
Local evidence: `private/startup-before.prof`, `startup-final-warm.json` and
`startup-source-tests.log` (193 passing tests, including seven cache regressions).
The metadata API is documented by
[Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_id_both_dir_info).

The Graphics tab also offers **Gameplay frame rate: Original 30 FPS / Upgraded
60 FPS (experimental)**. It defaults to 30 and requires a restart. Decoded movies
retain original timing in both modes. See [frame-rate evidence](FRAME_RATE.md).

The next text-quality experiment is documented in [TEXT_QUALITY.md](TEXT_QUALITY.md).
The existing glyph-reconstruction filter rebuilt zero glyphs at the sampled
English save-loaded prompt, so no sharpening option was added to the menu.
The optional [HD font pack](HD_FONT_SAMPLE.md) replaces seven prompt labels,
two English startup notices, 40 numeral glyphs and all 94 printable ASCII body
characters at 4x. Enable **HD English UI** in Advanced for normal WIP launches,
or use `Start-HD-UI-Sample.cmd`. Other fonts/palettes retain their original art.
See [texture scaling and current remaster coverage](TEXTURE_IMPROVEMENTS.md).

Open `LordOfApocalypse.exe` and click **Play** to enter the game.
A fresh configuration defaults to **English WIP**, the expanded translation.
Press **F1** or **Escape**, then choose **Settings**. The Graphics, Display,
Advanced and Language tabs contain fifteen choices, plus
presets and access to the current run's logs. Arrows navigate, Left/Right or
Enter changes choices; controller navigation uses the existing host bindings.

Changes save automatically. Fullscreen, image scaling and the performance HUD
apply live. Internal resolution, window size, VSync, filtering, upscaling,
advanced effects and language changes apply after restarting. Choose **Apply
and restart game**, then confirm. Save your progress through the game first:
this action restarts from boot and does not create a save. Restart is disabled
while the PSP savedata UI reports an active save. Language/version choices keep
separate saves; this feature does not merge or convert them.

Under Language, **Balanced** selects 2x resolution, 4x anisotropic filtering,
Sharp presentation and VSync. **Original** restores PSP-resolution rendering
and disables enhancements. Both retain the selected language. Later direct
launches use the saved language selection. The legacy language-specific preview
shortcuts still explicitly select their original versions. The separate panel
is optional at `Start-Graphics-Settings.cmd`.

**High Quality** on the Language tab (or at the top of the separate panel)
restores all eight implemented effects: 4x rendering, FSR 1, AF16, mipmaps,
full colour, SSAA2, xBRZ4 and HD UI. It preserves language and display choices.
As with other startup settings, save progress first and confirm a restart.

If the quality profile is too demanding, the launcher's **basic graphics** checkbox temporarily
starts the saved language windowed at 960x544, 1x rendering, no HD pack and no
GPU enhancements. It uses the same verified image, controller mapping and save
namespace. It does not write preferences by launching. A normal launch returns
to the saved profile; saving an F1 change during recovery persists that run's
displayed settings. The equivalent CLI is
`tools/launch-preview.py --variant saved --graphics-preset original`.
The CLI also accepts `balanced` and `quality` as per-run presets.

Preferences persist in ignored `private/settings/graphics.json`. The existing
direct preview launchers also read these graphics preferences, preserving their
original language/save selection. **Internal resolution** increases rendered
3D resolution: 1x = 480x272, 2x = 960x544, 3x = 1440x816, 4x = 1920x1088.
Low-resolution textures, text sprites and movies retain their source detail.
Increasing the window size alone does not recreate this detail.

| Setting | Effect |
|---|---|
| Windowed / borderless fullscreen | Borderless fills the desktop resolution |
| Window size | Sets the actual client area, independently of internal rendering |
| Sharp / Integer / Smooth | Controls presentation filtering and scaling |
| VSync | Synchronises presentation to the monitor |
| Performance display | Shows the runtime HUD |
| FSR 1 | Optional spatial presentation upscaler |
| Anisotropic filtering | Improves texture filtering on angled surfaces |
| Host mipmaps | Experimental distance-filtering enhancement |
| Full-colour rendering | Experimental higher-precision host colour target |
| 2x supersampling | Extra rendering in both axes then downsampling; expensive |
| Texture smoothing (xBRZ) | Off / 2x–6x scaling of eligible decoded textures; original fallback while copies are prepared |
| HD English UI | Verified local 52-image pack for WIP English/Vulkan; restart to apply |

As of 2026-11-15, fresh profiles enable all implemented quality effects:
4x internal resolution, FSR 1, 16x anisotropy, mipmaps, full colour, 2x
supersampling, 4x xBRZ and HD English UI. The user's existing profile was backed
up and updated to these effects, preserving display, VSync and language choices.
Original and Balanced remain lower-cost presets. The effects initialise on the local NVIDIA GPU,
but campaign-wide appearance and performance are not validated. Disable an
effect or select Original if it introduces artifacts or slows gameplay.
No frame-generation, widescreen, animation, timing or audio changes are enabled.
Japanese voices, music and sound effects remain unchanged.

Both new controls persist and require restarting. Missing or modified HD pack
files produce a verification error. The saved HD UI toggle is ignored for
Japanese/v1.6 and GDI, retaining the preference for WIP/Vulkan. Original and
Balanced disable both new effects. Existing twelve-choice preferences migrate
in memory without writing or losing any choice. Windows acknowledgement reads
allow atomic replacement; the supervisor retries transient sharing violations.

Frame pacing remains a live, current-run option; it returns to PSP timing on
restart. F3's temporary HUD shortcut does not edit the saved HUD preference.
This is a host pause overlay; the PSP game's own settings screen is unchanged.
Source artwork and Japanese audio remain unchanged when switching versions.
The overlay does not implement runtime text swapping: each version loads text
and resources from a different image, so language changes require restarting.

The software/GDI fallback explicitly disables GPU enhancements while retaining
saved preferences for future Vulkan runs. Launch errors are recorded in
`private/settings/launcher.log`; each game run also has its own
`private/preview-*` report and native log.

## Build and validation

The panel and extended overlay are title-owned host code. Framework source and
revision remain unchanged. `tools/overlay-settings.mk` links the overlay into
the local native executable with two GNU ld wrappers: the Settings page and its
host redraw timer. It changes no guest instructions or PSP calls. The build
records extension-source and executable hashes in ignored `host-ui-build.json`.
The supervisor validates menu choices, writes preferences atomically and
acknowledges saves. Restart requires an acknowledged settings request, a
separate confirmed runtime marker, and exit code 0 before starting another run.
Failed saves and missing acknowledgements are displayed as errors.

Rebuild and check locally:

```powershell
./private/tools/python314/python.exe tools/build-settings-menu.py
./private/tools/python314/python.exe tools/title.py build --profile release --jobs 4
./private/tools/python314/python.exe -m unittest discover -s tests
powershell -NoProfile -File tools/check-settings-menu.ps1 -Output private/settings-ui-check-new
./private/tools/python314/python.exe tools/check-graphics.py --output private/graphics-check-new
./private/tools/python314/python.exe tools/check-game-settings.py --output private/game-settings-check-new
./private/tools/python314/python.exe tools/check-game-settings.py --output private/game-settings-restart-new --restart
```

Use fresh private output directories. Runtime tests use copied save fixtures
and check their sources and preferences remain unchanged. The pause check
briefly focuses its own game window and captures it privately. Frame-exit
automation deliberately refuses manual pause; the pause check uses host timeouts.

Actual local evidence (2026-11-14): all 12 panel controls and Balanced preset
passed (`private/settings-ui-check-04/result.json`); screenshot inspected.
Original, Balanced and 4x/16x AF/FSR/mipmaps/full-colour/2x supersampling startup
profiles exited 0 without timeout, with requested features confirmed in logs
(`private/graphics-check-01/summary.json`). This checks startup, not gameplay
quality or FPS. A 1280x720 physical client area and pause/resume were verified;
initial tests with frame-exit automation correctly refused pause. UI navigation
checks retain their private screenshots and results in `game-settings-check-*`.
Final live Settings check `private/game-settings-check-06/result.json` passed:
frame pacing changed to No extra cap and back to PSP timing, the guest resumed
at the same VBLANK, exit code was 0, and saves/preferences stayed unchanged.
The Settings-page screenshot was inspected locally. Earlier navigation checks
were corrected after their screenshots exposed missing Win32 extended-key flags.
All 90 source tests pass. The Git-index audit passes with 116 UTF-8 source files
and two pinned gitlinks; both framework working trees remain clean.

These checks add no PPSSPP trace-equivalence or full-game playability claim.
Existing measured base/entry, native/PPSSPP evidence and unresolved milestones
remain in `STATUS.md`. No game data or screenshots are committed or uploaded.

### Integrated F1 menu results

The panel-only results above are the earlier baseline. The extended in-game
menu passes 95 source tests, including rejected settings, failed preference
writes and strict restart confirmation. The native release executable now
includes the title-owned host overlay; its exact identity is recorded in
`private/native-release/lordofapocalypse/host-ui-build.json`.

`private/game-settings-integrated-06/result.json` passes the actual Win32 route:
1280x720 client size; F1 Settings; 3x internal resolution saved; Integer scaling
applied live; advanced mipmaps saved; Japanese to v1.6 to WIP language choices;
Balanced preset preserving WIP; separate restart confirmation; clean exit 0;
then WIP startup with saved 2x rendering and exit 0. The Language-page screenshot
was inspected locally. Earlier attempts exposed spatial-navigation test errors
and motivated consistent full-width action buttons; failed evidence is retained.
All preferences and source saves remained unchanged in the final isolated test.

Startup-only graphics checks on the extended executable are recorded under
`private/graphics-check-integrated-01/`. These remain bounded startup checks,
not campaign, physical-controller, save-conversion or performance acceptance.

Current shared settings validation (2026-11-17): the native launcher and F1 use
the same preference file, option definitions and presets. Both expose only English
WIP and Japanese. Networking and tester reporting remain exclusive to F1.
The launcher uses the same slate/gold palette as F1. All 290 source tests pass;
real launcher save/cancel/conflict handling, F1 save/restart, two DPI layouts and
source EXE startup passed. These checks do not establish campaign or co-op acceptance.
