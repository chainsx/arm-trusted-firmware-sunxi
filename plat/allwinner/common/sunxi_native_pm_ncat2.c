/*
 * Copyright (c) 2025, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch_helpers.h>
#include <common/debug.h>
#include <drivers/delay_timer.h>
#include <lib/mmio.h>
#include <lib/mmio_poll.h>
#include <lib/psci/psci.h>
#include <lib/utils_def.h>
#include <plat/common/platform.h>

#include <platform_def.h>
#include <sunxi_cpucfg.h>
#include <sunxi_mmap.h>
#include <sunxi_private.h>

#define WDOG_SRST			U(0x08)
#define WDOG_CFG			U(0x10)
#define WDOG_MODE			U(0x14)
#define WDOG_KEY			(U(0x16aa) << 16)
#define WDOG_RESET_SYSTEM		U(1)
#define WDOG_ENABLE			BIT_32(0)

#define HOTPLUG_CONTROL_REG(n)		(SUNXI_R_CPUCFG_BASE + 0x200 + (n) * 4)
#define HOTPLUG_POWERMODE_REG(n)	(SUNXI_R_CPUCFG_BASE + 0x220 + (n) * 4)
#define PPU_PWSR(n)			(SUNXI_R_CPUCFG_BASE + (n) * 0x1000 + 0x1008)

#define PPU_STATE_MASK			U(0xf)
#define PPU_TIMEOUT_US			U(10000)

#define STATE_ON			8
#define STATE_OFF			0

#define GIC_WAKEUP_DISABLE		BIT(1)
#define POWER_ON			BIT(0)

#define HOTPLUG_EN			BIT(0)

static void sunxi_cpu_off(u_register_t mpidr)
{
	unsigned int core = MPIDR_AFFLVL1_VAL(mpidr);

	mmio_clrbits_32(HOTPLUG_POWERMODE_REG(core), POWER_ON);

	mmio_setbits_32(HOTPLUG_CONTROL_REG(core), GIC_WAKEUP_DISABLE);
}

static int sunxi_wait_for_ppu(unsigned int core, unsigned int state)
{
	uint32_t status;

	/* The cluster occupies PPU 0. Core PPUs start at index 1. */
	if (mmio_read_32_poll_timeout(PPU_PWSR(core + 1U), status,
				      (status & PPU_STATE_MASK) == state,
				      PPU_TIMEOUT_US) != 0) {
		ERROR("PSCI: CPU%u PPU timeout, target %u, status 0x%x\n",
		      core, state, status);
		return PSCI_E_INTERN_FAIL;
	}

	return PSCI_E_SUCCESS;
}

static int sunxi_pwr_domain_on(u_register_t mpidr)
{
	unsigned int core = MPIDR_AFFLVL1_VAL(mpidr);
	int ret;

	mmio_setbits_32(SUNXI_CPU_INITARCH_REG(core), SUNXI_CPU_INITARCH_AA64);

	ret = sunxi_wait_for_ppu(core, STATE_OFF);
	if (ret != PSCI_E_SUCCESS) {
		return ret;
	}

	mmio_setbits_32(HOTPLUG_POWERMODE_REG(core), POWER_ON);
	mmio_setbits_32(HOTPLUG_CONTROL_REG(core), HOTPLUG_EN);

	ret = sunxi_wait_for_ppu(core, STATE_ON);

	/* Withdraw the request even when the PPU does not respond. */
	mmio_clrbits_32(HOTPLUG_CONTROL_REG(core), HOTPLUG_EN);
	mmio_clrbits_32(HOTPLUG_POWERMODE_REG(core), POWER_ON);

	return ret;
}

static void sunxi_pwr_domain_off(const psci_power_state_t *target_state)
{
	sunxi_cpu_off(read_mpidr());
}

static void sunxi_pwr_domain_on_finish(const psci_power_state_t *target_state)
{
	unsigned int core = plat_my_core_pos();

	sunxi_security_setup();

	mmio_clrbits_32(HOTPLUG_CONTROL_REG(core), GIC_WAKEUP_DISABLE);
}

static void sunxi_system_off(void)
{
	unsigned int cluster;
	unsigned int core;

	/* Attempt to power down the board (may not return) */
	sunxi_power_down();

	/* Turn off all CPUs */
	for (cluster = 0; cluster < PLATFORM_CLUSTER_COUNT; ++cluster) {
		for (core = 0; core < PLATFORM_CORE_COUNT; ++core) {
			u_register_t mpidr = (cluster << MPIDR_AFF2_SHIFT) |
					     (core    << MPIDR_AFF1_SHIFT) |
					     BIT(24) | BIT(31);
			sunxi_cpu_off(mpidr);
		}
	}
}

static void __dead2 sunxi_system_reset(void)
{
#ifdef PLAT_sun60i_a733
	/* WDT_CPUS requires a stopped timer for a software reset. */
	mmio_write_32(SUNXI_R_WDOG_BASE + WDOG_MODE, WDOG_KEY);
#endif
	mmio_write_32(SUNXI_R_WDOG_BASE + WDOG_SRST, WDOG_KEY | BIT_32(0));

#ifdef PLAT_sun60i_a733
	mdelay(100);

	/* Fall back to the independent WDT0 with a 500 ms timeout. */
	mmio_write_32(SUNXI_WDOG_BASE + WDOG_MODE, WDOG_KEY);
	mmio_clrsetbits_32(SUNXI_WDOG_BASE + WDOG_CFG, GENMASK_32(1, 0),
			   WDOG_KEY | WDOG_RESET_SYSTEM);
	mmio_write_32(SUNXI_WDOG_BASE + WDOG_MODE, WDOG_KEY | WDOG_ENABLE);
	mdelay(1000);
#endif

	ERROR("PSCI: System reset failed\n");
	panic();
}

static const plat_psci_ops_t sunxi_native_psci_ops = {
	.pwr_domain_on			= sunxi_pwr_domain_on,
	.pwr_domain_off			= sunxi_pwr_domain_off,
	.pwr_domain_on_finish		= sunxi_pwr_domain_on_finish,
	.system_off			= sunxi_system_off,
	.system_reset			= sunxi_system_reset,
	.validate_ns_entrypoint		= sunxi_validate_ns_entrypoint,
};

void sunxi_set_native_psci_ops(const plat_psci_ops_t **psci_ops)
{
	*psci_ops = &sunxi_native_psci_ops;
}
