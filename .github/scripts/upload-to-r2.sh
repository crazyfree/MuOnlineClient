#!/usr/bin/env bash
# Uploads a release file to the Cloudflare R2 bucket players download from, twice: under its versioned name and
# under a fixed "latest" name, so a website can link one address that always serves the newest release.
#
#   upload-to-r2.sh <file> <folder> [<latest name>]
#   e.g. upload-to-r2.sh MuCuto-Setup-1.51.0-cf.3.exe downloads MuCuto-Setup-latest.exe
#
# An empty or missing latest name uploads only the versioned file (for an older release).
#
# Reads R2_ACCOUNT_ID, R2_ACCESS_KEY_ID, R2_SECRET_ACCESS_KEY and R2_BUCKET from the environment (the repository's
# secrets). Without them it uploads nothing and only warns, so a release still goes out before R2 is set up.
# R2_PUBLIC_URL (optional repository variable, e.g. https://download.example.com) only names the links in the run's
# summary; it never reaches the release notes.
#
# Uses the AWS CLI of GitHub's Ubuntu runners against R2's S3 API; it uploads large files in parts by itself.
set -euo pipefail

file=$1
folder=$2
latest_name=${3:-}

for name in R2_ACCOUNT_ID R2_ACCESS_KEY_ID R2_SECRET_ACCESS_KEY R2_BUCKET; do
  if [ -z "${!name:-}" ]; then
    echo "::warning::$name is not set: $(basename "$file") was not uploaded to R2."
    exit 0
  fi
done
if [ ! -f "$file" ]; then
  echo "::error::$file does not exist."
  exit 1
fi

export AWS_ACCESS_KEY_ID=$R2_ACCESS_KEY_ID
export AWS_SECRET_ACCESS_KEY=$R2_SECRET_ACCESS_KEY
export AWS_DEFAULT_REGION=auto
# R2 rejects the checksums newer AWS CLIs add to every request by default.
export AWS_REQUEST_CHECKSUM_CALCULATION=WHEN_REQUIRED
export AWS_RESPONSE_CHECKSUM_VALIDATION=WHEN_REQUIRED
endpoint="https://${R2_ACCOUNT_ID}.r2.cloudflarestorage.com"

key="$folder/$(basename "$file")"
uploaded_keys=("$key")
if [ -n "$latest_name" ]; then
  uploaded_keys+=("$folder/$latest_name")
fi
size=$(stat -c %s "$file")
# Android installs an APK straight from the browser only when it is served as one.
case "$file" in
  *.apk) content_type=application/vnd.android.package-archive ;;
  *) content_type=application/octet-stream ;;
esac

# The versioned file never changes, so it may be cached for long; the latest one changes with every release.
aws s3 cp "$file" "s3://$R2_BUCKET/$key" --endpoint-url "$endpoint" --only-show-errors \
  --content-type "$content_type" --cache-control "public, max-age=31536000, immutable"
if [ -n "$latest_name" ]; then
  aws s3 cp "s3://$R2_BUCKET/$key" "s3://$R2_BUCKET/$folder/$latest_name" --endpoint-url "$endpoint" \
    --only-show-errors --metadata-directive REPLACE --content-type "$content_type" --cache-control "public, max-age=300"
fi

# The ETag of a file uploaded in parts isn't its MD5, so the uploads are checked by their size.
for uploaded in "${uploaded_keys[@]}"; do
  uploaded_size=$(aws s3api head-object --bucket "$R2_BUCKET" --key "$uploaded" --endpoint-url "$endpoint" \
    --query ContentLength --output text)
  if [ "$uploaded_size" != "$size" ]; then
    echo "::error::R2 holds $uploaded_size bytes of $uploaded, the file has $size."
    exit 1
  fi
done

{
  echo "### Uploaded to R2"
  for uploaded in "${uploaded_keys[@]}"; do
    if [ -n "${R2_PUBLIC_URL:-}" ]; then
      echo "- ${R2_PUBLIC_URL%/}/$uploaded"
    else
      echo "- \`$uploaded\` in the bucket"
    fi
  done
} >> "${GITHUB_STEP_SUMMARY:-/dev/null}"
echo "Uploaded ${uploaded_keys[*]} ($size bytes)."
