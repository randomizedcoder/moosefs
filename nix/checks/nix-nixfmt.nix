{
  pkgs,
  self,
}:
pkgs.runCommand "check-nix-nixfmt"
  {
    nativeBuildInputs = [
      pkgs.nixfmt
      pkgs.findutils
    ];
  }
  ''
    set -euo pipefail
    cd ${self}
    files=$(find . -name '*.nix' -not -path './result*')
    nixfmt --check $files
    echo "nixfmt: all files clean" > $out
  ''
