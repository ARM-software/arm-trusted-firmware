/*
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef HOYA_DEF_H
#define HOYA_DEF_H

#include <common_def.h>

#include <qti_board_def.h>

/*----------------------------------------------------------------------------*/
/*
 * MPIDR_PRIMARY_CPU
 * You just need to have the correct core_affinity_val i.e. [7:0]
 * and cluster_affinity_val i.e. [15:8], the other bits will be ignored.
 */
/*----------------------------------------------------------------------------*/
#define MPIDR_PRIMARY_CPU		0x0000
/*----------------------------------------------------------------------------*/

#define QTI_PWR_LVL0			MPIDR_AFFLVL0
#define QTI_PWR_LVL1			MPIDR_AFFLVL1
#define QTI_PWR_LVL2			MPIDR_AFFLVL2
#define QTI_PWR_LVL3			MPIDR_AFFLVL3

/*
 *  Macros for local power states encoded by State-ID field
 *  within the power-state parameter.
 */
/* Local power state for power domains in Run state. */
#define QTI_LOCAL_STATE_RUN		0
/*
 * Local power state for clock-gating. Valid only for CPU and not cluster power
 * domains
 */
#define QTI_LOCAL_STATE_STB		1
/*
 * Local power state for retention. Valid for CPU and cluster power
 * domains
 */
#define QTI_LOCAL_STATE_RET		2
/*
 * Local power state for OFF/power down. Valid for CPU, cluster, RSC and PDC
 * power domains
 */
#define QTI_LOCAL_STATE_OFF		3
/*
 * Local power state for DEEPOFF/power rail down. Valid for CPU, cluster and RSC
 * power domains
 */
#define QTI_LOCAL_STATE_DEEPOFF		4

/*
 * This macro defines the deepest retention state possible. A higher state
 * id will represent an invalid or a power down state.
 */
#define PLAT_MAX_RET_STATE		QTI_LOCAL_STATE_RET

/*
 * This macro defines the deepest power down states possible. Any state ID
 * higher than this is invalid.
 */
#define PLAT_MAX_OFF_STATE		QTI_LOCAL_STATE_DEEPOFF

/******************************************************************************
 * Required platform porting definitions common to all ARM standard platforms
 *****************************************************************************/

/*
 * Platform specific page table and MMU setup constants.
 */
#define MAX_MMAP_REGIONS		(PLAT_QTI_MMAP_ENTRIES)

#define PLAT_PHY_ADDR_SPACE_SIZE	(1ull << 36)
#define PLAT_VIRT_ADDR_SPACE_SIZE	(1ull << 36)

#define ARM_CACHE_WRITEBACK_SHIFT	6

/*
 * Some data must be aligned on the biggest cache line size in the platform.
 * This is known only to the platform as it might have a combination of
 * integrated and external caches.
 */
#define CACHE_WRITEBACK_GRANULE		(1 << ARM_CACHE_WRITEBACK_SHIFT)

/*
 * One cache line needed for bakery locks on ARM platforms
 */
#define PLAT_PERCPU_BAKERY_LOCK_SIZE	(1 * CACHE_WRITEBACK_GRANULE)

/*----------------------------------------------------------------------------*/
/* PSCI power domain topology definitions */
/*----------------------------------------------------------------------------*/
/* One domain each to represent RSC and PDC level */
#define PLAT_PDC_COUNT			1
#define PLAT_RSC_COUNT			1

/* There is one top-level FCM cluster */
#define PLAT_CLUSTER_COUNT		1

/* No. of cores in the FCM cluster */
#define PLAT_CLUSTER0_CORE_COUNT	8

#define PLATFORM_CORE_COUNT		(PLAT_CLUSTER0_CORE_COUNT)

#define PLAT_NUM_PWR_DOMAINS		(PLAT_PDC_COUNT + \
					 PLAT_RSC_COUNT + \
					 PLAT_CLUSTER_COUNT + \
					 PLATFORM_CORE_COUNT)

#define PLAT_MAX_PWR_LVL		3

/*
 * Gold domain: the gold cores start at core 4. By default they form a second
 * DSU cluster with its own L3, on a gold (APC1) rail booted at 828 mV, and the
 * memories of the gold cores on that rail are repaired through the gold PLL
 * sequencer of that cluster (its request and done bits). Without a separate
 * gold DSU there is no such sequencer: a chipset that repairs the gold
 * memories names its own, otherwise none runs. A chipset with another layout
 * defines these before including this file.
 */
#define QTI_FIRST_GOLD_CORE		4
#ifndef QTI_GOLD_HAS_SEPARATE_DSU
#define QTI_GOLD_HAS_SEPARATE_DSU	1
#endif
#ifndef QTI_GOLD_RAIL_BOOT_MV
#define QTI_GOLD_RAIL_BOOT_MV		828U
#endif
#ifndef QTI_APC1_MEM_REPAIR_SEQ
#if QTI_GOLD_HAS_SEPARATE_DSU
#define QTI_APC1_MEM_REPAIR_SEQ		0x180900ecU
#define QTI_APC1_MEM_REPAIR_REQ		0x4000U
#define QTI_APC1_MEM_REPAIR_DONE	0x40U
#else
#define QTI_APC1_MEM_REPAIR_SEQ		0U
#define QTI_APC1_MEM_REPAIR_REQ		0U
#define QTI_APC1_MEM_REPAIR_DONE	0U
#endif
#endif

/*
 * Without a power-collapse sequence for the core IPM sequencers, CPU_OFF
 * leaves the core in WFI with its power-down request pending.
 */
#ifndef QTI_CPU_OFF_SEQ
#define QTI_CPU_OFF_SEQ_START		0U
#define QTI_CPU_OFF_SEQ			{}
#endif

/*----------------------------------------------------------------------------*/
/* GIC-600 constants */
/*----------------------------------------------------------------------------*/
#define BASE_GICD_BASE			0x17A00000
#define BASE_GICR_BASE			0x17A60000
#define BASE_GICC_BASE			0x0
#define BASE_GICH_BASE			0x0
#define BASE_GICV_BASE			0x0

#define PLAT_ARM_GICD_BASE		BASE_GICD_BASE
#define PLAT_ARM_GICR_BASE		BASE_GICR_BASE
#define QTI_GICC_BASE			BASE_GICC_BASE

/*----------------------------------------------------------------------------*/
/* UART GENI register spaces and offsets (base address is chipset specific).  */
/*----------------------------------------------------------------------------*/
/* BASE ADDRESS OF DIFFERENT REGISTER SPACES IN HW */
#define GENI4_CFG				0x0
#define GENI4_IMAGE_REGS			0x100
#define GENI4_DATA				0x600

/* COMMON STATUS/CONFIGURATION REGISTERS AND MASKS */
#define GENI_STATUS_REG				(GENI4_CFG + 0x00000040)
#define GENI_STATUS_M_GENI_CMD_ACTIVE_MASK	(0x1)
#define UART_TX_TRANS_LEN_REG			(GENI4_IMAGE_REGS + 0x00000170)
/* MASTER/TX ENGINE REGISTERS */
#define GENI_M_CMD0_REG				(GENI4_DATA + 0x00000000)
/* FIFO, STATUS REGISTERS AND MASKS */
#define GENI_TX_FIFOn_REG			(GENI4_DATA + 0x00000100)

#define GENI_M_CMD_TX				(0x08000000)

/*----------------------------------------------------------------------------*/
/* AOSS registers */
/*----------------------------------------------------------------------------*/
#define QTI_PS_HOLD_REG				0x0C264000

/*----------------------------------------------------------------------------*/
/* PMIC SPMI arbiter base address                                             */
/*----------------------------------------------------------------------------*/
#define QTI_PMIC_ARB_BASE				0x0C400000

/*----------------------------------------------------------------------------*/
/* SOC hw version register */
/*----------------------------------------------------------------------------*/
#define QTI_SOC_VERSION_MASK			U(0xFFFF)
#define QTI_SOC_REVISION_REG			0x1FC8000
#define QTI_SOC_REVISION_MASK			U(0xFFFF)

/*----------------------------------------------------------------------------*/
/* Secure interrupt number/ID definitions for the GIC configuration.          */
/* NOC error interrupt IDs that vary per chipset live in the chipset header.   */
/*----------------------------------------------------------------------------*/
#define PLAT_INT_ID_RESET_SGI			(0xf)
#define PLAT_INT_ID_CPU_WAKEUP_SGI		(0x8)

#define PLAT_INT_ID_SEC_WDOG_BARK		(0x204)
#define PLAT_INT_ID_NON_SEC_WDOG_BITE		(0x21)

#define PLAT_INT_ID_VMIDMT_ERR_CLT_SEC		(0xE6)
#define PLAT_INT_ID_VMIDMT_ERR_CLT_NONSEC	(0xE7)
#define PLAT_INT_ID_VMIDMT_ERR_CFG_SEC		(0xE8)
#define PLAT_INT_ID_VMIDMT_ERR_CFG_NONSEC	(0xE9)

#define PLAT_INT_ID_XPU_SEC			(0xE3)
#define PLAT_INT_ID_XPU_NON_SEC			(0xE4)

/* NOC error interrupts common to all chipsets */
#define PLAT_INT_ID_CONFIG_NOC_ERROR		(0xE2)
#define PLAT_INT_ID_DC_NOC_ERROR		(0x122)
#define PLAT_INT_ID_MEM_NOC_ERROR		(0x6C)
#define PLAT_INT_ID_MMSS_NOC_ERROR		(0xBA)

#endif /* HOYA_DEF_H */
