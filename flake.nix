{
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  inputs.ft8_lib = {
    url = "github:kgoba/ft8_lib";
    flake = false;
  };

  outputs = { self, nixpkgs, ft8_lib }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in {
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          FT8_LIB = "${ft8_lib}";
        };
      });
    };
}
