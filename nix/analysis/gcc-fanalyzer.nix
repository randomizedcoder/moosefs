{
  mfsmount,
  ...
}:

# GCC's interprocedural path-sensitive analyzer. Long runtime (~20-40
# min on a small project). Manual-run only — NOT in the gating
# checks per the established tier split.
mfsmount.overrideAttrs (old: {
  pname = "analysis-gcc-fanalyzer";

  configureFlags = old.configureFlags ++ [ "--enable-externalcflags" ];

  CFLAGS = "-O0 -g -fanalyzer -fdiagnostics-plain-output";

  buildPhase = ''
    runHook preBuild
    make clean >/dev/null 2>&1 || true
    make -j"$NIX_BUILD_CORES" 2> ./fanalyzer.log || true
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall

    mkdir -p "$out"
    cp ./fanalyzer.log "$out/report.txt"

    grep -E ': warning:' "$out/report.txt" > "$out/warnings.txt" || true

    sed -E "s|$PWD/||g; s|/nix/store/[a-z0-9]{32}-[^/]+/||g" "$out/warnings.txt" \
      | sort -u > "$out/report-normalized.txt"

    runHook postInstall
  '';

  dontStrip = true;
  dontFixup = true;

  meta = old.meta // {
    description = "GCC -fanalyzer interprocedural path-sensitive analysis";
  };
})
