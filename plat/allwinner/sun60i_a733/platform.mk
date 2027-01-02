#
# Copyright (c) 2026, ARM Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

# Allwinner A733 supports Armv8.2 extensions
ARM_ARCH_MAJOR := 8
ARM_ARCH_MINOR := 2

# Six Cortex-A55 and two Cortex-A76 cores, in one cluster
SUNXI_CPU_COUNT := 8

SUNXI_SETUP_REGULATORS := 0

# Native PSCI, no SCP
SUNXI_PSCI_USE_SCPI     :=      0
SUNXI_PSCI_USE_NATIVE   :=      1

# The differences between the platforms are covered by the include files.
include plat/allwinner/common/allwinner-common.mk
include plat/allwinner/common/allwinner-common-a55.mk

BL31_SOURCES		+=	lib/cpus/${ARCH}/cortex_a76.S
ERRATA_A76_1073348	:=	1
ERRATA_A76_1130799	:=	1
ERRATA_A76_1165522	:=	1
ERRATA_A76_1220197	:=	1
ERRATA_A76_1257314	:=	1
ERRATA_A76_1262606	:=	1
ERRATA_A76_1262888	:=	1
ERRATA_A76_1275112	:=	1
ERRATA_A76_1286807	:=	1
ERRATA_A76_1791580	:=	1
ERRATA_A76_1868343	:=	1
ERRATA_A76_1946160	:=	1
ERRATA_A76_2356586	:=	1
ERRATA_A76_2743102	:=	1
ERRATA_A76_3888013	:=	1

# The Cortex-A76 has no 32-bit state to save
CTX_INCLUDE_AARCH32_REGS	:=	0

# Keep code and BSS inside the reserved DRAM window.
SEPARATE_NOBITS_REGION	:=	0

# Reserve the monitor header that boot0 updates before entry.
SUNXI_BOOT0_HEADER		?=	0
$(eval $(call assert_boolean,SUNXI_BOOT0_HEADER))
$(eval $(call add_define,SUNXI_BOOT0_HEADER))
