/*
 * Modulo 07 — Entrada RC SBUS (J504 / USART3) e Loopback Seriais (J505 / J506)
 *
 * Hardware (docs/INTERFACES_AND_PINOUT.md):
 *   - J504 RC_IN    : USART3 (PB10=TX, PB11=RX), +5V_EXT, ESD U503 em +3.3V,
 *                     R509/R510 1k serie (PB10/PB11 sao TT_a, logica 3.3 V estrita).
 *                     Suporta SBUS (100000 bps, 8E2, invertido via RXINV do STM32G4).
 *   - J505 TELEM_RF : USART2 (PA2=TX, PA3=RX), +5V_EXT, R511/R512 100R
 *   - J506 UART_EXP : LPUART1 (PC1=TX, PC0=RX), +5V_EXT, R513/R514 100R
 *
 * Comandos:
 *   das rc sbus [seg=5]           -> Decodifica 16 canais SBUS (FrSky/Futaba)
 *   das uart loopback <telem|exp> -> Testa TX<->RX em J505 ou J506
 */

#include <stdlib.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/shell/shell.h>
#include <stm32_ll_usart.h>

#include "das_common.h"

static const struct device *const dev_rc    = DEVICE_DT_GET(DT_ALIAS(rc_uart));
static const struct device *const dev_telem = DEVICE_DT_GET(DT_ALIAS(telem_uart));
static const struct device *const dev_exp   = DEVICE_DT_GET(DT_ALIAS(exp_uart));

/* Decodifica pacote SBUS padrao (25 bytes: 0x0F + 22 bytes 16x11-bit + flags + 0x00) */
static void decode_sbus_frame(const uint8_t f[25], uint16_t ch[16], bool *lost, bool *failsafe)
{
	ch[0]  = (uint16_t)((f[1]       | f[2]  << 8) & 0x07FFU);
	ch[1]  = (uint16_t)((f[2]  >> 3 | f[3]  << 5) & 0x07FFU);
	ch[2]  = (uint16_t)((f[3]  >> 6 | f[4]  << 2 | f[5] << 10) & 0x07FFU);
	ch[3]  = (uint16_t)((f[5]  >> 1 | f[6]  << 7) & 0x07FFU);
	ch[4]  = (uint16_t)((f[6]  >> 4 | f[7]  << 4) & 0x07FFU);
	ch[5]  = (uint16_t)((f[7]  >> 7 | f[8]  << 1 | f[9] << 9) & 0x07FFU);
	ch[6]  = (uint16_t)((f[9]  >> 2 | f[10] << 6) & 0x07FFU);
	ch[7]  = (uint16_t)((f[10] >> 5 | f[11] << 3) & 0x07FFU);
	ch[8]  = (uint16_t)((f[12]      | f[13] << 8) & 0x07FFU);
	ch[9]  = (uint16_t)((f[13] >> 3 | f[14] << 5) & 0x07FFU);
	ch[10] = (uint16_t)((f[14] >> 6 | f[15] << 2 | f[16] << 10) & 0x07FFU);
	ch[11] = (uint16_t)((f[16] >> 1 | f[17] << 7) & 0x07FFU);
	ch[12] = (uint16_t)((f[17] >> 4 | f[18] << 4) & 0x07FFU);
	ch[13] = (uint16_t)((f[18] >> 7 | f[19] << 1 | f[20] << 9) & 0x07FFU);
	ch[14] = (uint16_t)((f[20] >> 2 | f[21] << 6) & 0x07FFU);
	ch[15] = (uint16_t)((f[21] >> 5 | f[22] << 3) & 0x07FFU);

	*lost     = (f[23] & (1U << 2)) != 0U;
	*failsafe = (f[23] & (1U << 3)) != 0U;
}

static int cmd_rc_sbus(const struct shell *sh, size_t argc, char **argv)
{
	int secs = (argc > 1) ? atoi(argv[1]) : 5;
	if (secs < 1 || secs > 30) {
		secs = 5;
	}

	if (!device_is_ready(dev_rc)) {
		shell_error(sh, "USART3 (J504 RC_IN) nao pronta");
		return -ENODEV;
	}

	/* Configura USART3 para SBUS: 100000 bps, 8 bits, Paridade PAR, 2 Stop Bits */
	struct uart_config cfg = {
		.baudrate  = 100000,
		.parity    = UART_CFG_PARITY_EVEN,
		.stop_bits = UART_CFG_STOP_BITS_2,
		.data_bits = UART_CFG_DATA_BITS_8,
		.flow_ctrl = UART_CFG_FLOW_CTRL_NONE,
	};
	uart_configure(dev_rc, &cfg);

	/* Habilita inversao de sinal RXINV em hardware (obrigatorio p/ FrSky/Futaba SBUS!) */
	LL_USART_Disable(USART3);
	LL_USART_SetRXPinLevel(USART3, LL_USART_RXPIN_LEVEL_INVERTED);
	LL_USART_Enable(USART3);

	shell_print(sh, "Lendo SBUS (FrSky/Futaba, 100k 8E2 invertido) em J504 pino 3 por %d s...", secs);

	int64_t end = k_uptime_get() + (int64_t)secs * 1000;
	int64_t last_print = 0;
	uint8_t frame[25];
	size_t idx = 0;
	uint8_t b;
	uint32_t valid_frames = 0;

	while (k_uptime_get() < end) {
		if (uart_poll_in(dev_rc, &b) == 0) {
			if (idx == 0U && b != 0x0FU) {
				continue; /* Aguarda header SBUS 0x0F */
			}
			frame[idx++] = b;
			if (idx == 25U) {
				idx = 0U;
				if (frame[24] == 0x00U) {
					uint16_t ch[16];
					bool lost = false, fs = false;
					decode_sbus_frame(frame, ch, &lost, &fs);
					valid_frames++;

					/* Imprime a ~5 Hz para nao poluir o terminal */
					if (k_uptime_get() - last_print >= 200) {
						last_print = k_uptime_get();
						shell_print(sh,
							"SBUS | CH1:%4u CH2:%4u CH3:%4u CH4:%4u | CH5:%4u CH6:%4u | FS:%d LOST:%d",
							ch[0], ch[1], ch[2], ch[3], ch[4], ch[5], fs, lost);
					}
				}
			}
		} else {
			k_msleep(1);
		}
	}

	shell_print(sh, "Total de quadros SBUS validos: %u", valid_frames);
	if (valid_frames == 0U) {
		shell_warn(sh, "Nenhum quadro SBUS recebido em J504 pino 3 (PB11). Receptor ligado/bindado?");
	}
	return 0;
}

static int cmd_uart_loopback(const struct shell *sh, size_t argc, char **argv)
{
	const struct device *dev = NULL;
	const char *label = NULL;

	if (strcmp(argv[1], "telem") == 0) {
		dev = dev_telem;
		label = "J505 TELEM_RF (USART2)";
	} else if (strcmp(argv[1], "exp") == 0) {
		dev = dev_exp;
		label = "J506 UART_EXP (LPUART1)";
	} else {
		shell_error(sh, "Uso: das uart loopback <telem|exp>");
		return -EINVAL;
	}

	if (!device_is_ready(dev)) {
		shell_error(sh, "%s nao pronta", label);
		return -ENODEV;
	}

	const char *msg = "DAS_V2_1_OK";
	uint8_t ch;
	char rx[32] = {0};
	size_t rpos = 0;

	/* Limpa lixo previo no RX */
	while (uart_poll_in(dev, &ch) == 0) {
	}

	for (size_t i = 0; i < strlen(msg); i++) {
		uart_poll_out(dev, (uint8_t)msg[i]);
		k_msleep(2);
		if (uart_poll_in(dev, &ch) == 0 && rpos < sizeof(rx) - 1U) {
			rx[rpos++] = (char)ch;
		}
	}

	if (strcmp(msg, rx) == 0) {
		shell_print(sh, "Loopback %s OK! Enviado='%s' Recebido='%s'", label, msg, rx);
		return 0;
	}

	shell_error(sh, "Loopback %s falhou (recebido='%s'). Ligue um jumper entre Pinos 2 (TX) e 3 (RX)!",
		    label, rx);
	return -EIO;
}

SHELL_STATIC_SUBCMD_SET_CREATE(rc_subcmds,
	SHELL_CMD_ARG(sbus, NULL, "sbus [seg=5] - decodifica FrSky/Futaba SBUS em J504", cmd_rc_sbus, 1, 1),
	SHELL_SUBCMD_SET_END
);

SHELL_STATIC_SUBCMD_SET_CREATE(uart_subcmds,
	SHELL_CMD_ARG(loopback, NULL, "loopback <telem|exp> - teste TX<->RX em J505/J506", cmd_uart_loopback, 2, 0),
	SHELL_SUBCMD_SET_END
);

SHELL_SUBCMD_ADD((das), rc, &rc_subcmds, "Testes de entrada RC SBUS (J504)", NULL, 1, 0);
SHELL_SUBCMD_ADD((das), uart, &uart_subcmds, "Testes das seriais J505 (Telem) e J506 (Exp)", NULL, 1, 0);
