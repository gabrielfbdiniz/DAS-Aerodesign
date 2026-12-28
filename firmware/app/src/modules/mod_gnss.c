/*
 * Modulo 04 — GNSS RTK u-blox ZED-F9P (U401) via USART1 + Ponte u-center
 *
 * Hardware (docs/INTERFACES_AND_PINOUT.md):
 *   - USART1 : PA9 (TX -> GPS_RX), PA10 (RX <- GPS_TX), 38400 bps padrao
 *   - PA0    : GPS_PPS (TIMEPULSE 1 Hz)
 *   - PB2    : GPS_NRST (Reset ativo-baixo, pull-up R405 10k)
 *   - V_USB  : Aterrado em GND (USB interna do ZED desabilitada; acesso ao
 *              u-center e feito pelo comando 'das gnss bridge' via USB-C!)
 *
 * Comandos no Shell:
 *   das gnss reset         -> Pulsa reset de hardware (PB2)
 *   das gnss pps [seg=5]   -> Conta pulsos TIMEPULSE em PA0
 *   das gnss dump [seg=3]  -> Exibe texto NMEA / bytes recebidos na USART1
 *   das gnss bridge        -> Ponte transparente USB-C <-> USART1 para u-center
 */

#include <ctype.h>
#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/shell/shell.h>

#include "das_common.h"

static const struct device *const dev_gnss = DEVICE_DT_GET(DT_ALIAS(gnss_uart));
static const struct device *const dev_usb  = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
static const struct gpio_dt_spec gps_nrst  = GPIO_DT_SPEC_GET(DT_NODELABEL(gps_nrst), gpios);
static const struct gpio_dt_spec gps_pps   = GPIO_DT_SPEC_GET(DT_NODELABEL(gps_pps), gpios);

static int cmd_gnss_reset(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!gpio_is_ready_dt(&gps_nrst)) {
		shell_error(sh, "GPIO GPS_NRST (PB2) nao pronto");
		return -ENODEV;
	}

	gpio_pin_configure_dt(&gps_nrst, GPIO_OUTPUT_ACTIVE); /* LOW = reset */
	k_msleep(100);
	gpio_pin_set_dt(&gps_nrst, 0); /* libera reset (HIGH) */
	shell_print(sh, "ZED-F9P (U401) resetado via PB2.");
	return 0;
}

static int cmd_gnss_pps(const struct shell *sh, size_t argc, char **argv)
{
	int secs = (argc > 1) ? atoi(argv[1]) : 5;
	if (secs < 1 || secs > 30) {
		secs = 5;
	}

	if (!gpio_is_ready_dt(&gps_pps)) {
		shell_error(sh, "GPIO GPS_PPS (PA0) nao pronto");
		return -ENODEV;
	}
	gpio_pin_configure_dt(&gps_pps, GPIO_INPUT);

	shell_print(sh, "Monitorando GPS_PPS (PA0) por %d s...", secs);
	int64_t end = k_uptime_get() + (int64_t)secs * 1000;
	int prev = gpio_pin_get_dt(&gps_pps);
	int64_t last_rise = 0;
	int count = 0;

	while (k_uptime_get() < end) {
		int cur = gpio_pin_get_dt(&gps_pps);
		if (cur == 1 && prev == 0) {
			int64_t now = k_uptime_get();
			count++;
			if (last_rise > 0) {
				shell_print(sh, "  PPS #%d (dt = %lld ms)", count, now - last_rise);
			} else {
				shell_print(sh, "  PPS #%d detectado!", count);
			}
			last_rise = now;
		}
		prev = cur;
		k_msleep(1);
	}

	shell_print(sh, "Total de pulsos PPS em %d s: %d (esperado %d com fix 3D/time lock)",
		    secs, count, secs);
	return 0;
}

static int cmd_gnss_dump(const struct shell *sh, size_t argc, char **argv)
{
	int secs = (argc > 1) ? atoi(argv[1]) : 3;
	if (secs < 1 || secs > 30) {
		secs = 3;
	}

	if (!device_is_ready(dev_gnss)) {
		shell_error(sh, "USART1 (ZED-F9P) nao pronta");
		return -ENODEV;
	}

	shell_print(sh, "Lendo USART1 (38400 bps) por %d s...", secs);
	int64_t end = k_uptime_get() + (int64_t)secs * 1000;
	uint8_t ch;
	uint32_t total = 0;
	char line[96];
	size_t pos = 0;

	while (k_uptime_get() < end) {
		if (uart_poll_in(dev_gnss, &ch) == 0) {
			total++;
			if (ch == '\n' || pos >= sizeof(line) - 1U) {
				line[pos] = '\0';
				if (pos > 0) {
					shell_print(sh, "%s", line);
				}
				pos = 0;
			} else if (isprint(ch)) {
				line[pos++] = (char)ch;
			}
		} else {
			k_msleep(1);
		}
	}

	shell_print(sh, "Total recebido da USART1: %u bytes.", total);
	if (total == 0U) {
		shell_warn(sh, "Nenhum byte recebido! Confira solda de U401, R402/R403 e +3.3V.");
	}
	return 0;
}

static int cmd_gnss_bridge(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!device_is_ready(dev_gnss) || !device_is_ready(dev_usb)) {
		shell_error(sh, "USART1 ou USB-CDC nao prontos");
		return -ENODEV;
	}

	shell_print(sh, "=== MODO PONTE TRANSPARENTE (USB-C <-> ZED-F9P USART1) ===");
	shell_print(sh, "Feche este terminal e abra esta porta COM no u-center (38400 bps).");
	shell_print(sh, "Para sair da ponte, pressione SW202 (RESET) na placa.");
	k_msleep(200);

	/*
	 * Encaminhamento direto byte a byte entre USB-CDC e USART1.
	 * Em modo ponte dedicada, a CPU fica 100% dedicada a transferencia.
	 */
	uint8_t b;
	while (1) {
		if (uart_poll_in(dev_gnss, &b) == 0) {
			uart_poll_out(dev_usb, b);
		}
		if (uart_poll_in(dev_usb, &b) == 0) {
			uart_poll_out(dev_gnss, b);
		}
		k_yield();
	}
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(gnss_subcmds,
	SHELL_CMD(reset, NULL, "Pulsa reset de hardware (PB2) do ZED-F9P", cmd_gnss_reset),
	SHELL_CMD_ARG(pps, NULL, "pps [seg=5] - monitora pulsos 1Hz em PA0", cmd_gnss_pps, 1, 1),
	SHELL_CMD_ARG(dump, NULL, "dump [seg=3] - exibe dados NMEA da USART1", cmd_gnss_dump, 1, 1),
	SHELL_CMD(bridge, NULL, "Ativa ponte transparente USB-C <-> USART1 p/ u-center", cmd_gnss_bridge),
	SHELL_SUBCMD_SET_END
);

SHELL_SUBCMD_ADD((das), gnss, &gnss_subcmds, "Testes do GNSS RTK u-blox ZED-F9P (U401)", NULL, 1, 0);
