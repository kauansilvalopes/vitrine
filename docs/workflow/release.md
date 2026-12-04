# Release and store catalog PR

**Only when the owner says so** ("sobe", "release", "push", "abre o PR"). The two always go together: a GitHub
release on `kauansilvalopes/vitrine`, then a pull request to the Prospero Store catalog
(`darkxex/ps5-homebrew-catalog`) that points the store at it.

No AI attribution anywhere: commits, release notes, PR text.

If your tools block `git commit` / `git push` (the owner's local agent setup does), prepare everything, then give the
owner the exact commands to run. Run the `gh` steps only after the owner said to release in this conversation.

## Version numbers

- App version `X.Y.Z`, tag `ps5-vX.Y.Z`, release title `Vitrine X.Y.Z`.
- `contentVersion` in `ps5/sce_sys/param.json` is `01.<Y, 3 digits>.<Z, 3 digits>`: 0.4.2 is `01.004.002`, 0.5.0 is
  `01.005.000`.
- New features: raise Y (0.5.0 to 0.6.0). Fixes only: raise Z (0.5.0 to 0.5.1).
- The last release: `gh release list --repo kauansilvalopes/vitrine --limit 3`.

```
V=0.5.1; CV=01.005.001; OLD=0.5.0          # fill in
```

## 1. Bump, test, build

```
sed -i "s/\"contentVersion\": \"[0-9.]*\"/\"contentVersion\": \"$CV\"/" ps5/sce_sys/param.json
grep contentVersion ps5/sce_sys/param.json
cd ps5 && make test && make app && cd ..          # with the Mesa variables exported (build-test-preview.md)
unzip -Z1 ps5/dist/PPSA99850.zip | grep -vc '/$'                                  # 31
unzip -p ps5/dist/PPSA99850.zip PPSA99850/sce_sys/param.json | grep contentVersion  # the new one
sha256sum ps5/dist/PPSA99850.zip
```

## 2. Log, commit, push, tag

Append to `PROGRESS.md`:

```
## YYYY-MM-DD — release ps5-vX.Y.Z

Owner: "<the owner's words>". contentVersion 01.0YY.0ZZ; tests (data N/0, shelf N/0, art N/0, list-library,
preview smoke) and `make app` pass. Tag ps5-vX.Y.Z, release "Vitrine X.Y.Z", Latest, `PPSA99850.zip` (31 files),
SHA-256 <sha>.
- **Contents:** <one line per change>.
- **Catalog:** PR to darkxex/ps5-homebrew-catalog, `apps/PPSA99850.json` only.
```

Then (the owner runs these if your tools cannot):

```
git add PROGRESS.md ps5/sce_sys/param.json
git commit -m "Vitrine $V (contentVersion $CV)"
git push origin ps5-port
git tag ps5-v$V && git push origin ps5-v$V
```

## 3. GitHub release

Write the notes for players, in English, in a file outside the repo (e.g. `/tmp/notes.md`). Use the style of the
earlier releases (`gh release view ps5-v$OLD --repo kauansilvalopes/vitrine`):

```
## What's new

- **<The change as the player sees it>.** <One or two sentences.>
  - <Detail, e.g. what the first run after the update does.>

Tested on a PS5. <What is still missing, honestly.>

SHA-256 of `PPSA99850.zip`: `<sha>`
```

Write "Tested on a PS5" only if the owner ran this build or the same code on the console.

```
gh release create ps5-v$V ps5/dist/PPSA99850.zip --repo kauansilvalopes/vitrine \
  --title "Vitrine $V" --notes-file /tmp/notes.md --latest
gh api repos/kauansilvalopes/vitrine/releases/latest \
  --jq '{tag_name,draft,name,assets:[.assets[]|{name,state,size,digest}]}'
```

The second command must show the new tag, `"draft":false`, asset `state` `uploaded`, and a `digest` equal to
`sha256:<your local sha256sum>`.

If `gh release create` fails with a timeout, it deletes its own half-made draft. Check with the second command, then
run the create again (the tag is already pushed; that is fine).

## 4. Catalog PR (Prospero Store)

The record is `apps/PPSA99850.json` in `darkxex/ps5-homebrew-catalog`. The PR comes from the owner's fork
`kauansilvalopes/ps5-homebrew-catalog`, the account that owns the record's `source_repo`. Change
only that file, and only four fields: `version`, `artifact_url`, `sha256`, `icon_url`.

```
SHA=<new sha256>; OLD_SHA=<sha256 in the current record>
cd /tmp && rm -rf catalog
gh repo clone kauansilvalopes/ps5-homebrew-catalog catalog -- --depth 50   # adds remote "upstream" = darkxex
cd catalog && git fetch --depth 50 upstream main
git checkout -b vitrine-$V upstream/main
cat apps/PPSA99850.json                                     # read the current record; OLD_SHA comes from here
sed -i -e "s#ps5-v$OLD#ps5-v$V#g" -e "s#$OLD_SHA#$SHA#" apps/PPSA99850.json
python3 -c "import json; json.load(open('apps/PPSA99850.json'))" && git diff   # exactly 4 lines change
curl -sI "https://raw.githubusercontent.com/kauansilvalopes/vitrine/ps5-v$V/ps5/sce_sys/icon0.png" | head -1   # 200
curl -sIL "https://github.com/kauansilvalopes/vitrine/releases/download/ps5-v$V/PPSA99850.zip" | grep -E '^HTTP' | tail -1  # 200
```

Commit with the same author as the earlier Vitrine catalog PRs (see
`gh api 'repos/darkxex/ps5-homebrew-catalog/commits?path=apps/PPSA99850.json&per_page=2' --jq '.[].commit.author'`),
then push to the fork (the owner runs these if your tools cannot):

```
git add apps/PPSA99850.json
git -c user.name="<name>" -c user.email="<email>" commit -m "Vitrine (PPSA99850) ps5-v$V"
git push origin vitrine-$V
```

PR text (`/tmp/pr.md`), the same shape as #1251 and #1626:

```
Updates the Vitrine record (`apps/PPSA99850.json`) from `ps5-vOLD` to `ps5-vNEW`.

- <What is new, one line.>
- Release: https://github.com/kauansilvalopes/vitrine/releases/tag/ps5-vNEW
- `sha256` is the digest GitHub reports for `PPSA99850.zip`; `icon_url` is pinned to the tag.
- Only `apps/PPSA99850.json` changes, from the account that owns `source_repo`.
```

```
gh pr create --repo darkxex/ps5-homebrew-catalog --base main --head kauansilvalopes:vitrine-$V \
  --title "Vitrine (PPSA99850) ps5-v$V" --body-file /tmp/pr.md
gh pr view <number> --repo darkxex/ps5-homebrew-catalog --json state,mergeable,files --jq '{state,mergeable,files:[.files[].path]}'
```

The check must show `OPEN` and only `apps/PPSA99850.json`. The catalog maintainer merges it; nothing more to do.

## 5. Close the log

Add the PR number to the release entry in `PROGRESS.md` (`darkxex/ps5-homebrew-catalog#<n>`), then commit
`PROGRESS: release ps5-v$V and catalog PR #<n>` and push `ps5-port`. Tell the owner, in pt-BR: the release link, the
PR link, the SHA-256, and anything that went wrong on the way.
