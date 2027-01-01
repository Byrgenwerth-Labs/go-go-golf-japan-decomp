<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Go Go Golf. Japan, 2000. It went west two years later. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Magical Sports Go Go Golf (Japan)*<br>
*(PlayStation 2): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **Magical Sports Go Go Golf (Japan)**, PlayStation 2, SLPS-20037, August 2000.
The game came out in Europe two years later as Go Go Golf (SLES-51055).

**Progress:** all 1,448 functions of the game's own code compile to the original's bytes (643,996 bytes).
The disc shipped unoptimised and with its debug info, so types, names and source files are the originals.

NOTES.md says how the game differs from the European one, what its code revealed, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put your disc's `SLPS_200.37` in `orig/`. SHA-1: `aba412c4ac9f22902ddbc32eb6e123a62b543d12`
2. Get `ee-gcc2.9-991111-01` from [decompme/compilers](https://github.com/decompme/compilers), in a folder of that name
   under `~/ps2-compilers`. For another place, change `config/toolchain.json` or set `HH_COMPILERS`.
   They are Linux programs. On Windows the scripts run them through WSL, so the folder is in WSL, too.
3. Run `python tools/extract.py`, then `python tools/compare.py`.
4. Build the C tools with the host `gcc`: `make -C tools`, on Windows `wsl.exe -e make -C tools`. They go to `build/bin/`.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="commands"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Commands" width="100%">
</picture>

Run them from the top of the repository. On Windows, put `wsl.exe -e` in front of the C tools (those in `build/bin/`).

```
python tools/compare.py              the check: build what changed and compare every function; exit code 0 if all are the same
python tools/build.py --types        the size and layout of every type
python tools/show.py NAME            the original's lines, locals and instructions
build/bin/match NAME                 what differs, by statement. FILE.c gives one line for each function
build/bin/draft NAME                 a machine-made draft from the executable's code and debug info
build/bin/near NAME                  similar functions
build/bin/rules                      check src/ against the source rules
```

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->1,448 of 1,448 functions matched (100%), 643,996 of 643,996 bytes (100%).

<!-- whole:figures -->With the libraries that the program contains: 2,084 of 3,767 functions (55.32%), 740,952 of 1,235,256 bytes (59.98%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/go-go-golf-japan-decomp) shows these.

<!-- linked:figures -->Linked: 71 of 85 files, 518,708 of 643,996 bytes (80.55%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 643,996 of the 1,319,428 bytes of code in the executable (49%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 110 | 11,620 | part of every PS2 game |
| RenderWare, with the libpng and zlib in it | 1406 | 425,348 | Criterion's library |
| Without a name: the space between functions, and small pieces of the libraries |  | 7,208 |  |

The programs for the vector units, 76,848 bytes, are here: 15 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLPS_200.37 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: part of Sony's libraries, of the C library (newlib 1.8.2) and of GCC's own functions; and those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 803 functions 636 match (96,956 bytes), with everything they refer to; 167 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. Some files are still in several pieces, with a number at the end of the name (`graphdev_2.c`). The map doesn't count them; the figures with the libraries do. newlib and GCC's library are other people's work under their own licences: `named/newlib/COPYING.NEWLIB`, `named/newlib/COPYING.GCC` and the heads of the files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | Sony EE GCC 2.9 (`2.9-991111-01`), C, with three workarounds |
| Assembler | its own |
| Compiler flags | `-O0 -g -G8 -fno-common` |
| Assembler flags | `-g -G8` |
| Source encoding | UTF-8 here, converted to Shift-JIS for the compiler |

The game was built with a slightly older release, from between July and November 1999, that isn't available. 76 functions show it. Three settings in
`config/toolchain.json` make up for the difference: each build changes a temporary copy of the compiler and leaves yours alone. NOTES.md, "The compiler", has
the evidence, and `tools/cc.sh` the places.

This compiler keeps every jump, test and unreachable statement, so the comparison proves those, too. docs/idioms.md, "GCC 2.9", says which C gives which
instructions.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C, in the original's folders. `opening/` was a program of its own: the menus, the tournaments and the memory card. `kernelRW/` was next to the game's folder |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h`, `opening.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions the game calls, written by hand from their public interfaces, and the macros |
| `config/` | the compiler settings, and generated lists of every function, variable and symbol |
| `tools/` | the build, the comparison and the drafting tools, from the Hard Hitter projects. [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp) has their self-tests |
| `docs/idioms.md` | which C gives which instructions with these compilers |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Open</b></summary>

- The constants have their recorded names, but the bytes can't show whether a name is the right one at each place (NOTES.md, "Open").
- The game was never run for this project. What the comments say about screens, sounds and bugs comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- RenderWare, Sony's libraries and the C library are not part of the functions counted here; `named/` has what is written of them.

</details>
<details>
<summary><b>Related projects</b></summary>

Hard Hitter is a tennis series by the same studio. It shares modules, such as memory, sprites and textures, and most of these tools.

| Release | Repository |
|---|---|
| Hard Hitter, Japan (SLPS-20098), the closest one in time | [hard-hitter-japan-decomp](https://github.com/Byrgenwerth-Labs/hard-hitter-japan-decomp) |
| Hard Hitter Tennis, USA (SLUS-20568) | [hard-hitter-tennis-decomp](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp) |

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file from a disc is in this repository, and neither is a compiler. You need your own copy of the
game. This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
