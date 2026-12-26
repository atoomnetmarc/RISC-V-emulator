# ACT findings

Points to watch when you run the RISC-V Architectural Certification Tests (ACT) on the emulator. The points that apply only to Sv32 are in [act-sv32.md](act-sv32.md).

## Zcmop encoding

`c.mop.n` is encoded as `c.lui xN, 0` with an odd `N` (1, 3, ..., 15), not as `c.lui x0, n`.

The decoder matches with mask `0xF07F` and pattern `0x6001` (quadrant, funct3, bit 12 and bits 6:2), and also requires an odd `rd`. The mask must leave out bit 8, because that bit is part of `rd`. A mask with bit 8, such as `0xF1FF`, matches only half of the `N` values. The others then run as `c.lui` and write zero to `xN`.

## Zbc implies Zbkc

The RISC-V Unified Database (UDB) requires `Zbkc` whenever `Zbc` is present. The emulator enables `Zbkc` together with `Zbc` (`RiscvEmulatorConfig.h`). In the ACT script `gen_core.py`, both the `B` expansion and the standalone `Zbc` subset must list both extensions.

## RV32I UDB parameters

UDB defines these parameters only when the configuration has the extensions they belong to:

- `MEI_INTR_IMPL`, `MSI_INTR_IMPL`, `MTI_INTR_IMPL`: `Zicsr` + `Sm`
- `SEI_INTR_IMPL`, `SSI_INTR_IMPL`, `STI_INTR_IMPL`: `Zicsr` + `S`
- `MEDELEG_DELEGATABLE`, `MIDELEG_DELEGATABLE`: `S`

The ACT `core.yaml` template must therefore not always contain them. `gen_core.py` adds:

- the M-level interrupt flags when the configuration has `Zicsr`
- the delegation arrays and the S-level interrupt flags when the configuration has `Sv32`
