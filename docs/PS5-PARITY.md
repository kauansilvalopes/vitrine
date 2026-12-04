# Vitrine (PS5) vs Boxshelf — parity matrix

Written 2026-12-04 from a read of both code bases (Boxshelf = this repository's `renderer/`, `main/`, version
1.82.0-beta.11; Vitrine = `ps5/src`) and from side-by-side captures: Boxshelf running in headless Chromium with
`renderer/mock.js` (`ps5/.local/ref/bs-*.png`) and Vitrine's PC preview with the owner's real library and the box art
the app downloaded on the console, copied read-only (`ps5/.local/gl-real-*.png`, before: `ps5/.local/before/`).
Nothing under `.local/` is committed.

Ordered by visual / UX impact. Effort: S (hours), M (a day), L (several days). "Plan" = the order of the work in
PROGRESS.md's 2026-12-04 entry; "—" = not planned in this round (reason in the last column).

## 1. Case art (front, back, spine)

| # | Feature | Boxshelf | Vitrine today | Difference | Effort | Impact | Plan |
|---|---|---|---|---|---|---|---|
| 1 | Real back on the selected case | `app.js:451-462` `ensureBack(onlyReal)`: the real back is attached to the selected case 380 ms after it lands, and on every flip | `scene.cpp:1169-1182` asks for the back only once the case is flipped, after up to 27 fronts | Flip shows the made-up back first; moving cancels it | S | Very high | 1 |
| 2 | Back kept in memory | covers in the DOM, no shared LRU | `scene.cpp:1190-1208`: `id|back` keys match no game, so they get distance 2^20 and are evicted first once more than 32 covers are kept | On big shelves (PS2 105, PS1 88) a back is evicted the frame it arrives and decoded again forever: **the made-up back is all the owner sees** | S | Very high | 1 |
| 3 | Back in Inspect | `app.js:1316` passes the real back; with none, plain case plastic (`inspect3d.js:228-310`) | `scene.cpp:1794-1797` uses it only if already in memory; R3 resets the flip (`scene.cpp:850`), so it is never requested | Inspect's back plate is plain plastic even when the back is on the console | S | High | 1 |
| 4 | Back priority | downloaded / user art wins (`main/scanner.js:188-211`) | `library_loader.cpp:196-198` uses the downloaded back only when no emulator back is set; Porpoise backs are set without an existence check (`cover_index.cpp:229-231`) | a missing Porpoise `.back.png` hides a downloaded back and blocks its download | S | Medium (GC/Wii) | 1 |
| 5 | Real spine art | `covers.js:596,665` fetches front, back, **spine**, disc by default: LaunchBox `Box - Spine`, `Box - Full` cut, GameTDB full cover cut (GC/Wii/Switch/3DS), else a made spine; drawn with `object-fit:fill` on both sides (`setup.css:81,474,476`) | spines are always generated (band + title, `scene.cpp:1453-1548`); PS5SX2 spines (`cover_spine`) are never drawn; the GameTDB full covers the app already downloads are cut for the back only (`art_fetcher.cpp:371-435`) | the shelf is mostly spines: Boxshelf shows the real ones | L | Very high | 2 |
| 6 | Generated back (no back anywhere) | `covers.js:151-163` drawBack: gradient, band, title in Lilita One / Bungee / Audiowide, 4 screenshots of **9 scene kinds** (`covers.js:11-66`), overview, 5 info rows | `scene.cpp:1323-1419`: same layout, one scene kind (sky, sun, hills), title in Lexend | scenes and title face | M | Medium | 4 |
| 7 | Made back (`-backmade.jpg`) | `img-tools.js:32-82`: blurred fan art, band, gameplay screenshot, title, overview, bottom bar (ESRB, players, publisher · year); made after the art run when no back exists | none | needs LaunchBox screenshots + fan art per game | L | Medium (≈35 of the owner's 243 games) | — next round |
| 8 | Generated front | `covers.js` drawFront: scene art + title | `scene.cpp:1559-1632`: hue gradient + title | scene missing | M | Low (few made-up fronts left) | 4 |
| 9 | Selected-case inner glow | `setup.css:85` `inset 0 0 22px -4px var(--glow)` | removed after the owner's "a light around the cover looks odd" (PROGRESS 2026-11-10) | owner's decision | S | Low | — ask the owner |
| 10 | Dim / film fade | `style.css:95-100` `.dim` opacity .34, transition .45s | `scene.cpp:1727` dim switches instantly | the new selection pops | S | Low-medium | 5 |
| 11 | Reflection | `setup.css:108` front only (`box-reflect`), plus a floor strip under every box (`setup.css:122-123`) | `scene.cpp:1756-1765` mirrors the whole selected box, no strips under the others | small | M | Low | — |
| 12 | Per-system case table | `app.js:11-28`, `systems-extra.js:5-34` | `systems.cpp:86-109` identical (custom label APP and Others wording are the owner's decision) | none | — | — | — |

## 2. Organisation and navigation

| # | Feature | Boxshelf | Vitrine today | Difference | Effort | Impact | Plan |
|---|---|---|---|---|---|---|---|
| 13 | Section jump follows the sort | `app.js:126-135` groupOf (letters, years, genres, "This week", "5–20 h", "★ 4+"), `app.js:762-771`; long labels in a smaller flash | `shelf.cpp:105-136` first letter only, whatever the sort | L1/R1 is useless with year / genre / play-time sorts | S | High | 3 |
| 14 | Count line | `app.js:745-748`: "5 of 24 games · favorites · by year" | `scene.cpp:1858-1862`: "24 GAMES" | no hint that a filter / sort is on | S | Medium | 3 |
| 15 | Sort & filter panel | `app.js:186-196`, `index.html:71-76`, `style.css:415-424`: "Arrange your shelves", two chip rows applied live, ↑↓ row, ←→ value, foot "N games on X · L1 / R1 jump between sections"; G / hold Options | rows inside the quick menu; hold ☰ opens the menu on Sort (`scene.cpp:899`) | different screen | M | Medium-high | 3 |
| 16 | Held-direction speed | `app.js:3716`: first step, then 320 ms, every 110 ms, 75 ms after 700 ms, 45 ms after 1400 ms | `core/input.hpp:121-122`: 350 ms then a flat 110 ms | a 105-game shelf takes ~11 s to cross | S | High (big shelves) | 3 |
| 17 | Bump at the shelf's ends | `app.js:760` 10 px nudge, 120 ms | nothing | no feedback at the end | S | Low-medium | 3 |
| 18 | Restore position | `app.js:64-65, 3954-3961` last shelf + game saved and restored | always starts on the first shelf | every start loses the place | S | Medium-high | 3 |
| 19 | Stray folders as games | `main/scanner.js:95-111,310`: a Wii U game needs `code/*.rpx` | `scan.cpp:395-425`: every folder in a folder root is a game | the owner's Wii U shelf shows a game called "covers" (PS5-ECAM's folder) | S | High (visible bug) | 3 |
| 20 | Hide with Undo | `app.js:4064-4082` toast "Hidden: X" with Undo for 6 s | hidden at once, undo only through Menu → Hidden games | | S | Low-medium | 3 |
| 21 | Search ("Find a game") | only in beta.12+ (release notes), not in this source | none | needs text input (PS5 on-screen keyboard untested) | M | Medium | — next round |
| 22 | Collections | `app.js:216-223`, `settings.js:1179-1207` | none (needs text input) | | M | Medium | — next round |
| 23 | Details tabs (Overview / Media / Your copy), back in Your copy | `app.js:883-956` | one page, no tabs, chips for front / back | | M | Medium | — next round |
| 24 | Attract mode, dim screen | `app.js:3155-3180, 4018-4047` | none | | S-M | Low | — |
| 25 | Surprise reel | `app.js:2452-2520` | L3 jumps to a random game (owner dropped the tile) | | M | Low | — |
| 26 | Museum | `museum.js` | dropped by the owner | | L | — | — |
| 27 | Settings screen, themes, sounds | `settings.js`, `themefx.js`, `sound.js` | quick menu rows only; Spectrum only; no audio layer | | L | Medium | — |

## 2b. Done on 2026-12-04 (PC preview and tests; none of it seen on the console yet)

| # | Commit | What |
|---|---|---|
| 1-4 | `aa14c53` | real back asked 380 ms after landing, kept by the cache, in Inspect too; downloaded backs win; Porpoise backs only when listed |
| 5 | `6c43f27` | real spines (LaunchBox Box - Spine, GameTDB / LaunchBox full-wrap cut), stretched over the side; 209 of 225 on the owner's library (PC run) |
| 19 | `2b7e827` | emulator data folders ("covers"...) and Wii U update / DLC folders are not games; a game folder and its loose file of the same title are one box (owner's Switch shelf 16 -> 8) |
| 16, 17 | `ceca9fc` | held left / right speeds up (320 / 110 / 75 / 45 ms); the case nudges at the ends |
| 13, 14 | `56818c1` | L1 / R1 sections follow the sort (groupOf), long labels flash smaller; count line "5 OF 24 GAMES · FAVORITES · BY YEAR" |
| 18 | `bc85a07` | opens on the last shelf and game |
| 20 | `1aaa5fc` | hide shows "Hidden: X" with Square Undo for 6 s; the shelf lands on the neighbour |
| 15 | `8b51545` | "Arrange your shelves" panel (hold Options) |
| 10 | `d14ad27` | side-case dim fades over .45 s |

Still open: 6 / 8 (generated back and front: the 9 scene kinds and the title fonts Lilita One / Bungee / Audiowide,
which the app does not ship yet), 7 (made back), 9 (inner glow: the owner's call), 11, 21-27.

## 3. Already at parity (checked in this round)

`place()` and the case window (`shelf.cpp:287-295` = `app.js:379-397`), slide / flip / sheen / halo timings,
tab capsule with gliding pill, L2/R2 and D-pad ↑↓ wrapping through shelves, Home shelf (12 recent + favourites,
each case in its own console's box), favourites (hold △, heart), sort keys and filters (`scene.cpp:518-653` =
`app.js:118-176`), hidden games, the launch screen, the per-system style table, glare / rim film / sheen / rounded
corners / spine band and title.

## 4. Where the back comes from (for the owner)

Boxshelf's sources, in order (`main/covers.js:709-768`): LaunchBox Games Database `Box - Back` (English-only box
regions first), the Super Mario Wiki (Switch 2), the back cut out of GameTDB's full cover scan (Switch / 3DS by
title, GameCube / Wii by disc id in its Art Studio), and a made back. Vitrine already downloads from the same public
sources **on the console, at run time** (`art_fetcher.cpp`), into `/data/vitrine/covers/<key>-back.jpg`; on
2026-12-04 the owner's console held 208 backs for 243 games. Nothing copyrighted is ever committed; the PC tool
`ps5/tools/boxshelf_covers.py` (the counterpart of Estante's `ps5_covers_sync.py`) can also send LaunchBox backs
from a PC with `upload-covers.py`, only on the owner's word.
