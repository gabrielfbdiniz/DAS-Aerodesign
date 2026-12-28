/*
 * Modulo 03 — Barometro MS5611-01BA (0x77) e Magnetometro IST8310 (0x0C) em I2C1
 *
 * NOTA DE APRENDIZADO (ZEPHYR):
 * O Zephyr v4.1.0 tem driver upstream para o MS5607 (coeficientes diferentes do MS5611).
 * Aqui implementamos drivers C limpos e diretos sobre a API I2C do Zephyr para
 * ambos os chips de I2C1 (MS5611 0x77 e IST8310 0x0C) seguindo os datasheets oficiais.
 *
 * Comandos no Shell:
 *   das baro  -> Reset + leitura PROM + conversao OSR=4096 (hPa, C e altitude ISA)
 *   das mag   -> Reset PB1 + confere WAI=0x10 + leitura X/Y/Z em uT
 *   (Dica: use 'i2c scan i2c@40005400' no Shell para ver 0x0C e 0x77 no barramento!)
 */

#include <math.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/shell/shell.h>

#include "das_common.h"

static const struct device *const dev_i2c1 = DEVICE_DT_GET(DT_NODELABEL(i2c1));
static const struct gpio_dt_spec mag_rst = GPIO_DT_SPEC_GET(DT_NODELABEL(mag_rst), gpios);

/* =========================================================================
 * U303 — TE Connectivity MS5611-01BA (I2C1, CSB=GND -> endereco 0x77)
 * ========================================================================= */
#define MS5611_ADDR        0x77U
#define MS5611_CMD_RESET   0x1EU
#define MS5611_CMD_PROM_RD 0xA0U
#define MS5611_CMD_CONV_D1 0x48U /* Pressao, OSR=4096 (~9.04 ms) */
#define MS5611_CMD_CONV_D2 0x58U /* Temperatura, OSR=4096 (~9.04 ms) */
#define MS5611_CMD_ADC_RD  0x00U

static int ms5611_read_adc(uint8_t conv_cmd, uint32_t *out)
{
	int ret = i2c_write(dev_i2c1, &conv_cmd, 1, MS5611_ADDR);
	if (ret != 0) {
		return ret;
	}
	k_msleep(10); /* Tempo maximo de conversao OSR=4096: 9.04 ms */

	uint8_t rd_cmd = MS5611_CMD_ADC_RD;
	uint8_t buf[3] = {0};
	ret = i2c_write_read(dev_i2c1, MS5611_ADDR, &rd_cmd, 1, buf, sizeof(buf));
	if (ret != 0) {
		return ret;
	}

	*out = ((uint32_t)buf[0] << 16) | ((uint32_t)buf[1] << 8) | buf[2];
	return 0;
}

static int cmd_das_baro(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!device_is_ready(dev_i2c1)) {
		shell_error(sh, "Barramento I2C1 nao pronto");
		return -ENODEV;
	}

	/* 1. Reset do MS5611 */
	uint8_t cmd = MS5611_CMD_RESET;
	int ret = i2c_write(dev_i2c1, &cmd, 1, MS5611_ADDR);
	if (ret != 0) {
		shell_error(sh, "MS5611 (U303, 0x77) nao respondeu no I2C1 (err=%d)", ret);
		return ret;
	}
	k_msleep(5);

	/* 2. Leitura dos coeficientes de calibracao C1..C6 da PROM */
	uint16_t c[7] = {0};
	for (uint8_t i = 1; i <= 6; i++) {
		uint8_t reg = (uint8_t)(MS5611_CMD_PROM_RD + (i * 2U));
		uint8_t b[2] = {0};
		ret = i2c_write_read(dev_i2c1, MS5611_ADDR, &reg, 1, b, 2);
		if (ret != 0) {
			shell_error(sh, "Falha ao ler PROM C%u do MS5611 (err=%d)", i, ret);
			return ret;
		}
		c[i] = (uint16_t)(((uint16_t)b[0] << 8) | b[1]);
	}

	/* 3. Conversoes 24-bit D1 (pressao) e D2 (temperatura) */
	uint32_t d1 = 0, d2 = 0;
	if (ms5611_read_adc(MS5611_CMD_CONV_D1, &d1) != 0 ||
	    ms5611_read_adc(MS5611_CMD_CONV_D2, &d2) != 0) {
		shell_error(sh, "Falha na conversao ADC do MS5611");
		return -EIO;
	}

	/* 4. Equacoes exatas do datasheet MS5611-01BA (com compensacao de 2a ordem) */
	int64_t dt   = (int64_t)d2 - ((int64_t)c[5] << 8);
	int64_t temp = 2000 + ((dt * (int64_t)c[6]) >> 23);
	int64_t off  = ((int64_t)c[2] << 16) + (((int64_t)c[4] * dt) >> 7);
	int64_t sens = ((int64_t)c[1] << 15) + (((int64_t)c[3] * dt) >> 8);

	if (temp < 2000) {
		int64_t t2    = (dt * dt) >> 31;
		int64_t off2  = (5 * (temp - 2000) * (temp - 2000)) >> 1;
		int64_t sens2 = (5 * (temp - 2000) * (temp - 2000)) >> 2;
		if (temp < -1500) {
			off2  += 7 * (temp + 1500) * (temp + 1500);
			sens2 += (11 * (temp + 1500) * (temp + 1500)) >> 1;
		}
		temp -= t2;
		off  -= off2;
		sens -= sens2;
	}

	int64_t press = ((((int64_t)d1 * sens) >> 21) - off) >> 15;

	double p_hpa = (double)press / 100.0;
	double t_c   = (double)temp / 100.0;
	double alt_m = 44330.0 * (1.0 - pow(p_hpa / 1013.25, 0.190295));

	shell_print(sh, "MS5611 (0x77) | P = %.2f hPa | T = %.2f C | Alt(ISA) = %.1f m",
		    p_hpa, t_c, alt_m);
	return 0;
}

/* =========================================================================
 * U304 — iSentek IST8310 (I2C1, CAD0=CAD1=GND -> endereco 0x0C)
 * ========================================================================= */
#define IST8310_ADDR          0x0CU
#define IST8310_REG_WAI       0x00U
#define IST8310_WAI_EXPECTED  0x10U
#define IST8310_REG_DATAXL    0x03U
#define IST8310_REG_CNTL1     0x0AU
#define IST8310_REG_AVGCNTL   0x41U
#define IST8310_REG_PDCNTL    0x42U

static int cmd_das_mag(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!device_is_ready(dev_i2c1)) {
		shell_error(sh, "Barramento I2C1 nao pronto");
		return -ENODEV;
	}

	/* Pulso de reset em hardware no IST8310 (MAG_RST = PB1, ativo-baixo) */
	if (gpio_is_ready_dt(&mag_rst)) {
		gpio_pin_configure_dt(&mag_rst, GPIO_OUTPUT_ACTIVE);
		k_msleep(20);
		gpio_pin_set_dt(&mag_rst, 0);
		k_msleep(50);
	}

	uint8_t wai = 0;
	int ret = i2c_reg_read_byte(dev_i2c1, IST8310_ADDR, IST8310_REG_WAI, &wai);
	if (ret != 0) {
		shell_error(sh, "IST8310 (U304, 0x0C) nao respondeu no I2C1 (err=%d). Montado?", ret);
		return ret;
	}
	if (wai != IST8310_WAI_EXPECTED) {
		shell_error(sh, "IST8310 WHO_AM_I inesperado: 0x%02X (esperado 0x10)", wai);
		return -EIO;
	}

	i2c_reg_write_byte(dev_i2c1, IST8310_ADDR, IST8310_REG_AVGCNTL, 0x24U);
	i2c_reg_write_byte(dev_i2c1, IST8310_ADDR, IST8310_REG_PDCNTL, 0xC0U);
	i2c_reg_write_byte(dev_i2c1, IST8310_ADDR, IST8310_REG_CNTL1, 0x01U);
	k_msleep(10);

	uint8_t raw[6] = {0};
	ret = i2c_burst_read(dev_i2c1, IST8310_ADDR, IST8310_REG_DATAXL, raw, sizeof(raw));
	if (ret != 0) {
		shell_error(sh, "Falha ao ler dados do IST8310 (err=%d)", ret);
		return ret;
	}

	int16_t mx = (int16_t)((raw[1] << 8) | raw[0]);
	int16_t my = (int16_t)((raw[3] << 8) | raw[2]);
	int16_t mz = (int16_t)((raw[5] << 8) | raw[4]);

	double ux = mx * 0.3;
	double uy = my * 0.3;
	double uz = mz * 0.3;
	double norm = sqrt(ux * ux + uy * uy + uz * uz);

	shell_print(sh, "IST8310 (0x0C, WAI=0x%02X) | B[uT]: X=%6.1f Y=%6.1f Z=%6.1f | |B|=%.1f uT",
		    wai, ux, uy, uz, norm);
	return 0;
}

SHELL_SUBCMD_ADD((das), baro, NULL, "Le barometro MS5611 (U303, 0x77)", cmd_das_baro, 1, 0);
SHELL_SUBCMD_ADD((das), mag, NULL, "Le magnetometro IST8310 (U304, 0x0C)", cmd_das_mag, 1, 0);
