/*
 * Modulo 01 — Interface de Usuario (LED D202, Buzzer BZ201, RGB D203 SK6812MINI)
 *
 * Hardware (docs/INTERFACES_AND_PINOUT.md):
 *   - D202 (MCU_BLU)    : PC13 (ativo em HIGH)
 *   - BZ201 (SMT-0825)  : PA1 via Q201 AO3400A (TIM2_CH2 PWM, ~2.7 - 4.0 kHz)
 *   - D203 (SK6812MINI) : PB0 via R203 220R (protocolo 1-wire 800 kHz, ordem GRB)
 *
 * Comandos no Shell:
 *   das ui led <on|off|toggle>
 *   das ui buzzer <freq_hz> <duracao_ms>
 *   das ui rgb <r> <g> <b>          (0..255)
 *   das ui test                     (sequencia completa LED + RGB + bip)
 */

#include <stdlib.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/shell/shell.h>
#include <cmsis_core.h>

#include "das_common.h"

static const struct gpio_dt_spec led_mcu = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct pwm_dt_spec buzzer_pwm = PWM_DT_SPEC_GET(DT_ALIAS(buzzer_pwm));
static const struct gpio_dt_spec rgb_din = GPIO_DT_SPEC_GET(DT_NODELABEL(rgb_din), gpios);

/* Temporizacao SK6812MINI a 170 MHz (usando contador de ciclos DWT->CYCCNT):
 * T0H = 300 ns (~51 ciclos), T0L = 900 ns (~153 ciclos)
 * T1H = 600 ns (~102 ciclos), T1L = 600 ns (~102 ciclos)
 */
static inline void delay_cycles(uint32_t cycles)
{
	uint32_t start = DWT->CYCCNT;
	while ((DWT->CYCCNT - start) < cycles) {
	}
}

static void sk6812_send_rgb(uint8_t r, uint8_t g, uint8_t b)
{
	const uint32_t cyc_per_us = CONFIG_SYS_CLOCK_HW_CYCLES_PER_SEC / 1000000U;
	const uint32_t t0h = (cyc_per_us * 3U) / 10U;
	const uint32_t t0l = (cyc_per_us * 9U) / 10U;
	const uint32_t t1h = (cyc_per_us * 6U) / 10U;
	const uint32_t t1l = (cyc_per_us * 6U) / 10U;

	/* Habilita DWT cycle counter */
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

	if (!gpio_is_ready_dt(&rgb_din)) {
		return;
	}
	gpio_pin_configure_dt(&rgb_din, GPIO_OUTPUT_INACTIVE);

	/* SK6812MINI espera 24 bits na ordem G-R-B (MSB primeiro) */
	uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;

	unsigned int key = irq_lock();
	for (int bit = 23; bit >= 0; bit--) {
		bool one = (grb & (1UL << bit)) != 0U;
		gpio_pin_set_dt(&rgb_din, 1);
		delay_cycles(one ? t1h : t0h);
		gpio_pin_set_dt(&rgb_din, 0);
		delay_cycles(one ? t1l : t0l);
	}
	irq_unlock(key);

	/* Pulso de reset > 80 us */
	k_busy_wait(100);
}

static int cmd_ui_led(const struct shell *sh, size_t argc, char **argv)
{
	if (!gpio_is_ready_dt(&led_mcu)) {
		shell_error(sh, "GPIO do LED D202 nao pronto");
		return -ENODEV;
	}
	gpio_pin_configure_dt(&led_mcu, GPIO_OUTPUT);

	if (strcmp(argv[1], "on") == 0) {
		gpio_pin_set_dt(&led_mcu, 1);
	} else if (strcmp(argv[1], "off") == 0) {
		gpio_pin_set_dt(&led_mcu, 0);
	} else if (strcmp(argv[1], "toggle") == 0) {
		gpio_pin_toggle_dt(&led_mcu);
	} else {
		shell_error(sh, "Uso: das ui led <on|off|toggle>");
		return -EINVAL;
	}
	shell_print(sh, "LED D202 (PC13): %s", argv[1]);
	return 0;
}

static int cmd_ui_buzzer(const struct shell *sh, size_t argc, char **argv)
{
	if (!pwm_is_ready_dt(&buzzer_pwm)) {
		shell_error(sh, "PWM do buzzer BZ201 (TIM2_CH2 / PA1) nao pronto");
		return -ENODEV;
	}

	uint32_t freq_hz = (uint32_t)strtoul(argv[1], NULL, 10);
	uint32_t dur_ms  = (uint32_t)strtoul(argv[2], NULL, 10);

	if (freq_hz < 200U || freq_hz > 10000U || dur_ms > 3000U) {
		shell_error(sh, "Limites seguros: freq 200..10000 Hz, duracao <= 3000 ms");
		return -EINVAL;
	}

	uint32_t period_ns = 1000000000UL / freq_hz;
	pwm_set_dt(&buzzer_pwm, period_ns, period_ns / 2U); /* 50% duty */
	k_msleep(dur_ms);
	pwm_set_dt(&buzzer_pwm, period_ns, 0U); /* desliga */

	shell_print(sh, "Buzzer BZ201: %u Hz por %u ms OK", freq_hz, dur_ms);
	return 0;
}

static int cmd_ui_rgb(const struct shell *sh, size_t argc, char **argv)
{
	uint8_t r = (uint8_t)strtoul(argv[1], NULL, 10);
	uint8_t g = (uint8_t)strtoul(argv[2], NULL, 10);
	uint8_t b = (uint8_t)strtoul(argv[3], NULL, 10);

	sk6812_send_rgb(r, g, b);
	shell_print(sh, "RGB D203 (SK6812MINI) definido para R=%u G=%u B=%u", r, g, b);
	return 0;
}

static int cmd_ui_test(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "Testando RGB (R -> G -> B -> Off) e Buzzer...");
	sk6812_send_rgb(40, 0, 0);
	k_msleep(300);
	sk6812_send_rgb(0, 40, 0);
	k_msleep(300);
	sk6812_send_rgb(0, 0, 40);
	k_msleep(300);
	sk6812_send_rgb(0, 0, 0);

	if (pwm_is_ready_dt(&buzzer_pwm)) {
		uint32_t period_ns = 1000000000UL / 2700U;
		pwm_set_dt(&buzzer_pwm, period_ns, period_ns / 2U);
		k_msleep(120);
		pwm_set_dt(&buzzer_pwm, period_ns, 0U);
	}
	shell_print(sh, "Teste de UI concluido.");
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(ui_subcmds,
	SHELL_CMD_ARG(led, NULL, "led <on|off|toggle>", cmd_ui_led, 2, 0),
	SHELL_CMD_ARG(buzzer, NULL, "buzzer <freq_hz> <duracao_ms>", cmd_ui_buzzer, 3, 0),
	SHELL_CMD_ARG(rgb, NULL, "rgb <r> <g> <b> (0..255)", cmd_ui_rgb, 4, 0),
	SHELL_CMD(test, NULL, "Executa sequencia visual + sonora", cmd_ui_test),
	SHELL_SUBCMD_SET_END
);

SHELL_SUBCMD_ADD((das), ui, &ui_subcmds, "Testes de LED, Buzzer e RGB SK6812MINI", NULL, 1, 0);
