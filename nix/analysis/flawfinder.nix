{
  pkgs,
  mfsmount,
}:

mfsmount.overrideAttrs (old: {
  pname = "analysis-flawfinder";

  nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.flawfinder ];

  installPhase = ''
    runHook preInstall

    mkdir -p "$out"

    # --minlevel=1 picks up everything from CWE-119 (memory safety) up.
    # --columns gives stable per-finding lines suitable for diffing.
    flawfinder \
      --minlevel=1 \
      --columns \
      --quiet \
      mfsclient/ mfscommon/ \
      > "$out/report.txt" 2>&1 || true

    sed -E "s|$PWD/||g; s|/nix/store/[a-z0-9]{32}-[^/]+/||g" "$out/report.txt" \
      | grep -E '^[^:]+:[0-9]+:' \
      | sort -u > "$out/report-normalized.txt" || true

    runHook postInstall
  '';

  dontStrip = true;
  dontFixup = true;

  meta = old.meta // {
    description = "flawfinder CWE-aligned source-only scan of mfsclient + mfscommon";
  };
})
