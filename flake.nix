{
  description = "Roblox C compiler";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
      llvm = pkgs.llvmPackages_21;
    in {
      devShells.x86_64-linux.default = (pkgs.mkShell.override { stdenv = llvm.stdenv; }) {
        buildInputs = [ llvm.libclang llvm.llvm ];
      };
    };
}
