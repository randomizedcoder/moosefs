{
  pkgs,
  self,
}:
pkgs.runCommand "check-nix-nil"
  {
    nativeBuildInputs = [
      pkgs.nil
      pkgs.findutils
    ];
  }
  ''
    set -euo pipefail
    cd ${self}
    fail=0
    for f in $(find . -name '*.nix' -not -path './result*'); do
      # `nil diagnostics` prints diagnostics to stdout and exits 0 even when
      # findings exist, so we fail the check ourselves if the output is non-empty.
      output=$(nil diagnostics "$f")
      if [ -n "$output" ]; then
        echo "==> $f"
        echo "$output"
        fail=1
      fi
    done
    if [ $fail -ne 0 ]; then
      echo "nil: diagnostics found" >&2
      exit 1
    fi
    echo "nil: clean" > $out
  ''
