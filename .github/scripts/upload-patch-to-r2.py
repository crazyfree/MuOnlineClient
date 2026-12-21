#!/usr/bin/env python3
"""Publishes files to the patch folder of the Cloudflare R2 bucket, which the MU Cuto launcher updates from.

    upload-patch-to-r2.py client <game folder> <version.json>
        The client files the manifest lists whose hash differs from the manifest already in the bucket (all of them
        on the first release), then the manifest itself, last: a launcher that reads the new manifest finds every
        file it lists. Files a release no longer has stay in the bucket; the launchers follow the manifest.
    upload-patch-to-r2.py files <file>...
        The files, in the given order (the launcher, then launcher.json).

The patch files keep their names from release to release, so they are served with "no-cache": a browser or
Cloudflare's cache asks the bucket each time whether its copy is still current, and a launcher never gets an old
file whose hash doesn't match the manifest.

Reads R2_ACCOUNT_ID, R2_ACCESS_KEY_ID, R2_SECRET_ACCESS_KEY and R2_BUCKET from the environment (the repository's
secrets); without them it uploads nothing and only warns. Uses the AWS CLI of GitHub's runners against R2's S3 API.
"""

import json
import os
import shutil
import subprocess
import sys
import tempfile

PREFIX = "patch"
MANIFEST = "version.json"
CACHE_CONTROL = "no-cache"
SECRETS = ("R2_ACCOUNT_ID", "R2_ACCESS_KEY_ID", "R2_SECRET_ACCESS_KEY", "R2_BUCKET")


def aws(*args, capture=False):
    result = subprocess.run(["aws", *args, "--endpoint-url", ENDPOINT], check=False, text=True,
                            capture_output=capture)
    if result.returncode != 0:
        if capture:
            sys.stderr.write(result.stderr)
        raise SystemExit(f"::error::aws {args[0]} {args[1]} failed.")
    return result.stdout if capture else None


def remote(key):
    return f"s3://{BUCKET}/{PREFIX}/{key}"


def published_manifest():
    """The manifest in the bucket, or an empty one before the first release."""
    listing = subprocess.run(["aws", "s3api", "head-object", "--bucket", BUCKET, "--key", f"{PREFIX}/{MANIFEST}",
                              "--endpoint-url", ENDPOINT], check=False, capture_output=True, text=True)
    if listing.returncode != 0:
        print(f"No {PREFIX}/{MANIFEST} in the bucket yet: every file is uploaded.")
        return {"files": []}
    return json.loads(aws("s3", "cp", remote(MANIFEST), "-", capture=True))


def check_size(key, path):
    size = os.path.getsize(path)
    uploaded = aws("s3api", "head-object", "--bucket", BUCKET, "--key", f"{PREFIX}/{key}",
                   "--query", "ContentLength", "--output", "text", capture=True).strip()
    if uploaded != str(size):
        raise SystemExit(f"::error::R2 holds {uploaded} bytes of {PREFIX}/{key}, the file has {size}.")


def upload_file(path, key):
    aws("s3", "cp", path, remote(key), "--only-show-errors", "--cache-control", CACHE_CONTROL)
    check_size(key, path)


def publish_client(folder, manifest_path):
    with open(manifest_path, encoding="utf-8") as handle:
        manifest = json.load(handle)
    old = {entry["path"]: entry["hash"] for entry in published_manifest().get("files", [])}
    changed = [entry for entry in manifest["files"] if old.get(entry["path"]) != entry["hash"]]
    total = sum(entry["size"] for entry in changed)
    print(f"{len(changed)} of {len(manifest['files'])} files changed ({total / 1024 / 1024:,.0f} MB).")

    if changed:
        # One recursive upload of a folder holding just the changed files: the AWS CLI sends them in parallel.
        with tempfile.TemporaryDirectory() as staging:
            for entry in changed:
                source = os.path.join(folder, *entry["path"].split("/"))
                target = os.path.join(staging, *entry["path"].split("/"))
                os.makedirs(os.path.dirname(target), exist_ok=True)
                shutil.copyfile(source, target)
            aws("s3", "cp", staging, f"s3://{BUCKET}/{PREFIX}/", "--recursive", "--only-show-errors",
                "--cache-control", CACHE_CONTROL)
        # The largest files are where an interrupted upload would show.
        for entry in sorted(changed, key=lambda e: e["size"], reverse=True)[:5]:
            check_size(entry["path"], os.path.join(folder, *entry["path"].split("/")))

    upload_file(manifest_path, MANIFEST)
    summary(f"{len(changed)} changed files and {MANIFEST} (version {manifest.get('version', '?')})")


def publish_files(paths):
    for path in paths:
        upload_file(path, os.path.basename(path))
    summary(", ".join(os.path.basename(path) for path in paths))


def summary(what):
    print(f"Uploaded to {PREFIX}/: {what}.")
    target = os.environ.get("GITHUB_STEP_SUMMARY")
    if target:
        with open(target, "a", encoding="utf-8") as handle:
            handle.write(f"### Patch files on R2\n- `{PREFIX}/` in the bucket: {what}\n")


def main(argv):
    if len(argv) < 2 or argv[0] not in ("client", "files") or (argv[0] == "client" and len(argv) != 3):
        raise SystemExit(__doc__)
    missing = [name for name in SECRETS if not os.environ.get(name)]
    if missing:
        print(f"::warning::{', '.join(missing)} not set: nothing was uploaded to the patch folder.")
        return

    global BUCKET, ENDPOINT
    BUCKET = os.environ["R2_BUCKET"]
    ENDPOINT = f"https://{os.environ['R2_ACCOUNT_ID']}.r2.cloudflarestorage.com"
    os.environ["AWS_ACCESS_KEY_ID"] = os.environ["R2_ACCESS_KEY_ID"]
    os.environ["AWS_SECRET_ACCESS_KEY"] = os.environ["R2_SECRET_ACCESS_KEY"]
    os.environ["AWS_DEFAULT_REGION"] = "auto"
    # R2 rejects the checksums newer AWS CLIs add to every request by default.
    os.environ["AWS_REQUEST_CHECKSUM_CALCULATION"] = "WHEN_REQUIRED"
    os.environ["AWS_RESPONSE_CHECKSUM_VALIDATION"] = "WHEN_REQUIRED"

    if argv[0] == "client":
        publish_client(argv[1], argv[2])
    else:
        publish_files(argv[1:])


BUCKET = ""
ENDPOINT = ""

if __name__ == "__main__":
    main(sys.argv[1:])
