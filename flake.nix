{
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  inputs.ft8_lib = {
    url = "github:kgoba/ft8_lib";
    flake = false;
  };

  outputs = { self, nixpkgs, ft8_lib }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" "x86_64-darwin" "aarch64-darwin" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in {
      packages = forAllSystems (pkgs: {
        default = pkgs.stdenv.mkDerivation {
          pname = "libjugo";
          version = "0.1.0";
          src = self;
          FT8_LIB = "${ft8_lib}";
          enableParallelBuilding = true;
          doCheck = true;
          checkTarget = "test";
          installFlags = [ "PREFIX=$(out)" ];
          doInstallCheck = true;
          installCheckPhase = ''
            $CC -std=c11 -UNDEBUG -I$out/include tests/message.c -L$out/lib -Wl,-rpath,$out/lib -ljugo -o client
            ./client
          '';
        };
      });

      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          FT8_LIB = "${ft8_lib}";
        };
      });
    };
}
