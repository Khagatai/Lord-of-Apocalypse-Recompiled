# Runtime performance changes

The beta.7 candidate adds two output-preserving host optimizations. The pinned
framework checkout remains unchanged; the native build generates private source
copies and verifies their original hashes before applying either change.

## Texture lookup indices

The renderer remembers texture-array indices in a 4 KiB table. A hit must match
the full texture key and every byte of the mip key. A moved, removed or reused
slot that fails validation falls back to the original complete search. Texture
content hashes, byte shadows, palette identity, dirty notifications, replacement
selection, pixel uploads and eviction behaviour still run as before. Entries
remain unique by the exact key/mip pair because creation follows a complete
search and existing pairs update in place.

A bounded native route recorded 404,201 searches and 65,702,757 comparisons with
the original lookup. Cached selection recorded 372,711 direct hits, 32,138
searches and 5,946,178 comparisons: approximately 91% fewer comparisons. The
routes close at slightly different final vblank counts. Overall FPS improvement
has not been established; these are lookup-work measurements.

For diagnosis, `LOA_TEXTURE_LOOKUP=linear` selects the original search;
`LOA_TEXTURE_LOOKUP=cached` is the default. Defining
`LOA_TEXTURE_LOOKUP_VERIFY=1` compares each cached selection with the original
search and aborts explicitly if the indices disagree. These are developer
controls, not graphics-quality settings. Normal exit logs lookup counters.
`SR_GPU_CPU_PROFILE=1` additionally logs aggregate renderer phase counters.
Hard `_Exit` diagnostic paths may skip these normal-shutdown reports.

## Routine scheduler logging

Only the unconditional `DEBUG_SLEEP` and `DEBUG_WAKEUP` prints are now gated by
`SR_WAKELOG`, matching the existing callback-sleep diagnostic switch. Define
`SR_WAKELOG=1` before launch to restore them. Clock, scheduling priorities,
wakeup counts, guest register/state changes and error returns are unchanged.
Fatal errors and useful startup/performance diagnostics remain enabled.

On the tested route the log shrank from 767,000 to 83,197 bytes, approximately
89%, with 11,722 routine sleep/wakeup lines removed.

## Validation

446 title regressions pass, including the pinned native scheduler suite with
logging both off and on, mutation tests against the original texture search,
and explicit refusal of unknown source identities. Real Vulkan authored-mip
checks pass at 1x and 4x, including sampler namespaces, replacement uploads and
cache switches. All 13 captured frames match the pre-change native build byte
for byte across the original-search, cached and verification runs. Original
saves and the flat guest image remain unchanged. A further 30-FPS native route
with the existing real HD pack completes with every cached hit checked against
the original search, actual replacement hits and mip binds, and no reported
lookup divergence. HD inference was not repeated. Evidence stays local under
`private/performance-review/`.

These checks do not establish full campaign, physical-controller, audio-quality
or 60-FPS co-op stability. The multiplayer loading crash remains unresolved.
HD pixel-processing recipes and models are unchanged: verified existing texture
jobs can be reused when the native runtime updates. No HD inference is required
because of these runtime optimizations.

## F1 menu software rendering

The host menu renders through SDL's software path, including in borderless
fullscreen. Large rounded cards and text previously spent most redraw time in
software triangle rasterisation. The title build now generates an identity-checked
private copy of `nk_ui_sdlr.c`; the framework revision and checkout stay unchanged.
Opaque rounded cards use a validated rectangular interior fill, with the original
triangles retained in disjoint edge strips. Glyphs use texture copies, and other
geometry submits only the vertex span its indices reference. Unsupported shapes
and non-software renderers retain the original path. Rendering failures propagate
to the backend result. `LOA_UI_FAST_RENDER=0` selects the original software path
for comparisons.

Local measurements on 2026-12-08, using the production fonts and UI host with
12 redraws per case:

| Menu page and output | Original mean | Optimised mean |
| --- | ---: | ---: |
| Graphics, 2560 x 1440 | 85.7 ms | 13.1 ms |
| Audio, 3840 x 2160 | 190.4 ms | 16.6 ms |
| Controls, 3840 x 2160 | 195.3 ms | 24.4 ms |

All three original/optimised pixel comparisons were byte-identical. These are
CPU menu redraw costs, not gameplay frame rates or a guarantee of 60 FPS on every
page and PC. Layout/input checks cover small windows, DPI scaling, 1440p and 4K,
including centred values, borderless arrows, selection dots and focus after saves.
A supervised source-game check at 2560 x 1440 borderless fullscreen verified
opening F1, selecting Graphics with the mouse, saving a setting, retaining its
focus, resuming and clean exit. Test saves/preferences were isolated. Controller
disconnect regressions passed at 30 and 60 FPS; live co-op was not tested by this
menu change. No guest code or HD texture generation changed.

## Desert heat effect: depth bounds (2026-12-09)

The reported Desert Lizard/area-10 slowdown was reproduced in the hot portion
of Ahbor Desert using an isolated chapter-2 save and ordinary recorded input.
Continuous colour/depth readbacks appeared with the effect, including at 1x;
the investigation did not identify periodic HP damage as the bottleneck.

The pinned GE depth-span calculation enumerated byte addresses between 16-bit
pixels and then added two to its maximum. For the 512-wide depth surface at
0x04088000 this returned exclusive end 0x040cc001, one byte past the actual
0x040cc000 boundary. The heat effect copies the frame to a texture starting at
that exact adjacent address. The false overlap caused unnecessary depth
materialisation and invalidation during the effect.

`tools/depth_span_patch.py` generates a private GE source with exact halfword
extrema under the existing XOR mapping. It preserves address parity, pixel
values, real overlap handling, failures and guest timing. The framework checkout
and revision remain unchanged. `depth-span.mk` links this GE object; native setup
fingerprints include the adapter. HD/text/image/caption recipes are unchanged.

Validation: 478 source tests pass, including a failing-before native regression
that enumerates actual depth addresses for every supported stride, alignments
and overflow boundaries. Sixteen pinned Vulkan depth/alias/eviction/readback
cases pass at 1x/4x. The protected weather GE capture renders identically before
and after in software and in Vulkan at 1x/4x/8x. Thirty- and sixty-FPS native boot
checks exit normally with zero interpreter entries or dispatch misses.
An attempted normal-clock/F9 route stayed in town; its timings are excluded
from weather acceptance. The captured hot-area route used diagnostic pacing.

Median graphics-list replay time over three alternating before/after trials
(30 fixture replays each) was 8.49 -> 8.06 ms at 1x, 11.27 -> 10.37 ms at 4x,
and 20.42 -> 17.33 ms at 8x on the local RTX 4070 Ti SUPER. These are fixture
timings, not gameplay FPS. The replay resets guest memory between iterations,
which itself requires retained depth to be materialised; total replay readback
counts must not be interpreted as normal game readbacks. The software and Vulkan
images need not match each other; their respective before/after outputs do.

Protected evidence is in `private/heat-review/`. This change has not been
validated against a new PPSSPP weather-route trace or live co-op. It does not
establish sustained 60 FPS at 8x plus 2x supersampling (a 16x render target), or
full campaign acceptance. Published/prepared v1.1.0 archives are unchanged.

## Heat-effect GPU copies: normal-clock field follow-up (2026-12-09)

The heat pass copies 480x272 16-bit colour from a rendered framebuffer into
scratch VRAM at `0x040cc000`. That destination had never been a render target,
so the renderer fell back to a colour readback, CPU copy and texture upload.
Correcting the adjacent depth span alone did not remove this second cost.

`transfer_targets.h` can acquire a colour target for an isolated copy destination
with a known source format. It preserves untouched pixels and rejects colour or
depth aliases, format/stride mismatches, wrapping storage and out-of-bounds rows.
The existing CPU path remains the fallback. GPU copies join the ordered render
command chain; CPU reads, eviction and resource destruction retain their normal
materialisation/drain boundaries. `LOA_GPU_COLD_COPY=0` selects the original path.
The framework checkout, game instructions, weather effect and HP logic are
unchanged. This native update does not regenerate HD textures.

The intermediate synchronous GPU-copy candidate removed readbacks but still
waited roughly 8 ms per frame at the highest settings. Its teleporter samples
averaged 57.05 FPS windowed and 55.61 FPS in the diagnostic desktop-sized window.
Those are intermediate-candidate measurements, not an original-release benchmark.

The final batching candidate was tested in Desert Lizard area 10 with the copied
chapter-two save and two AI companions, using the normal clock and native frame
pacing. Fast forward was used only before vblank 9000 during boot. All samples
below are after vblank 31318, with F1 closed. Settings were 8x internal resolution,
2x supersampling (8192x4352 twin), full colour, 16x filtering, mipmaps, xBRZ 6x and
the existing HD pack. Native SDL borderless fullscreen output was 2560x1440;
3840x2160 was the saved windowed size.

| Local workload | Target | Duration | Mean FPS | Frame interval p95 / max |
| --- | ---: | ---: | ---: | ---: |
| Area 10, fullscreen | 60 | 20 s | 59.94 | 17.14 / 17.76 ms |
| Basilisk combat, attacks and ally effects | 60 | 20 s | 59.94 | 17.19 / 18.94 ms |
| Attack animations after the nearby enemy died | 30 | 20 s | 29.97 | 33.99 / 34.67 ms |
| Camera sweeps including the teleporter | 30 | 22 s | 29.97 | 34.09 / 34.83 ms |
| Camera sweeps including the teleporter | 60 | 22 s | 59.94 | 17.27 / 17.97 ms |

These samples have zero readback waits, zero software fallback primitives and
zero synchronous transfer waits. Normal 59.94 Hz pacing explains the nominal
29.97/59.94 results. This is a short local solo validation on the RTX 4070 Ti
SUPER, not a guarantee for every machine, all combat or co-op. The 30 FPS sample
does not establish heavy combat acceptance: the nearby enemy had already died.
Audio used the null profiling backend; audio quality was not assessed.

The real Vulkan regression checks all four PSP colour formats, partial copies,
untouched pixels, repeated copies without a CPU stall, and colour/depth alias
refusal. It covers 1x/4x/8x, host colour and 2x supersampling, using production
compiler flags. The captured weather frame is pixel-identical between the
synchronous and batched paths at 1x/4x/8x. Earlier route attempts built with
incomplete candidate compiler flags stopped at their controller watchdog and
are excluded. The corrected candidate completed the route and exited normally,
with zero interpreter entries/dispatch misses and unchanged source saves.

Private evidence: `private/heat-review/candidate-field/`, `async-pixels.json`
and the final build/test logs. Two draft sample names claimed settings that had
not actually applied; those files are explicitly excluded. A fresh PPSSPP
weather-route comparison, live co-op, other hardware and full campaign validation
remain separate work. Published/prepared release packages have not been rebuilt.
The F1 overview also now reports the settings actually applied at runtime,
instead of continuing to show the startup resolution/frame-rate choice.

Final verification: all 479 source tests pass, including the enabled-by-default
and explicitly disabled copy paths. The controller-notice fixture now polls
initial device/focus events before attaching its virtual controller; its real
SDL/Vulkan 30/60 FPS checks pass. The rebuilt source executable also exits normally
after 360-vblank boot checks in both modes, with zero interpreter entries and
dispatch misses. `private/heat-review/acceptance.json` records the source and
field-candidate identities, sample distributions, exclusions and limits.
