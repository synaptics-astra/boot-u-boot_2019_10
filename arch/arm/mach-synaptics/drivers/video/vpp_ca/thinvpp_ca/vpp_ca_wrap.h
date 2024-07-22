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

#ifndef _VPP_CA_WRAP_H_
#define _VPP_CA_WRAP_H_

#include "vpp_ca_wrap.h"
#include "vdec_com.h"
#include "com_type.h"
#include "tee_ca_vpp.h"

#include <common.h>
#include <linux/errno.h>
#include <clk.h>


typedef struct _AVPLL_RES_DESC_
{
    int resID;
    int pixelclk;
    int ppm1ken; //0 for 50/59.94Hz SD & 59.94/29.97/23.98 HD resolutions
}AVPLL_RES_DESC;

int VPP_ISR_Handler(UINT32 msg_id, UINT32 intstat);
int MV_VPP_SetDislayMode(int planeID);
int MV_VPP_SetCPCBOutputResolution(int cpcbID, int resID, int bit_depth);
int MV_VPP_SetHdmiTxControl(int enable);
int MV_VPP_Create(unsigned int base, unsigned int hdmi_addr, unsigned options);
int MV_VPP_Reset(void);
int MV_VPP_Config(void);
int MV_VPP_OpenDispWindow(int planeID, VPP_WIN *win, VPP_WIN_ATTR *attr);
int MV_VPP_SetFormat(INT handle, INT cpcbID, VPP_DISP_OUT_PARAMS *pDispParams);
int MV_DisplayFrame(int planeID, VBUF_INFO *vbufinfo, int src_fmt,INT32 x, INT32 y, INT32 width, INT32 height, int bitdepth);
int MV_VPP_Stop(void);
int MV_VPP_Destroy(void);

HRESULT create_global_desc_array(int src_fmt, int bitdepth,int width, int height);
HRESULT get_vbuf_info(VBUF_INFO **pVBInfo);
void build_frames( VBUF_INFO *vbufinfo, INT32 srcfmt,
        INT32 bit_depth, INT32 x, INT32 y, INT32 width, INT32 height, INT32 progressive, INT32 pattern_type,bool IsPatt);
#endif
