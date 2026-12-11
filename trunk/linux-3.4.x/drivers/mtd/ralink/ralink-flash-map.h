#ifndef __RALINK_FLASH_MAP_H__
#define __RALINK_FLASH_MAP_H__

#if defined (CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT)
#define MTD_BOOT_PART_SIZE		0x00040000
#define MTD_FACTORY_PART_SIZE		0x00040000
#define MTD_CONFIG_TAIL_RESERVE		0x00010000
#else
#define MTD_BOOT_PART_SIZE		0x00030000	/* 192K */
#define MTD_FACTORY_PART_SIZE		0x00010000	/*  64K */
#define MTD_CONFIG_TAIL_RESERVE		0
#endif
#define MTD_CONFIG_PART_SIZE		0x00010000	/*  64K */
#if defined (CONFIG_MTD_STORE_PART_SIZ) && (CONFIG_MTD_STORE_PART_SIZ >= 0x10000)
#define MTD_STORE_PART_SIZE		CONFIG_MTD_STORE_PART_SIZ
#else
#define MTD_STORE_PART_SIZE		0x00010000	/*  64K */
#endif

#if defined (CONFIG_RT2880_FLASH_4M)
#define IMAGE1_SIZE			0x00400000
#elif defined (CONFIG_RT2880_FLASH_8M)
#define IMAGE1_SIZE			0x00800000
#elif defined (CONFIG_RT2880_FLASH_16M)
#define IMAGE1_SIZE			0x01000000
#elif defined (CONFIG_RT2880_FLASH_32M)
#define IMAGE1_SIZE			0x02000000
#else
#define IMAGE1_SIZE			CONFIG_RT2880_MTD_PHYSMAP_LEN
#endif

#if defined (CONFIG_MTD_K2_V22_5_LAYOUT)
#define MTD_PERMANENT_CONFIG_PART_SIZE	0x00050000	/* 320K */
#else
#define MTD_PERMANENT_CONFIG_PART_SIZE	0
#endif

#define MTD_KERNEL_PART_OFFSET		(MTD_BOOT_PART_SIZE + MTD_CONFIG_PART_SIZE + MTD_FACTORY_PART_SIZE + MTD_PERMANENT_CONFIG_PART_SIZE)

#if defined (CONFIG_RT2880_ROOTFS_IN_FLASH)
#define MTD_STORE_PART_IDX		5
#define MTD_FWSTUB_PART_IDX		6
#else
#define MTD_STORE_PART_IDX		4
#define MTD_FWSTUB_PART_IDX		5
#endif

/* NOR, SPI partitions (Ralink/MTK reference + mod) */
static struct mtd_partition rt2880_partitions[] = {
	{
		name:   "Bootloader",		/* mtdblock0 */
		size:   MTD_BOOT_PART_SIZE,	/* 192K */
		offset: 0,
#if defined (CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT)
		mask_flags: MTD_WRITEABLE,
#endif
	}, {
		name:   "Config",		/* mtdblock1 */
		size:   MTD_CONFIG_PART_SIZE,	/* 64K */
#if defined (CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT)
		/* Padavan NVRAM must not overwrite the U-Boot environment. */
		offset: IMAGE1_SIZE - MTD_STORE_PART_SIZE - MTD_CONFIG_PART_SIZE,
#else
		offset: MTDPART_OFS_APPEND,
#endif
	}, {
		name:   "Factory",		/* mtdblock2 */
		size:   MTD_FACTORY_PART_SIZE,	/* 64K */
#if defined (CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT)
		offset: 0x50000,
		mask_flags: MTD_WRITEABLE,
#else
		offset: MTDPART_OFS_APPEND,
#endif
	}, {
		name:   "Kernel",		/* mtdblock3 */
		size:   0,			/* calc */
		offset: MTD_KERNEL_PART_OFFSET,
#if defined (CONFIG_RT2880_ROOTFS_IN_FLASH)
	}, {
		name:   "RootFS",		/* mtdblock4 */
		size:   0,			/* calc */
		offset: MTDPART_OFS_APPEND,
#endif
	}, {
		name:   "Storage",		/* mtdblock5 */
		size:   MTD_STORE_PART_SIZE,	/* 64K */
#if defined (CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT)
		offset: IMAGE1_SIZE - MTD_STORE_PART_SIZE,
#else
		offset: MTDPART_OFS_APPEND,
#endif
	}, {
		name:   "Firmware_Stub",	/* mtdblock6 */
		size:   0,			/* calc */
		offset: MTD_KERNEL_PART_OFFSET,
	}
#if defined (CONFIG_MTD_JDCLOUD_RE_CP_02_LAYOUT)
	, {
		name: "U-Boot_env",
		size: 0x10000,
		offset: 0x40000,
		mask_flags: MTD_WRITEABLE,
	}
#endif
#if defined (CONFIG_MTD_K2_V22_5_LAYOUT)
	/* Keep the existing Kernel/RootFS/Storage/Firmware_Stub indices. */
	, {
		name:   "permanent_config",
		size:   MTD_PERMANENT_CONFIG_PART_SIZE,
		offset: MTD_BOOT_PART_SIZE + MTD_CONFIG_PART_SIZE + MTD_FACTORY_PART_SIZE,
		mask_flags: MTD_WRITEABLE,
	}
#endif
#if defined (CONFIG_MTD_HC5761_LAYOUT)
	, {
		name:   "oem",
		size:   0x20000,
		offset: 0xfc0000,
		mask_flags: MTD_WRITEABLE,
	}, {
		name:   "bdinfo",
		size:   0x10000,
		offset: 0xfe0000,
		mask_flags: MTD_WRITEABLE,
	}, {
		name:   "backup",
		size:   0x10000,
		offset: 0xff0000,
		mask_flags: MTD_WRITEABLE,
	}
#endif
};

inline void recalc_partitions(uint64_t flash_size, uint32_t kernel_size)
{
#if defined (CONFIG_MTD_HC5761_LAYOUT)
	/* OEM data is outside both Storage and the upgrade partition. */
	flash_size = 0xfc0000;
#endif
	/* first, calc "Storage" size (use 256K for >= 16MB flash) */
#if !defined (CONFIG_MTD_STORE_PART_SIZ)
	if (flash_size > 0x00800000)
		rt2880_partitions[MTD_STORE_PART_IDX].size = 0x00040000;
#endif

	/* calc "Kernel" size */
#if defined (CONFIG_RT2880_ROOTFS_IN_FLASH)
#if defined (CONFIG_ROOTFS_IN_FLASH_NO_PADDING)
	rt2880_partitions[3].size = kernel_size;
#else
	rt2880_partitions[3].size = CONFIG_MTD_KERNEL_PART_SIZ;
#endif
	/* calc "RootFS" size */
	rt2880_partitions[4].size = flash_size - (MTD_KERNEL_PART_OFFSET + rt2880_partitions[MTD_STORE_PART_IDX].size + rt2880_partitions[3].size + MTD_CONFIG_TAIL_RESERVE);
#else
	/* ROOTFS_IN_RAM */
	rt2880_partitions[3].size = flash_size - (MTD_KERNEL_PART_OFFSET + rt2880_partitions[MTD_STORE_PART_IDX].size + MTD_CONFIG_TAIL_RESERVE);
#endif

	/* calc "Firmware_Stub" size (allow crossing over "Storage" for <= 8 MB flash) */
	rt2880_partitions[MTD_FWSTUB_PART_IDX].size = flash_size - MTD_KERNEL_PART_OFFSET - MTD_CONFIG_TAIL_RESERVE;
	if (flash_size > 0x00800000)
		rt2880_partitions[MTD_FWSTUB_PART_IDX].size -= rt2880_partitions[MTD_STORE_PART_IDX].size;
}

#endif
