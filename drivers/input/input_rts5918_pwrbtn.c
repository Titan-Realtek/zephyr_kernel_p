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

#define DT_DRV_COMPAT realtek_rts5918_pwrbtn

#include <zephyr/device.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/clock_control_rts5918.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/input/input_rts5918_pwrbtn.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

/* Import rts5918 power button register definition */
#include "reg/reg_pwrbtn.h"
/* Import rts5918 system register definition */
#include "reg/reg_system.h"

#define SYSCON_BASE DT_REG_ADDR(DT_NODELABEL(sccon))

LOG_MODULE_REGISTER(input_realtek_rts5918_pwrbtn, CONFIG_INPUT_LOG_LEVEL);

struct rts5918_pwrbtn_config {
    /* Power button controller base address */
    volatile struct pwrbtn_regs *base;
    /* Power button press irq */
    uint32_t press_irq;
    /* Power button timeout irq */
    uint32_t timeout_irq;
    /* Power button clock device */
    const struct device *clk_dev;
    /* Power button system clock config */
    struct rts5918_sccon_subsys sccon_cfg;
    /* Power button input signal select */
    uint32_t pinmux_input_select;
    /* Power button pin control config */
    const struct pinctrl_dev_config *pinctrl_cfg;
};

struct rts5918_pwrbtn_data {
    /* power button press callback */
    rts5918_pwrbtn_press_cb_t press_handler;
    /* power button timeout callback */
    rts5918_pwrbtn_timeout_cb_t timeout_handler;
};

static void rts5918_pwrbtn_press_isr(const struct device *dev)
{
    const struct rts5918_pwrbtn_config * const config = dev->config;
    volatile struct pwrbtn_regs * const pwrbtn_reg = config->base;
    const struct rts5918_pwrbtn_data * const data = dev->data;

    /* Invoke callback */
    if(data && data->press_handler) {
        data->press_handler(dev);
    }

    /* Clear IP interrupt */
    pwrbtn_reg->ctrl |= PWRBTN_CTRL_PWRBTNTRIG_MSK;
}

static void rts5918_pwrbtn_timeout_isr(const struct device *dev)
{
    const struct rts5918_pwrbtn_data * const data = dev->data;

    /* Invoke callback */
    if(data && data->timeout_handler) {
        data->timeout_handler(dev);
    }
}

static int rts5918_pwrbtn_pinmux_select(uint32_t pinsel)
{
    volatile SYSTEM_Type * const syscon = (volatile SYSTEM_Type *)SYSCON_BASE; 
    switch(pinsel) {
        case 0: // GPIO129
        case 1: // GPIO131
        case 2: // GPIO135
            syscon->IP_INPUT_SEL_b._PWRBTN_SEL = pinsel;
            return 0;
        default:
            return -EINVAL;
    }
}

static int rts5918_pwrbtn_init(const struct device *dev)
{
    const struct rts5918_pwrbtn_config * const config = dev->config;
    volatile struct pwrbtn_regs * const pwrbtn_reg = config->base;

    /* Apply pinctrl configuration of the power button device */
    int status = pinctrl_apply_state(config->pinctrl_cfg, PINCTRL_STATE_DEFAULT);

    if (status < 0) {
        LOG_ERR("Failed to configure power button pins");
        return status;
    }

    if (!device_is_ready(config->clk_dev)) {
        LOG_ERR("The clock of the power button device is not ready");
        return -ENODEV;
    }

    /* Enable power button clock */
    status = clock_control_on(config->clk_dev, (clock_control_subsys_t)&config->sccon_cfg);

    if (status != 0) {
        LOG_ERR("Failed to power on power button clock");
        return status;
    }

    /* Handle pinmux input selection of the power button hardware */
    status = rts5918_pwrbtn_pinmux_select(config->pinmux_input_select);

    if (status != 0) {
        LOG_ERR("Failed to handle power button pinmux input selection: %d",
            config->pinmux_input_select);
        return status;
    }

    /* Configure power button register */
    pwrbtn_reg->ctrl = PWRBTN_CTRL_CLRRSTFLAG_MSK;        // clear reset flag
    pwrbtn_reg->counter = 14 & PWRBTN_COUNTER_CNT_MSK;    // config 14 seconds
    pwrbtn_reg->divider = 32768 & PWRBTN_DIVIDER_DIV_MSK; // config 1 counter = 1 second
    pwrbtn_reg->ctrl = PWRBTN_CTRL_RELOAD_MSK;            // reload initial counter
    pwrbtn_reg->inten = PWRBTN_INTEN_WDTINTEN_MSK;        // enable power button ip interrupt
    pwrbtn_reg->ctrl = ~PWRBTN_CTRL_RSTEN_MSK;            // disable watchdog reset
    pwrbtn_reg->conf = 0;                                 // active low & low level trigger
    pwrbtn_reg->conf |= PWRBTN_CONF_EN_MSK;               // enable power button function
    pwrbtn_reg->ctrl |= PWRBTN_CTRL_EN_MSK;               // enable WDT/PWRBNT

    /* Register power button press handler */
    IRQ_CONNECT(DT_INST_IRQ_BY_NAME(0, press, irq),
                DT_INST_IRQ_BY_NAME(0, press, priority),
                rts5918_pwrbtn_press_isr, DEVICE_DT_INST_GET(0), 0);

    /* Don't wanna enable press irq at this moment */
    irq_disable(DT_INST_IRQ_BY_NAME(0, press, irq));

    /* Register power button timeout handler */
    IRQ_CONNECT(DT_INST_IRQ_BY_NAME(0, timeout, irq),
                DT_INST_IRQ_BY_NAME(0, timeout, priority),
                rts5918_pwrbtn_timeout_isr, DEVICE_DT_INST_GET(0), 0);

    irq_enable(DT_INST_IRQ_BY_NAME(0, timeout, irq));

    return 0;
}

static int pwrbtn_register_press_callback(const struct device *dev, 
                                          const rts5918_pwrbtn_press_cb_t handler)
{
    struct rts5918_pwrbtn_data * const data = dev->data;

    if(!handler) {
        return -EINVAL;
    }

    /* register handler */
    if(data) {
        data->press_handler = handler;
    }

    return 0;
}

static int pwrbtn_register_timeout_callback(const struct device *dev, 
                                          const rts5918_pwrbtn_timeout_cb_t handler)
{
    struct rts5918_pwrbtn_data * const data = dev->data;

    if(!handler) {
        return -EINVAL;
    }

    /* register handler */
    if(data) {
        data->timeout_handler = handler;
    }

    return 0;
}

static int pwrbtn_enable_press_nvic(const struct device *dev)
{
    const struct rts5918_pwrbtn_config * const config = dev->config;

    NVIC_ClearPendingIRQ(config->press_irq);
    NVIC_EnableIRQ(config->press_irq);

    return 0;
}

static int pwrbtn_disable_press_nvic(const struct device *dev)
{
    const struct rts5918_pwrbtn_config * const config = dev->config;

    NVIC_ClearPendingIRQ(config->press_irq);
    NVIC_DisableIRQ(config->press_irq);

    return 0;
}

static int pwrbtn_read_button_status(const struct device *dev, bool* status)
{
    const struct rts5918_pwrbtn_config * const config = dev->config;
    volatile struct pwrbtn_regs * const pwrbtn_reg = config->base;

    if(!status) {
        return -EINVAL;
    }

    *status = (pwrbtn_reg->monitor & PWRBTN_MONITOR_PINSTS_MSK) >> PWRBTN_MONITOR_PINSTS_POS;

    return 0;
}

PINCTRL_DT_INST_DEFINE(0);

/* Power button 0 config object */
static const struct rts5918_pwrbtn_config rts5918_pwrbtn_cfg_0 = {
    .base = (volatile struct pwrbtn_regs *)DT_REG_ADDR(DT_NODELABEL(pwrbtn0)),
    .press_irq = DT_INST_IRQ_BY_NAME(0, press, irq),
    .timeout_irq = DT_INST_IRQ_BY_NAME(0, timeout, irq),
    .clk_dev = DEVICE_DT_GET(DT_INST_CLOCKS_CTLR(0)),
    .sccon_cfg = {
        .clk_grp = DT_CLOCKS_CELL(DT_NODELABEL(pwrbtn0), clk_grp),
        .clk_idx = DT_CLOCKS_CELL(DT_NODELABEL(pwrbtn0), clk_idx),
    },
    .pinmux_input_select = DT_INST_PROP(0, pinmux_sel),
    .pinctrl_cfg = PINCTRL_DT_INST_DEV_CONFIG_GET(0),
};

/* Power button 0 data object */
static struct rts5918_pwrbtn_data rts5918_pwrbtn_dat_0 = {
    /* power button press handler */
    .press_handler = NULL,
    /* power button timeout handler */
    .timeout_handler = NULL,
};

static const struct rts5918_pwrbtn_driver_api rts5918_pwrbtn_driver_api_ = {
    .register_press_handler = pwrbtn_register_press_callback,
    .register_timeout_handler = pwrbtn_register_timeout_callback,
    .enable_press_nvic = pwrbtn_enable_press_nvic,
    .disable_press_nvic = pwrbtn_disable_press_nvic,
    .read_button_status = pwrbtn_read_button_status,
};

DEVICE_DT_INST_DEFINE(0, &rts5918_pwrbtn_init, PM_DEVICE_DT_INST_GET(0), &rts5918_pwrbtn_dat_0,
              &rts5918_pwrbtn_cfg_0, POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY, &rts5918_pwrbtn_driver_api_);