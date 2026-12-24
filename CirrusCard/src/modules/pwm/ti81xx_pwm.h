/*
 * ti81xx_pwm.h - types shared by pwm.ko (pwm.c) and pwm_dev.ko (pwm_dev.c).
 *
 * INFERRED: this header, the type and member names. Only offsets and sizes are
 * known from the binaries:
 *   struct pwm_device: kzalloc'd from kmalloc_caches[6] (33..64 bytes) in
 *     ti81xx_pwm_probe; members at the offsets below (pwm.ko .text/.devinit.text).
 *   struct pwm_platform_data: 20 bytes, pwm_dev.ko .data+0x118 (global symbol
 *     "pwm_platform_data"), read by ti81xx_pwm_probe through pdev->dev.platform_data.
 */
#ifndef TI81XX_PWM_H
#define TI81XX_PWM_H

#include <linux/list.h>
#include <linux/platform_device.h>

struct omap_dm_timer;

struct pwm_device {
	struct list_head node;		/* +0x00 pwm_list link */
	struct platform_device *pdev;	/* +0x08 */
	struct omap_dm_timer *timer;	/* +0x0C */
	unsigned long clk_rate;		/* +0x10 timer functional clock, Hz */
	unsigned int source;		/* +0x14 omap_dm_timer_set_source() value */
	const char *mux;		/* +0x18 pin-mux name from platform data (unused) */
	int period_ns;			/* +0x1C */
	int duty_ns;			/* +0x20 */
	u8 use_count;			/* +0x24 */
	const char *label;		/* +0x28 */
	int pwm_id;			/* +0x2C DMTIMER number */
};

struct pwm_platform_data {
	int timer_id;			/* +0x00 DMTIMER number, 2..7 accepted */
	unsigned int source;		/* +0x04 clock source index */
	const char *mux;		/* +0x08 pin-mux name */
	int duty_ns;			/* +0x0C initial duty */
	int period_ns;			/* +0x10 initial period */
};

#endif /* TI81XX_PWM_H */
