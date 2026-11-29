# Copperlist

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. The chipset is measured
> rather than asserted: an offline harness drives the real plugin class, reads the
> emulated chip's own memory and picture, then checks the rendered output headlessly
> at two rasters. Every number, from the copper's four-pixel grid to the blitter's
> lines against Bresenham, is under [Status](#status). On macOS, **Resolume
> has only checked its presets**: in Arena 7.29 all six are listed and each
> recalls exactly through Arena's REST API, and each was drawn there as a
> still, never watched moving. On Windows, a build of v0.1.0 loads, registers
> and renders in Resolume Arena 7.27.1 with every control as declared, on
> software rendering; v0.1.1 on Windows: this release's build passed the same gate (Arena 7.27.1, software rendering): all 30 controls as declared and drawing, 8 shown moving the picture, and all 6 presets listed and recalled exactly; the other 23 controls were inconclusive there, because the scroller and stars move the picture on their own more than the gate's threshold. Check it in your own
> rig before you trust it with a show.

An Amiga cracktro as an FFGL **source** for [Resolume](https://resolume.com)
Arena and Avenue. It's written against an emulation of the chips that made
cracktros look the way they did, so the copper bars, the scroller and the cube
come out the way the hardware allowed and not a pixel prettier.

The [project page](https://stoatworks-labs.com/software/copperlist/) has the downloads, the [user guide](https://stoatworks-labs.com/software/copperlist/guide/) and the video.

![Copper bars, a sine scroller, a wireframe cube, bobs and a starfield](docs/hero.png)

<sub>The defaults, 212 host frames in, at 1280×720 with Integer scaling (×2,
letterboxed; the copper bars run on into the border, as they did on a
monitor). Rendered by `cptest`, the offline harness, rather than captured from
Resolume.</sub>

**[Try it in your browser](https://copperlist-demo.stoatworks-labs.com)**: a
JavaScript port of the chip emulation and the cracktro, put on screen by the
plugin's own shader in WebGL2, with every control and a working Text field.
`tools/verify.sh` compares the port byte for byte with the plugin on 500 fixed
frames, but it's still a port rather than the plugin, so have a read of
[what the page says it doesn't reproduce](https://copperlist-demo.stoatworks-labs.com).

<!-- downloads:start -->

## Download

**[v0.1.1](https://github.com/stoatworks-labs/copperlist/releases/tag/v0.1.1)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`copperlist-0.1.1-macos-universal.dmg`](https://github.com/stoatworks-labs/copperlist/releases/download/v0.1.1/copperlist-0.1.1-macos-universal.dmg) | 289 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`copperlist-macos-universal.zip`](https://github.com/stoatworks-labs/copperlist/releases/latest/download/copperlist-macos-universal.zip) | 243 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`copperlist-0.1.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/copperlist/releases/download/v0.1.1/copperlist-0.1.1-windows-x86_64-setup.exe) | 276 KB |
| x64 · .zip archive | [`copperlist-windows-x86_64.zip`](https://github.com/stoatworks-labs/copperlist/releases/latest/download/copperlist-windows-x86_64.zip) | 151 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/copperlist/releases](https://github.com/stoatworks-labs/copperlist/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## Copper bars are register writes

A cracktro looks the way it does because of the chip that drew it. The Amiga's
**copper** is a tiny co-processor that waits for the video beam to reach a
screen position and then writes a value into a hardware register, usually a
colour register. **A copper bar is just colour-register writes at the start of
scanlines.** So:

- **A bar is always horizontal, one line tall per colour step**, because a
  write lasts until the next one, and the next one is on the next line.
- **Two bars that cross can't blend.** A register holds one value, and the
  later write in the copper list is what ends up on screen.
- **A colour change in the middle of a line lands on the copper's own grid**:
  a WAIT resolves four low-resolution pixels, and each MOVE costs eight.

So Copperlist doesn't draw a cracktro. It **emulates the part of the chipset
that makes one** (chip RAM, the copper reading real instruction words out of
it, 32 twelve-bit colour registers, five bitplanes, eight 16-pixel sprites and
the blitter), and the demo is C++ that builds a copper list and issues blits
every field, the way the original coders' code did. Every constraint lives in
the emulated machine, so the look can't cheat.

**What falls out of that**, without anyone adding it on:

- **4,096 colours**, and not one more: every channel on screen is a multiple
  of 17, because a gun has four bits.
- **The starfield is three sprites**, one per layer, re-positioned by the copper
  on every line that has a star (sprite multiplexing), and moving whole pixels
  per field.
- **The scroller moves by whole pixels**, because it's blitted into a bitplane
  at an integer offset, and its wave is whole lines, because each column is a
  separate blit.
- **The cube is the blitter's line mode**, Bresenham with the manual's octant
  table; filled, it's one dot a row, exclusive-or, and an area fill.
- **Fewer bitplanes means fewer colours and fewer scenes**: at three planes the
  cube's plane doesn't get fetched at all.
- **Colour cycling is three registers rotated.** The cheapest effect of all.
- **Fields, not frames.** The emulation runs at 50 Hz (PAL) or 60 Hz (NTSC)
  from the host clock; a 60 fps composition repeats fields and never
  interpolates one.

[![Copperlist — an Amiga cracktro, emulated chip by chip, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=uf_rALgbo2w)

*[Watch it](https://www.youtube.com/watch?v=uf_rALgbo2w) (62 seconds): copper bars as register writes that can't blend, Bar Wave's WAITs landing on the four-pixel grid, the blitter's line-mode cube wireframe and filled, bobs on four paths, the sine scroller and its colour cycling, bitplanes taken away until the chip stops fetching them, and the Border running the copper's colours into the letterbox. It's all the plugin's own output. An FFGL plugin doesn't have a window to film,
so the footage comes from this repo's offline harness
(`cptest --pipe`, driven by a cue sheet) rather than off a screen, and
there's no input clip, since it's a source.*

## The controls

**Text:** Text (the scroller's message; empty turns it off), Scroll Speed
(0–8 pixels a field), Wave Height (0–48 lines), Wave Length (40–640 columns a
cycle), Colour Cycle (off to a step every other field).

**Bars:** Bar Count (0–8), Bar Height (4–48 lines), Bar Speed, Bar Wave (0 puts
every write in horizontal blank so bars run the full width; above 0 each bar
starts at a WAIT that swings on the copper's grid), Bar Palette (Rainbow,
Fire, Ice, Mono).

**Stars:** Star Count (0–64 a layer), Star Speed (1–4 pixels a field for the
slowest layer), Layers (1–3).

**Cube:** Cube On, Cube Size, Spin X, Spin Y (0.5 is still), Filled.

**Bobs:** Bob Count (0–16), Bob Path (Lissajous, Circle, Wave, Figure Eight).

**Machine:** Standard (PAL 320×256 at 50 Hz, NTSC 320×200 at 60 Hz),
Bitplanes (1–5), Scaling (Integer: whole multiples, letterboxed; Fit: the
largest scale, nearest; Fit Smooth: bilinear), Pixel Aspect (Non-square,
**1.0397** for PAL and **0.8571** for NTSC, derived from the colour clock, or
Square; Integer ignores it), Background (Border: the colour the beam left, as
a monitor shows it; Black; Transparent).

**About:** the project's links.

Every scene can be switched off with the control that already says how many
there are: an empty Text, Bar Count 0, Star Count 0, Bob Count 0, Colour Cycle
0, Cube On off.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the
source's panel) has six for SW Copperlist. Copperlist has no Preset control of
its own, so all six live only in that menu:

- **Rainbow Bars**: eight tall Rainbow bars across the full width and a gently
  waving scroller, with no stars, cube or bobs.
- **Fire Wave**: six Fire bars swinging on the copper's grid under a deep, fast
  sine scroller, with two layers of stars.
- **Ice Cube**: a big filled cube spinning over four Ice bars and a dense
  three-layer starfield.
- **Starfield**: 64 fast stars a layer, twelve bobs on a circle, a flat fast
  scroller and two thin Mono bars.
- **Bob Chain**: sixteen bobs on a figure eight round a small wireframe cube,
  over five waving Rainbow bars and the stars.
- **One Plane**: one bitplane, so only a one-colour scroller is left over three
  Mono bars and a single layer of stars.

There's nothing to install: the first time Arena or Avenue loads the source, it
writes them into `Documents/Resolume Arena/Presets/Sources/SW Copperlist/`
(Avenue's own folder in Avenue) before Resolume reads that folder. Loaded
anywhere but Resolume, it writes nothing. They set all twenty look controls,
and leave the Text, Standard, Scaling, Pixel Aspect and Background alone: your
message, and how the screen sits in your composition. Copperlist only replaces
a preset it wrote and you haven't changed: edit one and yours stays, delete one
and it stays gone. Delete the `SW Copperlist` folder to get all six back, or
set `STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

## Build

    git submodule update --init --recursive
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

The macOS build is universal (arm64 + x86_64) by default; add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster dev build. Windows needs GLEW
from vcpkg (`vcpkg.json`). The bundle goes in Resolume's **Extra Effects**
folder; `cmake --install build` puts it in `~/Documents/Resolume Arena/Extra
Effects` (untested: this repo's own workflow never runs it).

## Building and testing

The harness renders the real plugin class headlessly and reads the emulated
chip's memory and picture directly.

    ./build/cptest --out /tmp/frame.png     a frame, through the plugin
    ./build/cptest --list                   every parameter, kind and default
    ./build/cptest --copper                 the grid, the MOVE cost, the later write wins
    ./build/cptest --line                   the blitter's lines against Bresenham
    ./build/cptest --bitplanes              n planes, never an index at or above 2^n
    ./build/cptest --fields                 floor(t x 50), from Resolume's clock
    ./build/cptest --replay                 run vs jump, byte for byte
    ./build/cptest --palette                every channel a multiple of 17
    ./build/cptest --scroll                 whole-pixel scrolling, by exact match
    ./build/cptest --scaling                the output IS the chip's picture
    ./build/cptest --repeats                three draws at one host time are the one draw
    ./build/cptest --clock                  the clock's unit voted from Resolume-like draws
    ./build/cptest --glstate                the host's GL state comes back as handed over
    ./build/cptest --diag                   quick constructor, log folder without a shell (alone)
    ./build/cptest --bench                  ms per field, and per frame at 720p-4K
    ./build/cptest --pipe --script cues.txt raw RGBA frames out (filming, not a check)
    python3 tools/sweep.py                  no control is silently dead
    tools/verify.sh                         all of it, on a fresh universal build

The chip's claims are measured in chip RAM and in the chip's own picture, with
no rasteriser involved. The output checks run at **1280×720 and 320×180**, and
every assertion is exact (a texel for a pixel, a whole-pixel shift, a byte
comparison), with every tolerance that isn't zero derived and written down.
Every check but `--diag` carries a **negative control**: the model nudged one
way, and the check required to fail on it. `--diag`'s proof is the run against
v0.1.0's code, which failed it. [AGENTS.md](AGENTS.md) lists every number and
where it comes from.

The presets in Resolume's menu are written down by hand in
`presets/arena.json`. `arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under
`presets/arena/`, which is committed and compiled into the plugin, and
`tools/verify.sh` checks the XML is still what the JSON says.

## Status

**v0.1.1, and still early days.** v0.1.1 adds the presets above, and:

- Copperlist now writes its log even when your user folder's name has an
  apostrophe in it, and loading it no longer holds up Resolume for several
  milliseconds.
- It hands Resolume's drawing settings back exactly as it found them, so it
  can't upset whatever Resolume draws next.
- It locks onto Resolume's clock even when the clip is also being drawn for a
  preview. Before, it could run on its own clock, show different moments in
  the preview and the output, and jump when it finally locked on.

Verified by measurement on an Apple M4 Max, macOS 26.4.1, 2026-09-23, for
v0.1.0, with the rows marked v0.1.1 added for this release:

| Check | Result |
| --- | --- |
| Copper grid and cost | 8,544 bar lines over three set-ups (PAL full width, PAL and NTSC with Bar Wave): **every colour change at x + $81 ≡ 0 (mod 4)**, **none closer than 8 px**, and **1,177 pairs exactly 8 px apart**, so the bound is reached and held |
| Later write wins | **5,982 crossing lines**: each ends on the last COLOR00 its list wrote, colours appear in list order, and **no pixel is a colour no MOVE wrote** — never a blend |
| Blitter lines | **576 lines** (96 through every octant including the ties, 480 cube edges over 40 fields): **0 pixels differ** from the closed-form Bresenham, 21,084 lit |
| Bitplanes | 1–5 planes: the highest index is always below 2ⁿ, and plane n is always in use |
| Fields | `floor(t × 50)` (60 NTSC) in exact integers for **18 × 600 frames** — 60, 30 and 24 fps, from frame 0, from Resolume's measured ~499 million ms and from 10¹⁰ ms — every frame running exactly the fields that elapsed |
| Frames share fields | at both rasters, frames on the same field are **byte-identical** and frames on different fields are not |
| Replay | 400 frames run vs a jump, and 240 frames at Resolume's epoch vs a jump: output and chip picture **byte-identical** at both rasters; a resize mid-run lands on a fresh render |
| Palette | every channel of **17.6 million output pixels** a multiple of 17, Integer and Fit, both rasters, 55 colours in use |
| Scroll | between consecutive fields **exactly one** whole-pixel shift reproduces the picture (−3 at Scroll Speed 3; −6 at ×2); with the wave on, **222 of 222** columns are the flat column moved by whole lines |
| Scaling | Integer output is the chip's picture **bit for bit** under all three Backgrounds at both rasters; Fit is **texel for texel**; the PAL rectangle measures **936 × 720** against 935.68 × 720 |
| Repeat draws (v0.1.1) | 90 frames at 60 fps on Arena's millisecond clock, drawn once and then three times each at the same host time: all **270** draws **byte-identical** to their frame, and **75** fields run against 75 |
| Clock unit (v0.1.1) | a 60 fps host for 120 instants, the unit voted as a host votes it, with Resolume's repeat draws late in the frame (milliseconds and seconds), in a burst and held: all four cases **decide at instant 4**, and **0** draws off the host's field. v0.1.0 never decided in the late-repeat cases and showed preview and output on different fields in 80 of 120 instants |
| GL state (v0.1.1) | nine host frames drawn twice each, the Standard changed at frame 6, under a host's own state: **0** things not put back, **0** pictures wrong, **0** GL errors at both rasters. v0.1.0: 144 things not put back per raster, 18 of 18 pictures wrong, 9 GL errors |
| Log (v0.1.1) | with a quote, double quotes and a dollar in the log folder's path, the folder is made and written in **0.9–1.25 ms** (bound 3 ms). v0.1.0 never made it |
| Negative controls | a one-clock MOVE, an odd copper wake-up, a line decision term off by 2, a display ignoring BPLCON0, a float clock, a bare floor, a scroller that keeps its own position, 8-bit gradients and Fit Smooth are **each rejected**; from v0.1.1 so are a repeat draw that runs its field again, a clock vote that reads only the wall time since the last call, and a draw that sets up its own GL state but doesn't put the host's back |
| Arena presets (v0.1.1) | the preset XML compiled into the plugin is exactly what `presets/arena.json` says |
| Mutation test | one character of the shipped GLSL (`+ 1` → `+ 0` in the texel fetch) fails **`--scaling` (8 assertions) and `--scroll` (2)** |
| No dead controls | all **24** sweepable parameters change the picture, at 480×270 and at 320×180 |
| macOS binary | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs |
| Host metadata | `oxbow selftest` instantiates it and sees pixels; `oxbow probe` reads **SW Copperlist / CP01 / source / inputs 0..0** |
| Render cost | about **0.86 ms a field** on the CPU for the emulation, whatever the output size, plus about 0.03–0.13 ms to upload and draw: **0.89 ms/frame at 720p, 0.89 at 1080p, 0.99 at 4K** when every frame is a new field (5.3–5.9% of a 60 fps frame; fastest of five passes, with other builds loading this machine) |

Run `tools/verify.sh` before you believe any of it.

**Windows, in Resolume Arena 7.27.1** (win-lab, Mesa llvmpipe, no GPU, 2026-09-24):
a CI build of v0.1.0 loads from Extra Effects, registers as `SW Copperlist` / `CP01` /
source, all 30 host controls match the declaration in name, order, type, range and
default, it renders, and Arena's log stays clean: 9 of 9 of the fleet gate's checks.
23 controls read inconclusive rather than live. A source that never stands still (PAL
fields, the scroller, the bars, the stars) lifts the gate's noise floor above what
one control changes, which is a blind spot in the gate for a moving source rather
than a fault in the plugin; the sweep above shows every sweepable control live on
macOS. Software rendering says nothing about a GPU or about speed. v0.1.1 on
Windows: this release's build passed the same gate (Arena 7.27.1, software rendering): all 30 controls as declared and drawing, 8 shown moving the picture, and all 6 presets listed and recalled exactly; the other 23 controls were inconclusive there, because the scroller and stars move the picture on their own more than the gate's threshold.

**macOS, in Resolume Arena 7.29**: v0.1.1 loads, and every one of the six presets
is listed under SW Copperlist and recalls exactly the values `presets/arena.json`
asks for, read back through Arena's REST API. Each was drawn there as a still; none
was watched moving.

**Not done.** On macOS, **Resolume has only checked the presets**, so the host
clock's unit, the text parameter's editing and the look at a real composition
size are all inherited assumptions. Every number above is this Mac's. CI runs the
suites and the sweep on GitHub's GPU-less macOS runner, on Apple's software renderer,
and the plugin has rendered on **llvmpipe** in Arena, but only the gate's checks were
made there; no second GPU has run any of it.
The emulation leaves out what doesn't show: the 68000, audio, interrupts, and **DMA
slot contention**. With five bitplanes the manual's bitplane fetches take odd memory
slots during the display, which on a real machine would delay copper instructions
executing inside the window; here they're never delayed. There's **no OpenFX port**,
which 0.1.0 doesn't need. The browser demo is linked at the top.

The [user guide](docs/USER-GUIDE.md) covers every control, what it does and why.

[AGENTS.md](AGENTS.md) has the manual's facts with their sections, where the
manual is ambiguous, the traps, and what's assumed rather than measured.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
