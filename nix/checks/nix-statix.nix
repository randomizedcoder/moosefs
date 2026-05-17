{
  pkgs,
  self,
}:
pkgs.runCommand "check-nix-statix"
  {
    nativeBuildInputs = [ pkgs.statix ];
  }
  ''
    set -euo pipefail
    cd ${self}
    # statix check exits 0 if no findings, non-zero otherwise.
    statix check .
    echo "statix: clean" > $out
  ''
