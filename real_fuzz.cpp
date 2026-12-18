#include <iostream>
#include <cstdint>
#include <random>
#include <string>
using namespace std;

/*Opcodes to add
* SIGILL
* MSR/MRS
* LDP/STP
*/

constexpr int num_opcodes = 15; // the number of possible opcodes

// Native ARM64 instructions that will be tested
enum class Opcode{
    ADD,
    SUB,
    EOR,
    AND,
    ORR,
    MUL,
    UMULH,
    SMULH,
    UDIV,
    SDIV,
    ADDS_FLAGS, 
    SUBS_FLAGS,
    STP_LDP_LO,
    STP_LDP_HI,
    NZCV_RT
};

struct TestCase {
    // this is the opcode being tested 
    Opcode opcode;
    // these are the two input test cases
    uint64_t a;
    uint64_t b;
};

// Native ARM64 execution

uint64_t execute_native(const TestCase& test)
{
    uint64_t result = 0;

     switch (test.opcode) {
        // just picks which opcode to run
        /*
        * %0 %1 %3 are place holders for registers
        * so you would end up with add x8, x9, x10 for example
        */
        case Opcode::ADD:
            asm volatile(
                "add %0, %1, %2"
                : "=r"(result) // this is the result, or the %0 placeholder
                : "r"(test.a), "r"(test.b) // these are the inputs loaded into the registers
            );
            break;

        case Opcode::SUB:
            asm volatile(
                "sub %0, %1, %2"
                : "=r"(result)
                : "r"(test.a), "r"(test.b)
            );
            break;

        case Opcode::EOR:
            asm volatile(
                "eor %0, %1, %2"
                : "=r"(result)
                : "r"(test.a), "r"(test.b)
            );
            break;

        case Opcode::AND:
            asm volatile(
                "and %0, %1, %2"
                : "=r"(result)
                : "r"(test.a), "r"(test.b)
            );
            break;

        case Opcode::ORR:
            asm volatile(
                "orr %0, %1, %2"
                : "=r"(result)
                : "r"(test.a), "r"(test.b)
            );
            break;
        
        case Opcode::MUL:
            asm volatile(
            "mul %0, %1, %2"
            : "=r"(result)
            :"r"(test.a), "r"(test.b)
            );
            break;

        case Opcode::UMULH:
            asm volatile(
                "umulh %0, %1, %2"
                : "=r"(result)
                :"r"(test.a), "r"(test.b));
            break;
            
        case Opcode::SMULH:
            asm volatile(
                "smulh %0, %1, %2"
                : "=r"(result)
                : "r"(test.a), "r"(test.b)
            );
            break;
        
        case Opcode::UDIV:
            asm volatile(
                "udiv %0, %1, %2"
                : "=r"(result)
                :"r"(test.a), "r"(test.b)
            );
            break;

        case Opcode::SDIV:
            asm volatile(
                "sdiv %0, %1, %2"
                : "=r"(result)
                :"r"(test.a), "r"(test.b)
            );
            break;
        
        case Opcode::ADDS_FLAGS: {
            uint64_t flags;
            uint64_t tmp;
            asm volatile(
                "adds %0, %2, %3\n" // lowkey no clue what this does
                "mrs %1, nzcv"
                : "=&r"(tmp), "=&r"(flags)
                : "r"(test.a), "r"(test.b)
                : "cc"
            );
            result = flags;
            break;
        }

        case Opcode::SUBS_FLAGS: {
            uint64_t flags;
            uint64_t tmp;
            asm volatile(
                "subs %0, %2, %3\n" 
                "mrs %1, nzcv"
                : "=&r"(tmp), "=&r"(flags)
                : "r"(test.a), "r"(test.b)
                : "cc"
            );
            result = flags;
            break;
        }
        
        case Opcode::STP_LDP_LO:
        case Opcode::STP_LDP_HI: {
            uint64_t buf[2] = {0, 0};
            uint64_t lo, hi;
            asm volatile(
                "stp %2, %3, [%4]\n"
                "ldp %0, %1, [%4]"
                : "=&r"(lo), "=&r"(hi)
                : "r"(test.a), "r"(test.b), "r"(buf)
                : "memory"
            );
            break;
        }
        
        case Opcode::NZCV_RT: {
            uint64_t out;
            asm volatile(
                "msr nzcv, %1\n"
                "mrs %0, nzcv"
                : "=r"(out)
                : "r"(test.a)
                : "cc"
            );
            result = out;
            break;
        }
    }
    return result;
}

// reference implementation

uint64_t execute_reference(const TestCase& test)
{
    // computes the same thing as the reference implementation in C++
    // this is the expected output that reference will be tested against
    switch(test.opcode){
        case Opcode::ADD:
            return test.a + test.b;
            break;

        case Opcode::SUB:
            return test.a - test.b; 
            break;
        
        case Opcode::EOR:
            return test.a ^ test.b;

        case Opcode:: AND:
            return test.a & test.b;

        case Opcode:: ORR:
            return test.a | test.b;

        case Opcode::MUL:
            return test.a * test.b;
        
        case Opcode::UMULH:
            return (uint64_t)(((unsigned __int128)test.a * test.b) >> 64);

        case Opcode::SMULH:
            return (uint64_t)(((__int128)(int64_t)test.a * (int64_t)test.b) >> 64);
        
        case Opcode::UDIV:
        if(test.b == 0){ //divide by zero error
            return 0;
        }
        return test.a / test.b;

        case Opcode::SDIV: {
            int64_t a = (int64_t)test.a;
            int64_t b = (int64_t)test.b;
            if(b == 0){ // divide by zero error
                return 0;
            }
            if(a == INT64_MIN && b == -1){
                return (uint64_t)INT64_MIN;
            }
            return (uint64_t)(a / b);
        }

        case Opcode::ADDS_FLAGS: {
            uint64_t r = test.a + test.b;
            uint64_t N = r >> 63;
            uint64_t Z = (r == 0);
            uint64_t C = (r < test.a);
            uint64_t V = ((test.a ^ r) & (test.b ^ r)) >> 63;
            return (N << 31) | (Z << 30) | (C << 29) | (V << 28);
        }

        case Opcode:: SUBS_FLAGS: {
            uint64_t r = test.a - test.b;
            uint64_t N = r >> 63;
            uint64_t Z = (r == 0);
            uint64_t C = (test.a >= test.b); // carry the flag
            uint64_t V = ((test.a ^ test.b) & (test.a ^ r)) >> 63;
            return (N << 31) | (Z << 30) | (C << 29) | (V << 28);
        }

        case Opcode::STP_LDP_LO: 
            return test.a;
        case Opcode::STP_LDP_HI:
            return test.b;
        case Opcode::NZCV_RT:
            return test.a & 0xF0000000ULL; // only bits 31:28 are writable
    }
    return 0;
}

// the instruction names

string opcode_name(Opcode op)
{
    // turns the opcode into a string for when there is a mismatch
    switch(op){
        case Opcode::ADD: return "ADD";
        case Opcode::SUB: return "SUB";
        case Opcode::EOR: return "EOR";
        case Opcode::AND: return "AND";
        case Opcode::ORR: return "ORR";
        case Opcode::MUL: return "MUL";
        case Opcode::UMULH: return "UMULH";
        case Opcode::SMULH: return "SMULH";
        case Opcode::UDIV: return "UDIV";
        case Opcode::SDIV: return "SDIV";
        case Opcode:: ADDS_FLAGS: return "ADDS_FLAGS";
        case Opcode:: SUBS_FLAGS: return "SUBS_FLAGS";
        case Opcode:: STP_LDP_LO: return "STP_LDP_LO";
        case Opcode:: STP_LDP_HI: return "STP_LDP_HI";
        case Opcode:: NZCV_RT: return "NZCV_RT";
    }
    return "UNKNOWN";
}

// the actual fuzzing logic
int main(int argc, char* argv[])
{
    uint64_t seed = 12345; // you can also pass in your own seed on the command line 

    if(argc > 1){
        seed = stoull(argv[1]);
    }

    mt19937_64 rng(seed); // this creates a random number generator

    constexpr uint64_t iterations = 1000000; // constexpr means the variable will be evaluated at compile time

    cout << "*********************" << endl;
    cout << "Arm64 CPU Fuzzer" << endl;
    cout << "Probably will only work on Mac M3 btw" << endl;
    cout << "Seed: " << seed << endl;
    cout << "Iterations: " << iterations << endl;
    cout << endl;

    for(uint64_t i=0; i<iterations; i++){
        TestCase test;
        // builds a random test case
        test.opcode = static_cast<Opcode>(rng() % 5); // generates a number between 0-4 and turns it into an opcode
        test.a = rng(); // random 64 bit values
        test.b = rng();

        // compute an expected value and random value and make sure they match
        uint64_t expected = execute_reference(test);
        uint64_t actual = execute_native(test);

        if(expected != actual){
            cout << "***************" << endl;
            cout << "Mismatch Found!" << endl;
            cout << "Seed: " << seed << endl;
            cout << "Instruction: " << opcode_name(test.opcode) << endl;
            cout << hex;
            cout << "Operand A: 0x" << test.a << endl;
            cout << "Operand B: 0x" << test.b << endl;
            cout << "Expected: 0x" << expected << endl;
            cout << "Acutal: 0x" << actual << endl;

            return 1;
        }
        if(i % 100000 == 0) {
            cout << "Completed: " << i << endl;
        }
    }

    cout << "Fuzzing completed successfully" << endl;
    cout << "No bugs found!" << endl;

    return 0; 
}