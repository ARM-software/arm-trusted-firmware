/*
 * Copyright (c) 2015-2024, ARM Limited and Contributors. All rights reserved.
 * Copyright (c) 2018-2024, The Linux Foundation. All rights reserved.
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch_helpers.h>
#include <common/bl_common.h>
#include <drivers/arm/gic.h>
#include <drivers/arm/gicv3.h>

#include <platform.h>
#include <platform_def.h>
#include <qti_plat.h>

#if USE_GIC_DRIVER
/* Declarations for the gic_set_*() configuration helpers in gicv3_base.c. */
#include <plat/arm/common/plat_arm.h>
#endif

/* The GICv3 driver only needs to be initialized in EL3 */
static uintptr_t rdistif_base_addrs[PLATFORM_CORE_COUNT];

static gicv3_driver_data_t qti_gic_data = {
	.gicd_base = PLAT_ARM_GICD_BASE,
	.gicr_base = PLAT_ARM_GICR_BASE,
	.rdistif_num = PLATFORM_CORE_COUNT,
	.rdistif_base_addrs = rdistif_base_addrs,
	.mpidr_to_core_pos = plat_qti_core_pos_by_mpidr
};

void plat_qti_gic_driver_init(void)
{
	qti_gic_data.interrupt_props =
		plat_qti_get_interrupt_props(&qti_gic_data.interrupt_props_num);

	/*
	 * The GICv3 driver is initialized in EL3 and does not need
	 * to be initialized again in SEL1. This is because the S-EL1
	 * can use GIC system registers to manage interrupts and does
	 * not need GIC interface base addresses to be configured.
	 */
	gicv3_driver_init(&qti_gic_data);
}

/******************************************************************************
 * ARM common helper to initialize the GIC. Only invoked by BL31
 *****************************************************************************/
void plat_qti_gic_init(void)
{
	const interrupt_prop_t *interrupt_props;
	unsigned int interrupt_props_num;
	unsigned int i;

	gicv3_distif_init();
	gicv3_rdistif_init(plat_my_core_pos());
	gicv3_cpuif_enable(plat_my_core_pos());

	interrupt_props = plat_qti_get_interrupt_props(&interrupt_props_num);

	/* Route secure spi interrupt to ANY. */
	for (i = 0; i < interrupt_props_num; i++) {
		unsigned int int_id = interrupt_props[i].intr_num;

		if (plat_ic_is_spi(int_id)) {
			gicv3_set_spi_routing(int_id, GICV3_IRM_ANY, 0x0);
		}
	}
}

void gic_set_spi_routing(unsigned int id, unsigned int irm, u_register_t target)
{
	gicv3_set_spi_routing(id, irm, target);
}

/******************************************************************************
 * ARM common helper to enable the GIC CPU interface
 *****************************************************************************/
void plat_qti_gic_cpuif_enable(void)
{
	gicv3_cpuif_enable(plat_my_core_pos());
}

/******************************************************************************
 * ARM common helper to disable the GIC CPU interface
 *****************************************************************************/
void plat_qti_gic_cpuif_disable(void)
{
	gicv3_cpuif_disable(plat_my_core_pos());
}

/******************************************************************************
 * ARM common helper to initialize the per-CPU redistributor interface in GICv3
 *****************************************************************************/
void plat_qti_gic_pcpu_init(void)
{
	gicv3_rdistif_init(plat_my_core_pos());
}

/******************************************************************************
 * ARM common helpers to power GIC redistributor interface
 *****************************************************************************/
void plat_qti_gic_redistif_on(void)
{
	gicv3_rdistif_on(plat_my_core_pos());
}

void plat_qti_gic_redistif_off(void)
{
	gicv3_rdistif_off(plat_my_core_pos());
}

#if USE_GIC_DRIVER
/*
 * When USE_GIC_DRIVER is enabled, bl31_main() and the PSCI library drive the
 * GIC life-cycle through the generic gic_*() entry points implemented by
 * drivers/arm/gic/v3/gicv3_base.c. The helpers below configure that generic
 * driver with QTI's GIC topology so the resulting behaviour matches the legacy
 * plat_qti_gic_*() flow.
 */

/* NULL terminated list of GICR frames probed by gic_pcpu_init(). */
static const uintptr_t qti_gicr_frames[] = {
	PLAT_ARM_GICR_BASE,
	0U
};

/*
 * The generic GIC driver indexes the redistributor frames by core position via
 * plat_arm_calc_core_pos(); delegate to plat_qti_core_pos_by_mpidr() so it uses
 * the same mapping as the rest of the platform.
 */
unsigned int plat_arm_calc_core_pos(u_register_t mpidr)
{
	return plat_qti_core_pos_by_mpidr(mpidr);
}

/* gic_pcpu_init() hook; QTI has no prerequisite work. */
void plat_gic_pre_pcpu_init(unsigned int cpu_idx)
{
	(void)cpu_idx;
}

void plat_qti_gic_config(void)
{
	const interrupt_prop_t *interrupt_props;
	unsigned int interrupt_props_num;

	interrupt_props = plat_qti_get_interrupt_props(&interrupt_props_num);

	gic_set_gicr_frames(qti_gicr_frames);
	gic_set_interrupt_props(interrupt_props, interrupt_props_num);
}

/*
 * Route secure SPIs to any participating PE. gic_init() (gicv3_distif_init())
 * is invoked by bl31_main() before platform setup, so this must run afterwards
 * to preserve the legacy plat_qti_gic_init() routing behaviour.
 */
void plat_qti_gic_spi_route_to_any(void)
{
	const interrupt_prop_t *interrupt_props;
	unsigned int interrupt_props_num;
	unsigned int i;

	interrupt_props = plat_qti_get_interrupt_props(&interrupt_props_num);

	for (i = 0; i < interrupt_props_num; i++) {
		unsigned int int_id = interrupt_props[i].intr_num;

		if (plat_ic_is_spi(int_id)) {
			gicv3_set_spi_routing(int_id, GICV3_IRM_ANY, 0x0);
		}
	}
}
#endif /* USE_GIC_DRIVER */
