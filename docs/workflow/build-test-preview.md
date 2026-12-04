# Build, tests, preview

All commands run from `ps5/` unless a path says otherwise.

## Environment (the Linux server)

- Ubuntu, clang-18 (`clang` / `clang++` in `~/.local/bin` point to the `-18` binaries), make, ninja, node 22,
  python3, `gh` (logged in as the repository owner).
- The ps5-opengl SDK is fetched by `tools/fetch-opengl-sdk.sh` from mirrors (upstream answers 404) and accepted only
  if it matches the pinned SHA-256. Nothing to do by hand.
- `ps5/.env` (ignored by git) holds `PS5_HOST`, the console's address. Make reads it.
- **Any command that renders (tests, preview) needs software Mesa.** The NVIDIA EGL on this machine segfaults
  (exit 139) in the preview step. Export this once per shell:

```
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
  __EGL_VENDOR_LIBRARY_FILENAMES=/usr/share/glvnd/egl_vendor.d/50_mesa.json EGL_PLATFORM=surfaceless
```

## Tests

```
make test
```

`tools/test-boxshelf.sh` runs, in order:
1. `param.json` checks: the title id is free and well formed, and the name is Vitrine.
2. `tools/validate-assets.sh`.
3. `tests/test_data.cpp`: the data layer (systems, scan, covers, matching).
4. `tests/test_shelf.cpp`: shelf logic, settings, strings, held repeat.
5. `tests/test_art.cpp`: back and spine cuts, spine atlas layout.
6. `list-library` over a made-up listings folder.
7. A preview smoke render (`.local/gl-gc.png`).

The C++ tests build with `-Wall -Wextra -Werror` and AddressSanitizer + UBSan, so a warning or a leak fails them.

Expected output on 2026-12-04 (v0.5.1); the counts grow as tests are added:

```
param.json ok: PPSA99850
data tests: 244 checks, 0 failed
shelf tests: 109 checks, 0 failed
art tests: 18 checks, 0 failed
list-library ok
preview ok: .local/gl-gc.png
```

The script stops at the first failing step (`set -e`), so a missing line means that step failed: scroll up.

### Adding a test

- Put the logic you change where it can be tested without GL or network: `src/app/shelf.cpp`, `src/core/*`,
  `src/data/*`, or an `inline` function in a header (e.g. `turn_spine` in `src/app/cover_loader.hpp`).
- Add `static void test_<thing>()` with `CHECK(...)` to the matching `tests/*.cpp`, and call it from `main()`.
- A source file a test needs for the first time goes on that test's compile line in `tools/test-boxshelf.sh`.
- Test first the case the owner saw break, with numbers from Boxshelf (e.g. `test_held_repeat` checks
  320 / 110 / 75 / 45 ms from `app.js:3716`).

## Build the app

```
make app
```

Ends with `Build complete`. Output: `dist/PPSA99850/` and `dist/PPSA99850.zip`. The zip holds 31 files (37 entries
with folders); `unzip -Z1 dist/PPSA99850.zip | grep -vc '/$'` prints 31.

## Preview: the app's screens rendered on the PC

```
bash tools/preview-boxshelf-gl.sh [mode ...]      # or: make preview MODES="mode ..."
```

This compiles the app's own scene code for the PC and writes `.local/gl-<mode>.png` (1920x1080) for each mode.
With no mode it renders the demo set: `gc gc-first n3ds sw ps2 psx wii wiiu ps5 anim empty-shelf loading`.

Modes:
- `<system>`: a demo shelf with made-up games, e.g. `gc`, `ps2`, `n3ds`.
- `real-<system>[-<index>]`: **the owner's library**, selected on game `<index>` (default 4). Needs
  `.local/listings` and art (next section). System keys: `home gc wii wiiu sw sw2 psp ps2 ps3 ps4 ps5 x360 n3ds psx
  nds n64 custom media`.
- `demo-<system>[-<index>]`: the demo shelves with art from `.local/download0`.

Suffixes (append to a mode): `-flip` (Triangle, the back), `-turn` (mid-flip), `-play` (launch screen), `-menu`,
`-details` (Square), `-inspect` (R3, case opened, disc out).

Switches for `real-*` modes (environment variables):

| Variable | Effect |
|---|---|
| `BOXSHELF_LANG=pt` or `es` | interface language |
| `BOXSHELF_SORT=az`, `year`, `recent`, `most`, `rating` or `genre` | sort order |
| `BOXSHELF_FILTER=fav`, `played` or `unplayed` | filter |
| `BOXSHELF_WALK=<from>` | walk from game `<from>` to the index, one step at a time, as a held D-pad |
| `BOXSHELF_JUMP=<n>` | R1 `n` times (sections follow the sort); the picture is taken while the label flashes |
| `BOXSHELF_RESUME=1` | open where the last session left off (settings "last") |
| `BOXSHELF_HIDE=1` or `2` | Menu, then Hide this game (1: the toast with Undo; 2: then Undo) |
| `BOXSHELF_PANEL=<n>` | hold Options (sort panel), then right `n` times on Sort by |
| `BOXSHELF_ISP=0`, `1` or `2`, `BOXSHELF_ISP_TURN=<degrees>` | inspect: closed, open, disc out; turned |

The output name does not include the variables: copy each picture before the next run, e.g.
`cp .local/gl-real-ps2-10.png .local/gl-real-ps2-10-hide.png`.

Before changing what a screen shows, keep the current render (`cp .local/gl-real-ps2-10.png .local/before/`) so the
change can be shown before and after.

Examples:

```
bash tools/preview-boxshelf-gl.sh real-ps2-10 real-ps2-10-flip real-sw-4
BOXSHELF_LANG=pt BOXSHELF_SORT=genre BOXSHELF_JUMP=2 bash tools/preview-boxshelf-gl.sh real-ps2-0
BOXSHELF_PANEL=1 bash tools/preview-boxshelf-gl.sh real-gc-1
```

## The owner's library and art on the PC (for `real-*` modes)

Everything here is read-only for the console and stays in `.local/`, which git ignores. Box art is the owner's
copy for personal use: never commit it.

1. **Listings**, from the console (read-only HTTP GET):
   `make library PS5_HOST=<address>` (or `PS5_HOST` from `.env`). It writes `.local/listings/` and prints the shelves.
   With a listings folder already there: `make library-tool && build/tools/list-library .local/listings`
   (options come before the folder: `--roots`, `--covers`, `--json`).
2. **Art**, either way:
   - the app's own fetcher run on the PC (real downloads from libretro, GameTDB and LaunchBox, the same matching as
     on the console) into `.local/download0/boxshelf/`:

     ```
     mkdir -p build/fetch-host
     clang-18 -O1 -c src/cJSON.c -o build/fetch-host/cjson.o
     clang-18 -O2 -c src/cover_decode.c -o build/fetch-host/cover-decode.o
     clang-18 -O2 -c src/art_codec.c -o build/fetch-host/art-codec.o
     clang-18 -O2 -w -c src/third_party/miniz_all.c -o build/fetch-host/miniz.o
     clang++-18 -std=c++20 -O1 -g -DBOXSHELF_HOST -Isrc tools/art-fetch-host.cpp tools/gl_host_platform.cpp \
       src/app/art_fetcher.cpp src/app/launchbox.cpp src/app/store.cpp src/data/*.cpp src/net/https.cpp \
       build/fetch-host/cjson.o build/fetch-host/cover-decode.o build/fetch-host/art-codec.o build/fetch-host/miniz.o \
       -pthread -lcurl -o build/fetch-host/art-fetch-host
     build/tools/list-library --json .local/listings > .local/library.json
     build/fetch-host/art-fetch-host .local/library.json all spine      # parts: front,back,spine,info
     ```

     A full spine run is about 225 downloads and takes minutes. Misses are retried only after 7 days (the
     fetcher's own rule).
   - a copy of the art already on the console: `python3 tools/fetch-covers.py --host <address> [--systems gc,psx]`
     into `.local/console/`.

## Other PC tools

| Tool | What |
|---|---|
| `tools/boxshelf-shots.mjs` | captures the original Boxshelf in headless Chromium (see boxshelf-parity.md) |
| `tools/side-by-side.py` | puts screenshots side by side, labelled; needs Pillow: `.local/venv/bin/python tools/side-by-side.py out.png a.png b.png` (create the venv once: `python3 -m venv .local/venv && .local/venv/bin/pip install pillow`) |
| `tools/list-library.cpp` | prints the shelves from a listings folder |
| `tools/art-fetch-host.cpp` | the app's art fetcher on the PC (above) |
| `tools/fetch-listings.py`, `tools/fetch-covers.py` | read-only copies from the console |
| `tools/deploy.sh` | FTP deploy (`make deploy`): see console.md |
