# Matching Boxshelf: the method

The owner's rule (PS5-PORT.md §1): Vitrine is Boxshelf on the PS5. When Boxshelf and your taste disagree, Boxshelf
wins. A change the user can see starts from Boxshelf's code, never from an idea of what would look nice. The
2026-12-04 round (9 commits, `aa14c53`..`d14ad27`) was done this way; copy it.

## 1. Find the behaviour in Boxshelf, with file and line

Boxshelf's source is in this repository, untouched:

| What | Where |
|---|---|
| shelf scene, `place()`, input, sections (`groupOf`), sort panel, hide, toasts, save / restore | `renderer/app.js` (4 300 lines) |
| look of the shelf, cases, panels | `renderer/style.css`, then **`renderer/setup.css`**, which overrides it for the shelf: read both |
| per-system case table | `renderer/app.js` 8-30, `renderer/systems-extra.js` |
| inspect (open case, disc) | `renderer/inspect3d.js`, `renderer/inspect.css` |
| where art comes from (front, back, spine, info), generated covers | `main/covers.js`, `main/gametdb.js`, `renderer/img-tools.js` (made back) |
| what counts as a game | `main/scanner.js` |
| the fake desktop app the renderer runs on in a browser | `renderer/mock.js` |

The files are long: `grep -n` for the name you see on screen (a CSS class, a label, a function), then read only that
part. Write the reference down as `file:line` (e.g. `app.js:3716`); it goes into the code comment, the commit and
`docs/PS5-PARITY.md`. Take the numbers (ms, px, vh, opacity, colours) from there; never estimate them.

## 2. See it running

`ps5/tools/boxshelf-shots.mjs` serves `renderer/` with its mock on localhost, drives it in headless Chromium at
1920x1080 and saves screenshots. Run it from the repository root:

```
node ps5/tools/boxshelf-shots.mjs ps5/.local/ref '[{"wait":9000},{"shot":"bs-shelf"},{"key":"g"},{"wait":1200},{"shot":"bs-sort"}]'
```

- Steps: `{"wait": ms}`, `{"key": "..."}`, `{"shot": "name"}` (writes `<dir>/name.png`), `{"eval": "js", "print": 1}`.
- Boxshelf takes about 9 s to settle after loading: start with `{"wait":9000}`. Wait 1-2 s after a key.
- An optional third argument replaces the mock switches. The default, `shelf=1&retro=1&x360=1`, opens on the shelf
  with setup done. `""` shows the first-run setup. `big=<n>` gives `n` made-up games per shelf.
- Boxshelf's keyboard (its hint bar): ← → move, ↑ ↓ system, `z` / `c` letter (L1 / R1), `f` flip, `h` favourite,
  `i` details, `Enter` play, `v` inspect, `r` shuffle, `g` sort panel, `s` settings, `m` museum, `Tab` quick menu,
  `Escape` back.
- Captures already taken are in `ps5/.local/ref/bs-*.png`.

The PS5 controller mapping is Boxshelf's pad hints (PROGRESS.md D5): L2 / R2 system, L1 / R1 letter, △ flip (hold:
favourite), □ details, ✕ play, R3 inspect, L3 shuffle, ☰ menu (hold: sort panel).

## 3. Render Vitrine before the change

`bash tools/preview-boxshelf-gl.sh real-<system>-<index>` (build-test-preview.md), and copy the result to
`ps5/.local/before/`.

## 4. Change the code

- Pure logic (ordering, sections, timing, what is a game, cache choice) goes where it can be unit-tested:
  `src/app/shelf.cpp`, `src/core/*`, `src/data/*`, or an inline function in a header. `scene.cpp` only calls it.
- Put the Boxshelf reference in a comment: `// app.js:3716: 320 ms, then 110, 75 after 700 ms held, 45 after 1400`.
- Every user-visible string goes through `tr()` and gets its pt and es text in `src/app/i18n.cpp`.
- Keep the internal names (`namespace boxshelf`, `BOXSHELF_*`, `/data/boxshelf`): saved settings depend on them. The
  user-visible name is Vitrine.
- Do only what the item asks. Anything else you notice goes in PROGRESS.md as a next step.

## 5. Test, render, compare

1. Add the test (build-test-preview.md, "Adding a test") and run `make test`.
2. Render the same screen again and put it beside Boxshelf's capture:
   `.local/venv/bin/python tools/side-by-side.py .local/cmp.png .local/ref/bs-sort.png .local/gl-real-gc-1.png`
   (from `ps5/`).
3. List the differences you see. Fix them, or write each one down as a deviation with its reason.
4. If you cannot see images, say so. Give the owner the PNG paths and do not claim the screens match.

## 6. Commit and record

- One parity item per commit. The subject says what the user now gets and where Boxshelf does it. Real examples:
  - `Hiding a game offers Undo, and the shelf stays where it was (app.js hideGame / setHidden)`
  - `Side cases darken and brighten over .45 s, as Boxshelf's .dim film fades (style.css .dim transition opacity
    .45s); it switched at once, so the new selection popped`
  - `Library: a games folder's own data folders are not games, and a game's folder and its loose file are one box`
- No `Co-Authored-By`, no "Generated with" line. The author is the repository's configured git user.
- Each commit's tree must pass `make test` on its own.
- `docs/PS5-PARITY.md`: add the item to the "Done" table (row number, commit, one line) and update "Still open".
- `PROGRESS.md`: the session entry lists the commits, tests, what was verified where, and deviations.

## Deviations already decided by the owner (do not undo them)

- No museum (P5 dropped). No "Surprise me" or "Open <emulator>" tile on console shelves.
- The Custom shelf is **Others** ("Apps & ports", spine label APP) and holds every PPSA9xxxx title.
- A shelf with no games is not shown (no empty console tab, no "Add games" tile).
- Buttons for features that are not done are not shown.
- The selected case's inner glow (`setup.css:85`) is off ("a light around the cover looks odd"). Bringing it back is
  an open question for the owner, not a default.
- Themes and sounds are skipped for now.
- Others are listed under "Deviations" in `PROGRESS.md` and in each session entry: read them before "fixing" a
  difference.

## What is left (2026-12-04)

`docs/PS5-PARITY.md` is the source. In short:
- items 6 / 8: generated back and front with Boxshelf's 9 scene kinds and the title fonts Lilita One, Bungee and
  Audiowide (`covers.js:11-66, 151-163`);
- item 7: the made back from fan art and screenshots (`renderer/img-tools.js:32-82`);
- items 21-23: search, collections, details tabs. Search and collections need text input; the PS5's on-screen
  keyboard is untested from homebrew.
