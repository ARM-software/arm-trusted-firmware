/*
 * Copyright (c) 2015-2018, ARM Limited and Contributors. All rights reserved.
 * Copyright (c) 2018,2020, The Linux Foundation. All rights reserved.
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __PLAT_MACROS_S__
#define __PLAT_MACROS_S__

#include <plat/arm/common/aarch64/arm_macros.S>

#include <platform_def.h>

	/* ---------------------------------------------
	 * The below required platform porting macro
	 * prints out relevant GIC registers whenever an
	 * unhandled exception is taken in BL31. These
	 * SoCs use GICv3 with a system-register CPU
	 * interface, so only the GICD base is needed.
	 * Clobbers: x0 - x10, x16, sp
	 * ---------------------------------------------
	 */
	.macro plat_crash_print_regs
	mov_imm	x16, PLAT_ARM_GICD_BASE
	arm_print_gic_regs
	.endm

#endif /* __PLAT_MACROS_S__ */
