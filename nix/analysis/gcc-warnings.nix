{
  mfsmount,
  ...
}:

# Rebuild with the 19-flag pedantic warning set borrowed from
# https://github.com/.../nix/packaging/analysis/gcc.nix (static-analysis branch).
# Captures stderr (where GCC writes diagnostics) for normalization.
mfsmount.overrideAttrs (old: {
  pname = "analysis-gcc-warnings";

  # MooseFS's configure.ac line 90 sets CFLAGS unconditionally unless
  # --enable-externalcflags is passed. Use that flag so our CFLAGS env
  # var is preserved.
  configureFlags = old.configureFlags ++ [ "--enable-externalcflags" ];

  CFLAGS = builtins.concatStringsSep " " [
    "-O0"
    "-g"
    "-Wall"
    "-Wextra"
    "-Wpedantic"
    "-Wshadow"
    "-Wcast-qual"
    "-Wcast-align"
    "-Wstrict-prototypes"
    "-Wmissing-prototypes"
    "-Wold-style-definition"
    "-Wmissing-declarations"
    "-Wredundant-decls"
    "-Wnested-externs"
    "-Wduplicated-cond"
    "-Wduplicated-branches"
    "-Wlogical-op"
    "-Wnull-dereference"
    "-Wdouble-promotion"
    "-Wfloat-equal"
    "-Walloca"
    "-Wvla"
  ];

  # Run make and capture its stderr.
  buildPhase = ''
    runHook preBuild
    make clean >/dev/null 2>&1 || true
    make -j"$NIX_BUILD_CORES" 2> ./gcc-warnings.log || true
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall

    mkdir -p "$out"
    cp ./gcc-warnings.log "$out/report.txt"

    # GCC stderr lines look like `<file>:<line>:<col>: warning: <text>`.
    grep -E ': (warning|error):' "$out/report.txt" > "$out/warnings.txt" || true

    sed -E "s|$PWD/||g; s|/nix/store/[a-z0-9]{32}-[^/]+/||g" "$out/warnings.txt" \
      | sort -u > "$out/report-normalized.txt"

    runHook postInstall
  '';

  dontStrip = true;
  dontFixup = true;

  meta = old.meta // {
    description = "GCC build under the 19-flag pedantic warning set";
  };
})
