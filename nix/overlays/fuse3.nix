# Overlay: pin libfuse to 3.18.x to expose FUSE_CAP_OVER_IO_URING.
#
# nixos-unstable as of 2026-05-15 carries libfuse 3.17.4; the
# FUSE-over-io_uring API landed in libfuse 3.18.0 (2025-12-18). This
# overlay swaps in the source while keeping nixpkgs' build logic
# (meson invocation, install paths, propagatedBuildInputs) intact.
#
# When nixpkgs catches up to 3.18+, drop this file and remove the
# overlay reference in flake.nix.
_final: prev: {
  fuse3 = prev.fuse3.overrideAttrs (_old: rec {
    version = "3.18.2";
    src = prev.fetchurl {
      url = "https://github.com/libfuse/libfuse/archive/refs/tags/fuse-${version}.tar.gz";
      hash = "sha256-Val8/YZhqbQv8BI7RK9SysSf6uw2mH9NlowEb5O0Lh0=";
    };
    # Keep nixpkgs' patches (fuse3-install.patch, fuse3-Do-not-set-FUSERMOUNT_DIR.patch).
    # They target lib/meson.build:52-53 and util/install_helper.sh — both still match
    # in 3.18.2 (verified). Without them, the install step tries to write to /udev.
  });
}
