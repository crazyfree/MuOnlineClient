#!/usr/bin/env python3
"""The "changes since the previous release" part of a player release's notes (player-release.yml).

Every commit since the previous release, one line each, grouped by its conventional-commit type: feat under
Features, fix under Fixes, the rest under Other. The commits of the upstream tag the release is built on are not
listed one by one: they are one line with their count.

    release_changes.py --previous v1.51.0-cf.1 --head HEAD --upstream v1.52.0 \\
        --commit-url https://github.com/<owner>/<repo>/commit --out changes.md
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

SECTIONS = (("feat", "Features"), ("fix", "Fixes"), (None, "Other"))
SUBJECT = re.compile(r"^(?P<type>[a-z]+)(\([^)]*\))?!?:\s*")
SHORT = 9


def git(*args, cwd=None):
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True,
                          encoding="utf-8").stdout


def commit_type(subject):
    match = SUBJECT.match(subject)
    return match.group("type") if match else None


def fork_commits(previous, head, upstream, cwd=None):
    """(hash, subject) of every commit since previous that the upstream tag doesn't have, oldest first."""
    args = ["log", "--no-merges", "--reverse", "--format=%H%x09%s", f"{previous}..{head}"]
    if upstream:
        args += ["--not", upstream]
    lines = git(*args, cwd=cwd).splitlines()
    return [tuple(line.split("\t", 1)) for line in lines if line]


def upstream_count(previous, upstream, cwd=None):
    """The upstream tag's commits the previous release didn't have."""
    if not upstream:
        return 0
    return int(git("rev-list", "--count", "--no-merges", upstream, "--not", previous, cwd=cwd).strip())


def render(previous, upstream, upstream_new, commits, commit_url):
    lines = [f"## Changes since {previous}", ""]
    if upstream_new:
        lines += [f"- **Upstream MuMain {upstream}**: {upstream_new} commits since {previous}.", ""]

    grouped = {title: [] for _, title in SECTIONS}
    for sha, subject in commits:
        kind = commit_type(subject)
        title = next(title for prefix, title in SECTIONS if prefix in (kind, None))
        grouped[title].append(f"- {subject} ([{sha[:SHORT]}]({commit_url}/{sha}))")

    for _, title in SECTIONS:
        if grouped[title]:
            lines += [f"### {title}", *grouped[title], ""]

    if not commits and not upstream_new:
        lines += ["No changes.", ""]
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--previous", required=True, help="the previous release's tag")
    parser.add_argument("--head", default="HEAD", help="the commit being released")
    parser.add_argument("--upstream", default="", help="the upstream tag the release is built on, if fetched")
    parser.add_argument("--commit-url", required=True, help="the URL a commit hash is appended to")
    parser.add_argument("--out", help="the file to write; stdout without it")
    args = parser.parse_args(argv)

    commits = fork_commits(args.previous, args.head, args.upstream)
    text = render(args.previous, args.upstream, upstream_count(args.previous, args.upstream), commits,
                  args.commit_url.rstrip("/"))
    if args.out:
        Path(args.out).write_text(text, encoding="utf-8")
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
