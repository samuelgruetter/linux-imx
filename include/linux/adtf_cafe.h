/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * ADTF (Agentic Development of Trustworthy Firmware) "cafe page": a block
 * of kernel memory that stands for kernel data no device may modify. See
 * drivers/misc/adtf_cafe.c.
 */
#ifndef _LINUX_ADTF_CAFE_H
#define _LINUX_ADTF_CAFE_H

#include <linux/sizes.h>
#include <linux/types.h>

#define ADTF_CAFE_SIZE		SZ_2M

/* Physical address of the cafe page, or 0 before it is allocated. */
extern phys_addr_t adtf_cafe_phys;

#endif /* _LINUX_ADTF_CAFE_H */
