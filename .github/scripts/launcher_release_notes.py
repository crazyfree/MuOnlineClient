#!/usr/bin/env python3
"""Writes the change list of a MU Cuto launcher release: every commit of the launcher fork since the previous
launcher release, grouped as Features, Fixes and Other. Commits that came from the original launcher
(nolt/mumain-launcher) are one line with their count.

    launcher_release_notes.py --repo <launcher checkout> --previous <commit or ""> --upstream <ref> \
        --commit-url <https://github.com/crazyfree/mumain-launcher/commit> --out <changes.md>

Without a previous release, the list starts where the fork left the original launcher (the merge base).
"""

import argparse
import subprocess


def git(repo, *args):
    return subprocess.run(["git", "-C", repo, *args], check=True, capture_output=True, text=True).stdout.strip()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo", required=True)
    parser.add_argument("--previous", default="")
    parser.add_argument("--upstream", required=True)
    parser.add_argument("--commit-url", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    head = git(args.repo, "rev-parse", "HEAD")
    start = args.previous or git(args.repo, "merge-base", "HEAD", args.upstream)
    commits = git(args.repo, "rev-list", "--no-merges", "--reverse", f"{start}..HEAD").split()
    own = set(git(args.repo, "rev-list", "--no-merges", f"{start}..HEAD", "--not", args.upstream).split())
    merges = git(args.repo, "rev-list", "--merges", "--reverse", f"{start}..HEAD").split()
    from_upstream = [c for c in commits if c not in own]

    groups = {"Features": [], "Fixes": [], "Other": []}
    for commit in commits:
        if commit not in own:
            continue
        subject = git(args.repo, "show", "-s", "--format=%s", commit)
        kind = subject.split(":", 1)[0].split("(", 1)[0].strip().lower()
        group = "Features" if kind == "feat" else "Fixes" if kind == "fix" else "Other"
        groups[group].append(f"- {subject} ([{commit[:9]}]({args.commit_url}/{commit}))")
    if from_upstream:
        groups["Other"].append(f"- From the original launcher (nolt/mumain-launcher): {len(from_upstream)} commits, "
                               "not counting merges")
    for commit in merges:
        subject = git(args.repo, "show", "-s", "--format=%s", commit)
        groups["Other"].append(f"- {subject} ([{commit[:9]}]({args.commit_url}/{commit}))")

    lines = ["## Changes", ""]
    if args.previous:
        lines.append(f"Launcher commits `{start[:9]}..{head[:9]}` since the previous launcher release: "
                     f"{len(commits)} commits, not counting {len(merges)} merges.")
    else:
        lines.append(f"First release: the commits of the MU Cuto fork on the original launcher (`{start[:9]}`), "
                     f"{len(commits)} commits, not counting {len(merges)} merges.")
    for name, entries in groups.items():
        if entries:
            lines += ["", f"### {name}", "", *entries]
    if not commits and not merges:
        lines += ["", "No launcher changes: the same launcher, built again."]
    with open(args.out, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
