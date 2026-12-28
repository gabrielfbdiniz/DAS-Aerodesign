/*
 * Inicializacao critica de hardware da placa DAS V2.1 (AeroDesign ITA)
 *
 * POR QUE ESTE ARQUIVO EXISTE?
 * No STM32G474RET6 (U201), os pinos PB4 (CAN2_TX -> U502) e PB6 (CAN1_TX -> U501)
 * sao compartilhados com os resistores internos de pull-down de 5.1 kOhm do bloco
 * USB-C Power Delivery ("UCPD Dead-Battery").
 *
 * Ao ligar a placa, esses pull-downs vem ATIVADOS por hardware e puxam TXD para LOW.
 * Nos transceptores TCAN332D, TXD = LOW significa estado DOMINANTE, o que trava os
 * barramentos CAN1 (VESC) e CAN2 (sensores) antes mesmo do main() rodar!
 *
 * O macro SYS_INIT(..., PRE_KERNEL_1, 0) garante que o Zephyr execute esta funcao
 * logo no inicio do boot, antes de inicializar qualquer driver de periferico.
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
