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
   another branch. The server is the address the game connects to, not the website's name: the website's proxy passes no
   game traffic. The run stops when no connect server answers there.
3. The workflow writes the notes: how to install, the commit it was built from, and every change since the previous
   player release, the newest `v<upstream>-cf.<n>` (the Android app's `android-v*` releases don't count)
   (`.github/player-release/release_changes.py`): each commit under Features (`feat`), Fixes (`fix`) or Other,
   with its link, and the upstream tag's new commits as one counted line. The notes never name the server's address
   or port; the installer carries them.
4. Add the release to the log below, in plain words for players.

## Downloads on Cloudflare R2

Both release workflows also put the download in the Cloudflare R2 bucket players download from, after the GitHub
release is out (`.github/scripts/upload-to-r2.sh`):

| Workflow | File in the bucket |
| --- | --- |
| Player Release | `downloads/MuCuto-Setup.exe` |
| MU Cuto Android (releases only) | `downloads/android-v<version>.apk` |

The Windows installer has one fixed name and each release replaces it, so the bucket holds a single copy and the
download link never changes. It is served with `no-cache`, so nobody gets an old one from a cache. The versioned
installers stay on the GitHub releases. An Android APK keeps its versioned name and never changes once uploaded. The
run's summary lists the link.

It needs these repository secrets (Settings > Secrets and variables > Actions):

- `R2_ACCOUNT_ID`: the Cloudflare account ID (R2 overview page).
- `R2_ACCESS_KEY_ID`, `R2_SECRET_ACCESS_KEY`: an R2 API token with Object Read & Write on the bucket.
- `R2_BUCKET`: the bucket's name.

Optional repository variable `R2_PUBLIC_URL`: the bucket's public address, e.g. `https://download.example.com`, only
to show full links in the run's summary. Without the secrets the upload is skipped with a warning, and the GitHub
release still goes out.

To upload a release that is already published, without building it again, run the **Upload a release to R2**
workflow with its tag (`v1.51.0-cf.3` or `android-v1.3.19`,
uploaded as `downloads/android-v1.3.19.apk`). A Windows tag replaces `downloads/MuCuto-Setup.exe`, so use the newest
one, unless you mean to put an older release back.

## Launcher and automatic updates

Players start the game with the MU Cuto launcher (`MuCuto.exe`), which updates the game before it starts it, and
itself. Its code is the fork [crazyfree/mumain-launcher](https://github.com/crazyfree/mumain-launcher) of
nolt/mumain-launcher: MU Cuto branding, a Vietnamese UI with a switch to English, and the player folder
`%APPDATA%\MuMain\MuCuto` the client already used. It is built and released from this repository:

| Workflow | What it publishes |
| --- | --- |
| **Launcher Release** (version, e.g. `1.0.0`; launcher branch, default `main`) | GitHub release `launcher-v<version>` with `MuCuto.exe`; `patch/MuCuto.exe` and `patch/launcher.json` in the bucket. Running launchers update themselves on their next start. |
| **Player Release** | Also the game update: `patch/version.json` (every game file with its SHA-256) and the files that changed since the bucket's last `version.json`. The installer carries the newest launcher release, its shortcuts start the launcher, and it lets the players' accounts write to the game folder. |

The launcher reads `<R2_PUBLIC_URL>/patch/version.json` and `<R2_PUBLIC_URL>/patch/launcher.json`; Launcher Release
builds that address into the launcher from `R2_PUBLIC_URL` (a secret or a variable), so a launcher built before a
change of the bucket's address keeps the old one. The patch files keep their names and are served with
`Cache-Control: no-cache`. Release a launcher before the first Player Release that should carry it: without a
launcher release, the installer is the one of before and nothing updates itself.

Players who installed before the launcher run the next installer once; from then on the launcher updates the game.
Their settings stay: the launcher points the client at the same `%APPDATA%\MuMain\MuCuto` folder.

## Release log

### v1.51.0-cf.8

Previous release: `v1.51.0-cf.7` (`329e8275d`). Built from `main` at `5aac4d8d3`. Base: upstream `v1.51.0`, unchanged.
3 commits (not counting merges), plus 2 merges: pull requests #23 and #24. The macOS CI build of #24 did not run (no
GitHub macOS runner was free); Windows and Linux built and passed their tests.

**Fixes**
- A Rage Fighter on a Uniria or Dinorant, or on a Fenrir with only the right glove, waits for each swing to end before
  the next attack, and the Uniria's swing follows the attack speed. The server took the attacks before for a speed hack
  (`9f95561f3`).
- A hit that stops a walking character is reported to the server, which walked on before. The character is no longer
  pulled back at the next walk, nor taken for a speed hack (`0e7fcb7e8`).

**Other**
- The cf.7 entry of this log (`07a7dec5b`).

### v1.51.0-cf.7

Previous release: `v1.51.0-cf.6` (`849f1b42a`). Built from `main` at `329e8275d`. Base: upstream `v1.51.0`, unchanged.
4 commits (not counting merges), plus 3 merges: pull requests #20 (with #18), #21 and #22. The macOS CI build of #22 did
not run (no GitHub macOS runner was free); Windows and Linux built and passed their tests.

**Fixes**
- New players see the server list again: cf.6 shipped a server address where no game server answers. Players who
  started on cf.6 have it corrected at the next start (`8c5b97838`).

**Other**
- Player Release stops when no connect server answers at the given address, and has no default address (`8c5b97838`).
- The installer has one fixed name in the download bucket, replaced by each release (`e481e89fa`).
- The cf.5 and cf.6 entries of this log (`bd3914777`, `2e47ef0db`).

### v1.51.0-cf.6

Previous release: `v1.51.0-cf.5` (`981fdba2a`). Built from `main` at `849f1b42a`. Base: upstream `v1.51.0`, unchanged.
1 commit (not counting merges), plus 1 merge: pull request #19. The macOS CI build of #19 did not run (no GitHub macOS
runner was free); Windows and Linux built and passed their tests.

**Fixes**
- Skills ask for the level and energy the server asks for, so the client no longer blocks casts the server allows
  (Fire Scream below level 102, Inferno below 724 energy) or lets through casts it refuses (most Elf summons). The
  Portuguese and Spanish skill files get the same numbers (`5cad8e36d`).

### v1.51.0-cf.5

Previous release: `v1.51.0-cf.4` (`89935627d`). Built from `main` at `981fdba2a`. Base: upstream `v1.51.0`, unchanged.
3 commits (not counting merges), plus 2 merges: pull requests #16 and #17. The macOS CI build of #17 did not run (no
GitHub macOS runner was free); Windows and Linux built and passed their tests.

**Fixes**
- Self buffs are cast where the hero stands: Swell Life, Infinity Arrow, Critical Damage Increase, Berserker and the
  Rage Fighter's Increase Attack, Health and Defense no longer walk the hero toward the selected monster or the cursor
  when a wall is in between, which could take the MU Helper far from its training spot (`76383c22c`).

**Other**
- The riding-skill check in skill casting moves into its own function, unchanged (`6a1686ade`).
- The cf.4 log entry (`2d3b46539`).

### v1.51.0-cf.4

Previous release: `v1.51.0-cf.3` (`a852f9a15`). Built from `main` at `89935627d`. Base: upstream `v1.51.0`, unchanged.
8 commits (not counting merges), plus 5 merges: pull requests #11, #12, #13, #14 and #15. The game is the same as
cf.3; the release is the first with the launcher.

**Features**
- The installer carries the MU Cuto launcher (`launcher-v1.0.0`), and its shortcuts start it: the launcher updates the
  game from the patch folder of the download bucket, then starts it. The installer lets the players' accounts write
  to the game folder, so the launcher needs no administrator rights (`77527e210`).

**Other**
- Launcher Release, and Player Release publishing the game update for the launcher (`77527e210`); the launcher's tests
  run on Linux (`b8cb24f53`).
- Release downloads uploaded to the R2 bucket's `downloads/` folder, the installer as
  `MuCuto-Setup-<version>.exe` and the Android APK as `android-v<version>.apk` (`1c38cfa98`, `4920a2060`,
  `f8173c478`, `b66bde095`); a workflow that uploads an already published release (`50a8cd30f`).
- The cf.3 log entry (`f8ec7a6ad`).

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
