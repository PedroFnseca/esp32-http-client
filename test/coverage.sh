#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

CYAN=$'\033[36m'
RESET=$'\033[0m'

JSON="$(gcovr --root . --filter 'src/' \
              --object-directory .pio/build/native-test \
              --json-summary - 2>/dev/null)"

printf "%sSource line coverage by file:%s\n" "$CYAN" "$RESET"
jq -r '
  (.files[] | "\(.filename)\t\(.line_percent)%\t(\(.line_total) lines)"),
  "TOTAL\t\(.line_percent)%"' <<<"$JSON" | column -t -s$'\t' \
  | sed "s/^/${CYAN}/; s/\$/${RESET}/"

# Used by CI to update coverage badge
if [ -n "${GITHUB_ENV:-}" ]; then
  echo "COVERAGE=$(jq -r '.line_percent' <<<"$JSON")" >> "$GITHUB_ENV"
fi
