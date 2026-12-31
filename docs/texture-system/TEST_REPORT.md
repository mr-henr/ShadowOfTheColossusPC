# Test report

## Baseline, 2026-12-31: upstream v1.2.46 on Windows

| Check | Result |
| --- | --- |
| Prepare the USA disc with the official kit | Passed, 26 min 32 s. The disc image kept its size and date |
| Build the runtime and launcher from source (MSYS2 UCRT64, GCC 16.2.0) | Passed, with the workaround in `KNOWN_ISSUES.md` |
| Seven native Windows tests from the CI workflow, and `ps2_recomp --help` | Passed |
| Source-built runtime libraries against the official kit | The four libraries are byte-identical |
| Game relinked with the source-built runtime | Four bytes differ from the official build, at two offsets; not decoded, consistent with a link timestamp |
| Scripted route from New Game to walking in the shrine | Completed four times with the official build and once with an earlier relink that lacked two linker flags |

Not run: Python and packaging tests, the graphical launcher, the PAL edition, colossi and any visual comparison.
The game ran in a hidden window, so nothing was checked by eye.
