// SPDX-License-Identifier: GPL-2.0-only
/*
 * ADTF "cafe page": a 2 MiB block of kernel memory, allocated at the end of
 * the kernel's initialisation and marked with 0xCAFE, which stands for
 * kernel data that nothing else may modify. ADTF (Agentic Development of
 * Trustworthy Firmware) will protect it with the i.MX93's TRDC (Trusted
 * Resource Domain Controller).
 *
 * The kernel log has its physical address, and /proc/adtf_cafe gives read
 * access to its contents. Reads clean and invalidate the CPU caches over
 * the range read first, so that they show what is in DRAM, including what
 * a device may have written there by DMA.
 */

#include <linux/adtf_cafe.h>
#include <linux/export.h>
#include <linux/fs.h>
#include <linux/gfp.h>
#include <linux/init.h>
#include <linux/mm.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/sizes.h>

#ifdef CONFIG_ARM64
#include <asm/cacheflush.h>
#endif

#define ADTF_CAFE_MARKER	0xCAFE
/* Number of 16-bit words at the start of the page set to the marker. */
#define ADTF_CAFE_MARKERS	8

static u16 *adtf_cafe;
phys_addr_t adtf_cafe_phys;
EXPORT_SYMBOL_GPL(adtf_cafe_phys);

/* Writes back and drops the CPU's cached copies of part of the page. */
static void adtf_cafe_clean_inval(loff_t pos, size_t count)
{
#ifdef CONFIG_ARM64
	unsigned long start = (unsigned long)adtf_cafe + pos;

	dcache_clean_inval_poc(start, start + count);
#endif
}

static ssize_t adtf_cafe_read(struct file *file, char __user *buf,
			      size_t count, loff_t *ppos)
{
	if (*ppos >= 0 && *ppos < ADTF_CAFE_SIZE)
		adtf_cafe_clean_inval(*ppos,
				      min_t(size_t, count,
					    ADTF_CAFE_SIZE - *ppos));
	return simple_read_from_buffer(buf, count, ppos, adtf_cafe,
				       ADTF_CAFE_SIZE);
}

static const struct proc_ops adtf_cafe_proc_ops = {
	.proc_read = adtf_cafe_read,
	.proc_lseek = default_llseek,
};

static int __init adtf_cafe_init(void)
{
	struct page *page;
	phys_addr_t phys;
	int i;

	/* A block of order 9 is 2 MiB, and so is its alignment. */
	page = alloc_pages(GFP_KERNEL | __GFP_ZERO, get_order(ADTF_CAFE_SIZE));
	if (!page) {
		pr_err("adtf_cafe: cannot allocate 2 MiB\n");
		return -ENOMEM;
	}
	adtf_cafe = page_address(page);
	phys = page_to_phys(page);

	for (i = 0; i < ADTF_CAFE_MARKERS; i++)
		adtf_cafe[i] = ADTF_CAFE_MARKER;
	adtf_cafe_clean_inval(0, ADTF_CAFE_SIZE);
	adtf_cafe_phys = phys;

	if (!proc_create("adtf_cafe", 0444, NULL, &adtf_cafe_proc_ops))
		pr_err("adtf_cafe: cannot create /proc/adtf_cafe\n");

	pr_info("adtf_cafe: 2 MiB at %pa, first %d u16 words are 0x%04x\n",
		&phys, ADTF_CAFE_MARKERS, ADTF_CAFE_MARKER);
	return 0;
}
late_initcall(adtf_cafe_init);
