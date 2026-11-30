/*
 * Copyright (c) 2018, ARM Limited and Contributors. All rights reserved.
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>

#include <bl31/bl31.h>
#include <common/debug.h>
#include <common/desc_image_load.h>
#include <drivers/console.h>
#include <drivers/generic_delay_timer.h>
#include <drivers/qti/accesscontrol/accesscontrol.h>
#include <drivers/qti/accesscontrol/xpu.h>
#include <drivers/qti/chipinfo/chipinfo.h>
#include <drivers/qti/clock/clock.h>
#include <drivers/qti/cmd_db/cmd_db.h>
#include <drivers/qti/coreinit/coreinit.h>
#include <drivers/qti/icb/icb_error.h>
#include <drivers/qti/icb/icbcfg.h>
#include <drivers/qti/icb/icbuarb.h>
#include <drivers/qti/pdc/pdc.h>
#include <drivers/qti/pwr_utils/pwr_utils.h>
#include <drivers/qti/qtimer/qtimer.h>
#include <drivers/qti/rpmh/rpmh.h>
#include <drivers/qti/sec_core/sec_core.h>
#include <drivers/qti/smem/smem.h>
#include <drivers/qti/smmu/smmu.h>
#include <drivers/qti/watchdog/watchdog.h>
#include <lib/bl_aux_params/bl_aux_params.h>
#include <lib/coreboot.h>
#include <lib/spinlock.h>

#include <platform.h>

#include <platform_def.h>
#include <qti_interrupt_svc.h>
#include <qti_plat.h>
#ifdef TFA_BL31_RING_LOG_BASE
#include <qti_ringbuf_console.h>
#endif
#include <qti_uart_console.h>
#ifdef TFA_BL31_RING_LOG_BASE
struct console_ringbuf g_qti_bl31_ringbuf;
static console_t g_qti_console_ringbuf;
#endif

/* Variable to hold QTI UART configuration */
static console_t g_qti_console_uart;

/*
 * Placeholder variables for copying the BL32 and Bl33 arguments that have been
 * passed to BL31 from BL2.
 */
static entry_point_info_t bl32_image_ep_info;
static entry_point_info_t bl33_image_ep_info;

/*******************************************************************************
 * Perform any BL31 early platform setup common to ARM standard platforms.
 * Here is an opportunity to copy parameters passed by the calling EL (S-EL1
 * in BL2 & S-EL3 in BL1) before they are lost (potentially). This needs to be
 * done before the MMU is initialized so that the memory layout can be used
 * while creating page tables. BL2 has flushed this information to memory, so
 * we are guaranteed to pick up good data.
 ******************************************************************************/
void bl31_early_platform_setup(u_register_t from_bl2,
			       u_register_t plat_params_from_bl2)
{
	uintptr_t uart_base;

	bl_aux_params_parse(plat_params_from_bl2, NULL);

#if COREBOOT
	uart_base = coreboot_has_serial ? coreboot_serial.baseaddr : 0U;
#else
	uart_base = PLAT_QTI_UART_BASE;
#endif

	if (uart_base != 0U) {
		qti_console_uart_register(&g_qti_console_uart, uart_base);
		console_set_scope(&g_qti_console_uart, CONSOLE_FLAG_RUNTIME |
				  CONSOLE_FLAG_BOOT | CONSOLE_FLAG_CRASH);
	}

#ifdef TFA_BL31_RING_LOG_BASE
	qti_console_ringbuf_init(&g_qti_bl31_ringbuf);
	qti_console_ringbuf_register(&g_qti_console_ringbuf,
				     &g_qti_bl31_ringbuf);
	console_set_scope(&g_qti_console_ringbuf, CONSOLE_FLAG_RUNTIME |
			  CONSOLE_FLAG_BOOT | CONSOLE_FLAG_CRASH);

	/* Publish the ring buffer location in the platform pointer slot. */
	*(uint64_t *)TFA_BL31_RING_LOG_BASE = (uint64_t)(&g_qti_bl31_ringbuf);
#endif

	/*
	 * Tell BL31 where the non-trusted software image
	 * is located and the entry state information
	 */
	bl31_params_parse_helper(from_bl2, &bl32_image_ep_info, &bl33_image_ep_info);
}

void bl31_early_platform_setup2(u_register_t arg0, u_register_t arg1,
				u_register_t arg2, u_register_t arg3)
{
	bl31_early_platform_setup(arg0, arg1);
}

/*******************************************************************************
 * Perform the very early platform specific architectural setup here. At the
 * moment this only initializes the mmu in a quick and dirty way.
 ******************************************************************************/
void bl31_plat_arch_setup(void)
{
	qti_setup_page_tables(
			      BL31_START,
			      BL31_END-BL31_START,
			      BL_CODE_BASE,
			      BL_CODE_END,
			      BL_RO_DATA_BASE,
			      BL_RO_DATA_END
			     );
	enable_mmu_el3(0);

#if USE_GIC_DRIVER
	/* Program the GIC topology before bl31_main() runs gic_init(). */
	plat_qti_gic_config();
#endif
}

/*
 * Boot-time init that needs the TF-A init-only clocks held. Add future
 * clock-dependent init calls here rather than bracketing them inline.
 */
static void clocked_boot_init(void)
{
	qti_smmu_clocked_init();
	qti_accesscontrol_init();
}

/*******************************************************************************
 * Perform any BL31 platform setup common to ARM standard platforms
 ******************************************************************************/
void bl31_platform_setup(void)
{
	qti_msm_xpu_bypass();
	generic_delay_timer_init();

#if USE_GIC_DRIVER
	/*
	 * bl31_main() already initialised the GIC and this core's CPU
	 * interface; only the secure SPI routing override is platform specific.
	 */
	plat_qti_gic_spi_route_to_any();
#else
	plat_qti_gic_driver_init();
	plat_qti_gic_init();
#endif
	qti_rpmh_init();
	qti_cmd_db_init();
	qti_pwr_utils_init();
	qti_pdc_init();

	qti_smem_init();

	if (qti_chipinfo_init() != CHIPINFO_SUCCESS) {
		WARN("ChipInfo initialization error\n");
	}
	qti_smmu_init();
	qti_interrupt_svc_init(bl32_image_ep_info.pc != 0);
	if (!qti_icbuarb_init()) {
		WARN("ICB: micro-arbiter initialization error\n");
	} else {
		qti_coreinit_init();
		qti_icb_error_init();
		qti_icbcfg_init();
		qti_icbcfg_post_init();
	}
	qti_sec_core_init();
	qti_qtimer_init();
	if (qti_watchdog_init()) {
		ERROR("Watchdog initialization error\n");
	}

	qti_clock_init(clocked_boot_init);
	qti_rpmh_deinit();

	plat_qti_bl31_setup_post();
}

/*******************************************************************************
 * Return a pointer to the 'entry_point_info' structure of the next image for the
 * security state specified. BL33 corresponds to the non-secure image type
 * while BL32 corresponds to the secure image type. A NULL pointer is returned
 * if the image does not exist.
 ******************************************************************************/
entry_point_info_t *bl31_plat_get_next_image_ep_info(uint32_t type)
{
	entry_point_info_t *ep;

	assert(sec_state_is_valid(type) != 0);
	ep = (type == SECURE) ? &bl32_image_ep_info : &bl33_image_ep_info;

	return ep->pc ? ep : NULL;
}

/*******************************************************************************
 * This function is used by the architecture setup code to retrieve the counter
 * frequency for the CPU's generic timer. This value will be programmed into the
 * CNTFRQ_EL0 register. In Arm standard platforms, it returns the base frequency
 * of the system counter, which is retrieved from the first entry in the
 * frequency modes table. This will be used later in warm boot (psci_arch_setup)
 * of CPUs to set when CPU frequency.
 ******************************************************************************/
unsigned int plat_get_syscnt_freq2(void)
{
	return PLAT_SYSCNT_FREQ;
}
