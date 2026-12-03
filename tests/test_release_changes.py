#!/usr/bin/env python3
""".github/player-release/release_changes.py on a small repository: every fork commit since the previous release is
listed under its section, the upstream tag's commits are one counted line, and merges are left out."""

import importlib.util
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / ".github" / "player-release" / "release_changes.py"

spec = importlib.util.spec_from_file_location("release_changes", SCRIPT)
release_changes = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release_changes)

URL = "https://example.com/commit"


class ReleaseChangesTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.repo = self.temp.name
        self.git("init", "-q", "-b", "main")
        self.git("config", "user.email", "test@example.com")
        self.git("config", "user.name", "Test")
        self.git("config", "commit.gpgsign", "false")

    def tearDown(self):
        self.temp.cleanup()

    def git(self, *args):
        return subprocess.run(["git", *args], cwd=self.repo, check=True, capture_output=True, text=True).stdout

    def commit(self, subject):
        self.git("commit", "-q", "--allow-empty", "-m", subject)
        return self.git("rev-parse", "HEAD").strip()

    def changes(self, previous, upstream=""):
        commits = release_changes.fork_commits(previous, "HEAD", upstream, cwd=self.repo)
        count = release_changes.upstream_count(previous, upstream, cwd=self.repo)
        return release_changes.render(previous, upstream, count, commits, URL)

    def test_groups_the_fork_commits_by_type(self):
        self.commit("feat: base")
        self.git("tag", "v1.0.0-cf.1")
        feature = self.commit("feat(map): party members on the map")
        fix = self.commit("fix(party): HP bars show again")
        other = self.commit("ci: build from main")
        plain = self.commit("Update the readme")

        text = self.changes("v1.0.0-cf.1")

        self.assertIn("## Changes since v1.0.0-cf.1", text)
        self.assertIn(f"### Features\n- feat(map): party members on the map ([{feature[:9]}]({URL}/{feature}))", text)
        self.assertIn(f"### Fixes\n- fix(party): HP bars show again ([{fix[:9]}]({URL}/{fix}))", text)
        self.assertIn(f"### Other\n- ci: build from main ([{other[:9]}]({URL}/{other}))\n- Update the readme", text)
        self.assertIn(plain, text)
        self.assertNotIn("feat: base", text)
        self.assertNotIn("Upstream", text)

    def test_counts_the_upstream_commits_on_one_line(self):
        self.commit("feat: upstream base")
        self.git("tag", "v1.0.0")
        self.commit("feat: fork work")
        self.git("tag", "v1.0.0-cf.1")
        self.git("checkout", "-q", "v1.0.0")
        self.commit("feat: upstream one")
        self.commit("fix: upstream two")
        self.git("tag", "v1.1.0")
        self.git("checkout", "-q", "main")
        self.git("merge", "-q", "--no-edit", "v1.1.0")
        mine = self.commit("fix: after the move")

        text = self.changes("v1.0.0-cf.1", "v1.1.0")

        self.assertIn("- **Upstream MuMain v1.1.0**: 2 commits since v1.0.0-cf.1.", text)
        self.assertNotIn("upstream one", text)
        self.assertNotIn("upstream two", text)
        self.assertNotIn("Merge", text)
        self.assertIn(f"### Fixes\n- fix: after the move ([{mine[:9]}]({URL}/{mine}))", text)

    def test_says_so_when_nothing_changed(self):
        self.commit("feat: base")
        self.git("tag", "v1.0.0-cf.1")

        self.assertIn("No changes.", self.changes("v1.0.0-cf.1"))


if __name__ == "__main__":
    unittest.main()
