/*
 * DAS V2.1 — Firmware Base Modular (Zephyr RTOS)
 * Equipe AeroDesign ITA
 *
 * ARQUITETURA:
 * Este main() faz propositalmente o MINIMO possivel no boot:
 *   1. Sobe a porta USB-C (CDC-ACM) e o Zephyr Shell ("das> ");
 *   2. Pisca suavemente o LED azul D202 (PC13) como heartbeat (1 Hz).
 *
 * POR QUE?
 * Durante o bring-up de uma placa soldada manualmente, se um sensor tiver falha
 * de solda, o sistema NUNCA trava no boot — o console USB-C continua vivo para
 * voce diagnosticar cada subsistema individualmente com:
 *   das info | das dfu | das ui | das imu | das baro | das mag
 *   das gnss | das sd  | das can | das rc | das uart
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/shell/shell.h>

#include "das_common.h"

LOG_MODULE_REGISTER(das_main, LOG_LEVEL_INF);

/* Define o conjunto de subcomandos raiz "das" (preenchido pelos modulos em src/modules/) */
SHELL_SUBCMD_SET_CREATE(das_root_cmds, (das));
SHELL_CMD_REGISTER(das, &das_root_cmds, "Comandos de diagnostico e operacao do DAS V2.1", NULL);

static const struct gpio_dt_spec status_led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

int main(void)
{
	if (gpio_is_ready_dt(&status_led)) {
		gpio_pin_configure_dt(&status_led, GPIO_OUTPUT_INACTIVE);
	}

	/* Pequena pausa para enumeracao USB-C no host */
	k_msleep(1000);

	LOG_INF("================================================");
	LOG_INF("  DAS V2.1 — AeroDesign ITA (Zephyr RTOS)");
	LOG_INF("  Firmware: %s | MCU: STM32G474RET6 @ 170 MHz", DAS_FW_VERSION);
	LOG_INF("  Digite 'das' ou 'help' para listar comandos.");
	LOG_INF("================================================");

	/* Loop de heartbeat: pisca LED azul D202 (PC13) a 1 Hz */
	while (1) {
		if (gpio_is_ready_dt(&status_led)) {
			gpio_pin_toggle_dt(&status_led);
		}
		k_msleep(500);
	}

	return 0;
}
