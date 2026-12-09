# Audio investigation and visual rollback

## HD texture loading and gameplay audio

Replacement PNGs are decompressed on the graphics path. A long decode can delay the game thread that supplies audio. The Windows build now uses the pinned miniz inflater for this path. It checks the decompressed size, the end of the compressed stream and the PNG checksums. A comparison of 180 local HD textures produced identical output for all 34,262,016 pixels. Decode time for that sample fell from 1.739 s to 0.639 s.

The following measurements cover the same town entrance, VBLANK 3700–4300, using a copied save, 8× internal resolution, 2× supersampling, 6× texture scaling and the generated HD pack. Values are the total time the gameplay audio queue was empty during the interval.

| Gameplay setting | Previous build | New decoder | Final build with co-op changes |
| --- | ---: | ---: | ---: |
| 30 FPS | 109.96 ms | 8.85 ms | 65.78 ms |
| 60 FPS | 103.19 ms | 58.56 ms | 29.14 ms |

On the final build the longest graphics CPU frame in this interval fell from about 505 ms to 294 ms at both frame rates. Each cell represents one run. The remaining dropouts vary across runs. Boss fights and the transition to quest results still need a capture tied to the audible event. The local decoder comparison, per-run measurements and test update inventory are under `private/feedback-validation/`.

## Opening movie sync on Windows

The title reads the presentation timestamps returned by the MPEG decoder to schedule its movie. Three differences from the pinned PPSSPP implementation affected this path.

- The ATRAC getter exposes the most recently decoded block's time. The old runtime advanced from the header by 4,180 ticks per block and ignored subsequent packet timestamps. A 2,048-sample block at 44.1 kHz lasts about 4,179.59 ticks on this clock. The correction carries the first timestamp in each consumed byte range through the decoder FIFO and extrapolates between anchors.
- The RGB video decoder now updates the caller's timestamp from the picture it actually delivered. The opening's PPSSPP trace returns 135,045 ticks for picture 16 and 141,051 for picture 17. At that second timed picture the measured cadence establishes the 3,003-tick picture duration. Stream analysis and flush reset this state.
- Successful video and audio access-unit requests yielded the guest thread for 3,000 microseconds each. The reference uses 100 microseconds. The title adapter preserves the existing no-data wait and error returns.

The comparison used the same English game image and copied save in the pinned PPSSPP software renderer and the native Vulkan runtime on Windows. Each normally paced native run lasted 104 seconds. At 39 points between reference seconds 29 and 102, a search matched the picture above the subtitle region and independently matched 0.8 seconds of audio waveform. The native picture captures and SDL postmix used the same playback timeline. These are relative measurements with approximately one movie frame of picture sampling uncertainty. The test excludes display processing and physical speaker or Bluetooth latency.

| Gameplay frame-rate setting | Median sound delay before | Movie correction alone | Final combined executable | Mean absolute difference before → final |
| --- | ---: | ---: | ---: | ---: |
| 30 FPS | 38.4 ms | 13.9 ms | 15.8 ms | 41.5 → 22.5 ms |
| 60 FPS | 33.5 ms | 13.1 ms | 17.7 ms | 30.6 → 23.4 ms |

All four corrected runs reported zero movie-channel underruns, clipped postmix samples and dropped capture frames. On the final executable, the internal A/V clock difference changed by −1.77 ms at 30 FPS and +0.53 ms at 60 FPS from the first to last reporting window. Adjusting video timestamps alone worsened the short 60 FPS comparison. The final executable includes the combined audio/video correction and the texture reader change described below.

An offline read of all 14 campaign movie streams compared 50,136 encoded ATRAC blocks, including 18,706 timestamp anchors, with the pinned PPSSPP demuxer. Counts and timestamp sequences matched with both streaming and whole-file reference input. Whole-file input also matched every encoded block's length and payload hash. Feeding the reference in 32 KiB chunks changed 22 of its payload comparisons while preserving every timestamp. Only the opening received an end-to-end picture and sound comparison.

Private measurements and reproduction scripts are under `private/audio-sync-review/`. `movie-results.json` holds the paired runs and `stream-results.json` holds the per-movie parser comparison. The source regression tests exercise packet boundaries, a full queue and retry, sparse video timestamps, and discontinuities. Run `python -m unittest discover -s tests -p test_media_runtime_patch.py` from the title project with its pinned Windows toolchain available.

## Gameplay audio during texture loading

The gameplay audio queue ran empty during a repeatable town transition, using a copied save, Windows audio, 8× internal resolution, 2× supersampling, 6× texture scaling and the generated HD pack. During one baseline frame at VBLANK 3850, 633 ms elapsed and graphics processing accounted for 613 ms of CPU time. The mixer recorded an audio producer gap of 120 ms in the surrounding window and zero clipped samples. Three earlier player reports also contained gameplay-channel underruns alongside long graphics frames. Those reports did not identify the exact quest event.

The HD loader decodes a newly encountered PNG on the graphics thread. The updated loader copies an already-unfiltered, noninterlaced 8-bit RGBA row directly into the output and keeps that row available to PNG filters on the following row. This preserves the image checks, texture format and cache budget. In an interleaved decoder comparison, all 34,262,016 output pixels across 180 local textures matched. Their combined decoding time fell from 1.855 s to 1.436 s. A compiled synthetic regression covers transparent pixels, a subsequent Up-filtered row, and the decoded-size limit.

At 60 FPS two instrumented runs loaded the same 144 HD images during the town transition. The time inside the PNG decoder fell from 623 ms to 517 ms. Both runs still exhausted the audio queue. Quest completion, boss combat and co-op require separate gameplay verification. The timing and scene evidence is in `private/audio-sync-review/transition-results.json`, `field-normal/` and the individual `boot-*` directories.

| Copied-save transition at VBLANK 3700–4300 | Gameplay audio queue empty, total | Longest frame's graphics CPU time¹ |
| --- | ---: | ---: |
| Previous loader, 60 FPS, HD on | 270 ms | 613 ms |
| Final executable, 60 FPS, HD on | 103 ms | 504 ms |
| Previous loader with timing instrumentation, 30 FPS, HD on | 131 ms | 596 ms |
| Final executable, 30 FPS, HD on | 110 ms | 505 ms |
| Final executable, 60 FPS, HD off | 109 ms | 28 ms |

¹ The selected frame has the greatest recorded CPU work in the transition window. These are individual normally paced runs on one machine. The HD-off run kept the other graphics settings, and its largest frame included a 123 ms GPU readback wait. It also measured a 128 ms gap between audio submissions. Disabling replacements substantially reduced decoding work but did not clear the audio interruption in this test. For remaining gameplay cases, correlate the marked event with the gap between audio submissions, CPU texture loading and GPU readbacks before choosing a scheduling change. The estimated sound delay in the opening movie and the duration of an empty gameplay queue measure different things.

The complete source suite passed all 491 tests on Windows. The tested native executable has SHA-256 `d2198e414305f5f9ce7fe7e7acd4b8b8ed6b646b2f0669ea0c2372b25837e723`. The copied-save runs exited successfully and verified the source save files against their starting hashes.

## Cutscene master-volume verification — 2026-12-09

Use **F1 → Audio → Master volume / Mute** for overall output, including movies.
The game's separate BGM/effect/voice balances remain guest channel settings;
they are not a host master-volume control. Movies and gameplay use the same
SDL playback-device path. Japanese audio assets and decoded guest samples are
unchanged.

The existing title-owned SDL device wrapper already applies gain after the PSP
mixer. This pass adds numeric device-gain observations under
`LOA_AUDIO_DIAGNOSTICS=1` and verifies the path rather than adding a second movie
gain that could double-attenuate output. A real SDL regression opens gameplay
and movie logical devices, binds synthetic audio streams, changes gain/mute
live, rejects invalid values and checks gain after device reopening. The F1
native integration also verifies live volume and saved acknowledgements.

Two normally paced source-runtime opening/movie checks exited 0 at VBLANK
2700–2710: 30 FPS gameplay mode with device gain **0.250**, and 60 FPS mode with
device gain **0.000**. Both reached actual PSMF video/audio delivery; screenshots
confirm the opening movie. Each reported zero interpreter entries/dispatch
misses. Copied-save sources, fonts and normal preferences were unchanged.
Private evidence: `private/feedback-easy-review/movie-result.json`, the two
`movie-*/native.log` files and owned-window captures.

These are device-gain and partial-movie checks, not full-campaign listening
acceptance. No system audio was captured. The separate intermittent distortion,
quest-result audio and A/V sync reports below remain open.

## Quest-completion investigation — 2026-11-16

The user now reports intermittent quest-completion distortion in **both solo and
co-op**. The exact quest/result transition has not been reproduced locally.
Audio is not accepted as fixed. No limiter, guessed delay, resampling option or
game audio asset was changed to conceal the issue.

The recent normal-run log `preview-20261116-192713-yx48u1mn` contains 21 windows
with more than 40 ms of channel-8 starvation. One window at VBLANK 70,679 reports
256.884 ms total starvation across four underruns, about 805.851 ms of GE CPU work
and 19 presents/second. Other affected windows include substantial GPU readback
waits. These are correlated one-second counters, not proof that a particular
quest completed then or that rendering is the only cause. There were no user
audio markers in that run. Private numeric evidence: `audio-quest-events.json`.

The identity-checked title audio source copy now has gated observational probes
for producer gaps, original PCM peaks/rails, gain-induced clipping and pre-clamp
SAS saturation. Normal launches enable the probes and existing performance
windows. Two short numeric lines per active-channel window use one write each;
the probes never change samples, gain, queue thresholds, guest time or PSP return
values. F1 diagnostic exports include only allowlisted numeric audio and
corresponding performance fields. Normal launches do not record PCM.

| Local check | Actual observation | Limit |
|---|---|---|
| 30-mode copied-save town/NPC-dialogue route, 751.447 s | Exit 0; zero observed SAS saturation, gain clipping or postmix clipping; one 3.653 ms boot underrun | Did not complete a quest or exercise its results jingle |
| Final-runtime 60-mode opening/movie route, 46.15 s of captured device audio | Exit 0; zero clipping/dumped-frame loss; one 2.240 ms underrun; measured mean A/V offset -85.398 ms | Partial opening, not full movie/campaign or listening acceptance |
| Synthetic source tests | All 276 pass, including rail versus clipping, signed gain rounding, long producer gaps and private numeric export | Measurements are not an audio fix |

Both native checks preserve source saves, fonts and preferences. The first town
run precedes the final single-write logger and negative-sample rounding diagnostic
refinements; its normal gain is unchanged. The final movie check uses the installed
runtime SHA256
`ce7dc7e24514ec3f656f8c3e59049c64c3efee2316d10441b546ca776014706d`.
The build exits 0 with three compiler warnings about possibly uninitialized
`SasRsGrain` fields in the pinned conditional band-limited mixer. They remain
recorded in the build log; this investigation does not identify them as the
reported failure. The framework checkout and pin remain unchanged.

Private evidence is under `private/audio-quest-review/`: analysis, build/tests,
recorded input and native runs. The 529,087,148-byte eight-channel town WAV was
hash-checked and removed after retaining complete postmix counters and one
20-second excerpt. No extra full image/archive/HD pack copy was created.
Japanese voices/music, the active WIP image, real progress and user settings stay
unchanged. Existing tester ZIPs are not refreshed by this source update.

Next: reproduce the failing quest/result/reward transition at each frame rate,
mark the moment through **F1 → Tester support → Mark audio problem**, and correlate
the new PCM/SAS and rendering measurements with the actual screen. A confirmed
long render/queue stall calls for scheduling/render-work investigation; measured
saturation calls for comparison of the relevant mixer/codec path with PPSSPP.
Do not classify an intentional stopped stream as a playback failure solely from
a long producer gap. No matching PPSSPP quest-completion trace was captured here.

For local copied-save exploration with bounded private sound recording:

```powershell
private/tools/python314/python.exe tools/campaign-session.py --output private/audio-quest-next --save-fixture private/memstick/english-text-test --minutes 10 --original-graphics --audio-diagnostics --capture-audio
```

Use a fresh owned output directory. Capture is opt-in and can be large on a
surround device; retain bounded excerpts after collecting the numeric evidence.

## Earlier audio investigation — 2026-11-15

The user reports intermittent distorted/desynchronised audio in boss fights and
movies. Audio is **not accepted as fixed**. Native movie measurements improved,
but a residual offset remains and no failing boss-fight capture has been reproduced.
Japanese voice/music payloads, real saves and the game images remain unchanged.

The released private runtime corrects a five-byte read of a six-byte PSMF header
timestamp: 90,000 was read as 351. Its parser now matches the pinned PPSSPP
`Core/HW/MediaEngine.h` and the framework's own `hle_mpeg.c` parser. A compiled
comparison passes 4,104 synthetic cases. This is reference-source evidence,
**not** a matching game playback trace from PPSSPP.

The regular audio queue now releases at one guest block, matching the framework's
documented PSP-HLE-AUDIO-REST-001 measurements. The separate host hold still covers
the measured device pull plus one display period of late scheduler wake. Short
512-frame buffers retain the same minimum physical headroom; movie 2,048-frame
blocks lose the unnecessary extra queued block. This remains an approximation of
the PSP's DMA/pointer behaviour, rather than a complete DMA implementation.

Both changes are generated into identity-checked private source copies by
`tools/media_runtime_patch.py` and linked through `tools/media-runtime.mk`.
Framework revision 8704fba98007fff6d6f930365f2b2142af1bfbba is unchanged.
No unsupported PSP networking/audio call was changed to fake success.

| Normally paced movie diagnostic | 30 FPS mean A/V offset | 60 FPS mean A/V offset |
|---|---:|---:|
| Before, `private/audio-baseline-01` | -214 ms | -216 ms |
| Header correction, `audio-timestamp-fix-01` | -132 ms | -130 ms |
| Header + one guest period, `audio-one-period-01` | -96 ms | -89 ms |

Negative is video presentation time minus audio playback time on the measured
source clocks. These ~47-second captures contain about 19 seconds of the opening
movie, not the full movie/campaign. There was no postmix clipping or dumped-frame
loss. The one-period 60 run includes one underrun counter event with 0.000 ms
reported starved; do not describe it as zero underruns. The separate final-normal
60 sample `private/audio-final-01` measured -94 ms with no clipping. Source-audio
timestamp provenance also needs care: its first PES timestamp was 85,069, whereas
the header origin was 90,000. The absolute remaining offset is not independently
accepted against PPSSPP playback.

After rejecting the candidate, the restored normal executable reproduces the
previous binary exactly: SHA-256
`15ed54979675ee1ead541d7c43b6863ed48a171f5db0448aa85c07fd7d07463f`.
`private/audio-normal-restored-01` confirms ~100 ms mean offset in 60 mode,
zero postmix clipping, and one 8.012 ms channel-8 starvation event during boot
(vblank 63, before movie decode). That run is not a claim of zero underruns or
corrected boss audio. Its source saves, fonts and normal preferences were
unchanged. The rendered town/inventory evidence uses the same renderer and
retained HD pack; the current generated guest image is unchanged.

A candidate following source audio timestamps and writing the decoded AU time
back to the guest passed a compiled failing-before/passing-after unit harness but
caused native 60 FPS underruns of 521–596 ms (`private/audio-source-clock-01`).
It is **excluded from normal builds**; only the explicit
`experimental_audio_clock=True` diagnostic argument emits it. Its synthetic pass
does not establish a successful fix. `tools/check-movie-au-clock.py` preserves
that reproduction and explicitly records native rejection.

Next audio work: capture a failing boss encounter, correlate audible break-up
with channel queue starvation, PCM/SAS saturation and texture/shader load stalls,
and compare the opening's actual guest AU/presentation timing against PPSSPP.
Do not compensate with a guessed global delay or silently enable a limiter.
Co-op remains deferred until audio acceptance, as requested.

## Original UI and retained HD 3D

Normal graphics environments set `LOA_ORIGINAL_UI=1`. At binding time, the private
renderer selects the guest-resolution texture for PSP through-mode (2D) draws,
bypassing HD replacements and xBRZ. Transformed 3D draws keep their HD bindings.
This decision is per draw, so a shared atlas retains its 3D replacement. It does
not delete translated text or replace the selected language's artwork. Dialogue
portraits remain original. No settings schema/preferences were reset; the old
`hd_ui` JSON key remains for compatibility, labelled HD world/models in both UIs.

The title and inventory captures were visually inspected. The paced inventory
route retained readable English item names/descriptions and original icons,
bound original textures on 600,973 2D draws, loaded 167 HD replacements and uploaded
32 replacement mip chains/96 levels with zero texture failures. The separate
title capture finished cleanly, but its old generic checker returned failure
because that title scene used no mip chains. Keep that failed requirement result;
it is not a game crash or evidence of successful mip rendering there.

`tools/sharpen-player-textures.py` applies 25% local detail, capped at 6/255 per RGB
channel, to nine player atlas names identified from existing native 3D captures.
Eighty PNGs were updated in the one existing pack. `tools/check-player-detail.py`
verified exact alpha preservation and the RGB cap on every before/after PNG;
flat-colour/transparent/detail synthetic checks also pass. Mesh geometry is
unchanged. One scoped 53 MiB rollback is kept in `private/player-clarity/rollback`;
no whole pack/image copy was made. Repeated application is refused or a no-op,
preventing accumulated sharpening. Other outfits are not claimed sharpened.

The sharpened player/town capture was visually inspected at 4x native rendering:
`private/ui-player-final-town-01/run/native-4x.png`. It loaded 160 replacements and
32 complete mip chains with no failures, retaining the original HUD. This checks
the renderer/pack; final subjective quality and busy-combat performance still
need the user's review. Pack manifest after the detail pass:
`ca9a13ea02681e8e4f08c6c6622c9aa81026b5152ef3ec3fee95a1e53d4d43b4`.

## Local commands

Use `Start-Game.cmd` to test the updated normal game with saved preferences.
F1 opens settings. Save progress in the game before restarting.

```powershell
private/tools/python314/python.exe tools/title.py build --profile release --jobs 6
private/tools/python314/python.exe -m unittest discover -s tests
private/tools/python314/python.exe tools/check-movie-timestamps.py
private/tools/python314/python.exe tools/check-audio-quality.py --output private/audio-review-next
private/tools/python314/python.exe tools/check-player-detail.py
```

Diagnostic outputs must be fresh private folders; game windows use copied saves.
All audio/images and game-derived artifacts stay local and Git-ignored.

Final checks: 197 source tests pass; the source index audit contains 237 UTF-8
files plus two pinned gitlinks and no protected/binary paths. The framework
checkout remains clean. Removed 907,362,064 bytes of redundant trial executables,
intermediate WAVs and raw QA frames (158 individual files), with paths/hashes in
`private/audio-ui-cleanup.json`. PNG captures, all copied/real saves, reports and
logs, baseline/final/failing diagnostic WAVs and the scoped player rollback stay
available. No recursive directory deletion or full-pack duplication was used.
