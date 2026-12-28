/*
 * Modulo 03 — Barometro MS5611 (0x77) e Magnetometro IST8310 (0x0C) em I2C1
 *
 * NOTA DE APRENDIZADO (ZEPHYR):
 * Este modulo mostra os DOIS estilos no Zephyr lado a lado:
 *   - MS5611 (U303): usa o driver pronto do Zephyr (API sensor_*);
 *   - IST8310 (U304): driver minimo escrito em C puro usando i2c_reg_read/write!
 *     Excelente exemplo de como conversar com qualquer chip I2C sem driver upstream.
 *
 * Comandos no Shell:
 *   das baro        -> Le pressao (hPa), temperatura (C) e altitude barometrica
 *   das mag         -> Reseta IST8310 (PB1), confere WAI=0x10 e le X/Y/Z em uT
 *   (Dica: o Zephyr ja inclui 'i2c scan i2c@40005400' no Shell via CONFIG_I2C_SHELL!)
 */

#include <math.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/shell/shell.h>

#include "das_common.h"

/* U303 MS5611 (driver nativo Zephyr) */
static const struct device *const dev_baro = DEVICE_DT_GET_OR_NULL(DT_ALIAS(baro0));

/* U304 IST8310 em I2C1 (endereco 0x0C: CAD0=GND, CAD1=GND) */
#define IST8310_ADDR          0x0CU
#define IST8310_REG_WAI       0x00U
#define IST8310_WAI_EXPECTED  0x10U
#define IST8310_REG_DATAXL    0x03U
#define IST8310_REG_CNTL1     0x0AU
#define IST8310_REG_CNTL2     0x0BU
#define IST8310_REG_AVGCNTL   0x41U
#define IST8310_REG_PDCNTL    0x42U

static const struct device *const dev_i2c1 = DEVICE_DT_GET(DT_NODELABEL(i2c1));
static const struct gpio_dt_spec mag_rst = GPIO_DT_SPEC_GET(DT_NODELABEL(mag_rst), gpios);

static int cmd_das_baro(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!dev_baro || !device_is_ready(dev_baro)) {
		shell_error(sh, "MS5611 (U303, 0x77) nao encontrado em I2C1");
		return -ENODEV;
	}

	if (sensor_sample_fetch(dev_baro) != 0) {
		shell_error(sh, "Falha ao ler MS5611");
		return -EIO;
	}

	struct sensor_value press, temp;
	sensor_channel_get(dev_baro, SENSOR_CHAN_PRESS, &press);
	sensor_channel_get(dev_baro, SENSOR_CHAN_AMBIENT_TEMP, &temp);

	/* Zephyr retorna pressao em kPa -> multiplicar por 10 para hPa (mbar) */
	double p_hpa = sensor_value_to_double(&press) * 10.0;
	double t_c   = sensor_value_to_double(&temp);
	/* Formula barometrica padrao ISA (referencia QNH = 1013.25 hPa) */
	double alt_m = 44330.0 * (1.0 - pow(p_hpa / 1013.25, 0.190295));

	shell_print(sh, "MS5611 (0x77) | P = %.2f hPa | T = %.2f C | Alt(ISA) = %.1f m",
		    p_hpa, t_c, alt_m);
	return 0;
}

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
		gpio_pin_configure_dt(&mag_rst, GPIO_OUTPUT_ACTIVE); /* reset LOW */
		k_msleep(20);
		gpio_pin_set_dt(&mag_rst, 0); /* libera reset (HIGH) */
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

	/* Configuracao recomendada do datasheet: media 16x + duracao de pulso normal */
	i2c_reg_write_byte(dev_i2c1, IST8310_ADDR, IST8310_REG_AVGCNTL, 0x24U);
	i2c_reg_write_byte(dev_i2c1, IST8310_ADDR, IST8310_REG_PDCNTL, 0xC0U);

	/* Dispara medicao unica (CNTL1 = 0x01) e aguarda conversao */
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

	/* Sensibilidade nominal IST8310: 0.3 uT / LSB */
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
