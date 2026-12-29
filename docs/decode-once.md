# Decode-once principle

Every field of the instruction decoder union (`state->instruction.*`) must be read **exactly once** per executed instruction.

## Why

`state->instruction` lives in RAM and is loaded once per instruction via `RiscvEmulatorLoad()`.

Every subsequent field read is a bitfield extraction from RAM.

On AVR each 32-bit read costs multiple `ld` plus shift/mask instructions.

The compiler cannot reliably merge these reads (common subexpression elimination) across call boundaries, because `state` is a pointer and callees may alias it.

Repeated field reads therefore become real, repeated decodes in the generated assembly.

## The rule

1. Decode each needed field once into a local variable.
2. Pass the decoded value down to callees as a function argument.
3. Never re-read `state->instruction.*` inside instruction handlers.
4. Always use the fields of the instruction decoder struct/union to extract values. Manual bit logic is forbidden: do not write `& 0b11111` or `>> 5`, and do not re-shift or re-mask decoded fields. If a value is not directly available as a field, use or add a decoder struct/union. Examples are `RiscvInstructionTypeSDecoderImm_u`, `RiscvInstructionTypeBDecoderImm_u`, `RiscvInstructionTypeUDecoderImm_u`, `RiscvInstructionTypeJDecoderImm_u`, `RiscvInstructionTypeRShift_t` and `RiscvInstructionTypeIShiftByConstant_t`.

   Exception: use a named compose helper, not a decoder union, to combine decoded fields into one switch key (e.g. `funct7` + `funct3`, or `op` + `funct3`). Examples are `RiscvEmulatorDecodeFunct7Funct3()` in `RiscvEmulatorTypeR.h` and `RiscvEmulatorDecodeOpFunct3()` in `RiscvEmulatorTypeC.h`. A union does not work here, because GCC's `-Wconversion` warns for every runtime store of a wider integer into a narrower bitfield, even with a cast or mask. The helper keeps the shift/or in the decoder layer, written once, not at the call sites.

5. Decode a field in the main loop switch only when multiple cases share it (multi-consumer). A field consumed by exactly one handler is decoded inside that handler.

The main loop follows this rule: `rd`, `rs1`, `rs2`, `funct3`, `funct7` and the I-type `imm` are decoded once in `RiscvEmulatorLoop()` (`include/RiscvEmulator.h`) and passed down to the opcode handlers.

Single-consumer fields (S-imm, B-imm, J-imm, U-imm, `funct12`, CSR `imm`, `funct5`, `funct3_shifts`, `shamt`) are decoded inside their owning handler.

## Writes to x0

The decoder points `rd` at `state->discard` when the instruction selects x0. Handlers write `rd` unconditionally and do not check `rdnum`. A load to x0 therefore still accesses memory, as the ISA requires. Hooks get the address of the real register in `hc.rd`, so a trace shows x0 as zero.

Exception: `SC.W` checks `rdnum`, because the AVR `linux-mmu` build is larger without that check.

## Style for temporary variables

- Name the local after the decoded field, in the type it is used as: `uint8_t rdnum`, `uint8_t funct3`, `uint8_t funct7`, `int16_t imm`, `uint8_t shamt`, `uint16_t funct12`, `uint8_t funct3_shifts`.
- For values decoded via a decoder union, use a dedicated decoder variable named `immdecoder` (or `<field>decoder`), zero-initialized, with the bit fields assigned from the instruction struct and the final value read from the union:

  ```c
  RiscvInstructionTypeSDecoderImm_u immdecoder = {0};
  immdecoder.bit.imm4_0 = state->instruction.stype.imm4_0;
  immdecoder.bit.imm11_5 = state->instruction.stype.imm11_5;
  int16_t offset = immdecoder.imm;
  ```

- When a call site needs a value that is only decoded inside the handler, pass the raw decoder-struct field as the argument and let the handler decode it; do not duplicate the decode at the call site.
- Keep case bodies in the main loop as plain one-line calls; any extra decode needed only by that case goes into a local variable inside the case block.
