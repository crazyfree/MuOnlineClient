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

## Release log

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
