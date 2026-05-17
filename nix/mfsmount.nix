{
  pkgs,
  lib,
  packages-defs,
}:

pkgs.stdenv.mkDerivation {
  pname = "mfsmount";
  # Local dev version derived from upstream + the fork branch name. Not
  # for upstream submission.
  version = "4.59.1-fuse-io-uring";

  src = lib.cleanSourceWith {
    src = ../.;
    filter =
      path: _type:
      let
        base = baseNameOf (toString path);
      in
      !(builtins.elem base [
        ".git"
        "result"
        "result-no-uring"
      ]);
  };

  nativeBuildInputs = packages-defs.buildToolchain;
  buildInputs = packages-defs.buildLibs;

  preConfigure = ''
    autoreconf -fi
  '';

  configureFlags = packages-defs.mfsmountOnlyConfigureFlags;

  # Wrap make with bear to capture compile_commands.json for clang-tidy /
  # scan-build in Phase 3.
  buildPhase = ''
    runHook preBuild
    bear --output ./compile_commands.json -- make -j"$NIX_BUILD_CORES"
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    install -D -m755 mfsclient/mfsmount        "$out/bin/mfsmount"
    install -D -m644 compile_commands.json     "$out/share/compile_commands.json"
    install -D -m644 mfsmanpages/mfsmount.8    "$out/share/man/man8/mfsmount.8"
    runHook postInstall
  '';

  meta = with lib; {
    description = "MooseFS FUSE client built locally with the FUSE-over-io_uring patch";
    homepage = "https://github.com/randomizedcoder/moosefs";
    license = licenses.gpl2Plus;
    platforms = platforms.linux;
  };
}
