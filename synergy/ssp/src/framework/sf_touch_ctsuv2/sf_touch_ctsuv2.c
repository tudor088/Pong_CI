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
 * File Name    : sf_touch_ctsuv2.c
 * Description  : CTSU Framework Layer (SF_TOUCH_CTSU) that calls the CTSU HAL driver.
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#ifdef QE_TOUCH_CONFIGURATION
 #include "qe_touch_define.h"
#endif
#include "sf_touch_ctsuv2.h"
#include "sf_touch_ctsuv2_private_api.h"
#include "r_ctsuv2.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
/** Macro for error logger. */
#ifndef TOUCH_ERROR_RETURN
 /*LDRA_INSPECTED 77 S This macro does not work when surrounded by parentheses. */
 #define TOUCH_ERROR_RETURN(a, err) SSP_ERROR_RETURN((a), (err), &g_module_name[0], &g_touch_version)
#endif

/** "TOUC" in ASCII, used to determine if device is open. */
#define TOUCH_OPEN                            (0x544F5543U)

#define TOUCH_COUNT_MAX                       (0x0000FFFFUL)
#define TOUCH_OFF_VALUE                       ((uint16_t) 0xFFFFU)
#define TOUCH_SLIDER_ELEMENTS_MIN             ((uint8_t)  3U)
#define TOUCH_SLIDER_ELEMENTS_MAX             ((uint8_t)  10U)
#define TOUCH_WHEEL_ELEMENTS_SMALL            ((uint8_t)  4U)
#define TOUCH_WHEEL_ELEMENTS_LARGE            ((uint8_t)  8U)
#define TOUCH_SLIDER_RESOLUTION               ((uint16_t) 100U)
#define TOUCH_WHEEL_RESOLUTION                ((uint16_t) 360U)
#define TOUCH_DECIMAL_POINT_PRECISION         ((uint16_t) 100U)

#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
 #define TOUCH_MONITOR_BLOCK_MAX              ((uint8_t) 8U)
 #define TOUCH_MONITOR_HEADER_SIZE            ((uint8_t) 4U)
 #define TOUCH_MONITOR_SELF_ELEMENT_SIZE      ((uint8_t) 2U)
 #define TOUCH_MONITOR_MUTUAL_ELEMENT_SIZE    ((uint8_t) 4U)
 #if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
  #define TOUCH_MONITOR_BHEAD_SIZE            ((uint8_t) 2U)
 #else
  #define TOUCH_MONITOR_BHEAD_SIZE            ((uint8_t) 0U)
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
  #define TOUCH_MONITOR_SHEAD_SIZE            ((uint8_t) 2U)
 #else
  #define TOUCH_MONITOR_SHEAD_SIZE            ((uint8_t) 0U)
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
  #define TOUCH_MONITOR_WHEAD_SIZE            ((uint8_t) 2U)
 #else
  #define TOUCH_MONITOR_WHEAD_SIZE            ((uint8_t) 0U)
 #endif
 #define TOUCH_MONITOR_BUTTON_SIZE            ((uint8_t) 7U)
 #define TOUCH_MONITOR_SLIDER_SIZE            ((uint8_t) 4U)
 #define TOUCH_MONITOR_WHEEL_SIZE             ((uint8_t) 4U)
 #define TOUCH_MONITOR_FOOTER_SIZE            ((uint8_t) 1U)
 #define TOUCH_MONITOR_BUFFER_SIZE            ((TOUCH_MONITOR_HEADER_SIZE * TOUCH_MONITOR_BLOCK_MAX) +                        \
                                               (TOUCH_MONITOR_SELF_ELEMENT_SIZE * (uint8_t) CTSU_CFG_NUM_SELF_ELEMENTS) +     \
                                               (TOUCH_MONITOR_MUTUAL_ELEMENT_SIZE * (uint8_t) CTSU_CFG_NUM_MUTUAL_ELEMENTS) + \
                                               (TOUCH_MONITOR_BHEAD_SIZE * TOUCH_MONITOR_BLOCK_MAX) +                         \
                                               (TOUCH_MONITOR_BUTTON_SIZE * (uint8_t) SF_TOUCH_CTSU_CFG_NUM_BUTTONS) +        \
                                               (TOUCH_MONITOR_SHEAD_SIZE * TOUCH_MONITOR_BLOCK_MAX) +                         \
                                               (TOUCH_MONITOR_SLIDER_SIZE * (uint8_t) SF_TOUCH_CTSU_CFG_NUM_SLIDERS) +        \
                                               (TOUCH_MONITOR_WHEAD_SIZE * TOUCH_MONITOR_BLOCK_MAX) +                         \
                                               (TOUCH_MONITOR_WHEEL_SIZE * (uint8_t) SF_TOUCH_CTSU_CFG_NUM_WHEELS) +          \
                                               TOUCH_MONITOR_FOOTER_SIZE)

 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)

/* Monitor none value */
  #define TOUCH_UART_MONITOR_NONE             ((uint8_t) 0xFFU)

/* Control byte */
  #define TOUCH_UART_HEADER                   ((uint8_t) 0x55U)
  #define TOUCH_UART_FOOTER                   ((uint8_t) 0x0AU)

/* Command ID */
  #define TOUCH_UART_COMMAND_START            ((uint8_t) 0x11U)
  #define TOUCH_UART_COMMAND_STOP             ((uint8_t) 0x12U)
  #define TOUCH_UART_COMMAND_READ             ((uint8_t) 0x13U)
  #define TOUCH_UART_COMMAND_WRITE            ((uint8_t) 0x14U)
  #define TOUCH_UART_COMMAND_VERSION          ((uint8_t) 0x15U)

/* Response ID */
  #define TOUCH_UART_RESPONSE_BIT             ((uint8_t) 0x80U)
  #define TOUCH_UART_RESPONSE_ERROR_BIT       ((uint8_t) 0xA0U)
  #define TOUCH_UART_RESPONSE_MONITOR         ((uint8_t) 0xA1U)

/* Write Request Type */
  #define TOUCH_UART_WRITE_DRIFT              ((uint8_t) 0x01U)
  #define TOUCH_UART_WRITE_CANCEL             ((uint8_t) 0x02U)
  #define TOUCH_UART_WRITE_POSITIVE           ((uint8_t) 0x03U)
  #define TOUCH_UART_WRITE_NEGATIVE           ((uint8_t) 0x04U)
  #define TOUCH_UART_WRITE_MOVING_AVG         ((uint8_t) 0x05U)
  #define TOUCH_UART_WRITE_THRESHOLD          ((uint8_t) 0x06U)
  #define TOUCH_UART_WRITE_HYSTERESIS         ((uint8_t) 0x07U)
  #define TOUCH_UART_WRITE_THRESH_SLDR        ((uint8_t) 0x08U)
  #define TOUCH_UART_WRITE_THRESH_WHEL        ((uint8_t) 0x09U)
  #define TOUCH_UART_WRITE_CTSUSO             ((uint8_t) 0x0AU)
  #define TOUCH_UART_WRITE_CTSUSNUM           ((uint8_t) 0x0BU)
  #define TOUCH_UART_WRITE_CTSUSDPA           ((uint8_t) 0x0CU)

/* Method Number Maximum */
  #define TOUCH_UART_INSTANCE_MAX             (32)

/* UART Receive Buffer Size */
  #define TOUCH_UART_RECIEVE_BUF_SIZE         ((uint32_t) 13U)

/* Register mask and bit-shift */
  #define TOUCH_UART_CTSUSO_MASK              ((uint16_t) 0x3FFU)
  #define TOUCH_UART_CTSUSNUM_MASK            ((uint16_t) 0x3FU)
  #define TOUCH_UART_CTSUSDPA_MASK            ((uint16_t) 0x1FU)
  #define TOUCH_UART_CTSUSNUM_SHIFT           (10)
  #define TOUCH_UART_CTSUSDPA_SHIFT           (8)
  
/* UART Command version */
  #define TOUCH_UART_VERSION_MAJOR            ((uint8_t) 0x01U)
  #define TOUCH_UART_VERSION_MINOR            ((uint8_t) 0x00U)
 #endif
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static ssp_err_t touch_ctsu_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const data);
#if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
static void touch_button_initialize (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, ssp_err_t * const p_err);
static void touch_button_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                   uint16_t                      * const data,
                                   uint64_t                      * const p_button_status);
 #if (CTSU_CFG_NUM_SELF_ELEMENTS != 0)
static void touch_button_self_decode(sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id);
 #endif
 #if (CTSU_CFG_NUM_MUTUAL_ELEMENTS != 0)
static void touch_button_mutual_decode(sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id);
 #endif
static void touch_button_on(sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id);
static void touch_button_off(sf_touch_ctsu_button_info_t * p_binfo, uint8_t button_id);
static void touch_button_drift(sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id);
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
static void touch_slider_initialize (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, ssp_err_t * const p_err);
static void touch_slider_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                   uint16_t                      * const data,
                                   uint16_t                      *       p_slider_position);
static void touch_slider_decode(sf_touch_ctsu_slider_info_t * p_sinfo,
                                uint16_t                    * slider_data,
                                uint8_t                       num_elements,
                                uint8_t                       slider_id);
static void touch_slider_rpos_calc (uint16_t * const p_slider_rpos, uint16_t resol_plus, uint8_t num_elements);
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
static void touch_wheel_initialize (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, ssp_err_t * const p_err);
static void touch_wheel_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                  uint16_t                      * const data,
                                  uint16_t                      *       p_wheel_position);
static void touch_wheel_decode(sf_touch_ctsu_wheel_info_t * p_winfo,
                               uint16_t                   * wheel_data,
                               uint8_t                      num_elements,
                               uint8_t                      wheel_id);
static void touch_wheel_rpos_calc (uint16_t * const p_wheel_rpos);
#endif
#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
static void touch_monitor_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const data);
static void touch_monitor_buf_set (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                   uint16_t                      * const data,
                                   uint16_t                      * const p_index);
 #if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
static void touch_monitor_button (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const p_index);
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
static void touch_monitor_slider (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const p_index);
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
static void touch_monitor_wheel (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const p_index);
 #endif
 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
void sf_touch_ctsu_uart_callback(uart_callback_args_t * p_args);
static void touch_uart_command_check (uint16_t * const p_index);
static void touch_uart_command_read (uint16_t * const p_index, uint8_t num, uint8_t element);
static void touch_uart_command_write_info (uint8_t num, uint8_t element, uint16_t write_data);
static void touch_uart_command_write_ctrl (uint8_t num, uint8_t element, uint16_t write_data);
 #endif
#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
/** Name of module used by error logger macro */
#if (BSP_CFG_ERROR_LOG != 0)
static const char g_module_name[] = "sf_touch_ctsu";
#endif

/** Version data structure used by error logger macro. */
static const ssp_version_t g_touch_version =
{
    .api_version_minor  = SF_TOUCH_CTSU_API_VERSION_MINOR,
    .api_version_major  = SF_TOUCH_CTSU_API_VERSION_MAJOR,
    .code_version_major = SF_TOUCH_CTSU_CODE_VERSION_MAJOR,
    .code_version_minor = SF_TOUCH_CTSU_CODE_VERSION_MINOR
};
#if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
static uint8_t  g_touch_button_index = 0U;
static uint16_t g_touch_button_threshold[SF_TOUCH_CTSU_CFG_NUM_BUTTONS]   = {0U};
static uint16_t g_touch_button_hysteresis[SF_TOUCH_CTSU_CFG_NUM_BUTTONS]  = {0U};
static uint16_t g_touch_button_reference[SF_TOUCH_CTSU_CFG_NUM_BUTTONS]   = {0U};
static uint16_t g_touch_button_on_count[SF_TOUCH_CTSU_CFG_NUM_BUTTONS]    = {0U};
static uint16_t g_touch_button_off_count[SF_TOUCH_CTSU_CFG_NUM_BUTTONS]   = {0U};
static uint32_t g_touch_button_drift_buf[SF_TOUCH_CTSU_CFG_NUM_BUTTONS]   = {0U};
static uint16_t g_touch_button_drift_count[SF_TOUCH_CTSU_CFG_NUM_BUTTONS] = {0U};
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
static uint8_t  g_touch_slider_index = 0U;
static uint16_t g_touch_slider_position[SF_TOUCH_CTSU_CFG_NUM_SLIDERS]  = {0U};
static uint16_t g_touch_slider_threshold[SF_TOUCH_CTSU_CFG_NUM_SLIDERS] = {0U};
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
static uint8_t  g_touch_wheel_index = 0U;
static uint16_t g_touch_wheel_position[SF_TOUCH_CTSU_CFG_NUM_WHEELS]  = {0U};
static uint16_t g_touch_wheel_threshold[SF_TOUCH_CTSU_CFG_NUM_WHEELS] = {0U};
#endif
#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
static volatile uint8_t g_touch_monitor_buf[TOUCH_MONITOR_BUFFER_SIZE] = {0U};
static uint8_t          g_touch_monitor_id = 0U;
static uint16_t         g_touch_monitor_size[TOUCH_MONITOR_BLOCK_MAX]  = {0U};
 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
static sf_touch_ctsu_instance_ctrl_t * gp_touch_ctrl_list[TOUCH_UART_INSTANCE_MAX]      = {NULL};
static uart_instance_t               * gp_touch_uart_instance                           = NULL;
static uint8_t                         g_touch_uart_rx_buf[TOUCH_UART_RECIEVE_BUF_SIZE] = {0U};

/* data transmit flag */
static volatile uint8_t g_touch_uart_transmit_flag = 0U;

/* Detect method number */
static uint32_t g_touch_uart_open_bitmap = 0U;

/* Monitoring method number */
static uint8_t g_touch_uart_monitor_num = 0U;
 #endif
#endif

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
/*LDRA_INSPECTED 27 D This structure must be accessible in user code. It cannot be static. */
const sf_touch_ctsu_api_t g_sf_touch_ctsu_on_sf_touch_ctsu =
{
    .open        = SF_TOUCH_CTSU_Open,
    .scanStart   = SF_TOUCH_CTSU_ScanStart,
    .dataGet     = SF_TOUCH_CTSU_DataGet,
    .callbackSet = SF_TOUCH_CTSU_CallbackSet,
    .close       = SF_TOUCH_CTSU_Close,
    .versionGet  = SF_TOUCH_CTSU_VersionGet,
};

/*******************************************************************************************************************//**
 * @addtogroup SF_TOUCH_V2_CTSU
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the TOUCH Middle module. Implements @ref sf_touch_ctsu_api_t::open.
 *
 * @retval SSP_SUCCESS              Initialization was successful.
 * @retval SSP_ERR_ASSERTION        One of the following parameters may be NULL: p_ctrl, p_api, or p_cfg.  See HAL driver
 *                                  for other possible causes.
 * @retval SSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 * @retval SSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 **********************************************************************************************************************/
ssp_err_t SF_TOUCH_CTSU_Open (sf_touch_ctsu_ctrl_t * const p_ctrl, sf_touch_ctsu_cfg_t const * const p_cfg)
{
    sf_touch_ctsu_instance_ctrl_t * p_instance_ctrl = (sf_touch_ctsu_instance_ctrl_t *) p_ctrl;
    ssp_err_t err = SSP_SUCCESS;
#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
    uint8_t num;
#endif

#if (SF_TOUCH_CTSU_CFG_PARAM_CHECKING_ENABLE == 1)
    SSP_ASSERT(p_instance_ctrl);
    SSP_ASSERT(p_cfg);
#endif
    TOUCH_ERROR_RETURN(TOUCH_OPEN != p_instance_ctrl->open, SSP_ERR_ALREADY_OPEN);

    p_instance_ctrl->p_touch_cfg = p_cfg;

    /** Parameter Setting */
#if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
    touch_button_initialize(p_instance_ctrl, &err);
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
    touch_slider_initialize(p_instance_ctrl, &err);
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
    touch_wheel_initialize(p_instance_ctrl, &err);
#endif

    if (SSP_SUCCESS == err)
    {
        p_instance_ctrl->p_ctsu_instance = p_cfg->p_ctsu_instance;
        err = p_instance_ctrl->p_ctsu_instance->p_api->open(p_cfg->p_ctsu_instance->p_ctrl,
                                                            p_cfg->p_ctsu_instance->p_cfg);
    }

#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
    num = p_cfg->number;
    g_touch_monitor_size[num] = (uint16_t) (TOUCH_MONITOR_SELF_ELEMENT_SIZE * p_cfg->p_ctsu_instance->p_cfg->num_rx);

 #if (CTSU_CFG_NUM_MUTUAL_ELEMENTS != 0)
    if (CTSU_MODE_MUTUAL_FULL_SCAN == p_instance_ctrl->p_ctsu_instance->p_cfg->md)
    {
        g_touch_monitor_size[num] =
            (uint16_t) (TOUCH_MONITOR_MUTUAL_ELEMENT_SIZE *
                        p_cfg->p_ctsu_instance->p_cfg->num_rx * p_cfg->p_ctsu_instance->p_cfg->num_tx);
    }
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
    if (NULL != p_cfg->p_buttons)
    {
        g_touch_monitor_size[num] =
            (uint16_t) (g_touch_monitor_size[num] + TOUCH_MONITOR_BHEAD_SIZE +
                        (TOUCH_MONITOR_BUTTON_SIZE * p_cfg->num_buttons));
    }
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
    if (NULL != p_cfg->p_sliders)
    {
        g_touch_monitor_size[num] =
            (uint16_t) (g_touch_monitor_size[num] + TOUCH_MONITOR_SHEAD_SIZE +
                        (TOUCH_MONITOR_SLIDER_SIZE * p_cfg->num_sliders));
    }
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
    if (NULL != p_cfg->p_wheels)
    {
        g_touch_monitor_size[num] =
            (uint16_t) (g_touch_monitor_size[num] + TOUCH_MONITOR_WHEAD_SIZE +
                        (TOUCH_MONITOR_WHEEL_SIZE * p_cfg->num_wheels));
    }
 #endif

    g_touch_monitor_size[num] =
        (uint16_t) (g_touch_monitor_size[num] + TOUCH_MONITOR_HEADER_SIZE + TOUCH_MONITOR_FOOTER_SIZE);

 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
    if (0U == g_touch_uart_open_bitmap)
    {
        p_instance_ctrl->p_touch_cfg->p_uart_instance->p_api->open(p_cfg->p_uart_instance->p_ctrl,
                                                                   p_cfg->p_uart_instance->p_cfg);
        p_instance_ctrl->p_touch_cfg->p_uart_instance->p_api->read(p_cfg->p_uart_instance->p_ctrl,
                                                                   (uint8_t const *) g_touch_uart_rx_buf,
                                                                   TOUCH_UART_RECIEVE_BUF_SIZE);
        gp_touch_uart_instance   = (uart_instance_t *) p_cfg->p_uart_instance;
        g_touch_uart_monitor_num = TOUCH_UART_MONITOR_NONE;
    }

    g_touch_uart_open_bitmap |= (uint32_t) (1UL << num);
    gp_touch_ctrl_list[num]   = p_instance_ctrl;
 #endif
#endif

    /* Mark driver as open */
    p_instance_ctrl->open = TOUCH_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief This function should be called each time a periodic timer expires.
 * If initial offset tuning is enabled, The first several calls are used to tuning for the sensors.
 * Before starting the next scan, first get the data with SF_TOUCH_CTSU_DataGet().
 * If a different control block scan should be run, check the scan is complete before executing.
 * Implements @ref sf_touch_ctsu_api_t::scanStart.
 *
 * @retval SSP_SUCCESS              Successfully started.
 * @retval SSP_ERR_ASSERTION        Null pointer passed as a parameter.
 * @retval SSP_ERR_NOT_OPEN         Module is not open.
 * @retval SSP_ERR_CTSU_SCANNING    Scanning this instance or other.
 * @retval SSP_ERR_CTSU_NOT_GET_DATA    The previous data has not been retrieved by DataGet.
 **********************************************************************************************************************/
ssp_err_t SF_TOUCH_CTSU_ScanStart (sf_touch_ctsu_ctrl_t * const p_ctrl)
{
    ssp_err_t                       err             = SSP_SUCCESS;
    sf_touch_ctsu_instance_ctrl_t * p_instance_ctrl = (sf_touch_ctsu_instance_ctrl_t *) p_ctrl;

#if (SF_TOUCH_CTSU_CFG_PARAM_CHECKING_ENABLE == 1)
    SSP_ASSERT(p_instance_ctrl);
    TOUCH_ERROR_RETURN(TOUCH_OPEN == p_instance_ctrl->open, SSP_ERR_NOT_OPEN);
#endif

    err = p_instance_ctrl->p_ctsu_instance->p_api->scanStart(p_instance_ctrl->p_ctsu_instance->p_ctrl);
    TOUCH_ERROR_RETURN(SSP_ERR_CTSU_SCANNING != err, SSP_ERR_CTSU_SCANNING);
    TOUCH_ERROR_RETURN(SSP_ERR_CTSU_NOT_GET_DATA != err, SSP_ERR_CTSU_NOT_GET_DATA);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Gets the 64-bit mask indicating which buttons are pressed.
 * Also, this function gets the current position of where slider or wheel is being pressed.
 * If initial offset tuning is enabled, The first several calls are used to tuning for the sensors.
 * Implements @ref sf_touch_ctsu_api_t::dataGet.
 *
 * @retval SSP_SUCCESS              Successfully data decoded.
 * @retval SSP_ERR_ASSERTION        Null pointer passed as a parameter.
 * @retval SSP_ERR_NOT_OPEN         Module is not open.
 * @retval SSP_ERR_CTSU_SCANNING    Scanning this instance.
 * @retval SSP_ERR_CTSU_INCOMPLETE_TUNING      Incomplete initial offset tuning.
 **********************************************************************************************************************/
ssp_err_t SF_TOUCH_CTSU_DataGet (sf_touch_ctsu_ctrl_t * const p_ctrl,
                                 uint64_t                   * p_button_status,
                                 uint16_t                   * p_slider_position,
                                 uint16_t                   * p_wheel_position)
{
    ssp_err_t                       err             = SSP_SUCCESS;
    sf_touch_ctsu_instance_ctrl_t * p_instance_ctrl = (sf_touch_ctsu_instance_ctrl_t *) p_ctrl;
    uint16_t                data[CTSU_CFG_NUM_SELF_ELEMENTS + (CTSU_CFG_NUM_MUTUAL_ELEMENTS * 2)] = {0U};

#if (SF_TOUCH_CTSU_CFG_PARAM_CHECKING_ENABLE == 1)
    SSP_ASSERT(p_instance_ctrl);
 #if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
    if (NULL != p_instance_ctrl->p_touch_cfg->p_buttons)
    {
        SSP_ASSERT(p_button_status);
    }
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
    if (NULL != p_instance_ctrl->p_touch_cfg->p_sliders)
    {
        SSP_ASSERT(p_slider_position);
    }
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
    if (NULL != p_instance_ctrl->p_touch_cfg->p_wheels)
    {
        SSP_ASSERT(p_wheel_position);
    }
 #endif
    TOUCH_ERROR_RETURN(TOUCH_OPEN == p_instance_ctrl->open, SSP_ERR_NOT_OPEN);
#endif

    /* get results from previous scan */
    err = touch_ctsu_data_get(p_instance_ctrl, data);
    TOUCH_ERROR_RETURN(SSP_SUCCESS == err, err);

#if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
    touch_button_data_get(p_instance_ctrl, data, p_button_status);
#else
    SSP_PARAMETER_NOT_USED(p_button_status);
#endif

#if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
    touch_slider_data_get(p_instance_ctrl, data, p_slider_position);
#else
    SSP_PARAMETER_NOT_USED(p_slider_position);
#endif

#if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
    touch_wheel_data_get(p_instance_ctrl, data, p_wheel_position);
#else
    SSP_PARAMETER_NOT_USED(p_wheel_position);
#endif

#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
    touch_monitor_data_get(p_instance_ctrl, data);
#endif

    return SSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 * Implements sf_touch_ctsu_api_t::callbackSet
 *
 * @retval  SSP_SUCCESS                  Callback updated successfully.
 * @retval  SSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  SSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
ssp_err_t SF_TOUCH_CTSU_CallbackSet (sf_touch_ctsu_ctrl_t * const          p_api_ctrl,
                                     void (                              * p_callback)(sf_touch_ctsu_callback_args_t *),
                                     void const * const                    p_context,
                                     sf_touch_ctsu_callback_args_t * const p_callback_memory)
{
    ssp_err_t                       err    = SSP_SUCCESS;
    sf_touch_ctsu_instance_ctrl_t * p_ctrl = (sf_touch_ctsu_instance_ctrl_t *) p_api_ctrl;

#if (SF_TOUCH_CTSU_CFG_PARAM_CHECKING_ENABLE == 1)
    SSP_ASSERT(p_ctrl);
    SSP_ASSERT(p_callback);
    TOUCH_ERROR_RETURN(TOUCH_OPEN == p_ctrl->open, SSP_ERR_NOT_OPEN);
#endif

    err = p_ctrl->p_ctsu_instance->p_api->callbackSet(p_ctrl->p_ctsu_instance->p_ctrl,
                                                      p_callback,
                                                      p_context,
                                                      p_callback_memory);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified TOUCH control block. Implements @ref sf_touch_ctsu_api_t::close.
 *
 * @retval SSP_SUCCESS              Successfully closed.
 * @retval SSP_ERR_ASSERTION        p_ctrl or p_ctrl->p_api is NULL.
 * @retval SSP_ERR_NOT_OPEN         Driver control block not valid.  Call ::SF_TOUCH_CTSU_Open to configure.
 **********************************************************************************************************************/
ssp_err_t SF_TOUCH_CTSU_Close (sf_touch_ctsu_ctrl_t * const p_ctrl)
{
    sf_touch_ctsu_instance_ctrl_t * p_instance_ctrl = (sf_touch_ctsu_instance_ctrl_t *) p_ctrl;
    ssp_err_t                       err             = SSP_SUCCESS;

    SSP_ASSERT(p_instance_ctrl);
    TOUCH_ERROR_RETURN(TOUCH_OPEN == p_instance_ctrl->open, SSP_ERR_NOT_OPEN);

#if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
    g_touch_button_index = (uint8_t) (g_touch_button_index - p_instance_ctrl->p_touch_cfg->num_buttons);
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
    g_touch_slider_index = (uint8_t) (g_touch_slider_index - p_instance_ctrl->p_touch_cfg->num_sliders);
#endif
#if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
    g_touch_wheel_index = (uint8_t) (g_touch_wheel_index - p_instance_ctrl->p_touch_cfg->num_wheels);
#endif

    err = p_instance_ctrl->p_ctsu_instance->p_api->close(p_instance_ctrl->p_ctsu_instance->p_ctrl);
    p_instance_ctrl->open = false;

#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE
 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
    g_touch_uart_open_bitmap &= ~((uint32_t) 1U << p_instance_ctrl->p_touch_cfg->number);
    gp_touch_ctrl_list[p_instance_ctrl->p_touch_cfg->number] = p_instance_ctrl;
    if (0U == g_touch_uart_open_bitmap)
    {
        p_instance_ctrl->p_touch_cfg->p_uart_instance->p_api->open(gp_touch_uart_instance->p_ctrl,
                                                                   gp_touch_uart_instance->p_cfg);
        p_instance_ctrl->p_touch_cfg->p_uart_instance->p_api->read(gp_touch_uart_instance->p_ctrl,
                                                                   (uint8_t const *) g_touch_uart_rx_buf,
                                                                   TOUCH_UART_RECIEVE_BUF_SIZE);
        gp_touch_uart_instance   = NULL;
        g_touch_uart_monitor_num = TOUCH_UART_MONITOR_NONE;
    }
 #endif
#endif

    return err;
}

/*******************************************************************************************************************//**
 * Return TOUCH Middle module version. Implements @ref sf_touch_ctsu_api_t::versionGet.
 *
 * @retval      SSP_SUCCESS             Version returned successfully.
 * @retval      SSP_ERR_ASSERTION       Null pointer passed as a parameter
 **********************************************************************************************************************/
ssp_err_t SF_TOUCH_CTSU_VersionGet (ssp_version_t * const p_version)
{
#if SF_TOUCH_CTSU_CFG_PARAM_CHECKING_ENABLE
    SSP_ASSERT(p_version);
#endif

    p_version->version_id = g_touch_version.version_id;

    return SSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup SF_TOUCH_CTSU)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Internal touch private function.
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Gets the sensor values as scanned by the CTSU.
 *
 * @param[in,out] p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[out]    data              Pointer to data buffer
 *
 * @retval SSP_SUCCESS                       Successfully data decoded.
 * @retval SSP_ERR_CTSU_SCANNING             Scanning this instance.
 * @retval SSP_ERR_CTSU_INCOMPLETE_TUNING    Incomplete initial offset tuning.
 **********************************************************************************************************************/
static ssp_err_t touch_ctsu_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const data)
{
    ssp_err_t err = SSP_SUCCESS;

    err = p_instance_ctrl->p_ctsu_instance->p_api->dataGet(p_instance_ctrl->p_ctsu_instance->p_ctrl, data);
    TOUCH_ERROR_RETURN(SSP_ERR_CTSU_SCANNING != err, SSP_ERR_CTSU_SCANNING);
    TOUCH_ERROR_RETURN(SSP_ERR_CTSU_INCOMPLETE_TUNING != err, SSP_ERR_CTSU_INCOMPLETE_TUNING);

    return SSP_SUCCESS;
}

#if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)

/*******************************************************************************************************************//**
 * Initialize the button instance.
 *
 * @param[in,out] p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[out]    p_err             Pointer to error code
 **********************************************************************************************************************/
static void touch_button_initialize (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, ssp_err_t * const p_err)
{
    uint8_t num = (uint8_t) SF_TOUCH_CTSU_CFG_NUM_BUTTONS;
    uint8_t id;

    if (NULL == p_instance_ctrl->p_touch_cfg->p_buttons)
    {
        return;
    }

    if (num >= g_touch_button_index)
    {
        p_instance_ctrl->binfo.p_reference   = &g_touch_button_reference[g_touch_button_index];
        p_instance_ctrl->binfo.p_on_count    = &g_touch_button_on_count[g_touch_button_index];
        p_instance_ctrl->binfo.p_off_count   = &g_touch_button_off_count[g_touch_button_index];
        p_instance_ctrl->binfo.p_drift_buf   = &g_touch_button_drift_buf[g_touch_button_index];
        p_instance_ctrl->binfo.p_drift_count = &g_touch_button_drift_count[g_touch_button_index];
        p_instance_ctrl->binfo.p_threshold   = &g_touch_button_threshold[g_touch_button_index];
        p_instance_ctrl->binfo.p_hysteresis  = &g_touch_button_hysteresis[g_touch_button_index];
        g_touch_button_index                 =
            (uint8_t) (g_touch_button_index + p_instance_ctrl->p_touch_cfg->num_buttons);
    }

    if (0U == p_instance_ctrl->p_touch_cfg->on_freq)
    {
        *p_err = SSP_ERR_INVALID_ARGUMENT;
    }

    if (0U == p_instance_ctrl->p_touch_cfg->off_freq)
    {
        *p_err = SSP_ERR_INVALID_ARGUMENT;
    }

    if (0U != (uint16_t) p_instance_ctrl->p_touch_cfg->cancel_freq)
    {
        if (p_instance_ctrl->p_touch_cfg->cancel_freq < (uint16_t) p_instance_ctrl->p_touch_cfg->on_freq)
        {
            *p_err = SSP_ERR_INVALID_ARGUMENT;
        }
    }

    p_instance_ctrl->binfo.on_freq     = p_instance_ctrl->p_touch_cfg->on_freq;
    p_instance_ctrl->binfo.off_freq    = p_instance_ctrl->p_touch_cfg->off_freq;
    p_instance_ctrl->binfo.drift_freq  = p_instance_ctrl->p_touch_cfg->drift_freq;
    p_instance_ctrl->binfo.cancel_freq = p_instance_ctrl->p_touch_cfg->cancel_freq;

    for (id = (uint8_t) 0U; id < p_instance_ctrl->p_touch_cfg->num_buttons; id++)
    {
        if (p_instance_ctrl->p_touch_cfg->p_buttons[id].threshold <
            p_instance_ctrl->p_touch_cfg->p_buttons[id].hysteresis)
        {
            *p_err = SSP_ERR_INVALID_ARGUMENT;
        }

        *(p_instance_ctrl->binfo.p_reference + id)   = 0U;
        *(p_instance_ctrl->binfo.p_on_count + id)    = 0U;
        *(p_instance_ctrl->binfo.p_off_count + id)   = 0U;
        *(p_instance_ctrl->binfo.p_drift_buf + id)   = 0UL;
        *(p_instance_ctrl->binfo.p_drift_count + id) = 0U;
        *(p_instance_ctrl->binfo.p_threshold + id)   = p_instance_ctrl->p_touch_cfg->p_buttons[id].threshold;
        *(p_instance_ctrl->binfo.p_hysteresis + id)  = p_instance_ctrl->p_touch_cfg->p_buttons[id].hysteresis;
    }
}

/*******************************************************************************************************************//**
 * Decode and drift the sensor data to get the button status.
 *
 * @param[in,out] p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in]     data              Pointer to sensor values as scanned by the CTSU
 * @param[out]    p_button_status   Pointer to button status
 **********************************************************************************************************************/
static void touch_button_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                   uint16_t                      * const data,
                                   uint64_t                      * const p_button_status)
{
    uint16_t sensor_val = (uint16_t) 0U;
    uint8_t  button_id;

    for (button_id = (uint8_t) 0U; button_id < p_instance_ctrl->p_touch_cfg->num_buttons; button_id++)
    {
 #if (CTSU_CFG_NUM_SELF_ELEMENTS != 0)
        if (CTSU_MODE_SELF_MULTI_SCAN == p_instance_ctrl->p_ctsu_instance->p_cfg->md)
        {
            sensor_val = *(data + p_instance_ctrl->p_touch_cfg->p_buttons[button_id].elem_index);
        }
 #endif
 #if (CTSU_CFG_NUM_MUTUAL_ELEMENTS != 0)
        if (CTSU_MODE_MUTUAL_FULL_SCAN == p_instance_ctrl->p_ctsu_instance->p_cfg->md)
        {
            /* The value of Primary count minus secondary count */
            sensor_val = (uint16_t) (*(data + (p_instance_ctrl->p_touch_cfg->p_buttons[button_id].elem_index * 2U) + 1U) -
                                     *(data + (p_instance_ctrl->p_touch_cfg->p_buttons[button_id].elem_index * 2U)));
        }
 #endif
        if (0U == (*(p_instance_ctrl->binfo.p_reference + button_id)))
        {
            *(p_instance_ctrl->binfo.p_reference + button_id) = sensor_val;
        }
        else
        {
            /* Create button status */
 #if (CTSU_CFG_NUM_SELF_ELEMENTS != 0)
            if (CTSU_MODE_SELF_MULTI_SCAN == p_instance_ctrl->p_ctsu_instance->p_cfg->md)
            {
                touch_button_self_decode(&p_instance_ctrl->binfo, sensor_val, button_id);
            }
 #endif
 #if (CTSU_CFG_NUM_MUTUAL_ELEMENTS != 0)
            if (CTSU_MODE_MUTUAL_FULL_SCAN == p_instance_ctrl->p_ctsu_instance->p_cfg->md)
            {
                touch_button_mutual_decode(&p_instance_ctrl->binfo, sensor_val, button_id);
            }
 #endif
            touch_button_drift(&p_instance_ctrl->binfo, sensor_val, button_id);
        }
    }

    /** status is 64-bitmap */
    *p_button_status = p_instance_ctrl->binfo.status;
}

 #if (CTSU_CFG_NUM_SELF_ELEMENTS != 0)

/***********************************************************************************************************************
 * Function Name: touch_button_self_decode
 * Description  : Self Touch Button decoding
 * Arguments    : sf_touch_ctsu_button_info_t * p_binfo   : Pointer to Button Information structure
 *              : uint16_t                      value     : Sensor value from CTSU
 *              : uint8_t                       button_id : Button ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_button_self_decode (sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id)
{
    uint32_t threshold;
    uint16_t threshold_sub_hys;

    threshold = (uint32_t) (*(p_binfo->p_reference + button_id) + *(p_binfo->p_threshold + button_id));
    if (TOUCH_COUNT_MAX < threshold)
    {
        return;
    }

    threshold_sub_hys = (uint16_t) (threshold - (*(p_binfo->p_hysteresis + button_id)));

    /* threshold_sub_hys < scan value = Touch */
    if (threshold < value)
    {
        touch_button_on(p_binfo, value, button_id);
    }
    else if (threshold_sub_hys > value)
    {
        touch_button_off(p_binfo, button_id);
    }
    else
    {
        /* Do nothing during hysteresis */
    }
}

 #endif

 #if (CTSU_CFG_NUM_MUTUAL_ELEMENTS != 0)

/***********************************************************************************************************************
 * Function Name: touch_button_mutual_decode
 * Description  : Mutual Touch Button decoding
 * Arguments    : sf_touch_ctsu_button_info_t * p_binfo   : Pointer to Button Information structure
 *              : uint16_t                      value     : Sensor value from CTSU
 *              : uint8_t                       button_id : Button ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_button_mutual_decode (sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id)
{
    uint16_t threshold;
    uint32_t threshold_add_hys;

    if (*(p_binfo->p_reference + button_id) > *(p_binfo->p_threshold + button_id))
    {
        threshold = (uint16_t) (*(p_binfo->p_reference + button_id) - *(p_binfo->p_threshold + button_id));
    }
    else
    {
        return;
    }

    /* get current threshold_add_hys */
    threshold_add_hys = (uint32_t) (threshold + (*(p_binfo->p_hysteresis + button_id)));
    if (TOUCH_COUNT_MAX < threshold_add_hys) /* error process (touch_cnt is 16bit) */
    {
        return;
    }

    /* threshold_add_hys > scan value = Touch */
    if (threshold > value)
    {
        touch_button_on(p_binfo, value, button_id);
    }
    else if (threshold_add_hys < value)
    {
        touch_button_off(p_binfo, button_id);
    }
    else
    {
        /* Do nothing during hysteresis */
    }
}                                      /* End of function touch_button_decode() */

 #endif

/***********************************************************************************************************************
 * Function Name: touch_button_on
 * Description  : Touch Button ON judge process
 * Arguments    : sf_touch_ctsu_button_info_t * p_binfo   : Pointer to Button Information structure
 *              : uint16_t                      value     : Sensor value from CTSU
 *              : uint8_t                       button_id : Button ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_button_on (sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id)
{
    *(p_binfo->p_off_count + button_id) = 0U; /* non_touch count reset */

    /* ===== touch ON result ===== */
    if (p_binfo->on_freq <= (*(p_binfo->p_on_count + button_id)))
    {
        p_binfo->status |= ((uint64_t) 1U << button_id);
    }
    else
    {
        (*(p_binfo->p_on_count + button_id))++;
    }

    /* ===== The reset judgment processing at the time of continuation on ===== */
    if (p_binfo->cancel_freq > p_binfo->on_freq)
    {
        /* If reaching max_on_threshold, it makes result off and it revises a drift. */
        if (p_binfo->cancel_freq <= (*(p_binfo->p_on_count + button_id)))
        {
            p_binfo->status &= ~((uint64_t) 1U << button_id);
            *(p_binfo->p_on_count + button_id)  = 0U;
            *(p_binfo->p_reference + button_id) = value;
        }
        else
        {
            (*(p_binfo->p_on_count + button_id))++;
        }
    }
}                                      /* End of function touch_button_on() */

/***********************************************************************************************************************
 * Function Name: touch_button_off
 * Description  : Touch Button OFF judge process
 * Arguments    : sf_touch_ctsu_button_info_t * p_binfo   : Pointer to Button Information structure
 *              : uint16_t                      value     : Sensor value from CTSU
 *              : uint8_t                       button_id : Button ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_button_off (sf_touch_ctsu_button_info_t * p_binfo, uint8_t button_id)
{
    *(p_binfo->p_on_count + button_id) = 0U; /* touch count reset */

    /* ===== touch OFF result ===== */
    if (p_binfo->off_freq <= (*(p_binfo->p_off_count + button_id)))
    {
        p_binfo->status &= ~((uint64_t) 1U << button_id);
    }
    else
    {
        (*(p_binfo->p_off_count + button_id))++;
    }
}                                      /* End of function touch_button_off() */

/***********************************************************************************************************************
 * Function Name: touch_button_drift
 * Description  : Touch Button drift process
 * Arguments    : sf_touch_ctsu_button_info_t * p_binfo   : Pointer to Button Information structure
 *              : uint16_t                      value     : Sensor value from CTSU
 *              : uint8_t                       button_id : Button ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_button_drift (sf_touch_ctsu_button_info_t * p_binfo, uint16_t value, uint8_t button_id)
{
    if (0U != p_binfo->drift_freq)
    {
        /* In case of doing drift correction being and moreover On/Off judgment result 1=OFF */
        if (0U == (p_binfo->status & ((uint64_t) 1U << button_id)))
        {
            /* It is an addition for the drift correction average calculation */
            *(p_binfo->p_drift_buf + button_id) += value;

            /* Drift correction counter's being incremented */
            (*(p_binfo->p_drift_count + button_id))++;

            if ((*(p_binfo->p_drift_count + button_id)) >= p_binfo->drift_freq)
            {
                /* If reaching the correction number of times */
                uint16_t * p_ref = (p_binfo->p_reference + button_id);
                *p_ref = (uint16_t) (*(p_binfo->p_drift_buf + button_id) / p_binfo->drift_freq);

                /* To REF of the average */
                *(p_binfo->p_drift_buf + button_id) = 0UL;

                /* Work clear */
                *(p_binfo->p_drift_count + button_id) = 0U;
            }
        }
        else
        {
            /* To REF of the average */
            *(p_binfo->p_drift_buf + button_id) = 0UL;

            /* Work clear */
            *(p_binfo->p_drift_count + button_id) = 0U;
        }
    }
}

#endif

#if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)

/*******************************************************************************************************************//**
 * Initialize the slider instance.
 *
 * @param[in,out] p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[out]    p_err             Pointer to error code
 **********************************************************************************************************************/
static void touch_slider_initialize (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, ssp_err_t * const p_err)
{
    uint8_t num = (uint8_t) SF_TOUCH_CTSU_CFG_NUM_SLIDERS;
    uint8_t id;

    if (NULL == p_instance_ctrl->p_touch_cfg->p_sliders)
    {
        return;
    }

    if (num >= g_touch_slider_index)
    {
        p_instance_ctrl->sinfo.p_position  = &g_touch_slider_position[g_touch_slider_index];
        p_instance_ctrl->sinfo.p_threshold = &g_touch_slider_threshold[g_touch_slider_index];
        g_touch_slider_index = (uint8_t) (g_touch_slider_index + p_instance_ctrl->p_touch_cfg->num_sliders);
    }

    for (id = (uint8_t) 0U; id < p_instance_ctrl->p_touch_cfg->num_sliders; id++)
    {
        if ((TOUCH_SLIDER_ELEMENTS_MIN > p_instance_ctrl->p_touch_cfg->p_sliders[id].num_elements) ||
            (TOUCH_SLIDER_ELEMENTS_MAX < p_instance_ctrl->p_touch_cfg->p_sliders[id].num_elements))
        {
            *p_err = SSP_ERR_INVALID_ARGUMENT;
        }

        *(p_instance_ctrl->sinfo.p_threshold + id) = p_instance_ctrl->p_touch_cfg->p_sliders[id].threshold;
    }
}

/*******************************************************************************************************************//**
 * Decode the sensor data to get the slider position.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in]     data              Pointer to sensor values as scanned by the CTSU
 * @param[out]    p_slider_position Pointer to slider position
 **********************************************************************************************************************/
static void touch_slider_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                   uint16_t                      * const data,
                                   uint16_t                      *       p_slider_position)
{
    const sf_touch_ctsu_slider_cfg_t * p_slider;
    uint16_t sensor_val = (uint16_t) 0U;
    uint8_t  slider_id;
    uint16_t slider_data[TOUCH_SLIDER_ELEMENTS_MAX] = {0U};
    uint8_t  element_id;

    /* Create slider position */
    for (slider_id = (uint8_t) 0U; slider_id < p_instance_ctrl->p_touch_cfg->num_sliders; slider_id++)
    {
        p_slider = (p_instance_ctrl->p_touch_cfg->p_sliders + slider_id);
        for (element_id = (uint8_t) 0U; element_id < (uint8_t) p_slider->num_elements; element_id++)
        {
            sensor_val              = *(data + p_slider->p_elem_index[element_id]);
            slider_data[element_id] = sensor_val;
        }

        touch_slider_decode(&p_instance_ctrl->sinfo, slider_data, (uint8_t) p_slider->num_elements, slider_id);

        *p_slider_position = *(p_instance_ctrl->sinfo.p_position + slider_id);
        p_slider_position++;
    }
}

/***********************************************************************************************************************
 * Function Name: touch_slider_decode
 * Description  : Slider decode function
 * Arguments    : sf_touch_ctsu_slider_info_t * p_sinfo      : Pointer to Slider Information structure
 *              : uint16_t                    * slider_data  : Pointer to Slider data array
 *              : uint8_t                       num_elements : Number of element on slider
 *              : uint8_t                       slider_id    : Slider ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_slider_decode (sf_touch_ctsu_slider_info_t * p_sinfo, uint16_t * slider_data, uint8_t num_elements,
                                 uint8_t slider_id)
{
    uint8_t  loop;
    uint8_t  max_data_num;
    uint16_t d1;
    uint16_t d2;
    uint16_t d3;
    uint16_t slider_rpos;
    uint16_t resol_plus;
    uint16_t dsum;

    if (num_elements < (uint8_t) 3U)
    {
        return;
    }

    /* Search max data in slider */
    max_data_num = (uint8_t) 0U;
    for (loop = (uint8_t) 0U; loop < (num_elements - 1U); loop++)
    {
        if (slider_data[max_data_num] < slider_data[loop + 1U])
        {
            max_data_num = (uint8_t) (loop + 1U);
        }
    }

    /* Array making for slider operation-------------*/
    /*     |    Maximum change CH_No -----> Array"0"    */
    /*     |    Maximum change CH_No + 1 -> Array"2"    */
    /*     |    Maximum change CH_No - 1 -> Array"1"    */
    if (0U == max_data_num)
    {
        d1 = (uint16_t) (slider_data[0] - slider_data[2]);
        d2 = (uint16_t) (slider_data[0] - slider_data[1]);
    }
    else if ((num_elements - 1U) == max_data_num)
    {
        d1 = (uint16_t) (slider_data[num_elements - 1U] - slider_data[num_elements - 2U]);
        d2 = (uint16_t) (slider_data[num_elements - 1U] - slider_data[num_elements - 3U]);
    }
    else
    {
        d1 = (uint16_t) (slider_data[max_data_num] - slider_data[max_data_num - 1U]);
        d2 = (uint16_t) (slider_data[max_data_num] - slider_data[max_data_num + 1U]);
    }

    dsum = (uint16_t) (d1 + d2);

    /* Constant decision for operation of angle of slider */
    /* Scale results to be 0-TOUCH_SLIDER_RESOLUTION */
    if (dsum > *(p_sinfo->p_threshold + slider_id))
    {
        if (0U == d1)
        {
            d1 = (uint16_t) 1U;
        }

        /* x : y = d1 : d2 */
        d3 = (uint16_t) (TOUCH_DECIMAL_POINT_PRECISION + ((d2 * TOUCH_DECIMAL_POINT_PRECISION) / d1));

        slider_rpos = (uint16_t) (((TOUCH_DECIMAL_POINT_PRECISION * TOUCH_SLIDER_RESOLUTION) / d3) +
                                  (TOUCH_SLIDER_RESOLUTION * max_data_num));

        resol_plus = (uint16_t) (TOUCH_SLIDER_RESOLUTION * (num_elements - 1U));

        touch_slider_rpos_calc(&slider_rpos, resol_plus, num_elements);
    }
    else
    {
        slider_rpos = TOUCH_OFF_VALUE;
    }

    *(p_sinfo->p_position + slider_id) = slider_rpos;
}                                      /* End of function touch_slider_decode() */

/*******************************************************************************************************************//**
 * Calculates the slider position.
 *
 * @param[in,out] p_slider_rpos     Pointer to slider position
 * @param[in]     resol_plus        Slider resolution
 * @param[in]     num_elements      Number of element on slider
 **********************************************************************************************************************/
static void touch_slider_rpos_calc (uint16_t * const p_slider_rpos, uint16_t resol_plus, uint8_t num_elements)
{
    uint16_t slider_rpos = *p_slider_rpos;

    if (0U == slider_rpos)
    {
        slider_rpos = (uint16_t) 1U;
    }
    else if (slider_rpos >= resol_plus)
    {
        slider_rpos = (uint16_t) (((slider_rpos - resol_plus) * 2) + resol_plus);
        if (slider_rpos > (TOUCH_SLIDER_RESOLUTION * num_elements))
        {
            slider_rpos = TOUCH_SLIDER_RESOLUTION;
        }
        else
        {
            slider_rpos = (uint16_t) (slider_rpos / num_elements);
        }
    }
    else if (slider_rpos <= TOUCH_SLIDER_RESOLUTION)
    {
        if (slider_rpos < (TOUCH_SLIDER_RESOLUTION / 2))
        {
            slider_rpos = (uint16_t) 1U;
        }
        else
        {
            slider_rpos = (uint16_t) (slider_rpos - (TOUCH_SLIDER_RESOLUTION / 2));
            if (0U == slider_rpos)
            {
                slider_rpos = (uint16_t) 1U;
            }
            else
            {
                slider_rpos = (uint16_t) ((slider_rpos * 2) / num_elements);
            }
        }
    }
    else
    {
        slider_rpos = (uint16_t) (slider_rpos / num_elements);
    }

    *p_slider_rpos = slider_rpos;
}

#endif                                 // SLIDER_USE

#if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)

/*******************************************************************************************************************//**
 * Initialize the wheel instance.
 *
 * @param[in,out] p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[out]    p_err             Pointer to error code
 **********************************************************************************************************************/
static void touch_wheel_initialize (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, ssp_err_t * const p_err)
{
    uint8_t num = (uint8_t) SF_TOUCH_CTSU_CFG_NUM_WHEELS;
    uint8_t id;

    if (NULL == p_instance_ctrl->p_touch_cfg->p_wheels)
    {
        return;
    }

    if (num >= g_touch_wheel_index)
    {
        p_instance_ctrl->winfo.p_position  = &g_touch_wheel_position[g_touch_wheel_index];
        p_instance_ctrl->winfo.p_threshold = &g_touch_wheel_threshold[g_touch_wheel_index];
        g_touch_wheel_index = (uint8_t) (g_touch_wheel_index + p_instance_ctrl->p_touch_cfg->num_wheels);
    }

    for (id = (uint8_t) 0U; id < p_instance_ctrl->p_touch_cfg->num_wheels; id++)
    {
        if ((TOUCH_WHEEL_ELEMENTS_LARGE != p_instance_ctrl->p_touch_cfg->p_wheels[id].num_elements) &&
            (TOUCH_WHEEL_ELEMENTS_SMALL != p_instance_ctrl->p_touch_cfg->p_wheels[id].num_elements))
        {
            *p_err = SSP_ERR_INVALID_ARGUMENT;
        }

        *(p_instance_ctrl->winfo.p_threshold + id) = p_instance_ctrl->p_touch_cfg->p_wheels[id].threshold;
    }
}

/*******************************************************************************************************************//**
 * Decode the sensor data to get the wheel position.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in]     data              Pointer to sensor values as scanned by the CTSU
 * @param[out]    p_wheel_position  Pointer to wheel position
 **********************************************************************************************************************/
static void touch_wheel_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                  uint16_t                      * const data,
                                  uint16_t                      *       p_wheel_position)
{
    const sf_touch_ctsu_wheel_cfg_t * p_wheel;
    uint16_t sensor_val = (uint16_t) 0U;
    uint8_t  wheel_id;
    uint16_t wheel_data[TOUCH_WHEEL_ELEMENTS_LARGE] = {0U};
    uint8_t  element_id;

    /* Create wheel position */
    for (wheel_id = (uint8_t) 0U; wheel_id < p_instance_ctrl->p_touch_cfg->num_wheels; wheel_id++)
    {
        p_wheel = (p_instance_ctrl->p_touch_cfg->p_wheels + wheel_id);
        for (element_id = (uint8_t) 0U; element_id < (uint8_t) p_wheel->num_elements; element_id++)
        {
            sensor_val             = *(data + p_wheel->p_elem_index[element_id]);
            wheel_data[element_id] = sensor_val;
        }

        touch_wheel_decode(&p_instance_ctrl->winfo, wheel_data, (uint8_t) p_wheel->num_elements, wheel_id);

        *p_wheel_position = *(p_instance_ctrl->winfo.p_position + wheel_id);
        p_wheel_position++;
    }
}

/***********************************************************************************************************************
 * Function Name: touch_wheel_decode
 * Description  : Wheel Decode function
 * Arguments    : sf_touch_ctsu_wheel_info_t * p_sinfo      : Pointer to Wheel Information structure
 *              : uint16_t                   * wheel_data   : Pointer to Wheel data array
 *              : uint8_t                      num_elements : Number of element on wheel
 *              : uint8_t                      wheel_id     : Wheel ID
 * Return Value : None
 ***********************************************************************************************************************/
static void touch_wheel_decode (sf_touch_ctsu_wheel_info_t * p_winfo, uint16_t * wheel_data, uint8_t num_elements,
                                uint8_t wheel_id)
{
    uint8_t  loop;
    uint8_t  max_data_num;
    uint16_t d1;
    uint16_t d2;
    uint16_t d3;
    uint16_t wheel_rpos;
    uint16_t dsum;
    uint16_t unit;

    if (num_elements < (uint8_t) 3U)
    {
        return;
    }

    /* Search max data in slider */
    max_data_num = (uint8_t) 0U;
    for (loop = (uint8_t) 0U; loop < (num_elements - 1U); loop++)
    {
        if (wheel_data[max_data_num] < wheel_data[loop + 1U])
        {
            max_data_num = (uint8_t) (loop + 1U);
        }
    }

    /* Array making for wheel operation          */
    /*    Maximum change CH_No -----> Array"0"    */
    /*    Maximum change CH_No + 1 -> Array"2"    */
    /*    Maximum change CH_No - 1 -> Array"1"    */
    if (0U == max_data_num)
    {
        d1 = (uint16_t) (wheel_data[0] - wheel_data[num_elements - 1U]);
        d2 = (uint16_t) (wheel_data[0] - wheel_data[1]);
    }
    else if ((num_elements - 1U) == max_data_num)
    {
        d1 = (uint16_t) (wheel_data[num_elements - 1U] - wheel_data[num_elements - 2U]);
        d2 = (uint16_t) (wheel_data[num_elements - 1U] - wheel_data[0]);
    }
    else
    {
        d1 = (uint16_t) (wheel_data[max_data_num] - wheel_data[max_data_num - 1U]);
        d2 = (uint16_t) (wheel_data[max_data_num] - wheel_data[max_data_num + 1U]);
    }

    dsum = (uint16_t) (d1 + d2);

    if (0U == d1)
    {
        d1 = (uint16_t) 1U;
    }

    /* Constant decision for operation of angle of wheel    */
    if (dsum > *(p_winfo->p_threshold + wheel_id))
    {
        d3 = (uint16_t) (TOUCH_DECIMAL_POINT_PRECISION + ((d2 * TOUCH_DECIMAL_POINT_PRECISION) / d1));

        unit       = (uint16_t) (TOUCH_WHEEL_RESOLUTION / num_elements);
        wheel_rpos = (uint16_t) (((unit * TOUCH_DECIMAL_POINT_PRECISION) / d3) + (unit * max_data_num));

        touch_wheel_rpos_calc(&wheel_rpos);
    }
    else
    {
        wheel_rpos = TOUCH_OFF_VALUE;
    }

    *(p_winfo->p_position + wheel_id) = wheel_rpos;
}                                      /* End of function touch_wheel_decode() */

/*******************************************************************************************************************//**
 * Calculates the wheel position.
 *
 * @param[in,out] p_wheel_rpos      Pointer to wheel position
 **********************************************************************************************************************/
static void touch_wheel_rpos_calc (uint16_t * const p_wheel_rpos)
{
    uint16_t wheel_rpos = *p_wheel_rpos;

    /* Angle division output */
    /* diff_angle_ch = 0 -> 359 ------ diff_angle_ch output 1 to 360 */
    if (0U == wheel_rpos)
    {
        wheel_rpos = TOUCH_WHEEL_RESOLUTION;
    }
    else if ((TOUCH_WHEEL_RESOLUTION + 1) < wheel_rpos)
    {
        wheel_rpos = (uint16_t) 1U;
    }
    else
    {
        /* Do Nothing */
    }

    *p_wheel_rpos = wheel_rpos;
}

#endif

#if SF_TOUCH_CTSU_CFG_MONITOR_ENABLE

/*******************************************************************************************************************//**
 * Gets the monitor data.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in]     data              Pointer to sensor values as scanned by the CTSU
 **********************************************************************************************************************/
static void touch_monitor_data_get (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const data)
{
    uint16_t i;
    uint16_t index = (uint16_t) 0U;

 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)
   if (!g_touch_uart_transmit_flag && (p_instance_ctrl->p_touch_cfg->number == g_touch_uart_monitor_num))
   {
       /* Monitor Data Notification */
       g_touch_monitor_buf[index++] = TOUCH_UART_HEADER;
       g_touch_monitor_buf[index++] = TOUCH_UART_RESPONSE_MONITOR;
       g_touch_monitor_buf[index++] = (uint8_t) 0U; /* Temporarily input the size */
       g_touch_monitor_buf[index++] = (uint8_t) 0U; /* Temporarily input the size */
   }

   if (!g_touch_uart_transmit_flag &&
       ((p_instance_ctrl->p_touch_cfg->number == g_touch_uart_monitor_num) ||
        (TOUCH_UART_MONITOR_NONE == g_touch_uart_monitor_num)))
   {
       if (TOUCH_UART_MONITOR_NONE == g_touch_uart_monitor_num)
       {
           for (i = (uint16_t) 0U; i < p_instance_ctrl->p_touch_cfg->number; i++)
           {
               index = (uint16_t) (index + g_touch_monitor_size[i]);
           }
       }
       touch_monitor_buf_set(p_instance_ctrl, data, &index);
   }

   if (!g_touch_uart_transmit_flag && (p_instance_ctrl->p_touch_cfg->number == g_touch_uart_monitor_num))
   {
       g_touch_monitor_buf[index++] = TOUCH_UART_FOOTER;
       g_touch_monitor_buf[2]       = (uint8_t) (index);
       g_touch_monitor_buf[3]       = (uint8_t) (index >> 8);
       g_touch_uart_transmit_flag   = (uint8_t) 1U;
       gp_touch_uart_instance->p_api->write(gp_touch_uart_instance->p_ctrl,
                                            (uint8_t const *) g_touch_monitor_buf,
                                            (uint32_t) index);
   }
 #else
   for (i = (uint16_t) 0U; i < (uint16_t) p_instance_ctrl->p_touch_cfg->number; i++)
   {
       index = (uint16_t) (index + g_touch_monitor_size[i]);
   }
   touch_monitor_buf_set(p_instance_ctrl, data, &index);
 #endif
}

/*******************************************************************************************************************//**
 * Sets the monitor buffer.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in]     data              Pointer to sensor values as scanned by the CTSU
 * @param[in,out] p_index           Pointer to monitor buffer
 **********************************************************************************************************************/
static void touch_monitor_buf_set (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl,
                                   uint16_t                      * const data,
                                   uint16_t                      * const p_index)
{
    uint16_t i;
    uint16_t index       = *p_index;
    uint8_t  element_num = (uint8_t)  0U;

    g_touch_monitor_buf[index++] = g_touch_monitor_id;
    g_touch_monitor_buf[index++] = p_instance_ctrl->p_touch_cfg->number;
    if (CTSU_MODE_SELF_MULTI_SCAN == p_instance_ctrl->p_ctsu_instance->p_cfg->md)
    {
        g_touch_monitor_buf[index++] = (uint8_t) 0x00U;
        element_num = p_instance_ctrl->p_touch_cfg->p_ctsu_instance->p_cfg->num_rx;
        g_touch_monitor_buf[index++] = element_num;
        for (i = (uint16_t) 0U; i < (uint16_t) element_num; i++)
        {
            g_touch_monitor_buf[index++] = (uint8_t) (data[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (data[i] >> 8);
        }
    }
    else
    {
        g_touch_monitor_buf[index++] = (uint8_t) 0x01U;
        element_num = (uint8_t) (p_instance_ctrl->p_touch_cfg->p_ctsu_instance->p_cfg->num_rx *
                                 p_instance_ctrl->p_touch_cfg->p_ctsu_instance->p_cfg->num_tx);
        g_touch_monitor_buf[index++] = element_num;
        for (i = (uint16_t) 0U; i < (uint16_t) (element_num * 2U); i++)
        {
            g_touch_monitor_buf[index++] = (uint8_t) (data[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (data[i] >> 8);
        }
    }

 #if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
    touch_monitor_button(p_instance_ctrl, &index);
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
    touch_monitor_slider(p_instance_ctrl, &index);
 #endif
 #if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
    touch_monitor_wheel(p_instance_ctrl, &index);
 #endif
    g_touch_monitor_buf[index++] = g_touch_monitor_id;
    g_touch_monitor_id++;

    *p_index = index;
}

 #if (SF_TOUCH_CTSU_CFG_NUM_BUTTONS != 0)
/*******************************************************************************************************************//**
 * Gets the monitor data of buttons.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in,out] p_index           Pointer to monitor buffer
 **********************************************************************************************************************/
static void touch_monitor_button (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const p_index)
{
    uint8_t  i;
    uint16_t index = *p_index;

    if ((uint8_t) 0U < p_instance_ctrl->p_touch_cfg->num_buttons)
    {
        g_touch_monitor_buf[index++] = (uint8_t) 0x00U;
        g_touch_monitor_buf[index++] = p_instance_ctrl->p_touch_cfg->num_buttons;
        for (i = (uint8_t) 0U; i < p_instance_ctrl->p_touch_cfg->num_buttons; i++)
        {
            g_touch_monitor_buf[index++] = (uint8_t) ((p_instance_ctrl->binfo.status >> i) & (uint64_t) 0x01U);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->binfo.p_reference[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->binfo.p_reference[i] >> 8);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->binfo.p_threshold[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->binfo.p_threshold[i] >> 8);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->binfo.p_hysteresis[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->binfo.p_hysteresis[i] >> 8);
        }
    }

    *p_index = index;
}
 #endif

 #if (SF_TOUCH_CTSU_CFG_NUM_SLIDERS != 0)
/*******************************************************************************************************************//**
 * Gets the monitor data of sliders.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in,out] p_index           Pointer to monitor buffer
 **********************************************************************************************************************/
static void touch_monitor_slider (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const p_index)
{
    uint8_t  i;
    uint16_t index = *p_index;

    if ((uint8_t) 0U < p_instance_ctrl->p_touch_cfg->num_sliders)
    {
        g_touch_monitor_buf[index++] = (uint8_t) 0x01U;
        g_touch_monitor_buf[index++] = p_instance_ctrl->p_touch_cfg->num_sliders;
        for (i = (uint8_t) 0U; i < p_instance_ctrl->p_touch_cfg->num_sliders; i++)
        {
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->sinfo.p_position[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->sinfo.p_position[i] >> 8);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->sinfo.p_threshold[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->sinfo.p_threshold[i] >> 8);
        }
    }

    *p_index = index;
}
 #endif

 #if (SF_TOUCH_CTSU_CFG_NUM_WHEELS != 0)
/*******************************************************************************************************************//**
 * Gets the monitor data of wheels.
 *
 * @param[in]     p_instance_ctrl   Pointer to SF_TOUCH_CTSU control structure
 * @param[in,out] p_index           Pointer to monitor buffer
 **********************************************************************************************************************/
static void touch_monitor_wheel (sf_touch_ctsu_instance_ctrl_t * const p_instance_ctrl, uint16_t * const p_index)
{
    uint8_t  i;
    uint16_t index = *p_index;

    if ((uint8_t) 0U < p_instance_ctrl->p_touch_cfg->num_wheels)
    {
        g_touch_monitor_buf[index++] = (uint8_t) 0x02U;
        g_touch_monitor_buf[index++] = p_instance_ctrl->p_touch_cfg->num_wheels;
        for (i = (uint8_t) 0U; i < p_instance_ctrl->p_touch_cfg->num_wheels; i++)
        {
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->winfo.p_position[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->winfo.p_position[i] >> 8);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->winfo.p_threshold[i]);
            g_touch_monitor_buf[index++] = (uint8_t) (p_instance_ctrl->winfo.p_threshold[i] >> 8);
        }
    }

    *p_index = index;
}
 #endif

 #if (SF_TOUCH_CTSU_CFG_UART_MONITOR_SUPPORT == 1)

/***********************************************************************************************************************
 * Function Name: sf_touch_ctsu_uart_callback
 * Description  : QE UART callback function
 * Arguments    : uart_callback_args_t * p_args : callback parameters
 * Return Value : None
 ***********************************************************************************************************************/
void sf_touch_ctsu_uart_callback (uart_callback_args_t * p_args)
{
    uint16_t index;

    if (NULL == gp_touch_uart_instance)
    {
        return;
    }

    if (p_args->event == UART_EVENT_TX_DATA_EMPTY)
    {
        g_touch_uart_transmit_flag = (uint8_t) 0U;
    }
    else if (p_args->event == UART_EVENT_RX_COMPLETE)
    {
        if ((uint8_t) 1U == g_touch_uart_transmit_flag)
        {
            /* Abort while sending response */
            gp_touch_uart_instance->p_api->communicationAbort(gp_touch_uart_instance->p_ctrl, UART_DIR_TX);
            g_touch_uart_transmit_flag = (uint8_t) 0U;
        }

        /* Set fixed header */
        g_touch_monitor_buf[0] = TOUCH_UART_HEADER;

        /* Create response command */
        if ((g_touch_uart_rx_buf[0] == TOUCH_UART_HEADER) && (g_touch_uart_rx_buf[12] == TOUCH_UART_FOOTER))
        {
            g_touch_monitor_buf[1] = g_touch_uart_rx_buf[1] | TOUCH_UART_RESPONSE_BIT;
        }
        else
        {
            g_touch_monitor_buf[1] = g_touch_uart_rx_buf[1] | TOUCH_UART_RESPONSE_ERROR_BIT;
            g_touch_uart_rx_buf[1] = g_touch_monitor_buf[1];
        }

        /* Set same ID */
        g_touch_monitor_buf[4] = g_touch_uart_rx_buf[4];

        /* Set index, Fixed data up to index 4. After index 5, it depends on the command. */
        index = (uint16_t) 5U;

        touch_uart_command_check(&index);

        /* Set fixed footer */
        g_touch_monitor_buf[index++] = TOUCH_UART_FOOTER;

        /* Set data size */
        g_touch_monitor_buf[2] = (uint8_t) index;
        g_touch_monitor_buf[3] = (uint8_t) (index >> 8);

        /* Start transmission */
        g_touch_uart_transmit_flag = (uint8_t) 1U;
        gp_touch_uart_instance->p_api->write(gp_touch_uart_instance->p_ctrl,
                                             (uint8_t const *) g_touch_monitor_buf,
                                             (uint8_t) index);

        /* Restart reception */
        gp_touch_uart_instance->p_api->read(gp_touch_uart_instance->p_ctrl,
                                            (uint8_t const *) g_touch_uart_rx_buf,
                                            TOUCH_UART_RECIEVE_BUF_SIZE);
    }
    else
    {
        /* Do Nothing */
    }

    /* End user code. Do not edit comment generated here */
}

/*******************************************************************************************************************//**
 * Check and process UART commands.
 *
 * @param[in,out] p_index           Pointer to index of transmission buffer
 **********************************************************************************************************************/
static void touch_uart_command_check (uint16_t * const p_index)
{
    uint8_t  num;
    uint8_t  element;
    uint16_t write_data;
    uint16_t index = *p_index;

    if (g_touch_uart_rx_buf[1] == TOUCH_UART_COMMAND_START)
    {
        num = g_touch_uart_rx_buf[5];
        if (0U == ((uint32_t) (1UL << num) & g_touch_uart_open_bitmap))
        {
            /* Unopened methods generate errors */
            g_touch_monitor_buf[1] = g_touch_uart_rx_buf[1] | TOUCH_UART_RESPONSE_ERROR_BIT;
        }
        else
        {
            g_touch_uart_monitor_num = num;
        }

        g_touch_monitor_buf[index++] = (uint8_t) g_touch_uart_open_bitmap;
        g_touch_monitor_buf[index++] = (uint8_t) (g_touch_uart_open_bitmap >> 8);
        g_touch_monitor_buf[index++] = (uint8_t) (g_touch_uart_open_bitmap >> 16);
        g_touch_monitor_buf[index++] = (uint8_t) (g_touch_uart_open_bitmap >> 24);
    }
    else if (g_touch_uart_rx_buf[1] == TOUCH_UART_COMMAND_STOP)
    {
        g_touch_uart_monitor_num = TOUCH_UART_MONITOR_NONE;
    }
    else if ((g_touch_uart_rx_buf[1] == TOUCH_UART_COMMAND_READ) ||
             (g_touch_uart_rx_buf[1] == TOUCH_UART_COMMAND_WRITE))
    {
        num     = g_touch_uart_rx_buf[5];
        element = g_touch_uart_rx_buf[7];

        if (0U == ((uint32_t) (1UL << num) & g_touch_uart_open_bitmap))
        {
            /* Unopened methods generate errors */
            g_touch_monitor_buf[1] = g_touch_uart_rx_buf[1] | TOUCH_UART_RESPONSE_ERROR_BIT;
        }
        else
        {
            if (g_touch_uart_rx_buf[1] == TOUCH_UART_COMMAND_READ)
            {
                touch_uart_command_read(&index, num, element);
            }
            else
            {
                write_data = (uint16_t) ((uint16_t) g_touch_uart_rx_buf[9] << 8);
                write_data = (uint16_t) (write_data | (uint16_t) g_touch_uart_rx_buf[8]);
                touch_uart_command_write_info(num, element, write_data);
                touch_uart_command_write_ctrl(num, element, write_data);
            }
        }
    }
    else if (g_touch_uart_rx_buf[1] == TOUCH_UART_COMMAND_VERSION)
    {
        g_touch_monitor_buf[index++] = TOUCH_UART_VERSION_MINOR;
        g_touch_monitor_buf[index++] = TOUCH_UART_VERSION_MAJOR;
    }
    else
    {
        /* Do Nothing */
    }

    *p_index = index;
}

/*******************************************************************************************************************//**
 * Process read command.
 *
 * @param[in,out] p_index           Pointer to index of transmission buffer
 * @param[in]     num               SF_TOUCH_CTSU control structure number
 * @param[in]     element           Element number
 **********************************************************************************************************************/
static void touch_uart_command_read (uint16_t * const p_index, uint8_t num, uint8_t element)
{
    ctsu_instance_ctrl_t * p_ctsu_ctrl;
    uint16_t               ctsuso;
    uint8_t                ctsusdpa;
    uint8_t                ctsusnum;
    uint16_t             * p_ctsuso;
    uint16_t             * p_ctsusdpa;
    uint16_t             * p_ctsusnum;
    uint16_t               index = *p_index;

    p_ctsu_ctrl = (ctsu_instance_ctrl_t *) gp_touch_ctrl_list[num]->p_ctsu_instance->p_ctrl;
    p_ctsuso   = &(p_ctsu_ctrl->p_ctsuwr[element].ctsuso0);
    p_ctsusnum = &(p_ctsu_ctrl->p_ctsuwr[element].ctsuso0);
    p_ctsusdpa = &(p_ctsu_ctrl->p_ctsuwr[element].ctsuso1);
    ctsuso   = (uint16_t) (*p_ctsuso & TOUCH_UART_CTSUSO_MASK);
    ctsusnum = (uint8_t) ((*p_ctsusnum >> TOUCH_UART_CTSUSNUM_SHIFT) & TOUCH_UART_CTSUSNUM_MASK);
    ctsusdpa = (uint8_t) ((*p_ctsusdpa >> TOUCH_UART_CTSUSDPA_SHIFT) & TOUCH_UART_CTSUSDPA_MASK);

    /* Drift Correction */
    g_touch_monitor_buf[index++] = (uint8_t) (gp_touch_ctrl_list[num]->binfo.drift_freq);
    g_touch_monitor_buf[index++] = (uint8_t) (gp_touch_ctrl_list[num]->binfo.drift_freq >> 8);

    /* Long Press Cancel */
    g_touch_monitor_buf[index++] = (uint8_t) (gp_touch_ctrl_list[num]->binfo.cancel_freq);
    g_touch_monitor_buf[index++] = (uint8_t) (gp_touch_ctrl_list[num]->binfo.cancel_freq >> 8);

    /* Positive Noise Filter */
    g_touch_monitor_buf[index++] = gp_touch_ctrl_list[num]->binfo.on_freq;
    g_touch_monitor_buf[index++] = (uint8_t) 0x00U;

    /* Negative Noise Filter */
    g_touch_monitor_buf[index++] = gp_touch_ctrl_list[num]->binfo.off_freq;
    g_touch_monitor_buf[index++] = (uint8_t) 0x00U;

    /* Depth of Moving Average Filter */
    g_touch_monitor_buf[index++] = (uint8_t) (p_ctsu_ctrl->num_moving_average);
    g_touch_monitor_buf[index++] = (uint8_t) (p_ctsu_ctrl->num_moving_average >> 8);

    /* CTSUSO (element) */
    g_touch_monitor_buf[index++] = (uint8_t) (ctsuso);
    g_touch_monitor_buf[index++] = (uint8_t) (ctsuso >> 8);

    /* CTSUSNUM (element) */
    g_touch_monitor_buf[index++] = ctsusnum;

    /* CTSUSDPA (element) */
    g_touch_monitor_buf[index++] = ctsusdpa;

    *p_index = index;
}

/*******************************************************************************************************************//**
 * Process write command. (Information data)
 *
 * @param[in]     num               SF_TOUCH_CTSU control structure number
 * @param[in]     element           Element number
 * @param[in]     write_data        Write data
 **********************************************************************************************************************/
static void touch_uart_command_write_info (uint8_t num, uint8_t element, uint16_t write_data)
{
    switch (g_touch_uart_rx_buf[6]) /* data type */
    {
        case TOUCH_UART_WRITE_DRIFT:
        {
            gp_touch_ctrl_list[num]->binfo.drift_freq = write_data;
            break;
        }

        case TOUCH_UART_WRITE_CANCEL:
        {
            gp_touch_ctrl_list[num]->binfo.cancel_freq = write_data;
            break;
        }

        case TOUCH_UART_WRITE_POSITIVE:
        {
            gp_touch_ctrl_list[num]->binfo.on_freq = (uint8_t) write_data;
            break;
        }

        case TOUCH_UART_WRITE_NEGATIVE:
        {
            gp_touch_ctrl_list[num]->binfo.off_freq = (uint8_t) write_data;
            break;
        }

        case TOUCH_UART_WRITE_THRESHOLD:
        {
            gp_touch_ctrl_list[num]->binfo.p_threshold[element] = write_data;
            break;
        }

        case TOUCH_UART_WRITE_HYSTERESIS:
        {
            gp_touch_ctrl_list[num]->binfo.p_hysteresis[element] = write_data;
            break;
        }

        case TOUCH_UART_WRITE_THRESH_SLDR:
        {
            gp_touch_ctrl_list[num]->sinfo.p_threshold[element] = write_data;
            break;
        }

        case TOUCH_UART_WRITE_THRESH_WHEL:
        {
            gp_touch_ctrl_list[num]->winfo.p_threshold[element] = write_data;
            break;
        }

        default:
        {
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Process write command. (Control data)
 *
 * @param[in]     num               SF_TOUCH_CTSU control structure number
 * @param[in]     element           Element number
 * @param[in]     write_data        Write data
 **********************************************************************************************************************/
static void touch_uart_command_write_ctrl (uint8_t num, uint8_t element, uint16_t write_data)
{
    ctsu_instance_ctrl_t * p_ctsu_ctrl;
    uint16_t             * p_ctsuso;
    uint16_t             * p_ctsusdpa;
    uint16_t             * p_ctsusnum;

    switch (g_touch_uart_rx_buf[6]) /* data type */
    {
        case TOUCH_UART_WRITE_MOVING_AVG:
        {
            p_ctsu_ctrl = (ctsu_instance_ctrl_t *) gp_touch_ctrl_list[num]->p_ctsu_instance->p_ctrl;
            p_ctsu_ctrl->num_moving_average = write_data;
            break;
        }

        case TOUCH_UART_WRITE_CTSUSO:
        {
            p_ctsu_ctrl = (ctsu_instance_ctrl_t *) gp_touch_ctrl_list[num]->p_ctsu_instance->p_ctrl;
            p_ctsuso    = &(p_ctsu_ctrl->p_ctsuwr[element].ctsuso0);
            *p_ctsuso  &= (uint16_t) (~TOUCH_UART_CTSUSO_MASK);
            *p_ctsuso  |= write_data;
            break;
        }

        case TOUCH_UART_WRITE_CTSUSNUM:
        {
            p_ctsu_ctrl  = (ctsu_instance_ctrl_t *) gp_touch_ctrl_list[num]->p_ctsu_instance->p_ctrl;
            p_ctsusnum   = &(p_ctsu_ctrl->p_ctsuwr[element].ctsuso0);
            *p_ctsusnum &= (uint16_t) (~(TOUCH_UART_CTSUSNUM_MASK << TOUCH_UART_CTSUSNUM_SHIFT));
            *p_ctsusnum |= (uint16_t) (write_data << TOUCH_UART_CTSUSNUM_SHIFT);
            break;
        }

        case TOUCH_UART_WRITE_CTSUSDPA:
        {
            p_ctsu_ctrl  = (ctsu_instance_ctrl_t *) gp_touch_ctrl_list[num]->p_ctsu_instance->p_ctrl;
            p_ctsusdpa   = &(p_ctsu_ctrl->p_ctsuwr[element].ctsuso1);
            *p_ctsusdpa &= (uint16_t) (~(TOUCH_UART_CTSUSDPA_MASK << TOUCH_UART_CTSUSDPA_SHIFT));
            *p_ctsusdpa |= (uint16_t) (write_data << TOUCH_UART_CTSUSDPA_SHIFT);
            break;
        }

        default:
        {
            break;
        }
    }
}

 #endif
#endif
