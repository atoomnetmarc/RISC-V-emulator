# Noinline on cold paths

## Why

GNU89 `extern inline` and the inlining rules of the compiler copy small functions to every call site. On a hot path that is the intent. On a cold path it wastes flash: every decode site gets a copy, while the code runs at most once per trap.

## Rule

A function may be marked `__attribute__((noinline))` when all of these hold:

- The path is cold: reached at most once per exceptional event, never per executed instruction in normal operation.
- Enough call sites duplicate the body. With only a few call sites, inlining can be smaller.
- The body has no timing-critical effect.

`noinline` is never allowed in normal operation: instruction fetch, decode, execute, and the trap check stay inline.

## Proven example

`RiscvEmulatorTrapFlagIllegalInstruction()` (`include/RiscvEmulatorTrapFlag.h`) sets the trap flag and has 21 call sites. Inlined, it costs about 10 bytes per site. As a `noinline` function it costs a 4-byte `call` per site. This saves 582 bytes in total over 22 AVR environments, with zero regressions.
