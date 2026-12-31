/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Reflex CPUFreq governor: the only kernel-version differences.
 * cpufreq_reflex.c is byte-identical across versions; this file is not.
 *
 * Linux 6.12 / GKI 5.15: cpufreq_driver_adjust_perf() takes the CPU number
 * and no max_perf. The scheduler helpers (cpufreq_get_capacity_ref_freq,
 * cpufreq_get_effective_util, cpufreq_cpu_dl_bw_exceeded, cpufreq_pelt_decay)
 * are exported directly from kernel/sched/.
 */
#ifndef _CPUFREQ_REFLEX_COMPAT_H
#define _CPUFREQ_REFLEX_COMPAT_H

#include <linux/sched/cpufreq.h>

static inline void rfx_adjust_perf(struct cpufreq_policy *policy,
				   unsigned long min_perf,
				   unsigned long target_perf,
				   unsigned long max_perf,
				   unsigned long capacity)
{
	cpufreq_driver_adjust_perf(policy->cpu, min_perf, target_perf,
				   capacity);
}

#endif /* _CPUFREQ_REFLEX_COMPAT_H */
