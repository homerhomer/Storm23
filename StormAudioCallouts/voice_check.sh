#!/usr/bin/env bash
set -euo pipefail

TEXT="${1:-The quick brown fox jumps over the lazy dog.}"
BASE_VOICE="${2:-gmw/en-US}"

mapfile -t variants < <(espeak-ng --voices=variant | awk 'NR > 1 && $5 != "" { sub(/^!v\//, "", $5); print $5 }')

if (( ${#variants[@]} == 0 )); then
  echo "No voice variants found." >&2
  exit 1
fi

total=${#variants[@]}
for i in "${!variants[@]}"; do
  combo="${BASE_VOICE}+${variants[$i]}"
  printf '[%d/%d] %s\n' "$((i + 1))" "$total" "$combo"
  espeak-ng -v "$combo" "$TEXT"

  if (( i + 1 < total )); then
    read -r -n 1 -s -p "Press any key for next variant (q to quit)..." key
    echo
    if [[ "$key" == "q" || "$key" == "Q" ]]; then
      break
    fi
  fi
done
