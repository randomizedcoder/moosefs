{ pkgs, lib }:
let
  buildToolchain = with pkgs; [
    autoconf
    automake
    libtool
    pkg-config
    gnumake
    gcc
    bear
  ];

  buildLibs = with pkgs; [
    fuse3
    zlib
  ];

  nixLinters = with pkgs; [
    nixfmt
    deadnix
    statix
    nil
  ];

  cAnalysis = with pkgs; [
    clang-tools
    cppcheck
    llvmPackages.clang
    flawfinder
  ];

  devTools = with pkgs; [
    git
    ripgrep
    fd
    jq
    gdb
  ];

  # MooseFS configure flags that limit the build to mfsmount only.
  # Master/chunkserver/metalogger/gui/netdump/bdev are skipped — the
  # FUSE-over-io_uring patch only touches mfsclient.
  mfsmountOnlyConfigureFlags = [
    "--disable-mfsmaster"
    "--disable-mfsmetalogger"
    "--disable-mfschunkserver"
    "--disable-mfsgui"
    "--disable-mfsnetdump"
    "--disable-mfsbdev"
  ];
in
{
  inherit
    buildToolchain
    buildLibs
    nixLinters
    cAnalysis
    devTools
    mfsmountOnlyConfigureFlags
    ;
}
