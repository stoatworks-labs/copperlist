# copperlist — orientation for another LLM (or a newcomer)

**What it is:** an FFGL 2.1 **source** for Resolume Arena/Avenue that plays an
Amiga cracktro — copper bars, a sine scroller, a three-layer starfield, a
spinning cube, a chain of bobs, colour cycling — by **emulating the chips that
drew them** and writing the demo against that emulation. C++17 + GLSL 4.10,
CMake, universal macOS `.bundle` and a Windows `.dll`. MIT. Public at
`github.com/stoatworks-labs/copperlist`, released as v0.1.0 on 2026-09-24. v0.1.1
locks the clock's unit vote under Resolume's repeat draws, hands the host's GL
state back as found, makes the log folder without a shell, and carries six
Arena-native presets. It has been in front of Resolume on Windows, on software
rendering (v0.1.0; v0.1.1 on Windows: this release's build passed the same gate (Arena 7.27.1, software rendering): all 30 controls as declared and drawing, 8 shown moving the picture, and all 6 presets listed and recalled exactly; the other 23 controls were inconclusive there, because the scroller and stars move the picture on their own more than the gate's threshold), and on macOS only for a
check of those presets in Arena 7.29 (see "Assumed, or not yet done").

`CLAUDE.md` is the command reference. This file is the *why*: the idea, the
manual's facts and where each came from, every number in the harness, the
traps this build actually hit, what is verified and what is assumed, and the
decisions taken without asking.

The build was resumed from a work-in-progress commit (43cf320) that held only
the scaffolding — `Clock.*`, `Diag.*`, the About headers, `release-lib.sh` and
the FFGL submodule, pinned at `b1afaf9` like the rest of the fleet. Everything
else was written in the session that followed.

---

## The one idea

**A copper bar is nothing but colour-register writes at the start of
scanlines.** The Amiga's copper waits for the beam to reach a position and
writes a register. So a bar is horizontal and one line tall per colour step;
two bars that cross cannot blend, because a register holds one value and the
later write is what the beam shows; and a colour change in the middle of a line
can only land on the copper's own coarse horizontal grid.

So the plugin does not draw a cracktro. `chip/Chipset` emulates the parts of
the machine whose constraints are visible — chip RAM, the copper reading real
two-word instructions out of it, 32 twelve-bit colour registers, five
low-resolution bitplanes, eight sprites, the blitter — and `demo/Demo` is the
cracktro, written against it the way a vertical-blank routine was: clear the
planes, blit, build a copper list, let the beam run. Every pixel on screen is a
bit the blitter set or a colour the copper wrote at a beam position. The look
cannot cheat, because nothing in the demo can reach a pixel any other way.

The GPU's job is the last step only: put the chip's 322×258 picture (the
playfield plus a one-texel ring of border colour) on the output, at a whole
multiple, a fitted scale, or a smooth one.

---

## The manual, fact by fact

Every number the emulation enforces, from the *Amiga Hardware Reference
Manual*, 3rd edition (Amiga Developer CD 2.1 text). Where the manual and the
emulation disagree, the manual wins; none do, except as listed under the
ambiguities.

| Fact | The number | Where |
| --- | --- | --- |
| Copper instruction format | two words; MOVE: IR1 bit 0 = 0, bits 8–1 register; WAIT: IR1 bits 15–8 VP, 7–1 HP, bit 0 = 1; IR2 bit 0 = 0 WAIT / 1 SKIP, bits 14–8 VE, 7–1 HE, bit 15 BFD | ch. 2, "The MOVE Instruction", "The WAIT Instruction" |
| WAIT horizontal granularity | HP $0–$E2, "the least significant bit is not used in the comparison … 113 positions … corresponds to 4 pixels in low resolution" | ch. 2, "Horizontal Beam Position" |
| MOVE cost | two memory cycles, odd cycles only, so **four memory cycle times** per instruction; WAIT three cycles, **six** times, one of them the wake-up | ch. 2, "What is a Copper Instruction?" |
| One memory cycle | one colour clock: 227.5 cycles of 280 ns per line | ch. 6, "Blitter Operations and System DMA" |
| So: two colour changes on a line | no closer than one MOVE: 4 colour clocks = **8 low-res pixels** | derived from the two rows above; a colour clock is two low-res pixels |
| Vertical position | VP is 8 bits; 262 lines NTSC, 312 PAL; wait for line 255 first to reach the lines past it | ch. 2, "Vertical Beam Position" |
| Colour clock | 3,579,545 Hz NTSC, 3,546,895 Hz PAL | ch. 2, "Vertical Beam Position" |
| End of list | `$FFFF,$FFFE` — "this event will never occur" | ch. 2, "The WAIT Instruction" |
| Registers the copper may write | $20 and above; never below $10; $10–$1F only with the danger bit | ch. 2, "The MOVE Instruction" |
| Playfield size | 320 wide low-res; 200 lines NTSC, 256 PAL, non-interlaced | ch. 3, "Height and Width of the Playfield" |
| Display window start | DIWSTRT `$2C81`: VSTART $2C, HSTART $81 | ch. 3, "Setting Display Window Starting Position" |
| Bitplane count | BPLCON0 bits 14–12, BPU; 1–5 planes in single-playfield low-res | ch. 3, "Selecting the Number of Bitplanes", Table 3-5 |
| Colour register | 12 bits, `X X X X R3 R2 R1 R0 G3 G2 G1 G0 B3 B2 B1 B0`; 32 registers from $180 | Appendix A, COLORxx |
| Colour selection | index = planes 5..1 as bits, straight into the 32 registers; register 0 is the background | ch. 3, "Color Selection in Low Resolution Mode", Table 3-17 |
| Sprite width | **16 pixels**, low-res, any height | ch. 4, "Size of Sprites" |
| Sprite colours | **3 colours + transparent**; sprites 0–7 in pairs use registers 16–31, the first of each four ignored | ch. 4, "Sprite Color", Figure 4-6 |
| Sprite position | SPRxPOS bits 7–0 SH8–SH1, SPRxCTL bit 0 SH0 | Appendix A, SPRxPOS/SPRxCTL |
| Manual mode | writing SPRxDATA arms, writing SPRxCTL disarms; the data shows on every line at the H position | ch. 4, "Manual Mode"; Appendix A, SPRxDATA |
| Sprite priority | lower number in front | ch. 4, "Sprite Priority" |
| Playfield vs sprites | BPLCON2 PF2P (bits 5–3) places a single playfield among the sprite pairs | ch. 7, "Setting the Priority Control Register", Tables 7-1/7-2 |
| Blitter area mode | BLTCON0/1 layout; masks ANDed before the shift; zeros shifted into the first word only; descending subtracts modulos and shifts left | ch. 6, "Shifts and Masks", "Descending Mode"; Appendix A, BLTCON0/1 |
| Minterms | LF bit n is the output for A·4 + B·2 + C | ch. 6, "Designing the LF Control Byte with Minterms" |
| Area fill | right to left, descending only, each 1 flips the state from FCI; inclusive keeps the lines, exclusive keeps only the right-hand ones | ch. 6, "Area Fill Mode" |
| Line mode | APT = 4dy − 2dx, AMOD = 4(dy − dx), BMOD = 4dy, ADAT $8000, height dx + 1, width 2, SIGN if APT < 0 | ch. 6, "Line Mode", "Register Summary for Line Mode" |
| Octant bits | SUD/SUL/AUL table, e.g. octant 0 = 1 1 0 | ch. 6, Table 6-3; Appendix A, BLTCON1 line mode |

## The manual, and where it is ambiguous

- **"BLTCON0 bits 15-12 = x1 modulo 15."** The register summary says modulo
  15. The field is four bits and holds the bit within the word, which is x1
  modulo **16**; modulo 15 agrees with it only for x1 below 15 and puts the
  start bit wrong for nearly every line to the right of that. This is a typo in
  the manual, and the emulation uses x1 & 15.
- **The line-mode inner loop is not given.** The manual gives the set-up and
  the octant table, not the step rule. The emulation reads it as Bresenham:
  the minor axis steps when the sign bit is clear (the decision term ≥ 0), so
  **ties step the minor axis**, and the term grows by BMOD or AMOD. That is
  consistent with every register value the manual prescribes, and it is the
  rule `--line` states and tests; it is still a reading.
- **Where x = 0 is on the beam.** DIWSTRT's HSTART is $81 low-res pixels
  (ch. 3), which puts x = 0 at colour clock 64.5; the copper chapter says the
  standard screen's unused left portion runs "$04 to $47", which would put it
  at colour clock $48 = 72. The sprite chapter's worked example uses yet a
  third convention (a window from sprite position 64). They cannot all be the
  same beam coordinate. The emulation takes DIWSTRT at its word: playfield
  x = p − $81, where p is the beam's low-res position, and a sprite at HSTART
  h appears at x = h − $81.
- **When a copper write reaches the pixels.** Real Denise has a pipeline delay
  of a few pixels between a register write and the first pixel it colours; the
  manual does not give it. The emulation uses none: a MOVE completing at colour
  clock c affects every pixel from p = 2c. So the grid's **phase** (x + $81 ≡ 0
  mod 4) is this model's; its **spacing** (4) and the MOVE's cost (8) are the
  manual's, and those are what the checks are about.
- **Line length.** NTSC lines alternate 227 and 228 colour clocks to the copper
  (ch. 2); the display sees 227.5. The emulation uses 227 in both standards.
- **SING.** "Single bit per horizontal line for use with subsequent area fill"
  does not say *which* bit. The emulation keeps the first dot on each row in
  drawing order, which is what the fill needs whichever it is.
- **Field rate.** The manual's clocks give 3,546,895 / (227 × 312) = 50.08 Hz
  PAL and 3,579,545 / (227.5 × 262) = 60.05 Hz NTSC. The emulation runs at
  **50 and 60 exactly**: host frame rates are nominal, and 50.08 against a
  50 fps composition would slip a field every 12.5 s. Stated as a decision.

---

## Every number in the harness

The chip checks (`--copper`, `--line`, `--bitplanes`, the arithmetic half of
`--fields`) open no GL context: they read chip RAM and the chip's own picture.
The output checks run at **1280×720** (Integer ×2, letterboxed) and **320×180**
(Integer ×1, cropped top and bottom), and `--scaling` proves the output under
Integer is the chip's picture bit for bit at both — which is what lets the chip
checks speak for the screen.

| Check | The number | Where it comes from |
| --- | --- | --- |
| `--copper` grid | **0** changes with (x + $81) mod 4 ≠ 0 | A WAIT resolves 2 colour clocks (HP's low bit), a MOVE costs 4, a wake 2, so every write lands on an even clock, p = 2c ≡ 0 mod 4. Exact integers. |
| `--copper` spacing | **0** pairs closer than 8 px; **1,177** pairs at exactly 8 | One MOVE = 4 colour clocks = 8 px. The "exactly 8" count is asserted > 0 so the bound is shown to be reached, not merely respected. |
| `--copper` winner | **0** lines not ending on their last COLOR00 write; **0** pixels whose colour no MOVE wrote; colours in list order | The harness decodes the copper list from chip RAM itself — its own reading of the manual's encoding, sharing nothing with `CopperRun` — and compares with the picture. "No colour no MOVE wrote" is "never a blend", measured. |
| `--line` | **0** pixels differ over **576** lines, 21,084 lit | The reference is the closed form floor((2i·dy + dx)/(2dx)) — not a second copy of the blitter's loop — through all eight octants, the ties (dx = 2dy) and the diagonals, then every cube edge over 40 fields. Exact. |
| `--bitplanes` | highest index < 2ⁿ and ≥ 2ⁿ⁻¹ for n = 1..5 | HRM Table 3-5. The lower bound is the non-vacuity: plane n really has content. |
| `--fields` | **0** wrong fields over 18 runs × 600 frames | Expected floor(rate × frame / fps) in 64-bit integers, at 60, 30 and 24 fps, from frame 0, frame 29,940,000 (Resolume's measured ~499 million ms) and frame 600,000,000. The plugin's allowance of 1e-6 field is the host's representation error with a margin: at 5e5 s a double resolves 6e-11 s = 3e-9 field; and at 24, 30 or 60 fps no frame that is not ON a boundary is closer than 1/12 field to one. |
| `--fields` runs | **0** frames running other than the fields elapsed | At 30 and 24 fps a frame must run two fields, and does. |
| `--fields` bytes | frames on one field byte-identical, on different fields different | Same plugin, same texture, same draw. |
| `--replay` | byte-identical output and chip picture | idler's check: 400 frames run vs a jump, 240 frames at Resolume's epoch vs a jump, both rasters; plus a resize from 1280×720 to 320×180 mid-run, compared with a fresh render. |
| `--palette` | **0** of 17.6 million output pixels with a channel off the 17-step lattice | Four bits a gun, expanded ×17 on the CPU, uploaded RGBA8, fetched with `texelFetch`, written to an RGBA8 target: unorm8 → float → unorm8 is exact for every stored value (GL 4.1 §2.1.6.1). Integer and Fit. 55 distinct colours asserted ≥ 32 so it is not vacuous. |
| `--scroll` shift | exactly **one** shift with zero mismatches, and it is −speed × scale | Exact matching over every pixel, not correlation; ≥ 200 lit pixels compared. Chip field (−3), 1280×720 (−6), 320×180 (−3). |
| `--scroll` wave | **222 of 222** lit columns are the flat column moved by whole lines | Each column tried at every whole-line offset in ±48 and matched exactly. |
| `--scaling` Integer | **0** pixels differ from the chip's picture, three Backgrounds, both rasters | Output pixel (x, y) is texel floor((x − ox)/k) + 1, with a whole-pixel origin; outside the playfield the ring, black or transparent. |
| `--scaling` Fit | **0** pixels that are not the texel their centre maps into | Allowance ±1e-3 texel at a boundary: the GPU computes (p − origin)/scale in float32, at most a few ULPs off, and at u ≤ 322 that is under 1e-4 texel. |
| `--scaling` aspect | the opaque rectangle within **1 px** of 320·scaleX × 256·scaleY, and scaleX/scaleY = 1.0397 | Each edge of a rectangle is within half a pixel. Measured 936 × 720 against 935.68 × 720. |
| `--repeats` (v0.1.1) | **270** draws byte-identical to their frame; **75** fields run against 75 | 90 frames at 60 fps from Arena's clock, in milliseconds as Arena sends it, drawn once each, then three times each at the same host time with SetTime before every draw. A guard, not a fix: every field is a pure function of its number, so a repeat at one host time runs nothing. Exact. |
| `--clock` (v0.1.1) | all **4** cases decide at instant **4** (allowed: by 8) on the host's unit; **0** draws off the host's field | A 60 fps host for 120 instants, PAL, the unit voted as in a host, from 88,113.55 s (what Arena 7.29 on a Mac sent one minute after launch) or 0: three draws in a burst, the repeats late in the frame (0.0155 and 0.0160 s after the instant) in milliseconds and in seconds, and an instant held for 10 s. v0.1.0 never decided in the two late cases and put 80 of 120 instants on different fields in preview and output. |
| `--glstate` (v0.1.1) | **0** things not put back, **0** pictures wrong, **0** GL errors, both rasters | Nine host frames, each drawn twice at the same time (the second without an upload), the Standard changed at frame 6 so the texture is made again: once with clean state, once with a host's own state round every draw (its own program, so "still bound" means something). The pictures must agree and the state come back. v0.1.0: 144 things not put back per raster, 18 of 18 pictures wrong, 9 GL errors. |
| `--diag` (v0.1.1) | the log folder made and written in 0.9–1.25 ms | A quote, double quotes and a dollar in the folder's path, under `$TMPDIR`; bound 3,000 µs. Most of the millisecond is the C library loading the time zone for the line's timestamp. v0.1.0's constructor was already quick (60–109 µs), but InitGL's shell never made the folder and took 5.4–10.4 ms. Runs first, in a process of its own. |
| `--bench` | not asserted | No threshold is worth asserting on somebody else's machine. |
| sweep | every control changes ≥ 1 subpixel at 480×270 and 320×180 | See the traps for the three contexts it needs. |

**Negative controls, all shipped and all run by `verify.sh`:**

| Check | Perturbation | Result |
| --- | --- | --- |
| `--copper` | a MOVE of 1 colour clock (`chip::Debug::moveCck`) | 452 changes too close, 2,024 off grid |
| `--copper` | an odd wake-up (`waitWakeCck = 1`) | 2,845 changes off grid |
| `--line` | decision term +2 (`lineErrBias`): the tie rule flipped | 400 pixels differ |
| `--bitplanes` | a display that ignores BPLCON0 (`ignoreBpu`) | index 24 at two planes |
| `--fields` | the field from a float | 350 of 600 frames wrong at Resolume's epoch |
| `--fields` | a bare floor(t × rate), no allowance | 20 frames a field early — **the check found the bug before it was a control** |
| `--replay` | a scroller that keeps its own position (`demo::Debug::accumulateScroll`) | output and picture differ |
| `--palette` | bar gradients at 8 bits carried past the 12-bit registers (`wideColour`) | 1.9 million / 129 thousand pixels off, per raster |
| `--palette` | Fit Smooth | 2.7 million pixels off: the claim is for the nearest modes |
| `--scroll` | Fit Smooth at ×2.924 and ×0.731 | no whole-pixel shift reproduces the next field |
| `--scaling` | Fit Smooth | 281,209 pixels are not a texel |
| `--repeats` (v0.1.1) | a repeat draw runs its field again, as a per-call stepper would (`debugRerunRepeats`) | 269 of 270 draws differ |
| `--clock` (v0.1.1) | the vote reads only the wall time since the last call (`Clock::debugLastCallOnly`), v0.1.0's rule | caught |
| `--glstate` (v0.1.1) | the state set up for the draw but not put back (`debugLeakGLState`, `HostGLState( false )`) | 207 things not put back |

`--diag` has no built-in negative control; its proof is the run against v0.1.0's
code, which failed it.

**Mutation test, run on the committed tree (2026-09-23).** One character of the
shipped GLSL — in the nearest fetch, `texelAt( ivec2( floor( u ) ) + 1 )`
became `+ 0` — failed **`--scaling`** (8 assertions: every Integer and Fit
comparison at both rasters) and **`--scroll`** (the two output cases: the left
column now shows the border ring, which does not move with the text, so no
exact shift exists). It correctly did not fail the chip checks, which have no
shader in them, nor `--palette`, `--fields` or `--replay`, which compare the
plugin with itself or ask only that a pixel be *a* texel. That is the proof the
harness drives the shader the plugin ships. Reverted by copying back the saved
original and `touch`ing it against the same-second make trap — **not** with
`git checkout`, see the traps.

## Would this hold on another rasteriser, at another raster?

- `--copper`, `--line`, `--bitplanes`: **yes, by construction** — no rasteriser
  is involved; integer emulation read back from chip RAM and the chip's
  picture. The raster does not enter.
- `--fields` arithmetic: **yes** — double arithmetic on the CPU with a derived
  allowance; the two rasters do not enter.
- `--fields` bytes, `--replay`: **yes** — the same draw of the same texture
  twice; a GPU is deterministic for identical input. At both rasters.
- `--palette`: **yes** — `texelFetch` of an RGBA8 texel into an RGBA8 target
  is exact under the GL spec's unorm conversion, and nearest sampling only
  chooses *which* texel. Holds at any raster and any scale in the nearest
  modes; stated not to hold in Fit Smooth, and the negative control shows it.
- `--scroll`: **yes, at Integer** — pixel centres (n + ½)/k lie at least
  1/(2k) from a texel boundary, far beyond float32 error, so every rasteriser
  picks the same texel. At 320×180 this is ×1 with a crop. Not claimed for Fit.
- `--scaling` Integer: **yes**, same argument. Fit: **yes within ±1e-3 texel
  at a boundary**, derived from float32 division error, argued, not observed
  on a second GPU. Aspect: **yes**, whole-pixel edges within half a pixel.
- What has NOT been proved: any of this on llvmpipe or a second GPU. CI runs the
  suites and the sweep on GitHub's GPU-less macOS runner, on Apple's software
  renderer, and they pass there; the plugin has rendered on llvmpipe in Arena,
  but only the fleet gate's checks were made there.

---

## The traps

Ordered by how much time they cost.

**1/60 is not a double.** `floor( t × 50 )` with t = f/60 lands a hair below
the integer on the frames that sit exactly on a field boundary, so those frames
show the previous field and the next frame then runs two. `--fields` caught it
as 2–18 wrong frames per run; the fix is 1e-6 of a field of allowance, derived
above, and the bare floor is now a shipped negative control. Resolume sends
milliseconds, which are no more representable.

**A check can be satisfied by construction and prove nothing.** The first
`--copper` passed its "no two changes closer than one MOVE" assertion with
room to spare — because every bar's colour write followed its own WAIT, and a
WAIT plus a MOVE is ten colour clocks. The negative control (a one-clock MOVE)
then failed only on the grid, never on the spacing. The demo now omits a WAIT
for a position the beam has already passed, as a coder would, so a bar that
starts left of the one before it has its MOVE directly after the previous one;
`--copper` asserts 1,177 pairs at exactly 8 px, and the one-clock MOVE now
fails the spacing too.

**Sprites are not COLOR00.** The copper check reads every pixel as COLOR00,
so the stars (sprites, registers 17–31) showed up as 3,070 pixels "no MOVE
wrote". The check runs with stars off; their copper cost is exercised by the
other checks and by the sweep.

**`git checkout` of an untracked file does nothing.** An experiment removing
the field allowance was "reverted" with `git checkout` before the file had
ever been committed; the command failed quietly and the edit stayed. Caught by
reading the line back. The mutation test was therefore reverted by copying a
saved original, and every experiment since has been checked with `git diff`.

**The $FFDF wrap depends on the copper's own timing.** After `WAIT $FF,$DE`
the next WAIT for (say) line $10 is only correct because the beam has moved on
to line 256 by the time it is fetched — six clocks of wait wake-up and fetch
from $DE is past $E2. Put a MOVE between them and it still works, but the
comparison is on the low 8 bits of the line, and a WAIT fetched while the beam
is still on line 255 would be satisfied at once. `CopperList::Wait` emits the
wrap immediately before the first WAIT past 255.

**The sweep's three contexts.** Colour Cycle rotates three registers, and at
field 24 its top rate is twelve steps — a whole number of turns — so it read
dead; swept 35 frames in. Spin 0 and Spin 1 are ±16 steps and a cube is
symmetric, so they read as 18 subpixels; swept to 0.75. Background showed
nothing at 320×180, because Integer there is ×1, 320 wide and cropped, with no
letterbox at all; swept under Fit.

**"Font Colour Cycle" is 17 characters**, one past FFGL's name field, which
the host truncates silently. `--names` caught it; it is "Colour Cycle".

**The clock's vote has to read the instant, not the call (v0.1.0).** The unit
vote compared host time against the wall time since the previous call. When
Resolume's repeat draws of an instant sit late in the frame, the next instant's
first call comes 0.7 ms of wall after the last repeat while the host has moved
16.7 ms: a ratio of 25,000, which is neither unit, so no vote was cast. The
plugin stayed on its own clock, preview and output showed different fields, and
the picture jumped when a fourth vote finally landed. The vote now also reads
the wall time since the first draw of the previous instant, and milliseconds win
if either reading says so, which keeps a held instant correct. `--clock` drives
it through `Clock::SetWallForTest`; `debugLastCallOnly` is the old rule.

**"Puts things back" meant "puts defaults back" (v0.1.0).** The renderer set
each binding to 0 and the unpack alignment to 4 on the way out, which is the
default, not the host's: blend, depth test, the active unit and the textures on
units 0 and 3 came back fixed, program and VAO at 0, viewport full. It uploaded
through any pixel-unpack buffer the host had bound and drew under the host's
scissor or culling. `HostGLState` (`source/GLState.h`) now captures on the way
in and restores on the way out, and `Render.cpp`'s upload binds on unit 0
explicitly.

**`--diag` must run in its own process, first.** The log is set up once per
process, so anything that logs before it hides the cost it measures. verify.sh runs it first, on its own; it works under `$TMPDIR`. The
one disk write a constructor still makes is by design: inside Arena or Avenue,
the first one in a process writes the bundled presets (`installBundled`),
because the SDK's prototype instance is built before Arena lists its presets.

**`tools/sweep.py` left a temp folder behind** of about 50 PNGs per run in
`$TMPDIR`; it removes it at exit now.

**Siblings moved.** `~/dev/wipe` and friends were landed into `~/Projects`
during this build; the templates were re-read from there.

Inherited from the fleet and honoured without incident: the OBJECT library;
`SetTextParameter` returning success for the About block; the 0..1 clamp on
STANDARD defaults (every count here is `FF_TYPE_INTEGER` instead); an option's
range reading back 0..1; `StoatworksAboutParams.h` after the SDK; the synthetic
clock; integer hashing; reserved GLSL words; the universal-arch latch; the
scoped bindings clearing rather than restoring (this plugin binds by hand, and
since v0.1.1 `HostGLState` puts back the host's own state, not the defaults).

---

## Shape of the code

    source/chip/Chipset.*   chip RAM, the copper, Denise's registers and sprites,
                            the blitter, and the beam composing a field
    source/demo/Demo.*      the cracktro: clear, scroller, bobs, cube, copper list
    source/demo/Font.*      the original 16x16 font, three colours from two planes
    source/demo/Tables.h    Q14 sine table, integer hash, floor helpers
    source/Copperlist.*     the plugin: parameters, fields from the clock,
                            accumulated speeds, upload and draw
    source/Render.*         layout (Integer / Fit / Fit Smooth, pixel aspect) and GL
    source/GLState.h        HostGLState: the host's GL state, put back as found (v0.1.1)
    source/Shaders.*        one triangle, one texelFetch (or four, blended)
    source/Controls.h       parameter ids, ranges, 0..1 to demo units
    source/Clock.*          the host clock's unit, measured (from flipbook); the
                            vote reads the instant as well as the call (v0.1.1)
    source/Diag.*           a log file, its folder made with mkdir(2)
    source/ArenaPresets.*   the fleet's Arena-preset installer, vendored by
                            resolume-presets/sync.sh (edit the master)
    cmake/ArenaPresets.cmake  compiles presets/arena/**.xml into the plugin
    presets/arena.json      the six presets, by hand; arena-schema.json is
                            harvested; presets/arena/ is what the kit builds
    tools/cptest/           the harness; also --out (a PNG) and --pipe (raw RGBA
                            frames and a cue sheet, the fleet's filming format)
    tools/sweep.py          no control is silently dead
    tools/verify.sh         all of it

---

## Decisions taken without asking

**The bitplanes are allocated, and the palette resolves priority.** Planes 0–1
are the scroller (three colours), plane 2 the bobs, plane 3 the cube, plane 4
the filled cube's second colour bit. The index is the OR of all five, so the
demo gives every index with its low two bits set a font colour and every index
with bit 2 set (and not the font's) the bob's: the scroller is in front of the
bobs, which are in front of the cube, **by palette**, as demo coders did it.
Registers 17–19, 21–23 and 25–27 are the three star sprites' colours; five
bitplanes share them, so text over the filled cube's second and third faces
shows star colours. The machine shares those registers; so does this.

**The font is two planes, and Colour Cycle rotates three registers.** The spec
put Colour Cycle in the Text group; the cheapest effect of all, applied to the
font's body, highlight and shadow. A longer range would need more planes.

**"Font Colour Cycle" is "Colour Cycle"**, for FFGL's 16 characters.

**Bar Wave was added.** The spec's `--copper` wants colour changes at MOVE
positions inside a line. With every write in horizontal blank, which is the
classic full-width bar, there are none, and the check would be vacuous. Bar
Wave 0 is that classic; above 0 each bar starts at a WAIT that swings along
the line on the copper's grid. Default 0.

**The switches are the counts.** The spec asks for every scene switchable and
lists no switches except Cube On. An empty Text, Bar Count 0, Star Count 0,
Bob Count 0 and Colour Cycle 0 are the switches.

**Fields are pure; speeds are accumulated.** Every scene is a function of the
field number and the settings, except the positions a speed drives, which the
plugin accumulates as base + (field − anchor) × rate and re-anchors when a rate
changes. At constant settings that is rate × field, so `--replay` holds; a
dragged speed does not throw the text across the screen at field 25 million.
A change of Standard re-anchors everything, because it changes what a field
number means.

**Up to four fields run per host frame**; a longer gap is a jump and runs only
the field it lands on. The spec says run every elapsed field; at any real host
rate that is one or two, and `--replay` is what makes the cap safe.

**The blitter is instantaneous** and runs before the beam. A real demo
double-buffers or races the beam; the picture is the same.

**No DMA contention.** Bitplane DMA with five planes takes odd memory slots
during the display (HRM ch. 6, Figure 6-11), which would delay copper
instructions executing inside the window on a real machine. Not modelled; it
affects only mid-line bar starts with Bar Wave on and five planes.

**Integer ignores Pixel Aspect, and crops at ×1.** A whole multiple cannot be
1.04 wide. At 320×180 not even ×1 fits 256 lines, so the field is centred and
cropped top and bottom, as a monitor's overscan would, and every check that
reads the output still has texel-for-pixel there.

**Background is the border.** "Border" extends the colour the beam left beside,
above and below the display window, so copper bars run on into the letterbox
as they ran on into a monitor's border. Black and Transparent replace it.

**The pixel aspect is derived, not remembered**: square-pixel sampling rate
over twice the low-res pixel clock, 1.0397 PAL and 0.8571 NTSC.

**The copper's write takes effect at once** (see the ambiguities), and sprite
x = HSTART − $81.

**The filled cube is outlined one dot a row, exclusive-or, with the first dot
pre-toggled**, so each edge owns the rows (y1, y2], shared edges cancel, and
exclusive fill gives sharp vertices. The demo coder's trick, not the manual's.

**The 8-bit negative control** needs colour a register cannot hold, so it is a
side table keyed by the chip address of each bar's MOVE (`chip::Debug::
wideColour`). Not reachable from any parameter.

**No presets, no OpenFX port.** Neither is required for 0.1.0. The browser
demo came later; see "The browser demo" below. v0.1.1 added six presets to
Resolume's own menu, still with no Preset control; see "Arena-native presets".

---

## What is genuinely verified, and what is assumed

**Verified, by measurement, on this machine (Apple M4 Max, macOS 26.4.1),
2026-09-23** — the numbers are in the tables above and in the README's Status:
the copper's grid, MOVE cost and write order on 8,544 bar lines; 576 blitter
lines against Bresenham; the bitplane bound at 1–5 planes; the field number in
exact integers from three epochs at three host rates in both standards; replay
against a jump and a resize mid-run; twelve-bit colour on 17.6 million output
pixels; whole-pixel scrolling and whole-line waving by exact match; the
output equal to the chip's picture at both rasters; eleven negative controls
failing as they must; one GLSL mutation caught; all 24 controls live at two
sizes; a universal bundle that exports `plugMain`, ad-hoc signs, instantiates
under `oxbow selftest` and probes as **SW Copperlist / CP01 / source / inputs
0..0**.

**Added for v0.1.1, on macOS:** `tools/verify.sh` passes against the v0.1.1
code: 13 suites, the demo port 0 pixels different over 500 frames, both sweeps
0 dead. Repeat draws are the one draw (270 of 270); the clock decides at instant
4 in all four cases; the host's GL state comes back (0 / 0 / 0) at both rasters;
the log folder is made through a quoted path; fourteen negative controls fail as
they must. Alpha is right: 255 on screen, (0,0,0,0) outside under Background =
Transparent, and Fit Smooth's edge hard with no half-alpha. The plugin was
loaded in Arena 7.29 on macOS; every preset is listed under SW Copperlist, and
opening the source with each one gives exactly the values `presets/arena.json`
asks for, read back through Arena's REST API (`arena_presets.py check`). Each
was drawn in Arena as a still (`arena_presets.py shots`); none was checked
moving. The bench was not re-taken: the machine's load average was 32.

**The cost**, `cptest --bench`, fastest of five passes while other plugin
builds were loading this machine: the emulation is about **0.86 ms a field**
on the CPU whatever the output size (it was 0.99 before the compose stopped
running the sprite comparators on lines with no sprite armed); upload and draw
add 0.03–0.13 ms. With a new field every frame: **0.89 ms at 720p, 0.89 at
1080p, 0.99 at 4K**, 5.3–5.9% of a 60 fps frame. At a 60 fps host, one frame
in six runs no field at all.

**Assumed, or not yet done:**

- **On macOS, Resolume has only checked the presets.** That check sets values
  and reads them back, and the stills show each preset once, standing still;
  the clock, the text field and the picture were not measured in Arena.
  v0.1.1 on Windows: this release's build passed the same gate (Arena 7.27.1, software rendering): all 30 controls as declared and drawing, 8 shown moving the picture, and all 6 presets listed and recalled exactly; the other 23 controls were inconclusive there, because the scroller and stars move the picture on their own more than the gate's threshold. On Windows, v0.1.0's CI build
  passed the fleet Arena gate 9 of 9 in Arena 7.27.1 on llvmpipe (2026-09-24):
  it loads from Extra Effects, registers as `SW Copperlist` / `CP01` / source,
  all 30 host controls match the declaration, it renders and the log is clean.
  23 controls read inconclusive rather than live, because a source that never
  stands still (PAL fields, scroller, bars, stars) lifts the gate's noise floor
  above what one control changes — the gate's blind spot for a moving source,
  not the plugin's; the sweep proves every control on macOS. The clock in
  milliseconds and the text parameter's editing are still inherited from the
  fleet, not measured here.
- **The harness has run on one other rasteriser only**: Apple's software
  renderer on GitHub's macOS runner, where CI's suites and sweep pass. A second
  GPU is argued above, not proved. The plugin has rendered on llvmpipe in Arena,
  but only the gate's checks were made there, and software rendering says
  nothing about a GPU or about speed.
- **The copper-to-pixel delay** is zero here and a few pixels on the machine.
- **No DMA contention**, as above.
- **The line-mode step rule** is a reading of the registers, stated.
- **`StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated** by stoatworks-backend's
  `sync-about.py` and `sync-attributions.py` from the website's projects.json and the
  attribution master lists. Edit those, not these files; the next sync overwrites them.

---

## Open questions

1. **Should the copper's write be delayed a few pixels, as Denise's is?** It
   would move the grid's phase and nothing else. It needs a number from a real
   machine, which the manual does not give.
2. **Should five bitplanes slow the copper?** Modelling the slot allocation
   would make mid-line bar starts land later with five planes. Faithful, and
   invisible unless Bar Wave is on.
3. **Should the demo double-buffer?** Only matters once the blitter has a cost.
4. **Is 0.86 ms a field acceptable on a slow CPU?** The compose reads five
   plane words per pixel; reading each word once per sixteen pixels would be
   the next saving.
5. **Should NTSC use 227.5-clock lines?** Only visible in the grid's phase on
   alternate lines.

---

## The browser demo

`demo/` is the page at **copperlist-demo.stoatworks-labs.com** (added
2026-09-24). It is a *port*, not a recording and not the plugin.

**What runs for real.** The plugin's two shaders, `kVertexShader` and
`kFragmentShader`, copied from `source/Shaders.cpp` unedited and drawn the way
`Renderer::Draw` draws them — one triangle from `gl_VertexID`, one RGBA8 texture,
NEAREST, the same seven uniforms. `demo/tools/check_shaders.py` compares them
with the C++ character for character, and `tools/verify.sh` runs it.

**What is ported.** Everything that decides a pixel, which in this plugin is
the CPU: `Chipset` (copper, blitter area/fill/line modes, Denise's registers
and sprites, `Compose`), `Demo`, `Tables.h`, `Font.cpp`, every `Controls.h`
conversion, `ComputeLayout`/`PixelAspect`, `ToOption`, and `Advance` with its
`Accumulator`s, `FieldIndex` (floor(t × rate + 1e-6)) and the four-field
catch-up. Function by function, in the source's order: chip RAM a `Uint8Array`,
the registers a `Uint16Array` (so a store truncates as `static_cast< uint16_t >`
does), `>>> 0` on every chip pointer, `Math.imul` in the hash, `Math.trunc`
wherever C++ divides ints (the cube's perspective divide is the one where it
matters — a floor would move negative vertices), `Math.floor(v / 256)` for an
int64 `>> 8` (a JS `>>` is 32-bit and the spin clocks pass 2³¹ in hours), and
`Math.fround` on the host's float parameters before each conversion.

**How the port is checked — not only by a reader.** `demo/tools/crosscheck.mjs`
runs the port beside `cptest --pipe` at Integer ×1 (320×256, or 320×200 for
NTSC, where an output pixel *is* a playfield pixel, which `--scaling` already
proves) and compares every field's playfield byte for byte over four cases,
500 frames: the defaults at 50 fps; every scene pushed with UTF-8 text at 60 fps;
NTSC with three planes at 24 fps; and speeds changed mid-run by a `--script`.
`tools/verify.sh` runs it as `demo-port` (skipped without node). Measured
2026-09-24: 0 pixels different. Negative controls, run once by hand and not
shipped: the accumulator's re-anchor dropped failed the speed case (90 of 130
frames); the line mode's step decision inverted failed three of the four cases
(the NTSC case has three planes, so the cube's plane 3 is not displayed —
itself a check that `Bitplanes` is honoured). **What no case reaches is checked
only by a reader**: a change of Standard mid-run, a host-time jump, and the
page's own clock, panel and WebGL2 draw.

**What is omitted, and why.** `Clock.cpp` (the host-clock unit detector: the
kit's clock is seconds by construction). The About block (FF_TYPE_TEXT +
FF_TYPE_EVENT buttons for a host). `Diag`. The harness's negative-control
perturbations in `chip::Debug`/`demo::Debug` are kept at their shipped values
only — none is reachable from a parameter. Nothing is audio-driven, so there is
no audio caveat to make.

### Decisions the page made

- **The port was checked against the C++, not only read.** The brief for these
  pages says a CPU port is "checked only by a reader". Copperlist's whole
  picture is the port, and `cptest --pipe` already emits the plugin's output at
  a raster where output = playfield, so comparing them cost one script. The
  page's banner and disclosure say exactly what the check covers and what it
  does not.
- **Restart and Step move the kit's clock and nothing else.** Every field is a
  pure function of its number and the settings (`--replay`), so a jump — back
  to 0, or forward 1/60 s — lands where a run would, by the plugin's own
  `Advance`. The accumulators are not reset on Restart, because the plugin does
  not reset them on a host seek either.
- **No clip picker and no file input** (astable's precedent): a source declares
  zero inputs. `sources: []`, a `blurb` for the banner, and both transport
  controls removed from the DOM after mounting.
- **The eight `FF_TYPE_INTEGER` controls are dropdowns of every value in their
  range** (galvo's precedent): the kit has no integer control. None needed
  thinning; the largest is Star Count's 65 entries.
- **Text works.** The page hands the port the text's UTF-8 bytes, because the
  plugin's `std::string` holds bytes and walks them one glyph a byte, so a
  character outside the font is one `?` per byte in both.
- **`showBackdrop` is on**, because Background = Transparent writes alpha 0
  round the screen and what sits behind is then a real question.
- **A readout under the canvas** gives the field number, the copper's write
  count and the JavaScript's cost per field (about 4–8 ms in headless Chrome on
  SwiftShader, against the C++'s 0.86 ms). It is labelled as the port's cost,
  not the plugin's.
- **The kit was copied into `demo/vendor/` by hand**, because `sync.sh` skips a
  repo with no `demo/`. From now on `sync.sh copperlist` maintains it.

---

## Arena-native presets

From v0.1.1 SW Copperlist carries six presets for Resolume's own preset menu:
Rainbow Bars, Fire Wave, Ice Cube, Starfield, Bob Chain and One Plane. There is
no Preset control, so all six are Arena-only and none sets one. It is a
**source**, so they live under `Sources/SW Copperlist/`, a source preset carries
no Opacity, and Arena opens one into a clip.

- **`presets/arena.json` is edited by hand.** Values are what Arena's REST API
  shows: the integer controls in their own range (Scroll Speed, Bar Count, Bar
  Height, Star Count, Star Speed, Layers, Bob Count, Bitplanes), standard sliders
  0..1, options by name, booleans true/false. Each preset sets all twenty look
  controls. `keep`: Standard (it changes the field rate and the screen height, so
  framing and sync with the composition), Scaling and Pixel Aspect (framing),
  Background (how the layer composites over the one below). The kit never carries
  the Text (a text control: the operator's own message) or the About block.
- **`arena_presets.py build <worktree>`**, from
  `~/Projects/infrastructure/stoatworks-backend/resolume-presets`, turns
  arena.json and `presets/arena-schema.json` into
  `presets/arena/Sources/SW Copperlist/*.xml`. Commit the XML;
  `cmake/ArenaPresets.cmake` compiles it in under ledger key `CP01`, so a build
  needs nothing but CMake.
- **`tools/verify.sh`'s "Arena presets" step** runs `build . --check` and fails
  if the XML is stale. Without the backend checkout it skips loudly
  (`ARENA_PRESETS_KIT` points it elsewhere).
- **`arena-schema.json` comes from `arena_presets.py harvest`** against a running
  Arena with the dev build installed. Redo it when a control is added, renamed
  or re-ranged.
- **`check` and `shots` need Arena restarted** on the new build: it reads its
  preset folder once, at startup.

Traps:

- **Dependent controls.** Wave Length needs Wave Height above 0; the other Bars,
  Stars and Cube controls need Bar Count, Star Count and Cube On; Filled's three
  shades show only at Bitplanes 5, and bobs need 3 or more; Colour Cycle and the
  wave need non-empty Text. Every preset still writes all twenty, so turning a
  part back on gives the preset's setting, not the last one. One Plane at
  Bitplanes 1 leaves only a one-colour scroller over the bars and stars.
- **A preset's name is its file name**, and Arena drops commas from what it
  lists. `build` refuses a comma.
- **A preset renamed or dropped in a later release stays on users' disks**: the
  installer never deletes. Keep these six names once v0.1.1 ships.

---

## Notes

Cross-cutting fleet knowledge lives in
[fleet-notes](https://github.com/stoatworks-labs/fleet-notes).
