/*
 * Copyright (c) 2025 Realtek Corporation.
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT realtek_rts5918_kbd

#include <zephyr/device.h>
#include <zephyr/pm/device.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/clock_control_rts5918.h>
#include <zephyr/irq.h>
#include <zephyr/input/input.h>
#include <zephyr/input/input_kbd_matrix.h>
#include <zephyr/sys/util_macro.h>
#include "reg/reg_kbm.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(input_realtek_rts5918_kbd, CONFIG_INPUT_LOG_LEVEL);

struct rts5918_kbd_config {
	struct input_kbd_matrix_common_config common;
	/* Keyboard scan controller base address */
	volatile struct kbm_regs *base;
	/* Keyboard scan input (KSI) wake-up irq */
	uint32_t irq;
	/* KSI/KSO keyboard scan alternate configuration */
	const struct pinctrl_dev_config *pcfg;
	const struct device *clk_dev;
	struct rts5918_sccon_subsys sccon_cfg;
	/* For user ignore specific pin of kso*/
	uint32_t kso_ignore_mask;
};

struct rts5918_kbd_data {
	struct input_kbd_matrix_common_data common;
};

INPUT_KBD_STRUCT_CHECK(struct rts5918_kbd_config, struct rts5918_kbd_data);

static void rts5918_kbd_drive_column(const struct device *dev, int col)
{
	const struct rts5918_kbd_config *config = dev->config;
	const struct input_kbd_matrix_common_config *common = &config->common;
	volatile struct kbm_regs *inst = config->base;
	const uint32_t kso_mask = BIT_MASK(common->col_size) & ~config->kso_ignore_mask;
	uint32_t kso_val;
	uint32_t key;

	/* Tri-state all outputs */
	if (col == INPUT_KBD_MATRIX_COLUMN_DRIVE_NONE) {
		kso_val = kso_mask;
		/* Assert all outputs */
	} else if (col == INPUT_KBD_MATRIX_COLUMN_DRIVE_ALL) {
		kso_val = 0;
		/* Assert a single output */
	} else {
		kso_val = kso_mask ^ BIT(col);
	}

	/* Set KSO output data */
	key = irq_lock();
	inst->scan_out = kso_val;
	irq_unlock(key);
}

static kbd_row_t rts5918_kbd_read_row(const struct device *dev)
{
	const struct rts5918_kbd_config *config = dev->config;
	volatile struct kbm_regs *inst = config->base;
	const struct input_kbd_matrix_common_config *common = &config->common;
	const uint32_t ksi_mask = BIT_MASK(common->row_size);
	uint32_t temp = inst->scan_in;
	uint32_t ksi4_sts = (*(volatile uint32_t *)(0x40230170) & 0x8) >> 3;
	uint32_t ksi5_sts = (*(volatile uint32_t *)(0x40230174) & 0x8) >> 3;
	temp &= ~(0x1 << 4);
	temp &= ~(0x1 << 5);
	temp |= (ksi4_sts << 4);
	temp |= (ksi5_sts << 5);
	/* Bits are active-low, so toggle it (return 1 means key pressed) */
	return (temp ^ ksi_mask);
}

static void rts5918_intc_isr_clear(const struct device *dev)
{
	const struct rts5918_kbd_config *config = dev->config;
	volatile struct kbm_regs *inst = config->base;

	inst->ctrl |= KBM_CTRL_KSIINTSTS_Msk;
}

static void rts5918_kbd_isr(const struct device *dev)
{
	const struct rts5918_kbd_config *config = dev->config;
	volatile struct kbm_regs *inst = config->base;	
	
	uint32_t temp = inst->int_en;
	inst->int_en = 0;
#ifdef CONFIG_SOC_RTS5918
	inst->scan_ctrl = 0;
	inst->scan_status = 0x1FFFFF;
#endif	
	/* W/C interrupt status of KSI pins */
	rts5918_intc_isr_clear(dev);
	inst->int_en = temp;
	input_kbd_matrix_poll_start(dev);
}

static void rts5918_kbd_set_detect_mode(const struct device *dev, bool enable)
{
	const struct rts5918_kbd_config *config = dev->config;
	unsigned int key;

	/* Race fix: this function pokes the KSI4/KSI5 GPIO GCR registers
	 * (0x40230170 / 0x40230174) directly, bypassing the GPIO driver. The
	 * GPIO driver also issues read-modify-writes on those exact registers
	 * via gpio_rts5918_intr_config (and the GPIO ISR reads INTSTS on the
	 * same bank). Without irq_lock, a GPIO ISR or another thread's GPIO
	 * reconfiguration could land between our LD-OR-ST sequences here and
	 * either lose this driver's wakeup/detect bits or scramble the GPIO
	 * driver's INTEN bookkeeping.
	 */
	key = irq_lock();
	if (enable) {
		/* W/C interrupt status of KSI pins */
		rts5918_intc_isr_clear(dev);
		*(volatile uint32_t *)(0x40230170) |= (0x1 << 31);
		*(volatile uint32_t *)(0x40230174) |= (0x1 << 31);
		irq_enable(config->irq);
		*(volatile uint32_t *)(0x40230170) |= (0x1 << 28);
		*(volatile uint32_t *)(0x40230174) |= (0x1 << 28);
	} else {
		irq_disable(config->irq);
		*(volatile uint32_t *)(0x40230170) &= ~(0x1 << 28);
		*(volatile uint32_t *)(0x40230174) &= ~(0x1 << 28);
	}
	irq_unlock(key);
}

static int rts5918_kbd_init(const struct device *dev)
{
	const struct rts5918_kbd_config *config = dev->config;
	const struct input_kbd_matrix_common_config *common = &config->common;

	volatile struct kbm_regs *inst = config->base;

	const uint32_t ksi_mask = BIT_MASK(common->row_size);

	uint32_t status;

	/* Disable wakeup and interrupt of KSI pins before configuring */
	rts5918_kbd_set_detect_mode(dev, false);

	/*
	 * Enable the internal pull-up and kbs mode of the KSI pins.
	 * Enable the internal pull-up and kbs mode of the KSO pins.
	 * Enable the open-drain mode of the KSO pins.
	 */
	status = pinctrl_apply_state(config->pcfg, PINCTRL_STATE_DEFAULT);
	if (status < 0) {
		LOG_ERR("Failed to configure KSI and KSO pins");
		return status;
	}

	if (!device_is_ready(config->clk_dev)) {
		LOG_ERR("clock kbd device not ready");
		return -ENODEV;
	}

	status = clock_control_on(config->clk_dev, (clock_control_subsys_t)&config->sccon_cfg);
	if (status != 0) {
		LOG_ERR("kbd clock power on fail");
		return status;
	}

	/* KSO pins output low */
	inst->scan_out = 0x00;
#ifndef CONFIG_SOC_RTS5918
	/* Enable KSI 8 if RAW Size more than 8*/
	if (ksi_mask & BIT(8)) {
		inst->ctrl |= KBM_CTRL_KSI8EN_Msk;
	}

	/* Enable KSI 9 if RAW Size more than 9*/
	if (ksi_mask & BIT(9)) {
		inst->ctrl |= KBM_CTRL_KSI9EN_Msk;
	}

	/* Enable KSO 18 if COL Size more than 18*/
	if (kso_mask & BIT(18)) {
		inst->ctrl |= KBM_CTRL_KSO18EN_Msk;
	}

	/* Enable KSO 19 if COL Size more than 19*/
	if (kso_mask & BIT(19)) {
		inst->ctrl |= KBM_CTRL_KSO19EN_Msk;
	}
#endif
#ifdef CONFIG_SOC_RTS5918
	inst->scan_ctrl = 0;
#endif
	/* Enable KSO OpenDrain Output Type */
	inst->ctrl |= KBM_CTRL_KSOTYPE_Msk;

	/* Enable Scan Interrupt*/
	inst->int_en |= ksi_mask;

	/* W/C interrupt status of KSI pins */
	rts5918_intc_isr_clear(dev);

	/* Interrupts are enabled in the thread function */
	IRQ_CONNECT(DT_INST_IRQN(0), DT_INST_IRQ(0, priority),
		    rts5918_kbd_isr, DEVICE_DT_INST_GET(0), 0);

	return input_kbd_matrix_common_init(dev);
}

static int rts5918_kbd_pm_action(const struct device *dev, enum pm_device_action action)
{
	int ret = 0;
    switch (action) {
    case PM_DEVICE_ACTION_RESUME:
		ret = rts5918_kbd_init(dev);
        break;
    case PM_DEVICE_ACTION_SUSPEND:
        break;
    default:
        return -ENOTSUP;
    }
    return ret;
}

PINCTRL_DT_INST_DEFINE(0);

INPUT_KBD_MATRIX_DT_INST_DEFINE(0);

static const struct input_kbd_matrix_api rts5918_kbd_api = {
	.drive_column = rts5918_kbd_drive_column,
	.read_row = rts5918_kbd_read_row,
	.set_detect_mode = rts5918_kbd_set_detect_mode,
};

static const struct rts5918_kbd_config rts5918_kbd_cfg_0 = {
	.common = INPUT_KBD_MATRIX_DT_INST_COMMON_CONFIG_INIT(0, &rts5918_kbd_api),
	.base = (volatile struct kbm_regs *)DT_INST_REG_ADDR_BY_IDX(0, 0),
	.irq = DT_INST_IRQN(0),
	.pcfg = PINCTRL_DT_INST_DEV_CONFIG_GET(0),
	.clk_dev = DEVICE_DT_GET(DT_INST_CLOCKS_CTLR(0)),
	.sccon_cfg = {
		.clk_grp = DT_CLOCKS_CELL(DT_NODELABEL(kbd), clk_grp),
		.clk_idx = DT_CLOCKS_CELL(DT_NODELABEL(kbd), clk_idx),
	},
	.kso_ignore_mask = DT_INST_PROP_OR(0, kso_ignore_mask, 0x00),
};

static struct rts5918_kbd_data rts5918_kbd_data_0;

PM_DEVICE_DT_INST_DEFINE(0, rts5918_kbd_pm_action);

DEVICE_DT_INST_DEFINE(0, &rts5918_kbd_init, PM_DEVICE_DT_INST_GET(0), &rts5918_kbd_data_0,
		      &rts5918_kbd_cfg_0, POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY, NULL);

BUILD_ASSERT(!IS_ENABLED(CONFIG_PM_DEVICE_SYSTEM_MANAGED) || IS_ENABLED(CONFIG_PM_DEVICE_RUNTIME),
	     "CONFIG_PM_DEVICE_RUNTIME must be enabled when using CONFIG_PM_DEVICE_SYSTEM_MANAGED");

BUILD_ASSERT(DT_NUM_INST_STATUS_OKAY(DT_DRV_COMPAT) == 1,
	     "only one realtek,rts5918-kbd compatible node can be supported");
BUILD_ASSERT(IN_RANGE(DT_INST_PROP(0, row_size), 1, 9), "invalid row-size");
BUILD_ASSERT(IN_RANGE(DT_INST_PROP(0, col_size), 1, 19), "invalid col-size");
