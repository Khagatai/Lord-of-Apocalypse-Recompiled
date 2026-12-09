# v1.2.0

Windows x64 release for the original Japanese PSP disc NPJH50503, revision 1.01.

- English descriptions now fit the Monster Encyclopedia, Instruction Book, Arcana Recollections and Conquest panels. Button icons occupy their measured width, and Conquest mission names leave space for the level number.
- Quest and equipment descriptions also use panel-specific wrapping. Player-name spacing has a separate native adjustment.
- Graphics options include a custom texture folder and smooth trilinear mipmap transitions. This release also includes native rendering and audio timing changes. Full campaign performance, intermittent audio issues and remote 60 FPS co-op still need player testing.
- Run Setup.exe and select the existing installation folder to update. Keep the private folder, which holds saves, preferences and generated data. The launcher checks which preparation stages need rebuilding.

The four reference and Conquest menus were opened in the native Windows game using a copy of a completed save. In PPSSPP, all 507 description entries stayed within the measured panel bounds. The checks covered 154 monster entries, 165 instruction pages, 52 recollections and 136 Conquest region and mission descriptions.

# v1.1.0

Windows x64 update. Requires your own unmodified Japanese NPJH50503 disc 1.01
dump. Public downloads contain the launcher, public build tools, source and
generation recipes. Game code and assets are prepared locally from your ISO.

## Changes since v1.0.0

- Redesign F1 with a separate category sidebar and settings panel, responsive
  scaling, centred option values, plain left/right arrows and ordered option dots.
  Focus remains on the setting being adjusted.
- Keep gameplay running behind F1. The menu captures gameplay input without
  entering the scheduler pause loop. Held buttons remain suppressed after closing
  until released. Your character can still be attacked while using F1.
- Replace controller-disconnect pausing with a bottom-right notification and
  keyboard fallback; reconnecting restores controller availability.
- Rename Controls to Controller and add a separate Mouse/Keyboard page.
  Press a binding to capture an input; Escape cancels. Each action has two boxes
  side by side, darker empty placeholders, a shared Clear button and a description.
  Support keyboard keys and all five mouse buttons, including side buttons.
- Add smooth mouse free-camera control, sensitivity and invert Y. Locked-on
  camera movement retains target/weak-point selection rather than free orbit.
- Extend internal resolution through 8x: 3840 x 2176 visible pixels, preserving
  the PSP aspect ratio. Add the same choices to the launcher integration.
- Apply internal resolution, full colour/reduced colour banding, supersampling,
  window size and gameplay FPS without restarting on Vulkan. Pending GPU work
  is drained and colour/depth data preserved before target recreation; a rejected
  configuration attempts to recover the previous renderer.
- Add saved host master volume and mute, including movie-cutscene output.
  Japanese audio assets are unchanged; intermittent distortion remains open.
- Retain live VSync, FSR, scaling, texture filtering/mipmaps, HUD and input
  preferences. Language changes and first HD preparation still require
  setup/restart. GPU changes can briefly stall while resources are rebuilt.
- Show Steam networking in the normal player menu; retain diagnostic backend
  tools separately. This release does not claim to fix remote 60 FPS co-op sync.

## Install or update

Download **Setup.exe** and choose a writable, short ASCII installation path.
For an update, select the existing installation. Keep its private folder, saves,
settings, ISO selection, HD pack and HD completion records. v1.1.0 requires a
native rebuild; unchanged English, caption and verified HD inputs are reused.
Do not delete the private folder to update. Original textures remain the default;
the optional local HD build can take hours. Japanese audio is unchanged.

RecompLauncher users can use the matching Windows-x64 ZIP. Its manifest is next
to the launcher. Setup.exe is the only file most standalone players need to
download; the matching ZIP can also be placed beside Setup for offline reuse.

## Validation

Source menu, input and Vulkan checks passed, including real source-game live
setting changes, paired bindings and Escape cancellation. Synthetic native 30/60
FPS checks observed no scheduler pause request while F1 was open, kept accepting
game presents, suppressed held inputs after close and handled controller removal.
The source game's VBlank counter advanced throughout the measured F1 intervals.
The v1.1.0 release passed **475 automated source tests**, upstream manifest
schema validation, payload entry/hash verification and corresponding-source
checks. A fresh extracted installation compiled the native game and generated
English text/captions from the original ISO in 440 seconds on the build PC.
Repeat preparation, direct-play preflight, normal launcher startup and bounded
native boots with displayed pixels at both 30 and 60 FPS passed, with zero
interpreter/fallback counters. A real v1.0.0-to-v1.1.0 installer upgrade preserved
isolated saves/settings/ISO/HD checkpoint fixtures. Only native stage inputs
changed; English/caption/HD recipe identities match v1.0.0 and no HD inference
was repeated. These results do not establish full campaign, physical-controller,
audio or remote co-op acceptance. Published downloads and update discovery still
need a check after upload.

## Known limitations and reporting

- Remote co-op mission loading and 60 FPS synchronization still require testing.
  Set every PC to the same FPS before readying; try 30 FPS if a session is unstable.
  Local live-FPS checks are not acceptance of changing FPS during a remote mission.
- Intermittent audio distortion and user-reported voice changes remain open.
  This update does not claim those reports are fixed.
- English wording/layout, later campaign routes and wider hardware/controller
  USB/Bluetooth coverage remain incomplete. Japanese audio stays unchanged.
- Real-game CSO/CHD, actual RecompLauncher application/cloud-save round trips,
  Linux/macOS and a complete campaign playthrough are not verified by this release.

Use GitHub Issues with version, location, steps, hardware, solo/co-op mode and
every player's FPS choice. F1 > Help exports a local diagnostic report; nothing
is uploaded automatically. Review logs before sharing. Never attach an ISO,
extracted assets, generated game code, saves or credentials.

# v1.0.0

Windows x64 release of the current Lord of Apocalypse recompilation project.
Requires your own unmodified Japanese NPJH50503 disc 1.01 ISO. No game dump,
prepared game executable, textures, saves or personal settings are distributed.

## Installation

Download `Setup.exe` and choose a writable installation folder. Setup downloads
and verifies the matching public build-tools payload. Open `LordOfApocalypse.exe`,
select your original ISO and allow the first native build and English text
generation to finish. Build progress, CPU concurrency and memory controls are
available. Initial preparation takes time; completed stages resume after errors.

RecompLauncher users can install the `Windows-x64.zip` directly. The included
manifest exposes unattended setup, settings, save declarations and direct Play.
The optional HD build is unchecked by default and can take hours. Original
textures remain playable without it; resolution scaling and filtering still work.

## Changes since beta.8

- Add RecompLauncher support, including ISO/CSO/DVD-layout CHD input, verified
  local preparation, progress reporting, shared graphics settings and save paths.
- Keep the normal launcher GUI available and suppress its own update prompts
  during sessions managed by RecompLauncher.
- Keep the smooth right-stick camera exclusive to free look. While locked onto
  an enemy, the original target and weak-point switching controls are restored.
- Include the new manifest beside the launcher in the Windows release ZIP.
- Allow that manifest in the installer's managed-file list so beta.8 upgrades
  can add it without touching user-generated files.

The existing English text work, Japanese audio, F1 menu, graphics options,
controller support, save storage and co-op features are retained. In-place Setup
updates preserve saves, settings, original ISO selection and verified HD work.
The native game may rebuild when its input fingerprint changes; unchanged HD
jobs are reused rather than rebuilding the entire texture pack.

## Local release checks

459 automated tests passed. The packaged installation completed first-run native
compilation, English text and caption generation from the original ISO in
563 seconds on the build PC. Repeat setup, direct launch preflight,
normal launcher startup and bounded native boot with displayed pixels at 30 and
60 FPS passed. The native boot counters reported no interpreter/fallback entries.
A real beta.8-to-v1.0.0 installer upgrade preserved isolated private-data fixtures.
A final source-audit naming correction changed no runtime/build inputs and was
checked through another packaged update and cached setup. The ZIP inventory and
corresponding compiler sources passed hash verification. These checks do not
establish complete campaign, audio or co-op acceptance.

## Known limitations and bug reports

The v1.0.0 label identifies this release; it does not claim complete campaign,
translation/layout, audio or multiplayer verification. Intermittent audio
distortion and mission-loading/co-op issues still need broader testing. Use
30 FPS if 60 FPS co-op proves unstable, and report the mode and reproduction steps.
Real-game CSO/CHD inputs, RecompLauncher application/cloud-save round trips,
Linux/macOS and a complete physical-controller matrix are not verified.
Japanese audio remains unchanged; English text remains a work in progress.

Report bugs through GitHub Issues with reproduction steps, solo/co-op mode,
30/60 FPS selection and the F1 diagnostic report. Review logs for personal
information before sharing. Never attach an ISO or extracted game assets.

Existing beta releases remain available. Public installer download and launcher
update discovery must be checked once v1.0.0 is published.

# v0.9.0-beta.8 — testing pre-release

- Extend the optional smooth camera to continuous vertical tilt and unrestricted
  horizontal rotation. Release holds the selected tilt; vertical limits prevent
  inversion. Smooth mode no longer sends right-stick PSP D-pad steps alongside
  camera movement. Physical D-pad menu controls are retained.
- Add English main-menu password aliases using the original live matching keys.
  Read `config/Passwords.txt`. Original unlock and duplicate-entry checks remain
  active; Japanese passwords and existing unlock flags are preserved.
- Native executable rebuild required. HD textures, recipes, original game image,
  saves and settings do not need regeneration.
- Validation: 449 project tests; bounded native camera routes at 30/60 FPS;
  English password unlock, incorrect-code notification, visible keyboard entry
  and save/restart/duplicate rejection. Physical hardware and campaign acceptance
  are pending. No beta.8 installer or release archive has been published.
- Release acceptance is pending. These changes do not establish a fix for the
  existing multiplayer loading or audio reports.

# v0.9.0-beta.7

Windows x64 testing pre-release.

## Changes

- Add **Launcher Settings > Locations** to select the original Japanese ISO or
  an existing game installation. Choices persist; files are not moved or copied.
- Add editable controller bindings in **Launcher Settings > Controls > Edit
  controller bindings** and **F1 > Controls**. Settings persist, and F1 changes
  apply after the launcher confirms saving. Reassigning an input releases its
  previous binding. Host-menu navigation remains available.
- Add optional **Smooth horizontal rotation (experimental)** and camera speeds
  from 0.5x to 2x in both control editors. The right stick rotates continuously
  with eased acceleration and stopping. Vertical camera positions retain PSP
  behaviour. Original PSP rotation remains the default.
- Fix six delivery-request conversations whose inserted item names and quantities
  could exceed the dialogue panel. Reserve space for runtime substitutions while
  preserving command order, font and colour controls.
- Cache validated texture lookup indices while retaining full identity/content
  checks and the original-search fallback. A bounded native route performs
  about 91% fewer texture-search comparisons. Overall FPS gains need gameplay
  measurement; this does not change texture quality or HD processing.
- Gate routine sleep/wakeup debug output behind `SR_WAKELOG=1`; retain all
  scheduler behaviour and error reporting. The tested route produces 89% smaller
  logs. Native scheduler tests pass with logging both off and on.
- Reduce local multiplayer helper overhead by fetching lobby events and room
  health together, and socket port/pending-byte information together. The tested
  metadata cycle uses two IPC round trips instead of four. Guest packets, PSP
  timeouts and 30/60-FPS game timing are unchanged.
- Add numeric IPC latency/failure and null-callback context to local diagnostics.
  Bug reports now include `network-diagnostics.json`, excluding raw memory,
  identities, tokens and logs. A detected null-callback fatal error automatically
  creates a local report after exit; nothing is uploaded.
- Retain PlayStation SDL driver defaults and PlayStation/Xbox input labels.
  Physical DualSense USB/Bluetooth acceptance remains pending.
- Retain beta.6's PowerShell rendering fix and beta.5's incremental HD reuse.
  This update rebuilds the native game and refreshes the translated image once.
  HD recipes, models and texture inputs are unchanged: keep the installation's
  private folder to reuse existing verified texture jobs.

Provide your own unmodified Japanese NPJH50503 disc 1.01 ISO. The installer
contains public source and build tools; it supplies no ISO, generated game
executable, game assets, HD textures, saves or personal settings. Use a short
ASCII Windows install path and a Vulkan-capable driver. Selecting a different
installation uses that folder's progress without transferring saves.

## Validation and remaining work

446 automated regressions pass. Vulkan mip tests pass at 1x/4x; all 13 captured frames match the pre-optimization
native build across original-search, cached and verification runs. See
`docs/PERFORMANCE.md` for scope and measurements. Native launcher controls and F1 binding/camera
save, reload and reset checks pass. Native 30/60-FPS tests using a real SDL
virtual controller record continuous rotation of the final camera view, bounded
angular steps and onset, including simultaneous PSP D-pad input. Original PSP
camera layout and behaviour were inspected with the pinned PPSSPP oracle.
These bounded tests do not establish physical-controller, collision/lock-on,
scripted-camera, full-campaign or co-op camera acceptance.

Two native networking-HLE processes pass real local WebRTC exchange, matching
callbacks and receipt acknowledgements with synthetic guest fixtures. Three real
local WebRTC helpers exchange all 3,240 synthetic datagrams at nominal 30/60-Hz
schedules, including controlled 200-ms outbound handoff delay and up to 40-ms
jitter, with zero observed queue drops or lost peer connections. Scheduling
lateness was recorded; this is not a Steam/internet or game mission test.
The metadata-only IPC benchmark approximately halves its wall time; no game-FPS
or crash-reduction claim follows from it. Bounded native boot passes at 30/60 FPS.

The native game was regenerated and rebuilt with zero interpreter fallbacks;
all 103 English recipe bundles reproduce the working archive and 6,411 recorded
panel occurrences pass layout checks. The six changed NPC conversations still
need visual review during play. Installer extraction and beta.6 upgrade checks
cover preservation of private files; unchanged extraction/texture/caption stages
retain beta.6 first-run evidence. Full HD inference was not repeated.

Audio stutter/desync (#8), shield-removal/crafting freeze (#9), 60-FPS co-op
mission-loading crashes/freezes and international co-op slowdown remain under
investigation. No verified fix for #8 or #9 is included. Report reproduction
steps, location, frame-rate setting, save and a fresh diagnostic report.
Public installer download/update URLs require a check after publication.

---

# v0.9.0-beta.6

Windows x64 testing pre-release.

## Changes

- Fix first setup stopping with `render-text-worker.ps1 cannot be loaded because
  running scripts is disabled` after native compilation finishes. The launcher
  now handles the execution setting for its own UI, subtitle and credit renderer
  processes. Users do not need to enter a PowerShell command or change saved
  Windows execution policies for normal first setup.
- Keep renderer processes noninteractive and hidden. Text-source, private-path
  and layout checks remain enabled; failed stages still report their errors.
- Keep completed native compilation when retrying setup or updating from beta.5.
  Existing players should update the installed folder and retain `private`.
- Retain beta.5's HD checkpoint reuse and recipe-refresh fixes. HD processing
  code, recipes and models are unchanged. Existing verified texture jobs are
  reused; only new, changed, missing or damaged jobs need generation.

## Installation and updates

Download **Setup.exe** from this release. It downloads the verified public build
tools and source payload. On first Play, provide your own unmodified Japanese
NPJH50503 disc 1.01 ISO. No ISO, prepared game executable or HD textures are supplied.

Use Windows 10/11 x64, a Vulkan-capable driver and a short ASCII install path.
Allow about 18 GB free for compilation, translated data and optional full HD
generation. Python and the portable compiler are included. Windows N editions
need Microsoft's Media Feature Pack for movies.

If setup previously failed after compilation, keep the existing installation
and its `private` folder. After updating, click Play to continue. Existing text
and caption stages may be refreshed; the completed native build can be reused.
HD remains opt-in, and first-time HD generation can still take hours.

The automatic fix is limited to application-owned child processes. Administrator-
enforced Group Policy remains in effect. Managed PCs may still require approval
from their administrator; the application does not disable that policy.

## Validation and remaining work

All 407 regressions pass, including reproduction of Restricted-policy failures,
successful UI/subtitle rendering, unchanged saved Windows policy settings and
preserved renderer bounds checks.

An isolated installation of published beta.5 compiled from the original ISO and
reproduced the blocked-script failure. The actual beta.6 installer then upgraded
that installation, and setup completed under the same Restricted process policy.
Native executable/image hashes and timestamps were preserved: no native rebuild
was needed. Repeat setup reused completed output. Synthetic existing HD cache
files were preserved, and HD processing/recipe identities match beta.5; full HD
inference was not repeated. Both 30 and 60 FPS settings passed 360-vblank native
boot checks with displayed frames and zero interpreter entries/dispatch misses.

This is still a beta. Full campaign, intermittent audio distortion, remaining
text-layout review and comprehensive 30/60 FPS co-op acceptance remain open.
Report the version, quest/location, solo/co-op mode, FPS setting and reproduction
steps in GitHub issues. F1 > Tester support exports local diagnostics; nothing
is uploaded automatically. Do not attach ISOs or other game files.
