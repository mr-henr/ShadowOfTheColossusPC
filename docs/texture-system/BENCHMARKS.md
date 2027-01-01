# Benchmarks

## Baseline, 2026-12-31: upstream v1.2.46 without texture packs

- **PC:** Core i5-1135G7, Iris Xe (driver 32.0.101.7095), 16 GB of RAM, Windows 10, balanced power plan, on AC power.
- **Game:** USA disc, built with the official v1.2.46 kit, stored on a hard disk.
- **Method:** `tools/desktop_render_benchmark.py`, route `tools/benchmarks/usa-vulkan.json`, sequence ABBA, 15 s
  between runs, no warm-up run. Hidden window, 1x internal resolution (512x448), VSync off. The game is paced at 60 FPS.
- **Cells:** new frames per second / p99 frame time / longest frame, for both runs.

| Scene | OpenGL run 1 | OpenGL run 2 | Vulkan run 1 | Vulkan run 2 |
| --- | --- | --- | --- | --- |
| Opening bridge and shrine arrival | 59.4 / 16.7 / 67 ms | 60.0 / 16.7 / 17 ms | 60.0 / 19.1 / 20 ms | 60.0 / 19.2 / 22 ms |
| Indoor corridor and stairs | 60.0 / 16.7 / 33 ms | 59.7 / 16.9 / 48 ms | 59.3 / 21.5 / 66 ms | 57.3 / 20.4 / 31 ms |
| Shrine, idle | 59.8 / 16.7 / 33 ms | 59.9 / 16.7 / 37 ms | 60.0 / 19.0 / 21 ms | 60.0 / 19.3 / 21 ms |
| Shrine, walking | 60.0 / 16.7 / 17 ms | 60.0 / 16.7 / 17 ms | 60.0 / 19.0 / 21 ms | 60.0 / 19.1 / 19 ms |

No run had a gap over 100 ms. Sampled every 5 s over each whole run:

| Metric | OpenGL | Vulkan |
| --- | --- | --- |
| Peak working set | 585 to 587 MB | 468 to 481 MB |
| Peak shared GPU memory | 372 to 383 MB | 312 to 314 MB |
| GPU 3D use, median / peak | 26% / 57% | 49% / 74% |

First preparation of the game from the disc: 26 min 32 s, with other work running on the PC.

### Not measured

- Internal resolutions above 1x. The 60 FPS pacing hides how much headroom is left.
- The current replacement system with a `texture-map.json`, load times, outdoor areas and colossi.

## Proof of concept, 2026-12-31: complete Sad Origami pack, synchronous loading

Same PC and route, OpenGL, 1x, hidden window, one run each. Pauses count every gap between two new pictures from start to
exit, loading screens included, so they are not comparable with the table above. The game read the pack from a hard disk.

| Run | Pauses over 50 / 100 / 500 ms | Longest | Peak working set |
| --- | --- | --- | --- |
| Official v1.2.46, no pack | 36 / 2 / 0 | 267 ms | 592 MB |
| This branch, no pack | 20 / 2 / 0 | 267 ms | 588 MB |
| This branch, no pack, key log on | 35 / 2 / 0 | 283 ms | 588 MB |
| This branch, complete pack, key log on | 66 / 17 / 6 | 3,894 ms | 2,860 MB |

The first two runs stopped at vblank 7600 and the last two at 9000. The runs at 3x shared the PC with PCSX2, so their
times are not reported. The cost of the pack at higher resolutions is not measured.

## Background loading, 2026-12-31: complete Sad Origami pack

Same PC, route and method as the proof of concept above, up to vblank 9000, one run each. "Before" is the proof of
concept, measured again on the same day, probably with the files still in the system's cache: its first run had shown
3,894 ms. The first 20 vblanks, when the game starts, are left out: every run on OpenGL pauses there for up to 300 ms.

| Run | New frames per second | p99 | Pauses over 50 / 100 / 500 ms | Longest | Peak working set |
| --- | --- | --- | --- | --- | --- |
| OpenGL, no pack, before | 59.5 | 16.8 ms | 9 / 2 / 0 | 233 ms | 585 MB |
| OpenGL, no pack, now | 59.9 | 16.8 ms | 1 / 0 / 0 | 83 ms | 585 MB |
| OpenGL, pack, before | 57.6 | 33.3 ms | 20 / 12 / 1 | 1,464 ms | 2,854 MB |
| OpenGL, pack, now | 59.9 | 16.7 ms | 2 / 0 / 0 | 50 ms | 1,198 MB |
| Vulkan, no pack, now | 57.6 | 26.3 ms | 1 / 0 / 0 | 56 ms | 475 MB |
| Vulkan, pack, now | 57.1 | 27.2 ms | 2 / 0 / 0 | 56 ms | 1,063 MB |
| OpenGL 3x, no pack, now, to vblank 4500 | 54.6 | 34.9 ms | 9 / 0 / 0 | 93 ms | 673 MB |
| OpenGL 3x, pack, now, to vblank 4500 | 53.6 | 35.7 ms | 4 / 0 / 0 | 83 ms | 1,195 MB |

- With the pack on OpenGL, textures held 570 MB at most, under a limit of 1,004 MB. By their sizes, the 163 pack textures
  take 550 MB together, and would take 2,085 MB as RGBA8.
- The game thread spent at most 0.01 ms (OpenGL) and 10.5 ms (Vulkan) handing over one texture.
- The longest wait between a texture's first use and its pack version was 3.2 s on OpenGL and 0.8 s on Vulkan.
- A run disturbed by a compilation in another task was discarded and repeated.

## Maximum texture size and disk cache, 2026-12-31: complete Sad Origami pack

Same PC, route and method as above (OpenGL, 1x, VSync off, to vblank 9000), one run each. The first 20 vblanks are left
out of the frame figures. "Wait" is the time between a texture's first use and its pack version, mean and longest.
"Empty" starts without a disk cache and "filled" is the next run with the same size.

| Maximum size | FPS / 1% low | p99 | Longest frame | Textures, peak | Peak working set | Wait, cache empty | Wait, cache filled |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Pack off | 59.7 / 39.5 | 16.8 ms | 83 ms | | 583 MB | | |
| Original size | 59.5 / 33.9 | 17.1 ms | 67 ms | 62 MB | 549 MB | 54 / 165 ms | not run |
| 512 | 59.8 / 47.1 | 16.8 ms | 67 ms | 126 MB | 638 MB | 135 / 433 ms | 26 / 93 ms |
| 1K | 59.8 / 46.6 | 16.8 ms | 50 ms | 310 MB | 866 MB | 177 / 483 ms | 42 / 191 ms |
| 2K | 59.9 / 48.2 | 16.8 ms | 67 ms | 490 MB | 1,087 MB | 330 / 951 ms | 114 / 555 ms |
| 4K | 59.9 / 49.3 | 16.7 ms | 67 ms | 666 MB | 1,293 MB | 420 / 1,232 ms | 168 / 775 ms |
| Pack's own size | 59.9 / 49.7 | 16.8 ms | 50 ms | 666 MB | 1,292 MB | 427 / 1,183 ms | 162 / 757 ms |

- The frame figures are those of the filled cache where there are two runs. At 1x the size changes memory and waiting, not
  the frame rate: the differences between the rows are within one run's noise, and the 60 FPS pacing hides the headroom.
- This pack has nothing above 4K on this route, so the last two rows do the same work.
- The disk cache cuts the mean wait to between a fifth and two fifths. The pack was read by the runs before, so part of it
  was already in Windows' own cache in every row: after turning the PC on, both columns are longer. Not measured.
- The cache took 52 MB at 512, 163 MB at 1K and 195 MB at 2K and above, for the textures of this route.

## Graphics presets, 2026-12-31: complete Sad Origami pack, Automatic texture size

Same PC, route and method, OpenGL, one run each. GPU use and memory are Windows' counters for the game's process, read
every 2 s. The wait is the longest between a texture's first use and its pack version; Medium found 1K images in the
disk cache, the others did not.

| Preset | Resolution, textures | FPS / 1% low | p99 | Longest frame | GPU, mean / p95 | GPU memory | Peak working set | Wait |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Low | 0.5x, 512 | 59.8 / 42.9 | 16.7 ms | 67 ms | 21% / 38% | 384 MB | 631 MB | 0.5 s |
| Original | 1x, 1K | 59.6 / 36.4 | 16.8 ms | 67 ms | 30% / 54% | 626 MB | 860 MB | 0.8 s |
| Medium | 1.5x, 1K | 59.9 / 52.4 | 16.8 ms | 67 ms | 44% / 70% | 657 MB | 891 MB | 0.2 s |
| High | 2.5x, 2K | 57.3 / 26.1 | 33.4 ms | 84 ms | 70% / 84% | 969 MB | 1,210 MB | 1.3 s |
| Ultra | 4x, 4K | 36.1 / 14.6 | 63.0 ms | 91 ms | 89% / 97% | 1,370 MB | 1,606 MB | 4.9 s |

**Effects stay out of the presets.** Without shadows, Medium went from 44% to 42% of GPU use and High from 70% to 69%
(57.3 to 58.0 FPS). Low without shadows, reflections, refraction and bloom went from 21% to 19%. That is too little for
what the picture loses, and this route has no colossus: each effect keeps its own switch in F1 > Graphics effects.

On this PC, Medium holds 60 FPS with room to spare, High is close to the limit and Ultra is not playable at full speed.
