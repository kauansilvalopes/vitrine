# Working on Vitrine: runbooks

For whoever picks up the PS5 port next, a person or an AI agent. `PS5-PORT.md` is the brief: mission, hard rules,
the measured Boxshelf facts. `PROGRESS.md` is the log. `docs/PS5-PARITY.md` says what still differs from Boxshelf.
These pages are the *how*: the commands in the order they are run, and the mistakes already made. Every command
here was run on the Linux server this repository is worked on (2026-12-04).

| Page | Read it when |
|---|---|
| [build-test-preview.md](build-test-preview.md) | building, running the tests, rendering screens on the PC, PC-side tools |
| [boxshelf-parity.md](boxshelf-parity.md) | changing anything the user sees: the method, and how to compare with Boxshelf |
| [console.md](console.md) | reading from the console; deploying to it (only on the owner's word) |
| [release.md](release.md) | a GitHub release and the store catalog PR (only on the owner's word) |
| [pitfalls.md](pitfalls.md) | something fails in a strange way: errors already hit, and their fixes |

## Evidence: say where you saw it

Every claim in a report or in `PROGRESS.md` names its level. Never write a higher level than the one you reached.

1. **Unit test**: `make test` passed with the new checks.
2. **PC preview**: you rendered the screen (`.local/gl-*.png`) and looked at it. An agent that cannot see images has
   not reached this level: it lists the PNG paths for the owner instead.
3. **Console**: the owner ran it on the PS5, or the console's own log shows it. Files arriving on the console
   (a deploy) prove only that the files arrived.

## Start of a session

1. `git status -sb` and `git log --oneline -8`. The branch is `ps5-port`. Note what is uncommitted or not pushed.
2. Read `PS5-PORT.md` whole (about 210 lines). §9 describes the old Windows PC: the work now happens on a Linux
   server (see build-test-preview.md).
3. Read only the newest `PROGRESS.md` entries; the file is 800+ lines, newest at the bottom.
   `grep -n '^## 20' PROGRESS.md | tail -3` gives their line numbers; read from the third-last one to the end.
4. The next item comes from the owner's message or from `docs/PS5-PARITY.md` ("Still open").
5. Run `make test` once before changing anything (see build-test-preview.md), so any later failure is clearly yours.

## End of a session

1. `make test`: every suite says `0 failed`. `make app` ends with `Build complete`. Copy the counts.
2. `git diff --stat`, then read your own diff line by line. Do not trust your own summary of what you changed.
3. Append a `PROGRESS.md` entry (format: PS5-PORT.md §8): Done, Files, Tests run, Verified on, Deviations, Open
   questions, Next step.
4. Commit per topic, with no AI attribution (see boxshelf-parity.md for the message style). Do not push.
5. Tell the owner, in pt-BR, short: what changed, where it was verified (the three levels above), what is left,
   and what needs the owner's decision.

## Map

```
ps5/                         the PS5 app (C++20, OpenGL ES through ps5-opengl), title id PPSA99850
  sce_sys/param.json         title id, name, contentVersion (bumped only for a release)
  src/main.cpp               start-up and the frame loop
  src/app/scene.cpp          the shelf screen: drawing, input, menus, sort panel, toasts, inspect (3 400 lines:
                             grep -n and read the part you need)
  src/app/shelf.cpp          pure shelf logic: place(), sections (groupOf), letter jump, cover cache choice
  src/app/art_fetcher.cpp    downloads fronts, backs, spines and game info at run time (libretro, GameTDB, LaunchBox)
  src/app/cover_loader.cpp   decodes covers in the background: crop, frame, spine turn
  src/app/library_loader.cpp the library from the console; src/data/scan.cpp decides what is a game
  src/app/settings.cpp       saved settings (/data/vitrine/settings.json on the console)
  src/app/i18n.cpp           every user-visible string, in en, pt and es
  src/app/store.cpp          where files go: /data/vitrine on the console, .local/download0/boxshelf on the PC
  src/core/input.cpp         pad mapping and held-direction repeat
  src/data/systems.cpp       the per-system case table (ratio, depth, colours, spine band)
  src/art_codec.c            cuts back and spine out of a full cover scan
  tests/                     test_data (data layer), test_shelf (shelf logic, settings, strings, held repeat),
                             test_art (art cuts, spine layout)
  tools/                     build, tests, preview, deploy, PC tools (see build-test-preview.md)
  .local/                    PC-only files: previews, captures, the owner's listings and art (never committed)
renderer/, main/, shared/    Boxshelf itself, the reference (never changed by the port)
docs/PS5-PARITY.md           parity matrix: what differs from Boxshelf, with file:line on both sides
```
