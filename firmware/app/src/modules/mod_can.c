/*
 * Modulo 06 — Dual CAN-FD: CAN1 VESC (FDCAN2 / J502) e CAN2 Expansao (FDCAN3 / J503)
 *
 * Hardware (docs/INTERFACES_AND_PINOUT.md):
 *   - CAN1 (FDCAN2, U501 TCAN332D -> J502): PB5=RX, PB6=TX (1:NC, 2:L, 3:H, 4:GND)
 *   - CAN2 (FDCAN3, U502 TCAN332D -> J503): PB3=RX, PB4=TX (1:+5V_EXT, 2:L, 3:H, 4:GND)
 *   - Pull-downs dead-battery em PB4/PB6 ja sao desabilitados em board.c!
 *
 * Comandos no Shell:
 *   das can status                 -> Estado dos controladores FDCAN2 e FDCAN3
 *   das can send <1|2> <id_hex>    -> Envia quadro padrao de 8 bytes de teste
 *   das can monitor <1|2> [seg=5]  -> Escuta quadros no barramento (ex.: VESC)
 *   das can loopback               -> Envia em CAN1 (J502) e recebe em CAN2 (J503)
 *                                     (requer cabo H-H / L-L e terminacao 120R!)
 */

#include <stdlib.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/can.h>
#include <zephyr/shell/shell.h>

#include "das_common.h"

static const struct device *const dev_can1 = DEVICE_DT_GET(DT_ALIAS(can_vesc));
static const struct device *const dev_can2 = DEVICE_DT_GET(DT_ALIAS(can_exp));

CAN_MSGQ_DEFINE(can_rx_msgq, 16);

static const struct device *get_can_bus(int bus_num)
{
	if (bus_num == 1) {
		return dev_can1;
	}
	if (bus_num == 2) {
		return dev_can2;
	}
	return NULL;
}

static int ensure_can_started(const struct shell *sh, const struct device *dev, const char *name)
{
	if (!device_is_ready(dev)) {
		shell_error(sh, "%s nao esta pronto!", name);
		return -ENODEV;
	}
	int ret = can_start(dev);
	if (ret != 0 && ret != -EALREADY) {
		shell_error(sh, "Falha ao iniciar %s (err=%d)", name, ret);
		return ret;
	}
	return 0;
}

static int cmd_can_status(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "CAN1 (FDCAN2 / J502 VESC)     : %s",
		    device_is_ready(dev_can1) ? "PRONTO" : "FALHA");
	shell_print(sh, "CAN2 (FDCAN3 / J503 Expansao) : %s",
		    device_is_ready(dev_can2) ? "PRONTO" : "FALHA");
	return 0;
}

static int cmd_can_send(const struct shell *sh, size_t argc, char **argv)
{
	int bus = atoi(argv[1]);
	uint32_t id = (uint32_t)strtoul(argv[2], NULL, 16);
	const struct device *dev = get_can_bus(bus);

	if (!dev) {
		shell_error(sh, "Barramento invalido. Use 1 (CAN1/VESC) ou 2 (CAN2/EXP).");
		return -EINVAL;
	}
	if (ensure_can_started(sh, dev, bus == 1 ? "CAN1" : "CAN2") != 0) {
		return -EIO;
	}

	struct can_frame frame = {
		.id = id & 0x7FFU,
		.dlc = 8,
		.data = { 0xDA, 0x52, 0x01, (uint8_t)bus, 0x11, 0x22, 0x33, 0x44 },
	};

	int ret = can_send(dev, &frame, K_MSEC(200), NULL, NULL);
	if (ret != 0) {
		shell_error(sh, "Falha ao transmitir em CAN%d (err=%d). Ha outro no/ACK no barramento?",
			    bus, ret);
		return ret;
	}

	shell_print(sh, "Quadro enviado em CAN%d | ID=0x%03X | DLC=8", bus, frame.id);
	return 0;
}

static int cmd_can_monitor(const struct shell *sh, size_t argc, char **argv)
{
	int bus = atoi(argv[1]);
	int secs = (argc > 2) ? atoi(argv[2]) : 5;
	const struct device *dev = get_can_bus(bus);

	if (!dev) {
		shell_error(sh, "Use: das can monitor <1|2> [seg=5]");
		return -EINVAL;
	}
	if (ensure_can_started(sh, dev, bus == 1 ? "CAN1" : "CAN2") != 0) {
		return -EIO;
	}

	/* Aceita todos os quadros Standard e Extended */
	const struct can_filter f_std = { .id = 0, .mask = 0, .flags = 0 };
	const struct can_filter f_ext = { .id = 0, .mask = 0, .flags = CAN_FILTER_IDE };
	int fid1 = can_add_rx_filter_msgq(dev, &can_rx_msgq, &f_std);
	int fid2 = can_add_rx_filter_msgq(dev, &can_rx_msgq, &f_ext);

	k_msgq_purge(&can_rx_msgq);
	shell_print(sh, "Monitorando CAN%d por %d s (500 kbps)...", bus, secs);

	int64_t end = k_uptime_get() + (int64_t)secs * 1000;
	struct can_frame rx;
	uint32_t count = 0;

	while (k_uptime_get() < end) {
		if (k_msgq_get(&can_rx_msgq, &rx, K_MSEC(100)) == 0) {
			count++;
			shell_print(sh, "  RX #%u | ID=0x%08X (%s) | DLC=%u | %02X %02X %02X %02X %02X %02X %02X %02X",
				    count, rx.id, (rx.flags & CAN_FRAME_IDE) ? "EXT" : "STD",
				    rx.dlc, rx.data[0], rx.data[1], rx.data[2], rx.data[3],
				    rx.data[4], rx.data[5], rx.data[6], rx.data[7]);
		}
	}

	if (fid1 >= 0) {
		can_remove_rx_filter(dev, fid1);
	}
	if (fid2 >= 0) {
		can_remove_rx_filter(dev, fid2);
	}
	shell_print(sh, "Total de quadros recebidos em CAN%d: %u", bus, count);
	return 0;
}

static int cmd_can_loopback(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (ensure_can_started(sh, dev_can1, "CAN1") != 0 ||
	    ensure_can_started(sh, dev_can2, "CAN2") != 0) {
		return -EIO;
	}

	const struct can_filter f_all = { .id = 0x123, .mask = CAN_STD_ID_MASK, .flags = 0 };
	int fid = can_add_rx_filter_msgq(dev_can2, &can_rx_msgq, &f_all);
	k_msgq_purge(&can_rx_msgq);

	struct can_frame tx = {
		.id = 0x123,
		.dlc = 4,
		.data = { 0x49, 0x54, 0x41, 0x21 }, /* "ITA!" */
	};

	shell_print(sh, "Enviando 0x123 de CAN1 (J502) -> CAN2 (J503)...");
	int ret = can_send(dev_can1, &tx, K_MSEC(200), NULL, NULL);
	struct can_frame rx;

	if (ret == 0 && k_msgq_get(&can_rx_msgq, &rx, K_MSEC(300)) == 0 &&
	    memcmp(tx.data, rx.data, 4) == 0) {
		shell_print(sh, "LOOPBACK DUAL CAN OK! (U501, U502, J502 e J503 validados!)");
	} else {
		shell_error(sh, "Loopback falhou (tx_ret=%d). Ligue CAN1_H<->CAN2_H, CAN1_L<->CAN2_L e feche JP501-JP504.",
			    ret);
		ret = -EIO;
	}

	if (fid >= 0) {
		can_remove_rx_filter(dev_can2, fid);
	}
	return ret;
}

SHELL_STATIC_SUBCMD_SET_CREATE(can_subcmds,
	SHELL_CMD(status, NULL, "Status dos barramentos CAN1 e CAN2", cmd_can_status),
	SHELL_CMD_ARG(send, NULL, "send <1|2> <id_hex>", cmd_can_send, 3, 0),
	SHELL_CMD_ARG(monitor, NULL, "monitor <1|2> [seg=5]", cmd_can_monitor, 2, 1),
	SHELL_CMD(loopback, NULL, "Teste fisico CAN1 (J502) <-> CAN2 (J503)", cmd_can_loopback),
	SHELL_SUBCMD_SET_END
);

SHELL_SUBCMD_ADD((das), can, &can_subcmds, "Testes de Dual CAN-FD (VESC + Expansao)", NULL, 1, 0);
