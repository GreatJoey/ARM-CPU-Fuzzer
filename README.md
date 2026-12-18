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

The output should look something like this
```
ericjohnson@Mac cpu_fuzz % ./real_fuzz 
*********************
Arm64 CPU Fuzzer
Probably will only work on Mac M3 btw
Seed: 12345
Iterations: 1000000

Completed: 0
Completed: 100000
Completed: 200000
Completed: 300000
Completed: 400000
Completed: 500000
Completed: 600000
Completed: 700000
Completed: 800000
Completed: 900000
Fuzzing completed successfully
No bugs found!
```
