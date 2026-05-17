{
  pkgs,
  self,
}:
pkgs.runCommand "check-nix-deadnix"
  {
    nativeBuildInputs = [
      pkgs.deadnix
      pkgs.findutils
    ];
  }
  ''
    set -euo pipefail
    cd ${self}
    files=$(find . -name '*.nix' -not -path './result*')
    # --fail: exit non-zero if any dead code is found.
    deadnix --fail $files
    echo "deadnix: no dead bindings" > $out
  ''
