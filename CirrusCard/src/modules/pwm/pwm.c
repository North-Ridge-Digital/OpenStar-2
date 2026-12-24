/*
 * pwm.c - "DMTIMER based PWM driver" (pwm.ko), driver name "ti81xx_pwm"
 *
 * Reconstruction of lib/modules/2.6.37/pwm.ko from the i2Jr "Cirrus" card.
 * Author per .modinfo: ysun <ysun@weather.com>. Original file name "pwm.c" (STT_FILE).
 * It implements the <linux/pwm.h> API (pwm_request/free/config/enable/disable,
 * exported with EXPORT_SYMBOL) on top of a TI81xx DMTIMER in PWM mode; the board
 * uses it as the VCXO control voltage ("vcxo_pwm"), driven by dispatcher.arm through
 * /sys/devices/platform/ti81xx_pwm.0/duty_cyc.
 *
 * "@0x" markers are addresses in the IDA database of the original
 * (decomp_native/modules/pwm.*): .text at 0, .exit.text at 0x4AC, .init.text at 0x4C8,
 * .devinit.text at 0x50C.
 *
 * Defects of the original are kept and marked "DEFECT:".
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/pwm.h>
#include <plat/dmtimer.h>

#include "ti81xx_pwm.h"

/* timer cycles for `ns` nanoseconds at pwm->clk_rate (integer MHz, truncating) */
#define NS_TO_CYCLES(pwm, ns)	((pwm)->clk_rate / 1000000 * (ns) / 1000)

static DEFINE_MUTEX(pwm_lock);			/* .data+0x4C */
static LIST_HEAD(pwm_list);			/* .data+0x58 */

/* DEFECT: duty_cyc, period_cyc and counter all show the running counter. */
/* @0x0000 */
static ssize_t ti81xx_pwm_get_duty(struct device *dev,
				   struct device_attribute *attr, char *buf)
{
	struct pwm_device *pwm = dev_get_drvdata(dev);

	return sprintf(buf, "%d\n", omap_dm_timer_read_counter(pwm->timer));
}

/* @0x0034 */
static ssize_t ti81xx_pwm_get_period(struct device *dev,
				     struct device_attribute *attr, char *buf)
{
	struct pwm_device *pwm = dev_get_drvdata(dev);

	return sprintf(buf, "%d\n", omap_dm_timer_read_counter(pwm->timer));
}

/* @0x0068 */
static ssize_t ti81xx_pwm_get_counter(struct device *dev,
				      struct device_attribute *attr, char *buf)
{
	struct pwm_device *pwm = dev_get_drvdata(dev);

	return sprintf(buf, "%d\n", omap_dm_timer_read_counter(pwm->timer));
}

/* @0x009C */
void pwm_disable(struct pwm_device *pwm)
{
	omap_dm_timer_free(pwm->timer);
}

/*
 * The timer counts up from load = -period_cycles to 0xFFFFFFFF and reloads; the
 * compare (match) value is load + duty_cycles. A new period restarts the timer; a new
 * duty only rewrites the match register. */
/* @0x00B4 */
int pwm_config(struct pwm_device *pwm, int duty_ns, int period_ns)
{
	unsigned int load;

	if (pwm == NULL || period_ns == 0 || duty_ns > period_ns)
		return -EINVAL;
	if (period_ns > 1000000000UL || duty_ns > 1000000000UL)
		return -ERANGE;

	if (period_ns != pwm->period_ns) {
		load = -NS_TO_CYCLES(pwm, period_ns);
		omap_dm_timer_set_load_start(pwm->timer, 1, load);
		omap_dm_timer_set_match(pwm->timer, 1, load + NS_TO_CYCLES(pwm, duty_ns));
		pwm->duty_ns = duty_ns;
		pwm->period_ns = period_ns;
	} else if (duty_ns != pwm->duty_ns) {
		load = -NS_TO_CYCLES(pwm, period_ns);
		omap_dm_timer_set_match(pwm->timer, 1, load + NS_TO_CYCLES(pwm, duty_ns));
		pwm->duty_ns = duty_ns;
	}
	return 0;
}

/* duty_cyc store: decimal timer cycles (< 0x10000), converted to ns with +1
 * so that pwm_config's truncating conversion gives the same cycle count back. */
/* @0x01D4 */
static ssize_t ti81xx_pwm_set_duty(struct device *dev,
				   struct device_attribute *attr,
				   const char *buf, size_t count)
{
	struct pwm_device *pwm = dev_get_drvdata(dev);
	long val;

	if (strict_strtol(buf, 10, &val) || val >= 0x10000 ||
	    pwm_config(pwm, val * 1000 / (pwm->clk_rate / 1000000) + 1, pwm->period_ns))
		return -EINVAL;
	return count;
}

/* period_cyc store, same encoding as duty_cyc. */
/* @0x0264 */
static ssize_t ti81xx_pwm_set_period(struct device *dev,
				     struct device_attribute *attr,
				     const char *buf, size_t count)
{
	struct pwm_device *pwm = dev_get_drvdata(dev);
	long val;

	if (strict_strtol(buf, 10, &val) || val >= 0x10000 ||
	    pwm_config(pwm, pwm->duty_ns, val * 1000 / (pwm->clk_rate / 1000000) + 1))
		return -EINVAL;
	return count;
}

/* @0x02F4 */
int pwm_enable(struct pwm_device *pwm)
{
	pwm->timer = omap_dm_timer_request_specific(pwm->pwm_id);
	if (pwm->timer == NULL) {
		printk(KERN_ERR "Failed to reserve DMTIMER%d for PWM.\n", pwm->pwm_id);
		return -1;
	}
	if (IS_ERR_VALUE(omap_dm_timer_set_source(pwm->timer, pwm->source))) {
		printk(KERN_ERR "Failed to set timer source\n");
		return -1;
	}
	pwm->clk_rate = clk_get_rate(omap_dm_timer_get_fclk(pwm->timer));
	printk(KERN_INFO "dmtimer%d is reserved for pwm. clock %uHz off OSC%d\n",
	       pwm->pwm_id, (unsigned int)pwm->clk_rate, pwm->source >> 1);

	/* default low, toggle mode, trigger on overflow and match */
	omap_dm_timer_set_pwm(pwm->timer, 0, 1, OMAP_TIMER_TRIGGER_OVERFLOW_AND_COMPARE);
	omap_dm_timer_set_match(pwm->timer, 1, 0);
	omap_dm_timer_set_load_start(pwm->timer, 1, 0);
	omap_dm_timer_trigger(pwm->timer);
	return 0;
}

/* @0x03C0 */
void pwm_free(struct pwm_device *pwm)
{
	mutex_lock(&pwm_lock);
	if (pwm->use_count) {
		pwm->use_count--;
		pwm->label = NULL;
	} else {
		printk(KERN_ERR "PWM%d device already freed\n", pwm->pwm_id);
	}
	mutex_unlock(&pwm_lock);
}

/*
 * DEFECT: there is no "not found" case: when no entry matches (always, since nothing
 * but this function ever adds to pwm_list, which starts empty) the loop cursor ends as
 * container_of(&pwm_list), i.e. the list head itself, and that is "requested" and
 * returned. The busy case returns ERR_PTR(-EBUSY) but still list_add_tail()s it. */
/* @0x0414 */
struct pwm_device *pwm_request(int pwm_id, const char *label)
{
	struct pwm_device *pwm;

	mutex_lock(&pwm_lock);
	list_for_each_entry(pwm, &pwm_list, node) {
		if (pwm->pwm_id == pwm_id)
			break;
	}
	if (pwm->use_count == 0) {
		pwm->label = label;
		pwm->use_count++;
	} else {
		pwm = ERR_PTR(-EBUSY);
	}
	list_add_tail(&pwm->node, &pwm_list);
	mutex_unlock(&pwm_lock);
	return pwm;
}

static DEVICE_ATTR(counter, 0444, ti81xx_pwm_get_counter, NULL);
static DEVICE_ATTR(period_cyc, 0666, ti81xx_pwm_get_period, ti81xx_pwm_set_period);
static DEVICE_ATTR(duty_cyc, 0666, ti81xx_pwm_get_duty, ti81xx_pwm_set_duty);

static struct attribute *ti81xx_pwm_attrs[] = {
	&dev_attr_counter.attr,
	&dev_attr_period_cyc.attr,
	&dev_attr_duty_cyc.attr,
	NULL,
};

static const struct attribute_group ti81xx_pwm_sysfs_files = {
	.attrs = ti81xx_pwm_attrs,
};

/* (IDA address; .devinit.text+0x60)
 * DEFECTS: an unavailable timer id returns 0 (probe "succeeds" with no drvdata); the
 * kzalloc'd pwm_device is overwritten by pwm_request's result and leaked; the error
 * paths kfree() the pwm_request result (an ERR_PTR, or the static list head).
 * Because pwm_request returns &pwm_list (see there), every member store below lands in
 * this module's .data right after pwm_list: ti81xx_pwm_attrs[] and dev_attr_counter /
 * dev_attr_period_cyc (see docs/MODULES.md, "pwm.ko: the pwm_list aliasing defect"). */
/* @0x056C */
static int __devinit ti81xx_pwm_probe(struct platform_device *pdev)
{
	struct pwm_platform_data *pdata = pdev->dev.platform_data;
	struct pwm_device *pwm;
	int ret = 0;

	if (pdata->timer_id < 2 || pdata->timer_id > 7) {
		printk(KERN_ERR "TIMER%d is not available\n", pdata->timer_id);
		return ret;
	}

	pwm = kzalloc(sizeof(struct pwm_device), GFP_KERNEL);
	if (pwm == NULL) {
		dev_err(&pdev->dev, "failed to allocate pwm_device\n");
		return -ENOMEM;
	}

	pwm = pwm_request(pdata->timer_id, "vcxo_pwm");
	if (IS_ERR(pwm)) {
		printk(KERN_ERR "unable to request PWM for vcxo\n");
		ret = PTR_ERR(pwm);
		goto err_free;
	}

	pwm->pwm_id = pdata->timer_id;
	pwm->source = pdata->source;
	pwm->use_count = 0;
	pwm->duty_ns = 0;
	pwm->mux = pdata->mux;
	pwm->period_ns = 0;
	pwm->pdev = pdev;

	ret = sysfs_create_group(&pdev->dev.kobj, &ti81xx_pwm_sysfs_files);
	if (ret)
		goto err_pwm_free;

	ret = pwm_enable(pwm);
	if (ret) {
		printk(KERN_ERR "unable to enable PWM\n");
		sysfs_remove_group(&pdev->dev.kobj, &ti81xx_pwm_sysfs_files);
		goto err_pwm_free;
	}

	if (!pwm_config(pwm, pdata->duty_ns, pdata->period_ns))
		printk(KERN_INFO "Config PWM duty=%uns,period=%uns\n",
		       pwm->duty_ns, pwm->period_ns);

	platform_set_drvdata(pdev, pwm);
	return ret;

err_pwm_free:
	pwm_free(pwm);
err_free:
	kfree(pwm);
	return ret;
}

/* (IDA address; .devinit.text+0) - DEFECT-ish: marked __devinit, not __devexit. */
/* @0x050C */
static int __devinit ti81xx_pwm_remove(struct platform_device *pdev)
{
	struct pwm_device *pwm = platform_get_drvdata(pdev);

	if (pwm == NULL)
		return -ENODEV;

	pwm_disable(pwm);
	pwm_free(pwm);
	platform_set_drvdata(pdev, NULL);
	sysfs_remove_group(&pdev->dev.kobj, &ti81xx_pwm_sysfs_files);
	kfree(pwm);
	return 0;
}

static struct platform_driver ti81xx_pwm_driver = {
	.probe		= ti81xx_pwm_probe,
	.remove		= ti81xx_pwm_remove,
	.driver		= {
		.name	= "ti81xx_pwm",
		.owner	= THIS_MODULE,
	},
};

/* (IDA address; .init.text+0) */
/* @0x04C8 */
/* exported as init_module() (module_init alias), the name IDA and verify_elf use */
static int __init ti81xx_pwm_init(void)
{
	int ret;

	ret = platform_driver_register(&ti81xx_pwm_driver);
	if (ret)
		printk(KERN_ERR "%s: failed to add pwm driver\n", __func__);
	else
		printk(KERN_INFO "%s: platform driver add pwm driver\n", __func__);
	return ret;
}

/* (IDA address; .exit.text+0) */
/* @0x04AC */
/* exported as cleanup_module() (module_exit alias), the name IDA and verify_elf use */
static void __exit ti81xx_pwm_exit(void)
{
	platform_driver_unregister(&ti81xx_pwm_driver);
}

/* The original's __ksymtab/__kcrctab order is disable, enable, config, free, request;
 * this compiler emits these variables in reverse definition order.
 * INFERRED: placement of the EXPORT_SYMBOL lines. */
EXPORT_SYMBOL(pwm_request);
EXPORT_SYMBOL(pwm_free);
EXPORT_SYMBOL(pwm_config);
EXPORT_SYMBOL(pwm_enable);
EXPORT_SYMBOL(pwm_disable);

module_init(ti81xx_pwm_init);
module_exit(ti81xx_pwm_exit);

/* The original MODULE_* lines sit on lines 375..378 (__mod_author375,
 * __mod_description376, __mod_license377, __mod_alias378). */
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
 */
MODULE_AUTHOR("ysun <ysun@weather.com>");
MODULE_DESCRIPTION("DMTIMER based PWM driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:pwm-dmtimer");
