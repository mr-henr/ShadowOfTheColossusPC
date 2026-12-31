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
