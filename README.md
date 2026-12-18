# ARM-CPU-Fuzzer
C++ ARM64 CPU fuzzer implementing differential testing to validate randomized instruction execution against reference implementations and detect CPU bugs

How to run with the executable
```
chmod +x real_fuzz
./real_fuzz
```

How to compile
```
clang++ -std=c++17 -O2 -o real_fuzz real_fuzz.cpp
```
