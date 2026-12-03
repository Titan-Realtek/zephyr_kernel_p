/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Copyright (c) 2024 Realtek Semiconductor Corporation, SIBG-SD7
 * Author: Lin Yu-Cheng <lin_yu_cheng@realtek.com>
 */

#include <zephyr/kernel.h>
#include <zephyr/pm/pm.h>
#include <reg/reg_system.h>
#include <reg/reg_espi.h>
#include "device_power.h"

#define RTS5918_SCCON_REG_BASE ((SYSTEM_Type *)(DT_REG_ADDR(DT_NODELABEL(sccon))))
#define RTS5918_ESPI_REG_BASE ((volatile struct espi_reg *)DT_REG_ADDR_BY_IDX(DT_NODELABEL(espi0), 0))
static void realtek_WFI(void)
{
	__DSB();
	__WFI();
	__NOP();
	__NOP();
	__NOP();
	__NOP();
}

static void rts5918_light_sleep(void)
{
//      LOG_ERR("rts5918_light_sleep");
}

static void rts5918_heavy_sleep(void)
{
	uint32_t basepri = 0U;

	/*
	* PRIMASK is always cleared on ARMv7-M and ARMv8-M (not used
	* for interrupt locking), and configuring BASEPRI to the lowest
	* priority to ensure wake-up will cause interrupts to be serviced
	* before entering low power state.
	*
	* Set PRIMASK before configuring BASEPRI to prevent interruption
	* before wake-up.
	*/
	__disable_irq();
	basepri = __get_BASEPRI();
	/* call a weak function for device power management */
	before_rts5918_sleep();

	/*
	* Set wake-up interrupt priority to the lowest and synchronize to
	* ensure that this is visible to the WFI instruction.
	*/
	__set_BASEPRI(0);
	__ISB();

	realtek_WFI();

	__set_BASEPRI(basepri);

	after_rts5918_sleep();
}

void pm_state_set(enum pm_state state, uint8_t substate_id)
{

	switch (state) {
	case PM_STATE_SUSPEND_TO_IDLE:
		rts5918_light_sleep();
		break;
	case PM_STATE_SUSPEND_TO_RAM:
		rts5918_heavy_sleep();
		break;
	default:
		break;
	}
}

void pm_state_exit_post_ops(enum pm_state state, uint8_t substate_id)
{
	ARG_UNUSED(state);
	ARG_UNUSED(substate_id);

	__enable_irq();
	__ISB();
	/* Re-enable interrupts locked by Zephyr PM framework */
	irq_unlock(0);
}
