/*
 * Copyright (c) 2027 Realtek Semiconductor Corp. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://apache.org
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef ZEPHYR_SOC_REALTEK_RTS5918B_REG_PWRBTN_H
#define ZEPHYR_SOC_REALTEK_RTS5918B_REG_PWRBTN_H

#include <zephyr/sys/util.h>

/**
 * @brief Power Button Controller (PWRBTN)
 */
struct pwrbtn_regs {
    uint32_t ctrl;    /*!< (@ 0x00000000) CONTROL REGISTER          */
    uint32_t status;  /*!< (@ 0x00000004) STATUS  REGISTER          */
    uint32_t counter; /*!< (@ 0x00000008) INITIAL COUNTER REGISTER  */
    uint32_t divider; /*!< (@ 0x0000000C) DIVIDER REGISTER          */
    uint32_t inten;   /*!< (@ 0x00000010) INTERRUPT ENABLE REGISTER */
    uint32_t conf;    /*!< (@ 0x00000014) CONFIGURATION REGISTER    */
    uint32_t monitor; /*!< (@ 0x00000018) MONITOR REGISTER          */
};

#define PWRBTN_CTRL_EN_POS         0
#define PWRBTN_CTRL_RSTEN_POS      1
#define PWRBTN_CTRL_RELOAD_POS     2
#define PWRBTN_CTRL_CLRRSTFLAG_POS 3
#define PWRBTN_CTRL_PWRBTNTRIG_POS 4

#define PWRBTN_CTRL_EN_MSK         BIT(PWRBTN_CTRL_EN_POS)
#define PWRBTN_CTRL_RSTEN_MSK      BIT(PWRBTN_CTRL_RSTEN_POS)
#define PWRBTN_CTRL_RELOAD_MSK     BIT(PWRBTN_CTRL_RELOAD_POS)
#define PWRBTN_CTRL_CLRRSTFLAG_MSK BIT(PWRBTN_CTRL_CLRRSTFLAG_POS)
#define PWRBTN_CTRL_PWRBTNTRIG_MSK BIT(PWRBTN_CTRL_PWRBTNTRIG_POS)

#define PWRBTN_STATUS_RSTFLAG_POS 0

#define PWRBTN_STATUS_RSTFLAG_MSK GENMASK(7, 0)

#define PWRBTN_COUNTER_CNT_POS 0

#define PWRBTN_COUNTER_CNT_MSK GENMASK(7, 0)

#define PWRBTN_DIVIDER_DIV_POS 0

#define PWRBTN_DIVIDER_DIV_MSK GENMASK(15, 0)

#define PWRBTN_INTEN_WDTINTEN_POS 0

#define PWRBTN_INTEN_WDTINTEN_MSK BIT(PWRBTN_INTEN_WDTINTEN_POS)

#define PWRBTN_INTEN_WDTINTEN_POS 0

#define PWRBTN_INTEN_WDTINTEN_MSK BIT(PWRBTN_INTEN_WDTINTEN_POS)

#define PWRBTN_CONF_EN_POS            0
#define PWRBTN_CONF_TRIGMD_POS        1
#define PWRBTN_CONF_RSTOUTPOL_POS     2
#define PWRBTN_CONF_RSTPULSEWIDTH_POS 16

#define PWRBTN_CONF_EN_MSK            BIT(PWRBTN_CONF_EN_POS)
#define PWRBTN_CONF_TRIGMD_MSK        BIT(PWRBTN_CONF_TRIGMD_POS)
#define PWRBTN_CONF_RSTOUTPOL_MSK     BIT(PWRBTN_CONF_RSTOUTPOL_POS)
#define PWRBTN_CONF_RSTPULSEWIDTH_MSK GENMASK(31, 16)

#define PWRBTN_MONITOR_PINSTS_POS  0
#define PWRBTN_MONITOR_COUNTER_POS 1

#define PWRBTN_MONITOR_PINSTS_MSK  BIT(PWRBTN_MONITOR_PINSTS_POS)
#define PWRBTN_MONITOR_COUNTER_MSK BIT(PWRBTN_MONITOR_COUNTER_POS)

BUILD_ASSERT(sizeof(struct pwrbtn_regs) == 28, "Register map size mismatch!");

#endif /* ZEPHYR_SOC_REALTEK_RTS5918B_REG_PWRBTN_H */