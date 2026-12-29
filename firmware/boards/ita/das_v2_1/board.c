/*
 * Inicializacao de hardware em PRE_KERNEL_1 — DAS V2.1
 *
 * No STM32G474RET6, PB4 (CAN2_TX -> U502) e PB6 (CAN1_TX -> U501) iniciam com
 * pull-downs internos de 5.1 kOhm do bloco UCPD (dead-battery). Em LOW, os
 * transceptores TCAN332D ficam em estado dominante e travam ambos os barramentos
 * CAN. Este hook desabilita UCPD_DBDIS antes da inicializacao dos drivers FDCAN.
 */

#include <zephyr/init.h>
#include <stm32_ll_bus.h>
#include <stm32_ll_pwr.h>

static int das_v2_1_board_init(void)
{
	/* Habilita o clock do controlador de energia (PWR) para acessar PWR->CR3 */
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

	/* Desabilita pull-downs UCPD dead-battery em PB4 (CAN2_TX) e PB6 (CAN1_TX) */
	LL_PWR_DisableDeadBatteryPD();

	return 0;
}

SYS_INIT(das_v2_1_board_init, PRE_KERNEL_1, 0);
