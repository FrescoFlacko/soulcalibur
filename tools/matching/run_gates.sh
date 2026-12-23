#!/usr/bin/env bash
# Measure every C unit from scratch and check the result (after a build that says MATCH).
#   run_gates.sh             writes only under state/
#   run_gates.sh --promote   also updates docs/matching/{baseline,registry}.json and summary.md
set -euo pipefail
cd "$(dirname "$0")/../.."
work=state/w3/gates inv=state/w6/inventory
base=$inv/baseline.json
rm -rf "$work" "$inv"
mkdir -p "$inv"
python3 tools/matching/inventory.py --work "$inv/work" --out "$base" > "$inv/inventory.log" || { cat "$inv/inventory.log"; exit 1; }
echo "inventory: PASS"
python3 tools/matching/gates.py --baseline "$base" --work "$work/freeze" --freeze --no-cache
python3 tools/matching/gates.py --baseline "$base" --work "$work/replay" --no-cache
out=$work registry=$work/registry.json summary=$work/summary.md
if [ "${1:-}" = --promote ]; then
  registry=docs/matching/registry.json summary=docs/matching/summary.md
  mkdir -p docs/matching
  cp "$base" docs/matching/baseline.json
fi
python3 tools/matching/registry.py --baseline "$base" --evidence "$work/replay/gates.json" --out "$registry" --summary "$summary"
