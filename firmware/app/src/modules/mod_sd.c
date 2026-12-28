/*
 * Modulo 05 — Cartao MicroSD em SPI1 + FatFs (J501 Hirose DM3AT)
 *
 * Hardware (docs/INTERFACES_AND_PINOUT.md):
 *   - SPI1   : PA5=SCK, PA6=MISO, PA7=MOSI, PA4=CS
 *   - SD_DET : PC5 (pull-up R505 10k; LOW quando o cartao esta inserido)
 *
 * Comandos no Shell:
 *   das sd detect   -> Verifica estado fisico do pino SD_DET (PC5)
 *   das sd mount    -> Monta particao FAT32/exFAT em /SD:
 *   das sd ls       -> Lista arquivos na raiz do cartao
 *   das sd test     -> Grava e verifica 16 KB em /SD:/das_test.bin
 *   das sd unmount  -> Desmonta o cartao com seguranca
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/fs/fs.h>
#include <zephyr/shell/shell.h>
#include <ff.h>

#include "das_common.h"

static const struct gpio_dt_spec sd_det = GPIO_DT_SPEC_GET(DT_NODELABEL(sd_det), gpios);

static FATFS fat_fs;
static struct fs_mount_t sd_mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.mnt_point = "/SD:",
};
static bool sd_mounted = false;

static int cmd_sd_detect(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!gpio_is_ready_dt(&sd_det)) {
		shell_error(sh, "GPIO SD_DET (PC5) nao pronto");
		return -ENODEV;
	}
	gpio_pin_configure_dt(&sd_det, GPIO_INPUT);

	/* sd_det e GPIO_ACTIVE_LOW no DTS: retorna 1 quando cartao esta inserido */
	int inserted = gpio_pin_get_dt(&sd_det);
	shell_print(sh, "MicroSD (PC5 SD_DET): %s", inserted ? "INSERIDO" : "AUSENTE");
	return 0;
}

static int cmd_sd_mount(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (sd_mounted) {
		shell_print(sh, "Cartao ja montado em %s", sd_mp.mnt_point);
		return 0;
	}

	int ret = fs_mount(&sd_mp);
	if (ret != 0) {
		shell_error(sh, "Erro ao montar %s (err=%d). Cartao inserido e formatado FAT32?",
			    sd_mp.mnt_point, ret);
		return ret;
	}
	sd_mounted = true;
	shell_print(sh, "MicroSD montado com sucesso em %s", sd_mp.mnt_point);
	return 0;
}

static int cmd_sd_unmount(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!sd_mounted) {
		shell_print(sh, "Cartao nao esta montado.");
		return 0;
	}

	int ret = fs_unmount(&sd_mp);
	if (ret != 0) {
		shell_error(sh, "Erro ao desmontar (err=%d)", ret);
		return ret;
	}
	sd_mounted = false;
	shell_print(sh, "MicroSD desmontado com seguranca.");
	return 0;
}

static int cmd_sd_ls(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!sd_mounted && cmd_sd_mount(sh, 0, NULL) != 0) {
		return -EIO;
	}

	struct fs_dir_t dir;
	struct fs_dirent entry;
	fs_dir_t_init(&dir);

	int ret = fs_opendir(&dir, sd_mp.mnt_point);
	if (ret != 0) {
		shell_error(sh, "Erro ao abrir diretorio (err=%d)", ret);
		return ret;
	}

	shell_print(sh, "Arquivos em %s:", sd_mp.mnt_point);
	while (fs_readdir(&dir, &entry) == 0 && entry.name[0] != '\0') {
		shell_print(sh, "  [%s] %-24s (%u bytes)",
			    entry.type == FS_DIR_ENTRY_DIR ? "DIR " : "FILE",
			    entry.name, (unsigned int)entry.size);
	}
	fs_closedir(&dir);
	return 0;
}

static int cmd_sd_test(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!sd_mounted && cmd_sd_mount(sh, 0, NULL) != 0) {
		return -EIO;
	}

	static uint8_t tx_buf[512];
	static uint8_t rx_buf[512];
	const int blocks = 32; /* 32 * 512 B = 16 KB */
	const char *path = "/SD:/das_test.bin";

	for (size_t i = 0; i < sizeof(tx_buf); i++) {
		tx_buf[i] = (uint8_t)(i ^ 0xA5U);
	}

	struct fs_file_t file;
	fs_file_t_init(&file);

	int64_t t0 = k_uptime_get();
	int ret = fs_open(&file, path, FS_O_CREATE | FS_O_WRITE | FS_O_TRUNC);
	if (ret != 0) {
		shell_error(sh, "Falha ao criar %s (err=%d)", path, ret);
		return ret;
	}
	for (int b = 0; b < blocks; b++) {
		ssize_t w = fs_write(&file, tx_buf, sizeof(tx_buf));
		if (w != (ssize_t)sizeof(tx_buf)) {
			shell_error(sh, "Erro de escrita no bloco %d (ret=%d)", b, (int)w);
			fs_close(&file);
			return -EIO;
		}
	}
	fs_sync(&file);
	fs_close(&file);
	int64_t t_write = k_uptime_get() - t0;

	/* Releitura e verificacao byte-a-byte */
	ret = fs_open(&file, path, FS_O_READ);
	if (ret != 0) {
		shell_error(sh, "Falha ao reabrir %s para leitura (err=%d)", path, ret);
		return ret;
	}
	for (int b = 0; b < blocks; b++) {
		ssize_t r = fs_read(&file, rx_buf, sizeof(rx_buf));
		if (r != (ssize_t)sizeof(rx_buf) || memcmp(tx_buf, rx_buf, sizeof(tx_buf)) != 0) {
			shell_error(sh, "Falha de verificacao CRC/conteudo no bloco %d!", b);
			fs_close(&file);
			return -EIO;
		}
	}
	fs_close(&file);

	shell_print(sh, "MicroSD OK! 16 KB gravados e verificados byte-a-byte em %lld ms (%s).",
		    t_write, path);
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sd_subcmds,
	SHELL_CMD(detect, NULL, "Le pino SD_DET (PC5)", cmd_sd_detect),
	SHELL_CMD(mount, NULL, "Monta cartao FAT32 em /SD:", cmd_sd_mount),
	SHELL_CMD(ls, NULL, "Lista arquivos da raiz", cmd_sd_ls),
	SHELL_CMD(test, NULL, "Grava e verifica 16 KB em /SD:/das_test.bin", cmd_sd_test),
	SHELL_CMD(unmount, NULL, "Desmonta /SD: com seguranca", cmd_sd_unmount),
	SHELL_SUBCMD_SET_END
);

SHELL_SUBCMD_ADD((das), sd, &sd_subcmds, "Testes do cartao MicroSD (J501 SPI1)", NULL, 1, 0);
