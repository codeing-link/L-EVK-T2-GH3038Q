/**
 ****************************************************************************************
 *
 * @file    gh_reg_lists.c
 * @author  GOODIX GH Driver Team
 * @brief   Source file containing project reg lists.
 *
 ****************************************************************************************
 */
#include <stdint.h>
#include "gh_public_api.h"
#include "gh_reg_lists.h"

/**
 * @brief default registers map
 */
const gh_config_reg_t g_reg_list0[] =
{
#ifdef CONFIG_L_EVK_T2_GH3038Q
{0x0016,0x001f},// FASTEST_SAMPLE_RATE_DIVIDER:31,
{0x0020,0x2919},// FIFO_WATER_LINE:25, RG_FIFO_READ_INT_TIMER:0.4s,
{0x0080,0x01b1},// RG_VCM_PULSEMODE:1,
{0x0380,0x3210},// RG_SLOT_INDEX0:0 : ppg_cfg_0, RG_SLOT_INDEX1:1 : ppg_cfg_1, RG_SLOT_INDEX2:2 : ppg_cfg_2, RG_SLOT_INDEX3:3 : ppg_cfg_3,
{0x0382,0xff54},// RG_SLOT_INDEX4:4 : ppg_cfg_4, RG_SLOT_INDEX5:5 : ppg_cfg_5, RG_SLOT_INDEX6:15: close, RG_SLOT_INDEX7:15: close,
{0x038a,0x0271},// cfg0 SAMPLE_RATE_DIVIDER:39, cfg0 FIFO_CTRL:0, cfg0 RX_EN:1,
{0x038c,0x0271},// cfg1 SAMPLE_RATE_DIVIDER:39, cfg1 FIFO_CTRL:0, cfg1 RX_EN:1,
{0x038e,0x0271},// cfg2 SAMPLE_RATE_DIVIDER:39, cfg2 FIFO_CTRL:0, cfg2 RX_EN:1,
{0x0390,0x0271},// cfg3 SAMPLE_RATE_DIVIDER:39, cfg3 FIFO_CTRL:0, cfg3 RX_EN:1,
{0x0392,0x0271},// cfg4 SAMPLE_RATE_DIVIDER:39, cfg4 FIFO_CTRL:0, cfg4 RX_EN:1,
{0x0394,0x0c71},// cfg5 SAMPLE_RATE_DIVIDER:199, cfg5 FIFO_CTRL:0, cfg5 RX_EN:1,
{0x039a,0x0003},// cfg0 RX0_PD_SEL:0:PD01:PD1, cfg0 cfg0 RX1_PD_SEL:,
{0x039c,0x0012},// cfg1 RX0_PD_SEL:1:PD1, cfg1 cfg1 RX1_PD_SEL:0:PD0,
{0x039e,0x0012},// cfg2 RX0_PD_SEL:1:PD1, cfg2 cfg2 RX1_PD_SEL:0:PD0,
{0x03a0,0x0003},// cfg3 RX0_PD_SEL:0:PD01:PD1, cfg3 cfg3 RX1_PD_SEL:,
{0x03a2,0x0003},// cfg4 RX0_PD_SEL:0:PD01:PD1, cfg4 cfg4 RX1_PD_SEL:,
{0x03a4,0x0003},// cfg5 RX0_PD_SEL:0:PD01:PD1, cfg5 cfg5 RX1_PD_SEL:,
{0x03aa,0x2263},// cfg0 RX0_TIA:50k, cfg0 RX1_TIA:50k, cfg0 BG CANCEL ENABLE:1, cfg0 BG_LV0_POW_ENABLE:0, cfg0 DC CANCEL ENABLE:0, cfg0 ADC_INT:39.4us,
{0x03ac,0x0064},// cfg1 RX0_TIA:10k, cfg1 RX1_TIA:10k, cfg1 BG CANCEL ENABLE:1, cfg1 BG_LV0_POW_ENABLE:0, cfg1 DC CANCEL ENABLE:0, cfg1 ADC_INT:59.1us,
{0x03ae,0x0064},// cfg2 RX0_TIA:10k, cfg2 RX1_TIA:10k, cfg2 BG CANCEL ENABLE:1, cfg2 BG_LV0_POW_ENABLE:0, cfg2 DC CANCEL ENABLE:0, cfg2 ADC_INT:59.1us,
{0x03b0,0x0160},// cfg3 RX0_TIA:25k, cfg3 RX1_TIA:10k, cfg3 BG CANCEL ENABLE:1, cfg3 BG_LV0_POW_ENABLE:0, cfg3 DC CANCEL ENABLE:0, cfg3 ADC_INT:9.85us,
{0x03b2,0x0120},// cfg4 BG_LEVEL:0 level, cfg4 RX0_TIA:25k, cfg4 RX1_TIA:10k, cfg4 BG CANCEL ENABLE:1, cfg4 BG_LV0_POW_ENABLE:0, cfg4 DC CANCEL ENABLE:0, cfg4 ADC_INT:9.85us,
{0x03b4,0x0160},// cfg5 RX0_TIA:25k, cfg5 RX1_TIA:10k, cfg5 BG CANCEL ENABLE:1, cfg5 BG_LV0_POW_ENABLE:0, cfg5 DC CANCEL ENABLE:0, cfg5 ADC_INT:9.85us,
{0x03da,0x5400},// cfg0 *LED_SELECT:LED_0|LED_1|LED_6|LED_7,
{0x03dc,0x5a00},// cfg1 *LED_SELECT:LED_2|LED_3,
{0x03de,0x5f00},// cfg2 *LED_SELECT:LED_4|LED_5,
{0x03e0,0x5f00},// cfg3 *LED_SELECT:LED_4|LED_5,
{0x03e2,0x4000},// cfg4 *LED_SELECT:,
{0x03e4,0x5f00},// cfg5 *LED_SELECT:LED_4|LED_5,
{0x03ea,0x0a0a},// cfg0 DRV0_CURRENT(mA):6.27451, cfg0 DRV1_CURRENT(mA):6.27451,
{0x03ec,0x2020},// cfg1 DRV0_CURRENT(mA):20.0784, cfg1 DRV1_CURRENT(mA):20.0784,
{0x03ee,0x2020},// cfg2 DRV0_CURRENT(mA):20.0784, cfg2 DRV1_CURRENT(mA):20.0784,
{0x03f0,0x0b0b},// cfg3 DRV0_CURRENT(mA):6.90196, cfg3 DRV1_CURRENT(mA):6.90196,
{0x03f4,0x0b0b},// cfg5 DRV0_CURRENT(mA):6.90196, cfg5 DRV1_CURRENT(mA):6.90196,
{0x0484,0x0001},// RG_ADC_XP_SL:0:3.25MHz,
{0x0488,0x022f},// LED_DRV0_FS:160mA, LED_DRV1_FS:160mA,
{0x0500,0x000b},// FIFO_UP_OVERFLOW_EN:1, FIFO_DOWN_OVERLOWE_EN:0, FIFO_WATERLINE_EN:1, TIMER_INTERRUPT_EN:0, USER_INTERRUPT_EN:0, FRAME_DONE_EN:0, SAMPLE_RATE_ERROR_EN:0, CAP_CANCEL_DONE_EN:0, LDO_OC_EN:0, FRAME_SYNC_OUT_SAMPLE_RATE_ERR_EN:0,
{0x0512,0x003f},// INT_COLD_TIME:63,
{0x0680,0x0328},// RG_SPIS_CKGT_EN:1, RG_I2CS_CKGT_EN:1, RG_I2C_TIMEOUT_EN:0,
{0x1000,0x0002},// work mode:2,
{0x1006,0x2cf0},// timestamp low 16 bit  2026-03-12 11:03:12,
{0x1008,0x69b2},// timestamp high 16 bit,
{0x1120,0x03e8},// *FIFO INTERVAL:1000,
{0x1144,0x0001},// *GSENSOR_CTRL:1: Enable,
{0x1282,0x0019},// *FS:25,
{0x1284,0x0019},// *FS:25,
{0x128c,0x0019},// *FS:25,
{0x1292,0x0019},// *FS:25,
{0x1300,0x001a},// ppg cfg0 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1310,0x0080},// ppg cfg0 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1350,0x0004},// ppg cfg1 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1360,0x0080},// ppg cfg1 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x13a0,0x0004},// ppg cfg2 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x13b0,0x0080},// ppg cfg2 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x13f0,0x0010},// ppg cfg3 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1400,0x0080},// ppg cfg3 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1440,0x0010},// ppg cfg4 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1450,0x0080},// ppg cfg4 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1490,0x0001},// ppg cfg5 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x14a0,0x0080},// ppg cfg5 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x3400,0x0007},// cfg0 *AGC enable, cfg1 *AGC enable, cfg2 *AGC enable, cfg3 *AGC disable, cfg4 *AGC disable, cfg5 *AGC disable,
{0x3406,0x0002},// cfg1 *AGC SPO2 RED, cfg2 *AGC SPO2 disable, cfg3 *AGC SPO2 disable, cfg4 *AGC SPO2 disable, cfg5 *AGC SPO2 disable,
{0x340a,0x0004},// cfg2 *AGC SPO2 IR, cfg3 *AGC SPO2 disable, cfg4 *AGC SPO2 disable, cfg5 *AGC SPO2 disable,
{0x341e,0x0030},// cfg0 *AGC_DRV:drv0|drv1,
{0x3420,0x0030},// cfg1 *AGC_DRV:drv0|drv1,
{0x3422,0x0030},// cfg2 *AGC_DRV:drv0|drv1,
{0x345c,0x0596},// cfg0 *AGC_DRV_UP_LIMIT:150, cfg0 *AGC_DRV_DOWN_LIMIT:5,
{0x345e,0x0596},// cfg1 *AGC_DRV_UP_LIMIT:150, cfg1 *AGC_DRV_DOWN_LIMIT:5,
{0x3460,0x0596},// cfg2 *AGC_DRV_UP_LIMIT:150, cfg2 *AGC_DRV_DOWN_LIMIT:5,
{0x3600,0x00C3},// cfg0 *LED_SELECT:LED_0|LED_1|LED_6|LED_7,
{0x3602,0x000c},// cfg1 *LED_SELECT:LED_2|LED_3,
{0x3604,0x0030},// cfg2 *LED_SELECT:LED_4|LED_5,
{0x3606,0x0030},// cfg3 *LED_SELECT:LED_4|LED_5,
{0x360a,0x0030},// cfg5 *LED_SELECT:LED_4|LED_5,
{0x75c0,0x0001},// *ALGO_CHNL_NUM:1,
{0x75c4,0xff00},// *ALGO_GREEN_CHNL0:0, *ALGO_GREEN_CHNL1:255,
{0x78c0,0x0001},// *ALGO_CHNL_NUM:1,
{0x78c4,0xff00},// *ALGO_GREEN_CHNL0:0, *ALGO_GREEN_CHNL1:255,
{0x84c0,0x0001},// *ALGO_CHNL_NUM:1,
{0x84cc,0xff01},// *ALGO_IR_CHNL0:1, *ALGO_IR_CHNL1:255,
{0x84d4,0xff00},// *ALGO_RED_CHNL0:0, *ALGO_RED_CHNL1:255,
{0x8dc0,0x0001},// *ALGO_CHNL_NUM:1,
{0x8dc4,0xff00},// *ALGO_GREEN_CHNL0:0, *ALGO_GREEN_CHNL1:255,
{0x8dcc,0xff01},// *ALGO_IR_CHNL0:1, *ALGO_IR_CHNL1:255,
{0x8dd4,0xff02},// *ALGO_RED_CHNL0:2, *ALGO_RED_CHNL1:255,
{0xffff,0x0001},// virtual reg,
#else
{0x0016,0x001f},// FASTEST_SAMPLE_RATE_DIVIDER:31,
{0x0020,0x2919},// FIFO_WATER_LINE:25, RG_FIFO_READ_INT_TIMER:0.4s,
{0x0080,0x01b1},// RG_VCM_PULSEMODE:1,
{0x0380,0x3210},// RG_SLOT_INDEX0:0 : ppg_cfg_0, RG_SLOT_INDEX1:1 : ppg_cfg_1, RG_SLOT_INDEX2:2 : ppg_cfg_2, RG_SLOT_INDEX3:3 : ppg_cfg_3,
{0x0382,0xff54},// RG_SLOT_INDEX4:4 : ppg_cfg_4, RG_SLOT_INDEX5:5 : ppg_cfg_5, RG_SLOT_INDEX6:15: close, RG_SLOT_INDEX7:15: close,
{0x038a,0x0273},// cfg0 SAMPLE_RATE_DIVIDER:39, cfg0 FIFO_CTRL:0, cfg0 RX_EN:1,
{0x038c,0x0271},// cfg1 SAMPLE_RATE_DIVIDER:39, cfg1 FIFO_CTRL:0, cfg1 RX_EN:1,
{0x038e,0x0271},// cfg2 SAMPLE_RATE_DIVIDER:39, cfg2 FIFO_CTRL:0, cfg2 RX_EN:1,
{0x0390,0x0271},// cfg3 SAMPLE_RATE_DIVIDER:39, cfg3 FIFO_CTRL:0, cfg3 RX_EN:1,
{0x0392,0x0271},// cfg4 SAMPLE_RATE_DIVIDER:39, cfg4 FIFO_CTRL:0, cfg4 RX_EN:1,
{0x0394,0x0c71},// cfg5 SAMPLE_RATE_DIVIDER:199, cfg5 FIFO_CTRL:0, cfg5 RX_EN:1,
{0x03aa,0x3373},// cfg0 BG CANCEL ENABLE:1, cfg0 BG_LV0_POW_ENABLE:0, cfg0 DC CANCEL ENABLE:1, cfg0 ADC_INT:39.4us,
{0x03ac,0x0074},// cfg1 RX0_TIA:10k, cfg1 RX1_TIA:10k, cfg1 BG CANCEL ENABLE:1, cfg1 BG_LV0_POW_ENABLE:0, cfg1 DC CANCEL ENABLE:1, cfg1 ADC_INT:59.1us,
{0x03ae,0x0064},// cfg2 RX0_TIA:10k, cfg2 RX1_TIA:10k, cfg2 BG CANCEL ENABLE:1, cfg2 BG_LV0_POW_ENABLE:0, cfg2 DC CANCEL ENABLE:0, cfg2 ADC_INT:59.1us,
{0x03b0,0x0160},// cfg3 RX0_TIA:25k, cfg3 RX1_TIA:10k, cfg3 BG CANCEL ENABLE:1, cfg3 BG_LV0_POW_ENABLE:0, cfg3 DC CANCEL ENABLE:0, cfg3 ADC_INT:9.85us,
{0x03b2,0x0120},// cfg4 BG_LEVEL:0 level, cfg4 RX0_TIA:25k, cfg4 RX1_TIA:10k, cfg4 BG CANCEL ENABLE:1, cfg4 BG_LV0_POW_ENABLE:0, cfg4 DC CANCEL ENABLE:0, cfg4 ADC_INT:9.85us,
{0x03b4,0x0160},// cfg5 RX0_TIA:25k, cfg5 RX1_TIA:10k, cfg5 BG CANCEL ENABLE:1, cfg5 BG_LV0_POW_ENABLE:0, cfg5 DC CANCEL ENABLE:0, cfg5 ADC_INT:9.85us,
{0x03da,0x7520},// cfg0 SLOT_POST_DELAY:rg_t3_set1, cfg0 *LED_SELECT:LED_0|LED_1,
{0x03dc,0x5220},// cfg1 SLOT_POST_DELAY:rg_t3_set1, cfg1 *LED_SELECT:LED_2,
{0x03de,0x5020},// cfg2 SLOT_POST_DELAY:rg_t3_set1, cfg2 *LED_SELECT:LED_4,
{0x03e0,0x5000},// cfg3 *LED_SELECT:LED_4,
{0x03e2,0x4000},// cfg4 *LED_SELECT:,
{0x03e4,0x5000},// cfg5 *LED_SELECT:LED_4,
{0x03ea,0x0a0a},// cfg0 DRV0_CURRENT(mA):6.27451, cfg0 DRV1_CURRENT(mA):6.27451,
{0x03ec,0x000a},// cfg1 DRV0_CURRENT(mA):6.27451, cfg1 DRV1_CURRENT(mA):0,
{0x03ee,0x000a},// cfg2 DRV0_CURRENT(mA):6.27451, cfg2 DRV1_CURRENT(mA):0,
{0x03f0,0x0010},// cfg3 DRV0_CURRENT(mA):10.0392, cfg3 DRV1_CURRENT(mA):0,
{0x03f4,0x0010},// cfg5 DRV0_CURRENT(mA):10.0392, cfg5 DRV1_CURRENT(mA):0,
{0x03fa,0x0781},// cfg0 DRE ENABLE:1, cfg0 DRE_FIFO_OUTPUT_EN:0, cfg0 DRE_SCALE:2x, cfg0 DRE_CANCEL_CODE:15,
{0x03fc,0x0781},// cfg1 DRE ENABLE:1, cfg1 DRE_FIFO_OUTPUT_EN:0, cfg1 DRE_SCALE:2x, cfg1 DRE_CANCEL_CODE:15,
{0x03fe,0x0781},// cfg2 DRE ENABLE:1, cfg2 DRE_FIFO_OUTPUT_EN:0, cfg2 DRE_SCALE:2x, cfg2 DRE_CANCEL_CODE:15,
{0x0484,0x0001},// RG_ADC_XP_SL:0:3.25MHz,
{0x0488,0x022f},// LED_DRV0_FS:160mA, LED_DRV1_FS:160mA,
{0x0500,0x000b},// FIFO_UP_OVERFLOW_EN:1, FIFO_DOWN_OVERLOWE_EN:0, FIFO_WATERLINE_EN:1, TIMER_INTERRUPT_EN:0, USER_INTERRUPT_EN:0, FRAME_DONE_EN:0, SAMPLE_RATE_ERROR_EN:0, CAP_CANCEL_DONE_EN:0, LDO_OC_EN:0, FRAME_SYNC_OUT_SAMPLE_RATE_ERR_EN:0,
{0x0680,0x0328},// RG_SPIS_CKGT_EN:1, RG_I2CS_CKGT_EN:1, RG_I2C_TIMEOUT_EN:0,
{0x1000,0x0002},// work mode:2,
{0x1006,0xbea3},// timestamp low 16 bit  2026-01-28 15:45:39,
{0x1008,0x6979},// timestamp high 16 bit,
{0x1282,0x0019},// *FS:25,
{0x1284,0x0019},// *FS:25,
{0x128c,0x0019},// *FS:25,
{0x1292,0x0019},// *FS:25,
{0x1300,0x001a},// ppg cfg0 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1304,0x000a},// ppg cfg0 rx1 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1310,0x0080},// ppg cfg0 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1312,0x0080},// ppg cfg0 rx1 data type, bit0~bit7:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1350,0x0004},// ppg cfg1 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1360,0x0080},// ppg cfg1 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x13a0,0x0004},// ppg cfg2 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x13b0,0x0080},// ppg cfg2 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x13f0,0x0010},// ppg cfg3 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1400,0x0080},// ppg cfg3 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1440,0x0010},// ppg cfg4 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x1450,0x0080},// ppg cfg4 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x1490,0x0001},// ppg cfg5 rx0 assign low 16bit, bit0~bit8:adt,hr,spo2,nrv,gnadr,irnadt,test1,test2,evk,
{0x14a0,0x0080},// ppg cfg5 rx0 data type, bit0~bit8:para,bg0,mix0,bg1,mix1,bg2,dre,raw,dredc,
{0x3400,0x0007},// cfg0 *AGC enable, cfg1 *AGC enable, cfg2 *AGC enable, cfg3 *AGC disable, cfg4 *AGC disable, cfg5 *AGC disable,
{0x3406,0x0002},// cfg1 *AGC SPO2 RED, cfg2 *AGC SPO2 disable, cfg3 *AGC SPO2 disable, cfg4 *AGC SPO2 disable, cfg5 *AGC SPO2 disable,
{0x340a,0x0004},// cfg2 *AGC SPO2 IR, cfg3 *AGC SPO2 disable, cfg4 *AGC SPO2 disable, cfg5 *AGC SPO2 disable,
{0x341e,0x0030},// cfg0 *AGC_DRV:drv0|drv1,
{0x3420,0x0010},// cfg1 *AGC_DRV:drv0,
{0x3422,0x0010},// cfg2 *AGC_DRV:drv0,
{0x345c,0x0596},// cfg0 *AGC_DRV_UP_LIMIT:150, cfg0 *AGC_DRV_DOWN_LIMIT:5,
{0x345e,0x0596},// cfg1 *AGC_DRV_UP_LIMIT:150, cfg1 *AGC_DRV_DOWN_LIMIT:5,
{0x3460,0x0596},// cfg2 *AGC_DRV_UP_LIMIT:150, cfg2 *AGC_DRV_DOWN_LIMIT:5,
{0x3600,0x0003},// cfg0 *LED_SELECT:LED_0|LED_1,
{0x3602,0x0004},// cfg1 *LED_SELECT:LED_2,
{0x3604,0x0010},// cfg2 *LED_SELECT:LED_4,
{0x3606,0x0010},// cfg3 *LED_SELECT:LED_4,
{0x360a,0x0010},// cfg5 *LED_SELECT:LED_4,
{0x75c0,0x0002},// *ALGO_CHNL_NUM:2,
{0x75c4,0x0100},// *ALGO_GREEN_CHNL0:0, *ALGO_GREEN_CHNL1:1,
{0x78c0,0x0002},// *ALGO_CHNL_NUM:2,
{0x78c4,0x0100},// *ALGO_GREEN_CHNL0:0, *ALGO_GREEN_CHNL1:1,
{0x84c0,0x0001},// *ALGO_CHNL_NUM:1,
{0x84cc,0xff01},// *ALGO_IR_CHNL0:1, *ALGO_IR_CHNL1:255,
{0x84d4,0xff00},// *ALGO_RED_CHNL0:0, *ALGO_RED_CHNL1:255,
{0x8dc0,0x0001},// *ALGO_CHNL_NUM:1,
{0x8dc4,0xff00},// *ALGO_GREEN_CHNL0:0, *ALGO_GREEN_CHNL1:255,
{0x8dcc,0xff01},// *ALGO_IR_CHNL0:1, *ALGO_IR_CHNL1:255,
{0x8dd4,0xff02},// *ALGO_RED_CHNL0:2, *ALGO_RED_CHNL1:255,
{0xffff,0x0001},// virtual reg,
#endif
};

const gh_config_reg_t g_reg_list1[] =
{
    {0xffff,0x0002},// virtual reg,
};

const gh_config_reg_t g_reg_list2[] =
{
    {0xffff,0x0003},// virtual reg,
};

const gh_config_reg_t g_reg_list3[] =
{
    {0xffff,0x0004},// virtual reg,
};

/**
 * @brief default registers list
 */
const gh_config_list_t g_reg_lists[] ={
    {g_reg_list0, sizeof(g_reg_list0) / sizeof(g_reg_list0[0])},
    {g_reg_list1, sizeof(g_reg_list1) / sizeof(g_reg_list1[0])},
    {g_reg_list2, sizeof(g_reg_list2) / sizeof(g_reg_list2[0])},
    {g_reg_list3, sizeof(g_reg_list3) / sizeof(g_reg_list3[0])},
};

/**
 * @brief default registers list size
 */
const uint16_t g_reg_lists_max_size = sizeof(g_reg_lists) / sizeof(g_reg_lists[0]);
