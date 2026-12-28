/*
 * Modulo 00 — Informacoes do Sistema e Salto por Software para USB-C DFU
 *
 * Comandos no Shell:
 *   das info  -> Exibe versao, clock real (confirma HSE 16 MHz -> 170 MHz) e placa
 *   das dfu   -> Reinicia direto no Bootloader ROM USB-C DFU da ST (0x1FFF0000)
 *
 * POR QUE ISSO E UTIL?
 * Permite atualizar o firmware apenas pelo cabo USB-C (J201) usando dfu-util
 * ou STM32CubeProgrammer, sem precisar de ST-Link nem apertar SW201 (BOOT0)
 * quando a placa estiver fechada dentro da fuselagem.
 */

#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/reboot.h>
#include <cmsis_core.h>
#include <stm32_ll_bus.h>
#include <stm32_ll_rcc.h>
#include <stm32_ll_system.h>

#include "das_common.h"

#define STM32G4_BOOTLOADER_ADDR 0x1FFF0000UL

static int cmd_das_info(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "=== DAS V2.1 — AeroDesign ITA ===");
	shell_print(sh, "Firmware : %s", DAS_FW_VERSION);
	shell_print(sh, "Board    : %s", CONFIG_BOARD);
	shell_print(sh, "SYSCLK   : %u Hz", CONFIG_SYS_CLOCK_HW_CYCLES_PER_SEC);
	shell_print(sh, "Uptime   : %lld ms", k_uptime_get());
	shell_print(sh, "USB DFU  : digite 'das dfu' ou segure BOOT0 (SW201) + RESET (SW202)");

	return 0;
}

static void jump_to_stm32_rom_dfu(void)
{
	uint32_t boot_sp = *(volatile uint32_t *)(STM32G4_BOOTLOADER_ADDR);
	void (*boot_reset_handler)(void) =
		(void (*)(void))(*(volatile uint32_t *)(STM32G4_BOOTLOADER_ADDR + 4U));

	/* 1. Desabilita interrupcoes globais e SysTick */
	__disable_irq();
	SysTick->CTRL = 0U;
	SysTick->LOAD = 0U;
	SysTick->VAL  = 0U;

	/* 2. Limpa todas as interrupcoes habilitadas/pendentes no NVIC */
	for (uint32_t i = 0U; i < ARRAY_SIZE(NVIC->ICER); i++) {
		NVIC->ICER[i] = 0xFFFFFFFFUL;
		NVIC->ICPR[i] = 0xFFFFFFFFUL;
	}

	/* 3. Retorna o RCC para HSI 16 MHz (estado esperado pela ROM da ST) */
	LL_RCC_HSI_Enable();
	while (!LL_RCC_HSI_IsReady()) {
	}
	LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
	while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI) {
	}
	LL_RCC_PLL_Disable();

	/* 4. Mapeia System Memory (0x1FFF0000) em 0x00000000 via SYSCFG */
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_SYSCFG_SetRemapMemory(LL_SYSCFG_REMAP_SYSTEMFLASH);

	/* 5. Configura MSP da ROM e salta para o Reset_Handler do Bootloader */
	__set_MSP(boot_sp);
	__DSB();
	__ISB();
	__enable_irq();

	boot_reset_handler();

	while (1) {
	}
}

static int cmd_das_dfu(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "Entrando em modo USB-C DFU (STM32 BOOTLOADER)...");
	shell_print(sh, "A porta COM vai desconectar. Grave com dfu-util ou STM32CubeProgrammer.");
	k_msleep(200);

	jump_to_stm32_rom_dfu();
	return 0;
}

SHELL_SUBCMD_ADD((das), info, NULL, "Exibe informacoes do sistema e clock", cmd_das_info, 1, 0);
SHELL_SUBCMD_ADD((das), dfu, NULL, "Entra no bootloader USB-C DFU (0x1FFF0000)", cmd_das_dfu, 1, 0);
