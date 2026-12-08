/*
 * SPDX-FileCopyrightText: 2016 Leon George
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_cc26xx_cc13xx_definitions
 * @{
 *
 * @file
 * @brief           CC26xx/CC13xx CCFG register definitions
 */

#include <cc26xx_cc13xx.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   CCFG registers
 */
typedef struct {
    reg32_t EXT_LF_CLK;         /**< External LF clock configuration */
    reg32_t MODE_CONF_1;        /**< Mode configuration 1 */
    reg32_t SIZE_AND_DIS_FLAGS; /**< CCFG size and disable flags */
    reg32_t MODE_CONF;          /**< Mode configuration 0 */
    reg32_t VOLT_LOAD_0;        /**< Voltage load 0 */
    reg32_t VOLT_LOAD_1;        /**< Voltage load 1 */
    reg32_t RTC_OFFSET;         /**< Real time clock offset */
    reg32_t FREQ_OFFSET;        /**< Frequency offset */
    reg32_t IEEE_MAC_0;         /**< IEEE MAC address 0 */
    reg32_t IEEE_MAC_1;         /**< IEEE MAC address 1 */
    reg32_t IEEE_BLE_0;         /**< IEEE BLE address 0 */
    reg32_t IEEE_BLE_1;         /**< IEEE BLE address 1 */
    reg32_t BL_CONFIG;          /**< Bootloader configuration */
    reg32_t ERASE_CONF;         /**< Erase configuration */
    reg32_t CCFG_TI_OPTIONS;    /**< TI options */
    reg32_t CCFG_TAP_DAP_0;     /**< Test access points enable 0 */
    reg32_t CCFG_TAP_DAP_1;     /**< Test access points enable 1 */
    reg32_t IMAGE_VALID_CONF;   /**< Image valid */
    reg32_t CCFG_PROT_31_0;     /**< Protect sectors 0-31 */
    reg32_t CCFG_PROT_63_32;    /**< Protect sectors 32-63 */
    reg32_t CCFG_PROT_95_64;    /**< Protect sectors 64-95 */
    reg32_t CCFG_PROT_127_96;   /**< Protect sectors 96-127 */
} ccfg_regs_t;

/**
 * @brief   CCFG register values
 * @{
 */
#define CCFG_EXT_LF_CLK_DIO_m                          0xFF000000 /**< DIO mask */
#define CCFG_EXT_LF_CLK_DIO_s                          24         /**< DIO shift */
#define CCFG_EXT_LF_CLK_RTC_INCREMENT_m                0x00FFFFFF /**< RTC_INCREMENT mask */
#define CCFG_EXT_LF_CLK_RTC_INCREMENT_s                0          /**< RTC_INCREMENT shift */
#define CCFG_MODE_CONF_1_TCXO_TYPE_m                   0x80000000 /**< TCXO_TYPE mask */
#define CCFG_MODE_CONF_1_TCXO_TYPE_s                   31         /**< TCXO_TYPE shift */
#define CCFG_MODE_CONF_1_TCXO_MAX_START_m              0x7F000000 /**< TCXO_MAX_START mask */
#define CCFG_MODE_CONF_1_TCXO_MAX_START_s              24         /**< TCXO_MAX_START shift */
#define CCFG_MODE_CONF_1_ALT_DCDC_VMIN_m               0x00F00000 /**< ALT_DCDC_VMIN mask */
#define CCFG_MODE_CONF_1_ALT_DCDC_VMIN_s               20         /**< ALT_DCDC_VMIN shift */
#define CCFG_MODE_CONF_1_ALT_DCDC_DITHER_EN_m          0x00080000 /**< ALT_DCDC_DITHER_EN mask */
#define CCFG_MODE_CONF_1_ALT_DCDC_DITHER_EN_s          19         /**< ALT_DCDC_DITHER_EN shift */
#define CCFG_MODE_CONF_1_ALT_DCDC_IPEAK_m              0x00070000 /**< ALT_DCDC_IPEAK mask */
#define CCFG_MODE_CONF_1_ALT_DCDC_IPEAK_s              16         /**< ALT_DCDC_IPEAK shift */
#define CCFG_MODE_CONF_1_DELTA_IBIAS_INIT_m            0x0000F000 /**< DELTA_IBIAS_INIT mask */
#define CCFG_MODE_CONF_1_DELTA_IBIAS_INIT_s            12         /**< DELTA_IBIAS_INIT shift */
#define CCFG_MODE_CONF_1_DELTA_IBIAS_OFFSET_m          0x00000F00 /**< DELTA_IBIAS_OFFSET mask */
#define CCFG_MODE_CONF_1_DELTA_IBIAS_OFFSET_s          8          /**< DELTA_IBIAS_OFFSET shift */
#define CCFG_MODE_CONF_1_XOSC_MAX_START_m              0x000000FF /**< XOSC_MAX_START mask */
#define CCFG_MODE_CONF_1_XOSC_MAX_START_s              0          /**< XOSC_MAX_START shift */
#define CCFG_SIZE_AND_DIS_FLAGS_SIZE_OF_CCFG_m         0xFFFF0000 /**< SIZE_OF_CCFG mask */
#define CCFG_SIZE_AND_DIS_FLAGS_SIZE_OF_CCFG_s         16         /**< SIZE_OF_CCFG shift */
#ifdef CPU_VARIANT_X0
#define CCFG_SIZE_AND_DIS_FLAGS_DISABLE_FLAGS_m        0x0000FFF0 /**< DISABLE_FLAGS mask */
#define CCFG_SIZE_AND_DIS_FLAGS_DISABLE_FLAGS_s        4          /**< DISABLE_FLAGS shift */
#else
#define CCFG_SIZE_AND_DIS_FLAGS_DISABLE_FLAGS_m        0x0000FFE0 /**< DISABLE_FLAGS mask */
#define CCFG_SIZE_AND_DIS_FLAGS_DISABLE_FLAGS_s        5          /**< DISABLE_FLAGS shift */
#endif
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_TCXO_m             0x00000008 /**< DIS_TCXO mask */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_TCXO_s             3          /**< DIS_TCXO shift */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_GPRAM_m            0x00000004 /**< DIS_GPRAM mask */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_GPRAM_s            2          /**< DIS_GPRAM shift */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_ALT_DCDC_SETTING   0x00000002 /**< DIS_ALT_DCDC_SETTING bit */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_ALT_DCDC_SETTING_m 0x00000002 /**< DIS_ALT_DCDC_SETTING mask */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_ALT_DCDC_SETTING_s 1          /**< DIS_ALT_DCDC_SETTING shift */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_XOSC_OVR_m         0x00000001 /**< DIS_XOSC_OVR mask */
#define CCFG_SIZE_AND_DIS_FLAGS_DIS_XOSC_OVR_s         0          /**< DIS_XOSC_OVR shift */
#define CCFG_MODE_CONF_VDDR_TRIM_SLEEP_DELTA_m         0xF0000000 /**< TRIM_SLEEP_DELTA mask */
#define CCFG_MODE_CONF_VDDR_TRIM_SLEEP_DELTA_s         28         /**< TRIM_SLEEP_DELTA shift */
#define CCFG_MODE_CONF_DCDC_RECHARGE_m                 0x08000000 /**< DCDC_RECHARGE mask */
#define CCFG_MODE_CONF_DCDC_RECHARGE_s                 27         /**< DCDC_RECHARGE shift */
#define CCFG_MODE_CONF_DCDC_ACTIVE_m                   0x04000000 /**< DCDC_ACTIVE mask */
#define CCFG_MODE_CONF_DCDC_ACTIVE_s                   26         /**< DCDC_ACTIVE shift */
#define CCFG_MODE_CONF_VDDR_EXT_LOAD                   0x02000000 /**< VDDR_EXT_LOAD bit */
#define CCFG_MODE_CONF_VDDR_EXT_LOAD_m                 0x02000000 /**< VDDR_EXT_LOAD mask */
#define CCFG_MODE_CONF_VDDR_EXT_LOAD_s                 25         /**< VDDR_EXT_LOAD shift */
#define CCFG_MODE_CONF_VDDS_BOD_LEVEL                  0x01000000 /**< VDDS_BOD_LEVEL bit */
#define CCFG_MODE_CONF_VDDS_BOD_LEVEL_m                0x01000000 /**< VDDS_BOD_LEVEL mask */
#define CCFG_MODE_CONF_VDDS_BOD_LEVEL_s                24         /**< VDDS_BOD_LEVEL shift */
#define CCFG_MODE_CONF_SCLK_LF_OPTION_m                0x00C00000 /**< SCLK_LF_OPTION mask */
#define CCFG_MODE_CONF_SCLK_LF_OPTION_s                22         /**< SCLK_LF_OPTION shift */
#define CCFG_MODE_CONF_VDDR_TRIM_SLEEP_TC_m            0x00200000 /**< VDDR_TRIM_SLEEP_TC mask */
#define CCFG_MODE_CONF_VDDR_TRIM_SLEEP_TC_s            21         /**< VDDR_TRIM_SLEEP_TC shift */
#define CCFG_MODE_CONF_RTC_COMP_m                      0x00100000 /**< RTC_COMP mask */
#define CCFG_MODE_CONF_RTC_COMP_s                      20         /**< RTC_COMP shift */
#define CCFG_MODE_CONF_XOSC_FREQ_m                     0x000C0000 /**< XOSC_FREQ mask */
#define CCFG_MODE_CONF_XOSC_FREQ_s                     18         /**< XOSC_FREQ shift */
#define CCFG_MODE_CONF_XOSC_CAP_MOD_m                  0x00020000 /**< XOSC_CAP_MOD mask */
#define CCFG_MODE_CONF_XOSC_CAP_MOD_s                  17         /**< XOSC_CAP_MOD shift */
#define CCFG_MODE_CONF_HF_COMP_m                       0x00010000 /**< HF_COMP mask */
#define CCFG_MODE_CONF_HF_COMP_s                       16         /**< HF_COMP shift */
#define CCFG_MODE_CONF_XOSC_CAPARRAY_DELTA_m           0x0000FF00 /**< XOSC_CAPARRAY_DELTA mask */
#define CCFG_MODE_CONF_XOSC_CAPARRAY_DELTA_s           8          /**< XOSC_CAPARRAY_DELTA shift */
#define CCFG_MODE_CONF_VDDR_CAP_m                      0x000000FF /**< VDDR_CAP mask */
#define CCFG_MODE_CONF_VDDR_CAP_s                      0          /**< VDDR_CAP shift */
#define CCFG_BL_CONFIG_BOOTLOADER_ENABLE_m             0xFF000000 /**< BOOTLOADER_ENABLE mask */
#define CCFG_BL_CONFIG_BOOTLOADER_ENABLE_s             24         /**< BOOTLOADER_ENABLE shift */
#define CCFG_BL_CONFIG_BL_LEVEL_m                      0x00010000 /**< BL_LEVEL mask */
#define CCFG_BL_CONFIG_BL_LEVEL_s                      16         /**< BL_LEVEL shift */
#define CCFG_BL_CONFIG_BL_PIN_NUMBER_m                 0x0000FF00 /**< BL_PIN_NUMBER mask */
#define CCFG_BL_CONFIG_BL_PIN_NUMBER_s                 8          /**< BL_PIN_NUMBER shift */
#define CCFG_BL_CONFIG_BL_ENABLE_m                     0x000000FF /**< BL_ENABLE mask */
#define CCFG_BL_CONFIG_BL_ENABLE_s                     0          /**< BL_ENABLE shift */
#define CCFG_ERASE_CONF_CHIP_ERASE_DIS_N_m             0x00000100 /**< CHIP_ERASE_DIS_N mask */
#define CCFG_ERASE_CONF_CHIP_ERASE_DIS_N_s             8          /**< CHIP_ERASE_DIS_N shift */
#define CCFG_ERASE_CONF_BANK_ERASE_DIS_N_m             0x00000001 /**< BANK_ERASE_DIS_N mask */
#define CCFG_ERASE_CONF_BANK_ERASE_DIS_N_s             0          /**< BANK_ERASE_DIS_N shift */
#define CCFG_CCFG_TI_OPTIONS_TI_FA_ENABLE_m            0x000000FF /**< TI_FA_ENABLE mask */
#define CCFG_CCFG_TI_OPTIONS_TI_FA_ENABLE_s            0          /**< TI_FA_ENABLE shift */
#define CCFG_CCFG_TAP_DAP_0_CPU_DAP_ENABLE_m           0x00FF0000 /**< CPU_DAP_ENABLE mask */
#define CCFG_CCFG_TAP_DAP_0_CPU_DAP_ENABLE_s           16         /**< CPU_DAP_ENABLE shift */
#define CCFG_CCFG_TAP_DAP_0_PWRPROF_TAP_ENABLE_m       0x0000FF00 /**< PWRPROF_TAP_ENABLE mask */
#define CCFG_CCFG_TAP_DAP_0_PWRPROF_TAP_ENABLE_s       8          /**< PWRPROF_TAP_ENABLE shift */
#define CCFG_CCFG_TAP_DAP_0_TEST_TAP_ENABLE_m          0x000000FF /**< TEST_TAP_ENABLE mask */
#define CCFG_CCFG_TAP_DAP_0_TEST_TAP_ENABLE_s          0          /**< TEST_TAP_ENABLE shift */
/** @} */

/**
 * @ingroup cpu_specific_peripheral_memory_map
 * @{
 */
/**
 * @brief   CCFG base address
 */
#define CCFG_BASE            (0x50003000)
/** @} */

#ifdef CPU_VARIANT_X0
/**
 * @brief   CCFG register bank
 */
#define CCFG                 ((ccfg_regs_t *) (CCFG_BASE + 0xFA8))
#else
/**
 * @brief   CCFG register bank
 */
#define CCFG                 ((ccfg_regs_t *) (CCFG_BASE + 0x1FA8))
#endif

#ifdef __cplusplus
} /* end extern "C" */
#endif

/** @} */
