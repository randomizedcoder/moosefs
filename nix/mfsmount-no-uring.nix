{
  pkgs,
  lib,
  packages-defs,
}:

# Regression-check build: same toolchain and source as mfsmount.nix, but
# adds --disable-io-uring to verify the patch is fully gated by
# HAVE_FUSE3_URING. When this builds successfully and the resulting
# binary's --help text does NOT contain `mfsnouring`, the preprocessor
# gates are working as designed.
(import ./mfsmount.nix { inherit pkgs lib packages-defs; }).overrideAttrs (old: {
  pname = "mfsmount-no-uring";
  configureFlags = old.configureFlags ++ [ "--disable-io-uring" ];
  meta = old.meta // {
    description = "MooseFS FUSE client built with --disable-io-uring (regression-test build)";
  };
})
