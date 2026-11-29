# copperlist

An Amiga cracktro as an FFGL **source** for Resolume Arena/Avenue, written
against an emulated copper, blitter and Denise. C++17/GLSL 4.10, CMake MODULE →
universal `.bundle` (macOS) + Windows `.dll`. MIT. Public and released
(v0.1.0; v0.1.1 next). On macOS, Resolume has only checked its Arena presets.

Read `AGENTS.md` before changing the chipset's timing, the demo's copper list,
the field arithmetic, or any tolerance in the harness.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install into Arena: `cmake --install build` → `~/Documents/Resolume Arena/Extra Effects`
  (untested; never run by this repo's own workflow)
- Render a frame offline: `./build/cptest --out /tmp/f.png --size 1280x720 --frames 120`
- Set anything by name: `--set "Bar Count=8" --set "Filled=1"`; the scroller text: `--text "HELLO"`
  (options by index: Bar Palette 0..3 = Rainbow, Fire, Ice, Mono; Bob Path 0..3 =
  Lissajous, Circle, Wave, Figure Eight; Standard 0 PAL, 1 NTSC; Scaling 0 Integer,
  1 Fit, 2 Fit Smooth; Pixel Aspect 0 Non-square, 1 Square; Background 0 Border,
  1 Black, 2 Transparent)
- Frames for video: `./build/cptest --pipe --size 1920x1080 --fps 50 --script cues.txt | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 50 -i - out.mov`
- List parameters: `./build/cptest --list`

## Verify
- Everything: `tools/verify.sh` (fresh universal build + every check, `--diag` first in
  a process of its own + two sweeps + the Arena presets, ~20–30 s). 13 suites; ctest
  runs the same 13
- The first constructor is quick and touches no disk; the log folder made with mkdir(2)
  through a path with a quote, double quotes and a dollar in it, under 3 ms:
  `./build/cptest --diag`. **On its own**, in its own process; it uses `$TMPDIR`
- No name over 16 characters: `./build/cptest --names`
- The copper's grid, MOVE cost and write order: `./build/cptest --copper`
- The blitter's lines against Bresenham: `./build/cptest --line`
- The bitplane count bounds the indices: `./build/cptest --bitplanes`
- The field number from the host clock: `./build/cptest --fields`
- Running and jumping reach the same field: `./build/cptest --replay`
- Twelve-bit colour on the output: `./build/cptest --palette`
- Whole-pixel scrolling: `./build/cptest --scroll`
- The output is the chip's picture: `./build/cptest --scaling`
- Three draws at one host time are the one draw, byte for byte, and run no more
  fields (Resolume's repeat draws): `./build/cptest --repeats`
- The clock's unit voted from Resolume-like draws (a burst, repeats late in the frame,
  an instant held), then the host's field: `./build/cptest --clock`
- The host's GL state comes back as handed over, and doesn't change the picture:
  `./build/cptest --glstate`
- Cost: `./build/cptest --bench`
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- The demo's shaders are still the plugin's: `python3 demo/tools/check_shaders.py`
- The demo's port still paints the plugin's fields: `node demo/tools/crosscheck.mjs build-universal/cptest`
- The Arena presets' XML is current: verify.sh's "Arena presets" step, which runs
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)

Every GL check runs at 1280x720 and 320x180; every check but `--diag` carries its
negative control and asserts that it fails (`debugRerunRepeats` for `--repeats`,
`debugLastCallOnly` for `--clock`, `debugLeakGLState` for `--glstate`: fourteen in
all). `--diag`'s proof is the old-code run.

## Arena presets
- Six, Arena-only (no Preset control): Rainbow Bars, Fire Wave, Ice Cube, Starfield,
  Bob Chain, One Plane. A **source**: `presets/arena/Sources/SW Copperlist/`. Ledger
  key `CP01`.
- `presets/arena.json` is **edited by hand**: values as Arena's REST API shows them
  (integers in their own range, standard sliders 0..1, options by name, booleans
  true/false). Each sets all twenty look controls. `keep` = Standard, Scaling, Pixel
  Aspect, Background; the kit never carries Text (a text control) or the About block.
- Then `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  writes `presets/arena/**.xml`. Commit the XML: the build only embeds it
  (`cmake/ArenaPresets.cmake`). verify.sh's "Arena presets" step fails if it's stale.
- `presets/arena-schema.json` is `arena_presets.py harvest`, against a running Arena;
  redo it when a control changes. `check` and `shots` need Arena restarted on the new
  build (it reads the preset folder once, at startup).
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled`, which writes only
  inside Arena/Avenue, once per process.

## Notes
- **The chip decides every pixel, on the CPU.** `chip/Chipset` runs the copper
  over the field and composes a 322x258 RGBA picture (the playfield plus a ring
  of border colour); the shader only puts it on the output. A wrong picture is
  a chipset or demo fix, never a GLSL one.
- **Copper timing is the manual's**: MOVE 4 colour clocks, WAIT 6, HP's low bit
  never compared, a write effective from beam position 2 x cck, playfield x =
  p - $81. See AGENTS.md for where that is a reading rather than a quote.
- **The demo rewrites every register the display uses at the top of every
  copper list** and clears every plane with the blitter every field. That is
  what keeps a field pure; `--replay` breaks the moment it is not.
- **PAL lines past 255 need `WAIT $FFDF,$FFFE` first** (`CopperList::Wait`
  does it). VP is eight bits.
- **Speeds are accumulated in the plugin** (`Accumulator`), re-anchored when a
  rate changes; everything else is a pure function of the field number.
- **The field is `floor( t x rate + 1e-6 )`** in double. Without the 1e-6, the
  frames that sit on a field boundary land a field early, because 1/60 is not a
  double (`--fields` has that as a negative control).
- **The clock's unit vote also reads wall time since the first draw of the previous
  instant**, not only since the previous call: Resolume's repeat draws late in the
  frame put 16.7 ms of host time over 0.7 ms of wall (a ratio of 25,000) and the vote
  never settled. Milliseconds win if either reading says so. `Clock::SetWallForTest`
  drives it in `--clock`.
- **`HostGLState` (`source/GLState.h`)** wraps the upload and the draw: it saves the
  host's viewport, blend, depth, culling, scissor, program, VAO, framebuffers, the
  active unit's and unit 0's textures, the unpack buffer and pixel store; turns off
  blend, depth, culling, scissor and the unpack buffer, row length and skips (under
  which `glTexSubImage2D` reads its pointer as an offset into the host's buffer); and
  puts it all back. The upload binds on unit 0 explicitly (`Render.cpp`).
  `HostGLState( false )` is `--glstate`'s negative control.
- **The log folder is made with mkdir(2)**, a part at a time, never a shell: a shell
  forked Resolume on its render thread, and a quote in the path meant no folder.
- **Integer scaling ignores Pixel Aspect**, and at 320x180 stays at x1 and crops.
- Stars are sprites 0, 2 and 4 in manual mode, re-armed down the screen by the
  copper; their colours are registers 17, 21 and 25, which five bitplanes share.
- Randomness is an integer hash, trigonometry a Q14 table: no float reaches a
  position.
- `SetParamInfo` clamps a STANDARD default into 0..1; counts, pixels and planes
  are `FF_TYPE_INTEGER`, which is exempt. An option's SDK range reads back 0..1.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin; `Text` is stored and marks the field dirty.
- `copperlist_core` is an OBJECT library, not STATIC.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `CP01`. Display name `SW Copperlist`.
- `demo/` is the browser demo at copperlist-demo.stoatworks-labs.com: the two
  shaders copied verbatim plus a JavaScript port of the chips, the cracktro and
  the field clock. Serve it with `python3 -m http.server 8931` from `demo/`.
  No build step. **Changing `source/chip/`, `source/demo/`, `Controls.h`,
  `Render.cpp` or the clock means changing `demo/plugin.js` too** — the
  crosscheck above fails otherwise. `demo/vendor/` is the shared kit — do not
  edit it; re-copy with `stoatworks-backend/resolume-demo/sync.sh copperlist`.
  A push to main deploys it (`.github/workflows/deploy.yml`, which checks the
  live `<head>` is the build); by hand, `cf-run npx wrangler deploy` from the
  repo root. Verify by
  CONTENT (`curl -s 'https://copperlist-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`):
  a wrong page still answers 200.

## Not done yet
- On macOS, Resolume has only checked the presets: v0.1.1 in Arena 7.29, every preset
  listed and recalled exactly through REST (`arena_presets.py check`), and drawn as
  stills, not checked moving. The Windows CI build of v0.1.0 passed the
  Arena gate 9 of 9 on win-lab (Arena 7.27.1, llvmpipe) on 2026-09-24, 23 controls
  inconclusive because a moving source lifts the gate's noise floor. v0.1.1 on
  Windows: this release's build passed the same gate (Arena 7.27.1, software rendering): all 30 controls as declared and drawing, 8 shown moving the picture, and all 6 presets listed and recalled exactly; the other 23 controls were inconclusive there, because the scroller and stars move the picture on their own more than the gate's threshold. The harness
  has run on no GPU but this Mac's; CI runs it on GitHub's software renderer.
- Registered on the website; `StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated
  by stoatworks-backend's syncs, so edit the master lists there, not here.
- No DMA slot contention, no OpenFX port, no Preset control (the presets are
  Arena-only). The user guide is
  `docs/USER-GUIDE.md`; every claim in it is read from the code, so change both together.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside
Resolume).

    ~/Library/Logs/copperlist/copperlist.YYYY-MM-DD.log
