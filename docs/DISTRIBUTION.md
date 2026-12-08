# Source and installer distribution

The current release target is `v1.1.0`. The release notes describe the tested
scope and known campaign, audio, translation/layout and 30/60 FPS co-op limits.
The version number is not a claim of complete game verification.

## Files and destinations

Under `Finished/Lord Of Apocalypse Recomp`, `Lord-of-Apocalypse-Recompiled` is
the source-only Git checkout. Its README is updated for v1.1.0 while preserving the user-written opening
and the RecompLauncher badge. Agent notes, game files
and personal data are excluded; framework pins remain exact gitlinks.

`Release v1.1.0` contains all seven release assets. Upload the individual files
without renaming them or zipping the folder:

| Asset | Purpose |
| --- | --- |
| `Setup.exe` | Online installer; the only download most standalone players need |
| `Launcher-Update-v1.txt` | Discovery marker for installed launchers |
| `LordOfApocalypse-Setup-Source.zip` | Installer source and embedded manifest |
| `Lord-of-Apocalypse-Recompiled-v1.1.0-Windows-x64.zip` | Public tools, build sources and generation recipes; also the RecompLauncher download |
| `LordOfApocalypse-Tool-Sources.zip` | Corresponding compiler/library sources |
| `Setup-SHA256SUMS.txt` | Installer, update marker and installer-source checksums |
| `Payload-SHA256SUMS.txt` | Player-payload and tool-source checksums |

These are release assets, not source-branch files. Keep corresponding sources
and licence notices available alongside their binaries. Do not upload earlier
private tester packs, original dumps or locally generated game files.

## Player installation

First Play requires the player's own unmodified NPJH50503 Japanese PSP ISO,
disc 1.01. Its exact SHA256 is checked before generation. No prepared game
executable, generated game C, decrypted module, memory image, ISO, game texture,
subtitle bitmap, save or personal preference is included.

The native executable, WIP English image and subtitles are generated locally.
Japanese audio remains unchanged. Original textures are the default; render
scale, FSR and filtering remain available. HD environments/models are optional
and generated locally, which can take hours. See [ISO_BUILD.md](ISO_BUILD.md).

Players need Windows x64, a Vulkan-capable graphics driver and about 18 GB free
for installation, compilation and optional full HD generation. Use a short
ASCII install path in a writable folder. Python and the compiler are bundled;
no separate emulator or Git is required. See [RECOMPLAUNCHER.md](RECOMPLAUNCHER.md)
for managed setup, settings, save declarations and compressed disc support.

## Preparation and checks

Build the launcher with `tools/build-windows-launcher.py`, then package with
`tools/prepare-iso-release.py --version 1.1.0 --launcher LordOfApocalypse.exe
--output <folder>`. This includes `recomplauncher.json` beside the EXE inside a
single wrapping folder, and writes a hash inventory for every payload file.

The build report starts with publication checks unset. Verify the complete ZIP,
its source/licence inventory, fresh installer extraction, first-run generation
from the original ISO, repeat setup, and bounded native boots at 30 and 60 FPS.
Check an upgrade from the previous published payload preserves private files.
Record the actual check results and scope before enabling the installer guard;
never infer gameplay acceptance from compilation or rename old results as new.
Unchanged HD recipes can retain their existing inference evidence; do not rebuild
or duplicate the entire pack solely for a packaging update.

Then run `tools/build-online-setup.py --report <verified report> --output
<folder>/Setup.exe`. Verify the embedded version, payload filename, size, SHA256
and GitHub tag match. Update `config/release-download.json`, generate both
checksum files and export source with `tools/export-github-source.py
--destination <GitHub checkout>`. It preserves README text and Git history,
stages files, and does not commit or push.

Never use historical `prepare-github-assets.py --local-tester-candidate` for
public uploads: that private packager includes game-derived output.

## Publishing v1.1.0

1. Review, commit and push the prepared source checkout.
2. Draft a new GitHub release with tag **v1.1.0** targeting that pushed commit.
3. Paste the prepared release notes and attach all seven files listed above.
   Keep filenames unchanged: Setup pins the tag, payload size and hash.
4. Wait for every upload to finish, then publish. The user chooses v1.1.0 as a
   regular release; the description must still state the documented limitations.
5. Download just the published Setup.exe into an empty folder and test its public
   download. Check an existing beta launcher offers v1.1.0. These live checks
   remain pending until publication.
6. Return to RecompLauncher's developer page and select **Check my repo**. Source
   presence alone is insufficient: the Windows ZIP must be in a public release.

Setup verifies managed files and preserves saves, settings and ISO selection.
Native changes may require recompilation; unchanged English/caption and HD inputs
can be reused. Keep the existing installation's private folder, texture pack and
HD completion records. Back up saves before updates. A verified payload ZIP beside
Setup.exe is reused without downloading it.

[GitHub release instructions](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository)
