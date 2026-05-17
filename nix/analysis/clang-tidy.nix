{
  pkgs,
  mfsmount,
}:

# Overlay an analysis step on top of mfsmount's build phase. The build
# still runs (so compile_commands.json is fresh), then installPhase
# becomes the clang-tidy invocation.
mfsmount.overrideAttrs (old: {
  pname = "analysis-clang-tidy";

  nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.clang-tools ];

  installPhase = ''
    runHook preInstall

    mkdir -p "$out"

    # clang-tidy reads compile_commands.json from -p <dir>.
    clang-tidy \
      -p "$PWD" \
      --config-file=${../tool-configs/clang-tidy.yml} \
      mfsclient/*.c \
      > "$out/report.txt" 2>&1 || true

    # Keep only `warning:` and `error:` diagnostic lines. Skip `note:`
    # context lines — they're attached to a parent warning and their
    # line numbers shift with unrelated code edits, causing
    # false-positive regressions.
    grep -E '^[A-Za-z_/.][^:]*:[0-9]+:[0-9]+: (warning|error):' "$out/report.txt" \
      | sed -E "s|$PWD/||g; s|/nix/store/[a-z0-9]{32}-[^/]+/||g" \
      | sort -u > "$out/report-normalized.txt"

    runHook postInstall
  '';

  dontStrip = true;
  dontFixup = true;

  meta = old.meta // {
    description = "clang-tidy analysis of mfsmount";
  };
})
