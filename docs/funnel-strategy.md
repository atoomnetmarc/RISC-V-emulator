# Funnel strategy

A **funnel** is a single `static inline` handler that merges semantically identical instruction variants (for example an R-type instruction and its I-type immediate variant) into one body, dispatching on named decoder constants such as `FUNCT3_*`.

## Why

Without a funnel, the body of each variant is duplicated in source and, after inlining, also duplicated in the generated code.

A funnel halves this duplication and keeps paired variants semantically equal.

## Rules for writing a funnel

1. **One operand, computed once.** Determine the shared operand (register value or immediate) a single time, before dispatching. Sign/zero-extension must happen exactly once, at the right place.
2. **Hoist the load and the store.** Read the operands into locals and write the destination once from a single `result` variable, outside the dispatch switch. The compiler then shares the scaffolding across all variants; a load or store inside each case duplicates it. Measured on the operation funnel: −3,434 flash bytes over 21 AVR environments, zero regressions.
3. **Dispatch on named constants.** Use the existing `FUNCT3_*` / `FUNCT7_*` constants, never raw bit values.
4. **Hooks and disassembly live inside the funnel.** Select the instruction name with a small switch (CSR-funnel style). Pseudoinstruction detection (e.g. `nop`, `mv`, `not`, `seqz`) is deterministic from the decoded fields and belongs in the funnel too.
5. **Respect decode-once.** The funnel receives already-decoded values (fields, pointers) as arguments and never reads `state->instruction.*` itself. See [decode-once.md](decode-once.md).
6. **Report recognition.** The funnel returns whether it handled the instruction, so the caller keeps ownership of the `illegalinstruction` trap.
7. **Natural style, no bit-magic.** Express signedness with casts, never with bit tricks. See [no-bit-magic.md](no-bit-magic.md).
8. **Share the call site.** The compiler inlines the funnel once per call site, so three call sites give three copies. Let all case labels that select the same funnel fall through to one call. Pass the decoded combined constant (e.g. `funct7_3`, `imm11_5funct3`) as the variant argument. The `.lss` listing of the shift funnels confirms this. Measured: -2,240 flash bytes over 22 AVR environments for the shift pairs, versus +638 for the same two funnels with separate call sites.
9. **Measure first.** Record flash size per build environment before and after (e.g. `avr-size` per PlatformIO env). A funnel that regresses size or speed is reverted.
10. **Inspect the assembly.** Size numbers alone do not explain _why_ a change won or lost. Check these points in the generated `.lss` listing:
    - Are repeated reads merged into one?
    - Is the dispatch a jump table?
    - Is anything inlined or duplicated unexpectedly?

## Proven examples

- `RiscvEmulatorCSR()` (`include/RiscvEmulatorExtensionZicsr.h`) — the original funnel; ~900 bytes saved per environment.
- Operation funnel for the R-type/I-type pairs `add/addi`, `slt/slti`, `sltu/sltiu`, `xor/xori`, `or/ori`, `and/andi` (`include/RiscvEmulatorExtensionI.h`) — hoisted load/store and natural cast compares; −3,434 flash bytes over 21 AVR environments, zero regressions.
- Shift funnels `RiscvEmulatorShiftOperation`/`RiscvEmulatorShiftOperationImmediate` for `sll/slli`, `srl/srli`, `sra/srai` (`include/RiscvEmulatorExtensionI.h`) — one shared call site per funnel, decoded combined constant (`funct7_3` / `imm11_5funct3`) as variant; −2,240 flash bytes over 22 AVR environments, zero regressions (commit 77e2718).

## When not to funnel

Variants that only share `funct3` but differ by `funct7` (e.g. `sub` vs `add`) have different behaviour and stay outside the funnel.

Variants with a different encoding (shifts with `shamt`, branches) can still share a funnel. The funnel must then dispatch on the encoding difference itself, for example by taking the shift amount and the variant as decoded arguments. Measure first: a `switch` inside a byte loop can cost more than the funnel saves, as it does in the operation funnel.
