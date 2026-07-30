#!/usr/bin/env bash
# Export fix_lf_{a-f}.patch from planted tip. Run inside leverframe/.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"

python3 tools/normalize_lf.py

if [[ ! -d .git ]]; then
  git init
  git add -A
  git -c user.email=author@local -c user.name=leverframe commit -m "leverframe: initial planted interlocking core"
fi

BASE=$(git rev-parse HEAD)
echo "planted tip: $BASE"

for id in A B C D E F; do
  lower=$(echo "$id" | tr 'A-Z' 'a-z')
  git reset --hard "$BASE"
  git clean -fd
  python3 tools/apply_lf_fix.py "$id"
  git add -A
  git diff --cached > "$ROOT/fix_lf_${lower}.patch"
  echo "wrote $ROOT/fix_lf_${lower}.patch ($(wc -l < "$ROOT/fix_lf_${lower}.patch") lines)"
done

git reset --hard "$BASE"
git clean -fd
echo "restored planted tip $BASE"
echo "$BASE" > "$ROOT/leverframe-author-local/LOCK_SHA.txt"
