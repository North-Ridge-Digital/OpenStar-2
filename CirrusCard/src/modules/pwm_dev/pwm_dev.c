/*
 * pwm_dev.c - "PWM device" (pwm_dev.ko): registers platform device "ti81xx_pwm" id 0
 * (/sys/devices/platform/ti81xx_pwm.0) with the VCXO PWM platform data, which
 * pwm.ko's ti81xx_pwm driver binds to.
 *
 * Reconstruction of lib/modules/2.6.37/pwm_dev.ko from the i2Jr "Cirrus" card.
 * Author per .modinfo: ysun <ysun@weather.com>. Original file name "pwm_dev.c".
 * "@0x" markers are IDA addresses of the original (.init.text / .exit.text as IDA lays them out).
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>

#include "../pwm/ti81xx_pwm.h"

extern struct pwm_platform_data pwm_platform_data;

/* .data+0x000 (280 bytes). DEFECT: no dev.release; platform_device_unregister()
 * warns "does not have a release() function". */
static struct platform_device ti81xx_pwm_device = {
	.name	= "ti81xx_pwm",
	.id	= 0,
	.dev	= {
		.platform_data = &pwm_platform_data,
	},
};

/* .data+0x118, global symbol (20 bytes): DMTIMER7, clock source 0 ("osc0_clkin_ck",
 * 20 MHz on the card), pin mux "timer5_mux1", duty 418400 ns, period 819200 ns
 * (= 8368 and 16384 cycles at 20 MHz). */
struct pwm_platform_data pwm_platform_data = {
	.timer_id	= 7,
	.source		= 0,
	.mux		= "timer5_mux1",
	.duty_ns	= 418400,
	.period_ns	= 819200,
};

/* (IDA address; .init.text+0) */
/* @0x002C */
/* exported as init_module() (module_init alias), the name IDA and verify_elf use */
static int __init ti81xx_pwmdev_init(void)
{
	int ret;

	ret = platform_device_register(&ti81xx_pwm_device);
	if (ret)
		printk(KERN_ERR "%s: Unable to register ti81xx_pwm device\n", __func__);
	else
		printk(KERN_INFO "registered ti81xx_pwm device\n");
	return ret;
}

/* (IDA address; .exit.text+0) */
/* @0x0004 */
/* exported as cleanup_module() (module_exit alias), the name IDA and verify_elf use */
static void __exit ti81xx_pwmdev_exit(void)
{
	platform_device_unregister(&ti81xx_pwm_device);
	printk(KERN_INFO "unregistered ti81xx_pwm device\n");
}

module_init(ti81xx_pwmdev_init);
module_exit(ti81xx_pwmdev_exit);

/* The original MODULE_* lines sit on lines 91..94 (__mod_author91,
 * __mod_description92, __mod_license93, __mod_alias94). */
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
 */
MODULE_AUTHOR("ysun <ysun@weather.com>");
MODULE_DESCRIPTION("PWM device");
MODULE_LICENSE("GPL");
MODULE_ALIAS("pwm-device");
