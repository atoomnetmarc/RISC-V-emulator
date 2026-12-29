/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#ifndef RiscvEmulatorTypeEmulator_H_
#define RiscvEmulatorTypeEmulator_H_

#include <stdint.h>

#include "RiscvEmulatorConfig.h"

#include "RiscvEmulatorTypeCSR.h"
#include "RiscvEmulatorTypeInstruction.h"
#include "RiscvEmulatorTypeRegister.h"

/**
 * Pending synchronous exception.
 *
 * Only one exception can be raised per instruction. The first raise wins;
 * later raises for the same instruction are ignored. The cause is kept apart
 * from the pending flag because cause 0 is a valid exception code.
 */
typedef struct {
    uint8_t pending; // Nonzero when an exception is pending.
    uint8_t cause;   // mcause exception code.
    uint32_t tval;   // Value for mtval.
} RiscvEmulatorTrap_t;

#if (RVE_E_Sv32 == 1)
/**
 * Number of cached address translations per access type. Must be a power of 2.
 */
#define RVE_SV32_TLB_ENTRIES 16

/**
 * Cached address translation of one 4 KiB page.
 */
typedef struct {
    uint32_t tag;          // Virtual page, with the access context in the page offset. Zero when empty.
    uint32_t physicalpage; // Physical address of the page.
} RiscvEmulatorSv32TlbEntry_t;
#endif

/**
 * Riscv emulator state.
 */
typedef struct
{
    RiscvEmulatorTrap_t trap;
    uint32_t programcounter;
    uint32_t programcounternext;
    RiscvInstruction_u instruction;
    RiscvRegister_u reg;

    /**
     * Receives the writes to x0, so x0 stays zero without a check in every
     * instruction handler.
     */
    uint32_t discard;

    /**
     * Nonzero when the loop fetched an instruction. Cleared at the start of
     * each loop iteration and left zero on an idle WFI iteration or a fetch
     * fault.
     */
    uint8_t instructionexecuted;

#if (RVE_E_Zalrsc == 1)
    uint8_t reservationvalid;
    uint32_t reservationaddress;
#endif

#if (RVE_FEATURE_HOOK == 1 || RVE_FEATURE_DISASM == 1)
    uint8_t instructionhandled;
#endif

#if (RVE_E_Zicsr == 1)
    /**
     * Set by WFI. The hart is parked until a locally enabled interrupt
     * (mip & mie) is pending. Cleared by RiscvEmulatorLoop().
     */
    uint8_t waiting;

    /**
     * Nonzero when an interrupt can have become pending or enabled. Cleared
     * by RiscvEmulatorLoop(). The platform sets it after every change of
     * csr.mip_platform.
     */
    uint8_t interruptchanged;

    /**
     * Remaining idle iterations before a finite WFI returns. The platform
     * declares WFI_FINITE, so the hart must resume without an interrupt.
     */
    uint8_t wfi_timeout;

#if (RVE_E_Zicntr == 1)
    /**
     * Set when the instruction writes mcycle or minstret. The write is the
     * final counter value, so the end-of-instruction increment is skipped.
     */
    uint8_t counterwritten;
#endif

    /**
     * Current privilege mode: 0 = U-mode, 3 = M-mode.
     */
    uint8_t privilege;

#if (RVE_E_Sv32 == 1)
    /**
     * Address-translation cache, indexed by access type and virtual page.
     */
    RiscvEmulatorSv32TlbEntry_t tlb[3][RVE_SV32_TLB_ENTRIES];
#endif

    RiscvCSR_t csr;
#endif
} RiscvEmulatorState_t;

#endif
