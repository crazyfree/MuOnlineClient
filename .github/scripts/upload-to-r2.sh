#!/usr/bin/env bash
# Uploads a release file to the Cloudflare R2 bucket players download from, under its own (versioned) name.
#
#   upload-to-r2.sh <file> <folder>
#   e.g. upload-to-r2.sh MuCuto-Setup-1.51.0-cf.3.exe downloads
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
size=$(stat -c %s "$file")
# Android installs an APK straight from the browser only when it is served as one.
case "$file" in
  *.apk) content_type=application/vnd.android.package-archive ;;
  *) content_type=application/octet-stream ;;
esac

# A release file never changes, so it may be cached for long.
aws s3 cp "$file" "s3://$R2_BUCKET/$key" --endpoint-url "$endpoint" --only-show-errors \
  --content-type "$content_type" --cache-control "public, max-age=31536000, immutable"

# The ETag of a file uploaded in parts isn't its MD5, so the upload is checked by its size.
uploaded_size=$(aws s3api head-object --bucket "$R2_BUCKET" --key "$key" --endpoint-url "$endpoint" \
  --query ContentLength --output text)
if [ "$uploaded_size" != "$size" ]; then
  echo "::error::R2 holds $uploaded_size bytes of $key, the file has $size."
  exit 1
fi

if [ -n "${R2_PUBLIC_URL:-}" ]; then
  link="${R2_PUBLIC_URL%/}/$key"
else
  link="\`$key\` in the bucket"
fi
printf '### Uploaded to R2\n- %s\n' "$link" >> "${GITHUB_STEP_SUMMARY:-/dev/null}"
echo "Uploaded $key ($size bytes)."
