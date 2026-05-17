{
  mfsmount,
  mode,
  ...
}:

# Compile-only sanitizer builds. Manual run via `nix build .#sanitizer-asan`
# or `nix build .#sanitizer-tsan`. NOT in gating checks — sanitizers need
# runtime test execution to be valuable, and MooseFS has no in-process
# test harness reachable here.

assert builtins.elem mode [
  "asan"
  "tsan"
];

let
  sanitizerFlags = {
    asan = "-fsanitize=address,undefined -fno-omit-frame-pointer -g -O1";
    tsan = "-fsanitize=thread -fno-omit-frame-pointer -g -O1";
  };
in
mfsmount.overrideAttrs (old: {
  pname = "sanitizer-${mode}";

  configureFlags = old.configureFlags ++ [ "--enable-externalcflags" ];

  CFLAGS = sanitizerFlags.${mode};
  LDFLAGS = sanitizerFlags.${mode};

  hardeningDisable = [
    "fortify"
    "stackprotector"
    "pic"
  ];

  meta = old.meta // {
    description = "MooseFS mfsmount compiled with ${mode} sanitizer instrumentation";
  };
})
