{
  pkgs,
  lib,
  packages-defs,
}:

pkgs.mkShell {
  packages =
    packages-defs.buildToolchain
    ++ packages-defs.buildLibs
    ++ packages-defs.nixLinters
    ++ packages-defs.cAnalysis
    ++ packages-defs.devTools;

  shellHook = ''
    cat <<'BANNER'
    ╔════════════════════════════════════════════════════════════════╗
    ║  MooseFS — FUSE-over-io_uring development shell                ║
    ║                                                                ║
    ║  Build:        nix build .#mfsmount                            ║
    ║  Regression:   nix build .#mfsmount-no-uring                   ║
    ║  Format:       nix fmt                                         ║
    ║  Phase 2+:     nix flake check                                 ║
    ║                                                                ║
    ║  libfuse:      ${pkgs.fuse3.version}                           ║
    ╚════════════════════════════════════════════════════════════════╝
    BANNER
    export NIX_BUILD_CORES=$(nproc)
  '';
}
