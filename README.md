# Description

This is my attempt at an RV32 RISC-V CPU emulator. I wrote it to better understand RISC-V instructions.

The emulator is written mainly for 8-bit AVR microcontrollers. It aims to be as small as possible and reasonably fast. It does not depend on any specific CPU architecture: it also runs on a 32-bit ATSAMD21G18A and on [x86-64 Linux and Windows](https://github.com/atoomnetmarc/RISC-V-emulator-Native).

# Status

Done. It works for me. Goal reached. Good enough. Feeling satisfied with the results.

Maybe I will add some more extensions when I feel like it. I am not going to add floating point support. I tried, then threw away the code because it did not work.

# Supported compilers

- GCC (GNU Compiler Collection)
- Clang
- TinyCC
- Intel oneAPI

# Goal

Implement [RV32I](https://en.wikipedia.org/wiki/RISC-V#ISA_base_and_extensions) and a number of extensions, and learn how it all works along the way.

An extension counts as working when all its instructions pass the [riscv-arch-test](https://github.com/riscv/riscv-arch-test) of the RISC-V Foundation Architecture Test SIG. I run that test with [RISC-V-emulator-ACT](https://github.com/atoomnetmarc/RISC-V-emulator-ACT).

| Description                                  | Extension   | Subset | Working?                |
| :------------------------------------------- | :---------- | ------ | :---------------------- |
| Base Integer Instruction Set 32-bit          | RV32I       |        | :ballot_box_with_check: |
| Integer Multiplication and Division          | M           |        | :ballot_box_with_check: |
| Multiplication subset                        | M           | Zmmul  | :ballot_box_with_check: |
| Atomic Memory Operations                     | A           | Zaamo  | :ballot_box_with_check: |
| Load-Reserved/Store-Conditional Instructions | A           | Zalrsc | :ballot_box_with_check: |
| Atomic Compare-and-Swap                      | Zacas       |        | :ballot_box_with_check: |
| Compressed Instructions                      | C           |        | :ballot_box_with_check: |
| Address calculation                          | B           | Zba    | :ballot_box_with_check: |
| Basic bit manipulation                       | B           | Zbb    | :ballot_box_with_check: |
| Carry-less multiplication                    | B           | Zbc    | :ballot_box_with_check: |
| Carry-less multiplication for Cryptography   | B           | Zbkc   | :ballot_box_with_check: |
| Bit manipulation for Cryptography            | B           | Zbkb   | :ballot_box_with_check: |
| Byte and bit permutation for Cryptography    | B           | Zbkx   | :ballot_box_with_check: |
| Single-bit operation                         | B           | Zbs    | :ballot_box_with_check: |
| Additional compressed instructions           | C           | Zcb    | :ballot_box_with_check: |
| Compressed May-Be-Operations                 | Zcmop       |        | :ballot_box_with_check: |
| May-Be-Operations                            | Zimop       |        | :ballot_box_with_check: |
| Integer Conditional Operations               | Zicond      |        | :ballot_box_with_check: |
| Counter                                      | Zicntr      |        | :ballot_box_with_check: |
| Non-Temporal Locality Hint                   | Zihintntl   |        | :ballot_box_with_check: |
| Pause Hint                                   | Zihintpause |        | :ballot_box_with_check: |
| Control and Status Register Access           | Zicsr       |        | :ballot_box_with_check: |
| Instruction-Fetch Fence                      | Zifencei    |        | :ballot_box_with_check: |

The emulator can be configured to enable specific extensions and subsets. The list of defines and their default values is located in [include/RiscvEmulatorConfig.h](include/RiscvEmulatorConfig.h).

For example, to enable the `M` extension, compile with `-DRVE_E_M=1`.

# Extension exclusion

The emulator does not implement these extensions, because they have no use in it.

| Extension | Reason                                             |
| :-------- | :------------------------------------------------- |
| Zicbom    | Cache-block management; the emulator has no cache. |
| Zicbop    | Cache prefetch hints; the emulator has no cache.   |
| Zicboz    | Cache-block zeroing; the emulator has no cache.    |
| Zihpm     | Hardware performance monitors.                     |

# Testing

During development I usually run the riscv-arch-test only on the configuration with all extensions enabled. You can also test every combination: use the `--full` option of the client in [RISC-V-emulator-ACT](https://github.com/atoomnetmarc/RISC-V-emulator-ACT#client).

As a basic check, I compile all combinations of extensions and subsets. They are listed in [platformio_isa-extension-combination_env.ini](https://github.com/atoomnetmarc/RISC-V-emulator-Native/blob/main/platformio_isa-extension-combination_env.ini). Compiling them all takes about 5 minutes on my fastest machine.

# How it works

## Decoding

The emulator decodes instructions with packed bitfield structs. When the bits of a value are scattered over the instruction, a union of two helper structs puts them in the right order. This avoids manual bit shifting.

Decoding takes at most two steps:

1. A `switch()` in `RiscvEmulatorLoop()` sorts the instruction by opcode into its group, such as R-type or I-type.
2. When needed, a second, nested `switch()` selects the exact instruction and executes it.

## Exceptions

All synchronous exceptions take the same route:

1. The instruction calls `RiscvEmulatorRaiseException(state, cause, tval)`.
2. The core records the first pending cause. Only one exception can be pending per instruction.
3. At the end of the instruction, `RiscvEmulatorTrap()` writes `mcause`, `mtval`, `mepc` and `mstatus`, and jumps to `mtvec`.

## Control and status registers (CSRs)

All CSR access goes through one `switch()` in `RiscvEmulatorGetCSRAddress()`. It returns the address of the CSR and its access flags. A `switch()` keeps this metadata in flash on AVR, where a `static const` table would be copied to RAM.

Access to an unimplemented CSR raises an illegal-instruction trap. So does a write to a read-only CSR. The PMU, PMP and `mstateen` arrays are ranges that always read as zero.

# Your implementation

Your own project must provide a file called `RiscvEmulatorImplementationSpecific.h` with these functions:

```c
/**
 * Loads bytes from emulator to RISC-V.
 *
 * @param address The byte address in memory.
 * @param destination The destination address to copy the data to.
 * @param length The length in bytes of the data.
 * @return true when the address is mapped, false otherwise.
 */
inline bool RiscvEmulatorLoad(uint32_t address, void *destination, uint8_t length)
{
    return true;
}

/**
 * Stores bytes from RISC-V to emulator.
 *
 * @param address The byte address in memory.
 * @param source The source address to copy the data from.
 * @param length The length in bytes of the data.
 * @return true when the address is mapped, false otherwise.
 */
inline bool RiscvEmulatorStore(uint32_t address, const void *source, uint8_t length)
{
    return true;
}

/**
 * Handles a fault where the instruction is somehow not recognized.
 *
 * Something wrong happened at the current program counter.
 * Use a listing file of the RISC-V program to better understand the issue.
 * The failed machine instruction is found in state.instruction.value.
 */
inline void RiscvEmulatorIllegalInstruction(RiscvEmulatorState_t *state)
{
}

/**
 * Handles an ECALL.
 */
inline void RiscvEmulatorHandleECALL(RiscvEmulatorState_t *state)
{
}

/**
 * Handles an EBREAK.
 */
inline void RiscvEmulatorHandleEBREAK(RiscvEmulatorState_t *state) {
}
```

## Memory access

`RiscvEmulatorLoad` and `RiscvEmulatorStore` return `false` for an unmapped address. With `Zicsr` enabled, the core turns that into an instruction, load or store access fault (`mcause` 1, 5 or 7). Without `Zicsr` it is a fatal trap.

You only provide access to physical memory. The core handles virtual memory in `RiscvEmulatorLoadVirtual()` and `RiscvEmulatorStoreVirtual()`, which every fetch, load and store goes through:

- With `RVE_E_Sv32=0` they pass the call on to `RiscvEmulatorLoad` and `RiscvEmulatorStore`.
- With `RVE_E_Sv32=1` they translate the virtual address through Sv32 and split an access that crosses a page boundary into two chunks. They raise a page fault or access fault when the translation fails.

## Time source

With `Zicntr` enabled, the `time` CSR shows the time of your platform. Define `RVE_TIME_SOURCE(state)` in `RiscvEmulatorImplementationSpecific.h` to return a free-running counter, for example the host clock or CLINT `mtime`:

```c
#define RVE_TIME_SOURCE(state) my_platform_time()
```

Without this macro, `time` counts instructions. The emulator then needs no clock, but `time` does not follow real time.

## Main program

Your program provides RAM, initializes the emulator, and then keeps calling `RiscvEmulatorLoop()`. For example:

```c
#include <RiscvEmulator.h>

uint8_t memory[RAM_LENGTH];

RiscvEmulatorState_t RiscvEmulatorState;

int main(void)
{
    RiscvEmulatorInit(&RiscvEmulatorState, sizeof(memory));

    for (;;)
    {
        RiscvEmulatorLoop(&RiscvEmulatorState);
    }
}
```

This library can change without notice.

To debug on AVR with debugWIRE or JTAG, you can use the library in Microchip Studio.

To use it in PlatformIO, add this to `platformio.ini`:

```ini
[env:myenv]
lib_deps =
  https://github.com/atoomnetmarc/RISC-V-emulator.git
```

# Hooks and disassembly

The emulator has two optional features that show what happens inside it:

- **`RVE_FEATURE_HOOK`** calls a function of yours before and after every instruction. Use it to count instructions, write the mnemonic to an LCD, write a log, and so on.
- **`RVE_FEATURE_DISASM`** prints a readable trace of every instruction, with mnemonic, operands and results. You choose the output channel by overriding the weak function `RiscvEmulatorDisasmPrintf`.

Both are off by default (`0`) and then add no code. You can enable either one, or both.

## Generic hook (`RVE_FEATURE_HOOK`)

Enable with `-D RVE_FEATURE_HOOK=1`. Implement your own non-weak `RiscvEmulatorHook` to receive a `RiscvEmulatorHookContext_t` before (`hook == HOOK_BEGIN`) and after (`hook == HOOK_END`) every instruction:

```c
void RiscvEmulatorHook(
    const RiscvEmulatorState_t *state,
    const RiscvEmulatorHookContext_t *context) {
    // Example: write the mnemonic to an LCD.
    lcd_puts(context->instruction);
}
```

A weak function cannot be overridden in the same translation unit. If your hook is in the same file as the include, define `RVE_HOOK_OVERRIDE` first:

```c
#define RVE_HOOK_OVERRIDE 1
#include <RiscvEmulator.h>
```

The context contains the instruction name, register numbers/pointers/names, immediate, memory location, and more. You choose how much to use.

## Disassembly rendering (`RVE_FEATURE_DISASM`)

Enable with `-D RVE_FEATURE_DISASM=1`. The emulator then formats each instruction as text and passes it to `RiscvEmulatorDisasmPrintf`. Override that weak function to choose where the text goes. If your version is in the same file as the include, define `RVE_DISASM_PRINTF_OVERRIDE` first:

```c
#define RVE_DISASM_PRINTF_OVERRIDE 1
#include <RiscvEmulator.h>
#include <stdarg.h>

void RiscvEmulatorDisasmPrintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}
```

The build only contains the text functions for the extensions that you enable.

### On AVR (keeping format strings in flash)

AVR has little SRAM, and string literals are normally copied to RAM at startup. To keep the format strings in flash, define `RVE_DISASM_FMT(s)` as `PSTR(s)`. Put the definition in `RiscvEmulatorImplementationSpecific.h`, because the library includes that file before `RiscvEmulatorDisasm.h`. A `-D` build flag does not work here: the shell breaks the parentheses.

```c
#define RVE_DISASM_FMT(s) PSTR(s)
```

```c
void RiscvEmulatorDisasmPrintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf_P(stdout, fmt, ap);
    va_end(ap);
}
```

### Combining both

With both features enabled, the emulator calls your hook first and then prints the trace. On AVR, for example, the hook can write the mnemonic to a TFT while the full trace goes to the UART.

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
