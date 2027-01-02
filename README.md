# roblox-c

run with:
```sh
clang++ -std=c++17 main.cpp compiler.cpp -lclang-cpp -lLLVM -o main
./main input.c output.lua
```

test with:
```sh
clang++ -std=c++17 tests.cpp compiler.cpp -lclang-cpp -lLLVM -o tests
./tests
```
