/* SPDX-License-Identifier: GPL-2.0 */
/*
 * include/linux/screen_state_notifier.h - screen on/off notification
 *
 * Fired from the backlight core when the display brightness crosses the
 * zero boundary (screen off) or returns above it (screen on). Created for
 * sapphire (SM6225): the display driver is a vendor DLKM (msm_drm.ko), so
 * in-tree consumers (PowerSuspend, Kprofiles, Boeffla WL blocker) cannot
 * hook the panel directly; the backlight class is the one path the vendor
 * driver reliably calls with a screen-state signal.
 */
#ifndef _LINUX_SCREEN_STATE_NOTIFIER_H
#define _LINUX_SCREEN_STATE_NOTIFIER_H

#include <linux/notifier.h>

enum screen_state {
	SCREEN_OFF = 0,
	SCREEN_ON  = 1,
};

#ifdef CONFIG_SCREEN_STATE_NOTIFIER

int screen_state_register_notifier(struct notifier_block *nb);
int screen_state_unregister_notifier(struct notifier_block *nb);
/* Last known state; safe to read without the notifier chain. */
int screen_state_get(void);

#else /* !CONFIG_SCREEN_STATE_NOTIFIER */

static inline int screen_state_register_notifier(struct notifier_block *nb)
{
	return 0;
}
static inline int screen_state_unregister_notifier(struct notifier_block *nb)
{
	return 0;
}
static inline int screen_state_get(void)
{
	return SCREEN_ON; /* assume on when driver not built */
}

#endif /* CONFIG_SCREEN_STATE_NOTIFIER */

#endif /* _LINUX_SCREEN_STATE_NOTIFIER_H */
