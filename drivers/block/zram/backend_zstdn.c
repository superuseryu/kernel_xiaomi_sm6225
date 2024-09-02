// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * OPlus Fast Zstandard-N (zstdn / zstdn_o) as zram backends.
 *
 * [ port: adapted from crypto/zstdn.c (Oplus, adapted for 5.10 GKI by
 *   RapliVx) so that the zstdn/zstdn_o algorithms survive the switch from
 *   the crypto comp API to the custom backends API. The per-algorithm
 *   parameter clamps (single 4KB page window, compact tables) are kept
 *   byte-identical; the module_param levels become per-comp zcomp_params
 *   levels with the same defaults (-1 and -3). ]
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/zstd.h>

#include "backend_zstdn.h"

struct zstdn_ctx {
	zstd_cctx *cctx;
	zstd_dctx *dctx;
	void *cwksp;
	void *dwksp;
	bool is_oplus;
};

static zstd_parameters zstdn_params_for_level(int level)
{
	zstd_parameters params = zstd_get_params(clamp(level, zstd_min_clevel(), -1),
						 PAGE_SIZE);

	/* Clamped to single 4KB page window */
	if (params.cParams.windowLog > 12)
		params.cParams.windowLog = 12;

	if (params.cParams.chainLog > 14)
		params.cParams.chainLog = 14;
	if (params.cParams.hashLog > 14)
		params.cParams.hashLog = 14;

	return params;
}

static zstd_parameters zstdn_o_params_for_level(int level)
{
	zstd_parameters params = zstd_get_params(clamp(level, zstd_min_clevel(), -1),
						 PAGE_SIZE);

	/* Clamped to single 4KB page window */
	if (params.cParams.windowLog > 12)
		params.cParams.windowLog = 12;

	/* OPlus ultra-compact cache footprint: fits in 32KB L1/L2 cache */
	if (params.cParams.chainLog > 12)
		params.cParams.chainLog = 12;
	if (params.cParams.hashLog > 12)
		params.cParams.hashLog = 12;

	if (params.cParams.minMatch < 4)
		params.cParams.minMatch = 4;

	return params;
}

static void zstdn_release_params(struct zcomp_params *params)
{
}

static int zstdn_setup_params(struct zcomp_params *params)
{
	if (params->level == ZCOMP_PARAM_NO_LEVEL)
		params->level = -1;

	return 0;
}

static int zstdn_comp_init(struct zstdn_ctx *ctx, s32 level)
{
	const zstd_parameters params = ctx->is_oplus ?
		zstdn_o_params_for_level(level) : zstdn_params_for_level(level);
	const zstd_parameters max_params = ctx->is_oplus ?
		zstdn_o_params_for_level(-1) : zstdn_params_for_level(-1);
	const size_t wksp_size = max(zstd_cctx_workspace_bound(&params.cParams),
				     zstd_cctx_workspace_bound(&max_params.cParams));

	ctx->cwksp = vzalloc(wksp_size);
	if (!ctx->cwksp)
		return -ENOMEM;

	ctx->cctx = zstd_init_cctx(ctx->cwksp, wksp_size);
	if (!ctx->cctx) {
		vfree(ctx->cwksp);
		ctx->cwksp = NULL;
		return -EINVAL;
	}

	return 0;
}

static int zstdn_decomp_init(struct zstdn_ctx *ctx)
{
	const size_t wksp_size = zstd_dctx_workspace_bound();

	ctx->dwksp = vzalloc(wksp_size);
	if (!ctx->dwksp)
		return -ENOMEM;

	ctx->dctx = zstd_init_dctx(ctx->dwksp, wksp_size);
	if (!ctx->dctx) {
		vfree(ctx->dwksp);
		ctx->dwksp = NULL;
		return -EINVAL;
	}

	return 0;
}

static void zstdn_comp_exit(struct zstdn_ctx *ctx)
{
	vfree(ctx->cwksp);
	ctx->cwksp = NULL;
	ctx->cctx = NULL;
}

static void zstdn_decomp_exit(struct zstdn_ctx *ctx)
{
	vfree(ctx->dwksp);
	ctx->dwksp = NULL;
	ctx->dctx = NULL;
}

static void zstdn_destroy(struct zcomp_ctx *ctx)
{
	struct zstdn_ctx *zctx = ctx->context;

	if (!zctx)
		return;

	zstdn_comp_exit(zctx);
	zstdn_decomp_exit(zctx);
	kfree(zctx);
}

static int zstdn_create(struct zcomp_params *params, struct zcomp_ctx *ctx)
{
	struct zstdn_ctx *zctx;
	int ret;

	zctx = kzalloc(sizeof(*zctx), GFP_KERNEL);
	if (!zctx)
		return -ENOMEM;

	zctx->is_oplus = false;
	ctx->context = zctx;

	ret = zstdn_comp_init(zctx, params->level);
	if (ret)
		goto error;
	ret = zstdn_decomp_init(zctx);
	if (ret)
		goto error;

	return 0;

error:
	zstdn_destroy(ctx);
	return ret;
}

static int zstdn_o_create(struct zcomp_params *params, struct zcomp_ctx *ctx)
{
	struct zstdn_ctx *zctx;
	int ret;

	zctx = kzalloc(sizeof(*zctx), GFP_KERNEL);
	if (!zctx)
		return -ENOMEM;

	zctx->is_oplus = true;
	ctx->context = zctx;

	ret = zstdn_comp_init(zctx, params->level);
	if (ret)
		goto error;
	ret = zstdn_decomp_init(zctx);
	if (ret)
		goto error;

	return 0;

error:
	zstdn_destroy(ctx);
	return ret;
}

static int zstdn_compress(struct zcomp_params *params, struct zcomp_ctx *ctx,
			  struct zcomp_req *req)
{
	struct zstdn_ctx *zctx = ctx->context;
	const zstd_parameters params_c = zctx->is_oplus ?
		zstdn_o_params_for_level(params->level) :
		zstdn_params_for_level(params->level);
	size_t out_len;

	out_len = zstd_compress_cctx(zctx->cctx, req->dst, req->dst_len,
				     req->src, req->src_len, &params_c);
	if (zstd_is_error(out_len))
		return -EINVAL;
	req->dst_len = out_len;
	return 0;
}

static int zstdn_decompress(struct zcomp_params *params, struct zcomp_ctx *ctx,
			    struct zcomp_req *req)
{
	struct zstdn_ctx *zctx = ctx->context;
	size_t out_len;

	out_len = zstd_decompress_dctx(zctx->dctx, req->dst, req->dst_len,
				       req->src, req->src_len);
	if (zstd_is_error(out_len))
		return -EINVAL;
	return 0;
}

const struct zcomp_ops backend_zstdn = {
	.compress	= zstdn_compress,
	.decompress	= zstdn_decompress,
	.create_ctx	= zstdn_create,
	.destroy_ctx	= zstdn_destroy,
	.setup_params	= zstdn_setup_params,
	.release_params	= zstdn_release_params,
	.name		= "zstdn",
};

const struct zcomp_ops backend_zstdn_o = {
	.compress	= zstdn_compress,
	.decompress	= zstdn_decompress,
	.create_ctx	= zstdn_o_create,
	.destroy_ctx	= zstdn_destroy,
	.setup_params	= zstdn_setup_params,
	.release_params	= zstdn_release_params,
	.name		= "zstdn_o",
};
