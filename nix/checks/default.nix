{
  pkgs,
  self,
}:
{
  nix-nixfmt = import ./nix-nixfmt.nix { inherit pkgs self; };
  nix-deadnix = import ./nix-deadnix.nix { inherit pkgs self; };
  nix-statix = import ./nix-statix.nix { inherit pkgs self; };
  nix-nil = import ./nix-nil.nix { inherit pkgs self; };
}
