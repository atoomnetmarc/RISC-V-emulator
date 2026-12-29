/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#ifndef RiscvEmulatorExtensionZicsr_H_
#define RiscvEmulatorExtensionZicsr_H_

#include "RiscvEmulatorConfig.h"

#if (RVE_E_Zicsr == 1)

#include <stdint.h>

#include <RiscvEmulatorImplementationSpecific.h>

#include "RiscvEmulatorDefine.h"
#include "RiscvEmulatorExtensionSv32.h"
#include "RiscvEmulatorHook.h"
#include "RiscvEmulatorTrapFlag.h"
#include "RiscvEmulatorType.h"

/**
 * Apply WARL behavior to a value written to a CSR.
 */
static inline uint32_t RiscvEmulatorCSRWriteMask(RiscvEmulatorState_t *state __attribute__((unused)), const uint16_t csrnum, uint32_t value) {
    switch (csrnum) {
        case RVE_CSR_MSTATUS:
            value &= RVE_CSR_MSTATUS_WRITE_MASK;
            // MPP is WARL: U (0), S (1) and M (3) are implemented; the
            // reserved value 2 maps to M.
            if ((value & RVE_CSR_MSTATUS_MPP_MASK) == RVE_CSR_MSTATUS_MPP_RESERVED) {
                value |= RVE_CSR_MSTATUS_MPP_MMODE;
            }
            break;
        case RVE_CSR_MISA:
            value = (value & RVE_CSR_MISA_WRITE_MASK) | RVE_CSR_MISA_MXL_RV32;
            break;
        case RVE_CSR_MEDELEG:
            value &= RVE_CSR_MEDELEG_WRITE_MASK;
            break;
        case RVE_CSR_MIDELEG:
            value &= RVE_CSR_MIDELEG_WRITE_MASK;
            break;
        case RVE_CSR_MIE:
            value &= RVE_CSR_MIE_WRITE_MASK;
            break;
        case RVE_CSR_MTVEC:
            value &= RVE_CSR_MTVEC_WRITE_MASK;
            break;
        case RVE_CSR_MCOUNTEREN:
            value &= RVE_CSR_MCOUNTEREN_WRITE_MASK;
            break;
        case RVE_CSR_MENVCFG:
            value &= RVE_CSR_MENVCFG_WRITE_MASK;
            break;
#if (RVE_E_Sv32 == 1)
        case RVE_CSR_SSTATUS: {
            // sstatus is a view on mstatus: keep the M-mode bits, including
            // TSR, TVM, TW and MPRV.
            uint32_t preserved = ((uint32_t)state->csr.mstatus.mie << RVE_CSR_MSTATUS_MIE_SHIFT) |
                                 ((uint32_t)state->csr.mstatus.mpie << RVE_CSR_MSTATUS_MPIE_SHIFT) |
                                 ((uint32_t)state->csr.mstatus.mpp << RVE_CSR_MSTATUS_MPP_SHIFT) |
                                 ((uint32_t)state->csr.mstatus.mprv << RVE_CSR_MSTATUS_MPRV_SHIFT) |
                                 ((uint32_t)state->csr.mstatus.tvm << RVE_CSR_MSTATUS_TVM_SHIFT) |
                                 ((uint32_t)state->csr.mstatus.tw << RVE_CSR_MSTATUS_TW_SHIFT) |
                                 ((uint32_t)state->csr.mstatus.tsr << RVE_CSR_MSTATUS_TSR_SHIFT);
            value = preserved | (value & RVE_CSR_SSTATUS_WRITE_MASK);
            break;
        }
        case RVE_CSR_SIE: {
            // sie is a view on mie: keep the M-mode bits.
            uint32_t writable = state->csr.mideleg.interrupts & RVE_CSR_MIE_WRITE_MASK;
            value = (state->csr.mie.mie & ~writable) | (value & writable);
            break;
        }
        case RVE_CSR_STVEC:
            value &= RVE_CSR_STVEC_WRITE_MASK;
            break;
        case RVE_CSR_SCOUNTEREN:
            value &= RVE_CSR_SCOUNTEREN_WRITE_MASK;
            break;
        case RVE_CSR_SENVCFG:
            value &= RVE_CSR_SENVCFG_WRITE_MASK;
            break;
        case RVE_CSR_SEPC:
            value &= RVE_CSR_SEPC_WRITE_MASK;
            break;
        case RVE_CSR_SIP: {
            // sip.SSIP is writable; sip.STIP and sip.SEIP are read-only.
            uint32_t writable = state->csr.mideleg.interrupts & RVE_CSR_MIP_SSIP;
            value = (state->csr.mip.mip & ~writable) | (value & writable);
            break;
        }
#endif
        case RVE_CSR_MSTATUSH:
            value &= RVE_CSR_MSTATUSH_WRITE_MASK;
            break;
        case RVE_CSR_SATP:
            value &= RVE_CSR_SATP_WRITE_MASK;
            // MODE is WARL: Bare (0) and Sv32 (1) are the only RV32 encodings.
            break;
        case RVE_CSR_MEPC:
            value &= RVE_CSR_MEPC_WRITE_MASK;
            break;
        case RVE_CSR_MIP:
            // mip.MEIP, mip.MTIP and mip.MSIP are read-only.
            value = (state->csr.mip.mip & ~RVE_CSR_MIP_WRITE_MASK) | (value & RVE_CSR_MIP_WRITE_MASK);
            break;
        case RVE_CSR_PMPCFG0:
            value &= RVE_CSR_PMPCFG0_WRITE_MASK;
            break;
        case RVE_CSR_PMPADDR0:
            value &= RVE_CSR_PMPADDR0_WRITE_MASK;
            break;
        default:
            break;
    }

    return value;
}

/**
 * Apply WARL behavior to a value read from a CSR.
 */
static inline uint32_t RiscvEmulatorCSRReadMask(RiscvEmulatorState_t *state __attribute__((unused)), const uint16_t csrnum, uint32_t value) {
    switch (csrnum) {
        case RVE_CSR_MISA:
            // misa: MXL is read-only RV32 and the I, U and C bits are always set.
            value &= ~RVE_CSR_MISA_MXL_MASK;
            value |= RVE_CSR_MISA_MXL_RV32 | RVE_CSR_MISA_I | RVE_CSR_MISA_U | RVE_CSR_MISA_C;
            break;
        case RVE_CSR_MENVCFG:
            value &= RVE_CSR_MENVCFG_READ_MASK;
            break;
        case RVE_CSR_MEPC:
            value &= ~(uint32_t)RVE_CSR_MEPC_READ_MASK;
            break;
        case RVE_CSR_MIP:
            value |= state->csr.mip_platform | state->csr.mip_platform_software;
            break;
#if (RVE_E_Sv32 == 1)
        case RVE_CSR_SSTATUS:
            value &= RVE_CSR_SSTATUS_READ_MASK;
            break;
        case RVE_CSR_SIE:
            value &= state->csr.mideleg.interrupts & RVE_CSR_MIE_WRITE_MASK;
            break;
        case RVE_CSR_SENVCFG:
            value &= RVE_CSR_SENVCFG_READ_MASK;
            break;
        case RVE_CSR_SEPC:
            value &= ~(uint32_t)RVE_CSR_SEPC_READ_MASK;
            break;
        case RVE_CSR_SIP:
            value |= state->csr.mip_platform | state->csr.mip_platform_software;
            value &= state->csr.mideleg.interrupts & RVE_CSR_MIE_WRITE_MASK;
            break;
        case RVE_CSR_SATP:
            value &= RVE_CSR_SATP_WRITE_MASK;
            break;
#endif
        default:
            break;
    }

    return value;
}

/**
 * Machine return: return from a trap in machine mode by restoring mstatus and jumping to mepc.
 * pc = mepc
 */
static inline void RiscvEmulatorMRET(RiscvEmulatorState_t *state) {
#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    state->instructionhandled = 1;
    RiscvEmulatorHookContext_t hc = {0};
    hc.instruction = "mret";
    hc.hook = HOOK_BEGIN;
    RiscvEmulatorHook(state, &hc);
#if (RVE_FEATURE_DISASM == 1)
    RiscvEmulatorDisasmPrintHeader(state);
    RiscvEmulatorDisasmPrintPlain(state, &hc);
#endif
#endif

    if (state->privilege != 3) {
        RiscvEmulatorRaiseException(state,
                                    MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
        return;
    }

    uint8_t previous = state->csr.mstatus.mpp;
    state->csr.mstatush.mpv = 0;
    state->csr.mstatus.mie = state->csr.mstatus.mpie;
    state->privilege = previous;
    state->csr.mstatus.mpie = 1;
    state->csr.mstatus.mpp = 0;
    // Returning to a mode less privileged than M clears MPRV.
    if (previous != 3) {
        state->csr.mstatus.mprv = 0;
    }

    state->interruptchanged = 1;
    state->programcounternext = RiscvEmulatorCSRReadMask(state, RVE_CSR_MEPC, state->csr.mepc);

#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    hc.hook = HOOK_END;
    RiscvEmulatorHook(state, &hc);
#if (RVE_FEATURE_DISASM == 1)
    RiscvEmulatorDisasmPrintPlain(state, &hc);
#endif
#endif
}

#if (RVE_E_Sv32 == 1)
/**
 * Supervisor return: return from a trap in supervisor mode by restoring
 * sstatus and jumping to sepc.
 * pc = sepc
 */
static inline void RiscvEmulatorSRET(RiscvEmulatorState_t *state) {
#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    state->instructionhandled = 1;
    RiscvEmulatorHookContext_t hc = {0};
    hc.instruction = "sret";
    hc.hook = HOOK_BEGIN;
    RiscvEmulatorHook(state, &hc);
#if (RVE_FEATURE_DISASM == 1)
    RiscvEmulatorDisasmPrintHeader(state);
    RiscvEmulatorDisasmPrintPlain(state, &hc);
#endif
#endif

    if (state->privilege < 1) {
        RiscvEmulatorRaiseException(state,
                                    MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
        return;
    }

    if ((state->csr.mstatus.tsr != 0) && (state->privilege == 1)) {
        RiscvEmulatorRaiseException(state,
                                    MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
        return;
    }

    uint8_t previous = state->csr.mstatus.spp;
    state->csr.mstatus.sie = state->csr.mstatus.spie;
    state->csr.mstatus.spie = 1;
    state->csr.mstatus.spp = 0;
    state->privilege = (previous != 0) ? 1 : 0;
    // Returning to a mode less privileged than M clears MPRV.
    state->csr.mstatus.mprv = 0;

    state->interruptchanged = 1;
    state->programcounternext = RiscvEmulatorCSRReadMask(state, RVE_CSR_SEPC, state->csr.sepc);

#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    hc.hook = HOOK_END;
    RiscvEmulatorHook(state, &hc);
#if (RVE_FEATURE_DISASM == 1)
    RiscvEmulatorDisasmPrintPlain(state, &hc);
#endif
#endif
}
#endif

/**
 * Get the address of a CSR structure and its access flags.
 *
 * An unimplemented CSR raises an illegal-instruction exception, sets *flags to
 * 0 and returns NULL. The caller must not perform the access in that case.
 *
 * Do not forget to update RiscvEmulatorGetCSRName().
 */
static inline void *RiscvEmulatorGetCSRAddress(RiscvEmulatorState_t *state, const uint16_t csr, uint8_t *flags) {
    void *address = 0;
    uint8_t csrflags = 0;

    // The CSR address encodes the lowest privilege level that can access it.
    uint32_t minimumprivilege = ((uint32_t)csr & RVE_CSR_ADDRESS_PRIVILEGE_MASK) >> RVE_CSR_ADDRESS_PRIVILEGE_SHIFT;
    if ((uint32_t)state->privilege < minimumprivilege) {
        RiscvEmulatorRaiseException(state,
                                    MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
        *flags = 0;
        return NULL;
    }

#if (RVE_E_Sv32 == 1)
    // TVM makes satp inaccessible in S-mode.
    if ((csr == RVE_CSR_SATP) && (state->csr.mstatus.tvm != 0) && (state->privilege == 1)) {
        RiscvEmulatorRaiseException(state,
                                    MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
        *flags = 0;
        return NULL;
    }
#endif

    switch (csr) {
        // Machine Information Registers
        case RVE_CSR_MVENDORID:
        case RVE_CSR_MIMPID:
        case RVE_CSR_MCONFIGPTR:
            csrflags = RVE_CSR_F_READONLY | RVE_CSR_F_ZERO;
            address = &state->csr.zeroreg;
            break;
        case RVE_CSR_MARCHID:
            csrflags = RVE_CSR_F_READONLY;
            address = &state->csr.marchid;
            break;
        case RVE_CSR_MHARTID:
            csrflags = RVE_CSR_F_READONLY;
            address = &state->csr.mhartid;
            break;

        // Machine Trap Setup
        case RVE_CSR_MSTATUS:
            address = &state->csr.mstatus;
            break;
        case RVE_CSR_MISA:
            address = &state->csr.misa;
            break;
        case RVE_CSR_MEDELEG:
            address = &state->csr.medeleg;
            break;
        case RVE_CSR_MIDELEG:
            address = &state->csr.mideleg;
            break;
        case RVE_CSR_MIE:
            address = &state->csr.mie;
            break;
        case RVE_CSR_MTVEC:
            address = &state->csr.mtvec;
            break;
        case RVE_CSR_MCOUNTEREN:
            address = &state->csr.mcounteren;
            break;
#if (RVE_E_Sv32 == 1)
        case RVE_CSR_MENVCFG:
            address = &state->csr.menvcfg;
            break;
#endif
        case RVE_CSR_MENVCFGH:
        case RVE_CSR_MCOUNTINHIBIT:
        case RVE_CSR_MSECCFG:
            csrflags = RVE_CSR_F_ZERO;
            address = &state->csr.zeroreg;
            break;
        case RVE_CSR_MSTATUSH:
            address = &state->csr.mstatush;
            break;

        // Machine Trap Handling
        case RVE_CSR_MSCRATCH:
            address = &state->csr.mscratch;
            break;
        case RVE_CSR_MEPC:
            address = &state->csr.mepc;
            break;
        case RVE_CSR_MCAUSE:
            address = &state->csr.mcause;
            break;
        case RVE_CSR_MTVAL:
            address = &state->csr.mtval;
            break;
        case RVE_CSR_MIP:
            address = &state->csr.mip;
            break;

        // Platform interrupt set and clear CSRs. A write to mipset sets and a
        // write to mipclr clears the software-set platform bits.
        case RVE_CSR_MIPSET:
        case RVE_CSR_MIPCLR:
            address = &state->csr.mip_platform_software;
            break;

        // Machine Memory Protection
        case RVE_CSR_PMPCFG0:
            address = &state->csr.pmpcfg0;
            break;
        case RVE_CSR_PMPADDR0:
            address = &state->csr.pmpaddr0;
            break;

        // Machine Non-Maskable Interrupt Handling
        case RVE_CSR_MNSTATUS:
            address = &state->csr.mnstatus;
            break;

#if (RVE_E_Sv32 == 1)
        // Supervisor Trap Setup
        case RVE_CSR_SSTATUS:
            address = &state->csr.mstatus;
            break;
        case RVE_CSR_SIE:
            address = &state->csr.mie;
            break;
        case RVE_CSR_STVEC:
            address = &state->csr.stvec;
            break;
        case RVE_CSR_SCOUNTEREN:
            address = &state->csr.scounteren;
            break;
        case RVE_CSR_SENVCFG:
            address = &state->csr.senvcfg;
            break;

        // Supervisor Trap Handling
        case RVE_CSR_SSCRATCH:
            address = &state->csr.sscratch;
            break;
        case RVE_CSR_SEPC:
            address = &state->csr.sepc;
            break;
        case RVE_CSR_SCAUSE:
            address = &state->csr.scause;
            break;
        case RVE_CSR_STVAL:
            address = &state->csr.stval;
            break;
        case RVE_CSR_SIP:
            address = &state->csr.mip;
            break;
#endif

        // Supervisor Protection and Translation
        case RVE_CSR_SATP:
            address = &state->csr.satp;
            break;

#if (RVE_E_Zicntr == 1)
        // User counters are read-only shadows of the machine counters.
        case RVE_CSR_CYCLE:
            csrflags = RVE_CSR_F_READONLY;
            address = &state->csr.cycle;
            break;
        case RVE_CSR_CYCLEH:
            // The 0x?80 CSRs are the upper half of the 64-bit counter. The
            // counters are little-endian, so the upper half is the second
            // uint32_t of the uint64_t.
            csrflags = RVE_CSR_F_READONLY;
            address = (uint32_t *)(uintptr_t)&state->csr.cycle + 1;
            break;
        case RVE_CSR_TIME:
            csrflags = RVE_CSR_F_READONLY;
            address = &state->csr.time;
            break;
        case RVE_CSR_TIMEH:
            csrflags = RVE_CSR_F_READONLY;
            address = (uint32_t *)(uintptr_t)&state->csr.time + 1;
            break;
        case RVE_CSR_INSTRET:
            csrflags = RVE_CSR_F_READONLY;
            address = &state->csr.instret;
            break;
        case RVE_CSR_INSTRETH:
            csrflags = RVE_CSR_F_READONLY;
            address = (uint32_t *)(uintptr_t)&state->csr.instret + 1;
            break;

        // Machine counters
        case RVE_CSR_MCYCLE:
            address = &state->csr.cycle;
            break;
        case RVE_CSR_MCYCLEH:
            address = (uint32_t *)(uintptr_t)&state->csr.cycle + 1;
            break;
        case RVE_CSR_MINSTRET:
            address = &state->csr.instret;
            break;
        case RVE_CSR_MINSTRETH:
            address = (uint32_t *)(uintptr_t)&state->csr.instret + 1;
            break;
        case RVE_CSR_MHPMCOUNTER3:
            address = &state->csr.mhpmcounter3;
            break;
        case RVE_CSR_MHPMCOUNTER3H:
            address = (uint32_t *)(uintptr_t)&state->csr.mhpmcounter3 + 1;
            break;
#endif

        default:
            // The PMU, PMP and mstateen arrays are read-only-zero ranges.
            if (((csr >= RVE_CSR_MHPMEVENT3) && (csr <= RVE_CSR_MHPMEVENT31)) ||
                ((csr >= RVE_CSR_MHPMCOUNTER3) && (csr <= RVE_CSR_MHPMCOUNTER31)) ||
                ((csr >= RVE_CSR_MHPMCOUNTER3H) && (csr <= RVE_CSR_MHPMCOUNTERH31)) ||
                ((csr >= RVE_CSR_PMPCFG1) && (csr <= RVE_CSR_PMPCFG3)) ||
                ((csr >= RVE_CSR_PMPADDR1) && (csr <= RVE_CSR_PMPADDR15)) ||
                ((csr >= RVE_CSR_MSTATEEN0) && (csr <= RVE_CSR_MSTATEEN3)) ||
                ((csr >= RVE_CSR_MSTATEEN0H) && (csr <= RVE_CSR_MSTATEEN3H)) ||
                ((csr >= RVE_CSR_MEDELEGH) && (csr <= RVE_CSR_MIEH)) ||
                ((csr >= RVE_CSR_MVIENH) && (csr <= RVE_CSR_MVIPH))) {
                csrflags = RVE_CSR_F_ZERO;
                address = &state->csr.zeroreg;
                break;
            }

            RiscvEmulatorRaiseException(state,
                                        MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
            *flags = 0;
            return NULL;
    }

#if (RVE_E_Zicntr == 1)
    // Counter access requires the matching mcounteren bit; U-mode also
    // requires the matching scounteren bit.
    if (state->privilege < 3) {
        uint32_t counterenable = 0;
        switch (csr) {
            case RVE_CSR_CYCLE:
            case RVE_CSR_CYCLEH:
                counterenable = RVE_CSR_MCOUNTEREN_CY;
                break;
            case RVE_CSR_TIME:
            case RVE_CSR_TIMEH:
                counterenable = RVE_CSR_MCOUNTEREN_TM;
                break;
            case RVE_CSR_INSTRET:
            case RVE_CSR_INSTRETH:
                counterenable = RVE_CSR_MCOUNTEREN_IR;
                break;
            default:
                break;
        }
        if ((counterenable != 0) && ((state->csr.mcounteren & counterenable) == 0)) {
            RiscvEmulatorRaiseException(state,
                                        MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
            *flags = 0;
            return NULL;
        }
#if (RVE_E_Sv32 == 1)
        if ((state->privilege == 0) && (counterenable != 0) && ((state->csr.scounteren & counterenable) == 0)) {
            RiscvEmulatorRaiseException(state,
                                        MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
            *flags = 0;
            return NULL;
        }
#endif
    }
#endif

    *flags = csrflags;
    return address;
}

/**
 * Control and status register access: perform the requested atomic
 * read-modify-write operation on the CSR.
 *
 * Returns 1 when the instruction was handled, 0 for an unknown funct3.
 */
static inline uint8_t RiscvEmulatorCSR(
    RiscvEmulatorState_t *state,
    const uint8_t rdnum __attribute__((unused)),
    void *rd,
    const uint8_t rs1num,
    const void *rs1,
    const uint8_t funct3,
    void *csr,
    const uint8_t csrflags,
    const uint16_t csrnum,
    const uint8_t imm) {

    // The immediate variants (csrrwi, csrrsi, csrrci) hold a zero-extended
    // 5-bit immediate in the rs1 field instead of a register number.
    uint8_t immvariant;
    switch (funct3) {
        case FUNCT3_CSR_CSRRW:
        case FUNCT3_CSR_CSRRS:
        case FUNCT3_CSR_CSRRC:
            immvariant = 0;
            break;
        case FUNCT3_CSR_CSRRWI:
        case FUNCT3_CSR_CSRRSI:
        case FUNCT3_CSR_CSRRCI:
            immvariant = 1;
            break;
        default:
            return 0;
    }

    uint32_t value;
    if (immvariant) {
        value = imm;
    } else {
        value = *(const uint32_t *)rs1;
    }

    if (csr == NULL) {
        return 1;
    }

    // A write to a read-only CSR raises an illegal-instruction exception and
    // has no effect, so check before writing the destination register.
    if ((csrflags & RVE_CSR_F_READONLY) &&
        ((funct3 == FUNCT3_CSR_CSRRW) || (funct3 == FUNCT3_CSR_CSRRWI) || (value != 0))) {
        RiscvEmulatorRaiseException(state,
                                    MCAUSE_EXCEPTION_CODE_ILLEGAL_INSTRUCTION, state->instruction.value);
        return 1;
    }

#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    state->instructionhandled = 1;
    RiscvEmulatorHookContext_t hc = {0};
    const char *instructionname;
    switch (funct3) {
        case FUNCT3_CSR_CSRRW:
            instructionname = "csrrw";
            break;
        case FUNCT3_CSR_CSRRS:
            instructionname = "csrrs";
            break;
        case FUNCT3_CSR_CSRRC:
            instructionname = "csrrc";
            break;
        case FUNCT3_CSR_CSRRWI:
            instructionname = "csrrwi";
            break;
        case FUNCT3_CSR_CSRRSI:
            instructionname = "csrrsi";
            break;
        default:
            instructionname = "csrrci";
            break;
    }
    hc.instruction = instructionname;
    hc.hook = HOOK_BEGIN;
    hc.rdnum = rdnum;
    hc.rdname = RiscvEmulatorGetRegisterSymbolicName(rdnum);
    hc.rd = &state->reg.x[rdnum];
    if (immvariant) {
        hc.imm = rs1num;
        hc.immlength = sizeof(rs1num);
        hc.immname = "uimm";
    } else {
        hc.rs1num = rs1num;
        hc.rs1name = RiscvEmulatorGetRegisterSymbolicName(rs1num);
        hc.rs1 = rs1;
    }
    hc.csrnum = csrnum;
    hc.csrname = RiscvEmulatorGetCSRName(csrnum);
    hc.csr = csr;
    RiscvEmulatorHook(state, &hc);
#if (RVE_FEATURE_DISASM == 1)
    RiscvEmulatorDisasmPrintHeader(state);
    RiscvEmulatorDisasmPrintCSR(state, &hc);
#endif
#endif

    // The platform interrupt CSRs set and clear the software-set platform bits.
    if ((csrnum == RVE_CSR_MIPSET) || (csrnum == RVE_CSR_MIPCLR)) {
        *(uint32_t *)rd = state->csr.mip_platform_software;
        state->interruptchanged = 1;
        if (csrnum == RVE_CSR_MIPSET) {
            state->csr.mip_platform_software |= value;
        } else {
            state->csr.mip_platform_software &= ~value;
        }
        return 1;
    }

    // Read old value into destination register.
    *(uint32_t *)rd = RiscvEmulatorCSRReadMask(state, csrnum, *(uint32_t *)csr);

    // csrrw always writes; csrrs and csrrc only write when the value is nonzero.
    if ((funct3 == FUNCT3_CSR_CSRRW) || (funct3 == FUNCT3_CSR_CSRRWI) || (value != 0)) {
        if (csrflags & RVE_CSR_F_ZERO) {
            return 1; // Writes to read-only-zero CSRs are ignored.
        }

        uint32_t oldvalue = *(uint32_t *)csr;
        uint32_t newvalue;
        if ((funct3 == FUNCT3_CSR_CSRRW) || (funct3 == FUNCT3_CSR_CSRRWI)) {
            newvalue = value;
        } else if ((funct3 == FUNCT3_CSR_CSRRS) || (funct3 == FUNCT3_CSR_CSRRSI)) {
            newvalue = oldvalue | value;
        } else {
            newvalue = oldvalue & ~value;
        }
        *(uint32_t *)csr = RiscvEmulatorCSRWriteMask(state, csrnum, newvalue);
        state->interruptchanged = 1;
#if (RVE_E_Sv32 == 1)
        // A cached translation belongs to one value of satp.
        if (csrnum == RVE_CSR_SATP) {
            RiscvEmulatorSv32TlbFlush(state);
        }
#endif
#if (RVE_E_Zicntr == 1)
        // A write to mcycle or minstret is the final counter value.
        if ((csrnum == RVE_CSR_MCYCLE) || (csrnum == RVE_CSR_MINSTRET) || (csrnum == RVE_CSR_MCYCLEH) || (csrnum == RVE_CSR_MINSTRETH)) {
            state->counterwritten = 1;
        }
#endif
    }

#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    hc.hook = HOOK_END;
    RiscvEmulatorHook(state, &hc);
#if (RVE_FEATURE_DISASM == 1)
    RiscvEmulatorDisasmPrintCSR(state, &hc);
#endif
#endif

    return 1;
}

#endif

#endif
