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

#include "syna_display_api.h"
#include "OSAL_api.h"
#include "common.h"
#include "tee_ca_vpp.h"
#include "vpp_ca_wrap.h"
#include "soc.h"
#include "com_type.h"
#include "vpp_api.h"
#include "vpp_cmd.h"
#include "vpp_cfg.h"

#define WAIT_LOOP_COUNT 10

#define MP_BERLIN_INTR_ID(id)   (id + 32)

#if defined IRQ_dHubIntrAvio0
#define IRQ_DHUB_INTR_AVIO_0 IRQ_dHubIntrAvio0
#elif defined(IRQ_dHubIntrAvio0_0)
#define IRQ_DHUB_INTR_AVIO_0 IRQ_dHubIntrAvio0_0
#else
#endif

static int g_pushframe_done = 0;
static int frm_count = 0;
static int total_frm_count = 0;
static VPP_WIN_ATTR showlogo_attr = {0x00801080, 0xFFF, 1};
static volatile int loop_isr_count = 0;

VOID VPP_ISR_Handler_irq(VOID *param)
{
	MV_DISP_VPP_ISR();

	total_frm_count++;
	if(g_pushframe_done) {
		frm_count++;
		g_pushframe_done = 0;
	}
}

void MV_DISP_VPP_ISR(void)
{
	int instat = 0;

	loop_isr_count++;
	VPP_ISR_Handler(VPP_CC_MSG_TYPE_VPP, instat);
}

void MV_VPP_Enable_IRQ(void)
{
	irq_install_handler(MP_BERLIN_INTR_ID(IRQ_DHUB_INTR_AVIO_0),
			    VPP_ISR_Handler_irq, NULL);
}

VOID MV_VPP_Deinit(VOID)
{
	irq_free_handler(MP_BERLIN_INTR_ID(IRQ_DHUB_INTR_AVIO_0));
}

int DISP_SetFormat(int resid, int cpcbId, int bitdepth)
{
	VPP_DISP_OUT_PARAMS dispParams;

	dispParams.uiBitDepth = bitdepth;
	dispParams.uiColorFmt = OUTPUT_COLOR_FMT_RGB888;
	dispParams.iPixelRepeat = 1;

	if (cpcbId == CPCB_1) {
		dispParams.uiDispId         = VPP_DISP_PARAM_PRIMARY_DISPID;
		dispParams.uiDisplayMode    = VPP_PRIMARY_DISP_MODE;
		dispParams.uiResId          = resid;
	}

	return  MV_VPP_SetFormat(0, cpcbId, &dispParams);
}

int MV_DISP_InitDisplay(int resid, int hdmi_bitdepth)
{
	VPP_INIT_PARM vpp_init_parm;
	int ret;

	ret = MV_VPPOBJ_Init(&vpp_init_parm);
	if (ret != MV_VPP_OK) {
		return MV_DISP_E_CREATE;
	}

	ret = MV_VPP_Create(0,0, 1);
	if (ret != MV_VPP_OK) {
		return MV_DISP_E_CREATE;
	}

	ret = MV_VPP_Reset();
	if (ret != MV_VPP_OK) {
		return MV_DISP_E_CREATE;
	}

	ret = MV_VPP_Config();
	if (ret != MV_VPP_OK) {
		return MV_DISP_E_CREATE;
	}

	ret = DISP_SetFormat(resid, CPCB_1, hdmi_bitdepth);
	if (ret != MV_VPP_OK) {
		return MV_DISP_E_CREATE;
	}

	ret = MV_VPP_SetHdmiTxControl(1);
	if (ret != MV_VPP_OK) {
		return MV_DISP_E_CREATE;
	}

	return  ret;
}

int MV_VPP_pushframe(VBUF_INFO *pVppBuf, INT planeID)
{
	VPP_WIN showlogo_win;
	unsigned int size;
	int ret;

	MV_VPPOBJ_SetPlaneMute(0, planeID, 0);

	pVppBuf->m_active_left = 0;
	pVppBuf->m_active_top = 0;

	size = pVppBuf->m_buf_stride * pVppBuf->m_active_height;
	showlogo_win.x = 0;
	showlogo_win.y = 0;
	showlogo_win.width  = pVppBuf->m_active_width;
	showlogo_win.height = pVppBuf->m_active_height;

	MV_VPP_OpenDispWindow(planeID, &showlogo_win, &showlogo_attr);

	MV_VPPOBJ_SetRefWindow(0, planeID, &showlogo_win);

	flush_dcache_range((uintptr_t)pVppBuf->m_pbuf_start,
			(uintptr_t)(((char *)pVppBuf->m_pbuf_start) + size));

	ret = MV_DisplayFrame(planeID, pVppBuf, pVppBuf->m_srcfmt,
			      pVppBuf->m_active_left, pVppBuf->m_active_top,
			      pVppBuf->m_active_width, pVppBuf->m_active_height,
			      INPUT_BIT_DEPTH_8BIT);
	if (ret != 0) {
		debug("Diaplay frame failed\n");
	}

	return ret;
}

int MV_DISP_ConfigDisplay( int win_width, int win_height)
{
	VPP_WIN showlogo_win;
	int ret = 0;

	showlogo_win.x = 0;
	showlogo_win.y = 0;
	showlogo_win.width  = win_width;
	showlogo_win.height = win_height;

	ret = MV_VPP_OpenDispWindow(PLANE_GFX1, &showlogo_win, &showlogo_attr);
	if(ret != MV_VPP_OK)
		return MV_DISP_E_WIN;

	MV_VPPOBJ_SetRefWindow(0, PLANE_GFX1, &showlogo_win);

	MV_VPP_SetDislayMode(PLANE_GFX1);

	ret = create_global_desc_array(SRCFMT_XRGB32, INPUT_BIT_DEPTH_8BIT,
				       win_width, win_height);
	if(ret != MV_VPP_OK)
		return MV_DISP_E_WIN;

	return MV_DISP_SUCESS;
}

void MV_DISP_Display_Frame(void *buf,int width,int height, int stride)
{
	VBUF_INFO *vbuf;
	unsigned size;

	get_vbuf_info(&vbuf);

	vbuf->m_pbuf_start   = (ARCH_PTR_TYPE)buf;
	vbuf->m_disp_offset  = 0;
	vbuf->m_active_left  = 0;
	vbuf->m_active_top   = 0;
	vbuf->m_buf_stride = stride;
	vbuf->m_active_width = width;
	vbuf->m_active_height = height;
	vbuf->m_srcfmt = SRCFMT_XRGB32;
	size = vbuf->m_buf_stride * vbuf->m_active_height;
	flush_dcache_range((uintptr_t)buf, (uintptr_t)(((char *)buf) + size));

	MV_VPP_pushframe(vbuf, PLANE_GFX1);
}

void MV_DISP_MuteDisplay(int mute)
{
    MV_VPPOBJ_SetPlaneMute(0, PLANE_GFX1, mute);
    MV_VPPOBJ_SetPlaneMute(0, PLANE_MAIN, mute);
}

void MV_DISP_StopDisplay(void)
{
	loop_isr_count = 0;

	while(loop_isr_count < WAIT_LOOP_COUNT);

	MV_DISP_MuteDisplay(1);
}

void MV_DISP_DestroyDisplay(void)
{
	MV_DISP_StopDisplay();

	MV_VPP_Deinit();

	MV_VPP_Destroy();
}

VOID MV_VPP_Display_Frame(void **pBuf,int width,int height, int stride)
{
	MV_DISP_Display_Frame(*pBuf, width, height, stride);
	g_pushframe_done++;
}

INT32 MV_VPP_Init(int display_mode, int resid)
{
	int display_primary_HDMI_BitDepth = 2;

	RESOLUTION_INFO resinfo = m_resinfo_table[resid];

	MV_DISP_InitDisplay(resid, display_primary_HDMI_BitDepth);

	MV_DISP_ConfigDisplay(resinfo.active_width, resinfo.active_height);

	return 0;
}
