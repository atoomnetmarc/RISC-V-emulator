/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#ifndef RiscvEmulatorConfig_H_
#define RiscvEmulatorConfig_H_

// Sort extension and subsets the same as: https://gcc.gnu.org/onlinedocs/gcc/RISC-V-Options.html
//
// All extension macros are given a default of 0 here.

// Integer Multiplication and Division extension.
#ifndef RVE_E_M
#define RVE_E_M 0
#endif

// Atomics extension.
#ifndef RVE_E_A
#define RVE_E_A 0
#endif

// Atomic Memory Operations extension.
#ifndef RVE_E_Zaamo
#define RVE_E_Zaamo 0
#endif

// Load-Reserved/Store-Conditional extension.
#ifndef RVE_E_Zalrsc
#define RVE_E_Zalrsc 0
#endif

// Compressed instructions extension.
#ifndef RVE_E_C
#define RVE_E_C 0
#endif

// Bit-Manipulation extension.
#ifndef RVE_E_B
#define RVE_E_B 0
#endif

// Control and Status Register Access extension.
#ifndef RVE_E_Zicsr
#define RVE_E_Zicsr 0
#endif

// Support misaligned loads and stores.
// When enabled, misaligned loads and stores are executed instead of
// raising a load-address-misaligned or store-address-misaligned trap.
// Instruction address misalignment always traps, regardless of this option.
#ifndef RVE_E_Zicclsm
#define RVE_E_Zicclsm 0
#endif

// Instruction-Fetch Fence extension.
#ifndef RVE_E_Zifencei
#define RVE_E_Zifencei 0
#endif

// Bit-Manipulation extension: Address calculation subset.
#ifndef RVE_E_Zba
#define RVE_E_Zba 0
#endif

// Bit-Manipulation extension: Basic bit manipulation subset.
#ifndef RVE_E_Zbb
#define RVE_E_Zbb 0
#endif

// Bit-Manipulation extension: Carry-less multiplication subset.
#ifndef RVE_E_Zbc
#define RVE_E_Zbc 0
#endif

// Scalar crypto extension: Carry-less multiplication subset.
#ifndef RVE_E_Zbkc
#define RVE_E_Zbkc 0
#endif

// Bit-Manipulation extension: Single-bit operation subset.
#ifndef RVE_E_Zbs
#define RVE_E_Zbs 0
#endif

// Scalar crypto extension: Byte and bit permutation subset.
#ifndef RVE_E_Zbkx
#define RVE_E_Zbkx 0
#endif

// Scalar crypto extension: Bit manipulation for cryptography subset.
#ifndef RVE_E_Zbkb
#define RVE_E_Zbkb 0
#endif

// Compressed instructions extension: additional compressed instructions subset.
#ifndef RVE_E_Zcb
#define RVE_E_Zcb 0
#endif

// Compressed May-Be-Operations extension.
#ifndef RVE_E_Zcmop
#define RVE_E_Zcmop 0
#endif

// Integer Conditional Operations extension.
#ifndef RVE_E_Zicond
#define RVE_E_Zicond 0
#endif

// Counter extension.
#ifndef RVE_E_Zicntr
#define RVE_E_Zicntr 0
#endif

// Supervisor-mode address translation (Sv32).
#ifndef RVE_E_Sv32
#define RVE_E_Sv32 0
#endif

// Non-Temporal Locality Hint extension.
#ifndef RVE_E_Zihintntl
#define RVE_E_Zihintntl 0
#endif

// Pause Hint extension.
#ifndef RVE_E_Zihintpause
#define RVE_E_Zihintpause 0
#endif

// May-Be-Operations extension.
#ifndef RVE_E_Zimop
#define RVE_E_Zimop 0
#endif

// Multiplication subset of the M extension.
#ifndef RVE_E_Zmmul
#define RVE_E_Zmmul 0
#endif

// Weak function hook.
#ifndef RVE_FEATURE_HOOK
#define RVE_FEATURE_HOOK 0
#endif

// Built-in disassembly rendering.
#ifndef RVE_FEATURE_DISASM
#define RVE_FEATURE_DISASM 0
#endif

// ---------------------------------------------------------------------------
// Implication blocks.

// M implies Zmmul.
#if (RVE_E_M == 1)
#undef RVE_E_Zmmul
#define RVE_E_Zmmul 1
#endif

// Enable all Atomics extension subsets.
#if (RVE_E_A == 1)
#undef RVE_E_Zaamo
#define RVE_E_Zaamo 1
#undef RVE_E_Zalrsc
#define RVE_E_Zalrsc 1
#endif

// Zbkb shares the andn, orn, xnor, rol, ror, rori, rev8, sext.b and sext.h
// instructions with Zbb.
#if (RVE_E_Zbkb == 1)
#undef RVE_E_Zbb
#define RVE_E_Zbb 1
#endif

// Enable all Bit-Manipulation extension subsets.
#if (RVE_E_B == 1)
#undef RVE_E_Zba
#define RVE_E_Zba 1
#undef RVE_E_Zbb
#define RVE_E_Zbb 1
#undef RVE_E_Zbc
#define RVE_E_Zbc 1
#undef RVE_E_Zbs
#define RVE_E_Zbs 1
#undef RVE_E_Zbkb
#define RVE_E_Zbkb 1
#undef RVE_E_Zbkx
#define RVE_E_Zbkx 1
#endif

// Zbc implies Zbkc.
#if (RVE_E_Zbc == 1)
#undef RVE_E_Zbkc
#define RVE_E_Zbkc 1
#endif

// Zcb implies C.
#if (RVE_E_Zcb == 1)
#undef RVE_E_C
#define RVE_E_C 1
#endif

// Zicntr implies Zicsr.
#if (RVE_E_Zicntr == 1)
#undef RVE_E_Zicsr
#define RVE_E_Zicsr 1
#endif

// Sv32 implies Zicsr.
#if (RVE_E_Sv32 == 1)
#undef RVE_E_Zicsr
#define RVE_E_Zicsr 1
#endif

#endif
