/***********************************************************************************************************************
 * Copyright [2021-2025] Renesas Electronics Corporation and/or its licensors. All Rights Reserved.
 * 
 * This file is part of Renesas SynergyTM Software Package (SSP)
 *
 * The contents of this file (the "contents") are proprietary and confidential to Renesas Electronics Corporation
 * and/or its licensors ("Renesas") and subject to statutory and contractual protections.
 *
 * This file is subject to a Renesas SSP license agreement. Unless otherwise agreed in an SSP license agreement with
 * Renesas: 1) you may not use, copy, modify, distribute, display, or perform the contents; 2) you may not use any name
 * or mark of Renesas for advertising or publicity purposes or in connection with your use of the contents; 3) RENESAS
 * MAKES NO WARRANTY OR REPRESENTATIONS ABOUT THE SUITABILITY OF THE CONTENTS FOR ANY PURPOSE; THE CONTENTS ARE PROVIDED
 * "AS IS" WITHOUT ANY EXPRESS OR IMPLIED WARRANTY, INCLUDING THE IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
 * PARTICULAR PURPOSE, AND NON-INFRINGEMENT; AND 4) RENESAS SHALL NOT BE LIABLE FOR ANY DIRECT, INDIRECT, SPECIAL, OR
 * CONSEQUENTIAL DAMAGES, INCLUDING DAMAGES RESULTING FROM LOSS OF USE, DATA, OR PROJECTS, WHETHER IN AN ACTION OF
 * CONTRACT OR TORT, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE CONTENTS. Third-party contents
 * included in this file may be subject to different terms.
 **********************************************************************************************************************/

#ifndef SF_TOUCH_CTSU_PRIVATE_API_H
#define SF_TOUCH_CTSU_PRIVATE_API_H

/* Common macro for SSP header files. There is also a corresponding SSP_FOOTER macro at the end of this file. */
SSP_HEADER

/***********************************************************************************************************************
 * Private Instance API Functions. DO NOT USE! Use functions through Interface API structure instead.
 **********************************************************************************************************************/

ssp_err_t SF_TOUCH_CTSU_Open(sf_touch_ctsu_ctrl_t * const p_ctrl, sf_touch_ctsu_cfg_t const * const p_cfg);
ssp_err_t SF_TOUCH_CTSU_ScanStart(sf_touch_ctsu_ctrl_t * const p_ctrl);
ssp_err_t SF_TOUCH_CTSU_DataGet(sf_touch_ctsu_ctrl_t * const p_ctrl,
                                uint64_t             * p_button_status,
                                uint16_t             * p_slider_position,
                                uint16_t             * p_wheel_position);
ssp_err_t SF_TOUCH_CTSU_CallbackSet(sf_touch_ctsu_ctrl_t * const          p_api_ctrl,
                                    void (                              * p_callback)(sf_touch_ctsu_callback_args_t *),
                                    void const * const                    p_context,
                                    sf_touch_ctsu_callback_args_t * const p_callback_memory);
ssp_err_t SF_TOUCH_CTSU_Close(sf_touch_ctsu_ctrl_t * const p_ctrl);
ssp_err_t SF_TOUCH_CTSU_VersionGet(ssp_version_t * const p_version);

/* Common macro for SSP header files. There is also a corresponding SSP_HEADER macro at the top of this file. */
SSP_FOOTER

#endif /* SF_TOUCH_CTSU_PRIVATE_API_H */
