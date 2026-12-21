# Fork Releases (MuCuto)

This fork (`crazyfree/MuOnlineClient`) builds the MuCuto client on top of tagged upstream releases of
[sven-n/MuMain](https://github.com/sven-n/MuMain), like the OpenMU server fork.

## Versions

`v<upstream version>-cf.<n>`, for example `v1.51.0-cf.1`:

- `<upstream version>` is the upstream tag the release is built on.
- `cf.<n>` counts this fork's releases on that base, from 1. It goes back to 1 when the base moves to a newer
  upstream tag.

Player Release refuses a version without `-cf.<n>`, so a fork release never takes the name of an upstream tag.

The installers before this scheme were `client-v1.0.0` to `client-v1.0.3`, built from `feat/vietnamese-locale`.

## Branches

- `main`: what players get. Every release is built from it.
- `cf/v<upstream version>`: when the base moved to a new upstream tag, the tag plus every fork change, one commit each,
  merged into `main` once it is green.
- Fork changes go in through pull requests into `main`, so CI checks them (`ci.yml` runs on `main` only).
- Fixes meant for upstream branch from `upstream/main` and are proposed there on their own.

## Moving to a newer upstream tag

1. `git fetch upstream --tags`
2. Merge the tag into `main` in a pull request (`git merge v1.52.0`), resolving conflicts once, there.
3. When CI is green, release `v1.52.0-cf.1`.

## Releasing

1. CI green on the commit to release.
2. Actions > Player Release > Run workflow, from `main`: version `<upstream>-cf.<n>`, and the server, locale and data
   language of the last release. It always builds `main`, the commit the run was started on, and refuses to run from
   another branch.
3. The workflow writes the notes: how to install, the commit it was built from, and every change since the previous
   player release, the newest `v<upstream>-cf.<n>` (the Android app's `android-v*` releases don't count)
   (`.github/player-release/release_changes.py`): each commit under Features (`feat`), Fixes (`fix`) or Other,
   with its link, and the upstream tag's new commits as one counted line. The notes never name the server's address
   or port; the installer carries them.
4. Add the release to the log below, in plain words for players.

## Downloads on Cloudflare R2

Both release workflows also put the download in the Cloudflare R2 bucket players download from, after the GitHub
release is out (`.github/scripts/upload-to-r2.sh`):

| Workflow | Versioned file | Always the newest |
| --- | --- | --- |
| Player Release | `downloads/MuCuto-Setup-<version>.exe` | `downloads/MuCuto-Setup-latest.exe` |
| MU Cuto Android (releases only) | `downloads/android-v<version>.apk` | `downloads/android-latest.apk` |

A website can link the "latest" files: they change with every release and are cached for 5 minutes. The versioned
files never change. The run's summary lists the links.

It needs these repository secrets (Settings > Secrets and variables > Actions):

- `R2_ACCOUNT_ID`: the Cloudflare account ID (R2 overview page).
- `R2_ACCESS_KEY_ID`, `R2_SECRET_ACCESS_KEY`: an R2 API token with Object Read & Write on the bucket.
- `R2_BUCKET`: the bucket's name.

Optional repository variable `R2_PUBLIC_URL`: the bucket's public address, e.g. `https://download.example.com`, only
to show full links in the run's summary. Without the secrets the upload is skipped with a warning, and the GitHub
release still goes out.

To upload a release that is already published, without building it again, run the **Upload a release to R2**
workflow with its tag (`v1.51.0-cf.3` or `android-v1.3.19`, uploaded as `downloads/android-v1.3.19.apk`). Turn off "Also make it the latest download" for an older
release, so the latest file keeps pointing at the newest one.

## Release log

### v1.51.0-cf.3

Previous release: `v1.51.0-cf.2` (`fbd5b1f8a`). Built from `main` at `a852f9a15`. Base: upstream `v1.51.0`, unchanged.
50 commits (not counting merges), plus 4 merges: pull requests #7, #8, #9 and #10. Pull request #8 carries 34 upstream
fixes made after `v1.51.0`, picked one by one.

**Features**
- After logging out, signing back in works without restarting the game (`1dda73708`).

**Fixes**
- Chaos Weapon combination: the Chaos Machine asks for an excellent weapon or armour of level +4 or higher with a +4
  option or higher, as the server requires (`bf812ca8c`).
- MU Helper: the skill list shows over the party list, so skills can be picked in a party (`f67b1d8bf`); the
  Summoner's Drain Life can be an attack skill (`15f085ec7`); the Helper starts again after a reconnect and stops in a
  safe zone (`f6c47c401`); Attack Increase Mastery is cast as a buff (`ecd667f26`); Expansion of Wizardry is no
  longer looked for on party members (`d295d5f94`); a refused combo step gives its turn to the next skill
  (`a30af1c26`); the long range counterattack no longer leaves monsters in range (`8961739f1`).
- Trade: the confirm button waits 1.5 seconds after a change instead of 6 (`b5f7d95c8`); the change warning only for
  the Jewel of Guardian, the Cape of Lord and the Horn of Fenrir, not every item after them (`3987a3e60`,
  `c7c4c4778`).
- Friends: the chat server port comes from config.ini (`53a35e62e`); no friend request to your own character
  (`20d3c4354`).
- Skills: Beast Uppercut no longer crashes the game (`6c5097f19`, `0179b7f46`); Chain Drive and Killing Blow play
  their blows and sounds without a target in view (`e1840f661`); Summoner casts keep the caster's own skill and colour
  (`2afd7e0d4`, `dbad3e5b6`, `0199d96cb`); Berserker Proficiency counts as the Berserker buff (`0cabc403d`); the skill
  list is replaced whole when a new one arrives (`10ee89fb0`); key 1 selects its skill right after entering the game
  (`46e0ad18c`); the master skills read only the rows the server sent (`49c978412`).
- Items: dropped items keep their sockets (`cd4868205`); the drop preview shows what the release really drops
  (`a3aecb745`); the vault's list replaces what its grids showed (`770c8fa9a`).
- A mounted character can't walk while teleporting (`93bea5df4`); the guild mark editor shows the colours the mark
  draws (`19feb022c`); an event category of the cash shop starts on its first page (`5da2287bf`); the old message
  box's middle is tiled, not stretched (`fc39083a2`); a frame whose vertices didn't reach the GPU draws nothing
  (`93f6d3b5d`).

**Other**
- Faster rendering: the Enhanced look's lit shaders skip unused shadow and light work (`afcbf09c4`); unchanged
  skinned uniforms are skipped again (`209d711e7`).
- Trade warning rule moved to GameLogic with tests (`06123c0fa`, `cc82f98bb`); friend request moved out of the UI
  (`90d52a054`); formatting (`c030688b8`, `e79a316a4`).
- Player Release: always builds `main` (`e19d8ac6a`); the notes start from the previous player release, not the
  Android app's (`8603a73b0`); the cf.2 log entry (`e81fe55fc`).
- MU Cuto Android and iOS builds in CI (`8097cfec9`, `314722eee`, `59a867696` reverted by `b801a90f9`, `b64bedb04`,
  `feb9dfad3`, `22fd2df18`, `294178eaf`). Not in the Windows client.

### v1.51.0-cf.2

Previous release: `v1.51.0-cf.1`. Built from `main` at `fbd5b1f8a`. Base: upstream `v1.51.0`, unchanged.

**Features**
- Party members on the map are orange diamonds, 13 px, named when pointed at anywhere on them (`017006918`).

**Fixes**
- Closing Jerint the Assistant's or the Illusion Temple entry window closes the NPC dialog on the server. Before,
  a click on Jerint left every item use, potions included, refused until relog (`f671541b0`).

**Other**
- The player release notes list the changes since the previous release and no longer show the server's address
  (`7b8f48e6c`).

### v1.51.0-cf.1

Previous release: `client-v1.0.3` (`64802fbb4`, on upstream at `f1ea9866e`). Base: upstream `v1.51.0` (`87d5465d3`).

**Upstream**
- Upstream from `f1ea9866e` to `v1.51.0`: 66 commits (123 with merges), 48 pull requests. Among them: rendering and post-processing
  fixes and extension points, camera zoom options (longer zoom-out, Ctrl + wheel), gamble shop fixes, `/dance`,
  keypad Enter, buff and inventory fixes.

**Features**
- Show the names of the players in sight: Options > Gameplay > Show Player Names (F7), and F7 in game (`62f46f446`).
- Party members on the map (Tab): a green dot each, live in sight, dimmed at the last known position out of sight
  (`ae2fd2708`).

**Fixes**
- The party members' HP bars show over their heads again (`50fb17159`).

**Other**
- Formatting of the party changes (`16729cac8`).
- Player Release: versions `<upstream>-cf.<n>`, tagged `v<version>`, built from `main` by default.
- OpenMU server image: Vietnamese server messages (`7f858b925`), new characters start with 100,000 Zen
  (`197877e88`). Server only; not in the client.

**Carried over from client-v1.0.3, rebuilt on v1.51.0**
- Vietnamese UI language, data language and texts (`d67df85b0`, `ef171a677`, `c5518eeaa`, `b508d78e1`, `88f805f97`,
  `841d8aedf`, `8e5df634f`, `204bc6242`, `ea653484a`).
- Player Release workflow, with this server's list and the Vie data language (`095e4305a`, `afe1d67ac`, `df4999803`);
  OpenMU server image build (`157924a66`).
