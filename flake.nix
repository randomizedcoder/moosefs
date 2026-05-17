{
  description = "MooseFS fork — local Nix tooling for FUSE-over-io_uring patch evaluation";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = import nixpkgs {
          inherit system;
          overlays = [ (import ./nix/overlays/fuse3.nix) ];
        };
        inherit (pkgs) lib;

        # mfsmount.c expects FUSE_CAP_OVER_IO_URING from libfuse 3.18+ when
        # HAVE_FUSE3_URING is set. Fail fast with a clear message if the
        # nixpkgs pin is too old.
        fuseOk = lib.versionAtLeast pkgs.fuse3.version "3.18";
        fuseAssertion = lib.throwIfNot fuseOk (
          "libfuse3 must be >= 3.18 for the FUSE-over-io_uring code path; "
          + "nixpkgs has ${pkgs.fuse3.version}. Update the nixpkgs flake input."
        );

        packages-defs = import ./nix/packages.nix { inherit pkgs lib; };
        mfsmount = import ./nix/mfsmount.nix { inherit pkgs lib packages-defs; };
        mfsmount-no-uring = import ./nix/mfsmount-no-uring.nix { inherit pkgs lib packages-defs; };
        devshell = import ./nix/devshell.nix { inherit pkgs lib packages-defs; };
        hygieneChecks = import ./nix/checks { inherit pkgs self; };
        analysis = import ./nix/analysis { inherit pkgs lib mfsmount; };
      in
      fuseAssertion {
        packages = {
          default = mfsmount;
          inherit mfsmount mfsmount-no-uring;
        }
        // analysis.packages;

        devShells.default = devshell;

        formatter = pkgs.nixfmt;

        # `nix flake check` runs everything here. Hygiene checks for the
        # flake itself (nixfmt / deadnix / statix / nil), two build
        # derivations as compile-gates, and one baseline-diff check per
        # gating C-analysis tool.
        checks =
          hygieneChecks
          // analysis.checks
          // {
            build-default = mfsmount;
            build-no-uring = mfsmount-no-uring;
          };
      }
    );
}
