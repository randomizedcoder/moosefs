{
  pkgs,
  mfsmount,
}:

mfsmount.overrideAttrs (old: {
  pname = "analysis-cppcheck";

  nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.cppcheck ];

  installPhase = ''
    runHook preInstall

    mkdir -p "$out"

    cppcheck \
      --enable=all \
      --std=c11 \
      --suppressions-list=${../tool-configs/cppcheck-suppress.txt} \
      --suppress=missingIncludeSystem \
      --inline-suppr \
      --quiet \
      mfsclient/ mfscommon/ \
      2> "$out/report.txt" || true

    # Keep only `<file>:<line>:<col>: <severity>:` diagnostic lines —
    # drop verbose-mode caret-pointer indent lines and empty lines.
    grep -E '^[A-Za-z_/.][^:]*:[0-9]+:[0-9]+: ' "$out/report.txt" \
      | sed -E "s|$PWD/||g; s|/nix/store/[a-z0-9]{32}-[^/]+/||g" \
      | sort -u > "$out/report-normalized.txt"

    runHook postInstall
  '';

  dontStrip = true;
  dontFixup = true;

  meta = old.meta // {
    description = "cppcheck analysis of mfsclient + mfscommon";
  };
})
