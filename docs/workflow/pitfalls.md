# Pitfalls already hit (and the fix)

## Building and tests

- **Exit 139 in the preview step or in `make test`.** The NVIDIA EGL segfaults: export the Mesa variables
  (build-test-preview.md) in the same shell.
- **UBSan "left shift of negative value" in `stb_image_write`.** Harmless in that library: `art_codec.o` is built
  with `-fno-sanitize=shift-base` in `tools/test-boxshelf.sh`. Do not turn the check off for other files.
- **`-Werror`**: an unused parameter or variable fails the tests. Fix the warning; do not drop the flag.
- **A C string escape ate the next letter.** `"\xc3\xada"` parses `\xada` as one escape. Split the literal:
  `"\xc3\xad" "a"` (`src/app/i18n.cpp`).
- **Host tools: undefined `hui::sys::log`.** Link `tools/gl_host_platform.cpp`. Never glob objects from
  `build/host`: it holds the toolchain's own `self_container.o`, which breaks a host link. Use your own folder
  (`build/fetch-host`).
- **`list-library` takes options first**: `list-library --json .local/listings`, not the other way round.
- **Shelf order in tests**: shelves follow Boxshelf's console order (`main/systems.js`), so Switch comes before PS2.
  Read the order in `src/data/systems.cpp` before asserting it.
- **Test pictures for the full-wrap cut**: the cut looks for the two folds inside fixed windows. A strong line
  inside a window wins, in Boxshelf too. Keep test stripes in the middle of the spine (`tests/test_art.cpp`).

## Art

- **Spines looked cropped (Switch).** `decode_cover_rect` center-crops to the face. Spine pictures are stretched
  over the whole side, as Boxshelf's `object-fit: fill` (`setup.css:475`): they use `decode_cover_fill`.
- Spines follow the "Box backs" setting. For a spine, the GameTDB full wrap is tried before LaunchBox, since one
  download gives both back and spine.
- An art download that found nothing is retried only after 7 days (`kMissDays`, list in `<store>/misses.txt`),
  unless the user asks from the menu (Box art: find what is missing, or download everything again;
  `src/main.cpp:78-90`), which retries the misses at once.

## Boxshelf captures

- **Boxshelf opens on its setup wizard.** The mock needs `shelf=1` (the capture tool's default query).
- **Headless Chromium's default viewport is 1904x985.** The capture tool forces 1920x1080 through DevTools; keep it.
- **`setup.css` overrides `style.css`** for the shelf (title strip, halo, floor, no white rim). Measure from what
  the browser shows, or read both files.

## Console

- **`param.json` differs after a hash check** while `eboot.bin` matches: `contentVersion` was bumped after the last
  deploy. Not a failed deploy.
- **No answer on port 6969**: the console is asleep, restarted (the owner must redo the jailbreak), or has a new
  address (DHCP). Ask the owner; do not loop.
- **A "dry run" that published.** `DEPLOY_DRY_RUN=1 make deploy` deployed for real (2026-12-04): `ps5/.env` sets
  `DEPLOY_DRY_RUN=0` and Make's `-include .env` overrode the environment. The Makefile now keeps a dry run asked
  for in the environment; write it as `make deploy DEPLOY_DRY_RUN=1` anyway, and read the output: a dry run ends
  with `Dry run complete; no network request was sent`. The owner's console notes (`ps5` skill, reference/13)
  still show the old form.
- **FTP "226 File deleted"** on a delete is success.
- **An emulator can have more than one title id.** ProsperoEden is `PPSA99008`, its rebuild ("Mirror") is
  `PPSA99016`; the owner's console has only the rebuild, and opening an id that is not installed fails with the PS5's
  "could not start". Check `/appdb` before trusting an id from PS5-PORT.md §5; `emulator_app(system, installed)` in
  `src/data/scan.cpp` picks the installed one.
- **A folder in a listing may be empty.** The listings are one level deep. On the owner's HD every Switch game is an
  empty folder plus a loose `.nsp` of the same name (the rebuilt Eden wants the files loose). Before relying on a
  folder, list it (`/api/fs/list?path=<folder>`).

## GitHub

- `gh release view --json isLatest` does not exist. Use `gh api repos/kauansilvalopes/vitrine/releases/latest`.
- `gh release create` can time out on the upload. It removes its own draft; check, then run it again.
- Older release assets show `digest: null` in the API. New uploads have `sha256:<hex>`: compare it with the local
  `sha256sum`.

## Git

- **Splitting one file's changes into several commits**: `git apply --unidiff-zero` put hunks at the wrong lines.
  Stage with `git add -p` (interactive: the owner), or commit whole files.
- Each commit must pass `make test` on its own tree. Test before committing, not only at the end.
- **`PROGRESS.md` has mixed line endings** (older entries CRLF, newer LF). A script that reads and rewrites the
  whole file as text (Python `read_text` / `write_text`) turns every CRLF into LF and the diff shows ~1 000 changed
  lines. Append with `cat >> PROGRESS.md <<'EOF'` or edit with `sed -i`, and check `git diff --stat` before committing.

## Working habits that cost time before

- Reading a 3 000-line file whole on a small context: `grep -n` first, then read the part.
- Claiming a screen matches Boxshelf without looking at both pictures.
- Trusting your own summary of a long session: the diff and the test output are what count.
- Retrying the same failing command: after two or three tries, read the real output again and question the premise.
