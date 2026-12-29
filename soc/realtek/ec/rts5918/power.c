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
}

static void enable_wakeup_module(void)
{
		uint32_t temp = 0;
        SYSTEM_Type *sys_reg = RTS5918_SCCON_REG_BASE;
		struct espi_reg* espi_reg = RTS5918_ESPI_REG_BASE;
        // sys_reg->GPIOWUE_b.GPIOQ = 1;   // Enable GPIO 135~128 wake up(powet button GPIO135)
        // sys_reg->GPIOWUE_b.GPION = 1;   // Enable GPIO 111~104 wake up(Hot Key GPIO108)
        // sys_reg->GPIOWUE_b.GPIOB = 1;   // Enable GPIO 8~15 wake up(Reset GPIO010)
		sys_reg->GPIOWUE_b.GPIOB = 0;   // Enable GPIO 8~15 wake up(Reset GPIO010)
        sys_reg->WUE_b._RTMR = 0;                // Enable rtimer wake up
        sys_reg->WUE_b._ESPI = 0;                // Enable espi wake up
        sys_reg->WUE_b._ESPIRST = 0;             // Enable espi reset wake up

		// *(volatile uint32_t*)(0x40230028) = 0x11008002;		// Config eSPI reset as GPIO

		// temp = espi_reg->ERSTCFG;
		// temp |= ESPI_ERSTCFG_CSINTEN;
		// temp &= ~(ESPI_ERSTCFG_RSTSTS);
		// temp &= ~(ESPI_ERSTCFG_CSSTS);
		// espi_reg->ERSTCFG = temp;
}

static void disable_wakeup_module(void)
{
        SYSTEM_Type *sys_reg = RTS5918_SCCON_REG_BASE;
		struct espi_reg* espi_reg = RTS5918_ESPI_REG_BASE;
		/* clear eSPI CS state before exit S5 once */
		// uint32_t temp = temp = espi_reg->ERSTCFG;//*(volatile uint32_t *)(0x402200D0); // eSPI ERSTCFG
		// temp |= 0x20;        // clear cs pin status
		// temp &= ~(0x08);	 // don't clear espi reset status
		// espi_reg->ERSTCFG = temp;	// write back to register

		// *(volatile uint32_t*)(0x40230028) = 0x00008102;		// Config as EC_Reset

        // sys_reg->GPIOWUE_b.GPIOQ = 0;   // Enable GPIO 135~128 wake up(powet button GPIO135)
        // sys_reg->GPIOWUE_b.GPION = 0;   // Enable GPIO 111~104 wake up(Hot Key GPIO108)
        // sys_reg->GPIOWUE_b.GPIOB = 0;   // Enable GPIO 8~15 wake up(Reset GPIO010)
		sys_reg->GPIOWUE_b.GPIOB = 0;
        sys_reg->WUE_b._RTMR = 0;
        sys_reg->WUE_b._ESPI = 0;
        sys_reg->WUE_b._ESPIRST = 0;
}

static void rts5918_light_sleep(void)
{
//      LOG_ERR("rts5918_light_sleep");
}

static void rts5918_heavy_sleep(void)
{
	SYSTEM_Type *sys_reg = RTS5918_SCCON_REG_BASE;
	int main_clk_src_record = sys_reg->SYSCLKSEL;
	int PLL_en_record = sys_reg->PLLCTRL;
	uint32_t basepri = 0U;
	// printk("+ %lld\n", k_uptime_get());

	// enable_wakeup_module();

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

	before_rts5918_sleep();

	if ((main_clk_src_record & SYSTEM_SYSCLKSEL__SYSTEM_Msk) == 0x0) {
		if ((PLL_en_record & SYSTEM_PLLCTRL_PWREN_Msk) == 0x0) {
			sys_reg->PLLCTRL |= SYSTEM_PLLCTRL_PWREN_Msk; /* Force to enable PLL */
			while ((sys_reg->PLLCTRL & SYSTEM_PLLCTRL_DRDY_Msk) == 0x00) {
				; /* Wait until PLL is ready */
			}
		}
		sys_reg->SYSCLKSEL |= SYSTEM_SYSCLKSEL__SYSTEM_Msk; /* Switch system clock to PLL */
	}

	sys_reg->SLPCTRL |= (SYSTEM_SLPCTRL_SLPMDSEL_Msk | /* Heavy Sleep mode */
						 SYSTEM_SLPCTRL_GPIOWKEN_Msk | /* GPIO wakeup */
						 SYSTEM_SLPCTRL_ESPIWKEN_Msk   /* eSPI wakeup */
						);

	/*
	 * Set wake-up interrupt priority to the lowest and synchronize to
	 * ensure that this is visible to the WFI instruction.
	 */
	__set_BASEPRI(0);
	__ISB();

	realtek_WFI();
	__NOP();
	__NOP();
	__NOP();
	__NOP();

	if ((main_clk_src_record & SYSTEM_SYSCLKSEL__SYSTEM_Msk) == 0) {
		sys_reg->SYSCLKSEL &= ~SYSTEM_SYSCLKSEL__SYSTEM_Msk; /* Return system clock to 25M */
		if ((PLL_en_record & SYSTEM_PLLCTRL_PWREN_Msk) == 0x0) {
			sys_reg->PLLCTRL &= ~SYSTEM_PLLCTRL_PWREN_Msk; /* Disable PLL */
		}
	}

	__set_BASEPRI(basepri);

	after_rts5918_sleep();
	disable_wakeup_module();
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

	irq_unlock(0);

	// printk("- %lld\n", k_uptime_get());
}
