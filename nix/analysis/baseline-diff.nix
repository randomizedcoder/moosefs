{
  pkgs,
  name,
  report,
  baseline,
}:

# Generic baseline comparator. Fails if the tool's current report
# contains lines NOT present in the committed baseline. Lines present
# in baseline but missing from current report (i.e. fixes) are silently
# accepted — the user can re-run `nix run .#baseline-refresh-<tool>`
# to shrink the baseline after fixes land.
pkgs.runCommand name { } ''
  set -eu
  current_sorted=$(mktemp)
  baseline_sorted=$(mktemp)
  sort -u ${report}/report-normalized.txt > "$current_sorted"
  sort -u ${baseline} > "$baseline_sorted"

  new=$(mktemp)
  comm -23 "$current_sorted" "$baseline_sorted" > "$new"

  if [ -s "$new" ]; then
    echo "=== NEW findings introduced vs baseline ==="
    cat "$new"
    echo
    echo "If these are real regressions: fix and re-run."
    echo "If you've reviewed and accept them: re-baseline with"
    echo "  cp result/report-normalized.txt nix/baselines/<tool>.txt"
    exit 1
  fi
  echo "no new findings vs baseline" > $out
''
