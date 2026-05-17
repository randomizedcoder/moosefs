{
  pkgs,
  lib,
  mfsmount,
}:

let
  # Per-tool derivations. Each takes mfsmount + pkgs and produces a
  # derivation whose $out has report.txt and report-normalized.txt.
  tools = {
    # clang-tidy enables clang-analyzer-* checks via .clang-tidy, so a
    # standalone scan-build derivation would be redundant. scan-build's
    # `#!/usr/bin/env perl` shebang also doesn't survive the Nix sandbox
    # cleanly. If we ever want deeper interprocedural analysis than
    # clang-tidy provides, gcc-fanalyzer covers that ground (manual run).
    clang-tidy = import ./clang-tidy.nix { inherit pkgs mfsmount; };
    cppcheck = import ./cppcheck.nix { inherit pkgs mfsmount; };
    flawfinder = import ./flawfinder.nix { inherit pkgs mfsmount; };
    gcc-warnings = import ./gcc-warnings.nix { inherit pkgs mfsmount; };
    gcc-fanalyzer = import ./gcc-fanalyzer.nix { inherit pkgs mfsmount; };
    sanitizer-asan = import ./sanitizers.nix {
      inherit pkgs mfsmount;
      mode = "asan";
    };
    sanitizer-tsan = import ./sanitizers.nix {
      inherit pkgs mfsmount;
      mode = "tsan";
    };
  };

  # Tools whose findings are gated against a committed baseline.
  # gcc-fanalyzer and sanitizers are manual-only by design.
  gatingToolNames = [
    "clang-tidy"
    "cppcheck"
    "flawfinder"
    "gcc-warnings"
  ];

  baselineFor =
    name:
    import ./baseline-diff.nix {
      inherit pkgs;
      name = "analysis-${name}-baseline";
      report = tools.${name};
      baseline = ../baselines + "/${name}.txt";
    };

  baselineRefreshFor =
    name:
    pkgs.writeShellApplication {
      name = "baseline-refresh-${name}";
      runtimeInputs = [ pkgs.coreutils ];
      text = ''
        set -euo pipefail
        if [ ! -f flake.nix ]; then
          echo "error: run from the repo root (flake.nix not found here)" >&2
          exit 1
        fi
        echo "Building analysis-${name} (this may take a while) ..."
        nix build ".#analysis-${name}" --out-link ".result-${name}"
        mkdir -p nix/baselines
        cp ".result-${name}/report-normalized.txt" "nix/baselines/${name}.txt"
        rm -f ".result-${name}"
        echo "Refreshed nix/baselines/${name}.txt:"
        echo "  $(wc -l < nix/baselines/${name}.txt) findings"
      '';
    };

  # Per-tool packages: nix build .#analysis-<tool>
  analysisPackages = lib.mapAttrs' (n: t: lib.nameValuePair "analysis-${n}" t) tools;

  # Sanitizer aliases without the analysis- prefix per Decision 2.
  sanitizerPackages = {
    inherit (tools) sanitizer-asan sanitizer-tsan;
  };

  # Tier composites — symlinkJoin so users see all reports under one $out.
  tierPackages = {
    analysis-quick = pkgs.symlinkJoin {
      name = "analysis-quick";
      paths = [
        tools.flawfinder
        tools.gcc-warnings
      ];
    };
    analysis-standard = pkgs.symlinkJoin {
      name = "analysis-standard";
      paths = [
        tools.flawfinder
        tools.gcc-warnings
        tools.clang-tidy
        tools.cppcheck
      ];
    };
    analysis-deep = pkgs.symlinkJoin {
      name = "analysis-deep";
      paths = [
        tools.flawfinder
        tools.gcc-warnings
        tools.clang-tidy
        tools.cppcheck
        tools.gcc-fanalyzer
      ];
    };
  };

  # Baseline-refresh apps: nix run .#baseline-refresh-<tool>
  baselineRefreshApps = lib.listToAttrs (
    map (n: lib.nameValuePair "baseline-refresh-${n}" (baselineRefreshFor n)) gatingToolNames
  );

  # Gating checks
  baselineChecks = lib.listToAttrs (
    map (n: lib.nameValuePair "analysis-${n}-baseline" (baselineFor n)) gatingToolNames
  );
in
{
  packages = analysisPackages // sanitizerPackages // tierPackages // baselineRefreshApps;
  checks = baselineChecks;
}
