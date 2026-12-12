/***********************************************************************************************************************
* DISCLAIMER
* This software is supplied by Renesas Electronics Corporation and is only intended for use with Renesas products. No
* other uses are authorized. This software is owned by Renesas Electronics Corporation and is protected under all
* applicable laws, including copyright laws.
* THIS SOFTWARE IS PROVIDED "AS IS" AND RENESAS MAKES NO WARRANTIES REGARDING
* THIS SOFTWARE, WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT. ALL SUCH WARRANTIES ARE EXPRESSLY DISCLAIMED. TO THE MAXIMUM
* EXTENT PERMITTED NOT PROHIBITED BY LAW, NEITHER RENESAS ELECTRONICS CORPORATION NOR ANY OF ITS AFFILIATED COMPANIES
* SHALL BE LIABLE FOR ANY DIRECT, INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES FOR ANY REASON RELATED TO THIS
* SOFTWARE, EVEN IF RENESAS OR ITS AFFILIATES HAVE BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
* Renesas reserves the right, without notice, to make changes to this software and to discontinue the availability of
* this software. By using this software, you agree to the additional terms and conditions found by accessing the
* following link:
* https://www.renesas.com/disclaimer
*
* Copyright (C) 2024 Renesas Electronics Corporation.
***********************************************************************************************************************/
/***********************************************************************************************************************
* File Name    : qe_touch_define.h
* Description  : This file includes definitions.
***********************************************************************************************************************/
/***********************************************************************************************************************
* History      : MM/DD/YYYY Version Description
*              : 02/15/2021 1.00    First Release
*              : 03/11/2021 1.01    Corresponding for SSP V1.8.0
*              : 03/24/2021 1.02    Corresponding for SSP V1.8.0
*              : 06/01/2021 1.03    Fixing a Little
*              : 11/17/2021 1.10    Adding information for Initial Offset Tuning, Adding Diagnosis Supporting
*              : 03/31/2023 1.11    Improving Traceability
*              : 09/04/2024 1.20    Adding version info macro of QE
***********************************************************************************************************************/
/***********************************************************************************************************************
* Touch I/F Configuration File  : pong_touch.tifcfg
* Tuning Log File               : pong_touch_log_tuning20261212201411.log
***********************************************************************************************************************/

#ifndef QE_TOUCH_DEFINE_H
#define QE_TOUCH_DEFINE_H


/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
#define QE_TOUCH_VERSION             (0x0410)

#define CTSU_CFG_NUM_SELF_ELEMENTS   (2)

#define CTSU_CFG_NUM_MUTUAL_ELEMENTS (0)

#define SF_TOUCH_CTSU_CFG_MONITOR_ENABLE (1)
#define SF_TOUCH_CTSU_CFG_NUM_BUTTONS    (2)
#define SF_TOUCH_CTSU_CFG_NUM_SLIDERS    (0)
#define SF_TOUCH_CTSU_CFG_NUM_WHEELS     (0)

#define QE_TOUCH_MACRO_CTSU_IP_KIND (1)

#define CTSU_CFG_LOW_VOLTAGE_MODE (0)

#define CTSU_CFG_PCLK_DIVISION (1)

#define CTSU_CFG_TSCAP_PORT (0x0205)



#define CTSU_CFG_TARGET_VALUE_QE_SUPPORT (1)

/***********************************************************************************************************************
Button State Mask for each configuration.
***********************************************************************************************************************/
#define CONFIG01_INDEX_S1     (0)
#define CONFIG01_MASK_S1      (1ULL << CONFIG01_INDEX_S1)
#define CONFIG01_INDEX_S3     (1)
#define CONFIG01_MASK_S3      (1ULL << CONFIG01_INDEX_S3)

#endif /* QE_TOUCH_DEFINE_H */
