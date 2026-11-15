#!/bin/sh
# Fails if HEAD changes or removes any file under a student-owned path that
# already exists in BASE. Homework branches may only add files there, so a
# student fork can always merge the next homework without conflicts.
#
# Usage: scripts/check-ownership.sh BASE    (e.g. origin/hw1)
set -eu
base=${1:?usage: check-ownership.sh BASE}
student_paths="kernel user/prog"

# shellcheck disable=SC2086
changed=$(git diff --name-status --no-renames "$base" HEAD -- $student_paths \
    | awk '$1 != "A" { print }')
if [ -n "$changed" ]; then
    echo "error: these student-owned files changed since $base (only additions are allowed):" >&2
    echo "$changed" >&2
    exit 1
fi
echo "ownership: ok (only additions under: $student_paths)"
