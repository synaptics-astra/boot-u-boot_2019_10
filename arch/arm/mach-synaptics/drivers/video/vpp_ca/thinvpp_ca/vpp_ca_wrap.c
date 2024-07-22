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

#include "common.h"
#include "vpp_api.h"
#include "vpp_ca_wrap.h"
#include "vbuf.h"
#include "vdec_com.h"
#include "avpll.h"
#include "tee_ca_vpp.h"

typedef struct __SetClockFreq_Data_ {
	int pllsrc;
	int isInterlaced;
	int refresh_rate;
	int h_active;
	int v_active;
	int h_total;
	int v_total;
} SetClockFreq_Data;

int MV_VPP_Reset(void)
{
    MV_VPPOBJ_Reset(0);
    return 0;
}

int VPP_ISR_Handler(UINT32 msg_id, UINT32 intstat)
{
    VppIsrHandler(msg_id, intstat);
    return 0;
}

int MV_VPP_SetDislayMode(int planeID)
{
    return MV_VPPOBJ_SetDisplayMode(0, planeID, DISP_FRAME);
}

int MV_VPP_SetHdmiTxControl(int enable)
{
    return MV_VPPOBJ_SetHdmiTxControl(0, enable);
}

int MV_VPP_Create(unsigned int base, unsigned int hdmi_addr, unsigned options)
{
    MV_VPPOBJ_Create(0,0);//inputs are unused.
    return 0;
}

int MV_VPP_Config(void)
{
    MV_VPPOBJ_Config(0, NULL, NULL, NULL, NULL);
    return 0;
}

int MV_VPP_OpenDispWindow(int planeID, VPP_WIN *win, VPP_WIN_ATTR *attr)
{
    MV_VPPOBJ_OpenDispWindow(0, planeID, win, attr);
    return 0;
}

static void AVPLL_SetClockFreq_Pack(int *p_packed_data, SetClockFreq_Data *p_data) {
	p_packed_data[0] = p_data->pllsrc;
	p_packed_data[1] = p_data->isInterlaced << 8 | p_data->refresh_rate;
	p_packed_data[2] = p_data->h_active << 16 | p_data->v_active;
	p_packed_data[3] = p_data->h_total << 16 | p_data->v_total;
}

int MV_VPP_SetFormat(INT handle, INT cpcbID, VPP_DISP_OUT_PARAMS *pDispParams)
{
	SetClockFreq_Data clock_data;
	RESOLUTION_INFO* resinfo;
	int packed_data[4];
	UINT32  resID;

	resID = pDispParams->uiResId;
	if (pDispParams->uiDispId == VOUT_DSI)
		resinfo = &m_resinfo_table[RES_DSI_CUSTOM];
	else
		resinfo = &m_resinfo_table[resID];

	clock_data.pllsrc = 0;
	clock_data.isInterlaced = resinfo->scan;
	clock_data.refresh_rate = resinfo->frame_rate;
	clock_data.h_active = resinfo->active_width;
	clock_data.v_active = resinfo->active_height;
	clock_data.h_total = resinfo->width;
	clock_data.v_total = resinfo->height;
	AVPLL_SetClockFreq_Pack(&packed_data[0], &clock_data);

	if (cpcbID == CPCB_1)
		AVPLL_SetClockFreq(0, packed_data[1], packed_data[2], packed_data[3]);
#ifdef CONFIG_PANEL_FASTLOGO
	if (pDispParams->uiDispId == VOUT_DSI)
		AVPLL_SetClockFreq(1, packed_data[1], packed_data[2], packed_data[3]);
#endif

	return MV_VPPOBJ_SetFormat(0, cpcbID, pDispParams);
}

int MV_DisplayFrame(int planeID, VBUF_INFO *vbufinfo, int src_fmt, INT32 x,
		INT32 y, INT32 width, INT32 height, int bitdepth)
{
	MV_VPP_SetDislayMode(planeID);
	build_frames(vbufinfo, src_fmt, bitdepth,  x,  y,  width,  height,  1, 0,0);

	return MV_VPPOBJ_DisplayFrame(0, planeID,vbufinfo);
}

int MV_VPP_Stop(void)
{
	MV_VPPOBJ_Stop(0);
	return 0;
}

int MV_VPP_Destroy(void)
{
	MV_VPPOBJ_Destroy(0);
	return 0;
}
