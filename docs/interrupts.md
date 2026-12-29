# Interrupts and delegation

## mip and mie

`mip` and `mie` have these bits:

| Bit | Name | Access in `mip` | Set by |
| --: | :-- | :-- | :-- |
| 1 | SSIP | writable | software |
| 3 | MSIP | read-only | CLINT `MSIP` register |
| 5 | STIP | writable | software |
| 7 | MTIP | read-only | CLINT `mtimecmp` register |
| 9 | SEIP | writable | software or the platform |
| 11 | MEIP | read-only | platform interrupt controller |

`mip.SEIP` is split into a software-writable bit and a platform signal. A read returns the OR and a write only changes the software bit. `sip.SEIP` is read-only.

## Platform sources

The platform interrupt controller is a custom CSR pair: `0x8C0` sets and `0x8C1` clears the software-set platform bits in `mip_platform_software`. The device tick writes the device-driven bits in `mip_platform`, so the two sources do not overwrite each other. A `mip` read and the interrupt selection use the OR of `mip`, `mip_platform` and `mip_platform_software`.

The board also has a memory-mapped simple interrupt generator at `0x0C400000` for the same purpose. Bit 31 selects set; the low bits are the `mip` bits.

## Change flag

The interrupt selection only runs when `interruptchanged` is set, and it clears the flag. `RiscvEmulatorInit()`, a CSR write, `MRET` and `SRET` set the flag. A trap does not set it, because a trap never enables an interrupt.

A platform that changes `mip_platform` must set `interruptchanged` after the change. Without the flag the hart does not see the interrupt until the next CSR write, `MRET` or `SRET`.

## Delegation

`mideleg` accepts bits 1, 5 and 9. `medeleg` accepts the S-mode exception bits: 0 to 8, 12, 13, 15, 18 and 19. Bit 9 (ECALL from S-mode) and bit 11 (ECALL from M-mode) are not delegated.

## Priority and selection

The core selects an interrupt in this order:

1. The non-delegated interrupts, because interrupts to M-mode take priority over interrupts to S-mode.
2. The delegated interrupts.

Within each group the priority is MEI, MSI, MTI, SEI, SSI, STI.

A delegated interrupt never enters M-mode. It enters S-mode through `stvec`, `scause`, `sepc` and `sstatus`, and only in one of these cases:

- The active privilege is U-mode.
- The active privilege is S-mode and `sstatus.SIE` is set.

## ACT macros

The ACT `RVMODEL_SET_SEXT_INT`, `RVMODEL_CLR_SEXT_INT` and `RVMODEL_SET_SSW_INT` macros are injected through `# act-define` in the `.ini` generator. The ACT template stays generic and the emulator `.ini` owns the platform macro. The macros use `csrw` to the platform CSRs, so the M-, S- and U-mode tests raise MEI and SEI without T-SBI or the identity map.
