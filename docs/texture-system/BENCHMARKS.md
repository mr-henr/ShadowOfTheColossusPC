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
