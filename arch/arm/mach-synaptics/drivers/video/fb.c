// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2016~2024 Synaptics Incorporated. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 or
 * later as published by the Free Software Foundation.
 *
 * INFORMATION CONTAINED IN THIS DOCUMENT IS PROVIDED "AS-IS," AND
 * SYNAPTICS EXPRESSLY DISCLAIMS ALL EXPRESS AND IMPLIED WARRANTIES,
 * INCLUDING ANY IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE, AND ANY WARRANTIES OF NON-INFRINGEMENT OF ANY
 * INTELLECTUAL PROPERTY RIGHTS. IN NO EVENT SHALL SYNAPTICS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, PUNITIVE, OR
 * CONSEQUENTIAL DAMAGES ARISING OUT OF OR IN CONNECTION WITH THE USE
 * OF THE INFORMATION CONTAINED IN THIS DOCUMENT, HOWEVER CAUSED AND
 * BASED ON ANY THEORY OF LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * NEGLIGENCE OR OTHER TORTIOUS ACTION, AND EVEN IF SYNAPTICS WAS
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. IF A TRIBUNAL OF
 * COMPETENT JURISDICTION DOES NOT PERMIT THE DISCLAIMER OF DIRECT
 * DAMAGES OR ANY OTHER DAMAGES, SYNAPTICS' TOTAL CUMULATIVE LIABILITY
 * TO ANY PARTY SHALL NOT EXCEED ONE HUNDRED U.S. DOLLARS.
 */
#include <common.h>
#include <dm.h>
#include <fdtdec.h>
#include <libfdt.h>
#include <video.h>
#ifdef CONFIG_SYNA_TA_LOGO
#include "syna_display_api.h"
#include "vpp_api.h"
#include "vpp_cfg.h"
#include "vdec_com.h"
#endif
#include <iomux.h>
#include "asm-generic/gpio.h"
#include <string.h>

DECLARE_GLOBAL_DATA_PTR;

struct berlin_fb_priv {
	u_char bpix;
	int display_mode;
	int resid;
	int channel_id;
};

static int berlin_fb_init(struct berlin_fb_priv *priv)
{
	int ret;

	gd->flags &= ~GD_FLG_DEVINIT;
	ret = MV_VPP_Init(priv->display_mode, priv->resid);
	if (ret != 0) {
		debug("MV_VPP_Init failed\n");
		return -ENODEV;
	}
	gd->flags |= GD_FLG_DEVINIT;

	return 0;
}

static int berlin_fb_flush(struct udevice *dev)
{
	struct video_priv *uc_priv = dev_get_uclass_priv(dev);
	struct berlin_fb_priv *priv = dev_get_priv(dev);
	unsigned char *buffer = uc_priv->fb;
	UINT32 bytes_per_pixel;

	memset(buffer, 0x00, uc_priv->xsize * uc_priv->ysize * 4);
	bytes_per_pixel = priv->bpix == VIDEO_BPP32 ? 4 : 2;
	MV_VPP_Display_Frame((void**)&buffer, uc_priv->xsize, uc_priv->ysize,
			     bytes_per_pixel * uc_priv->xsize);
	MV_VPP_Enable_IRQ();
	return 0;
}

static int berlin_fb_ofdata_to_platdata(struct udevice *dev)
{
	struct berlin_fb_priv *priv = dev_get_priv(dev);
	unsigned int node = dev_of_offset(dev);
	const void *blob = gd->fdt_blob;

	priv->display_mode = fdtdec_get_int(blob, node, "display_mode", 0);
	priv->resid = fdtdec_get_int(blob, node, "resid", 13);
	priv->bpix = fdtdec_get_int(blob, node, "bpix", VIDEO_BPP32);

	// channel_id = 1 => VCLK0
	// channel_id = 2 => DPICLK
	priv->channel_id = 1;

	return 0;
}

static int berlin_fb_probe(struct udevice *dev)
{
	struct video_priv *uc_priv = dev_get_uclass_priv(dev);
	struct berlin_fb_priv *priv = dev_get_priv(dev);
	RESOLUTION_INFO resinfo;

	resinfo = m_resinfo_table[priv->resid];
	uc_priv->xsize = resinfo.active_width;
	uc_priv->ysize = resinfo.active_height;
	uc_priv->bpix = priv->bpix;
	uc_priv->colour_format = VIDEO_COLOUR_FORMAT_ABGR;

	/* Enable flushing after LCD writes if requested */
	video_set_flush_dcache(dev, true);

	if (berlin_fb_init(priv))
		return -ENODEV;

	return 0;
}

static int berlin_fb_bind(struct udevice *dev)
{
	struct video_uc_platdata *plat = dev_get_uclass_platdata(dev);

	/* This is the maximum panel size we expect to see */
	plat->size = 1920 * 1080 * 4;

	return 0;
}

static int berlin_fb_remove(struct udevice *dev)
{
	MV_VPP_Deinit();
	return 0;
}

static const struct video_ops berlin_fb_ops = {
	.flush = berlin_fb_flush,
};

static const struct udevice_id berlin_fb_ids[] = {
	{ .compatible = "syna,vpp-fb" },
	{ }
};

U_BOOT_DRIVER(berlin_fb) = {
	.name	= "berlin_fb",
	.id	= UCLASS_VIDEO,
	.of_match = berlin_fb_ids,
	.ops	= &berlin_fb_ops,
	.bind	= berlin_fb_bind,
	.probe	= berlin_fb_probe,
	.remove	= berlin_fb_remove,
	.ofdata_to_platdata	= berlin_fb_ofdata_to_platdata,
	.priv_auto_alloc_size	= sizeof(struct berlin_fb_priv),
};

static int do_vidconsole(cmd_tbl_t *cmdtp, int flag, int argc,
			 char *const argv[])
{
	if (argc == 1)
		iomux_doenv(stdout, "uart@d000,vidconsole");
	else
		iomux_doenv(stdout, argv[1]);

	return 0;
}

U_BOOT_CMD(
	vidconsole, 2,	1,	do_vidconsole,
	"print string on video framebuffer",
	"    <string>"
);

static int do_show_logo(cmd_tbl_t *cmdtp, int flag, int argc,
			char *const argv[])
{
	struct video_priv *uc_priv;
	struct udevice *dev;
	VBUF_INFO *pVppBuf;
	int ret;

	if (uclass_first_device_err(UCLASS_VIDEO, &dev)) {
		debug("Video device not found\n");
		return -ENODEV;
	}

	uc_priv = dev_get_uclass_priv(dev);

	MV_VPP_Deinit();

	//Push NULL frame to GFX plane
	MV_VPP_Display_Frame(&uc_priv->fb, uc_priv->xsize, 0, 0);

	pVppBuf = (VBUF_INFO*)malloc(PAGE_SIZE * 2);
	/* Optee TA requirement, align pVppBuf memory to 4K bytes */
	pVppBuf = (VBUF_INFO*)(((uint32_t)pVppBuf + (PAGE_SIZE - 1)) & ~(PAGE_SIZE - 1));
	if (!pVppBuf) {
		return -ENOMEM;
	}
	memset(pVppBuf, 0, sizeof(VBUF_INFO));

	ret = syna_load_logo_info(uc_priv->xsize, uc_priv->ysize, pVppBuf);
	if (ret != 0) {
		debug("Reading image from EMMC failed\n");
		return ret;
	}

	flush_dcache_range((uintptr_t)pVppBuf,
			   (uintptr_t)(((char *)pVppBuf) + sizeof(VBUF_INFO)));

	ret = MV_VPP_pushframe(pVppBuf, PLANE_MAIN);
	if (ret != 0) {
		debug("Frame push failed\n");
		return ret;
	}

	MV_VPP_Enable_IRQ();

	MV_DISP_DestroyDisplay();

	return 0;
}

U_BOOT_CMD(
	show_logo, 2,	1,	do_show_logo,
	"show logo display port",
	""
);
