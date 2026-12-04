# The console: reading it, deploying to it

## Who may do what

| Action | Needs the owner's word in this conversation? |
|---|---|
| Read: `/api/state`, `/appdb`, `/api/klogs`, list or download a file, `make library`, `tools/fetch-covers.py` | no |
| Build, test, `make deploy DEPLOY_DRY_RUN=1` (dry run), verify files by hash | no |
| `make deploy`, `make undeploy`, any FTP upload or delete, launching or closing an app | **yes** |
| Restart the console, firmware, jailbreak, passwords | never: the owner does these |

A question ("can you send it?") is not an order. An order from an earlier conversation does not carry over.

## Facts

- Vitrine is title `PPSA99850`. The app folder on the console is `/data/homebrew/PPSA99850/` (31 files).
- Its own data lives in **`/data/vitrine/`** and survives updates: `settings.json` (favourites, hidden games, play
  history, games moved to another shelf, sort and filter, language, last shelf and game), `covers/<key>.jpg`,
  `covers/<key>-back.jpg`, `covers/<key>-spine.jpg`, `info.tsv` (year, genre, developer, publisher, players,
  rating, overview, from LaunchBox), and the fetcher's caches (LaunchBox, GameTDB and libretro lists). A deploy never touches it.
- Elf Arsenal answers HTTP on port **6969** (it must be running). FTP is port **2121**, anonymous. The address is
  `PS5_HOST` in `ps5/.env`; it can change (DHCP). If nothing answers, the console may be asleep or restarted: ask
  the owner and do not retry in a loop.
- Read API (all GET): `/api/state` (`gameRunning`, `runningTitleId`), `/appdb` (installed titles), `/api/klogs`
  (kernel log as JSON, about 1 024 lines), `/api/fs/list?path=/data/vitrine`, `/api/fs/download?path=<file>` (whole
  file, no Range).

```
set -a; . ps5/.env; set +a
curl -s "http://$PS5_HOST:6969/api/state"
curl -s "http://$PS5_HOST:6969/api/fs/list?path=/data/vitrine"
```

## Deploy (only on the owner's word)

From `ps5/`:

1. `make test` and `make app` pass (build-test-preview.md).
2. `make deploy DEPLOY_DRY_RUN=1` shows what would be sent, and where. It must end with `Dry run complete; no
   network request was sent`; any `[deploy] [1/31]` line means it is publishing: stop. (Before 2026-12-04 the form
   `DEPLOY_DRY_RUN=1 make deploy` published for real, because `ps5/.env` sets `DEPLOY_DRY_RUN=0`; the Makefile now
   lets the environment win, but keep the variable after `make`.)
3. Vitrine must be closed: `/api/state` shows `"runningTitleId"` other than `PPSA99850`. If it is open, ask the owner
   to close it.
4. `make deploy` (it reads `PS5_HOST` from `.env`). It ends with `Deployment complete`.
   `tools/deploy.sh` uploads each file under a temporary name, then swaps it in; `eboot.bin` and
   `sce_sys/param.json` go last, so a broken run leaves the old app whole. It does **not** delete files the build no
   longer has, and it does not check hashes.
5. Check by hash, reading back every file (from `ps5/`):

   ```
   set -a; . ./.env; set +a
   cd dist/PPSA99850 && n=0; d=0
   while read -r f; do
     a=$(sha256sum "$f" | cut -d' ' -f1)
     b=$(curl -s -m 30 "http://$PS5_HOST:6969/api/fs/download?path=/data/homebrew/PPSA99850/${f#./}" | sha256sum | cut -d' ' -f1)
     n=$((n+1)); [ "$a" = "$b" ] || { d=$((d+1)); echo "DIFFERENT $f"; }
   done < <(find . -type f | sort)
   echo "checked $n, different $d"; cd ../..
   ```

   Right after a deploy: `checked 31, different 0`. Without a new deploy, `sce_sys/param.json` differs whenever
   `contentVersion` was bumped after the last deploy; that is expected. `eboot.bin` must always match. On
   2026-12-04 the build was byte-identical across rebuilds of the same code.
6. Tell the owner what was sent and what the hash check said, and what to look at. **A deploy proves the files
   arrived, not that the app works.** Only the owner opening it, or the log below, shows that.

The owner's private console notes (the local `ps5` skill, `reference/13-deploy-e-verificacao.md`), when present,
add a backup of the installed folder before a deploy and a rollback procedure. Follow them.

## After the owner opens it

- `/api/state`: `runningTitleId` is `PPSA99850` while it runs; if it went back to the home screen, it crashed.
- `/api/klogs`: look for Vitrine's lines, e.g.
  `curl -s "http://$PS5_HOST:6969/api/klogs" | python3 -c "import sys,json; [print(l) for l in json.load(sys.stdin) if 'vitrine' in str(l).lower() or 'PPSA99850' in str(l)]"`.
  `store: /data/vitrine (direct)` means the app can write its data where it should. Memory and crashes show here.
- `/api/fs/list?path=/data/vitrine/covers` shows the art run filling up (first run after an update that adds a kind
  of art: about one download per game).
