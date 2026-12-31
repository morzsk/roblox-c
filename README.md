# roblox-c

Print the Clang AST for a C function that adds two integers.

```sh
nix develop
clang++ -std=c++17 main.cpp -lclang-cpp -lLLVM -o main
./main
```
