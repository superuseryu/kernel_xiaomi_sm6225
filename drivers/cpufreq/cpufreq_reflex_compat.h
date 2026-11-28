/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Reflex CPUFreq governor: the only kernel-version differences.
 * cpufreq_reflex.c is byte-identical across versions; this file is not.
 *
 * Linux 6.12: cpufreq_driver_adjust_perf() takes the CPU number and no
 * max_perf.
 */
#ifndef _CPUFREQ_REFLEX_COMPAT_H
#define _CPUFREQ_REFLEX_COMPAT_H

static inline void rfx_adjust_perf(struct cpufreq_policy *policy,
				   unsigned long min_perf,
				   unsigned long target_perf,
				   unsigned long max_perf,
				   unsigned long capacity)
{
	cpufreq_driver_adjust_perf(policy->cpu, min_perf, target_perf,
				   capacity);
}


#include <linux/sched/cpufreq.h>
#include <linux/arch_topology.h>

/*
 * GKI 5.15 does not export cpufreq_get_capacity_ref_freq(); the reference
 * frequency for capacity scaling is the policy's max freq.
 */
static inline unsigned int
cpufreq_get_capacity_ref_freq(struct cpufreq_policy *policy)
{
return policy->cpuinfo.max_freq;
}

/*
 * GKI 5.15 does not export cpufreq_pelt_decay().  Implement it here using
 * the same runnable_avg_yN_inv table and mul_u64_u32_shr that decay_load()
 * uses in kernel/sched/pelt.c.  LOAD_AVG_PERIOD = 32 ms.
 *
 * val:  value to decay (unsigned long)
 * ns:   elapsed time in nanoseconds
 *
 * For intervals shorter than one PELT period (32 ms) the shift is 0 and
 * the table entry is 0xffffffff (~1.0), so val is returned unchanged —
 * identical behaviour to the upstream helper for the common case inside a
 * cpufreq update tick.
 */
#include <linux/math64.h>

#define RFX_PELT_PERIOD_NS	(32000000ULL)	/* 32 ms in ns */

static const u32 rfx_yN_inv[] = {
0xffffffff, 0xfa83b2da, 0xf5257d14, 0xefe4b99a, 0xeac0c6e6, 0xe5b906e6,
0xe0ccdeeb, 0xdbfbb796, 0xd744fcc9, 0xd2a81d91, 0xce248c14, 0xc9b9bd85,
0xc5672a10, 0xc12c4cc9, 0xbd08a39e, 0xb8fbaf46, 0xb504f333, 0xb123f581,
0xad583ee9, 0xa9a15ab4, 0xa5fed6a9, 0xa2704302, 0x9ef5325f, 0x9b8d39b9,
0x9837f050, 0x94f4efa8, 0x91c3d373, 0x8ea4398a, 0x8b95c1e3, 0x88980e80,
0x85aac367, 0x82cd8698,
};
#define RFX_YN_INV_SIZE	ARRAY_SIZE(rfx_yN_inv)

static inline unsigned long
cpufreq_pelt_decay(unsigned long val, u64 ns)
{
u64 periods = ns / RFX_PELT_PERIOD_NS;
u32 inv;

if (!val || !periods)
return val;

if (periods >= RFX_YN_INV_SIZE)
return 0;

inv = rfx_yN_inv[periods];
return (unsigned long)mul_u64_u32_shr((u64)val, inv, 32);
}

/*
 * Forward declarations for helpers exported from kernel/sched/cpufreq_schedutil.c
 * by the GKI 5.15 Reflex scaffolding added in the same patch set.
 */
unsigned long rfx_get_util_gki515(int cpu, unsigned long boost,
   unsigned long *out_bw_min);
bool rfx_dl_bw_exceeded_gki515(int cpu, unsigned long bw_min);

/*
 * GKI 5.15 does not export cpufreq_get_effective_util().
 * Fill util and bw_min via rfx_get_util_gki515(); set bw_max to full
 * capacity (arch_scale_cpu_capacity) — equivalent to "no uclamp cap"
 * which is the safe fallback when uclamp_rq_util_with is not reachable
 * from a cpufreq header context.
 */
static inline void
cpufreq_get_effective_util(int cpu, unsigned long boost,
   unsigned long *util, unsigned long *bw_min,
   unsigned long *bw_max)
{
*util   = rfx_get_util_gki515(cpu, boost, bw_min);
*bw_max = arch_scale_cpu_capacity(cpu);
}

/*
 * GKI 5.15 does not export cpufreq_cpu_dl_bw_exceeded().
 */
static inline bool
cpufreq_cpu_dl_bw_exceeded(int cpu, unsigned long bw_min)
{
return rfx_dl_bw_exceeded_gki515(cpu, bw_min);
}

#endif /* _CPUFREQ_REFLEX_COMPAT_H */
