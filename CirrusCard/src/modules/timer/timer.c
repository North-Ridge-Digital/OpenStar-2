/*
 * timer.c - user-space access to TI81xx DMTIMERs through sysfs (timer.ko)
 *
 * Reconstruction of lib/modules/2.6.37/timer.ko from the i2Jr "Cirrus" card.
 * Author per .modinfo: <ysun@weather.com>. Original file name "timer.c" (STT_FILE).
 * "@0x" markers are addresses in the IDA database of the original
 * (decomp_native/modules/timer.*): .text at 0, .exit.text at 0x5F4, .init.text at 0x65C.
 *
 * Interface:
 *   /sys/kernel/dmtimer/request  (0222) write N: reserve a DMTIMER (N in 3..6 -> that
 *                                timer, else any free one), clock source 3, start it
 *                                counting up from 0 with auto-reload 0, create
 *                                /sys/kernel/dmtimer.<id>/
 *   /sys/kernel/dmtimer/release  (0222) write anything: free the timer selected by `id`
 *   /sys/kernel/dmtimer/id       (0666) read "%d\n" / write "%du": the current timer id
 *   /sys/kernel/dmtimer.<n>/counter<n> (0444) read: counter, printf "%du\n"
 *   /sys/kernel/dmtimer.<n>/clksrc<n>  (0666) read: functional clock rate "%du\n";
 *                                write "%du": omap_dm_timer_set_source(timer, value)
 *   (n = 3..6; dmtimer.1/.2 get an empty directory)
 *
 * Note the "%du" formats: reads return the number printed as a SIGNED int followed by
 * a literal 'u' (e.g. "20000000u\n", or "-123u\n" for counters >= 2^31); writes are
 * parsed with sscanf("%du"), i.e. a decimal int.
 *
 * Defects of the original are kept and marked "DEFECT:".
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/clk.h>
#include <linux/err.h>
#include <plat/dmtimer.h>
#include <mach/irqs.h>

static int cur_id;				/* .bss+0x00 */
static struct omap_dm_timer *dmtimer[8];	/* .bss+0x04, indexed by timer id 1..8:
						 * DEFECT: id 8 overflows into timer_kobj[0] */
static struct kobject *timer_kobj[8];		/* .bss+0x24 */
static int use_count;				/* .bss+0x44 */
static struct kobject *dmtimer_kobj;		/* .bss+0x48 */

static int id_array[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };	/* .data+0x00 */

/* @0x0000 */
static ssize_t timer_id_set(struct kobject *kobj, struct kobj_attribute *attr,
			    const char *buf, size_t count)
{
	int id;

	sscanf(buf, "%du", &id);
	cur_id = id;
	return count;
}

/* @0x0044 */
static ssize_t timer_id_get(struct kobject *kobj, struct kobj_attribute *attr,
			    char *buf)
{
	return sprintf(buf, "%d\n", cur_id);
}

/*
 * DEFECT: the written value is ignored; the timer freed is dmtimer[cur_id] and the
 * new cur_id is simply the previous entry of id_array (a stack), whatever `id` was set to. */
/* @0x0070 */
static ssize_t release_timer(struct kobject *kobj, struct kobj_attribute *attr,
			     const char *buf, size_t count)
{
	int id;

	sscanf(buf, "%du", &id);
	if (use_count <= 0) {
		printk(KERN_INFO "Nothing to free\n");
	} else {
		omap_dm_timer_free(dmtimer[cur_id]);
		kobject_put(timer_kobj[cur_id]);
		use_count--;
		cur_id = id_array[use_count];
	}
	return count;
}

/* Per-timer accessors. They use dmtimer[N] directly, whether or not timer N was
 * requested through this module (DEFECT: NULL dereference if it was not). */
/* @0x0104 */
static ssize_t ti81xx_timer6_set_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     const char *buf, size_t count)
{
	int src;

	sscanf(buf, "%du", &src);
	omap_dm_timer_set_source(dmtimer[6], src);	/* result ignored */
	return count;
}

/* @0x014C */
static ssize_t ti81xx_timer5_set_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     const char *buf, size_t count)
{
	int src;

	sscanf(buf, "%du", &src);
	omap_dm_timer_set_source(dmtimer[5], src);	/* result ignored */
	return count;
}

/* @0x0194 */
static ssize_t ti81xx_timer4_set_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     const char *buf, size_t count)
{
	int src;

	sscanf(buf, "%du", &src);
	omap_dm_timer_set_source(dmtimer[4], src);	/* result ignored */
	return count;
}

/* @0x01DC */
static ssize_t ti81xx_timer3_set_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     const char *buf, size_t count)
{
	int src;

	sscanf(buf, "%du", &src);
	omap_dm_timer_set_source(dmtimer[3], src);	/* result ignored */
	return count;
}

/* @0x0224 */
static ssize_t ti81xx_timer6_get_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     char *buf)
{
	return sprintf(buf, "%du\n", clk_get_rate(omap_dm_timer_get_fclk(dmtimer[6])));
}

/* @0x0260 */
static ssize_t ti81xx_timer5_get_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     char *buf)
{
	return sprintf(buf, "%du\n", clk_get_rate(omap_dm_timer_get_fclk(dmtimer[5])));
}

/* @0x029C */
static ssize_t ti81xx_timer4_get_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     char *buf)
{
	return sprintf(buf, "%du\n", clk_get_rate(omap_dm_timer_get_fclk(dmtimer[4])));
}

/* @0x02D8 */
static ssize_t ti81xx_timer3_get_clk(struct kobject *kobj, struct kobj_attribute *attr,
				     char *buf)
{
	return sprintf(buf, "%du\n", clk_get_rate(omap_dm_timer_get_fclk(dmtimer[3])));
}

/* @0x0314 */
static ssize_t ti81xx_timer6_get_counter(struct kobject *kobj, struct kobj_attribute *attr,
					 char *buf)
{
	return sprintf(buf, "%du\n", omap_dm_timer_read_counter(dmtimer[6]));
}

/* @0x034C */
static ssize_t ti81xx_timer5_get_counter(struct kobject *kobj, struct kobj_attribute *attr,
					 char *buf)
{
	return sprintf(buf, "%du\n", omap_dm_timer_read_counter(dmtimer[5]));
}

/* @0x0384 */
static ssize_t ti81xx_timer4_get_counter(struct kobject *kobj, struct kobj_attribute *attr,
					 char *buf)
{
	return sprintf(buf, "%du\n", omap_dm_timer_read_counter(dmtimer[4]));
}

/* @0x03BC */
static ssize_t ti81xx_timer3_get_counter(struct kobject *kobj, struct kobj_attribute *attr,
					 char *buf)
{
	return sprintf(buf, "%du\n", omap_dm_timer_read_counter(dmtimer[3]));
}

static struct kobj_attribute counter3_attribute =
	__ATTR(counter3, 0444, ti81xx_timer3_get_counter, NULL);
static struct kobj_attribute clksrc3_attribute =
	__ATTR(clksrc3, 0666, ti81xx_timer3_get_clk, ti81xx_timer3_set_clk);
static struct kobj_attribute counter4_attribute =
	__ATTR(counter4, 0444, ti81xx_timer4_get_counter, NULL);
static struct kobj_attribute clksrc4_attribute =
	__ATTR(clksrc4, 0666, ti81xx_timer4_get_clk, ti81xx_timer4_set_clk);
static struct kobj_attribute counter5_attribute =
	__ATTR(counter5, 0444, ti81xx_timer5_get_counter, NULL);
static struct kobj_attribute clksrc5_attribute =
	__ATTR(clksrc5, 0666, ti81xx_timer5_get_clk, ti81xx_timer5_set_clk);
static struct kobj_attribute counter6_attribute =
	__ATTR(counter6, 0444, ti81xx_timer6_get_counter, NULL);
static struct kobj_attribute clksrc6_attribute =
	__ATTR(clksrc6, 0666, ti81xx_timer6_get_clk, ti81xx_timer6_set_clk);

static struct attribute *ti81xx_timer1_attrs[] = { NULL };
static struct attribute *ti81xx_timer2_attrs[] = { NULL };
static struct attribute *ti81xx_timer3_attrs[] = {
	&counter3_attribute.attr, &clksrc3_attribute.attr, NULL,
};
static struct attribute *ti81xx_timer4_attrs[] = {
	&counter4_attribute.attr, &clksrc4_attribute.attr, NULL,
};
static struct attribute *ti81xx_timer5_attrs[] = {
	&counter5_attribute.attr, &clksrc5_attribute.attr, NULL,
};
static struct attribute *ti81xx_timer6_attrs[] = {
	&counter6_attribute.attr, &clksrc6_attribute.attr, NULL,
};

/* .rodata+0x0C, 7 groups (84 bytes), indexed by timer id; entry 0 is empty.
 * DEFECT: ids 7 and 8 (GPT7, TI814x GPT8) index past the end.
 * INFERRED: written with designated initializers (only the size and contents are known). */
static const struct attribute_group timer_sysfs_files[] = {
	[1] = { .attrs = ti81xx_timer1_attrs },
	[2] = { .attrs = ti81xx_timer2_attrs },
	[3] = { .attrs = ti81xx_timer3_attrs },
	[4] = { .attrs = ti81xx_timer4_attrs },
	[5] = { .attrs = ti81xx_timer5_attrs },
	[6] = { .attrs = ti81xx_timer6_attrs },
};

/*
 * Writing N to /sys/kernel/dmtimer/request. Returns -1 / -ENOMEM on failure. */
/* @0x03F4 */
static ssize_t request_timer(struct kobject *kobj, struct kobj_attribute *attr,
			     const char *buf, size_t count)
{
	int req;
	int id;
	int n;
	struct omap_dm_timer *timer;
	char name[20];

	sscanf(buf, "%du", &req);
	if (use_count > 3) {
		printk(KERN_ERR "Only 4 dmtimers supported in user-space.\n");
		return -1;
	}
	if (req >= 3 && req <= 6)
		timer = omap_dm_timer_request_specific(req);
	else
		timer = omap_dm_timer_request();
	if (!timer) {
		printk(KERN_ERR "Failed to reserve a dmtimer\n");
		return -1;
	}
	n = ++use_count;	/* INFERRED: kept in a register across the next call */

	/* timer id from its interrupt (TI81xx: GPT1..3 = IRQ 67..69, GPT4..7 = IRQ 92..95,
	 * TI814x GPT8 = IRQ 11) */
	id = omap_dm_timer_get_irq(timer);
	if (id >= TI81XX_IRQ_GPT1 && id <= TI81XX_IRQ_GPT3)
		id = id - TI81XX_IRQ_GPT1 + 1;
	else if (id >= TI81XX_IRQ_GPT4 && id <= TI81XX_IRQ_GPT7)
		id = id - TI81XX_IRQ_GPT4 + 4;
	else if (id == TI814X_IRQ_GPT8)
		id = 8;

	cur_id = id;
	id_array[n] = id;
	dmtimer[id] = timer;

	sprintf(name, "dmtimer.%d", id);
	timer_kobj[cur_id] = kobject_create_and_add(name, kernel_kobj);
	if (!timer_kobj[cur_id])
		return -ENOMEM;		/* DEFECT: timer stays reserved, use_count stays raised */
	if (sysfs_create_group(timer_kobj[cur_id], &timer_sysfs_files[cur_id]))
		kobject_put(timer_kobj[cur_id]);	/* DEFECT: carries on with a released kobject */

	/* Source 3: on the card kernel (TWC-modified dmtimer.c accepts 0..5) this is
	 * "osc1_x1_ck", 27 MHz in the card's clock data; stock PSP accepts only 0..2. */
	if (IS_ERR_VALUE(omap_dm_timer_set_source(dmtimer[cur_id], 3)))
		printk(KERN_ERR "Failed to set timer clock source\n");
	printk(KERN_INFO "dmtimer[%d] will run at at %u Hz\n", cur_id,
	       (unsigned int)clk_get_rate(omap_dm_timer_get_fclk(dmtimer[cur_id])));
	omap_dm_timer_set_load_start(dmtimer[cur_id], 1, 0);
	printk(KERN_INFO "dmtimer[%d] is loaded with 0 and started up count...\n", cur_id);
	printk(KERN_INFO "Current count = %u\n",
	       omap_dm_timer_read_counter(dmtimer[cur_id]));
	return count;
}

static struct kobj_attribute request_attribute =
	__ATTR(request, 0222, NULL, request_timer);
static struct kobj_attribute release_attribute =
	__ATTR(release, 0222, NULL, release_timer);
static struct kobj_attribute id_attribute =
	__ATTR(id, 0666, timer_id_get, timer_id_set);

static struct attribute *ti81xx_timer_attrs[] = {
	&request_attribute.attr,
	&release_attribute.attr,
	&id_attribute.attr,
	NULL,
};

static const struct attribute_group ti81xx_timer_sysfs_files = {
	.attrs = ti81xx_timer_attrs,
};

/* (IDA address; .init.text+0) */
/* @0x065C */
/* exported as init_module() (module_init alias), the name IDA and verify_elf use */
static int __init init_dmtimer(void)
{
	int ret;

	dmtimer_kobj = kobject_create_and_add("dmtimer", kernel_kobj);
	if (!dmtimer_kobj)
		return -ENOMEM;
	ret = sysfs_create_group(dmtimer_kobj, &ti81xx_timer_sysfs_files);
	if (ret)
		kobject_put(dmtimer_kobj);
	return ret;
}

/* (IDA address; .exit.text+0) */
/* @0x05F4 */
/* exported as cleanup_module() (module_exit alias), the name IDA and verify_elf use */
static void __exit release_dmtimer(void)
{
	while (use_count > 0) {
		cur_id = id_array[use_count];
		omap_dm_timer_free(dmtimer[cur_id]);
		kobject_put(timer_kobj[cur_id]);
		use_count--;
	}
	kobject_put(dmtimer_kobj);
}

module_init(init_dmtimer);
module_exit(release_dmtimer);

/* The original MODULE_* lines sit on lines 400..402 (__mod_author400,
 * __mod_license401, __mod_alias402); the filler below keeps them there. */
/*
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */
MODULE_AUTHOR("<ysun@weather.com>");
MODULE_LICENSE("GPL");
MODULE_ALIAS("TI81XX DMTIMER");
