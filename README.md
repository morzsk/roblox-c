# roblox-c

run with:
```sh
clang++ -std=c++17 src/main.cpp src/compiler.cpp -lclang-cpp -lLLVM -o main
./main input.c output.lua
```

test with:
```sh
clang++ -std=c++17 src/tests.cpp src/compiler.cpp -lclang-cpp -lLLVM -o tests
./tests
```
