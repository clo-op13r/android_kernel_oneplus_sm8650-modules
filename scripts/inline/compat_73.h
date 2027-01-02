/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _SM8650_COMPAT_73_H
#define _SM8650_COMPAT_73_H

#ifndef __ASSEMBLY__
#include <linux/types.h>
#include <linux/string.h>
#include <linux/hex.h>
#include <linux/hardirq.h>
#include <linux/hrtimer_bases.h>
#include <linux/device/devres.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>

#ifndef in_irq
#define in_irq() in_hardirq()
#endif

#ifndef __COMPAT_73_STRNCPY
#define __COMPAT_73_STRNCPY
static inline char *__compat_73_strncpy(char *dest, const char *src, size_t count)
{
	char *tmp = dest;
	while (count) {
		if ((*tmp = *src) != 0)
			src++;
		tmp++;
		count--;
	}
	return dest;
}
#define strncpy(d, s, n) __compat_73_strncpy((d), (s), (n))
#endif

#ifndef GPIO_DYNAMIC_BASE
#define GPIO_DYNAMIC_BASE 512
#endif
#ifndef GPIOF_DIR_OUT
#define GPIOF_DIR_OUT	(0 << 0)
#endif
#ifndef GPIOF_DIR_IN
#define GPIOF_DIR_IN	(1 << 0)
#endif
#ifndef GPIOF_INIT_LOW
#define GPIOF_INIT_LOW	(0 << 1)
#endif
#ifndef GPIOF_INIT_HIGH
#define GPIOF_INIT_HIGH	(1 << 1)
#endif
#ifndef GPIOF_OUT_INIT_LOW
#define GPIOF_OUT_INIT_LOW	(GPIOF_DIR_OUT | GPIOF_INIT_LOW)
#endif
#ifndef GPIOF_OUT_INIT_HIGH
#define GPIOF_OUT_INIT_HIGH	(GPIOF_DIR_OUT | GPIOF_INIT_HIGH)
#endif

#ifndef CONFIG_GPIOLIB_LEGACY
struct gpio {
	unsigned int gpio;
	unsigned long flags;
	const char *label;
};
static inline void gpio_set_value_cansleep(unsigned int gpio, int value)
{
	struct gpio_desc *desc = gpio_to_desc(gpio);
	if (desc)
		gpiod_set_raw_value_cansleep(desc, value);
}
static inline int devm_gpio_request(struct device *dev, unsigned int gpio, const char *label) { return 0; }
static inline int devm_gpio_request_one(struct device *dev, unsigned int gpio, unsigned long flags, const char *label)
{
	struct gpio_desc *desc = gpio_to_desc(gpio);
	if (!desc)
		return 0;
	if (flags & GPIOF_DIR_IN)
		return gpiod_direction_input(desc);
	return gpiod_direction_output(desc, !!(flags & GPIOF_INIT_HIGH));
}
static inline int gpio_request(unsigned int gpio, const char *label) { return 0; }
static inline int gpio_request_one(unsigned int gpio, unsigned long flags, const char *label)
{
	return devm_gpio_request_one(NULL, gpio, flags, label);
}
static inline void gpio_free(unsigned int gpio) {}
static inline int gpio_request_array(const struct gpio *array, size_t num)
{
	size_t i;
	for (i = 0; i < num; i++)
		gpio_request_one(array[i].gpio, array[i].flags, array[i].label);
	return 0;
}
static inline void gpio_free_array(const struct gpio *array, size_t num) {}
#endif /* !CONFIG_GPIOLIB_LEGACY */


/* Helpers absent from 7.3 include/linux/gpio/legacy.h even with CONFIG_GPIOLIB_LEGACY=y */
#ifdef CONFIG_GPIOLIB_LEGACY
struct gpio {
	unsigned int gpio;
	unsigned long flags;
	const char *label;
};
static inline void gpio_set_value_cansleep(unsigned int gpio, int value)
{
	struct gpio_desc *desc = gpio_to_desc(gpio);
	if (desc)
		gpiod_set_raw_value_cansleep(desc, value);
}
static inline void __compat_73_devm_gpio_release(void *gpio)
{
	gpio_free((unsigned int)(unsigned long)gpio);
}
static inline int devm_gpio_request(struct device *dev, unsigned int gpio, const char *label)
{
	int rc = gpio_request(gpio, label);

	if (rc)
		return rc;

	return devm_add_action_or_reset(dev, __compat_73_devm_gpio_release,
					(void *)(unsigned long)gpio);
}
static inline int gpio_request_array(const struct gpio *array, size_t num)
{
	size_t i;
	int err;

	for (i = 0; i < num; i++) {
		err = gpio_request_one(array[i].gpio, array[i].flags, array[i].label);
		if (err) {
			while (i--)
				gpio_free(array[i].gpio);
			return err;
		}
	}
	return 0;
}
static inline void gpio_free_array(const struct gpio *array, size_t num)
{
	while (num--)
		gpio_free(array[num].gpio);
}
#endif

#endif /* !__ASSEMBLY__ */
#endif /* _SM8650_COMPAT_73_H */
