#!/usr/bin/env bash
set -eou pipefail

STUDENT_ID="wm479552"

project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Copy the project to $STUDENT_ID/ under a temporary directory.
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/$STUDENT_ID"

tar -C "$project_dir" --exclude='./build*' --exclude='*.tgz' -cf - . \
    | tar -C "$tmp/$STUDENT_ID" -xf -

# Create the archive.
out="$project_dir/$STUDENT_ID.tgz"
tar -C "$tmp" -czf "$out" "$STUDENT_ID"

echo -e "Created:\n$out"
