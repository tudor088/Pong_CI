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

/**********************************************************************************************************************
 * File Name    : sf_touch_ctsuv2_api.h
 * Description  : CTSU Framework Interface
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @ingroup SF_Interface_Library
 * @defgroup SF_CTSU_V2_API CTSU v2 Framework Interface
 * @brief CTSU v2 Framework Interface
 *
 * @section SF_CTSU_V2_API_SUMMARY Summary
 *
 * Related SSP architecture topics:
 *  - @ref ssp-interfaces
 *  - @ref ssp-predefined-layers
 *  - @ref using-ssp-modules
 *
 * CTSU v2 Framework Interface description: @ref FrameworkCTSUv2Module
 *
 * @{
 **********************************************************************************************************************/

#ifndef SF_TOUCH_CTSU_API_H
#define SF_TOUCH_CTSU_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_ctsuv2_api.h"
#if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
#include "r_uart_api.h"
#endif

/* Common macro for SSP header files. There is also a corresponding SSP_FOOTER macro at the end of this file. */
SSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define SF_TOUCH_CTSU_API_VERSION_MAJOR    (2U)
#define SF_TOUCH_CTSU_API_VERSION_MINOR    (0U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 * @par Implemented as
 * - sf_touch_ctsu_instance_ctrl_t
 */
typedef void sf_touch_ctsu_ctrl_t;

/** Configuration of each button */
typedef struct st_sf_touch_ctsu_button_cfg
{
    uint8_t  elem_index;               ///< Element number used by this button.
    uint16_t threshold;                ///< Touch/non-touch judgment threshold
    uint16_t hysteresis;               ///< Threshold hysteresis for chattering prevention.
} sf_touch_ctsu_button_cfg_t;

/** Configuration of each slider */
typedef struct st_sf_touch_ctsu_slider_cfg
{
    uint8_t const * p_elem_index;      ///< Element number array used by this slider.
    uint8_t         num_elements;      ///< Number of elements used by this slider.
    uint16_t        threshold;         ///< Position calculation start threshold value.
} sf_touch_ctsu_slider_cfg_t;

/** Configuration of each wheel */
typedef struct st_sf_touch_ctsu_wheel_cfg_t
{
    uint8_t const * p_elem_index;      ///< Element number array used by this wheel.
    uint8_t         num_elements;      ///< Number of elements used by this wheel.
    uint16_t        threshold;         ///< Position calculation start threshold value.
} sf_touch_ctsu_wheel_cfg_t;


/** Callback function parameter data */
typedef struct st_ctsu_callback_args sf_touch_ctsu_callback_args_t;

/** User configuration structure, used in open function */
typedef struct st_sf_touch_ctsu_cfg
{
    sf_touch_ctsu_button_cfg_t const * p_buttons; ///< Pointer to array of button configuration.
    sf_touch_ctsu_slider_cfg_t const * p_sliders; ///< Pointer to array of slider configuration.
    sf_touch_ctsu_wheel_cfg_t const  * p_wheels;  ///< Pointer to array of wheel configuration.
    uint8_t                      num_buttons;     ///< Number of buttons.
    uint8_t                      num_sliders;     ///< Number of sliders.
    uint8_t                      num_wheels;      ///< Number of wheels.
    uint8_t                      on_freq;         ///< The cumulative number of determinations of ON.
    uint8_t                      off_freq;        ///< The cumulative number of determinations of OFF.
    uint16_t                     drift_freq;      ///< Base value drift frequency. [0 : no use]
    uint16_t                     cancel_freq;     ///< Maximum continuous ON. [0 : no use]
    uint8_t                      number;          ///< Configuration number for QE monitor.
    ctsu_instance_t const      * p_ctsu_instance; ///< Pointer to CTSU instance.
#if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
    uart_instance_t const      * p_uart_instance; ///< Pointer to UART instance.
#else
    void                       * p_uart_instance; ///< Pointer to UART instance.
#endif
    void const                 * p_context;       ///< User defined context passed into callback function.
    void const                 * p_extend;        ///< Pointer to extended configuration by instance of interface.
} sf_touch_ctsu_cfg_t;

/** Functions implemented at the HAL layer will follow this API. */
typedef struct st_sf_touch_ctsu_api
{
    /** Open driver.
     * @par Implemented as
     * - @ref SF_TOUCH_CTSU_Open()
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to pin configuration structure.
     */
    ssp_err_t (* open)(sf_touch_ctsu_ctrl_t * const p_ctrl, sf_touch_ctsu_cfg_t const * const p_cfg);

    /** Scan start.
     * @par Implemented as
     * - @ref SF_TOUCH_CTSU_ScanStart()
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    ssp_err_t (* scanStart)(sf_touch_ctsu_ctrl_t * const p_ctrl);

    /** Data get.
     * @par Implemented as
     * - @ref SF_TOUCH_CTSU_DataGet()
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_button_status    Pointer to get data bitmap.
     * @param[out] p_slider_position  Pointer to get data array.
     * @param[out] p_wheel_position   Pointer to get data array.
     */
    ssp_err_t (* dataGet)(sf_touch_ctsu_ctrl_t * const p_ctrl, uint64_t * p_button_status, uint16_t * p_slider_position,
                          uint16_t * p_wheel_position);

    /** Specify callback function and optional context pointer and working memory pointer.
     * @par Implemented as
     * - @ref SF_TOUCH_CTSU_CallbackSet()
     *
     * @param[in]   p_ctrl                   Pointer to the CTSU control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    ssp_err_t (* callbackSet)(sf_touch_ctsu_ctrl_t * const p_api_ctrl, void (* p_callback)(sf_touch_ctsu_callback_args_t *),
                              void const * const p_context, sf_touch_ctsu_callback_args_t * const p_callback_memory);

    /** Close driver.
     * @par Implemented as
     * - @ref SF_TOUCH_CTSU_Close()
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    ssp_err_t (* close)(sf_touch_ctsu_ctrl_t * const p_ctrl);

    /** Return the version of the driver.
     * @par Implemented as
     * - @ref SF_TOUCH_CTSU_VersionGet()
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_data       Memory address to return version information to.
     */
    ssp_err_t (* versionGet)(ssp_version_t * const p_data);
} sf_touch_ctsu_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_sf_touch_ctsu_instance
{
    sf_touch_ctsu_ctrl_t      * p_ctrl;  ///< Pointer to the control structure for this instance
    sf_touch_ctsu_cfg_t const * p_cfg;   ///< Pointer to the configuration structure for this instance
    sf_touch_ctsu_api_t const * p_api;   ///< Pointer to the API structure for this instance
} sf_touch_ctsu_instance_t;

/* Common macro for SSP header files. There is also a corresponding SSP_HEADER macro at the top of this file. */
SSP_FOOTER

#endif                                 /* SF_TOUCH_CTSU_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup SF_CTSU_V2_API)
 **********************************************************************************************************************/
