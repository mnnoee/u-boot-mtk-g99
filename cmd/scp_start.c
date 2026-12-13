// SPDX-License-Identifier: GPL-2.0
/*
 * MT6789 SCP bring-up: replay of the stock LK hand-off.
 *
 * The SCP is a tinysys co-processor whose start sequence lives in the
 * bootloader: LK copies the tinysys container payloads into TCM and DRAM,
 * fills struct scp_region_info, powers the SRAM and calls
 * MTK_SIP_BL_TINYSYS_SCP_CONTROL (0xc200040f) before releasing the core.
 * ATF refuses those SMCs from the kernel (it returns -1 for every op),
 * so the sequence has to run here, in BL33.
 *
 * Usage:
 *   ext4load mmc 0:1 0x50000000 /usr/lib/firmware/mediatek/mt6789/scp.img
 *   scp_start 0x50000000
 *
 * The container is the same file the Linux driver parses; the SMC order
 * comes from lk_a_dump.img (u-boot-x676b, offsets 0x28378-0x28450).
 */

#include <command.h>
#include <env.h>
#include <linux/arm-smccc.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/sizes.h>
#include <linux/string.h>
#include <mapmem.h>
#include <vsprintf.h>

#define SCP_TCM_BASE		0x10500000UL
#define SCP_TCM_SIZE		0x000c0000UL
#define SCP_CFG_BASE		0x10720000UL
#define SCP_CLKREG_BASE		0x10721000UL
#define SCP_DRAM_BASE		0xbfa00000UL
#define SCP_DRAM_SIZE		0x00400000UL

#define SCP_LOADER_SIZE		0x2000UL
#define SCP_DRAM_IMG_OFFSET	0x200000UL

#define SCP_CORE0_SW_RSTN_CLR	0x10000
#define SCP_CORE0_SW_RSTN_SET	0x10004
#define SCP_CORE0_MEM_ATT	0x10008

static u32 scp_le32(const u8 *p)
{
	return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) |
	       ((u32)p[3] << 24);
}

static int scp_find_payload(const u8 *data, size_t size, const char *name,
			   const u8 **out, u32 *out_size)
{
	const u8 *p = data, *end = data + size;
	size_t nlen = strlen(name);

	while (p + 8 < end) {
		const u8 *q = memchr(p, 't', end - p);
		const u8 *hdr;
		u32 magic, dsize, hdr_size;

		if (!q)
			break;
		p = q + 1;
		if (q + 8 + nlen > end || memcmp(q, name, nlen))
			continue;
		hdr = q - 8;
		if (hdr < data)
			continue;
		magic = scp_le32(hdr);
		dsize = scp_le32(hdr + 4);
		hdr_size = scp_le32(hdr + 0x34);
		if (magic != 0x58881688 || scp_le32(hdr + 0x30) != 0x58891689 ||
		    hdr_size != 0x200)
			continue;
		if (hdr + hdr_size + dsize > end || !dsize)
			continue;
		*out = hdr + hdr_size;
		*out_size = dsize;
		return 0;
	}
	return -1;
}

static int do_scp_start(struct cmd_tbl *cmdtp, int flag, int argc,
			char *const argv[])
{
	const u8 *img, *sram, *dram;
	u32 sram_size, dram_size;
	void __iomem *tcm, *cfg, *clkreg, *dramio;
	struct arm_smccc_res res;
	size_t size;
	ulong addr;
	int i;

	if (argc < 2)
		return CMD_RET_USAGE;

	addr = hextoul(argv[1], NULL);
	size = env_get_ulong("filesize", 16, 0);
	if (!size) {
		printf("scp: filesize is not set (load an image first)\n");
		return CMD_RET_FAILURE;
	}
	img = map_sysmem(addr, size);

	if (scp_find_payload(img, size, "tinysys-scp-RV55_A", &sram, &sram_size) ||
	    scp_find_payload(img, size, "tinysys-scp-RV55_A_dram", &dram, &dram_size)) {
		printf("scp: payloads not found in the container\n");
		return CMD_RET_FAILURE;
	}
	printf("scp: TCM image %#x bytes, DRAM image %#x bytes\n",
	       sram_size, dram_size);
	if (sram_size > SCP_TCM_SIZE || sram_size < SCP_LOADER_SIZE ||
	    dram_size > SCP_DRAM_SIZE - SCP_DRAM_IMG_OFFSET) {
		printf("scp: image does not fit the reserved regions\n");
		return CMD_RET_FAILURE;
	}

	tcm = map_physmem(SCP_TCM_BASE, SCP_TCM_SIZE, MAP_NOCACHE);
	cfg = map_physmem(SCP_CFG_BASE, 0x1000, MAP_NOCACHE);
	clkreg = map_physmem(SCP_CLKREG_BASE, 0x1000, MAP_NOCACHE);
	dramio = map_physmem(SCP_DRAM_BASE, SCP_DRAM_SIZE, MAP_NOCACHE);

	/* Hold the core in reset while the image is loaded. */
	writel(1, cfg + SCP_CORE0_SW_RSTN_SET);

	/* Power the SRAM banks (same registers as the Linux bring-up). */
	writel(0, clkreg + 0x002c);
	writel(0, clkreg + 0x0080);
	writel(0, clkreg + 0x0084);
	writel(0, clkreg + 0x0094);
	writel(0, clkreg + 0x10c0);
	writel(0, clkreg + 0x10c4);
	writel(0, clkreg + 0x10c8);

	/* TCM: zero, loader, then struct scp_region_info at +0x4. */
	memset_io(tcm, 0, SCP_TCM_SIZE);
	memcpy_toio(tcm, sram, SCP_LOADER_SIZE);
	writel(SCP_DRAM_BASE, tcm + 0x04);			/* loader start */
	writel(SCP_LOADER_SIZE, tcm + 0x08);			/* loader size */
	writel(SCP_DRAM_BASE + SCP_LOADER_SIZE, tcm + 0x0c);	/* fw start */
	writel(sram_size, tcm + 0x10);				/* fw size */
	writel(SCP_DRAM_BASE + SCP_DRAM_IMG_OFFSET, tcm + 0x14);	/* dram start */
	writel(dram_size, tcm + 0x18);				/* dram size */
	writel(SCP_DRAM_BASE + SCP_DRAM_IMG_OFFSET +
	       ALIGN(dram_size, 0x400), tcm + 0x1c);		/* backup */

	/* DRAM: full firmware and the dram image. */
	memcpy_toio(dramio + SCP_LOADER_SIZE, sram, sram_size);
	memcpy_toio(dramio + SCP_DRAM_IMG_OFFSET, dram, dram_size);

	/* Mailbox base for the SCP side, then clocks and attributes. */
	for (i = 0; i < 5; i++)
		writel(0x107fb000 + i * 0x1000, cfg + 0x85020 + i * 4);
	writel(0xff, cfg + 0x4094);	/* SCP2SPM IPC clear */
	writel(0xff, cfg + SCP_CORE0_MEM_ATT);
	writel(1, clkreg + 0x0004);	/* clock enable */

	/* The stock LK hand-off (MTK_SIP_BL_TINYSYS_SCP_CONTROL). */
	arm_smccc_smc(0xc200040f, 1, SCP_DRAM_BASE + SCP_DRAM_IMG_OFFSET,
		      dram_size, 0, 0, 0, 0, &res);
	printf("scp: op1 -> %#lx %#lx %#lx %#lx\n", res.a0, res.a1, res.a2, res.a3);
	arm_smccc_smc(0xc200040f, 3, 0, 0, 0, 0, 0, 0, &res);
	printf("scp: op3 -> %#lx %#lx %#lx %#lx\n", res.a0, res.a1, res.a2, res.a3);
	writel(0x11111011, cfg + 0x85080);
	writel(1, cfg + 0x85084);
	writel(0, cfg + 0x85088);
	arm_smccc_smc(0xc200040f, 4, 0, 0, 0, 0, 0, 0, &res);
	printf("scp: op4 -> %#lx %#lx %#lx %#lx\n", res.a0, res.a1, res.a2, res.a3);
	arm_smccc_smc(0xc200040f, 5, 0, 0, 0, 0, 0, 0, &res);
	printf("scp: op5 -> %#lx %#lx %#lx %#lx\n", res.a0, res.a1, res.a2, res.a3);

	/* Release the core and wait for the ready IPI (mbox1, pin 6). */
	writel(1, cfg + SCP_CORE0_SW_RSTN_CLR);
	for (i = 0; i < 2000; i++) {
		if (readl(cfg + 0xa100) & BIT(6)) {
			printf("scp: ready IPI, mbox1 data %#x %#x\n",
			       readl(cfg + 0xa000), readl(cfg + 0xa004));
			writel(BIT(6), cfg + 0xa10c);
			printf("scp: core0 status %#x pc %#x\n",
			       readl(cfg + 0x10070), readl(cfg + 0x10080));
			return CMD_RET_SUCCESS;
		}
		udelay(1000);
	}
	printf("scp: no ready IPI in 2s, core0 status %#x pc %#x\n",
	       readl(cfg + 0x10070), readl(cfg + 0x10080));
	return CMD_RET_FAILURE;
}

U_BOOT_CMD(scp_start, 2, 0, do_scp_start,
	   "start the MT6789 SCP from a loaded tinysys container",
	   "<addr>  - addr of scp.img loaded in memory (uses $filesize)");
