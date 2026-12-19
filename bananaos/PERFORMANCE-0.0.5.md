# EasyPSP 0.0.5 performance notes for BananaOS

This document records measured results and rejected experiments for the Anbernic RG DS family. The [release notes](https://github.com/artmanul7/easypsp/releases/tag/v0.0.5) cover installation and settings. The [CSV](benchmarks-0.0.5.csv) contains the twelve timed samples from the final comparison. Earlier experiments below have different builds and must be kept separate.

## Final comparison on RG DS Plus

**Hardware and software.** RG DS Plus, 1 GB shared RAM, 1004960 KiB reported by Linux, no swap, two 1024×768 panels, BananaOS 0.8.1, kernel 7.2.7-banana, bundled Mali driver, Vulkan at 1×. CPU placement, priorities and frequencies were left to Linux. Displayed FPS is the presentation rate measured from DRM page flips. A flip can repeat content. Emulation speed is the rate of emulated PSP vertical blanks divided by 59.94 Hz. Full game speed does not guarantee 60 unique frames per second.

**Builds.** The installed stable 0.0.4 executable matched the published package. Short launch checks used both original distribution binaries. Timing runs used corresponding source builds with matching input and timing probes. Benchmark code and automated inputs are excluded from the release. The launcher samples process and system memory every 250 ms on a separate thread and logs a summary on exit.

| Arm | Code | Anisotropic filtering | Lens flare occlusion | Command buffering | Frame skipping |
|---|---|---|---|---|---|
| A | 0.0.4 | 16× | Auto | Up to 1 | Off |
| B | 0.0.5 | 16× | Auto | Up to 1 | Off |
| C | 0.0.5 | 2× | Low | Up to 2 | Smart enabled |

**Protocol.** Each scene used a private copy of the same starting state in A, B and C. Each arm ran a separate cache-building pass (5 s lead-in and 12 s), then a new process loaded its own matching game shader and SPIR-V caches. State and cache copies were checked with SHA-256. All timed runs reported successful shader loads. Allow 5 s after loading, then measure for 11 s. Orders were ABC for WipEout, BCA for God of War, CAB for driving and BAC for stationary GTA. There is one timed observation per cell. Small differences can be noise. The run order varies but cannot eliminate thermal or scene effects.

| Scene | Disc ID and revision | Input and view |
|---|---|---|
| wipe | UCES00001 1.01, WipEout Pure | Race, hold accelerator from 0.5 s into lead-in, companion |
| gow | UCES01473 1.01, God of War: Ghost of Sparta | Same gameplay state, no input, Dashboard |
| gta-street | ULUS10041 1.05, GTA: Liberty City Stories | Accelerate at measurement start, live map |
| gta-park | ULUS10041 1.05, GTA: Liberty City Stories | Second state, no input, map |

## How to read the data

- Compare **A to B** for the code changes at matching graphics settings. **B to C** combines graphics defaults and Smart. No final arm used standard Auto. A direct claim that Smart is faster than standard Auto would need another controlled comparison.
- In the driving scene the car covered 22.6 game units in A and 137.2 in both B and C. Input and wall time matched, but a slower game visits less of the route. The stationary scene is a useful control. The map is much cheaper when little changes.
- CSV fields `tag` and `seed` identify the timed and warm-up runs. `speed_pct` and `display_fps` use the clocks described above. `ge50_pct` counts presentation intervals ≥50 ms. Near 50 ms a small timing change can move an interval across the threshold. `ge3_refresh_pct` groups intervals over 41.667 ms as approximately three or more refreshes at 60 Hz. `p95_ms`, `max_ms` and `over100` describe tail latency and the number of gaps over 100 ms.
- `aux_ms_s` is wall time spent in second-screen calls on the game thread per second. It excludes parallel work. `cpu_pct` covers the process, with 100% equivalent to one core. `rss_mib` is peak resident process memory and `available_mib` the minimum observed system MemAvailable over the run. Neither represents total GPU allocation. `temp_c` is the maximum sampled temperature.
- `repeat` counts mixer repeats when input falls short. `audio_short` and `silence` are companion diagnostic counters. These measurements do not measure perceived audio quality. `vertex` and `fragment` are cached shader counts reported on load.

## Findings by subsystem

### Duo rendering and frame pacing

The final driving run spent **842.6 → 20.0 ms/s** in second-screen calls on the main thread (A → B). The change includes reducing unnecessary work and moving rendering off-thread. The worker still uses CPU. The [painter](../SDL/EasypspCompanionPainter.h) and [Duo runtime](../SDL/EasypspDuo.cpp) keep game-memory reads and display submission on the owning side. Dashboard stays synchronous.

A separate profiling build before the new worker measured the following **without frame skipping**, 1×, 2× filtering, Low occlusion, up to two buffered commands. These rows explain why work on the second screen was prioritized. They are not results for the final C profile.

| Scene | Second screen | Displayed FPS | Game speed | Main thread, ms CPU/frame |
|---|---|---:|---:|---:|
| WipEout | Off | 49.36 | 82.4% | 18.79 |
| WipEout | Dashboard | 48.14 | 80.4% | 18.96 |
| WipEout | Companion | 39.43 | 65.9% | 23.66 |
| GTA driving | Off | 30.04 | 100% | 21.71 |
| GTA driving | Map | 30.04 | 100% | 24.74 |

In a follow-up WipEout experiment, drawing to regular memory reduced glyph CPU cost per panel from 19.329 to 4.191 ms and total race panel painting from 25.729 to 8.215 ms. Over 140 row-by-row comparisons matched in that experiment. With the worker, WipEout reached 47.86–47.97 FPS versus 39.47 in its matched control. This is separate from the final cache-warmed run.

**Original RG DS** has 3 GB and two 640×480 panels. A separate BananaOS 0.8.0 test found missed display events. Rechecking the event while holding the lock brought gaps over 100 ms from 25 to zero across six GTA windows. The Plus memory policy does not automatically apply to this model. The complete A/B/C matrix has only been run on Plus.

### Smart Auto Frameskip

See [timing policy](../Core/HLE/EasypspSmartFrameskip.h), [display integration](../Core/HLE/sceDisplay.cpp) and [configuration](../Core/Config.cpp). Standard Auto responds directly to schedule lateness subject to PPSSPP's frame skip configuration. Smart adds sustained slowdown and recovery checks, a maximum of one consecutive skip, stable layout checks and a readback veto. The layout key uses stride, format, width and height. It cannot prove that all rendering commands or effects are identical.

Two consecutive ≥250 ms windows below 90% arm the controller. It only skips late frames. Four windows at ≥98% with ≤10% skipped per window disarm it. A blocking readback starts a 60-step cooldown. A sample over 120 ms clears the timing window and consecutive-window counters. Pause and speed-mode changes reset timing. Inspiration came from [Peel-3DS](https://github.com/xjchan/Peel-3DS), with different signals and safeguards for PPSSPP.

In an earlier 14 s **Smart off/on** comparison in God of War, speed rose from 91.12% to 99.72%, displayed FPS fell from 54.42 to 48.21, mixer repeats fell from 56 to 6 and intervals ≥50 ms increased from 0.13% to 1.33%. The game ran closer to normal speed with less continuous motion.

### Vulkan memory and shader cache

In a separate 12 s per arm driving test after a 5 s lead-in, every car covered 159.151 game units. A suitable heap on Plus used a 16 MiB block instead of 128 MiB for an 8 MiB request. The peak amount used by resources stayed near 91 MiB while the allocator's reservation fell from 241.57 to 129.57 MiB. The [VMA change](../ext/vma/vk_mem_alloc.h) is selected by the [launcher](runtime/run.py) for Plus. RSS savings and allocator reservations measure different things.

| View | Peak RSS before → after, MiB | Minimum available before → after, MiB | Gaps >58 ms before → after |
|---|---:|---:|---:|
| Off | 434.48 → 331.79 | 311.50 → 427.32 | 1 → 2 |
| Dashboard | 451.88 → 330.12 | 289.07 → 397.49 | 2 → 1 |
| Map | 451.62 → 340.04 | 292.57 → 381.88 | 17 → 18 |

Reverse-order repeats gave **446.85 → 331.84 MiB** with Dashboard and **453.12 → 339.91 MiB** with the map. This change targeted memory, with no consistent frame pacing improvement on its own.

In WipEout a first encounter with a Vulkan pipeline took about 192–212 ms inside the driver and caused 250–267 ms between presentations. Restoring the per-game pipeline cache reduced the observed gap at that point to 33 ms. The shared SPIR-V cache alone was insufficient. [Adaptive preloading](../Common/EasypspMemory.h) allows 64 shaders and 64 pipelines in the 288 to below 320 MiB available range. A simulated low-memory test cannot establish behavior for every real out-of-memory event. Exit code −9 by itself does not identify a memory failure.

### Experiments excluded from this release

| Experiment | Observation and decision |
|---|---|
| CPU affinity and lower worker priority | A four-role layout reached 48.86–49.07 FPS in one WipEout scene, with no consistent cross-game benefit. Pinning only the main thread or lowering worker priority did not justify global defaults. |
| Moving SAS audio or depth work onto the game thread | Gran Turismo main-thread time increased 8.46% without separate SAS. WipEout went 51.24 → 43.25 → 51.63 FPS when the depth worker was disabled and restored. Keep the two workers. |
| Fixed 32 MiB VMA blocks | A light GTA scene rose from roughly 312 to 323 MiB RSS. Prefer adaptive growth. |
| XXH3 texture transfer change | Estimated CPU savings settled at 0.05% with opposite signs across pairs. No reliable benefit. |
| Video color conversion | CPU time per presentation rose 2.12% in the follow-up. Keep the original conversion path. |
| Texture constants and vertex shader specialization | No consistent benefit from the texture change. One lighting variant produced different RGB values on 20 of 300 stationary frames. Pixel differences warrant investigation even when hard to see. |
| Flat geometry, skinned depth and palette paths | No stable general gain in Gran Turismo at 1×. Palette handling needs a test that actually exercises it. Related upstream work includes [#23413](https://github.com/hrydgard/ppsspp/pull/23413), [#23384](https://github.com/hrydgard/ppsspp/pull/23384) and [#23400](https://github.com/hrydgard/ppsspp/pull/23400). |
| Always-on rewind | Recording can interrupt presentation and compete with game memory. The shipping default is off, with a more compact history on Plus when enabled. |

The ATRAC3+ guard addresses empty input. A Phantasy Star Portable 2 Infinity cutscene processed 1,508 complete blocks without decoder errors in our test. The reported crash could not be reproduced, so its root cause remains open. The final short runs do not establish long-session stability, cold-cache performance or compatibility with every game.
